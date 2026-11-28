// Small helpers that keep the tests of the music theory short and readable.

#pragma once

#include "theory/Interval.h"
#include "theory/Note.h"

#include <initializer_list>
#include <string_view>
#include <vector>

namespace harmo::test
{
// Reads an interval the test knows is valid.
inline Interval interval(std::string_view text)
{
    return parseInterval(text).value();
}

// Reads a note the test knows is valid.
inline Note note(std::string_view text)
{
    return parseNote(text).value();
}

// The notes of a chord as the circle would give them: notes({"1", "b3", "5", "b7"}).
inline std::vector<Interval> notes(std::initializer_list<std::string_view> texts)
{
    std::vector<Interval> result;
    for (const auto text : texts)
        result.push_back(interval(text));
    return result;
}
} // namespace harmo::test
