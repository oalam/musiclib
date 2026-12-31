#pragma once

#include "engine/Icons.h"
#include "engine/Synth.h"
#include "host/Player.h"
#include "host/Remote.h"
#include "host/ScreenLink.h"
#include "host/SequenceFile.h"
#include "host/Session.h"
#include "host/StatusCell.h" // libs/host/

#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <atomic>
#include <filesystem>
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
    un bloc de silence s'il ne l'obtient pas.

    Deux parties (SPEC.md, « Slice 9 : deux parties ») : chacune a son patch,
    son fichier et son canal MIDI. La partie visee recoit le clavier de la
    fenetre, les reglages, le chargement et la sauvegarde ; les dessins la
    montrent. La partie 2 est eteinte tant qu'elle n'a pas de patch. */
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

    /** Partie visee, 0 ou 1. En changer relache les notes tenues au clavier
        de la fenetre et la note d'essai. */
    int focused() const noexcept { return focus; }
    void setFocus (int part);
    /** La partie 1 l'est toujours ; la partie 2 des qu'elle a un patch. */
    bool partOn (int part) const noexcept { return part == 0 || (part == 1 && secondOn); }
    /** Eteint la partie 2 : ses notes sont coupees, la partie 1 reprend tous
        les canaux et redevient la partie visee. Ses reglages non sauves sont perdus. */
    void clearSecond();

    /** Canal MIDI d'une partie, de 1 a 16. Seul celui de la partie 2 route. */
    int channel (int part) const noexcept { return state.parts[index (part)].channel; }
    void setChannel (int part, int channel);

    /** Ce qui se garde d'un lancement a l'autre : chemins, canaux, niveaux, panoramiques. */
    const host::Session& session() const noexcept { return state; }
    /** Reprend une session : canaux, niveaux, panoramiques, puis les patchs
        dont le fichier existe. `firstPatch` non vide remplace le patch de la
        partie 1. Rend l'erreur du dernier patch refuse, ou une chaine vide. */
    juce::String restore (const host::Session& saved, const juce::File& firstPatch);

    /** Lit et charge un patch dans la partie visee ; dans la partie 2, il
        l'allume. Chaine vide si tout va bien, sinon l'erreur : le patch en
        place reste alors tel quel. L'autre partie continue de sonner. */
    juce::String loadPatch (const juce::File& file) { return loadPatch (focus, file); }
    juce::String patchName() const { return patchName (focus); }
    juce::String patchName (int part) const { return juce::String (parts[index (part)].patch.name); }
    juce::File patchFile() const { return patchFile (focus); }
    juce::File patchFile (int part) const { return parts[index (part)].file; }

    /** Le patch de la partie visee, reglages faits en jeu compris : ce que lisent les dessins. */
    const Patch& currentPatch() const noexcept { return parts[index (focus)].patch; }
    /** Le patch d'une partie, visee ou non (page PERF, slice 23). */
    const Patch& patchOf (int part) const noexcept { return parts[index (part)].patch; }
    /** Comme setParam, pour une partie nommee : la partie visee ne change pas. */
    void setParamOf (int part, int id, float value)
    {
        const int was = focus;
        focus = part;
        setParam (id, value);
        focus = was;
    }
    /** L'etat sauve de la partie visee (ARBITRAGES.md, slice 14.D) : le patch
        tel que lu sur le disque, ou tel qu'ecrit par la derniere sauvegarde ;
        le patch de depart tant qu'aucun fichier n'est charge. */
    const Patch& savedPatch() const noexcept { return parts[index (focus)].saved; }
    // Dossier `tables` du patch de la partie visee ; vide sans fichier.
    std::filesystem::path tableFolder() const;
    // Retire de la banque les tables de fichier que plus aucune partie ne
    // cite (slice 12.B). Fil de la fenetre ; une table que le moteur cite
    // encore (reglage en file) attend l'appel suivant.
    void collectTables();
    /** Regle un parametre en jeu (SPEC.md, slice 8.C) : la copie du patch change
        aussitot, le moteur recoit la valeur par la file, sans verrou. Un pas
        de LFO (icon::isStep, slice 11.B) passe par la meme porte, comme la
        source et la destination d'une route (icon::isRouteSource,
        icon::isRouteDest, slice 8.H). */
    void setParam (int id, float value);
    /** Table de CC du patch vise (ARBITRAGES.md, slice 29.D). `id` : le rang
        d'une case de page (icon). assignCc pose le reglage dans la premiere
        entree libre et rend son numero de CC ; deja assigne, ou macro et
        niveau de case (CC fixes, 70 a 77 et 80 a 87) : rend le numero sans
        rien changer. releaseCc le retire et rend le numero libere. -1 :
        table pleine, reglage hors table, ou rien a retirer. Une table
        changee marque le patch retouche ; Cmd + S l'ecrit. */
    int assignCc (int id);
    int releaseCc (int id);
    /** Page affichee (SPEC.md, « 8.D : valeurs jouees ») : les 8 reglages dont
        le fil audio publie la valeur apres modulation. */
    void watch (const std::array<int, Live::cases>& ids);
    /** Etat joue, publie par le fil audio a chaque bloc, relu sans verrou. */
    Live live() const noexcept { return liveCell.read(); }
    /** Valeur jouee des macros des deux parties (slice 29) : celle du moteur,
        qu'un CC de jeu peut avoir ecartee de la copie du patch. */
    icon::PerfValues macros() const noexcept { return macroCell.read(); }
    /** Oscilloscope de sortie de la partie visee (ARBITRAGES.md, slice 16.C) :
        une periode, publiee par le fil audio a chaque bloc, relue sans verrou. */
    ScopeFrame scope() const noexcept { return scopeCell.read(); }
    /** Verrous du pad de pas tenu (slice 33.D.2), et le reglage `id` (rang de la
        table des parametres) verrouille a `value` sur les pads tenus. */
    host::seq::LockView stepLocks() const noexcept { return lockCell.read(); }
    void lockHeldSteps (int id, float value) noexcept;
    // Pages TRIG et SETUP du sequenceur (33.C.2) : ce qu'elles montrent, et une case
    // (host::seq::field) tournee de `notches` crans sur la track que mr-brain affiche.
    host::seq::TrigView trigView() const noexcept { return trigCell.read(); }
    void turnTrig (int field, int notches) noexcept;
    /** Vrai : des reglages faits en jeu ne sont pas dans le fichier. */
    bool modified() const noexcept { return modified (focus); }
    bool modified (int part) const noexcept { return parts[index (part)].dirty; }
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
    int activeVoices (int part) const noexcept { return voices[index (part)].load(); }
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

    /** Commandes de la MK2 arrivees par le port depuis le dernier appel
        (ARBITRAGES.md, slice 21.A), dans l'ordre. Fil des messages : la
        fenetre les applique a sa facade. Faux : plus rien a lire. */
    bool takeCommand (host::remote::Command& command) noexcept { return commands.pop (command); }
    /** Patchs demandes par leur nom depuis le port (slice 28.B) : le moteur les joue deja,
        la fenetre les prend ici. Vrai si un patch a ete pris ou refuse ; `error` : le motif
        d'un refus, vide sinon. Fil des messages. */
    bool adoptRemote (juce::String& error);
    /** Nom du patch de chaque partie vers mr-brain (slice 28.C) : envoye quand il change,
        redit toutes les `ticksPerSecond` passes. Fil des messages, a chaque passage du minuteur. */
    void sendPatchNames (int ticksPerSecond);

    /** Etat de la page du sequenceur que mr-brain affiche (slice 33.B), pour ses LED :
        envoye quand il change, redit toutes les `ticksPerSecond` passes. Fil des messages. */
    void sendSeqPage (int ticksPerSecond);
    /** Sauvegarde par pattern (slice 33.F) : etat `SAVED` / `UNSAVED` des sequences et
        pattern en cours vers mr-brain, envoye quand il change, redit toutes les
        `ticksPerSecond` passes. Fil des messages. */
    void sendSeqState (int ticksPerSecond);

    /** Une tranche d'ecran vers mr-brain (slice 21.D), en SysEx sur le port
        de sortie de l'app. Fil des messages. Sans port : rien. */
    void sendScreenChunk (const std::uint8_t* data, int size);

    static juce::File settingsFolder();

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override; // reglages audio et MIDI sauves
    static std::size_t index (int part) noexcept { return part == 1 ? 1u : 0u; }
    juce::String loadPatch (int part, const juce::File& file);
    void push (const host::Event& event) noexcept;
    /** Un evenement de la fenetre, pour la partie visee. */
    void pushFocused (host::Event::Kind kind, int note, float value) noexcept;
    void restoreAudio();

    /** Ce que la fenetre sait d'une partie. */
    struct PartState
    {
        Patch patch = defaultPatch();
        Patch saved = defaultPatch();     // l'etat sauve : le fichier tel que lu ou ecrit (slice 14.D)
        juce::File file;
        bool dirty = false;
        bool busDirty = false;            // le bus de ce patch a ete retouche depuis la lecture du fichier
        std::optional<BusParams> fileBus; // l'objet "bus" du fichier, s'il en a un
        std::optional<BusParams> ownBus;  // le bus que porte ce patch : celui du fichier, puis ses retouches (slice 28.A)
    };

    juce::AudioDeviceManager devices;
    juce::MidiKeyboardState keys;
    std::unique_ptr<juce::MidiInput> virtualIn;
    std::unique_ptr<juce::MidiOutput> virtualOut; // ecrans vers mr-brain (slice 21.D), meme nom

    // Fil des messages seulement.
    std::array<PartState, numParts> parts;
    mutable juce::File folderFor;
    mutable std::filesystem::path folderFound;
    host::Session state; // chemins, canaux, niveaux, panoramiques
    int focus = 0;
    bool secondOn = false;
    /** Ce que loadPatch fait une fois le fichier lu ; `engine` faux : le moteur a deja le patch. */
    void adopt (int part, Patch read, const juce::File& file, bool engine);

    // Slice 28.B : patch demande par son nom. La lecture se fait sur un fil a part (la
    // premiere lecture d'une table de fichier prend jusqu'a 0,25 s), l'echange dans le
    // moteur sur le fil MIDI, a la reception de « applique ».
    struct Wanted
    {
        int serial = 0;        // demande en cours ; une lecture d'une demande plus ancienne est jetee
        bool reading = false;  // lecture en file ou en cours
        bool apply = false;    // « applique » recu avant la fin de la lecture
        std::string name;
        std::optional<Patch> ready;
        juce::File file;
    };
    struct Adopted
    {
        int part = 0;
        std::optional<Patch> patch; // vide : refuse
        juce::File file;
        juce::String error;
    };
    void requestPatch (const host::remote::PatchRequest& request);
    void applyReady (int part); // remoteLock pris
    void readLoop();
    std::mutex remoteLock; // jamais pris par le fil audio
    std::condition_variable remoteWake;
    std::array<Wanted, numParts> wanted;
    struct ReadJob
    {
        int part = 0;
        int serial = 0;
        std::string name; // chaque demande est lue, meme remplacee : sa table de fichier reste en memoire
    };
    std::deque<ReadJob> toRead;
    std::vector<Adopted> adopted;
    juce::File patchRoot; // dossier patches/, d'apres le patch de la partie 1
    bool remoteQuit = false;
    std::array<std::vector<std::uint8_t>, numParts> namesSent; // dernier message de chaque partie (slice 28.C)
    int nameTicks = 0;
    std::vector<std::uint8_t> seqSent; // dernier etat de page envoye (slice 33.B)
    int seqTicks = 0;
    // Sauvegarde par pattern (slice 33.F), sous remoteLock : la banque du projet, lue et
    // ecrite par le fil de lecture.
    void requestSeq (const host::remote::SeqFileRequest& request);
    struct SeqJob
    {
        bool write = false;
        std::filesystem::path file;
        host::seq::Bank bank; // write seulement
    };
    host::seq::Store seqStore;
    std::deque<SeqJob> seqJobs;
    std::filesystem::path seqReading; // lecture en file ou en cours
    std::vector<std::uint8_t> seqStateSent;
    int seqStateTicks = 0;
    std::thread reader;
    // Notes et CC des sequences des tracks de la DT2 (slice 33.G) : depiles du
    // Player et envoyes a leur heure sur le port virtuel, a la milliseconde.
    std::thread relayer;
    std::atomic<bool> relayQuit { false };
    void relayLoop();
    void sendOut (const juce::MidiMessage& message); // tout envoi sur `virtualOut`, un a la fois
    std::mutex outLock;
    /** Partie dont le patch regle le bus (regle du moteur, slice 28.A), -1 : aucune. */
    int busOwner() const;
    /** Les copies des deux parties montrent le bus qui sonne. Verrou swapLock pris par l'appelant. */
    void showBus();
    int factor = 2;
    int heldTestNote = -1; // note d'essai en cours, -1 : aucune
    std::array<int, Live::cases> watched { -1, -1, -1, -1, -1, -1, -1, -1 }; // reglages de la page affichee
    std::atomic<int> lastNote { 48 }; // derniere note jouee, tous fils confondus

    // Partage : `synth` change sous `swapLock`.
    juce::SpinLock swapLock;
    std::unique_ptr<Synth> synth;
    juce::SpinLock pushLock; // plusieurs fils empilent (ports MIDI, fenetre) : un a la fois
    host::EventQueue queue;
    ::host::SpscQueue<host::remote::Command, 256> commands; // des fils MIDI (sous pushLock) au fil des messages

    // Fil audio seulement.
    host::Player player;
    std::vector<float> scratchL, scratchR;
    double lastCallbackMs = 0.0;

    std::atomic<bool> rateIs48k { true };
    std::atomic<std::uint32_t> seqEdits { 0 }; // compte de retouches du sequenceur (slice 33.F)
    std::atomic<int> liveFocus { 0 }; // partie dont le fil audio publie l'etat joue
    std::array<std::atomic<int>, numParts> voices {};
    std::atomic<float> loadMean { 0.0f }, loadPeak { 0.0f };
    std::atomic<float> outputGain { host::gainFactor (host::defaultGainDb) }; // gain de sortie, lineaire
    ::host::StatusCell<Live> liveCell;
    ::host::StatusCell<icon::PerfValues> macroCell;
    ::host::StatusCell<ScopeFrame> scopeCell;
    ::host::StatusCell<host::seq::PageView> seqCell;
    ::host::StatusCell<host::seq::LockView> lockCell;
    ::host::StatusCell<host::seq::TrigView> trigCell;
};

} // namespace misstables
