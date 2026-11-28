// What could come next after a chord (decision 19): checked against what a musician would offer, in C.

#include "theory/Describe.h"
#include "theory/Scale.h"
#include "theory/Suggest.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>

using namespace harmo;

namespace
{
// The chord on a degree of the scale, as the circle reads it.
CircleReading degree(Mode mode, int number, bool withSeventh)
{
    const auto chord = diatonicChord(mode, number, withSeventh);
    return readCircle(chord.points, RootChoice{chord.root, false});
}

// A chord by its root and its points, in any order.
CircleReading chordOn(int root, std::vector<int> points)
{
    std::sort(points.begin(), points.end());
    return readCircle(points, RootChoice{root, false});
}

// Each suggestion as "name (label)", in C, with flats as most chord charts write them: "Bb (bVII from minor)".
std::vector<std::string> named(const std::vector<Suggestion>& suggestions)
{
    std::vector<std::string> names;
    for (const auto& suggestion : suggestions)
    {
        const auto reading = readCircle(suggestion.points, RootChoice{suggestion.root, false});
        names.push_back(describeChord(0, reading, Accidentals::flats).name + " (" + suggestion.label + ")");
    }
    return names;
}

std::vector<std::string> ofKind(const std::vector<Suggestion>& suggestions, SuggestionKind kind)
{
    std::vector<Suggestion> some;
    for (const auto& suggestion : suggestions)
    {
        if (suggestion.kind == kind)
            some.push_back(suggestion);
    }
    return named(some);
}
} // namespace

TEST_CASE("After I in major: the chords of the key, their dominants, borrowed chords and tritone substitutions")
{
    const auto next = suggestNext(Mode::major, degree(Mode::major, 1, false));

    CHECK(ofKind(next, SuggestionKind::inKey) ==
          std::vector<std::string>{"F (I → IV)", "G (I → V)", "Dm (I → ii)", "Am (I → vi)"});
    CHECK(ofKind(next, SuggestionKind::secondaryDominant) ==
          std::vector<std::string>{"C7 (V7/IV)", "D7 (V7/V)", "A7 (V7/ii)"});
    CHECK(ofKind(next, SuggestionKind::borrowed) ==
          std::vector<std::string>{"Fm (iv from minor)", "Bb (bVII from minor)", "Ab (bVI from minor)"});
    CHECK(ofKind(next, SuggestionKind::tritoneSubstitution) ==
          std::vector<std::string>{"Gb7 (subV7/IV)", "Ab7 (subV7/V)"});

    // The kinds come in this order, so the row reads from the closest to the furthest from the key.
    CHECK(next.front().kind == SuggestionKind::inKey);
    CHECK(next.back().kind == SuggestionKind::tritoneSubstitution);
}

TEST_CASE("After ii7 in major: V7 first, and the tritone substitution going home")
{
    const auto next = suggestNext(Mode::major, degree(Mode::major, 2, true));

    // A chord with a seventh gets seventh chords.
    CHECK(ofKind(next, SuggestionKind::inKey) ==
          std::vector<std::string>{"G7 (ii → V)", "Am7 (ii → vi)", "Em7 (ii → iii)", "Cmaj7 (ii → I)"});

    // G7, the V7 of I, is already in the key, so it isn't offered again as a secondary dominant.
    CHECK(ofKind(next, SuggestionKind::secondaryDominant) ==
          std::vector<std::string>{"D7 (V7/V)", "E7 (V7/vi)", "B7 (V7/iii)"});
    CHECK(ofKind(next, SuggestionKind::borrowed) ==
          std::vector<std::string>{"Fm7 (iv from minor)", "Bb7 (bVII from minor)", "Abmaj7 (bVI from minor)"});
    CHECK(ofKind(next, SuggestionKind::tritoneSubstitution) ==
          std::vector<std::string>{"Db7 (subV7)", "Ab7 (subV7/V)"});
}

TEST_CASE("After V7 in major: home first, then the deceptive cadence")
{
    const auto inKey = ofKind(suggestNext(Mode::major, degree(Mode::major, 5, true)), SuggestionKind::inKey);
    CHECK(inKey == std::vector<std::string>{"Cmaj7 (V → I)", "Dm7 (V → ii)", "Am7 (V → vi)", "Fmaj7 (V → IV)"});
}

TEST_CASE("Chords from outside the key resolve where they lead")
{
    // A secondary dominant goes a fifth down: D7 to G7.
    const auto afterD7 = ofKind(suggestNext(Mode::major, chordOn(2, {2, 6, 9, 0})), SuggestionKind::inKey);
    REQUIRE_FALSE(afterD7.empty());
    CHECK(afterD7.front() == "G7 (II → V)");

    // A tritone substitution goes a half step down: Db7 to Cmaj7.
    const auto afterDb7 = ofKind(suggestNext(Mode::major, chordOn(1, {1, 5, 8, 11})), SuggestionKind::inKey);
    REQUIRE_FALSE(afterDb7.empty());
    CHECK(afterDb7.front() == "Cmaj7 (bII → I)");

    // A borrowed bVII goes home a step up, among others.
    const auto afterBb = ofKind(suggestNext(Mode::major, chordOn(10, {10, 2, 5})), SuggestionKind::inKey);
    CHECK(afterBb == std::vector<std::string>{"F (bVII → IV)", "C (bVII → I)", "Am (bVII → vi)", "G (bVII → V)"});
}

TEST_CASE("After i in minor: the chords of the minor key, and V and IV from major")
{
    const auto next = suggestNext(Mode::minor, degree(Mode::minor, 1, false));

    CHECK(ofKind(next, SuggestionKind::inKey) ==
          std::vector<std::string>{"Fm (i → iv)", "Gm (i → v)", "Bb (i → bVII)", "Ab (i → bVI)"});
    CHECK(ofKind(next, SuggestionKind::secondaryDominant) ==
          std::vector<std::string>{"C7 (V7/iv)", "D7 (V7/v)", "F7 (V7/bVII)"});
    CHECK(ofKind(next, SuggestionKind::borrowed) ==
          std::vector<std::string>{"G (V from major)", "F (IV from major)"});
    CHECK(ofKind(next, SuggestionKind::tritoneSubstitution) ==
          std::vector<std::string>{"Gb7 (subV7/iv)", "Ab7 (subV7/v)"});
}

TEST_CASE("After V in minor, the major V borrowed, home is first")
{
    const auto inKey = ofKind(suggestNext(Mode::minor, chordOn(7, {7, 11, 2})), SuggestionKind::inKey);
    REQUIRE_FALSE(inKey.empty());
    CHECK(inKey.front() == "Cm (V → i)");
}

TEST_CASE("The mode's own chords are in the key, not borrowed")
{
    // In Mixolydian, bVII is a chord of the scale.
    const auto next = suggestNext(Mode::mixolydian, degree(Mode::mixolydian, 1, false));
    CHECK(ofKind(next, SuggestionKind::inKey) ==
          std::vector<std::string>{"F (I → IV)", "Gm (I → v)", "Dm (I → ii)", "Bb (I → bVII)"});
    for (const auto& name : ofKind(next, SuggestionKind::borrowed))
        CHECK(name.rfind("Bb ", 0) != 0);
}

TEST_CASE("Every suggestion is a chord Harmo can name, and says why")
{
    for (const auto& info : modes())
    {
        for (int number = 1; number <= 7; ++number)
        {
            for (const bool withSeventh : {false, true})
            {
                const auto chord = degree(info.mode, number, withSeventh);
                for (const auto& suggestion : suggestNext(info.mode, chord))
                {
                    const auto reading = readCircle(suggestion.points, RootChoice{suggestion.root, false});
                    CHECK(reading.suffix.has_value());
                    CHECK(reading.root.point == suggestion.root);
                    CHECK_FALSE(suggestion.label.empty());
                    CHECK_FALSE(suggestion.explanation.empty());
                }
            }
        }
    }
}

TEST_CASE("Nothing is suggested after an empty chord")
{
    CHECK(suggestNext(Mode::major, readCircle({}, RootChoice{})).empty());
}
