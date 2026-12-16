#pragma once

#include "Fullscreen.h"

#include <juce_events/juce_events.h>

#include <functional>
#include <set>

/** Shows the window on a TV, using the wireless display support (Miracast) in Windows.

    Windows does the connecting. This opens its list of TVs, waits for one to connect,
    then covers it with the window. If the TV disconnects, the window goes back.
*/
class TvCast final : private juce::Timer
{
public:
    explicit TvCast (Fullscreen& fullscreenToUse) : fullscreen (fullscreenToUse) {}
    ~TvCast() override;

    /** Starts, or if it has started, takes the window back off the TV. */
    void toggle();
    bool isActive() const noexcept { return state != State::off; }

    /** Called when it starts or stops, or the window moves. */
    std::function<void()> onChange;

    /** A screen that Windows is showing something on. */
    struct Screen
    {
        juce::String id, monitor; // the monitor is a name such as \\.\DISPLAY1
        bool isWireless = false;
        bool isMirrored = false;  // shows the same picture as another screen
    };

    static std::vector<Screen> getScreens();

private:
    enum class State { off, waiting, showing };

    void timerCallback() override;
    void setState (State);

    Fullscreen& fullscreen;
    State state = State::off;
    std::set<juce::String> screensBefore; // so that a new one can be recognised
    juce::String tv;
    juce::uint32 startTime = 0;
    bool hasExtended = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TvCast)
};
