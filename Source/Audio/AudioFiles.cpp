#include "AudioFiles.h"

#include "MediaFoundationReader.h"
#include "WindowsCom.h"

#include <propsys.h>
#include <propvarutil.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <vector>

namespace
{
const juce::StringArray extensions { "mp3", "wav", "flac", "ogg", "aiff", "aif", "m4a", "aac", "wma" };

// Declared here because the SDK's own definitions need separately linked GUIDs.
const PROPERTYKEY titleKey  { { 0xF29F85E0, 0x4FF9, 0x1068, { 0xAB, 0x91, 0x08, 0x00, 0x2B, 0x27, 0xB3, 0xD9 } }, 2 };
const PROPERTYKEY artistKey { { 0x56A3372E, 0xCE9C, 0x11D2, { 0x9F, 0x0E, 0x00, 0x60, 0x97, 0xC6, 0x86, 0xF6 } }, 2 };
const PROPERTYKEY albumKey  { { 0x56A3372E, 0xCE9C, 0x11D2, { 0x9F, 0x0E, 0x00, 0x60, 0x97, 0xC6, 0x86, 0xF6 } }, 4 };

juce::String getProperty (IPropertyStore* store, const PROPERTYKEY& key)
{
    PROPVARIANT value;
    PropVariantInit (&value);
    juce::String text;

    if (SUCCEEDED (store->GetValue (key, &value)) && value.vt != VT_EMPTY)
    {
        PWSTR string = nullptr;

        if (SUCCEEDED (PropVariantToStringAlloc (value, &string)))
        {
            text = juce::String (string).trim();
            CoTaskMemFree (string);
        }
    }

    PropVariantClear (&value);
    return text;
}

juce::Image toImage (HBITMAP bitmap)
{
    BITMAP description {};

    if (GetObjectW (bitmap, sizeof (description), &description) == 0)
        return {};

    const auto width = (int) description.bmWidth;
    const auto height = std::abs ((int) description.bmHeight);

    if (width <= 0 || height <= 0)
        return {};

    BITMAPINFO info {};
    info.bmiHeader.biSize = sizeof (info.bmiHeader);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height; // top-down
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    std::vector<juce::uint8> pixels ((size_t) width * (size_t) height * 4);
    const auto dc = GetDC (nullptr);
    const auto numLines = GetDIBits (dc, bitmap, 0, (UINT) height, pixels.data(), &info, DIB_RGB_COLORS);
    ReleaseDC (nullptr, dc);

    if (numLines != height)
        return {};

    juce::Image image (juce::Image::RGB, width, height, false);
    juce::Image::BitmapData dest (image, juce::Image::BitmapData::writeOnly);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            const auto* p = pixels.data() + ((size_t) y * (size_t) width + (size_t) x) * 4;
            dest.setPixelColour (x, y, juce::Colour (p[2], p[1], p[0]));
        }
    }

    return image;
}

juce::Image readArtwork (const juce::File& file)
{
    ComPtr<IShellItemImageFactory> factory;
    HBITMAP bitmap = nullptr;

    // Thumbnail-only, so files without artwork don't return a generic icon.
    if (SUCCEEDED (SHCreateItemFromParsingName (file.getFullPathName().toWideCharPointer(), nullptr, IID_PPV_ARGS (&factory)))
        && SUCCEEDED (factory->GetImage ({ 512, 512 }, SIIGBF_THUMBNAILONLY, &bitmap)))
    {
        auto image = toImage (bitmap);
        DeleteObject (bitmap);
        return image;
    }

    for (const auto* name : { "cover.jpg", "folder.jpg", "cover.png", "folder.png" })
        if (const auto image = file.getSiblingFile (name); image.existsAsFile())
            return juce::ImageFileFormat::loadFrom (image);

    return {};
}
} // namespace

bool AudioFiles::isSupported (const juce::File& file)
{
    return extensions.contains (file.getFileExtension().substring (1), true);
}

juce::String AudioFiles::getWildcard()
{
    return "*." + extensions.joinIntoString (";*.");
}

juce::Array<juce::File> AudioFiles::findIn (const juce::Array<juce::File>& filesAndFolders)
{
    struct NaturalOrder
    {
        static int compareElements (const juce::File& a, const juce::File& b)
        {
            return a.getFullPathName().compareNatural (b.getFullPathName());
        }
    };

    juce::Array<juce::File> results;

    for (const auto& item : filesAndFolders)
    {
        if (item.isDirectory())
        {
            auto files = item.findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, true, getWildcard());
            NaturalOrder order;
            files.sort (order);
            results.addArray (files);
        }
        else if (item.existsAsFile() && isSupported (item))
        {
            results.add (item);
        }
    }

    return results;
}

std::unique_ptr<juce::AudioFormatReader> AudioFiles::createReader (const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerFormat (new juce::WavAudioFormat(), true);
    formats.registerFormat (new juce::AiffAudioFormat(), false);
    formats.registerFormat (new juce::FlacAudioFormat(), false);
    formats.registerFormat (new juce::OggVorbisAudioFormat(), false);
    formats.registerFormat (new juce::MP3AudioFormat(), false);

    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));

    if (reader == nullptr)
        reader = createMediaFoundationReader (file);

    if (reader != nullptr && (reader->sampleRate <= 0 || reader->lengthInSamples <= 0 || reader->numChannels == 0))
        reader.reset();

    return reader;
}

TrackInfo AudioFiles::readInfo (const juce::File& file, bool withArtwork)
{
    const ScopedCom com (COINIT_APARTMENTTHREADED);
    TrackInfo info;

    {
        ComPtr<IPropertyStore> store;

        if (SUCCEEDED (SHGetPropertyStoreFromParsingName (file.getFullPathName().toWideCharPointer(), nullptr, GPS_DEFAULT, IID_PPV_ARGS (&store))))
        {
            info.title = getProperty (store.Get(), titleKey);
            info.artist = getProperty (store.Get(), artistKey);
            info.album = getProperty (store.Get(), albumKey);
        }
    }

    // Windows may not be able to read Ogg tags, but JUCE always can.
    if (info.title.isEmpty() && file.hasFileExtension ("ogg"))
    {
        if (const auto reader = createReader (file))
        {
            info.title = reader->metadataValues[juce::OggVorbisAudioFormat::id3title];
            info.artist = reader->metadataValues[juce::OggVorbisAudioFormat::id3artist];
            info.album = reader->metadataValues[juce::OggVorbisAudioFormat::id3album];
        }
    }

    if (info.title.isEmpty())
        info.title = file.getFileNameWithoutExtension();

    if (withArtwork)
        info.artwork = readArtwork (file);

    return info;
}
