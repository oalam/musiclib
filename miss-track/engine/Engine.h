#pragma once

#include "engine/AudioClock.h"
#include "engine/ClockFollower.h"
#include "engine/LoopFx.h"
#include "engine/Menu.h"
#include "engine/Params.h"
#include "engine/Project.h"
#include "engine/Scenes.h"
#include "engine/GrainCloud.h"
#include "engine/SlicePlayer.h"

#include <array>
#include <cstdint>
#include <vector>

namespace misstrack
{

/** Etat lu par l'ecran. */
struct Status
{
    double bpm = 0.0;          // 0 : pas de tempo
    bool clockRunning = false;
    bool countedFromStart = false;
    int lengthBars = 2;        // longueur de la prochaine capture
    bool loop = false;         // une boucle est figee
    int loopBars = 0;          // longueur de la boucle figee
    bool recapturePending = false;
    int fader = 0;             // 0 = butee A, faderSteps = butee B
    int faderSteps = 16;
    double loopBpm = 0.0;      // tempo de la capture de la boucle figee
    float loopPhase = 0.0f;    // tete de lecture dans la boucle, de 0 a 1
    int overviewGeneration = 0; // change a chaque capture (cf. Engine::overview)
    int barsSinceFade = 0;     // barres de mesure passees depuis le dernier mouvement du fondu
    int program = -1;          // dernier Program Change de la DT2 (banque * 16 + pattern), -1 : inconnu
    ParamValues params {};     // valeurs jouees des 8 parametres d'effet (cf. Params.h)
    menu::View menu {};        // menu ouvert ou non, ligne choisie, reglages (cf. Menu.h)
    std::array<int, 2> scene { -1, -1 }; // rang de la scene en place en A et en B (de 0 a 15), ou -1 : emplacement vide
    std::uint64_t sceneMask = 0;        // bit i : la scene de rang i (de 0 a 63) est utilisee
    int bank = 0;                       // banque courante, de 0 a 7 : le bouton de scene t pose la scene bank * 8 + t
    int heldSide = -1;                  // emplacement tenu : 0 = A, 1 = B, -1 = aucun
    bool heldStart = false;             // scene en B tenue, fader dans la moitie A : les encodeurs reglent le depart (slice 14)
    std::array<unsigned, 2> lockMask {}; // bit i : le parametre i est verrouille dans la scene en A, en B ; A vide : bit i, la scene en B porte un depart (slice 14)
    std::array<ParamValues, 2> locks {}; // valeurs verrouillees, comme `params`
    param::Cases cases = param::defaultCases; // gabarit des 8 encodeurs : celui de la scene tenue, sinon celui du cote B
    int pickCase = -1;                        // case dont on choisit le parametre (A ou B tenu + SHIFT + encodeur), ou -1
    int pickParam = param::none;              // candidat montre dans cette case, range au relachement
    float loopPeak = 0.0f;                    // vu-metre : crete de la boucle apres ses effets, avant le fader (1 = plein niveau)
    float outPeak = 0.0f;                     // vu-metre : crete de la sortie
    int clips = 0;                            // blocs dont la sortie a depasse le plein niveau, depuis `prepare`
    // Vignettes d'effet de la fenetre (SPEC.md, « Slice 11 ») : ce que les valeurs jouees ne disent pas.
    bool audioSync = false;                   // la clock est tiree de l'audio, faute de clock MIDI (SPEC.md, « Slice 12 »)
    double tick = 0.0;                        // position de la clock au dernier bloc, en tics (96 par mesure) ; sans tempo : 0
    double motionTick = 0.0;                  // la meme, comptee depuis l'origine du LFO et du cycle ROLL (la barre qui precede le depart de la butee A)
    std::uint16_t dropHoles = 0;              // DROP : bit i, la double croche i de la mesure est un trou
    float duckGain = 1.0f;                    // DUCK : gain applique a la boucle au dernier bloc (1 : rien n'est efface)
    float chorPhase = 0.0f;                   // CHOR : tour de sa modulation, de 0 a 1 (cf. LoopFx::chorusPhase)
    float noisePos = 0.0f;                    // NOISE : position du souffle a l'instant, retenue par NOISE TIME (cf. LoopFx::noisePosition)
    std::array<std::uint8_t, 16> scatSource { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 }; // SCAT : double croche lue a la place de la i
    std::uint16_t scatFlip = 0;               // SCAT2 : bit i, la double croche i est lue a l'envers
};

/** Moteur de la boite : memoire tournante, capture, boucle, fondu.

    Sans JUCE ni libDaisy, sans allocation apres `prepare`. Toutes les
    methodes hors `prepare` s'appellent du thread audio : l'hote y fait
    entrer la clock et les commandes par une file sans verrou.

    La boucle suit la clock par tranches (SlicePlayer) puis traverse les
    effets (LoopFx) ; le direct ne passe par aucun traitement. */
class Engine final
{
public:
    static constexpr int faderSteps = 16;        // crans de l'encodeur maitre pour la course (question 18)
    static constexpr int barsInMemory = 5;       // 4 mesures capturees + la mesure en cours
    static constexpr double meterFallSeconds = 0.3; // retombee du vu-metre
    static constexpr double spliceSeconds = 0.005; // fondu du point de bouclage et des remplacements
    static constexpr double gainSeconds = 0.010;   // lissage du fondu entre deux crans
    static constexpr int overviewBins = 320;       // apercu de la boucle pour la fenetre du prototype
    static constexpr double longPressSeconds = 0.6; // appui long sur SELECT : referme le menu
    static constexpr int pickSteps = 64;             // pas bruts par cran du choix d'un parametre : 16 crans par tour
    static constexpr double midiClockTimeoutSeconds = 2.0; // sans message de clock MIDI pendant ce temps, l'audio donne la clock
    static constexpr int audioTicksPerBlock = 8;            // tics de l'audio donnes par bloc : le rattrapage de l'accroche s'etale
    static constexpr double sceneGlideSeconds = 0.016; // glissement des parametres entre deux crans du fondu (50 ms pour 95 %)

    /** Hors thread audio. `slowestBpm` dimensionne la memoire tournante. */
    void prepare (double sampleRate, double slowestBpm = 120.0);

    void clockStart() noexcept;
    void clockStop() noexcept;
    void clockContinue() noexcept;
    /** `samplePos` : instant du tic dans le temps du moteur (cf. `now`). */
    void clockTick (double samplePos) noexcept;

    /** Program Change de la DT2 : le pattern en cours, pour l'affichage seulement. */
    void programChange (int number) noexcept { program = number; }

    /** Control Change de la table (Messages.h). SHIFT, crans et butees sont interpretes ici. */
    void control (int controller, int value) noexcept;

    /** Les sorties peuvent etre les entrees (traitement en place). */
    void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples) noexcept;

    /** Echantillons traites depuis `prepare` : l'instant du debut du prochain bloc. */
    std::int64_t now() const noexcept { return written; }

    /** Demande du menu `PROJECT` en attente, rendue une seule fois. */
    ProjectRequest takeProjectRequest() noexcept;
    /** Instantane du projet en memoire, pour `SAVE`. */
    ProjectData project() const noexcept;
    /** Remplace scenes, reglages `FX` et valeurs courantes ; le fondu, la boucle
        et la clock ne bougent pas. `number` devient le projet vise au menu. */
    void loadProject (const ProjectData& data, int number) noexcept;

    Status status() const noexcept;
    /** Cretes de la boucle figee, `overviewBins` cases. Ecrit a la capture, sur le thread audio. */
    const std::array<float, overviewBins>& overview() const noexcept { return peaks; }
    const ClockFollower& clockFollower() const noexcept { return clock; }

    /** Au lancement : la scene 01 en B, A vide (SPEC.md, « Slice 10 », revise le 2026-12-10). */
    Engine() noexcept { scenes.place (Scenes::b, 0); }

private:
    struct Voice
    {
        std::vector<float> left, right;
        int length = 0;
        SlicePlayer player;
        GrainCloud cloud; // GRAIN : la nappe figee, lue dans la meme voix
        bool active = false;
    };

    void moveFader (int steps) noexcept;
    void turnEncoder (int position, int steps) noexcept;
    void pressCapture() noexcept;
    void pressSelect (bool down) noexcept;
    void applySettings() noexcept;
    void holdSide (int side, bool down) noexcept;
    /** Scene en B tenue, emplacement A vide, fader dans la moitie A de sa course (crans 0 a 7) :
        le geste vise le depart du verrou, pas son arrivee (SPEC.md, « Slice 14 »). */
    bool editsStart() const noexcept { return heldSide == Scenes::b && scenes.empty (Scenes::a) && 2 * fader < faderSteps; }
    /** Bouton de scene `type` (SPEC.md, « Slice 13 ») : pose la scene de la banque courante en B et
        tient B. `reclic` : l'appui en cours a commence sur la scene deja en place et rien d'autre
        n'est arrive depuis ; son relachement passe alors a la variation suivante. */
    void pressScene (int type, bool down, bool reclic) noexcept;
    /** Bouton de banque : la banque courante change, et la scene en place en B laisse la place a
        celle du meme type dans cette banque. */
    void selectBank (int newBank) noexcept;
    /** Banque suivante qui porte une variation utilisee de ce type, posee en B ; aucune autre : rien. */
    void nextVariation (int type) noexcept;
    /** Choix du parametre d'une case (SPEC.md, « Slice 10 », 10.B) : defilement, puis rangement au relachement. */
    void turnPick (int position, int steps) noexcept;
    void commitPick() noexcept;
    /** Nouveau motif de `SCAT` (SPEC.md, « Slice 10 », 10.E), donne aux deux voix. */
    void reseedScatter() noexcept;
    /** Motifs retires ensemble : scene chargee dans un emplacement, projet charge. */
    void reseedPatterns() noexcept;
    /** Valeurs jouees : scenes en A et en B interpolees a la position lissee du fader,
        chaque cote deplace d'abord par son LFO (SPEC.md, « Slice 10 », 10.H). */
    void refreshParams() noexcept;
    /** Fige les `bars` mesures qui s'achevent a la barre `barPos`. */
    bool capture (std::int64_t barPos) noexcept;
    void release() noexcept;
    void render (Voice& v, float gain, float& l, float& r) noexcept;

    ClockFollower clock;
    // Sans clock MIDI, la clock est tiree de l'audio (SPEC.md, « Slice 12 »).
    AudioClock audioClock;
    std::int64_t lastMidiClock = -1; // instant du dernier message de clock MIDI, -1 : aucun
    bool audioSync = false;          // la clock en cours vient de l'audio
    void midiClockSeen() noexcept;
    void startClock() noexcept;
    void advanceClock (double samplePos) noexcept;
    void followAudio (const float* inL, const float* inR, int numSamples) noexcept;
    double rate = 48000.0;

    std::vector<float> ringL, ringR;
    std::int64_t written = 0;

    std::array<Voice, 2> voices;
    int current = 0;
    int splice = 0;        // longueur des fondus courts, en echantillons
    int switchLeft = 0;    // echantillons restants du fondu entre l'ancienne voix et la nouvelle

    bool hasLoop = false;
    int loopBars = 0;
    double loopBpm = 0.0;
    bool recapturePending = false;
    std::array<float, overviewBins> peaks {};
    int overviewGeneration = 0;
    int barsSinceFade = 0;
    int program = -1;

    int lengthIndex = 1;   // dans {1, 2, 4}
    int fader = 0;
    bool shiftHeld = false;
    bool clearHeld = false;
    bool clearUsed = false; // ERASE tenu a deja servi (encodeur, reset) : son relachement ne libere rien
    int clearSide = -1;     // emplacement tenu a l'appui d'ERASE, ou -1

    Menu menu;
    ProjectRequest projectRequest;
    bool selectHeld = false;        // poussoir de SELECT tenu : valide au relachement, sauf appui long
    std::int64_t selectSince = 0;
    std::int64_t longPress = 0;     // en echantillons

    std::array<int, param::count> rawParams {}; // valeurs courantes, en pas bruts, de 0 a param::course
    std::array<float, param::count> playedRaw {}; // valeurs jouees, apres les scenes
    std::array<float, param::count> steadyRaw {}; // les memes sans la modulation du LFO : le depart d'un premier verrou
    bool lfoOn = false;      // un LFO a une cible et une profondeur : les valeurs jouees se recalculent a chaque bloc
    float meterLoop = 0.0f, meterOut = 0.0f;
    int clips = 0;
    double blockTick = 0.0;  // position de la clock au debut du bloc, en tics
    std::int64_t motionOrigin = 0; // tic d'origine du LFO et du cycle ROLL : la barre qui precede le depart de la butee A ; 0 : le Start
    void setMotionOrigin (std::int64_t tick) noexcept;
    Scenes scenes;
    std::array<bool, 2> sideHeld {};
    int heldSide = -1;       // le dernier enfonce de A et B, tant qu'il est tenu
    int pickCase = -1;       // case en cours de choix, ou -1
    int pickSide = Scenes::b; // emplacement dont le gabarit recoit le choix
    int pickParam = param::none;
    int bank = 0;            // banque courante (slice 13), qui reste jusqu'au prochain bouton de banque ou reclic
    bool buttonBHeld = false; // le bouton B lui-meme (CC 28) : lui seul donne le parcours des scenes a l'encodeur maitre
    unsigned sceneHeld = 0;  // bit t : le bouton de scene t est tenu ; il tient B
    int reclicType = -1;     // bouton de scene enfonce sur la scene deja en place, tant que rien d'autre n'arrive
    int pickAnchor = param::none; // case vide : parametre de la case remplie la plus proche avant elle, d'ou part la liste
    int pickTravel = 0;      // pas bruts depuis le dernier cran
    float scenePos = 0.0f;   // position du fader vue par les parametres, lissee, de 0 a 1
    LoopFx fx;
    SlicePlayer::Scatter scatterPattern;      // motif de SCAT en place, garde pour `status`
    std::uint32_t scatterState = 0x5ca77e41u; // xorshift du motif de SCAT : meme suite a chaque lancement

    float gainA = 1.0f, gainB = 0.0f;
    float targetA = 1.0f, targetB = 0.0f;
    float gainCoeff = 0.0f;
};

} // namespace misstrack
