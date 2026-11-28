// The heart of Harmo as JUCE sees it: the part that makes the sound and handles MIDI, the same in the app and in the
// VST3 plugin (decision 12). JUCE calls processBlock many times a second from the audio thread, so nothing in it may
// wait: no memory allocation, no locks, no files (AGENTS.md).
//
// It plays the chord or the progression the window asks for, with Harmo's own sound, and sends the same notes out as
// MIDI, so a DAW can play them with another instrument too (decision 17). Notes coming in from a MIDI keyboard are
// played as well. The progression keeps Harmo's own tempo, even in a DAW (decision 20), with its metronome.

#pragma once

#include "audio/ChordScheduler.h"
#include "audio/Metronome.h"
#include "model/Song.h"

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

    // The song being built: tonic, scale and progression. Kept here so it survives the window being closed and opened
    // again. Only the window touches it, on the message thread.
    harmo::Song& getSong()
    {
        return song;
    }

    // From the window: play these MIDI notes now, in place of whatever is sounding. An empty list stops everything.
    void playChord(const std::vector<int>& notes)
    {
        scheduler.request(notes);
    }

    // From the window: play these chords from the start, each for its beats, with a bar of clicks first if countIn
    // (decision 20).
    void playProgression(const std::vector<std::vector<int>>& chords, const std::vector<int>& beats, bool countIn)
    {
        scheduler.requestSequence(chords, beats, countIn);
    }

    // From the window: the progression changed while it plays; it goes on from the same place.
    void updateProgression(const std::vector<std::vector<int>>& chords, const std::vector<int>& beats)
    {
        scheduler.updateSequence(chords, beats);
    }

    // From the window, at any time: the tempo, the beats in a bar, the loop and the metronome.
    void setTiming(int beatsPerMinute, int beatsPerBar, bool loop, bool clicks)
    {
        scheduler.setTempo(beatsPerMinute);
        scheduler.setBeatsPerBar(beatsPerBar);
        scheduler.setLoop(loop);
        scheduler.setMetronome(clicks);
    }

    // From the window: which chord of the progression is sounding, from 0, or -1 when none is.
    int playingChord() const
    {
        return scheduler.playingChord();
    }

    // From the window: true while the progression plays, its count-in too.
    bool progressionRunning() const
    {
        return scheduler.isRunning();
    }

private:
    harmo::Song song;
    harmo::ChordScheduler scheduler;
    harmo::Metronome metronome;
    juce::Synthesiser synth;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmoProcessor)
};
