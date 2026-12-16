#pragma once

#include <juce_events/juce_events.h>

/** Copies the AFTERGLOW Link plug-in from beside the app to the folder where DAWs look for
    plug-ins. Writing there needs administrator rights, so the app starts a second copy of
    itself for that one step and Windows asks for permission.
*/
namespace PluginInstaller
{
enum class State { missing, notInstalled, outdated, installed };

/** Missing means that the plug-in didn't come with this copy of the app. */
State getState();

/** Asks for permission, installs, then calls back on the message thread with an error
    message, or an empty string if it worked.
*/
void install (std::function<void (juce::String)> onFinish);

/** Passed on the command line to the copy that has administrator rights. */
constexpr auto commandLineOption = "--install-plugin";

/** What that copy does. Returns its exit code. */
int installNow();
}
