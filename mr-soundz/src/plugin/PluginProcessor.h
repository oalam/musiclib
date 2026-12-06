#pragma once

#include "engine/SampleCache.h"
#include "engine/SamplePlayer.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace mrsoundz
{

/** Coeur du plugin : possede le moteur et repond au thread audio.

    Le lecteur et le cache vivent ici, pas dans la fenetre : un hote peut
    fermer et rouvrir l'editeur sans couper le son ni vider le cache. */
class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "mr-soundz"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    SamplePlayer& player() noexcept { return samplePlayer; }
    SampleCache& cache() noexcept { return sampleCache; }

private:
    SamplePlayer samplePlayer;
    SampleCache sampleCache;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};

} // namespace mrsoundz
