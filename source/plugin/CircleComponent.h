// The circle of intervals on the screen (decisions 2 and 14): 12 points around a ring, the tonic at the top and a
// semitone per step going clockwise. A left click marks or unmarks a note; a right click makes a note the root. The
// marked notes are joined into a shape, coloured by what each note does in the chord, with the chord's name and degree
// in the middle. The music theory (theory/Circle.h) decides the root, the spelling and the name.

#pragma once

#include "plugin/CircleState.h"
#include "plugin/Preferences.h"

#include <juce_gui_basics/juce_gui_basics.h>

class CircleComponent final : public juce::Component
{
public:
    CircleComponent(CircleState& state, const Preferences& preferences);

    // Reads the circle again, after something outside it changed, like the tonic or a ready shape.
    void refresh();

    // Called after a click changed the circle, so the window can show it elsewhere (the lit ready shape).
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

    CircleState& state;
    const Preferences& preferences;
    harmo::CircleReading reading;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CircleComponent)
};
