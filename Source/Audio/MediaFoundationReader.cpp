#include "MediaFoundationReader.h"

#include "WindowsCom.h"

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <propvarutil.h>

#include <vector>

namespace
{
constexpr auto audioStream = (DWORD) MF_SOURCE_READER_FIRST_AUDIO_STREAM;
constexpr double ticksPerSecond = 1.0e7; // Media Foundation times are in 100 ns units

bool startMediaFoundation()
{
    static const bool started = SUCCEEDED (MFStartup (MF_VERSION, MFSTARTUP_LITE));
    return started;
}

class MediaFoundationReader final : public juce::AudioFormatReader
{
public:
    explicit MediaFoundationReader (const juce::File& file)
        : AudioFormatReader (nullptr, "Media Foundation")
    {
        if (startMediaFoundation())
            open (file);
    }

    bool isValid() const noexcept { return sampleRate > 0 && numChannels > 0 && lengthInSamples > 0; }

    bool readSamples (int* const* destChannels, int numDestChannels, int startOffsetInDestBuffer,
                      juce::int64 startSampleInFile, int numSamples) override
    {
        // This may be the first use of COM on the calling thread.
        static thread_local const ScopedCom com (COINIT_MULTITHREADED);

        // A short jump forwards is cheaper to decode through than to seek.
        const auto blockEnd = blockStart + getBlockLength();

        if (startSampleInFile < blockStart || startSampleInFile > blockEnd + (juce::int64) sampleRate)
            if (! seekTo (startSampleInFile))
                return false;

        for (int done = 0; done < numSamples;)
        {
            const auto position = startSampleInFile + done;

            if (position >= blockStart + getBlockLength())
            {
                if (decodeNextBlock())
                    continue;

                clear (destChannels, numDestChannels, startOffsetInDestBuffer + done, numSamples - done);
                return true;
            }

            if (position < blockStart)
            {
                // The decoder landed slightly after the requested position.
                const auto gap = (int) juce::jmin ((juce::int64) (numSamples - done), blockStart - position);
                clear (destChannels, numDestChannels, startOffsetInDestBuffer + done, gap);
                done += gap;
                continue;
            }

            const auto offset = (int) (position - blockStart);
            const auto count = juce::jmin (numSamples - done, getBlockLength() - offset);

            for (int channel = 0; channel < numDestChannels; ++channel)
            {
                if (destChannels[channel] == nullptr)
                    continue;

                auto* dest = reinterpret_cast<float*> (destChannels[channel]) + startOffsetInDestBuffer + done;

                for (int i = 0; i < count; ++i)
                    dest[i] = channel < (int) numChannels ? block[(size_t) (offset + i) * numChannels + (size_t) channel] : 0.0f;
            }

            done += count;
        }

        return true;
    }

private:
    void open (const juce::File& file)
    {
        if (FAILED (MFCreateSourceReaderFromURL (file.getFullPathName().toWideCharPointer(), nullptr, &source)))
            return;

        // Ignore any other streams, such as embedded artwork or video.
        source->SetStreamSelection ((DWORD) MF_SOURCE_READER_ALL_STREAMS, FALSE);
        source->SetStreamSelection (audioStream, TRUE);

        ComPtr<IMFMediaType> wanted, actual;

        if (FAILED (MFCreateMediaType (&wanted))
            || FAILED (wanted->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio))
            || FAILED (wanted->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_Float))
            || FAILED (source->SetCurrentMediaType (audioStream, nullptr, wanted.Get()))
            || FAILED (source->GetCurrentMediaType (audioStream, &actual)))
            return;

        PROPVARIANT duration;
        PropVariantInit (&duration);
        LONGLONG ticks = 0;

        if (SUCCEEDED (source->GetPresentationAttribute ((DWORD) MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &duration)))
            PropVariantToInt64 (duration, &ticks);

        PropVariantClear (&duration);

        sampleRate = MFGetAttributeUINT32 (actual.Get(), MF_MT_AUDIO_SAMPLES_PER_SECOND, 0);
        numChannels = MFGetAttributeUINT32 (actual.Get(), MF_MT_AUDIO_NUM_CHANNELS, 0);
        lengthInSamples = (juce::int64) ((double) ticks / ticksPerSecond * sampleRate);
        bitsPerSample = 32;
        usesFloatingPointData = true;
    }

    int getBlockLength() const noexcept { return (int) (block.size() / numChannels); }

    bool seekTo (juce::int64 sample)
    {
        PROPVARIANT position;
        InitPropVariantFromInt64 ((LONGLONG) ((double) sample / sampleRate * ticksPerSecond), &position);
        const auto result = source->SetCurrentPosition (GUID_NULL, position);
        PropVariantClear (&position);

        block.clear();
        blockStart = sample;
        useNextTimestamp = true;
        return SUCCEEDED (result);
    }

    bool decodeNextBlock()
    {
        for (;;)
        {
            DWORD flags = 0;
            LONGLONG timestamp = 0;
            ComPtr<IMFSample> sample;

            if (FAILED (source->ReadSample (audioStream, 0, nullptr, &flags, &timestamp, &sample))
                || (flags & (MF_SOURCE_READERF_ENDOFSTREAM | MF_SOURCE_READERF_ERROR)) != 0)
                return false;

            if (sample == nullptr)
                continue;

            ComPtr<IMFMediaBuffer> buffer;
            BYTE* data = nullptr;
            DWORD numBytes = 0;

            if (FAILED (sample->ConvertToContiguousBuffer (&buffer)) || FAILED (buffer->Lock (&data, nullptr, &numBytes)))
                return false;

            // Timestamps are rounded, so only trust them after a seek and count samples otherwise.
            blockStart = useNextTimestamp ? (juce::int64) std::llround ((double) timestamp / ticksPerSecond * sampleRate)
                                          : blockStart + getBlockLength();
            useNextTimestamp = false;

            const auto* samples = reinterpret_cast<const float*> (data);
            block.assign (samples, samples + numBytes / sizeof (float));
            buffer->Unlock();

            if (! block.empty())
                return true;
        }
    }

    static void clear (int* const* channels, int numDestChannels, int start, int count)
    {
        for (int i = 0; i < numDestChannels; ++i)
            if (channels[i] != nullptr)
                std::fill_n (channels[i] + start, count, 0);
    }

    ComPtr<IMFSourceReader> source;
    std::vector<float> block; // interleaved
    juce::int64 blockStart = 0;
    bool useNextTimestamp = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MediaFoundationReader)
};
} // namespace

std::unique_ptr<juce::AudioFormatReader> createMediaFoundationReader (const juce::File& file)
{
    auto reader = std::make_unique<MediaFoundationReader> (file);

    if (! reader->isValid())
        return {};

    return reader;
}
