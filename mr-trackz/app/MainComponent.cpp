#include "app/MainComponent.h"

#include "engine/Messages.h"

namespace mrtrackz
{

namespace
{
    const juce::Colour background { 0xff101012 };
    const juce::Colour panel { 0xff000000 };
    const juce::Colour pixel { 0xffe8f4ff };
    const juce::Colour ok { 0xffb8c4cc };
    const juce::Colour missing { 0xffe0a040 };
}

MainComponent::MainComponent()
{
    addAndMakeVisible (audioButton);
    audioButton.onClick = [this] { showAudioSettings(); };
    setSize (Screen::width * scale + 2 * pad, Screen::height * scale + 3 * pad + 3 * lineHeight);
    timerCallback();
    startTimerHz (30);
}

void MainComponent::timerCallback()
{
    drawStatus (screen, host.status());

    const auto clockName = host.clockPortName();
    clockLine = clockName.isEmpty() ? juce::String ("clock: DT2 missing (MIDI port \"Digitakt\")")
                                    : "clock: " + clockName;
    mk2Line = host.mk2Connected() ? juce::String ("MK2: ") + mk2PortName
                                  : juce::String ("MK2: missing, run \"mk-brain trackz\"");
    audioLine = "audio: " + host.audioSummary();
    repaint();
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (background);

    const juce::Rectangle<int> area (pad, pad, Screen::width * scale, Screen::height * scale);
    g.setColour (panel);
    g.fillRect (area);
    g.setColour (pixel);
    for (int y = 0; y < Screen::height; ++y)
        for (int x = 0; x < Screen::width; ++x)
            if (screen.get (x, y))
                g.fillRect (area.getX() + x * scale, area.getY() + y * scale, scale - 1, scale - 1);

    g.setFont (juce::FontOptions (14.0f));
    int y = area.getBottom() + pad;
    const int width = getWidth() - 2 * pad - audioButton.getWidth() - pad;
    for (const auto* line : { &clockLine, &mk2Line, &audioLine })
    {
        g.setColour (line->contains ("missing") || line->contains ("no device") || line->contains ("no input") ? missing : ok);
        g.drawText (*line, pad, y, width, lineHeight, juce::Justification::centredLeft);
        y += lineHeight;
    }
}

void MainComponent::resized()
{
    audioButton.setBounds (getWidth() - pad - 90, Screen::height * scale + 2 * pad, 90, 26);
}

void MainComponent::showAudioSettings()
{
    // Une paire d'entree au plus : celle du main L / R de la DT2 dans les canaux Overbridge.
    auto selector = std::make_unique<juce::AudioDeviceSelectorComponent> (
        host.deviceManager(), 0, 2, 2, 2, false, false, true, false);
    selector->setSize (520, 420);

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (selector.release());
    options.dialogTitle = "Audio";
    options.dialogBackgroundColour = background;
    options.componentToCentreAround = this;
    options.resizable = false;
    options.launchAsync();
}

} // namespace mrtrackz
