#include "VisualBar.h"

namespace
{
constexpr int autoChangeMilliseconds = 30000;

namespace Keys
{
constexpr auto visual = "visual";
constexpr auto autoChange = "autoChange";
constexpr auto crt = "crt";
}

int wrap (int index, int size) { return ((index % size) + size) % size; }
} // namespace

VisualBar::VisualBar (Renderer& rendererToControl, juce::PropertiesFile& settingsToUse)
    : renderer (rendererToControl), settings (settingsToUse)
{
    for (int i = 0; i < renderer.getNumVisuals(); ++i)
    {
        visualBox.addItem (renderer.getVisualName (i), i + 1);

        const auto savedPalette = settings.getValue (getPaletteKey (i));

        for (size_t p = 0; p < palettes.size(); ++p)
            if (savedPalette == palettes[p].name)
                renderer.setPalette (i, (int) p);

        // Saved by name, so that adding visuals doesn't change which one is shown.
        if (settings.getValue (Keys::visual) == renderer.getVisualName (i))
            renderer.setVisual (i);
    }

    for (size_t p = 0; p < palettes.size(); ++p)
        paletteBox.addItem (palettes[p].name, (int) p + 1);

    renderer.setCrt (settings.getBoolValue (Keys::crt));
    setAutoChange (settings.getBoolValue (Keys::autoChange));

    previousButton.onClick = [this] { stepVisual (-1); };
    nextButton.onClick = [this] { stepVisual (1); };
    visualBox.onChange = [this] { setVisual (visualBox.getSelectedId() - 1); };
    paletteBox.onChange = [this] { setPalette (paletteBox.getSelectedId() - 1); };
    randomButton.onClick = [this] { randomise(); };
    autoButton.onClick = [this] { toggleAutoChange(); };
    crtButton.onClick = [this] { toggleCrt(); };
    fullscreenButton.onClick = [this] { if (onFullscreenClicked != nullptr) onFullscreenClicked(); };

    autoButton.setTooltip ("Change to a random visual every 30 seconds");

    for (auto* child : std::initializer_list<juce::Component*> { &previousButton, &visualBox, &nextButton, &paletteBox,
                                                                &randomButton, &autoButton, &crtButton, &fullscreenButton })
    {
        addAndMakeVisible (child);
        child->setWantsKeyboardFocus (false);
        child->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff2de2c5));
        child->setColour (juce::TextButton::textColourOnId, juce::Colour (0xff101218));
    }

    refresh();
}

juce::String VisualBar::getPaletteKey (int visual) const
{
    return "palette." + renderer.getVisualName (visual);
}

void VisualBar::setVisual (int index)
{
    renderer.setVisual (index);
    settings.setValue (Keys::visual, renderer.getVisualName (index));

    // Start counting again, so a visual chosen by hand gets its full time.
    if (isTimerRunning())
        startTimer (autoChangeMilliseconds);

    refresh();
}

void VisualBar::setPalette (int index)
{
    const auto visual = renderer.getVisual();
    renderer.setPalette (visual, index);
    settings.setValue (getPaletteKey (visual), juce::String (palettes[(size_t) index].name));
    refresh();
}

void VisualBar::stepVisual (int amount)
{
    setVisual (wrap (renderer.getVisual() + amount, renderer.getNumVisuals()));
}

void VisualBar::stepPalette (int amount)
{
    setPalette (wrap (renderer.getPalette (renderer.getVisual()) + amount, (int) palettes.size()));
}

void VisualBar::randomise()
{
    auto& random = juce::Random::getSystemRandom();
    stepVisual (1 + random.nextInt (renderer.getNumVisuals() - 1));

    // Not saved, so that it doesn't replace a palette chosen by hand.
    renderer.setPalette (renderer.getVisual(), random.nextInt ((int) palettes.size()));
    refresh();
}

void VisualBar::setAutoChange (bool shouldBeOn)
{
    if (shouldBeOn)
        startTimer (autoChangeMilliseconds);
    else
        stopTimer();
}

void VisualBar::toggleAutoChange()
{
    setAutoChange (! isTimerRunning());
    settings.setValue (Keys::autoChange, isTimerRunning());
    refresh();
}

void VisualBar::toggleCrt()
{
    renderer.setCrt (! renderer.isCrt());
    settings.setValue (Keys::crt, renderer.isCrt());
    refresh();
}

void VisualBar::setFullscreenState (bool isFullscreen)
{
    fullscreenButton.setToggleState (isFullscreen, juce::dontSendNotification);
}

void VisualBar::refresh()
{
    visualBox.setSelectedId (renderer.getVisual() + 1, juce::dontSendNotification);
    paletteBox.setSelectedId (renderer.getPalette (renderer.getVisual()) + 1, juce::dontSendNotification);
    autoButton.setToggleState (isTimerRunning(), juce::dontSendNotification);
    crtButton.setToggleState (renderer.isCrt(), juce::dontSendNotification);
}

void VisualBar::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xd9101218));
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (bounds, 10.0f, 1.0f);
}

void VisualBar::resized()
{
    juce::FlexBox row;
    row.alignItems = juce::FlexBox::AlignItems::stretch;

    const auto add = [&row] (juce::Component& component, float width)
    {
        row.items.add (juce::FlexItem (component).withFlex (width).withMargin ({ 0.0f, 3.0f, 0.0f, 3.0f }));
    };

    add (previousButton, 0.6f);
    add (visualBox, 3.2f);
    add (nextButton, 0.6f);
    add (paletteBox, 2.6f);
    add (randomButton, 1.5f);
    add (autoButton, 1.0f);
    add (crtButton, 1.0f);
    add (fullscreenButton, 1.9f);
    row.performLayout (getLocalBounds().reduced (7, 10));
}
