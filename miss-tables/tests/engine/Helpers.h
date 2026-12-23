#pragma once

#include "engine/Synth.h"

#include <array>
#include <cmath>
#include <vector>

// Outils communs aux tests du moteur.
namespace testing
{
    // Fait tourner le synthe et rend le canal gauche.
    inline std::vector<float> run(misstables::Synth& synth, int blocks)
    {
        std::vector<float> out;
        std::array<float, misstables::blockSize> l{};
        std::array<float, misstables::blockSize> r{};
        for (int b = 0; b < blocks; ++b)
        {
            synth.process(l.data(), r.data(), misstables::blockSize);
            out.insert(out.end(), l.begin(), l.end());
        }
        return out;
    }

    inline float rms(const std::vector<float>& x, std::size_t from = 0)
    {
        double sum = 0.0;
        for (std::size_t i = from; i < x.size(); ++i)
            sum += static_cast<double>(x[i]) * static_cast<double>(x[i]);
        return static_cast<float>(std::sqrt(sum / static_cast<double>(x.size() - from)));
    }

    // Amplitude d'une frequence dans x (correlation avec sinus et cosinus).
    inline float tone(const std::vector<float>& x, double frequency, double rate, std::size_t from = 0)
    {
        double s = 0.0;
        double c = 0.0;
        for (std::size_t i = from; i < x.size(); ++i)
        {
            const double w = 2.0 * 3.14159265358979323846 * frequency * static_cast<double>(i) / rate;
            s += static_cast<double>(x[i]) * std::sin(w);
            c += static_cast<double>(x[i]) * std::cos(w);
        }
        return static_cast<float>(2.0 * std::sqrt(s * s + c * c) / static_cast<double>(x.size() - from));
    }

    // Patch a un seul operateur entendu (sinus), les autres a niveau de sortie nul.
    inline misstables::Patch singleSine()
    {
        misstables::Patch p = misstables::defaultPatch();
        p.matrices.slots[0].state.out = {1.0f, 0.0f, 0.0f, 0.0f};
        return p;
    }
}
