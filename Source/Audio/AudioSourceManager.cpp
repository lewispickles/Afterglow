#include "AudioSourceManager.h"

namespace
{
namespace Keys
{
constexpr auto source = "source";
constexpr auto loopbackDevice = "loopbackDevice";
constexpr auto inputDevice = "inputDevice";
constexpr auto inputFirstChannel = "inputFirstChannel";
constexpr auto inputNumChannels = "inputNumChannels";
constexpr auto dawInput = "dawInput";
constexpr auto dawFirstChannel = "dawFirstChannel";
constexpr auto dawNumChannels = "dawNumChannels";
constexpr auto outputDevice = "outputDevice";
constexpr auto volume = "volume";
constexpr auto shuffle = "shuffle";
constexpr auto repeat = "repeat";
}

/** Whether a device or channel is probably a copy of what the interface is playing. */
bool soundsLikeLoopback (const juce::String& name)
{
    for (const auto* word : { "loopback", "loop back", "monitor", "stream mix", "what u hear", "stereo mix" })
        if (name.containsIgnoreCase (word))
            return true;

    return false;
}

// Squared, because perceived loudness isn't linear with gain.
float toGain (float volume) { return volume * volume; }
} // namespace

AudioSourceManager::AudioSourceManager (juce::PropertiesFile& settingsToUse)
    : settings (settingsToUse)
{
    source = (Source) juce::jlimit (0, 3, settings.getIntValue (Keys::source, (int) Source::systemAudio));
    loopbackDevice = settings.getValue (Keys::loopbackDevice);
    volume = juce::jlimit (0.0f, 1.0f, (float) settings.getDoubleValue (Keys::volume, 0.8));

    const auto restoreChannels = [this] (InputCapture& capture, const char* firstKey, const char* countKey)
    {
        capture.endpoint.setChannels (juce::jmax (0, settings.getIntValue (firstKey, 0)), juce::jlimit (1, 2, settings.getIntValue (countKey, 2)));
    };

    dawInput = settings.getValue (Keys::dawInput);
    restoreChannels (dawCapture, Keys::dawFirstChannel, Keys::dawNumChannels);
    restoreChannels (inputCapture, Keys::inputFirstChannel, Keys::inputNumChannels);
    inputCapture.endpoint.setDevice (settings.getValue (Keys::inputDevice));
    player.endpoint.setDevice (settings.getValue (Keys::outputDevice));
    player.engine.setVolume (toGain (volume));
    playlist.setShuffle (settings.getBoolValue (Keys::shuffle));
    playlist.setRepeat ((Playlist::Repeat) juce::jlimit (0, 2, settings.getIntValue (Keys::repeat)));

    inputCapture.endpoint.onChange = dawCapture.endpoint.onChange = player.endpoint.onChange = [this] { sendChangeMessage(); };

    startSource();
    startTimerHz (20);
}

AudioSourceManager::~AudioSourceManager()
{
    stopTimer();
    background.removeAllJobs (true, 10000);
    currentInfoReader.removeAllJobs (true, 10000);
    stopSource();
}

void AudioSourceManager::setSource (Source newSource)
{
    if (source == newSource)
        return;

    stopSource();
    source = newSource;
    startSource();
    settings.setValue (Keys::source, (int) source);
    sendChangeMessage();
}

void AudioSourceManager::startSource()
{
    switch (source)
    {
        case Source::systemAudio: loopback.start (loopbackDevice); break;
        case Source::input:       inputCapture.endpoint.open(); break;
        case Source::files:       player.endpoint.open(); break;
        case Source::daw:         startDaw(); break;
    }
}

void AudioSourceManager::stopSource()
{
    player.engine.setPlaying (false);
    loopback.stop();
    inputCapture.endpoint.close();
    dawCapture.endpoint.close();
    linkCapture.stop();
    player.endpoint.close();
}

juce::String AudioSourceManager::getStatus() const
{
    switch (source)
    {
        case Source::systemAudio: return loopback.getStatus();
        case Source::input:       return inputCapture.endpoint.getStatus();
        case Source::files:       return playbackError.isNotEmpty() ? playbackError : player.endpoint.getStatus();
        case Source::daw:         return dawInput == linkPlugin ? linkCapture.getStatus() : dawCapture.endpoint.getStatus();
    }

    return {};
}

juce::StringArray AudioSourceManager::getDawInputs()
{
    juce::StringArray likely { linkPlugin }, others;

    // An ASIO driver is never the first choice, because some only work with one app at a time,
    // and opening it could silence the DAW.
    for (const auto& name : dawCapture.endpoint.getDeviceNames())
        if (soundsLikeLoopback (name) && ! name.startsWith (AudioEndpoint::asioPrefix))
            likely.insert (likely.size() - 1, name);
        else
            others.add (name);

    likely.addArray (others);
    return likely;
}

void AudioSourceManager::setDawInput (const juce::String& name)
{
    stopSource();
    dawInput = name;
    settings.setValue (Keys::dawInput, name);
    dawCapture.endpoint.setChannels (0, 2);
    startSource();

    // ASIO drivers have all of an interface's inputs in one device, so look for the loopback.
    const auto channels = dawCapture.endpoint.getChannelNames();
    int first = 0;

    while (first < channels.size() && ! soundsLikeLoopback (channels[first]))
        ++first;

    setInputChannels (first < channels.size() - 1 ? first : 0, 2);
}

void AudioSourceManager::startDaw()
{
    if (dawInput.isEmpty())
        dawInput = getDawInputs()[0];

    if (dawInput != linkPlugin)
    {
        dawCapture.endpoint.setDevice (dawInput);
        dawCapture.endpoint.open();
    }
    else
    {
        linkCapture.start();
    }
}

void AudioSourceManager::setLoopbackDevice (const juce::String& id)
{
    loopbackDevice = id;
    settings.setValue (Keys::loopbackDevice, id);

    if (source == Source::systemAudio)
        loopback.start (id);

    sendChangeMessage();
}

void AudioSourceManager::setInputDevice (const juce::String& name)
{
    settings.setValue (Keys::inputDevice, name);
    saveInputChannels (0, 2);
    inputCapture.endpoint.setDeviceAndChannels (name, 0, 2);
    sendChangeMessage();
}

void AudioSourceManager::setInputChannels (int first, int count)
{
    saveInputChannels (first, count);
    getInput().setChannels (first, count);
    sendChangeMessage();
}

void AudioSourceManager::saveInputChannels (int first, int count)
{
    const auto isDaw = source == Source::daw;
    settings.setValue (isDaw ? Keys::dawFirstChannel : Keys::inputFirstChannel, first);
    settings.setValue (isDaw ? Keys::dawNumChannels : Keys::inputNumChannels, count);
}

void AudioSourceManager::setOutputDevice (const juce::String& name)
{
    settings.setValue (Keys::outputDevice, name);
    player.endpoint.setDevice (name);
    sendChangeMessage();
}

void AudioSourceManager::addFiles (const juce::Array<juce::File>& items, bool playImmediately)
{
    background.addJob ([items, playImmediately, weakThis = juce::WeakReference (this)]
    {
        const auto files = AudioFiles::findIn (items);

        juce::MessageManager::callAsync ([files, playImmediately, weakThis]
        {
            auto* self = weakThis.get();

            if (self == nullptr)
                return;

            if (files.isEmpty())
            {
                self->playbackError = "No supported music files found";
                self->sendChangeMessage();
                return;
            }

            const auto first = self->playlist.add (files);

            for (const auto& file : files)
                self->requestInfo (file, false);

            if (playImmediately)
                self->playTrack (first);

            self->sendChangeMessage();
        });
    });
}

void AudioSourceManager::removeTrack (int index)
{
    const auto wasCurrent = index == playlist.getCurrent();
    const auto wasPlaying = isPlaying();
    playlist.remove (index);

    if (wasCurrent)
    {
        if (const auto nextIndex = wasPlaying ? playlist.next (false) : -1; nextIndex >= 0)
            loadTrack (nextIndex);
        else
            unloadTrack();
    }

    sendChangeMessage();
}

void AudioSourceManager::clearPlaylist()
{
    playlist.clear();
    trackNames.clear();
    unloadTrack();
    sendChangeMessage();
}

void AudioSourceManager::playTrack (int index)
{
    if (! juce::isPositiveAndBelow (index, playlist.size()))
        return;

    setSource (Source::files);
    playlist.setCurrent (index);
    loadTrack (index);
}

void AudioSourceManager::togglePlay()
{
    if (source != Source::files)
        return;

    if (isPlaying())
        player.engine.setPlaying (false);
    else if (getLength() > 0.0)
        player.engine.setPlaying (true);
    else if (const auto index = playlist.next (false); index >= 0)
        loadTrack (index);

    sendChangeMessage();
}

void AudioSourceManager::next()
{
    if (source != Source::files)
        return;

    if (const auto index = playlist.next (false); index >= 0)
        loadTrack (index);
}

void AudioSourceManager::previous()
{
    if (source != Source::files)
        return;

    // Like most players, go back to the start of the track first.
    if (getPosition() > 3.0)
        seek (0.0);
    else if (const auto index = playlist.previous(); index >= 0)
        loadTrack (index);
}

void AudioSourceManager::loadTrack (int index)
{
    juce::StringArray failed;

    // Stop after one pass, in case repeat is on and no file works.
    for (int attempts = playlist.size(); index >= 0 && attempts > 0; --attempts)
    {
        const auto file = playlist.getFile (index);

        if (auto reader = AudioFiles::createReader (file))
        {
            player.engine.load (std::move (reader));
            player.engine.setPlaying (true);

            currentInfo = {};
            currentInfo.title = getTrackName (index);
            requestInfo (file, true);
            break;
        }

        failed.add (file.getFileName());

        // With repeat-one, next (true) would return the same broken file again.
        index = playlist.next (false);

        if (index < 0)
            unloadTrack();
    }

    if (failed.size() == playlist.size())
        unloadTrack();

    playbackError = failed.isEmpty() ? juce::String() : "Can't play " + failed.joinIntoString (", ");
    sendChangeMessage();
}

void AudioSourceManager::unloadTrack()
{
    player.engine.setPlaying (false);
    player.engine.load (nullptr);
    currentInfo = {};
}

void AudioSourceManager::requestInfo (const juce::File& file, bool isCurrent)
{
    (isCurrent ? currentInfoReader : background).addJob ([file, isCurrent, weakThis = juce::WeakReference (this)]
    {
        const auto info = AudioFiles::readInfo (file, isCurrent);

        juce::MessageManager::callAsync ([file, isCurrent, info, weakThis]
        {
            auto* self = weakThis.get();

            if (self == nullptr)
                return;

            self->trackNames[file.getFullPathName()] = info.artist.isEmpty() ? info.title : info.artist + " - " + info.title;

            // The track may have changed while its tags were being read.
            if (const auto current = self->playlist.getCurrent(); isCurrent && current >= 0 && self->playlist.getFile (current) == file)
                self->currentInfo = info;

            self->sendChangeMessage();
        });
    });
}

juce::String AudioSourceManager::getTrackName (int index) const
{
    const auto& file = playlist.getFile (index);
    const auto found = trackNames.find (file.getFullPathName());
    return found != trackNames.end() ? found->second : file.getFileNameWithoutExtension();
}

void AudioSourceManager::setVolume (float newVolume)
{
    volume = juce::jlimit (0.0f, 1.0f, newVolume);
    player.engine.setVolume (toGain (volume));
    settings.setValue (Keys::volume, volume);
}

void AudioSourceManager::setShuffle (bool shouldShuffle)
{
    playlist.setShuffle (shouldShuffle);
    settings.setValue (Keys::shuffle, shouldShuffle);
    sendChangeMessage();
}

void AudioSourceManager::setRepeat (Playlist::Repeat newRepeat)
{
    playlist.setRepeat (newRepeat);
    settings.setValue (Keys::repeat, (int) newRepeat);
    sendChangeMessage();
}

void AudioSourceManager::timerCallback()
{
    if (! isPlaying() || ! player.engine.hasFinished())
        return;

    if (const auto index = playlist.next (true); index >= 0)
    {
        loadTrack (index);
        return;
    }

    // The end of the playlist. Rewind, so that Play starts the last track again.
    player.engine.setPlaying (false);
    player.engine.seek (0.0);
    sendChangeMessage();
}
