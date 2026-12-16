#include "Updater.h"

#include <juce_cryptography/juce_cryptography.h>

#include <windows.h>

namespace
{
constexpr auto automaticKey = "updateAutomatically";
constexpr int firstCheckMilliseconds = 5000, checkIntervalMilliseconds = 6 * 60 * 60 * 1000;

juce::File getAppFile() { return juce::File::getSpecialLocation (juce::File::currentExecutableFile); }

/** False for the portable version, which has no uninstaller beside it. */
bool wasInstalled() { return getAppFile().getSiblingFile ("unins000.exe").existsAsFile(); }
} // namespace

Updater::Updater (juce::PropertiesFile& settingsToUse)
    : Thread ("Updater"),
      settings (settingsToUse),
      folder (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("AFTERGLOW update")),
      installer (folder.getChildFile ("Setup.exe"))
{
    automatic = settings.getBoolValue (automaticKey, true);
    startThread (Priority::low);
}

Updater::~Updater()
{
    signalThreadShouldExit();

    {
        const juce::ScopedLock scopedLock (lock);

        if (stream != nullptr)
            stream->cancel();
    }

    stopThread (15000);
}

void Updater::setAutomatic (bool shouldBeAutomatic)
{
    automatic = shouldBeAutomatic;
    settings.setValue (automaticKey, shouldBeAutomatic);
    notify();
    sendChangeMessage();
}

Updater::State Updater::getState() const
{
    const juce::ScopedLock scopedLock (lock);
    return state;
}

juce::String Updater::getNewVersion() const
{
    const juce::ScopedLock scopedLock (lock);
    return release.version;
}

void Updater::setState (State newState, const Release& newRelease)
{
    {
        const juce::ScopedLock scopedLock (lock);
        state = newState;
        release = newRelease;
    }

    sendChangeMessage();
}

void Updater::openDownloadPage()
{
    juce::URL ("https://github.com/" + juce::String (Release::repository) + "/releases/latest").launchInDefaultBrowser();
}

void Updater::run()
{
    wait (firstCheckMilliseconds);

    while (! threadShouldExit())
    {
        if (automatic && getState() != State::ready)
            check();

        wait (checkIntervalMilliseconds);
    }
}

void Updater::check()
{
    juce::MemoryOutputStream reply;

    if (! download ("https://api.github.com/repos/" + juce::String (Release::repository) + "/releases/latest", reply, 1 << 20))
        return setState (State::failed);

    const auto latest = Release::parse (reply.toUTF8());

    if (! latest.has_value())
        return setState (State::failed);

    if (! Release::isNewer (latest->version, JUCE_APPLICATION_VERSION_STRING))
        return setState (State::upToDate);

    if (! wasInstalled())
        return setState (State::manual, *latest);

    setState (State::downloading, *latest);
    folder.createDirectory();
    installer.deleteFile();
    auto succeeded = false;

    {
        juce::FileOutputStream file (installer);
        succeeded = file.openedOk() && download (latest->url, file, 200 << 20);
        file.flush();
        succeeded = succeeded && file.getStatus().wasOk();
    }

    if (succeeded && isFileGenuine())
        return setState (State::ready, *latest);

    installer.deleteFile();
    setState (State::failed);
}

bool Updater::download (const juce::String& url, juce::OutputStream& destination, juce::int64 maxBytes)
{
    juce::WebInputStream web (juce::URL (url), false);
    web.withExtraHeaders ("User-Agent: AFTERGLOW\r\n").withConnectionTimeout (15000).withNumRedirectsToFollow (5);

    {
        const juce::ScopedLock scopedLock (lock);

        if (threadShouldExit())
            return false;

        stream = &web;
    }

    // The destructor cancels through this pointer, so clear it before the stream goes away.
    const juce::ScopeGuard forget { [this]
    {
        const juce::ScopedLock scopedLock (lock);
        stream = nullptr;
    } };

    if (! web.connect (nullptr) || web.getStatusCode() != 200)
        return false;

    const auto expected = web.getTotalLength();
    juce::HeapBlock<char> buffer (1 << 16);
    juce::int64 total = 0;

    while (! threadShouldExit())
    {
        const auto numRead = web.read (buffer, 1 << 16);

        if (numRead <= 0)
            return numRead == 0 && total > 0 && (expected < 0 || total == expected);

        total += numRead;

        if (total > maxBytes || ! destination.write (buffer, (size_t) numRead))
            return false;
    }

    return false;
}

bool Updater::isFileGenuine() const
{
    const juce::ScopedLock scopedLock (lock);
    return release.sha256.isNotEmpty() && juce::SHA256 (installer).toHexString() == release.sha256;
}

void Updater::installWhenClosing()
{
    // Not while Windows is shutting down, which could stop the installer half way.
    if (getState() != State::ready || ! (automatic || restartRequested) || GetSystemMetrics (SM_SHUTTINGDOWN) != 0)
        return;

    // Check again, in case the file has changed since it was downloaded.
    if (! isFileGenuine())
        return;

    const auto programFiles = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory);
    juce::StringArray arguments { "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART",
                                  getAppFile().isAChildOf (programFiles) ? "/ALLUSERS" : "/CURRENTUSER" };

    if (restartRequested)
        arguments.add ("/RELAUNCH=1");

    installer.startAsProcess (arguments.joinIntoString (" "));
}
