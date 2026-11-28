// See PluginEditor.h.

#include "plugin/PluginEditor.h"

#include "plugin/Colours.h"

HarmoEditor::HarmoEditor(HarmoProcessor& processor)
    : AudioProcessorEditor(&processor), harmoProcessor(processor), circle(processor.getCircleState())
{
    tonicLabel.setText("Tonic", juce::dontSendNotification);
    tonicLabel.setColour(juce::Label::textColourId, colours::quiet);
    addAndMakeVisible(tonicLabel);

    // The selector's ids start at 1, because JUCE keeps 0 for "nothing chosen".
    for (size_t i = 0; i < tonicNames().size(); ++i)
        tonicSelector.addItem(tonicNames()[i], static_cast<int>(i) + 1);
    tonicSelector.setSelectedId(harmoProcessor.getCircleState().tonic + 1, juce::dontSendNotification);
    tonicSelector.onChange = [this] {
        harmoProcessor.getCircleState().tonic = tonicSelector.getSelectedId() - 1;
        circle.refresh();
    };
    addAndMakeVisible(tonicSelector);

    addAndMakeVisible(circle);

    setResizable(true, true);
    setResizeLimits(480, 520, 2400, 2400);
    setSize(760, 680);
}

void HarmoEditor::paint(juce::Graphics& g)
{
    // The window is opaque, so the whole background must be painted.
    g.fillAll(colours::background);

    // The key to the colours: what each colour means in a chord.
    auto area = legendArea;
    g.setFont(juce::FontOptions(13.0f));
    for (const auto role : {harmo::Role::root, harmo::Role::third, harmo::Role::fifth, harmo::Role::seventh,
                            harmo::Role::other})
    {
        const auto item = area.removeFromLeft(96);
        g.setColour(colours::forRole(role));
        g.fillEllipse(item.withWidth(10).withSizeKeepingCentre(10, 10).toFloat());
        g.setColour(colours::quiet);
        g.drawText(colours::roleName(role), item.withTrimmedLeft(16), juce::Justification::centredLeft);
    }
}

void HarmoEditor::resized()
{
    auto area = getLocalBounds().reduced(16);

    auto top = area.removeFromTop(28);
    tonicLabel.setBounds(top.removeFromLeft(52));
    tonicSelector.setBounds(top.removeFromLeft(80));

    legendArea = area.removeFromBottom(24);
    circle.setBounds(area);
}
