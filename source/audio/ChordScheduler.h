// Turns "play this chord" from the window into notes switched on and off at the right sample (decision 17).
//
// Two threads use it, and they must never wait for each other: the window (JUCE's message thread) asks for a chord
// with request(), and the audio thread, many times a second, calls process() to learn which notes start and stop in
// the block it is making. Between them is a small ring of requests that each side moves through with atomic counters,
// so neither ever locks, and process() never allocates memory (AGENTS.md: nothing that can wait on the audio thread).
//
// Plain C++, without JUCE, so it is tested on its own (tests/audio).

#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <vector>

namespace harmo
{
class ChordScheduler
{
public:
    // The most notes a chord can have: a bass and the 12 keys of an octave.
    static constexpr size_t maxNotes = 13;

    // How many requests can wait between two audio blocks. Clicks come far slower than blocks.
    static constexpr size_t ringSize = 16;

    // How long a chord sounds, in samples, before its notes are switched off. Set before the sound starts.
    void setChordLength(int samples)
    {
        chordLength = std::max(1, samples);
    }

    // From the window: play these MIDI notes, in place of the chord sounding now. An empty list stops it. Gives false,
    // and drops the request, in the rare case that the ring is full.
    bool request(const std::vector<int>& notes)
    {
        const size_t write = written.load(std::memory_order_relaxed);
        if (write - read.load(std::memory_order_acquire) == ringSize)
            return false;

        auto& slot = ring[write % ringSize];
        slot.count = std::min(notes.size(), maxNotes);
        std::copy_n(notes.begin(), slot.count, slot.notes.begin());

        written.store(write + 1, std::memory_order_release);
        return true;
    }

    // From the audio thread, once per block of numSamples: calls emit(sampleOffset, note, isOn) for every note that
    // starts or stops in this block, in order. A new chord starts at the block's first sample and stops the old one.
    template <typename Emit>
    void process(int numSamples, Emit&& emit)
    {
        size_t next = read.load(std::memory_order_relaxed);
        while (next != written.load(std::memory_order_acquire))
        {
            const auto& chord = ring[next % ringSize];
            stopSounding(0, emit);

            std::copy_n(chord.notes.begin(), chord.count, sounding.notes.begin());
            sounding.count = chord.count;
            for (size_t i = 0; i < sounding.count; ++i)
                emit(0, sounding.notes[i], true);
            samplesLeft = chordLength;

            ++next;
            read.store(next, std::memory_order_release);
        }

        if (sounding.count == 0)
            return;

        // The chord ends inside this block, or later.
        if (samplesLeft < numSamples)
            stopSounding(samplesLeft, emit);
        else
            samplesLeft -= numSamples;
    }

    // True while a chord is sounding (for the tests).
    bool isSounding() const
    {
        return sounding.count > 0;
    }

private:
    struct Chord
    {
        std::array<int, maxNotes> notes{};
        size_t count = 0;
    };

    template <typename Emit>
    void stopSounding(int sampleOffset, Emit& emit)
    {
        for (size_t i = 0; i < sounding.count; ++i)
            emit(sampleOffset, sounding.notes[i], false);
        sounding.count = 0;
    }

    // Written by the window, read by the audio thread.
    std::array<Chord, ringSize> ring{};
    std::atomic<size_t> written{0};
    std::atomic<size_t> read{0};

    // Only the audio thread touches these.
    Chord sounding;
    int samplesLeft = 0;
    int chordLength = 48000;
};
} // namespace harmo
