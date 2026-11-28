// The song being built: the progression and its selected chord (decision 18).

#include "model/Song.h"
#include "theory/Chord.h"
#include "theory/Describe.h"

#include <catch2/catch_test_macros.hpp>

using namespace harmo;

namespace
{
// The progression as its chords' names in C, like "C Dm G7".
std::string names(Song& song)
{
    std::string text;
    for (size_t i = 0; i < song.chords.size(); ++i)
    {
        if (!text.empty())
            text += " ";
        const auto name = describeChord(song.keyAt(i).tonic, song.chords[i].read(), Accidentals::sharps).name;
        text += name.empty() ? "-" : name;
    }
    return text;
}
} // namespace

TEST_CASE("A new song has no chords")
{
    Song song;
    CHECK(song.chords.empty());
    CHECK_FALSE(song.selected.has_value());
    CHECK(song.selectedChord() == nullptr);
}

TEST_CASE("The keys 1 to 7 add the chords of the scale, after the selected one")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(6, false);
    song.addDegree(2, true);
    song.addDegree(5, true);
    CHECK(names(song) == "C Am Dm7 G7");
    CHECK(song.selected == 3);

    // Selecting the first and adding puts the new chord second.
    song.selected = 0;
    song.addDegree(4, false);
    CHECK(names(song) == "C F Am Dm7 G7");
    CHECK(song.selected == 1);
}

TEST_CASE("A chord added with a key lights its ready shape")
{
    Song song;
    song.addDegree(2, true);
    REQUIRE(song.selectedChord()->shape.has_value());
    CHECK(chordShapes().at(*song.selectedChord()->shape).suffix == "m7");
}

TEST_CASE("The keys follow the scale")
{
    Song song;
    song.mode = Mode::minor;
    song.addDegree(1, false);
    song.addDegree(7, false);
    song.addDegree(5, true);
    CHECK(names(song) == "Cm A# Gm7");
}

TEST_CASE("+ copies the selected chord, or adds the first degree")
{
    Song song;
    song.addCopy();
    CHECK(names(song) == "C");

    song.addDegree(2, true);
    song.addCopy();
    CHECK(names(song) == "C Dm7 Dm7");
    CHECK(song.selected == 2);

    // The copy is its own chord: changing it leaves the other one alone.
    song.selectedChord()->marked[3] = true;
    song.selectedChord()->shape.reset();
    CHECK(names(song) == "C Dm7 ?");
}

TEST_CASE("Removing selects the chord that took its place, or the one before")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(4, false);
    song.addDegree(5, false);

    song.selected = 1;
    song.removeSelected();
    CHECK(names(song) == "C G");
    CHECK(song.selected == 1);

    song.removeSelected();
    CHECK(names(song) == "C");
    CHECK(song.selected == 0);

    song.removeSelected();
    CHECK(song.chords.empty());
    CHECK_FALSE(song.selected.has_value());

    // Nothing to remove: nothing happens.
    song.removeSelected();
    CHECK(song.chords.empty());
}

TEST_CASE("Chords are moved by dragging, and stay selected")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(4, false);
    song.addDegree(5, false);
    song.addDegree(6, false);

    // G to the front.
    song.move(2, 0);
    CHECK(names(song) == "G C F Am");
    CHECK(song.selected == 0);

    // G to the end.
    song.move(0, 4);
    CHECK(names(song) == "C F Am G");
    CHECK(song.selected == 3);

    // Dropped where it already is: nothing changes.
    song.move(1, 2);
    CHECK(names(song) == "C F Am G");
}

TEST_CASE("The arrows walk through the progression")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(5, false);
    song.selectPrevious();
    CHECK(song.selected == 0);
    song.selectPrevious();
    CHECK(song.selected == 0);
    song.selectNext();
    song.selectNext();
    CHECK(song.selected == 1);
}

TEST_CASE("Changing the tonic moves the whole progression")
{
    Song song;
    song.addDegree(2, true);
    song.addDegree(5, true);
    song.addDegree(1, true);
    CHECK(names(song) == "Dm7 G7 Cmaj7");

    song.tonic = 7;
    CHECK(names(song) == "Am7 D7 Gmaj7");
}

TEST_CASE("A suggestion is added after the selected chord, with its root and shape")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(5, true);
    song.selected = 0;

    // A7, the V7 of ii, chosen after C.
    song.addChord(9, {9, 1, 4, 7});
    CHECK(names(song) == "C A7 G7");
    CHECK(song.selected == 1);
    REQUIRE(song.selectedChord()->shape.has_value());
    CHECK(chordShapes().at(*song.selectedChord()->shape).suffix == "7");

    // A, C, E and G with A as the root stay Am7, and don't become C6.
    song.addChord(9, {9, 0, 4, 7});
    CHECK(names(song) == "C A7 Am7 G7");
}

TEST_CASE("The x on a chord removes it, and the selected chord stays selected")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(6, false);
    song.addDegree(4, false);
    song.addDegree(5, false);
    CHECK(names(song) == "C Am F G");
    song.selected = 2;

    // A chord before the selected one: F is still selected.
    song.remove(0);
    CHECK(names(song) == "Am F G");
    CHECK(song.selected == 1);

    // A chord after it: F is still selected.
    song.remove(2);
    CHECK(names(song) == "Am F");
    CHECK(song.selected == 1);

    // The selected chord itself: as Delete, the one before is selected.
    song.remove(1);
    CHECK(names(song) == "Am");
    CHECK(song.selected == 0);

    song.remove(0);
    CHECK(song.chords.empty());
    CHECK_FALSE(song.selected.has_value());

    // Out of the progression: nothing happens.
    song.remove(3);
    CHECK(song.chords.empty());
}

TEST_CASE("The beats of a bar: the quarter in 4/4, 3/4 and 2/4, the dotted quarter in 6/8")
{
    CHECK(TimeSignature{4, 4}.beatsPerBar() == 4);
    CHECK(TimeSignature{3, 4}.beatsPerBar() == 3);
    CHECK(TimeSignature{2, 4}.beatsPerBar() == 2);
    CHECK(TimeSignature{6, 8}.beatsPerBar() == 2);
    CHECK(TimeSignature{6, 8}.text() == "6/8");
    CHECK(timeSignatures().size() == 4);
}

TEST_CASE("A new chord lasts a bar of the time signature, and a copy keeps its length")
{
    Song song;
    song.addDegree(1, false);
    CHECK(song.selectedChord()->beats == 4);

    song.time = {3, 4};
    song.addDegree(5, false);
    CHECK(song.selectedChord()->beats == 3);

    song.time = {6, 8};
    song.addChord(9, {9, 0, 4});
    CHECK(song.selectedChord()->beats == 2);

    song.changeSelectedLength(3);
    song.addCopy();
    CHECK(song.selectedChord()->beats == 5);

    // The chords already there keep their beats when the time signature changes.
    CHECK(song.chords[0].beats == 4);
}

TEST_CASE("Where each chord starts, in beats")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(4, false);
    song.addDegree(5, false);
    song.setLength(1, 2);
    CHECK(song.startBeat(0) == 0);
    CHECK(song.startBeat(1) == 4);
    CHECK(song.startBeat(2) == 6);
    CHECK(song.totalBeats() == 10);
}

TEST_CASE("The keys [ and ] change the selected chord's length, from 1 to 16 beats")
{
    Song song;
    song.addDegree(1, false);
    song.changeSelectedLength(-1);
    CHECK(song.selectedChord()->beats == 3);

    song.changeSelectedLength(-10);
    CHECK(song.selectedChord()->beats == Song::shortestChord);

    song.changeSelectedLength(100);
    CHECK(song.selectedChord()->beats == Song::longestChord);

    // With nothing selected, nothing changes.
    song.selected.reset();
    song.changeSelectedLength(1);
    CHECK(song.chords[0].beats == Song::longestChord);
}

TEST_CASE("A key change holds from its chord on: A minor, then A major")
{
    Song song;
    song.tonic = 9;
    song.mode = Mode::minor;
    song.addDegree(1, true);
    song.addDegree(2, true);
    CHECK(names(song) == "Am7 Bø7");

    // From the second chord, A major: the chords already there stay, the keys follow the new scale.
    song.setKey({9, Mode::major});
    CHECK(song.keyAt(0) == Key{9, Mode::minor});
    CHECK(song.keyAt(1) == Key{9, Mode::major});
    CHECK(names(song) == "Am7 Bø7");

    song.addDegree(1, true);
    song.addDegree(2, true);
    CHECK(names(song) == "Am7 Bø7 Amaj7 Bm7");
    CHECK(song.selectedKey() == Key{9, Mode::major});

    // The song's own key is still A minor.
    CHECK(song.tonic == 9);
    CHECK(song.mode == Mode::minor);
}

TEST_CASE("A new tonic at a chord moves the chords in that key, and the song's tonic moves them all")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(4, false);
    song.addDegree(5, false);
    CHECK(names(song) == "C F G");

    // From F on, D major: F and G keep their places in the key (IV and V), so they become G and A.
    song.selected = 1;
    song.setKey({2, Mode::major});
    CHECK(names(song) == "C G A");
    CHECK(song.keyAt(2) == Key{2, Mode::major});

    // The first chord's key is the song's: everything moves up a step, the change too.
    song.selected = 0;
    song.setKey({2, Mode::major});
    CHECK(names(song) == "D A B");
    CHECK(song.keyAt(1) == Key{4, Mode::major});
}

TEST_CASE("A change to the key a chord was already in is taken away")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(5, false);
    song.setKey({0, Mode::minor});
    CHECK(song.chords[1].keyChange.has_value());

    song.setKey({0, Mode::major});
    CHECK_FALSE(song.chords[1].keyChange.has_value());
}

TEST_CASE("The x on a key change gives the chords after it the key before it")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(5, false);
    song.setKey({2, Mode::major});
    CHECK(names(song) == "C A");

    song.removeKeyChange(1);
    CHECK(names(song) == "C G");
    CHECK(song.keyAt(1) == Key{0, Mode::major});
}

TEST_CASE("A chord removed with a key change hands it to the next chord")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(4, false);
    song.addDegree(5, false);
    song.selected = 1;
    song.setKey({2, Mode::major});
    CHECK(names(song) == "C G A");

    song.removeSelected();
    CHECK(names(song) == "C A");
    CHECK(song.keyAt(1) == Key{2, Mode::major});
}

TEST_CASE("Removing the first chord makes the next key change the song's key")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(5, false);
    song.setKey({2, Mode::minor});
    CHECK(names(song) == "C A");

    // The chord keeps its notes when only the scale changes: A, now in D minor.
    song.remove(0);
    CHECK(names(song) == "A");
    CHECK(song.tonic == 2);
    CHECK(song.mode == Mode::minor);
    CHECK_FALSE(song.chords[0].keyChange.has_value());
}

TEST_CASE("A chord dragged into another key sounds the same")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(4, false);
    song.addDegree(5, false);
    song.selected = 1;
    song.setKey({2, Mode::major});
    CHECK(names(song) == "C G A");

    // A, from the D major part, dragged to the start, in C major: still A.
    song.move(2, 0);
    CHECK(names(song) == "A C G");
    CHECK(song.keyAt(0) == Key{0, Mode::major});
    CHECK(song.keyAt(2) == Key{2, Mode::major});
}

TEST_CASE("A copy, and a chord added after a key change, join its key without a change of their own")
{
    Song song;
    song.addDegree(1, false);
    song.addDegree(4, false);
    song.setKey({2, Mode::major});
    song.addCopy();
    song.addDegree(5, false);
    CHECK(names(song) == "C G G A");
    CHECK(song.chords[1].keyChange.has_value());
    CHECK_FALSE(song.chords[2].keyChange.has_value());
    CHECK_FALSE(song.chords[3].keyChange.has_value());
}
