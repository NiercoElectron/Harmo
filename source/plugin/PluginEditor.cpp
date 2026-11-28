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

// The progression never takes more than this part of the middle's height, so what could come next stays in sight.
constexpr float mostOfCenter = 0.55f;

// A button that stays lit while it is on, like ♯ and ♭.
void makeToggle(juce::TextButton& button, const juce::String& text, const juce::String& tooltip, bool on)
{
    button.setButtonText(text);
    button.setTooltip(tooltip);
    button.setClickingTogglesState(true);
    button.setToggleState(on, juce::dontSendNotification);
    button.setColour(juce::TextButton::buttonOnColourId, colours::forRole(harmo::Role::root).withAlpha(0.6f));
    button.setWantsKeyboardFocus(false);
}

void makeLabel(juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setColour(juce::Label::textColourId, colours::quiet);
}

// Places controls in a row, left to right, starting a new row when one doesn't fit. Gives the height they took.
int flow(juce::Rectangle<int> area, const std::vector<std::pair<juce::Component*, int>>& items, int rowHeight)
{
    constexpr int gap = 6;
    int x = area.getX();
    int y = area.getY();
    for (const auto& [component, width] : items)
    {
        if (x > area.getX() && x + width > area.getRight())
        {
            x = area.getX();
            y += rowHeight + gap;
        }
        component->setBounds(x, y, width, rowHeight);
        x += width + gap;
    }
    return y + rowHeight - area.getY();
}
} // namespace

HarmoEditor::HarmoEditor(HarmoProcessor& processor)
    : AudioProcessorEditor(&processor), harmoProcessor(processor), song(processor.getSong()),
      progression(song, *preferences), nextChords(song, *preferences), circle(song, *preferences)
{
    // The window takes the keys, so its buttons don't: a button that kept the focus would be pressed again by the
    // space bar.
    setWantsKeyboardFocus(true);

    makeLabel(tonicLabel, "Tonic");
    addAndMakeVisible(tonicLabel);

    // The tonic and the scale are the selected chord's key: changing them starts a new key at that chord, or changes
    // the song's key on the first chord, which moves the whole progression (decisions 18 and 21).
    tonicSelector.onChange = [this] {
        song.setKey({tonicSelector.getSelectedId() - 1, song.selectedKey().mode});
        showSong();
        playSelected();
    };
    tonicSelector.setWantsKeyboardFocus(false);
    addAndMakeVisible(tonicSelector);

    makeLabel(scaleLabel, "Scale");
    addAndMakeVisible(scaleLabel);

    // The scale lights its notes on the circle and decides the chords of the keys 1 to 7; the chords already there
    // stay.
    for (size_t i = 0; i < harmo::modes().size(); ++i)
        scaleSelector.addItem(juce::String(std::string(harmo::modes()[i].name)), static_cast<int>(i) + 1);
    scaleSelector.onChange = [this] {
        const auto mode = harmo::modes()[static_cast<size_t>(scaleSelector.getSelectedId() - 1)].mode;
        song.setKey({song.selectedKey().tonic, mode});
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

    // How the progression plays (decision 20).
    playButton.setButtonText(playText);
    playButton.setTooltip("Play the progression, or stop it (space bar)");
    playButton.setWantsKeyboardFocus(false);
    playButton.onClick = [this] { playOrStop(); };
    addAndMakeVisible(playButton);

    makeToggle(loopButton, "Loop", "Play the progression again and again until it is stopped", song.loop);
    loopButton.onClick = [this] {
        song.loop = loopButton.getToggleState();
        sendTiming();
    };
    addAndMakeVisible(loopButton);

    makeToggle(metronomeButton, "Metronome", "A click on each beat, louder on the first beat of the bar",
               song.metronome);
    metronomeButton.onClick = [this] {
        song.metronome = metronomeButton.getToggleState();
        sendTiming();
    };
    addAndMakeVisible(metronomeButton);

    makeToggle(countInButton, "Count-in", "A bar of clicks before the progression starts", song.countIn);
    countInButton.onClick = [this] { song.countIn = countInButton.getToggleState(); };
    addAndMakeVisible(countInButton);

    makeLabel(timeLabel, "Time");
    addAndMakeVisible(timeLabel);

    // A new time signature changes the bars; each chord keeps its beats. New chords last a bar of it.
    for (size_t i = 0; i < harmo::timeSignatures().size(); ++i)
        timeSelector.addItem(harmo::timeSignatures()[i].text(), static_cast<int>(i) + 1);
    for (size_t i = 0; i < harmo::timeSignatures().size(); ++i)
    {
        if (harmo::timeSignatures()[i] == song.time)
            timeSelector.setSelectedId(static_cast<int>(i) + 1, juce::dontSendNotification);
    }
    timeSelector.setTooltip("The time signature. In 6/8 the beat is the dotted quarter: two beats to a bar");
    timeSelector.onChange = [this] {
        song.time = harmo::timeSignatures()[static_cast<size_t>(timeSelector.getSelectedId() - 1)];
        sendTiming();
        showSong();
    };
    timeSelector.setWantsKeyboardFocus(false);
    addAndMakeVisible(timeSelector);

    makeLabel(bpmLabel, "BPM");
    addAndMakeVisible(bpmLabel);

    // Typed, or changed with its arrows or by dragging them up and down. A new tempo is heard from the next beat.
    bpmSlider.setRange(harmo::Song::slowestBpm, harmo::Song::fastestBpm, 1.0);
    bpmSlider.setValue(song.bpm, juce::dontSendNotification);
    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 44, 28);
    bpmSlider.setIncDecButtonsMode(juce::Slider::incDecButtonsDraggable_Vertical);
    bpmSlider.onValueChange = [this] {
        song.bpm = static_cast<int>(bpmSlider.getValue());
        sendTiming();
    };
    bpmSlider.setWantsKeyboardFocus(false);
    addAndMakeVisible(bpmSlider);

    tapButton.setButtonText("Tap");
    tapButton.setTooltip("Click in time, a few times, to set the BPM");
    tapButton.setWantsKeyboardFocus(false);
    tapButton.onClick = [this] {
        const auto tempo = tapTempo.tap(juce::Time::getMillisecondCounterHiRes(), harmo::Song::slowestBpm,
                                        harmo::Song::fastestBpm);
        if (tempo)
            bpmSlider.setValue(*tempo, juce::sendNotificationSync);
    };
    addAndMakeVisible(tapButton);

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
    progression.onChange = [this] { showSong(); };
    progressionView.setViewedComponent(&progression, false);
    progressionView.setScrollBarsShown(true, false);
    progressionView.setScrollBarThickness(8);
    addAndMakeVisible(progressionView);

    // What could come next (decision 19): a click on a card adds it after the selected chord and plays it; a right
    // click only plays it.
    nextChords.onHear = [this](const harmo::Suggestion& suggestion) {
        harmoProcessor.playChord(harmo::voiceChord(song.selectedKey().tonic, SuggestionsPanel::read(suggestion)));
    };
    nextChords.onChoose = [this](const harmo::Suggestion& suggestion) {
        song.addChord(suggestion.root, suggestion.points);
        showSong();
        playSelected();
    };
    addAndMakeVisible(nextChords);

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
    sendTiming();
    showAccidentals();

    setResizable(true, true);
    setResizeLimits(900, 700, 2400, 2400);
    setSize(1100, 800);
    showSong();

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
    progression.setPlaying(harmoProcessor.playingChord());

    // Stop shows during the count-in too, when no chord sounds yet.
    const bool stop = harmoProcessor.progressionRunning();
    if (stop != showingStop)
    {
        showingStop = stop;
        playButton.setButtonText(stop ? stopText : playText);
    }
}

void HarmoEditor::showSong()
{
    // The selectors show the selected chord's key.
    const auto key = song.selectedKey();
    tonicSelector.setSelectedId(key.tonic + 1, juce::dontSendNotification);
    scaleSelector.setSelectedId(static_cast<int>(key.mode) + 1, juce::dontSendNotification);

    circle.refresh();
    progression.refresh();
    layOutCenter();
    nextChords.refresh();
    const auto* chord = song.selectedChord();
    shapes.showShape(chord != nullptr ? chord->shape : std::nullopt);

    // Keeps the selected chord in sight when the progression scrolls.
    const auto selected = progression.selectedBounds();
    if (!selected.isEmpty())
    {
        const auto view = progressionView.getViewArea();
        if (selected.getY() < view.getY() || selected.getBottom() > view.getBottom())
            progressionView.setViewPosition(0, juce::jmax(0, selected.getY() - 16));
    }

    // While the progression plays, it goes on with the change from where it is (decision 20).
    if (harmoProcessor.progressionRunning())
    {
        std::vector<std::vector<int>> chords;
        std::vector<int> beats;
        progressionNotes(chords, beats);
        harmoProcessor.updateProgression(chords, beats);
    }
}

void HarmoEditor::playSelected()
{
    if (harmoProcessor.progressionRunning())
        return;

    auto* chord = song.selectedChord();
    if (chord != nullptr)
        harmoProcessor.playChord(harmo::voiceChord(song.selectedKey().tonic, chord->read()));
}

void HarmoEditor::progressionNotes(std::vector<std::vector<int>>& chords, std::vector<int>& beats)
{
    for (size_t i = 0; i < song.chords.size(); ++i)
    {
        chords.push_back(harmo::voiceChord(song.keyAt(i).tonic, song.chords[i].read()));
        beats.push_back(song.chords[i].beats);
    }
}

void HarmoEditor::playOrStop()
{
    if (harmoProcessor.progressionRunning())
    {
        harmoProcessor.playChord({});
        return;
    }

    std::vector<std::vector<int>> chords;
    std::vector<int> beats;
    progressionNotes(chords, beats);
    if (chords.empty())
        return;

    sendTiming();
    harmoProcessor.playProgression(chords, beats, song.countIn);
}

void HarmoEditor::sendTiming()
{
    harmoProcessor.setTiming(song.bpm, song.time.beatsPerBar(), song.loop, song.metronome);
}

bool HarmoEditor::keyPressed(const juce::KeyPress& key)
{
    const int code = key.getKeyCode();
    const auto character = key.getTextCharacter();

    // 1 to 7: the chord on that degree of the scale; with Shift, its seventh chord (decision 18).
    if (code >= '1' && code <= '7')
    {
        song.addDegree(code - '0', key.getModifiers().isShiftDown());
        showSong();
        playSelected();
        return true;
    }

    // [ and ]: the selected chord a beat shorter or longer (decision 20).
    if (character == '[' || character == ']' || code == '[' || code == ']')
    {
        song.changeSelectedLength(character == '[' || code == '[' ? -1 : 1);
        showSong();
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
    tonicSelector.setSelectedId(song.selectedKey().tonic + 1, juce::dontSendNotification);

    sharpsButton.setToggleState(accidentals == harmo::Accidentals::sharps, juce::dontSendNotification);
    flatsButton.setToggleState(accidentals == harmo::Accidentals::flats, juce::dontSendNotification);

    circle.repaint();
    progression.repaint();
    nextChords.repaint();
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
        const auto item = area.removeFromLeft(legendArea.getWidth() / 5);
        g.setColour(colours::forRole(role));
        g.fillEllipse(item.withWidth(10).withSizeKeepingCentre(10, 10).toFloat());
        g.setColour(colours::quiet);
        g.drawText(colours::roleName(role), item.withTrimmedLeft(16), juce::Justification::centredLeft);
    }
}

void HarmoEditor::layOutCenter()
{
    if (centerArea.isEmpty())
        return;

    // The progression as tall as its rows, up to part of the middle; past that it scrolls.
    auto area = centerArea;
    const int width = area.getWidth() - progressionView.getScrollBarThickness();
    const int needed = progression.heightFor(width);
    const int shown = juce::jmin(needed, static_cast<int>(static_cast<float>(area.getHeight()) * mostOfCenter));
    progressionView.setBounds(area.removeFromTop(shown));
    progression.setSize(width, needed);

    area.removeFromTop(20);
    nextChords.setBounds(area);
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

    area.removeFromTop(16);

    // The tools on the right: the circle, the key to its colours under it, and the ready shapes at the bottom.
    auto side = area.removeFromRight(juce::jlimit(340, 440, area.getWidth() * 2 / 5));
    area.removeFromRight(24);
    shapes.setBounds(side.removeFromBottom(ShapesPanel::heightFor(side.getWidth())));
    side.removeFromBottom(12);
    legendArea = side.removeFromBottom(24);
    circle.setBounds(side);

    // Over the progression, how it plays, in one row or two when the window is narrow.
    const int controls = flow(area,
                              {{&playButton, 72},
                               {&loopButton, 50},
                               {&metronomeButton, 88},
                               {&countInButton, 76},
                               {&timeLabel, 36},
                               {&timeSelector, 64},
                               {&bpmLabel, 34},
                               {&bpmSlider, 96},
                               {&tapButton, 40}},
                              28);
    area.removeFromTop(controls + 12);

    centerArea = area;
    layOutCenter();
}
