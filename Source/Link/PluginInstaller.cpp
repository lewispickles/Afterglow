#include "PluginInstaller.h"

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>

namespace
{
constexpr auto bundleName = "AFTERGLOW Link.vst3";
constexpr auto binaryPath = "Contents/x86_64-win/AFTERGLOW Link.vst3";

juce::File getSource()
{
    return juce::File::getSpecialLocation (juce::File::currentExecutableFile).getSiblingFile (bundleName);
}

juce::File getDestination()
{
    PWSTR path = nullptr;
    juce::File folder;

    if (SUCCEEDED (SHGetKnownFolderPath (FOLDERID_ProgramFilesCommon, 0, nullptr, &path)))
        folder = juce::File (juce::String (path));

    CoTaskMemFree (path);
    return folder.getChildFile ("VST3").getChildFile (bundleName);
}

juce::String runWithPermission()
{
    const auto app = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
    const juce::String option (PluginInstaller::commandLineOption);

    SHELLEXECUTEINFOW info {};
    info.cbSize = sizeof (info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS;
    info.lpVerb = L"runas";
    info.lpFile = app.toWideCharPointer();
    info.lpParameters = option.toWideCharPointer();

    if (! ShellExecuteExW (&info) || info.hProcess == nullptr)
        return "The plug-in wasn't installed, because permission wasn't given";

    WaitForSingleObject (info.hProcess, 60000);
    DWORD exitCode = 1;
    GetExitCodeProcess (info.hProcess, &exitCode);
    CloseHandle (info.hProcess);

    return exitCode == 0 ? juce::String() : "Couldn't copy the plug-in. Close Ableton and try again";
}
} // namespace

PluginInstaller::State PluginInstaller::getState()
{
    const auto source = getSource().getChildFile (binaryPath), destination = getDestination().getChildFile (binaryPath);

    if (! source.existsAsFile())
        return State::missing;

    if (! destination.existsAsFile())
        return State::notInstalled;

    return source.hasIdenticalContentTo (destination) ? State::installed : State::outdated;
}

void PluginInstaller::install (std::function<void (juce::String)> onFinish)
{
    juce::Thread::launch ([onFinish = std::move (onFinish)]
    {
        const auto error = runWithPermission();
        juce::MessageManager::callAsync ([onFinish, error] { onFinish (error); });
    });
}

int PluginInstaller::installNow()
{
    // Overwrite the files one by one. Deleting the old plug-in first could leave none at all.
    return getSource().copyDirectoryTo (getDestination()) && getState() == State::installed ? 0 : 1;
}
