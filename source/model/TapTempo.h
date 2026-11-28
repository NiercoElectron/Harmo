// Tap tempo (decision 20): the BPM worked out from a button pressed in time. Each tap gives the average of the last
// few gaps between taps; a pause of more than two seconds starts over, so a new tempo can be tapped at any time.
//
// Plain C++, without JUCE, so it is tested on its own (tests/model). The window gives it the time of each tap.

#pragma once

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace harmo
{
class TapTempo
{
public:
    // A pause longer than this, in milliseconds, starts a new tempo.
    static constexpr double longestGap = 2000.0;

    // How many of the last taps are averaged: enough to even out a hand, few enough to follow a new tempo.
    static constexpr size_t tapsKept = 5;

    // A tap at a time in milliseconds. Gives the BPM, kept between the slowest and the fastest, once there are two taps
    // close enough together; nothing on the first tap.
    std::optional<int> tap(double milliseconds, int slowest, int fastest)
    {
        if (!taps.empty() && (milliseconds - taps.back() > longestGap || milliseconds <= taps.back()))
            taps.clear();

        taps.push_back(milliseconds);
        if (taps.size() > tapsKept)
            taps.erase(taps.begin());
        if (taps.size() < 2)
            return std::nullopt;

        const double gap = (taps.back() - taps.front()) / static_cast<double>(taps.size() - 1);
        return std::clamp(static_cast<int>(std::lround(60000.0 / gap)), slowest, fastest);
    }

private:
    std::vector<double> taps;
};
} // namespace harmo
