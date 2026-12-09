#pragma once

#include "engine/Engine.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <memory>

namespace mrtrackz
{

/** Hote du moteur sur le Mac : entree et sortie audio, clock de la DT2,
    commandes de la MK2, lue en direct (Mk2Direct) ou, a defaut, recues de
    `mk-brain trackz`.

    Les fils MIDI et le fil de la MK2 ne font que dater et empiler dans une
    file sans verrou chacun ; le callback audio depile, puis appelle le moteur. L'etat repart
    vers la fenetre par des atomiques. */
class AudioHost final : public juce::AudioIODeviceCallback,
                        public juce::MidiInputCallback,
                        private juce::Timer,
                        private juce::ChangeListener
{
public:
    AudioHost();
    ~AudioHost() override;

    juce::AudioDeviceManager& deviceManager() noexcept { return devices; }

    Status status() const noexcept;
    /** Projets : execute, hors du thread audio, la demande `LOAD` ou `SAVE` du
        menu. A appeler regulierement du fil des messages. */
    void serviceProjects();
    juce::String clockPortName() const { return clockIn != nullptr ? clockIn->getName() : juce::String(); }
    bool mk2Connected() const noexcept { return mk2In != nullptr; }

    /** MK2 tenue en direct : une commande de la table (Messages.h). Un seul
        fil appelant, celui de Mk2Direct. */
    void pushMk2 (int controller, int value) noexcept;
    /** Vrai tant que Mk2Direct tient la MK2 : les CC du port `mk-brain
        trackz` sont alors ignores, pour qu'un geste ne compte pas deux fois. */
    void setMk2Direct (bool direct) noexcept { mk2Direct.store (direct); }
    juce::String audioSummary() const;

    /** Cretes de la boucle figee, pour la forme d'onde de la fenetre. */
    using Overview = std::array<float, Engine::overviewBins>;
    void overview (Overview& peaks) const noexcept;

    void audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                           float* const* outputs, int numOutputs,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart (juce::AudioIODevice* device) override;
    void audioDeviceStopped() override {}

    void handleIncomingMidiMessage (juce::MidiInput* source, const juce::MidiMessage& message) override;

private:
    struct Event
    {
        enum class Kind { tick, start, stop, resume, control, program };
        Kind kind = Kind::tick;
        int controller = 0;
        int value = 0;
        double timeMs = 0.0;
    };

    /** File a un ecrivain (un fil MIDI ou celui de la MK2) et un lecteur (le fil audio). */
    class Queue final
    {
    public:
        void push (const Event& e) noexcept;
        bool pop (Event& e) noexcept;

    private:
        static constexpr int capacity = 1024;
        juce::AbstractFifo fifo { capacity };
        std::array<Event, capacity> items;
    };

    void timerCallback() override; // ports MIDI : ouverts quand ils apparaissent
    void changeListenerCallback (juce::ChangeBroadcaster*) override; // reglages audio sauves
    void connect (std::unique_ptr<juce::MidiInput>& port, const juce::String& nameHint, bool exact);
    void drain (Queue& queue, double nowMs) noexcept;
    void publish() noexcept;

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
    Queue clockQueue, mk2Queue, directQueue;
    std::atomic<bool> mk2Direct { false };

    std::atomic<double> bpm { 0.0 };
    std::atomic<int> lengthBars { 2 }, loopBars { 0 }, fader { 0 };
    std::atomic<double> loopBpm { 0.0 };
    std::atomic<float> loopPhase { 0.0f };
    std::atomic<int> barsSinceFade { 0 }, program { -1 };
    std::array<std::atomic<float>, param::count> params {};
    std::atomic<int> menuPage { 0 }, menuCursor { 0 }, menuProject { 0 };
    std::atomic<bool> menuEditing { false }, menuConfirming { false };
    std::array<std::atomic<int>, 2> scene {};
    std::atomic<int> heldSide { -1 };
    std::atomic<unsigned> sceneMask { 0 };
    std::array<std::atomic<unsigned>, 2> lockMask {};
    std::array<std::array<std::atomic<float>, param::count>, 2> locks {};
    std::array<std::atomic<int>, menu::settingCount> menuValues {};
    std::atomic<int> overviewGeneration { 0 };
    std::array<std::atomic<float>, Engine::overviewBins> peaks {};
    std::atomic<bool> clockRunning { false }, countedFromStart { false }, loop { false }, recapturePending { false };
};

} // namespace mrtrackz
