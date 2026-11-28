// Which notes are played for a chord: the root as a bass, and the chord just above middle C (60).

#include "theory/Voicing.h"

#include <catch2/catch_test_macros.hpp>

using namespace harmo;

TEST_CASE("Nothing marked plays nothing")
{
    CHECK(voiceChord(0, readCircle({}, {})).empty());
}

TEST_CASE("Dm7 in C: D in the bass, then C, D, F and A above middle C")
{
    const auto reading = readCircle({2, 5, 9, 0}, {});
    CHECK(voiceChord(0, reading) == std::vector<int>{50, 60, 62, 65, 69});
}

TEST_CASE("C major in C: C in the bass, then C, E and G")
{
    CHECK(voiceChord(0, readCircle({0, 4, 7}, {})) == std::vector<int>{48, 60, 64, 67});
}

TEST_CASE("The tonic moves every note")
{
    // The same points in G are G, B and D: G in the bass at 43, then D, G and B above middle C.
    CHECK(voiceChord(7, readCircle({0, 4, 7}, {})) == std::vector<int>{43, 62, 67, 71});
}

TEST_CASE("The bass stays from E2 to D#3, and the chord from middle C to B4")
{
    for (int tonic = 0; tonic < 12; ++tonic)
    {
        for (int root = 0; root < 12; ++root)
        {
            const auto notes = voiceChord(tonic, readCircle({root, (root + 4) % 12, (root + 7) % 12}, {root, false}));
            REQUIRE(notes.size() == 4);
            CHECK(notes.front() >= bassLowest);
            CHECK(notes.front() < bassLowest + 12);
            CHECK(notes.front() % 12 == (tonic + root) % 12);
            for (size_t i = 1; i < notes.size(); ++i)
            {
                CHECK(notes[i] >= chordLowest);
                CHECK(notes[i] < chordLowest + 12);
            }
        }
    }
}
