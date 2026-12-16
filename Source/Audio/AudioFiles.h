#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_graphics/juce_graphics.h>

struct TrackInfo
{
    juce::String title, artist, album;
    juce::Image artwork;
};

/** Finding, opening and describing music files. Any thread can call these. */
namespace AudioFiles
{
bool isSupported (const juce::File&);

/** A wildcard pattern for file choosers. */
juce::String getWildcard();

/** Returns the supported files in a mixture of files and folders. Folders are searched
    recursively, and each folder's files are in natural name order.
*/
juce::Array<juce::File> findIn (const juce::Array<juce::File>& filesAndFolders);

/** Returns nullptr if the file can't be decoded. */
std::unique_ptr<juce::AudioFormatReader> createReader (const juce::File&);

/** Reads tags and, optionally, artwork. The title falls back to the file name. */
TrackInfo readInfo (const juce::File&, bool withArtwork);
}
