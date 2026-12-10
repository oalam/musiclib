#include "pi/AlsaClock.h"

#include <alsa/asoundlib.h>

#include <poll.h>

#include <array>
#include <cstring>
#include <utility>

namespace misstrack::pi
{

AlsaClock::AlsaClock (host::EventQueue& queueToUse, std::string hintToUse)
    : queue (queueToUse), hint (std::move (hintToUse))
{
    if (snd_seq_open (&seq, "default", SND_SEQ_OPEN_INPUT, SND_SEQ_NONBLOCK) < 0)
        throw AlsaError ("sequenceur ALSA indisponible (/dev/snd/seq)");
    snd_seq_set_client_name (seq, "miss-track");
    port = snd_seq_create_simple_port (seq, "clock in",
                                       SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE,
                                       SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
    if (port < 0)
    {
        snd_seq_close (seq);
        throw AlsaError ("le sequenceur ALSA refuse le port d'entree");
    }
    // Annonces du systeme : depart d'un client (la DT2 debranchee).
    snd_seq_connect_from (seq, port, SND_SEQ_CLIENT_SYSTEM, SND_SEQ_PORT_SYSTEM_ANNOUNCE);

    thread = std::thread ([this] { run(); });
}

AlsaClock::~AlsaClock()
{
    stopping.store (true);
    thread.join();
    snd_seq_close (seq);
}

void AlsaClock::scan()
{
    snd_seq_client_info_t* client = nullptr;
    snd_seq_port_info_t* info = nullptr;
    snd_seq_client_info_alloca (&client);
    snd_seq_port_info_alloca (&info);

    snd_seq_client_info_set_client (client, -1);
    while (snd_seq_query_next_client (seq, client) >= 0)
    {
        const int id = snd_seq_client_info_get_client (client);
        if (std::strstr (snd_seq_client_info_get_name (client), hint.c_str()) == nullptr)
            continue;

        snd_seq_port_info_set_client (info, id);
        snd_seq_port_info_set_port (info, -1);
        while (snd_seq_query_next_port (seq, info) >= 0)
        {
            constexpr unsigned readable = SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ;
            if ((snd_seq_port_info_get_capability (info) & readable) != readable)
                continue;
            if (snd_seq_connect_from (seq, port, id, snd_seq_port_info_get_port (info)) < 0)
                continue;
            source.store (id);
            return;
        }
    }
}

void AlsaClock::read()
{
    snd_seq_event_t* ev = nullptr;
    while (snd_seq_event_input (seq, &ev) > 0 && ev != nullptr)
    {
        host::Event e;
        e.timeMs = host::nowMs();
        switch (ev->type)
        {
            case SND_SEQ_EVENT_CLOCK:    e.kind = host::Event::Kind::tick; break;
            case SND_SEQ_EVENT_START:    e.kind = host::Event::Kind::start; break;
            case SND_SEQ_EVENT_STOP:     e.kind = host::Event::Kind::stop; break;
            case SND_SEQ_EVENT_CONTINUE: e.kind = host::Event::Kind::resume; break;
            case SND_SEQ_EVENT_PGMCHANGE: // pattern en cours : banque * 16 + rang
                e.kind = host::Event::Kind::program;
                e.value = ev->data.control.value;
                break;
            case SND_SEQ_EVENT_CLIENT_EXIT:
                if (ev->data.addr.client == source.load())
                    source.store (-1);
                continue;
            default:
                continue;
        }
        if (ev->source.client == source.load())
            queue.push (e);
    }
}

void AlsaClock::run()
{
    std::array<pollfd, 4> fds {};
    const int count = snd_seq_poll_descriptors (seq, fds.data(), (unsigned) fds.size(), POLLIN);

    double scannedAt = -scanMs;
    while (! stopping.load())
    {
        if (! connected() && host::nowMs() - scannedAt >= scanMs)
        {
            scannedAt = host::nowMs();
            scan();
        }
        if (poll (fds.data(), (nfds_t) count, pollMs) > 0)
            read();
    }
}

} // namespace misstrack::pi
