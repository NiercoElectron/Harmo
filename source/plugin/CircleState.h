// What is on the circle: the tonic, the marked points and the root. It lives in the processor, not in the window,
// because a DAW closes and opens the plugin's window whenever the person wants: the circle must still be there.
// Only the window reads and changes it, on JUCE's message thread; the audio thread never touches it.

#pragma once

#include "theory/Circle.h"

#include <array>
#include <vector>

struct CircleState
{
    // The tonic's place in tonicNames(), from 0 (C) to 11 (B).
    int tonic = 0;

    // Which of the 12 points are marked, from the tonic (0) going round.
    std::array<bool, 12> marked{};

    // The root, as the last reading of the circle left it.
    harmo::RootChoice root;

    std::vector<int> markedPoints() const
    {
        std::vector<int> points;
        for (int point = 0; point < 12; ++point)
        {
            if (marked[static_cast<size_t>(point)])
                points.push_back(point);
        }
        return points;
    }
};

// The tonics the selector offers, spelled as key signatures usually are.
inline const std::array<const char*, 12>& tonicNames()
{
    static const std::array<const char*, 12> names{"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return names;
}
