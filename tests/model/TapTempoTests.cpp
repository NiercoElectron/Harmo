// Tap tempo (decision 20): the BPM from taps in time.

#include "model/TapTempo.h"

#include <catch2/catch_test_macros.hpp>

using harmo::TapTempo;

TEST_CASE("The first tap gives no tempo, the second does")
{
    TapTempo tapper;
    CHECK_FALSE(tapper.tap(1000.0, 30, 300).has_value());
    CHECK(tapper.tap(1500.0, 30, 300) == 120);
}

TEST_CASE("The taps are averaged, so an uneven hand gives a steady tempo")
{
    TapTempo tapper;
    tapper.tap(0.0, 30, 300);
    tapper.tap(640.0, 30, 300);
    tapper.tap(1300.0, 30, 300);
    tapper.tap(1980.0, 30, 300);

    // Four gaps of 660 ms on average: 91 BPM.
    CHECK(tapper.tap(2640.0, 30, 300) == 91);
}

TEST_CASE("A long pause starts a new tempo")
{
    TapTempo tapper;
    tapper.tap(0.0, 30, 300);
    tapper.tap(500.0, 30, 300);

    CHECK_FALSE(tapper.tap(5000.0, 30, 300).has_value());
    CHECK(tapper.tap(6000.0, 30, 300) == 60);
}

TEST_CASE("The tempo stays between the slowest and the fastest")
{
    TapTempo tapper;
    tapper.tap(0.0, 30, 300);
    CHECK(tapper.tap(100.0, 30, 300) == 300);
}
