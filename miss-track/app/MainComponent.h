#pragma once

#include "app/AudioHost.h"
#include "app/Mk2Display.h"
#include "engine/Screen.h"
#include "host/Mk2Hidapi.h"
#include "host/Keyboard.h"

namespace misstrack
{

/** Fenetre du prototype : les deux ecrans de la MK2 agrandis, la forme d'onde de la
    boucle (Mac seulement), l'etat des liaisons, les reglages audio. */
class MainComponent final : public juce::Component,
                            private juce::Timer
{
public:
    MainComponent();

    void paint (juce::Graphics& g) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;
    bool keyStateChanged (bool isKeyDown) override;

private:
    static constexpr int scale = 2;  // agrandissement des ecrans de la MK2 : 512 x 128 chacun
    static constexpr int pad = 16;
    static constexpr int lineHeight = 20;
    static constexpr int waveHeight = 90;
    static constexpr int timerHz = 30;

    void timerCallback() override;
    void showAudioSettings();
    void paintWave (juce::Graphics& g, juce::Rectangle<int> area) const;
    /** Vu-metre : une barre de - 48 a 0 dB, et un temoin rouge au bout quand `clipped`. */
    void paintMeter (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& name, float peak, bool clipped) const;
    /** Clavier a la place de la MK2 (host/Keyboard.h) : touches tenues lues a chaque passage de l'horloge. */
    void pollKeyboard();
    bool keyboardActive() const;

    AudioHost host;
    host::Mk2Thread mk2Direct { host, host::hidapiSource() }; // MK2 tenue en HID par l'app
    Mk2Display mk2Display;        // a defaut : ecrans par le port de retour de mr-brain
    std::array<Screen, mk2::screens> screens { Screen (mk2::width), Screen (mk2::width) }; // les ecrans de la MK2, dessines pour la fenetre
    juce::TextButton audioButton { "Audio..." };
    Status status;
    AudioHost::Overview wave {};
    bool keysOn = false;     // la MK2 est absente : le clavier la remplace
    int seenGeneration = 0;  // derniere capture vue
    float flash = 0.0f;      // 1 a une nouvelle capture, retombe en 1 s environ
    int seenClips = 0;       // ecretages deja vus
    int clipHold = 0;        // passages de l'horloge pendant lesquels le temoin d'ecretage reste allume (2 s)
    juce::String clockLine, mk2Line, audioLine, keysLine, keysLine2;
    static constexpr int keyButtons = 6;
    std::array<bool, keyButtons> keyHeld {}; // A, B, SHIFT, ERASE, capture, appui de l'encodeur maitre
    host::keyboard::DoubleTap arrowTap;      // double appui sur une fleche : fader en butee
};

} // namespace misstrack
