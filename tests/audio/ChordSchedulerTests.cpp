// Notes switched on and off at the right sample, from chords asked for by the window (decisions 17, 18 and 20), and
// where the metronome clicks.

#include "audio/ChordScheduler.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

using harmo::ChordScheduler;

namespace
{
struct Event
{
    int offset;
    int note;
    bool on;
    bool operator==(const Event&) const = default;
};

// Runs one block and gives the notes that started or stopped in it.
std::vector<Event> block(ChordScheduler& scheduler, int numSamples)
{
    std::vector<Event> events;
    scheduler.process(numSamples, [&](int offset, int note, bool on) { events.push_back({offset, note, on}); });
    return events;
}

struct Click
{
    int offset;
    bool accent;
    bool operator==(const Click&) const = default;
};

// Runs one block and gives the metronome's clicks in it, and its notes if asked.
std::vector<Click> clicks(ChordScheduler& scheduler, int numSamples, std::vector<Event>* events = nullptr)
{
    std::vector<Click> found;
    scheduler.process(
        numSamples,
        [&](int offset, int note, bool on) {
            if (events != nullptr)
                events->push_back({offset, note, on});
        },
        [&](int offset, bool accent) { found.push_back({offset, accent}); });
    return found;
}

// A scheduler where a beat is easy to count in samples: 1000 samples a second, so at 60 BPM a beat is 1000 samples and
// at 600 BPM it is 100.
ChordScheduler& counting(ChordScheduler& scheduler, double beatsPerMinute, bool loop)
{
    scheduler.setSampleRate(1000.0);
    scheduler.setTempo(beatsPerMinute);
    scheduler.setLoop(loop);
    return scheduler;
}
} // namespace

TEST_CASE("Nothing asked, nothing plays")
{
    ChordScheduler scheduler;
    CHECK(block(scheduler, 512).empty());
    CHECK_FALSE(scheduler.isPlaying());
}

TEST_CASE("A chord starts at the first sample of the next block")
{
    ChordScheduler scheduler;
    scheduler.setChordLength(1000);
    REQUIRE(scheduler.request({50, 60, 62}));

    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 50, true}, {0, 60, true}, {0, 62, true}});
    CHECK(scheduler.isPlaying());
}

TEST_CASE("A chord stops after its length, at the right sample")
{
    ChordScheduler scheduler;
    scheduler.setChordLength(1000);
    scheduler.request({48, 60});

    CHECK(block(scheduler, 512).size() == 2);         // starts; 1000 samples left, 488 after this block
    CHECK(block(scheduler, 400).empty());             // 88 left after this block
    CHECK(block(scheduler, 512) == std::vector<Event>{{88, 48, false}, {88, 60, false}});
    CHECK_FALSE(scheduler.isPlaying());
    CHECK(block(scheduler, 512).empty());
}

TEST_CASE("A chord that ends exactly at a block's end stops at the next block's start")
{
    ChordScheduler scheduler;
    scheduler.setChordLength(512);
    scheduler.request({60});

    CHECK(block(scheduler, 512).size() == 1);
    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 60, false}});
}

TEST_CASE("A new chord stops the one sounding")
{
    ChordScheduler scheduler;
    scheduler.setChordLength(10000);
    scheduler.request({50, 62});
    block(scheduler, 512);

    scheduler.request({43, 67});
    CHECK(block(scheduler, 512) ==
          std::vector<Event>{{0, 50, false}, {0, 62, false}, {0, 43, true}, {0, 67, true}});
}

TEST_CASE("An empty chord only stops the one sounding")
{
    ChordScheduler scheduler;
    scheduler.setChordLength(10000);
    scheduler.request({60});
    block(scheduler, 512);

    scheduler.request({});
    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 60, false}});
    CHECK_FALSE(scheduler.isPlaying());
}

TEST_CASE("Several chords asked between two blocks: only the last one is left sounding")
{
    ChordScheduler scheduler;
    scheduler.setChordLength(10000);
    scheduler.request({60});
    scheduler.request({62});
    scheduler.request({64});

    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 60, true}, {0, 60, false}, {0, 62, true}, {0, 62, false},
                                                      {0, 64, true}});
}

TEST_CASE("When the ring is full, a request is refused and nothing breaks")
{
    ChordScheduler scheduler;
    for (size_t i = 0; i < ChordScheduler::ringSize; ++i)
        REQUIRE(scheduler.request({60}));
    CHECK_FALSE(scheduler.request({62}));

    block(scheduler, 512);
    CHECK(scheduler.request({64}));
}

TEST_CASE("A progression plays each chord for its beats")
{
    ChordScheduler scheduler;
    counting(scheduler, 60.0, false).requestSequence({{48, 60}, {50, 62}, {43, 67}}, {1, 2, 1}, false);

    // Blocks of 600 samples; a beat every 1000.
    CHECK(block(scheduler, 600) == std::vector<Event>{{0, 48, true}, {0, 60, true}});
    CHECK(scheduler.playingChord() == 0);

    // The first chord lasts one beat: it ends at sample 1000, 400 into the second block.
    CHECK(block(scheduler, 600) ==
          std::vector<Event>{{400, 48, false}, {400, 60, false}, {400, 50, true}, {400, 62, true}});
    CHECK(scheduler.playingChord() == 1);

    // The second lasts two beats: nothing at sample 2000, and it ends at 3000, the start of the sixth block.
    CHECK(block(scheduler, 600).empty());
    CHECK(block(scheduler, 600).empty());
    CHECK(block(scheduler, 600).empty());
    CHECK(block(scheduler, 600) ==
          std::vector<Event>{{0, 50, false}, {0, 62, false}, {0, 43, true}, {0, 67, true}});
    CHECK(scheduler.playingChord() == 2);
}

TEST_CASE("Without the loop, a progression stops after its last chord")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, false).requestSequence({{60}, {62}, {64}}, {1, 1, 1}, false);

    // Short chords: all three start and stop inside one block.
    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 60, true},
                                                      {100, 60, false},
                                                      {100, 62, true},
                                                      {200, 62, false},
                                                      {200, 64, true},
                                                      {300, 64, false}});
    CHECK(scheduler.playingChord() == -1);
    CHECK_FALSE(scheduler.isRunning());
    CHECK_FALSE(scheduler.isPlaying());
}

TEST_CASE("In a loop, the progression starts again after its last chord")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, true).requestSequence({{60}, {62}}, {1, 1}, false);

    CHECK(block(scheduler, 350) == std::vector<Event>{{0, 60, true},
                                                      {100, 60, false},
                                                      {100, 62, true},
                                                      {200, 62, false},
                                                      {200, 60, true},
                                                      {300, 60, false},
                                                      {300, 62, true}});
    CHECK(scheduler.isRunning());
    CHECK(scheduler.playingChord() == 1);
}

TEST_CASE("An empty chord in a progression is silence")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, false).requestSequence({{60}, {}, {64}}, {1, 1, 1}, false);

    CHECK(block(scheduler, 150) == std::vector<Event>{{0, 60, true}, {100, 60, false}});
    CHECK(scheduler.playingChord() == 1);
    CHECK(block(scheduler, 100) == std::vector<Event>{{50, 64, true}});
    CHECK(scheduler.playingChord() == 2);
}

TEST_CASE("The metronome clicks on each beat, louder on the first of the bar")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, true);
    scheduler.setBeatsPerBar(3);
    scheduler.setMetronome(true);
    scheduler.requestSequence({{60}}, {4}, false);

    // A chord of 4 beats in 3/4: the accents fall on beats 1 and 4.
    CHECK(clicks(scheduler, 400) == std::vector<Click>{{0, true}, {100, false}, {200, false}, {300, true}});

    // Each time round, the loop starts on the first beat of a bar.
    CHECK(clicks(scheduler, 100) == std::vector<Click>{{0, true}});
}

TEST_CASE("Without the metronome, there are no clicks")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, true).requestSequence({{60}}, {4}, false);
    CHECK(clicks(scheduler, 1000).empty());
}

TEST_CASE("The count-in clicks a bar before the first chord, even without the metronome")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, true);
    scheduler.setBeatsPerBar(4);
    scheduler.requestSequence({{60}}, {2}, true);

    std::vector<Event> events;
    CHECK(clicks(scheduler, 250, &events) == std::vector<Click>{{0, true}, {100, false}, {200, false}});
    CHECK(events.empty());
    CHECK(scheduler.isRunning());
    CHECK(scheduler.playingChord() == -1);

    // The fourth click at sample 300, then the chord on the next beat, at 400.
    CHECK(clicks(scheduler, 250, &events) == std::vector<Click>{{50, false}});
    CHECK(events == std::vector<Event>{{150, 60, true}});
    CHECK(scheduler.playingChord() == 0);
}

TEST_CASE("A new tempo is heard from the next beat")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, false).requestSequence({{60}, {62}, {64}}, {1, 1, 1}, false);
    CHECK(block(scheduler, 150).size() == 3);

    // The beat at sample 200 was already counted at the old tempo; after it, a beat is 200 samples.
    scheduler.setTempo(300.0);
    CHECK(block(scheduler, 300) == std::vector<Event>{{50, 62, false}, {50, 64, true}, {250, 64, false}});
}

TEST_CASE("A change while it plays goes on from the same place, and a changed chord is heard at once")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, true).requestSequence({{60}, {62}}, {2, 2}, false);
    CHECK(block(scheduler, 150) == std::vector<Event>{{0, 60, true}});

    // The sounding chord changed: its new notes now, and the next chord still at sample 200.
    scheduler.updateSequence({{61}, {62}}, {2, 2});
    CHECK(block(scheduler, 10) == std::vector<Event>{{0, 60, false}, {0, 61, true}});
    CHECK(scheduler.playingChord() == 0);
    CHECK(block(scheduler, 100) == std::vector<Event>{{40, 61, false}, {40, 62, true}});
}

TEST_CASE("A change that leaves the sounding chord as it was doesn't restart it")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, true).requestSequence({{60}, {62}}, {2, 2}, false);
    block(scheduler, 150);

    scheduler.updateSequence({{60}, {64}}, {2, 2});
    CHECK(block(scheduler, 10).empty());
    CHECK(block(scheduler, 100) == std::vector<Event>{{40, 60, false}, {40, 64, true}});
}

TEST_CASE("A progression made shorter than the chord sounding goes back to its start")
{
    ChordScheduler scheduler;
    counting(scheduler, 600.0, true).requestSequence({{60}, {62}, {64}}, {1, 1, 1}, false);
    block(scheduler, 250);
    CHECK(scheduler.playingChord() == 2);

    scheduler.updateSequence({{60}}, {1});
    CHECK(block(scheduler, 10) == std::vector<Event>{{0, 64, false}, {0, 60, true}});
    CHECK(scheduler.playingChord() == 0);
}

TEST_CASE("A change with nothing playing plays nothing")
{
    ChordScheduler scheduler;
    scheduler.updateSequence({{60}}, {1});
    CHECK(block(scheduler, 512).empty());
    CHECK_FALSE(scheduler.isPlaying());
}

TEST_CASE("A single chord is not a progression playing")
{
    ChordScheduler scheduler;
    scheduler.request({60});
    block(scheduler, 512);
    CHECK(scheduler.isPlaying());
    CHECK_FALSE(scheduler.isRunning());
    CHECK(scheduler.playingChord() == -1);
}

TEST_CASE("Stopping a progression switches its chord off")
{
    ChordScheduler scheduler;
    counting(scheduler, 60.0, true).requestSequence({{60}, {62}}, {4, 4}, false);
    block(scheduler, 512);

    scheduler.request({});
    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 60, false}});
    CHECK(scheduler.playingChord() == -1);
    CHECK_FALSE(scheduler.isRunning());
    CHECK_FALSE(scheduler.isPlaying());
}

TEST_CASE("Clicking a chord while a progression plays stops the progression")
{
    ChordScheduler scheduler;
    counting(scheduler, 60.0, true).requestSequence({{60}, {62}}, {4, 4}, false);
    block(scheduler, 512);

    scheduler.request({67});
    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 60, false}, {0, 67, true}});
    CHECK(scheduler.playingChord() == -1);
    CHECK_FALSE(scheduler.isRunning());
}

TEST_CASE("A progression longer than the most chords is cut there")
{
    ChordScheduler scheduler;
    std::vector<std::vector<int>> chords(ChordScheduler::maxChords + 6, std::vector<int>{60});
    std::vector<int> beats(chords.size(), 1);
    counting(scheduler, 6000.0, false).requestSequence(chords, beats, false);

    int notesOn = 0;
    scheduler.process(100000, [&](int, int, bool on) { notesOn += on ? 1 : 0; });
    CHECK(notesOn == static_cast<int>(ChordScheduler::maxChords));
}
