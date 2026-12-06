#include "plugin/PluginProcessor.h"

// Point d'entree attendu par les enveloppes Standalone / VST3 / AU de JUCE.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new mrsoundz::PluginProcessor();
}
