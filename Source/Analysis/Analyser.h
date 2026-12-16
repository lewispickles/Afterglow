#pragma once

#include "AnalysisEngine.h"
#include "Audio/SignalTap.h"

/** Analyses the audio in the tap on its own thread, about 250 times a second. */
class Analyser final : private juce::Thread
{
public:
    explicit Analyser (SignalTap& tapToRead) : Thread ("Audio analyser"), tap (tapToRead)
    {
        startThread (Priority::high);
    }

    ~Analyser() override { stopThread (2000); }

    /** The newest results. Call only from the OpenGL thread. */
    const AnalysisFrame& getLatest() noexcept { return latest.read(); }

private:
    void run() override
    {
        constexpr int blockSize = 1024;
        std::array<float, blockSize> left, right;
        auto lastTime = juce::Time::getMillisecondCounterHiRes();
        auto lastAudioTime = lastTime;

        while (! threadShouldExit())
        {
            wait (4);

            const auto now = juce::Time::getMillisecondCounterHiRes();
            const auto elapsed = (now - lastTime) * 0.001;
            lastTime = now;

            engine.setSampleRate (tap.getSampleRate());

            while (const auto numSamples = tap.pull (left.data(), right.data(), blockSize))
            {
                engine.addSamples (left.data(), right.data(), numSamples);
                lastAudioTime = now;
            }

            // A paused track or an idle output device sends nothing at all. Treat that as
            // silence, or the visuals would freeze on the last sound.
            if (now - lastAudioTime > 100.0)
            {
                left.fill (0.0f);
                right.fill (0.0f);

                for (auto missing = juce::jmin ((int) (elapsed * tap.getSampleRate()), blockSize * 8); missing > 0; missing -= blockSize)
                    engine.addSamples (left.data(), right.data(), juce::jmin (missing, blockSize));
            }

            latest.write (engine.advance (juce::jmin (elapsed, 0.1)));
        }
    }

    SignalTap& tap;
    AnalysisEngine engine;
    LatestValue<AnalysisFrame> latest;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Analyser)
};
