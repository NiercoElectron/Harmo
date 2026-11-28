// Note names, and moving a note by an interval with the spelling a musician would use.

#include "Helpers.h"

#include <catch2/catch_test_macros.hpp>

using namespace harmo;
using harmo::test::interval;
using harmo::test::note;

TEST_CASE("Note names are read and written back")
{
    for (const auto* text : {"C", "Db", "F#", "Bb", "E#", "Cb", "Bbb", "G##"})
        CHECK(note(text).name() == text);
}

TEST_CASE("Different spellings of the same key have the same pitch class")
{
    CHECK(note("C").pitchClass() == 0);
    CHECK(note("C#").pitchClass() == note("Db").pitchClass());
    CHECK(note("B#").pitchClass() == 0);
    CHECK(note("Cb").pitchClass() == 11);
    CHECK(note("E#").pitchClass() == note("F").pitchClass());
}

TEST_CASE("Text that isn't a note name is refused")
{
    for (const auto* text : {"", "H", "c", "Cx", "Cb#", "C #"})
    {
        INFO("text: \"" << text << "\"");
        CHECK_FALSE(parseNote(text).has_value());
    }
}

TEST_CASE("A note moved by an interval keeps the right letter")
{
    CHECK(transpose(note("C"), interval("2")).name() == "D");
    CHECK(transpose(note("C"), interval("b7")).name() == "Bb");
    CHECK(transpose(note("C"), interval("#4")).name() == "F#");
    CHECK(transpose(note("C"), interval("b5")).name() == "Gb");
    CHECK(transpose(note("E"), interval("b3")).name() == "G");
    CHECK(transpose(note("Bb"), interval("3")).name() == "D");
    CHECK(transpose(note("Db"), interval("5")).name() == "Ab");
    CHECK(transpose(note("F#"), interval("7")).name() == "E#");
    CHECK(transpose(note("Gb"), interval("4")).name() == "Cb");
    CHECK(transpose(note("A"), interval("9")).name() == "B");
}

TEST_CASE("Notes are shown by their plain name, with sharps or flats as preferred")
{
    const char* sharps[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const char* flats[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
    for (int key = 0; key < 12; ++key)
    {
        CHECK(plainNote(key, Accidentals::sharps).name() == sharps[key]);
        CHECK(plainNote(key, Accidentals::flats).name() == flats[key]);
    }

    CHECK(plainNote(13, Accidentals::sharps).name() == "C#");
    CHECK(plainNote(-1, Accidentals::flats).name() == "B");

    // The b5 of Db is Abb on paper; on the screen it is G.
    CHECK(plainNote(transpose(note("Db"), interval("b5")).pitchClass(), Accidentals::sharps).name() == "G");

    // The 7 of F# is E# on paper; on the screen it is F.
    CHECK(plainNote(transpose(note("F#"), interval("7")).pitchClass(), Accidentals::flats).name() == "F");
}
