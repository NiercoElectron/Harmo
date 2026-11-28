// Naming a chord from its notes, the way the circle builds it (decision 2): the root as an interval from the tonic,
// and the notes as intervals from the root. In C, the root "2" with the notes 1, b3, 5, b7 is Dm7, degree ii.

#pragma once

#include "theory/Interval.h"
#include "theory/Note.h"

#include <optional>
#include <string>
#include <vector>

namespace harmo
{
// A kind of chord Harmo knows, as a ready shape for the circle (decision 16).
struct ChordShape
{
    // The part of the name after the root: "m7", "ø7", or nothing for a major triad.
    std::string suffix;

    // The text on its button: the suffix, or "maj" for the major triad.
    std::string label;

    // The group it is shown in: "Triads", "Sixths", "Sevenths" or "Ninths".
    std::string group;

    // Its notes as intervals from the root, spelled as a musician would.
    std::vector<Interval> notes;
};

// Every chord Harmo knows, in the order of the ready shapes, group by group.
const std::vector<ChordShape>& chordShapes();

// The part of a chord's name after its root: "m7", "maj7", "sus4", or nothing for a major triad. The notes can come in
// any order. Gives nothing for a set of notes Harmo doesn't know a name for yet.
std::optional<std::string> chordSuffix(const std::vector<Interval>& notes);

// A chord recognized only by how many semitones each note is above the root, as the circle gives them: the circle has
// 12 points and can't tell "b5" from "#4". The chord brings its own spelling: 0, 3 and 6 semitones are a diminished
// chord, so its notes are 1, b3 and b5. A 2 and a 9 are the same point, so 0, 2, 4 and 7 are an add9 chord.
struct ChordMatch
{
    std::string suffix;
    std::vector<Interval> notes;
};

std::optional<ChordMatch> matchChord(const std::vector<int>& semitonesFromRoot);

// The whole name of a chord in a key: the tonic C, the root "2" and the notes 1, b3, 5, b7 give "Dm7".
std::optional<std::string> chordName(Note tonic, Interval root, const std::vector<Interval>& notes);

// The degree of a chord in its key, as a Roman numeral: upper case with a major third or no third, lower case with a
// minor third, "°" when the fifth is also flat and "+" when a major third has a sharp fifth. A root off the scale
// takes its flats or sharps in front: "bVII". The seventh and other added notes don't show, as on the circle.
std::string degreeName(Interval root, const std::vector<Interval>& notes);
} // namespace harmo
