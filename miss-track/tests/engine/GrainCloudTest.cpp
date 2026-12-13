#include "engine/GrainCloud.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <string_view>
#include <vector>

using Catch::Approx;
using misstrack::GrainCloud;
using misstrack::SlicePlayer;
namespace param = misstrack::param;

namespace
{
    constexpr double rate = 48000.0;
    constexpr int length = 144000; // boucle de 2 mesures a 160 BPM
    using Taps = std::array<SlicePlayer::Tap, GrainCloud::voices>;

    struct Rig
    {
        GrainCloud cloud;
        Taps taps {};
        float loopGain = 0.0f;
        int position = 0, count = 0;

        Rig() { cloud.prepare (rate); }

        /** Avance de `samples` echantillons, la boucle lue a vitesse d'origine. */
        void run (int samples)
        {
            for (int i = 0; i < samples; ++i)
            {
                count = cloud.next (position, length, taps, loopGain);
                position = (position + 1) % length;
            }
        }

        float sum() const
        {
            float s = 0.0f;
            for (int i = 0; i < count; ++i)
                s += taps[(std::size_t) i].gain;
            return s;
        }
    };

    /** Ecart entre deux rangs de la boucle, par le plus court chemin. */
    int distance (int a, int b)
    {
        const int d = std::abs (a - b) % length;
        return std::min (d, length - d);
    }
}

TEST_CASE ("GRAIN et GRAIN2 : etage de lecture, GRAIN2 second de GRAIN, de 20 a 250 ms, 80 ms par defaut", "[grain]")
{
    REQUIRE (param::principal (param::grain2) == param::grain);
    REQUIRE (param::second[param::grain2]);
    REQUIRE_FALSE (param::second[param::grain]);
    REQUIRE (param::stage[param::grain] == param::Stage::read);
    REQUIRE (param::neutral (param::grain) == 0);
    REQUIRE (param::grainMs (0.0) == Approx (20.0));
    REQUIRE (param::grainMs (1.0) == Approx (250.0));
    REQUIRE (param::grainMs (param::value (param::grain2, param::neutral (param::grain2))) == Approx (80.0).margin (0.5));
    char text[8];
    REQUIRE (param::valueText (param::grain2, param::value (param::grain2, param::neutral (param::grain2)), text, sizeof text));
    REQUIRE (std::string_view (text) == "80MS");
}

TEST_CASE ("GRAIN a 0 : aucune prise, la boucle a un gain de 1 exactement, quelle que soit la taille", "[grain]")
{
    Rig rig;
    for (float size : { 0.0f, 0.5f, 1.0f })
    {
        rig.cloud.set (0.0f, size);
        rig.run (4800);
        REQUIRE (rig.count == 0);
        REQUIRE (rig.loopGain == 1.0f);
        REQUIRE_FALSE (rig.cloud.frozen());
    }
}

TEST_CASE ("GRAIN a fond : le point se fige, la boucle s'efface, 4 grains se recouvrent autour du point", "[grain]")
{
    Rig rig;
    rig.run (30000);
    rig.cloud.set (1.0f, 0.5f); // grains de 20 x 12,5^0,5 = 70,7 ms : 3 394 echantillons
    const int size = (int) std::lround (0.001 * param::grainMs (0.5) * rate);
    rig.run (1);
    REQUIRE (rig.cloud.frozen());
    REQUIRE (rig.cloud.point() == 30000);

    rig.run (9600); // lissage passe, nappe etablie
    REQUIRE (rig.loopGain < 0.01f);
    for (int i = 0; i < 4 * size; ++i)
    {
        rig.run (1);
        REQUIRE (rig.count == GrainCloud::voices);
        REQUIRE (rig.sum() == Approx (2.0f * GrainCloud::level).margin (0.02)); // 4 cloches decalees d'un quart : somme 2
        for (int k = 0; k < rig.count; ++k) // depart a moins d'un grain du point, lu sur un grain
            REQUIRE (distance (rig.taps[(std::size_t) k].pos, 30000) <= 2 * size);
    }
    REQUIRE (rig.cloud.point() == 30000); // la boucle avance, le point ne bouge pas
}

TEST_CASE ("GRAIN a mi-course : boucle et nappe se croisent a puissance constante", "[grain]")
{
    Rig rig;
    rig.cloud.set (0.5f, 0.5f);
    rig.run (19200);
    const float wet = rig.sum() / (2.0f * GrainCloud::level);
    REQUIRE (rig.loopGain == Approx (std::sqrt (0.5f)).margin (0.01));
    REQUIRE (rig.loopGain * rig.loopGain + wet * wet == Approx (1.0f).margin (0.03));
}

TEST_CASE ("GRAIN revenu a 0 : le point est relache, le depart suivant en prend un nouveau", "[grain]")
{
    Rig rig;
    rig.run (10000);
    rig.cloud.set (1.0f, 0.0f);
    rig.run (4800);
    REQUIRE (rig.cloud.point() == 10000);
    rig.cloud.set (0.0f, 0.0f);
    rig.run (9600);
    REQUIRE_FALSE (rig.cloud.frozen());
    REQUIRE (rig.count == 0);
    REQUIRE (rig.loopGain == 1.0f);
    rig.cloud.set (1.0f, 0.0f);
    rig.run (1);
    REQUIRE (rig.cloud.point() == 10000 + 4800 + 9600);
}

TEST_CASE ("GRAIN2 : un depart tous les quarts de grain ; le meme tirage a chaque gel", "[grain]")
{
    auto starts = [] (float size)
    {
        Rig rig;
        rig.cloud.set (1.0f, size);
        std::vector<int> at;
        for (int i = 0; i < 48000; ++i)
        {
            rig.run (1);
            at.push_back (rig.count > 0 ? rig.taps[0].pos : -1);
        }
        return at;
    };
    REQUIRE (starts (0.3f) == starts (0.3f)); // reproductible
    REQUIRE (starts (0.3f) != starts (0.9f));

    // 20 ms : 960 echantillons par grain, un depart tous les 240. Sur 1 s, la nappe ne s'interrompt pas.
    Rig rig;
    rig.cloud.set (1.0f, 0.0f);
    rig.run (9600);
    for (int i = 0; i < 4800; ++i)
    {
        rig.run (1);
        REQUIRE (rig.count == GrainCloud::voices);
    }
}

TEST_CASE ("nouvelle boucle : le point est relache et les grains s'arretent", "[grain]")
{
    Rig rig;
    rig.cloud.set (1.0f, 0.5f);
    rig.run (9600);
    REQUIRE (rig.cloud.frozen());
    rig.cloud.release();
    REQUIRE_FALSE (rig.cloud.frozen());
    rig.position = 500;
    rig.run (1);
    REQUIRE (rig.cloud.point() == 500); // GRAIN toujours en circuit : il fige la nouvelle boucle
}
