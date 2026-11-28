// Harmo's window, made without a screen or a sound card: keys pressed as a person would, and a picture of it saved in
// the build folder (build/harmo_sound_tests_artefacts/test-output/window.png) to look at.

#include "plugin/PluginEditor.h"
#include "plugin/PluginProcessor.h"
#include "theory/Describe.h"

#include <catch2/catch_test_macros.hpp>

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
        CHECK(names(processor.getSong()) == "C Am G7");
    }
}
