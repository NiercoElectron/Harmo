// The song being built (decision 18): its tonic, its scale and its progression, a list of chords with one of them
// selected. The circle edits the selected chord, and the progression is played in order, each chord for its length in
// beats, at the song's tempo and time signature (decision 20).
//
// The key can change in the middle (decision 21): a chord can carry a key change, which holds until the next one. Each
// chord is kept as points on the circle, counted from the tonic of its own key, so changing a tonic moves the chords in
// that key, and changing the song's tonic moves the whole progression (AGENTS.md: music is kept as intervals, never as
// absolute notes).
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

// A key: a tonic, from 0 (C) to 11 (B), and a scale.
struct Key
{
    int tonic = 0;
    Mode mode = Mode::major;

    bool operator==(const Key&) const = default;
};

// A change of key that starts at a chord (decision 21): its tonic as semitones above the song's tonic, so moving the
// song's tonic moves every change with it, and its scale.
struct KeyChange
{
    int shift = 0;
    Mode mode = Mode::major;

    bool operator==(const KeyChange&) const = default;
};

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

    // A new key from this chord on, until the next change.
    std::optional<KeyChange> keyChange;

    std::vector<int> markedPoints() const;
    bool isEmpty() const;

    // What the circle makes of these notes. Also keeps the root Harmo found, so it stays on the next click.
    CircleReading read();

    // Puts a ready shape on the circle with its root on a point, in place of the notes that were there.
    void placeShape(size_t shapeIndex, int rootPoint);

    // Moves every note, and the root, by a number of semitones: the same chord counted from another tonic.
    void transpose(int semitones);
};

struct Song
{
    // The key the song starts in: its tonic, as one of the 12 keys from 0 (C) to 11 (B), and its scale.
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

    // The key a chord is in: the song's, or the last change at or before it. Past the last chord, the key at the end.
    Key keyAt(size_t chord) const;

    // The key of the selected chord, or the key at the end when nothing is selected. The tonic and scale selectors
    // show it, and the keys 1 to 7, the circle and the suggestions use it.
    Key selectedKey() const;

    // The tonic and scale selectors (decision 21): a new key from the selected chord on, until the next change. On the
    // first chord, or with an empty progression, it is the song's key, and a new tonic moves the whole progression. A
    // change that gives the same key as before it is taken away. The chords in the changed key keep their place in it,
    // so a new tonic moves them.
    void setKey(Key key);

    // The × on a key change: the chords after it go back to the key before it.
    void removeKeyChange(size_t chord);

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

private:
    // A chord taken out with a key change hands it to the chord after it, so the chords after keep their key.
    void handOnKeyChange(size_t chord);

    // A key change on the first chord becomes the song's key, so the song always starts in its own key.
    void keepFirstKeyInSong();
};
} // namespace harmo
