// Harmo's window, made without a screen or a sound card: keys pressed as a person would, and a picture of it saved in
// the build folder (build/harmo_sound_tests_artefacts/test-output/window.png) to look at.

#include "plugin/PluginEditor.h"
#include "plugin/PluginProcessor.h"
#include "plugin/SuggestionsPanel.h"
#include "theory/Describe.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>

namespace
{
std::string names(harmo::Song& song)
{
    std::string text;
    for (auto& chord : song.chords)
    {
        if (!text.empty())
            text += " ";
        text += harmo::describeChord(song.tonic, chord.read(), harmo::Accidentals::sharps).name;
    }
    return text;
}

// The panel of what could come next, found among the window's parts. Nothing if it isn't there.
SuggestionsPanel* suggestionsOf(juce::Component& window)
{
    for (auto* child : window.getChildren())
    {
        if (auto* panel = dynamic_cast<SuggestionsPanel*>(child))
            return panel;
    }
    return nullptr;
}

void press(juce::Component& window, int key, bool shift = false)
{
    window.keyPressed(juce::KeyPress(key, shift ? juce::ModifierKeys::shiftModifier : 0, 0));
}
} // namespace

TEST_CASE("The keys build a progression in the window")
{
    juce::ScopedJuceInitialiser_GUI juce;
    HarmoProcessor processor;
    {
        HarmoEditor editor(processor);
        auto& window = static_cast<juce::Component&>(editor);

        press(window, '1');
        press(window, '6');
        press(window, '2', true);
        press(window, '5', true);
        CHECK(names(processor.getSong()) == "C Am Dm7 G7");
        CHECK(processor.getSong().selected == 3);

        press(window, juce::KeyPress::leftKey);
        CHECK(processor.getSong().selected == 2);

        // After Dm7, V comes first; the tritone substitution going home is among the cards, and a click on it adds it
        // after Dm7 (decision 19).
        auto* panel = suggestionsOf(window);
        REQUIRE(panel != nullptr);
        auto& suggestions = *panel;
        REQUIRE_FALSE(suggestions.current().empty());
        // The arrow is written by its UTF-8 bytes: this file isn't compiled as UTF-8.
        CHECK(suggestions.current().front().label == "ii \xE2\x86\x92 V");
        const auto& cards = suggestions.current();
        const auto substitution = std::find_if(cards.begin(), cards.end(), [](const harmo::Suggestion& card) {
            return card.label == "subV7";
        });
        REQUIRE(substitution != cards.end());
        suggestions.onChoose(*substitution);
        CHECK(names(processor.getSong()) == "C Am Dm7 C#7 G7");
        CHECK(processor.getSong().selected == 3);

        // The new chord has its own suggestions: C#7 resolves a half step down.
        REQUIRE_FALSE(suggestions.current().empty());
        CHECK(suggestions.current().front().root == 0);

        // [ twice: C#7 lasts 2 beats; then Dm7 too, so they share a bar (decision 20).
        press(window, '[');
        press(window, '[');
        press(window, juce::KeyPress::leftKey);
        CHECK(processor.getSong().selected == 2);
        press(window, '[');
        press(window, '[');
        CHECK(processor.getSong().chords[2].beats == 2);
        CHECK(processor.getSong().chords[3].beats == 2);
        CHECK(processor.getSong().totalBeats() == 16);

        // ] makes it longer again, and [ never below a beat.
        press(window, ']');
        CHECK(processor.getSong().chords[2].beats == 3);
        press(window, '[');

        // Saved for a person to look at; the test doesn't judge the picture.
        const auto folder = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                                .getParentDirectory()
                                .getParentDirectory()
                                .getChildFile("test-output");
        folder.createDirectory();
        const auto picture = editor.createComponentSnapshot(editor.getLocalBounds());
        juce::FileOutputStream stream(folder.getChildFile("window.png"));
        stream.setPosition(0);
        stream.truncate();
        juce::PNGImageFormat().writeImageToStream(picture, stream);

        press(window, juce::KeyPress::deleteKey);
        CHECK(names(processor.getSong()) == "C Am C#7 G7");
    }
}

namespace
{
// A mouse click as JUCE would send it, at a point of a component, with the left or the right button.
juce::MouseEvent clickAt(juce::Component& component, juce::Point<int> where, bool rightButton)
{
    const auto position = where.toFloat();
    const auto now = juce::Time::getCurrentTime();
    const juce::ModifierKeys buttons(rightButton ? juce::ModifierKeys::rightButtonModifier
                                                 : juce::ModifierKeys::leftButtonModifier);
    return {juce::Desktop::getInstance().getMainMouseSource(),
            position,
            buttons,
            juce::MouseInputSource::defaultPressure,
            juce::MouseInputSource::defaultOrientation,
            juce::MouseInputSource::defaultRotation,
            juce::MouseInputSource::defaultTiltX,
            juce::MouseInputSource::defaultTiltY,
            &component,
            &component,
            now,
            position,
            now,
            1,
            false};
}
} // namespace

TEST_CASE("A right click on a suggestion plays it, and a click adds it")
{
    juce::ScopedJuceInitialiser_GUI juce;
    HarmoProcessor processor;
    {
        HarmoEditor editor(processor);
        auto& window = static_cast<juce::Component&>(editor);
        press(window, '2', true);
        CHECK(names(processor.getSong()) == "Dm7");

        auto* panel = suggestionsOf(window);
        REQUIRE(panel != nullptr);
        REQUIRE_FALSE(panel->current().empty());

        // Counts what the window is asked to play, and still lets it play.
        int heard = 0;
        const auto play = panel->onHear;
        panel->onHear = [&](const harmo::Suggestion& suggestion) {
            ++heard;
            play(suggestion);
        };

        // The first card sits under the "Next after" title, at the left.
        const juce::Point<int> firstCard{20, 50};

        panel->mouseDown(clickAt(*panel, firstCard, true));
        CHECK(heard == 1);
        CHECK(names(processor.getSong()) == "Dm7");

        panel->mouseDown(clickAt(*panel, firstCard, false));
        CHECK(heard == 1);
        CHECK(names(processor.getSong()) == "Dm7 G7");
    }
}
