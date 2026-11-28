// The metronome's click (decision 20): where it starts, how long it lasts, and the accent.

#include "audio/Metronome.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using harmo::Metronome;

namespace
{
// Renders a block of one channel and gives its samples.
std::vector<float> render(Metronome& metronome, int numSamples)
{
    std::vector<float> samples(static_cast<size_t>(numSamples), 0.0f);
    float* channels[] = {samples.data()};
    metronome.render(channels, 1, numSamples);
    return samples;
}

float loudest(const std::vector<float>& samples, size_t from, size_t to)
{
    float peak = 0.0f;
    for (size_t i = from; i < to && i < samples.size(); ++i)
        peak = std::max(peak, std::abs(samples[i]));
    return peak;
}
} // namespace

TEST_CASE("Without clicks the metronome is silent")
{
    Metronome metronome;
    metronome.setSampleRate(48000.0);
    CHECK(loudest(render(metronome, 512), 0, 512) == 0.0f);
}

TEST_CASE("A click starts at its sample and dies away within 30 milliseconds")
{
    Metronome metronome;
    metronome.setSampleRate(48000.0);
    metronome.add(100, false);
    const auto samples = render(metronome, 2048);

    CHECK(loudest(samples, 0, 100) == 0.0f);
    CHECK(loudest(samples, 100, 200) > 0.05f);

    // 30 ms at 48000 samples a second is 1440 samples.
    CHECK(loudest(samples, 100 + 1440, 2048) == 0.0f);
}

TEST_CASE("A click goes on into the next block")
{
    Metronome metronome;
    metronome.setSampleRate(48000.0);
    metronome.add(500, false);
    render(metronome, 512);
    CHECK(loudest(render(metronome, 512), 0, 512) > 0.0f);
}

TEST_CASE("The first beat of a bar is louder")
{
    Metronome accented;
    accented.setSampleRate(48000.0);
    accented.add(0, true);

    Metronome plain;
    plain.setSampleRate(48000.0);
    plain.add(0, false);

    CHECK(loudest(render(accented, 512), 0, 512) > loudest(render(plain, 512), 0, 512));
}
