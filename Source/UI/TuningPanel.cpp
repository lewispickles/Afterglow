#include "TuningPanel.h"

namespace
{
struct AutoChoice
{
    const char* name;
    AutoChanger::Mode mode;
    int beats; // only for the beats mode
};

constexpr std::array<AutoChoice, 6> autoChoices
{{
    { "On the beat, every 16 beats",  AutoChanger::Mode::beats, 16 },
    { "On the beat, every 32 beats",  AutoChanger::Mode::beats, 32 },
    { "On the beat, every 64 beats",  AutoChanger::Mode::beats, 64 },
    { "On the beat, every 128 beats", AutoChanger::Mode::beats, 128 },
    { "When a new track starts",      AutoChanger::Mode::tracks, 0 },
    { "Every 30 seconds",             AutoChanger::Mode::time, 0 },
}};

juce::String describe (const Updater& updater)
{
    const juce::String version = "Version " JUCE_APPLICATION_VERSION_STRING;

    switch (updater.getState())
    {
        case Updater::State::idle:        return version;
        case Updater::State::upToDate:    return version + ", up to date";
        case Updater::State::downloading: return version + ", downloading " + updater.getNewVersion();
        case Updater::State::ready:       return version + ", " + updater.getNewVersion() + " installs when you close";
        case Updater::State::manual:      return version + ", " + updater.getNewVersion() + " is available";
        case Updater::State::failed:      return version + ", couldn't check for updates";
    }

    return version;
}
} // namespace

TuningPanel::TuningPanel (VisualController& controllerToUse, Updater& updaterToUse)
    : controller (controllerToUse), updater (updaterToUse)
{
    for (auto* title : { &titleLabel, &autoTitleLabel })
    {
        title->setFont (juce::FontOptions (16.0f, juce::Font::bold));
        addAndMakeVisible (title);
    }

    for (size_t i = 0; i < rows.size(); ++i)
    {
        const auto& range = tuningRanges[i];
        auto& name = rows[i].name;
        auto& slider = rows[i].slider;

        name.setText (range.name, juce::dontSendNotification);
        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::TextBoxRight, true, 52, 22);
        slider.setRange (range.minimum, range.maximum, 0.01);
        slider.setSkewFactorFromMidPoint (1.0); // so that normal is in the middle
        slider.setDoubleClickReturnValue (true, 1.0);
        slider.textFromValueFunction = [] (double value) { return juce::String (juce::roundToInt (value * 100.0)) + "%"; };
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.onValueChange = [this, tuning = range.tuning, &slider] { controller.setTuning (tuning, (float) slider.getValue()); };
        slider.updateText();

        addAndMakeVisible (name);
        addAndMakeVisible (slider);
    }

    for (size_t i = 0; i < autoChoices.size(); ++i)
        modeBox.addItem (autoChoices[i].name, (int) i + 1);

    modeBox.onChange = [this]
    {
        const auto& choice = autoChoices[(size_t) modeBox.getSelectedItemIndex()];

        if (choice.mode == AutoChanger::Mode::beats)
            controller.setBeatsPerChange (choice.beats);

        controller.setAutoMode (choice.mode);
    };

    resetButton.onClick = [this] { controller.resetTuning(); };
    favouritesButton.onClick = [this] { controller.setFavouritesOnly (favouritesButton.getToggleState()); };

    updateButton.onClick = [this] { updater.setAutomatic (updateButton.getToggleState()); };
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.65f));
    versionLabel.setFont (juce::FontOptions (13.0f));

    for (auto* component : std::initializer_list<juce::Component*> { &resetButton, &modeBox, &favouritesButton, &updateButton, &versionLabel })
        addAndMakeVisible (component);

    // Leave the keyboard to the app's shortcuts.
    for (auto* child : getChildren())
        child->setWantsKeyboardFocus (false);

    controller.addChangeListener (this);
    updater.addChangeListener (this);
    refresh();
}

TuningPanel::~TuningPanel()
{
    controller.removeChangeListener (this);
    updater.removeChangeListener (this);
}

void TuningPanel::refresh()
{
    titleLabel.setText (controller.getVisualName (controller.getVisual()), juce::dontSendNotification);

    for (size_t i = 0; i < rows.size(); ++i)
        rows[i].slider.setValue (controller.getTuning (tuningRanges[i].tuning), juce::dontSendNotification);

    for (size_t i = 0; i < autoChoices.size(); ++i)
    {
        const auto& choice = autoChoices[i];

        if (choice.mode == controller.getAutoMode()
            && (choice.mode != AutoChanger::Mode::beats || choice.beats == controller.getBeatsPerChange()))
            modeBox.setSelectedItemIndex ((int) i, juce::dontSendNotification);
    }

    favouritesButton.setToggleState (controller.isFavouritesOnly(), juce::dontSendNotification);
    updateButton.setToggleState (updater.isAutomatic(), juce::dontSendNotification);
    versionLabel.setText (describe (updater), juce::dontSendNotification);
}

void TuningPanel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xd9101218));
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (bounds, 10.0f, 1.0f);
}

void TuningPanel::resized()
{
    constexpr int rowHeight = 28, gap = 8;
    auto area = getLocalBounds().reduced (14);

    auto header = area.removeFromTop (rowHeight);
    resetButton.setBounds (header.removeFromRight (64));
    titleLabel.setBounds (header);

    for (auto& row : rows)
    {
        area.removeFromTop (gap);
        auto line = area.removeFromTop (rowHeight);
        row.name.setBounds (line.removeFromLeft (84));
        row.slider.setBounds (line);
    }

    area.removeFromTop (gap);
    autoTitleLabel.setBounds (area.removeFromTop (rowHeight));
    area.removeFromTop (gap / 2);
    modeBox.setBounds (area.removeFromTop (rowHeight));
    area.removeFromTop (gap);
    favouritesButton.setBounds (area.removeFromTop (rowHeight));
    area.removeFromTop (gap * 2);
    updateButton.setBounds (area.removeFromTop (rowHeight));
    versionLabel.setBounds (area.removeFromTop (rowHeight));
}
