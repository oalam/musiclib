#include "plugin/PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>
#include <juce_events/juce_events.h>

TEST_CASE ("le processeur sort du silence", "[plugin]")
{
    const juce::ScopedJuceInitialiser_GUI juce_runtime;
    mrsoundz::PluginProcessor processor;
    processor.prepareToPlay (48000.0, 256);

    juce::AudioBuffer<float> buffer (2, 256);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            buffer.setSample (ch, i, 0.5f);

    juce::MidiBuffer midi;
    processor.processBlock (buffer, midi);

    REQUIRE (buffer.getMagnitude (0, buffer.getNumSamples()) == 0.0f);
}

TEST_CASE ("le processeur accepte mono et stereo en sortie", "[plugin]")
{
    const juce::ScopedJuceInitialiser_GUI juce_runtime;
    mrsoundz::PluginProcessor processor;

    juce::AudioProcessor::BusesLayout layout;
    layout.outputBuses.add (juce::AudioChannelSet::stereo());
    REQUIRE (processor.checkBusesLayoutSupported (layout));

    layout.outputBuses.clear();
    layout.outputBuses.add (juce::AudioChannelSet::create5point1());
    REQUIRE_FALSE (processor.checkBusesLayoutSupported (layout));
}
