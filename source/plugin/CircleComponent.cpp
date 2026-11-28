// See CircleComponent.h.

#include "plugin/CircleComponent.h"

#include "plugin/Colours.h"
#include "theory/Chord.h"
#include "theory/Describe.h"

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

CircleComponent::CircleComponent(harmo::Song& theSong, const Preferences& personalPreferences)
    : song(theSong), preferences(personalPreferences)
{
    refresh();
}

void CircleComponent::refresh()
{
    // Reading the chord also remembers the root Harmo found, so it stays in place on the next click (decision 14).
    auto* chord = song.selectedChord();
    reading = chord != nullptr ? chord->read() : harmo::CircleReading{};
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
    auto* chord = song.selectedChord();
    const int point = pointAt(event.position);
    if (chord == nullptr || point < 0)
        return;

    auto& marked = chord->marked[static_cast<size_t>(point)];

    if (event.mods.isPopupMenu() && chord->shape)
    {
        // A ready shape goes along with a right click: Dm7 becomes Fm7 (decision 16).
        chord->placeShape(*chord->shape, point);
    }
    else if (event.mods.isPopupMenu())
    {
        // Notes marked by hand keep their place, and the note becomes the root, marked if it wasn't (decision 14).
        marked = true;
        chord->root = {point, true};
    }
    else
    {
        // The notes are no longer the ready shape that was placed.
        marked = !marked;
        chord->shape.reset();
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
    const auto noteName = [&](int point) { return fromStd(harmo::plainNote(song.selectedKey().tonic + point, accidentals).name()); };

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

        // The notes of the scale are lit; the others are faint (decision 18).
        const bool inScale = harmo::inScale(song.selectedKey().mode, point);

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

            // Inside: the interval from the chord's root, by its kind (R, m3, P5, m7…).
            g.setColour(colours::text);
            g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
            g.drawText(fromStd(harmo::qualityName(note->fromRoot)), disc, juce::Justification::centred);
        }
        else
        {
            const auto dot = juce::Rectangle<float>(dotRadius * 2.0f, dotRadius * 2.0f).withCentre(place);
            g.setColour(inScale ? colours::text.withAlpha(0.8f) : colours::quiet.withAlpha(0.5f));
            if (inScale)
                g.fillEllipse(dot.expanded(1.0f));
            else
                g.drawEllipse(dot, 1.0f);
        }

        // Outside the ring: the interval from the tonic, and the note under it.
        const auto label = placeOf(point, radius + labelDistance);
        const auto labelColour =
            note != nullptr ? colours::text : (inScale ? colours::text.withAlpha(0.75f) : colours::quiet.withAlpha(0.6f));
        g.setColour(labelColour);
        g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
        g.drawText(fromStd(harmo::qualityName(harmo::defaultInterval(point))),
                   juce::Rectangle<float>(60.0f, 20.0f).withCentre(label.translated(0, -8)), juce::Justification::centred);
        g.setColour(inScale ? colours::quiet : colours::quiet.withAlpha(0.6f));
        g.setFont(juce::FontOptions(12.0f));
        g.drawText(noteName(point), juce::Rectangle<float>(60.0f, 16.0f).withCentre(label.translated(0, 10)),
                   juce::Justification::centred);
    }

    // In the middle: the chord's name and degree, or what to do.
    const auto nameArea = juce::Rectangle<float>(radius * 1.4f, 40.0f).withCentre(middle.translated(0, -10));
    const auto subtitleArea = juce::Rectangle<float>(radius * 1.6f, 20.0f).withCentre(middle.translated(0, 22));

    if (song.selectedChord() == nullptr)
    {
        g.setColour(colours::quiet);
        g.setFont(juce::FontOptions(14.0f));
        g.drawText("Press + or 1 to 7 to add a chord", nameArea, juce::Justification::centred);
        return;
    }

    if (reading.notes.empty())
    {
        g.setColour(colours::quiet);
        g.setFont(juce::FontOptions(14.0f));
        g.drawText("Click the notes of a chord", nameArea, juce::Justification::centred);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText("Right click a note to make it the root", subtitleArea, juce::Justification::centred);
        return;
    }

    const auto description = harmo::describeChord(song.selectedKey().tonic, reading, accidentals);
    const auto subtitle = description.degree.empty()
                              ? (reading.notes.size() > 1 ? juce::String("No name for these notes yet") : juce::String())
                              : fromStd(description.degree) + " in " + noteName(0);

    g.setColour(colours::text);
    g.setFont(juce::FontOptions(34.0f, juce::Font::bold));
    g.drawText(fromStd(description.name), nameArea, juce::Justification::centred);
    g.setColour(colours::quiet);
    g.setFont(juce::FontOptions(15.0f));
    g.drawText(subtitle, subtitleArea, juce::Justification::centred);
}
