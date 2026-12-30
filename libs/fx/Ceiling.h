#pragma once

#include <array>

namespace fx
{

/** Plafond de sortie en crete vraie (ARBITRAGES.md de miss-tables, slice 31.C).

    La crete est estimee entre les echantillons : chaque voie est interpolee x4 (sinus cardinal
    fenetre, 12 coefficients par phase) et la plus forte des 4 valeurs des deux voies compte. Le
    son sort retarde de `latency()` echantillons : le gain a le temps de descendre en ligne
    droite avant que la crete n'arrive (`lookahead`), il ne claque pas. Il ne fait que baisser, et
    remonte lentement (`recovery`), comme `Limiter`.

    Sous le plafond, le gain vaut exactement 1 : le son sort tel qu'il est entre, retarde. */
class Ceiling final
{
public:
    static constexpr int phases = 4;         // estimation a 4 fois la cadence
    static constexpr int taps = 12;          // coefficients par phase
    static constexpr int detectorDelay = taps / 2; // retard de l'interpolation, en echantillons
    static constexpr int lookahead = 48;     // descente du gain : 1 ms a 48 kHz
    static constexpr int hold = lookahead + 2; // fenetre du minimum : la crete et ses deux voisines
    static constexpr double recovery = 10.0; // retour du gain : secondes pour remonter de 0 a 1
    /** Retard de la sortie : 48 + 6 = 54 echantillons (1,1 ms a 48 kHz). */
    static constexpr int latency() noexcept { return lookahead + detectorDelay; }

    void prepare (double sampleRate);
    /** `ceiling` : crete permise, en plein niveau (0,5 : -6 dBFS). */
    void process (float& left, float& right, float ceiling) noexcept;
    /** Gain applique au dernier echantillon sorti. */
    float gain() const noexcept { return applied; }
    /** Crete vraie estimee d'un signal d'une voie, par la meme interpolation : pour les essais. */
    static float truePeak (const float* samples, int count);

private:
    static constexpr int size = 64; // puissance de 2, au-dessus du retard et des fenetres

    std::array<std::array<float, taps>, phases - 1> kernel {}; // les phases entre deux echantillons
    std::array<std::array<float, size>, 2> line {};
    std::array<float, size> wanted {}; // gain demande par chaque crete
    std::array<float, size> held {};   // minimum glissant, apres la remontee lente
    double sum = 0.0;                  // somme des `lookahead` derniers `held`
    int at = 0;
    int wantedBelow = 0, heldBelow = 0; // combien valent moins de 1 dans chaque fenetre
    float last = 1.0f, step = 0.0f, applied = 1.0f;
};

} // namespace fx
