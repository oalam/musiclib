#pragma once

#include "app/AudioHost.h"
#include "engine/Screen.h"

namespace mrtrackz
{

/** Fenetre du prototype : l'ecran de la boite agrandi, l'etat des liaisons, les reglages audio. */
class MainComponent final : public juce::Component,
                            private juce::Timer
{
public:
    MainComponent();

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    static constexpr int scale = 5;
    static constexpr int pad = 16;
    static constexpr int lineHeight = 20;

    void timerCallback() override;
    void showAudioSettings();

    AudioHost host;
    Screen screen;
    juce::TextButton audioButton { "Audio..." };
    juce::String clockLine, mk2Line, audioLine;
};

} // namespace mrtrackz
