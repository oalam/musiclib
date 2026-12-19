#pragma once

#include <array>
#include <cstdint>

namespace misstrack
{

/** Clock tiree de l'audio : tempo, temps et barre de mesure devines sur
    l'entree, quand aucune clock MIDI n'arrive (SPEC.md, « Slice 12 »).

    Fait pour des morceaux finis a tempo fixe (un lecteur du Mac route dans
    BlackHole), entre `minBpm` et `maxBpm` : une octave, donc une seule
    lecture possible d'un tempo, ni double ni moitie.

    L'entree est reduite a une courbe d'attaques (hausse de l'energie, par pas
    de 2 ms). Sur ses 7 dernieres secondes, a la suite : la periode du temps
    (autocorrelation, affinee sur 4 temps), la place des temps (courbe repliee
    sur la periode), le temps le plus fort des 4 (le « 1 », devine). Le calcul
    est etale sur les pas, sans allocation, pour le fil audio.

    Une fois accroche, la grille continue seule (un passage sans kick ne la
    perd pas) et se corrige doucement ; un autre tempo ou une autre place des
    temps, tenus environ 3 s, la font repartir (`takeStart`).

    Les tics sortent a 24 par noire, dates en echantillons, pour
    `ClockFollower`. A l'accroche, ils repartent de la premiere barre de la
    fenetre d'ecoute : des tics dates dans le passe, pour capturer aussitot. */
class AudioClock final
{
public:
    static constexpr double minBpm = 100.0;
    static constexpr double maxBpm = 200.0; // exclu
    static constexpr int ticksPerBeat = 24;

    void prepare (double sampleRate) noexcept;
    /** Oublie tout : la clock MIDI a repris la main. */
    void reset() noexcept;
    bool idle() const noexcept { return hops == 0 && inHop == 0 && ! isLocked; }

    /** `startPos` : rang du premier echantillon du bloc dans le temps du moteur. */
    void process (const float* left, const float* right, int numSamples, std::int64_t startPos) noexcept;

    bool locked() const noexcept { return isLocked; }
    double bpm() const noexcept;

    /** Vrai une fois apres chaque accroche : le prochain tic est une barre de mesure. */
    bool takeStart() noexcept;
    /** Sort le prochain tic s'il tombe avant `before` (en echantillons). */
    bool nextTick (double before, double& time) noexcept;

private:
    static constexpr int ringSize = 4096;  // pas de la courbe gardes
    static constexpr int windowMax = 3500; // 7 s
    static constexpr int windowMin = 2000; // 4 s avant la premiere mesure
    static constexpr int maxLags = 512;
    static constexpr int bins = 256;

    struct Fit
    {
        double period = 0.0;   // pas par temps
        double beat = 0.0;     // un temps, pres du milieu de la fenetre, en pas
        double downbeat = 0.0; // premiere barre devinee de la fenetre, en pas
    };

    void finishHop() noexcept;
    void beginAnalysis() noexcept;
    void stepAnalysis() noexcept;
    double correlation (int lag) const noexcept;
    float at (int j) const noexcept { return ring[(std::size_t) ((first + j) & (ringSize - 1))]; }
    bool foldPhase (Fit& fit) const noexcept;
    void conclude (bool confident, const Fit& fit) noexcept;
    bool agree (const Fit& a, const Fit& b) const noexcept;
    void lock (const Fit& fit) noexcept;
    double toSamples (double hop) const noexcept { return (double) base + hop * hop_; }

    double rate = 48000.0;
    int hop_ = 96;          // echantillons par pas
    float lowCoeff = 0.0f;  // passe-bas du grave, pour le kick
    int lagMin = 150, lagMax = 300;

    std::int64_t base = 0;  // rang du premier echantillon ecoute
    float low = 0.0f, low2 = 0.0f;
    double sumLow = 0.0, sumFull = 0.0;
    int inHop = 0;
    float lastLow = 0.0f, lastFull = 0.0f;
    std::array<float, ringSize> ring {};
    std::array<float, ringSize> kick {}; // hausse du grave seul, par pas : la place des temps
    std::array<float, ringSize> loud {}; // puissance de la bande entiere, par pas : pour deviner le « 1 »
    std::int64_t hops = 0;

    // Mesure en cours, etalee sur les pas.
    int stage = 0;          // 0 : rien ; 1 : periode ; 2 : periode sur 4 temps ; 3 : place des temps
    std::int64_t first = 0; // premier pas de la fenetre
    int length = 0;
    float mean = 0.0f;
    double power = 0.0;
    int lag = 0, lagEnd = 0, lagOrigin = 0;
    std::array<double, maxLags> corr {};
    double coarse = 0.0;

    bool havePrevious = false;
    Fit previous;
    int disagreements = 0;
    int agreements = 0; // mesures de suite qui s'accordent, avant l'accroche

    bool isLocked = false;
    bool startPending = false;
    double beatSamples = 0.0; // echantillons par temps
    double next = 0.0;        // instant du prochain tic
    std::int64_t ticksOut = 0;
};

} // namespace misstrack
