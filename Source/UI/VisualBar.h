#pragma once

#include "Render/Renderer.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** Chooses the visual and its palette, and remembers the choices. Restyled in step 5. */
class VisualBar final : public juce::Component,
                        private juce::Timer
{
public:
    VisualBar (Renderer&, juce::PropertiesFile&);

    /** Moves through the visuals or palettes, wrapping at each end. */
    void stepVisual (int amount);
    void stepPalette (int amount);

    /** Picks a different visual and a random palette for it. */
    void randomise();

    /** Changes to a random visual every 30 seconds. */
    void toggleAutoChange();
    void toggleCrt();

    std::function<void()> onFullscreenClicked;
    void setFullscreenState (bool isFullscreen);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { randomise(); }
    void setVisual (int index);
    void setPalette (int index);
    void setAutoChange (bool);
    void refresh();
    juce::String getPaletteKey (int visual) const;

    Renderer& renderer;
    juce::PropertiesFile& settings;

    juce::TextButton previousButton { "<" }, nextButton { ">" };
    juce::ComboBox visualBox, paletteBox;
    juce::TextButton randomButton { "Random" }, autoButton { "Auto" }, crtButton { "CRT" }, fullscreenButton { "Fullscreen" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VisualBar)
};
