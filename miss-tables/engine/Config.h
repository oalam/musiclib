#pragma once

// Constantes du moteur (SPEC.md : format audio, voix, matrice).
namespace misstables
{
    inline constexpr double sampleRate = 48000.0;
    inline constexpr int blockSize = 64; // 64 / 48 000 = 1,33 ms
    inline constexpr int numOps = 4;
    inline constexpr int numCells = numOps * numOps;
    inline constexpr int numVoices = 16;
    inline constexpr int numParts = 2;  // parties : un patch et un canal MIDI chacune (slice 9)
    inline constexpr int partFloor = 4; // voix qu'une partie garde quand l'autre lui en prend
    inline constexpr int numSlots = 8; // emplacements de matrice par patch
    inline constexpr int maxWaveSlots = 8; // formes dans la liste d'un operateur
    inline constexpr int maxOversampling = 4;
    inline constexpr int numEnvs = 3;   // enveloppes libres par voix
    inline constexpr int numLfos = 4;   // LFO par voix
    inline constexpr int numMacros = 8;
    inline constexpr int numRoutes = 32; // routes de modulation par patch
    inline constexpr int numFilters = 2; // filtres par voix
    inline constexpr int numSourceCases = 32; // cases de reglage d'une source : 4 pages de 8 (slice 13.A)
    inline constexpr int voicesPerGroup = 4; // voix filtrees par un meme calcul a 4 voies
}
