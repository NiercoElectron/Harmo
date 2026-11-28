// Which notes are played for a chord. See Voicing.h.

#include "theory/Voicing.h"

#include <algorithm>

namespace harmo
{
namespace
{
// The first MIDI note at or above the lowest one with this key (0 is C, 11 is B).
int firstAtOrAbove(int lowest, int key)
{
    const int step = (((key - lowest) % 12) + 12) % 12;
    return lowest + step;
}
} // namespace

std::vector<int> voiceChord(int tonic, const CircleReading& reading)
{
    std::vector<int> notes;
    if (!reading.root.point || reading.notes.empty())
        return notes;

    notes.push_back(firstAtOrAbove(bassLowest, tonic + *reading.root.point));

    std::vector<int> chord;
    for (const auto& note : reading.notes)
        chord.push_back(firstAtOrAbove(chordLowest, tonic + note.point));
    std::sort(chord.begin(), chord.end());

    notes.insert(notes.end(), chord.begin(), chord.end());
    return notes;
}
} // namespace harmo
