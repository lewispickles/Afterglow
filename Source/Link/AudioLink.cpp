#include "AudioLink.h"

#include <windows.h>

namespace
{
constexpr juce::uint64 capacity = 1 << 16; // over a second at 48 kHz
constexpr juce::uint64 timeoutMilliseconds = 1000;

bool isRecent (juce::uint64 time) noexcept { return time != 0 && GetTickCount64() - time < timeoutMilliseconds; }
} // namespace

// New shared memory is filled with zeros, which is a valid starting state.
struct AudioLink::Memory
{
    std::atomic<juce::uint32> sender;                   // the ID of the plug-in that has the link
    std::atomic<juce::uint64> senderTime, listenerTime; // when each was last active
    std::atomic<double> sampleRate;
    std::atomic<juce::uint64> numWritten;               // samples so far
    float samples[2][capacity];

    static_assert (std::atomic<juce::uint64>::is_always_lock_free && std::atomic<double>::is_always_lock_free);
};

AudioLink::AudioLink (const juce::String& name)
    : id ((juce::uint32) juce::Random::getSystemRandom().nextInt ({ 1, std::numeric_limits<int>::max() }))
{
    handle = CreateFileMappingW (INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, (DWORD) sizeof (Memory),
                                 ("Local\\" + name).toWideCharPointer());

    if (handle != nullptr)
        memory = static_cast<Memory*> (MapViewOfFile (handle, FILE_MAP_ALL_ACCESS, 0, 0, sizeof (Memory)));
}

AudioLink::~AudioLink()
{
    if (memory != nullptr)
    {
        // Let another plug-in take over at once.
        auto expected = id;
        memory->sender.compare_exchange_strong (expected, 0);
        UnmapViewOfFile (memory);
    }

    if (handle != nullptr)
        CloseHandle (handle);
}

void AudioLink::send (const float* left, const float* right, int numSamples, double sampleRate) noexcept
{
    if (memory == nullptr)
        return;

    if (auto current = memory->sender.load(); current != id)
    {
        if (current != 0 && isRecent (memory->senderTime))
            return;

        if (! memory->sender.compare_exchange_strong (current, id))
            return;
    }

    memory->senderTime = GetTickCount64();
    memory->sampleRate = sampleRate;

    const auto start = memory->numWritten.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto index = (start + (juce::uint64) i) % capacity;
        memory->samples[0][index] = left[i];
        memory->samples[1][index] = right[i];
    }

    memory->numWritten.store (start + (juce::uint64) numSamples, std::memory_order_release);
}

bool AudioLink::hasListener() const noexcept
{
    return memory != nullptr && isRecent (memory->listenerTime);
}

bool AudioLink::isTakenByAnother() const noexcept
{
    return hasSender() && memory->sender != id;
}

void AudioLink::startListening() noexcept
{
    if (memory != nullptr)
        numRead = memory->numWritten.load (std::memory_order_acquire);
}

int AudioLink::receive (float* left, float* right, int maxSamples) noexcept
{
    if (memory == nullptr)
        return 0;

    memory->listenerTime = GetTickCount64();
    const auto written = memory->numWritten.load (std::memory_order_acquire);

    // After a long delay, skip to the newest audio rather than read what is being overwritten.
    if (written - numRead > capacity / 2)
        numRead = written - juce::jmin (written, (juce::uint64) maxSamples);

    const auto count = (int) juce::jmin (written - numRead, (juce::uint64) maxSamples);

    for (int i = 0; i < count; ++i)
    {
        const auto index = (numRead + (juce::uint64) i) % capacity;
        left[i] = memory->samples[0][index];
        right[i] = memory->samples[1][index];
    }

    numRead += (juce::uint64) count;
    return count;
}

bool AudioLink::hasSender() const noexcept
{
    return memory != nullptr && memory->sender != 0 && isRecent (memory->senderTime);
}

double AudioLink::getSampleRate() const noexcept
{
    return memory != nullptr ? memory->sampleRate.load() : 0.0;
}
