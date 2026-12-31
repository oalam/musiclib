#include "host/Sequence.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>

#include <string>
#include <vector>

namespace seq = misstables::host::seq;

namespace
{
    // Faux moteur : garde ce qu'il recoit, dans l'ordre.
    struct Log
    {
        std::vector<std::string> lines;
        void noteOn(int part, int note, float velocity) { lines.push_back("on " + std::to_string(part) + " " + std::to_string(note) + " " + std::to_string(static_cast<int>(velocity * 127.0f + 0.5f))); }
        void noteOff(int part, int note) { lines.push_back("off " + std::to_string(part) + " " + std::to_string(note)); }
        void pressure(int part, int note, float value) { lines.push_back("at " + std::to_string(part) + " " + std::to_string(note) + " " + std::to_string(static_cast<int>(value * 127.0f + 0.5f))); }
        // Tracks de la DT2 (33.G).
        void trackOn(int track, int note, int velocity) { lines.push_back("t" + std::to_string(track + 1) + " on " + std::to_string(note) + " " + std::to_string(velocity)); }
        void trackOff(int track, int note) { lines.push_back("t" + std::to_string(track + 1) + " off " + std::to_string(note)); }
        void trackCc(int track, int cc, int value) { lines.push_back("t" + std::to_string(track + 1) + " cc " + std::to_string(cc) + " " + std::to_string(value)); }
        void trackFree(int track, int cc) { lines.push_back("t" + std::to_string(track + 1) + " free " + std::to_string(cc)); }
        // Reglages (33.D) : valeurs de jeu par partie et par rang, 10 x rang au depart.
        float values[2][8] = {{0, 10, 20, 30, 40, 50, 60, 70}, {0, 10, 20, 30, 40, 50, 60, 70}};
        float param(int part, int id) const { return values[part][id]; }
        void setParam(int part, int id, float value)
        {
            values[part][id] = value;
            lines.push_back("set " + std::to_string(part) + " " + std::to_string(id) + " " + std::to_string(static_cast<int>(value)));
        }
    };

    seq::Step trig(int note, int velocity = 100, float length = 1.0f, int pressure = 0)
    {
        seq::Step s;
        s.notes[0] = static_cast<std::uint8_t>(note);
        s.count = 1;
        s.velocity = static_cast<std::uint8_t>(velocity);
        s.length = length;
        s.pressure = static_cast<std::uint8_t>(pressure);
        return s;
    }

    seq::Sequence& part(seq::Set& set, int index) { return set[static_cast<std::size_t>(seq::trackOfPart(index))]; }

    // Avance la lecture jusqu'a `until` tics, evenement par evenement, comme le rendu.
    void run(seq::Sequencer& s, Log& log, double until)
    {
        while (s.next() <= until)
            s.fire(log, s.next());
    }
}

TEST_CASE("sequence de depart : 16 pas, une page, aucun trig", "[host][seq]")
{
    const seq::Sequence s;
    REQUIRE(s.length == 16);
    REQUIRE(s.pages() == 1);
    REQUIRE_FALSE(s.steps[0].trig());
    seq::Sequence longer;
    longer.length = 17;
    REQUIRE(longer.pages() == 2);
    longer.length = 128;
    REQUIRE(longer.pages() == 8);
    REQUIRE(seq::tracks == 18);
    REQUIRE(seq::trackOfPart(1) == 17);
}

TEST_CASE("lecture : rien ne joue sans Start, le pas 1 part au top qui suit le Start", "[host][seq]")
{
    seq::Set set;
    part(set, 0).steps[0] = trig(48);
    seq::Sequencer s;
    s.load(set);
    Log log;
    REQUIRE_FALSE(s.running());
    s.top(0.0); // un top sans Start
    REQUIRE_FALSE(s.running());
    REQUIRE(s.head(16) == -1);

    s.start(log);
    REQUIRE_FALSE(s.running());
    s.top(100.0); // la position du moteur au premier top
    REQUIRE(s.running());
    REQUIRE(s.next() == 100.0);
    s.fire(log, 100.0);
    REQUIRE(log.lines == std::vector<std::string>{"on 0 48 100"});
    REQUIRE(s.head(16) == 1);
}

TEST_CASE("lecture : trigs aux pas 1, 4, 7 et 11, relaches a leur duree, la sequence boucle", "[host][seq]")
{
    seq::Set set;
    auto& p = part(set, 0);
    p.steps[0] = trig(48, 100, 1.0f);
    p.steps[3] = trig(51, 64, 0.5f);
    p.steps[6] = trig(55, 127, 2.0f, 80);
    p.steps[10] = trig(60, 1, 1.0f);
    seq::Sequencer s;
    s.load(set);
    Log log;
    s.start(log);
    s.top(0.0);
    run(s, log, 16 * 6.0); // une mesure, et le pas 1 du second tour

    const std::vector<std::string> expected{
        "on 0 48 100", "off 0 48",              // tic 0, puis 6
        "on 0 51 64", "off 0 51",               // tic 18, puis 21
        "on 0 55 127", "at 0 55 80", "off 0 55", // tic 36, puis 48
        "on 0 60 1", "off 0 60",                // tic 60, puis 66
        "on 0 48 100"};                         // tic 96 : second tour
    REQUIRE(log.lines == expected);
}

TEST_CASE("lecture : longueur par track, les deux parties tournent chacune sur la sienne", "[host][seq]")
{
    seq::Set set;
    part(set, 0).length = 3;
    part(set, 0).steps[0] = trig(40, 100, 0.25f);
    part(set, 1).length = 4;
    part(set, 1).steps[0] = trig(70, 100, 0.25f);
    seq::Sequencer s;
    s.load(set);
    Log log;
    s.start(log);
    s.top(0.0);
    std::vector<int> first, second; // pas (de 0) ou chaque partie a joue
    for (int step = 0; step < 12; ++step)
    {
        log.lines.clear();
        run(s, log, step * 6.0);
        for (const auto& line : log.lines)
        {
            if (line.rfind("on 0", 0) == 0)
                first.push_back(step);
            if (line.rfind("on 1", 0) == 0)
                second.push_back(step);
        }
    }
    REQUIRE(first == std::vector<int>{0, 3, 6, 9});
    REQUIRE(second == std::vector<int>{0, 4, 8});
}

TEST_CASE("lecture : un accord joue ses notes ensemble, quatre au plus", "[host][seq]")
{
    seq::Set set;
    seq::Step chord;
    chord.notes = {48, 51, 55, 58};
    chord.count = 4;
    chord.length = 1.0f;
    part(set, 1).steps[0] = chord;
    seq::Sequencer s;
    s.load(set);
    Log log;
    s.start(log);
    s.top(0.0);
    run(s, log, 6.0);
    REQUIRE(log.lines.size() == 8);
    REQUIRE(log.lines[0] == "on 1 48 100");
    REQUIRE(log.lines[3] == "on 1 58 100");
    REQUIRE(log.lines[4].rfind("off 1", 0) == 0);
}

TEST_CASE("lecture : une note encore tenue est relachee avant d'etre rejouee", "[host][seq]")
{
    seq::Set set;
    part(set, 0).length = 2;
    part(set, 0).steps[0] = trig(48, 100, 4.0f); // plus longue que la boucle
    seq::Sequencer s;
    s.load(set);
    Log log;
    s.start(log);
    s.top(0.0);
    run(s, log, 12.0);
    REQUIRE(log.lines == std::vector<std::string>{"on 0 48 100", "off 0 48", "on 0 48 100"});
}

TEST_CASE("transport : Stop relache les notes, Continue reprend au pas de l'arret, Start repart du pas 1", "[host][seq]")
{
    seq::Set set;
    auto& p = part(set, 0);
    p.steps[0] = trig(48, 100, 8.0f);
    p.steps[2] = trig(50, 100, 8.0f);
    seq::Sequencer s;
    s.load(set);
    Log log;
    s.start(log);
    s.top(0.0);
    run(s, log, 7.0); // pas 1 joue, pas 2 passe (vide)
    REQUIRE(log.lines == std::vector<std::string>{"on 0 48 100"});

    s.stop(log, 7.0);
    REQUIRE_FALSE(s.running());
    REQUIRE(log.lines.back() == "off 0 48");
    REQUIRE(s.next() > 1.0e12);

    // Le moteur a couru seul pendant l'arret : la reprise ne saute pas de pas.
    s.resume();
    s.top(500.0);
    REQUIRE(s.running());
    REQUIRE(s.next() == 505.0); // pas 3, au tic 12 de la sequence : 500 - 7 + 12
    log.lines.clear();
    run(s, log, 505.0);
    REQUIRE(log.lines == std::vector<std::string>{"on 0 50 100"});

    s.start(log);
    REQUIRE(log.lines.back() == "off 0 50");
    s.top(0.0);
    log.lines.clear();
    run(s, log, 0.0);
    REQUIRE(log.lines == std::vector<std::string>{"on 0 48 100"});
}

TEST_CASE("lecture : une position qui saute plusieurs pas ne joue que le dernier", "[host][seq]")
{
    seq::Set set;
    for (int i = 0; i < 16; ++i)
        part(set, 0).steps[static_cast<std::size_t>(i)] = trig(40 + i, 100, 0.5f);
    seq::Sequencer s;
    s.load(set);
    Log log;
    s.start(log);
    s.top(0.0);
    s.fire(log, 31.0); // pas 6 (tic 30) en cours
    REQUIRE(log.lines == std::vector<std::string>{"on 0 45 100"});
    REQUIRE(s.head(16) == 6);
    // Une position qui recule (recalage sur un top) ne rejoue rien.
    s.fire(log, 29.0);
    REQUIRE(log.lines.size() == 1);
}

// --- 33.B : gestes des pads de pas, page affichee ---------------------------

TEST_CASE("pads : un appui pose un trig a la force de la frappe, sur la note donnee", "[host][seq][pads]")
{
    seq::Sequencer s;
    s.press(16, 3, 90, 51, 1000.0);
    s.release(16, 3, 1050.0); // appui bref sur un pas vide : le trig reste
    const seq::Step& step = part(const_cast<seq::Set&>(s.set()), 0).steps[3];
    REQUIRE(step.trig());
    REQUIRE(step.count == 1);
    REQUIRE(step.notes[0] == 51);
    REQUIRE(step.velocity == 90);
    REQUIRE(step.length == 1.0f);
    REQUIRE(step.pressure == 0);
}

TEST_CASE("pads : appui bref sur un pas pose = retire ; tenu, il reste", "[host][seq][pads]")
{
    seq::Sequencer s;
    s.press(16, 0, 100, 48, 0.0);
    s.release(16, 0, 50.0);
    const auto& steps = s.set()[16].steps;
    REQUIRE(steps[0].trig());

    s.press(16, 0, 100, 60, 1000.0); // deja pose : ni la note ni la force ne changent
    s.release(16, 0, 1000.0 + seq::Sequencer::briefMs + 1.0);
    REQUIRE(steps[0].trig());
    REQUIRE(steps[0].notes[0] == 48);

    s.press(16, 0, 100, 60, 2000.0);
    s.release(16, 0, 2100.0);
    REQUIRE_FALSE(steps[0].trig());
}

TEST_CASE("pads : pad tenu appuye plus fort, la pression la plus forte est gardee dans AT", "[host][seq][pads]")
{
    seq::Sequencer s;
    s.press(17, 5, 100, 48, 0.0);
    s.pressure(17, 5, 120, 100.0); // encore la frappe : ignoree
    const seq::Step& step = s.set()[17].steps[5];
    REQUIRE(step.pressure == 0);
    s.pressure(17, 5, 60, 300.0);
    s.pressure(17, 5, 95, 400.0);
    s.pressure(17, 5, 20, 500.0);
    REQUIRE(step.pressure == 95);
    s.release(17, 5, 600.0);
    s.pressure(17, 5, 127, 700.0); // pad relache : sans effet
    REQUIRE(step.pressure == 95);
    REQUIRE(step.trig());
}

TEST_CASE("pads : les tracks 13 et 14 editent les sequences des parties ; hors plage, rien", "[host][seq][pads]")
{
    REQUIRE(seq::shownTrack(12) == 16);
    REQUIRE(seq::shownTrack(13) == 17);
    REQUIRE(seq::shownTrack(0) == 0);
    REQUIRE(seq::shownTrack(17) == 17);
    REQUIRE(seq::shownTrack(18) == -1);

    seq::Sequencer s;
    s.press(12, 2, 100, 40, 0.0);
    s.press(13, 2, 100, 41, 0.0);
    REQUIRE(s.set()[16].steps[2].notes[0] == 40);
    REQUIRE(s.set()[17].steps[2].notes[0] == 41);
    REQUIRE_FALSE(s.set()[12].steps[2].trig());

    s.press(0, 16, 100, 60, 0.0); // au-dela des 16 pas de depart
    s.press(18, 0, 100, 60, 0.0);
    s.press(-1, 0, 100, 60, 0.0);
    s.press(0, -1, 100, 60, 0.0);
    for (const auto& step : s.set()[0].steps)
        REQUIRE_FALSE(step.trig());
}

TEST_CASE("page affichee : etat des 16 pas, longueur, pas en cours", "[host][seq][pads]")
{
    seq::Set set;
    part(set, 0).length = 20;
    part(set, 0).steps[0] = trig(48, 100, 0.5f);
    part(set, 0).steps[17] = trig(50, 100, 0.5f);
    seq::Sequencer s;
    s.load(set);
    REQUIRE(s.page().track == -1); // aucune page demandee

    s.view(12, 0); // track 13 : la partie 1
    seq::PageView view = s.page();
    REQUIRE(view.track == 12);
    REQUIRE(view.page == 0);
    REQUIRE(view.length == 20);
    REQUIRE(view.head == -1);
    REQUIRE(view.steps[0] == seq::stepTrig);
    REQUIRE(view.steps[1] == seq::stepEmpty);

    s.view(16, 1);
    view = s.page();
    REQUIRE(view.steps[1] == seq::stepTrig);   // pas 18
    REQUIRE(view.steps[3] == seq::stepEmpty);  // pas 20, le dernier
    REQUIRE(view.steps[4] == seq::stepBeyond); // pas 21
    s.view(16, 8); // page hors plage : la demande est ignoree
    REQUIRE(s.page().page == 1);

    Log log;
    s.start(log);
    s.top(0.0);
    REQUIRE(s.page().head == -1); // arme, rien de joue encore
    run(s, log, 0.0);
    REQUIRE(s.page().head == 0);
    run(s, log, 17 * 6.0);
    REQUIRE(s.page().head == 17);
    run(s, log, 20 * 6.0);
    REQUIRE(s.page().head == 0); // la sequence de 20 pas a boucle
    s.stop(log, 121.0);
    REQUIRE(s.page().head == -1);
}

TEST_CASE("SEQ : la longueur en pages, une page gagnee copie la precedente", "[host][seq][pads]")
{
    seq::Sequencer s;
    s.press(12, 3, 100, 48, 0.0); // track 13 : la partie 1, pas 4
    s.release(12, 3, 400.0);
    s.setPages(12, 3);
    const seq::Sequence& one = s.set()[16];
    REQUIRE(one.length == 48);
    REQUIRE(one.steps[19].notes[0] == 48); // page 2 : copie de la page 1
    REQUIRE(one.steps[35].trig());         // page 3 : copie de la page 2
    REQUIRE_FALSE(one.steps[20].trig());

    // Raccourcir n'efface rien ; rallonger garde la page deja ecrite.
    s.press(12, 20, 90, 50, 500.0);
    s.release(12, 20, 900.0);
    s.setPages(12, 1);
    REQUIRE(one.length == 16);
    REQUIRE(one.steps[20].trig());
    s.press(12, 3, 100, 48, 1000.0); // appui bref : le pas 4 est retire
    s.release(12, 3, 1001.0);
    s.setPages(12, 2);
    REQUIRE(one.length == 32);
    REQUIRE(one.steps[19].trig()); // page 2 gardee, pas recopiee de la page 1 videe
    REQUIRE(one.steps[20].notes[0] == 50);

    s.setPages(12, 0); // hors plage : sans effet
    s.setPages(12, 9);
    s.setPages(18, 2);
    REQUIRE(one.length == 32);
    REQUIRE(s.set()[0].length == seq::pageSteps);
}

TEST_CASE("SEQ : copier un pas, une page, une sequence ; vider ; ecrire un accord", "[host][seq][edit]")
{
    seq::Sequencer s;
    s.press(12, 3, 100, 48, 0.0); // partie 1, pas 4
    s.release(12, 3, 400.0);
    const seq::Sequence& one = s.set()[16];

    s.copyStep(12, 3, 7);
    REQUIRE(one.steps[7] == one.steps[3]);
    s.copyStep(12, 3, 16); // au-dela de la longueur : sans effet
    REQUIRE_FALSE(one.steps[16].trig());

    s.copyPage(12, 0, 2); // page cible au-dela : la sequence s'allonge jusqu'a elle
    REQUIRE(one.length == 48);
    REQUIRE(one.steps[32 + 7].notes[0] == 48);
    s.clear(12, seq::Sequencer::clearStep, 7);
    REQUIRE_FALSE(one.steps[7].trig());
    s.copyPage(12, 0, 2); // une page deja ecrite est remplacee
    REQUIRE_FALSE(one.steps[32 + 7].trig());
    REQUIRE(one.steps[32 + 3].trig());
    s.copyPage(12, 5, 0); // source au-dela de la longueur : sans effet
    REQUIRE(one.steps[3].trig());

    s.copyTrack(12, 4); // vers la track 5 de la DT2
    REQUIRE(s.set()[4] == one);
    s.clear(4, seq::Sequencer::clearPage, 2);
    REQUIRE_FALSE(s.set()[4].steps[32 + 3].trig());
    REQUIRE(s.set()[4].steps[3].trig());
    s.clear(4, seq::Sequencer::clearAll, 0);
    REQUIRE(s.set()[4].length == 48); // la longueur reste
    REQUIRE_FALSE(s.set()[4].steps[3].trig());
    REQUIRE(one.steps[3].trig());

    s.write(0, 100, 90, 6, 60); // au-dela de la longueur : ecrit quand meme
    s.write(0, 100, 20, 1, 64);
    s.write(0, 100, 20, 1, 64); // deja presente
    s.write(0, 100, 20, 1, 67);
    s.write(0, 100, 20, 1, 71);
    s.write(0, 100, 20, 1, 72); // cinquieme note : ignoree
    const seq::Step& chord = s.set()[0].steps[100];
    REQUIRE(chord.count == 4);
    REQUIRE(chord.velocity == 90);
    REQUIRE(chord.length == 1.5f);
    REQUIRE(chord.notes[3] == 71);
}

TEST_CASE("verrous : poses avant la note, rendus au trig suivant qui ne verrouille pas", "[host][seq][locks]")
{
    seq::Set set;
    seq::Sequence& p1 = part(set, 0);
    p1.steps[0] = trig(48);
    p1.steps[4] = trig(50);
    p1.steps[8] = trig(52);
    REQUIRE(seq::setLock(p1, 0, 3, 99.0f));
    REQUIRE(seq::setLock(p1, 4, 3, 77.0f));
    REQUIRE(seq::setLock(p1, 4, 5, 11.0f));
    seq::Sequencer s;
    s.load(set);
    Log log;
    s.start(log);
    s.top(0.0);
    run(s, log, 8.0 * 6.0);
    const std::vector<std::string> expected{
        "set 0 3 99", "on 0 48 100", "off 0 48",                // pas 1 : verrou puis note
        "set 0 3 77", "set 0 5 11", "on 0 50 100", "off 0 50",  // pas 5 : le meme reglage change de valeur, sans retour au jeu
        "set 0 3 30", "set 0 5 50", "on 0 52 100",              // pas 9 : sans verrou, les valeurs de jeu reviennent
    };
    REQUIRE(log.lines == expected);
}

TEST_CASE("verrous : Stop rend les valeurs de jeu, une retouche en jeu attend le trig suivant", "[host][seq][locks]")
{
    seq::Set set;
    seq::Sequence& p2 = part(set, 1);
    p2.steps[0] = trig(48);
    p2.steps[4] = trig(50);
    REQUIRE(seq::setLock(p2, 0, 2, 5.0f));
    seq::Sequencer s;
    s.load(set);
    Log log;
    s.start(log);
    s.top(0.0);
    run(s, log, 0.0);
    REQUIRE(log.values[1][2] == 5.0f);
    REQUIRE_FALSE(s.retouch(1, 3, 1.0f)); // reglage libre : a l'appelant de le poser
    REQUIRE_FALSE(s.retouch(0, 2, 1.0f)); // l'autre partie n'est pas verrouillee
    REQUIRE(s.retouch(1, 2, 42.0f));      // verrouille : le verrou continue de s'entendre
    REQUIRE(log.values[1][2] == 5.0f);
    run(s, log, 4.0 * 6.0);
    REQUIRE(log.values[1][2] == 42.0f);   // trig suivant sans verrou : la retouche s'entend

    s.start(log);
    s.top(100.0);
    run(s, log, 100.0);
    REQUIRE(log.values[1][2] == 5.0f);
    s.stop(log, 101.0);
    REQUIRE(log.values[1][2] == 42.0f);

    // Patch charge verrou en cours : la valeur gardee n'est pas rendue.
    s.start(log);
    s.top(200.0);
    run(s, log, 200.0);
    s.forget(1);
    log.values[1][2] = 8.0f; // valeur du nouveau patch
    s.stop(log, 201.0);
    REQUIRE(log.values[1][2] == 8.0f);
}

TEST_CASE("verrous : plafond de 32 reglages par sequence, place reprise quand plus aucun pas ne l'utilise", "[host][seq][locks]")
{
    seq::Sequence s;
    for (int id = 0; id < seq::maxLocks; ++id)
        REQUIRE(seq::setLock(s, 0, id, 1.0f));
    REQUIRE_FALSE(seq::setLock(s, 1, 100, 1.0f));
    REQUIRE(seq::setLock(s, 1, 7, 2.0f)); // reglage deja dans la table
    s.steps[0].locked &= ~(1u << 5);       // le pas 1 ne verrouille plus le reglage 5
    REQUIRE(seq::setLock(s, 1, 100, 3.0f));
    REQUIRE(s.lockParams[5] == 100);
    REQUIRE_FALSE(seq::setLock(s, seq::maxSteps, 0, 1.0f));
    REQUIRE_FALSE(seq::setLock(s, 0, -1, 1.0f));
}

TEST_CASE("verrous : pose sur un pas pose d'une partie, copies avec le pas, ERASE + pad", "[host][seq][locks]")
{
    seq::Set set;
    part(set, 0).steps[2] = trig(48);
    set[0].steps[2] = trig(36);
    seq::Sequencer s;
    s.load(set);
    REQUIRE(s.lock(12, 2, 4, 9.0f));        // track 13 = partie 1
    REQUIRE_FALSE(s.lock(12, 3, 4, 9.0f));  // pas sans trig
    REQUIRE(s.lock(0, 2, 4, 9.0f));         // track de la DT2 (33.G) : le CC 4
    REQUIRE_FALSE(s.lock(0, 2, 128, 9.0f)); // CC hors plage
    REQUIRE_FALSE(s.lock(12, 40, 4, 9.0f)); // au-dela de la longueur
    s.copyStep(12, 2, 6);
    const seq::Sequence& p1 = s.set()[static_cast<std::size_t>(seq::trackOfPart(0))];
    REQUIRE(p1.steps[6] == p1.steps[2]);
    REQUIRE(p1.steps[6].locked != 0);
    s.copyTrack(12, 13);
    REQUIRE(s.set()[static_cast<std::size_t>(seq::trackOfPart(1))] == p1);

    s.clear(12, seq::Sequencer::clearLocks, 2); // verrous retires, le trig reste
    REQUIRE(p1.steps[2].trig());
    REQUIRE(p1.steps[2].locked == 0);
    s.clear(12, seq::Sequencer::clearLocks, 2); // sans verrou : le pas est vide
    REQUIRE_FALSE(p1.steps[2].trig());
}

TEST_CASE("verrous : pad tenu + encodeur, etat 3 de la page, le pas reste au relache bref", "[host][seq][locks]")
{
    seq::Set set;
    part(set, 0).steps[2] = trig(48);
    set[0].steps[2] = trig(36);
    seq::Sequencer s;
    s.load(set);
    s.view(12, 0);
    REQUIRE(s.locks().part == -1);
    s.lockHeld(-1, 4, 9.0f); // aucun pad tenu : rien
    REQUIRE(s.page().steps[2] == seq::stepTrig);

    s.press(12, 2, 100, 48, 0.0);
    s.press(12, 5, 100, 50, 0.0); // pas vide : l'appui pose le trig
    REQUIRE(s.locks().part == 0);
    REQUIRE(s.locks().locked == 0);
    s.lockHeld(-1, 4, 9.0f);
    const seq::LockView view = s.locks();
    REQUIRE(view.locked == 1u);
    REQUIRE(view.params[0] == 4);
    REQUIRE(view.values[0] == 9.0f);
    REQUIRE(s.page().steps[2] == seq::stepLocked);
    REQUIRE(s.page().steps[5] == seq::stepLocked); // les deux pads tenus
    s.release(12, 2, 100.0);                       // bref, mais suivi d'un reglage : le pas reste
    s.release(12, 5, 100.0);
    REQUIRE(s.page().steps[2] == seq::stepLocked);
    REQUIRE(s.locks().part == -1);

    // Track de la DT2 : pas de verrou de partie.
    s.press(0, 2, 100, 36, 200.0);
    REQUIRE(s.locks().part == -1);
    s.lockHeld(-1, 4, 1.0f);
    REQUIRE(s.set()[0].steps[2].locked == 0);
    s.lockHeld(0, 74, 100.0f); // 33.G : CC 74 verrouille sur le pad tenu de la track 1
    REQUIRE(s.set()[0].steps[2].locked == 1u);
    s.lockHeld(0, 200, 1.0f);  // CC hors plage
    REQUIRE(s.set()[0].steps[2].locked == 1u);
    s.release(0, 2, 900.0);

    // Plafond : le refus est compte.
    s.press(12, 2, 100, 48, 1000.0);
    for (int id = 10; id < 10 + seq::maxLocks; ++id)
        s.lockHeld(-1, id, 1.0f);
    REQUIRE(s.locks().refused == 1); // 32 places, une deja prise par le reglage 4
}

TEST_CASE("tracks de la DT2 : 1 a 12 et 15 jouees, notes, CC verrouille puis rendu", "[host][seq][relay]")
{
    REQUIRE(seq::relayed(0));
    REQUIRE(seq::relayed(11));
    REQUIRE_FALSE(seq::relayed(12));
    REQUIRE_FALSE(seq::relayed(13));
    REQUIRE(seq::relayed(14));
    REQUIRE_FALSE(seq::relayed(15));

    seq::Set set;
    set[0].steps[0] = trig(36, 110);
    set[0].steps[4] = trig(36, 90);
    set[14].steps[0] = trig(60);
    set[15].steps[0] = trig(40); // track 16 : pas jouee
    REQUIRE(seq::setLock(set[0], 0, 74, 100.0f));
    seq::Sequencer s;
    s.load(set);
    Log log;
    s.start(log);
    s.top(0.0);
    run(s, log, 4.0 * 6.0);
    const std::vector<std::string> expected{
        "t1 cc 74 100", "t1 on 36 110", "t15 on 60 100",
        "t1 off 36", "t15 off 60",
        "t1 free 74", "t1 on 36 90", // trig suivant sans verrou : mr-brain rend la valeur de la track
    };
    REQUIRE(log.lines == expected);
    log.lines.clear();
    s.stop(log, 25.0);
    REQUIRE(log.lines == std::vector<std::string>{"t1 off 36"});
}

TEST_CASE("sequenceur : le compte de retouches avance aux gestes, pas au chargement (33.F)", "[host][seq]")
{
    auto sequencer = std::make_unique<seq::Sequencer>();
    CHECK(seq::blank(sequencer->set()));
    CHECK(sequencer->edits() == 0);
    sequencer->press(16, 3, 100, 48, 0.0);
    CHECK(sequencer->edits() == 1);
    CHECK_FALSE(seq::blank(sequencer->set()));
    sequencer->release(16, 3, 1000.0); // appui long : le pas reste, rien ne change
    CHECK(sequencer->edits() == 1);
    sequencer->setPages(16, 2);
    CHECK(sequencer->edits() == 2);
    auto set = std::make_unique<seq::Set>();
    sequencer->load(*set);
    CHECK(sequencer->edits() == 2);
    CHECK(seq::blank(sequencer->set()));
}

TEST_CASE("lecture : multiplicateur de vitesse par track (33.H)", "[host][seq]")
{
    auto set = std::make_unique<seq::Set>();
    auto& fast = part(*set, 0);
    fast.speed = 6; // 2X : un pas = 3 tics
    fast.steps[0] = trig(48, 100, 1.0f);
    fast.steps[1] = trig(50, 100, 1.0f);
    auto& slow = part(*set, 1);
    slow.speed = 2; // 1/2X : un pas = 12 tics
    slow.steps[0] = trig(60, 100, 0.5f);
    slow.steps[1] = trig(62, 100, 1.0f);
    auto s = std::make_unique<seq::Sequencer>();
    s->load(*set);
    Log log;
    s->start(log);
    s->top(0.0);
    run(*s, log, 12.0);
    const std::vector<std::string> expected{
        "on 0 48 100", "on 1 60 100",  // tic 0
        "off 0 48", "on 0 50 100",     // tic 3 : pas 2 de la partie rapide
        "off 1 60", "off 0 50",        // tic 6 : un demi-pas a 1/2X, un pas a 2X
        "on 1 62 100"};                // tic 12 : pas 2 de la partie lente
    REQUIRE(log.lines == expected);
    CHECK(s->playing(seq::trackOfPart(0)) == 4);
    CHECK(s->playing(seq::trackOfPart(1)) == 1);
}

TEST_CASE("sequenceur : longueur au pas pres et vitesse par les gestes (33.H)", "[host][seq]")
{
    auto s = std::make_unique<seq::Sequencer>();
    s->press(16, 0, 100, 48, 0.0);
    s->release(16, 0, 1000.0);
    s->setLength(16, 20); // la page 2 gagnee est la copie de la page 1
    const auto& p = s->set()[static_cast<std::size_t>(seq::trackOfPart(0))];
    CHECK(p.length == 20);
    CHECK(p.steps[16].trig());
    s->setLength(16, 129);
    CHECK(p.length == 20);
    s->setSpeed(16, 0);
    CHECK(p.speed == 0);
    s->setSpeed(16, 7);
    CHECK(p.speed == 0);
    s->setSpeed(12, 3); // la track 13 montre la partie 1
    CHECK(p.speed == 3);
}

TEST_CASE("page TRIG : conditions 1ST, A:B, PRE et NEI (33.C)", "[host][seq]")
{
    auto set = std::make_unique<seq::Set>();
    auto& p1 = part(*set, 0);
    p1.length = 4;
    p1.steps[0] = trig(48);
    p1.steps[0].cond = seq::condFirst;
    p1.steps[1] = trig(50);
    p1.steps[1].cond = static_cast<std::uint8_t>(seq::condRatio + 1); // 2:2
    p1.steps[2] = trig(52);
    p1.steps[2].cond = seq::condPre; // suit le 2:2
    auto& p2 = part(*set, 1);
    p2.length = 4;
    p2.steps[3] = trig(60);
    p2.steps[3].cond = seq::condNotNei; // la partie 1 est sa voisine
    for (auto* each : {&p1, &p2})
        for (auto& step : each->steps)
            step.length = 0.25f;
    auto s = std::make_unique<seq::Sequencer>();
    s->load(*set);
    Log log;
    s->start(log);
    s->top(0.0);
    run(*s, log, 8 * 6.0 - 1.0); // deux tours de 4 pas
    std::vector<std::string> ons;
    for (const auto& line : log.lines)
        if (line.rfind("on", 0) == 0)
            ons.push_back(line);
    const std::vector<std::string> expected{
        "on 0 48 100",                // tour 1 : 1ST ; 2:2 faux, donc PRE faux
        "on 1 60 100",                // /NEI : le dernier resultat de la partie 1 est faux
        "on 0 50 100", "on 0 52 100"}; // tour 2 : 2:2 vrai, PRE vrai, /NEI faux
    REQUIRE(ons == expected);
    int a = 0, b = 0;
    bool negated = false;
    REQUIRE(seq::ratioOf(seq::condRatio + 1, a, b, negated));
    CHECK((a == 2 && b == 2 && !negated));
    REQUIRE(seq::ratioOf(seq::conds - 1, a, b, negated));
    CHECK((a == 8 && b == 8 && negated));
}

TEST_CASE("page TRIG : FILL, probabilite et micro-decalage (33.C)", "[host][seq]")
{
    auto set = std::make_unique<seq::Set>();
    auto& p = part(*set, 0);
    p.length = 4;
    p.steps[0] = trig(48, 100, 0.25f);
    p.steps[0].fill = seq::fillOn;
    p.steps[1] = trig(50, 100, 0.25f);
    p.steps[1].fill = seq::fillOff;
    p.steps[2] = trig(52, 100, 0.25f);
    p.steps[2].prob = 0;
    p.steps[3] = trig(55, 100, 0.25f);
    p.steps[3].micro = -12; // un demi-pas en avance : tic 15
    auto s = std::make_unique<seq::Sequencer>();
    s->load(*set);
    Log log;
    s->start(log);
    s->top(0.0);
    run(*s, log, 14.9);
    CHECK(log.lines == std::vector<std::string>{"on 0 50 100", "off 0 50"}); // hors fill, pas encore le pas 4
    run(*s, log, 15.0);
    CHECK(log.lines.back() == "on 0 55 100");
    s->setFill(true);
    log.lines.clear();
    run(*s, log, 24.0 + 6.0);
    CHECK(log.lines == std::vector<std::string>{"off 0 55", "on 0 48 100", "off 0 48"}); // second tour : fill
}

TEST_CASE("page TRIG : retrig, cadence, duree et fondu de velocite (33.C)", "[host][seq]")
{
    auto set = std::make_unique<seq::Set>();
    auto& p = part(*set, 0);
    p.steps[0] = trig(48, 100, 0.125f);
    p.steps[0].retrig = 1;
    p.steps[0].retrigRate = 11;      // 1/32 : deux coups par pas, tous les 3 tics
    p.steps[0].retrigLength = 2.0f;  // sur 2 pas : tics 0, 3, 6, 9
    p.steps[0].retrigFade = -64;     // fondu sortant
    p.steps[4] = trig(60, 100, 0.125f);
    auto s = std::make_unique<seq::Sequencer>();
    s->load(*set);
    Log log;
    s->start(log);
    s->top(0.0);
    run(*s, log, 24.0);
    std::vector<std::string> ons;
    for (const auto& line : log.lines)
        if (line.rfind("on", 0) == 0)
            ons.push_back(line);
    const std::vector<std::string> expected{"on 0 48 100", "on 0 48 75", "on 0 48 50", "on 0 48 25", "on 0 60 100"};
    REQUIRE(ons == expected);
}

TEST_CASE("page TRIG : crans des cases LEN (33.C.2)", "[host][seq]")
{
    CHECK(seq::lengthAt(0) == 0.125f);
    CHECK(seq::lengthAt(7) == 1.0f);
    CHECK(seq::lengthAt(19) == 4.0f);
    CHECK(seq::lengthAt(31) == 16.0f);
    CHECK(seq::lengthAt(seq::lengthNotches - 1) == seq::maxLength);
    for (int rank = 0; rank < seq::lengthNotches; ++rank)
        CHECK(seq::lengthRank(seq::lengthAt(rank)) == rank);
    CHECK(seq::lengthRank(0.0625f) == 0); // duree d'un fichier hors des crans : le plus proche
    CHECK(seq::lengthRank(2.6f) == seq::lengthRank(2.5f));
}

TEST_CASE("page TRIG : pad tenu, les cases reglent le pas (33.C.2)", "[host][seq]")
{
    namespace field = seq::field;
    auto s = std::make_unique<seq::Sequencer>();
    s->view(16, 0);
    s->press(16, 2, 100, 48, 0.0);
    s->release(16, 2, 1000.0);
    const auto& step = s->set()[static_cast<std::size_t>(seq::trackOfPart(0))].steps[2];
    CHECK(s->trig().step == -1);

    s->press(16, 2, 90, 60, 2000.0); // repris : le trig reste, ses valeurs sont montrees
    CHECK(s->trig().step == 2);
    CHECK(s->trig().values.notes[0] == 48);
    const auto edits = s->edits();
    s->turnTrig(field::note, 3);
    s->turnTrig(field::velocity, -200);
    s->turnTrig(field::length, 2);
    s->turnTrig(field::prob, -30);
    s->turnTrig(field::fill, 1);
    s->turnTrig(field::cond, seq::condRatio);
    s->turnTrig(field::retrig, 1);
    s->turnTrig(field::fade, -100);
    s->turnTrig(field::retrigLength, 100);
    s->turnTrig(field::rate, -2);
    s->turnTrig(field::micro, 50);
    CHECK(step.notes[0] == 51);
    CHECK(step.velocity == 1);
    CHECK(step.length == 1.5f);
    CHECK(step.prob == 70);
    CHECK(step.fill == seq::fillOn);
    CHECK(step.cond == seq::condRatio); // 1:2
    CHECK(step.retrig == 1);
    CHECK(step.retrigFade == -64);
    CHECK(step.retrigLength == seq::maxLength); // INF
    CHECK(step.retrigRate == seq::retrigRateDefault - 2);
    CHECK(step.micro == seq::microMax);
    CHECK(s->edits() != edits);
    s->turnTrig(field::retrig, -1);
    CHECK(step.retrig == 0);
    s->release(16, 2, 2050.0); // appui bref, mais le pas a ete regle : il reste
    CHECK(step.trig());
    CHECK(s->trig().step == -1);
}

TEST_CASE("page TRIG : sans pad tenu, les valeurs des prochains trigs (33.C.2)", "[host][seq]")
{
    namespace field = seq::field;
    auto s = std::make_unique<seq::Sequencer>();
    s->view(4, 0);
    const auto& track = s->set()[4];
    s->turnTrig(field::length, -4); // 1 -> 0.5
    s->turnTrig(field::prob, -25);
    s->turnTrig(field::retrig, 1);
    s->turnTrig(field::rate, 1);
    s->turnTrig(field::note, 5);  // la note vient du clavier
    s->turnTrig(field::cond, 3);  // FILL, COND et micro : sur un trig tenu seulement
    s->turnTrig(field::micro, 3);
    CHECK(track.next.length == 0.5f);
    CHECK(track.next.prob == 75);
    CHECK(track.next.retrig == 1);
    CHECK(track.next.retrigRate == seq::retrigRateDefault + 1);
    CHECK(s->trig().values.prob == 75);
    CHECK_FALSE(seq::blank(s->set()));

    s->press(4, 0, 100, 60, 0.0); // le trig pose prend ces valeurs
    CHECK(track.steps[0].length == 0.5f);
    CHECK(track.steps[0].prob == 75);
    CHECK(track.steps[0].retrig == 1);
    CHECK(track.steps[0].cond == seq::condNone);
    CHECK(track.steps[0].micro == 0);
    s->release(4, 0, 1000.0);
    s->press(5, 0, 100, 60, 0.0); // une autre track garde le depart
    CHECK(s->set()[5].steps[0].prob == 100);
}

TEST_CASE("page SETUP : longueur et vitesse de la track affichee (33.C.2)", "[host][seq]")
{
    namespace field = seq::field;
    auto s = std::make_unique<seq::Sequencer>();
    s->view(12, 0); // la track 13 montre la partie 1
    const auto& p = s->set()[static_cast<std::size_t>(seq::trackOfPart(0))];
    s->turnTrig(field::steps, 4);
    CHECK(p.length == 20);
    CHECK(s->trig().length == 20);
    s->turnTrig(field::steps, 500);
    CHECK(p.length == seq::maxSteps);
    s->turnTrig(field::steps, -500);
    CHECK(p.length == 1);
    s->turnTrig(field::speed, -1);
    CHECK(p.speed == seq::speedDefault - 1);
    s->turnTrig(field::speed, 10);
    CHECK(p.speed == seq::speeds - 1);
    CHECK(s->trig().speed == seq::speeds - 1);
}

TEST_CASE("accord : pad tenu, la premiere note remplace, les suivantes s'ajoutent (33.C.2)", "[host][seq]")
{
    auto s = std::make_unique<seq::Sequencer>();
    s->view(16, 0);
    s->press(16, 0, 100, 48, 0.0);
    s->release(16, 0, 1000.0);
    const auto& step = s->set()[static_cast<std::size_t>(seq::trackOfPart(0))].steps[0];
    s->press(16, 0, 100, 48, 2000.0);
    s->setNote(16, 0, 60, true);
    CHECK(step.count == 1);
    CHECK(step.notes[0] == 60);
    s->setNote(16, 0, 64, false);
    s->setNote(16, 0, 64, false); // deja presente
    s->setNote(16, 0, 67, false);
    s->setNote(16, 0, 71, false);
    s->setNote(16, 0, 74, false); // au-dela de 4 notes
    CHECK(step.count == 4);
    CHECK(step.notes[3] == 71);
    s->turnTrig(seq::field::note, 100); // l'accord transpose reste entier : 71 + 56 = 127
    CHECK(step.notes[0] == 116);
    CHECK(step.notes[3] == 127);
    s->release(16, 0, 2050.0); // bref, mais la note a ete posee : le pas reste
    CHECK(step.trig());
    s->setNote(16, 5, 60, true); // pas sans trig : rien
    CHECK_FALSE(s->set()[static_cast<std::size_t>(seq::trackOfPart(0))].steps[5].trig());
}
