#pragma once

#include "engine/Params.h"

#include "fx/Chorus.h"
#include "fx/Delay.h"
#include "fx/Dist.h"
#include "fx/Reverb.h"
#include "fx/Svf.h"

#include <array>
#include <optional>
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
        // Les six premiers gardent leur rang (evenements de l'hote, essais) ;
        // la page du delay des Elektron (slice 26.E), puis celle de la
        // reverbe (slice 26.F), s'ajoutent a la suite. Le rang 3 etait le
        // coupe-bas commun (lowcut) : c'est desormais le passe-haut de
        // l'entree de la reverbe, celui du delay est delay.hpf.
        enum Param { delayTime, delayFeedback, delayRise, reverbHpf, reverbTime, drive,
                     delayPing, delayWidth, delayHpf, delayLpf, delayReverb, delayVolume,
                     reverbPre, reverbFreq, reverbGain, reverbLpf, reverbVolume,
                     // Chorus en envoi commun (slice 26.G).
                     chorusDepth, chorusSpeed, chorusHpf, chorusWidth, chorusDelay, chorusReverb, chorusVolume,
                     // Plafond de sortie, en dBFS (slice 31.C) : lu par Synth, pas par FxBus.
                     ceiling, count };

        // Jusqu'a la slice 26.G le chorus etait un insert de la partie, sa
        // vitesse un reglage de la partie. Un ancien patch est encore lu : sa
        // valeur va a chorus.speed du bus, une route qui la visait est retiree.
        inline constexpr std::string_view legacyChorusRate = "fx.chor.rate";
        inline constexpr std::string_view chorusSpeedName = "chorus.speed";

        // Jusqu'a la slice 26.F un seul coupe-bas, « lowcut », tenait l'entree
        // du delay et celle de la reverbe. Un ancien patch est encore lu : sa
        // valeur va a delay.hpf et a reverb.hpf, sauf pour celui des deux que
        // le patch cite lui-meme ; la sauvegarde ecrit les deux noms.
        inline constexpr std::string_view legacyLowCut = "lowcut";

        // bus.delay.time : en 128es de mesure, de 1 a 128, comme TIME sur les
        // Elektron (16 : une croche, 24 : 3/16 de mesure, 32 : une noire).
        inline constexpr int timeSteps = 128;
        // Jusqu'a la slice 26.E le temps s'ecrivait par un de ces quatre noms ;
        // un ancien patch est encore lu, la sauvegarde ecrit le nombre.
        inline constexpr std::array<std::string_view, 4> legacyTimeNames{"1/16", "1/8", "3/16", "1/4"};
        inline constexpr std::array<int, 4> legacyTimeSteps{8, 16, 24, 32};
        // Ligne du delay : une mesure entiere a 60 BPM. En dessous, le temps
        // est borne a la ligne.
        inline constexpr double delayMaxSeconds = 4.0;
        // Plafond de sortie (ARBITRAGES.md, slice 31.C) : de -12 a 0 dBFS, -6 par defaut.
        inline constexpr float ceilingMinDb = -12.0f;
        inline constexpr float ceilingDb = -6.0f;
        // Temps du delay en secondes : steps / 128 d'une mesure de 4 temps.
        inline double delaySeconds(float steps, double tempo) { return static_cast<double>(steps) / timeSteps * 240.0 / tempo; }
    }

    using BusParams = std::array<float, bus::count>;

    // Les reglages du bus, dans l'ordre de bus::Param ; noms sans « bus. »
    // (delay.time, delay.feedback, delay.rise, reverb.hpf, reverb.time, drive,
    // delay.ping, delay.width, delay.hpf, delay.lpf, delay.reverb, delay.volume,
    // reverb.pre, reverb.freq, reverb.gain, reverb.lpf, reverb.volume,
    // chorus.depth, chorus.speed, chorus.hpf, chorus.width, chorus.delay,
    // chorus.reverb, chorus.volume, ceiling).
    const std::vector<ParamInfo>& busTable();
    BusParams defaultBus();
    // Slice 28.A : un patch « porte un bus » si son objet "bus" existe et
    // s'ecarte des defauts ; vide ou entierement aux defauts, il compte pour
    // « sans bus ».
    bool carriesBus(const std::optional<BusParams>& bus);
    // Partie dont le patch regle le bus commun : la seule qui en porte un ;
    // les deux en portent : la partie 1 (rang 0) ; aucune : -1, le bus est aux
    // defauts. Une partie eteinte se passe en std::nullopt.
    int busOwner(const std::optional<BusParams>& first, const std::optional<BusParams>& second);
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
        // Delay (slice 26.E) : ping-pong et filtres dans la boucle
        // (fx::Delay), largeur et niveau du retour, envoi des echos a la
        // reverbe (delay.reverb ; a 0, son defaut, les echos sortent secs,
        // quel que soit l'envoi REV de la partie).
        // Reverbe (slice 26.F) : pre-delai, filtres de l'entree, etagere de
        // la queue et niveau du retour (fx::Reverb) ; a leurs defauts, la
        // reverbe sonne comme avant.
        // Chorus (slice 26.G) : un seul, commun aux parties. chorusSend (nul :
        // pas d'envoi) est le niveau des cases CHOR ; le chorus rend ses voix
        // seules, dosees par chorus.volume, et peut les envoyer au delay
        // (chorus.delay) et a la reverbe (chorus.reverb).
        void process(float* left, float* right, const float* delaySend, const float* reverbSend, int frames,
                     const BusParams& params, double tempo, const float* chorusSend = nullptr);

        // Vrai tant que le delay, la reverbe ou le chorus sonne.
        bool ringing() const { return delayOn_ || reverb_.on() || chorusOn_; }

    private:
        void update(const BusParams& params, double tempo);

        double rate_ = 48000.0;
        int countdown_ = 0;
        float reverbGlide_ = 1.0f;
        fx::Delay delay_;
        fx::Reverb reverb_;
        fx::Dist drive_; // overdrive de la somme, type OVDR, melange a 1
        float driveSet_ = 0.0f;
        double length_ = 0.0;       // temps du delay, en echantillons
        float feedback_ = 0.5f;
        int rise_ = 0;
        float width_ = 0.0f;        // largeur du retour : les cotes x (1 + width)
        float echoesToReverb_ = 0.0f;
        float delayVolume_ = 1.0f;
        float reverbSeconds_ = static_cast<float>(fx::Reverb::defaultSeconds);
        bool delayOn_ = false;
        float delayLevel_ = 0.0f;   // crete recente de l'entree et du retour du delay
        fx::Chorus chorus_;
        bool chorusOn_ = false;
        float chorusLevel_ = 0.0f;  // crete recente de l'entree et des voix du chorus
        float chorusWidth_ = 0.0f, chorusToDelay_ = 0.0f, chorusToReverb_ = 0.0f, chorusVolume_ = 0.5f;
    };
}
