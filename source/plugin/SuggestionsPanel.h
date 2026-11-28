// What could come next (decision 19): under the progression, the chords Harmo suggests after the selected one, as
// cards with the chord's name and the name of its move ("ii → V", "V7/ii", "iv from minor", "subV7"). The mouse
// resting on a card lights it and shows why the move works; a click adds it just after the selected chord, and a right
// click only plays it.

#pragma once

#include "model/Song.h"
#include "plugin/Preferences.h"
#include "theory/Suggest.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

class SuggestionsPanel final : public juce::Component, public juce::SettableTooltipClient
{
public:
    SuggestionsPanel(harmo::Song& song, const Preferences& preferences);

    // A card was clicked: add it after the selected chord.
    std::function<void(const harmo::Suggestion&)> onChoose;

    // A card was right clicked: play it, without adding it.
    std::function<void(const harmo::Suggestion&)> onHear;

    // What a suggestion's notes are, to name or play them.
    static harmo::CircleReading read(const harmo::Suggestion& suggestion);

    // Works the suggestions out again, after the selected chord, the tonic or the scale changed.
    void refresh();

    // The suggestions on the cards, in order, for the tests.
    const std::vector<harmo::Suggestion>& current() const { return suggestions; }

    void paint(juce::Graphics&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> cardBounds(size_t card) const;

    // The card under a point, or -1.
    int cardAt(juce::Point<int> position) const;

    void setHovered(int card);

    harmo::Song& song;
    const Preferences& preferences;
    std::vector<harmo::Suggestion> suggestions;
    int hovered = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SuggestionsPanel)
};
