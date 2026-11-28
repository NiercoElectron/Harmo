// Scales and the chords on their degrees (decision 18), and how a chord is described on the screen.

#include "theory/Describe.h"
#include "theory/Scale.h"

#include <catch2/catch_test_macros.hpp>

using namespace harmo;

namespace
{
// The chord on a degree, as the screen describes it in C: "Dm7 ii".
std::string chordInC(Mode mode, int degree, bool withSeventh)
{
    const auto chord = diatonicChord(mode, degree, withSeventh);
    const auto reading = readCircle(chord.points, {chord.root, false});
    const auto description = describeChord(0, reading, Accidentals::sharps);
    return description.name + " " + description.degree;
}
} // namespace

TEST_CASE("Seven modes, in order, each with seven notes")
{
    REQUIRE(modes().size() == 7);
    CHECK(modes().front().name == "Major");
    CHECK(modeInfo(Mode::minor).name == "Minor");
    for (const auto& mode : modes())
        CHECK(mode.points.front() == 0);
}

TEST_CASE("Points in and out of a scale")
{
    CHECK(inScale(Mode::major, 4));
    CHECK_FALSE(inScale(Mode::major, 3));
    CHECK(inScale(Mode::minor, 3));
    CHECK(inScale(Mode::lydian, 6));
    CHECK_FALSE(inScale(Mode::major, 6));
    CHECK(inScale(Mode::major, 16));
}

TEST_CASE("The triads of the major scale")
{
    CHECK(chordInC(Mode::major, 1, false) == "C I");
    CHECK(chordInC(Mode::major, 2, false) == "Dm ii");
    CHECK(chordInC(Mode::major, 3, false) == "Em iii");
    CHECK(chordInC(Mode::major, 4, false) == "F IV");
    CHECK(chordInC(Mode::major, 5, false) == "G V");
    CHECK(chordInC(Mode::major, 6, false) == "Am vi");
    CHECK(chordInC(Mode::major, 7, false) == "Bdim vii°");
}

TEST_CASE("The seventh chords of the major scale")
{
    CHECK(chordInC(Mode::major, 1, true) == "Cmaj7 I");
    CHECK(chordInC(Mode::major, 2, true) == "Dm7 ii");
    CHECK(chordInC(Mode::major, 5, true) == "G7 V");
    CHECK(chordInC(Mode::major, 7, true) == "Bø7 vii°");
}

TEST_CASE("The chords of the minor scale")
{
    CHECK(chordInC(Mode::minor, 1, false) == "Cm i");
    CHECK(chordInC(Mode::minor, 2, false) == "Ddim ii°");
    CHECK(chordInC(Mode::minor, 3, false) == "D# bIII");
    CHECK(chordInC(Mode::minor, 4, false) == "Fm iv");
    CHECK(chordInC(Mode::minor, 5, false) == "Gm v");
    CHECK(chordInC(Mode::minor, 6, false) == "G# bVI");
    CHECK(chordInC(Mode::minor, 7, false) == "A# bVII");
    CHECK(chordInC(Mode::minor, 1, true) == "Cm7 i");
    CHECK(chordInC(Mode::minor, 7, true) == "A#7 bVII");
}

TEST_CASE("The chords that give each mode its colour")
{
    CHECK(chordInC(Mode::dorian, 4, false) == "F IV");
    CHECK(chordInC(Mode::phrygian, 2, false) == "C# bII");
    CHECK(chordInC(Mode::lydian, 2, false) == "D II");
    CHECK(chordInC(Mode::mixolydian, 7, false) == "A# bVII");
    CHECK(chordInC(Mode::locrian, 1, false) == "Cdim i°");
}

TEST_CASE("A chord is described as the screen shows it")
{
    CHECK(describeChord(0, readCircle({}, {}), Accidentals::sharps).name.empty());
    CHECK(describeChord(0, readCircle({3}, {}), Accidentals::sharps).name == "D#");
    CHECK(describeChord(0, readCircle({3}, {}), Accidentals::flats).name == "Eb");
    CHECK(describeChord(0, readCircle({0, 1, 6}, {}), Accidentals::sharps).name == "?");
    CHECK(describeChord(0, readCircle({0, 1, 6}, {}), Accidentals::sharps).degree.empty());

    const auto bb = describeChord(0, readCircle({10, 2, 5}, {}), Accidentals::flats);
    CHECK(bb.name == "Bb");
    CHECK(bb.degree == "bVII");

    // The tonic moves the names, not the degrees.
    const auto inD = describeChord(2, readCircle({2, 5, 9, 0}, {}), Accidentals::sharps);
    CHECK(inD.name == "Em7");
    CHECK(inD.degree == "ii");
}
