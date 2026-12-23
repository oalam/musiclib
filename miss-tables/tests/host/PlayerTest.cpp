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

    REQUIRE_FALSE(mh::fromMidi(0xb0, 7, 64, 9.0, e));  // autre CC
    REQUIRE_FALSE(mh::fromMidi(0xfa, 0, 0, 9.0, e));   // start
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
