// Reading the circle: finding the root, the spelling and the name from the marked points (decision 14). A point is a
// number of semitones above the tonic: in C, 0 is C, 2 is D, 4 is E, 7 is G, 9 is A.

#include "Helpers.h"

#include "theory/Chord.h"
#include "theory/Circle.h"

#include <catch2/catch_test_macros.hpp>

using namespace harmo;
using harmo::test::interval;
using harmo::test::note;

namespace
{
// The chord's whole name in C, as the circle shows it in its middle, or "?" when it has none.
std::string nameInC(const CircleReading& reading)
{
    if (!reading.root.point)
        return "";
    const auto root = defaultInterval(*reading.root.point);
    return chordName(note("C"), root, reading.intervals()).value_or("?");
}

std::vector<std::string> spelling(const CircleReading& reading)
{
    std::vector<std::string> texts;
    for (const auto& n : reading.notes)
        texts.push_back(n.fromRoot.text());
    return texts;
}
} // namespace

TEST_CASE("Nothing marked is no chord")
{
    const auto reading = readCircle({}, {});
    CHECK_FALSE(reading.root.point.has_value());
    CHECK(reading.notes.empty());
    CHECK_FALSE(reading.suffix.has_value());
}

TEST_CASE("One marked point is the root, with no name yet")
{
    const auto reading = readCircle({4}, {});
    CHECK(reading.root.point == 4);
    CHECK(spelling(reading) == std::vector<std::string>{"1"});
    CHECK_FALSE(reading.suffix.has_value());
}

TEST_CASE("Harmo finds the root of a chord by itself")
{
    CHECK(nameInC(readCircle({0, 4, 7}, {})) == "C");
    CHECK(nameInC(readCircle({2, 5, 9, 0}, {})) == "Dm7");
    CHECK(nameInC(readCircle({7, 11, 2, 5}, {})) == "G7");
}

TEST_CASE("Going round from the tonic, the first root that gives a name wins")
{
    // C, E, G and A are C6 or Am7: with no root before, C comes first.
    CHECK(nameInC(readCircle({0, 4, 7, 9}, {})) == "C6");

    // B, D, F and A are Dm6 or Bø7: D comes before B.
    CHECK(nameInC(readCircle({11, 2, 5, 9}, {})) == "Dm6");
    CHECK(nameInC(readCircle({11, 2, 5, 9}, {11, true})) == "Bø7");
}

TEST_CASE("The root it had stays while it still gives a name")
{
    // A, C and E is Am; adding G keeps A as the root: Am7, not C6.
    const auto am = readCircle({9, 0, 4}, {});
    CHECK(nameInC(am) == "Am");
    CHECK(nameInC(readCircle({9, 0, 4, 7}, am.root)) == "Am7");

    // C, E and G is C; adding A keeps C: C6.
    const auto c = readCircle({0, 4, 7}, {});
    CHECK(nameInC(readCircle({0, 4, 7, 9}, c.root)) == "C6");
}

TEST_CASE("The root moves when it no longer gives a name")
{
    // D was the root of Dm; with G, B, D and F marked, D gives no name, so G becomes the root.
    const auto reading = readCircle({7, 11, 2, 5}, {2, false});
    CHECK(reading.root.point == 7);
    CHECK(nameInC(reading) == "G7");
}

TEST_CASE("The root moves when it is no longer marked")
{
    const auto reading = readCircle({4, 7, 11}, {0, false});
    CHECK(reading.root.point == 4);
    CHECK(nameInC(reading) == "Em");
}

TEST_CASE("A root chosen by hand stays, named or not")
{
    // C, E, G and A with A chosen by hand is Am7.
    CHECK(nameInC(readCircle({0, 4, 7, 9}, {9, true})) == "Am7");

    // E chosen by hand under C and D: no name, but E stays the root.
    const auto unnamed = readCircle({0, 2, 4}, {4, true});
    CHECK(unnamed.root.point == 4);
    CHECK(unnamed.root.byHand);
    CHECK_FALSE(unnamed.suffix.has_value());
}

TEST_CASE("A root chosen by hand that is unmarked lets Harmo choose again")
{
    const auto reading = readCircle({0, 4, 7}, {9, true});
    CHECK(reading.root.point == 0);
    CHECK_FALSE(reading.root.byHand);
}

TEST_CASE("The spelling comes from the chord that was recognized")
{
    // 0, 3 and 6 semitones make a diminished chord: b5, not #4.
    CHECK(spelling(readCircle({0, 3, 6}, {})) == std::vector<std::string>{"1", "b3", "b5"});
    CHECK(nameInC(readCircle({0, 3, 6}, {})) == "Cdim");

    // 0, 4 and 8 make an augmented chord: #5, not b6.
    CHECK(spelling(readCircle({0, 4, 8}, {})) == std::vector<std::string>{"1", "3", "#5"});
    CHECK(nameInC(readCircle({0, 4, 8}, {})) == "Caug");

    // A diminished seventh has a bb7.
    CHECK(spelling(readCircle({0, 3, 6, 9}, {0, true})) == std::vector<std::string>{"1", "b3", "b5", "bb7"});
}

TEST_CASE("Points that are both a 2 and a 9 take the chord's spelling")
{
    CHECK(spelling(readCircle({0, 2, 4, 7}, {})) == std::vector<std::string>{"1", "9", "3", "5"});
    CHECK(nameInC(readCircle({0, 2, 4, 7}, {})) == "Cadd9");
    CHECK(nameInC(readCircle({0, 2, 7}, {})) == "Csus2");
}

TEST_CASE("Notes with no name take the circle's own spelling")
{
    const auto reading = readCircle({0, 1, 6}, {});
    CHECK_FALSE(reading.suffix.has_value());
    CHECK(spelling(reading) == std::vector<std::string>{"1", "b2", "b5"});
    CHECK(nameInC(reading) == "?");
}

TEST_CASE("The circle's own spelling")
{
    const char* expected[] = {"1", "b2", "2", "b3", "3", "4", "b5", "5", "b6", "6", "b7", "7"};
    for (int semitones = 0; semitones < 12; ++semitones)
        CHECK(defaultInterval(semitones).text() == expected[semitones]);
    CHECK(defaultInterval(14).text() == "2");
    CHECK(defaultInterval(-1).text() == "7");
}

TEST_CASE("Each note's role decides its colour")
{
    CHECK(roleOf(interval("1")) == Role::root);
    CHECK(roleOf(interval("b3")) == Role::third);
    CHECK(roleOf(interval("3")) == Role::third);
    CHECK(roleOf(interval("b5")) == Role::fifth);
    CHECK(roleOf(interval("#5")) == Role::fifth);
    CHECK(roleOf(interval("b7")) == Role::seventh);
    CHECK(roleOf(interval("bb7")) == Role::seventh);
    CHECK(roleOf(interval("7")) == Role::seventh);
    CHECK(roleOf(interval("4")) == Role::other);
    CHECK(roleOf(interval("6")) == Role::other);
    CHECK(roleOf(interval("9")) == Role::other);
    CHECK(roleOf(interval("#11")) == Role::other);
    CHECK(roleOf(interval("13")) == Role::other);
}

TEST_CASE("Chords are matched by semitones, in any order and octave")
{
    const auto m7 = matchChord({10, 0, 7, 3});
    REQUIRE(m7.has_value());
    CHECK(m7->suffix == "m7");
    CHECK_FALSE(matchChord({0, 1, 2}).has_value());
    CHECK(matchChord({0, 16, 7})->suffix == "");
}

TEST_CASE("The ready shapes come in four groups, in order")
{
    const auto& shapes = chordShapes();
    REQUIRE(shapes.size() == 21);

    std::vector<std::string> groups;
    for (const auto& shape : shapes)
    {
        if (groups.empty() || groups.back() != shape.group)
            groups.push_back(shape.group);
    }
    CHECK(groups == std::vector<std::string>{"Triads", "Sixths", "Sevenths", "Ninths"});

    CHECK(shapes.front().label == "maj");
    CHECK(shapes.front().suffix == "");
    CHECK(shapes.at(1).label == "m");
}

// Test names stay in plain ASCII: CTest on Windows mangles other letters, like ø, and then finds no test.
TEST_CASE("The half-diminished chord has its own symbol")
{
    CHECK(nameInC(readCircle({11, 2, 5, 9}, {11, true})) == "Bø7");
}

TEST_CASE("A ready shape marks its notes from its root")
{
    const auto& shapes = chordShapes();
    const auto find = [&](std::string_view suffix) -> const ChordShape& {
        for (const auto& shape : shapes)
        {
            if (shape.suffix == suffix)
                return shape;
        }
        FAIL("no shape " << suffix);
        return shapes.front();
    };

    CHECK(placeShape(find("m7"), 2) == std::vector<int>{0, 2, 5, 9});
    CHECK(placeShape(find(""), 0) == std::vector<int>{0, 4, 7});
    CHECK(placeShape(find("9"), 7) == std::vector<int>{2, 5, 7, 9, 11});
    CHECK(placeShape(find("dim7"), 11) == std::vector<int>{2, 5, 8, 11});
}

TEST_CASE("Every ready shape on every root is read back as itself")
{
    // With its root as the root before, the circle names each shape by its own name, even the ones that are also
    // another chord (C6 and Am7, Dm6 and Bø7) or that look the same from every note (dim7, aug).
    for (const auto& shape : chordShapes())
    {
        for (int root = 0; root < 12; ++root)
        {
            INFO("shape " << shape.label << " on point " << root);
            const auto reading = readCircle(placeShape(shape, root), {root, false});
            CHECK(reading.root.point == root);
            CHECK(reading.suffix == shape.suffix);
            CHECK(reading.intervals().size() == shape.notes.size());
        }
    }
}
