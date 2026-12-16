#include "Playlist.h"

#include <algorithm>
#include <numeric>

int Playlist::add (const juce::Array<juce::File>& newFiles)
{
    const auto first = size();

    for (const auto& file : newFiles)
    {
        order.push_back (size());
        files.push_back (file);
    }

    // Mix the new tracks in with those that haven't played yet.
    if (shuffled)
        shuffleFrom (position + 1);

    return first;
}

void Playlist::remove (int index)
{
    if (! juce::isPositiveAndBelow (index, size()))
        return;

    const auto removed = (int) std::distance (order.begin(), std::find (order.begin(), order.end(), index));

    files.erase (files.begin() + index);
    order.erase (order.begin() + removed);

    for (auto& entry : order)
        if (entry > index)
            --entry;

    // Removing the current track steps back, so next() plays the one that followed it.
    if (removed <= position)
        --position;
}

void Playlist::clear()
{
    files.clear();
    order.clear();
    position = -1;
}

void Playlist::setCurrent (int index)
{
    const auto found = std::find (order.begin(), order.end(), index);

    if (found == order.end())
        return;

    const auto chosen = (int) std::distance (order.begin(), found);

    if (shuffled && chosen > position)
    {
        // Play the chosen track now without skipping any that haven't played yet.
        ++position;
        std::rotate (order.begin() + position, order.begin() + chosen, order.begin() + chosen + 1);
        return;
    }

    position = chosen;
}

int Playlist::next (bool trackEndedByItself)
{
    if (files.empty())
        return -1;

    if (trackEndedByItself && repeat == Repeat::one && position >= 0)
        return getCurrent();

    if (position + 1 < size())
    {
        ++position;
        return getCurrent();
    }

    if (repeat != Repeat::all)
        return -1;

    if (shuffled)
    {
        const auto last = getCurrent();
        shuffleFrom (0);

        // Don't play the same track twice in a row.
        if (size() > 1 && order.front() == last)
            std::swap (order.front(), order.back());
    }

    position = 0;
    return getCurrent();
}

int Playlist::previous()
{
    if (files.empty())
        return -1;

    if (position > 0)
        --position;
    else
        position = repeat == Repeat::all ? size() - 1 : 0;

    return getCurrent();
}

void Playlist::setShuffle (bool shouldShuffle)
{
    if (shuffled == shouldShuffle)
        return;

    const auto current = getCurrent();
    shuffled = shouldShuffle;
    std::iota (order.begin(), order.end(), 0);

    if (! shuffled)
    {
        position = current;
        return;
    }

    position = -1;

    if (current >= 0)
    {
        std::swap (order[0], order[(size_t) current]);
        position = 0;
    }

    shuffleFrom (position + 1);
}

void Playlist::shuffleFrom (int firstPosition)
{
    for (int i = size() - 1; i > firstPosition; --i)
        std::swap (order[(size_t) i], order[(size_t) random.nextInt ({ firstPosition, i + 1 })]);
}
