// The metronome's click (decision 20): a short, bright tick on each beat, higher and louder on the first beat of the
// bar. The scheduler says where the clicks fall in a block; this makes their sound and adds it to the block.
//
// It runs on the audio thread, so it never allocates memory or waits (AGENTS.md): the clicks of a block wait in a
// fixed array. The clicks are only sound: they never go out as MIDI, since a DAW has its own metronome.
//
// Plain C++, without JUCE, so it is tested on its own (tests/audio).

#pragma once

#include <array>
#include <cmath>
#include <cstddef>

namespace harmo
{
class Metronome
{
public:
    // More clicks than any block holds: one per beat, and a block is a few milliseconds.
    static constexpr size_t maxClicks = 32;

    // How long a click sounds, in seconds.
    static constexpr double clickSeconds = 0.03;

    // Set before the sound starts.
    void setSampleRate(double rate)
    {
        sampleRate = rate > 0.0 ? rate : 48000.0;
    }

    // A click starting at a sample of the coming block, accented on the first beat of a bar. Clicks are given in order.
    void add(int sampleOffset, bool accent)
    {
        if (queued < maxClicks)
            queue[queued++] = {sampleOffset, accent};
    }

    // Adds the clicks to every channel of a block, then forgets them; a click that goes past the block's end goes on in
    // the next one.
    void render(float* const* channels, int numChannels, int numSamples)
    {
        size_t next = 0;
        for (int sample = 0; sample < numSamples; ++sample)
        {
            while (next < queued && queue[next].offset <= sample)
                start(queue[next++].accent);

            if (samplesLeft <= 0)
                continue;

            // A sine that dies away quickly: the shape of a woodblock-like tick.
            const double fade = static_cast<double>(samplesLeft) / static_cast<double>(length);
            const auto value = static_cast<float>(std::sin(phase) * gain * fade * fade);
            for (int channel = 0; channel < numChannels; ++channel)
                channels[channel][sample] += value;

            phase += step;
            --samplesLeft;
        }
        queued = 0;
    }

private:
    struct Click
    {
        int offset = 0;
        bool accent = false;
    };

    void start(bool accent)
    {
        constexpr double twoPi = 6.283185307179586;
        const double frequency = accent ? 1760.0 : 1320.0;
        step = twoPi * frequency / sampleRate;
        gain = accent ? 0.35 : 0.22;
        phase = 0.0;
        length = static_cast<int>(sampleRate * clickSeconds);
        samplesLeft = length;
    }

    double sampleRate = 48000.0;
    std::array<Click, maxClicks> queue{};
    size_t queued = 0;

    // The click sounding.
    double phase = 0.0;
    double step = 0.0;
    double gain = 0.0;
    int length = 1;
    int samplesLeft = 0;
};
} // namespace harmo
