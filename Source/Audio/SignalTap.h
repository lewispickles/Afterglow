#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>

/** The single point every audio source feeds. The level meter and analyser read from here.

    push() is called on a real-time audio thread, so it never locks or allocates.
    Only one source may push at a time, and only the analyser may call pull().
*/
class SignalTap
{
public:
    void setSampleRate (double newRate) noexcept { sampleRate = newRate; }
    double getSampleRate() const noexcept        { return sampleRate; }

    void push (const float* left, const float* right, int numSamples) noexcept
    {
        raisePeak (peaks[0], left, numSamples);
        raisePeak (peaks[1], right, numSamples);

        // If the analyser falls behind, the samples that don't fit are dropped.
        const auto scope = fifo.write (juce::jmin (numSamples, fifo.getFreeSpace()));

        const auto copy = [&] (int channel, const float* source)
        {
            auto* destination = buffer.getWritePointer (channel);
            juce::FloatVectorOperations::copy (destination + scope.startIndex1, source, scope.blockSize1);
            juce::FloatVectorOperations::copy (destination + scope.startIndex2, source + scope.blockSize1, scope.blockSize2);
        };

        copy (0, left);
        copy (1, right);
    }

    /** Returns the number of samples read, which is 0 if there are none waiting. */
    int pull (float* left, float* right, int maxSamples) noexcept
    {
        const auto scope = fifo.read (juce::jmin (maxSamples, fifo.getNumReady()));

        const auto copy = [&] (int channel, float* destination)
        {
            const auto* source = buffer.getReadPointer (channel);
            juce::FloatVectorOperations::copy (destination, source + scope.startIndex1, scope.blockSize1);
            juce::FloatVectorOperations::copy (destination + scope.blockSize1, source + scope.startIndex2, scope.blockSize2);
        };

        copy (0, left);
        copy (1, right);
        return scope.blockSize1 + scope.blockSize2;
    }

    /** Returns the highest level since the last call, and resets it. */
    float takePeak (int channel) noexcept
    {
        return peaks[channel].exchange (0.0f, std::memory_order_relaxed);
    }

private:
    static void raisePeak (std::atomic<float>& peak, const float* samples, int numSamples) noexcept
    {
        float highest = 0.0f;

        for (int i = 0; i < numSamples; ++i)
            highest = std::fmax (highest, std::fabs (samples[i]));

        auto current = peak.load (std::memory_order_relaxed);

        while (highest > current && ! peak.compare_exchange_weak (current, highest, std::memory_order_relaxed)) {}
    }

    static constexpr int capacity = 1 << 15;

    juce::AbstractFifo fifo { capacity };
    juce::AudioBuffer<float> buffer { 2, capacity };
    std::atomic<double> sampleRate { 48000.0 };
    std::atomic<float> peaks[2] {};
};
