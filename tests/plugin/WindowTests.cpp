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
    for (size_t i = 0; i < song.chords.size(); ++i)
    {
        if (!text.empty())
            text += " ";
        text += harmo::describeChord(song.keyAt(i).tonic, song.chords[i].read(), harmo::Accidentals::sharps).name;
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

TEST_CASE("The key changes in the middle: A minor, then A major")
{
    juce::ScopedJuceInitialiser_GUI juce;
    HarmoProcessor processor;
    auto& song = processor.getSong();
    song.tonic = 9;
    song.mode = harmo::Mode::minor;
    {
        HarmoEditor editor(processor);
        auto& window = static_cast<juce::Component&>(editor);

        // In A minor, Shift+2 is the half-diminished chord (written with its UTF-8 bytes: this file isn't compiled as
        // UTF-8).
        press(window, '1', true);
        press(window, '4', true);
        press(window, '2', true);
        press(window, '5', true);
        CHECK(names(song) == "Am7 Dm7 B\xC3\xB8" "7 Em7");

        // A chord, then A major from it on: the chords after it follow A major.
        press(window, '1', true);
        song.setKey({9, harmo::Mode::major});
        press(window, '6', true);
        press(window, '3', true);
        press(window, '2', true);
        CHECK(names(song) == "Am7 Dm7 B\xC3\xB8" "7 Em7 Am7 F#m7 C#m7 Bm7");
        CHECK(song.keyAt(3) == harmo::Key{9, harmo::Mode::minor});
        CHECK(song.keyAt(7) == harmo::Key{9, harmo::Mode::major});

        // The Am7 that started A major goes away; F#m7 starts it now.
        song.selected = 4;
        press(window, juce::KeyPress::deleteKey);
        CHECK(names(song) == "Am7 Dm7 B\xC3\xB8" "7 Em7 F#m7 C#m7 Bm7");
        CHECK(song.chords[4].keyChange.has_value());

        // What could come next follows the selected chord's key: after Bm7 in A major, E7 comes first.
        press(window, juce::KeyPress::rightKey);
        press(window, juce::KeyPress::rightKey);
        CHECK(song.selected == 6);
        auto* panel = suggestionsOf(window);
        REQUIRE(panel != nullptr);
        REQUIRE_FALSE(panel->current().empty());
        CHECK(panel->current().front().root == 7);

        const auto folder = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                                .getParentDirectory()
                                .getParentDirectory()
                                .getChildFile("test-output");
        folder.createDirectory();
        const auto picture = editor.createComponentSnapshot(editor.getLocalBounds());
        juce::FileOutputStream stream(folder.getChildFile("window-keys.png"));
        stream.setPosition(0);
        stream.truncate();
        juce::PNGImageFormat().writeImageToStream(picture, stream);
    }
}
