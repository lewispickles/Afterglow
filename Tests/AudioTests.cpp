#include <juce_audio_processors/juce_audio_processors.h> // before anything that includes windows.h

#include "Analysis/AnalysisEngine.h"
#include "Audio/AudioFiles.h"
#include "Audio/FilePlayer.h"
#include "Audio/LoopbackCapture.h"
#include "Audio/MediaFoundationReader.h"
#include "Audio/PlaybackEngine.h"
#include "Audio/Playlist.h"
#include "Audio/WindowsCom.h"
#include "AutoChanger.h"
#include "Link/AudioLink.h"
#include "Update/Release.h"

#include <juce_events/juce_events.h>

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

#include <iostream>
#include <set>

namespace
{
constexpr double tone = 440.0;

/** The output device for the device tests. Empty means the Windows default. */
juce::String testDevice;

/** The plug-in to test, from the command line. */
juce::File testPlugin;

/** A sine on the left, and one an octave higher on the right. */
juce::AudioBuffer<float> makeTone (double sampleRate, double seconds, float level)
{
    juce::AudioBuffer<float> buffer (2, (int) (sampleRate * seconds));

    for (int channel = 0; channel < 2; ++channel)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            buffer.setSample (channel, i, level * (float) std::sin (juce::MathConstants<double>::twoPi * tone * (channel + 1) * i / sampleRate));

    return buffer;
}

/** Estimates pitch from rising zero crossings. */
double measurePitch (const float* samples, int numSamples, double sampleRate)
{
    int first = -1, last = -1, count = 0;

    for (int i = 1; i < numSamples; ++i)
    {
        if (samples[i - 1] < 0.0f && samples[i] >= 0.0f)
        {
            if (first < 0) first = i;
            else           ++count;

            last = i;
        }
    }

    return count > 0 ? count * sampleRate / (last - first) : 0.0;
}

bool writeWithJuce (juce::AudioFormat& format, const juce::File& file, const juce::AudioBuffer<float>& audio, double sampleRate)
{
    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
    const auto options = juce::AudioFormatWriterOptions{}.withSampleRate (sampleRate).withNumChannels (2).withBitsPerSample (16)
                                                         .withMetadata (juce::OggVorbisAudioFormat::id3title, "Test title");
    const auto writer = format.createWriterFor (stream, options);
    return writer != nullptr && writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
}

/** Encodes MP3 or AAC with Windows' own encoders. */
bool writeWithWindows (const GUID& subtype, const juce::File& file, const juce::AudioBuffer<float>& audio, UINT32 sampleRate, UINT32 bytesPerSecond)
{
    MFStartup (MF_VERSION, MFSTARTUP_LITE);
    ComPtr<IMFSinkWriter> writer;
    ComPtr<IMFMediaType> output, input;
    DWORD stream = 0;

    MFCreateMediaType (&output);
    output->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    output->SetGUID (MF_MT_SUBTYPE, subtype);
    output->SetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, sampleRate);
    output->SetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, 2);
    output->SetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, bytesPerSecond);

    if (subtype == MFAudioFormat_AAC)
    {
        output->SetUINT32 (MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    }
    else
    {
        // Let the MP3 encoder fill in its own frame details.
        ComPtr<IMFCollection> types;
        DWORD count = 0;

        if (FAILED (MFTranscodeGetAudioOutputAvailableTypes (subtype, 0x3f /* MFT_ENUM_FLAG_ALL */, nullptr, &types)))
            return false;

        types->GetElementCount (&count);

        for (DWORD i = 0; i < count; ++i)
        {
            ComPtr<IUnknown> item;
            ComPtr<IMFMediaType> type;
            types->GetElement (i, &item);
            item.As (&type);

            if (MFGetAttributeUINT32 (type.Get(), MF_MT_AUDIO_SAMPLES_PER_SECOND, 0) == sampleRate
                && MFGetAttributeUINT32 (type.Get(), MF_MT_AUDIO_NUM_CHANNELS, 0) == 2)
                output = type;
        }
    }

    MFCreateMediaType (&input);
    input->SetGUID (MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    input->SetGUID (MF_MT_SUBTYPE, MFAudioFormat_PCM);
    input->SetUINT32 (MF_MT_AUDIO_SAMPLES_PER_SECOND, sampleRate);
    input->SetUINT32 (MF_MT_AUDIO_NUM_CHANNELS, 2);
    input->SetUINT32 (MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    input->SetUINT32 (MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
    input->SetUINT32 (MF_MT_AUDIO_AVG_BYTES_PER_SECOND, sampleRate * 4);

    if (FAILED (MFCreateSinkWriterFromURL (file.getFullPathName().toWideCharPointer(), nullptr, nullptr, &writer))
        || FAILED (writer->AddStream (output.Get(), &stream))
        || FAILED (writer->SetInputMediaType (stream, input.Get(), nullptr))
        || FAILED (writer->BeginWriting()))
        return false;

    constexpr int blockSize = 4096;

    for (int start = 0; start < audio.getNumSamples(); start += blockSize)
    {
        const auto count = juce::jmin (blockSize, audio.getNumSamples() - start);
        ComPtr<IMFMediaBuffer> buffer;
        ComPtr<IMFSample> sample;
        BYTE* data = nullptr;

        MFCreateMemoryBuffer ((DWORD) count * 4, &buffer);
        buffer->Lock (&data, nullptr, nullptr);

        for (int i = 0; i < count * 2; ++i)
            reinterpret_cast<INT16*> (data)[i] = (INT16) (audio.getSample (i % 2, start + i / 2) * 32767.0f);

        buffer->Unlock();
        buffer->SetCurrentLength ((DWORD) count * 4);
        MFCreateSample (&sample);
        sample->AddBuffer (buffer.Get());
        sample->SetSampleTime ((LONGLONG) (1.0e7 * start / sampleRate));
        sample->SetSampleDuration ((LONGLONG) (1.0e7 * count / sampleRate));

        if (FAILED (writer->WriteSample (stream, sample.Get())))
            return false;
    }

    return SUCCEEDED (writer->Finalize());
}

/** Puts an ID3v2.3 tag with a title, artist and cover picture at the start of an MP3. */
void addId3Tag (const juce::File& file, const juce::String& title, const juce::String& artist)
{
    juce::Image cover (juce::Image::RGB, 300, 300, true);
    cover.clear (cover.getBounds(), juce::Colours::orange);
    cover.clear ({ 0, 0, 300, 100 }, juce::Colours::purple);
    juce::MemoryOutputStream png;
    juce::PNGImageFormat().writeImageToStream (cover, png);

    juce::MemoryOutputStream frames;
    const auto writeFrame = [&frames] (const char* id, const juce::MemoryBlock& content)
    {
        frames.write (id, 4);
        frames.writeIntBigEndian ((int) content.getSize());
        frames.writeShort (0);
        frames << content;
    };

    const auto writeText = [&writeFrame] (const char* id, const juce::String& text)
    {
        juce::MemoryOutputStream content;
        content.writeByte (0);
        content << text;
        writeFrame (id, content.getMemoryBlock());
    };

    writeText ("TIT2", title);
    writeText ("TPE1", artist);

    juce::MemoryOutputStream picture;
    picture.writeByte (0);
    picture.writeString ("image/png");
    picture.writeByte (3); // front cover
    picture.writeByte (0);
    picture << png.getMemoryBlock();
    writeFrame ("APIC", picture.getMemoryBlock());

    juce::MemoryBlock audio;
    file.loadFileAsData (audio);

    juce::MemoryOutputStream result;
    result.write ("ID3\x03\x00\x00", 6);

    for (int shift = 21; shift >= 0; shift -= 7)
        result.writeByte ((char) ((frames.getDataSize() >> shift) & 0x7f));

    result << frames.getMemoryBlock() << audio;
    file.replaceWithData (result.getData(), result.getDataSize());
}

/** Pulls audio from an engine, waiting for the decoder when it falls behind. */
int pull (PlaybackEngine& engine, juce::AudioBuffer<float>& destination)
{
    int done = 0;

    for (int attempts = 0; done < destination.getNumSamples() && attempts < 400;)
    {
        const auto count = juce::jmin (480, destination.getNumSamples() - done);
        const auto got = engine.render (destination.getWritePointer (0, done), destination.getWritePointer (1, done), count);
        done += got;

        if (got == 0)
        {
            ++attempts;
            juce::Thread::sleep (5);
        }
    }

    return done;
}

class PlaylistTests final : public juce::UnitTest
{
public:
    PlaylistTests() : UnitTest ("Playlist", "quick") {}

    void runTest() override
    {
        beginTest ("Plays in order and stops at the end");
        {
            auto list = make (3);
            expectEquals (list.getCurrent(), -1);
            expectEquals (list.next (true), 0);
            expectEquals (list.next (true), 1);
            expectEquals (list.next (true), 2);
            expectEquals (list.next (true), -1);
            expectEquals (list.getCurrent(), 2);
            expectEquals (list.previous(), 1);
        }

        beginTest ("Repeat");
        {
            auto list = make (2);
            list.setCurrent (1);
            list.setRepeat (Playlist::Repeat::all);
            expectEquals (list.next (true), 0);
            expectEquals (list.previous(), 1);
            list.setRepeat (Playlist::Repeat::one);
            list.setCurrent (0);
            expectEquals (list.next (true), 0);
            expectEquals (list.next (false), 1, "the Next button still moves on");
        }

        beginTest ("Shuffle plays every track once, starting with the current one");
        {
            auto list = make (20);
            list.setCurrent (7);
            list.setShuffle (true);
            std::set<int> played { list.getCurrent() };
            expectEquals (list.getCurrent(), 7);

            list.next (true);
            played.insert (list.getCurrent());

            // Choosing a track by hand must not make the others get skipped.
            for (int i = 0; i < 20; ++i)
            {
                if (played.count (i) == 0)
                {
                    list.setCurrent (i);
                    expectEquals (list.getCurrent(), i);
                    played.insert (i);
                    break;
                }
            }

            while (list.next (true) >= 0)
                expect (played.insert (list.getCurrent()).second, "track played twice");

            expectEquals ((int) played.size(), 20);

            const auto current = list.getCurrent();
            list.setShuffle (false);
            expectEquals (list.getCurrent(), current);
        }

        beginTest ("Removing tracks");
        {
            auto list = make (4);
            list.setCurrent (2);
            list.remove (0);
            expectEquals (list.getCurrent(), 1);
            list.remove (1);
            expectEquals (list.next (false), 1, "continues with the track after the removed one");
            list.clear();
            expectEquals (list.next (false), -1);
            expectEquals (list.previous(), -1);
        }
    }

private:
    static Playlist make (int size)
    {
        Playlist list;
        juce::Array<juce::File> files;

        for (int i = 0; i < size; ++i)
            files.add (juce::File ("C:\\music\\" + juce::String (i) + ".mp3"));

        list.add (files);
        return list;
    }
};

class FileTests final : public juce::UnitTest
{
public:
    FileTests() : UnitTest ("Files and playback", "quick") {}

    void runTest() override
    {
        const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("AfterglowTests", {});
        folder.createDirectory();

        juce::WavAudioFormat wav;
        juce::FlacAudioFormat flac;
        juce::OggVorbisAudioFormat ogg;
        juce::AiffAudioFormat aiff;
        const auto audio = makeTone (44100.0, 4.0, 0.5f);

        beginTest ("Creating test files");
        expect (writeWithJuce (wav, folder.getChildFile ("a.wav"), audio, 44100.0));
        expect (writeWithJuce (flac, folder.getChildFile ("b.flac"), audio, 44100.0));
        expect (writeWithJuce (ogg, folder.getChildFile ("c.ogg"), audio, 44100.0));
        expect (writeWithJuce (aiff, folder.getChildFile ("d.aiff"), audio, 44100.0));
        expect (writeWithWindows (MFAudioFormat_MP3, folder.getChildFile ("e.mp3"), audio, 44100, 24000));
        expect (writeWithWindows (MFAudioFormat_AAC, folder.getChildFile ("f.m4a"), audio, 44100, 24000));
        expect (writeWithJuce (wav, folder.getChildFile ("g 96k.wav"), makeTone (96000.0, 4.0, 0.5f), 96000.0));
        addId3Tag (folder.getChildFile ("e.mp3"), "Night Drive", "Test Artist");
        folder.getChildFile ("notes.txt").replaceWithText ("not music");
        folder.getChildFile ("z broken.mp3").replaceWithText ("not really an mp3");

        const auto files = AudioFiles::findIn ({ folder });

        beginTest ("Folder search");
        expectEquals (files.size(), 8);
        expectEquals (files[0].getFileName(), juce::String ("a.wav"));

        for (const auto& file : files)
        {
            if (file.getFileName().startsWith ("z"))
            {
                beginTest ("A broken file is rejected");
                expect (AudioFiles::createReader (file) == nullptr);
                continue;
            }

            for (const auto outputRate : { 44100.0, 48000.0 })
                testPlayback (file, outputRate);
        }

        beginTest ("Tags");
        expectEquals (AudioFiles::readInfo (folder.getChildFile ("c.ogg"), false).title, juce::String ("Test title"));
        expectEquals (AudioFiles::readInfo (folder.getChildFile ("a.wav"), true).title, juce::String ("a"), "falls back to the file name");

        const auto info = AudioFiles::readInfo (folder.getChildFile ("e.mp3"), true);
        expectEquals (info.title, juce::String ("Night Drive"));
        expectEquals (info.artist, juce::String ("Test Artist"));
        expect (info.artwork.isValid());

        if (info.artwork.isValid())
        {
            // The top is purple and the bottom orange, so this also catches flipped or mixed-up colours.
            const auto x = info.artwork.getWidth() / 2, height = info.artwork.getHeight();
            expect (info.artwork.getPixelAt (x, height / 6).getPerceivedBrightness() < 0.5f);
            expect (info.artwork.getPixelAt (x, height * 5 / 6).getRed() > 200 && info.artwork.getPixelAt (x, height * 5 / 6).getBlue() < 60);
        }

        folder.deleteRecursively();
    }

private:
    void testPlayback (const juce::File& file, double outputRate)
    {
        beginTest (file.getFileName() + " at " + juce::String ((int) outputRate) + " Hz");

        auto reader = AudioFiles::createReader (file);
        expect (reader != nullptr);

        if (reader == nullptr)
            return;

        PlaybackEngine engine;
        engine.setOutputRate (outputRate);
        engine.load (std::move (reader));
        expectWithinAbsoluteError (engine.getLength(), 4.0, 0.15);

        juce::AudioBuffer<float> second (2, (int) outputRate);
        expectEquals (engine.render (second.getWritePointer (0), second.getWritePointer (1), 480), 0, "silent until played");

        engine.setPlaying (true);
        expectEquals (pull (engine, second), second.getNumSamples());
        checkTone (second, outputRate);
        expectWithinAbsoluteError (engine.getPosition(), 1.0, 0.001);

        engine.seek (3.0);
        expectWithinAbsoluteError (engine.getPosition(), 3.0, 0.001);

        juce::AudioBuffer<float> half (2, (int) outputRate / 2);
        expectEquals (pull (engine, half), half.getNumSamples());
        checkTone (half, outputRate);
        expectWithinAbsoluteError (engine.getPosition(), 3.5, 0.001);
        expect (! engine.hasFinished());

        juce::AudioBuffer<float> rest (2, (int) outputRate);
        const auto remaining = pull (engine, rest);
        expectWithinAbsoluteError (remaining / outputRate, engine.getLength() - 3.5, 0.01);
        expect (engine.hasFinished());

        // Pausing fades out one block and then stays silent without losing the position.
        engine.seek (1.0);
        pull (engine, half);
        juce::Thread::sleep (50); // pull() is much faster than real time, so let the decoder catch up
        engine.applyVolume (half.getWritePointer (0), half.getWritePointer (1), 480);
        engine.setPlaying (false);
        float left[480], right[480];
        expectEquals (engine.render (left, right, 480), 480);
        engine.applyVolume (left, right, 480);
        expectWithinAbsoluteError (left[479], 0.0f, 1.0e-6f);
        expectEquals (engine.render (left, right, 480), 0);
    }

    void checkTone (const juce::AudioBuffer<float>& audio, double sampleRate)
    {
        // Skip the start, where encoders add a little silence.
        const auto start = (int) (sampleRate * 0.1);
        const auto length = audio.getNumSamples() - start;

        expectWithinAbsoluteError (measurePitch (audio.getReadPointer (0, start), length, sampleRate), tone, 1.0);
        expectWithinAbsoluteError (measurePitch (audio.getReadPointer (1, start), length, sampleRate), tone * 2.0, 2.0);
        expectWithinAbsoluteError (audio.getMagnitude (0, start, length), 0.5f, 0.05f);
    }
};

class AnalysisTests final : public juce::UnitTest
{
public:
    AnalysisTests() : UnitTest ("Analysis", "quick") {}

    void runTest() override
    {
        beginTest ("A tone lights up the right band, however loud it is");

        for (const auto frequency : { 60.0, 440.0, 5000.0 })
        {
            for (const auto level : { 0.8f, 0.02f })
            {
                AnalysisEngine engine;
                const auto frame = feed (engine, 2.0, [&] (double time) { return level * (float) std::sin (juce::MathConstants<double>::twoPi * frequency * time); });
                const auto loudest = std::max_element (frame.bands.begin(), frame.bands.end());
                const auto expected = 64.0 * std::log (frequency / 35.0) / std::log (16000.0 / 35.0);
                expectWithinAbsoluteError ((double) std::distance (frame.bands.begin(), loudest) + 0.5, expected, 1.6);
                expectGreaterThan (*loudest, 0.95f);
            }
        }

        beginTest ("Silence fades to nothing");
        {
            AnalysisEngine engine;
            feed (engine, 2.0, [] (double time) { return 0.5f * (float) std::sin (600.0 * time); });
            const auto frame = feed (engine, 2.0, [] (double) { return 0.0f; });
            expectLessThan (*std::max_element (frame.bands.begin(), frame.bands.end()), 0.01f);
            expectLessThan (frame.bass + frame.mid + frame.treble + frame.beat, 0.01f);
        }

        for (const auto bpm : { 85.0, 100.0, 128.0, 140.0, 174.0 })
        {
            beginTest ("Beats and tempo at " + juce::String (bpm) + " BPM");

            for (const auto level : { 0.8f, 0.04f })
            {
                AnalysisEngine engine;
                juce::Random random (1);
                const auto period = 60.0 / bpm;

                // A kick on each beat, an offbeat hi-hat and a sustained chord.
                const auto song = [&] (double time)
                {
                    const auto sinceKick = std::fmod (time, period);
                    const auto sinceHat = std::fmod (time + period * 0.5, period);
                    const auto kick = std::exp (-sinceKick * 14.0) * std::sin (juce::MathConstants<double>::twoPi * (52.0 * sinceKick - 4.0 * std::exp (-sinceKick * 30.0)));
                    const auto hat = 0.2 * std::exp (-sinceHat * 60.0) * (random.nextFloat() * 2.0 - 1.0);
                    const auto chord = 0.12 * (std::sin (1382.0 * time) + std::sin (1742.0 * time) + std::sin (691.0 * time));
                    return level * (float) (0.7 * kick + hat + chord);
                };

                const auto before = feed (engine, 4.0, song).beatCount;
                const auto frame = feed (engine, 8.0, song, 4.0);
                expectWithinAbsoluteError ((double) frame.bpm, bpm, 1.5);
                expectWithinAbsoluteError ((double) (frame.beatCount - before), 8.0 / period, 1.5);
            }
        }
    }

private:
    template <typename Function>
    static AnalysisFrame feed (AnalysisEngine& engine, double seconds, Function&& signal, double startTime = 0.0)
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 240;
        AnalysisFrame frame;
        float block[blockSize];

        for (int start = 0; start < (int) (seconds * sampleRate); start += blockSize)
        {
            for (int i = 0; i < blockSize; ++i)
                block[i] = signal (startTime + (start + i) / sampleRate);

            engine.addSamples (block, block, blockSize);
            frame = engine.advance (blockSize / sampleRate);
        }

        return frame;
    }
};

/** Plays a quiet tone and checks that loopback capture hears it. */
class DeviceTests final : public juce::UnitTest
{
public:
    DeviceTests() : UnitTest ("Devices", "devices") {}

    void runTest() override
    {
        SignalTap fileTap, loopbackTap;
        FilePlayer player { fileTap };
        LoopbackCapture loopback { loopbackTap };

        beginTest ("Device lists");
        for (const auto& device : LoopbackCapture::getDevices())
            logMessage ("  loopback: " + device.name);

        for (const auto& deviceName : player.endpoint.getDeviceNames())
            logMessage ("  output: " + deviceName);

        struct NullCallback final : juce::AudioIODeviceCallback
        {
            void audioDeviceIOCallbackWithContext (const float* const*, int, float* const*, int, int, const juce::AudioIODeviceCallbackContext&) override {}
            void audioDeviceAboutToStart (juce::AudioIODevice*) override {}
            void audioDeviceStopped() override {}
        } nullCallback;

        AudioEndpoint input { AudioEndpoint::Direction::input, nullCallback };

        for (const auto& deviceName : input.getDeviceNames())
            logMessage ("  input: " + deviceName);

        expect (! LoopbackCapture::getDevices().empty());

        beginTest ("File playback reaches loopback capture");
        const auto file = juce::File::createTempFile (".wav");
        juce::WavAudioFormat wav;
        expect (writeWithJuce (wav, file, makeTone (44100.0, 4.0, 0.5f), 44100.0));

        player.engine.setVolume (0.01f);
        player.engine.load (AudioFiles::createReader (file));
        player.endpoint.setDevice (testDevice);
        player.endpoint.open();

        juce::String loopbackId;

        for (const auto& device : LoopbackCapture::getDevices())
            if (device.name == testDevice)
                loopbackId = device.id;

        loopback.start (loopbackId);
        juce::Thread::sleep (700);
        logMessage ("  playback: " + player.endpoint.getStatus());
        logMessage ("  loopback: " + loopback.getStatus());

        // Other apps may be playing, so find out how loud the device already is.
        loopbackTap.takePeak (0);
        juce::Thread::sleep (1500);
        const auto baseline = loopbackTap.takePeak (0);

        player.engine.setPlaying (true);
        juce::Thread::sleep (1500);

        const auto fileLevel = fileTap.takePeak (0);
        const auto loopbackLevel = loopbackTap.takePeak (0);
        logMessage ("  position " + juce::String (player.engine.getPosition(), 2) + " s, file peak " + juce::String (fileLevel, 4)
                    + ", loopback peak " + juce::String (loopbackLevel, 5)
                    + ", before playing " + juce::String (baseline, 5));

        expectWithinAbsoluteError (player.engine.getPosition(), 1.5, 0.3);
        expectWithinAbsoluteError (fileLevel, 0.5f, 0.02f);

        if (baseline < 0.0001f)
            expectWithinAbsoluteError (loopbackLevel, 0.005f, 0.001f); // half scale at 1% volume
        else
            logMessage ("  INCONCLUSIVE: something else is playing on this device. Pause it and run again.");

        player.endpoint.close();
        loopback.stop();
        file.deleteFile();
    }
};

struct AutoChangeTests final : juce::UnitTest
{
    AutoChangeTests() : UnitTest ("Auto change", "quick") {}

    using Adjust = std::function<void (AutoChanger::Input&)>;

    /** Runs at 60 updates a second and returns the times of the changes. */
    static std::vector<double> run (AutoChanger& changer, double seconds, double bpm, const Adjust& adjust = {})
    {
        std::vector<double> changes;

        for (int i = 0; i < (int) (seconds * 60.0); ++i)
        {
            AutoChanger::Input input;
            input.seconds = 100.0 + i / 60.0;
            input.beatCount = 7 + (int) (i / 60.0 * bpm / 60.0);

            if (adjust != nullptr)
                adjust (input);

            if (changer.update (input))
                changes.push_back (input.seconds - 100.0);
        }

        return changes;
    }

    static Adjust quietBetween (double start, double end)
    {
        return [=] (AutoChanger::Input& input) { input.silent = input.seconds >= 100.0 + start && input.seconds < 100.0 + end; };
    }

    void expectTimes (const std::vector<double>& actual, const std::vector<double>& expected)
    {
        expectEquals ((int) actual.size(), (int) expected.size());

        for (size_t i = 0; i < juce::jmin (actual.size(), expected.size()); ++i)
            expectWithinAbsoluteError (actual[i], expected[i], 0.04);
    }

    void runTest() override
    {
        using Mode = AutoChanger::Mode;

        beginTest ("Changes land on every 32nd beat");
        {
            AutoChanger changer;
            expectTimes (run (changer, 50.0, 120.0), { 16.0, 32.0, 48.0 });
        }

        beginTest ("Fast beats don't change it too often");
        {
            AutoChanger changer;
            changer.beatsPerChange = 4;
            const auto changes = run (changer, 20.0, 180.0);
            expect (changes.size() >= 2);

            for (size_t i = 1; i < changes.size(); ++i)
                expect (changes[i] - changes[i - 1] >= AutoChanger::shortestSeconds - 0.001);
        }

        beginTest ("Music without a beat still changes it, but silence doesn't");
        {
            AutoChanger music, silence;
            expectTimes (run (music, 70.0, 0.0), { 60.0 });
            expectTimes (run (silence, 70.0, 0.0, quietBetween (0.0, 1000.0)), {});
        }

        beginTest ("A gap starts a new track, but a short pause doesn't");
        {
            AutoChanger gap, pause, file;
            gap.mode = pause.mode = file.mode = Mode::tracks;
            expectTimes (run (gap, 30.0, 120.0, quietBetween (10.0, 12.0)), { 12.0 });
            expectTimes (run (pause, 30.0, 120.0, quietBetween (10.0, 10.5)), {});

            // While playing files, a quiet passage isn't a new track.
            expectTimes (run (file, 30.0, 120.0, [quiet = quietBetween (10.0, 12.0)] (AutoChanger::Input& input)
            {
                quiet (input);
                input.detectGaps = false;
            }), {});
        }

        beginTest ("The first sound isn't a new track");
        {
            AutoChanger changer;
            changer.mode = Mode::tracks;
            expectTimes (run (changer, 10.0, 120.0, quietBetween (0.0, 5.0)), {});
        }

        beginTest ("A new file changes it at once and restarts the beat count");
        {
            AutoChanger changer;
            expectTimes (run (changer, 30.0, 120.0, [&changer] (AutoChanger::Input& input)
            {
                if (juce::approximatelyEqual (input.seconds, 110.0))
                    changer.trackStarted();
            }), { 10.0, 26.0 });
        }

        beginTest ("Every 30 seconds, counting from the last visual chosen by hand");
        {
            AutoChanger changer;
            changer.mode = Mode::time;
            expectTimes (run (changer, 50.0, 120.0, [&changer] (AutoChanger::Input& input)
            {
                if (juce::approximatelyEqual (input.seconds, 110.0))
                    changer.restart();
            }), { 40.0 });
        }
    }
};

struct ReleaseTests final : juce::UnitTest
{
    ReleaseTests() : UnitTest ("Updates", "quick") {}

    static juce::String makeReply (const juce::String& tag, const juce::String& name, const juce::String& url, const juce::String& digest)
    {
        return R"({"tag_name":")" + tag + R"(","assets":[{"name":"other.zip"},{"name":")" + name
                 + R"(","browser_download_url":")" + url + R"(","digest":")" + digest + R"("}]})";
    }

    void runTest() override
    {
        const juce::String fileName = "AFTERGLOW-1.2.3-Setup.exe";
        const auto url = "https://github.com/lewispickles/Afterglow/releases/download/v1.2.3/" + fileName;
        const auto digest = "sha256:" + juce::String::repeatedString ("aB", 32);

        beginTest ("Versions are compared as numbers");
        expect (Release::isNewer ("0.10.0", "0.9.0"));
        expect (Release::isNewer ("1.0", "0.9.9"));
        expect (Release::isNewer ("0.3.1", "0.3"));
        expect (! Release::isNewer ("0.3.0", "0.3"));
        expect (! Release::isNewer ("0.2.9", "0.3.0"));

        beginTest ("Reads a release");
        const auto release = Release::parse (makeReply ("v1.2.3", fileName, url, digest));
        expect (release.has_value());

        if (release.has_value())
        {
            expectEquals (release->version, juce::String ("1.2.3"));
            expectEquals (release->url, url);
            expectEquals (release->sha256, juce::String::repeatedString ("ab", 32));
        }

        beginTest ("Refuses anything unexpected");
        expect (! Release::parse ("").has_value());
        expect (! Release::parse ("{}").has_value());
        expect (! Release::parse (makeReply ("v1.2.4", fileName, url, digest)).has_value());
        expect (! Release::parse (makeReply ("latest", fileName, url, digest)).has_value());
        expect (! Release::parse (makeReply ("v1.2.3", fileName, url, "")).has_value());
        expect (! Release::parse (makeReply ("v1.2.3", fileName, url, "sha256:1234")).has_value());
        expect (! Release::parse (makeReply ("v1.2.3", fileName, "https://example.com/" + fileName, digest)).has_value());
        expect (! Release::parse (makeReply ("v1.2.3", fileName, "https://github.com/someone/else/releases/download/v1.2.3/" + fileName, digest)).has_value());
    }
};

struct LinkTests final : juce::UnitTest
{
    LinkTests() : UnitTest ("Plug-in link", "quick") {}

    void runTest() override
    {
        const auto linkName = "AFTERGLOW test " + juce::Uuid().toString();
        const auto audio = makeTone (48000.0, 0.5, 0.5f);
        const auto* left = audio.getReadPointer (0);
        const auto* right = audio.getReadPointer (1);
        std::vector<float> outLeft (70000), outRight (70000);

        beginTest ("Audio arrives unchanged");
        AudioLink app (linkName), first (linkName), second (linkName);
        expect (app.isOpen() && first.isOpen());
        expect (! app.hasSender() && ! first.hasListener());

        first.send (left, right, 100, 44100.0); // before the app is listening, so it isn't heard
        app.startListening();
        expectEquals (app.receive (outLeft.data(), outRight.data(), 1000), 0);
        expect (first.hasListener());

        int received = 0;

        for (int start = 0; start < 20000; start += 500)
        {
            first.send (left + start, right + start, 500, 48000.0);
            received += app.receive (outLeft.data() + received, outRight.data() + received, 1000);
        }

        expectEquals (received, 20000);
        expect (std::equal (left, left + 20000, outLeft.begin()));
        expect (std::equal (right, right + 20000, outRight.begin()));
        expectEquals (app.getSampleRate(), 48000.0);

        beginTest ("Only one plug-in is heard at a time");
        second.send (left, right, 500, 48000.0);
        expectEquals (app.receive (outLeft.data(), outRight.data(), 1000), 0);
        expect (second.isTakenByAnother() && ! first.isTakenByAnother());

        beginTest ("Another takes over when the first stops");
        juce::Thread::sleep (1100);
        expect (! app.hasSender());
        second.send (left, right, 500, 48000.0);
        expectEquals (app.receive (outLeft.data(), outRight.data(), 1000), 500);
        expect (! second.isTakenByAnother());

        beginTest ("Falling behind skips to the newest audio");
        for (int i = 0; i < 10; ++i)
            second.send (left, right, 20000, 48000.0);

        expectEquals (app.receive (outLeft.data(), outRight.data(), 1000), 1000);
        expect (std::equal (left + 19000, left + 20000, outLeft.begin()));
        expectEquals (app.receive (outLeft.data(), outRight.data(), 1000), 0);
    }
};

/** Loads the real plug-in as a DAW would. Run with --plugin "path to AFTERGLOW Link.vst3". */
struct PluginTests final : juce::UnitTest
{
    PluginTests() : UnitTest ("AFTERGLOW Link plug-in", "plugin") {}

    void runTest() override
    {
        beginTest ("Loads, passes audio through and sends it to the app");

        juce::VST3PluginFormat format;
        juce::OwnedArray<juce::PluginDescription> found;
        format.findAllTypesForFile (found, testPlugin.getFullPathName());
        expectEquals (found.size(), 1);

        if (found.isEmpty())
            return;

        juce::String error;
        const auto plugin = format.createInstanceFromDescription (*found[0], 48000.0, 512, error);
        expect (plugin != nullptr, error);

        if (plugin == nullptr)
            return;

        logMessage ("  " + plugin->getName() + " " + found[0]->version + ", " + found[0]->category);
        plugin->prepareToPlay (48000.0, 512);

        AudioLink app;
        app.startListening();
        const auto audio = makeTone (48000.0, 0.5, 0.5f);
        std::vector<float> left (48000), right (48000);
        int received = 0;
        auto isUnchanged = true;

        for (int start = 0; start + 512 <= audio.getNumSamples(); start += 512)
        {
            juce::AudioBuffer<float> block (2, 512);
            juce::MidiBuffer midi;

            for (int channel = 0; channel < 2; ++channel)
                block.copyFrom (channel, 0, audio, channel, start, 512);

            plugin->processBlock (block, midi);

            for (int channel = 0; channel < 2; ++channel)
                isUnchanged = isUnchanged && std::equal (block.getReadPointer (channel), block.getReadPointer (channel) + 512, audio.getReadPointer (channel, start));

            received += app.receive (left.data() + received, right.data() + received, 4096);
        }

        expect (isUnchanged);
        expect (received > 20000);
        expectWithinAbsoluteError (measurePitch (left.data(), received, 48000.0), tone, 1.0);
        expectWithinAbsoluteError (measurePitch (right.data(), received, 48000.0), tone * 2.0, 1.0);
        plugin->releaseResources();
    }
};

/** Opens every ASIO driver and lists its inputs. Run with --asio. */
struct AsioTests final : juce::UnitTest
{
    AsioTests() : UnitTest ("ASIO", "asio") {}

    void runTest() override
    {
        struct Counter final : juce::AudioIODeviceCallback
        {
            void audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs, float* const*, int, int numSamples,
                                                   const juce::AudioIODeviceCallbackContext&) override
            {
                total += numSamples;

                for (int i = 0; i < numInputs; ++i)
                    peak = juce::jmax (peak.load(), juce::FloatVectorOperations::findMaximum (inputs[i], numSamples));
            }

            void audioDeviceAboutToStart (juce::AudioIODevice*) override {}
            void audioDeviceStopped() override {}

            std::atomic<int> total { 0 };
            std::atomic<float> peak { 0.0f };
        };

        beginTest ("Lists and opens drivers");
        Counter unused;
        AudioEndpoint list (AudioEndpoint::Direction::input, unused);

        for (const auto& device : list.getDeviceNames())
        {
            if (! device.startsWith ("ASIO: "))
                continue;

            Counter counter;
            AudioEndpoint endpoint (AudioEndpoint::Direction::input, counter);
            endpoint.setDevice (device);
            endpoint.open();
            juce::Thread::sleep (1500);
            logMessage ("  " + device + "  |  " + endpoint.getStatus() + "  |  inputs: " + juce::String (endpoint.getNumChannelsAvailable())
                        + " (" + endpoint.getChannelNames().joinIntoString (", ") + ")  |  samples: " + juce::String (counter.total.load()) + "  |  peak: " + juce::String (counter.peak.load(), 5));
        }
    }
};

PlaylistTests playlistTests;
ReleaseTests releaseTests;
LinkTests linkTests;
PluginTests pluginTests;
AsioTests asioTests;
AutoChangeTests autoChangeTests;
FileTests fileTests;
AnalysisTests analysisTests;
DeviceTests deviceTests;

struct ConsoleRunner final : juce::UnitTestRunner
{
    void logMessage (const juce::String& message) override { std::cout << message << std::endl; }
};
} // namespace

int main (int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI juceInitialiser;
    ConsoleRunner runner;
    runner.setAssertOnFailure (false);
    int failures = 0;

    // Each run clears the previous results, so count them as we go.
    const auto run = [&] (const juce::String& category)
    {
        runner.runTestsInCategory (category);

        for (int i = 0; i < runner.getNumResults(); ++i)
            failures += runner.getResult (i)->failures;
    };

    run ("quick");

    const juce::StringArray arguments (argv, argc);

    if (arguments.contains ("--plugin"))
    {
        testPlugin = juce::File::getCurrentWorkingDirectory().getChildFile (arguments[arguments.indexOf ("--plugin") + 1]);
        run ("plugin");
    }

    if (arguments.contains ("--asio"))
        run ("asio");

    if (arguments.contains ("--devices"))
    {
        testDevice = arguments[arguments.indexOf ("--devices") + 1];
        run ("devices");
    }

    std::cout << (failures == 0 ? "ALL PASSED" : "FAILURES: " + std::to_string (failures)) << std::endl;
    return failures == 0 ? 0 : 1;
}
