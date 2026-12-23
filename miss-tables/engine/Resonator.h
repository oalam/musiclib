#pragma once

#include "engine/Config.h"
#include "engine/Filters.h"

#include <array>
#include <memory>

// Resonateur par voix, apres les filtres (SPEC.md, slice 6.D) : le resonateur
// modal de Rings (Mutable Instruments, licence MIT, third_party/mutable),
// repris tel quel. 64 passe-bandes accordes sur la note font sonner la voix
// comme une corde, une barre ou une plaque. La queue d'une voix continue de
// sonner apres la fin de sa note.
namespace misstables
{
    class Resonators
    {
    public:
        // Niveau du son resonne, pose pour qu'une note frappee sorte proche
        // du niveau du son direct.
        static constexpr float wetGain = 1.5f;
        // Sous cette crete sur un bloc, la queue d'une voix au repos s'arrete.
        static constexpr float silence = 1.0e-4f;

        Resonators();
        ~Resonators();
        Resonators(const Resonators&) = delete;
        Resonators& operator=(const Resonators&) = delete;

        // Lit la sortie filtree de chaque voix (VoiceBus::outLeft / outRight),
        // ajoute a left et right le melange direct / resonne. on faux : rien
        // n'est lu ni ajoute, les queues sont coupees. n <= VoiceBus::size.
        void process(const std::array<VoiceBus, numVoices>& buses, bool on, double rate, int n, float* left, float* right);
        // Coupe toutes les queues (changement de patch).
        void clear();
        // Voix dont le resonateur sonne encore.
        int ringing() const;

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;
    };
}
