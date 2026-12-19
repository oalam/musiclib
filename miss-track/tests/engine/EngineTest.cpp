#include "engine/Engine.h"
#include "engine/Messages.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using Catch::Approx;
using misstrack::Engine;
using misstrack::ProjectData;
using misstrack::ProjectRequest;
namespace cc = misstrack::cc;

namespace
{
    constexpr double rate = 48000.0;
    constexpr int tick = 750;       // 160 BPM
    constexpr int bar = 96 * tick;  // 72 000 echantillons
    constexpr int block = 64;

    /** DT2 simulee : clock a 160 BPM des l'echantillon 0, et un signal dont
        chaque echantillon vaut son rang (gauche) ou son oppose (droite), pour
        lire dans la sortie d'ou vient ce qui joue. */
    struct Rig
    {
        Engine engine;
        std::int64_t n = 0;
        double nextTick = 0.0;
        double period = tick; // echantillons par tic, change pour un autre tempo
        bool clockOn = true;
        bool sine = false;
        std::vector<float> outL, outR;

        Rig()
        {
            engine.prepare (rate);
            engine.clockStart();
            // Scene 01 en A, 02 en B : le point de depart des tests (au lancement les emplacements sont vides).
            engine.control (cc::buttonA, 127);
            engine.control (cc::master, cc::relativeCenter + 1);
            engine.control (cc::buttonA, 0);
            engine.control (cc::buttonB, 127);
            engine.control (cc::master, cc::relativeCenter + 2);
            engine.control (cc::buttonB, 0);
            // Les tests d'avant le gabarit « FILT seul » supposent le parametre i sur l'encodeur i :
            // toutes les scenes de la banque portent les 8 cases d'origine (elles comptent donc toutes
            // comme utilisees : `sceneMask` ne dit plus rien dans ce banc).
            auto data = engine.project();
            data.slots = { 0, 1 }; // au lancement la scene 01 est en B : les crans ci-dessus menent ailleurs
            for (auto& scene : data.bank)
                scene.cases = misstrack::param::legacyCases;
            engine.loadProject (data, 0);
        }

        float input (std::int64_t i) const
        {
            return sine ? (float) std::sin (i * 0.0123) : (float) i;
        }

        /** Traite `samples` echantillons et garde la sortie du dernier appel. */
        void run (std::int64_t samples)
        {
            outL.clear();
            outR.clear();
            float inL[block], inR[block], oL[block], oR[block];
            while (samples > 0)
            {
                while (clockOn && nextTick <= (double) n) // tics deja passes au debut du bloc, comme dans l'hote
                {
                    engine.clockTick (nextTick);
                    nextTick += period;
                }
                const int count = (int) std::min<std::int64_t> (block, samples);
                for (int i = 0; i < count; ++i)
                {
                    inL[i] = input (n + i);
                    inR[i] = -input (n + i);
                }
                engine.process (inL, inR, oL, oR, count);
                outL.insert (outL.end(), oL, oL + count);
                outR.insert (outR.end(), oR, oR + count);
                n += count;
                samples -= count;
            }
        }

        void runTo (std::int64_t sample) { run (sample - n); }
        void master (int steps) { engine.control (cc::master, cc::relativeCenter + steps); }
        void toB() { master (Engine::faderSteps); run (4800); } // butee B, gain pose
        void toA() { master (-Engine::faderSteps); run (4800); }
        void pressCapture()
        {
            engine.control (cc::capture, 127);
            engine.control (cc::capture, 0);
        }
        void setLength (int steps)
        {
            engine.control (cc::shift, 127);
            master (steps);
            engine.control (cc::shift, 0);
        }

        /** Rang d'origine de ce qui sort a gauche, fader en B, a l'echantillon `at` du dernier `run`. */
        std::int64_t source (std::size_t at = 0) const { return (std::int64_t) std::llround (outL[at]); }
    };

    /** Longueur de boucle mesuree : la sortie en B repasse par la meme valeur. */
    void requireLoop (Rig& rig, int length, std::int64_t firstBar)
    {
        rig.run (2 * length);
        const int safe = length - 240 - 1; // hors du fondu du point de bouclage
        for (std::size_t i : { std::size_t (0), std::size_t (1000), std::size_t (safe) })
            if (rig.source (i) % length + 240 < length) // idem pour l'echantillon lu
                REQUIRE (rig.outL[i] == rig.outL[i + (std::size_t) length]);
        // tout ce qui joue vient des mesures figees
        for (std::size_t i = 0; i < rig.outL.size(); i += 997)
        {
            REQUIRE (rig.source (i) >= firstBar - 240);
            REQUIRE (rig.source (i) < firstBar + length);
            REQUIRE (rig.outR[i] == -rig.outL[i]);
        }
    }
}

TEST_CASE ("capture de 2 mesures a 160 BPM : 144 000 echantillons depuis une barre de mesure", "[engine]")
{
    Rig rig;
    rig.runTo (3 * bar + 30000); // au milieu de la 4e mesure
    rig.pressCapture();
    REQUIRE (rig.engine.status().loop);
    REQUIRE (rig.engine.status().loopBars == 2);
    rig.toB();

    // En phase avec la mesure en cours : ce qui joue est le direct d'il y a 2 mesures.
    rig.run (1000);
    REQUIRE (rig.source() == rig.n - 1000 - 2 * bar);

    // Le premier echantillon de la boucle est celui de la barre de mesure 1.
    rig.runTo (5 * bar);
    rig.run (10);
    REQUIRE (rig.source() == 1 * bar);
    requireLoop (rig, 144000, 1 * bar);
}

TEST_CASE ("capture de 1 et de 4 mesures : 72 000 et 288 000 echantillons", "[engine]")
{
    SECTION ("1 mesure")
    {
        Rig rig;
        rig.setLength (-1);
        REQUIRE (rig.engine.status().lengthBars == 1);
        rig.runTo (3 * bar + 100);
        rig.pressCapture();
        rig.toB();
        rig.runTo (4 * bar);
        rig.run (10);
        REQUIRE (rig.source() == 2 * bar);
        requireLoop (rig, 72000, 2 * bar);
    }
    SECTION ("4 mesures")
    {
        Rig rig;
        rig.setLength (1);
        REQUIRE (rig.engine.status().lengthBars == 4);
        rig.runTo (5 * bar + 100);
        rig.pressCapture();
        REQUIRE (rig.engine.status().loopBars == 4);
        rig.toB();
        rig.runTo (9 * bar);
        rig.run (10);
        REQUIRE (rig.source() == 1 * bar);
        requireLoop (rig, 288000, 1 * bar);
    }
}

TEST_CASE ("4 mesures capturees juste avant la barre suivante tiennent en memoire", "[engine]")
{
    Rig rig;
    rig.setLength (1);
    rig.runTo (6 * bar - 10); // presque 5 mesures apres le debut de la boucle a figer
    rig.pressCapture();
    REQUIRE (rig.engine.status().loop);
}

TEST_CASE ("pas assez de mesures passees : pas de boucle", "[engine]")
{
    Rig rig;
    rig.runTo (bar + 500); // une seule mesure entiere jouee
    rig.pressCapture();
    REQUIRE_FALSE (rig.engine.status().loop);
}

TEST_CASE ("sans clock, pas de capture", "[engine]")
{
    Rig rig;
    rig.clockOn = false;
    rig.run (5 * bar);
    rig.pressCapture();
    rig.master (4);
    REQUIRE_FALSE (rig.engine.status().loop);
}

TEST_CASE ("a l'arret, pas de capture", "[engine]")
{
    Rig rig;
    rig.runTo (4 * bar);
    rig.engine.clockStop();
    rig.pressCapture();
    REQUIRE_FALSE (rig.engine.status().loop);
}

TEST_CASE ("le fader qui quitte A capture de lui-meme", "[engine]")
{
    Rig rig;
    rig.runTo (4 * bar + 20000);
    REQUIRE_FALSE (rig.engine.status().loop);
    rig.master (1);
    REQUIRE (rig.engine.status().loop);
    rig.toB();
    rig.runTo (6 * bar);
    rig.run (10);
    REQUIRE (rig.source() == 2 * bar); // mesures 2 et 3, figees a la barre 4
}

TEST_CASE ("une boucle figee par CAPTURE en A n'est pas recapturee a la sortie de A", "[engine]")
{
    Rig rig;
    rig.runTo (3 * bar + 100);
    rig.pressCapture(); // mesures 1 et 2
    rig.runTo (7 * bar + 100);
    rig.toB();
    rig.runTo (9 * bar);
    rig.run (10);
    REQUIRE (rig.source() == 1 * bar);
}

TEST_CASE ("en butee A, un nouvel appui remplace la boucle aussitot", "[engine]")
{
    Rig rig;
    rig.runTo (3 * bar + 100);
    rig.pressCapture();
    rig.runTo (6 * bar + 100);
    rig.pressCapture(); // mesures 4 et 5
    rig.toB();
    rig.runTo (8 * bar);
    rig.run (10);
    REQUIRE (rig.source() == 4 * bar);
}

TEST_CASE ("recapture a la barre de mesure suivante quand la boucle joue", "[engine]")
{
    Rig rig;
    rig.runTo (3 * bar + 100);
    rig.toB(); // capture automatique : mesures 1 et 2
    rig.runTo (6 * bar + 30000);
    rig.pressCapture();
    REQUIRE (rig.engine.status().recapturePending);
    rig.run (1000);
    REQUIRE (rig.source() < 3 * bar); // toujours l'ancienne boucle

    rig.runTo (7 * bar + 1000); // la barre 7 est passee
    REQUIRE_FALSE (rig.engine.status().recapturePending);
    rig.run (10);
    REQUIRE (rig.source() == 5 * bar + 1000); // mesures 5 et 6, lues depuis leur debut a la barre 7
    rig.runTo (9 * bar);
    rig.run (10);
    REQUIRE (rig.source() == 5 * bar);
}

TEST_CASE ("retour en butee A : la boucle est relachee, la sortie suivante capture a nouveau", "[engine]")
{
    Rig rig;
    rig.runTo (3 * bar + 100);
    rig.toB();
    REQUIRE (rig.engine.status().loop);
    rig.toA();
    REQUIRE_FALSE (rig.engine.status().loop);

    rig.runTo (8 * bar + 100);
    rig.toB();
    rig.runTo (10 * bar);
    rig.run (10);
    REQUIRE (rig.source() == 6 * bar); // mesures 6 et 7
}

TEST_CASE ("en butee A la sortie est l'entree, au bit pres, meme avec une boucle figee", "[engine]")
{
    Rig rig;
    rig.sine = true;
    rig.runTo (3 * bar + 100);
    rig.pressCapture();
    rig.run (bar);
    for (std::size_t i = 0; i < rig.outL.size(); i += 101)
    {
        const std::int64_t at = rig.n - bar + (std::int64_t) i;
        REQUIRE (rig.outL[i] == rig.input (at));
        REQUIRE (rig.outR[i] == -rig.input (at));
    }
}

TEST_CASE ("fondu a puissance constante, lisse entre deux crans", "[engine]")
{
    Rig rig;
    rig.clockOn = false; // pas de boucle : la sortie est le direct seul, a son gain
    rig.sine = true;
    rig.run (1000);

    rig.master (Engine::faderSteps / 2);
    rig.run (1); // le gain ne saute pas d'un cran a l'autre
    REQUIRE (std::abs (rig.outL[0] - rig.input (rig.n - 1)) < 0.02f);

    rig.run (4800);
    const std::int64_t at = rig.n - 1;
    REQUIRE (rig.outL.back() == Approx (std::sqrt (0.5) * rig.input (at)).margin (1e-4));

    rig.master (Engine::faderSteps); // butee B : le direct est coupe
    rig.run (4800);
    REQUIRE (rig.outL.back() == 0.0f);
    REQUIRE (rig.engine.status().fader == Engine::faderSteps);

    rig.master (-3 * Engine::faderSteps); // butee A
    rig.run (4800);
    REQUIRE (rig.engine.status().fader == 0);
    REQUIRE (rig.outL.back() == rig.input (rig.n - 1));
}

TEST_CASE ("SHIFT tenu : l'encodeur maitre regle la longueur et ne touche pas au fondu", "[engine]")
{
    Rig rig;
    REQUIRE (rig.engine.status().lengthBars == 2);
    rig.setLength (5);
    REQUIRE (rig.engine.status().lengthBars == 4);
    rig.setLength (-1);
    REQUIRE (rig.engine.status().lengthBars == 2);
    rig.setLength (-9);
    REQUIRE (rig.engine.status().lengthBars == 1);
    REQUIRE (rig.engine.status().fader == 0);
}

TEST_CASE ("un changement de longueur vaut pour la capture suivante", "[engine]")
{
    Rig rig;
    rig.runTo (3 * bar + 100);
    rig.toB();
    rig.setLength (-1);
    REQUIRE (rig.engine.status().loopBars == 2);
    REQUIRE (rig.engine.status().lengthBars == 1);
}

TEST_CASE ("pas de saut au point de bouclage", "[engine]")
{
    Rig rig;
    rig.sine = true; // periode sans rapport avec la mesure : un bouclage brut sauterait
    rig.runTo (3 * bar + 100);
    rig.toB();
    rig.run (3 * 2 * bar);
    float worst = 0.0f;
    for (std::size_t i = 1; i < rig.outL.size(); ++i)
        worst = std::max (worst, std::abs (rig.outL[i] - rig.outL[i - 1]));
    REQUIRE (worst < 0.02f); // la pente du sinus seul fait 0,0123 par echantillon
}

TEST_CASE ("les commandes des slices suivantes sont sans effet", "[engine]")
{
    Rig rig;
    rig.runTo (3 * bar);
    for (int c : { cc::masterPush, cc::buttonA, cc::buttonB })
        rig.engine.control (c, 127);
    const auto s = rig.engine.status();
    REQUIRE (s.fader == 0);
    REQUIRE (s.lengthBars == 2);
    REQUIRE_FALSE (s.loop);
}

//==============================================================================
// Slice 2 : etirement par tranches.

namespace
{
    double periodAt (double bpm) { return rate * 60.0 / (24.0 * bpm); }

    /** Boucle de 2 mesures figee a 160 BPM (mesures 2 et 3), fader en B. */
    void loopInB (Rig& rig)
    {
        rig.runTo (4 * bar + 100);
        rig.pressCapture();
        rig.toB();
    }
}

TEST_CASE ("160 vers 142 puis 170 BPM : chaque tranche part a moins de 1 ms de son tic, sans derive sur 16 tours", "[engine][stretch]")
{
    for (double bpm : { 142.0, 170.0 })
    {
        Rig rig;
        loopInB (rig);
        rig.runTo (6 * bar);
        rig.period = periodAt (bpm);
        const double origin = rig.nextTick; // tic 576, barre de la mesure 6 : debut de boucle

        for (int k = 32; k < 17 * 32; k += 7) // de la mesure qui suit le saut jusqu'a 16 tours plus loin
        {
            const auto t = (std::int64_t) std::llround (origin + 6.0 * k * rig.period);
            rig.runTo (t + 101);
            const std::int64_t expected = 2 * bar + (k % 32) * 4500 + 100;
            REQUIRE (std::llabs (rig.source (rig.outL.size() - 1) - expected) <= 48);
        }
    }
}

TEST_CASE ("aucun clic aux quatre rapports de tempo de solaris", "[engine][stretch]")
{
    {
        for (double ratio : { 0.888, 1.085, 1.039, 1.063 })
        {
            Rig rig;
            rig.sine = true;
            loopInB (rig);
            rig.runTo (6 * bar);
            rig.period = periodAt (160.0 * ratio);
            rig.run (6 * bar);
            float jump = 0.0f;
            for (std::size_t i = 1; i < rig.outL.size(); ++i)
                jump = std::max (jump, std::abs (rig.outL[i] - rig.outL[i - 1]));
            REQUIRE (jump < 0.05f); // la sinusoide seule : 0,0123 ; un clic : de l'ordre de 1
        }
    }
}

TEST_CASE ("Stop de la DT2 : la boucle continue au dernier tempo ; Start : elle repart de son debut", "[engine][stretch]")
{
    Rig rig;
    loopInB (rig);
    rig.runTo (6 * bar + 1000);
    rig.engine.clockStop();
    rig.clockOn = false;
    rig.run (2 * bar);
    requireLoop (rig, 2 * bar, 2 * bar);

    rig.engine.clockStart();
    rig.clockOn = true;
    rig.nextTick = (double) rig.n;
    rig.run (301);
    REQUIRE (std::llabs (rig.source (300) - (2 * bar + 300)) <= 48);
}

TEST_CASE ("l'etat porte le tempo de la capture, la tete de lecture et un apercu de la boucle", "[engine][stretch]")
{
    Rig rig;
    rig.sine = true;
    REQUIRE (rig.engine.status().overviewGeneration == 0);
    loopInB (rig);
    const auto s = rig.engine.status();
    REQUIRE (s.loopBpm == Approx (160.0).margin (0.01));
    REQUIRE (s.overviewGeneration == 1);
    REQUIRE (s.loopPhase >= 0.0f);
    REQUIRE (s.loopPhase < 1.0f);
    for (float peak : rig.engine.overview())
        REQUIRE (peak > 0.9f);
}

TEST_CASE ("mesures comptees depuis le dernier mouvement du fondu, pattern de la DT2 dans l'etat", "[engine]")
{
    Rig rig;
    REQUIRE (rig.engine.status().program == -1);
    rig.engine.programChange (18); // B03
    REQUIRE (rig.engine.status().program == 18);

    rig.runTo (4 * bar + 100); // barres 0 a 4
    REQUIRE (rig.engine.status().barsSinceFade == 5);
    rig.master (3);
    REQUIRE (rig.engine.status().barsSinceFade == 0);
    rig.runTo (6 * bar + 100);
    REQUIRE (rig.engine.status().barsSinceFade == 2);
    rig.master (Engine::faderSteps); // deja en route vers B : un mouvement de plus remet a zero
    REQUIRE (rig.engine.status().barsSinceFade == 0);
    rig.runTo (7 * bar + 100);
    rig.master (1); // en butee B : le fondu ne bouge pas, le compte continue
    REQUIRE (rig.engine.status().barsSinceFade == 1);
}

//==============================================================================
// Slice 3.A : parametres d'effet aux encodeurs.

namespace
{
    namespace param = misstrack::param;
    void turn (Rig& rig, int index, int steps)
    {
        while (steps != 0) // un message relatif porte au plus 63 pas
        {
            const int n = std::clamp (steps, -63, 63);
            rig.engine.control (cc::encoderFirst + index, cc::relativeCenter + n);
            steps -= n;
        }
    }
}

TEST_CASE ("encodeurs : un tour pour la course, butees, zone neutre au centre des bipolaires", "[engine][fx]")
{
    Rig rig;
    for (int i = 0; i < param::count; ++i) // au lancement : chaque parametre a son neutre
        REQUIRE (rig.engine.status().params[(std::size_t) i] == param::value (i, param::neutral (i)));
    REQUIRE (rig.engine.status().params[param::rev] == 0.0f);
    REQUIRE (rig.engine.status().params[param::gate2] == 307.0f / 1024.0f); // GATE2 : 3/16 de mesure

    turn (rig, param::kill, 512);
    REQUIRE (rig.engine.status().params[param::kill] == Approx (0.5f));
    turn (rig, param::kill, 2000);
    REQUIRE (rig.engine.status().params[param::kill] == 1.0f);
    turn (rig, param::kill, -5000);
    REQUIRE (rig.engine.status().params[param::kill] == 0.0f);

    turn (rig, param::filt, 20); // 4 % de 1 024 pas : 20 de chaque cote du centre
    REQUIRE (rig.engine.status().params[param::filt] == 0.0f);
    turn (rig, param::filt, 1);
    REQUIRE (rig.engine.status().params[param::filt] > 0.0f);
    turn (rig, param::filt, 600);
    REQUIRE (rig.engine.status().params[param::filt] == 1.0f);
    turn (rig, param::filt, -1024);
    REQUIRE (rig.engine.status().params[param::filt] == -1.0f);
}

TEST_CASE ("ERASE tenu + encodeur : le parametre revient au neutre", "[engine][fx]")
{
    Rig rig;
    turn (rig, param::filt, -300);
    turn (rig, param::lofi, 700);
    rig.engine.control (cc::clear, 127);
    turn (rig, param::filt, 5);
    rig.engine.control (cc::clear, 0);
    REQUIRE (rig.engine.status().params[param::filt] == 0.0f);
    REQUIRE (rig.engine.status().params[param::lofi] == Approx (700.0f / 1024.0f));
    turn (rig, param::filt, 5); // ERASE relache : l'encodeur reprend du centre
    REQUIRE (rig.engine.status().params[param::filt] == 0.0f);
    turn (rig, param::filt, 30);
    REQUIRE (rig.engine.status().params[param::filt] > 0.0f);
}

TEST_CASE ("les effets ne touchent que la boucle : le direct reste au bit pres en butee A", "[engine][fx]")
{
    Rig rig;
    rig.sine = true;
    rig.runTo (4 * bar + 100);
    rig.pressCapture();
    turn (rig, param::kill, 1024);
    turn (rig, param::lofi, 1024);
    turn (rig, param::filt, -400);
    rig.run (4800);
    for (std::size_t i = 0; i < rig.outL.size(); ++i)
        REQUIRE (rig.outL[i] == rig.input (rig.n - 4800 + (std::int64_t) i));

    rig.toB(); // et la boucle, elle, est bien traitee
    rig.run (4800);
    float peak = 0.0f;
    for (float x : rig.outL)
        peak = std::max (peak, std::abs (x));
    REQUIRE (peak < 0.5f); // sinusoide a 94 Hz d'amplitude 1, grave retire
}

//==============================================================================
// Slice 3.C : vitesse et retrig, dans le lecteur.

TEST_CASE ("SPD en butee droite : la boucle avance de 2 echantillons par echantillon", "[engine][speed]")
{
    Rig rig;
    loopInB (rig);
    turn (rig, param::spd, 512);
    REQUIRE (rig.engine.status().params[param::spd] == 1.0f);
    rig.runTo (6 * bar); // debut de boucle
    for (int k : { 3, 17, 40 })
    {
        rig.runTo (6 * bar + k * 4500 + 1001);
        const std::size_t last = rig.outL.size() - 1;
        REQUIRE (rig.outL[last] - rig.outL[last - 10] == 20.0f);
        REQUIRE (rig.outR[last] == -rig.outL[last]);
    }
}

TEST_CASE ("SPD sur une sinusoide : ni clic en tournant l'encodeur, ni niveau au-dessus de l'entree", "[engine][speed]")
{
    Rig rig;
    rig.sine = true;
    loopInB (rig);
    float peak = 0.0f, jump = 0.0f, last = 0.0f;
    auto measure = [&]
    {
        for (float x : rig.outL)
        {
            peak = std::max (peak, std::abs (x));
            jump = std::max (jump, std::abs (x - last));
            last = x;
        }
    };
    rig.run (4800);
    last = rig.outL.back();
    for (int step = 0; step < 128; ++step) // un tour vers la gauche puis retour, en 2 mesures environ
    {
        turn (rig, param::spd, step < 64 ? -8 : 8);
        rig.run (1125);
        measure();
    }
    REQUIRE (peak <= 1.001f);
    REQUIRE (jump < 0.08f); // sinusoide seule : 0,0123 ; a vitesse double : 0,0246 ; un clic : de l'ordre de 1
}

TEST_CASE ("RTRG a fond : tout ce qui joue vient du premier seizieme de chaque croche", "[engine][retrig]")
{
    Rig rig;
    loopInB (rig);
    turn (rig, param::rtrg, 1024);
    rig.runTo (6 * bar); // debut de boucle
    for (int d = 1; d < 32; d += 3) // croches, sur 2 tours
        for (int j : { 0, 7, 15 })  // grains de 562,5 echantillons
        {
            rig.runTo (6 * bar + d * 9000 + (std::int64_t) std::llround (562.5 * j) + 201);
            const std::int64_t in = rig.source (rig.outL.size() - 1) - (2 * bar + (d % 16) * 9000);
            REQUIRE (std::llabs (in - 200) <= 1);
        }

    turn (rig, param::rtrg, -1024); // hors circuit : la boucle reprend sa place
    rig.runTo (11 * bar + 101);
    REQUIRE (rig.source (rig.outL.size() - 1) == 2 * bar + bar + 100);
}

//==============================================================================
// Slice 3.D : menu.

namespace
{
    namespace menu = misstrack::menu;

    /** Appui court sur SELECT : SHIFT tenu + appui de l'encodeur maitre. */
    void pressSelect (Rig& rig)
    {
        rig.engine.control (cc::shift, 127);
        rig.engine.control (cc::masterPush, 127);
        rig.engine.control (cc::masterPush, 0);
        rig.engine.control (cc::shift, 0);
    }
}

TEST_CASE ("menu : SHIFT + appui l'ouvre, SELECT parcourt les lignes au lieu de la longueur", "[engine][menu]")
{
    Rig rig;
    rig.engine.control (cc::masterPush, 127); // sans SHIFT : rien
    rig.engine.control (cc::masterPush, 0);
    REQUIRE (rig.engine.status().menu.page == menu::Page::closed);

    pressSelect (rig);
    REQUIRE (rig.engine.status().menu.page == menu::Page::root);
    rig.setLength (1); // SELECT d'un cran : la ligne FX, la longueur ne bouge pas
    REQUIRE (rig.engine.status().menu.cursor == 1);
    REQUIRE (rig.engine.status().lengthBars == 2);

    rig.master (4); // sans SHIFT, le fondu reste jouable menu ouvert
    REQUIRE (rig.engine.status().fader == 4);
    REQUIRE (rig.engine.status().menu.cursor == 1);
    rig.master (-4);

    pressSelect (rig); // page FX
    rig.setLength (2);
    pressSelect (rig); // DLY FBK en edition
    rig.setLength (3);
    REQUIRE (rig.engine.status().menu.editing);
    REQUIRE (rig.engine.status().menu.values[menu::delayFeedback] == 65);

    rig.run (48000); // un appui court, meme ancien, ne referme rien
    REQUIRE (rig.engine.status().menu.page == menu::Page::fx);
}

TEST_CASE ("menu : un appui long sur SELECT referme tout, le bouton A aussi", "[engine][menu]")
{
    Rig rig;
    pressSelect (rig);
    rig.setLength (1);
    pressSelect (rig);
    REQUIRE (rig.engine.status().menu.page == menu::Page::fx);

    rig.engine.control (cc::shift, 127);
    rig.engine.control (cc::masterPush, 127);
    rig.run (24000); // 0,5 s : pas encore
    REQUIRE (rig.engine.status().menu.page != menu::Page::closed);
    rig.run (9600);  // 0,7 s
    REQUIRE (rig.engine.status().menu.page == menu::Page::closed);
    rig.engine.control (cc::masterPush, 0);
    rig.engine.control (cc::shift, 0);
    REQUIRE (rig.engine.status().menu.page == menu::Page::closed);

    pressSelect (rig);
    REQUIRE (rig.engine.status().menu.page == menu::Page::root);
    rig.engine.control (cc::buttonA, 127);
    REQUIRE (rig.engine.status().menu.page == menu::Page::closed);
    rig.engine.control (cc::buttonA, 0);
    rig.setLength (1); // menu ferme : SELECT regle a nouveau la longueur
    REQUIRE (rig.engine.status().lengthBars == 4);
}

TEST_CASE ("menu : la division du retrig passe au lecteur de la boucle", "[engine][menu]")
{
    Rig rig;
    rig.runTo (3 * bar + 30000);
    rig.pressCapture();
    rig.toB();
    rig.engine.control (cc::encoderFirst + misstrack::param::rtrg, cc::relativeCenter + 63); // quelques grains par division
    rig.engine.control (cc::encoderFirst + misstrack::param::rtrg, cc::relativeCenter + 63);
    rig.engine.control (cc::encoderFirst + misstrack::param::rtrg, cc::relativeCenter + 63); // 189 / 1024 : 3 grains

    // Division par defaut, la croche (9 000 echantillons, grains de 3 000) : a 12 100 echantillons
    // dans la 2e noire, le 2e grain de sa 2e croche, donc le debut de cette croche.
    rig.runTo (6 * bar);
    rig.run (36000);
    REQUIRE (rig.source (18000 + 12100) % bar == 27000 + 100);

    // Menu : FX, RTRG DIV, un cran a gauche = la noire.
    pressSelect (rig);
    rig.setLength (1);
    pressSelect (rig);
    rig.setLength (4);
    pressSelect (rig);
    rig.setLength (-1);
    REQUIRE (rig.engine.status().menu.values[menu::retrigDivision] == 0);

    rig.runTo (8 * bar);
    rig.run (36000);
    REQUIRE (rig.source (18000 + 12100) % bar == 18000 + 100); // grains de 6 000 : le 3e repart du debut de la noire
}

//==============================================================================
// Slice 4.A : scenes et verrous.

namespace
{
    void hold (Rig& rig, int button, bool down) { rig.engine.control (button, down ? 127 : 0); }
}

TEST_CASE ("scenes : un verrou en B, le fader mene le parametre de la valeur courante au verrou", "[engine][scenes]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    turn (rig, param::kill, 1024);
    hold (rig, cc::buttonB, false);
    auto st = rig.engine.status();
    REQUIRE (st.lockMask[1] == 1u << param::kill);
    REQUIRE (st.locks[1][param::kill] == 1.0f);
    REQUIRE (st.lockMask[0] == 0u);
    REQUIRE (st.params[param::kill] == 0.0f); // fader en A : valeur courante

    rig.master (8);
    rig.run (9600); // glissement pose
    REQUIRE (rig.engine.status().params[param::kill] == Approx (0.5f));
    rig.master (8);
    rig.run (9600);
    REQUIRE (rig.engine.status().params[param::kill] == 1.0f);

    turn (rig, param::kill, 100); // encodeur seul : valeur courante, inaudible en butee B
    REQUIRE (rig.engine.status().params[param::kill] == 1.0f);
    rig.master (-16);
    rig.run (9600);
    REQUIRE (rig.engine.status().params[param::kill] == Approx (100.0f / 1024.0f));
}

TEST_CASE ("scenes : le premier verrou part de la valeur jouee ; CLEAR le retire", "[engine][scenes]")
{
    Rig rig;
    turn (rig, param::rev, 400);
    hold (rig, cc::buttonA, true);
    turn (rig, param::rev, 112); // 400 + 112
    REQUIRE (rig.engine.status().locks[0][param::rev] == Approx (0.5f));
    turn (rig, param::rev, -256);
    REQUIRE (rig.engine.status().locks[0][param::rev] == Approx (0.25f));
    hold (rig, cc::buttonA, false);
    REQUIRE (rig.engine.status().params[param::rev] == Approx (0.25f)); // fader en A : le verrou de A

    hold (rig, cc::buttonA, true);
    rig.engine.control (cc::clear, 127);
    turn (rig, param::rev, 1);
    rig.engine.control (cc::clear, 0);
    hold (rig, cc::buttonA, false);
    REQUIRE (rig.engine.status().lockMask[0] == 0u);
    REQUIRE (rig.engine.status().params[param::rev] == Approx (400.0f / 1024.0f));
}

TEST_CASE ("scenes : A ou B tenu, l'encodeur maitre choisit la scene, le fader ne bouge pas", "[engine][scenes]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    rig.master (5);
    REQUIRE (rig.engine.status().scene[1] == 6); // scene 07 en B
    REQUIRE (rig.engine.status().scene[0] == 0);
    REQUIRE (rig.engine.status().fader == 0);
    REQUIRE (rig.engine.status().heldSide == 1);

    hold (rig, cc::buttonA, true); // A et B tenus : le dernier enfonce l'emporte
    rig.master (2);
    REQUIRE (rig.engine.status().scene[0] == 2);
    hold (rig, cc::buttonA, false); // B est encore tenu
    REQUIRE (rig.engine.status().heldSide == 1);
    hold (rig, cc::buttonB, false);
    REQUIRE (rig.engine.status().heldSide == -1);
    rig.master (3);
    REQUIRE (rig.engine.status().fader == 3);
}

TEST_CASE ("scenes : changer la scene du cote oppose au fader ne s'entend pas", "[engine][scenes]")
{
    Rig rig;
    rig.sine = true;
    rig.runTo (3 * bar + 30000);
    rig.pressCapture();
    rig.toB();
    rig.run (4800);
    const auto before = rig.outL;

    Rig other;
    other.sine = true;
    other.runTo (3 * bar + 30000);
    other.pressCapture();
    other.toB();
    hold (other, cc::buttonA, true); // fader en butee B : la scene en A recoit un verrou, puis change
    turn (other, param::filt, -400);
    other.master (3);
    hold (other, cc::buttonA, false);
    other.run (4800);
    REQUIRE (other.outL == before);
}

TEST_CASE ("scenes : entre deux crans du fondu le parametre glisse, sans marche", "[engine][scenes]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    turn (rig, param::kill, 1024);
    hold (rig, cc::buttonB, false);

    rig.master (1); // un cran : 1 / 16 de la course
    float last = 0.0f, biggest = 0.0f;
    for (int i = 0; i < 60; ++i) // 60 blocs de 64 echantillons : 80 ms
    {
        rig.run (64);
        const float now = rig.engine.status().params[param::kill];
        REQUIRE (now >= last);
        biggest = std::max (biggest, now - last);
        last = now;
    }
    REQUIRE (last == Approx (1.0f / 16.0f).margin (0.001)); // 80 ms : 5 constantes de temps
    REQUIRE (biggest < 0.2f / 16.0f); // jamais plus d'un cinquieme du cran d'un bloc au suivant

    rig.run (2400); // 50 ms apres un cran : arrive a 95 % au moins
    rig.master (1);
    rig.run (2432);
    REQUIRE (rig.engine.status().params[param::kill] > 1.0f / 16.0f + 0.95f / 16.0f);
}

TEST_CASE ("A ou B tenu + ERASE appuye puis relache : l'emplacement est libere, la scene garde ses verrous", "[engine][scenes]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    rig.engine.control (cc::padFirst + 2, 127); // scene 03 en B
    rig.engine.control (cc::padFirst + 2, 0);
    turn (rig, param::kill, 500);
    REQUIRE (rig.engine.status().scene[1] == 2);

    rig.engine.control (cc::clear, 127);
    REQUIRE (rig.engine.status().scene[1] == 2); // rien a l'appui
    rig.engine.control (cc::clear, 0);
    hold (rig, cc::buttonB, false);

    const auto st = rig.engine.status();
    REQUIRE (st.scene[1] == -1);
    REQUIRE ((st.sceneMask >> 2 & 1u) == 1u); // la scene 03 porte toujours son verrou
}

TEST_CASE ("A ou B tenu + ERASE + encodeur : seul le verrou part, l'emplacement reste", "[engine][scenes]")
{
    Rig rig;
    hold (rig, cc::buttonA, true);
    rig.engine.control (cc::padFirst, 127); // scene 01 en A
    rig.engine.control (cc::padFirst, 0);
    turn (rig, param::kill, 500);
    turn (rig, param::lofi, 300);

    rig.engine.control (cc::clear, 127);
    turn (rig, param::kill, 1);
    rig.engine.control (cc::clear, 0);

    const auto st = rig.engine.status();
    REQUIRE (st.scene[0] == 0);
    REQUIRE (st.lockMask[0] == 1u << param::lofi);
}

TEST_CASE ("page des pads : elle reste, le pad pose la scene de la page", "[engine][scenes]")
{
    Rig rig;
    REQUIRE (rig.engine.status().page == 0);
    rig.engine.control (cc::pageFirst + 2, 127); // page 3
    rig.engine.control (cc::pageFirst + 2, 0);   // le relachement ne change rien
    REQUIRE (rig.engine.status().page == 2);
    hold (rig, cc::buttonB, true);
    rig.engine.control (cc::padFirst + 4, 127); // pad 5 de la page 3 : scene 37
    rig.engine.control (cc::padFirst + 4, 0);
    hold (rig, cc::buttonB, false);
    REQUIRE (rig.engine.status().scene[1] == 2 * 16 + 4);
    REQUIRE (rig.engine.status().page == 2);

    hold (rig, cc::buttonA, true);
    rig.engine.control (cc::master, cc::relativeCenter + 63);
    rig.engine.control (cc::master, cc::relativeCenter + 63); // l'encodeur maitre va jusqu'a la scene 64, sans page
    REQUIRE (rig.engine.status().scene[0] == misstrack::Scenes::count - 1);
}

TEST_CASE ("ERASE seul, ou appuye avant A : aucun emplacement n'est libere", "[engine][scenes]")
{
    Rig rig;
    hold (rig, cc::buttonA, true);
    rig.engine.control (cc::padFirst, 127); // scene 01 en A
    rig.engine.control (cc::padFirst, 0);
    hold (rig, cc::buttonA, false);

    rig.engine.control (cc::clear, 127);
    rig.engine.control (cc::clear, 0);
    REQUIRE (rig.engine.status().scene[0] == 0);

    rig.engine.control (cc::clear, 127);
    hold (rig, cc::buttonA, true);
    rig.engine.control (cc::clear, 0);
    REQUIRE (rig.engine.status().scene[0] == 0);
}

TEST_CASE ("ERASE tenu + appui de l'encodeur maitre : valeurs courantes au neutre, emplacements vides, banque intacte", "[engine][scenes]")
{
    Rig rig;
    turn (rig, param::filt, -300);
    turn (rig, param::dly, 500);
    turn (rig, param::lofi, 200);
    hold (rig, cc::buttonB, true);
    turn (rig, param::rev, 600);
    rig.master (1); // scene 03 en B, verrouillee elle aussi
    turn (rig, param::kill, 1024);
    hold (rig, cc::buttonB, false);
    rig.toB();
    rig.run (9600); // glissement pose
    REQUIRE (rig.engine.status().params[param::kill] == 1.0f);

    rig.engine.control (cc::clear, 127);
    rig.engine.control (cc::masterPush, 127);
    rig.engine.control (cc::masterPush, 0);
    rig.engine.control (cc::clear, 0);

    const auto st = rig.engine.status();
    for (int i = 0; i < param::count; ++i)
        REQUIRE (st.params[(std::size_t) i] == param::value (i, param::neutral (i)));
    REQUIRE (st.lockMask[0] == 0u);
    REQUIRE (st.lockMask[1] == 0u);
    REQUIRE (st.scene[0] == -1); // comme au lancement : A:-- et B:01
    REQUIRE (st.scene[1] == 0);
    REQUIRE (st.menu.page == menu::Page::closed); // ce n'est pas un appui de SELECT

    hold (rig, cc::buttonB, true); // les scenes 02 et 03 gardent leurs verrous dans la banque
    rig.master (1);
    REQUIRE (rig.engine.status().lockMask[1] == 1u << param::rev);
    rig.master (1);
    REQUIRE (rig.engine.status().lockMask[1] == 1u << param::kill);
    hold (rig, cc::buttonB, false);
}

TEST_CASE ("au lancement : scene 01 en B, A vide ; A tenu + encodeur ne verrouille rien", "[engine][scenes]")
{
    Engine engine;
    engine.prepare (rate);
    REQUIRE (engine.status().scene[0] == -1);
    REQUIRE (engine.status().scene[1] == 0);
    REQUIRE (engine.status().cases == param::legacyCases); // le gabarit de la scene 01 : les 8 parametres d'origine
    REQUIRE (engine.status().sceneMask == 0u);             // elle n'en compte pas pour autant comme utilisee
    engine.control (cc::buttonA, 127);
    engine.control (cc::encoderFirst + param::filt, cc::relativeCenter + 20);
    REQUIRE (engine.status().lockMask[0] == 0u);
    REQUIRE (engine.status().lockMask[1] == 0u); // A, vide, n'ecrit pas non plus dans la scene d'en face
    engine.control (cc::master, cc::relativeCenter + 1); // scene 01 en A
    REQUIRE (engine.status().scene[0] == 0);
    REQUIRE (engine.status().lockMask[0] == 0u);
    engine.control (cc::master, cc::relativeCenter - 1); // un cran sous 01 : vide
    REQUIRE (engine.status().scene[0] == -1);
}

// Slice 4.B : rubrique SCENE du menu.

namespace
{
    /** Ouvre le menu sur la rubrique SCENE, curseur sur la ligne `line` (1 : CLR A, 2 : CLR B). */
    void openSceneMenu (Rig& rig, int line)
    {
        pressSelect (rig);
        rig.setLength (2);
        pressSelect (rig);
        rig.setLength (line);
    }
}

TEST_CASE ("menu SCENE : CLR B vide la scene en B au second appui, et elle seule", "[engine][menu][scenes]")
{
    Rig rig;
    turn (rig, param::lofi, 200);
    hold (rig, cc::buttonA, true);
    turn (rig, param::filt, -300);
    hold (rig, cc::buttonA, false);
    hold (rig, cc::buttonB, true);
    turn (rig, param::kill, 1024);
    turn (rig, param::rev, 600);
    rig.master (1); // scene 03 en B, verrouillee elle aussi
    turn (rig, param::dly, 500);
    hold (rig, cc::buttonB, false);
    const float lofi = rig.engine.status().params[param::lofi];

    openSceneMenu (rig, 2);
    REQUIRE (rig.engine.status().menu.page == menu::Page::scene);
    pressSelect (rig); // premier appui : demande, rien n'est vide
    REQUIRE (rig.engine.status().menu.confirming);
    REQUIRE (rig.engine.status().lockMask[1] == 1u << param::dly);

    pressSelect (rig); // second appui
    auto st = rig.engine.status();
    REQUIRE_FALSE (st.menu.confirming);
    REQUIRE (st.menu.page == menu::Page::scene);
    REQUIRE (st.lockMask[1] == 0u);
    REQUIRE (st.lockMask[0] == 1u << param::filt);  // la scene en A garde son verrou
    REQUIRE (st.params[param::lofi] == lofi);       // les valeurs courantes aussi

    hold (rig, cc::buttonB, true); // la scene 02, qui n'est pas en place, n'est pas touchee
    rig.master (-1);
    hold (rig, cc::buttonB, false);
    REQUIRE (rig.engine.status().lockMask[1] == (1u << param::kill | 1u << param::rev));

    openSceneMenu (rig, 1); // CLR A
    pressSelect (rig);
    pressSelect (rig);
    st = rig.engine.status();
    REQUIRE (st.lockMask[0] == 0u);
    REQUIRE (st.lockMask[1] == (1u << param::kill | 1u << param::rev));
}

TEST_CASE ("menu SCENE : la molette, le bouton A et l'appui long annulent la demande", "[engine][menu][scenes]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    turn (rig, param::kill, 1024);
    hold (rig, cc::buttonB, false);
    const unsigned kept = 1u << param::kill;

    openSceneMenu (rig, 2);
    pressSelect (rig);
    rig.setLength (-1); // molette : CLR A, sans demande
    REQUIRE_FALSE (rig.engine.status().menu.confirming);
    rig.setLength (1);
    pressSelect (rig);  // a nouveau un premier appui
    REQUIRE (rig.engine.status().menu.confirming);
    REQUIRE (rig.engine.status().lockMask[1] == kept);

    hold (rig, cc::buttonA, true); // referme le menu
    hold (rig, cc::buttonA, false);
    openSceneMenu (rig, 2);
    REQUIRE_FALSE (rig.engine.status().menu.confirming);
    pressSelect (rig);
    REQUIRE (rig.engine.status().lockMask[1] == kept);

    // Appui long sur la demande : il referme tout et ne confirme pas en passant.
    rig.engine.control (cc::shift, 127);
    rig.engine.control (cc::masterPush, 127);
    rig.run (33600); // 0,7 s
    rig.engine.control (cc::masterPush, 0);
    rig.engine.control (cc::shift, 0);
    REQUIRE (rig.engine.status().menu.page == menu::Page::closed);
    REQUIRE (rig.engine.status().lockMask[1] == kept);
}

TEST_CASE ("menu : l'appui agit au relachement, SHIFT compte a l'enfoncement", "[engine][menu]")
{
    Rig rig;
    rig.engine.control (cc::shift, 127);
    rig.engine.control (cc::masterPush, 127);
    REQUIRE (rig.engine.status().menu.page == menu::Page::closed); // enfonce : rien encore
    rig.engine.control (cc::shift, 0); // SHIFT lache avant le poussoir
    rig.engine.control (cc::masterPush, 0);
    REQUIRE (rig.engine.status().menu.page == menu::Page::root);

    // Menu ferme, appui long : il n'ouvre rien.
    pressSelect (rig); // BACK : ferme
    REQUIRE (rig.engine.status().menu.page == menu::Page::closed);
    rig.engine.control (cc::shift, 127);
    rig.engine.control (cc::masterPush, 127);
    rig.run (33600);
    rig.engine.control (cc::masterPush, 0);
    rig.engine.control (cc::shift, 0);
    REQUIRE (rig.engine.status().menu.page == menu::Page::closed);

    // Bouton A enfonce pendant l'appui : le relachement ne rouvre pas le menu.
    rig.engine.control (cc::shift, 127);
    rig.engine.control (cc::masterPush, 127);
    hold (rig, cc::buttonA, true);
    rig.engine.control (cc::masterPush, 0);
    rig.engine.control (cc::shift, 0);
    hold (rig, cc::buttonA, false);
    REQUIRE (rig.engine.status().menu.page == menu::Page::closed);
}

TEST_CASE ("retouche passagere : l'encodeur seul deplace le verrou joue, la scene revient intacte", "[engine][scenes]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    turn (rig, param::kill, 1024); // KILL verrouille a fond dans la scene 02
    hold (rig, cc::buttonB, false);
    rig.toB();
    rig.run (9600);
    REQUIRE (rig.engine.status().params[param::kill] == 1.0f);

    turn (rig, param::kill, -512); // encodeur seul, fader en B : la retouche s'entend
    rig.run (9600);
    REQUIRE (rig.engine.status().params[param::kill] == Approx (0.5f));
    REQUIRE (rig.engine.status().locks[1][param::kill] == Approx (0.5f));

    hold (rig, cc::buttonB, true); // la scene 02 quitte B et y revient : verrou d'origine
    rig.master (1);
    rig.master (-1);
    hold (rig, cc::buttonB, false);
    rig.run (9600);
    REQUIRE (rig.engine.status().params[param::kill] == 1.0f);

    turn (rig, param::kill, -200);
    rig.engine.control (cc::clear, 127); // ERASE + encodeur : la retouche de ce parametre est oubliee
    turn (rig, param::kill, 1);
    rig.engine.control (cc::clear, 0);
    rig.run (9600);
    REQUIRE (rig.engine.status().params[param::kill] == 1.0f);
}

TEST_CASE ("scenes aux pads : A ou B tenu + pad pose la scene, un pad seul ne fait rien", "[engine][scenes][pads]")
{
    Rig rig;
    rig.engine.control (cc::padFirst + 13, 127); // pad 14 seul
    REQUIRE (rig.engine.status().scene[0] == 0); // le banc part de 01 en A, 02 en B
    REQUIRE (rig.engine.status().scene[1] == 1);

    hold (rig, cc::buttonB, true);
    rig.engine.control (cc::padFirst + 13, 127);
    rig.engine.control (cc::padFirst + 13, 0); // le relachement ne fait rien
    REQUIRE (rig.engine.status().scene[1] == 13); // scene 14 en B
    REQUIRE (rig.engine.status().scene[0] == 0);
    REQUIRE (rig.engine.status().fader == 0);

    rig.engine.control (cc::encoderFirst + 5, 64 + 20); // un verrou dans la scene 14
    REQUIRE (rig.engine.project().bank[13].locked[param::kill]);
    hold (rig, cc::buttonB, false);

    hold (rig, cc::buttonA, true);
    rig.engine.control (cc::padFirst + 2, 127);
    REQUIRE (rig.engine.status().scene[0] == 2); // scene 03 en A
    REQUIRE (rig.engine.status().scene[1] == 13);
    REQUIRE_FALSE (rig.engine.project().bank[2].locked[param::kill]); // la scene 03 n'a pas recu de verrou
}

//==============================================================================
// Slice 4.C : projets.

namespace
{
    /** Menu PROJECT ouvert, curseur sur la ligne `line`. */
    void openProjectMenu (Rig& rig, int line)
    {
        pressSelect (rig);
        rig.setLength (3);
        pressSelect (rig);
        rig.setLength (line);
    }
}

TEST_CASE ("projets : SAVE demande une ecriture a l'hote, une seule fois, avec le numero vise", "[engine][project]")
{
    Rig rig;
    REQUIRE (rig.engine.takeProjectRequest().kind == ProjectRequest::Kind::none);

    openProjectMenu (rig, 1); // PROJ : projet 3
    pressSelect (rig);
    rig.setLength (2);
    pressSelect (rig);
    rig.setLength (2); // SAVE
    pressSelect (rig);
    REQUIRE (rig.engine.takeProjectRequest().kind == ProjectRequest::Kind::none); // pas avant la confirmation
    pressSelect (rig);

    const auto request = rig.engine.takeProjectRequest();
    REQUIRE (request.kind == ProjectRequest::Kind::save);
    REQUIRE (request.number == 2);
    REQUIRE (rig.engine.takeProjectRequest().kind == ProjectRequest::Kind::none);

    rig.setLength (-1); // LOAD
    pressSelect (rig);
    pressSelect (rig);
    REQUIRE (rig.engine.takeProjectRequest().kind == ProjectRequest::Kind::load);
}

TEST_CASE ("projets : l'instantane rendu a un moteur neuf retrouve scenes, reglages et valeurs courantes", "[engine][project]")
{
    Rig rig;
    turn (rig, param::lofi, 200);
    hold (rig, cc::buttonB, true);
    rig.engine.control (cc::padFirst + 13, 127); // scene 14 en B
    turn (rig, param::kill, 1024);
    hold (rig, cc::buttonB, false);
    turn (rig, param::kill, -100); // retouche passagere : elle ne s'ecrit pas
    pressSelect (rig); // FX, DLY FBK : un cran de plus
    rig.setLength (1);
    pressSelect (rig);
    rig.setLength (2);
    pressSelect (rig);
    rig.setLength (1);
    const auto before = rig.engine.status();
    const ProjectData data = rig.engine.project();
    REQUIRE (data.slots[1] == 13);
    REQUIRE (data.bank[13].locked[param::kill]);
    REQUIRE (data.bank[13].raw[param::kill] == 1024);

    Rig other;
    other.master (Engine::faderSteps); // fondu en B : il ne bouge pas au chargement
    other.engine.loadProject (data, 4);
    const auto st = other.engine.status();
    REQUIRE (st.fader == Engine::faderSteps);
    REQUIRE (st.scene == before.scene);
    REQUIRE (st.sceneMask == before.sceneMask);
    REQUIRE (st.lockMask[1] == 1u << param::kill);
    REQUIRE (st.locks[1][param::kill] == 1.0f); // le verrou de la banque, sans la retouche
    REQUIRE (st.menu.values == before.menu.values);
    REQUIRE (st.menu.project == 4);
    REQUIRE (other.engine.project().current == data.current);
}

TEST_CASE ("projets : un fichier abime est borne au chargement", "[engine][project]")
{
    ProjectData data;
    data.slots = { 99, -7 };
    data.bank[misstrack::Scenes::count - 1].cases = param::legacyCases;
    data.bank[misstrack::Scenes::count - 1].locked[param::rev] = true;
    data.bank[misstrack::Scenes::count - 1].raw[param::rev] = 5000;
    data.settings[menu::delayFeedback] = 400;
    data.current[param::filt] = -3;

    Rig rig;
    rig.engine.loadProject (data, 12);
    const auto st = rig.engine.status();
    REQUIRE (st.scene[0] == misstrack::Scenes::count - 1);
    REQUIRE (st.scene[1] == -1);
    REQUIRE (st.locks[0][param::rev] == 1.0f);
    REQUIRE (st.menu.values[menu::delayFeedback] == 100);
    REQUIRE (st.menu.project == menu::projectCount - 1);
    REQUIRE (rig.engine.project().current[param::filt] == 0);
}

// ---- Gabarit par scene (SPEC.md, « Slice 10 », 10.A)

TEST_CASE ("gabarit : l'encodeur tient le parametre de sa case, celle de la scene tenue ou celle du cote B", "[engine][gabarit]")
{
    Rig rig;
    ProjectData data = rig.engine.project();
    data.slots = { 0, 1 };                                  // scene 01 en A, 02 en B
    std::swap (data.bank[1].cases[0], data.bank[1].cases[6]); // scene 02 : LOFI en case 1, FILT en case 7
    rig.engine.loadProject (data, 0);

    REQUIRE (rig.engine.status().cases[0] == param::lofi); // rien de tenu : gabarit du cote B
    turn (rig, 0, 300);                                     // encodeur 1 seul : valeur courante de LOFI
    rig.run (block);
    REQUIRE (rig.engine.status().params[param::lofi] == Approx (300.0f / 1024.0f));
    REQUIRE (rig.engine.status().params[param::filt] == 0.0f);

    hold (rig, cc::buttonA, true); // A tenu : gabarit de la scene 01, par defaut, la case 1 est FILT
    REQUIRE (rig.engine.status().cases[0] == param::filt);
    turn (rig, 0, 100);
    hold (rig, cc::buttonA, false);
    const auto st = rig.engine.status();
    REQUIRE (st.lockMask[0] == 1u << param::filt);
    REQUIRE (st.lockMask[1] == 0u);
}

TEST_CASE ("gabarit : case vide, l'encodeur ne fait rien ; le verrou hors gabarit ne joue pas et revient avec le projet", "[engine][gabarit]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    turn (rig, param::kill, 800); // verrou de KILL dans la scene 02, gabarit par defaut
    hold (rig, cc::buttonB, false);
    for (int i = 0; i < Engine::faderSteps; ++i)
        rig.engine.control (cc::master, cc::relativeCenter + 1); // fader en butee B
    rig.run (rate / 2);
    REQUIRE (rig.engine.status().params[param::kill] == Approx (800.0f / 1024.0f));

    ProjectData data = rig.engine.project();
    data.bank[1].cases[5] = param::none; // KILL sort du gabarit de la scene 02
    rig.engine.loadProject (data, 0);
    rig.run (rate / 2);
    auto st = rig.engine.status();
    REQUIRE (st.params[param::kill] == 0.0f);
    REQUIRE (st.lockMask[1] == 0u);
    turn (rig, 5, 400); // case vide
    rig.run (block);
    REQUIRE (rig.engine.status().params[param::kill] == 0.0f);

    data = rig.engine.project();
    REQUIRE (data.bank[1].locked[param::kill]); // le verrou est reste dans la banque
    REQUIRE (data.bank[1].raw[param::kill] == 800);
    data.bank[1].cases[5] = param::kill;
    rig.engine.loadProject (data, 0);
    rig.run (rate / 2);
    REQUIRE (rig.engine.status().params[param::kill] == Approx (800.0f / 1024.0f));
}

// ---- Changer une case depuis la MK2 (SPEC.md, « Slice 10 », 10.B)

TEST_CASE ("A ou B tenu + SHIFT + encodeur : le candidat defile par crans, rien n'est range avant le relachement", "[engine][gabarit]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    rig.engine.control (cc::shift, 127);
    turn (rig, 6, 63); // case 7, LOFI : pas encore un cran
    REQUIRE (rig.engine.status().pickCase == 6);
    REQUIRE (rig.engine.status().pickParam == param::lofi);
    turn (rig, 6, 1);  // 64 pas : un cran ; REV, deja en case 8, est saute : GATE
    REQUIRE (rig.engine.status().pickParam == param::gate);
    turn (rig, 6, 16 * 64); // butee : GRAIN est le dernier de la liste (30 parametres, GRAIN2 saute sans son principal)
    REQUIRE (rig.engine.status().pickParam == param::grain);
    turn (rig, 6, -12 * 64); // 12 crans en arriere (RISE, dont le principal, DLY, est dans le gabarit, CHOR, FLNG, NOISE, GAIN, SCAT, RTRG2, LFO, COMB, DROP, DUCK, GATE) : les seconds sans leur principal sont sautes
    REQUIRE (rig.engine.status().pickParam == param::gate);
    turn (rig, 6, -64); // LOFI, le parametre de la case elle-meme, reste dans la liste
    REQUIRE (rig.engine.status().pickParam == param::lofi);
    turn (rig, 6, -5 * 64); // les 6 parametres des autres cases sont sautes : case vide, butee basse
    REQUIRE (rig.engine.status().pickParam == param::none);
    turn (rig, 6, 3 * 64); // LOFI, GATE, DUCK (GATE2 saute : GATE n'est pas dans une autre case)
    REQUIRE (rig.engine.status().pickParam == param::duck);
    REQUIRE (rig.engine.status().cases == param::legacyCases); // la scene n'a pas bouge
    REQUIRE (rig.engine.status().lockMask[1] == 0u);            // et le geste n'a pose aucun verrou

    rig.engine.control (cc::shift, 0); // range : DUCK en case 7, les autres cases ne bougent pas
    auto st = rig.engine.status();
    REQUIRE (st.pickCase == -1);
    REQUIRE (st.cases[6] == param::duck);
    REQUIRE (st.cases[0] == param::filt);
    hold (rig, cc::buttonB, false);
    REQUIRE (rig.engine.status().cases[6] == param::duck); // rien de tenu : gabarit du cote B

    hold (rig, cc::buttonA, true); // la scene en A garde le gabarit par defaut
    REQUIRE (rig.engine.status().cases == param::legacyCases);
}

TEST_CASE ("un second ne se propose que si son principal est dans le gabarit ; le principal sorti emporte son second", "[engine][gabarit]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    rig.engine.control (cc::shift, 127);
    turn (rig, 6, 64); // case 7 : de LOFI a GATE
    rig.engine.control (cc::shift, 0);
    REQUIRE (rig.engine.status().cases[6] == param::gate);

    rig.engine.control (cc::shift, 127);
    turn (rig, 7, 64); // case 8, REV : GATE est pris, GATE2 se propose maintenant
    REQUIRE (rig.engine.status().pickParam == param::gate2);
    rig.engine.control (cc::shift, 0);
    REQUIRE (rig.engine.status().cases[7] == param::gate2);

    rig.engine.control (cc::shift, 127);
    turn (rig, 6, -10 * 64); // case 7 videe : GATE sort du gabarit
    rig.engine.control (cc::shift, 0);
    REQUIRE (rig.engine.status().cases[6] == param::none);
    REQUIRE (rig.engine.status().cases[7] == param::none); // GATE2 part avec lui
    REQUIRE (rig.engine.status().cases[0] == param::filt);
}

TEST_CASE ("case vide : la liste part du parametre qui suit celui de la case d'avant ; pas de trou dans un gabarit", "[engine][gabarit]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    auto pick = [&rig] (int position, int steps)
    {
        rig.engine.control (cc::shift, 127);
        turn (rig, position, steps);
        const int candidate = rig.engine.status().pickParam;
        rig.engine.control (cc::shift, 0);
        return candidate;
    };
    pick (6, -10 * 64);                          // case 7 videe : REV glisse de la case 8 a la case 7
    REQUIRE (rig.engine.status().cases[6] == param::rev);
    pick (6, -10 * 64);                          // case 7 videe de nouveau : 6 cases remplies, 2 vides
    REQUIRE (pick (5, 5 * 64) == param::drop);   // case 6 : de KILL a DROP (LOFI, REV, GATE, DUCK, DROP ; GATE2 et DUCK2 sautes)
    REQUIRE (pick (6, 64) == param::comb);       // case 7, vide : le premier cran suit DROP, pas le debut de la liste
    REQUIRE (pick (7, 64) == param::comb2);      // case 8, vide : suit COMB
    REQUIRE (rig.engine.status().cases[7] == param::comb2);

    pick (1, -10 * 64);                          // case 2 videe (DLY) : tout ce qui suit se tasse vers la gauche
    const auto st = rig.engine.status();
    REQUIRE (st.cases[0] == param::filt);
    REQUIRE (st.cases[1] == param::frz);
    REQUIRE (st.cases[5] == param::comb);
    REQUIRE (st.cases[6] == param::comb2);
    REQUIRE (st.cases[7] == param::none);
}

TEST_CASE ("vu-metre : crete de la sortie, ecretage compte au-dessus du plein niveau", "[engine]")
{
    Engine engine;
    engine.prepare (rate);
    std::vector<float> in (512, 0.5f), outL (512), outR (512);
    engine.process (in.data(), in.data(), outL.data(), outR.data(), 512);
    REQUIRE (engine.status().outPeak == 0.5f); // fader en A : le direct
    REQUIRE (engine.status().loopPeak == 0.0f);
    REQUIRE (engine.status().clips == 0);

    std::fill (in.begin(), in.end(), 0.0f);
    engine.process (in.data(), in.data(), outL.data(), outR.data(), 512);
    REQUIRE (engine.status().outPeak < 0.5f); // la crete retombe
    REQUIRE (engine.status().outPeak > 0.4f);

    std::fill (in.begin(), in.end(), 1.5f);
    engine.process (in.data(), in.data(), outL.data(), outR.data(), 512);
    REQUIRE (engine.status().clips == 1);
}

TEST_CASE ("choix d'une case : case vide en butee basse, range au relachement de A ou B, abandon par un autre encodeur", "[engine][gabarit]")
{
    Rig rig;
    hold (rig, cc::buttonB, true);
    rig.engine.control (cc::shift, 127);
    turn (rig, 1, -10 * 64); // case 2, DLY : butee basse, case vide
    REQUIRE (rig.engine.status().pickParam == param::none);
    turn (rig, 4, 64);       // un autre encodeur : la case 2 est abandonnee, case 5 de SPD a GATE (KILL, LOFI, REV sautes)
    REQUIRE (rig.engine.status().pickCase == 4);
    REQUIRE (rig.engine.status().pickParam == param::gate);
    hold (rig, cc::buttonB, false); // B relache avant SHIFT : range aussi
    rig.engine.control (cc::shift, 0);

    const auto st = rig.engine.status();
    REQUIRE (st.cases[1] == param::dly);  // abandonne
    REQUIRE (st.cases[4] == param::gate);
    REQUIRE (st.cases[5] == param::kill); // les autres cases ne bougent pas
}

TEST_CASE ("choix d'une case : sans effet sur un emplacement vide tenu face a une scene ; sans A ni B, SHIFT + encodeur regle le gabarit montre", "[engine][gabarit]")
{
    Rig rig;
    hold (rig, cc::buttonA, true);
    rig.engine.control (cc::clear, 127); // A tenu + ERASE relache : emplacement A libere
    rig.engine.control (cc::clear, 0);
    rig.engine.control (cc::shift, 127);
    turn (rig, 0, 128);
    REQUIRE (rig.engine.status().pickCase == -1);
    hold (rig, cc::buttonA, false);

    turn (rig, 5, 64); // SHIFT tenu, ni A ni B : case 6, KILL, un cran plus loin GATE ; gabarit montre, celui de la scene en B
    REQUIRE (rig.engine.status().pickCase == 5);
    REQUIRE (rig.engine.status().pickParam == param::gate);
    rig.engine.control (cc::shift, 0);
    rig.run (block);
    REQUIRE (rig.engine.status().params[param::kill] == 0.0f); // aucune valeur n'a bouge
    REQUIRE (rig.engine.status().cases[5] == param::gate);
    REQUIRE (rig.engine.status().cases[6] == param::lofi);
    REQUIRE (rig.engine.project().bank[1].cases[5] == param::gate); // range dans la scene 02, en B
}

// ---- LFO : moduler la case d'avant (SPEC.md, « Slice 10 », 10.H)

namespace
{
    namespace menu = misstrack::menu;

    /** Pas bruts au milieu du cran `rank` de LFO2. */
    constexpr int lfoRate (int rank) { return (int) (1024.0 * (rank + 0.5) / param::lfoRates); }

    /** Scene 01 en A (gabarit par defaut), scene 02 en B : FILT case 1, LFO case 2 verrouille a
        `depth`, LFO2 case 3 verrouille au cran `rank`. */
    void lfoInB (Rig& rig, int wave, int depth, int rank)
    {
        ProjectData data = rig.engine.project();
        data.slots = { 0, 1 };
        auto& scene = data.bank[1];
        scene.cases[1] = param::lfo;
        scene.cases[2] = param::lfo2;
        scene.locked[param::lfo] = true;
        scene.raw[param::lfo] = depth;
        scene.locked[param::lfo2] = true;
        scene.raw[param::lfo2] = lfoRate (rank);
        data.settings[menu::lfoWave] = wave;
        rig.engine.loadProject (data, 0);
    }

    void fade (Rig& rig, int steps) { rig.engine.control (cc::master, cc::relativeCenter + steps); }

    /** Plus petite et plus grande valeur jouee du parametre sur `samples` echantillons. */
    std::pair<float, float> swing (Rig& rig, int index, std::int64_t samples)
    {
        float low = 2.0f, high = -2.0f;
        for (std::int64_t done = 0; done < samples; done += block)
        {
            rig.run (block);
            const float v = rig.engine.status().params[(std::size_t) index];
            low = std::min (low, v);
            high = std::max (high, v);
        }
        return { low, high };
    }
}

TEST_CASE ("LFO du seul cote B : rien en butee A, la moitie a mi-course, plein en butee B", "[engine][lfo]")
{
    Rig rig;
    lfoInB (rig, param::lfoTri, 1024, 5); // TRI, profondeur a fond, une periode par noire (24 tics)
    rig.run (bar);
    const auto atA = swing (rig, param::filt, bar);
    REQUIRE (atA.first == 0.0f);
    REQUIRE (atA.second == 0.0f);

    fade (rig, 8); // mi-course : +-256 pas autour du centre, (0,5 - 0,04) / 0,96 = 0,479
    rig.run ((std::int64_t) rate / 2);
    const auto middle = swing (rig, param::filt, bar);
    REQUIRE (middle.second == Approx (0.479f).margin (0.02));
    REQUIRE (middle.first == Approx (-0.479f).margin (0.02));

    fade (rig, 8); // butee B : toute la course
    rig.run ((std::int64_t) rate / 2);
    const auto atB = swing (rig, param::filt, bar);
    REQUIRE (atB.second > 0.97f);
    REQUIRE (atB.first < -0.97f);
    REQUIRE (rig.engine.status().params[param::dly] == 0.0f); // DLY, sorti du gabarit de B : au neutre
}

TEST_CASE ("LFO : cale sur la clock, forme du menu, inversee en profondeur negative", "[engine][lfo]")
{
    for (const int depth : { 1024, 0 })
    {
        Rig rig;
        lfoInB (rig, param::lfoSaw, depth, 3); // SAW, une periode par mesure
        fade (rig, 16);
        rig.run (4 * bar + block); // le dernier bloc commence sur une barre : debut de la rampe
        const float sign = depth == 0 ? -1.0f : 1.0f;
        REQUIRE (rig.engine.status().params[param::filt] == Approx (sign).margin (0.03));
        rig.run (bar / 4); // un quart de periode plus loin : a mi-hauteur, (0,5 - 0,04) / 0,96 = 0,479
        REQUIRE (rig.engine.status().params[param::filt] == Approx (sign * 0.479f).margin (0.03));
        rig.run (bar / 2); // trois quarts : de l'autre cote
        REQUIRE (rig.engine.status().params[param::filt] == Approx (-sign * 0.479f).margin (0.03));
    }
}

TEST_CASE ("LFO : la rampe repart de la barre de mesure qui precede le depart de la butee A", "[engine][lfo]")
{
    Rig rig;
    lfoInB (rig, param::lfoSaw, 1024, 1); // SAW, une periode de 4 mesures
    rig.run (2 * bar + bar / 2);          // fader en butee A, au milieu de la mesure 3
    fade (rig, 16);                       // depart : l'origine est la barre de la mesure 3 (tic 192)
    rig.run (bar / 2 + block);            // barre suivante : 1 mesure sur 4, la rampe est a mi-hauteur du haut, (0,5 - 0,04) / 0,96 = 0,479
    REQUIRE (rig.engine.status().params[param::filt] == Approx (0.479f).margin (0.03)); // calee sur le Start : 3 mesures sur 4, soit - 0,479

    fade (rig, -16);       // retour en butee A
    rig.run (bar / 2);     // milieu de la mesure 5
    fade (rig, 16);        // nouveau depart : l'origine passe a la barre de la mesure 5 (tic 384)
    rig.run (bar / 2);     // barre suivante : de nouveau 1 mesure sur 4
    REQUIRE (rig.engine.status().params[param::filt] == Approx (0.479f).margin (0.03));
}

TEST_CASE ("LFO : la vitesse suit les crans de LFO2, et sans tempo connu il est hors circuit", "[engine][lfo]")
{
    Rig slow;
    lfoInB (slow, param::lfoSqr, 1024, 1); // SQR, une periode de 4 mesures : 2 mesures en haut, 2 en bas
    fade (slow, 16);
    slow.run (4 * bar + block);
    REQUIRE (slow.engine.status().params[param::filt] == 1.0f);
    slow.run (bar);
    REQUIRE (slow.engine.status().params[param::filt] == 1.0f);
    slow.run (bar);
    REQUIRE (slow.engine.status().params[param::filt] == -1.0f);

    Rig mute;
    mute.clockOn = false; // aucun tic : pas de tempo
    lfoInB (mute, param::lfoSqr, 1024, 5);
    fade (mute, 16);
    mute.run ((std::int64_t) rate / 2);
    const auto still = swing (mute, param::filt, bar);
    REQUIRE (still.first == 0.0f);
    REQUIRE (still.second == 0.0f);
}

TEST_CASE ("LFO des deux cotes a deux cibles : chacun suit son cote du fader, borne a la course", "[engine][lfo]")
{
    Rig rig;
    ProjectData data = rig.engine.project();
    data.slots = { 0, 1 };
    data.bank[0].cases[1] = param::lfo; // scene 01 : LFO case 2, cible FILT
    data.bank[0].locked[param::lfo] = true;
    data.bank[0].raw[param::lfo] = 1024;
    data.bank[1].cases[7] = param::lfo; // scene 02 : LFO case 8, cible LOFI (case 7)
    data.bank[1].locked[param::lfo] = true;
    data.bank[1].raw[param::lfo] = 1024;
    rig.engine.loadProject (data, 0);
    rig.run (bar);

    const auto filtA = swing (rig, param::filt, bar); // butee A : FILT balaie, une periode par mesure
    REQUIRE (filtA.second > 0.97f);
    REQUIRE (filtA.first < -0.97f);
    REQUIRE (swing (rig, param::lofi, bar).second == 0.0f);

    fade (rig, 16);
    rig.run ((std::int64_t) rate / 2);
    const auto filtB = swing (rig, param::filt, bar); // butee B : FILT au repos, LOFI module
    REQUIRE (filtB.first == 0.0f);
    REQUIRE (filtB.second == 0.0f);
    const auto lofiB = swing (rig, param::lofi, bar); // LOFI part de 0 : la moitie basse de la forme est ecretee
    REQUIRE (lofiB.first == 0.0f);
    REQUIRE (lofiB.second == Approx (0.5f).margin (0.02));
}

TEST_CASE ("LFO : un premier verrou sur la cible part de la valeur sans la modulation", "[engine][lfo]")
{
    Rig rig;
    lfoInB (rig, param::lfoSqr, 1024, 5); // SQR : la valeur jouee de FILT est toujours en butee
    fade (rig, 16);
    rig.run ((std::int64_t) rate / 2);
    REQUIRE (std::abs (rig.engine.status().params[param::filt]) == 1.0f);
    hold (rig, cc::buttonB, true);
    turn (rig, 0, 100); // FILT : 512 + 100 = 612, (100 / 512 - 0,04) / 0,96 = 0,162
    const auto st = rig.engine.status();
    hold (rig, cc::buttonB, false);
    REQUIRE (st.locks[1][param::filt] == Approx (0.162f).margin (0.002));
}

// ---- Lot 2 : mode ROLL, RTRG2, SCAT (SPEC.md, « Slice 10 », 10.E)

TEST_CASE ("menu RTRG MODE sur ROLL : le cycle d'une mesure passe au lecteur de la boucle", "[engine][roll]")
{
    Rig rig;
    loopInB (rig);
    ProjectData data = rig.engine.project();
    data.settings[menu::retrigMode] = 1;
    data.current[param::rtrg] = 1024; // cycle de 1 mesure
    rig.engine.loadProject (data, 0);
    rig.runTo (6 * bar); // debut de boucle, barre de mesure : debut d'un cycle

    rig.runTo (6 * bar + 9000 + 201); // premier quart : lecture telle quelle
    REQUIRE (rig.source (rig.outL.size() - 1) == 2 * bar + 9000 + 200);
    rig.runTo (6 * bar + 18000 + 9000 + 201); // deuxieme quart : la noire repetee 2 fois
    REQUIRE (std::llabs (rig.source (rig.outL.size() - 1) - (2 * bar + 18000 + 200)) <= 1);
    rig.runTo (6 * bar + 54000 + 5 * 2250 + 201); // dernier quart : 8 fois
    REQUIRE (std::llabs (rig.source (rig.outL.size() - 1) - (2 * bar + 54000 + 200)) <= 1);
    rig.runTo (7 * bar + 9000 + 201); // le cycle recommence a la barre
    REQUIRE (rig.source (rig.outL.size() - 1) == 2 * bar + bar + 9000 + 200);
}

TEST_CASE ("SCAT verrouille a fond en B : chaque double croche vient d'ailleurs dans sa mesure, la retouche retire le motif", "[engine][scat]")
{
    Rig rig;
    loopInB (rig);
    ProjectData data = rig.engine.project();
    data.slots = { 0, 1 };
    data.bank[1].cases[0] = param::scat; // scene 02 : SCAT en case 1
    data.bank[1].locked[param::scat] = true;
    data.bank[1].raw[param::scat] = 1024;
    rig.engine.loadProject (data, 0);
    rig.runTo (6 * bar);

    auto sources = [&rig] (int firstBar)
    {
        std::array<int, 32> found {};
        for (int k = 0; k < 32; ++k) // un tour de la boucle de 2 mesures
        {
            rig.runTo ((std::int64_t) firstBar * bar + k * 4500 + 201);
            const std::int64_t in = rig.source (rig.outL.size() - 1) - 2 * bar;
            REQUIRE (std::llabs (in % 4500 - 200) <= 1);
            found[(std::size_t) k] = (int) (in / 4500);
            REQUIRE (found[(std::size_t) k] != k);           // jamais a sa place
            REQUIRE (found[(std::size_t) k] / 16 == k / 16); // meme mesure de la boucle
        }
        return found;
    };
    const auto first = sources (6);
    REQUIRE (sources (8) == first); // le motif se repete
    for (std::size_t k = 0; k < 16; ++k) // la fenetre recoit le meme motif (slice 11)
        REQUIRE ((int) rig.engine.status().scatSource[k] == first[k]);
    REQUIRE (rig.engine.status().scatFlip == 0); // SCAT2 au neutre : rien a l'envers

    hold (rig, cc::buttonB, true);
    turn (rig, 0, 10); // retouche du verrou de SCAT, deja en butee : meme valeur, nouveau motif
    hold (rig, cc::buttonB, false);
    rig.runTo (12 * bar);
    REQUIRE (sources (12) != first);
}

// ---- GRAIN (SPEC.md, « Lot 3 », 10.F)

TEST_CASE ("GRAIN verrouille en B : a 0 la boucle sort intacte, a fond une nappe la remplace sans depasser le plein niveau", "[engine][grain]")
{
    auto play = [] (int raw, bool placed)
    {
        Rig rig;
        rig.sine = true;
        loopInB (rig);
        if (placed)
        {
            ProjectData data = rig.engine.project();
            data.slots = { 0, 1 };
            data.bank[1].cases[0] = param::grain; // scene 02 : GRAIN en case 1
            data.bank[1].locked[param::grain] = true;
            data.bank[1].raw[param::grain] = raw;
            rig.engine.loadProject (data, 0);
        }
        rig.runTo (8 * bar);
        rig.run (bar);
        return rig.outL;
    };
    const auto plain = play (0, false);
    REQUIRE (play (0, true) == plain); // GRAIN dans le gabarit, a 0 : echantillon par echantillon

    const auto cloud = play (1024, true);
    REQUIRE (cloud != plain);
    double energy = 0.0;
    float peak = 0.0f;
    for (const float x : cloud)
    {
        energy += (double) x * x;
        peak = std::max (peak, std::abs (x));
    }
    REQUIRE (std::sqrt (energy / (double) cloud.size()) > 0.1); // la nappe sonne
    REQUIRE (peak <= 1.0f);
}

// ---- Vignettes d'effet de la fenetre (slice 11) : ce que `Status` porte en plus des valeurs jouees

TEST_CASE ("vignettes : la position de la clock avance d'une mesure par mesure, les trous de DROP suivent sa valeur", "[engine][vignettes]")
{
    Rig rig;
    loopInB (rig);
    rig.runTo (6 * bar);
    const double before = rig.engine.status().tick;
    rig.runTo (7 * bar);
    REQUIRE (rig.engine.status().tick - before == Approx (96.0).margin (0.5));

    REQUIRE (rig.engine.status().dropHoles == 0); // DROP hors gabarit : aucun trou
    REQUIRE (rig.engine.status().duckGain == 1.0f);
    for (std::size_t i = 0; i < 16; ++i)
        REQUIRE (rig.engine.status().scatSource[i] == i); // SCAT au neutre : chaque double croche a sa place

    ProjectData data = rig.engine.project();
    data.slots = { 0, 1 };
    data.bank[1].cases[0] = param::drop; // scene 02 : DROP en case 1, verrouille a mi-course
    data.bank[1].locked[param::drop] = true;
    data.bank[1].raw[param::drop] = 512;
    rig.engine.loadProject (data, 0);
    rig.runTo (8 * bar);
    const auto half = rig.engine.status().dropHoles;
    REQUIRE (half != 0);
    data.bank[1].raw[param::drop] = 1024;
    rig.engine.loadProject (data, 0);
    rig.runTo (9 * bar);
    const auto full = rig.engine.status().dropHoles;
    REQUIRE ((full & half) == half); // monter la densite ajoute des trous sans deplacer les autres
    REQUIRE (full != half);
    REQUIRE (full != 0xffff);        // 90 % au plus
}

// ---- Gabarit courant : changer une case sans scene posee (demande du 2026-12-10)

TEST_CASE ("emplacements vides : A ou B tenu + SHIFT + encodeur regle le gabarit courant, le reset general le remet par defaut", "[engine][gabarit]")
{
    Rig rig;
    for (const int button : { cc::buttonA, cc::buttonB }) // les deux emplacements liberes
    {
        hold (rig, button, true);
        rig.engine.control (cc::clear, 127);
        rig.engine.control (cc::clear, 0);
        hold (rig, button, false);
    }
    REQUIRE (rig.engine.status().scene[0] == -1);
    REQUIRE (rig.engine.status().scene[1] == -1);

    hold (rig, cc::buttonB, true);
    rig.engine.control (cc::shift, 127);
    REQUIRE (rig.engine.status().cases == param::defaultCases); // gabarit courant : FILT en case 1, le reste vide
    turn (rig, 1, 64); // case 2, vide : un cran plus loin DLY (FILT, en case 1, est saute)
    REQUIRE (rig.engine.status().pickCase == 1);
    REQUIRE (rig.engine.status().pickParam == param::dly);
    rig.engine.control (cc::shift, 0);
    hold (rig, cc::buttonB, false);
    REQUIRE (rig.engine.status().cases[1] == param::dly);
    REQUIRE (rig.engine.status().cases[2] == param::none);

    turn (rig, 1, 400); // l'encodeur 2 seul tient maintenant DLY
    turn (rig, 2, 400); // la case 3 est vide : rien
    rig.run (block);
    REQUIRE (rig.engine.status().params[param::dly] == Approx (400.0f / 1024.0f));
    REQUIRE (rig.engine.status().params[param::frz] == 0.0f);

    rig.engine.control (cc::clear, 127); // reset general : ERASE tenu + appui de l'encodeur maitre
    rig.engine.control (cc::masterPush, 127);
    rig.engine.control (cc::masterPush, 0);
    rig.engine.control (cc::clear, 0);
    REQUIRE (rig.engine.status().scene[1] == 0); // la scene 01 revient en B
    hold (rig, cc::buttonB, true); // B libere : les deux emplacements vides, le gabarit courant est revenu par defaut
    rig.engine.control (cc::clear, 127);
    rig.engine.control (cc::clear, 0);
    hold (rig, cc::buttonB, false);
    REQUIRE (rig.engine.status().cases == param::defaultCases);
}

// ---- NOISE (SPEC.md, « NOISE, FLNG, CHOR », 10.J)

namespace
{
    /** Scene 02 en B : NOISE en case 2, verrouille a `level` pas bruts, type par defaut (UP) ; GAIN a
        - 12 dB pour que le limiteur ne travaille pas (boucle et souffle restent sous le plein niveau). */
    void noiseInB (Rig& rig, int level)
    {
        ProjectData data = rig.engine.project();
        data.slots = { 0, 1 };
        auto& scene = data.bank[1];
        scene.cases[1] = param::noise;
        scene.cases[2] = param::gain;
        scene.locked[param::noise] = level > 0;
        scene.raw[param::noise] = level;
        scene.locked[param::gain] = true;
        scene.raw[param::gain] = 0;
        rig.engine.loadProject (data, 0);
    }
}

TEST_CASE ("NOISE : rien en butee A, un souffle avec la boucle en B", "[engine][noise]")
{
    Rig with, without;
    for (Rig* rig : { &with, &without })
    {
        rig->sine = true;
        noiseInB (*rig, rig == &with ? 1024 : 0);
        rig->run (4 * bar + bar / 2); // assez de mesures en memoire pour que le depart de la butee A capture une boucle
    }
    for (std::size_t i = 0; i < with.outL.size(); i += 7) // butee A : le direct, au bit pres
        REQUIRE (with.outL[i] == with.input ((std::int64_t) i));

    fade (with, 16);
    fade (without, 16);
    with.run (2 * bar);
    without.run (2 * bar);
    REQUIRE (with.engine.status().loop);
    REQUIRE (with.engine.status().params[param::noise] == 1.0f);
    double difference = 0.0;
    for (std::size_t i = 0; i < with.outL.size(); ++i)
        difference += std::abs ((double) with.outL[i] - without.outL[i]);
    REQUIRE (difference / (double) with.outL.size() > 0.001); // le souffle s'ajoute a la boucle

    fade (with, -16); // retour en butee A : le souffle s'arrete avec la boucle
    with.run (bar);
    with.run (4800);
    for (std::size_t i = 0; i < with.outL.size(); ++i)
        REQUIRE (with.outL[i] == with.input (with.n - 4800 + (std::int64_t) i));
}

TEST_CASE ("NOISE : le fader fait la montee, de 0 en butee A au verrou de la scene en butee B", "[engine][noise]")
{
    Rig rig;
    rig.sine = true;
    noiseInB (rig, 683); // deux tiers
    rig.run (4 * bar + bar / 2);
    REQUIRE (rig.engine.status().params[param::noise] == 0.0f);
    fade (rig, 8); // mi-course : la moitie du verrou
    rig.run (4800);
    REQUIRE (rig.engine.status().params[param::noise] == Approx (0.5f * 683.0f / 1024.0f).margin (0.01));
    fade (rig, 8);
    rig.run (bar); // butee B : il tient, sans horloge propre
    REQUIRE (rig.engine.status().params[param::noise] == Approx (683.0f / 1024.0f).margin (0.01));
    rig.run (8 * bar);
    REQUIRE (rig.engine.status().params[param::noise] == Approx (683.0f / 1024.0f).margin (0.01));
}

TEST_CASE ("NOISE TIME : fader pousse d'un coup, la position du souffle monte en 4 mesures vers le verrou, puis tient", "[engine][noise]")
{
    Rig rig;
    rig.sine = true;
    noiseInB (rig, 1024);
    rig.run (4 * bar + bar / 2);
    fade (rig, 16); // d'un coup en butee B
    rig.run (bar / 8);
    REQUIRE (rig.engine.status().params[param::noise] == 1.0f); // la valeur visee
    REQUIRE (rig.engine.status().noisePos < 0.05f);             // le souffle part du bas
    rig.run (2 * bar - bar / 8);
    REQUIRE (rig.engine.status().noisePos == Approx (0.5f).margin (0.02));
    rig.run (3 * bar);
    REQUIRE (rig.engine.status().noisePos == 1.0f);

    fade (rig, -16); // retour en A, puis nouveau depart : la montee repart du bas
    rig.run (bar);
    fade (rig, 16);
    rig.run (bar / 8);
    REQUIRE (rig.engine.status().noisePos < 0.05f);
}

// ---- FLNG (SPEC.md, « NOISE, FLNG, CHOR », 10.K)

namespace
{
    /** Scene 02 en B : FLNG en case 2, verrouille a `amount` pas bruts, FLNG2 en case 4 sur `sweep` pas
        bruts ; GAIN a - 12 dB pour que le limiteur ne travaille pas. */
    void flngInB (Rig& rig, int amount, int sweep)
    {
        ProjectData data = rig.engine.project();
        data.slots = { 0, 1 };
        auto& scene = data.bank[1];
        scene.cases[1] = param::flng;
        scene.cases[2] = param::gain;
        scene.cases[3] = param::flng2;
        scene.locked[param::flng] = amount > 0;
        scene.raw[param::flng] = amount;
        scene.locked[param::flng2] = true;
        scene.raw[param::flng2] = sweep;
        scene.locked[param::gain] = true;
        scene.raw[param::gain] = 0;
        rig.engine.loadProject (data, 0);
    }

    float peakOf (const std::vector<float>& x)
    {
        float p = 0.0f;
        for (const float v : x)
            p = std::max (p, std::abs (v));
        return p;
    }
}

TEST_CASE ("FLNG : rien en butee A, la boucle flangee en B", "[engine][flng]")
{
    Rig with, without;
    for (Rig* rig : { &with, &without })
    {
        rig->sine = true;
        flngInB (*rig, rig == &with ? 1024 : 0, 427); // 2 mesures (milieu du cran 2 : 1024 x 2,5 / 6 = 427)
        rig->run (4 * bar + bar / 2);
    }
    for (std::size_t i = 0; i < with.outL.size(); i += 7) // butee A : le direct, au bit pres
        REQUIRE (with.outL[i] == with.input ((std::int64_t) i));

    fade (with, 16);
    fade (without, 16);
    with.run (2 * bar);
    without.run (2 * bar);
    REQUIRE (with.engine.status().loop);
    REQUIRE (with.engine.status().params[param::flng] == 1.0f);
    double difference = 0.0;
    for (std::size_t i = 0; i < with.outL.size(); ++i)
        difference += std::abs ((double) with.outL[i] - without.outL[i]);
    REQUIRE (difference / (double) with.outL.size() > 0.001);

    fade (with, -16); // retour en butee A : le direct seul
    with.run (bar);
    with.run (4800);
    for (std::size_t i = 0; i < with.outL.size(); ++i)
        REQUIRE (with.outL[i] == with.input (with.n - 4800 + (std::int64_t) i));
}

TEST_CASE ("FLNG : le balayage part de la barre qui precede le depart de la butee A", "[engine][flng]")
{
    // Boucle : une sinusoide de 94 Hz (0,0123 radian par echantillon). Retard long (6 ms, 288
    // echantillons) : le signal retarde arrive presque a l'envers (0,0123 x 288 = 3,5 radians), le
    // niveau s'effondre. Retard court (14 echantillons, 0,18 radian) : il s'ajoute, le niveau monte.
    // Balayage de 8 mesures, depart de la butee A juste apres la barre 4 : origine a la barre 4. Compte
    // depuis le Start, le balayage serait a sa moitie (retard court) a la barre 4, et l'ordre inverse.
    Rig rig;
    rig.sine = true;
    flngInB (rig, 1024, 85); // 8 mesures (milieu du cran 0 : 1024 x 0,5 / 6 = 85)
    rig.run (4 * bar + bar / 16);
    fade (rig, 16);
    rig.run (bar / 16);
    rig.run (bar / 8); // de 4,125 a 4,25 : debut du balayage, retard long
    const float start = peakOf (rig.outL);
    rig.run (3 * bar + bar / 2);
    rig.run (bar / 2); // de 7,75 a 8,25 : autour de la moitie, retard court
    const float middle = peakOf (rig.outL);
    rig.run (3 * bar + bar / 2);
    rig.run (bar / 4); // de 11,75 a 12 : fin du balayage, retard long
    const float end = peakOf (rig.outL);
    REQUIRE (middle > 2.0f * start);
    REQUIRE (middle > 2.0f * end);
}

// ---- CHOR (SPEC.md, « NOISE, FLNG, CHOR », 10.L)

TEST_CASE ("CHOR : rien en butee A, la boucle brassee en B, meme sans clock", "[engine][chor]")
{
    Rig with, without;
    for (Rig* rig : { &with, &without })
    {
        rig->sine = true;
        ProjectData data = rig->engine.project();
        data.slots = { 0, 1 };
        auto& scene = data.bank[1];
        scene.cases[1] = param::chor;
        scene.cases[2] = param::gain;
        scene.cases[3] = param::chor2;
        scene.locked[param::chor] = rig == &with;
        scene.raw[param::chor] = rig == &with ? 1024 : 0;
        scene.locked[param::chor2] = true;
        scene.raw[param::chor2] = 1024; // 5 Hz
        scene.locked[param::gain] = true;
        scene.raw[param::gain] = 0;
        rig->engine.loadProject (data, 0);
        rig->run (4 * bar + bar / 2);
    }
    for (std::size_t i = 0; i < with.outL.size(); i += 7) // butee A : le direct, au bit pres
        REQUIRE (with.outL[i] == with.input ((std::int64_t) i));

    fade (with, 16);
    fade (without, 16);
    with.run (bar / 2);
    without.run (bar / 2);
    const float before = with.engine.status().chorPhase;
    with.run (4800); // 5 Hz : un demi-tour en 100 ms
    without.run (4800);
    float moved = with.engine.status().chorPhase - before;
    moved = moved < 0.0f ? moved + 1.0f : moved;
    REQUIRE (moved == Approx (0.5f).margin (0.02));
    REQUIRE (with.engine.status().params[param::chor] == 1.0f);
    REQUIRE (with.outL != without.outL);

    fade (with, -16); // retour en butee A : le direct seul
    with.run (bar);
    with.run (4800);
    for (std::size_t i = 0; i < with.outL.size(); ++i)
        REQUIRE (with.outL[i] == with.input (with.n - 4800 + (std::int64_t) i));
}

namespace
{
    /** Lecteur du Mac simule, sans clock MIDI : un kick a chaque temps, a `bpm`,
        et de quoi envoyer une clock MIDI a un autre tempo par-dessus. */
    struct Player
    {
        Engine engine;
        std::int64_t n = 0;
        double bpm = 160.0;
        double midiPeriod = 0.0; // echantillons par tic de la clock MIDI ; 0 : pas de clock MIDI
        double nextMidi = 0.0;

        Player() { engine.prepare (rate); }

        void run (double seconds)
        {
            const double beat = rate * 60.0 / bpm;
            float in[block], oL[block], oR[block];
            for (auto left = (std::int64_t) (seconds * rate); left > 0; left -= block)
            {
                while (midiPeriod > 0.0 && nextMidi <= (double) n)
                {
                    engine.clockTick (nextMidi);
                    nextMidi += midiPeriod;
                }
                for (int i = 0; i < block; ++i)
                {
                    const double turns = (double) (n + i) / beat;
                    const double since = (turns - std::floor (turns)) * beat / rate;
                    in[i] = 0.8f * (float) (std::sin (2.0 * 3.14159265358979 * 60.0 * since) * std::exp (-since / 0.06));
                }
                engine.process (in, in, oL, oR, block);
                n += block;
            }
        }
    };
}

TEST_CASE ("sans clock MIDI, le tempo vient de l'audio et la capture se fait aussitot", "[engine][audiosync]")
{
    Player p;
    p.run (2.0);
    REQUIRE (! p.engine.status().audioSync);
    REQUIRE (p.engine.status().bpm == 0.0);

    p.run (6.0);
    const auto s = p.engine.status();
    REQUIRE (s.audioSync);
    REQUIRE (s.clockRunning);
    REQUIRE (s.countedFromStart);
    REQUIRE (s.bpm == Approx (160.0).margin (0.1));

    p.engine.control (cc::capture, 127); // 2 mesures, deja en memoire : les tics de l'accroche sont dates dans le passe
    p.engine.control (cc::capture, 0);
    p.run (0.1);
    REQUIRE (p.engine.status().loop);
    REQUIRE (p.engine.status().loopBpm == Approx (160.0).margin (0.1));
}

TEST_CASE ("la clock MIDI a la priorite sur l'audio", "[engine][audiosync]")
{
    Player p;
    p.midiPeriod = rate * 60.0 / (150.0 * 24.0); // la DT2 a 150 BPM, l'audio a 160
    p.engine.clockStart();
    p.run (12.0);
    const auto s = p.engine.status();
    REQUIRE (! s.audioSync);
    REQUIRE (s.bpm == Approx (150.0).margin (0.01));
}

TEST_CASE ("la clock MIDI reprend la main sur l'audio, sans Start : les mesures ne sont plus comptees", "[engine][audiosync]")
{
    Player p;
    p.run (8.0);
    REQUIRE (p.engine.status().audioSync);

    p.midiPeriod = rate * 60.0 / (150.0 * 24.0);
    p.nextMidi = (double) p.n;
    p.run (8.0);
    auto s = p.engine.status();
    REQUIRE (! s.audioSync);
    REQUIRE (! s.countedFromStart);
    REQUIRE (s.bpm == Approx (150.0).margin (0.01));

    p.engine.clockStart();
    p.run (1.0);
    REQUIRE (p.engine.status().countedFromStart);
}

TEST_CASE ("2 s sans message de clock MIDI : l'audio reprend la clock", "[engine][audiosync]")
{
    Player p;
    p.midiPeriod = rate * 60.0 / (150.0 * 24.0);
    p.engine.clockStart();
    p.run (4.0);
    REQUIRE (! p.engine.status().audioSync);

    p.midiPeriod = 0.0; // la DT2 se tait, le morceau continue
    p.run (1.5);
    REQUIRE (! p.engine.status().audioSync);
    p.run (8.5);
    const auto s = p.engine.status();
    REQUIRE (s.audioSync);
    REQUIRE (s.bpm == Approx (160.0).margin (0.1));
}
