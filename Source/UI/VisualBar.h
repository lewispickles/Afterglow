#pragma once

#include "VisualController.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** The bar along the bottom, which chooses the visual and its palette. */
class VisualBar final : public juce::Component,
                        private juce::ChangeListener
{
public:
    explicit VisualBar (VisualController&);
    ~VisualBar() override;

    std::function<void()> onFullscreenClicked, onTuneClicked, onTvClicked;
    void setFullscreenState (bool isFullscreen);
    void setTvState (bool isCasting);
    void setTuneState (bool isPanelShown);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void refresh();
    void fillVisualBox();

    VisualController& controller;
    bool showsChristmasVisuals = false;

    juce::TextButton previousButton { "<" }, nextButton { ">" };
    juce::ComboBox visualBox, paletteBox;
    juce::TextButton favouriteButton, tuneButton { "Tune" };
    juce::TextButton randomButton { "Random" }, autoButton { "Auto" }, crtButton { "CRT" }, christmasButton { "Christmas" },
                     tvButton { "Cast to TV" }, fullscreenButton { "Fullscreen" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VisualBar)
};
