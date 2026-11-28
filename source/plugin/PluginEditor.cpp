// See PluginEditor.h.

#include "plugin/PluginEditor.h"

#include "plugin/Colours.h"
#include "theory/Voicing.h"

namespace
{
// The music signs, from the font. Written by their code, so the source file stays plain text.
const juce::String sharpSign = juce::String::charToString(static_cast<juce::juce_wchar>(0x266F));
const juce::String flatSign = juce::String::charToString(static_cast<juce::juce_wchar>(0x266D));
const juce::String playText = juce::String::charToString(static_cast<juce::juce_wchar>(0x25B6)) + " Play";
const juce::String stopText = juce::String::charToString(static_cast<juce::juce_wchar>(0x25A0)) + " Stop";

// How often the window looks at which chord is sounding.
constexpr int timerHz = 30;
} // namespace

HarmoEditor::HarmoEditor(HarmoProcessor& processor)
    : AudioProcessorEditor(&processor), harmoProcessor(processor), song(processor.getSong()),
      progression(song, *preferences), circle(song, *preferences)
{
    // The window takes the keys, so its buttons don't: a button that kept the focus would be pressed again by the
    // space bar.
    setWantsKeyboardFocus(true);

    tonicLabel.setText("Tonic", juce::dontSendNotification);
    tonicLabel.setColour(juce::Label::textColourId, colours::quiet);
    addAndMakeVisible(tonicLabel);

    // A new tonic moves the whole progression (decision 18).
    tonicSelector.onChange = [this] {
        song.tonic = tonicSelector.getSelectedId() - 1;
        showSong();
        playSelected();
    };
    tonicSelector.setWantsKeyboardFocus(false);
    addAndMakeVisible(tonicSelector);

    scaleLabel.setText("Scale", juce::dontSendNotification);
    scaleLabel.setColour(juce::Label::textColourId, colours::quiet);
    addAndMakeVisible(scaleLabel);

    // The scale lights its notes on the circle and decides the chords of the keys 1 to 7; the progression stays.
    for (size_t i = 0; i < harmo::modes().size(); ++i)
        scaleSelector.addItem(juce::String(std::string(harmo::modes()[i].name)), static_cast<int>(i) + 1);
    scaleSelector.setSelectedId(static_cast<int>(song.mode) + 1, juce::dontSendNotification);
    scaleSelector.onChange = [this] {
        song.mode = harmo::modes()[static_cast<size_t>(scaleSelector.getSelectedId() - 1)].mode;
        showSong();
    };
    scaleSelector.setWantsKeyboardFocus(false);
    addAndMakeVisible(scaleSelector);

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

    playButton.setButtonText(playText);
    playButton.setTooltip("Play the progression, or stop it (space bar)");
    playButton.setWantsKeyboardFocus(false);
    playButton.onClick = [this] { playOrStop(); };
    addAndMakeVisible(playButton);

    // A chord clicked in the progression is selected and played; + adds a copy of it.
    progression.onSelect = [this] {
        showSong();
        playSelected();
    };
    progression.onAdd = [this] {
        song.addCopy();
        showSong();
        playSelected();
    };
    progression.onMove = [this] { showSong(); };
    addAndMakeVisible(progression);

    // Every change of the chord on the circle plays it (decision 17).
    circle.onChange = [this] {
        showSong();
        playSelected();
    };
    addAndMakeVisible(circle);

    // A ready shape goes on the chord's root, or on the tonic when the circle is empty (decision 16).
    shapes.onShapeChosen = [this](size_t shape) {
        auto* chord = song.selectedChord();
        if (chord == nullptr)
            return;
        chord->placeShape(shape, chord->root.point.value_or(0));
        showSong();
        playSelected();
    };
    addAndMakeVisible(shapes);

    preferences->addChangeListener(this);
    showAccidentals();
    showSong();

    setResizable(true, true);
    setResizeLimits(720, 640, 2400, 2400);
    setSize(980, 760);

    startTimerHz(timerHz);
}

HarmoEditor::~HarmoEditor()
{
    stopTimer();
    preferences->removeChangeListener(this);

    // JUCE requires a look to be taken off a component before the look is destroyed.
    sharpsButton.setLookAndFeel(nullptr);
    flatsButton.setLookAndFeel(nullptr);
}

void HarmoEditor::changeListenerCallback(juce::ChangeBroadcaster*)
{
    showAccidentals();
}

void HarmoEditor::timerCallback()
{
    const int playing = harmoProcessor.playingChord();
    progression.setPlaying(playing);

    const bool stop = playing >= 0;
    if (stop != showingStop)
    {
        showingStop = stop;
        playButton.setButtonText(stop ? stopText : playText);
    }
}

void HarmoEditor::showSong()
{
    circle.refresh();
    progression.refresh();
    const auto* chord = song.selectedChord();
    shapes.showShape(chord != nullptr ? chord->shape : std::nullopt);
}

void HarmoEditor::playSelected()
{
    auto* chord = song.selectedChord();
    if (chord != nullptr)
        harmoProcessor.playChord(harmo::voiceChord(song.tonic, chord->read()));
}

void HarmoEditor::playOrStop()
{
    if (harmoProcessor.playingChord() >= 0)
    {
        harmoProcessor.playChord({});
        return;
    }

    std::vector<std::vector<int>> chords;
    for (auto& chord : song.chords)
        chords.push_back(harmo::voiceChord(song.tonic, chord.read()));
    if (!chords.empty())
        harmoProcessor.playProgression(chords);
}

bool HarmoEditor::keyPressed(const juce::KeyPress& key)
{
    const int code = key.getKeyCode();

    // 1 to 7: the chord on that degree of the scale; with Shift, its seventh chord (decision 18).
    if (code >= '1' && code <= '7')
    {
        song.addDegree(code - '0', key.getModifiers().isShiftDown());
        showSong();
        playSelected();
        return true;
    }

    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        song.removeSelected();
        showSong();
        return true;
    }

    if (key == juce::KeyPress::leftKey || key == juce::KeyPress::rightKey)
    {
        if (key == juce::KeyPress::leftKey)
            song.selectPrevious();
        else
            song.selectNext();
        showSong();
        playSelected();
        return true;
    }

    if (key == juce::KeyPress::spaceKey)
    {
        playOrStop();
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
    tonicSelector.setSelectedId(song.tonic + 1, juce::dontSendNotification);

    sharpsButton.setToggleState(accidentals == harmo::Accidentals::sharps, juce::dontSendNotification);
    flatsButton.setToggleState(accidentals == harmo::Accidentals::flats, juce::dontSendNotification);

    circle.repaint();
    progression.repaint();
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
    top.removeFromLeft(16);
    scaleLabel.setBounds(top.removeFromLeft(48));
    scaleSelector.setBounds(top.removeFromLeft(130));
    top.removeFromLeft(16);
    sharpsButton.setBounds(top.removeFromLeft(32));
    flatsButton.setBounds(top.removeFromLeft(32));
    top.removeFromLeft(16);
    playButton.setBounds(top.removeFromLeft(88));

    area.removeFromTop(16);
    progression.setBounds(area.removeFromTop(60));
    area.removeFromTop(8);

    legendArea = area.removeFromBottom(24);

    // The ready shapes in a column on the right, the circle in what is left.
    auto shapesArea = area.removeFromRight(240);
    shapes.setBounds(shapesArea.withTrimmedTop(16));
    circle.setBounds(area.withTrimmedRight(16));
}
