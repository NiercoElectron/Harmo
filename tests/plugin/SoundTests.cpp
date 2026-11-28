// Harmo's processor makes sound and MIDI (decision 17), run here without a window or a DAW: blocks of audio are asked
// for one after another, as a sound card or a DAW would.

#include "plugin/PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
constexpr double testSampleRate = 48000.0;
constexpr int blockSize = 512;

struct Block
{
    float peak = 0.0f;
    int notesOn = 0;
    int notesOff = 0;
};

// Asks the processor for one block, with these MIDI messages coming in, and measures what came out.
Block run(HarmoProcessor& processor, juce::MidiBuffer midi = {})
{
    juce::AudioBuffer<float> audio(2, blockSize);
    audio.clear();
    processor.processBlock(audio, midi);

    Block result;
    result.peak = audio.getMagnitude(0, blockSize);
    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();
        if (message.isNoteOn())
            ++result.notesOn;
        else if (message.isNoteOff())
            ++result.notesOff;
    }
    return result;
}

struct Prepared
{
    juce::ScopedJuceInitialiser_GUI juce;
    HarmoProcessor processor;

    Prepared()
    {
        processor.setRateAndBufferSizeDetails(testSampleRate, blockSize);
        processor.prepareToPlay(testSampleRate, blockSize);
    }
};
} // namespace

TEST_CASE("Nothing asked, nothing sounds")
{
    Prepared harmo;
    const auto block = run(harmo.processor);
    CHECK(block.peak == 0.0f);
    CHECK(block.notesOn == 0);
}

TEST_CASE("A chord asked for sounds and goes out as MIDI, then stops")
{
    Prepared harmo;

    // Dm7 in C, as the window asks for it: D in the bass, then C, D, F and A.
    harmo.processor.playChord({50, 60, 62, 65, 69});

    const auto first = run(harmo.processor);
    CHECK(first.notesOn == 5);
    CHECK(first.peak > 0.01f);

    // Loud enough to hear, never so loud that it clips.
    float loudest = first.peak;
    int notesOff = 0;
    const int blocksInThreeSeconds = static_cast<int>(3.0 * testSampleRate / blockSize);
    for (int i = 0; i < blocksInThreeSeconds; ++i)
    {
        const auto block = run(harmo.processor);
        loudest = std::max(loudest, block.peak);
        notesOff += block.notesOff;
    }
    CHECK(loudest < 1.0f);

    // The notes are let go after two seconds, and have died away by three.
    CHECK(notesOff == 5);
    CHECK(run(harmo.processor).peak < 0.0001f);
}

TEST_CASE("Notes from a MIDI keyboard are played")
{
    Prepared harmo;
    juce::MidiBuffer keyboard;
    keyboard.addEvent(juce::MidiMessage::noteOn(1, 64, 0.8f), 0);

    const auto block = run(harmo.processor, keyboard);
    CHECK(block.peak > 0.01f);
}

TEST_CASE("A progression plays a bar per chord, and tells which chord is sounding")
{
    Prepared harmo;
    harmo.processor.playProgression({{48, 60, 64, 67}, {43, 62, 67, 71}});

    const auto first = run(harmo.processor);
    CHECK(first.notesOn == 4);
    CHECK(harmo.processor.playingChord() == 0);

    // A bar of 4/4 at 90 BPM is 2.67 seconds: the second chord sounds by 3 seconds, and nothing by 6.
    const int blocksPerSecond = static_cast<int>(testSampleRate / blockSize);
    for (int i = 0; i < 3 * blocksPerSecond; ++i)
        run(harmo.processor);
    CHECK(harmo.processor.playingChord() == 1);

    for (int i = 0; i < 3 * blocksPerSecond; ++i)
        run(harmo.processor);
    CHECK(harmo.processor.playingChord() == -1);
}
