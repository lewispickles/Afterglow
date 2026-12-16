#include "VisualController.h"

namespace
{
// Short enough for the new visual to land on the beat.
constexpr float beatFadeSeconds = 0.3f;

namespace Keys
{
constexpr auto visual = "visual";
constexpr auto palette = "palette";
constexpr auto favourite = "favourite";
constexpr auto favouritesOnly = "favouritesOnly";
constexpr auto autoChange = "autoChange";
constexpr auto autoMode = "autoMode";
constexpr auto beatsPerChange = "beatsPerChange";
constexpr auto crt = "crt";
constexpr auto christmas = "christmas";
}

int wrap (int index, int size) { return ((index % size) + size) % size; }
} // namespace

VisualController::VisualController (Renderer& rendererToControl, juce::PropertiesFile& settingsToUse)
    : renderer (rendererToControl), settings (settingsToUse)
{
    renderer.setChristmas (settings.getBoolValue (Keys::christmas));

    for (int i = 0; i < getNumVisuals(); ++i)
    {
        const auto savedPalette = settings.getValue (getKey (Keys::palette, i));

        for (size_t p = 0; p < palettes.size(); ++p)
            if (savedPalette == palettes[p].name)
                renderer.setPalette (i, (int) p);

        for (const auto& range : tuningRanges)
            renderer.setTuning (i, range.tuning, (float) settings.getDoubleValue (getKey (range.key, i), 1.0));

        favourites.push_back (settings.getBoolValue (getKey (Keys::favourite, i)));

        // Saved by name, so that adding visuals doesn't change which one is shown.
        if (settings.getValue (Keys::visual) == getVisualName (i) && isAvailable (i))
            renderer.setVisual (i);
    }

    favouritesOnly = settings.getBoolValue (Keys::favouritesOnly);
    renderer.setCrt (settings.getBoolValue (Keys::crt));
    autoChanger.mode = (AutoChanger::Mode) juce::jlimit (0, 2, settings.getIntValue (Keys::autoMode));
    autoChanger.beatsPerChange = juce::jlimit (4, 512, settings.getIntValue (Keys::beatsPerChange, autoChanger.beatsPerChange));
    setAutoChange (settings.getBoolValue (Keys::autoChange));
}

void VisualController::showVisual (int index, float fadeSeconds)
{
    renderer.setVisual (index, fadeSeconds);
    settings.setValue (Keys::visual, getVisualName (index));

    // A visual chosen by hand gets its full time.
    autoChanger.restart();
    sendChangeMessage();
}

void VisualController::setVisual (int index)
{
    showVisual (index, Renderer::normalFadeSeconds);
}

void VisualController::setPalette (int index)
{
    renderer.setPalette (getVisual(), index);
    settings.setValue (getKey (Keys::palette, getVisual()), juce::String (palettes[(size_t) index].name));
    sendChangeMessage();
}

void VisualController::setTuning (Tuning tuning, float value)
{
    renderer.setTuning (getVisual(), tuning, value);
    settings.setValue (getKey (tuningRanges[(size_t) tuning].key, getVisual()), getTuning (tuning));
    sendChangeMessage();
}

void VisualController::resetTuning()
{
    for (const auto& range : tuningRanges)
        setTuning (range.tuning, 1.0f);
}

void VisualController::stepVisual (int amount)
{
    auto visual = getVisual();

    do
        visual = wrap (visual + amount, getNumVisuals());
    while (! isAvailable (visual));

    setVisual (visual);
}

void VisualController::stepPalette (int amount)
{
    setPalette (wrap (getPalette() + amount, (int) palettes.size()));
}

void VisualController::randomise (float fadeSeconds)
{
    auto& random = juce::Random::getSystemRandom();
    std::vector<int> choices;
    auto useFavourites = false;

    for (int i = 0; i < getNumVisuals(); ++i)
        useFavourites = useFavourites || (favouritesOnly && isFavourite (i) && isAvailable (i));

    for (int i = 0; i < getNumVisuals(); ++i)
        if (i != getVisual() && isAvailable (i) && (isFavourite (i) || ! useFavourites))
            choices.insert (choices.end(), renderer.isForChristmas (i) ? 4 : 1, i); // so that about half are Christmas visuals

    // There is nothing to change to if the only favourite is already showing.
    if (! choices.empty())
        showVisual (choices[(size_t) random.nextInt ((int) choices.size())], fadeSeconds);

    // Not saved, so that it doesn't replace a palette chosen by hand.
    renderer.setPalette (getVisual(), isChristmas() ? random.nextInt ({ firstChristmasPalette, (int) palettes.size() })
                                                    : random.nextInt (firstChristmasPalette));
    sendChangeMessage();
}

void VisualController::toggleFavourite()
{
    const auto visual = getVisual();
    favourites[(size_t) visual] = ! favourites[(size_t) visual];
    settings.setValue (getKey (Keys::favourite, visual), isFavourite (visual));
    sendChangeMessage();
}

void VisualController::setFavouritesOnly (bool shouldBeOn)
{
    favouritesOnly = shouldBeOn;
    settings.setValue (Keys::favouritesOnly, shouldBeOn);
    sendChangeMessage();
}

void VisualController::setAutoChange (bool shouldBeOn)
{
    if (shouldBeOn)
        startTimerHz (60); // often enough to change on the beat
    else
        stopTimer();

    autoChanger.restart();
    settings.setValue (Keys::autoChange, shouldBeOn);
    sendChangeMessage();
}

void VisualController::setAutoMode (AutoChanger::Mode mode)
{
    autoChanger.mode = mode;
    autoChanger.restart();
    settings.setValue (Keys::autoMode, (int) mode);
    sendChangeMessage();
}

void VisualController::setBeatsPerChange (int beats)
{
    autoChanger.beatsPerChange = beats;
    autoChanger.restart();
    settings.setValue (Keys::beatsPerChange, beats);
    sendChangeMessage();
}

void VisualController::setTrack (const juce::String& path)
{
    if (path == track)
        return;

    // Opening the first file isn't a change of track.
    if (path.isNotEmpty() && track.isNotEmpty() && isAutoChange())
        autoChanger.trackStarted();

    track = path;
}

void VisualController::setChristmas (bool shouldBeOn)
{
    if (shouldBeOn == isChristmas())
        return;

    renderer.setChristmas (shouldBeOn);
    settings.setValue (Keys::christmas, shouldBeOn);

    if (shouldBeOn)
    {
        visualBeforeChristmas = getVisual();

        for (int i = getNumVisuals(); --i >= 0;)
            if (renderer.isForChristmas (i))
                renderer.setVisual (i);

        setVisual (getVisual());
    }
    else if (! isAvailable (getVisual()))
    {
        setVisual (visualBeforeChristmas);
    }

    sendChangeMessage();
}

void VisualController::toggleCrt()
{
    renderer.setCrt (! renderer.isCrt());
    settings.setValue (Keys::crt, renderer.isCrt());
    sendChangeMessage();
}

void VisualController::timerCallback()
{
    const AutoChanger::Input input { juce::Time::getMillisecondCounterHiRes() * 0.001, renderer.getBeatCount(),
                                     renderer.isSilent(), track.isEmpty() };

    if (autoChanger.update (input))
        randomise (autoChanger.mode == AutoChanger::Mode::beats ? beatFadeSeconds : Renderer::normalFadeSeconds);
}
