#pragma once

#include "engine/Block.h"
#include "engine/Config.h"
#include "engine/Filters.h"

#include <array>
#include <cmath>
#include <memory>
#include <vector>

// Resonateur par voix, apres les filtres (SPEC.md, slices 6.D et 6.F.2). La
// queue d'une voix continue de sonner apres la fin de sa note.
namespace misstables
{
    // Un type de resonateur : une classe enfichable de la famille. Une
    // instance par voix, creee au lancement.
    class ResonatorModel
    {
    public:
        struct Setting
        {
            double frequency; // hauteur en cycles par echantillon, a la cadence du bloc
            int factor;       // surechantillonnage du bloc : 1, 2 ou 4
            float structure;  // les quatre reglages de l'emplacement, de 0 a 1
            float brightness;
            float damping;
            float position;
        };

        virtual ~ResonatorModel() = default;
        // Remet l'etat a zero : la queue est coupee.
        virtual void reset() = 0;
        // Fait resonner n echantillons de in (mono) dans left et right.
        virtual void process(const Setting& setting, const float* in, float* left, float* right, int n) = 0;
    };

    struct ResonatorEntry
    {
        BlockInfo info; // libelles : structure, brightness, damping, position
        std::unique_ptr<ResonatorModel> (*make)();
    };

    // La table de la famille (engine/blocks/Resonators.cpp) : resonator.type
    // vaut 0 pour OFF, puis le rang dans la table plus 1.
    const std::vector<ResonatorEntry>& resonatorTable();

    class Resonators
    {
    public:
        // Niveau du son resonne, pose pour qu'une note frappee sorte proche
        // du niveau du son direct.
        static constexpr float wetGain = 1.5f;
        // Ecretage doux du son resonne, par voix (ARBITRAGES.md, slice 14,
        // arbitrage du 2026-12-26) : un son tenu et large nourrit les
        // resonances sans arret et monte de 10 a 20 dB au-dessus du plein
        // niveau. Sous le genou, le son passe tel quel, au bit pres ; au-dessus,
        // il s'arrondit vers le plafond sans jamais l'atteindre.
        static constexpr float clipKnee = 1.0f;    // le plein niveau
        static constexpr float clipCeiling = 2.0f; // +6 dB, par voix, avant le melange
        static float softClip(float x) noexcept
        {
            const float a = x < 0.0f ? -x : x;
            if (!(a > clipKnee)) // sous le genou, ou non numerique : tel quel
                return x;
            const float over = clipKnee + (clipCeiling - clipKnee) * std::tanh((a - clipKnee) / (clipCeiling - clipKnee));
            return x < 0.0f ? -over : over;
        }
        // Sous cette crete sur un bloc, la queue d'une voix au repos s'arrete.
        static constexpr float silence = 1.0e-4f;

        Resonators();
        ~Resonators();
        Resonators(const Resonators&) = delete;
        Resonators& operator=(const Resonators&) = delete;

        // Lit la sortie filtree de chaque voix (VoiceBus::outLeft / outRight),
        // ajoute a left et right le melange direct / resonne. type :
        // resonator.type ; OFF : rien n'est lu ni ajoute, les queues sont
        // coupees. n <= VoiceBus::size.
        void process(const std::array<VoiceBus, numVoices>& buses, int type, double rate, int n, float* left, float* right);
        // Coupe toutes les queues (changement de patch).
        void clear();
        // Voix dont le resonateur sonne encore.
        int ringing() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;
    };
}
