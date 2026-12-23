#pragma once

#include "engine/Config.h"
#include "engine/Envelope.h"
#include "engine/Matrix.h"
#include "engine/Wavetable.h"

#include <array>
#include <cstdint>

// Une voix : 4 operateurs a table calcules ensemble, echantillon par
// echantillon ; chaque case de la matrice lit la sortie de l'echantillon
// precedent de son operateur source (SPEC.md, « Calcul de la matrice »).
namespace misstables
{
    class Voice
    {
    public:
        // Indice de modulation a profondeur 1, en cycles (2 cycles = 12,6 rad).
        static constexpr float maxIndex = 2.0f;

        // params : la table des valeurs du patch (param::count valeurs).
        void start(int note, float velocity, const float* params, double rate, std::uint64_t age);
        void release();
        void kill();

        // Relit les parametres continus, une fois par bloc.
        void update(const float* params);

        // Ajoute n echantillons dans left et right ; la matrice glisse de from a to.
        void render(float* left, float* right, int n, const MatrixState& from, const MatrixState& to);

        bool active() const { return !amp_.idle(); }
        bool held() const { return active() && !amp_.releasing(); }
        int note() const { return note_; }
        std::uint64_t age() const { return age_; }

    private:
        struct Operator
        {
            double phase = 0.0;
            double step = 0.0;
            float last = 0.0f;
            float before = 0.0f;
            float level = 1.0f;
            float left = 0.7071f;
            float right = 0.7071f;
            float position = 0.0f;
            int mip = 0;
            const Wavetable* table = nullptr;
            Adsr env;
        };

        std::array<Operator, numOps> ops_;
        Adsr amp_;
        double rate_ = sampleRate;
        float gain_ = 0.0f;
        float velocity_ = 0.0f;
        int note_ = -1;
        std::uint64_t age_ = 0;
    };
}
