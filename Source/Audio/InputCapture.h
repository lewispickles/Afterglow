#pragma once

#include "AudioEndpoint.h"
#include "SignalTap.h"

/** Feeds a microphone, line-in or interface input to the visuals. It is never played back. */
class InputCapture final : private juce::AudioIODeviceCallback
{
public:
    explicit InputCapture (SignalTap& tapToFeed) : tap (tapToFeed) {}

private:
    void audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                           float* const* outputs, int numOutputs, int numSamples,
                                           const juce::AudioIODeviceCallbackContext&) override
    {
        for (int i = 0; i < numOutputs; ++i)
            juce::FloatVectorOperations::clear (outputs[i], numSamples);

        if (numInputs > 0)
            tap.push (inputs[0], inputs[numInputs > 1 ? 1 : 0], numSamples);
    }

    void audioDeviceAboutToStart (juce::AudioIODevice* device) override { tap.setSampleRate (device->getCurrentSampleRate()); }
    void audioDeviceStopped() override {}

    SignalTap& tap;

public:
    AudioEndpoint endpoint { AudioEndpoint::Direction::input, *this };

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InputCapture)
};
