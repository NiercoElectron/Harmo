// What could come next after a chord. See Suggest.h.

#include "theory/Suggest.h"

#include "theory/Chord.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace harmo
{
namespace
{
// How many of each kind, so the row stays short enough to read at a glance.
constexpr size_t mostInKey = 4;
constexpr size_t mostSecondaryDominants = 3;
constexpr size_t mostBorrowed = 3;
constexpr size_t mostTritoneSubstitutions = 2;

// The arrow in "ii → V", written by its UTF-8 bytes so the source file stays plain text.
const std::string arrow = "\xE2\x86\x92";

int wrap(int point)
{
    return ((point % 12) + 12) % 12;
}

// A way for the root to move, the strongest first: how many notes of the scale it moves up when the root is in the
// scale, and otherwise how many semitones (the first one that lands on a note of the scale is taken).
struct Move
{
    std::string_view name;
    int scaleSteps;
    std::array<int, 2> semitones;
};

constexpr std::array<Move, 5> moves{{
    {"down a fifth", 3, {5, 5}},
    {"up a fifth", 4, {7, 7}},
    {"up a step", 1, {2, 1}},
    {"down a step", 6, {10, 11}},
    {"down a third", 5, {9, 8}},
}};

// Where a tritone substitution resolves (Db7 to C). Only by semitones: in a scale it is rarely a note of the scale.
constexpr Move halfStepDown{"a half step down", 0, {11, 11}};

struct Candidate
{
    int root = 0;
    std::vector<int> points;
};

std::vector<int> sortedPoints(std::vector<int> points)
{
    for (auto& point : points)
        point = wrap(point);
    std::sort(points.begin(), points.end());
    points.erase(std::unique(points.begin(), points.end()), points.end());
    return points;
}

bool sameChord(const Candidate& a, const Candidate& b)
{
    return wrap(a.root) == wrap(b.root) && sortedPoints(a.points) == sortedPoints(b.points);
}

// A triad whose fifth is diminished. Stacked thirds put the fifth third in the list.
bool diminished(const std::vector<int>& points)
{
    return points.size() >= 3 && wrap(points[2] - points[0]) == 6;
}

bool allInScale(Mode mode, const std::vector<int>& points)
{
    return std::all_of(points.begin(), points.end(), [mode](int point) { return inScale(mode, point); });
}

std::vector<int> dominantSeventh(int root)
{
    return {wrap(root), wrap(root + 4), wrap(root + 7), wrap(root + 10)};
}

// The degree in the key, as the progression shows it: "ii", "bVII". Empty when the notes have no name.
std::string degreeOf(const CircleReading& reading)
{
    if (!reading.suffix || !reading.root.point)
        return {};
    return degreeName(defaultInterval(*reading.root.point), reading.intervals());
}

std::string degreeOf(const Candidate& chord)
{
    return degreeOf(readCircle(sortedPoints(chord.points), RootChoice{chord.root, false}));
}
} // namespace

std::vector<Suggestion> suggestNext(Mode mode, const CircleReading& chord)
{
    std::vector<Suggestion> result;
    if (!chord.root.point || chord.notes.empty())
        return result;

    Candidate current{wrap(*chord.root.point), {}};
    for (const auto& note : chord.notes)
        current.points.push_back(note.point);

    const auto intervals = chord.intervals();
    const bool withSeventh = std::any_of(intervals.begin(), intervals.end(),
                                         [](const Interval& interval) { return roleOf(interval) == Role::seventh; });

    // A major third and a minor seventh over the root: a dominant seventh, which wants to resolve.
    const auto fromRoot = [&current](int semitones) {
        return std::any_of(current.points.begin(), current.points.end(),
                           [&](int point) { return wrap(point - current.root) == semitones; });
    };
    const bool dominant = fromRoot(4) && fromRoot(10);

    // A chord is offered once, and never the chord already there.
    const auto taken = [&](const Candidate& candidate) {
        if (sameChord(candidate, current))
            return true;
        return std::any_of(result.begin(), result.end(), [&](const Suggestion& suggestion) {
            return sameChord(candidate, {suggestion.root, suggestion.points});
        });
    };
    const auto add = [&result](SuggestionKind kind, const Candidate& candidate, std::string label,
                               std::string explanation) {
        result.push_back({kind, candidate.root, candidate.points, std::move(label), std::move(explanation)});
    };

    // In the key: the chords of the scale the root moves to. A diminished triad is left out: it is rarely the next
    // chord in the music people make with Harmo, and it sounds like a dominant without its root.
    const auto& scale = modeInfo(mode).points;
    const auto place = std::find(scale.begin(), scale.end(), current.root);
    const bool rootInScale = place != scale.end();
    const auto from = degreeOf(chord);

    std::vector<Move> order(moves.begin(), moves.end());
    if (dominant)
        order.insert(order.begin() + 1, halfStepDown);

    std::vector<Candidate> targets;
    for (const auto& move : order)
    {
        if (targets.size() == mostInKey)
            break;

        std::vector<int> degrees;
        if (rootInScale && move.scaleSteps > 0)
        {
            degrees.push_back(static_cast<int>((place - scale.begin() + move.scaleSteps) % 7) + 1);
        }
        else
        {
            for (const int semitones : move.semitones)
            {
                const auto found = std::find(scale.begin(), scale.end(), wrap(current.root + semitones));
                if (found != scale.end())
                    degrees.push_back(static_cast<int>(found - scale.begin()) + 1);
            }
        }

        for (const int degree : degrees)
        {
            const auto diatonic = diatonicChord(mode, degree, withSeventh);
            const Candidate candidate{diatonic.root, diatonic.points};
            if (diminished(candidate.points) || taken(candidate))
                continue;

            const auto to = degreeOf(candidate);
            add(SuggestionKind::inKey, candidate, (from.empty() ? "" : from + " ") + arrow + " " + to,
                "In the key: the root goes " + std::string(move.name) + ".");
            targets.push_back(candidate);
            break;
        }
    }

    // Secondary dominants: the V7 of each chord above, so it is reached through its own dominant.
    size_t count = 0;
    for (const auto& target : targets)
    {
        if (count == mostSecondaryDominants)
            break;

        const Candidate candidate{wrap(target.root + 7), dominantSeventh(target.root + 7)};
        if (allInScale(mode, candidate.points) || taken(candidate))
            continue;

        const auto to = degreeOf(target);
        add(SuggestionKind::secondaryDominant, candidate, target.root == 0 ? "V7" : "V7/" + to,
            "The dominant seventh of " + to + ": it leads to " + to + ", a fifth down.");
        ++count;
    }

    // Borrowed chords, from the scale with the other third on the same tonic, the most used first.
    const bool majorThird = inScale(mode, 4);
    const Mode parallel = majorThird ? Mode::minor : Mode::major;
    const std::vector<int> borrowedDegrees = majorThird ? std::vector<int>{4, 7, 6, 3} : std::vector<int>{5, 4};
    count = 0;
    for (const int degree : borrowedDegrees)
    {
        if (count == mostBorrowed)
            break;

        const auto diatonic = diatonicChord(parallel, degree, withSeventh);
        const Candidate candidate{diatonic.root, diatonic.points};
        if (allInScale(mode, candidate.points) || diminished(candidate.points) || taken(candidate))
            continue;

        add(SuggestionKind::borrowed, candidate, degreeOf(candidate) + (majorThird ? " from minor" : " from major"),
            majorThird ? "Borrowed from the minor scale on the same tonic."
                       : "Borrowed from the major scale on the same tonic.");
        ++count;
    }

    // Tritone substitutions: in place of a chord's V7, the dominant seventh a tritone away, which resolves a half step
    // down. The one going home comes first, as it is the one most used.
    auto homeFirst = targets;
    std::stable_partition(homeFirst.begin(), homeFirst.end(), [](const Candidate& target) { return target.root == 0; });
    count = 0;
    for (const auto& target : homeFirst)
    {
        if (count == mostTritoneSubstitutions)
            break;

        const Candidate candidate{wrap(target.root + 1), dominantSeventh(target.root + 1)};
        if (taken(candidate))
            continue;

        const auto to = degreeOf(target);
        add(SuggestionKind::tritoneSubstitution, candidate, target.root == 0 ? "subV7" : "subV7/" + to,
            "Tritone substitution: in place of the V7 of " + to + ", the dominant seventh a tritone away, which goes "
            "down a half step to " + to + ".");
        ++count;
    }

    return result;
}
} // namespace harmo
