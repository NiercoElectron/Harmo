// The progression on the screen (decision 18): a row of chords, each with its name and degree, and a + at the end.
// A click selects a chord (the circle then edits it); dragging a chord moves it; the × in the corner of the chord under
// the mouse removes it; the chord sounding while the progression plays is lit.

#pragma once

#include "model/Song.h"
#include "plugin/Preferences.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>

class ProgressionStrip final : public juce::Component
{
public:
    ProgressionStrip(harmo::Song& song, const Preferences& preferences);

    // A chord was clicked and is now selected.
    std::function<void()> onSelect;

    // The + was clicked.
    std::function<void()> onAdd;

    // A chord was dragged to another place.
    std::function<void()> onMove;

    // A chord was removed with its ×.
    std::function<void()> onRemove;

    // Lights the chord sounding in the progression, or none with -1.
    void setPlaying(int chord);

    // Draws the progression again after it changed: a chord added, removed, edited, or the tonic or the scale.
    void refresh();

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;

private:
    // Each chord's width: wide when there is room, narrower when there are many.
    int chordWidth() const;
    juce::Rectangle<int> chordBounds(size_t chord) const;

    // Where the × that removes a chord is, in its top right corner.
    juce::Rectangle<int> removeBounds(size_t chord) const;

    // The chord under a point, or -1.
    int chordAt(juce::Point<int> position) const;

    // Where a dragged chord would land: 0 is before the first chord, the number of chords after the last.
    size_t dropPlaceAt(int x) const;

    harmo::Song& song;
    const Preferences& preferences;
    juce::TextButton addButton;

    int playing = -1;

    // The chord under the mouse, which shows its ×, or -1.
    int hovered = -1;

    // The chord being dragged, and where it would land, while a drag is on.
    std::optional<size_t> dragged;
    bool dragging = false;
    size_t dropPlace = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProgressionStrip)
};
