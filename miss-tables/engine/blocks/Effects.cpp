#include "engine/Effects.h"

// Famille des effets de partie (SPEC.md, slice 7.B). L'ordre de la table est
// l'ordre des valeurs de fxN.type apres OFF et suit efx::Type : ajouter un
// effet = l'ajouter en fin de table et d'enumeration. Une case = un effet =
// son niveau, 0 pour hors circuit (ARBITRAGES.md, slice 26) : les seconds
// d'avant (COMB2, DIST2...) sont des reglages hors case.
namespace misstables
{
    const std::vector<EffectEntry>& effectTable()
    {
        static const std::vector<EffectEntry> table{
            {{"FILT", {"LP / HP"}}, true},
            {{"KILL", {"LOW CUT"}}, false},
            {{"LOFI", {"AMOUNT"}}, false},
            {{"COMB", {"AMOUNT"}}, false},
            {{"CHOR", {"SEND"}}, false}, // envoi au chorus commun du bus depuis la slice 26.G
            {{"NOISE", {"SWEEP"}}, false},
            {{"GAIN", {"GAIN"}}, true},
            // Envois au bus commun (slice 7.C) : pas des inserts, leur case ne
            // change rien au son.
            {{"DLY", {"SEND"}}, false},
            {{"REV", {"SEND"}}, false},
            // Saturation a types (slice 7.F.2) : un insert.
            {{"DIST", {"DRIVE"}}, false},
            // Effets cales sur la clock (slice 7.D) : porte, trous, flanger.
            {{"GATE", {"DEPTH"}}, false},
            {{"DROP", {"HOLES"}}, false},
            {{"FLNG", {"AMOUNT"}}, false},
            // LFO de case (slice 7.E) : pas un insert, il module la valeur de
            // la case placee juste avant la sienne.
            {{"LFO", {"DEPTH"}}, true},
            // Slice 31 : ecreteur (la case regle le seuil, de 0 a -24 dBFS) et
            // egaliseur a trois bandes (la case dose la courbe), deux inserts.
            {{"CLIP", {"THRESHOLD"}}, false},
            {{"EQ", {"AMOUNT"}}, false},
        };
        return table;
    }
}
