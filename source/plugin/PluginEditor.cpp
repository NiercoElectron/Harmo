// See PluginEditor.h.

#include "plugin/PluginEditor.h"

#include "theory/Chord.h"

namespace
{
// The ii chord of C major, as the circle would build it: root "2", notes 1, b3, 5, b7.
juce::String describeExampleChord()
{
    const auto tonic = *harmo::parseNote("C");
    const auto root = *harmo::parseInterval("2");
    std::vector<harmo::Interval> notes;
    for (const auto* text : {"1", "b3", "5", "b7"})
        notes.push_back(*harmo::parseInterval(text));

    const auto name = harmo::chordName(tonic, root, notes).value_or("?");
    const auto degree = harmo::degreeName(root, notes);
    return juce::String::fromUTF8((name + " is the " + degree + " of C major").c_str());
}
} // namespace

HarmoEditor::HarmoEditor(HarmoProcessor& processor)
    : AudioProcessorEditor(&processor), exampleChord(describeExampleChord())
{
    setResizable(true, true);
    setSize(800, 500);
}

void HarmoEditor::paint(juce::Graphics& g)
{
    // The window is opaque, so the whole background must be painted.
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));

    auto area = getLocalBounds().reduced(24);
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(32.0f, juce::Font::bold));
    g.drawText("Harmo", area.removeFromTop(48), juce::Justification::centredLeft);

    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::FontOptions(16.0f));
    g.drawText(exampleChord, area.removeFromTop(32), juce::Justification::centredLeft);
}

void HarmoEditor::resized()
{
    // Nothing to lay out yet: everything is drawn in paint.
}
