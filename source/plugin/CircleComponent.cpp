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

CircleComponent::CircleComponent(CircleState& circleState, const Preferences& personalPreferences)
    : state(circleState), preferences(personalPreferences)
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

    if (event.mods.isPopupMenu() && state.shape)
    {
        // A ready shape goes along with a right click: Dm7 becomes Fm7 (decision 16).
        state.placeShape(*state.shape, point);
    }
    else if (event.mods.isPopupMenu())
    {
        // Notes marked by hand keep their place, and the note becomes the root, marked if it wasn't (decision 14).
        marked = true;
        state.root = {point, true};
    }
    else
    {
        // The notes are no longer the ready shape that was placed.
        marked = !marked;
        state.shape.reset();
    }

    refresh();
    if (onChange)
        onChange();
}

void CircleComponent::paint(juce::Graphics& g)
{
    const auto middle = centre();
    const float radius = ringRadius();
    const auto accidentals = preferences.accidentals();

    // A point's note, by its plain name with the sharps or flats the person prefers (decision 15).
    const auto noteName = [&](int point) { return fromStd(harmo::plainNote(state.tonic + point, accidentals).name()); };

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

    for (int point = 0; point < 12; ++point)
    {
        const auto* note = noteAt(reading, point);
        const auto place = placeOf(point, radius);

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
            // Inside: the interval from the chord's root, by its kind (R, m3, P5, m7…).
            g.drawText(fromStd(harmo::qualityName(note->fromRoot)), disc, juce::Justification::centred);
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
        g.drawText(fromStd(harmo::qualityName(harmo::defaultInterval(point))),
                   juce::Rectangle<float>(60.0f, 20.0f).withCentre(label.translated(0, -8)), juce::Justification::centred);
        g.setColour(colours::quiet);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText(noteName(point), juce::Rectangle<float>(60.0f, 16.0f).withCentre(label.translated(0, 10)),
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

    juce::String chordName = noteName(*reading.root.point);
    juce::String subtitle;

    if (reading.suffix)
    {
        chordName += fromStd(*reading.suffix);

        // The degree keeps its flats (bVII), as degrees are taught (decision 15).
        const auto degree = harmo::degreeName(harmo::defaultInterval(*reading.root.point), reading.intervals());
        subtitle = fromStd(degree) + " in " + noteName(0);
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
