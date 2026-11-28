// What is on the circle: the tonic, the marked points and the root. It lives in the processor, not in the window,
// because a DAW closes and opens the plugin's window whenever the person wants: the circle must still be there.
// Only the window reads and changes it, on JUCE's message thread; the audio thread never touches it.

#pragma once

#include "theory/Chord.h"
#include "theory/Circle.h"

#include <array>
#include <optional>
#include <vector>

struct CircleState
{
    // The tonic, as one of the 12 keys from 0 (C) to 11 (B). Its name, with sharps or flats, is the person's
    // preference (decision 15).
    int tonic = 0;

    // Which of the 12 points are marked, from the tonic (0) going round.
    std::array<bool, 12> marked{};

    // The root, as the last reading of the circle left it.
    harmo::RootChoice root;

    // The ready shape on the circle, by its place in harmo::chordShapes(), while the notes are still that shape
    // (decision 16). A right click then carries the shape to another root; a left click that changes the notes ends it.
    std::optional<size_t> shape;

    // Puts a ready shape on the circle with its root on a point, in place of the notes that were there.
    void placeShape(size_t shapeIndex, int rootPoint)
    {
        marked = {};
        for (const int point : harmo::placeShape(harmo::chordShapes().at(shapeIndex), rootPoint))
            marked[static_cast<size_t>(point)] = true;
        // The shape says where its root is, so Harmo keeps it there without the ring of a root chosen by hand.
        root = {rootPoint, false};
        shape = shapeIndex;
    }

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
