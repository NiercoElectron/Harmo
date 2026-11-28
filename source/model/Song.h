// The song being built (decision 18): its tonic, its scale and its progression, a list of chords with one of them
// selected. The circle edits the selected chord, and the progression is played in order, each chord for its length in
// beats, at the song's tempo and time signature (decision 20).
//
// Each chord is kept as points on the circle, counted from the tonic, so changing the tonic moves the whole
// progression (AGENTS.md: music is kept as intervals, never as absolute notes).
//
// Plain C++, without JUCE, so it is tested on its own (tests/model). Only the window reads and changes it, on JUCE's
// message thread; the audio thread never touches it.

#pragma once

#include "theory/Circle.h"
#include "theory/Scale.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace harmo
{
// A time signature as it is written, like 6/8. In 6/8 the beat is the dotted quarter, as musicians count it, so a bar
// has 2 beats; in 4/4, 3/4 and 2/4 the beat is the quarter (decision 20).
struct TimeSignature
{
    int top = 4;
    int bottom = 4;

    // How many beats a bar has, the beats the BPM counts and the metronome clicks.
    int beatsPerBar() const;

    // "4/4", "6/8".
    std::string text() const;

    bool operator==(const TimeSignature&) const = default;
};

// The time signatures Harmo offers, in the order the selector shows them: 4/4, 3/4, 2/4, 6/8.
const std::array<TimeSignature, 4>& timeSignatures();

struct ProgressionChord
{
    // Which of the 12 points are marked, from the tonic (0) going round.
    std::array<bool, 12> marked{};

    // The root, as the last reading of the circle left it.
    RootChoice root;

    // The ready shape these notes are, by its place in chordShapes(), while they still are (decision 16). A right
    // click carries it to another root; a left click that changes the notes ends it.
    std::optional<size_t> shape;

    // How long the chord lasts, in beats.
    int beats = 4;

    std::vector<int> markedPoints() const;
    bool isEmpty() const;

    // What the circle makes of these notes. Also keeps the root Harmo found, so it stays on the next click.
    CircleReading read();

    // Puts a ready shape on the circle with its root on a point, in place of the notes that were there.
    void placeShape(size_t shapeIndex, int rootPoint);
};

struct Song
{
    // The tonic, as one of the 12 keys from 0 (C) to 11 (B).
    int tonic = 0;

    Mode mode = Mode::major;

    TimeSignature time;

    // Beats per minute, counting the beats of the time signature.
    int bpm = 90;
    static constexpr int slowestBpm = 30;
    static constexpr int fastestBpm = 300;

    // The shortest and the longest a chord can last, in beats.
    static constexpr int shortestChord = 1;
    static constexpr int longestChord = 16;

    // How the progression plays: again and again until stopped, with a click on each beat, and with a bar of clicks
    // before it starts.
    bool loop = true;
    bool metronome = false;
    bool countIn = false;

    std::vector<ProgressionChord> chords;

    // The chord the circle edits. Nothing only when the progression is empty.
    std::optional<size_t> selected;

    ProgressionChord* selectedChord();

    // Adds a chord just after the selected one (or at the end, if none is selected) and selects it.
    void insert(ProgressionChord chord);

    // The + button: a copy of the selected chord, its length too, or the chord on the first degree when the progression
    // is empty.
    void addCopy();

    // The keys 1 to 7: the chord on that degree of the scale, as a triad or with its seventh.
    void addDegree(int degree, bool withSeventh);

    // A chord given by its points and its root, like a suggestion of what comes next (decision 19), added just after
    // the selected one, a bar long. Its ready shape is lit, if it is one.
    void addChord(int root, const std::vector<int>& points);

    // Removes the selected chord and selects the one that took its place, or the one before. The progression can
    // become empty.
    void removeSelected();

    // The × on a chord: removes that chord. The selected chord stays selected, unless it was the one removed.
    void remove(size_t chord);

    // Moves a chord to a place between two others: 0 is before the first, chords.size() after the last. The moved
    // chord stays selected.
    void move(size_t from, size_t to);

    // The beat a chord starts on, counted from 0 at the start of the progression, and the beats of all the chords.
    int startBeat(size_t chord) const;
    int totalBeats() const;

    // Sets how long a chord lasts, kept between the shortest and the longest.
    void setLength(size_t chord, int beats);

    // The keys [ and ]: a beat less or more for the selected chord.
    void changeSelectedLength(int beats);

    // Selects the chord before or after the selected one, if there is one.
    void selectPrevious();
    void selectNext();
};
} // namespace harmo
