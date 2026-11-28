// Turns "play this chord" or "play this progression" from the window into notes switched on and off at the right
// sample (decisions 17 and 18).
//
// Two threads use it, and they must never wait for each other: the window (JUCE's message thread) asks with request()
// or requestSequence(), and the audio thread, many times a second, calls process() to learn which notes start and stop
// in the block it is making. Between them is a small ring of requests that each side moves through with atomic
// counters, so neither ever locks, and process() never allocates memory (AGENTS.md: nothing that can wait on the audio
// thread). Which chord of a progression is sounding is shared back the same way, for the window to light it.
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

    // The most chords a progression can play; longer ones are cut there.
    static constexpr size_t maxChords = 64;

    // How many requests can wait between two audio blocks. Clicks come far slower than blocks.
    static constexpr size_t ringSize = 8;

    // How long a single chord sounds, in samples, before its notes are switched off. Set before the sound starts.
    void setChordLength(int samples)
    {
        chordLength = std::max(1, samples);
    }

    // From the window: play these MIDI notes, in place of whatever is sounding. An empty list stops everything. Gives
    // false, and drops the request, in the rare case that the ring is full.
    bool request(const std::vector<int>& notes)
    {
        return push({notes}, 0, false);
    }

    // From the window: play these chords one after the other, each for samplesPerChord, in place of whatever is
    // sounding. An empty chord is a silent one.
    bool requestSequence(const std::vector<std::vector<int>>& chords, int samplesPerChord)
    {
        return push(chords, std::max(1, samplesPerChord), true);
    }

    // From the window: which chord of the progression is sounding, from 0, or -1 when no progression is playing.
    int playingChord() const
    {
        return playing.load(std::memory_order_relaxed);
    }

    // From the audio thread, once per block of numSamples: calls emit(sampleOffset, note, isOn) for every note that
    // starts or stops in this block, in order. A request starts at the block's first sample and stops what was sounding.
    template <typename Emit>
    void process(int numSamples, Emit&& emit)
    {
        size_t next = read.load(std::memory_order_relaxed);
        while (next != written.load(std::memory_order_acquire))
        {
            const auto& request = ring[next % ringSize];
            stopSounding(0, emit);

            current = request;
            index = 0;
            active = current.chordCount > 0;
            if (active)
                startChord(0, emit);
            publishPlaying();

            ++next;
            read.store(next, std::memory_order_release);
        }

        // Each chord that ends inside this block lets the next one start at the same sample.
        int position = 0;
        while (active)
        {
            if (samplesLeft >= numSamples - position)
            {
                samplesLeft -= numSamples - position;
                break;
            }

            position += samplesLeft;
            stopSounding(position, emit);
            ++index;
            if (index < current.chordCount)
            {
                startChord(position, emit);
            }
            else
            {
                active = false;
            }
            publishPlaying();
        }
    }

    // True while a chord, or the silence of an empty chord in a progression, is playing (for the tests).
    bool isPlaying() const
    {
        return active;
    }

private:
    struct Request
    {
        std::array<std::array<int, maxNotes>, maxChords> notes{};
        std::array<size_t, maxChords> counts{};
        size_t chordCount = 0;
        int samplesPerChord = 0;
        bool isProgression = false;
    };

    bool push(const std::vector<std::vector<int>>& chords, int samplesPerChord, bool isProgression)
    {
        const size_t write = written.load(std::memory_order_relaxed);
        if (write - read.load(std::memory_order_acquire) == ringSize)
            return false;

        auto& slot = ring[write % ringSize];

        // A single chord with no notes is "stop": nothing to play.
        slot.chordCount = (!isProgression && chords.front().empty()) ? 0 : std::min(chords.size(), maxChords);
        for (size_t c = 0; c < slot.chordCount; ++c)
        {
            slot.counts[c] = std::min(chords[c].size(), maxNotes);
            std::copy_n(chords[c].begin(), slot.counts[c], slot.notes[c].begin());
        }
        slot.samplesPerChord = samplesPerChord;
        slot.isProgression = isProgression;

        written.store(write + 1, std::memory_order_release);
        return true;
    }

    template <typename Emit>
    void startChord(int sampleOffset, Emit& emit)
    {
        sounding = current.notes[index];
        soundingCount = current.counts[index];
        for (size_t i = 0; i < soundingCount; ++i)
            emit(sampleOffset, sounding[i], true);
        samplesLeft = current.isProgression ? current.samplesPerChord : chordLength;
    }

    template <typename Emit>
    void stopSounding(int sampleOffset, Emit& emit)
    {
        for (size_t i = 0; i < soundingCount; ++i)
            emit(sampleOffset, sounding[i], false);
        soundingCount = 0;
    }

    void publishPlaying()
    {
        const bool progression = active && current.isProgression;
        playing.store(progression ? static_cast<int>(index) : -1, std::memory_order_relaxed);
    }

    // Written by the window, read by the audio thread.
    std::array<Request, ringSize> ring{};
    std::atomic<size_t> written{0};
    std::atomic<size_t> read{0};

    // Written by the audio thread, read by the window.
    std::atomic<int> playing{-1};

    // Only the audio thread touches these.
    Request current;
    size_t index = 0;
    bool active = false;
    std::array<int, maxNotes> sounding{};
    size_t soundingCount = 0;
    int samplesLeft = 0;
    int chordLength = 48000;
};
} // namespace harmo
