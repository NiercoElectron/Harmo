// Harmo's own sound for now (decision 17): a soft electric piano made by the code, with no recorded samples. Each note
// is a sine wave with a little of its octave on top, which fades as the note dies away, like a struck key. Later the
// sound may come from other instrument plugins instead.
//
// It runs on the audio thread: nothing here allocates, locks or waits.

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>

// Every note on every MIDI channel is played by the same sound.
struct HarmoSound final : juce::SynthesiserSound
{
    bool appliesToNote(int) override
    {
        return true;
    }
    bool appliesToChannel(int) override
    {
        return true;
    }
};

class ElectricPianoVoice final : public juce::SynthesiserVoice
{
public:
    bool canPlaySound(juce::SynthesiserSound* sound) override
    {
        return dynamic_cast<HarmoSound*>(sound) != nullptr;
    }

    void startNote(int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        frequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);
        phase = 0.0;

        // Quiet enough that a bass and a chord of four notes played together don't clip.
        level = velocity * 0.12f;

        // Struck, then dying away over about a second and a half, as a piano key held down.
        envelope.setSampleRate(getSampleRate());
        envelope.setParameters({0.004f, 1.6f, 0.0f, 0.25f});
        envelope.noteOn();
    }

    void stopNote(float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            envelope.noteOff();
        }
        else
        {
            envelope.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved(int) override
    {
    }

    void controllerMoved(int, int) override
    {
    }

    void renderNextBlock(juce::AudioBuffer<float>& output, int startSample, int numSamples) override
    {
        if (!isVoiceActive())
            return;

        const double step = juce::MathConstants<double>::twoPi * frequency / getSampleRate();

        for (int i = 0; i < numSamples; ++i)
        {
            const float shape = envelope.getNextSample();

            // The octave above fades faster than the note itself, so the attack is brighter than the tail.
            const auto sample = static_cast<float>(std::sin(phase) + 0.3 * std::sin(2.0 * phase) * shape);

            for (int channel = 0; channel < output.getNumChannels(); ++channel)
                output.addSample(channel, startSample + i, sample * shape * level);

            phase += step;
            if (phase >= juce::MathConstants<double>::twoPi)
                phase -= juce::MathConstants<double>::twoPi;
        }

        if (!envelope.isActive())
            clearCurrentNote();
    }

private:
    juce::ADSR envelope;
    double frequency = 440.0;
    double phase = 0.0;
    float level = 0.0f;
};
