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
    const juce::Colour grid { 0xff2a2e34 };
    const juce::Colour head { 0xffe0a040 };
    const juce::Colour fresh { 0xff40e080 }; // forme d'onde qui vient d'etre capturee
}

MainComponent::MainComponent()
{
    addAndMakeVisible (audioButton);
    audioButton.onClick = [this] { showAudioSettings(); };
    setSize (Screen::width * scale + 2 * pad, Screen::height * scale + waveHeight + 4 * pad + 3 * lineHeight);
    timerCallback();
    startTimerHz (timerHz);
}

void MainComponent::timerCallback()
{
    host.serviceProjects();
    status = host.status();
    const bool direct = mk2Direct.connected();
    if (! direct) // sinon l'app ecrit elle-meme les ecrans et les LED
        mk2Display.update (status, timerHz);
    host.overview (wave);
    if (status.overviewGeneration != seenGeneration) // nouvelle capture : la forme d'onde s'allume
    {
        seenGeneration = status.overviewGeneration;
        flash = 1.0f;
    }
    else
    {
        flash = juce::jmax (0.0f, flash - 1.0f / 30.0f);
    }
    drawStatus (screen, status);

    const auto clockName = host.clockPortName();
    clockLine = clockName.isEmpty() ? juce::String ("clock: DT2 missing (MIDI port \"Digitakt\")")
                                    : "clock: " + clockName;
    mk2Line = direct ? juce::String ("MK2: direct (HID)")
            : host.mk2Connected() ? juce::String ("MK2: ") + mk2PortName
                                  : juce::String ("MK2: missing (plug it in, or run \"mk-brain trackz\")");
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

    const juce::Rectangle<int> waveArea (pad, area.getBottom() + pad, area.getWidth(), waveHeight);
    paintWave (g, waveArea);

    g.setFont (juce::FontOptions (14.0f));
    int y = waveArea.getBottom() + pad;
    const int width = getWidth() - 2 * pad - audioButton.getWidth() - pad;
    for (const auto* line : { &clockLine, &mk2Line, &audioLine })
    {
        g.setColour (line->contains ("missing") || line->contains ("no device") || line->contains ("no input") ? missing : ok);
        g.drawText (*line, pad, y, width, lineHeight, juce::Justification::centredLeft);
        y += lineHeight;
    }
}

void MainComponent::paintWave (juce::Graphics& g, juce::Rectangle<int> area) const
{
    g.setColour (panel);
    g.fillRect (area);

    const int beats = (status.loop ? status.loopBars : status.lengthBars) * 4;
    for (int b = 1; b < beats; ++b) // un trait par temps, plus haut sur les barres de mesure
    {
        const int x = area.getX() + b * area.getWidth() / beats;
        g.setColour (grid);
        g.fillRect (x, b % 4 == 0 ? area.getY() : area.getCentreY() - area.getHeight() / 4,
                    1, b % 4 == 0 ? area.getHeight() : area.getHeight() / 2);
    }

    // En haut a droite : pattern de la DT2 (Program Change) et mesures depuis le dernier mouvement du fondu.
    const auto pattern = status.program < 0
        ? juce::String ("pattern ?")
        : juce::String::charToString ((juce::juce_wchar) ('A' + status.program / 16))
              + juce::String (status.program % 16 + 1).paddedLeft ('0', 2);
    g.setFont (juce::FontOptions (12.0f));
    g.setColour (ok);
    g.drawText (pattern + "  |  " + juce::String (status.barsSinceFade) + " bars since fade",
                area.reduced (6, 3), juce::Justification::topRight);

    if (! status.loop)
        return;

    const float binWidth = (float) area.getWidth() / (float) wave.size();
    const float half = 0.5f * (float) area.getHeight() - 2.0f;
    g.setColour (pixel.interpolatedWith (fresh, flash));
    for (std::size_t i = 0; i < wave.size(); ++i)
    {
        const float h = juce::jmax (0.5f, juce::jmin (1.0f, wave[i]) * half);
        g.fillRect ((float) area.getX() + (float) i * binWidth, (float) area.getCentreY() - h, binWidth, 2.0f * h);
    }

    g.setColour (head);
    g.fillRect (area.getX() + (int) (status.loopPhase * (float) area.getWidth()), area.getY(), 2, area.getHeight());

    // Numero de la capture, sa longueur et son tempo ; cadre allume a la mise a jour.
    g.setFont (juce::FontOptions (12.0f));
    g.setColour (ok.interpolatedWith (fresh, flash));
    g.drawText ("capture " + juce::String (seenGeneration) + "  |  " + juce::String (status.loopBars) + " BAR  |  "
                    + juce::String (status.loopBpm, 1) + " BPM",
                area.reduced (6, 3), juce::Justification::topLeft);
    if (flash > 0.0f)
    {
        g.setColour (fresh.withAlpha (flash));
        g.drawRect (area, 2);
    }
}

void MainComponent::resized()
{
    const int y = Screen::height * scale + waveHeight + 3 * pad;
    audioButton.setBounds (getWidth() - pad - 110, y, 110, 26);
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
