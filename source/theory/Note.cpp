// Note names and moving a note by an interval. See Note.h.

#include "theory/Note.h"

#include <array>

namespace harmo
{
namespace
{
// The pitch class of each letter with no sharp or flat: C D E F G A B.
constexpr std::array<int, 7> naturalPitch{0, 2, 4, 5, 7, 9, 11};
constexpr std::string_view letters = "CDEFGAB";

// The remainder that stays from 0 to 11 also for negative numbers, unlike %.
int wrapOctave(int pitch)
{
    return ((pitch % 12) + 12) % 12;
}
} // namespace

int Note::pitchClass() const
{
    return wrapOctave(naturalPitch[static_cast<size_t>(letter)] + accidental);
}

std::string Note::name() const
{
    std::string result(1, letters[static_cast<size_t>(letter)]);
    if (accidental < 0)
        result.append(static_cast<size_t>(-accidental), 'b');
    else
        result.append(static_cast<size_t>(accidental), '#');
    return result;
}

std::optional<Note> parseNote(std::string_view text)
{
    if (text.empty())
        return std::nullopt;

    const auto letter = letters.find(text[0]);
    if (letter == std::string_view::npos)
        return std::nullopt;

    Note note;
    note.letter = static_cast<int>(letter);

    for (size_t position = 1; position < text.size(); ++position)
    {
        const char c = text[position];
        if ((c != 'b' && c != '#') || c != text[1])
            return std::nullopt;
        note.accidental += c == 'b' ? -1 : 1;
    }

    return note;
}

Note transpose(Note note, Interval interval)
{
    // The letter follows the degree: a third above C is some kind of E, whatever its sharps or flats.
    Note result;
    result.letter = (note.letter + interval.degree - 1) % 7;

    // The sharps or flats make the pitch right. The difference is kept between -6 and +5 semitones, so a note a
    // little above its letter gets sharps and one a little below gets flats.
    const int target = wrapOctave(note.pitchClass() + interval.semitones());
    int difference = wrapOctave(target - naturalPitch[static_cast<size_t>(result.letter)]);
    if (difference > 6)
        difference -= 12;
    result.accidental = difference;

    return result;
}

Note plainNote(int pitchClass, Accidentals accidentals)
{
    // The black keys of a piano are the only ones with two names: each as a sharp and as a flat.
    static constexpr std::array<Note, 12> withSharps{{
        {0, 0},
        {0, 1},
        {1, 0},
        {1, 1},
        {2, 0},
        {3, 0},
        {3, 1},
        {4, 0},
        {4, 1},
        {5, 0},
        {5, 1},
        {6, 0},
    }};
    static constexpr std::array<Note, 12> withFlats{{
        {0, 0},
        {1, -1},
        {1, 0},
        {2, -1},
        {2, 0},
        {3, 0},
        {4, -1},
        {4, 0},
        {5, -1},
        {5, 0},
        {6, -1},
        {6, 0},
    }};

    const auto key = static_cast<size_t>(wrapOctave(pitchClass));
    return accidentals == Accidentals::sharps ? withSharps[key] : withFlats[key];
}
} // namespace harmo
