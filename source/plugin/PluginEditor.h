// Harmo's window, the same in the app and inside a DAW. It is drawn with JUCE (decision 11). For now it only shows
// Harmo's name and one chord worked out by the music theory, to show that the two parts are connected.

#pragma once

#include "plugin/PluginProcessor.h"

class HarmoEditor final : public juce::AudioProcessorEditor
{
public:
    explicit HarmoEditor(HarmoProcessor&);
    ~HarmoEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // Worked out once, when the window opens, so drawing doesn't repeat it.
    juce::String exampleChord;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmoEditor)
};
