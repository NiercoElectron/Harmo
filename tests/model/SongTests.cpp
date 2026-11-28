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
