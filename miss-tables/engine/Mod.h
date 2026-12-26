#pragma once

#include "engine/Config.h"

#include <string>
#include <string_view>
#include <vector>

// Modulation : sources et routes (SPEC.md, « Modulation : 32 routes »). Une
// route ajoute a sa destination : profondeur x source x plage du parametre.
// Sa profondeur est elle-meme un parametre (routeN.depth), donc une
// destination possible pour une autre route.
namespace misstables
{
    namespace source
    {
        enum Id
        {
            none = -1,
            env1, env2, env3,           // enveloppes libres, 0 a 1
            lfo1, lfo2, lfo3, lfo4,     // -1 a 1
            opEnv1, opEnv2, opEnv3, opEnv4, // enveloppes de niveau des operateurs
            ampEnv,
            velocity,                   // 0 a 1
            pressure,                   // pression de la note, 0 a 1
            key,                        // suivi de clavier, 0 au do 4 (note 60), +-1 a 4 octaves
            wheel,                      // molette de modulation, 0 a 1
            bend,                       // molette de hauteur, -1 a 1
            macro1, macro2, macro3, macro4, macro5, macro6, macro7, macro8,
            count
        };
    }

    std::string_view sourceName(int id);
    int findSource(std::string_view name); // source::none si inconnue

    struct Route
    {
        int source = source::none; // none : route libre
        int dest = -1;             // indice d'un parametre continu
    };

    // Destinations qu'une route peut prendre a l'ecran (ARBITRAGES.md, slice
    // 8.H, proposition 5), rangees par module dans l'ordre du signal puis de
    // la modulation : OP1 a OP4, SRC, MATRIX, FILTER1, FILTER2, RESO, AMP,
    // ENV1 a ENV3, LFO1 a LFO4, ROUTE, FX, MACRO, VOICE, ACCENT. Tous les
    // reglages continus, sauf les durees d'enveloppe (attack, decay,
    // release : une route vers elles est sans effet). Rangs croissants dans
    // un module. La profondeur de la route elle-meme et les cases que le
    // modele de la source ne nomme pas sont ecartees par l'appelant.
    struct DestGroup
    {
        std::string name;     // nom ecrit a l'ecran
        std::vector<int> ids; // rangs de la table des parametres
    };
    const std::vector<DestGroup>& destGroups();
    // Rang dans destGroups() du module d'un parametre, propose ou non ; -1
    // pour un rang hors table ou un reglage sans module (filter.routing).
    int destGroupOf(int id);

    // Ce que le jeu apporte a toute la partie.
    struct Controls
    {
        float wheel = 0.0f;
        float bend = 0.0f;
        double tempo = 120.0; // BPM, pour les LFO cales (lfoN.mult en BPM)
        // Vitesse, en Hz, a partir de laquelle un LFO route vers la hauteur, un
        // niveau ou une position de table est calcule a chaque echantillon
        // (0 : toujours ; en dessous, une valeur par bloc, glissee). 20 Hz : le
        // bas de la bande audio ; plus lent, le bloc suffit et coute moins.
        double fastLfoHz = 20.0;
    };
}
