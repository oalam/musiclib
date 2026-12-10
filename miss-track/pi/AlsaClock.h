#pragma once

#include "host/Events.h"

#include <atomic>
#include <stdexcept>
#include <string>
#include <thread>

struct _snd_seq;

namespace misstrack::pi
{

/** Le sequenceur ALSA ne s'ouvre pas. */
class AlsaError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

/** Clock et transport de la DT2 par le sequenceur ALSA (SPEC.md, « Slice 8 »).

    Un fil s'abonne au premier port dont le client porte `hint` dans son nom,
    date chaque message a son arrivee et l'empile ; le fil audio depile et le
    moteur lisse la gigue. Le port est cherche une fois par seconde tant qu'il
    manque, et recherche quand la DT2 s'en va. Le sequenceur accepte plusieurs
    abonnes : mr-brain peut lire le meme port. */
class AlsaClock final
{
public:
    /** Leve AlsaError si le sequenceur est indisponible. */
    AlsaClock (host::EventQueue& queueToUse, std::string hintToUse);
    ~AlsaClock();

    AlsaClock (const AlsaClock&) = delete;
    AlsaClock& operator= (const AlsaClock&) = delete;

    bool connected() const noexcept { return source.load() >= 0; }

private:
    static constexpr int pollMs = 200;
    static constexpr int scanMs = 1000;

    void run();
    void scan();
    void read();

    host::EventQueue& queue;
    std::string hint;
    _snd_seq* seq = nullptr;
    int port = -1;
    std::atomic<int> source { -1 }; // client ALSA de la DT2, ou -1
    std::atomic<bool> stopping { false };
    std::thread thread;
};

} // namespace misstrack::pi
