#pragma once

#include <array>
#include <atomic>

/** Everything the visuals know about the music at one moment. */
struct AnalysisFrame
{
    static constexpr int numBands = 64;
    static constexpr int waveformSize = 2048;

    /** Log-spaced from low to high. Each is 0 to 1, after auto-gain and smoothing. */
    std::array<float, numBands> bands {};

    // Energy in each range, 0 to 1, relative to how loud that range has been lately.
    float bass = 0.0f, mid = 0.0f, treble = 0.0f;

    float beat = 0.0f;      // jumps to 1 on each beat, then fades
    int beatCount = 0;      // goes up by one on each beat
    float bpm = 0.0f;       // 0 until a steady tempo is found

    /** The latest samples as left/right pairs, oldest first. */
    std::array<float, waveformSize * 2> waveform {};
};

/** Passes the newest value from one thread to another without locks.
    Values that are replaced before they are read are skipped.
*/
template <typename Type>
class LatestValue
{
public:
    void write (const Type& value) noexcept
    {
        slots[writing] = value;
        writing = waiting.exchange (writing | isNew, std::memory_order_acq_rel) & indexMask;
    }

    /** The newest value. The reference stays valid until the next call. */
    const Type& read() noexcept
    {
        if ((waiting.load (std::memory_order_relaxed) & isNew) != 0)
            reading = waiting.exchange (reading, std::memory_order_acq_rel) & indexMask;

        return slots[reading];
    }

private:
    static constexpr unsigned isNew = 4, indexMask = 3;

    std::array<Type, 3> slots {};
    unsigned writing = 0, reading = 1;
    std::atomic<unsigned> waiting { 2 };
};
