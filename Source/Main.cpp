#include "MainComponent.h"
#include "UI/Fullscreen.h"

#if JUCE_WINDOWS
// Ask laptops and PCs with two GPUs to run us on the faster one.
extern "C"
{
    __declspec (dllexport) unsigned long NvOptimusEnablement = 1;
    __declspec (dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

class AfterglowApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override          { return true; }

    void initialise (const juce::String&) override
    {
        juce::PropertiesFile::Options options;
        options.applicationName = options.folderName = getApplicationName();
        options.filenameSuffix = ".settings";
        options.millisecondsBeforeSaving = 1000;
        settings = std::make_unique<juce::PropertiesFile> (options); // in %APPDATA%/AFTERGLOW

        window = std::make_unique<MainWindow> (getApplicationName(), *settings);

        // Music files passed by "Open with" or the command line.
        if (const auto files = getCommandLineParameterArray(); ! files.isEmpty())
            window->getMainComponent().openFiles (files);
    }

    void shutdown() override
    {
        window.reset();
        settings.reset(); // saves any pending changes
    }

    void systemRequestedQuit() override { quit(); }

private:
    class MainWindow final : public juce::DocumentWindow
    {
    public:
        MainWindow (const juce::String& name, juce::PropertiesFile& settings)
            : DocumentWindow (name, juce::Colours::black, allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new MainComponent (settings), true);

            auto& content = getMainComponent();
            content.onToggleFullscreen = [this] { fullscreen.toggle(); };
            content.onNextMonitor = [this] { fullscreen.moveToNextMonitor(); };
            content.isFullscreen = [this] { return fullscreen.isActive(); };

            setResizable (true, true);
            setResizeLimits (480, 270, 16384, 16384);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }

        MainComponent& getMainComponent() { return *dynamic_cast<MainComponent*> (getContentComponent()); }

        // Until something inside is clicked, the window itself has the keyboard focus.
        bool keyPressed (const juce::KeyPress& key) override { return getMainComponent().keyPressed (key); }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }

    private:
        Fullscreen fullscreen { *this };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

    std::unique_ptr<juce::PropertiesFile> settings;
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION (AfterglowApplication)
