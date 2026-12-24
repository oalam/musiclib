#pragma once

#include "engine/Engine.h"
#include "host/StatusCell.h" // libs/host/ : la case, en patron sur le type de l'etat

#include <array>

namespace misstrack::host
{

/** Case d'etat du moteur entre le fil audio et les autres (fenetre, fil de la MK2,
    ligne d'etat du terminal) : le fil audio y publie l'etat du moteur a la
    fin de chaque bloc, les autres le relisent quand ils veulent.

    Sans verrou (`../libs/host/StatusCell.h`) : une lecture peut meler deux
    blocs voisins, ce qui ne se voit pas a l'ecran. */
class EngineCell final
{
public:
    using Overview = std::array<float, Engine::overviewBins>;

    /** Du fil audio (ou avant son depart). */
    void publish (const Engine& engine) noexcept;

    Status status() const noexcept { return state.read(); }
    /** Cretes de la boucle figee (cf. Engine::overview). */
    void overview (Overview& out) const noexcept { out = peaks.read(); }

private:
    ::host::StatusCell<Status> state;
    ::host::StatusCell<Overview> peaks;
    int publishedGeneration = 0; // fil audio seulement : l'apercu n'est recopie qu'a chaque capture
};

} // namespace misstrack::host
