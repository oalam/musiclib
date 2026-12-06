#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace mrsoundz
{

class PluginProcessor;

/** Fenetre principale. Slice 0 : vide, redimensionnable. */
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);

    void paint (juce::Graphics&) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

} // namespace mrsoundz
