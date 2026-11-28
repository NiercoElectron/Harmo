// The circle of intervals on the screen (decisions 2, 14 and 18): 12 points around a ring, the tonic at the top and a
// semitone per step going clockwise. It edits the chord selected in the progression: a left click marks or unmarks a
// note; a right click makes a note the root, or carries a ready shape there. The marked notes are joined into a shape,
// coloured by what each note does in the chord, with the chord's name and degree in the middle. The notes of the scale
// are lit. The music theory (theory/Circle.h) decides the root, the spelling and the name.
//
// With an empty progression there is no chord to edit, and the circle only shows the scale.

#pragma once

#include "model/Song.h"
#include "plugin/Preferences.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

class CircleComponent final : public juce::Component
{
public:
    CircleComponent(harmo::Song& song, const Preferences& preferences);

    // Reads the circle again, after something outside it changed: the tonic, the scale, a ready shape, the chord
    // selected.
    void refresh();

    // Called after a click changed the chord, so the window can show it elsewhere and play it.
    std::function<void()> onChange;

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;

private:
    juce::Point<float> centre() const;
    float ringRadius() const;

    // Where a point sits, at a distance from the centre.
    juce::Point<float> placeOf(int point, float distance) const;

    // The point under the mouse, or -1. Anywhere near the ring counts, labels included, so the targets are big.
    int pointAt(juce::Point<float> position) const;

    harmo::Song& song;
    const Preferences& preferences;
    harmo::CircleReading reading;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CircleComponent)
};
