#pragma once

#include "engine/Engine.h"
#include "host/Events.h"
#include "host/Mk2Thread.h"
#include "host/StatusCell.h"

#include <atomic>
#include <stdexcept>
#include <string>

struct _jack_client;
struct _jack_port;

namespace misstrack::pi
{

/** Le serveur JACK ne repond pas, ou refuse le client ou ses ports. */
class JackError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

/** Hote du moteur sur le Pi, sans fenetre (SPEC.md, « Slice 8 ») : client
    JACK a deux entrees (main L / R de la DT2) et deux sorties.

    Comme AudioHost sur le Mac : le rappel audio depile la clock et les
    commandes de la MK2, puis appelle le moteur ; l'etat repart par la case
    d'etat. Rien de bloquant dans ce rappel : ni allocation, ni verrou, ni
    ecriture au terminal. Les projets (`LOAD`, `SAVE`) attendent la 8.B : la
    demande du menu est prise et laissee sans suite. */
class JackHost final : public host::Mk2Target
{
public:
    struct Options
    {
        std::string inPrefix = "system:capture_";       // + 1 et 2 : la DT2
        std::string outPrefix = "alsa_out:playback_";    // + 1 et 2 : la prise casque, par le pont
    };

    /** Leve JackError si le serveur ne tourne pas. */
    explicit JackHost (const Options& options);
    ~JackHost() override;

    JackHost (const JackHost&) = delete;
    JackHost& operator= (const JackHost&) = delete;

    /** Relie les ports qui existent et ne le sont pas encore ; a rappeler
        tant que tout n'est pas relie (le pont peut arriver apres). */
    void connectPorts();
    bool inputsConnected() const;
    bool outputsConnected() const;

    /** File de la clock de la DT2 : un seul ecrivain, AlsaClock. */
    host::EventQueue& clock() noexcept { return clockQueue; }

    void pushMk2 (int controller, int value) noexcept override;
    void setMk2Direct (bool) noexcept override {}
    Status status() const noexcept override { return cell.status(); }

    double sampleRate() const noexcept { return rate; }
    int blockSize() const noexcept;
    /** Charge vue par JACK, en pour cent du temps d'un bloc. */
    float load() const noexcept;
    /** Decrochages depuis le lancement. */
    int xruns() const noexcept { return xrunCount.load(); }
    /** Faux quand le serveur JACK s'est arrete : il n'y a plus de son. */
    bool alive() const noexcept { return running.load(); }

private:
    static int processCallback (std::uint32_t frames, void* self);
    static int xrunCallback (void* self);
    static void shutdownCallback (void* self);
    static void threadInitCallback (void* self);

    int process (std::uint32_t frames) noexcept;
    bool connected (_jack_port* port) const;

    Options options;
    _jack_client* client = nullptr;
    _jack_port* inL = nullptr;
    _jack_port* inR = nullptr;
    _jack_port* outL = nullptr;
    _jack_port* outR = nullptr;

    Engine engine;
    double rate = 48000.0;
    host::EventQueue clockQueue, mk2Queue;
    host::StatusCell cell;
    std::atomic<int> xrunCount { 0 };
    std::atomic<bool> running { true };
};

} // namespace misstrack::pi
