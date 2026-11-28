// Scales and their chords. See Scale.h.

#include "theory/Scale.h"

#include <algorithm>

namespace harmo
{
const std::array<ModeInfo, 7>& modes()
{
    static const std::array<ModeInfo, 7> all{{
        {Mode::major, "Major", {0, 2, 4, 5, 7, 9, 11}},
        {Mode::dorian, "Dorian", {0, 2, 3, 5, 7, 9, 10}},
        {Mode::phrygian, "Phrygian", {0, 1, 3, 5, 7, 8, 10}},
        {Mode::lydian, "Lydian", {0, 2, 4, 6, 7, 9, 11}},
        {Mode::mixolydian, "Mixolydian", {0, 2, 4, 5, 7, 9, 10}},
        {Mode::minor, "Minor", {0, 2, 3, 5, 7, 8, 10}},
        {Mode::locrian, "Locrian", {0, 1, 3, 5, 6, 8, 10}},
    }};
    return all;
}

const ModeInfo& modeInfo(Mode mode)
{
    for (const auto& info : modes())
    {
        if (info.mode == mode)
            return info;
    }
    return modes().front();
}

bool inScale(Mode mode, int point)
{
    const auto& points = modeInfo(mode).points;
    const int wrapped = ((point % 12) + 12) % 12;
    return std::find(points.begin(), points.end(), wrapped) != points.end();
}

DiatonicChord diatonicChord(Mode mode, int degree, bool withSeventh)
{
    const auto& points = modeInfo(mode).points;
    const int first = (((degree - 1) % 7) + 7) % 7;

    // Every other note of the scale, from the degree: the root, the third, the fifth and the seventh.
    DiatonicChord chord;
    chord.root = points[static_cast<size_t>(first)];
    const int notes = withSeventh ? 4 : 3;
    for (int i = 0; i < notes; ++i)
        chord.points.push_back(points[static_cast<size_t>((first + 2 * i) % 7)]);
    return chord;
}
} // namespace harmo
