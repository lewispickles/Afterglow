#pragma once

#include "Audio/AudioSourceManager.h"
#include "Render/Renderer.h"
#include "UI/SourcePanel.h"
#include "UI/TuningPanel.h"
#include "UI/VisualBar.h"
#include "VisualController.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** Fills the window. The renderer draws underneath and the controls draw on top.
    The controls fade away when the mouse is still.
*/
class MainComponent final : public juce::Component,
                            public juce::FileDragAndDropTarget,
                            private juce::Timer
{
public:
    explicit MainComponent (juce::PropertiesFile& settings);
    ~MainComponent() override;

    /** Adds files and folders to the playlist and plays them. */
    void openFiles (const juce::StringArray& paths);

    // Set by the window, which owns these.
    std::function<void()> onToggleFullscreen, onNextMonitor;
    std::function<bool()> isFullscreen;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override { toggleFullscreen(); }

    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& paths, int, int) override { openFiles (paths); }

private:
    void timerCallback() override;
    void toggleFullscreen();
    void showControls();
    void hideControls();
    void togglePanel (juce::Component&);

    AudioSourceManager audio;
    Analyser analyser { audio.getTap() };
    Renderer renderer { analyser };
    VisualController visualController;

    juce::Component controls; // holds everything that fades
    juce::Label infoLabel;
    SourcePanel sourcePanel { audio };
    TuningPanel tuningPanel { visualController };
    VisualBar visualBar { visualController };

    juce::ImageComponent splash; // the logo, shown briefly at launch
    juce::uint32 launchTime = 0;

    bool controlsShown = true;
    juce::Point<float> lastMousePosition;
    juce::uint32 lastActivity = 0;
    juce::String shownErrors;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
