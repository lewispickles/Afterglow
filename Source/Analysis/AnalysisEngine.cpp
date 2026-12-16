#include "AnalysisEngine.h"

namespace
{
constexpr float silence = -120.0f;

// The bands cover this range.
constexpr double lowestFrequency = 35.0, highestFrequency = 16000.0;

// How far below the loudest band a band can be before it reads as zero.
constexpr float displayRange = 45.0f;

// Auto-gain never treats anything quieter than this as loud, so background noise stays small.
constexpr float quietestReference = -50.0f;

// Music gets quieter towards the treble. This lifts it back, in dB per octave.
constexpr float trebleTilt = 1.5f;

double bandEdge (int index)
{
    return lowestFrequency * std::pow (highestFrequency / lowestFrequency, (double) index / AnalysisFrame::numBands);
}

int bandAt (double frequency)
{
    const auto position = std::log (frequency / lowestFrequency) / std::log (highestFrequency / lowestFrequency);
    return juce::jlimit (0, AnalysisFrame::numBands, juce::roundToInt (position * AnalysisFrame::numBands));
}

/** Moves a value towards a target, with separate times for rising and falling. */
void smooth (float& value, float target, float seconds, float attack, float release)
{
    value += (target - value) * (1.0f - std::exp (-seconds / (target > value ? attack : release)));
}
} // namespace

AnalysisEngine::AnalysisEngine()
{
    bandDecibels.fill (silence);
    loudestBand = quietestReference;
}

void AnalysisEngine::setSampleRate (double newRate)
{
    if (juce::exactlyEqual (newRate, sampleRate) || newRate <= 0.0)
        return;

    sampleRate = newRate;

    // Old audio and onsets were measured on a different time scale.
    left.fill (0.0f);
    right.fill (0.0f);
    mono.fill (0.0f);
    numOnsets = 0;
    lastBeat = -1000;
}

void AnalysisEngine::addSamples (const float* newLeft, const float* newRight, int numSamples)
{
    for (int i = 0; i < numSamples; ++i)
    {
        const auto index = (size_t) historyPosition;
        left[index] = newLeft[i];
        right[index] = newRight[i];
        mono[index] = 0.5f * (newLeft[i] + newRight[i]);
        historyPosition = (historyPosition + 1) % historySize;

        if (--samplesUntilOnset == 0)
        {
            samplesUntilOnset = onsetHop;
            detectOnset();
        }
    }

    hasNewSamples = hasNewSamples || numSamples > 0;
}

void AnalysisEngine::transformLatest (juce::dsp::FFT& fft, juce::dsp::WindowingFunction<float>& window, int size)
{
    for (int i = 0; i < size; ++i)
        fftBuffer[(size_t) i] = mono[(size_t) ((historyPosition - size + i + historySize) % historySize)];

    window.multiplyWithWindowingTable (fftBuffer.data(), (size_t) size);
    fft.performFrequencyOnlyForwardTransform (fftBuffer.data(), true);

    // Scale so that a full-scale sine reads as 1.
    juce::FloatVectorOperations::multiply (fftBuffer.data(), 4.0f / (float) size, size / 2 + 1);
}

void AnalysisEngine::updateSpectrum()
{
    transformLatest (spectrumFft, spectrumWindow, spectrumSize);

    const auto binWidth = sampleRate / spectrumSize;
    constexpr int lastBin = spectrumSize / 2;

    for (int band = 0; band < AnalysisFrame::numBands; ++band)
    {
        const auto low = bandEdge (band) / binWidth;
        const auto high = bandEdge (band + 1) / binWidth;
        const auto centre = std::sqrt (low * high);
        float power = 0.0f;

        if (high - low < 2.0)
        {
            // Bass bands are narrower than the FFT's bins, so interpolate between them.
            const auto bin = juce::jmin ((int) centre, lastBin - 1);
            const auto fraction = (float) (centre - bin);
            power = juce::square (fftBuffer[(size_t) bin] * (1.0f - fraction) + fftBuffer[(size_t) bin + 1] * fraction);
        }
        else
        {
            for (int bin = (int) std::ceil (low); bin < high && bin <= lastBin; ++bin)
                power += juce::square (fftBuffer[(size_t) bin]);
        }

        const auto tilt = trebleTilt * (float) std::log2 (centre * binWidth / 1000.0);
        bandDecibels[(size_t) band] = power > 1.0e-12f ? 10.0f * std::log10 (power) + tilt : silence;
    }
}

float AnalysisEngine::AutoGain::process (float level, float seconds, float minimumReference)
{
    reference = juce::jmax (level, reference * std::exp (-seconds / 5.0f), minimumReference);
    return level / reference;
}

const AnalysisFrame& AnalysisEngine::advance (double secondsToAdvance)
{
    const auto seconds = (float) secondsToAdvance;

    if (hasNewSamples)
    {
        updateSpectrum();
        hasNewSamples = false;
    }

    const auto loudest = *std::max_element (bandDecibels.begin(), bandDecibels.end());

    // Turn down quickly when the music gets louder, and back up at 2 dB per second.
    if (loudest > loudestBand)
        smooth (loudestBand, loudest, seconds, 0.03f, 0.03f);
    else
        loudestBand = juce::jmax (loudest, loudestBand - 2.0f * seconds, quietestReference);

    for (size_t i = 0; i < frame.bands.size(); ++i)
    {
        const auto target = juce::jlimit (0.0f, 1.0f, 1.0f + (bandDecibels[i] - loudestBand) / displayRange);
        smooth (frame.bands[i], target, seconds, 0.012f, 0.14f);
    }

    const auto energyBetween = [this] (double low, double high)
    {
        const auto first = bandAt (low), last = bandAt (high);
        float sum = 0.0f;

        for (int i = first; i < last; ++i)
            sum += juce::Decibels::decibelsToGain (bandDecibels[(size_t) i], silence + 1.0f);

        return sum / (float) (last - first);
    };

    const auto updateEnergy = [seconds] (float& value, AutoGain& gain, float energy)
    {
        smooth (value, gain.process (energy, seconds, 0.001f), seconds, 0.01f, 0.12f);
    };

    updateEnergy (frame.bass, bassGain, energyBetween (lowestFrequency, 200.0));
    updateEnergy (frame.mid, midGain, energyBetween (200.0, 3000.0));
    updateEnergy (frame.treble, trebleGain, energyBetween (3000.0, highestFrequency));

    beatLevel *= std::exp (-seconds / 0.16f);
    frame.beat = beatLevel;

    for (int i = 0; i < AnalysisFrame::waveformSize; ++i)
    {
        const auto index = (size_t) ((historyPosition - AnalysisFrame::waveformSize + i + historySize) % historySize);
        frame.waveform[(size_t) i * 2] = left[index];
        frame.waveform[(size_t) i * 2 + 1] = right[index];
    }

    return frame;
}

void AnalysisEngine::detectOnset()
{
    transformLatest (onsetFft, onsetWindow, onsetSize);

    const auto binWidth = sampleRate / onsetSize;
    const auto firstBin = juce::jmax (1, juce::roundToInt (30.0 / binWidth));
    const auto lastBin = juce::jmin (firstBin + numOnsetBins - 1, juce::roundToInt (180.0 / binWidth));

    float loudest = 0.0f;

    for (int bin = firstBin; bin <= lastBin; ++bin)
        loudest = juce::jmax (loudest, fftBuffer[(size_t) bin]);

    const auto hopSeconds = (float) (onsetHop / sampleRate);
    onsetReference = juce::jmax (loudest, onsetReference * std::exp (-hopSeconds / 4.0f), 0.002f);

    // Spectral flux: how much the low end has grown over the last two steps.
    std::array<float, numOnsetBins> bins {};
    float flux = 0.0f;

    for (int bin = firstBin; bin <= lastBin; ++bin)
    {
        const auto i = (size_t) (bin - firstBin);
        bins[i] = std::log1p (10.0f * fftBuffer[(size_t) bin] / onsetReference);
        flux += juce::jmax (0.0f, bins[i] - previousOnsetBins[1][i]);
    }

    previousOnsetBins[1] = previousOnsetBins[0];
    previousOnsetBins[0] = bins;
    flux /= (float) (lastBin - firstBin + 1);

    onsets[(size_t) (numOnsets % onsetHistorySize)] = flux;
    ++numOnsets;

    const auto onsetAgo = [this] (int steps) { return onsets[(size_t) ((numOnsets - 1 - steps) % onsetHistorySize)]; };
    const auto windowLength = juce::jmin (numOnsets, juce::roundToInt (1.5f / hopSeconds));

    if (windowLength < 10)
        return;

    float mean = 0.0f;

    for (int i = 0; i < windowLength; ++i)
        mean += onsetAgo (i) / (float) windowLength;

    // The previous step was a beat if it is a clear local peak, and not too soon after the last one.
    const auto candidate = onsetAgo (1);
    const auto isPeak = candidate >= onsetAgo (2) && candidate > onsetAgo (0);

    if (isPeak && candidate > mean * 1.8f + 0.12f && (float) (numOnsets - lastBeat) * hopSeconds > 0.24f)
    {
        lastBeat = numOnsets;
        beatLevel = 1.0f;
        ++frame.beatCount;
    }

    if (numOnsets % 48 == 0)
        updateTempo();
}

void AnalysisEngine::updateTempo()
{
    const auto stepsPerSecond = sampleRate / onsetHop;
    const auto length = juce::jmin (numOnsets, onsetHistorySize);

    if (length < (int) (5.0 * stepsPerSecond))
    {
        frame.bpm = 0.0f;
        return;
    }

    std::array<float, onsetHistorySize> signal {};
    float mean = 0.0f;

    for (int i = 0; i < length; ++i)
    {
        signal[(size_t) i] = onsets[(size_t) ((numOnsets - length + i) % onsetHistorySize)];
        mean += signal[(size_t) i] / (float) length;
    }

    for (int i = 0; i < length; ++i)
        signal[(size_t) i] -= mean;

    // How well the onsets line up with themselves when shifted by a number of steps.
    const auto correlate = [&] (int lag)
    {
        float sum = 0.0f;

        for (int i = lag; i < length; ++i)
            sum += signal[(size_t) i] * signal[(size_t) (i - lag)];

        return sum / (float) (length - lag);
    };

    const auto energy = correlate (0);

    if (energy < 1.0e-5f)
    {
        frame.bpm = 0.0f;
        return;
    }

    const auto toBpm = [stepsPerSecond] (double lag) { return 60.0 * stepsPerSecond / lag; };
    int bestLag = 0;
    float bestScore = 0.0f;

    for (int lag = (int) (stepsPerSecond * 60.0 / 190.0); lag <= (int) (stepsPerSecond * 60.0 / 65.0); ++lag)
    {
        // Half and double tempos also line up, so prefer ones near 125 BPM.
        const auto octavesAway = std::log2 (toBpm (lag) / 125.0);
        const auto preference = (float) std::exp (-0.5 * juce::square (octavesAway / 0.6));
        const auto score = preference * (correlate (lag) + 0.5f * juce::jmax (correlate (lag * 2), correlate (lag * 2 + 1)));

        if (score > bestScore)
        {
            bestScore = score;
            bestLag = lag;
        }
    }

    if (bestLag == 0 || bestScore < energy * 0.25f)
    {
        frame.bpm = 0.0f;
        return;
    }

    // Measure across four beats, because one step is too coarse for an accurate tempo.
    int bestFour = bestLag * 4;
    float bestFourScore = -1.0f;

    for (int lag = bestLag * 4 - 3; lag <= bestLag * 4 + 3; ++lag)
    {
        if (const auto score = correlate (lag); score > bestFourScore)
        {
            bestFourScore = score;
            bestFour = lag;
        }
    }

    frame.bpm = (float) toBpm (bestFour / 4.0);
}
