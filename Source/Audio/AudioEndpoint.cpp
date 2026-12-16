#include "AudioEndpoint.h"

AudioEndpoint::AudioEndpoint (Direction directionToUse, juce::AudioIODeviceCallback& callbackToUse)
    : direction (directionToUse), callback (callbackToUse)
{
    manager.addAudioCallback (&callback);
    manager.addChangeListener (this);
}

AudioEndpoint::~AudioEndpoint()
{
    manager.removeChangeListener (this);
    manager.removeAudioCallback (&callback);
    manager.closeAudioDevice();
}

juce::StringArray AudioEndpoint::getDeviceNames()
{
    // The first type is Windows Audio in shared mode, which lists the default device first.
    if (auto* type = manager.getAvailableDeviceTypes().getFirst())
        return type->getDeviceNames (direction == Direction::input);

    return {};
}

void AudioEndpoint::setDevice (const juce::String& name)
{
    chosenDevice = name;
    update (true);
}

void AudioEndpoint::setChannels (int first, int count)
{
    firstChannel = first;
    numChannels = count;
    update (true);
}

void AudioEndpoint::setDeviceAndChannels (const juce::String& name, int first, int count)
{
    chosenDevice = name;
    setChannels (first, count);
}

int AudioEndpoint::getNumChannelsAvailable() const
{
    if (auto* device = manager.getCurrentAudioDevice())
        return direction == Direction::input ? device->getInputChannelNames().size()
                                             : device->getOutputChannelNames().size();

    return 0;
}

void AudioEndpoint::open()
{
    shouldBeOpen = true;
    update (false);
}

void AudioEndpoint::close()
{
    shouldBeOpen = false;
    update (false);
}

juce::String AudioEndpoint::getOpenDeviceName() const
{
    if (manager.getCurrentAudioDevice() == nullptr)
        return {};

    const auto setup = manager.getAudioDeviceSetup();
    return direction == Direction::input ? setup.inputDeviceName : setup.outputDeviceName;
}

void AudioEndpoint::update (bool forceReopen)
{
    if (! shouldBeOpen)
    {
        manager.closeAudioDevice();
        status.clear();
        return;
    }

    const auto isInput = direction == Direction::input;
    const auto names = getDeviceNames();
    const auto target = chosenDevice.isEmpty() ? names[0] : chosenDevice;

    if (! names.contains (target) || target.isEmpty())
    {
        manager.closeAudioDevice();
        status = target.isEmpty() ? (isInput ? "No input device found" : "No output device found")
                                  : target + " is not connected";
        return;
    }

    if (! forceReopen && getOpenDeviceName() == target)
        return;

    const auto openWithChannels = [&] (int first, int count)
    {
        juce::AudioDeviceManager::AudioDeviceSetup setup;
        (isInput ? setup.inputDeviceName : setup.outputDeviceName) = target;
        setup.useDefaultInputChannels = setup.useDefaultOutputChannels = false;
        (isInput ? setup.inputChannels : setup.outputChannels).setRange (first, count, true);

        return manager.initialise (isInput ? 2 : 0, isInput ? 0 : 2, nullptr, false, {}, &setup);
    };

    manager.closeAudioDevice();
    auto error = openWithChannels (firstChannel, numChannels);

    // A saved channel choice may not exist on this device.
    if (firstChannel > 0 && firstChannel + numChannels > getNumChannelsAvailable())
    {
        firstChannel = 0;
        numChannels = 2;
        error = openWithChannels (firstChannel, numChannels);
    }

    if (auto* device = manager.getCurrentAudioDevice(); device != nullptr && error.isEmpty())
        status = target + " at " + juce::String ((int) device->getCurrentSampleRate()) + " Hz";
    else
        status = "Can't open " + target + (error.isNotEmpty() ? ": " + error : juce::String());
}

void AudioEndpoint::changeListenerCallback (juce::ChangeBroadcaster*)
{
    // Our own opening and closing also sends these messages. Reacting only to a changed
    // list stops a device that can't be opened from being retried in an endless loop.
    // The default device is listed first, so a new default counts as a change.
    if (const auto names = getDeviceNames(); names != knownDevices)
    {
        knownDevices = names;
        update (false);
    }

    if (onChange != nullptr)
        onChange();
}
