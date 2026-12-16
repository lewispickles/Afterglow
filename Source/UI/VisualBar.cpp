#include "VisualBar.h"

namespace
{
const juce::String star = juce::String::fromUTF8 ("\xe2\x98\x85");
} // namespace

VisualBar::VisualBar (VisualController& controllerToUse) : controller (controllerToUse)
{
    fillVisualBox();

    for (size_t p = 0; p < palettes.size(); ++p)
        paletteBox.addItem (palettes[p].name, (int) p + 1);

    previousButton.onClick = [this] { controller.stepVisual (-1); };
    nextButton.onClick = [this] { controller.stepVisual (1); };
    visualBox.onChange = [this] { controller.setVisual (visualBox.getSelectedId() - 1); };
    paletteBox.onChange = [this] { controller.setPalette (paletteBox.getSelectedId() - 1); };
    favouriteButton.setButtonText (star);
    favouriteButton.onClick = [this] { controller.toggleFavourite(); };
    tuneButton.onClick = [this] { if (onTuneClicked != nullptr) onTuneClicked(); };
    randomButton.onClick = [this] { controller.randomise(); };
    autoButton.onClick = [this] { controller.setAutoChange (! controller.isAutoChange()); };
    crtButton.onClick = [this] { controller.toggleCrt(); };
    christmasButton.onClick = [this] { controller.setChristmas (! controller.isChristmas()); };
    tvButton.onClick = [this] { if (onTvClicked != nullptr) onTvClicked(); };
    fullscreenButton.onClick = [this] { if (onFullscreenClicked != nullptr) onFullscreenClicked(); };

    for (auto* child : std::initializer_list<juce::Component*> { &previousButton, &visualBox, &nextButton, &favouriteButton, &paletteBox,
                                                                &tuneButton, &randomButton, &autoButton, &crtButton,
                                                                &christmasButton, &tvButton, &fullscreenButton })
    {
        addAndMakeVisible (child);
        child->setWantsKeyboardFocus (false);
        child->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff2de2c5));
        child->setColour (juce::TextButton::textColourOnId, juce::Colour (0xff101218));
    }

    christmasButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffd8313c));
    christmasButton.setColour (juce::TextButton::textColourOnId, juce::Colours::white);

    controller.addChangeListener (this);
    refresh();
}

VisualBar::~VisualBar()
{
    controller.removeChangeListener (this);
}

void VisualBar::setFullscreenState (bool isFullscreen)
{
    fullscreenButton.setToggleState (isFullscreen, juce::dontSendNotification);
}

void VisualBar::setTvState (bool isCasting)
{
    tvButton.setToggleState (isCasting, juce::dontSendNotification);
}

void VisualBar::setTuneState (bool isPanelShown)
{
    tuneButton.setToggleState (isPanelShown, juce::dontSendNotification);
}

void VisualBar::fillVisualBox()
{
    showsChristmasVisuals = controller.isChristmas();
    visualBox.clear (juce::dontSendNotification);

    for (int i = 0; i < controller.getNumVisuals(); ++i)
        if (controller.isAvailable (i))
            visualBox.addItem (controller.getVisualName (i), i + 1);
}

void VisualBar::refresh()
{
    if (showsChristmasVisuals != controller.isChristmas())
        fillVisualBox();

    for (int i = 0; i < controller.getNumVisuals(); ++i)
        visualBox.changeItemText (i + 1, controller.getVisualName (i) + (controller.isFavourite (i) ? "  " + star : juce::String()));

    visualBox.setSelectedId (controller.getVisual() + 1, juce::dontSendNotification);
    paletteBox.setSelectedId (controller.getPalette() + 1, juce::dontSendNotification);
    favouriteButton.setToggleState (controller.isFavourite (controller.getVisual()), juce::dontSendNotification);
    autoButton.setToggleState (controller.isAutoChange(), juce::dontSendNotification);
    christmasButton.setToggleState (controller.isChristmas(), juce::dontSendNotification);
    crtButton.setToggleState (controller.isCrt(), juce::dontSendNotification);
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
    add (favouriteButton, 0.6f);
    add (paletteBox, 2.4f);
    add (tuneButton, 1.0f);
    add (randomButton, 1.5f);
    add (autoButton, 1.0f);
    add (crtButton, 1.0f);
    add (christmasButton, 1.7f);
    add (tvButton, 1.8f);
    add (fullscreenButton, 1.8f);
    row.performLayout (getLocalBounds().reduced (7, 10));
}
