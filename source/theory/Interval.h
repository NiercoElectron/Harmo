// An interval written as text, like "b3", "5" or "#11": a degree of the major scale raised or lowered by sharps or
// flats. It is how the circle and the .harmo file name the notes of a chord (docs/file-format.md). Keeping the degree
// and the sharps or flats apart, instead of only a number of semitones, keeps the spelling: "b7" and "#6" sound the
// same but are different notes on paper.

#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace harmo
{
struct Interval
{
    // 1 is the root, 3 the third, 5 the fifth, 9 the ninth… up to 13.
    int degree = 1;

    // -1 for each flat, +1 for each sharp.
    int alteration = 0;

    // How many semitones above the root: "b3" is 3, "5" is 7, "#11" is 18.
    int semitones() const;

    // Written back as text, the same way it is read: "b3", "#11".
    std::string text() const;

    bool operator==(const Interval&) const = default;
};

// Reads an interval written as text. Gives nothing if the text isn't one: empty, a degree outside 1 to 13, flats and
// sharps mixed, or anything after the number.
std::optional<Interval> parseInterval(std::string_view text);

// The interval's name on the screen, by its kind and number, with no sharps or flats: R (the root), m2, M2, m3, M3, P4,
// d5, P5, m6, M6, m7, M7, and on to M9, A11, m13 (decision 15). m is minor, M major, P perfect, d diminished and A
// augmented. In Portuguese the same names are T, 2m, 2M, 3m… which come with the translations.
std::string qualityName(Interval interval);

// The circle's own name for a number of semitones from 0 to 11, used when no chord says otherwise: 1, b2, 2, b3, 3, 4,
// b5, 5, b6, 6, b7, 7. Other numbers are brought into one octave first.
Interval defaultInterval(int semitones);

// What a note does in a chord, by its interval from the root. It decides the note's colour on the circle and on the
// instruments (decision 2): a 3 or a b3 is a third, a 7 or a b7 a seventh, and 2, 4, 6, 9, 11 and 13 are "other".
enum class Role
{
    root,
    third,
    fifth,
    seventh,
    other,
};

Role roleOf(Interval interval);
} // namespace harmo
