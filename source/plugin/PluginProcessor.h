// The heart of Harmo as JUCE sees it: the part that makes the sound and handles MIDI, the same in the app and in the
// VST3 plugin (decision 12). JUCE calls processBlock many times a second from the audio thread, so nothing in it may
// wait: no memory allocation, no locks, no files (AGENTS.md).
//
// It plays the chord the window asks for, with Harmo's own sound, and sends the same notes out as MIDI, so a DAW can
// play them with another instrument too (decision 17). Notes coming in from a MIDI keyboard are played as well.

#pragma once

#include "audio/ChordScheduler.h"
#include "plugin/CircleState.h"

#include <juce_audio_processors/juce_audio_processors.h>

class HarmoProcessor final : public juce::AudioProcessor
{
public:
    HarmoProcessor();
    ~HarmoProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    // DAWs ask for "programs" (presets); Harmo has one, because some DAWs misbehave with none.
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    // What the DAW saves with its project. It will hold the same JSON as a .harmo file (docs/file-format.md).
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // What is on the circle. Kept here so it survives the window being closed and opened again.
    CircleState& getCircleState()
    {
        return circle;
    }

    // From the window: play these MIDI notes now, in place of the chord sounding. An empty list stops it.
    void playChord(const std::vector<int>& notes)
    {
        scheduler.request(notes);
    }

private:
    CircleState circle;
    harmo::ChordScheduler scheduler;
    juce::Synthesiser synth;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmoProcessor)
};
