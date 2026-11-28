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
    for (auto& chord : song.chords)
    {
        if (!text.empty())
            text += " ";
        const auto name = describeChord(song.tonic, chord.read(), Accidentals::sharps).name;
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
