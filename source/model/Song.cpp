// The song being built. See Song.h.

#include "model/Song.h"

#include "theory/Chord.h"

#include <algorithm>

namespace harmo
{
namespace
{
// The ready shape a chord's notes are, if any, so a chord added with the keys 1 to 7 lights its shape (decision 16).
std::optional<size_t> shapeOf(const CircleReading& reading)
{
    if (!reading.suffix)
        return std::nullopt;
    const auto& shapes = chordShapes();
    for (size_t i = 0; i < shapes.size(); ++i)
    {
        if (shapes[i].suffix == *reading.suffix)
            return i;
    }
    return std::nullopt;
}
} // namespace

int TimeSignature::beatsPerBar() const
{
    // Compound time (6/8, 9/8, 12/8) counts dotted quarters, three eighths to a beat.
    if (bottom == 8 && top % 3 == 0 && top > 3)
        return top / 3;
    return top;
}

std::string TimeSignature::text() const
{
    return std::to_string(top) + "/" + std::to_string(bottom);
}

const std::array<TimeSignature, 4>& timeSignatures()
{
    static const std::array<TimeSignature, 4> all{{{4, 4}, {3, 4}, {2, 4}, {6, 8}}};
    return all;
}

std::vector<int> ProgressionChord::markedPoints() const
{
    std::vector<int> points;
    for (int point = 0; point < 12; ++point)
    {
        if (marked[static_cast<size_t>(point)])
            points.push_back(point);
    }
    return points;
}

bool ProgressionChord::isEmpty() const
{
    for (const bool m : marked)
    {
        if (m)
            return false;
    }
    return true;
}

CircleReading ProgressionChord::read()
{
    auto reading = readCircle(markedPoints(), root);
    root = reading.root;
    return reading;
}

void ProgressionChord::placeShape(size_t shapeIndex, int rootPoint)
{
    marked = {};
    for (const int point : harmo::placeShape(chordShapes().at(shapeIndex), rootPoint))
        marked[static_cast<size_t>(point)] = true;

    // The shape says where its root is, so Harmo keeps it there without the ring of a root chosen by hand.
    root = {rootPoint, false};
    shape = shapeIndex;
}

ProgressionChord* Song::selectedChord()
{
    if (!selected || *selected >= chords.size())
        return nullptr;
    return &chords[*selected];
}

void Song::insert(ProgressionChord chord)
{
    const size_t place = selected ? std::min(*selected + 1, chords.size()) : chords.size();
    chords.insert(chords.begin() + static_cast<std::ptrdiff_t>(place), chord);
    selected = place;
}

void Song::addCopy()
{
    if (auto* chord = selectedChord())
        insert(*chord);
    else
        addDegree(1, false);
}

void Song::addDegree(int degree, bool withSeventh)
{
    const auto diatonic = diatonicChord(mode, degree, withSeventh);
    addChord(diatonic.root, diatonic.points);
}

void Song::addChord(int root, const std::vector<int>& points)
{
    ProgressionChord chord;
    for (const int point : points)
        chord.marked[static_cast<size_t>(((point % 12) + 12) % 12)] = true;
    chord.root = {root, false};
    chord.shape = shapeOf(chord.read());
    chord.beats = time.beatsPerBar();

    insert(chord);
}

void Song::removeSelected()
{
    if (!selectedChord())
        return;

    chords.erase(chords.begin() + static_cast<std::ptrdiff_t>(*selected));
    if (chords.empty())
        selected.reset();
    else if (*selected >= chords.size())
        selected = chords.size() - 1;
}

void Song::remove(size_t chord)
{
    if (chord >= chords.size())
        return;
    if (selected == chord)
    {
        removeSelected();
        return;
    }

    chords.erase(chords.begin() + static_cast<std::ptrdiff_t>(chord));

    // The chords after the one removed moved back by one, the selected one too.
    if (selected && *selected > chord)
        selected = *selected - 1;
}

void Song::move(size_t from, size_t to)
{
    if (from >= chords.size() || to > chords.size())
        return;

    const auto chord = chords[from];
    chords.erase(chords.begin() + static_cast<std::ptrdiff_t>(from));

    // The places after the one taken out moved back by one.
    if (to > from)
        --to;
    chords.insert(chords.begin() + static_cast<std::ptrdiff_t>(to), chord);
    selected = to;
}

int Song::startBeat(size_t chord) const
{
    int beat = 0;
    for (size_t i = 0; i < chord && i < chords.size(); ++i)
        beat += chords[i].beats;
    return beat;
}

int Song::totalBeats() const
{
    return startBeat(chords.size());
}

void Song::setLength(size_t chord, int beats)
{
    if (chord < chords.size())
        chords[chord].beats = std::clamp(beats, shortestChord, longestChord);
}

void Song::changeSelectedLength(int beats)
{
    if (selected)
        setLength(*selected, chords[*selected].beats + beats);
}

void Song::selectPrevious()
{
    if (selected && *selected > 0)
        selected = *selected - 1;
}

void Song::selectNext()
{
    if (selected && *selected + 1 < chords.size())
        selected = *selected + 1;
}
} // namespace harmo
