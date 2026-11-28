// Chord names and degrees. See Chord.h.

#include "theory/Chord.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace harmo
{
namespace
{
struct KnownChord
{
    std::string_view suffix;
    std::vector<std::string_view> notes;
};

// The chords Harmo can name, by their notes as intervals from the root. More are added as the circle needs them.
const std::vector<KnownChord>& knownChords()
{
    static const std::vector<KnownChord> chords{
        {"", {"1", "3", "5"}},
        {"m", {"1", "b3", "5"}},
        {"dim", {"1", "b3", "b5"}},
        {"aug", {"1", "3", "#5"}},
        {"sus2", {"1", "2", "5"}},
        {"sus4", {"1", "4", "5"}},
        {"5", {"1", "5"}},
        {"6", {"1", "3", "5", "6"}},
        {"m6", {"1", "b3", "5", "6"}},
        {"7", {"1", "3", "5", "b7"}},
        {"maj7", {"1", "3", "5", "7"}},
        {"m7", {"1", "b3", "5", "b7"}},
        {"m(maj7)", {"1", "b3", "5", "7"}},
        {"m7b5", {"1", "b3", "b5", "b7"}},
        {"dim7", {"1", "b3", "b5", "bb7"}},
        {"7sus4", {"1", "4", "5", "b7"}},
        {"add9", {"1", "3", "5", "9"}},
        {"m(add9)", {"1", "b3", "5", "9"}},
        {"9", {"1", "3", "5", "b7", "9"}},
        {"maj9", {"1", "3", "5", "7", "9"}},
        {"m9", {"1", "b3", "5", "b7", "9"}},
    };
    return chords;
}

// The notes in one fixed order, lowest first, without repeats, so two chords with the same notes compare equal however
// they were clicked on the circle.
std::vector<std::string> sortedNotes(std::vector<Interval> notes)
{
    std::sort(notes.begin(), notes.end(), [](const Interval& a, const Interval& b) {
        if (a.semitones() != b.semitones())
            return a.semitones() < b.semitones();
        return a.degree < b.degree;
    });
    notes.erase(std::unique(notes.begin(), notes.end()), notes.end());

    std::vector<std::string> texts;
    for (const auto& note : notes)
        texts.push_back(note.text());
    return texts;
}

// Semitones brought into one octave, lowest first, without repeats: what the circle can tell apart.
std::vector<int> pointsOnCircle(std::vector<int> semitones)
{
    for (auto& s : semitones)
        s = ((s % 12) + 12) % 12;
    std::sort(semitones.begin(), semitones.end());
    semitones.erase(std::unique(semitones.begin(), semitones.end()), semitones.end());
    return semitones;
}

bool contains(const std::vector<Interval>& notes, std::string_view text)
{
    return std::any_of(notes.begin(), notes.end(), [text](const Interval& note) { return note.text() == text; });
}
} // namespace

std::optional<std::string> chordSuffix(const std::vector<Interval>& notes)
{
    const auto wanted = sortedNotes(notes);

    for (const auto& chord : knownChords())
    {
        std::vector<Interval> chordNotes;
        for (const auto text : chord.notes)
            chordNotes.push_back(*parseInterval(text));

        if (sortedNotes(chordNotes) == wanted)
            return std::string(chord.suffix);
    }

    return std::nullopt;
}

std::optional<ChordMatch> matchChord(const std::vector<int>& semitonesFromRoot)
{
    const auto wanted = pointsOnCircle(semitonesFromRoot);

    for (const auto& chord : knownChords())
    {
        ChordMatch match{std::string(chord.suffix), {}};
        std::vector<int> points;
        for (const auto text : chord.notes)
        {
            match.notes.push_back(*parseInterval(text));
            points.push_back(match.notes.back().semitones());
        }

        if (pointsOnCircle(points) == wanted)
            return match;
    }

    return std::nullopt;
}

std::optional<std::string> chordName(Note tonic, Interval root, const std::vector<Interval>& notes)
{
    const auto suffix = chordSuffix(notes);
    if (!suffix)
        return std::nullopt;

    return transpose(tonic, root).name() + *suffix;
}

std::string degreeName(Interval root, const std::vector<Interval>& notes)
{
    static constexpr std::array<std::string_view, 7> numerals{"I", "II", "III", "IV", "V", "VI", "VII"};

    std::string result;
    if (root.alteration < 0)
        result.append(static_cast<size_t>(-root.alteration), 'b');
    else
        result.append(static_cast<size_t>(root.alteration), '#');

    std::string numeral(numerals[static_cast<size_t>((root.degree - 1) % 7)]);

    const bool minorThird = contains(notes, "b3");
    const bool majorThird = contains(notes, "3");

    if (minorThird)
    {
        for (auto& c : numeral)
            c = static_cast<char>(c - 'A' + 'a');
    }
    result += numeral;

    if (minorThird && contains(notes, "b5"))
        result += "°";
    else if (majorThird && contains(notes, "#5"))
        result += "+";

    return result;
}
} // namespace harmo
