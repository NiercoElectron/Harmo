// See PluginProcessor.h.

#include "plugin/PluginProcessor.h"
#include "plugin/PluginEditor.h"
#include "plugin/Synth.h"

namespace
{
// How many notes can sound at once: a chord with its bass, the tail of the one before, and a MIDI keyboard.
constexpr int voices = 24;

// How long a chord asked for by the window sounds, in seconds, before its notes are let go.
constexpr double chordSeconds = 2.0;

// A progression plays a bar of 4/4 at 90 BPM per chord, until the time step brings the time signature, the BPM and a
// length for each chord.
constexpr double beatsPerChord = 4.0;
constexpr double beatsPerMinute = 90.0;
} // namespace

void HarmoProcessor::playProgression(const std::vector<std::vector<int>>& chords)
{
    // Before the sound starts the sample rate isn't known yet; 48000 is the most common.
    const double rate = getSampleRate() > 0.0 ? getSampleRate() : 48000.0;
    scheduler.requestSequence(chords, static_cast<int>(rate * beatsPerChord * 60.0 / beatsPerMinute));
}

HarmoProcessor::HarmoProcessor()
    // An instrument: no audio comes in, stereo goes out.
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    for (int i = 0; i < voices; ++i)
        synth.addVoice(new ElectricPianoVoice());
    synth.addSound(new HarmoSound());
}

const juce::String HarmoProcessor::getName() const
{
    return JucePlugin_Name;
}

bool HarmoProcessor::acceptsMidi() const
{
    // To play chords on a MIDI keyboard (decision 8).
    return true;
}

bool HarmoProcessor::producesMidi() const
{
    // To send the progression's chords to the DAW (decision 12).
    return true;
}

bool HarmoProcessor::isMidiEffect() const
{
    return false;
}

double HarmoProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int HarmoProcessor::getNumPrograms()
{
    return 1;
}

int HarmoProcessor::getCurrentProgram()
{
    return 0;
}

void HarmoProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String HarmoProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void HarmoProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void HarmoProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // Called before the sound starts, off the audio thread: the place to get ready.
    juce::ignoreUnused(samplesPerBlock);
    synth.setCurrentPlaybackSampleRate(sampleRate);
    scheduler.setChordLength(static_cast<int>(sampleRate * chordSeconds));
}

void HarmoProcessor::releaseResources()
{
}

bool HarmoProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void HarmoProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();

    // The chord the window asked for joins the MIDI that came in (from a keyboard or the DAW). The DAW gives a MIDI
    // buffer with room for its own events; adding a chord's few notes fits in it in practice, though JUCE could grow
    // it if it didn't.
    scheduler.process(numSamples, [&](int sampleOffset, int note, bool isOn) {
        const auto message = isOn ? juce::MidiMessage::noteOn(1, note, 0.8f) : juce::MidiMessage::noteOff(1, note);
        midiMessages.addEvent(message, sampleOffset);
    });

    // All of it is played with Harmo's sound, and the same buffer goes out as MIDI (decision 17).
    buffer.clear();
    synth.renderNextBlock(buffer, midiMessages, 0, numSamples);
}

bool HarmoProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* HarmoProcessor::createEditor()
{
    return new HarmoEditor(*this);
}

void HarmoProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ignoreUnused(destData);
}

void HarmoProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::ignoreUnused(data, sizeInBytes);
}

// JUCE calls this to make Harmo, in the app and in every plugin format.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HarmoProcessor();
}
