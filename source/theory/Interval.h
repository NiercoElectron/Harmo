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
} // namespace harmo
