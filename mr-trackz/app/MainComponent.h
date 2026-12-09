#pragma once

#include "app/AudioHost.h"
#include "app/Mk2Display.h"
#include "engine/Screen.h"
#include "host/Mk2Hidapi.h"

namespace mrtrackz
{

/** Fenetre du prototype : l'ecran de la boite agrandi, la forme d'onde de la
    boucle (Mac seulement), l'etat des liaisons, les reglages audio. */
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
    static constexpr int waveHeight = 90;
    static constexpr int timerHz = 30;

    void timerCallback() override;
    void showAudioSettings();
    void paintWave (juce::Graphics& g, juce::Rectangle<int> area) const;

    AudioHost host;
    host::Mk2Thread mk2Direct { host, host::hidapiSource() }; // MK2 tenue en HID par l'app
    Mk2Display mk2Display;        // a defaut : ecrans par le port de retour de mk-brain
    Screen screen;
    juce::TextButton audioButton { "Audio..." };
    Status status;
    AudioHost::Overview wave {};
    int seenGeneration = 0;  // derniere capture vue
    float flash = 0.0f;      // 1 a une nouvelle capture, retombe en 1 s environ
    juce::String clockLine, mk2Line, audioLine;
};

} // namespace mrtrackz
