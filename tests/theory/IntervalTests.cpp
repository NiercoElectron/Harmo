// Reading intervals written as on the circle, and measuring them in semitones.

#include "Helpers.h"

#include <catch2/catch_test_macros.hpp>

using namespace harmo;
using harmo::test::interval;

TEST_CASE("Intervals are read with their flats and sharps")
{
    CHECK(interval("1") == Interval{1, 0});
    CHECK(interval("b3") == Interval{3, -1});
    CHECK(interval("#11") == Interval{11, 1});
    CHECK(interval("bb7") == Interval{7, -2});
}

TEST_CASE("Intervals are measured in semitones from the root")
{
    CHECK(interval("1").semitones() == 0);
    CHECK(interval("b3").semitones() == 3);
    CHECK(interval("3").semitones() == 4);
    CHECK(interval("5").semitones() == 7);
    CHECK(interval("b7").semitones() == 10);
    CHECK(interval("7").semitones() == 11);
    CHECK(interval("bb7").semitones() == 9);
    CHECK(interval("9").semitones() == 14);
    CHECK(interval("#11").semitones() == 18);
    CHECK(interval("13").semitones() == 21);
}

TEST_CASE("Spelling is kept: b7 and #6 sound the same but are different intervals")
{
    CHECK(interval("b7").semitones() == interval("#6").semitones());
    CHECK_FALSE(interval("b7") == interval("#6"));
}

TEST_CASE("Intervals are written back as they were read")
{
    for (const auto* text : {"1", "b2", "#4", "b5", "bb7", "9", "#11", "b13"})
        CHECK(interval(text).text() == text);
}

TEST_CASE("Intervals are shown by their kind and number, with no sharps or flats")
{
    CHECK(qualityName(interval("1")) == "R");
    CHECK(qualityName(interval("b2")) == "m2");
    CHECK(qualityName(interval("2")) == "M2");
    CHECK(qualityName(interval("b3")) == "m3");
    CHECK(qualityName(interval("3")) == "M3");
    CHECK(qualityName(interval("4")) == "P4");
    CHECK(qualityName(interval("#4")) == "A4");
    CHECK(qualityName(interval("b5")) == "d5");
    CHECK(qualityName(interval("5")) == "P5");
    CHECK(qualityName(interval("#5")) == "A5");
    CHECK(qualityName(interval("b6")) == "m6");
    CHECK(qualityName(interval("6")) == "M6");
    CHECK(qualityName(interval("bb7")) == "d7");
    CHECK(qualityName(interval("b7")) == "m7");
    CHECK(qualityName(interval("7")) == "M7");
    CHECK(qualityName(interval("b9")) == "m9");
    CHECK(qualityName(interval("9")) == "M9");
    CHECK(qualityName(interval("#9")) == "A9");
    CHECK(qualityName(interval("11")) == "P11");
    CHECK(qualityName(interval("#11")) == "A11");
    CHECK(qualityName(interval("b13")) == "m13");
    CHECK(qualityName(interval("13")) == "M13");
}

TEST_CASE("The circle's points are named R, m2, M2, m3, M3, P4, d5, P5, m6, M6, m7, M7")
{
    const char* expected[] = {"R", "m2", "M2", "m3", "M3", "P4", "d5", "P5", "m6", "M6", "m7", "M7"};
    for (int semitones = 0; semitones < 12; ++semitones)
        CHECK(qualityName(defaultInterval(semitones)) == expected[semitones]);
}

TEST_CASE("Text that isn't an interval is refused")
{
    for (const auto* text : {"", "b", "#", "0", "14", "3b", "b#3", "x", "3 ", "-3"})
    {
        INFO("text: \"" << text << "\"");
        CHECK_FALSE(parseInterval(text).has_value());
    }
}
