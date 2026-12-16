#pragma once

#include "AnalysisFrame.h"

#include <juce_dsp/juce_dsp.h>

#include <vector>

/** Turns audio into AnalysisFrames. It has no threads or clocks of its own, so the
    results depend only on what it is given.
*/
class AnalysisEngine
{
public:
    AnalysisEngine();

    void setSampleRate (double);

    /** Adds audio. This also runs the beat detector, which works in steps of a fixed size. */
    void addSamples (const float* left, const float* right, int numSamples);

    /** Moves the smoothed values on by some seconds and returns the result. */
    const AnalysisFrame& advance (double seconds);

private:
    static constexpr int historySize = 1 << 13;
    static constexpr int spectrumOrder = 12, spectrumSize = 1 << spectrumOrder;
    static constexpr int onsetOrder = 11, onsetSize = 1 << onsetOrder;
    static constexpr int onsetHop = 512;
    static constexpr int onsetHistorySize = 1024;

    /** Scales a level by the loudest it has been lately. */
    struct AutoGain
    {
        float process (float level, float seconds, float minimumReference);
        float reference = 0.0f;
    };

    void transformLatest (juce::dsp::FFT&, juce::dsp::WindowingFunction<float>&, int size);
    void updateSpectrum();
    void detectOnset();
    void updateTempo();

    double sampleRate = 48000.0;

    std::array<float, historySize> left {}, right {}, mono {};
    int historyPosition = 0;
    bool hasNewSamples = false;

    juce::dsp::FFT spectrumFft { spectrumOrder }, onsetFft { onsetOrder };
    juce::dsp::WindowingFunction<float> spectrumWindow { (size_t) spectrumSize, juce::dsp::WindowingFunction<float>::hann, false };
    juce::dsp::WindowingFunction<float> onsetWindow { (size_t) onsetSize, juce::dsp::WindowingFunction<float>::hann, false };
    std::vector<float> fftBuffer = std::vector<float> ((size_t) spectrumSize * 2);

    std::array<float, AnalysisFrame::numBands> bandDecibels {};
    float loudestBand = 0.0f;   // the auto-gain reference, in dB
    AutoGain bassGain, midGain, trebleGain;

    static constexpr int numOnsetBins = 12;
    std::array<std::array<float, numOnsetBins>, 2> previousOnsetBins {};
    float onsetReference = 0.0f;
    int samplesUntilOnset = onsetHop;
    std::array<float, onsetHistorySize> onsets {};  // a ring buffer
    int numOnsets = 0;                              // total so far
    int lastBeat = -1000;                           // in onset steps
    float beatLevel = 0.0f;

    AnalysisFrame frame;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AnalysisEngine)
};
