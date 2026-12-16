#include "PlaybackEngine.h"

PlaybackEngine::PlaybackEngine() : Thread ("Track decoder")
{
    startThread();
}

PlaybackEngine::~PlaybackEngine()
{
    signalThreadShouldExit();
    notify();
    stopThread (5000);
}

void PlaybackEngine::setOutputRate (double newRate)
{
    {
        const juce::ScopedLock lock (decoderLock);

        if (juce::exactlyEqual (newRate, outputRate))
            return;

        const auto position = getPositionUnlocked();
        outputRate = newRate;
        restartFrom (position);
    }

    notify();
}

void PlaybackEngine::load (std::unique_ptr<juce::AudioFormatReader> newReader)
{
    {
        const juce::ScopedLock lock (decoderLock);
        std::swap (reader, newReader);
        restartFrom (0.0);
    }

    notify();
}

void PlaybackEngine::seek (double seconds)
{
    {
        const juce::ScopedLock lock (decoderLock);

        if (reader == nullptr)
            return;

        restartFrom (juce::jlimit (0.0, (double) reader->lengthInSamples / reader->sampleRate, seconds));
    }

    notify();
}

void PlaybackEngine::restartFrom (double seconds)
{
    // Everything already in the FIFO is now stale. The audio thread skips it.
    discardBefore.store (framesWritten, std::memory_order_release);
    segmentStartFrame = framesWritten;
    segmentStartSeconds = seconds;
    endFrame = -1;
    sourceSamplesHeld = 0;

    for (auto& resampler : resamplers)
        resampler.reset();

    if (reader == nullptr)
        return;

    nextReadSample = (juce::int64) (seconds * reader->sampleRate);
    needsAntiAliasing = reader->sampleRate > outputRate;

    if (needsAntiAliasing)
    {
        // A fourth-order Butterworth low-pass, as two second-order sections.
        constexpr std::array<double, 2> sectionQ { 0.5412, 1.3066 };

        for (auto& channel : antiAliasing)
        {
            for (size_t i = 0; i < channel.size(); ++i)
            {
                channel[i].reset();
                channel[i].setCoefficients (juce::IIRCoefficients::makeLowPass (reader->sampleRate, outputRate * 0.45, sectionQ[i]));
            }
        }
    }
}

double PlaybackEngine::getPositionUnlocked() const
{
    const auto played = juce::jmax ((juce::int64) 0, framesRead.load (std::memory_order_acquire) - segmentStartFrame);
    return segmentStartSeconds + (double) played / outputRate;
}

double PlaybackEngine::getPosition() const
{
    const juce::ScopedLock lock (decoderLock);
    return getPositionUnlocked();
}

double PlaybackEngine::getLength() const
{
    const juce::ScopedLock lock (decoderLock);
    return reader != nullptr ? (double) reader->lengthInSamples / reader->sampleRate : 0.0;
}

bool PlaybackEngine::hasFinished() const
{
    const juce::ScopedLock lock (decoderLock);
    return endFrame >= 0 && framesRead.load (std::memory_order_acquire) >= endFrame;
}

void PlaybackEngine::run()
{
    while (! threadShouldExit())
        if (! decodeBlock())
            wait (20);
}

bool PlaybackEngine::decodeBlock()
{
    const juce::ScopedLock lock (decoderLock);

    if (reader == nullptr || endFrame >= 0 || fifo.getFreeSpace() < blockSize)
        return false;

    const auto ratio = reader->sampleRate / outputRate;
    const auto needed = juce::jmin ((int) std::ceil (blockSize * ratio) + 8, sourceBuffer.getNumSamples());

    if (const auto missing = needed - sourceSamplesHeld; missing > 0)
    {
        // Reading past the end of the track fills the buffer with silence.
        reader->read (&sourceBuffer, sourceSamplesHeld, missing, nextReadSample, true, true);

        if (needsAntiAliasing)
            for (int channel = 0; channel < 2; ++channel)
                for (auto& section : antiAliasing[(size_t) channel])
                    section.processSamples (sourceBuffer.getWritePointer (channel, sourceSamplesHeld), missing);

        nextReadSample += missing;
        sourceSamplesHeld = needed;
    }

    // Smaller than a block only for extreme rates that overflow the source buffer.
    const auto numOutput = juce::jmin (blockSize, (int) ((sourceSamplesHeld - 4) / ratio));
    int used = 0;

    for (int channel = 0; channel < 2; ++channel)
        used = resamplers[(size_t) channel].process (ratio, sourceBuffer.getReadPointer (channel),
                                                    resampledBuffer.getWritePointer (channel), numOutput);

    sourceSamplesHeld -= used;

    for (int channel = 0; channel < 2; ++channel)
    {
        auto* samples = sourceBuffer.getWritePointer (channel);
        std::copy (samples + used, samples + used + sourceSamplesHeld, samples);
    }

    const auto secondsInSegment = (double) reader->lengthInSamples / reader->sampleRate - segmentStartSeconds;
    const auto lastFrame = segmentStartFrame + (juce::int64) (secondsInSegment * outputRate);
    const auto numToWrite = (int) juce::jlimit ((juce::int64) 0, (juce::int64) numOutput, lastFrame - framesWritten);

    {
        const auto scope = fifo.write (numToWrite);

        for (int channel = 0; channel < 2; ++channel)
        {
            if (scope.blockSize1 > 0)
                fifoBuffer.copyFrom (channel, scope.startIndex1, resampledBuffer, channel, 0, scope.blockSize1);

            if (scope.blockSize2 > 0)
                fifoBuffer.copyFrom (channel, scope.startIndex2, resampledBuffer, channel, scope.blockSize1, scope.blockSize2);
        }
    }

    framesWritten += numToWrite;

    if (framesWritten >= lastFrame)
        endFrame = framesWritten;

    return true;
}

int PlaybackEngine::render (float* left, float* right, int numSamples) noexcept
{
    const auto alreadyRead = framesRead.load (std::memory_order_relaxed);

    if (const auto stale = discardBefore.load (std::memory_order_acquire) - alreadyRead; stale > 0)
    {
        const auto toSkip = (int) juce::jmin (stale, (juce::int64) fifo.getNumReady());
        fifo.finishedRead (toSkip);
        framesRead.store (alreadyRead + toSkip, std::memory_order_release);
        currentGain = 0.0f; // fade in from the new position

        if (toSkip < stale)
            return 0;
    }

    // After a pause, one more block is played so that applyVolume() can fade it out.
    if (! playing && currentGain <= 0.0f)
        return 0;

    int numRead = 0;

    {
        const auto scope = fifo.read (juce::jmin (numSamples, fifo.getNumReady()));
        numRead = scope.blockSize1 + scope.blockSize2;

        const auto copy = [&] (float* destination, int channel)
        {
            const auto* source = fifoBuffer.getReadPointer (channel);
            juce::FloatVectorOperations::copy (destination, source + scope.startIndex1, scope.blockSize1);
            juce::FloatVectorOperations::copy (destination + scope.blockSize1, source + scope.startIndex2, scope.blockSize2);
        };

        copy (left, 0);
        copy (right, 1);
    }

    framesRead.fetch_add (numRead, std::memory_order_release);
    return numRead;
}

void PlaybackEngine::applyVolume (float* left, float* right, int numSamples) noexcept
{
    const auto target = playing ? volume.load (std::memory_order_relaxed) : 0.0f;
    const auto step = numSamples > 0 ? (target - currentGain) / (float) numSamples : 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const auto gain = currentGain + step * (float) (i + 1);
        left[i] *= gain;
        right[i] *= gain;
    }

    if (numSamples > 0 || ! playing)
        currentGain = target;
}
