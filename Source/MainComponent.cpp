#include "MainComponent.h"

#include "AssetData.h"

namespace
{
constexpr int margin = 12;
constexpr juce::uint32 hideDelayMilliseconds = 3000;
constexpr juce::uint32 splashMilliseconds = 1800;
}

MainComponent::MainComponent (juce::PropertiesFile& settings, Updater& updaterToUse)
    : updater (updaterToUse), audio (settings), visualController (renderer, settings)
{
    setWantsKeyboardFocus (true);

    controls.setInterceptsMouseClicks (false, true);
    addAndMakeVisible (controls);

    infoLabel.setColour (juce::Label::backgroundColourId, juce::Colours::black.withAlpha (0.55f));
    infoLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.85f));
    infoLabel.setInterceptsMouseClicks (false, false);

    for (auto* child : std::initializer_list<juce::Component*> { &infoLabel, &sourcePanel, &visualBar })
        controls.addAndMakeVisible (child);

    updateButton.setWantsKeyboardFocus (false);
    updateButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2de2c5));
    updateButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff101218));
    updateButton.onClick = [this]
    {
        if (updater.getState() == Updater::State::ready)
        {
            updater.requestRestart();
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }
        else
        {
            Updater::openDownloadPage();
        }
    };

    controls.addChildComponent (updateButton);
    updater.addChangeListener (this);
    changeListenerCallback (nullptr);

    controls.addChildComponent (tuningPanel); // hidden until asked for

    splash.setImage (juce::ImageCache::getFromMemory (AssetData::Logo_png, AssetData::Logo_pngSize));
    splash.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (splash);

    sourcePanel.onIdealHeightChange = [this] { resized(); };
    visualBar.onTuneClicked = [this] { togglePanel (tuningPanel); };
    visualBar.onTvClicked = [this] { if (onToggleTv != nullptr) onToggleTv(); };
    visualBar.onFullscreenClicked = [this] { toggleFullscreen(); };

    setSize (1280, 720);
    renderer.attachTo (*this);
    lastActivity = launchTime = juce::Time::getMillisecondCounter();
    startTimerHz (15);
}

MainComponent::~MainComponent()
{
    stopTimer();
    updater.removeChangeListener (this);
    renderer.detach();
}

void MainComponent::changeListenerCallback (juce::ChangeBroadcaster*)
{
    const auto state = updater.getState();
    updateButton.setVisible (state == Updater::State::ready || state == Updater::State::manual);
    updateButton.setButtonText (state == Updater::State::ready ? "Restart to update to " + updater.getNewVersion()
                                                               : "Get version " + updater.getNewVersion());
}

void MainComponent::resized()
{
    controls.setBounds (getLocalBounds());
    splash.setBounds (getLocalBounds().withSizeKeepingCentre (getWidth() / 2, getHeight() / 2));

    auto area = getLocalBounds().reduced (margin);
    infoLabel.setBounds (area.removeFromTop (26));
    updateButton.setBounds (infoLabel.getBounds().removeFromRight (230).reduced (2));
    area.removeFromTop (8);

    const auto barArea = area.removeFromBottom (48);
    visualBar.setBounds (barArea.withSizeKeepingCentre (juce::jmin (1256, barArea.getWidth()), barArea.getHeight()));
    area.removeFromBottom (8);

    // In the corner above the bar. In a narrow window it covers part of the source panel.
    tuningPanel.setBounds (area.withTrimmedLeft (juce::jmax (0, area.getWidth() - TuningPanel::idealWidth))
                               .withTrimmedTop (juce::jmax (0, area.getHeight() - TuningPanel::idealHeight)));

    sourcePanel.setBounds (area.removeFromLeft (juce::jmin (400, area.getWidth()))
                               .removeFromTop (juce::jmin (sourcePanel.getIdealHeight(), area.getHeight())));
}

void MainComponent::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();

    if (const auto position = juce::Desktop::getInstance().getMainMouseSource().getScreenPosition(); position != lastMousePosition)
    {
        // Ignore movement over other windows and monitors.
        if (getScreenBounds().toFloat().contains (position))
        {
            lastActivity = now;
            showControls();
        }

        lastMousePosition = position;
    }

    const auto& playlist = audio.getPlaylist();
    const auto isPlayingFiles = audio.getSource() == AudioSourceManager::Source::files && playlist.getCurrent() >= 0;
    visualController.setTrack (isPlayingFiles ? playlist.getFile (playlist.getCurrent()).getFullPathName() : juce::String());

    if (splash.isVisible() && now - launchTime > splashMilliseconds)
        juce::Desktop::getInstance().getAnimator().fadeOut (&splash, 700);

    // Stay while a menu is open or something is being dragged.
    if (juce::Component::getNumCurrentlyModalComponents() > 0 || juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
        lastActivity = now;

    if (now - lastActivity > hideDelayMilliseconds)
        hideControls();

    if (controlsShown)
        infoLabel.setText (juce::String (juce::roundToInt (renderer.getFps())) + " fps  |  "
                               + (renderer.getBpm() > 0.0f ? juce::String (juce::roundToInt (renderer.getBpm())) : juce::String ("--"))
                               + " BPM  |  Left/Right: visual   Up/Down: palette   R: random   F: fullscreen   S: sources   T: tune   X: Christmas   K: cast to TV",
                           juce::dontSendNotification);

    if (const auto errors = renderer.getShaderErrors(); errors != shownErrors)
    {
        shownErrors = errors;
        repaint();
    }
}

void MainComponent::showControls()
{
    if (controlsShown)
        return;

    controlsShown = true;
    juce::Desktop::getInstance().getAnimator().fadeIn (&controls, 150);
    setMouseCursor (juce::MouseCursor::NormalCursor);
}

void MainComponent::hideControls()
{
    if (! controlsShown)
        return;

    controlsShown = false;
    juce::Desktop::getInstance().getAnimator().fadeOut (&controls, 400);
    setMouseCursor (juce::MouseCursor::NoCursor);
}

void MainComponent::togglePanel (juce::Component& panel)
{
    // If the controls have faded, the first press brings the panel back.
    panel.setVisible (! (controlsShown && panel.isVisible()));
    visualBar.setTuneState (tuningPanel.isVisible());
    lastActivity = juce::Time::getMillisecondCounter();
    showControls();
}

void MainComponent::toggleFullscreen()
{
    if (onToggleFullscreen == nullptr)
        return;

    onToggleFullscreen();
    updateWindowState();
}

void MainComponent::updateWindowState()
{
    visualBar.setFullscreenState (isFullscreen());
    visualBar.setTvState (isCasting());
}

bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    const auto isKey = [&key] (int code) { return key == juce::KeyPress (code); };

    if (isKey (juce::KeyPress::leftKey))            visualController.stepVisual (-1);
    else if (isKey (juce::KeyPress::rightKey))      visualController.stepVisual (1);
    else if (isKey (juce::KeyPress::upKey))         visualController.stepPalette (-1);
    else if (isKey (juce::KeyPress::downKey))       visualController.stepPalette (1);
    else if (isKey ('r'))                           visualController.randomise();
    else if (isKey ('a'))                           visualController.setAutoChange (! visualController.isAutoChange());
    else if (isKey ('c'))                           visualController.toggleCrt();
    else if (isKey ('x'))                           visualController.setChristmas (! visualController.isChristmas());
    else if (isKey ('l'))                           visualController.toggleFavourite();
    else if (isKey ('f') || isKey (juce::KeyPress::F11Key)) toggleFullscreen();
    else if (isKey ('m') && onNextMonitor != nullptr)       onNextMonitor();
    else if (isKey ('k') && onToggleTv != nullptr)          onToggleTv();
    else if (isKey (juce::KeyPress::spaceKey))      audio.togglePlay();
    else if (isKey ('h'))
    {
        if (controlsShown)
        {
            hideControls();
        }
        else
        {
            lastActivity = juce::Time::getMillisecondCounter();
            showControls();
        }
    }
    else if (isKey ('s'))                           togglePanel (sourcePanel);
    else if (isKey ('t'))                           togglePanel (tuningPanel);
    else if (isKey (juce::KeyPress::escapeKey) && isFullscreen != nullptr && isFullscreen())
    {
        toggleFullscreen();
    }
    else if (key == juce::KeyPress ('o', juce::ModifierKeys::commandModifier, 0))
    {
        sourcePanel.chooseFiles();
    }
    else
    {
        return false;
    }

    return true;
}

void MainComponent::openFiles (const juce::StringArray& paths)
{
    juce::Array<juce::File> files;

    for (const auto& path : paths)
        files.add (juce::File::getCurrentWorkingDirectory().getChildFile (path));

    audio.addFiles (files, true);
}

void MainComponent::paint (juce::Graphics& g)
{
    if (shownErrors.isEmpty())
        return;

    // Only happens while editing shaders.
    const auto area = getLocalBounds().reduced (margin).removeFromRight (getWidth() / 2).withTrimmedTop (40).removeFromTop (180);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xffff8080));
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText (shownErrors, area.reduced (10), juce::Justification::topLeft, 10);
}
