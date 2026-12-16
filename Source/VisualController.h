#pragma once

#include "AutoChanger.h"
#include "Render/Renderer.h"

#include <juce_data_structures/juce_data_structures.h>

/** Chooses what the renderer shows, and remembers the choices in the settings file.
    Sends a change message whenever anything the controls show has changed.
    Use only on the message thread.
*/
class VisualController final : public juce::ChangeBroadcaster,
                               private juce::Timer
{
public:
    VisualController (Renderer&, juce::PropertiesFile&);

    int getNumVisuals() const noexcept                  { return renderer.getNumVisuals(); }
    const juce::String& getVisualName (int index) const { return renderer.getVisualName (index); }
    int getVisual() const noexcept                      { return renderer.getVisual(); }
    void setVisual (int index);

    /** The palette and tuning belong to the current visual. */
    int getPalette() const noexcept                     { return renderer.getPalette (getVisual()); }
    void setPalette (int index);
    float getTuning (Tuning tuning) const noexcept      { return renderer.getTuning (getVisual(), tuning); }
    void setTuning (Tuning, float);
    void resetTuning();

    /** Moves through the visuals or palettes, wrapping at each end. */
    void stepVisual (int amount);
    void stepPalette (int amount);

    /** Picks a different visual and a random palette for it. */
    void randomise()                                    { randomise (Renderer::normalFadeSeconds); }

    bool isFavourite (int visual) const                 { return favourites[(size_t) visual]; }
    void toggleFavourite();

    /** Makes Random and Auto choose only from the favourites, if there are any. */
    void setFavouritesOnly (bool);
    bool isFavouritesOnly() const noexcept              { return favouritesOnly; }

    void setAutoChange (bool);
    bool isAutoChange() const noexcept                  { return isTimerRunning(); }
    void setAutoMode (AutoChanger::Mode);
    AutoChanger::Mode getAutoMode() const noexcept      { return autoChanger.mode; }
    void setBeatsPerChange (int);
    int getBeatsPerChange() const noexcept              { return autoChanger.beatsPerChange; }

    /** Call with the file being played, or an empty string for live audio, where a new
        track is recognised by the silence before it.
    */
    void setTrack (const juce::String& path);

    /** Adds the Christmas visuals, decorates the others, and turns the palettes festive. */
    void setChristmas (bool);
    bool isChristmas() const noexcept                   { return renderer.isChristmas(); }

    /** The Christmas visuals are only available in Christmas mode. */
    bool isAvailable (int visual) const                 { return isChristmas() || ! renderer.isForChristmas (visual); }

    void toggleCrt();
    bool isCrt() const noexcept                         { return renderer.isCrt(); }

private:
    void timerCallback() override;
    void randomise (float fadeSeconds);
    void showVisual (int index, float fadeSeconds);
    juce::String getKey (const juce::String& name, int visual) const { return name + "." + getVisualName (visual); }

    Renderer& renderer;
    juce::PropertiesFile& settings;
    AutoChanger autoChanger;
    std::vector<bool> favourites;
    bool favouritesOnly = false;
    juce::String track;
    int visualBeforeChristmas = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VisualController)
};
