#pragma once

#include "engine/Config.h"
#include "engine/Decimator.h"
#include "engine/Patch.h"
#include "engine/Voice.h"

#include <array>
#include <cstdint>

// Le moteur de la slice 1.A : une partie, un reservoir de 16 voix, sans
// filtres ni effets. Sans JUCE ni acces au materiel.
namespace misstables
{
    class Synth
    {
    public:
        // Marge de sortie : 16 voix a plein niveau ne doivent pas ecreter d'office.
        static constexpr float headroom = 0.25f;

        // oversampling : 1, 2 ou 4 (toute autre valeur vaut 1).
        explicit Synth(int oversampling = 1);

        void loadPatch(const Patch& patch);

        // Valeur bornee a la plage du parametre ; indice hors table : sans effet.
        void setParam(int id, float value);
        float param(int id) const;

        // velocity de 0 a 1. Reservoir plein : la voix relachee la plus ancienne
        // cede, sinon la plus ancienne tenue.
        void noteOn(int note, float velocity);
        void noteOff(int note);
        void allNotesOff();

        // frames <= blockSize (borne sinon). Ecrit left et right.
        void process(float* left, float* right, int frames);

        int activeVoices() const;
        int oversampling() const { return factor_; }

    private:
        int factor_;
        double rate_;
        Patch patch_;
        MatrixState heard_; // matrice a la fin du bloc precedent
        std::array<Voice, numVoices> voices_;
        std::uint64_t clock_ = 0;
        Decimator left_;
        Decimator right_;
        std::array<float, blockSize * maxOversampling> bufferLeft_{};
        std::array<float, blockSize * maxOversampling> bufferRight_{};
    };
}
