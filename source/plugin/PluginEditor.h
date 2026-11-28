// Harmo's window, the same in the app and inside a DAW, drawn with JUCE (decision 11). For now it holds the tonic
// selector, the choice of sharps or flats for note names (decision 15), the circle of intervals (decision 14) with the
// ready shapes next to it (decision 16), and the key to the circle's colours.

#pragma once

#include "plugin/CircleComponent.h"
#include "plugin/PluginProcessor.h"
#include "plugin/Preferences.h"
#include "plugin/ShapesPanel.h"

class HarmoEditor final : public juce::AudioProcessorEditor, private juce::ChangeListener
{
public:
    explicit HarmoEditor(HarmoProcessor&);
    ~HarmoEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // Called when the preferences change, here or in another Harmo window.
    void changeListenerCallback(juce::ChangeBroadcaster*) override;

    // Plays what is on the circle: the bass and the chord (decision 17). An empty circle stops the sound.
    void playChord();

    // The space bar plays the chord again.
    bool keyPressed(const juce::KeyPress& key) override;

    // Writes the tonics in the selector with the sharps or flats preferred, and lights the button that was chosen.
    void showAccidentals();

    HarmoProcessor& harmoProcessor;

    // Draws the ♯ and ♭ buttons' signs bigger than JUCE's buttons draw text, which made them hard to read.
    struct SignButtonLook final : juce::LookAndFeel_V4
    {
        juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override
        {
            return juce::FontOptions(static_cast<float>(buttonHeight) * 0.75f);
        }
    };

    // Shared by every Harmo window in the same program, so they all show the same choice.
    juce::SharedResourcePointer<Preferences> preferences;
    SignButtonLook signButtonLook;

    juce::Label tonicLabel;
    juce::ComboBox tonicSelector;
    juce::TextButton sharpsButton;
    juce::TextButton flatsButton;
    juce::TextButton playButton;
    CircleComponent circle;

    // Shows the buttons' tooltips when the mouse rests on them.
    juce::TooltipWindow tooltips{this, 600};
    ShapesPanel shapes;

    // Where the key to the colours is drawn, under the circle.
    juce::Rectangle<int> legendArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmoEditor)
};
