#include "pi/JackHost.h"

#include <jack/jack.h>

#include <cstring>

namespace misstrack::pi
{

namespace
{
    constexpr char clientName[] = "miss-track";

    /** Nombres denormalises ramenes a zero dans le fil appelant : une queue
        de reverb qui s'eteint ne fait pas monter la charge. */
    void flushDenormals() noexcept
    {
#if defined(__aarch64__)
        std::uint64_t fpcr = 0;
        __asm__ volatile ("mrs %0, fpcr" : "=r" (fpcr));
        fpcr |= std::uint64_t { 1 } << 24; // FZ
        __asm__ volatile ("msr fpcr, %0" : : "r" (fpcr));
#elif defined(__arm__)
        std::uint32_t fpscr = 0;
        __asm__ volatile ("vmrs %0, fpscr" : "=r" (fpscr));
        fpscr |= std::uint32_t { 1 } << 24; // FZ
        __asm__ volatile ("vmsr fpscr, %0" : : "r" (fpscr));
#endif
    }

    jack_port_t* registerPort (jack_client_t* client, const char* name, unsigned long flags)
    {
        jack_port_t* const port = jack_port_register (client, name, JACK_DEFAULT_AUDIO_TYPE, flags, 0);
        if (port == nullptr)
            throw JackError (std::string ("JACK refuse le port ") + name);
        return port;
    }
}

JackHost::JackHost (const Options& optionsToUse) : options (optionsToUse)
{
    jack_status_t status {};
    client = jack_client_open (clientName, JackNoStartServer, &status);
    if (client == nullptr)
        throw JackError ("pas de serveur JACK : lancer jackd d'abord (cf. README, « Hote du Pi »)");

    try
    {
        inL = registerPort (client, "in_L", JackPortIsInput);
        inR = registerPort (client, "in_R", JackPortIsInput);
        outL = registerPort (client, "out_L", JackPortIsOutput);
        outR = registerPort (client, "out_R", JackPortIsOutput);

        rate = (double) jack_get_sample_rate (client);
        engine.prepare (rate);
        cell.publish (engine);

        jack_set_process_callback (client, [] (jack_nframes_t frames, void* self) { return processCallback (frames, self); }, this);
        jack_set_xrun_callback (client, xrunCallback, this);
        jack_set_thread_init_callback (client, threadInitCallback, this);
        jack_on_shutdown (client, shutdownCallback, this);

        if (jack_activate (client) != 0)
            throw JackError ("JACK refuse d'activer le client");
    }
    catch (...)
    {
        jack_client_close (client);
        throw;
    }

    connectPorts();
}

JackHost::~JackHost()
{
    if (running.load()) // serveur arrete : le client est deja perdu
        jack_deactivate (client);
    jack_client_close (client);
}

//==============================================================================
bool JackHost::connected (jack_port_t* port) const
{
    return jack_port_connected (port) > 0;
}

bool JackHost::inputsConnected() const { return connected (inL) && connected (inR); }
bool JackHost::outputsConnected() const { return connected (outL) && connected (outR); }

void JackHost::connectPorts()
{
    const auto link = [this] (jack_port_t* ours, const std::string& theirs, bool theirsIsSource)
    {
        if (connected (ours) || jack_port_by_name (client, theirs.c_str()) == nullptr)
            return;
        const char* const mine = jack_port_name (ours);
        if (theirsIsSource)
            jack_connect (client, theirs.c_str(), mine);
        else
            jack_connect (client, mine, theirs.c_str());
    };

    link (inL, options.inPrefix + "1", true);
    link (inR, options.inPrefix + "2", true);
    link (outL, options.outPrefix + "1", false);
    link (outR, options.outPrefix + "2", false);
}

int JackHost::blockSize() const noexcept { return (int) jack_get_buffer_size (client); }
float JackHost::load() const noexcept { return jack_cpu_load (client); }

void JackHost::pushMk2 (int controller, int value) noexcept
{
    host::Event e;
    e.kind = host::Event::Kind::control;
    e.controller = controller;
    e.value = value;
    e.timeMs = host::nowMs();
    mk2Queue.push (e);
}

//==============================================================================
int JackHost::processCallback (std::uint32_t frames, void* self)
{
    return static_cast<JackHost*> (self)->process (frames);
}

int JackHost::xrunCallback (void* self)
{
    static_cast<JackHost*> (self)->xrunCount.fetch_add (1);
    return 0;
}

void JackHost::shutdownCallback (void* self)
{
    static_cast<JackHost*> (self)->running.store (false);
}

void JackHost::threadInitCallback (void*)
{
    flushDenormals();
}

int JackHost::process (std::uint32_t frames) noexcept
{
    const double blockMs = host::nowMs();
    host::drain (clockQueue, engine, blockMs, rate);
    host::drain (mk2Queue, engine, blockMs, rate);
    (void) engine.takeProjectRequest(); // projets : 8.B

    const auto* const l = static_cast<const float*> (jack_port_get_buffer (inL, frames));
    const auto* const r = static_cast<const float*> (jack_port_get_buffer (inR, frames));
    auto* const oL = static_cast<float*> (jack_port_get_buffer (outL, frames));
    auto* const oR = static_cast<float*> (jack_port_get_buffer (outR, frames));

    engine.process (l, r, oL, oR, (int) frames);
    cell.publish (engine);
    return 0;
}

} // namespace misstrack::pi
