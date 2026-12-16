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
    closeDevice();
    manager.removeAudioCallback (&callback);
}

juce::StringArray AudioEndpoint::getDeviceNames()
{
    // The first type is Windows Audio in shared mode, which lists the default device first.
    juce::StringArray names;

    if (auto* type = manager.getAvailableDeviceTypes().getFirst())
        names = type->getDeviceNames (direction == Direction::input);

    if (auto* asio = direction == Direction::input ? findAsio() : nullptr)
        for (const auto& driver : asio->getDeviceNames())
            names.add (asioPrefix + driver);

    return names;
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

juce::AudioIODeviceType* AudioEndpoint::findAsio()
{
    for (auto* type : manager.getAvailableDeviceTypes())
        if (type->getTypeName() == "ASIO")
            return type;

    return nullptr;
}

juce::AudioIODevice* AudioEndpoint::getOpenDevice() const
{
    return asioDevice != nullptr ? asioDevice.get() : manager.getCurrentAudioDevice();
}

void AudioEndpoint::closeDevice()
{
    asioDevice.reset();
    manager.closeAudioDevice();
}

juce::String AudioEndpoint::openAsio (const juce::String& driver)
{
    asioDevice.reset (findAsio()->createDevice ({}, driver));

    if (asioDevice == nullptr)
        return "the driver didn't start";

    if (asioDevice->getLastError().isNotEmpty())
        return asioDevice->getLastError();

    const auto numAvailable = asioDevice->getInputChannelNames().size();

    if (numAvailable == 0)
        return "it has no inputs";

    if (firstChannel + numChannels > numAvailable)
    {
        firstChannel = 0;
        numChannels = juce::jmin (2, numAvailable);
    }

    // A DAW may be using the driver too, so keep to its sample rate and buffer size.
    const auto rates = asioDevice->getAvailableSampleRates();
    auto rate = asioDevice->getCurrentSampleRate();

    if (rate <= 0.0)
        rate = rates.contains (48000.0) ? 48000.0 : rates[0];

    juce::BigInteger inputs;
    inputs.setRange (firstChannel, numChannels, true);

    if (const auto error = asioDevice->open (inputs, {}, rate, asioDevice->getDefaultBufferSize()); error.isNotEmpty())
        return error;

    asioDevice->start (&callback);
    return asioDevice->isPlaying() ? juce::String() : "the driver didn't start";
}

juce::StringArray AudioEndpoint::getChannelNames() const
{
    if (auto* device = getOpenDevice())
        return direction == Direction::input ? device->getInputChannelNames() : device->getOutputChannelNames();

    return {};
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
    if (asioDevice != nullptr)
        return asioPrefix + asioDevice->getName();

    if (manager.getCurrentAudioDevice() == nullptr)
        return {};

    const auto setup = manager.getAudioDeviceSetup();
    return direction == Direction::input ? setup.inputDeviceName : setup.outputDeviceName;
}

void AudioEndpoint::update (bool forceReopen)
{
    if (! shouldBeOpen)
    {
        closeDevice();
        status.clear();
        return;
    }

    const auto isInput = direction == Direction::input;
    const auto names = getDeviceNames();
    const auto target = chosenDevice.isEmpty() ? names[0] : chosenDevice;

    if (! names.contains (target) || target.isEmpty())
    {
        closeDevice();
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

    closeDevice();
    const auto isAsio = isInput && target.startsWith (asioPrefix);
    auto error = isAsio ? openAsio (target.fromFirstOccurrenceOf (asioPrefix, false, false))
                        : openWithChannels (firstChannel, numChannels);

    // A saved channel choice may not exist on this device.
    if (! isAsio && firstChannel > 0 && firstChannel + numChannels > getNumChannelsAvailable())
    {
        firstChannel = 0;
        numChannels = 2;
        error = openWithChannels (firstChannel, numChannels);
    }

    if (auto* device = getOpenDevice(); device != nullptr && error.isEmpty())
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
