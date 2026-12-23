#pragma once

#include "engine/Config.h"
#include "engine/Envelope.h"
#include "engine/Matrix.h"
#include "engine/Patch.h"
#include "engine/Wavetable.h"

#include <array>
#include <cstdint>

// Une voix : 4 operateurs a table calcules ensemble, echantillon par
// echantillon ; chaque case de la matrice lit la sortie de l'echantillon
// precedent de son operateur source (SPEC.md, « Calcul de la matrice »).
// Trois types de case : phase, anneau (fondu du direct vers cible x source)
// et sync (a chaque cycle de la source, la phase de la cible est ramenee
// vers zero d'une fraction egale a la profondeur).
namespace misstables
{
    class Voice
    {
    public:
        // Indice de modulation a profondeur 1, en cycles (2 cycles = 12,6 rad).
        static constexpr float maxIndex = 2.0f;

        // Coupure du passe-haut qui retire la tension continue d'un operateur
        // multiplie par lui-meme (anneau sur la diagonale).
        static constexpr double dcCutoff = 20.0;

        void start(int note, float velocity, const Patch& patch, double rate, std::uint64_t age,
                   const Controls& controls = {});
        void release();
        void kill();
        void setPressure(float pressure) { pressure_ = pressure; }

        // Un bloc complet : la modulation avance de n echantillons, les routes
        // donnent les valeurs entendues, la matrice glisse vers la position
        // modulee de cette voix, puis n echantillons s'ajoutent a left et right.
        void process(float* left, float* right, int n, const Patch& patch, const Controls& controls);

        // Ajoute n echantillons dans left et right avec les valeurs deja en
        // place ; la matrice glisse de from a to. Niveaux, panoramiques et gain
        // glissent sur le bloc vers leurs valeurs courantes.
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
            float dcIn = 0.0f; // passe-haut de l'anneau sur la diagonale
            float dcOut = 0.0f;
            float level = 1.0f; // cibles du bloc
            float left = 0.7071f;
            float right = 0.7071f;
            float curLevel = 1.0f; // valeurs a la fin du bloc precedent
            float curLeft = 0.7071f;
            float curRight = 0.7071f;
            float position = 0.0f;
            int mip = 0;
            const Wavetable* table = nullptr;
            Adsr env;
        };

        struct Lfo
        {
            double phase = 0.0;
            double travelled = 0.0; // cycles parcourus depuis la note (ONE, HLF)
            double seconds = 0.0;   // temps depuis la note (fondu)
            float sampled = 0.0f;   // valeur prise a la note (HLD)
            float held = 0.0f; // valeur tenue de la forme random
            std::uint32_t seed = 0x9e3779b9u;
        };

        // Avance les sources de advance echantillons et applique les routes :
        // mod_ recoit les valeurs entendues.
        void modulate(const Patch& patch, const Controls& controls, int advance);
        // Relit les parametres continus dans mod_.
        void update();
        float lfoShape(int l, float phase) const;
        float lfoValue(int l) const;

        std::array<Operator, numOps> ops_;
        std::array<Adsr, numEnvs> envs_;
        std::array<Lfo, numLfos> lfos_;
        std::array<float, param::count> mod_{};
        MatrixState heard_; // matrice de cette voix a la fin du bloc precedent
        float pressure_ = 0.0f;
        float curGain_ = 0.0f;
        Adsr amp_;
        double rate_ = sampleRate;
        float dcCoef_ = 0.0f;
        float gain_ = 0.0f;
        float velocity_ = 0.0f;
        int note_ = -1;
        std::uint64_t age_ = 0;
    };
}
