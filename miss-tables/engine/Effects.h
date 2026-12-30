#pragma once

#include "engine/Block.h"
#include "engine/Params.h"

#include "fx/Clip.h"
#include "fx/Comb.h"
#include "fx/Dist.h"
#include "fx/DjFilter.h"
#include "fx/Eq.h"
#include "fx/Flanger.h"
#include "fx/Gate.h"
#include "fx/Lfo.h"
#include "fx/Lofi.h"
#include "fx/Noise.h"
#include "fx/Svf.h"

#include <array>
#include <vector>

// Effets d'une partie (SPEC.md, « Slice 7 : effets », 7.B) : 8 cases, une
// case = un effet (fxN.type) et son niveau (fxN.value) ; ses autres reglages
// sont hors case (ARBITRAGES.md, slice 26). Les classes viennent de libs/fx.
namespace misstables
{
    struct EffectEntry
    {
        BlockInfo info;      // libelle : value
        bool bipolar;        // value de -1 a 1 ; sinon de 0 a 1 (negatif : 0)
    };

    // La table de la famille (engine/blocks/Effects.cpp) : fxN.type vaut 0
    // pour OFF, puis le rang dans la table plus 1.
    const std::vector<EffectEntry>& effectTable();

    class PartFx
    {
    public:
        static constexpr int controlInterval = 16;      // echantillons entre deux calculs des coefficients
        static constexpr double smoothingSeconds = 0.015; // lissage des valeurs, comme LoopFx de miss-track
        static constexpr double gainDb = 12.0;           // GAIN : de -12 a +12 dB

        // Hors fil audio : alloue les lignes a retard. Remet tout a zero.
        void prepare(double rate);

        // Traite la somme de la partie, a la cadence de sortie. Toutes cases
        // a OFF, le signal sort intact, echantillon par echantillon.
        // delaySend / reverbSend (nuls : ignores) recoivent le niveau des
        // envois DLY et REV, par echantillon, pour le bus (slice 7.C) ;
        // chorusSend de meme pour la case CHOR, envoi au chorus commun du bus
        // depuis la slice 26.G (ce n'est plus un insert).
        // tick : position de la clock au premier echantillon, en tics (24 par
        // noire) ; ticksPerSample : son avancee par echantillon. GATE, DROP et
        // FLNG s'y calent (slice 7.D) ; a 0, pas de tempo : ils sont hors
        // circuit, la case LFO aussi (slice 7.E).
        // shift (nul : ignore) : ce que les routes ajoutent a la valeur de
        // chaque case (slice 7.E), avant la borne de la valeur.
        void process(float* left, float* right, int frames, const std::array<float, param::count>& params,
                     float* delaySend = nullptr, float* reverbSend = nullptr, double tick = 0.0, double ticksPerSample = 0.0,
                     const std::array<float, efx::cases>* shift = nullptr, float* chorusSend = nullptr);

        // Valeur jouee a l'instant du parametre d'effet type (lissee).
        float value(int type) const { return values_[static_cast<std::size_t>(type)]; }

    private:
        void update(const std::array<float, param::count>& params, bool timed, double tick, const std::array<float, efx::cases>* shift);
        void distFilter(float& left, float& right);

        float smoothing_ = 1.0f;
        int countdown_ = 0;
        std::array<float, efx::typeCount> targets_{};
        std::array<float, efx::typeCount> values_{};
        std::array<int, efx::cases> order_{}; // effet de chaque case, efx::off si elle est libre ou en double
        fx::DjFilter filter_;
        fx::Kill kill_;
        fx::Lofi lofi_;
        fx::Comb comb_;
        fx::Noise noise_;
        // Cales sur la clock (slice 7.D).
        fx::Gate gate_;
        fx::Drop drop_;
        fx::Flanger flanger_;
        // DIST et son filtre 12 dB, place avant ou apres la forme (slice 7.F.2).
        fx::Dist dist_;
        std::array<fx::Svf, 2> distSvf_;
        double rate_ = 48000.0;
        int distPlace_ = efx::filterOff;
        int distShape_ = efx::shapeLow;
        std::array<float, 4> distSet_{0.0f, 0.0f, 1.0f, 0.0f}; // drive, type, melange, biais du dernier reglage
        // CLIP et EQ (slice 31).
        fx::Clip clip_;
        fx::Eq eq_;
        bool gainOn_ = false;
        float gain_ = 1.0f;
    };
}
