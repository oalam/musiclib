#pragma once

#include "app/SynthHost.h"

namespace misstables
{

/** Fenetre de l'app : etat du synthe, choix du patch et du surechantillonnage,
    clavier a l'ecran. Pas de page d'edition (SPEC.md, slice 1.B) : le patch se
    regle dans son fichier JSON, puis `Reload`. */
class MainComponent final : public juce::Component,
                            private juce::Timer
{
public:
    /** `patchArgument` : chemin donne au lancement, ou vide. */
    explicit MainComponent (const juce::String& patchArgument);
    ~MainComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void load (const juce::File& file);
    void choosePatch();
    void openAudioSettings();

    static juce::File lastPatchFile();

    SynthHost host;
    juce::TextButton audioButton { "Audio / MIDI..." }, patchButton { "Patch..." }, reloadButton { "Reload" };
    juce::ComboBox oversampling;
    juce::Label patchLabel, audioLabel, midiLabel, loadLabel, errorLabel;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;
    float peakShown = 0.0f;
    int peakAge = 0;
};

} // namespace misstables
