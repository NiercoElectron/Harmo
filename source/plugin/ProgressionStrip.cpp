// See ProgressionStrip.h.

#include "plugin/ProgressionStrip.h"

#include "plugin/Colours.h"
#include "theory/Describe.h"

namespace
{
constexpr int widest = 120;
constexpr int narrowest = 64;
constexpr int gap = 8;
constexpr int addWidth = 40;

// A drag starts after the mouse moved this far, so a plain click never moves a chord.
constexpr int dragDistance = 6;

// The × in the corner of a chord: its size, and how far from the corner.
constexpr int removeSize = 20;
constexpr int removeInset = 4;

juce::String fromStd(const std::string& text)
{
    return juce::String::fromUTF8(text.c_str());
}
} // namespace

ProgressionStrip::ProgressionStrip(harmo::Song& theSong, const Preferences& personalPreferences)
    : song(theSong), preferences(personalPreferences)
{
    addButton.setButtonText("+");
    addButton.setTooltip("Add a copy of the selected chord");

    // The window keeps the keys (decision 17).
    addButton.setWantsKeyboardFocus(false);
    addButton.onClick = [this] {
        if (onAdd)
            onAdd();
    };
    addAndMakeVisible(addButton);
}

void ProgressionStrip::setPlaying(int chord)
{
    if (chord == playing)
        return;
    playing = chord;
    repaint();
}

int ProgressionStrip::chordWidth() const
{
    // Narrower chords when there are many; past the narrowest, the last ones go out of sight until there is scrolling.
    const int count = static_cast<int>(song.chords.size());
    if (count == 0)
        return widest;
    const int room = getWidth() - addWidth - gap;
    return juce::jlimit(narrowest, widest, room / count - gap);
}

juce::Rectangle<int> ProgressionStrip::chordBounds(size_t chord) const
{
    const int width = chordWidth();
    return {static_cast<int>(chord) * (width + gap), 0, width, getHeight()};
}

juce::Rectangle<int> ProgressionStrip::removeBounds(size_t chord) const
{
    const auto bounds = chordBounds(chord);
    return {bounds.getRight() - removeInset - removeSize, bounds.getY() + removeInset, removeSize, removeSize};
}

int ProgressionStrip::chordAt(juce::Point<int> position) const
{
    for (size_t i = 0; i < song.chords.size(); ++i)
    {
        if (chordBounds(i).contains(position))
            return static_cast<int>(i);
    }
    return -1;
}

size_t ProgressionStrip::dropPlaceAt(int x) const
{
    const int step = chordWidth() + gap;
    const int place = (x + step / 2) / step;
    return static_cast<size_t>(juce::jlimit(0, static_cast<int>(song.chords.size()), place));
}

void ProgressionStrip::resized()
{
    const auto afterLast = song.chords.empty() ? 0 : chordBounds(song.chords.size() - 1).getRight() + gap;
    addButton.setBounds(afterLast, 0, addWidth, getHeight());
}

void ProgressionStrip::refresh()
{
    // The + follows the last chord, wherever that is now.
    resized();
    repaint();
}

void ProgressionStrip::paint(juce::Graphics& g)
{
    const auto accidentals = preferences.accidentals();

    for (size_t i = 0; i < song.chords.size(); ++i)
    {
        auto area = chordBounds(i).toFloat().reduced(1.0f);
        const bool isSelected = song.selected == i;
        const bool isPlaying = playing == static_cast<int>(i);

        g.setColour(isSelected ? colours::forRole(harmo::Role::root).withAlpha(0.2f) : colours::ring.withAlpha(0.25f));
        g.fillRoundedRectangle(area, 8.0f);

        // The selected chord has the root's blue; the one sounding, the fifth's green.
        if (isPlaying)
        {
            g.setColour(colours::forRole(harmo::Role::fifth));
            g.drawRoundedRectangle(area, 8.0f, 2.5f);
        }
        else if (isSelected)
        {
            g.setColour(colours::forRole(harmo::Role::root));
            g.drawRoundedRectangle(area, 8.0f, 2.0f);
        }
        else
        {
            g.setColour(colours::ring);
            g.drawRoundedRectangle(area, 8.0f, 1.0f);
        }

        // Reading a copy, so drawing never changes the song.
        auto chord = song.chords[i];
        const auto description = harmo::describeChord(song.tonic, chord.read(), accidentals);
        const auto name = description.name.empty() ? juce::String("-") : fromStd(description.name);

        g.setColour(colours::text);
        g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
        g.drawFittedText(name, area.removeFromTop(area.getHeight() * 0.62f).toNearestInt(), juce::Justification::centredBottom,
                         1);
        g.setColour(colours::quiet);
        g.setFont(juce::FontOptions(14.0f));
        g.drawText(fromStd(description.degree), area, juce::Justification::centredTop);

        // The × only on the chord under the mouse, so the row stays clean, and not while a chord is dragged.
        if (hovered == static_cast<int>(i) && !dragging)
        {
            const auto cross = removeBounds(i).toFloat();
            g.setColour(colours::ring.withAlpha(0.6f));
            g.fillEllipse(cross);
            g.setColour(colours::text);
            const auto inner = cross.reduced(6.5f);
            g.drawLine({inner.getTopLeft(), inner.getBottomRight()}, 1.6f);
            g.drawLine({inner.getBottomLeft(), inner.getTopRight()}, 1.6f);
        }
    }

    // Where a dragged chord would land.
    if (dragging)
    {
        const int x = static_cast<int>(dropPlace) * (chordWidth() + gap) - gap / 2;
        g.setColour(colours::forRole(harmo::Role::root));
        g.fillRect(x - 1, 0, 3, getHeight());
    }
}

void ProgressionStrip::mouseDown(const juce::MouseEvent& event)
{
    dragging = false;
    dragged.reset();

    const int chord = chordAt(event.getPosition());
    if (chord < 0)
        return;

    // The × removes its chord without selecting it or playing anything.
    if (removeBounds(static_cast<size_t>(chord)).contains(event.getPosition()))
    {
        song.remove(static_cast<size_t>(chord));
        hovered = chordAt(event.getPosition());
        refresh();
        if (onRemove)
            onRemove();
        return;
    }

    song.selected = static_cast<size_t>(chord);
    dragged = static_cast<size_t>(chord);
    repaint();
    if (onSelect)
        onSelect();
}

void ProgressionStrip::mouseDrag(const juce::MouseEvent& event)
{
    if (!dragged)
        return;

    if (!dragging && event.getDistanceFromDragStart() < dragDistance)
        return;

    dragging = true;
    dropPlace = dropPlaceAt(event.x);
    repaint();
}

void ProgressionStrip::mouseUp(const juce::MouseEvent&)
{
    if (dragging && dragged && dropPlace != *dragged && dropPlace != *dragged + 1)
    {
        song.move(*dragged, dropPlace);
        if (onMove)
            onMove();
    }

    dragging = false;
    dragged.reset();
    refresh();
}

void ProgressionStrip::mouseMove(const juce::MouseEvent& event)
{
    const int chord = chordAt(event.getPosition());
    if (chord == hovered)
        return;
    hovered = chord;
    repaint();
}

void ProgressionStrip::mouseExit(const juce::MouseEvent&)
{
    hovered = -1;
    repaint();
}
