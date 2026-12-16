#pragma once

#include "Update/Updater.h"
#include "VisualController.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** Sliders for the current visual, how Random and Auto choose the next one, and updates. */
class TuningPanel final : public juce::Component,
                          private juce::ChangeListener
{
public:
    TuningPanel (VisualController&, Updater&);
    ~TuningPanel() override;

    static constexpr int idealWidth = 320, idealHeight = 364;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Row
    {
        juce::Label name;
        juce::Slider slider;
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void refresh();

    VisualController& controller;
    Updater& updater;

    juce::Label titleLabel, autoTitleLabel { {}, "Random and Auto" };
    std::array<Row, tuningRanges.size()> rows;
    juce::TextButton resetButton { "Reset" };
    juce::ComboBox modeBox;
    juce::ToggleButton favouritesButton { "Favourites only" }, updateButton { "Update automatically" };
    juce::Label versionLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuningPanel)
};
