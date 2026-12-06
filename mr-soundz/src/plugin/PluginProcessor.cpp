#include "plugin/PluginProcessor.h"

#include "plugin/PluginEditor.h"

namespace mrsoundz
{

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    samplePlayer.prepare (sampleRate);
}

void PluginProcessor::releaseResources() {}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // Thread audio : ni allocation, ni verrou, ni entree-sortie.
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    samplePlayer.render (buffer);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

} // namespace mrsoundz
