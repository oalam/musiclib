#include "plugin/PluginEditor.h"

#include "plugin/PluginProcessor.h"

namespace mrsoundz
{

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (p)
{
    setResizable (true, true);
    setResizeLimits (640, 400, 2400, 1600);
    setSize (960, 600);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

} // namespace mrsoundz
