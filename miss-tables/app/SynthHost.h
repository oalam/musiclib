#pragma once

#include "engine/Icons.h"
#include "engine/Synth.h"
#include "host/Player.h"
#include "host/StatusCell.h" // libs/host/

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <memory>
#include <optional>
#include <vector>

namespace misstables
{

/** Hote du moteur sur le Mac (SPEC.md, slice 1.B) : sortie audio courante,
    notes recues en MIDI.

    Les fils MIDI et le clavier de la fenetre datent et empilent dans une file
    sans verrou (host/Player.h) ; le rappel audio depile et appelle le moteur.
    Un changement de patch ou de surechantillonnage se fait du fil des
    messages, sous un verrou que le rappel audio ne fait qu'essayer : il rend
    un bloc de silence s'il ne l'obtient pas. */
class SynthHost final : public juce::AudioIODeviceCallback,
                        public juce::MidiInputCallback,
                        public juce::MidiKeyboardState::Listener,
                        private juce::ChangeListener
{
public:
    static constexpr const char* virtualPortName = "miss-tables";

    SynthHost();
    ~SynthHost() override;

    juce::AudioDeviceManager& deviceManager() noexcept { return devices; }
    juce::MidiKeyboardState& keyboard() noexcept { return keys; }

    /** Lit et charge un patch. Chaine vide si tout va bien, sinon l'erreur :
        le patch en place reste alors tel quel. */
    juce::String loadPatch (const juce::File& file);
    juce::String patchName() const { return juce::String (patch.name); }
    juce::File patchFile() const { return file; }

    /** Le patch en place, reglages faits en jeu compris : ce que lisent les dessins. */
    const Patch& currentPatch() const noexcept { return patch; }
    /** Regle un parametre en jeu (SPEC.md, slice 8.C) : la copie du patch change
        aussitot, le moteur recoit la valeur par la file, sans verrou. */
    void setParam (int id, float value);
    /** Page affichee (SPEC.md, « 8.D : valeurs jouees ») : les 8 reglages dont
        le fil audio publie la valeur apres modulation. */
    void watch (const std::array<int, Live::cases>& ids);
    /** Etat joue, publie par le fil audio a chaque bloc, relu sans verrou. */
    Live live() const noexcept { return liveCell.read(); }
    /** Vrai : des reglages faits en jeu ne sont pas dans le fichier. */
    bool modified() const noexcept { return dirty; }
    /** Ecrit les reglages changes dans `target` (le fichier du patch, ou un
        nouveau fichier qui devient celui du patch). Chaine vide si tout va
        bien, sinon l'erreur : rien n'est ecrit. */
    juce::String savePatch (const juce::File& target);
    /** Note d'essai du mode de reglage : la derniere note jouee (do 3 a
        defaut), tenue tant que `down`. */
    void testNote (bool down);

    /** 1, 2 ou 4. Coupe les notes en cours. */
    void setOversampling (int factor);
    int oversampling() const noexcept { return factor; }

    juce::String audioSummary() const;
    juce::String midiSummary() const;
    /** Faux : la carte ne tourne pas a 48 kHz, le synthe sonne faux. */
    bool rateOk() const noexcept { return rateIs48k.load(); }
    int activeVoices() const noexcept { return voices.load(); }
    /** Temps de calcul / duree du bloc, en moyenne glissante. */
    float load() const noexcept { return loadMean.load(); }
    /** Pire bloc depuis le dernier appel. */
    float takePeakLoad() noexcept { return loadPeak.exchange (0.0f); }

    void audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                           float* const* outputs, int numOutputs,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart (juce::AudioIODevice* device) override;
    void audioDeviceStopped() override {}

    void handleIncomingMidiMessage (juce::MidiInput* source, const juce::MidiMessage& message) override;
    void handleNoteOn (juce::MidiKeyboardState*, int channel, int note, float velocity) override;
    void handleNoteOff (juce::MidiKeyboardState*, int channel, int note, float velocity) override;

    static juce::File settingsFolder();

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override; // reglages audio et MIDI sauves
    void push (const host::Event& event) noexcept;
    void restoreAudio();

    juce::AudioDeviceManager devices;
    juce::MidiKeyboardState keys;
    std::unique_ptr<juce::MidiInput> virtualIn;

    // Fil des messages seulement.
    Patch patch = defaultPatch();
    juce::File file;
    int factor = 2;
    bool dirty = false;
    bool busDirty = false;            // un reglage du bus a change depuis la lecture du fichier
    std::optional<BusParams> fileBus; // l'objet "bus" du fichier, s'il en a un
    int heldTestNote = -1; // note d'essai en cours, -1 : aucune
    std::array<int, Live::cases> watched { -1, -1, -1, -1, -1, -1, -1, -1 }; // reglages de la page affichee
    std::atomic<int> lastNote { 48 }; // derniere note jouee, tous fils confondus

    // Partage : `synth` change sous `swapLock`.
    juce::SpinLock swapLock;
    std::unique_ptr<Synth> synth;
    juce::SpinLock pushLock; // plusieurs fils empilent (ports MIDI, fenetre) : un a la fois
    host::EventQueue queue;

    // Fil audio seulement.
    host::Player player;
    std::vector<float> scratchL, scratchR;
    double lastCallbackMs = 0.0;

    std::atomic<bool> rateIs48k { true };
    std::atomic<int> voices { 0 };
    std::atomic<float> loadMean { 0.0f }, loadPeak { 0.0f };
    ::host::StatusCell<Live> liveCell;
};

} // namespace misstables
