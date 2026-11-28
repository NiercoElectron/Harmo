// Reading the circle of intervals (decisions 2 and 14): which of its 12 points are marked, which one is the root, and
// what chord that makes. A point is a number of semitones above the tonic, from 0 (the tonic, at the top) to 11.
//
// Harmo finds the root by itself: the root it had keeps its place while it still gives a chord a name; otherwise the
// first marked point, going round from the tonic, that gives a name becomes the root. A root chosen by hand (a right
// click) stays while it is marked, named or not. The spelling of each note comes from the chord that was recognized.

#pragma once

#include "theory/Interval.h"

#include <optional>
#include <string>
#include <vector>

namespace harmo
{
// The root as it stands between two readings of the circle.
struct RootChoice
{
    // The point of the root, or nothing before any note is marked.
    std::optional<int> point;

    // True when the root was chosen by hand, so Harmo doesn't move it.
    bool byHand = false;
};

// One marked point, with its interval from the chord's root.
struct CircleNote
{
    int point = 0;
    Interval fromRoot;
};

struct CircleReading
{
    // Where the root is, and how it was chosen. Nothing when no point is marked.
    RootChoice root;

    // The marked points, going round from the tonic, each with its interval from the root.
    std::vector<CircleNote> notes;

    // The part of the chord's name after the root ("m7", "" for a major triad), or nothing if the notes have no name.
    std::optional<std::string> suffix;

    // The notes' intervals from the root, in the same order as notes.
    std::vector<Interval> intervals() const;
};

// Reads the marked points, given the root as it was before. Points outside 0 to 11 are brought into one octave, and a
// point marked twice counts once.
CircleReading readCircle(const std::vector<int>& markedPoints, RootChoice previousRoot);

struct ChordShape;

// The points a ready shape marks with its root on a point (decision 16): a minor seventh on 2 marks 2, 5, 9 and 0.
std::vector<int> placeShape(const ChordShape& shape, int rootPoint);
} // namespace harmo
