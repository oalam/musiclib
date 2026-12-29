#pragma once

#include "fx/Svf.h"

#include <algorithm>
#include <cmath>

// Filtre pied / largeur (ARBITRAGES.md, « Slice 24 ») : un passe-haut au pied
// puis un passe-bas WDTH octaves plus haut, 12 dB par octave de chaque cote,
// sans resonance. Partage par la voix (filter.base, filter.width) et par la
// machine FM DRUM (bruit et transitoire).
namespace misstables
{
    class BaseWidth
    {
    public:
        // Pied : 20 Hz x 1000^base, plafonne a 18 kHz.
        static float baseHz(float base) { return std::min(20.0f * std::pow(1000.0f, base), 18000.0f); }
        // Haut de bande : width x 10 octaves au-dessus du pied, plafonne a 20 kHz.
        static float topHz(float baseHz, float width) { return std::min(baseHz * std::exp2(10.0f * width), 20000.0f); }
        // Etat neutre : le filtre n'a pas a etre calcule.
        static bool neutral(float base, float width) { return base <= 0.0f && width >= 1.0f; }

        void reset()
        {
            hp_.reset();
            lp_.reset();
        }

        // Oublie les coefficients : le prochain set les refait.
        void forget() { baseHz_ = topHz_ = -1.0f; }

        // base et width de 0 a 1 ; les coefficients ne sont refaits que si la
        // bande a bouge.
        void set(float base, float width, double rate)
        {
            const float low = baseHz(base);
            const float top = topHz(low, width);
            if (std::abs(low - baseHz_) > 0.0f || std::abs(top - topHz_) > 0.0f) // la bande a bouge
            {
                hp_.set(static_cast<double>(low), 0.707, rate);
                lp_.set(static_cast<double>(top), 0.707, rate);
                baseHz_ = low;
                topHz_ = top;
            }
        }

        float process(float x) { return lp_.lowPass(hp_.highPass(x)); }

    private:
        fx::Svf hp_, lp_;
        float baseHz_ = -1.0f, topHz_ = -1.0f;
    };
}
