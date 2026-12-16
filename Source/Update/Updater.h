#pragma once

#include "Release.h"

#include <juce_data_structures/juce_data_structures.h>

/** Looks for new versions on GitHub, downloads them in the background, and installs them
    when the app closes. Sends a change message when its state changes.
*/
class Updater final : public juce::ChangeBroadcaster,
                      private juce::Thread
{
public:
    enum class State
    {
        idle,           // hasn't looked yet
        upToDate,
        downloading,
        ready,          // will be installed when the app closes
        manual,         // there is a new version, but this copy wasn't installed by the installer
        failed
    };

    explicit Updater (juce::PropertiesFile&);
    ~Updater() override;

    /** Looks shortly after launch and then every few hours. */
    void setAutomatic (bool);
    bool isAutomatic() const noexcept { return automatic; }

    State getState() const;

    /** The version that is being downloaded or is ready. */
    juce::String getNewVersion() const;

    /** Opens the page where people can download the app themselves. */
    static void openDownloadPage();

    /** Makes installWhenClosing() go ahead and then start the app again. */
    void requestRestart() noexcept { restartRequested = true; }

    /** Call once everything else has shut down. The app must then quit straight away,
        because the installer waits for it.
    */
    void installWhenClosing();

private:
    void run() override;
    void check();

    /** Returns false if it fails or the app is closing. */
    bool download (const juce::String& url, juce::OutputStream&, juce::int64 maxBytes);
    bool isFileGenuine() const;
    void setState (State, const Release& = {});

    juce::PropertiesFile& settings;
    std::atomic<bool> automatic { true };
    bool restartRequested = false;

    juce::CriticalSection lock; // for everything below
    State state = State::idle;
    Release release;
    juce::WebInputStream* stream = nullptr; // set while in use, so that closing can cancel it

    const juce::File folder, installer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Updater)
};
