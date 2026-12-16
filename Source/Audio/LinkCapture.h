#pragma once

#include "Link/AudioLink.h"
#include "SignalTap.h"

#include <array>

/** Feeds the visuals with audio sent by the AFTERGLOW Link plug-in. */
class LinkCapture final : private juce::Thread
{
public:
    explicit LinkCapture (SignalTap& tapToFeed) : Thread ("Plug-in link"), tap (tapToFeed) {}
    ~LinkCapture() override { stop(); }

    void start()
    {
        link.startListening();
        startThread (Priority::high);
    }

    void stop() { stopThread (2000); }

    juce::String getStatus() const
    {
        if (! link.isOpen())
            return "Can't open the link to the plug-in";

        return link.hasSender() ? "Connected at " + juce::String (juce::roundToInt (link.getSampleRate())) + " Hz"
                                : juce::String ("Waiting for AFTERGLOW Link on your master track");
    }

private:
    void run() override
    {
        std::array<float, 1024> left, right;

        while (! threadShouldExit())
        {
            while (const auto numSamples = link.receive (left.data(), right.data(), (int) left.size()))
            {
                tap.setSampleRate (link.getSampleRate());
                tap.push (left.data(), right.data(), numSamples);
            }

            wait (3);
        }
    }

    SignalTap& tap;
    AudioLink link;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LinkCapture)
};
