// Reading, writing and measuring intervals. See Interval.h.

#include "theory/Interval.h"

#include <array>

namespace harmo
{
namespace
{
// Semitones from the root to each degree of the major scale: 1, 2, 3, 4, 5, 6, 7. Every interval is measured from it,
// so "3" is a major third and "b3" one semitone less.
constexpr std::array<int, 7> majorScale{0, 2, 4, 5, 7, 9, 11};

constexpr int highestDegree = 13;
} // namespace

int Interval::semitones() const
{
    // Degrees above 7 are the same notes an octave higher: 9 is 2 plus an octave.
    const int step = (degree - 1) % 7;
    const int octaves = (degree - 1) / 7;
    return majorScale[static_cast<size_t>(step)] + 12 * octaves + alteration;
}

std::string Interval::text() const
{
    std::string result;
    if (alteration < 0)
        result.append(static_cast<size_t>(-alteration), 'b');
    else
        result.append(static_cast<size_t>(alteration), '#');
    result += std::to_string(degree);
    return result;
}

std::optional<Interval> parseInterval(std::string_view text)
{
    Interval interval;
    size_t position = 0;

    // The flats or the sharps come first, all of the same kind.
    while (position < text.size() && (text[position] == 'b' || text[position] == '#'))
    {
        if (position > 0 && text[position] != text[0])
            return std::nullopt;
        interval.alteration += text[position] == 'b' ? -1 : 1;
        ++position;
    }

    // Then the degree, and nothing after it.
    if (position == text.size())
        return std::nullopt;

    int degree = 0;
    for (; position < text.size(); ++position)
    {
        const char c = text[position];
        if (c < '0' || c > '9')
            return std::nullopt;
        degree = degree * 10 + (c - '0');
        if (degree > highestDegree)
            return std::nullopt;
    }

    if (degree < 1)
        return std::nullopt;

    interval.degree = degree;
    return interval;
}

std::string qualityName(Interval interval)
{
    if (interval.degree == 1 && interval.alteration == 0)
        return "R";

    // Unisons, fourths and fifths (and their octaves: 8, 11, 12) are perfect; the others are major or minor.
    const int step = (interval.degree - 1) % 7;
    const bool perfect = step == 0 || step == 3 || step == 4;

    // How far the interval is from its plain form: perfect, or major.
    const int alteration = interval.alteration;
    std::string kind;
    if (perfect)
    {
        if (alteration == 0)
            kind = "P";
        else if (alteration < 0)
            kind = std::string(static_cast<size_t>(-alteration), 'd');
        else
            kind = std::string(static_cast<size_t>(alteration), 'A');
    }
    else
    {
        // A major interval a semitone smaller is minor; smaller still, diminished.
        if (alteration == 0)
            kind = "M";
        else if (alteration == -1)
            kind = "m";
        else if (alteration < -1)
            kind = std::string(static_cast<size_t>(-alteration - 1), 'd');
        else
            kind = std::string(static_cast<size_t>(alteration), 'A');
    }

    return kind + std::to_string(interval.degree);
}

Interval defaultInterval(int semitones)
{
    // Flats rather than sharps, as most chord charts write them; b5 rather than #4, as on the circle (decision 14).
    static constexpr std::array<Interval, 12> names{{
        {1, 0},
        {2, -1},
        {2, 0},
        {3, -1},
        {3, 0},
        {4, 0},
        {5, -1},
        {5, 0},
        {6, -1},
        {6, 0},
        {7, -1},
        {7, 0},
    }};
    return names[static_cast<size_t>(((semitones % 12) + 12) % 12)];
}

Role roleOf(Interval interval)
{
    if (interval.degree == 1)
        return Role::root;

    switch (interval.degree % 7)
    {
    case 3:
        return Role::third;
    case 5:
        return Role::fifth;
    case 0:
        return Role::seventh;
    default:
        return Role::other;
    }
}
} // namespace harmo
