#pragma once

#include "Audio/AudioSourceManager.h"
#include "LevelMeter.h"
#include "Link/PluginInstaller.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

/** Chooses the audio source and controls file playback. Restyled in step 5. */
class SourcePanel final : public juce::Component,
                          private juce::ChangeListener,
                          private juce::Timer
{
public:
    explicit SourcePanel (AudioSourceManager&);
    ~SourcePanel() override;

    void chooseFiles();
    void chooseFolder();

    /** The panel is taller when it shows the playlist. */
    int getIdealHeight() const;
    std::function<void()> onIdealHeightChange;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;

private:
    /** Files dropped here are queued. Files dropped elsewhere play immediately. */
    class PlaylistBox final : public juce::ListBox,
                              public juce::FileDragAndDropTarget
    {
    public:
        explicit PlaylistBox (AudioSourceManager& managerToUse) : manager (managerToUse) {}
        bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
        void filesDropped (const juce::StringArray& paths, int, int) override;

    private:
        AudioSourceManager& manager;
    };

    class PlaylistModel final : public juce::ListBoxModel
    {
    public:
        explicit PlaylistModel (AudioSourceManager& managerToUse) : manager (managerToUse) {}
        int getNumRows() override { return manager.getPlaylist().size(); }
        void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
        void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override { manager.playTrack (row); }
        void returnKeyPressed (int row) override { manager.playTrack (row); }
        void deleteKeyPressed (int row) override { manager.removeTrack (row); }

    private:
        AudioSourceManager& manager;
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override;
    void refresh();
    void refreshDeviceBox();
    void refreshChannelBox();
    void refreshInstaller();
    bool needsPlugin() const;
    void deviceChosen();
    void channelChosen();
    void chooseWith (const juce::String& title, int browserFlags);

    AudioSourceManager& manager;

    juce::TextButton systemButton { "PC sound" }, dawButton { "Ableton / DAW" }, inputButton { "Mic / line in" }, filesButton { "Music files" };
    juce::Label hintLabel, deviceLabel, statusLabel;
    juce::ComboBox deviceBox, channelBox;
    std::vector<juce::String> deviceIds;                    // by combo box item, the default being empty
    std::vector<std::pair<int, int>> channelChoices;        // first channel and count, by combo box item
    LevelMeter meter;

    juce::TextButton installButton; // for the plug-in
    juce::Label installLabel;
    juce::String installError;

    juce::Component fileControls;
    juce::Label titleLabel, artistLabel, positionLabel, lengthLabel, volumeLabel { {}, "Volume" };
    juce::ImageComponent artwork;
    juce::Slider positionSlider, volumeSlider;
    juce::TextButton previousButton { "Prev" }, playButton { "Play" }, nextButton { "Next" };
    juce::TextButton shuffleButton { "Shuffle" }, repeatButton;
    juce::TextButton openFilesButton { "Open files" }, openFolderButton { "Open folder" }, clearButton { "Clear" };
    PlaylistModel playlistModel { manager };
    PlaylistBox playlistBox { manager };

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SourcePanel)
};
