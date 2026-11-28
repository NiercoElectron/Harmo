// The scales a song can be in, and the chords on each of their degrees (decision 18). The seven modes of the major
// scale: major (Ionian), Dorian, Phrygian, Lydian, Mixolydian, minor (Aeolian) and Locrian. A scale is its seven
// points on the circle, as semitones above the tonic.

#pragma once

#include <array>
#include <string_view>
#include <vector>

namespace harmo
{
enum class Mode
{
    major,
    dorian,
    phrygian,
    lydian,
    mixolydian,
    minor,
    locrian,
};

struct ModeInfo
{
    Mode mode;
    std::string_view name;
    std::array<int, 7> points;
};

// The seven modes, in the order the scale selector shows them.
const std::array<ModeInfo, 7>& modes();

const ModeInfo& modeInfo(Mode mode);

// True when a point of the circle (0 to 11 semitones above the tonic) is in the scale.
bool inScale(Mode mode, int point);

// The chord on a degree of the scale (1 to 7), made by stacking thirds inside the scale: the triad, or with the
// seventh too. In major, 2 is D, F, A (Dm) and 5 with the seventh is G, B, D, F (G7).
struct DiatonicChord
{
    // The root's point on the circle.
    int root = 0;

    // Every point of the chord, the root first.
    std::vector<int> points;
};

DiatonicChord diatonicChord(Mode mode, int degree, bool withSeventh);
} // namespace harmo
