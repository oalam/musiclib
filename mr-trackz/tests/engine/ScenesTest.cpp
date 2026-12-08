#include "engine/Scenes.h"

#include <catch2/catch_test_macros.hpp>

using mrtrackz::Scenes;
namespace param = mrtrackz::param;

namespace
{
    /** Scene 01 en A, 02 en B : le point de depart de la plupart des tests. */
    Scenes placed()
    {
        Scenes s;
        s.select (Scenes::a, 1);
        s.select (Scenes::b, 2);
        return s;
    }
}

TEST_CASE ("au lancement : les deux emplacements vides, sans verrou", "[scenes]")
{
    Scenes s;
    REQUIRE (s.empty (Scenes::a));
    REQUIRE (s.empty (Scenes::b));
    REQUIRE (s.slot (Scenes::b) == Scenes::none);
    for (int i = 0; i < param::count; ++i)
    {
        REQUIRE_FALSE (s.locked (Scenes::a, i));
        REQUIRE_FALSE (s.locked (Scenes::b, i));
    }
}

TEST_CASE ("sans verrou le fader ne touche pas le parametre", "[scenes]")
{
    Scenes s = placed();
    for (float x : { 0.0f, 0.3f, 1.0f })
        REQUIRE (s.blend (param::kill, 300, x) == 300.0f);
}

TEST_CASE ("verrous en A et en B : interpolation entre les deux, la valeur courante ne compte plus", "[scenes]")
{
    Scenes s = placed();
    s.lock (Scenes::a, param::filt, 112);
    s.lock (Scenes::b, param::filt, 912);
    REQUIRE (s.blend (param::filt, 512, 0.0f) == 112.0f);
    REQUIRE (s.blend (param::filt, 512, 0.5f) == 512.0f); // 112 + 0,5 x 800 : le neutre a mi-course
    REQUIRE (s.blend (param::filt, 0, 1.0f) == 912.0f);
}

TEST_CASE ("verrou d'un seul cote : de la valeur courante a la valeur verrouillee", "[scenes]")
{
    Scenes s = placed();
    s.lock (Scenes::b, param::kill, 1024);
    REQUIRE (s.blend (param::kill, 200, 0.0f) == 200.0f);
    REQUIRE (s.blend (param::kill, 200, 0.25f) == 406.0f); // 200 + 0,25 x 824
    REQUIRE (s.blend (param::kill, 200, 1.0f) == 1024.0f);

    s.clear (Scenes::b, param::kill); // CLEAR : le fader ne le touche plus
    REQUIRE (s.blend (param::kill, 200, 1.0f) == 200.0f);
}

TEST_CASE ("les verrous appartiennent a la scene, pas a l'emplacement ; butees de 01 a 16", "[scenes]")
{
    Scenes s = placed();
    s.lock (Scenes::b, param::rev, 5000); // borne a la course
    REQUIRE (s.lockValue (Scenes::b, param::rev) == param::course);

    s.select (Scenes::b, 1); // scene 03 en B : vide
    REQUIRE (s.slot (Scenes::b) == 2);
    REQUIRE_FALSE (s.locked (Scenes::b, param::rev));

    s.select (Scenes::a, 1); // scene 02 en A : elle porte le verrou pose plus haut
    REQUIRE (s.locked (Scenes::a, param::rev));

    s.select (Scenes::b, 40);
    REQUIRE (s.slot (Scenes::b) == 15);
    s.select (Scenes::a, -40);
    REQUIRE (s.slot (Scenes::a) == Scenes::none); // un cran sous 01 : emplacement vide
    s.select (Scenes::a, 1);
    REQUIRE (s.slot (Scenes::a) == 0);
}

TEST_CASE ("emplacement vide : rien ne s'y verrouille, le vider ne touche pas la scene", "[scenes]")
{
    Scenes s;
    s.lock (Scenes::b, param::kill, 800); // B vide : sans effet
    s.select (Scenes::b, 1);
    REQUIRE_FALSE (s.locked (Scenes::b, param::kill));

    s.lock (Scenes::b, param::kill, 800); // scene 01 en B
    s.release (Scenes::b);
    REQUIRE (s.empty (Scenes::b));
    REQUIRE_FALSE (s.locked (Scenes::b, param::kill));
    REQUIRE (s.blend (param::kill, 200, 1.0f) == 200.0f); // le cote vide vaut la valeur courante
    s.clearAll (Scenes::b);                               // rien a vider
    s.clear (Scenes::b, param::kill);

    s.select (Scenes::a, 1); // la scene 01 revient, en A, avec son verrou
    REQUIRE (s.locked (Scenes::a, param::kill));
    REQUIRE (s.lockValue (Scenes::a, param::kill) == 800);
}

TEST_CASE ("clearAll vide la scene de l'emplacement, et elle seule", "[scenes]")
{
    Scenes s = placed();
    s.lock (Scenes::a, 0, 100);
    s.lock (Scenes::a, 5, 900);
    s.lock (Scenes::b, 5, 300);
    s.clearAll (Scenes::a);
    for (int i = 0; i < mrtrackz::param::count; ++i)
        REQUIRE_FALSE (s.locked (Scenes::a, i));
    REQUIRE (s.locked (Scenes::b, 5));
    REQUIRE (s.lockValue (Scenes::b, 5) == 300);
}

TEST_CASE ("retouche passagere : elle decale le verrou joue, pas celui de la banque", "[scenes]")
{
    Scenes s = placed();
    s.lock (Scenes::b, param::kill, 800);
    s.nudge (Scenes::b, param::kill, -300);
    REQUIRE (s.lockValue (Scenes::b, param::kill) == 500);   // 800 - 300
    REQUIRE (s.storedValue (Scenes::b, param::kill) == 800);
    REQUIRE (s.blend (param::kill, 0, 1.0f) == 500.0f);

    s.nudge (Scenes::b, param::kill, 5000); // bornee a la course
    REQUIRE (s.lockValue (Scenes::b, param::kill) == param::course);
    s.nudge (Scenes::a, param::kill, 100);  // pas de verrou en A : sans effet
    REQUIRE_FALSE (s.locked (Scenes::a, param::kill));

    s.select (Scenes::b, 1);  // la scene 02 quitte B, puis y revient : telle que preparee
    s.select (Scenes::b, -1);
    REQUIRE (s.lockValue (Scenes::b, param::kill) == 800);

    s.nudge (Scenes::b, param::kill, -100);
    s.forget (Scenes::b, param::kill);
    REQUIRE (s.lockValue (Scenes::b, param::kill) == 800);

    s.nudge (Scenes::b, param::kill, -100);
    s.lock (Scenes::b, param::kill, s.lockValue (Scenes::b, param::kill) + 10); // deplacer le verrou absorbe la retouche
    REQUIRE (s.storedValue (Scenes::b, param::kill) == 710);
    REQUIRE (s.lockValue (Scenes::b, param::kill) == 710);
}
