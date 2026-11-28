// See SuggestionsPanel.h.

#include "plugin/SuggestionsPanel.h"

#include "plugin/Colours.h"
#include "theory/Describe.h"

namespace
{
constexpr int titleHeight = 28;
constexpr int cardWidth = 112;
constexpr int cardHeight = 64;
constexpr int gap = 8;

juce::String fromStd(const std::string& text)
{
    return juce::String::fromUTF8(text.c_str());
}

// What a suggestion's notes are called, read the same way as a chord of the progression.
harmo::CircleReading readSuggestion(const harmo::Suggestion& suggestion)
{
    harmo::ProgressionChord chord;
    for (const int point : suggestion.points)
        chord.marked[static_cast<size_t>(point)] = true;
    chord.root = {suggestion.root, false};
    return chord.read();
}
} // namespace

SuggestionsPanel::SuggestionsPanel(harmo::Song& theSong, const Preferences& personalPreferences)
    : song(theSong), preferences(personalPreferences)
{
}

void SuggestionsPanel::refresh()
{
    suggestions.clear();
    if (const auto* chord = song.selectedChord())
    {
        // Reading a copy, so working out suggestions never changes the song.
        auto copy = *chord;
        suggestions = harmo::suggestNext(song.selectedKey().mode, copy.read());
    }

    hovered = -1;
    setTooltip({});
    repaint();
}

juce::Rectangle<int> SuggestionsPanel::cardBounds(size_t card) const
{
    // As many cards to a row as fit, then the next row.
    const int perRow = juce::jmax(1, (getWidth() + gap) / (cardWidth + gap));
    const int row = static_cast<int>(card) / perRow;
    const int column = static_cast<int>(card) % perRow;
    return {column * (cardWidth + gap), titleHeight + row * (cardHeight + gap), cardWidth, cardHeight};
}

int SuggestionsPanel::cardAt(juce::Point<int> position) const
{
    for (size_t i = 0; i < suggestions.size(); ++i)
    {
        if (cardBounds(i).contains(position))
            return static_cast<int>(i);
    }
    return -1;
}

void SuggestionsPanel::paint(juce::Graphics& g)
{
    const auto accidentals = preferences.accidentals();
    const auto titleArea = getLocalBounds().removeFromTop(titleHeight - 6);

    auto copy = song.selectedChord() != nullptr ? *song.selectedChord() : harmo::ProgressionChord{};
    const auto selected = harmo::describeChord(song.selectedKey().tonic, copy.read(), accidentals);

    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.setColour(colours::quiet);
    if (song.selectedChord() == nullptr)
    {
        g.drawText("Press 1 to 7, or +, to start the progression", titleArea, juce::Justification::bottomLeft);
        return;
    }
    if (suggestions.empty())
    {
        g.drawText("Mark notes on the circle to see what could come next", titleArea, juce::Justification::bottomLeft);
        return;
    }
    g.drawText("Next after " + fromStd(selected.name), titleArea, juce::Justification::bottomLeft);

    for (size_t i = 0; i < suggestions.size(); ++i)
    {
        auto area = cardBounds(i).toFloat().reduced(1.0f);
        const bool isHovered = hovered == static_cast<int>(i);

        g.setColour(isHovered ? colours::forRole(harmo::Role::root).withAlpha(0.2f) : colours::ring.withAlpha(0.15f));
        g.fillRoundedRectangle(area, 8.0f);
        g.setColour(isHovered ? colours::forRole(harmo::Role::root) : colours::ring);
        g.drawRoundedRectangle(area, 8.0f, isHovered ? 2.0f : 1.0f);

        const auto name = harmo::describeChord(song.selectedKey().tonic, readSuggestion(suggestions[i]), accidentals).name;
        g.setColour(colours::text);
        g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
        g.drawFittedText(fromStd(name), area.removeFromTop(area.getHeight() * 0.58f).toNearestInt(),
                         juce::Justification::centredBottom, 1);
        g.setColour(colours::quiet);
        g.setFont(juce::FontOptions(12.5f));
        g.drawFittedText(fromStd(suggestions[i].label), area.reduced(4.0f, 0.0f).toNearestInt(),
                         juce::Justification::centredTop, 1);
    }
}

void SuggestionsPanel::setHovered(int card)
{
    if (card == hovered)
        return;

    hovered = card;
    // The sentence on the move, and how to use the card, as there is no other sign that a right click plays it.
    setTooltip(card >= 0 ? fromStd(suggestions[static_cast<size_t>(card)].explanation) +
                               " Click to add it, right click to hear it."
                         : juce::String());
    repaint();
}

void SuggestionsPanel::mouseMove(const juce::MouseEvent& event)
{
    setHovered(cardAt(event.getPosition()));
}

void SuggestionsPanel::mouseExit(const juce::MouseEvent&)
{
    setHovered(-1);
}

void SuggestionsPanel::mouseDown(const juce::MouseEvent& event)
{
    const int card = cardAt(event.getPosition());
    if (card < 0)
        return;

    // Copied first: choosing changes the song, and refresh() replaces the suggestions.
    const auto chosen = suggestions[static_cast<size_t>(card)];

    // A right click only plays the chord, to hear it before choosing it.
    if (event.mods.isPopupMenu())
    {
        if (onHear)
            onHear(chosen);
        return;
    }
    if (onChoose)
        onChoose(chosen);
}

harmo::CircleReading SuggestionsPanel::read(const harmo::Suggestion& suggestion)
{
    return readSuggestion(suggestion);
}
