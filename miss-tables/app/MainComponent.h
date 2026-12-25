#pragma once

#include "app/SynthHost.h"
#include "host/Facade.h"
#include "screen/Screen.h"

#include <array>

namespace misstables
{

/** Fenetre de l'app (SPEC.md, « 8.C : fenetre du Mac et clavier ») : les deux
    ecrans de la MK2 agrandis sur la page d'un module, l'etat du synthe, le
    choix du patch et du surechantillonnage, le clavier a l'ecran.

    Le clavier du Mac a deux modes, bascule par Tab : PLAY joue les notes,
    EDIT tourne les 8 encodeurs de la page (touches de libs/host/Keys.h) et
    tient une note d'essai a la barre d'espace. Fleches : module et page.
    Ctrl + fleches : patch voisin du dossier (haut / bas), dossier voisin
    (gauche / droite).
    Cmd + S : ecrit le patch. */
class MainComponent final : public juce::Component,
                            private juce::Timer
{
public:
    /** `patchArgument` : chemin donne au lancement, ou vide. */
    explicit MainComponent (const juce::String& patchArgument);
    ~MainComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;
    bool keyStateChanged (bool isKeyDown) override;
    void focusLost (FocusChangeType cause) override;

private:
    static constexpr int scale = 2;    // agrandissement des ecrans : 512 x 128 chacun
    static constexpr int screenWidth = 256;
    static constexpr int timerHz = 30; // lecture des touches tenues, dessin des valeurs jouees ; les lignes d'etat a 10 Hz

    void timerCallback() override;
    void updateLabels();
    void pollKeyboard();
    void setEditing (bool shouldEdit);
    void load (const juce::File& file);
    void choosePatch();
    void stepPatch (int direction, bool folder); // Ctrl + fleches : patch ou dossier voisin
    void save();
    void openAudioSettings();

    static juce::File lastPatchFile();

    SynthHost host;
    misstables::host::Facade facade;
    std::array<screen::Screen, 2> screens { screen::Screen (screenWidth), screen::Screen (screenWidth) };
    bool screensStale = true; // la page ou une valeur a change : a redessiner
    bool wasSounding = false; // une voix sonnait au dessin precedent : un dernier dessin retire les curseurs
    void pageChanged();       // la page affichee a change : le fil audio suit ses 8 reglages
    bool editing = false;     // mode du clavier : faux PLAY, vrai EDIT
    juce::TextButton audioButton { "Audio / MIDI..." }, patchButton { "Patch..." }, reloadButton { "Reload" }, saveButton { "Save" };
    juce::ComboBox oversampling;
    juce::Label patchLabel, audioLabel, midiLabel, loadLabel, keysLabel, errorLabel;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;
    float peakShown = 0.0f;
    int peakAge = 0;
    int ticks = 0;
};

} // namespace misstables
