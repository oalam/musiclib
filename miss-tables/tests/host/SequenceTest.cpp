#include "host/Sequence.h"

#include <catch2/catch_test_macros.hpp>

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
