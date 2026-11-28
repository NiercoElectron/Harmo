// Turns "play this chord" or "play this progression" from the window into notes switched on and off at the right
// sample, and says where the metronome clicks (decisions 17, 18 and 20).
//
// A progression is counted in beats: each chord lasts its own number of beats, at a tempo that can change while it
// plays (a new BPM is heard from the next beat). It can play in a loop, with a click on each beat, and with a bar of
// clicks before it starts. While it plays, the window can send the progression again after a change: it goes on from
// the same chord and beat, and a chord changed while it sounds is heard at once.
//
// Two threads use it, and they must never wait for each other: the window (JUCE's message thread) asks with request(),
// requestSequence() or updateSequence(), and the audio thread, many times a second, calls process() to learn which
// notes start and stop in the block it is making. Between them is a small ring of requests that each side moves through
// with atomic counters, so neither ever locks, and process() never allocates memory (AGENTS.md: nothing that can wait
// on the audio thread). The settings (tempo, loop, metronome) are single atomic values, and which chord is sounding is
// shared back the same way, for the window to light it.
//
// Plain C++, without JUCE, so it is tested on its own (tests/audio).

#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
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

    // The samples per second of the sound, which turn beats into samples. Set before the sound starts.
    void setSampleRate(double rate)
    {
        sampleRate.store(rate > 0.0 ? rate : 48000.0, std::memory_order_relaxed);
    }

    // From the window, at any time: the tempo, the beats in a bar (for the metronome's accent and the count-in), and
    // whether the progression loops and the metronome clicks.
    void setTempo(double beatsPerMinute)
    {
        bpm.store(std::max(1.0, beatsPerMinute), std::memory_order_relaxed);
    }

    void setBeatsPerBar(int beats)
    {
        beatsPerBar.store(std::max(1, beats), std::memory_order_relaxed);
    }

    void setLoop(bool on)
    {
        loop.store(on, std::memory_order_relaxed);
    }

    void setMetronome(bool on)
    {
        metronome.store(on, std::memory_order_relaxed);
    }

    // From the window: play these MIDI notes, in place of whatever is sounding, a progression too. An empty list stops
    // everything. Gives false, and drops the request, in the rare case that the ring is full.
    bool request(const std::vector<int>& notes)
    {
        return push(Kind::single, {notes}, {}, false);
    }

    // From the window: play these chords from the start, each for its number of beats, in place of whatever is
    // sounding; with a bar of clicks first if countIn. An empty chord is a silent one.
    bool requestSequence(const std::vector<std::vector<int>>& chords, const std::vector<int>& beats, bool countIn)
    {
        return push(Kind::start, chords, beats, countIn);
    }

    // From the window: the progression changed while it plays. It goes on from the same chord and beat. Does nothing
    // when no progression is playing.
    bool updateSequence(const std::vector<std::vector<int>>& chords, const std::vector<int>& beats)
    {
        return push(Kind::update, chords, beats, false);
    }

    // From the window: which chord of the progression is sounding, from 0, or -1 when none is (also during the
    // count-in).
    int playingChord() const
    {
        return playing.load(std::memory_order_relaxed);
    }

    // From the window: true while a progression plays, its count-in too.
    bool isRunning() const
    {
        return runningShared.load(std::memory_order_relaxed);
    }

    // From the audio thread, once per block of numSamples: calls emit(sampleOffset, note, isOn) for every note that
    // starts or stops in this block, and click(sampleOffset, accent) for every metronome click, in order. A request
    // starts at the block's first sample and stops what was sounding.
    template <typename Emit, typename Click>
    void process(int numSamples, Emit&& emit, Click&& click)
    {
        takeRequests(emit);

        if (singleActive)
        {
            if (samplesLeft >= numSamples)
            {
                samplesLeft -= numSamples;
            }
            else
            {
                stopSounding(samplesLeft, emit);
                singleActive = false;
            }
        }

        if (!running)
            return;

        // Every beat that falls in this block, at its sample. The tempo is read once per block, so a new BPM is heard
        // from the next beat.
        const double samplesPerBeat = sampleRate.load(std::memory_order_relaxed) * 60.0 /
                                      bpm.load(std::memory_order_relaxed);
        while (running)
        {
            const int offset = std::max(0, static_cast<int>(std::ceil(untilBeat)));
            if (offset >= numSamples)
                break;
            onBeat(offset, emit, click);
            untilBeat += samplesPerBeat;
        }
        untilBeat -= numSamples;
    }

    // For a caller without a metronome, like the tests of the notes alone.
    template <typename Emit>
    void process(int numSamples, Emit&& emit)
    {
        process(numSamples, emit, [](int, bool) {});
    }

    // True while a single chord, or a progression, is playing (for the tests).
    bool isPlaying() const
    {
        return singleActive || running;
    }

private:
    enum class Kind
    {
        single,
        start,
        update,
    };

    struct Request
    {
        Kind kind = Kind::single;
        std::array<std::array<int, maxNotes>, maxChords> notes{};
        std::array<size_t, maxChords> counts{};
        std::array<int, maxChords> beats{};
        size_t chordCount = 0;
        bool countIn = false;
    };

    bool push(Kind kind, const std::vector<std::vector<int>>& chords, const std::vector<int>& beats, bool countIn)
    {
        const size_t write = written.load(std::memory_order_relaxed);
        if (write - read.load(std::memory_order_acquire) == ringSize)
            return false;

        auto& slot = ring[write % ringSize];
        slot.kind = kind;

        // A single chord with no notes is "stop": nothing to play.
        if (kind == Kind::single)
            slot.chordCount = chords.front().empty() ? 0 : 1;
        else
            slot.chordCount = std::min(chords.size(), maxChords);

        for (size_t c = 0; c < slot.chordCount; ++c)
        {
            slot.counts[c] = std::min(chords[c].size(), maxNotes);
            std::copy_n(chords[c].begin(), slot.counts[c], slot.notes[c].begin());
            slot.beats[c] = c < beats.size() ? std::max(1, beats[c]) : 1;
        }
        slot.countIn = countIn;

        written.store(write + 1, std::memory_order_release);
        return true;
    }

    template <typename Emit>
    void takeRequests(Emit& emit)
    {
        size_t next = read.load(std::memory_order_relaxed);
        while (next != written.load(std::memory_order_acquire))
        {
            const auto& request = ring[next % ringSize];
            switch (request.kind)
            {
            case Kind::single:
                stopSounding(0, emit);
                running = false;
                singleActive = request.chordCount > 0;
                if (singleActive)
                {
                    sounding = request.notes[0];
                    soundingCount = request.counts[0];
                    for (size_t i = 0; i < soundingCount; ++i)
                        emit(0, sounding[i], true);
                    samplesLeft = chordLength;
                }
                break;

            case Kind::start:
                stopSounding(0, emit);
                singleActive = false;
                sequence = request;
                running = sequence.chordCount > 0;
                started = false;
                index = 0;
                beatInChord = 0;
                beatInBar = 0;
                countInLeft = request.countIn ? beatsPerBar.load(std::memory_order_relaxed) : 0;
                countInDone = 0;
                untilBeat = 0.0;
                break;

            case Kind::update:
                if (running)
                    update(request, emit);
                break;
            }
            publish();

            ++next;
            read.store(next, std::memory_order_release);
        }
    }

    // A new version of the progression while it plays: the same place, the new chords.
    template <typename Emit>
    void update(const Request& request, Emit& emit)
    {
        sequence = request;
        if (sequence.chordCount == 0)
        {
            stopSounding(0, emit);
            running = false;
            return;
        }
        if (!started)
            return;

        if (index >= sequence.chordCount)
        {
            index = 0;
            beatInChord = 0;
        }

        // The chord sounding changed: its new notes are heard now, without waiting for its next beat.
        const bool same = soundingCount == sequence.counts[index] &&
                          std::equal(sounding.begin(), sounding.begin() + static_cast<std::ptrdiff_t>(soundingCount),
                                     sequence.notes[index].begin());
        if (!same)
        {
            stopSounding(0, emit);
            startChord(0, emit);
        }
    }

    template <typename Emit, typename Click>
    void onBeat(int offset, Emit& emit, Click& click)
    {
        // The count-in: a bar of clicks before the first chord, whether the metronome is on or not.
        if (countInLeft > 0)
        {
            click(offset, countInDone == 0);
            --countInLeft;
            ++countInDone;
            return;
        }

        if (!started)
        {
            started = true;
            startChord(offset, emit);
        }
        else
        {
            ++beatInChord;
            beatInBar = (beatInBar + 1) % beatsPerBar.load(std::memory_order_relaxed);
            if (beatInChord >= sequence.beats[index])
            {
                stopSounding(offset, emit);
                ++index;
                beatInChord = 0;
                if (index >= sequence.chordCount)
                {
                    if (!loop.load(std::memory_order_relaxed))
                    {
                        running = false;
                        publish();
                        return;
                    }

                    // Each time round starts on the first beat of a bar.
                    index = 0;
                    beatInBar = 0;
                }
                startChord(offset, emit);
            }
        }

        if (metronome.load(std::memory_order_relaxed))
            click(offset, beatInBar == 0);
        publish();
    }

    template <typename Emit>
    void startChord(int sampleOffset, Emit& emit)
    {
        sounding = sequence.notes[index];
        soundingCount = sequence.counts[index];
        for (size_t i = 0; i < soundingCount; ++i)
            emit(sampleOffset, sounding[i], true);
    }

    template <typename Emit>
    void stopSounding(int sampleOffset, Emit& emit)
    {
        for (size_t i = 0; i < soundingCount; ++i)
            emit(sampleOffset, sounding[i], false);
        soundingCount = 0;
    }

    void publish()
    {
        playing.store(running && started ? static_cast<int>(index) : -1, std::memory_order_relaxed);
        runningShared.store(running, std::memory_order_relaxed);
    }

    // Written by the window, read by the audio thread.
    std::array<Request, ringSize> ring{};
    std::atomic<size_t> written{0};
    std::atomic<size_t> read{0};
    std::atomic<double> sampleRate{48000.0};
    std::atomic<double> bpm{90.0};
    std::atomic<int> beatsPerBar{4};
    std::atomic<bool> loop{false};
    std::atomic<bool> metronome{false};

    // Written by the audio thread, read by the window.
    std::atomic<int> playing{-1};
    std::atomic<bool> runningShared{false};

    // Only the audio thread touches these.
    std::array<int, maxNotes> sounding{};
    size_t soundingCount = 0;
    int chordLength = 48000;

    // A single chord.
    bool singleActive = false;
    int samplesLeft = 0;

    // A progression: the chords, which one sounds, which beat of it and of the bar, and how far the next beat is.
    Request sequence;
    bool running = false;
    bool started = false;
    size_t index = 0;
    int beatInChord = 0;
    int beatInBar = 0;
    int countInLeft = 0;
    int countInDone = 0;
    double untilBeat = 0.0;
};
} // namespace harmo
