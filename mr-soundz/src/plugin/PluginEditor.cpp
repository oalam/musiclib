#include "plugin/PluginEditor.h"

#include "plugin/PluginProcessor.h"

namespace mrsoundz
{

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (p), browser (p.player(), p.cache())
{
    addAndMakeVisible (browser);
    setResizable (true, true);
    setResizeLimits (640, 400, 2400, 1600);
    setSize (960, 600);
}

void PluginEditor::resized()
{
    browser.setBounds (getLocalBounds());
}

} // namespace mrsoundz
