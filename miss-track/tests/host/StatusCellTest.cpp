#include "host/StatusCell.h"

#include "engine/Messages.h"

#include <catch2/catch_test_macros.hpp>

using misstrack::Engine;
using misstrack::Status;
using misstrack::host::StatusCell;
namespace cc = misstrack::cc;

TEST_CASE ("case d'etat : rend ce que le moteur a publie", "[host][status]")
{
    Engine engine;
    engine.prepare (48000.0);
    engine.clockStart();
    engine.programChange (21);
    engine.control (cc::buttonB, 127);                    // B tenu
    engine.control (cc::master, cc::relativeCenter + 2);  // scene 03 en B (la scene 01 y est au lancement)
    engine.control (cc::encoderFirst, cc::relativeCenter + 20); // verrou sur le parametre 1

    StatusCell cell;
    cell.publish (engine);
    const Status want = engine.status();
    const Status got = cell.status();

    CHECK (got.clockRunning == want.clockRunning);
    CHECK (got.countedFromStart == want.countedFromStart);
    CHECK (got.program == 21);
    CHECK (got.lengthBars == want.lengthBars);
    CHECK (got.fader == want.fader);
    CHECK (got.heldSide == 1);
    CHECK (got.scene == want.scene);
    CHECK (got.scene[1] == 2);
    CHECK (got.sceneMask == want.sceneMask);
    CHECK (got.lockMask == want.lockMask);
    CHECK (got.locks == want.locks);
    CHECK (got.params == want.params);
    CHECK (got.menu.page == want.menu.page);
    CHECK (got.menu.values == want.menu.values);
}

TEST_CASE ("case d'etat : la position de la clock et le motif de SCAT arrivent aux ecrans", "[host][status][vignettes]")
{
    Engine engine;
    engine.prepare (48000.0);
    misstrack::ProjectData data = engine.project();
    data.slots = { -1, 1 }; // scene 02 en B : SCAT verrouille a fond
    data.bank[1].cases[0] = misstrack::param::scat;
    data.bank[1].locked[misstrack::param::scat] = true;
    data.bank[1].raw[misstrack::param::scat] = 1024;
    engine.loadProject (data, 0);
    engine.control (misstrack::cc::master, misstrack::cc::relativeCenter + Engine::faderSteps); // fader en B

    engine.clockStart();
    std::array<float, 64> in {}, outL {}, outR {};
    for (int n = 0; n < 48000; n += 64) // 1 s a 160 BPM : un tic tous les 750 echantillons
    {
        if (n % 750 < 64)
            engine.clockTick ((double) (n - n % 750));
        engine.process (in.data(), in.data(), outL.data(), outR.data(), 64);
    }

    StatusCell cell;
    cell.publish (engine);
    const Status want = engine.status();
    const Status got = cell.status();
    CHECK (want.tick > 48.0); // une demi-mesure au moins
    CHECK (got.tick == want.tick);
    CHECK (got.dropHoles == want.dropHoles);
    CHECK (got.duckGain == want.duckGain);
    CHECK (want.scatSource[0] != 0); // SCAT a fond : aucune double croche a sa place
    CHECK (got.scatSource == want.scatSource);
    CHECK (got.scatFlip == want.scatFlip);
}

TEST_CASE ("case d'etat : le menu ouvert se relit", "[host][status]")
{
    Engine engine;
    engine.prepare (48000.0);
    engine.control (cc::shift, 127);
    engine.control (cc::masterPush, 127); // SHIFT + appui maitre : ouvre le menu
    engine.control (cc::masterPush, 0);
    engine.control (cc::shift, 0);

    StatusCell cell;
    cell.publish (engine);
    CHECK (engine.status().menu.page != misstrack::menu::Page::closed);
    CHECK (cell.status().menu.page == engine.status().menu.page);
    CHECK (cell.status().menu.cursor == engine.status().menu.cursor);
}

TEST_CASE ("case d'etat : l'apercu suit la capture", "[host][status]")
{
    StatusCell cell;
    StatusCell::Overview peaks;
    peaks.fill (1.0f);
    cell.overview (peaks);
    for (const float p : peaks)
        CHECK (p == 0.0f);
}

TEST_CASE ("case d'etat : gabarit par defaut avant toute publication, puis gabarit et choix en cours du moteur", "[host][status][gabarit]")
{
    StatusCell cell;
    CHECK (cell.status().cases == misstrack::param::defaultCases);
    CHECK (cell.status().pickCase == -1);

    Engine engine;
    engine.prepare (48000.0);
    engine.control (cc::buttonB, 127);
    engine.control (cc::master, cc::relativeCenter + 1);         // scene 01 en B
    engine.control (cc::shift, 127);
    engine.control (cc::encoderFirst, cc::relativeCenter - 63);
    engine.control (cc::encoderFirst, cc::relativeCenter - 1);   // case 1 : un cran en arriere, FILT -> case vide
    cell.publish (engine);
    CHECK (cell.status().pickCase == 0);
    CHECK (cell.status().pickParam == misstrack::param::none);

    engine.control (cc::shift, 0); // range
    cell.publish (engine);
    CHECK (cell.status().pickCase == -1);
    CHECK (cell.status().cases[0] == misstrack::param::none);
    CHECK (cell.status().cases[1] == misstrack::param::none); // gabarit par defaut : FILT seul
}
