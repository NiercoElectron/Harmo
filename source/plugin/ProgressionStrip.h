// The progression on the screen (decisions 18 and 20), laid out in bars like a chord chart: rows of 4 bars, each chord
// as wide as it lasts, with the bar numbers above and faint lines on the beats. A chord that crosses the end of a row
// goes on in the next one.
//
// A click selects a chord (the circle then edits it); dragging a chord moves it; dragging its right edge makes it
// longer or shorter, a beat at a time; the × in the corner of the chord under the mouse removes it; the chord sounding
// while the progression plays is lit. Where the key changes (decision 21), a mark over the chord names the new key, with
// a × that takes the change away. It is as tall as its rows, and the window scrolls it when it has more rows than
// fit.

#pragma once

#include "model/Song.h"
#include "plugin/Preferences.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>
#include <vector>

class ProgressionStrip final : public juce::Component
{
public:
    ProgressionStrip(harmo::Song& song, const Preferences& preferences);

    // A chord was clicked and is now selected.
    std::function<void()> onSelect;

    // The + was clicked.
    std::function<void()> onAdd;

    // A chord was dragged to another place, made longer or shorter, or removed with its ×, or a key change was taken
    // away.
    std::function<void()> onChange;

    // Lights the chord sounding in the progression, or none with -1.
    void setPlaying(int chord);

    // Draws the progression again after it changed: a chord added, removed, edited, the tonic, the scale or the time
    // signature. Takes the height its rows need.
    void refresh();

    // How tall the rows are in a width: as many rows as the chords and the + take.
    int heightFor(int width) const;

    // Where the selected chord starts, so the window can scroll to it.
    juce::Rectangle<int> selectedBounds() const;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;

private:
    // A piece of a chord inside one row. Most chords are one piece; one that crosses the end of a row is two or more.
    struct Piece
    {
        size_t chord = 0;
        juce::Rectangle<float> area;
        bool first = true;
        bool last = true;
    };

    // A key's mark over the chord it starts on: the song's key over the first chord when the key changes somewhere,
    // and each change, which has a × to take it away.
    struct KeyMark
    {
        size_t chord = 0;
        juce::String text;
        juce::Rectangle<float> area;
        bool removable = false;
    };

    std::vector<KeyMark> keyMarks() const;

    // The × of a key change's mark.
    static juce::Rectangle<float> crossOf(const KeyMark& mark);

    int beatsPerRow() const;
    float beatWidth(int width) const;

    // Where a beat of the progression falls: its row, and its x in the row.
    juce::Point<float> placeOf(int beat, int width) const;

    std::vector<Piece> pieces() const;

    // Where the + goes: just after the last chord, or at the start of the next row when the row is full.
    juce::Rectangle<int> addBounds(int width) const;

    // The chord under a point, or -1.
    int chordAt(juce::Point<int> position) const;

    // The chord whose right edge is under a point, to drag its length, or -1.
    int edgeAt(juce::Point<int> position) const;

    // Where the × that removes a chord is, in the top right corner of its first piece.
    juce::Rectangle<int> removeBounds(size_t chord) const;

    // The beat under a point, counted from the start of the progression, with its fraction.
    float beatAt(juce::Point<int> position) const;

    // Where a dragged chord would land: 0 is before the first chord, the number of chords after the last.
    size_t dropPlaceAt(juce::Point<int> position) const;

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

    // The chord whose length is being dragged.
    std::optional<size_t> stretching;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProgressionStrip)
};
