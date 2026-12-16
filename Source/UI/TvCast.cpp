#include "TvCast.h"

#include <windows.h>
#include <shellapi.h>

#include <algorithm>

namespace
{
constexpr juce::uint32 giveUpMilliseconds = 3 * 60 * 1000;
}

TvCast::~TvCast()
{
    stopTimer();
    SetThreadExecutionState (ES_CONTINUOUS);
}

std::vector<TvCast::Screen> TvCast::getScreens()
{
    UINT32 numPaths = 0, numModes = 0;

    if (GetDisplayConfigBufferSizes (QDC_ONLY_ACTIVE_PATHS, &numPaths, &numModes) != ERROR_SUCCESS)
        return {};

    std::vector<DISPLAYCONFIG_PATH_INFO> paths (numPaths);
    std::vector<DISPLAYCONFIG_MODE_INFO> modes (numModes);

    // This fails if the screens have just changed. The next check will work.
    if (QueryDisplayConfig (QDC_ONLY_ACTIVE_PATHS, &numPaths, paths.data(), &numModes, modes.data(), nullptr) != ERROR_SUCCESS)
        return {};

    std::vector<Screen> screens;

    for (UINT32 i = 0; i < numPaths; ++i)
    {
        const auto& target = paths[i].targetInfo;
        DISPLAYCONFIG_SOURCE_DEVICE_NAME name {};
        name.header = { DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof (name), paths[i].sourceInfo.adapterId, paths[i].sourceInfo.id };

        if (DisplayConfigGetDeviceInfo (&name.header) != ERROR_SUCCESS)
            continue;

        Screen screen;
        screen.id = juce::String ((int) target.adapterId.HighPart) + ":" + juce::String ((juce::int64) target.adapterId.LowPart) + ":" + juce::String ((juce::int64) target.id);
        screen.monitor = name.viewGdiDeviceName;
        screen.isWireless = target.outputTechnology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_MIRACAST;
        screens.push_back (screen);
    }

    for (auto& screen : screens)
        screen.isMirrored = std::count_if (screens.begin(), screens.end(), [&] (const Screen& other) { return other.monitor == screen.monitor; }) > 1;

    return screens;
}

void TvCast::toggle()
{
    if (state != State::off)
    {
        if (state == State::showing && fullscreen.isActive())
            fullscreen.toggle();

        setState (State::off);
        return;
    }

    screensBefore.clear();
    auto isConnected = false;

    for (const auto& screen : getScreens())
    {
        screensBefore.insert (screen.id);
        isConnected = isConnected || screen.isWireless;
    }

    startTime = juce::Time::getMillisecondCounter();
    hasExtended = false;
    setState (State::waiting);

    if (isConnected)
        timerCallback();
    else // the same list as Windows+K
        ShellExecuteW (nullptr, L"open", L"ms-settings-connectabledevices:devicediscovery", nullptr, nullptr, SW_SHOWNORMAL);
}

void TvCast::setState (State newState)
{
    state = newState;

    if (state == State::off)
        stopTimer();
    else
        startTimer (1000);

    // If the PC turned its screens off, the TV would disconnect.
    SetThreadExecutionState (state == State::showing ? ES_CONTINUOUS | ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED : ES_CONTINUOUS);

    if (onChange != nullptr)
        onChange();
}

void TvCast::timerCallback()
{
    const auto screens = getScreens();

    if (screens.empty())
        return;

    if (state == State::showing)
    {
        const auto isConnected = std::any_of (screens.begin(), screens.end(), [this] (const Screen& screen) { return screen.id == tv; });

        if (isConnected && fullscreen.isActive())
            return;

        if (fullscreen.isActive())
            fullscreen.toggle();

        setState (State::off);
        return;
    }

    const auto found = std::find_if (screens.begin(), screens.end(), [this] (const Screen& screen)
    {
        return screen.isWireless || screensBefore.count (screen.id) == 0;
    });

    if (found == screens.end())
    {
        if (juce::Time::getMillisecondCounter() - startTime > giveUpMilliseconds)
            setState (State::off);

        return;
    }

    // Windows may mirror the desktop at first. Extending it gives the TV a picture of its own.
    if (found->isMirrored && ! hasExtended)
    {
        hasExtended = true;
        SetDisplayConfig (0, nullptr, 0, nullptr, SDC_APPLY | SDC_TOPOLOGY_EXTEND);
        return; // look again once the screens have settled
    }

    if (fullscreen.coverMonitor (found->monitor))
    {
        tv = found->id;
        setState (State::showing);
    }
}
