#pragma once

#include <juce_core/juce_core.h>

#include <atomic>

/** Shared memory that carries audio from the AFTERGLOW Link plug-in to the app.

    Either side can start first, and any number of each can be open. Only one sender is
    heard at a time: the first keeps the link until it closes or stops sending.
*/
class AudioLink
{
public:
    static constexpr auto defaultName = "AFTERGLOW Link 1"; // change this if Memory changes

    explicit AudioLink (const juce::String& name = defaultName);
    ~AudioLink();

    bool isOpen() const noexcept { return memory != nullptr; }

    // For the plug-in.

    /** Safe to call on a real-time audio thread. */
    void send (const float* left, const float* right, int numSamples, double sampleRate) noexcept;

    /** True if the app is listening. */
    bool hasListener() const noexcept;

    /** True if another plug-in has the link. */
    bool isTakenByAnother() const noexcept;

    // For the app.

    /** Skips anything sent before now. */
    void startListening() noexcept;

    /** Returns the number of samples read. Call this regularly, even if there are none. */
    int receive (float* left, float* right, int maxSamples) noexcept;

    /** True if a plug-in is sending, even if what it sends is silent. */
    bool hasSender() const noexcept;
    double getSampleRate() const noexcept;

private:
    struct Memory;

    const juce::uint32 id; // never 0
    void* handle = nullptr;
    Memory* memory = nullptr;
    juce::uint64 numRead = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioLink)
};
