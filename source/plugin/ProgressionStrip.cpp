// See ProgressionStrip.h.

#include "plugin/ProgressionStrip.h"

#include "plugin/Colours.h"
#include "theory/Describe.h"

#include <cmath>

namespace
{
// A row holds 4 bars, as most chord charts do.
constexpr int barsPerRow = 4;

// Each row: the bar numbers and the key changes, then the chords, then a gap before the next row.
constexpr int numberHeight = 20;
constexpr int rowHeight = 72;
constexpr int rowGap = 10;
constexpr int rowStep = numberHeight + rowHeight + rowGap;

// The space between two chords, half on each side.
constexpr float inset = 2.0f;

constexpr int addSize = 40;

// A drag starts after the mouse moved this far, so a plain click never moves a chord.
constexpr int dragDistance = 6;

// How close to a chord's right edge the mouse must be to drag its length.
constexpr float edgeGrab = 6.0f;

// The × in the corner of a chord: its size, and how far from the corner.
constexpr int removeSize = 18;
constexpr int removeInset = 6;

juce::String fromStd(const std::string& text)
{
    return juce::String::fromUTF8(text.c_str());
}

// A key as a musician says it: "A minor", "D major", "E Dorian".
juce::String keyName(const harmo::Key& key, harmo::Accidentals accidentals)
{
    auto scale = juce::String(std::string(harmo::modeInfo(key.mode).name));
    if (key.mode == harmo::Mode::major || key.mode == harmo::Mode::minor)
        scale = scale.toLowerCase();
    return fromStd(harmo::plainNote(key.tonic, accidentals).name()) + " " + scale;
}

const juce::FontOptions markFont{11.0f, juce::Font::bold};
constexpr float markHeight = 16.0f;
constexpr float crossWidth = 14.0f;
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

std::vector<ProgressionStrip::KeyMark> ProgressionStrip::keyMarks() const
{
    std::vector<KeyMark> marks;
    bool changes = false;
    for (const auto& chord : song.chords)
        changes = changes || chord.keyChange.has_value();
    if (!changes)
        return marks;

    const auto accidentals = preferences.accidentals();
    const int width = getWidth();
    for (size_t chord = 0; chord < song.chords.size(); ++chord)
    {
        if (chord > 0 && !song.chords[chord].keyChange)
            continue;

        KeyMark mark;
        mark.chord = chord;
        mark.text = keyName(song.keyAt(chord), accidentals);
        mark.removable = chord > 0;

        // In the band over the chord, after the bar's number when the chord starts the bar.
        const int beat = song.startBeat(chord);
        const auto place = placeOf(beat, width);
        const float x = place.x + inset + (beat % song.time.beatsPerBar() == 0 ? 16.0f : 0.0f);
        const float textWidth = juce::GlyphArrangement::getStringWidth(juce::Font(markFont), mark.text);
        mark.area = {x, place.y - markHeight - 2.0f, textWidth + 12.0f + (mark.removable ? crossWidth : 0.0f),
                     markHeight};
        marks.push_back(mark);
    }
    return marks;
}

juce::Rectangle<float> ProgressionStrip::crossOf(const KeyMark& mark)
{
    return mark.area.withLeft(mark.area.getRight() - crossWidth);
}

int ProgressionStrip::beatsPerRow() const
{
    return barsPerRow * song.time.beatsPerBar();
}

float ProgressionStrip::beatWidth(int width) const
{
    return static_cast<float>(width) / static_cast<float>(beatsPerRow());
}

juce::Point<float> ProgressionStrip::placeOf(int beat, int width) const
{
    const int row = beat / beatsPerRow();
    return {static_cast<float>(beat % beatsPerRow()) * beatWidth(width),
            static_cast<float>(row * rowStep + numberHeight)};
}

std::vector<ProgressionStrip::Piece> ProgressionStrip::pieces() const
{
    std::vector<Piece> all;
    const int width = getWidth();
    const float beat = beatWidth(width);

    for (size_t chord = 0; chord < song.chords.size(); ++chord)
    {
        const int start = song.startBeat(chord);
        const int end = start + song.chords[chord].beats;

        // One piece per row the chord is in.
        for (int from = start; from < end;)
        {
            const int rowEnd = (from / beatsPerRow() + 1) * beatsPerRow();
            const int to = std::min(end, rowEnd);
            const auto place = placeOf(from, width);
            const float length = static_cast<float>(to - from) * beat;

            Piece piece;
            piece.chord = chord;
            piece.area = {place.x + inset, place.y, length - 2.0f * inset, static_cast<float>(rowHeight)};
            piece.first = from == start;
            piece.last = to == end;
            all.push_back(piece);
            from = to;
        }
    }
    return all;
}

juce::Rectangle<int> ProgressionStrip::addBounds(int width) const
{
    auto place = placeOf(song.totalBeats(), width);
    if (place.x + inset + static_cast<float>(addSize) > static_cast<float>(width))
        place = {0.0f, place.y + static_cast<float>(rowStep)};
    return {static_cast<int>(place.x + inset), static_cast<int>(place.y), addSize, rowHeight};
}

int ProgressionStrip::heightFor(int width) const
{
    return addBounds(width).getBottom();
}

void ProgressionStrip::resized()
{
    addButton.setBounds(addBounds(getWidth()));
}

void ProgressionStrip::refresh()
{
    // The + follows the last chord, and the rows may have grown or shrunk.
    const int height = heightFor(getWidth());
    if (height != getHeight())
        setSize(getWidth(), height);
    resized();
    repaint();
}

juce::Rectangle<int> ProgressionStrip::selectedBounds() const
{
    for (const auto& piece : pieces())
    {
        if (song.selected == piece.chord && piece.first)
            return piece.area.toNearestInt();
    }
    return {};
}

int ProgressionStrip::chordAt(juce::Point<int> position) const
{
    for (const auto& piece : pieces())
    {
        if (piece.area.contains(position.toFloat()))
            return static_cast<int>(piece.chord);
    }
    return -1;
}

int ProgressionStrip::edgeAt(juce::Point<int> position) const
{
    const auto point = position.toFloat();
    for (const auto& piece : pieces())
    {
        if (piece.last && std::abs(point.x - piece.area.getRight()) <= edgeGrab && point.y >= piece.area.getY() &&
            point.y <= piece.area.getBottom())
            return static_cast<int>(piece.chord);
    }
    return -1;
}

juce::Rectangle<int> ProgressionStrip::removeBounds(size_t chord) const
{
    for (const auto& piece : pieces())
    {
        if (piece.chord == chord && piece.first)
        {
            const auto area = piece.area.toNearestInt();
            return {area.getRight() - removeInset - removeSize, area.getY() + removeInset, removeSize, removeSize};
        }
    }
    return {};
}

float ProgressionStrip::beatAt(juce::Point<int> position) const
{
    const int row = std::max(0, position.y / rowStep);
    const float inRow = juce::jlimit(0.0f, static_cast<float>(beatsPerRow()),
                                     static_cast<float>(position.x) / beatWidth(getWidth()));
    return static_cast<float>(row * beatsPerRow()) + inRow;
}

size_t ProgressionStrip::dropPlaceAt(juce::Point<int> position) const
{
    // Before the chord whose first half is past the mouse; after the last one otherwise.
    const float beat = beatAt(position);
    for (size_t chord = 0; chord < song.chords.size(); ++chord)
    {
        const float middle = static_cast<float>(song.startBeat(chord)) + static_cast<float>(song.chords[chord].beats) / 2.0f;
        if (beat < middle)
            return chord;
    }
    return song.chords.size();
}

void ProgressionStrip::paint(juce::Graphics& g)
{
    const auto accidentals = preferences.accidentals();
    const int width = getWidth();
    const float barWidth = beatWidth(width) * static_cast<float>(song.time.beatsPerBar());
    const int rows = addBounds(width).getY() / rowStep + 1;

    // The bars: a frame for each, its number above it, and a tick on each beat.
    for (int row = 0; row < rows; ++row)
    {
        const float top = static_cast<float>(row * rowStep + numberHeight);
        for (int bar = 0; bar < barsPerRow; ++bar)
        {
            const juce::Rectangle<float> cell{static_cast<float>(bar) * barWidth, top, barWidth,
                                              static_cast<float>(rowHeight)};
            g.setColour(colours::ring.withAlpha(0.06f));
            g.fillRect(cell);
            g.setColour(colours::ring.withAlpha(0.3f));
            g.drawVerticalLine(static_cast<int>(cell.getX()), cell.getY(), cell.getBottom());

            g.setColour(colours::quiet);
            g.setFont(juce::FontOptions(11.0f));
            g.drawText(juce::String(row * barsPerRow + bar + 1),
                       juce::Rectangle<float>(cell.getX() + 3.0f, top - static_cast<float>(numberHeight), 40.0f,
                                              static_cast<float>(numberHeight)),
                       juce::Justification::bottomLeft);

            g.setColour(colours::ring.withAlpha(0.35f));
            for (int beat = 1; beat < song.time.beatsPerBar(); ++beat)
            {
                const float x = cell.getX() + static_cast<float>(beat) * beatWidth(width);
                g.drawVerticalLine(static_cast<int>(x), cell.getBottom() - 8.0f, cell.getBottom());
            }
        }
    }

    for (const auto& piece : pieces())
    {
        auto area = piece.area.reduced(0.0f, 1.0f);
        const size_t i = piece.chord;
        const bool isSelected = song.selected == i;
        const bool isPlaying = playing == static_cast<int>(i);

        g.setColour(isSelected ? colours::forRole(harmo::Role::root).withAlpha(0.2f) : colours::background.brighter(0.08f));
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
        const auto description = harmo::describeChord(song.keyAt(i).tonic, chord.read(), accidentals);
        const auto name = description.name.empty() ? juce::String("-") : fromStd(description.name);

        // Short chords get a smaller name, so a chord of one beat still shows it.
        const float nameSize = juce::jlimit(12.0f, 22.0f, area.getWidth() / 3.0f);
        auto text = area.reduced(4.0f, 0.0f);
        if (piece.first)
        {
            g.setColour(colours::text);
            g.setFont(juce::FontOptions(nameSize, juce::Font::bold));
            g.drawFittedText(name, text.removeFromTop(text.getHeight() * 0.6f).toNearestInt(),
                             juce::Justification::centredBottom, 1, 0.7f);
            g.setColour(colours::quiet);
            g.setFont(juce::FontOptions(juce::jmin(14.0f, nameSize * 0.75f)));
            g.drawFittedText(fromStd(description.degree), text.toNearestInt(), juce::Justification::centredTop, 1,
                             0.7f);
        }
        else
        {
            // The rest of a chord that started on the row above.
            g.setColour(colours::quiet);
            g.setFont(juce::FontOptions(nameSize * 0.8f));
            g.drawFittedText(name, text.toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }

        const bool busy = dragging || stretching.has_value();
        if (hovered == static_cast<int>(i) && !busy)
        {
            // The × only on the chord under the mouse, so the row stays clean.
            if (piece.first)
            {
                const auto cross = removeBounds(i).toFloat();
                g.setColour(colours::ring.withAlpha(0.6f));
                g.fillEllipse(cross);
                g.setColour(colours::text);
                const auto inner = cross.reduced(5.5f);
                g.drawLine({inner.getTopLeft(), inner.getBottomRight()}, 1.6f);
                g.drawLine({inner.getBottomLeft(), inner.getTopRight()}, 1.6f);
            }

            // A grip on the right edge, where the length is dragged.
            if (piece.last)
            {
                g.setColour(colours::quiet);
                const float x = area.getRight() - 4.0f;
                const float middle = area.getCentreY();
                g.drawLine(x, middle - 8.0f, x, middle + 8.0f, 1.5f);
                g.drawLine(x - 3.0f, middle - 6.0f, x - 3.0f, middle + 6.0f, 1.5f);
            }
        }
    }

    // The key changes, over the chords they start on.
    for (const auto& mark : keyMarks())
    {
        g.setColour(colours::forRole(harmo::Role::root).withAlpha(0.3f));
        g.fillRoundedRectangle(mark.area, 4.0f);
        g.setColour(colours::text);
        g.setFont(markFont);
        auto text = mark.area.withTrimmedLeft(6.0f);
        if (mark.removable)
        {
            const auto cross = crossOf(mark).reduced(4.0f, 4.5f);
            text = text.withTrimmedRight(crossWidth);
            g.drawLine({cross.getTopLeft(), cross.getBottomRight()}, 1.3f);
            g.drawLine({cross.getBottomLeft(), cross.getTopRight()}, 1.3f);
        }
        g.drawText(mark.text, text, juce::Justification::centredLeft);
    }

    // Where a dragged chord would land.
    if (dragging)
    {
        const int beat = dropPlace < song.chords.size() ? song.startBeat(dropPlace) : song.totalBeats();
        auto place = placeOf(beat, width);

        // At the end of a full row, the line goes after its last chord rather than at the start of the next row.
        if (beat > 0 && beat % beatsPerRow() == 0)
            place = {static_cast<float>(width) - 2.0f, place.y - static_cast<float>(rowStep)};
        g.setColour(colours::forRole(harmo::Role::root));
        g.fillRect(juce::Rectangle<float>(place.x - 1.5f, place.y, 3.0f, static_cast<float>(rowHeight)));
    }
}

void ProgressionStrip::mouseDown(const juce::MouseEvent& event)
{
    dragging = false;
    dragged.reset();
    stretching.reset();

    // The × of a key change takes it away.
    for (const auto& mark : keyMarks())
    {
        if (mark.removable && crossOf(mark).contains(event.getPosition().toFloat()))
        {
            song.removeKeyChange(mark.chord);
            if (onChange)
                onChange();
            refresh();
            return;
        }
    }

    // The right edge of a chord: drag its length.
    const int edge = edgeAt(event.getPosition());
    if (edge >= 0)
    {
        stretching = static_cast<size_t>(edge);
        repaint();
        return;
    }

    const int chord = chordAt(event.getPosition());
    if (chord < 0)
        return;

    // The × removes its chord without selecting it or playing anything.
    if (removeBounds(static_cast<size_t>(chord)).contains(event.getPosition()))
    {
        song.remove(static_cast<size_t>(chord));
        hovered = -1;
        if (onChange)
            onChange();
        refresh();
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
    if (stretching)
    {
        // The new length is the beats from the chord's start to the mouse, rounded to the nearest beat.
        const auto chord = *stretching;
        const float beats = beatAt(event.getPosition()) - static_cast<float>(song.startBeat(chord));
        const int length = juce::jlimit(harmo::Song::shortestChord, harmo::Song::longestChord,
                                        static_cast<int>(std::lround(beats)));
        if (length != song.chords[chord].beats)
        {
            song.setLength(chord, length);
            if (onChange)
                onChange();
            refresh();
        }
        return;
    }

    if (!dragged)
        return;

    if (!dragging && event.getDistanceFromDragStart() < dragDistance)
        return;

    dragging = true;
    dropPlace = dropPlaceAt(event.getPosition());
    repaint();
}

void ProgressionStrip::mouseUp(const juce::MouseEvent&)
{
    if (dragging && dragged && dropPlace != *dragged && dropPlace != *dragged + 1)
    {
        song.move(*dragged, dropPlace);
        if (onChange)
            onChange();
    }

    dragging = false;
    dragged.reset();
    stretching.reset();
    refresh();
}

void ProgressionStrip::mouseMove(const juce::MouseEvent& event)
{
    const auto position = event.getPosition();
    setMouseCursor(edgeAt(position) >= 0 ? juce::MouseCursor::LeftRightResizeCursor
                                         : juce::MouseCursor::NormalCursor);

    const int chord = chordAt(position);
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
