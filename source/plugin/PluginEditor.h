// Harmo's window, the same in the app and inside a DAW, drawn with JUCE (decision 11). At the top, the tonic, the
// scale, the choice of sharps or flats (decision 15) and ▶ Play. The progression is the center (decision 19): the row
// of chords (decision 18) and, under it, what could come next. On the side, the tools to change the selected chord:
// the circle of intervals (decision 14), the key to its colours and the ready shapes (decision 16).
//
// The keys: 1 to 7 add the chords of the scale (Shift for the seventh chord), Delete removes the selected chord, the
// arrows walk through the progression, and the space bar plays or stops it.

#pragma once

#include "plugin/CircleComponent.h"
#include "plugin/PluginProcessor.h"
#include "plugin/Preferences.h"
#include "plugin/ProgressionStrip.h"
#include "plugin/ShapesPanel.h"
#include "plugin/SuggestionsPanel.h"

class HarmoEditor final : public juce::AudioProcessorEditor, private juce::ChangeListener, private juce::Timer
{
public:
    explicit HarmoEditor(HarmoProcessor&);
    ~HarmoEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // Called when the preferences change, here or in another Harmo window.
    void changeListenerCallback(juce::ChangeBroadcaster*) override;

    // Many times a second: lights the chord sounding and turns ▶ Play into ■ Stop while the progression plays.
    void timerCallback() override;

    bool keyPressed(const juce::KeyPress& key) override;

    // After the song changed: the circle, the progression and the lit ready shape show it again.
    void showSong();

    // Plays the selected chord: the bass and the chord (decision 17).
    void playSelected();

    // Plays the progression from the start, or stops it if it is playing (decision 18).
    void playOrStop();

    // Writes the tonics in the selector with the sharps or flats preferred, and lights the button that was chosen.
    void showAccidentals();

    // Draws the ♯ and ♭ buttons' signs bigger than JUCE's buttons draw text, which made them hard to read.
    struct SignButtonLook final : juce::LookAndFeel_V4
    {
        juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override
        {
            return juce::FontOptions(static_cast<float>(buttonHeight) * 0.75f);
        }
    };

    HarmoProcessor& harmoProcessor;
    harmo::Song& song;

    // Shared by every Harmo window in the same program, so they all show the same choice.
    juce::SharedResourcePointer<Preferences> preferences;
    SignButtonLook signButtonLook;

    juce::Label tonicLabel;
    juce::ComboBox tonicSelector;
    juce::Label scaleLabel;
    juce::ComboBox scaleSelector;
    juce::TextButton sharpsButton;
    juce::TextButton flatsButton;
    juce::TextButton playButton;
    ProgressionStrip progression;
    SuggestionsPanel nextChords;
    CircleComponent circle;
    ShapesPanel shapes;

    // Shows the buttons' tooltips when the mouse rests on them.
    juce::TooltipWindow tooltips{this, 600};

    // Where the key to the colours is drawn, under the circle.
    juce::Rectangle<int> legendArea;

    // Whether ▶ Play shows ■ Stop, so it is only rewritten when that changes.
    bool showingStop = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmoEditor)
};
