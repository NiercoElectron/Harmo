// Harmo's processor makes sound and MIDI (decisions 17 and 20), run here without a window or a DAW: blocks of audio are asked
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

TEST_CASE("A progression plays each chord for its beats, and tells which chord is sounding")
{
    Prepared harmo;

    // 120 BPM in 4/4, without the loop: a chord of 4 beats lasts 2 seconds.
    harmo.processor.setTiming(120, 4, false, false);
    harmo.processor.playProgression({{48, 60, 64, 67}, {43, 62, 67, 71}}, {4, 4}, false);

    const auto first = run(harmo.processor);
    CHECK(first.notesOn == 4);
    CHECK(harmo.processor.playingChord() == 0);

    // The second chord sounds by 3 seconds, and nothing by 5.
    const int blocksPerSecond = static_cast<int>(testSampleRate / blockSize);
    for (int i = 0; i < 3 * blocksPerSecond; ++i)
        run(harmo.processor);
    CHECK(harmo.processor.playingChord() == 1);

    for (int i = 0; i < 2 * blocksPerSecond; ++i)
        run(harmo.processor);
    CHECK(harmo.processor.playingChord() == -1);
    CHECK_FALSE(harmo.processor.progressionRunning());
}

TEST_CASE("In a loop, the progression plays until it is stopped")
{
    Prepared harmo;
    harmo.processor.setTiming(120, 4, true, false);
    harmo.processor.playProgression({{48, 60, 64, 67}, {43, 62, 67, 71}}, {4, 4}, false);

    // Past the end of the two chords (4 seconds), the first one again.
    const int blocksPerSecond = static_cast<int>(testSampleRate / blockSize);
    for (int i = 0; i < 5 * blocksPerSecond; ++i)
        run(harmo.processor);
    CHECK(harmo.processor.playingChord() == 0);
    CHECK(harmo.processor.progressionRunning());

    harmo.processor.playChord({});
    run(harmo.processor);
    CHECK_FALSE(harmo.processor.progressionRunning());
}

TEST_CASE("The metronome is heard, and doesn't go out as MIDI")
{
    Prepared harmo;
    harmo.processor.setTiming(120, 4, true, true);

    // A silent chord, so all that sounds is the click.
    harmo.processor.playProgression({{}}, {4}, false);
    const auto block = run(harmo.processor);
    CHECK(block.peak > 0.05f);
    CHECK(block.peak < 1.0f);
    CHECK(block.notesOn == 0);
}

TEST_CASE("The count-in clicks before the first chord")
{
    Prepared harmo;
    harmo.processor.setTiming(120, 4, true, false);
    harmo.processor.playProgression({{48, 60, 64, 67}}, {4}, true);

    const auto click = run(harmo.processor);
    CHECK(click.peak > 0.05f);
    CHECK(click.notesOn == 0);
    CHECK(harmo.processor.progressionRunning());
    CHECK(harmo.processor.playingChord() == -1);

    // A bar at 120 BPM is 2 seconds; the chord starts after it.
    const int blocksPerSecond = static_cast<int>(testSampleRate / blockSize);
    int notesOn = 0;
    for (int i = 0; i < 3 * blocksPerSecond; ++i)
        notesOn += run(harmo.processor).notesOn;
    CHECK(notesOn == 4);
    CHECK(harmo.processor.playingChord() == 0);
}
