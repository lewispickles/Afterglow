#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include <array>
#include <atomic>
#include <memory>

/** Decodes one track at a time and hands it to the audio thread.

    A background thread decodes and resamples into a lock-free FIFO. render() only
    reads from that FIFO, so the audio thread never locks, allocates or touches a file.

    render() and applyVolume() belong to the audio thread. Everything else belongs to
    the message thread.
*/
class PlaybackEngine final : private juce::Thread
{
public:
    PlaybackEngine();
    ~PlaybackEngine() override;

    /** Call this only while render() isn't running. */
    void setOutputRate (double sampleRate);

    /** Replaces the current track. Pass nullptr to unload. */
    void load (std::unique_ptr<juce::AudioFormatReader>);

    void setPlaying (bool shouldPlay) noexcept { playing = shouldPlay; }
    bool isPlaying() const noexcept            { return playing; }
    void setVolume (float newVolume) noexcept  { volume = newVolume; }

    void seek (double seconds);
    double getPosition() const;
    double getLength() const;

    /** True once the whole track has been heard. */
    bool hasFinished() const;

    /** Fills left and right at full level and returns the number of valid samples.
        The visuals use this signal, so they don't depend on the volume.
    */
    int render (float* left, float* right, int numSamples) noexcept;

    /** Applies the volume and the pause/resume fades to what render() returned. */
    void applyVolume (float* left, float* right, int numSamples) noexcept;

private:
    static constexpr int fifoSize = 1 << 15;
    static constexpr int blockSize = 1024;

    void run() override;
    bool decodeBlock();
    void restartFrom (double seconds);
    double getPositionUnlocked() const;

    // Shared by the message and decoder threads. The audio thread never takes this lock.
    juce::CriticalSection decoderLock;
    std::unique_ptr<juce::AudioFormatReader> reader;
    double outputRate = 48000.0;
    juce::int64 nextReadSample = 0;
    juce::int64 framesWritten = 0;
    juce::int64 segmentStartFrame = 0;  // framesWritten at the last load or seek
    double segmentStartSeconds = 0.0;
    juce::int64 endFrame = -1;          // framesWritten once the track is fully decoded

    juce::AudioBuffer<float> sourceBuffer { 2, 1 << 15 };
    juce::AudioBuffer<float> resampledBuffer { 2, blockSize };
    int sourceSamplesHeld = 0;
    std::array<juce::WindowedSincInterpolator, 2> resamplers;
    std::array<std::array<juce::IIRFilter, 2>, 2> antiAliasing;
    bool needsAntiAliasing = false;

    // Shared with the audio thread.
    juce::AbstractFifo fifo { fifoSize };
    juce::AudioBuffer<float> fifoBuffer { 2, fifoSize };
    std::atomic<juce::int64> framesRead { 0 };
    std::atomic<juce::int64> discardBefore { 0 };  // frames older than this are stale
    std::atomic<bool> playing { false };
    std::atomic<float> volume { 1.0f };

    // Audio thread only.
    float currentGain = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlaybackEngine)
};
