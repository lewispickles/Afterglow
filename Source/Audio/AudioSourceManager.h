#pragma once

#include "AudioFiles.h"
#include "FilePlayer.h"
#include "InputCapture.h"
#include "LinkCapture.h"
#include "LoopbackCapture.h"
#include "Playlist.h"

#include <juce_data_structures/juce_data_structures.h>

#include <map>

/** Owns the audio sources and makes sure only one feeds the visuals at a time.

    Remembers the source, devices and playback options in the settings file.
    Sends a change message when anything the UI shows has changed, apart from the
    playback position and levels, which the UI polls. Use only on the message thread.
*/
class AudioSourceManager final : public juce::ChangeBroadcaster,
                                 private juce::Timer
{
public:
    /** Saved as numbers. A DAW is heard through the Link plug-in, because Windows can't hear one that uses ASIO. */
    enum class Source { systemAudio, input, files, daw };

    explicit AudioSourceManager (juce::PropertiesFile&);
    ~AudioSourceManager() override;

    void setSource (Source);
    Source getSource() const noexcept { return source; }

    /** Describes what the current source is doing, or what is wrong with it. */
    juce::String getStatus() const;

    SignalTap& getTap() noexcept { return tap; }

    // System audio. An empty ID means the Windows default device.
    void setLoopbackDevice (const juce::String& id);
    const juce::String& getLoopbackDevice() const noexcept { return loopbackDevice; }

    // Inputs. An empty name means the Windows default device.
    void setInputDevice (const juce::String& name);
    AudioEndpoint& getInput() noexcept        { return inputCapture.endpoint; }
    void setInputChannels (int first, int count);

    // Files.
    void setOutputDevice (const juce::String& name);
    AudioEndpoint& getOutput() noexcept       { return player.endpoint; }

    /** Adds files and folders to the playlist. Folders are searched in the background. */
    void addFiles (const juce::Array<juce::File>&, bool playImmediately);
    void removeTrack (int index);
    void clearPlaylist();

    void playTrack (int index);
    void togglePlay();
    void next();
    void previous();
    void seek (double seconds)                { player.engine.seek (seconds); }

    bool isPlaying() const noexcept           { return player.engine.isPlaying(); }
    double getPosition() const                { return player.engine.getPosition(); }
    double getLength() const                  { return player.engine.getLength(); }

    void setVolume (float);
    float getVolume() const noexcept          { return volume; }
    void setShuffle (bool);
    void setRepeat (Playlist::Repeat);

    const Playlist& getPlaylist() const noexcept { return playlist; }

    /** Artwork is only available for the current track. */
    const TrackInfo& getCurrentTrackInfo() const noexcept { return currentInfo; }
    juce::String getTrackName (int index) const;

private:
    void timerCallback() override;
    void startSource();
    void stopSource();
    void saveInputChannels (int first, int count);

    /** Plays the given track, or the first one after it that works. */
    void loadTrack (int index);
    void unloadTrack();
    void requestInfo (const juce::File&, bool isCurrent);

    juce::PropertiesFile& settings;
    SignalTap tap;
    LoopbackCapture loopback { tap };
    InputCapture inputCapture { tap };
    LinkCapture linkCapture { tap };
    FilePlayer player { tap };

    Source source = Source::systemAudio;
    juce::String loopbackDevice;
    float volume = 0.8f;

    Playlist playlist;
    TrackInfo currentInfo;
    juce::String playbackError;
    std::map<juce::String, juce::String> trackNames; // by full path

    // For searching folders and reading the playlist's tags. The current track has its own
    // thread, so its artwork doesn't wait behind a large folder.
    juce::ThreadPool background { juce::ThreadPoolOptions{}.withThreadName ("File scanner").withNumberOfThreads (1) };
    juce::ThreadPool currentInfoReader { juce::ThreadPoolOptions{}.withThreadName ("Track info").withNumberOfThreads (1) };

    JUCE_DECLARE_WEAK_REFERENCEABLE (AudioSourceManager)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioSourceManager)
};
