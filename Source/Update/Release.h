#pragma once

#include <juce_core/juce_core.h>

#include <optional>

/** A published version of the app, as described by GitHub. */
struct Release
{
    static constexpr auto repository = "lewispickles/Afterglow";

    juce::String version;   // such as 1.2.3
    juce::String url;       // of the installer
    juce::String sha256;    // of the installer, in lower case

    /** Reads GitHub's reply. Returns nothing unless it has an installer with a checksum,
        stored in this app's own repository.
    */
    static std::optional<Release> parse (const juce::String& json)
    {
        const auto reply = juce::JSON::parse (json);
        Release release;
        release.version = reply["tag_name"].toString().trimCharactersAtStart ("v");

        if (release.version.isEmpty() || ! release.version.containsOnly ("0123456789."))
            return {};

        const auto* assets = reply["assets"].getArray();

        if (assets == nullptr)
            return {};

        for (const auto& asset : *assets)
        {
            if (asset["name"].toString() != "AFTERGLOW-" + release.version + "-Setup.exe")
                continue;

            release.url = asset["browser_download_url"].toString();
            const auto digest = asset["digest"].toString().toLowerCase();
            release.sha256 = digest.fromFirstOccurrenceOf ("sha256:", false, false);

            if (digest.startsWith ("sha256:") && release.sha256.length() == 64 && release.sha256.containsOnly ("0123456789abcdef")
                && release.url.startsWith ("https://github.com/" + juce::String (repository) + "/releases/download/"))
                return release;
        }

        return {};
    }

    /** Compares versions number by number, so that 0.10.0 is newer than 0.9.0. */
    static bool isNewer (const juce::String& candidate, const juce::String& current)
    {
        const auto a = juce::StringArray::fromTokens (candidate, ".", {}), b = juce::StringArray::fromTokens (current, ".", {});

        for (int i = 0; i < juce::jmax (a.size(), b.size()); ++i)
            if (const auto x = a[i].getIntValue(), y = b[i].getIntValue(); x != y)
                return x > y;

        return false;
    }
};
