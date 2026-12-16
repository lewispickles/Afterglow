#pragma once

#include <utility>

/** Decides when to move on to another visual. It has no clock or audio of its own, so
    the results depend only on what it is given.
*/
class AutoChanger
{
public:
    enum class Mode
    {
        beats,  // on a beat, once enough have gone by, and when a new track starts
        tracks, // only when a new track starts
        time    // every so many seconds
    };

    struct Input
    {
        double seconds = 0.0;       // the time now
        int beatCount = 0;          // goes up by one on each beat
        bool silent = false;
        bool detectGaps = true;     // treat sound after a silence as a new track
    };

    Mode mode = Mode::beats;
    int beatsPerChange = 32;

    /** Call when a new track is known to have started. */
    void trackStarted() noexcept { newTrack = true; }

    /** Starts counting again, such as after a visual is chosen by hand. */
    void restart() noexcept { restarting = true; }

    /** Call many times a second. Returns true when it is time to change. */
    bool update (const Input& input) noexcept
    {
        const auto isNewBeat = input.beatCount != lastBeatCount;
        lastBeatCount = input.beatCount;

        if (std::exchange (restarting, false))
            startCounting (input);

        listenForGap (input);

        if (! isDue (input, isNewBeat, std::exchange (newTrack, false)))
            return false;

        startCounting (input);
        return true;
    }

    static constexpr double secondsPerChange = 30.0;

    // For the beats mode: never faster than the first, and no slower than the second even
    // if the music has no clear beat.
    static constexpr double shortestSeconds = 4.0, longestSeconds = 60.0;

    /** How long a silence between two tracks has to be. */
    static constexpr double gapSeconds = 1.0;

private:
    void startCounting (const Input& input) noexcept
    {
        startSeconds = input.seconds;
        startBeat = input.beatCount;
    }

    void listenForGap (const Input& input) noexcept
    {
        if (input.silent)
        {
            if (! wasSilent)
                silentSince = input.seconds;
        }
        else
        {
            if (wasSilent && hasHeardSound && input.detectGaps && input.seconds - silentSince >= gapSeconds)
                newTrack = true;

            hasHeardSound = true;
        }

        wasSilent = input.silent;
    }

    bool isDue (const Input& input, bool isNewBeat, bool isNewTrack) const noexcept
    {
        const auto elapsed = input.seconds - startSeconds;

        if (mode == Mode::time)
            return elapsed >= secondsPerChange;

        if (isNewTrack)
            return true;

        if (mode == Mode::tracks || input.silent)
            return false;

        return (isNewBeat && input.beatCount - startBeat >= beatsPerChange && elapsed >= shortestSeconds)
                 || elapsed >= longestSeconds;
    }

    double startSeconds = 0.0, silentSince = 0.0;
    int startBeat = 0, lastBeatCount = 0;
    bool restarting = true, newTrack = false, wasSilent = true, hasHeardSound = false;
};
