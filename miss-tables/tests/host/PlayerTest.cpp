#include "host/Player.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

// `host` seul serait ambigu : libs/host/ ouvre aussi un espace de noms `host`.
namespace mh = misstables::host;
using mh::Event;
using misstables::blockSize;
using misstables::Synth;

namespace
{
    // Premier echantillon non nul, -1 si tout est a zero.
    int firstSound(const std::vector<float>& x)
    {
        for (std::size_t i = 0; i < x.size(); ++i)
            if (x[i] != 0.0f)
                return static_cast<int>(i);
        return -1;
    }

    struct Rig
    {
        explicit Rig(int oversampling = 1) : synth(oversampling) {}

        Synth synth;
        mh::EventQueue queue;
        mh::Player player;
        std::vector<float> left, right;

        void render(int frames, double fromMs)
        {
            left.assign(static_cast<std::size_t>(frames), 0.0f);
            right.assign(static_cast<std::size_t>(frames), 0.0f);
            player.render(synth, queue, left.data(), right.data(), frames, fromMs);
        }
    };
}

TEST_CASE("MIDI : note on, note off, velocite 0, tout relacher, le reste ignore", "[host][midi]")
{
    Event e;
    REQUIRE(mh::fromMidi(0x90, 60, 127, 5.0, e));
    REQUIRE(e.kind == Event::Kind::noteOn);
    REQUIRE(e.note == 60);
    REQUIRE(e.velocity == 1.0f);
    REQUIRE(e.timeMs == 5.0);

    REQUIRE(mh::fromMidi(0x93, 61, 0, 0.0, e)); // canal 4, velocite 0 : relachement
    REQUIRE(e.kind == Event::Kind::noteOff);
    REQUIRE(e.note == 61);
    REQUIRE(mh::fromMidi(0x8f, 62, 64, 0.0, e));
    REQUIRE(e.kind == Event::Kind::noteOff);
    REQUIRE(e.note == 62);

    REQUIRE(mh::fromMidi(0xb0, 123, 0, 0.0, e));
    REQUIRE(e.kind == Event::Kind::allNotesOff);
    REQUIRE(mh::fromMidi(0xb0, 120, 0, 0.0, e));

    const Event before = e;
    REQUIRE(mh::fromMidi(0xa0, 60, 127, 0.0, e)); // pression de la note
    REQUIRE(e.kind == Event::Kind::pressure);
    REQUIRE(e.note == 60);
    REQUIRE(e.velocity == 1.0f);
    REQUIRE(mh::fromMidi(0xd0, 127, 0, 0.0, e)); // pression de canal
    REQUIRE(e.kind == Event::Kind::channelPressure);
    REQUIRE(e.velocity == 1.0f);
    REQUIRE(mh::fromMidi(0xb0, 1, 127, 0.0, e)); // molette de modulation
    REQUIRE(e.kind == Event::Kind::wheel);
    REQUIRE(e.velocity == 1.0f);
    REQUIRE(mh::fromMidi(0xe0, 0, 64, 0.0, e)); // molette de hauteur au centre
    REQUIRE(e.kind == Event::Kind::bend);
    REQUIRE(e.velocity == 0.0f);
    REQUIRE(mh::fromMidi(0xe0, 127, 127, 0.0, e));
    REQUIRE(e.velocity == 1.0f);

    REQUIRE(mh::fromMidi(0xfc, 0, 0, 0.0, e)); // Stop et Continue : transport du sequenceur (33.A)
    REQUIRE(e.kind == Event::Kind::stop);
    REQUIRE(mh::fromMidi(0xfb, 0, 0, 0.0, e));
    REQUIRE(e.kind == Event::Kind::resume);

    REQUIRE_FALSE(mh::fromMidi(0xb0, 7, 64, 9.0, e));  // autre CC
    REQUIRE_FALSE(mh::fromMidi(0xfe, 0, 0, 9.0, e));   // active sensing (Start, Stop et Continue sont lus : 7.D, 33.A)
    REQUIRE(e.timeMs == before.timeMs);
}

TEST_CASE("rendu : une note sonne a partir de sa place dans le bloc", "[host][player]")
{
    Rig rig;
    // 2 ms apres le debut de la fenetre : 2 * 48 = 96 echantillons.
    rig.queue.push({Event::Kind::noteOn, 57, 1.0f, 1002.0});
    rig.render(256, 1000.0);
    const int first = firstSound(rig.left);
    REQUIRE(first >= 96);
    REQUIRE(first <= 98); // la table part de zero : le premier echantillon de la note est nul
    REQUIRE(rig.synth.activeVoices() == 1);
}

TEST_CASE("rendu : une note plus ancienne que la fenetre part au debut du bloc", "[host][player]")
{
    Rig rig;
    rig.queue.push({Event::Kind::noteOn, 57, 1.0f, 900.0});
    rig.render(128, 1000.0);
    const int first = firstSound(rig.left);
    REQUIRE(first >= 0);
    REQUIRE(first <= 2);
}

TEST_CASE("rendu : une note datee apres le bloc attend l'appel suivant, a sa place", "[host][player]")
{
    Rig rig;
    // Bloc de 128 = 2,667 ms. La note arrive a 4 ms : 192 echantillons, donc 64 dans le bloc suivant.
    rig.queue.push({Event::Kind::noteOn, 57, 1.0f, 1004.0});
    rig.render(128, 1000.0);
    REQUIRE(firstSound(rig.left) == -1);
    REQUIRE(rig.synth.activeVoices() == 0);

    rig.render(128, 1000.0 + 128.0 / 48.0);
    const int first = firstSound(rig.left);
    REQUIRE(first >= 64);
    REQUIRE(first <= 66);
}

TEST_CASE("rendu : les evenements d'un meme bloc sont joues dans l'ordre", "[host][player]")
{
    Rig rig;
    rig.queue.push({Event::Kind::noteOn, 57, 1.0f, 1000.0});
    rig.queue.push({Event::Kind::noteOn, 64, 1.0f, 1001.0});
    rig.queue.push({Event::Kind::allNotesOff, 0, 0.0f, 1002.0});
    rig.render(64, 1000.0);
    REQUIRE(rig.synth.activeVoices() == 2); // le relachement est a 96 echantillons : pas encore
    rig.render(64, 1000.0 + 64.0 / 48.0);
    rig.render(48000, 1000.0 + 128.0 / 48.0); // 1 s plus tard, les queues sont finies
    REQUIRE(rig.synth.activeVoices() == 0);
}

TEST_CASE("rendu : un bloc de l'hote plus long que 64 donne le meme son que des blocs de 64", "[host][player]")
{
    Rig whole;
    whole.queue.push({Event::Kind::noteOn, 45, 0.8f, 0.0});
    whole.render(512, 0.0);

    Synth synth;
    synth.noteOn(45, 0.8f);
    std::vector<float> left(512), right(512);
    for (int at = 0; at < 512; at += blockSize)
        synth.process(left.data() + at, right.data() + at, blockSize);

    REQUIRE(whole.left == left);
    REQUIRE(whole.right == right);
}

TEST_CASE("clock MIDI : le tempo est mesure, puis revient a 120 sans clock", "[host][player]")
{
    Rig rig;
    Event e;
    REQUIRE(mh::fromMidi(0xf8, 0, 0, 0.0, e));
    REQUIRE(e.kind == Event::Kind::clock);

    // 160 BPM : 60 000 / (24 x 160) = 15,625 ms par top. 48 tops = 750 ms.
    for (int i = 0; i < 48; ++i)
        rig.queue.push({Event::Kind::clock, 0, 0.0f, 1000.0 + 15.625 * i});
    rig.render(256, 1000.0 + 15.625 * 48);
    CHECK(rig.synth.tempo() == Catch::Approx(160.0).margin(0.01));

    rig.render(256, 1000.0 + 15.625 * 48 + 1000.0); // 1 s sans top : tempo garde
    CHECK(rig.synth.tempo() == Catch::Approx(160.0).margin(0.01));
    rig.render(256, 1000.0 + 15.625 * 48 + 2500.0);
    CHECK(rig.synth.tempo() == Catch::Approx(120.0));
}

TEST_CASE("un reglage change en jeu arrive au moteur a sa place dans le bloc", "[host]")
{
    Rig rig;
    const int id = misstables::param::ampLevel;
    REQUIRE(rig.synth.param(id) != 0.25f);
    rig.queue.push({Event::Kind::param, id, 0.25f, 1000.0});
    rig.render(256, 1000.0);
    CHECK(rig.synth.param(id) == 0.25f);

    rig.queue.push({Event::Kind::param, id, 7.0f, 2000.0}); // hors plage : borne par le moteur
    rig.render(256, 2000.0);
    CHECK(rig.synth.param(id) == 1.0f);
}

// --- Slice 7.D : position de la clock --------------------------------------

namespace
{
    // 160 BPM : 15,625 ms par top, soit 750 echantillons.
    constexpr double tickMs = 15.625;
    constexpr int tickSamples = 750;

    // Rend `total` echantillons par blocs d'hote de 256, comme l'app.
    std::vector<float> renderAll(Rig& rig, int total, double fromMs)
    {
        std::vector<float> out;
        for (int at = 0; at < total; at += 256)
        {
            rig.render(256, fromMs + at / 48.0);
            out.insert(out.end(), rig.left.begin(), rig.left.end());
        }
        return out;
    }

    double rms(const std::vector<float>& x, int from, int count)
    {
        double sum = 0.0;
        for (int i = from; i < from + count; ++i)
            sum += static_cast<double>(x[static_cast<std::size_t>(i)]) * x[static_cast<std::size_t>(i)];
        return std::sqrt(sum / count);
    }
}

TEST_CASE("clock MIDI : Start remet la position a 0, les tops sont comptes", "[host][player][clock]")
{
    Rig rig;
    Event e;
    REQUIRE(mh::fromMidi(0xfa, 0, 0, 3.0, e));
    REQUIRE(e.kind == Event::Kind::start);

    // Le moteur a couru seul avant le Start.
    rig.render(4800, 0.0);
    CHECK(rig.synth.position() > 4.0);

    rig.queue.push({Event::Kind::start, 0, 0.0f, 1000.0});
    for (int i = 0; i < 48; ++i)
        rig.queue.push({Event::Kind::clock, 0, 0.0f, 1000.0 + tickMs * i});
    // 48 tops (rangs 0 a 47) puis la fin du bloc : 2 noires moins un echantillon de marge.
    rig.render(48 * tickSamples, 1000.0);
    CHECK(rig.synth.position() == Catch::Approx(48.0).margin(0.05));
    CHECK(rig.synth.tempo() == Catch::Approx(160.0).margin(0.01));

    // Un second Start : la position repart de 0.
    rig.queue.push({Event::Kind::start, 0, 0.0f, 2000.0});
    rig.queue.push({Event::Kind::clock, 0, 0.0f, 2000.0});
    rig.render(tickSamples / 2, 2000.0);
    CHECK(rig.synth.position() == Catch::Approx(0.5).margin(0.05));
}

TEST_CASE("clock MIDI prise en route, sans Start : la position ne saute pas", "[host][player][clock]")
{
    Rig rig;
    rig.render(4800 + 100, 0.0); // 4,9 tics a 120 BPM
    const double before = rig.synth.position();
    rig.queue.push({Event::Kind::clock, 0, 0.0f, 1000.0});
    rig.render(64, 1000.0);
    CHECK(std::abs(rig.synth.position() - before) < 0.6);
    CHECK(rig.synth.position() == Catch::Approx(5.0).margin(0.1)); // cale sur le tic entier le plus proche
}

TEST_CASE("GATE suit la clock MIDI : ouvert sur le temps, ferme entre deux", "[host][player][clock]")
{
    using namespace misstables;
    Rig rig;
    Patch patch = defaultPatch();
    patch.params[param::ampSustain] = 1.0f;
    patch.params[static_cast<std::size_t>(param::ofFx(0, efx::type))] = static_cast<float>(efx::gate);
    patch.params[static_cast<std::size_t>(param::ofFx(0, efx::value))] = 1.0f;
    patch.params[param::fxGateDiv] = 0.0f; // 1/4 de mesure : une noire
    rig.synth.loadPatch(patch);

    // Le moteur court seul 0,3 s avant le Start : la porte doit se recaler.
    rig.render(14400, 700.0);
    rig.queue.push({Event::Kind::start, 0, 0.0f, 1000.0});
    rig.queue.push({Event::Kind::noteOn, 57, 1.0f, 1000.0});
    const int beats = 8;
    for (int i = 0; i < beats * 24; ++i)
        rig.queue.push({Event::Kind::clock, 0, 0.0f, 1000.0 + tickMs * i});
    const int beat = 24 * tickSamples; // 18 000 echantillons
    const auto out = renderAll(rig, beats * beat, 1000.0);
    for (int b = 1; b < beats - 1; ++b)
    {
        const double open = rms(out, b * beat + 1000, 3000);    // premier quart de la noire
        const double closed = rms(out, b * beat + 6000, 11000); // le reste
        CHECK(open > 0.01);
        CHECK(closed < open * 0.01);
    }
}

TEST_CASE("evenement watch : le moteur suit le reglage d'une case de la page affichee", "[host][live]")
{
    Rig rig;
    const int cutoff = misstables::param::ofFilter(0, misstables::flt::cutoff);
    rig.queue.push({Event::Kind::watch, 2, static_cast<float>(cutoff), 0.0});
    rig.queue.push({Event::Kind::watch, 5, -1.0f, 0.0});
    rig.render(blockSize, 0.0);

    misstables::Live now;
    rig.synth.live(now);
    REQUIRE(now.ids[2] == cutoff);
    REQUIRE(now.ids[5] == -1);
    REQUIRE(now.values[2] == rig.synth.param(cutoff));
}

// --- Clock MIDI simulee : gigue d'un vrai emetteur (essai de la 7.D) --------

namespace
{
    // Suite pseudo-aleatoire fixe, de -1 a 1 : le test rend toujours pareil.
    struct Jitter
    {
        std::uint32_t state = 12345;
        double next()
        {
            state = state * 1664525u + 1013904223u;
            return static_cast<double>(state >> 8) / 8388608.0 - 1.0;
        }
    };

    struct ClockRun
    {
        double worstPositionMs = 0.0; // ecart de la position a la clock ideale
        double tempoMin = 1000.0;
        double tempoMax = 0.0;
    };

    // Joue `seconds` de clock a `bpm`, chaque top decale d'au plus `jitterMs`,
    // par blocs d'hote de 256. Les mesures sautent la premiere seconde.
    ClockRun runClock(Rig& rig, double bpm, double seconds, double jitterMs, double fromMs, bool start, Jitter& jitter)
    {
        const double tick = 60000.0 / (24.0 * bpm);
        const int ticks = static_cast<int>(seconds * 1000.0 / tick);
        ClockRun run;
        int sent = 0;
        if (start)
            rig.queue.push({Event::Kind::start, 0, 0.0f, fromMs});
        const int total = static_cast<int>(seconds * 48000.0);
        for (int at = 0; at < total; at += 256)
        {
            const double blockMs = fromMs + at / 48.0;
            // L'hote ne recoit un top qu'une fois arrive : ceux du bloc a venir.
            for (; sent < ticks && fromMs + sent * tick < blockMs + 256 / 48.0; ++sent)
                rig.queue.push({Event::Kind::clock, 0, 0.0f, std::max(blockMs, fromMs + sent * tick + jitter.next() * jitterMs)});
            rig.render(256, blockMs);
            if (at > 48000)
            {
                const double ideal = (blockMs + 256 / 48.0 - fromMs) / tick;
                run.worstPositionMs = std::max(run.worstPositionMs, std::abs(rig.synth.position() - ideal) * tick);
                run.tempoMin = std::min(run.tempoMin, rig.synth.tempo());
                run.tempoMax = std::max(run.tempoMax, rig.synth.tempo());
            }
        }
        return run;
    }
}

TEST_CASE("clock MIDI simulee avec gigue : tempo et position tiennent sur 2 minutes", "[host][player][clock][sim]")
{
    // Gigue de +/- 1,5 ms : celle d'une clock en USB. 3 ms : un emetteur mediocre.
    for (const double jitterMs : {0.0, 0.5, 1.5, 3.0})
    {
        Rig rig;
        Jitter jitter;
        const ClockRun run = runClock(rig, 165.0, 120.0, jitterMs, 1000.0, true, jitter);
        INFO("gigue +/- " << jitterMs << " ms : tempo " << run.tempoMin << " a " << run.tempoMax
             << " BPM, pire ecart de position " << run.worstPositionMs << " ms");
        CHECK(run.tempoMin > 165.0 - 0.1 - 0.05 * jitterMs);
        CHECK(run.tempoMax < 165.0 + 0.1 + 0.05 * jitterMs);
        CHECK(run.worstPositionMs < 0.1 + 0.4 * jitterMs);
    }
}

TEST_CASE("clock MIDI simulee : saut de tempo 160 a 170, puis arret et nouveau Start", "[host][player][clock][sim]")
{
    Rig rig;
    Jitter jitter;
    runClock(rig, 160.0, 10.0, 1.5, 1000.0, true, jitter);
    // Suite a 170 sans Start : la position continue, le tempo est pris en moins d'une seconde.
    const double before = rig.synth.position();
    const ClockRun after = runClock(rig, 170.0, 10.0, 1.5, 11000.0, false, jitter);
    CHECK(before == Catch::Approx(640.0).margin(0.1));
    CHECK(rig.synth.position() == Catch::Approx(640.0 + 680.0).margin(0.1));
    CHECK(after.tempoMin > 169.8);
    CHECK(after.tempoMax < 170.2);
    // 3 s sans clock : retour a 120, puis Start.
    for (int at = 0; at < 3 * 48000; at += 256)
        rig.render(256, 21000.0 + at / 48.0);
    CHECK(rig.synth.tempo() == Catch::Approx(120.0));
    const ClockRun again = runClock(rig, 165.0, 5.0, 1.5, 24000.0, true, jitter);
    CHECK(again.tempoMin > 164.8);
    CHECK(again.tempoMax < 165.2);
    CHECK(again.worstPositionMs < 0.7);
    CHECK(rig.synth.position() == Catch::Approx(330.0).margin(0.3)); // 5 s a 165 BPM : 330 tops
}

TEST_CASE("evenement param : le modele de la source choisi en jeu s'entend, note tenue", "[host][player]")
{
    const int model = misstables::param::srcModel;
    for (int m = 1; m <= 17; ++m)
    {
        Rig plain(2); // x2, comme l'app au lancement
        Rig edited(2);
        std::vector<float> a, b;
        for (Rig* rig : {&plain, &edited})
        {
            rig->queue.push({Event::Kind::noteOn, 48, 0.8f, 0.0});
            for (int k = 0; k < 8; ++k)
                rig->queue.push({Event::Kind::watch, k, static_cast<float>(model - 1 + k), 0.0});
        }
        for (int step = 1; step <= m; ++step) // un cran toutes les 0,27 s, comme une touche tenue
            edited.queue.push({Event::Kind::param, model, static_cast<float>(step), 270.0 * step});
        for (int at = 0; at < 48 * (270 * m + 500); at += 256)
        {
            plain.render(256, at / 48.0);
            edited.render(256, at / 48.0);
            a.insert(a.end(), plain.left.begin(), plain.left.end());
            b.insert(b.end(), edited.left.begin(), edited.left.end());
        }
        INFO("modele " << m);
        const bool heard = a != b;
        CHECK(heard);
    }
}

TEST_CASE("MIDI : l'evenement garde le canal du message, de 1 a 16", "[host][midi][parts]")
{
    Event e;
    REQUIRE(mh::fromMidi(0x90, 60, 100, 0.0, e));
    REQUIRE(e.channel == 1);
    REQUIRE(mh::fromMidi(0x9d, 60, 100, 0.0, e));
    REQUIRE(e.channel == 14);
    REQUIRE(mh::fromMidi(0x8f, 60, 0, 0.0, e));
    REQUIRE(e.channel == 16);
    REQUIRE(mh::fromMidi(0xbd, 123, 0, 0.0, e));
    REQUIRE(e.channel == 14);
    REQUIRE(mh::fromMidi(0xed, 0, 64, 0.0, e));
    REQUIRE(e.channel == 14);
}

namespace
{
    // Un message MIDI de canal `channel` (1 a 16), date de 0.
    Event midi(int status, int channel, int d1, int d2)
    {
        Event e;
        REQUIRE(mh::fromMidi(static_cast<std::uint8_t>(status | (channel - 1)), static_cast<std::uint8_t>(d1), static_cast<std::uint8_t>(d2), 0.0, e));
        return e;
    }
}

TEST_CASE("parties : partie 2 eteinte, tous les canaux jouent la partie 1", "[host][player][parts]")
{
    Rig rig;
    REQUIRE(rig.player.channel(0) == 13);
    REQUIRE(rig.player.channel(1) == 14);
    rig.queue.push(midi(0x90, 14, 60, 100));
    rig.queue.push(midi(0x90, 3, 64, 100));
    rig.render(blockSize, 0.0);
    REQUIRE(rig.synth.activeVoices(0) == 2);
    REQUIRE(rig.synth.activeVoices(1) == 0);
}

TEST_CASE("parties : le canal de la partie 2 joue son patch, tout autre canal la partie 1", "[host][player][parts]")
{
    Rig rig;
    rig.synth.loadPatch(1, misstables::defaultPatch());
    rig.queue.push(midi(0x90, 14, 60, 100));
    rig.queue.push(midi(0x90, 13, 64, 100));
    rig.queue.push(midi(0x90, 1, 67, 100));
    rig.render(blockSize, 0.0);
    REQUIRE(rig.synth.activeVoices(0) == 2);
    REQUIRE(rig.synth.activeVoices(1) == 1);

    // Tout relacher sur le canal 14 : la partie 1 garde ses notes tenues.
    rig.synth.setParam(0, misstables::param::ampRelease, 0.001f);
    rig.synth.setParam(1, misstables::param::ampRelease, 0.001f);
    rig.queue.push(midi(0xb0, 14, 123, 0));
    rig.render(9600, 0.0); // 200 ms : une voix relachee met un peu plus de 100 ms a se liberer
    REQUIRE(rig.synth.activeVoices(1) == 0);
    REQUIRE(rig.synth.activeVoices(0) == 2);

    // Venu de l'hote (canal 0) : les deux parties.
    rig.queue.push(midi(0x90, 14, 60, 100));
    rig.queue.push({Event::Kind::allNotesOff, 0, 0.0f, 0.0});
    rig.render(9600, 0.0); // 200 ms : une voix relachee met un peu plus de 100 ms a se liberer
    REQUIRE(rig.synth.activeVoices() == 0);
}

TEST_CASE("parties : un evenement channel change le canal de la partie 2", "[host][player][parts]")
{
    Rig rig;
    rig.synth.loadPatch(1, misstables::defaultPatch());
    Event change{Event::Kind::channel, 5, 0.0f, 0.0};
    change.part = 1;
    rig.queue.push(change);
    rig.queue.push(midi(0x90, 5, 60, 100));
    rig.queue.push(midi(0x90, 14, 64, 100));
    rig.render(blockSize, 0.0);
    REQUIRE(rig.player.channel(1) == 5);
    REQUIRE(rig.synth.activeVoices(1) == 1);
    REQUIRE(rig.synth.activeVoices(0) == 1);

    Event wrong{Event::Kind::channel, 17, 0.0f, 0.0}; // hors de 1 a 16 : sans effet
    wrong.part = 1;
    rig.queue.push(wrong);
    rig.render(blockSize, 0.0);
    REQUIRE(rig.player.channel(1) == 5);
}

TEST_CASE("parties : un relachement suit la partie de l'enfoncement", "[host][player][parts]")
{
    Rig rig;
    rig.synth.setParam(0, misstables::param::ampRelease, 0.001f);
    // Note tenue sur le canal 14 avant que la partie 2 s'allume : elle sonne dans la partie 1.
    rig.queue.push(midi(0x90, 14, 60, 100));
    rig.render(blockSize, 0.0);
    REQUIRE(rig.synth.activeVoices(0) == 1);

    rig.synth.loadPatch(1, misstables::defaultPatch());
    rig.queue.push(midi(0x80, 14, 60, 0));
    rig.render(9600, 0.0); // 200 ms : une voix relachee met un peu plus de 100 ms a se liberer
    REQUIRE(rig.synth.activeVoices(0) == 0); // pas de note collee dans la partie 1

    // Et dans l'autre sens : le canal de la partie 2 change, note tenue.
    rig.synth.setParam(1, misstables::param::ampRelease, 0.001f);
    rig.queue.push(midi(0x90, 14, 62, 100));
    Event change{Event::Kind::channel, 9, 0.0f, 0.0};
    change.part = 1;
    rig.queue.push(change);
    rig.render(blockSize, 0.0);
    REQUIRE(rig.synth.activeVoices(1) == 1);
    rig.queue.push(midi(0x80, 14, 62, 0));
    rig.render(9600, 0.0); // 200 ms : une voix relachee met un peu plus de 100 ms a se liberer
    REQUIRE(rig.synth.activeVoices(1) == 0);
}

TEST_CASE("parties : un evenement de l'hote vise la partie qu'il nomme", "[host][player][parts]")
{
    Rig rig;
    rig.synth.loadPatch(1, misstables::defaultPatch());
    Event note{Event::Kind::noteOn, 60, 0.8f, 0.0};
    note.part = 1;
    rig.queue.push(note);
    Event set{Event::Kind::param, misstables::param::ampRelease, 0.5f, 0.0};
    set.part = 1;
    rig.queue.push(set);
    rig.render(blockSize, 0.0);
    REQUIRE(rig.synth.activeVoices(1) == 1);
    REQUIRE(rig.synth.activeVoices(0) == 0);
    REQUIRE(rig.synth.param(1, misstables::param::ampRelease) == 0.5f);
    REQUIRE(rig.synth.param(0, misstables::param::ampRelease) != 0.5f);
}

TEST_CASE("route : un evenement route pose, change et libere une route de la partie visee", "[host][player][route]")
{
    using namespace misstables;
    Rig rig;
    rig.synth.loadPatch(1, defaultPatch());
    const auto send = [&rig](int part, int route, int source, int dest)
    {
        Event e{Event::Kind::route, route, static_cast<float>(source), 0.0};
        e.part = part;
        e.extra = dest;
        rig.queue.push(e);
    };
    send(1, 4, source::lfo2, param::ofFilter(0, flt::cutoff));
    Event depth{Event::Kind::param, param::ofRoute(4), 0.4f, 0.0};
    depth.part = 1;
    rig.queue.push(depth);
    rig.render(blockSize, 0.0);
    REQUIRE(rig.synth.route(1, 4).source == source::lfo2);
    REQUIRE(rig.synth.route(1, 4).dest == param::ofFilter(0, flt::cutoff));
    REQUIRE(rig.synth.param(1, param::ofRoute(4)) == 0.4f);
    REQUIRE(rig.synth.route(0, 4).source == source::none); // l'autre partie n'a pas bouge

    send(1, 4, source::none, param::ofFilter(0, flt::cutoff));
    rig.render(blockSize, 0.0);
    REQUIRE(rig.synth.route(1, 4).source == source::none);
    REQUIRE(rig.synth.param(1, param::ofRoute(4)) == 0.0f);

    // Rang hors bornes : sans effet, sans faute.
    send(0, numRoutes, source::lfo1, param::ampLevel);
    send(0, -1, source::lfo1, param::ampLevel);
    rig.render(blockSize, 0.0);
    for (int r = 0; r < numRoutes; ++r)
        REQUIRE(rig.synth.route(0, r).source == source::none);
}

// --- Slice 29 : CC de jeu ---------------------------------------------------

TEST_CASE("MIDI : les CC 70 a 77 et 80 a 87 sont des CC de jeu, les voisins sont ignores", "[host][midi][cc]")
{
    Event e;
    REQUIRE(mh::fromMidi(0xb0 | 12, 72, 110, 5.0, e)); // canal 13
    CHECK(e.kind == Event::Kind::cc);
    CHECK(e.note == 72);
    CHECK(e.velocity == 110.0f);
    CHECK(e.channel == 13);
    REQUIRE(mh::fromMidi(0xb0 | 13, 87, 0, 5.0, e));
    CHECK(e.kind == Event::Kind::cc);
    CHECK(e.channel == 14);
    REQUIRE(mh::fromMidi(0xb0 | 12, 20, 64, 5.0, e)); // table du patch (29.C)
    CHECK(e.kind == Event::Kind::cc);
    REQUIRE(mh::fromMidi(0xb0 | 12, 119, 64, 5.0, e));
    for (int number : {69, 78, 79, 88, 19, 32, 101})
        CHECK_FALSE(mh::fromMidi(0xb0 | 12, static_cast<std::uint8_t>(number), 64, 5.0, e));
}

namespace
{
    // Un reglage continu rejoint la valeur recue en ccmap::glideSamples.
    constexpr int glide = misstables::ccmap::glideSamples + blockSize;
}

TEST_CASE("CC 70 a 77 : la macro de la partie du canal prend la valeur, un patch charge l'oublie", "[host][player][cc]")
{
    using namespace misstables;
    Rig rig;
    rig.synth.loadPatch(1, defaultPatch());
    const float before = rig.synth.param(1, param::ofMacro(2));
    rig.queue.push(midi(0xb0, 13, 72, 110));
    rig.render(glide, 0.0);
    CHECK(rig.synth.param(0, param::ofMacro(2)) == Catch::Approx(110.0f / 127.0f));
    CHECK(rig.synth.param(1, param::ofMacro(2)) == before); // l'autre partie ne bouge pas

    rig.queue.push(midi(0xb0, 14, 77, 127));
    rig.queue.push(midi(0xb0, 14, 70, 0));
    rig.render(glide, 0.0);
    CHECK(rig.synth.param(1, param::ofMacro(7)) == 1.0f);
    CHECK(rig.synth.param(1, param::ofMacro(0)) == 0.0f);

    // Valeur de jeu : le patch recharge rend la sienne.
    rig.synth.loadPatch(0, defaultPatch());
    CHECK(rig.synth.param(0, param::ofMacro(2)) == defaultPatch().params[static_cast<std::size_t>(param::ofMacro(2))]);
}

TEST_CASE("CC 80 a 87 : niveau de la case, de 0 a 1, de -1 a 1 pour une case bipolaire, rien sur une case vide", "[host][player][cc]")
{
    using namespace misstables;
    Rig rig;
    const auto cc = [&](int number, int value)
    {
        rig.queue.push(midi(0xb0, 13, number, value));
        rig.render(glide, 0.0);
    };
    rig.synth.setParam(0, param::ofFx(0, efx::type), static_cast<float>(efx::dist));
    rig.synth.setParam(0, param::ofFx(1, efx::type), static_cast<float>(efx::filt));
    cc(80, 127);
    CHECK(rig.synth.param(0, param::ofFx(0, efx::value)) == 1.0f);
    cc(80, 64);
    CHECK(rig.synth.param(0, param::ofFx(0, efx::value)) == Catch::Approx(64.0f / 127.0f));
    cc(81, 127);
    CHECK(rig.synth.param(0, param::ofFx(1, efx::value)) == 1.0f);
    cc(81, 64);
    CHECK(rig.synth.param(0, param::ofFx(1, efx::value)) == 0.0f);
    cc(81, 0);
    CHECK(rig.synth.param(0, param::ofFx(1, efx::value)) == -1.0f);
    // Case 3 a OFF (un etat que le moteur accepte encore) : le CC est ignore.
    rig.synth.setParam(0, param::ofFx(2, efx::type), static_cast<float>(efx::off));
    cc(82, 100);
    CHECK(rig.synth.param(0, param::ofFx(2, efx::value)) == 0.0f);
}

TEST_CASE("CC de la table du patch : table par defaut, table du patch, rampe, cran, bus", "[host][player][cc]")
{
    using namespace misstables;
    Rig rig;
    const auto cc = [&](int number, int value, int frames = glide)
    {
        rig.queue.push(midi(0xb0, 13, number, value));
        rig.render(frames, 0.0);
    };
    const int cutoff = param::ofFilter(0, flt::cutoff);
    const int res = param::ofFilter(0, flt::res);

    // Sans objet "cc" : CC 20 frequence du filtre 1, en octaves ; CC 21 resonance.
    cc(20, 0);
    CHECK(rig.synth.param(0, cutoff) == Catch::Approx(flt::minHz));
    cc(20, 127);
    CHECK(rig.synth.param(0, cutoff) == Catch::Approx(flt::maxHz));
    cc(21, 127);
    CHECK(rig.synth.param(0, res) == 1.0f);
    cc(23, 127); // hors table : rien
    // Rampe : apres un bloc, la resonance est en route, pas arrivee.
    cc(21, 0, blockSize);
    CHECK(rig.synth.param(0, res) < 1.0f);
    CHECK(rig.synth.param(0, res) > 0.0f);
    rig.render(glide, 0.0);
    CHECK(rig.synth.param(0, res) == 0.0f);
    // Le dernier venu l'emporte : un reglage pose a la main arrete la rampe.
    cc(21, 127, blockSize);
    rig.synth.setParam(0, res, 0.25f);
    rig.render(glide, 0.0);
    CHECK(rig.synth.param(0, res) == 0.25f);

    // Table du patch : un reglage a crans prend le cran le plus proche, sans rampe.
    Patch patch = parsePatch(R"({"name": "t", "cc": {"24": "fx.dist.type", "25": "bus.delay.feedback", "26": "filter1.res"}})");
    rig.synth.loadPatch(0, patch);
    const int type = findParam("fx.dist.type");
    cc(24, 127, blockSize);
    CHECK(rig.synth.param(0, type) == paramTable()[static_cast<std::size_t>(type)].max);
    cc(20, 0); // la table par defaut ne vaut plus
    CHECK(rig.synth.param(0, cutoff) == patch.params[static_cast<std::size_t>(cutoff)]);
    // Bus : le bus qui joue change, le patch n'en porte toujours pas.
    cc(25, 127, blockSize);
    CHECK(rig.synth.bus(bus::delayFeedback) == Catch::Approx(busTable()[bus::delayFeedback].max));
    CHECK(rig.synth.busOwner() == -1);
    // Un patch charge rend les valeurs du patch et les defauts du bus.
    cc(26, 127);
    rig.synth.loadPatch(0, patch);
    CHECK(rig.synth.param(0, res) == patch.params[static_cast<std::size_t>(res)]);
    CHECK(rig.synth.bus(bus::delayFeedback) == defaultBus()[bus::delayFeedback]);
}

TEST_CASE("evenement ccEntry : une entree de la table change en jeu", "[host][player][cc]")
{
    using namespace misstables;
    Rig rig;
    const int res = param::ofFilter(1, flt::res);
    Event e{Event::Kind::ccEntry, 3, 30.0f, 0.0};
    e.extra = res;
    rig.queue.push(e);
    rig.queue.push(midi(0xb0, 13, 30, 127));
    rig.render(glide, 0.0);
    CHECK(rig.synth.param(0, res) == 1.0f);
    // La table par defaut est devenue celle du patch : le CC 21 vaut toujours.
    rig.queue.push(midi(0xb0, 13, 21, 127));
    rig.render(glide, 0.0);
    CHECK(rig.synth.param(0, param::ofFilter(0, flt::res)) == 1.0f);
}

// --- Slice 33.A : sequenceur SEQ --------------------------------------------

namespace
{
    mh::seq::Step seqTrig(int note, float length)
    {
        mh::seq::Step s;
        s.notes[0] = static_cast<std::uint8_t>(note);
        s.count = 1;
        s.length = length;
        return s;
    }
}

TEST_CASE("SEQ : sans Start rien ne joue ; apres Start, chaque pas sonne a son echantillon", "[host][player][seq]")
{
    Rig rig;
    mh::seq::Set set;
    auto& part1 = set[static_cast<std::size_t>(mh::seq::trackOfPart(0))];
    part1.steps[0] = seqTrig(48, 0.5f);
    part1.steps[4] = seqTrig(60, 0.5f);
    rig.player.setSequences(set);

    // La clock tourne sans Start : silence.
    for (int i = 0; i < 24; ++i)
        rig.queue.push({Event::Kind::clock, 0, 0.0f, tickMs * i});
    rig.render(24 * tickSamples, 0.0);
    CHECK(firstSound(rig.left) == -1);
    CHECK_FALSE(rig.player.sequencer().running());

    // Start, puis une noire et demie de tops a 160 BPM : le pas 1 part au
    // premier top (100 echantillons dans le bloc), le pas 5 une noire plus
    // loin, 24 x 750 = 18 000 echantillons apres.
    const double t0 = 1000.0;
    const int lead = 100;
    const double first = t0 + lead / 48.0;
    rig.queue.push({Event::Kind::start, 0, 0.0f, t0});
    for (int i = 0; i < 25; ++i) // la file est lue dans l'ordre : pas de top au-dela de ce qui est rendu
        rig.queue.push({Event::Kind::clock, 0, 0.0f, first + tickMs * i});
    rig.render(lead + 2 * tickSamples, t0);
    CHECK(rig.player.sequencer().running());
    CHECK(firstSound(rig.left) >= lead);
    CHECK(firstSound(rig.left) <= lead + 2); // la table part de zero
    CHECK(rig.synth.activeVoices(0) == 1);

    // La note du pas 1 est relachee, celle du pas 5 n'est pas encore jouee :
    // le son repart au pas 5.
    const int done = lead + 2 * tickSamples;
    rig.render(22 * tickSamples - 200, t0 + done / 48.0);
    const int played = done + 22 * tickSamples - 200;
    CHECK(rig.player.sequencer().head(mh::seq::trackOfPart(0)) == 4); // pas 5 a venir
    // Le pas 5 tombe 200 echantillons plus loin : pas avant, a 10 echantillons pres.
    rig.render(190, t0 + played / 48.0);
    CHECK(rig.player.sequencer().head(mh::seq::trackOfPart(0)) == 4);
    rig.render(210, t0 + (played + 190) / 48.0);
    CHECK(rig.player.sequencer().head(mh::seq::trackOfPart(0)) == 5);
    CHECK(firstSound(rig.left) <= 20);
    CHECK(rig.synth.activeVoices(0) >= 1);

    // Stop : la note de la sequence est relachee, la lecture s'arrete.
    rig.queue.push({Event::Kind::stop, 0, 0.0f, t0 + (played + 400) / 48.0});
    rig.render(64, t0 + (played + 400) / 48.0);
    CHECK_FALSE(rig.player.sequencer().running());
}

TEST_CASE("SEQ : la sequence de la partie 2 joue son patch, eteinte elle se tait", "[host][player][seq]")
{
    Rig rig;
    mh::seq::Set set;
    set[static_cast<std::size_t>(mh::seq::trackOfPart(1))].steps[0] = seqTrig(48, 4.0f);
    rig.player.setSequences(set);
    rig.queue.push({Event::Kind::start, 0, 0.0f, 0.0});
    rig.queue.push({Event::Kind::clock, 0, 0.0f, 0.0});
    rig.render(256, 0.0);
    CHECK(rig.synth.activeVoices() == 0); // partie 2 eteinte

    rig.synth.loadPatch(1, misstables::defaultPatch());
    rig.queue.push({Event::Kind::start, 0, 0.0f, 1000.0});
    rig.queue.push({Event::Kind::clock, 0, 0.0f, 1000.0});
    rig.render(256, 1000.0);
    CHECK(rig.synth.activeVoices(1) == 1);
    CHECK(rig.synth.activeVoices(0) == 0);
}

TEST_CASE("SEQ : un trig pose par un pad de pas se joue au tour suivant", "[host][player][seq][pads]")
{
    Rig rig;
    Event press;
    press.kind = Event::Kind::seqPress;
    press.part = 12;       // track 13 : la partie 1
    press.note = 0;        // pas 1
    press.velocity = 100.0f;
    press.extra = 57;
    press.timeMs = 0.0;
    rig.queue.push(press);
    Event view;
    view.kind = Event::Kind::seqView;
    view.part = 12;
    view.note = 0;
    rig.queue.push(view);
    rig.render(64, 0.0);
    CHECK(rig.player.sequencer().set()[16].steps[0].notes[0] == 57);
    CHECK(rig.player.sequencer().page().steps[0] == mh::seq::stepTrig);
    CHECK(firstSound(rig.left) == -1); // transport a l'arret

    rig.queue.push({Event::Kind::start, 0, 0.0f, 100.0});
    rig.queue.push({Event::Kind::clock, 0, 0.0f, 100.0});
    rig.render(256, 100.0);
    CHECK(rig.synth.activeVoices(0) == 1);
    CHECK(rig.player.sequencer().page().head == 0);

    // Appui bref sur le pas pose : retire.
    press.timeMs = 200.0;
    rig.queue.push(press);
    Event release;
    release.kind = Event::Kind::seqRelease;
    release.part = 12;
    release.note = 0;
    release.timeMs = 201.0;
    rig.queue.push(release);
    rig.render(128, 200.0);
    CHECK(rig.player.sequencer().page().steps[0] == mh::seq::stepEmpty);
}

TEST_CASE("metronome : un clic par temps tant que la lecture tourne, rien a l'arret", "[host][player]")
{
    Rig rig;
    // 120 BPM : un top toutes les 20,833 ms. Start, puis 30 tops (un temps et quart).
    const double top = 60000.0 / (24.0 * 120.0);
    Event on;
    on.kind = Event::Kind::metronome;
    on.note = 1;
    on.timeMs = 1000.0;
    rig.queue.push(on);
    rig.queue.push({Event::Kind::start, 0, 0.0f, 1000.0});
    for (int i = 0; i < 30; ++i)
        rig.queue.push({Event::Kind::clock, 0, 0.0f, 1000.0 + top * (i + 1)});
    const int frames = static_cast<int>(0.7 * misstables::sampleRate);
    rig.render(frames, 1000.0);
    float peak = 0.0f;
    for (float x : rig.left)
        peak = std::max(peak, std::fabs(x));
    CHECK(peak > 0.05f);
    CHECK(peak <= 0.1259f); // -18 dBFS en crete
    CHECK(rig.left == rig.right);

    // Sans le message, ou lecture arretee : silence.
    Rig quiet;
    quiet.queue.push({Event::Kind::start, 0, 0.0f, 1000.0});
    for (int i = 0; i < 30; ++i)
        quiet.queue.push({Event::Kind::clock, 0, 0.0f, 1000.0 + top * (i + 1)});
    quiet.render(frames, 1000.0);
    CHECK(firstSound(quiet.left) == -1);
    Rig stopped;
    stopped.queue.push(on);
    for (int i = 0; i < 30; ++i)
        stopped.queue.push({Event::Kind::clock, 0, 0.0f, 1000.0 + top * (i + 1)});
    stopped.render(frames, 1000.0);
    CHECK(firstSound(stopped.left) == -1);
}
