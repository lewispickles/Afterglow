#pragma once

#include "Audio/SignalTap.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

/** A stereo peak meter covering -60 to 0 dB. Call update() regularly. */
class LevelMeter final : public juce::Component
{
public:
    void update (SignalTap& tap)
    {
        for (size_t i = 0; i < levels.size(); ++i)
        {
            const auto peak = juce::Decibels::gainToDecibels (tap.takePeak ((int) i), minimum);
            const auto level = juce::jmax (peak, levels[i] - 1.2f, minimum);

            if (! juce::exactlyEqual (level, levels[i]))
            {
                levels[i] = level;
                repaint();
            }
        }
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        const auto barHeight = (bounds.getHeight() - 3.0f) / 2.0f;

        for (const auto level : levels)
        {
            const auto bar = bounds.removeFromTop (barHeight);
            bounds.removeFromTop (3.0f);

            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.fillRoundedRectangle (bar, 2.0f);

            const auto proportion = juce::jlimit (0.0f, 1.0f, 1.0f - level / minimum);

            if (proportion > 0.0f)
            {
                juce::ColourGradient gradient (juce::Colour (0xff2de2c5), bar.getTopLeft(), juce::Colour (0xffff4f9a), bar.getTopRight(), false);
                gradient.addColour (0.7, juce::Colour (0xff6fa8ff));
                g.setGradientFill (gradient);
                g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * proportion), 2.0f);
            }
        }
    }

private:
    static constexpr float minimum = -60.0f;
    std::array<float, 2> levels { minimum, minimum };
};
