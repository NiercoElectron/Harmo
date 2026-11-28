// What a chord is called on the screen, the same in the middle of the circle and in the progression: its name, written
// with the sharps or flats the person prefers (decision 15), and its degree in the key.

#pragma once

#include "theory/Circle.h"
#include "theory/Note.h"

#include <string>

namespace harmo
{
struct ChordDescription
{
    // "Dm7"; the note's name when one note is marked; "?" when the notes have no name; empty when nothing is marked.
    std::string name;

    // "ii", "bVII", "vii°" when the chord has a name; empty otherwise.
    std::string degree;
};

ChordDescription describeChord(int tonic, const CircleReading& reading, Accidentals accidentals);
} // namespace harmo
