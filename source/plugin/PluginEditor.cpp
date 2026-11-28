// See PluginEditor.h.

#include "plugin/PluginEditor.h"

#include "plugin/Colours.h"
#include "theory/Voicing.h"

namespace
{
// The music signs, from the font. Written by their code, so the source file stays plain text.
const juce::String sharpSign = juce::String::charToString(static_cast<juce::juce_wchar>(0x266F));
const juce::String flatSign = juce::String::charToString(static_cast<juce::juce_wchar>(0x266D));
const juce::String playSign = juce::String::charToString(static_cast<juce::juce_wchar>(0x25B6));
} // namespace

HarmoEditor::HarmoEditor(HarmoProcessor& processor)
    : AudioProcessorEditor(&processor), harmoProcessor(processor), circle(processor.getCircleState(), *preferences)
{
    // The window takes the keys (the space bar plays), so its buttons don't: a button that kept the focus would be
    // pressed again by the space bar.
    setWantsKeyboardFocus(true);

    tonicLabel.setText("Tonic", juce::dontSendNotification);
    tonicLabel.setColour(juce::Label::textColourId, colours::quiet);
    addAndMakeVisible(tonicLabel);

    tonicSelector.onChange = [this] {
        harmoProcessor.getCircleState().tonic = tonicSelector.getSelectedId() - 1;
        circle.refresh();
        playChord();
    };
    tonicSelector.setWantsKeyboardFocus(false);
    addAndMakeVisible(tonicSelector);

    playButton.setButtonText(playSign + " Play");
    playButton.setTooltip("Play the chord again (space bar)");
    playButton.setWantsKeyboardFocus(false);
    playButton.onClick = [this] { playChord(); };
    addAndMakeVisible(playButton);

    // Two buttons that work as one choice: sharps or flats in note names.
    sharpsButton.setButtonText(sharpSign);
    flatsButton.setButtonText(flatSign);
    sharpsButton.setTooltip("Write notes with sharps: C#, D#, F#");
    flatsButton.setTooltip("Write notes with flats: Db, Eb, Gb");
    for (auto* button : {&sharpsButton, &flatsButton})
    {
        button->setClickingTogglesState(true);
        button->setRadioGroupId(1);
        button->setLookAndFeel(&signButtonLook);

        // The chosen one is painted, so it shows which is on.
        button->setColour(juce::TextButton::buttonOnColourId, colours::forRole(harmo::Role::root).withAlpha(0.6f));
        button->setWantsKeyboardFocus(false);
        addAndMakeVisible(button);
    }
    sharpsButton.onClick = [this] { preferences->setAccidentals(harmo::Accidentals::sharps); };
    flatsButton.onClick = [this] { preferences->setAccidentals(harmo::Accidentals::flats); };

    addAndMakeVisible(circle);

    // A ready shape goes on the chord's root, or on the tonic when the circle is empty (decision 16).
    shapes.onShapeChosen = [this](size_t shape) {
        auto& state = harmoProcessor.getCircleState();
        state.placeShape(shape, state.root.point.value_or(0));
        circle.refresh();
        shapes.showShape(state.shape);
        playChord();
    };

    // Every change of the chord plays it (decision 17).
    circle.onChange = [this] {
        shapes.showShape(harmoProcessor.getCircleState().shape);
        playChord();
    };
    shapes.showShape(harmoProcessor.getCircleState().shape);
    addAndMakeVisible(shapes);

    preferences->addChangeListener(this);
    showAccidentals();

    setResizable(true, true);
    setResizeLimits(720, 560, 2400, 2400);
    setSize(980, 680);
}

HarmoEditor::~HarmoEditor()
{
    preferences->removeChangeListener(this);

    // JUCE requires a look to be taken off a component before the look is destroyed.
    sharpsButton.setLookAndFeel(nullptr);
    flatsButton.setLookAndFeel(nullptr);
}

void HarmoEditor::changeListenerCallback(juce::ChangeBroadcaster*)
{
    showAccidentals();
}

void HarmoEditor::playChord()
{
    const auto& state = harmoProcessor.getCircleState();
    const auto reading = harmo::readCircle(state.markedPoints(), state.root);
    harmoProcessor.playChord(harmo::voiceChord(state.tonic, reading));
}

bool HarmoEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
    {
        playChord();
        return true;
    }
    return false;
}

void HarmoEditor::showAccidentals()
{
    const auto accidentals = preferences->accidentals();

    // The selector's ids start at 1, because JUCE keeps 0 for "nothing chosen". The id is the tonic plus one, so
    // rewriting the names keeps the same tonic chosen.
    tonicSelector.clear(juce::dontSendNotification);
    for (int key = 0; key < 12; ++key)
        tonicSelector.addItem(harmo::plainNote(key, accidentals).name(), key + 1);
    tonicSelector.setSelectedId(harmoProcessor.getCircleState().tonic + 1, juce::dontSendNotification);

    sharpsButton.setToggleState(accidentals == harmo::Accidentals::sharps, juce::dontSendNotification);
    flatsButton.setToggleState(accidentals == harmo::Accidentals::flats, juce::dontSendNotification);

    circle.repaint();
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
    top.removeFromLeft(12);
    sharpsButton.setBounds(top.removeFromLeft(32));
    flatsButton.setBounds(top.removeFromLeft(32));
    top.removeFromLeft(12);
    playButton.setBounds(top.removeFromLeft(80));

    legendArea = area.removeFromBottom(24);

    // The ready shapes in a column on the right, the circle in what is left.
    auto shapesArea = area.removeFromRight(240);
    shapes.setBounds(shapesArea.withTrimmedTop(16));
    circle.setBounds(area.withTrimmedRight(16));
}
