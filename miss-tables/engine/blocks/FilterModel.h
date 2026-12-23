#pragma once

#include "engine/Filters.h"

#include <sst/filters.h>

// Un type de filtre : une classe enfichable de la famille (SPEC.md, slice
// 6.F.4). En-tete prive du moteur : il cite sst-filters, que seuls
// engine/Filters.cpp et engine/blocks/Filters.cpp incluent.
namespace misstables
{
    // Une classe de filtre n'a pas d'etat : celui des 4 voix d'un groupe est
    // dans la banque (QuadFilterUnitState). Elle donne le calcul a 4 voies,
    // appele a chaque echantillon par son adresse, et fait les coefficients
    // d'une voix, une fois par bloc.
    class FilterModel
    {
    public:
        using Maker = sst::filters::FilterCoefficientMaker<>;

        virtual ~FilterModel() = default;
        // Le calcul a 4 voies, avec la signature de ceux de sst-filters : les
        // coefficients glissent dans l'etat.
        virtual sst::filters::FilterUnitQFPtr run() const = 0;
        // Coefficients d'une voix pour un bloc. second : fabricant du second
        // etage, lu seulement si twoStage().
        virtual void make(Maker& maker, Maker& second, const VoiceBus::Setting& setting, double rate) const = 0;
        // Deux passages a la suite dans run, chacun avec son etat.
        virtual bool twoStage() const { return false; }
        // Peigne : la banque lui prete une ligne a retard par voie.
        virtual bool comb() const { return false; }
    };
}
