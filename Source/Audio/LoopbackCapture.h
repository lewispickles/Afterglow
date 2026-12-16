#pragma once

#include "SignalTap.h"

#include <juce_core/juce_core.h>

#include <vector>

/** Captures whatever is playing on an output device, using WASAPI loopback.

    With no device chosen it follows the Windows default, including when that changes.
    If the device disappears it keeps retrying until the device returns.

    Windows sends nothing at all while the device is idle, so the tap simply
    receives no samples then.
*/
class LoopbackCapture final : private juce::Thread
{
public:
    struct Device
    {
        juce::String id, name;
    };

    explicit LoopbackCapture (SignalTap&);
    ~LoopbackCapture() override;

    static std::vector<Device> getDevices();

    /** An empty ID means the Windows default device. */
    void start (const juce::String& deviceId);
    void stop();

    juce::String getStatus() const;

private:
    void run() override;

    /** Captures until asked to stop, the default device changes, or something fails.
        Returns an error message, or an empty string.
    */
    juce::String capture();
    void setStatus (const juce::String&);

    SignalTap& tap;
    juce::String deviceId;

    juce::CriticalSection statusLock;
    juce::String status;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoopbackCapture)
};
