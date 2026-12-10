#pragma once

#include "engine/Engine.h"
#include "host/Events.h"
#include "host/Mk2Thread.h"
#include "host/StatusCell.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <memory>

namespace misstrack
{

/** Hote du moteur sur le Mac : entree et sortie audio, clock de la DT2,
    commandes de la MK2, lue en direct (host/Mk2Thread) ou, a defaut, recues
    de `mr-brain trackz`.

    Les fils MIDI et le fil de la MK2 ne font que dater et empiler dans une
    file sans verrou chacun (host/Events.h) ; le callback audio depile, puis
    appelle le moteur. L'etat repart vers la fenetre par la case d'etat
    (host/StatusCell.h). Ce qui ne tient pas a JUCE est dans `host/`, commun
    avec l'hote du Pi. */
class AudioHost final : public juce::AudioIODeviceCallback,
                        public juce::MidiInputCallback,
                        public host::Mk2Target,
                        private juce::Timer,
                        private juce::ChangeListener
{
public:
    AudioHost();
    ~AudioHost() override;

    juce::AudioDeviceManager& deviceManager() noexcept { return devices; }

    Status status() const noexcept override { return cell.status(); }
    /** Projets : execute, hors du thread audio, la demande `LOAD` ou `SAVE` du
        menu. A appeler regulierement du fil des messages. */
    void serviceProjects();
    juce::String clockPortName() const { return clockIn != nullptr ? clockIn->getName() : juce::String(); }
    bool mk2Connected() const noexcept { return mk2In != nullptr; }

    /** MK2 tenue en direct : une commande de la table (Messages.h). Un seul
        fil appelant, celui de host::Mk2Thread. */
    void pushMk2 (int controller, int value) noexcept override;
    /** Vrai tant que la MK2 est tenue en HID : les CC du port `mr-brain
        trackz` sont alors ignores, pour qu'un geste ne compte pas deux fois. */
    void setMk2Direct (bool direct) noexcept override { mk2Direct.store (direct); }
    /** Clavier du Mac a la place de la MK2 (host/Keyboard.h) : une commande de la
        table. Un seul fil appelant, celui des messages. */
    void pushKeyboard (int controller, int value) noexcept;
    juce::String audioSummary() const;

    /** Cretes de la boucle figee, pour la forme d'onde de la fenetre. */
    using Overview = host::StatusCell::Overview;
    void overview (Overview& peaks) const noexcept { cell.overview (peaks); }

    void audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                           float* const* outputs, int numOutputs,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart (juce::AudioIODevice* device) override;
    void audioDeviceStopped() override {}

    void handleIncomingMidiMessage (juce::MidiInput* source, const juce::MidiMessage& message) override;

private:
    void timerCallback() override; // ports MIDI : ouverts quand ils apparaissent
    void changeListenerCallback (juce::ChangeBroadcaster*) override; // reglages audio sauves
    void connect (std::unique_ptr<juce::MidiInput>& port, const juce::String& nameHint, bool exact);

    static juce::File settingsFile();
    void restoreAudio();

    juce::AudioDeviceManager devices;
    Engine engine;
    double sampleRate = 48000.0;
    std::vector<float> scratchL, scratchR;

    // Projets : une case dans chaque sens entre le fil audio et le fil des
    // messages. Le drapeau dit a qui est la case : vrai, au lecteur.
    struct ProjectBox
    {
        ProjectRequest request;
        ProjectData data;
        std::atomic<bool> pending { false };
    };
    ProjectBox toEngine, fromEngine;
    void requestLoad (int number);

    std::unique_ptr<juce::MidiInput> clockIn, mk2In;
    host::EventQueue clockQueue, mk2Queue, directQueue, keyQueue;
    std::atomic<bool> mk2Direct { false };

    host::StatusCell cell;
};

} // namespace misstrack
