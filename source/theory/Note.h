// A note name, like "C", "Db" or "F#": a letter from C to B, raised or lowered by sharps or flats. Harmo only works
// out note names to show and play a chord; the music itself is kept as intervals from the tonic (AGENTS.md).

#pragma once

#include "theory/Interval.h"

#include <optional>
#include <string>
#include <string_view>

namespace harmo
{
struct Note
{
    // 0 is C, 1 is D, 2 is E, 3 is F, 4 is G, 5 is A, 6 is B.
    int letter = 0;

    // -1 for each flat, +1 for each sharp.
    int accidental = 0;

    // Which of the 12 keys of an octave it is, from 0 (C) to 11 (B), whatever its spelling: "C#" and "Db" are both 1.
    int pitchClass() const;

    // Written as text: "C", "Db", "F#", "Bbb".
    std::string name() const;

    bool operator==(const Note&) const = default;
};

// Reads a note name: a capital letter from A to G, then flats or sharps of one kind. Gives nothing for anything else.
std::optional<Note> parseNote(std::string_view text);

// The note an interval above another, spelled the way a musician would: the letter moves by the interval's degree
// and the sharps or flats make up the rest. F# and a "7" give E#, not F; C and a "b5" give Gb, not F#.
Note transpose(Note note, Interval interval);

// How note names are written on the screen, as the person prefers (decision 15).
enum class Accidentals
{
    sharps,
    flats,
};

// The plain name of one of the 12 keys, from 0 (C) to 11 (B), with sharps (C, C#, D, D#…) or flats (C, Db, D, Eb…).
// Harmo keeps the spelling a musician would use (E#, Abb) for its own work, and shows this plain name.
Note plainNote(int pitchClass, Accidentals accidentals);
} // namespace harmo
