#pragma once

#include "engine/Engine.h"
#include "host/Queue.h" // libs/host/

namespace misstrack::host
{

/** Ce qu'un fil hors audio envoie au moteur : clock et transport de la DT2,
    commande de la table (Messages.h), pattern en cours. */
struct Event
{
    enum class Kind { tick, start, stop, resume, control, program };
    Kind kind = Kind::tick;
    int controller = 0;
    int value = 0;
    double timeMs = 0.0; // instant d'arrivee, sur l'horloge de `nowMs`
};

using EventQueue = ::host::SpscQueue<Event, 1024>;

/** Horloge monotone commune aux fils qui datent et au fil audio qui depile. */
double nowMs() noexcept;

/** Depile vers le moteur, du fil audio, au debut d'un bloc. `blockMs` :
    `nowMs()` lu a l'entree du rappel audio ; un tic est replace a son instant
    d'arrivee, avant le debut de ce bloc. */
void drain (EventQueue& queue, Engine& engine, double blockMs, double sampleRate) noexcept;

} // namespace misstrack::host
