#include "Fullscreen.h"

#include <windows.h>

#include <algorithm>
#include <vector>

struct Fullscreen::SavedState
{
    LONG_PTR style = 0;
    WINDOWPLACEMENT placement { sizeof (WINDOWPLACEMENT), 0, 0, {}, {}, {} };
};

namespace
{
RECT getMonitorArea (HMONITOR monitor)
{
    MONITORINFO info {};
    info.cbSize = sizeof (info);
    GetMonitorInfoW (monitor, &info);
    return info.rcMonitor;
}

std::vector<HMONITOR> getMonitors()
{
    std::vector<HMONITOR> monitors;

    EnumDisplayMonitors (nullptr, nullptr, [] (HMONITOR monitor, HDC, LPRECT, LPARAM list) -> BOOL
    {
        reinterpret_cast<std::vector<HMONITOR>*> (list)->push_back (monitor);
        return TRUE;
    }, reinterpret_cast<LPARAM> (&monitors));

    return monitors;
}

void cover (HWND handle, const RECT& area)
{
    SetWindowPos (handle, HWND_TOP, area.left, area.top, area.right - area.left, area.bottom - area.top,
                  SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
}
} // namespace

Fullscreen::Fullscreen (juce::Component& windowToControl) : window (windowToControl) {}
Fullscreen::~Fullscreen() = default;

bool Fullscreen::isActive() const noexcept { return saved != nullptr; }
void* Fullscreen::getHandle() const        { return window.getWindowHandle(); }

void Fullscreen::toggle()
{
    const auto handle = (HWND) getHandle();

    if (handle == nullptr)
        return;

    if (saved != nullptr)
    {
        const auto state = std::move (saved);
        SetWindowLongPtrW (handle, GWL_STYLE, state->style);
        SetWindowPlacement (handle, &state->placement);
        SetWindowPos (handle, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        return;
    }

    saved = std::make_unique<SavedState>();
    saved->style = GetWindowLongPtrW (handle, GWL_STYLE);
    GetWindowPlacement (handle, &saved->placement);

    SetWindowLongPtrW (handle, GWL_STYLE, saved->style & ~(LONG_PTR) (WS_OVERLAPPEDWINDOW));
    cover (handle, getMonitorArea (MonitorFromWindow (handle, MONITOR_DEFAULTTONEAREST)));
}

void Fullscreen::moveToNextMonitor()
{
    const auto handle = (HWND) getHandle();
    const auto monitors = getMonitors();

    if (handle == nullptr || monitors.size() < 2)
        return;

    const auto current = std::find (monitors.begin(), monitors.end(), MonitorFromWindow (handle, MONITOR_DEFAULTTONEAREST));
    const auto index = current == monitors.end() ? 0 : (size_t) std::distance (monitors.begin(), current);
    const auto area = getMonitorArea (monitors[(index + 1) % monitors.size()]);

    if (saved != nullptr)
    {
        cover (handle, area);
        return;
    }

    ShowWindow (handle, SW_RESTORE);

    RECT bounds {};
    GetWindowRect (handle, &bounds);
    const auto width = std::min (bounds.right - bounds.left, area.right - area.left);
    const auto height = std::min (bounds.bottom - bounds.top, area.bottom - area.top);
    SetWindowPos (handle, nullptr, (area.left + area.right - width) / 2, (area.top + area.bottom - height) / 2, width, height, SWP_NOZORDER);
}

bool Fullscreen::coverMonitor (const juce::String& name)
{
    const auto handle = (HWND) getHandle();

    for (auto* monitor : getMonitors())
    {
        MONITORINFOEXW info {};
        info.cbSize = sizeof (info);

        if (handle == nullptr || ! GetMonitorInfoW (monitor, &info) || name != juce::String (info.szDevice))
            continue;

        if (saved == nullptr)
            toggle();

        cover (handle, info.rcMonitor);
        SetForegroundWindow (handle); // so that the keyboard shortcuts work
        return true;
    }

    return false;
}
