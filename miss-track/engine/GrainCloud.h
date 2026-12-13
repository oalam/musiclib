#pragma once

#include "engine/Params.h"
#include "engine/SlicePlayer.h"

#include <array>
#include <cstdint>

namespace misstrack
{

/** `GRAIN` (SPEC.md, « Lot 3 », 10.F) : la boucle se dissout en une nappe figee.

    A l'instant ou `GRAIN` quitte 0, le point de la boucle qui joue est retenu. Tant qu'il n'est pas
    revenu a 0, 4 grains qui se recouvrent sont lus autour de ce point : fenetre en cloche, un depart
    tous les quarts de grain, chacun tire au hasard a moins d'un grain du point. La valeur dose le
    fondu, a puissance constante, entre la boucle (`loopGain`) et la nappe. Comme le lecteur de
    tranches, le nuage ne possede pas l'audio : il rend des prises que le moteur lit dans sa voix.
    A 0, il ne rend rien et le gain de la boucle vaut exactement 1. */
class GrainCloud final
{
public:
    static constexpr int voices = 4;
    static constexpr double smoothingSeconds = 0.015; // lissage de la valeur
    static constexpr float level = 0.8f;              // 4 grains sans lien entre eux : puissance de la boucle (0,8^2 x 1,5 = 0,96)
    static constexpr std::uint32_t seed = 0x6c8e9cf5u;

    void prepare (double sampleRate) noexcept;
    /** Nouvelle boucle : le point est relache, les grains s'arretent. */
    void release() noexcept;
    /** Valeurs jouees de `GRAIN` et de `GRAIN2` (de 0 a 1). */
    void set (float amount, float size) noexcept
    {
        target = amount;
        sizeValue = size;
    }

    /** Avance d'un echantillon. `position` : rang que lit le lecteur dans la boucle de `length`
        echantillons. Rend le nombre de prises de la nappe, et dans `loopGain` le gain de la boucle. */
    int next (int position, int length, std::array<SlicePlayer::Tap, voices>& taps, float& loopGain) noexcept;

    bool frozen() const noexcept { return held; }
    /** Point fige, en echantillons de la boucle. */
    int point() const noexcept { return anchor; }

private:
    struct Grain
    {
        int start = 0, at = 0, length = 0; // length 0 : au repos
    };
    static constexpr int tableSize = 256;

    float window (const Grain& g) const noexcept;
    std::uint32_t draw() noexcept;

    double rate = 48000.0;
    float coeff = 1.0f;
    float target = 0.0f, mix = 0.0f, sizeValue = 0.0f;
    bool held = false;
    int anchor = 0;
    int untilNext = 0, nextSlot = 0;
    std::uint32_t state = seed;
    std::array<Grain, voices> grains {};
    std::array<float, tableSize + 1> bell {};
};

} // namespace misstrack
