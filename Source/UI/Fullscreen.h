#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

/** Makes a window cover a whole monitor, with no title bar or taskbar.

    It changes the existing window instead of replacing it, so the OpenGL context and
    the running visual carry on without interruption.
*/
class Fullscreen
{
public:
    explicit Fullscreen (juce::Component& window);
    ~Fullscreen();

    void toggle();
    bool isActive() const noexcept;

    /** Moves to the next monitor, whether or not the window is fullscreen. */
    void moveToNextMonitor();

    /** Goes fullscreen on a monitor with a name such as \\.\DISPLAY1. Returns false if it isn't there. */
    bool coverMonitor (const juce::String& name);

private:
    struct SavedState;

    void* getHandle() const;

    juce::Component& window;
    std::unique_ptr<SavedState> saved; // set while fullscreen

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Fullscreen)
};
