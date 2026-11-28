// Harmo's window, the same in the app and inside a DAW, drawn with JUCE (decision 11). For now it holds the tonic
// selector, the circle of intervals (decision 14) and the key to the circle's colours.

#pragma once

#include "plugin/CircleComponent.h"
#include "plugin/PluginProcessor.h"

class HarmoEditor final : public juce::AudioProcessorEditor
{
public:
    explicit HarmoEditor(HarmoProcessor&);
    ~HarmoEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    HarmoProcessor& harmoProcessor;

    juce::Label tonicLabel;
    juce::ComboBox tonicSelector;
    CircleComponent circle;

    // Where the key to the colours is drawn, under the circle.
    juce::Rectangle<int> legendArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmoEditor)
};
