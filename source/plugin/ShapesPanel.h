// The ready shapes (decision 16): a column of buttons next to the circle, one per chord Harmo knows, in groups (Triads,
// Sixths, Sevenths, Ninths). A click puts the shape on the circle at the chord's root; the shape on the circle stays
// lit while its notes are still that shape.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

class ShapesPanel final : public juce::Component
{
public:
    ShapesPanel();

    // Called with the shape's place in harmo::chordShapes() when its button is clicked.
    std::function<void(size_t)> onShapeChosen;

    // Lights the button of the shape on the circle, or none.
    void showShape(std::optional<size_t> shape);

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    std::vector<std::unique_ptr<juce::TextButton>> buttons;

    // Where each group's name is written, worked out in resized.
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> groupTitles;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ShapesPanel)
};
