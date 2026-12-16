#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

/** Opens an audio file with Windows Media Foundation. This covers M4A, AAC and WMA,
    which JUCE can't decode. Returns nullptr if Windows can't play the file.
*/
std::unique_ptr<juce::AudioFormatReader> createMediaFoundationReader (const juce::File&);
