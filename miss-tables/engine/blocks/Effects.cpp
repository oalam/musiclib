#include "engine/Effects.h"

// Famille des effets de partie (SPEC.md, slice 7.B). L'ordre de la table est
// l'ordre des valeurs de fxN.type apres OFF et suit efx::Type : ajouter un
// effet = l'ajouter en fin de table et d'enumeration. Les neutres des seconds
// sont ceux de miss-track (engine/Params.h, `neutrals`).
namespace misstables
{
    const std::vector<EffectEntry>& effectTable()
    {
        static const std::vector<EffectEntry> table{
            {{"FILT", {"LP / HP"}}, efx::off, true, 0.0f},
            {{"KILL", {"LOW CUT"}}, efx::off, false, 0.0f},
            {{"LOFI", {"AMOUNT"}}, efx::off, false, 0.0f},
            {{"COMB", {"AMOUNT"}}, efx::off, false, 0.0f},
            {{"COMB2", {"NOTE"}}, efx::comb, false, 152.0f / 1024.0f},  // fa 2
            {{"CHOR", {"AMOUNT"}}, efx::off, false, 0.0f},
            {{"CHOR2", {"RATE"}}, efx::chor, false, 469.0f / 1024.0f},  // 0,6 Hz
            {{"NOISE", {"SWEEP"}}, efx::off, false, 0.0f},
            {{"NOISE2", {"TYPE"}}, efx::noise, false, 320.0f / 1024.0f}, // UP
            {{"GAIN", {"GAIN"}}, efx::off, true, 0.0f},
            // Envois au bus commun (slice 7.C) : pas des inserts, leur case ne
            // change rien au son.
            {{"DLY", {"SEND"}}, efx::off, false, 0.0f},
            {{"REV", {"SEND"}}, efx::off, false, 0.0f},
            // Saturation a types (slice 7.F.2) : un insert, 12 crans de type.
            {{"DIST", {"DRIVE"}}, efx::off, false, 0.0f},
            {{"DIST2", {"TYPE"}}, efx::dist, false, 0.0f}, // TUBE
            // Effets cales sur la clock (slice 7.D) : porte, trous, flanger.
            {{"GATE", {"DEPTH"}}, efx::off, false, 0.0f},
            {{"GATE2", {"DIVISION"}}, efx::gate, false, 307.0f / 1024.0f}, // 3/16
            {{"DROP", {"HOLES"}}, efx::off, false, 0.0f},
            {{"FLNG", {"AMOUNT"}}, efx::off, false, 0.0f},
            {{"FLNG2", {"SWEEP"}}, efx::flng, false, 256.0f / 1024.0f},    // 4 mesures
            // LFO de case (slice 7.E) : pas un insert, il module la valeur de
            // la case placee juste avant la sienne.
            {{"LFO", {"DEPTH"}}, efx::off, true, 0.0f},
            {{"LFO2", {"PERIOD"}}, efx::lfo, false, 448.0f / 1024.0f},     // 1 mesure
        };
        return table;
    }
}
