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
    CHECK_FALSE(scheduler.isSounding());
}

TEST_CASE("A chord starts at the first sample of the next block")
{
    ChordScheduler scheduler;
    scheduler.setChordLength(1000);
    REQUIRE(scheduler.request({50, 60, 62}));

    CHECK(block(scheduler, 512) == std::vector<Event>{{0, 50, true}, {0, 60, true}, {0, 62, true}});
    CHECK(scheduler.isSounding());
}

TEST_CASE("A chord stops after its length, at the right sample")
{
    ChordScheduler scheduler;
    scheduler.setChordLength(1000);
    scheduler.request({48, 60});

    CHECK(block(scheduler, 512).size() == 2);         // starts; 1000 samples left, 488 after this block
    CHECK(block(scheduler, 400).empty());             // 88 left after this block
    CHECK(block(scheduler, 512) == std::vector<Event>{{88, 48, false}, {88, 60, false}});
    CHECK_FALSE(scheduler.isSounding());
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
    CHECK_FALSE(scheduler.isSounding());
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
