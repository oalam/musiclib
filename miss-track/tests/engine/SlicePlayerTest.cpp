#include "engine/SlicePlayer.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <cstdlib>

using misstrack::ClockFollower;
using misstrack::SlicePlayer;

namespace
{
    constexpr double rate = 48000.0;
    constexpr int length = 144000; // 2 mesures capturees a 160 BPM
    constexpr int slice = 4500;    // une double croche a 160 BPM

    /** Clock simulee a periode reglable et lecteur d'une boucle de 2 mesures
        dont l'echantillon 0 tombe a l'instant 0, sur le tic 96 : la clock tourne
        depuis une mesure, comme a toute capture. */
    struct Rig
    {
        ClockFollower clock;
        SlicePlayer player;
        std::int64_t now = 0;
        double nextTick = 0.0;
        double period = 750.0; // echantillons par tic
        std::array<SlicePlayer::Tap, 2> taps {};
        int count = 0;

        explicit Rig (double periodSamples) : period (periodSamples)
        {
            clock.prepare (rate);
            clock.start();
            nextTick = -96.0 * period;
            player.prepare (rate);
            feed();
            player.begin (length, 2, 0, 96, clock);
        }

        void feed()
        {
            while (nextTick <= (double) now)
            {
                clock.tick (nextTick);
                nextTick += period;
            }
        }

        void step()
        {
            feed();
            count = player.next (now, clock, taps);
            ++now;
        }

        void runTo (std::int64_t t)
        {
            while (now < t)
                step();
        }

        /** Instant du debut de la tranche `k`, arrondi comme dans le lecteur. */
        std::int64_t boundary (int k) const { return (std::int64_t) std::llround (6.0 * k * period); }
    };

    double periodAt (double bpm) { return rate * 60.0 / (24.0 * bpm); }
}

TEST_CASE ("tempo de la capture : une prise, gain 1, lecture continue sur 3 tours", "[slice]")
{
    Rig rig (750.0);
    for (std::int64_t i = 0; i < 3 * length; ++i)
    {
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (rig.taps[0].gain == 1.0f);
        REQUIRE (rig.taps[0].pos == (int) (i % length));
    }
}

TEST_CASE ("tempo plus rapide : chaque tranche sort a plein gain sur son tic, apres un fondu", "[slice]")
{
    Rig rig (periodAt (170.0));
    for (int k = 1; k <= 3 * 32; ++k) // 3 tours de boucle
    {
        rig.runTo (rig.boundary (k) - 40); // dans le fondu d'entree
        rig.step();
        REQUIRE (rig.count == 2);
        REQUIRE (std::abs (rig.taps[0].gain + rig.taps[1].gain - 1.0f) < 1.0e-3f);

        rig.runTo (rig.boundary (k));
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (rig.taps[0].gain == 1.0f);
        REQUIRE (std::abs (rig.taps[0].pos - (k % 32) * slice) <= 1);
    }
}

TEST_CASE ("tempo plus lent, fin a l'envers : la lecture rebrousse chemin dans le trou", "[slice]")
{
    Rig rig (periodAt (142.0));
    const std::int64_t end = rig.boundary (4) + slice;
    rig.runTo (end + 20);
    rig.step();
    const auto first = rig.taps[0];
    rig.runTo (end + 120);
    rig.step();
    REQUIRE (rig.count == 1);
    REQUIRE (rig.taps[0].pos == first.pos - 100);
    REQUIRE (rig.taps[0].pos < 5 * slice); // reste dans la tranche jouee
    REQUIRE (rig.taps[0].gain < first.gain);

    for (int k = 5; k <= 3 * 32; ++k) // et chaque tranche repart a plein gain sur son tic, 3 tours
    {
        rig.runTo (rig.boundary (k));
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (rig.taps[0].gain == 1.0f);
        REQUIRE (std::abs (rig.taps[0].pos - (k % 32) * slice) <= 1);
    }
}

TEST_CASE ("saut de 160 a 142 BPM : les tranches repartent sur leur tic en moins d'une mesure", "[slice]")
{
    Rig rig (750.0);
    rig.runTo (96 * 750); // une mesure a 160
    rig.period = periodAt (142.0);
    const double origin = rig.nextTick - 96 * rig.period; // instant qu'aurait le tic 0 a 142 BPM
    for (int k = 32; k <= 64; ++k) // la mesure qui suit celle du saut, et la suivante
    {
        const auto t = (std::int64_t) std::llround (origin + 6.0 * k * rig.period);
        rig.runTo (t + 100);
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (std::abs (rig.taps[0].pos - ((k % 32) * slice + 100)) <= 48); // a moins de 1 ms
    }
}

TEST_CASE ("clock arretee : les tranches continuent au dernier tempo, un Start repart du debut", "[slice]")
{
    Rig rig (periodAt (170.0));
    rig.runTo (rig.boundary (40) + 100);
    rig.clock.stop();
    rig.nextTick = 1.0e15; // plus de tics
    for (int k = 41; k <= 80; ++k)
    {
        rig.runTo (rig.boundary (k) + 50);
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (std::abs (rig.taps[0].pos - ((k % 32) * slice + 50)) <= 48);
    }

    rig.clock.start();
    rig.player.resync (rig.clock, true);
    rig.nextTick = (double) rig.now;
    rig.step();
    const std::int64_t started = rig.now;
    rig.runTo (started + 200);
    rig.step();
    REQUIRE (rig.count == 1);
    REQUIRE (std::abs (rig.taps[0].pos - 200) <= 48);
}

//==============================================================================
// Slice 3.C : vitesse et retrig.

TEST_CASE ("lois de SPD et de RTRG", "[slice][speed][retrig]")
{
    REQUIRE (SlicePlayer::speedOf (0.0f) == 1.0);
    REQUIRE (SlicePlayer::speedOf (1.0f) == 2.0);
    REQUIRE (SlicePlayer::speedOf (0.5f) == 1.5);
    REQUIRE (SlicePlayer::speedOf (-0.5f) == 0.0);
    REQUIRE (SlicePlayer::speedOf (-1.0f) == -1.0);

    REQUIRE (SlicePlayer::retrigCountOf (0.0f) == 1);
    REQUIRE (SlicePlayer::retrigCountOf (0.01f) == 2);
    REQUIRE (SlicePlayer::retrigCountOf (0.2f) == 3);
    REQUIRE (SlicePlayer::retrigCountOf (0.4f) == 4);
    REQUIRE (SlicePlayer::retrigCountOf (0.6f) == 8);
    REQUIRE (SlicePlayer::retrigCountOf (1.0f) == 16);
}

namespace
{
    /** Avance de la tete de lecture sur `steps` echantillons, ramenee autour de 0. */
    int travel (Rig& rig, int steps)
    {
        rig.step();
        const int from = rig.taps[0].pos;
        for (int i = 0; i < steps; ++i)
        {
            rig.step();
            REQUIRE (rig.count == 1);
            REQUIRE (rig.taps[0].gain == 1.0f);
        }
        int d = (rig.taps[0].pos - from) % length;
        if (d > length / 2)  d -= length;
        if (d < -length / 2) d += length;
        return d;
    }
}

TEST_CASE ("SPD a droite : la boucle defile deux fois plus vite, sans repartir aux tranches", "[slice][speed]")
{
    Rig rig (750.0);
    rig.player.setSpeed (1.0f);
    rig.runTo (4 * slice); // vitesse posee
    for (int k = 5; k <= 70; k += 5)
    {
        rig.runTo (rig.boundary (k) - 1000); // a cheval sur un debut de tranche
        REQUIRE (travel (rig, 2000) == 4000);
    }
}

TEST_CASE ("SPD a mi-vitesse : prises entre deux echantillons", "[slice][speed]")
{
    Rig rig (750.0);
    rig.player.setSpeed (-0.25f); // vitesse 0,5
    rig.runTo (4 * slice);
    rig.runTo (rig.boundary (6) - 1000);
    REQUIRE (travel (rig, 2000) == 1000);
    const float frac = rig.taps[0].frac;
    rig.step();
    REQUIRE (std::abs (rig.taps[0].frac - frac) == 0.5f);
}

TEST_CASE ("SPD en butee gauche : la boucle defile a l'envers", "[slice][speed]")
{
    Rig rig (750.0);
    rig.player.setSpeed (-1.0f);
    rig.runTo (4 * slice);
    for (int k = 5; k <= 70; k += 5)
    {
        rig.runTo (rig.boundary (k) - 1000);
        REQUIRE (travel (rig, 2000) == -2000);
    }
}

TEST_CASE ("SPD hors du centre a un autre tempo : la bande ne s'eteint pas dans un comblement", "[slice][speed]")
{
    Rig rig (periodAt (142.0));
    rig.runTo (rig.boundary (4) + slice + 100); // dans le trou comble a l'envers
    rig.player.setSpeed (0.5f);
    rig.runTo (rig.boundary (8));
    REQUIRE (travel (rig, 20000) == 30000);
}

TEST_CASE ("SPD a l'arret de la bande : silence", "[slice][speed]")
{
    Rig rig (750.0);
    rig.player.setSpeed (-0.5f);
    rig.runTo (8 * slice);
    for (int i = 0; i < 2 * slice; ++i)
    {
        rig.step();
        for (int t = 0; t < rig.count; ++t)
            REQUIRE (rig.taps[(std::size_t) t].gain == 0.0f);
    }
}

TEST_CASE ("SPD revenu au centre : la lecture redevient continue, sans interpolation", "[slice][speed]")
{
    Rig rig (750.0);
    rig.player.setSpeed (0.7f);
    rig.runTo (5 * slice + 300);
    rig.player.setSpeed (0.0f);
    rig.runTo (8 * slice);
    for (std::int64_t i = rig.now; i < 8 * slice + length; ++i)
    {
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (rig.taps[0].gain == 1.0f);
        REQUIRE (rig.taps[0].frac == 0.0f);
        REQUIRE (rig.taps[0].pos == (int) (i % length));
    }
}

TEST_CASE ("RTRG : le debut de la croche est repete 4 fois, chaque grain sur son instant", "[slice][retrig]")
{
    Rig rig (750.0);
    rig.player.setRetrig (0.4f); // 4 grains par croche : 2 250 echantillons
    rig.runTo (2 * slice);
    for (int d = 2; d <= 40; ++d) // croches, plus de 2 tours
        for (int j = 0; j < 4; ++j)
        {
            rig.runTo (d * 9000 + j * 2250 + 100);
            rig.step();
            REQUIRE (rig.count == 1);
            REQUIRE (rig.taps[0].gain == 1.0f);
            REQUIRE (rig.taps[0].pos == (d % 16) * 9000 + 100);
        }
}

TEST_CASE ("RTRG a fond : 16 grains par croche, y compris a un autre tempo", "[slice][retrig]")
{
    for (double bpm : { 160.0, 142.0, 170.0 })
    {
        Rig rig (periodAt (bpm));
        rig.player.setRetrig (1.0f);
        rig.runTo (rig.boundary (4));
        for (int d = 3; d <= 36; ++d)
            for (int j : { 0, 5, 15 })
            {
                rig.runTo ((std::int64_t) std::llround ((12.0 * d + 0.75 * j) * rig.period) + 50);
                rig.step();
                REQUIRE (rig.taps[rig.count - 1].gain == 1.0f);
                REQUIRE (std::abs (rig.taps[rig.count - 1].pos - ((d % 16) * 9000 + 50)) <= 1);
            }
    }
}

TEST_CASE ("RTRG, division du menu : a la noire et a la triple croche, chaque grain sur son instant", "[slice][retrig][menu]")
{
    for (double bpm : { 160.0, 142.0, 170.0 })
    {
        Rig quarter (periodAt (bpm));
        quarter.player.setRetrigTicks (24);
        quarter.player.setRetrig (0.4f); // 4 grains par noire : une double croche chacun
        quarter.runTo (quarter.boundary (8));
        for (int d = 2; d <= 20; ++d)
            for (int j = 0; j < 4; ++j)
            {
                quarter.runTo ((std::int64_t) std::llround ((24.0 * d + 6.0 * j) * quarter.period) + 100);
                quarter.step();
                REQUIRE (quarter.taps[quarter.count - 1].gain == 1.0f);
                REQUIRE (std::abs (quarter.taps[quarter.count - 1].pos - ((d % 8) * 18000 + 100)) <= 1);
            }

        Rig fine (periodAt (bpm));
        fine.player.setRetrigTicks (3);
        fine.player.setRetrig (1.0f); // 16 grains par triple croche : 3 / 16 de tic, 141 echantillons a 160 BPM
        fine.runTo (fine.boundary (4));
        for (int d = 12; d <= 140; d += 7)
            for (int j : { 0, 5, 15 })
            {
                // 20 echantillons apres l'instant : a 170 BPM le grain suivant entre en fondu des le 36e
                fine.runTo ((std::int64_t) std::llround ((3.0 * d + 0.1875 * j) * fine.period) + 20);
                fine.step();
                REQUIRE (fine.taps[fine.count - 1].gain == 1.0f);
                REQUIRE (std::abs (fine.taps[fine.count - 1].pos - ((d % 64) * 2250 + 20)) <= 1);
            }
    }
}

TEST_CASE ("RTRG revenu a zero : la lecture redevient continue", "[slice][retrig]")
{
    Rig rig (750.0);
    rig.player.setRetrig (0.7f);
    rig.runTo (5 * slice + 300);
    rig.player.setRetrig (0.0f);
    rig.runTo (8 * slice);
    for (std::int64_t i = rig.now; i < 8 * slice + length; ++i)
    {
        rig.step();
        REQUIRE (rig.count == 1);
        REQUIRE (rig.taps[0].gain == 1.0f);
        REQUIRE (rig.taps[0].pos == (int) (i % length));
    }
}

// ---- Lot 2 : mode ROLL, RTRG2, SCAT (SPEC.md, « Slice 10 », 10.E)

namespace
{
    constexpr int barSamples = 72000; // une mesure a 160 BPM
    double read (const SlicePlayer::Tap& tap) { return (double) tap.pos + (double) tap.frac; }
}

TEST_CASE ("ROLL, cycle de 1 mesure : chaque noire repetee 1, 2, 4 puis 8 fois, chaque grain sur son instant", "[slice][roll]")
{
    Rig rig (750.0);
    rig.player.setRoll (true);
    rig.player.setRetrig (1.0f);
    rig.runTo (barSamples);
    for (int b = 1; b <= 4; ++b) // 2 tours de la boucle
        for (int q = 0; q < 4; ++q)
            for (int r = 0; r < (1 << q); ++r)
            {
                const int beat = b * barSamples + q * 18000;
                rig.runTo (beat + r * (18000 >> q) + 100);
                rig.step();
                REQUIRE (rig.count == 1);
                REQUIRE (rig.taps[0].gain == 1.0f);
                REQUIRE (rig.taps[0].pos == beat % length + 100);
            }
}

TEST_CASE ("ROLL : cycles de 4 et de 2 mesures cales sur le Start, rejoints en cours ; a 0, hors circuit", "[slice][roll]")
{
    using misstrack::param::rollBars;
    REQUIRE (rollBars (0.0f) == 0);
    REQUIRE (rollBars (0.2f) == 4);
    REQUIRE (rollBars (0.5f) == 2);
    REQUIRE (rollBars (0.9f) == 1);

    // La boucle part a l'instant 0, sur le tic 96 : deuxieme quart d'un cycle de 4 mesures compte depuis le Start.
    Rig four (750.0);
    four.player.setRoll (true);
    four.player.setRetrig (0.2f);
    four.runTo (18000 + 9000 + 100); // 2 repetitions par noire : le second grain de la deuxieme noire
    four.step();
    REQUIRE (four.taps[four.count - 1].pos == 18000 + 100);
    four.runTo (3 * barSamples + 18000 + 100); // tic 384 : un nouveau cycle, premier quart, lecture telle quelle
    four.step();
    REQUIRE (four.count == 1);
    REQUIRE (four.taps[0].pos == (3 * barSamples + 18000) % length + 100);
    four.runTo (6 * barSamples + 18000 + 3 * 2250 + 100); // dernier quart : 8 repetitions par noire
    four.step();
    REQUIRE (four.taps[four.count - 1].pos == (6 * barSamples + 18000) % length + 100);

    Rig two (750.0); // cycle de 2 mesures : tics 96 a 192, la seconde moitie, 4 puis 8 repetitions
    two.player.setRoll (true);
    two.player.setRetrig (0.5f);
    two.runTo (18000 + 3 * 4500 + 100);
    two.step();
    REQUIRE (two.taps[two.count - 1].pos == 18000 + 100);
    two.runTo (36000 + 18000 + 7 * 2250 + 100);
    two.step();
    REQUIRE (two.taps[two.count - 1].pos == 36000 + 18000 + 100);

    Rig off (750.0);
    off.player.setRoll (true);
    off.player.setRetrig (0.0f);
    for (std::int64_t i = 0; i < 2 * length; ++i)
    {
        off.step();
        REQUIRE (off.count == 1);
        REQUIRE (off.taps[0].pos == (int) (i % length));
    }
}

TEST_CASE ("RTRG2 : chaque repetition plus basse, la derniere a la baisse reglee, retour a l'origine a la division suivante", "[slice][retrig]")
{
    for (const float drop : { 1.0f, 0.5f })
        for (const float retrig : { 0.1f, 0.4f, 0.6f }) // 2, 4 et 8 repetitions par croche
        {
            Rig rig (750.0);
            rig.player.setRetrig (retrig);
            rig.player.setRetrigDrop (drop);
            const int n = SlicePlayer::retrigCountOf (retrig);
            const int grain = 9000 / n;
            rig.runTo (2 * 9000);
            for (int d = 2; d <= 20; ++d)
                for (int k = 0; k < n; ++k)
                {
                    const double speed = std::pow (2.0, -2.0 * drop * k / (n - 1)); // 24 demi-tons a fond, en parts egales
                    rig.runTo (d * 9000 + k * grain + 500);
                    rig.step();
                    const auto& tap = rig.taps[rig.count - 1];
                    REQUIRE (tap.gain == 1.0f);
                    REQUIRE (std::abs (read (tap) - ((d % 16) * 9000 + 500 * speed)) <= 1.0);
                    if (k == 0)
                        REQUIRE (tap.frac == 0.0f); // la premiere repetition a la hauteur d'origine
                }
        }
}

TEST_CASE ("SCAT : la double croche deplacee est prise dans la meme mesure, celles en place ne bougent pas", "[slice][scat]")
{
    SlicePlayer::Scatter pattern;
    pattern.move.fill (0.99f);
    pattern.flip.fill (0.99f);
    pattern.move[2] = 0.3f;
    pattern.source[2] = 5;
    pattern.flip[2] = 0.5f;
    pattern.move[7] = 0.6f;
    pattern.source[7] = 1;

    Rig rig (750.0);
    rig.player.setScatterPattern (pattern);
    rig.player.setScatter (0.5f, 0.0f);
    auto at = [&rig] (int bar, int slot, int offset)
    {
        rig.runTo ((std::int64_t) (bar * 16 + slot) * slice + offset);
        rig.step();
        return rig.taps[rig.count - 1];
    };
    for (int bar = 1; bar <= 4; ++bar) // 2 tours de la boucle de 2 mesures
    {
        const int base = (bar % 2) * 16;
        REQUIRE (at (bar, 2, 200).pos == (base + 5) * slice + 200); // la 3e double croche lit la 6e de sa mesure
        REQUIRE (at (bar, 2, 200).gain == 1.0f);
        REQUIRE (at (bar, 3, 200).pos == (base + 3) * slice + 200); // la suivante est a sa place
        REQUIRE (at (bar, 7, 200).pos == (base + 7) * slice + 200); // seuil 0,6 : pas encore deplacee
    }

    rig.player.setScatter (0.7f, 0.0f); // le parametre monte : une de plus, la premiere garde sa source
    for (int bar = 5; bar <= 6; ++bar)
    {
        const int base = (bar % 2) * 16;
        REQUIRE (at (bar, 2, 200).pos == (base + 5) * slice + 200);
        REQUIRE (at (bar, 7, 200).pos == (base + 1) * slice + 200);
    }

    rig.player.setScatter (0.7f, 0.6f); // SCAT2 : la 3e est lue de sa fin vers son debut, la 8e reste a l'endroit
    for (int bar = 7; bar <= 8; ++bar)
    {
        const int base = (bar % 2) * 16;
        REQUIRE (at (bar, 2, 200).pos == (base + 5) * slice + slice - 1 - 200);
        REQUIRE (at (bar, 2, 201).pos == (base + 5) * slice + slice - 1 - 201);
        REQUIRE (at (bar, 7, 200).pos == (base + 1) * slice + 200);
    }
}

TEST_CASE ("SCAT a 0 : rien ne bouge, meme avec SCAT2 a fond ; avec RTRG, le grain repete est celui de la source", "[slice][scat]")
{
    SlicePlayer::Scatter pattern; // seuils a 0 : tout est deplace des que SCAT quitte 0, tout a l'envers des que SCAT2 quitte 0
    for (std::size_t i = 0; i < pattern.source.size(); ++i)
        pattern.source[i] = (std::uint8_t) ((i + 4) % 16);

    Rig still (750.0);
    still.player.setScatterPattern (pattern);
    still.player.setScatter (0.0f, 1.0f);
    for (std::int64_t i = 0; i < 2 * length; ++i)
    {
        still.step();
        REQUIRE (still.count == 1);
        REQUIRE (still.taps[0].pos == (int) (i % length));
    }

    Rig both (750.0);
    both.player.setScatterPattern (pattern);
    both.player.setScatter (1.0f, 0.0f);
    both.player.setRetrig (0.4f); // 4 grains par croche
    both.runTo (2 * 9000);
    for (int d = 2; d <= 20; ++d)
        for (int j = 0; j < 4; ++j)
        {
            both.runTo (d * 9000 + j * 2250 + 100);
            both.step();
            const int bar = (d / 8) % 2, slot = (d % 8) * 2;
            REQUIRE (both.taps[both.count - 1].pos == (bar * 16 + (slot + 4) % 16) * slice + 100);
        }
}

TEST_CASE ("motif de SCAT : seuils de 0 a 1, source jamais sur place, part deplacee proche de la valeur", "[slice][scat]")
{
    std::uint32_t state = 0x5ca77e41u;
    int moved = 0, flipped = 0;
    SlicePlayer::Scatter previous;
    int redrawn = 0;
    for (int draw = 0; draw < 64; ++draw) // 64 x 16 = 1024 doubles croches
    {
        const auto pattern = SlicePlayer::drawScatter (state);
        for (std::size_t slot = 0; slot < pattern.source.size(); ++slot)
        {
            REQUIRE (pattern.move[slot] >= 0.0f);
            REQUIRE (pattern.move[slot] < 1.0f);
            REQUIRE (pattern.source[slot] < 16);
            REQUIRE (pattern.source[slot] != slot);
            moved += pattern.move[slot] < 0.5f ? 1 : 0;
            flipped += pattern.flip[slot] < 0.25f ? 1 : 0;
        }
        redrawn += pattern.source != previous.source ? 1 : 0;
        previous = pattern;
    }
    REQUIRE (std::abs (moved - 512) <= 64);   // 50 % de 1024, a 6 points pres
    REQUIRE (std::abs (flipped - 256) <= 64); // 25 %
    REQUIRE (redrawn == 64);                  // chaque tirage donne un autre motif
}

TEST_CASE ("ROLL : le cycle se compte depuis l'origine donnee, pas depuis le Start", "[slice][roll]")
{
    // La boucle part a l'instant 0, sur le tic 96. Origine au tic 96 : l'instant 0 ouvre un cycle de 4 mesures.
    Rig rig (750.0);
    rig.player.setRoll (true);
    rig.player.setRetrig (0.2f);
    rig.player.setRollOrigin (96);
    rig.runTo (18000 + 9000 + 100); // premier quart : lecture telle quelle (depuis le Start : 2 repetitions par noire)
    rig.step();
    REQUIRE (rig.count == 1);
    REQUIRE (rig.taps[0].pos == 18000 + 9000 + 100);
    rig.runTo (barSamples + 18000 + 9000 + 100); // deuxieme quart : 2 repetitions par noire, le second grain de la noire
    rig.step();
    REQUIRE (rig.taps[rig.count - 1].pos == (barSamples + 18000) % length + 100);
}
