// What could come next after a chord (decision 19): the chords Harmo offers under the progression, each with the name
// of its move ("ii → V", "V7/ii", "iv from minor", "subV7") and a sentence saying why it works.
//
// Four kinds, in this order:
//   - In the key: chords of the scale the root moves to, the strongest moves first: down a fifth, up a fifth, up a
//     step, down a step, down a third. A dominant seventh also tries a half step down, where a tritone substitution
//     resolves.
//   - Secondary dominants: the V7 of each of those chords, when it isn't in the scale already.
//   - Borrowed chords: from the parallel minor in a major scale (iv, bVII, bVI, bIII), from the parallel major in a
//     minor one (V, IV).
//   - Tritone substitutions: the dominant seventh a half step above each of those chords, the tonic first.
//
// Chords are points on the circle counted from the tonic, like everywhere else, so the same suggestions work in every
// key. Plain C++, without JUCE (AGENTS.md).

#pragma once

#include "theory/Circle.h"
#include "theory/Scale.h"

#include <string>
#include <vector>

namespace harmo
{
enum class SuggestionKind
{
    inKey,
    secondaryDominant,
    borrowed,
    tritoneSubstitution,
};

struct Suggestion
{
    SuggestionKind kind = SuggestionKind::inKey;

    // The root's point on the circle.
    int root = 0;

    // Every point of the chord, the root first.
    std::vector<int> points;

    // The move, short enough to fit under the chord's name: "ii → V", "V7/ii", "iv from minor", "subV7".
    std::string label;

    // One sentence on why the move works, for the tooltip.
    std::string explanation;
};

// What could come next after a chord in a scale. A chord with a seventh gets seventh chords, a triad gets triads;
// secondary dominants and tritone substitutions are always dominant sevenths. Nothing for an empty chord.
std::vector<Suggestion> suggestNext(Mode mode, const CircleReading& chord);
} // namespace harmo
