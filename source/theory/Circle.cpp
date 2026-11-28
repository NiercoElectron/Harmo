// Reading the circle of intervals. See Circle.h.

#include "theory/Circle.h"

#include "theory/Chord.h"

#include <algorithm>

namespace harmo
{
namespace
{
int wrapOctave(int semitones)
{
    return ((semitones % 12) + 12) % 12;
}

// How far each marked point is above a possible root.
std::vector<int> semitonesFrom(int root, const std::vector<int>& points)
{
    std::vector<int> result;
    for (const int point : points)
        result.push_back(wrapOctave(point - root));
    return result;
}

bool namesAChord(int root, const std::vector<int>& points)
{
    return matchChord(semitonesFrom(root, points)).has_value();
}
} // namespace

std::vector<Interval> CircleReading::intervals() const
{
    std::vector<Interval> result;
    for (const auto& note : notes)
        result.push_back(note.fromRoot);
    return result;
}

CircleReading readCircle(const std::vector<int>& markedPoints, RootChoice previousRoot)
{
    std::vector<int> points;
    for (const int point : markedPoints)
        points.push_back(wrapOctave(point));
    std::sort(points.begin(), points.end());
    points.erase(std::unique(points.begin(), points.end()), points.end());

    CircleReading reading;
    if (points.empty())
        return reading;

    // The root it had stays, if it is still marked and was chosen by hand or still gives a name.
    const bool previousIsMarked =
        previousRoot.point && std::find(points.begin(), points.end(), *previousRoot.point) != points.end();
    if (previousIsMarked && (previousRoot.byHand || namesAChord(*previousRoot.point, points)))
        reading.root = previousRoot;

    // Otherwise the first point, going round from the tonic, that gives a name.
    if (!reading.root.point)
    {
        for (const int point : points)
        {
            if (namesAChord(point, points))
            {
                reading.root = {point, false};
                break;
            }
        }
    }

    // No point gives a name: keep the root it had if it is marked, or else the first marked point.
    if (!reading.root.point)
        reading.root = {previousIsMarked ? *previousRoot.point : points.front(), false};

    const int root = *reading.root.point;
    const auto match = matchChord(semitonesFrom(root, points));
    if (match)
        reading.suffix = match->suffix;

    for (const int point : points)
    {
        const int semitones = wrapOctave(point - root);

        // The recognized chord's spelling, or the circle's own when there is no chord.
        Interval fromRoot = defaultInterval(semitones);
        if (match)
        {
            for (const auto& interval : match->notes)
            {
                if (wrapOctave(interval.semitones()) == semitones)
                    fromRoot = interval;
            }
        }

        reading.notes.push_back({point, fromRoot});
    }

    return reading;
}

std::vector<int> placeShape(const ChordShape& shape, int rootPoint)
{
    std::vector<int> points;
    for (const auto& note : shape.notes)
        points.push_back(wrapOctave(rootPoint + note.semitones()));
    std::sort(points.begin(), points.end());
    points.erase(std::unique(points.begin(), points.end()), points.end());
    return points;
}
} // namespace harmo
