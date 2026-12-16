#pragma once

#include "AudioEndpoint.h"
#include "PlaybackEngine.h"
#include "SignalTap.h"

/** Plays the engine's track through an output device and feeds it to the visuals. */
class FilePlayer final : private juce::AudioIODeviceCallback
{
public:
    explicit FilePlayer (SignalTap& tapToFeed) : tap (tapToFeed) {}

    PlaybackEngine engine;

private:
    void audioDeviceAboutToStart (juce::AudioIODevice* device) override
    {
        engine.setOutputRate (device->getCurrentSampleRate());
        tap.setSampleRate (device->getCurrentSampleRate());
    }

    void audioDeviceStopped() override {}

    void audioDeviceIOCallbackWithContext (const float* const*, int, float* const* outputs, int numOutputs,
                                           int numSamples, const juce::AudioIODeviceCallbackContext&) override
    {
        for (int start = 0; start < numSamples; start += blockSize)
        {
            const auto count = juce::jmin (blockSize, numSamples - start);
            const auto valid = engine.render (left, right, count);

            if (valid > 0)
                tap.push (left, right, valid);

            engine.applyVolume (left, right, valid);

            if (numOutputs == 1)
                for (int i = 0; i < valid; ++i)
                    left[i] = 0.5f * (left[i] + right[i]);

            for (int channel = 0; channel < numOutputs; ++channel)
            {
                auto* output = outputs[channel] + start;
                juce::FloatVectorOperations::clear (output, count);

                if (channel < 2)
                    juce::FloatVectorOperations::copy (output, channel == 0 ? left : right, valid);
            }
        }
    }

    static constexpr int blockSize = 512;

    SignalTap& tap;
    float left[blockSize] {}, right[blockSize] {};

public:
    // Declared last, so the device closes before anything its callback uses is destroyed.
    AudioEndpoint endpoint { AudioEndpoint::Direction::output, *this };

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FilePlayer)
};
