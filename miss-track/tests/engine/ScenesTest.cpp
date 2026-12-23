#include "engine/Scenes.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>

using misstrack::Scenes;
namespace param = misstrack::param;

namespace
{
    /** Scene 01 en A, 02 en B : le point de depart de la plupart des tests. */
    Scenes placed()
    {
        Scenes s;
        Scenes::Bank bank {};
        bank[0].cases = param::legacyCases; // les 8 cases d'origine : le parametre i en case i
        bank[1].cases = param::legacyCases;
        s.restore (bank, { 0, 1 });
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

    s.select (Scenes::b, 100);
    REQUIRE (s.slot (Scenes::b) == Scenes::count - 1); // butee haute : scene 64
    s.select (Scenes::a, -40);
    REQUIRE (s.slot (Scenes::a) == Scenes::none); // un cran sous 01 : emplacement vide
    s.select (Scenes::a, 1);
    REQUIRE (s.slot (Scenes::a) == 0);
}

TEST_CASE ("emplacement vide : rien ne s'y verrouille, le vider ne touche pas la scene", "[scenes]")
{
    Scenes s;
    s.lock (Scenes::b, param::filt, 800); // B vide : sans effet
    s.select (Scenes::b, 1);
    REQUIRE_FALSE (s.locked (Scenes::b, param::filt));

    s.lock (Scenes::b, param::filt, 800); // scene 01 en B
    s.release (Scenes::b);
    REQUIRE (s.empty (Scenes::b));
    REQUIRE_FALSE (s.locked (Scenes::b, param::filt));
    REQUIRE (s.blend (param::filt, 200, 1.0f) == 200.0f); // le cote vide vaut la valeur courante
    s.clearAll (Scenes::b);                               // rien a vider
    s.clear (Scenes::b, param::filt);

    s.select (Scenes::a, 1); // la scene 01 revient, en A, avec son verrou
    REQUIRE (s.locked (Scenes::a, param::filt));
    REQUIRE (s.lockValue (Scenes::a, param::filt) == 800);
}

TEST_CASE ("clearAll vide la scene de l'emplacement, et elle seule", "[scenes]")
{
    Scenes s = placed();
    s.lock (Scenes::a, 0, 100);
    s.lock (Scenes::a, 5, 900);
    s.lock (Scenes::b, 5, 300);
    s.clearAll (Scenes::a);
    for (int i = 0; i < misstrack::param::count; ++i)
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

// ---- Gabarit par scene (SPEC.md, « Slice 10 », 10.A)

TEST_CASE ("gabarit par defaut : le parametre i sur la case i ; un emplacement vide prend celui de l'autre cote", "[scenes][gabarit]")
{
    Scenes s;
    REQUIRE (s.cases (Scenes::a) == param::defaultCases);
    REQUIRE (s.shown() == param::defaultCases);

    s.select (Scenes::b, 2); // scene 02 en B, A vide
    s.assign (Scenes::b, 6, param::none);
    REQUIRE (s.cases (Scenes::a) == s.cases (Scenes::b));
    REQUIRE_FALSE (s.active (Scenes::a, param::lofi));

    s.assign (Scenes::a, 0, param::kill); // emplacement vide : rien a ecrire
    REQUIRE (s.cases (Scenes::b)[0] == param::filt);
}

TEST_CASE ("un parametre n'est qu'une fois dans un gabarit : le ranger ailleurs echange les deux cases", "[scenes][gabarit]")
{
    Scenes s = placed();
    s.assign (Scenes::b, 0, param::lofi); // LOFI en case 1, FILT part en case 7
    const auto& c = s.cases (Scenes::b);
    REQUIRE (c[0] == param::lofi);
    REQUIRE (c[6] == param::filt);
    REQUIRE (std::count (c.begin(), c.end(), (std::int8_t) param::lofi) == 1);
    REQUIRE (s.cases (Scenes::a) == param::legacyCases); // l'autre scene n'a pas bouge
}

TEST_CASE ("verrou d'un parametre sorti du gabarit : garde dans la banque, ignore, repris au retour", "[scenes][gabarit]")
{
    Scenes s = placed();
    s.lock (Scenes::b, param::lofi, 768);
    REQUIRE (s.blend (param::lofi, 0, 1.0f) == 768.0f);

    s.assign (Scenes::b, 6, param::none); // LOFI quitte la case 7
    REQUIRE_FALSE (s.locked (Scenes::b, param::lofi));
    REQUIRE (s.stored()[1].locked[param::lofi]);
    REQUIRE (s.stored()[1].raw[param::lofi] == 768);
    REQUIRE (s.blend (param::lofi, 400, 1.0f) == 0.0f); // cote B : neutre, ni le verrou ni la valeur courante

    s.assign (Scenes::b, 2, param::lofi); // il revient, sur une autre case
    REQUIRE (s.locked (Scenes::b, param::lofi));
    REQUIRE (s.blend (param::lofi, 400, 1.0f) == 768.0f);
}

TEST_CASE ("parametre present d'un seul cote : il part de son neutre de l'autre cote", "[scenes][gabarit]")
{
    Scenes s = placed();
    s.assign (Scenes::a, 5, param::none); // la scene en A n'a plus KILL
    s.lock (Scenes::b, param::kill, 800);
    REQUIRE (s.blend (param::kill, 300, 0.0f) == 0.0f);
    REQUIRE (s.blend (param::kill, 300, 0.5f) == 400.0f); // 0 + 0,5 * (800 - 0)
    REQUIRE (s.blend (param::kill, 300, 1.0f) == 800.0f);

    s.assign (Scenes::a, 0, param::none); // FILT, bipolaire : neutre a mi-course
    REQUIRE (s.blend (param::filt, 900, 0.0f) == (float) (param::course / 2));
    REQUIRE (s.blend (param::filt, 900, 1.0f) == 900.0f); // en B, sans verrou : la valeur courante

    s.assign (Scenes::b, 0, param::none); // dans aucun des deux gabarits : il ne joue plus
    REQUIRE (s.blend (param::filt, 900, 0.5f) == (float) (param::course / 2));
}

TEST_CASE ("ordre des inserts : celui des cases du gabarit montre, puis ceux du seul cote A", "[scenes][gabarit]")
{
    using Order = param::Order;
    Scenes s;
    // Gabarit par defaut : FILT seul ; puis les inserts hors gabarit, dans l'ordre d'avant la slice 10.
    REQUIRE (s.order() == Order { param::filt, param::lofi, param::kill, param::gate, param::duck, param::drop, param::comb, param::noise, param::flng, param::chor });
    s = placed();
    // Les 8 cases d'origine : cases 1, 6, 7, puis les inserts hors gabarit (ceux du lot 1, au neutre).
    REQUIRE (s.order() == Order { param::filt, param::kill, param::lofi, param::gate, param::duck, param::drop, param::comb, param::noise, param::flng, param::chor });

    s = placed();
    s.assign (Scenes::b, 0, param::lofi); // B : LOFI case 1, KILL case 6, FILT case 7
    REQUIRE (s.order() == Order { param::lofi, param::kill, param::filt, param::gate, param::duck, param::drop, param::comb, param::noise, param::flng, param::chor });

    s.assign (Scenes::b, 5, param::none); // B sans KILL : il vient apres, par le gabarit de A
    REQUIRE (s.order() == Order { param::lofi, param::filt, param::kill, param::gate, param::duck, param::drop, param::comb, param::noise, param::flng, param::chor });

    s.assign (Scenes::a, 5, param::none); // KILL dans aucun gabarit : hors circuit, range en fin
    s.assign (Scenes::a, 0, param::none);
    s.assign (Scenes::b, 6, param::none);
    REQUIRE (s.order() == Order { param::lofi, param::filt, param::kill, param::gate, param::duck, param::drop, param::comb, param::noise, param::flng, param::chor });
}

TEST_CASE ("effet a deux parametres : sa place est la case du principal, ou que soit le second", "[scenes][gabarit]")
{
    using Order = param::Order;
    Scenes s = placed();
    s.assign (Scenes::b, 0, param::comb2); // B : COMB2 case 1, KILL case 6, COMB case 7, GATE case 8
    s.assign (Scenes::b, 6, param::comb);
    s.assign (Scenes::b, 7, param::gate);
    REQUIRE (s.order() == Order { param::kill, param::comb, param::gate, param::filt, param::lofi, param::duck, param::drop, param::noise, param::flng, param::chor });

    // Hors gabarit, un second vaut son neutre : GATE seul hache a la croche.
    REQUIRE (s.blend (param::gate2, 900, 1.0f) == (float) param::neutral (param::gate2));
    REQUIRE (param::notch (param::value (param::gate2, param::neutral (param::gate2)), param::gateDivisions) == 1);
    REQUIRE (param::notch (param::value (param::comb2, param::neutral (param::comb2)), param::combNotes) == 5); // fa 2
}

TEST_CASE ("gabarit relu d'un projet : rang hors bornes ou doublon, la case devient vide", "[scenes][gabarit]")
{
    Scenes::Bank bank {};
    bank[0].cases = { param::kill, param::kill, 99, param::rev, param::none, param::filt, -7, param::dly };
    Scenes s;
    s.restore (bank, { 0, Scenes::none });
    REQUIRE (s.cases (Scenes::a) == param::Cases { param::kill, param::none, param::none, param::rev,
                                                    param::none, param::filt, param::none, param::dly });
    REQUIRE (s.stored()[1].cases == param::defaultCases);
}

TEST_CASE ("vider une scene remet son gabarit par defaut ; un gabarit change suffit a la dire utilisee", "[scenes][gabarit]")
{
    Scenes s;
    s.select (Scenes::a, 1);
    s.select (Scenes::b, 2);
    REQUIRE_FALSE (s.used (1));
    s.assign (Scenes::b, 1, param::kill); // KILL en case 2
    REQUIRE (s.used (1)); // scene 02 : aucun verrou, mais un gabarit a elle
    s.lock (Scenes::b, param::kill, 500);
    REQUIRE (s.locked (Scenes::b, param::kill));

    s.clearAll (Scenes::b);
    REQUIRE (s.cases (Scenes::b) == param::defaultCases);
    REQUIRE (s.cases (Scenes::b)[1] == param::none); // FILT en case 1, le reste vide
    REQUIRE_FALSE (s.locked (Scenes::b, param::kill));
    REQUIRE_FALSE (s.used (1));
}

// ---- LFO (SPEC.md, « Slice 10 », 10.H)

TEST_CASE ("LFO : sa cible est la case d'avant ; hors circuit en case 1, derriere une case vide ou LFO2", "[scenes][lfo]")
{
    Scenes s = placed();
    REQUIRE (s.lfoTarget (Scenes::b) == param::none); // gabarit par defaut : pas de LFO

    s.assign (Scenes::b, 2, param::lfo); // case 3 : la cible est DLY, case 2
    REQUIRE (s.lfoTarget (Scenes::b) == param::dly);
    REQUIRE (s.lfoTarget (Scenes::a) == param::none); // la scene en A n'a pas bouge

    s.assign (Scenes::b, 1, param::comb2); // un second se module aussi
    REQUIRE (s.lfoTarget (Scenes::b) == param::comb2);
    s.assign (Scenes::b, 1, param::lfo2);
    REQUIRE (s.lfoTarget (Scenes::b) == param::none);
    s.assign (Scenes::b, 1, param::none);
    REQUIRE (s.lfoTarget (Scenes::b) == param::none);

    s.assign (Scenes::b, 4, param::lfo); // echange : LFO en case 5, SPD en case 3 ; la cible devient RTRG
    REQUIRE (s.cases (Scenes::b)[2] == param::spd);
    REQUIRE (s.lfoTarget (Scenes::b) == param::rtrg);
    s.assign (Scenes::b, 0, param::lfo); // case 1 : pas de retour a la case 8
    REQUIRE (s.lfoTarget (Scenes::b) == param::none);

    s.release (Scenes::a); // emplacement vide : il prend le gabarit de l'autre cote
    s.assign (Scenes::b, 4, param::lfo);
    REQUIRE (s.lfoTarget (Scenes::a) == s.lfoTarget (Scenes::b));
    REQUIRE (s.lfoTarget (Scenes::a) != param::none);
}

TEST_CASE ("LFO : le decalage d'un cote s'ajoute avant le fader, borne a la course", "[scenes][lfo]")
{
    Scenes s = placed();
    REQUIRE (s.blend (param::filt, 512, 0.0f, { 0.0f, 300.0f }) == 512.0f);
    REQUIRE (s.blend (param::filt, 512, 1.0f, { 0.0f, 300.0f }) == 812.0f);
    REQUIRE (s.blend (param::filt, 512, 0.5f, { 0.0f, 300.0f }) == 662.0f);
    REQUIRE (s.blend (param::filt, 900, 1.0f, { 0.0f, 300.0f }) == 1024.0f);
    REQUIRE (s.blend (param::filt, 100, 1.0f, { 0.0f, -300.0f }) == 0.0f);
    REQUIRE (param::value (param::lfo, param::neutral (param::lfo)) == 0.0f); // au neutre : hors circuit
    REQUIRE (param::notch (param::value (param::lfo2, param::neutral (param::lfo2)), param::lfoRates) == 3); // 1 mesure
    REQUIRE (param::lfoTicks[3] == 96);
}

TEST_CASE ("LFO : les quatre formes sur une periode, et RND tenue puis retiree", "[scenes][lfo]")
{
    using param::lfoShape;
    REQUIRE (lfoShape (param::lfoTri, 0.0, 96) == 0.0f);
    REQUIRE (lfoShape (param::lfoTri, 24.0, 96) == 1.0f);
    REQUIRE (lfoShape (param::lfoTri, 48.0, 96) == 0.0f);
    REQUIRE (lfoShape (param::lfoTri, 72.0, 96) == -1.0f);
    REQUIRE (lfoShape (param::lfoTri, 96.0 + 24.0, 96) == 1.0f); // periode suivante
    REQUIRE (lfoShape (param::lfoTri, 6.0, 24) == 1.0f);         // quatre fois plus vite

    REQUIRE (lfoShape (param::lfoSaw, 0.0, 96) == 1.0f);
    REQUIRE (lfoShape (param::lfoSaw, 24.0, 96) == 0.5f);
    REQUIRE (lfoShape (param::lfoSaw, 48.0, 96) == 0.0f);
    REQUIRE (lfoShape (param::lfoSaw, 72.0, 96) == -0.5f);
    // Retour adouci : apres la premiere periode, pas de saut ; la rampe remonte sur un huitieme
    // de la periode (12 tics sur 96), puis redescend jusqu'a la fin de la periode.
    REQUIRE (lfoShape (param::lfoSaw, 96.0, 96) == -1.0f);
    REQUIRE (lfoShape (param::lfoSaw, 96.0 + 6.0, 96) == 0.0f);
    REQUIRE (lfoShape (param::lfoSaw, 96.0 + 12.0, 96) == 1.0f);
    REQUIRE (lfoShape (param::lfoSaw, 96.0 + 54.0, 96) == 0.0f);
    REQUIRE (lfoShape (param::lfoSaw, 2 * 96.0, 96) == -1.0f);
    for (double t = 0.0; t < 3 * 96.0; t += 0.25) // un quart de tic : jamais plus de 2 / 12 / 4 d'ecart
        REQUIRE (std::abs (lfoShape (param::lfoSaw, t + 0.25, 96) - lfoShape (param::lfoSaw, t, 96)) < 0.05f);

    REQUIRE (lfoShape (param::lfoSqr, 0.0, 96) == 1.0f);
    REQUIRE (lfoShape (param::lfoSqr, 47.0, 96) == 1.0f);
    REQUIRE (lfoShape (param::lfoSqr, 48.0, 96) == -1.0f);
    REQUIRE (lfoShape (param::lfoSqr, 95.0, 96) == -1.0f);

    int changes = 0;
    for (int period = 0; period < 64; ++period)
    {
        const float held = lfoShape (param::lfoRnd, period * 96.0, 96);
        REQUIRE (held >= -1.0f);
        REQUIRE (held <= 1.0f);
        REQUIRE (lfoShape (param::lfoRnd, period * 96.0 + 95.0, 96) == held); // tenue sur la periode
        if (lfoShape (param::lfoRnd, (period + 1) * 96.0, 96) != held)
            ++changes;
    }
    REQUIRE (changes >= 60); // retiree a chaque periode
}

TEST_CASE ("gabarit courant : les deux emplacements vides, il se regle ; une scene posee le masque, il revient ensuite", "[scenes][gabarit]")
{
    Scenes s;
    REQUIRE (s.editable (Scenes::a));
    s.assign (Scenes::b, 1, param::lfo); // case 2 : LFO a la place de DLY
    REQUIRE (s.shown()[1] == param::lfo);
    REQUIRE (s.cases (Scenes::a)[1] == param::lfo); // un seul gabarit courant pour les deux cotes
    REQUIRE (s.lfoTarget (Scenes::b) == param::filt);
    s.assign (Scenes::a, 0, param::lfo); // echange, comme dans une scene
    REQUIRE (s.shown()[0] == param::lfo);
    REQUIRE (s.shown()[1] == param::filt);

    s.select (Scenes::b, 1); // scene 01 en B : son gabarit, les 8 parametres d'origine, est montre des deux cotes
    REQUIRE (s.shown() == param::legacyCases);
    REQUIRE (s.stored()[1].cases == param::defaultCases); // les autres scenes : FILT seul
    REQUIRE_FALSE (s.editable (Scenes::a));
    REQUIRE_FALSE (s.used (0)); // le gabarit courant n'a rien ecrit dans la banque
    s.release (Scenes::b);
    REQUIRE (s.shown()[0] == param::lfo); // le gabarit courant est reste

    s.resetLoose();
    REQUIRE (s.shown() == param::defaultCases);
}
