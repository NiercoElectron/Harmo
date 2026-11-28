// See CircleComponent.h.

#include "plugin/CircleComponent.h"

#include "plugin/Colours.h"
#include "theory/Chord.h"
#include "theory/Note.h"

#include <cmath>

namespace
{
// The radius of a marked point, and of the small dot of an unmarked one.
constexpr float markedRadius = 16.0f;
constexpr float dotRadius = 4.0f;

// How far outside the ring the labels sit.
constexpr float labelDistance = 40.0f;

juce::String fromStd(const std::string& text)
{
    return juce::String::fromUTF8(text.c_str());
}

harmo::Note tonicOf(const CircleState& state)
{
    return *harmo::parseNote(tonicNames()[static_cast<size_t>(state.tonic)]);
}

const harmo::CircleNote* noteAt(const harmo::CircleReading& reading, int point)
{
    for (const auto& note : reading.notes)
    {
        if (note.point == point)
            return &note;
    }
    return nullptr;
}
} // namespace

CircleComponent::CircleComponent(CircleState& circleState) : state(circleState)
{
    refresh();
}

void CircleComponent::refresh()
{
    reading = harmo::readCircle(state.markedPoints(), state.root);

    // The root Harmo found is remembered, so it stays in place on the next click (decision 14).
    state.root = reading.root;
    repaint();
}

juce::Point<float> CircleComponent::centre() const
{
    return getLocalBounds().toFloat().getCentre();
}

float CircleComponent::ringRadius() const
{
    // Room is left outside the ring for the labels.
    const auto size = static_cast<float>(juce::jmin(getWidth(), getHeight()));
    return juce::jmax(40.0f, size * 0.5f - labelDistance - 30.0f);
}

juce::Point<float> CircleComponent::placeOf(int point, float distance) const
{
    // The tonic at the top, a semitone every 30 degrees, going clockwise.
    const float angle = static_cast<float>(point) * juce::MathConstants<float>::pi / 6.0f;
    return centre() + juce::Point<float>(std::sin(angle) * distance, -std::cos(angle) * distance);
}

int CircleComponent::pointAt(juce::Point<float> position) const
{
    const auto offset = position - centre();
    const float distance = offset.getDistanceFromOrigin();
    const float radius = ringRadius();

    if (distance < radius * 0.6f || distance > radius + labelDistance + 30.0f)
        return -1;

    float angle = std::atan2(offset.x, -offset.y);
    if (angle < 0.0f)
        angle += juce::MathConstants<float>::twoPi;

    return juce::roundToInt(angle / (juce::MathConstants<float>::pi / 6.0f)) % 12;
}

void CircleComponent::mouseDown(const juce::MouseEvent& event)
{
    const int point = pointAt(event.position);
    if (point < 0)
        return;

    auto& marked = state.marked[static_cast<size_t>(point)];

    if (event.mods.isPopupMenu())
    {
        // A right click makes the note the root, marking it if it wasn't.
        marked = true;
        state.root = {point, true};
    }
    else
    {
        marked = !marked;
    }

    refresh();
}

void CircleComponent::paint(juce::Graphics& g)
{
    const auto middle = centre();
    const float radius = ringRadius();
    const auto tonic = tonicOf(state);

    g.setColour(colours::ring);
    g.drawEllipse(juce::Rectangle<float>(radius * 2.0f, radius * 2.0f).withCentre(middle), 1.5f);

    // The chord's shape: the marked notes joined in their order around the circle.
    if (reading.notes.size() >= 2)
    {
        juce::Path shape;
        shape.startNewSubPath(placeOf(reading.notes.front().point, radius));
        for (size_t i = 1; i < reading.notes.size(); ++i)
            shape.lineTo(placeOf(reading.notes[i].point, radius));
        if (reading.notes.size() >= 3)
            shape.closeSubPath();

        const auto rootColour = colours::forRole(harmo::Role::root);
        g.setColour(rootColour.withAlpha(0.14f));
        g.fillPath(shape);
        g.setColour(rootColour.withAlpha(0.7f));
        g.strokePath(shape, juce::PathStrokeType(1.5f));
    }

    const auto rootNote =
        reading.root.point ? harmo::transpose(tonic, harmo::defaultInterval(*reading.root.point)) : tonic;

    for (int point = 0; point < 12; ++point)
    {
        const auto* note = noteAt(reading, point);
        const auto place = placeOf(point, radius);
        const auto fromTonic = harmo::defaultInterval(point);

        // The note's name: spelled by the chord when it is marked, by the circle when it isn't.
        auto name = harmo::transpose(tonic, fromTonic);
        if (note != nullptr)
            name = harmo::transpose(rootNote, note->fromRoot);
        name = harmo::simplified(name);

        if (note != nullptr)
        {
            const auto colour = colours::forRole(harmo::roleOf(note->fromRoot));
            const auto disc = juce::Rectangle<float>(markedRadius * 2.0f, markedRadius * 2.0f).withCentre(place);
            g.setColour(colours::background);
            g.fillEllipse(disc);
            g.setColour(colour.withAlpha(0.3f));
            g.fillEllipse(disc);
            g.setColour(colour);
            g.drawEllipse(disc, 2.0f);

            // A root chosen by hand gets a second ring, so it shows that Harmo won't move it.
            if (reading.root.byHand && reading.root.point == point)
                g.drawEllipse(disc.expanded(4.0f), 1.0f);

            g.setColour(colours::text);
            g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
            g.drawText(fromStd(note->fromRoot.text()), disc, juce::Justification::centred);
        }
        else
        {
            g.setColour(colours::quiet);
            g.fillEllipse(juce::Rectangle<float>(dotRadius * 2.0f, dotRadius * 2.0f).withCentre(place));
        }

        // Outside the ring: the interval from the tonic, and the note under it.
        const auto label = placeOf(point, radius + labelDistance);
        g.setColour(note != nullptr ? colours::text : colours::quiet);
        g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
        g.drawText(fromStd(fromTonic.text()), juce::Rectangle<float>(60.0f, 20.0f).withCentre(label.translated(0, -8)),
                   juce::Justification::centred);
        g.setColour(colours::quiet);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText(fromStd(name.name()), juce::Rectangle<float>(60.0f, 16.0f).withCentre(label.translated(0, 10)),
                   juce::Justification::centred);
    }

    // In the middle: the chord's name and degree, or what to do.
    const auto nameArea = juce::Rectangle<float>(radius * 1.4f, 40.0f).withCentre(middle.translated(0, -10));
    const auto subtitleArea = juce::Rectangle<float>(radius * 1.6f, 20.0f).withCentre(middle.translated(0, 22));

    if (reading.notes.empty())
    {
        g.setColour(colours::quiet);
        g.setFont(juce::FontOptions(14.0f));
        g.drawText("Click the notes of a chord", nameArea, juce::Justification::centred);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText("Right click a note to make it the root", subtitleArea, juce::Justification::centred);
        return;
    }

    const auto rootName = fromStd(harmo::simplified(rootNote).name());
    juce::String chordName = rootName;
    juce::String subtitle;

    if (reading.suffix)
    {
        chordName += fromStd(*reading.suffix);
        const auto degree = harmo::degreeName(harmo::defaultInterval(*reading.root.point), reading.intervals());
        subtitle = fromStd(degree) + " in " + tonicNames()[static_cast<size_t>(state.tonic)];
    }
    else if (reading.notes.size() > 1)
    {
        chordName = "?";
        subtitle = "No name for these notes yet";
    }

    g.setColour(colours::text);
    g.setFont(juce::FontOptions(34.0f, juce::Font::bold));
    g.drawText(chordName, nameArea, juce::Justification::centred);
    g.setColour(colours::quiet);
    g.setFont(juce::FontOptions(15.0f));
    g.drawText(subtitle, subtitleArea, juce::Justification::centred);
}
