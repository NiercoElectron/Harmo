// Chord names and degrees. See Chord.h.

#include "theory/Chord.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace harmo
{
namespace
{
struct ShapeText
{
    std::string_view suffix;
    std::string_view group;
    std::vector<std::string_view> notes;
};

// The chords Harmo can name, by their notes as intervals from the root, in the groups and the order the ready shapes
// are shown in (decision 16). More are added as the circle needs them.
std::vector<ChordShape> makeShapes()
{
    static const std::vector<ShapeText> texts{
        {"", "Triads", {"1", "3", "5"}},
        {"m", "Triads", {"1", "b3", "5"}},
        {"dim", "Triads", {"1", "b3", "b5"}},
        {"aug", "Triads", {"1", "3", "#5"}},
        {"sus2", "Triads", {"1", "2", "5"}},
        {"sus4", "Triads", {"1", "4", "5"}},
        {"5", "Triads", {"1", "5"}},
        {"6", "Sixths", {"1", "3", "5", "6"}},
        {"m6", "Sixths", {"1", "b3", "5", "6"}},
        {"7", "Sevenths", {"1", "3", "5", "b7"}},
        {"maj7", "Sevenths", {"1", "3", "5", "7"}},
        {"m7", "Sevenths", {"1", "b3", "5", "b7"}},
        {"m(maj7)", "Sevenths", {"1", "b3", "5", "7"}},
        // The half-diminished chord, written ø7 rather than m7b5 (decision 16).
        {"ø7", "Sevenths", {"1", "b3", "b5", "b7"}},
        {"dim7", "Sevenths", {"1", "b3", "b5", "bb7"}},
        {"7sus4", "Sevenths", {"1", "4", "5", "b7"}},
        {"add9", "Ninths", {"1", "3", "5", "9"}},
        {"m(add9)", "Ninths", {"1", "b3", "5", "9"}},
        {"9", "Ninths", {"1", "3", "5", "b7", "9"}},
        {"maj9", "Ninths", {"1", "3", "5", "7", "9"}},
        {"m9", "Ninths", {"1", "b3", "5", "b7", "9"}},
    };

    std::vector<ChordShape> shapes;
    for (const auto& text : texts)
    {
        ChordShape shape;
        shape.suffix = std::string(text.suffix);
        shape.label = text.suffix.empty() ? "maj" : std::string(text.suffix);
        shape.group = std::string(text.group);
        for (const auto note : text.notes)
            shape.notes.push_back(*parseInterval(note));
        shapes.push_back(shape);
    }
    return shapes;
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

const std::vector<ChordShape>& chordShapes()
{
    static const std::vector<ChordShape> shapes = makeShapes();
    return shapes;
}

std::optional<std::string> chordSuffix(const std::vector<Interval>& notes)
{
    const auto wanted = sortedNotes(notes);

    for (const auto& shape : chordShapes())
    {
        if (sortedNotes(shape.notes) == wanted)
            return shape.suffix;
    }

    return std::nullopt;
}

std::optional<ChordMatch> matchChord(const std::vector<int>& semitonesFromRoot)
{
    const auto wanted = pointsOnCircle(semitonesFromRoot);

    for (const auto& shape : chordShapes())
    {
        std::vector<int> points;
        for (const auto& note : shape.notes)
            points.push_back(note.semitones());

        if (pointsOnCircle(points) == wanted)
            return ChordMatch{shape.suffix, shape.notes};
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
