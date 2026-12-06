#pragma once

#include "engine/SampleData.h"

#include <array>
#include <atomic>

namespace mrsoundz
{

/** Voix de lecture d'un sample a la fois.

    `play` et `stop` viennent du thread message, `render` du thread audio.
    Le passage se fait par echange atomique de pointeur : le thread audio
    n'alloue pas, ne libere pas et ne prend aucun verrou. Les voix terminees
    repartent vers le thread message par une file sans verrou
    (`collectGarbage`).

    Un nouveau sample coupe le precedent avec un fondu court, pour eviter le
    clic. En boucle (`setLoopPeriod`), le sample est relance depuis son point
    de depart a chaque periode, a l'echantillon pres et sans etirement : trop
    long il est coupe, trop court il laisse du silence. Si la frequence du fichier differe de celle de la sortie, la lecture
    est reechantillonnee (interpolation de Hermite a 4 points). */
class SamplePlayer final
{
public:
    SamplePlayer() = default;
    ~SamplePlayer();

    /** Hors thread audio, avant le premier `render`. */
    void prepare (double outputSampleRate) noexcept;

    /** Thread message. Lance `sample` depuis `startSeconds`. */
    void play (SampleData::Ptr sample, double startSeconds = 0.0);

    /** Thread message. Arrete avec un fondu court. */
    void stop();

    /** Periode de redeclenchement en secondes ; 0 : pas de boucle. */
    void setLoopPeriod (double seconds) noexcept { loopPeriod.store (juce::jmax (0.0, seconds)); }
    double loopPeriodSeconds() const noexcept { return loopPeriod.load(); }

    /** Thread audio. Ajoute la lecture a `out`. */
    void render (juce::AudioBuffer<float>& out) noexcept;

    bool isPlaying() const noexcept { return playing.load (std::memory_order_relaxed); }

    /** Position dans le sample en cours, en secondes du fichier. */
    double positionSeconds() const noexcept { return position.load (std::memory_order_relaxed); }

    /** Thread message. Libere les voix rendues par le thread audio. */
    void collectGarbage();

    /** Duree du fondu de coupure, en echantillons de sortie. */
    static constexpr int fadeLength = 128;

private:
    struct Voice
    {
        ~Voice() { delete spare; }

        SampleData::Ptr sample;   // nul : ordre d'arret
        double startFrames = 0.0;
        double positionFrames = 0.0;
        Voice* spare = nullptr;   // voix de reserve pour le redeclenchement, allouee avec l'ordre
    };

    bool renderVoice (Voice&, juce::AudioBuffer<float>& out, int offset, int numFrames,
                      float gain, float gainStep, int& fadeLeft) noexcept;
    void renderSegment (juce::AudioBuffer<float>& out, int offset, int numFrames, bool looping) noexcept;
    void retrigger() noexcept;
    void retire (Voice*) noexcept;
    void post (Voice*);

    std::atomic<Voice*> pending { nullptr };
    Voice* active = nullptr;     // thread audio seulement
    Voice* fading = nullptr;     // thread audio seulement
    Voice* twin = nullptr;       // thread audio seulement : voix libre pour le prochain redeclenchement
    int fadeLeft = 0;
    double elapsed = 0.0;        // echantillons de sortie depuis le dernier declenchement

    static constexpr int garbageSize = 64;
    juce::AbstractFifo garbageFifo { garbageSize };
    std::array<Voice*, garbageSize> garbage {};

    std::atomic<double> outputRate { 48000.0 };
    std::atomic<double> loopPeriod { 0.0 };
    std::atomic<bool> playing { false };
    std::atomic<double> position { 0.0 };

    JUCE_DECLARE_NON_COPYABLE (SamplePlayer)
};

} // namespace mrsoundz
