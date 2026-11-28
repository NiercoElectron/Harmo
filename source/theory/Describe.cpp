// What a chord is called on the screen. See Describe.h.

#include "theory/Describe.h"

#include "theory/Chord.h"

namespace harmo
{
ChordDescription describeChord(int tonic, const CircleReading& reading, Accidentals accidentals)
{
    ChordDescription description;
    if (!reading.root.point || reading.notes.empty())
        return description;

    const int root = *reading.root.point;
    description.name = plainNote(tonic + root, accidentals).name();

    if (reading.suffix)
    {
        description.name += *reading.suffix;

        // Degrees keep their flats (bVII), as they are taught (decision 15).
        description.degree = degreeName(defaultInterval(root), reading.intervals());
    }
    else if (reading.notes.size() > 1)
    {
        description.name = "?";
    }

    return description;
}
} // namespace harmo
