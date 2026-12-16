#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

#include <functional>

/** Keeps one chosen input or output device open.

    With no device chosen it follows the Windows default. If the chosen device is
    unplugged it waits for it to return instead of switching to another one.
    Use only on the message thread.
*/
class AudioEndpoint final : private juce::ChangeListener
{
public:
    enum class Direction { input, output };

    AudioEndpoint (Direction, juce::AudioIODeviceCallback&);
    ~AudioEndpoint() override;

    juce::StringArray getDeviceNames();

    /** An empty name means the Windows default device. */
    void setDevice (const juce::String& name);
    const juce::String& getDevice() const noexcept { return chosenDevice; }

    /** Chooses which channels to use. Ignored if the device doesn't have them. */
    void setChannels (int first, int count);
    void setDeviceAndChannels (const juce::String& name, int first, int count);

    int getFirstChannel() const noexcept { return firstChannel; }
    int getNumChannels() const noexcept  { return numChannels; }

    /** The channels of the open device, or 0 if none is open. */
    int getNumChannelsAvailable() const;

    void open();
    void close();

    const juce::String& getStatus() const noexcept { return status; }

    /** Called when the list of devices or the status changes. */
    std::function<void()> onChange;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void update (bool forceReopen);
    juce::String getOpenDeviceName() const;

    const Direction direction;
    juce::AudioIODeviceCallback& callback;
    juce::AudioDeviceManager manager;
    juce::String chosenDevice, status;
    juce::StringArray knownDevices;
    int firstChannel = 0, numChannels = 2;
    bool shouldBeOpen = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioEndpoint)
};
