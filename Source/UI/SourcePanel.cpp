#include "SourcePanel.h"

namespace
{
constexpr int margin = 14;
constexpr int rowHeight = 28;
constexpr int gap = 8;

juce::String formatTime (double seconds)
{
    const auto total = juce::jmax (0, (int) seconds);
    const auto minutes = total / 60;
    const auto paddedSeconds = juce::String (total % 60).paddedLeft ('0', 2);

    return minutes < 60 ? juce::String (minutes) + ":" + paddedSeconds
                        : juce::String (minutes / 60) + ":" + juce::String (minutes % 60).paddedLeft ('0', 2) + ":" + paddedSeconds;
}

juce::Array<juce::File> toFiles (const juce::StringArray& paths)
{
    juce::Array<juce::File> files;

    for (const auto& path : paths)
        files.add (juce::File (path));

    return files;
}
} // namespace

void SourcePanel::PlaylistBox::filesDropped (const juce::StringArray& paths, int, int)
{
    manager.addFiles (toFiles (paths), false);
}

void SourcePanel::PlaylistModel::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (! juce::isPositiveAndBelow (row, getNumRows()))
        return;

    if (selected)
        g.fillAll (juce::Colours::white.withAlpha (0.1f));

    const auto isCurrent = row == manager.getPlaylist().getCurrent();
    g.setColour (isCurrent ? juce::Colour (0xff2de2c5) : juce::Colours::white.withAlpha (0.8f));
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (juce::String (row + 1) + ".  " + manager.getTrackName (row), 8, 0, width - 16, height, juce::Justification::centredLeft);
}

SourcePanel::SourcePanel (AudioSourceManager& managerToUse) : manager (managerToUse)
{
    const auto setUpSourceButton = [this] (juce::TextButton& button, AudioSourceManager::Source source, int edges)
    {
        button.setConnectedEdges (edges);
        button.onClick = [this, source] { manager.setSource (source); };
    };

    setUpSourceButton (systemButton, AudioSourceManager::Source::systemAudio, juce::Button::ConnectedOnRight);
    setUpSourceButton (dawButton, AudioSourceManager::Source::daw, juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    setUpSourceButton (inputButton, AudioSourceManager::Source::input, juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    setUpSourceButton (filesButton, AudioSourceManager::Source::files, juce::Button::ConnectedOnLeft);

    deviceBox.onChange = [this] { deviceChosen(); };
    channelBox.onChange = [this] { channelChosen(); };
    statusLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.65f));
    statusLabel.setMinimumHorizontalScale (0.7f);
    installLabel.setJustificationType (juce::Justification::topLeft);

    for (auto* label : { &hintLabel, &installLabel })
    {
        label->setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.65f));
        label->setFont (juce::FontOptions (13.0f));
    }

    installButton.onClick = [this]
    {
        installButton.setEnabled (false);

        PluginInstaller::install ([safeThis = SafePointer (this)] (const juce::String& error)
        {
            if (safeThis == nullptr)
                return;

            safeThis->installButton.setEnabled (true);
            safeThis->installError = error;
            safeThis->refreshInstaller();
        });
    };

    for (auto* component : std::initializer_list<juce::Component*> { &systemButton, &dawButton, &inputButton, &filesButton, &hintLabel,
                                                                    &installButton, &installLabel, &deviceLabel, &deviceBox,
                                                                    &channelBox, &statusLabel, &meter, &fileControls })
        addAndMakeVisible (component);

    previousButton.onClick = [this] { manager.previous(); };
    playButton.onClick = [this] { manager.togglePlay(); };
    nextButton.onClick = [this] { manager.next(); };
    shuffleButton.onClick = [this] { manager.setShuffle (! manager.getPlaylist().isShuffled()); };
    repeatButton.onClick = [this] { manager.setRepeat ((Playlist::Repeat) (((int) manager.getPlaylist().getRepeat() + 1) % 3)); };
    openFilesButton.onClick = [this] { chooseFiles(); };
    openFolderButton.onClick = [this] { chooseFolder(); };
    clearButton.onClick = [this] { manager.clearPlaylist(); };

    for (auto* slider : { &positionSlider, &volumeSlider })
    {
        slider->setSliderStyle (juce::Slider::LinearHorizontal);
        slider->setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        slider->setRange (0.0, 1.0);
    }

    // Seek when the drag ends, rather than decoding from every point along the way.
    positionSlider.setChangeNotificationOnlyOnRelease (true);
    positionSlider.onValueChange = [this] { manager.seek (positionSlider.getValue() * manager.getLength()); };
    volumeSlider.setValue (manager.getVolume(), juce::dontSendNotification);
    volumeSlider.onValueChange = [this] { manager.setVolume ((float) volumeSlider.getValue()); };

    titleLabel.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    artistLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.65f));
    lengthLabel.setJustificationType (juce::Justification::centredRight);

    playlistBox.setModel (&playlistModel);
    playlistBox.setRowHeight (24);
    playlistBox.setColour (juce::ListBox::backgroundColourId, juce::Colours::black.withAlpha (0.3f));

    for (auto* component : std::initializer_list<juce::Component*> { &artwork, &titleLabel, &artistLabel, &positionSlider, &positionLabel, &lengthLabel,
                                                                    &previousButton, &playButton, &nextButton, &shuffleButton, &repeatButton,
                                                                    &volumeLabel, &volumeSlider, &playlistBox, &openFilesButton, &openFolderButton, &clearButton })
        fileControls.addAndMakeVisible (component);

    for (auto* parent : std::initializer_list<juce::Component*> { this, &fileControls })
    {
        for (auto* child : parent->getChildren())
        {
            // Leave the keyboard to the app's shortcuts. The playlist still takes arrows and Delete.
            if (dynamic_cast<juce::ListBox*> (child) == nullptr)
                child->setWantsKeyboardFocus (false);

            child->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff2de2c5));
            child->setColour (juce::TextButton::textColourOnId, juce::Colour (0xff101218));
        }
    }

    manager.addChangeListener (this);
    refresh();
}

SourcePanel::~SourcePanel()
{
    manager.removeChangeListener (this);
    playlistBox.setModel (nullptr);
}

void SourcePanel::visibilityChanged()
{
    if (isVisible())
    {
        refresh();
        startTimerHz (30);
    }
    else
    {
        stopTimer();
    }
}

int SourcePanel::getIdealHeight() const
{
    switch (manager.getSource())
    {
        case AudioSourceManager::Source::files:  return 648;
        case AudioSourceManager::Source::daw:    return needsPlugin() ? 326 : 270;
        default:                                 return 173;
    }
}

void SourcePanel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xd9101218));
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (bounds, 10.0f, 1.0f);
}

void SourcePanel::resized()
{
    auto area = getLocalBounds().reduced (margin);
    const auto nextRow = [] (juce::Rectangle<int>& from, int height)
    {
        const auto row = from.removeFromTop (height);
        from.removeFromTop (gap);
        return row;
    };

    auto sources = nextRow (area, rowHeight);
    const auto sourceWidth = sources.getWidth() / 4;
    systemButton.setBounds (sources.removeFromLeft (sourceWidth));
    dawButton.setBounds (sources.removeFromLeft (sourceWidth));
    inputButton.setBounds (sources.removeFromLeft (sourceWidth));
    filesButton.setBounds (sources);

    hintLabel.setBounds (nextRow (area, 20));

    auto device = nextRow (area, rowHeight);
    deviceLabel.setBounds (device.removeFromLeft (76));

    if (channelBox.isVisible())
    {
        channelBox.setBounds (device.removeFromRight (104));
        device.removeFromRight (gap);
    }

    deviceBox.setBounds (device);
    statusLabel.setBounds (nextRow (area, 20));
    meter.setBounds (nextRow (area, 17));
    fileControls.setBounds (area);

    auto plugin = area;

    if (installButton.isVisible())
        installButton.setBounds (nextRow (plugin, rowHeight));

    installLabel.setBounds (plugin);

    auto files = fileControls.getLocalBounds();
    auto track = nextRow (files, 64);
    artwork.setBounds (track.removeFromLeft (64));
    track.removeFromLeft (gap);
    titleLabel.setBounds (track.removeFromTop (34));
    artistLabel.setBounds (track.removeFromTop (24));

    auto position = nextRow (files, 22);
    positionLabel.setBounds (position.removeFromLeft (56));
    lengthLabel.setBounds (position.removeFromRight (56));
    positionSlider.setBounds (position);

    const auto layOutEvenly = [] (juce::Rectangle<int> row, std::initializer_list<juce::Component*> components)
    {
        const auto width = (row.getWidth() - gap * ((int) components.size() - 1)) / (int) components.size();

        for (auto* component : components)
        {
            component->setBounds (row.removeFromLeft (width));
            row.removeFromLeft (gap);
        }
    };

    layOutEvenly (nextRow (files, rowHeight), { &previousButton, &playButton, &nextButton, &shuffleButton, &repeatButton });

    auto volumeRow = nextRow (files, 22);
    volumeLabel.setBounds (volumeRow.removeFromLeft (64));
    volumeSlider.setBounds (volumeRow);

    layOutEvenly (files.removeFromBottom (rowHeight), { &openFilesButton, &openFolderButton, &clearButton });
    files.removeFromBottom (gap);
    playlistBox.setBounds (files);
}

void SourcePanel::refresh()
{
    const auto source = manager.getSource();
    const auto isFiles = source == AudioSourceManager::Source::files;
    const auto isDaw = source == AudioSourceManager::Source::daw;

    systemButton.setToggleState (source == AudioSourceManager::Source::systemAudio, juce::dontSendNotification);
    dawButton.setToggleState (isDaw, juce::dontSendNotification);
    inputButton.setToggleState (source == AudioSourceManager::Source::input, juce::dontSendNotification);
    filesButton.setToggleState (isFiles, juce::dontSendNotification);

    deviceLabel.setText (source == AudioSourceManager::Source::systemAudio ? "Listen to" : (isFiles ? "Play on" : (isDaw ? "Through" : "Device")), juce::dontSendNotification);
    channelBox.setVisible (source == AudioSourceManager::Source::input || (isDaw && ! needsPlugin()));
    installButton.setVisible (needsPlugin());
    installLabel.setVisible (isDaw);

    hintLabel.setText ([source]
    {
        switch (source)
        {
            case AudioSourceManager::Source::systemAudio: return "Everything playing on this PC, except apps that use ASIO";
            case AudioSourceManager::Source::daw:         return "What your DAW is playing, even if it uses ASIO";
            case AudioSourceManager::Source::input:       return "Sound coming into a microphone or audio interface";
            case AudioSourceManager::Source::files:       return "Plays your own music";
        }

        return "";
    }(), juce::dontSendNotification);

    if (needsPlugin())
        refreshInstaller();
    else if (isDaw)
        installLabel.setText ("No movement while your DAW plays? Turn on loopback in your interface's own app, such as "
                              "Mix 1/2 for Loopback in PreSonus Universal Control, or try other channels. "
                              "If it has no loopback, choose the plug-in above.", juce::dontSendNotification);

    fileControls.setVisible (isFiles);

    refreshDeviceBox();
    refreshChannelBox();

    const auto& info = manager.getCurrentTrackInfo();
    titleLabel.setText (info.title.isNotEmpty() ? info.title : "Nothing playing", juce::dontSendNotification);
    artistLabel.setText (info.title.isEmpty() ? juce::String ("Open or drop music to start")
                                              : info.artist + (info.artist.isNotEmpty() && info.album.isNotEmpty() ? "  |  " : "") + info.album,
                         juce::dontSendNotification);
    artwork.setImage (info.artwork, juce::RectanglePlacement::centred);

    const auto& playlist = manager.getPlaylist();
    playButton.setButtonText (manager.isPlaying() ? "Pause" : "Play");
    shuffleButton.setToggleState (playlist.isShuffled(), juce::dontSendNotification);
    repeatButton.setToggleState (playlist.getRepeat() != Playlist::Repeat::off, juce::dontSendNotification);
    repeatButton.setButtonText (playlist.getRepeat() == Playlist::Repeat::one ? "Repeat 1" : "Repeat");
    playlistBox.updateContent();
    playlistBox.repaint();

    timerCallback();
    resized();

    if (onIdealHeightChange != nullptr && getHeight() != getIdealHeight())
        onIdealHeightChange();
}

bool SourcePanel::needsPlugin() const
{
    return manager.getSource() == AudioSourceManager::Source::daw && manager.getDawInput() == AudioSourceManager::linkPlugin;
}

void SourcePanel::refreshInstaller()
{
    using State = PluginInstaller::State;
    const auto state = PluginInstaller::getState();

    installButton.setEnabled (state != State::missing);
    installButton.setButtonText (state == State::installed ? "Reinstall the plug-in"
                                                           : (state == State::outdated ? "Update the plug-in" : "Install the plug-in"));

    if (installError.isNotEmpty())
        installLabel.setText (installError, juce::dontSendNotification);
    else if (state == State::missing)
        installLabel.setText ("The plug-in is missing. Reinstall AFTERGLOW to get it.", juce::dontSendNotification);
    else if (state == State::installed)
        installLabel.setText ("In Ableton, turn on VST3 System Folders in Settings > Plug-Ins and rescan. "
                              "Then drag AFTERGLOW Link onto the Main (master) track.", juce::dontSendNotification);
    else
        installLabel.setText ("Adds AFTERGLOW Link to your VST3 folder. Windows will ask for permission.\n\n"
                              "Without the plug-in: choose your interface's loopback input above, or set Ableton's Driver Type "
                              "to MME/DirectX and use PC sound.", juce::dontSendNotification);
}

void SourcePanel::refreshDeviceBox()
{
    juce::StringArray names;
    juce::String chosen;
    deviceIds.clear();

    if (manager.getSource() != AudioSourceManager::Source::daw)
    {
        deviceIds.push_back ({});
        names.add ("Windows default");
    }

    if (manager.getSource() == AudioSourceManager::Source::systemAudio)
    {
        chosen = manager.getLoopbackDevice();

        for (const auto& device : LoopbackCapture::getDevices())
        {
            deviceIds.push_back (device.id);
            names.add (device.name);
        }
    }
    else if (manager.getSource() == AudioSourceManager::Source::daw)
    {
        chosen = manager.getDawInput();
        names = manager.getDawInputs();
        deviceIds.assign (names.begin(), names.end());
    }
    else
    {
        auto& endpoint = manager.getSource() == AudioSourceManager::Source::input ? manager.getInput() : manager.getOutput();
        chosen = endpoint.getDevice();

        for (const auto& name : endpoint.getDeviceNames())
        {
            deviceIds.push_back (name);
            names.add (name);
        }
    }

    auto found = std::find (deviceIds.begin(), deviceIds.end(), chosen);

    if (found == deviceIds.end())
    {
        names.add (manager.getSource() == AudioSourceManager::Source::systemAudio ? juce::String ("Saved device (not connected)")
                                                                                  : chosen + " (not connected)");
        deviceIds.push_back (chosen);
        found = std::prev (deviceIds.end());
    }

    deviceBox.clear (juce::dontSendNotification);

    // Item IDs must not be 0.
    for (int i = 0; i < names.size(); ++i)
        deviceBox.addItem (names[i], i + 1);

    deviceBox.setSelectedId ((int) std::distance (deviceIds.begin(), found) + 1, juce::dontSendNotification);
}

void SourcePanel::refreshChannelBox()
{
    channelChoices.clear();
    channelBox.clear (juce::dontSendNotification);

    const auto& input = manager.getInput();
    const auto names = input.getChannelNames();
    const auto numChannels = names.size();
    const auto isAsio = input.getDevice().startsWith (AudioEndpoint::asioPrefix); // only ASIO has useful channel names
    const auto addChoice = [&] (const juce::String& name, int first, int count)
    {
        channelChoices.push_back ({ first, count });
        channelBox.addItem (isAsio ? name + "  " + names[first] : name, (int) channelChoices.size());

        if (first == input.getFirstChannel() && count == input.getNumChannels())
            channelBox.setSelectedId ((int) channelChoices.size(), juce::dontSendNotification);
    };

    for (int i = 0; i + 1 < numChannels; i += 2)
        addChoice ("Stereo " + juce::String (i + 1) + "/" + juce::String (i + 2), i, 2);

    for (int i = 0; i < numChannels; ++i)
        addChoice ("Mono " + juce::String (i + 1), i, 1);

    // A mono device opened with the default stereo setting.
    if (channelBox.getSelectedId() == 0 && ! channelChoices.empty())
        channelBox.setSelectedId (1, juce::dontSendNotification);
}

void SourcePanel::deviceChosen()
{
    const auto index = deviceBox.getSelectedId() - 1;

    if (! juce::isPositiveAndBelow (index, (int) deviceIds.size()))
        return;

    const auto id = deviceIds[(size_t) index]; // a copy, because choosing refreshes the list

    switch (manager.getSource())
    {
        case AudioSourceManager::Source::systemAudio: manager.setLoopbackDevice (id); break;
        case AudioSourceManager::Source::input:       manager.setInputDevice (id); break;
        case AudioSourceManager::Source::files:       manager.setOutputDevice (id); break;
        case AudioSourceManager::Source::daw:         manager.setDawInput (id); break;
    }
}

void SourcePanel::channelChosen()
{
    if (const auto index = channelBox.getSelectedId() - 1; juce::isPositiveAndBelow (index, (int) channelChoices.size()))
    {
        const auto [first, count] = channelChoices[(size_t) index];
        manager.setInputChannels (first, count);
    }
}

void SourcePanel::timerCallback()
{
    meter.update (manager.getTap());
    statusLabel.setText (manager.getStatus(), juce::dontSendNotification);

    if (manager.getSource() != AudioSourceManager::Source::files)
        return;

    const auto length = manager.getLength();
    const auto isDragging = positionSlider.isMouseButtonDown();
    positionSlider.setEnabled (length > 0.0);

    if (! isDragging)
        positionSlider.setValue (length > 0.0 ? manager.getPosition() / length : 0.0, juce::dontSendNotification);

    positionLabel.setText (formatTime (isDragging ? positionSlider.getValue() * length : manager.getPosition()), juce::dontSendNotification);
    lengthLabel.setText (formatTime (length), juce::dontSendNotification);
}

void SourcePanel::chooseFiles()
{
    chooseWith ("Open music files", juce::FileBrowserComponent::canSelectFiles);
}

void SourcePanel::chooseFolder()
{
    chooseWith ("Open a folder of music", juce::FileBrowserComponent::canSelectDirectories);
}

void SourcePanel::chooseWith (const juce::String& title, int browserFlags)
{
    fileChooser = std::make_unique<juce::FileChooser> (title, juce::File::getSpecialLocation (juce::File::userMusicDirectory), AudioFiles::getWildcard());

    fileChooser->launchAsync (browserFlags | juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectMultipleItems,
                              [this] (const juce::FileChooser& chooser)
                              {
                                  if (const auto results = chooser.getResults(); ! results.isEmpty())
                                      manager.addFiles (results, true);
                              });
}
