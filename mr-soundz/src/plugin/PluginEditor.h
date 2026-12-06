#pragma once

#include "ui/BrowserView.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace mrsoundz
{

class PluginProcessor;

/** Fenetre principale : heberge le navigateur de samples. */
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);

    void resized() override;

private:
    BrowserView browser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

} // namespace mrsoundz
