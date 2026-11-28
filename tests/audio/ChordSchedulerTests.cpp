// Notes switched on and off at the right sample, from chords asked for by the window (decision 17).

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

TEST_CASE("A progression plays its chords one after the other")
{
    ChordScheduler scheduler;
    scheduler.requestSequence({{48, 60}, {50, 62}, {43, 67}}, 1000);

    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 48, true}, {0, 60, true}});
    CHECK(scheduler.playingChord() == 0);

    // 488 samples into this block the first chord ends and the second starts.
    CHECK(block(scheduler, 512) ==
          std::vector<Event>{{488, 48, false}, {488, 60, false}, {488, 50, true}, {488, 62, true}});
    CHECK(scheduler.playingChord() == 1);

    // The second chord started at sample 1000, so it ends at 2000: 464 samples into the fourth block (1536 to 2047).
    CHECK(block(scheduler, 512).empty());
    CHECK(block(scheduler, 512) ==
          std::vector<Event>{{464, 50, false}, {464, 62, false}, {464, 43, true}, {464, 67, true}});
    CHECK(scheduler.playingChord() == 2);
}

TEST_CASE("A progression stops after its last chord")
{
    ChordScheduler scheduler;
    scheduler.requestSequence({{60}, {62}, {64}}, 100);

    // Short chords: all three start and stop inside one block.
    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 60, true},
                                                      {100, 60, false},
                                                      {100, 62, true},
                                                      {200, 62, false},
                                                      {200, 64, true},
                                                      {300, 64, false}});
    CHECK(scheduler.playingChord() == -1);
    CHECK_FALSE(scheduler.isPlaying());
}

TEST_CASE("An empty chord in a progression is a bar of silence")
{
    ChordScheduler scheduler;
    scheduler.requestSequence({{60}, {}, {64}}, 100);

    CHECK(block(scheduler, 150) == std::vector<Event>{{0, 60, true}, {100, 60, false}});
    CHECK(scheduler.playingChord() == 1);
    CHECK(block(scheduler, 100) == std::vector<Event>{{50, 64, true}});
    CHECK(scheduler.playingChord() == 2);
}

TEST_CASE("A single chord is not a progression playing")
{
    ChordScheduler scheduler;
    scheduler.request({60});
    block(scheduler, 512);
    CHECK(scheduler.isPlaying());
    CHECK(scheduler.playingChord() == -1);
}

TEST_CASE("Stopping a progression switches its chord off")
{
    ChordScheduler scheduler;
    scheduler.requestSequence({{60}, {62}}, 10000);
    block(scheduler, 512);

    scheduler.request({});
    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 60, false}});
    CHECK(scheduler.playingChord() == -1);
    CHECK_FALSE(scheduler.isPlaying());
}

TEST_CASE("Clicking a chord while a progression plays stops the progression")
{
    ChordScheduler scheduler;
    scheduler.requestSequence({{60}, {62}}, 10000);
    block(scheduler, 512);

    scheduler.request({67});
    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 60, false}, {0, 67, true}});
    CHECK(scheduler.playingChord() == -1);
}

TEST_CASE("A progression longer than the most chords is cut there")
{
    ChordScheduler scheduler;
    std::vector<std::vector<int>> chords(ChordScheduler::maxChords + 6, std::vector<int>{60});
    scheduler.requestSequence(chords, 10);

    int notesOn = 0;
    scheduler.process(100000, [&](int, int, bool on) { notesOn += on ? 1 : 0; });
    CHECK(notesOn == static_cast<int>(ChordScheduler::maxChords));
}
