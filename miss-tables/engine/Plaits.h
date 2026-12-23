#pragma once

#include "engine/Config.h"
#include "engine/Filters.h"

#include <array>
#include <memory>

// Source Plaits par voix (SPEC.md, slice 6.E) : 8 modeles d'oscillateur du
// module Plaits (Mutable Instruments, licence MIT, third_party/mutable), repris
// tels quels. La source s'ajoute aux operateurs a l'entree du filtre 1. Elle
// est calculee par bloc a 48 kHz, puis ramenee a la cadence du moteur : elle
// ne module pas les operateurs et n'est pas modulee par eux.
namespace misstables
{
    class PlaitsBank
    {
    public:
        // Tranche de calcul d'un moteur, en echantillons a 48 kHz (24 au plus dans Plaits).
        static constexpr int chunk = 16;

        PlaitsBank();
        ~PlaitsBank();
        PlaitsBank(const PlaitsBank&) = delete;
        PlaitsBank& operator=(const PlaitsBank&) = delete;

        // Ajoute la source de chaque voix active a l'entree de son filtre 1
        // (VoiceBus::left[0] / right[0]). n echantillons a la cadence du
        // moteur, factor = suréchantillonnage (n multiple de factor).
        void process(std::array<VoiceBus, numVoices>& buses, int n, int factor);

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;
    };
}
