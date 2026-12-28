#pragma once

#include "engine/Params.h"

#include "fx/Delay.h"
#include "fx/Dist.h"
#include "fx/Reverb.h"
#include "fx/Svf.h"

#include <array>
#include <string_view>
#include <vector>

// Bus d'effets commun (SPEC.md, « Slice 7 : effets », 7.C) : un delay et une
// reverbe, nourris par les envois DLY et REV des cases de la partie. Les
// reglages bus.* sont ceux du moteur, pas du patch : un patch peut les poser
// par son objet "bus" en attendant le projet.
namespace misstables
{
    namespace bus
    {
        enum Param { delayTime, delayFeedback, delayRise, lowCut, reverbTime, drive, count };

        // bus.delay.time : crans en tics de clock MIDI (24 par noire), ceux du
        // menu FX de miss-track : 1/16, 1/8, 3/16, 1/4.
        inline constexpr std::array<int, 4> delayTicks{6, 12, 18, 24};
    }

    using BusParams = std::array<float, bus::count>;

    // Les reglages du bus, dans l'ordre de bus::Param ; noms sans « bus. »
    // (delay.time, delay.feedback, delay.rise, lowcut, reverb.time, drive).
    const std::vector<ParamInfo>& busTable();
    BusParams defaultBus();
    // Indice d'un reglage par son nom, -1 s'il n'existe pas.
    int findBusParam(std::string_view name);

    class FxBus
    {
    public:
        static constexpr int controlInterval = 16; // echantillons entre deux lectures des reglages
        static constexpr float silence = 1.0e-5f;  // queue sous -100 dBFS et envoi ferme : le bus s'eteint
        static constexpr double reverbGlideSeconds = 0.05; // la duree de la reverbe rejoint son reglage en 50 ms environ

        // Hors fil audio : alloue les lignes a retard. Remet tout a zero.
        void prepare(double rate);

        // left / right : la partie apres ses inserts et GAIN ; le retour du
        // delay et de la reverbe s'y ajoute. delaySend / reverbSend : niveau
        // des envois, par echantillon. Envois a zero et queues eteintes, le
        // signal sort intact, echantillon par echantillon. Overdrive du bus
        // (ARBITRAGES.md, slice 22.A) : la somme, echos et reverbe compris,
        // passe par la saturation OVDR quand bus.drive n'est pas a zero ; a
        // zero elle est hors circuit et rien ne change.
        void process(float* left, float* right, const float* delaySend, const float* reverbSend, int frames,
                     const BusParams& params, double tempo);

        // Vrai tant que le delay ou la reverbe sonne.
        bool ringing() const { return delayOn_ || reverb_.on(); }

    private:
        void update(const BusParams& params, double tempo);

        double rate_ = 48000.0;
        int countdown_ = 0;
        float reverbGlide_ = 1.0f;
        fx::Delay delay_;
        fx::Reverb reverb_;
        fx::Dist drive_; // overdrive de la somme, type OVDR, melange a 1
        float driveSet_ = 0.0f;
        std::array<fx::Svf, 3> lowCut_; // entree du delay (gauche, droite), envoi a la reverbe
        double lowCutHz_ = 0.0;
        double length_ = 0.0;       // temps du delay, en echantillons
        float feedback_ = 0.5f;
        int rise_ = 0;
        float reverbSeconds_ = static_cast<float>(fx::Reverb::defaultSeconds);
        bool delayOn_ = false;
        float delayLevel_ = 0.0f;   // crete recente de l'entree et du retour du delay
    };
}
