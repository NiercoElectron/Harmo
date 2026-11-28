// Naming chords and their degrees, as a musician would write them.

#include "Helpers.h"

#include "theory/Chord.h"

#include <catch2/catch_test_macros.hpp>

using namespace harmo;
using harmo::test::interval;
using harmo::test::note;
using harmo::test::notes;

TEST_CASE("Chords are named in their key")
{
    const auto c = note("C");
    CHECK(chordName(c, interval("1"), notes({"1", "3", "5", "7"})) == "Cmaj7");
    CHECK(chordName(c, interval("6"), notes({"1", "b3", "5", "b7"})) == "Am7");
    CHECK(chordName(c, interval("2"), notes({"1", "b3", "5", "b7"})) == "Dm7");
    CHECK(chordName(c, interval("5"), notes({"1", "3", "5", "b7"})) == "G7");
    CHECK(chordName(c, interval("5"), notes({"1", "4", "5", "b7"})) == "G7sus4");
    CHECK(chordName(c, interval("b7"), notes({"1", "3", "5"})) == "Bb");
    CHECK(chordName(c, interval("7"), notes({"1", "b3", "b5", "b7"})) == "Bm7b5");

    CHECK(chordName(note("Db"), interval("5"), notes({"1", "3", "5"})) == "Ab");
    CHECK(chordName(note("F#"), interval("7"), notes({"1", "b3", "b5"})) == "E#dim");
    CHECK(chordName(note("Eb"), interval("4"), notes({"1", "3", "5", "6"})) == "Ab6");
}

TEST_CASE("The notes of a chord can come in any order")
{
    CHECK(chordSuffix(notes({"b7", "1", "5", "b3"})) == "m7");
    CHECK(chordSuffix(notes({"5", "3", "1"})) == "");
}

TEST_CASE("The same note clicked twice doesn't change the chord")
{
    CHECK(chordSuffix(notes({"1", "3", "5", "5"})) == "");
}

TEST_CASE("The spelling decides the chord: b5 is diminished, #4 is not")
{
    CHECK(chordSuffix(notes({"1", "b3", "b5"})) == "dim");
    CHECK_FALSE(chordSuffix(notes({"1", "b3", "#4"})).has_value());
}

TEST_CASE("Chords Harmo has no name for give nothing")
{
    CHECK_FALSE(chordSuffix(notes({"1", "b2", "4"})).has_value());
    CHECK_FALSE(chordName(note("C"), interval("1"), notes({"1", "b2", "4"})).has_value());
}

TEST_CASE("Degrees are Roman numerals: upper case major, lower case minor")
{
    CHECK(degreeName(interval("1"), notes({"1", "3", "5", "7"})) == "I");
    CHECK(degreeName(interval("2"), notes({"1", "b3", "5", "b7"})) == "ii");
    CHECK(degreeName(interval("4"), notes({"1", "4", "5"})) == "IV");
    CHECK(degreeName(interval("5"), notes({"1", "3", "5", "b7"})) == "V");
    CHECK(degreeName(interval("6"), notes({"1", "b3", "5"})) == "vi");
}

TEST_CASE("Degrees show diminished, augmented and roots off the scale")
{
    CHECK(degreeName(interval("7"), notes({"1", "b3", "b5"})) == "vii°");
    CHECK(degreeName(interval("7"), notes({"1", "b3", "b5", "b7"})) == "vii°");
    CHECK(degreeName(interval("b6"), notes({"1", "3", "#5"})) == "bVI+");
    CHECK(degreeName(interval("b7"), notes({"1", "3", "5"})) == "bVII");
    CHECK(degreeName(interval("#4"), notes({"1", "b3", "b5", "bb7"})) == "#iv°");
}
