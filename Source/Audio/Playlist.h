#pragma once

#include <juce_core/juce_core.h>

#include <vector>

/** An ordered list of files with shuffle and repeat. It knows nothing about playback. */
class Playlist
{
public:
    enum class Repeat { off, all, one };

    /** Adds files to the end and returns the index of the first one. */
    int add (const juce::Array<juce::File>&);
    void remove (int index);
    void clear();

    int size() const noexcept                       { return (int) files.size(); }
    const juce::File& getFile (int index) const     { return files[(size_t) index]; }

    /** The current track, or -1 if there isn't one. */
    int getCurrent() const noexcept                 { return position >= 0 ? order[(size_t) position] : -1; }
    void setCurrent (int index);

    /** Moves to the next track and returns its index, or -1 at the end of the list.
        Repeat-one only applies when the track ended by itself.
    */
    int next (bool trackEndedByItself);
    int previous();

    void setShuffle (bool);
    bool isShuffled() const noexcept                { return shuffled; }
    void setRepeat (Repeat newRepeat) noexcept      { repeat = newRepeat; }
    Repeat getRepeat() const noexcept               { return repeat; }

private:
    void shuffleFrom (int firstPosition);

    std::vector<juce::File> files;
    std::vector<int> order;     // the play order, as indices into files
    int position = -1;          // an index into order
    bool shuffled = false;
    Repeat repeat = Repeat::off;
    juce::Random random;
};
