// See ShapesPanel.h.

#include "plugin/ShapesPanel.h"

#include "plugin/Colours.h"
#include "theory/Chord.h"

namespace
{
constexpr int columns = 3;
constexpr int buttonHeight = 28;
constexpr int gap = 4;
constexpr int titleHeight = 24;
} // namespace

ShapesPanel::ShapesPanel()
{
    const auto& shapes = harmo::chordShapes();
    for (size_t i = 0; i < shapes.size(); ++i)
    {
        auto button = std::make_unique<juce::TextButton>(juce::String::fromUTF8(shapes[i].label.c_str()));
        button->setColour(juce::TextButton::buttonOnColourId, colours::forRole(harmo::Role::root).withAlpha(0.6f));

        // The window keeps the keys, so the space bar plays the chord instead of pressing this button again.
        button->setWantsKeyboardFocus(false);
        button->onClick = [this, i] {
            if (onShapeChosen)
                onShapeChosen(i);
        };
        addAndMakeVisible(*button);
        buttons.push_back(std::move(button));
    }
}

void ShapesPanel::showShape(std::optional<size_t> shape)
{
    for (size_t i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState(shape == i, juce::dontSendNotification);
}

void ShapesPanel::paint(juce::Graphics& g)
{
    g.setColour(colours::quiet);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    for (const auto& [title, area] : groupTitles)
        g.drawText(title, area, juce::Justification::bottomLeft);
}

void ShapesPanel::resized()
{
    // Each group starts with its name, then its buttons, three to a row.
    const auto& shapes = harmo::chordShapes();
    const int buttonWidth = (getWidth() - gap * (columns - 1)) / columns;

    groupTitles.clear();
    int y = 0;
    int column = 0;

    for (size_t i = 0; i < shapes.size(); ++i)
    {
        const bool newGroup = i == 0 || shapes[i].group != shapes[i - 1].group;
        if (newGroup)
        {
            if (i > 0)
                y += buttonHeight + gap;
            groupTitles.emplace_back(shapes[i].group, juce::Rectangle<int>(0, y, getWidth(), titleHeight - 6));
            y += titleHeight;
            column = 0;
        }
        else if (column == columns)
        {
            y += buttonHeight + gap;
            column = 0;
        }

        buttons[i]->setBounds(column * (buttonWidth + gap), y, buttonWidth, buttonHeight);
        ++column;
    }
}
