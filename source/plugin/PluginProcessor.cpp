// See PluginProcessor.h.

#include "plugin/PluginProcessor.h"
#include "plugin/PluginEditor.h"

HarmoProcessor::HarmoProcessor()
    // An instrument: no audio comes in, stereo goes out.
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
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
    // Called before the sound starts, off the audio thread: the place to get ready, for example to make room in memory.
    juce::ignoreUnused(sampleRate, samplesPerBlock);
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
    // Silence for now. The MIDI that comes in goes out unchanged, because the same buffer carries both.
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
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
