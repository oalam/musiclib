#include "host/Remote.h"

#include <catch2/catch_test_macros.hpp>

using namespace misstables::host;
using Kind = remote::Command::Kind;

namespace
{
    constexpr std::uint8_t cc16 = 0xbf; // CC sur le canal 16
}

TEST_CASE("commandes de la MK2 : partie, zone et page sur le canal 16", "[remote]")
{
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, 102, 1, c));
    CHECK(c.kind == Kind::part);
    CHECK(c.index == 1);
    CHECK_FALSE(remote::fromMidi(cc16, 102, 2, c)); // deux parties seulement

    REQUIRE(remote::fromMidi(cc16, 103, 7, c));
    CHECK(c.kind == Kind::zone);
    CHECK(c.index == 7);
    REQUIRE(remote::fromMidi(cc16, 103, 8, c)); // zone MOD elargie (33.C.2)
    CHECK(c.index == 8);
    CHECK_FALSE(remote::fromMidi(cc16, 103, 9, c));

    REQUIRE(remote::fromMidi(cc16, 104, 1, c));
    CHECK(c.kind == Kind::page);
    CHECK(c.steps == 1);
    REQUIRE(remote::fromMidi(cc16, 104, 127, c));
    CHECK(c.steps == -1);
    CHECK_FALSE(remote::fromMidi(cc16, 104, 0, c));
}

TEST_CASE("commandes de la MK2 : tours d'encodeur en relatif, trois echelles", "[remote]")
{
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, 16, 5, c));
    CHECK(c.kind == Kind::turn);
    CHECK(c.index == 0);
    CHECK(c.steps == 5);
    CHECK(c.scale == remote::Command::Scale::raw);

    REQUIRE(remote::fromMidi(cc16, 23, 65, c)); // encodeur 8, de 63 pas vers la gauche
    CHECK(c.index == 7);
    CHECK(c.steps == -63);

    REQUIRE(remote::fromMidi(cc16, 26, 126, c)); // encodeur 3, pas acceleres
    CHECK(c.index == 2);
    CHECK(c.steps == -2);
    CHECK(c.scale == remote::Command::Scale::fast);

    REQUIRE(remote::fromMidi(cc16, 39, 1, c)); // encodeur 8, reglage fin
    CHECK(c.index == 7);
    CHECK(c.scale == remote::Command::Scale::fine);

    REQUIRE(remote::fromMidi(cc16, 47, 127, c)); // encodeur 8, CONTROL tenu (slice 25)
    CHECK(c.index == 7);
    CHECK(c.steps == -1);
    CHECK(c.scale == remote::Command::Scale::alt);

    CHECK_FALSE(remote::fromMidi(cc16, 16, 0, c));  // sans effet
    CHECK_FALSE(remote::fromMidi(cc16, 16, 64, c));
}

TEST_CASE("commandes de la MK2 : le reste suit son chemin de jeu", "[remote]")
{
    remote::Command c;
    c.index = 42;
    CHECK_FALSE(remote::fromMidi(0xbc, 103, 3, c)); // canal 13 : une partie
    CHECK_FALSE(remote::fromMidi(0x9f, 60, 100, c)); // note sur le canal 16
    CHECK_FALSE(remote::fromMidi(cc16, 123, 0, c));  // tout relacher
    CHECK_FALSE(remote::fromMidi(cc16, 1, 64, c));   // molette
    CHECK_FALSE(remote::fromMidi(cc16, 48, 1, c));   // hors table
    CHECK(c.index == 42);                            // out inchange
}

TEST_CASE("commandes de la MK2 : choix du patch", "[remote]")
{
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, 105, 127, c)); // BROWSE tenu : la liste
    CHECK(c.kind == remote::Command::Kind::browser);
    CHECK(c.index == 1);
    REQUIRE(remote::fromMidi(cc16, 105, 0, c));
    CHECK(c.index == 0);
    CHECK_FALSE(remote::fromMidi(cc16, 105, 64, c));

    REQUIRE(remote::fromMidi(cc16, 106, 3, c)); // trois crans vers la droite
    CHECK(c.kind == remote::Command::Kind::patch);
    CHECK(c.steps == 3);
    REQUIRE(remote::fromMidi(cc16, 106, 127, c));
    CHECK(c.steps == -1);
    CHECK_FALSE(remote::fromMidi(cc16, 106, 0, c));

    REQUIRE(remote::fromMidi(cc16, 107, 127, c)); // famille precedente
    CHECK(c.kind == remote::Command::Kind::family);
    CHECK(c.steps == -1);
    REQUIRE(remote::fromMidi(cc16, 107, 5, c));
    CHECK(c.steps == 1);
}

TEST_CASE("remote : le CC 108 a 127 affiche la page PERF", "[remote]")
{
    // ARBITRAGES.md, slice 23, proposition 6.
    const std::uint8_t cc16 = 0xb0 | (remote::channel - 1);
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, remote::ccPerf, 127, c));
    CHECK(c.kind == remote::Command::Kind::perf);
    CHECK_FALSE(remote::fromMidi(cc16, remote::ccPerf, 0, c));
    CHECK_FALSE(remote::fromMidi(0xb0, remote::ccPerf, 127, c)); // autre canal
}

TEST_CASE("remote : le CC 109 arme et relache la visee d'un LFO (slice 32.B)", "[remote]")
{
    const std::uint8_t cc16 = 0xb0 | (remote::channel - 1);
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, remote::ccAim, 127, c));
    CHECK(c.kind == remote::Command::Kind::aim);
    CHECK(c.index == 1);
    REQUIRE(remote::fromMidi(cc16, remote::ccAim, 0, c));
    CHECK(c.kind == remote::Command::Kind::aim);
    CHECK(c.index == 0);
    CHECK_FALSE(remote::fromMidi(cc16, remote::ccAim, 64, c));
}

TEST_CASE("remote : un patch demande par son nom, prepare puis applique", "[remote]")
{
    // Slice 28.B.
    using misstables::host::remote::PatchRequest;
    using misstables::host::remote::patchFromSysex;
    PatchRequest request;
    const std::uint8_t prepare[] = {0xf0, 0x7d, 0x04, 0x01, 'p', 'a', 'd', '/', 'b', 'r', 'u', 'm', 'e', 0xf7};
    REQUIRE(patchFromSysex(prepare, sizeof prepare, request));
    CHECK(request.kind == PatchRequest::Kind::prepare);
    CHECK(request.part == 1);
    CHECK(request.name == "pad/brume");

    const std::uint8_t apply[] = {0xf0, 0x7d, 0x05, 0x00, 0xf7};
    REQUIRE(patchFromSysex(apply, sizeof apply, request));
    CHECK(request.kind == PatchRequest::Kind::apply);
    CHECK(request.part == 0);
}

TEST_CASE("remote : un nom de patch ne sort pas de patches/", "[remote]")
{
    using misstables::host::remote::validPatchName;
    CHECK(validPatchName("pad/brume"));
    CHECK(validPatchName("acid/diode-saw"));
    CHECK_FALSE(validPatchName(""));
    CHECK_FALSE(validPatchName("/etc/passwd"));
    CHECK_FALSE(validPatchName("../secret"));
    CHECK_FALSE(validPatchName("pad//brume"));
    CHECK_FALSE(validPatchName("pad/"));
    CHECK_FALSE(validPatchName("pad/brume.json"));
    CHECK_FALSE(validPatchName(std::string(97, 'a')));

    using misstables::host::remote::PatchRequest;
    using misstables::host::remote::patchFromSysex;
    PatchRequest request;
    const std::uint8_t screen[] = {0xf0, 0x7d, 0x01, 0x00, 0x00, 0xf7}; // tranche d'ecran : pas une demande
    CHECK_FALSE(patchFromSysex(screen, sizeof screen, request));
    const std::uint8_t part[] = {0xf0, 0x7d, 0x05, 0x02, 0xf7}; // partie 3
    CHECK_FALSE(patchFromSysex(part, sizeof part, request));
    const std::uint8_t dots[] = {0xf0, 0x7d, 0x04, 0x00, '.', '.', '/', 'x', 0xf7};
    CHECK_FALSE(patchFromSysex(dots, sizeof dots, request));
}

TEST_CASE("remote : le nom du patch en place, rendu a mr-brain", "[remote]")
{
    // Slice 28.C.
    using namespace misstables::host::remote;
    CHECK(patchNameOf("/x/patches", "/x/patches/pad/brume.json") == "pad/brume");
    CHECK(patchNameOf("/x/patches", "/x/patches/pad/../lead/corne.json") == "lead/corne");
    CHECK(patchNameOf("/x/patches", "/x/ailleurs/brume.json").empty()); // hors de patches/
    CHECK(patchNameOf("/x/patches", "/x/patches/pad/brume.txt").empty());
    CHECK(patchNameOf({}, "/x/patches/pad/brume.json").empty());

    const auto body = patchNameSysex(1, stateEdited, "pad/brume");
    REQUIRE(body.size() == 4 + 9);
    CHECK(body[0] == 0x7d);
    CHECK(body[1] == 0x06);
    CHECK(body[2] == 1);
    CHECK(body[3] == 2);
    CHECK(std::string(body.begin() + 4, body.end()) == "pad/brume");
    CHECK(patchNameSysex(0, stateOff, "").size() == 4);
    CHECK(patchNameSysex(0, stateSaved, "../x").size() == 4); // nom irrecevable : vide
}

// --- Slice 33.B : pads de pas et page du sequenceur --------------------------

TEST_CASE("SEQ : pad frappe, pression, relachement et page affichee, en SysEx", "[host][remote][seq]")
{
    using misstables::host::remote::SeqRequest;
    using misstables::host::remote::seqFromSysex;
    SeqRequest r;
    const std::uint8_t press[] = {0xf0, 0x7d, 0x07, 16, 35, 100, 48, 0xf7};
    REQUIRE(seqFromSysex(press, 8, r));
    CHECK(r.kind == SeqRequest::Kind::press);
    CHECK(r.track == 16);
    CHECK(r.step == 35);
    CHECK(r.value == 100);
    CHECK(r.note == 48);

    const std::uint8_t pressure[] = {0xf0, 0x7d, 0x08, 17, 127, 90, 0xf7};
    REQUIRE(seqFromSysex(pressure, 7, r));
    CHECK(r.kind == SeqRequest::Kind::pressure);
    CHECK(r.step == 127);
    CHECK(r.value == 90);

    const std::uint8_t release[] = {0xf0, 0x7d, 0x09, 0, 3, 0xf7};
    REQUIRE(seqFromSysex(release, 6, r));
    CHECK(r.kind == SeqRequest::Kind::release);
    CHECK(r.track == 0);

    const std::uint8_t view[] = {0xf0, 0x7d, 0x0a, 12, 7, 0xf7};
    REQUIRE(seqFromSysex(view, 6, r));
    CHECK(r.kind == SeqRequest::Kind::view);
    CHECK(r.track == 12);
    CHECK(r.step == 7);

    const std::uint8_t length[] = {0xf0, 0x7d, 0x0c, 12, 8, 0xf7};
    REQUIRE(seqFromSysex(length, 6, r));
    CHECK(r.kind == SeqRequest::Kind::length);
    CHECK(r.track == 12);
    CHECK(r.step == 8);
    const std::uint8_t noPage[] = {0xf0, 0x7d, 0x0c, 12, 0, 0xf7};
    const std::uint8_t page9[] = {0xf0, 0x7d, 0x0c, 12, 9, 0xf7};
    CHECK_FALSE(seqFromSysex(noPage, 6, r));
    CHECK_FALSE(seqFromSysex(page9, 6, r));
    REQUIRE(seqFromSysex(view, 6, r));

    const std::uint8_t copyStep[] = {0xf0, 0x7d, 0x0d, 4, 3, 19, 0xf7};
    REQUIRE(seqFromSysex(copyStep, 7, r));
    CHECK(r.kind == SeqRequest::Kind::copyStep);
    CHECK(r.step == 3);
    CHECK(r.value == 19);
    const std::uint8_t copyPage[] = {0xf0, 0x7d, 0x0e, 4, 0, 7, 0xf7};
    REQUIRE(seqFromSysex(copyPage, 7, r));
    CHECK(r.kind == SeqRequest::Kind::copyPage);
    CHECK(r.value == 7);
    const std::uint8_t copyTrack[] = {0xf0, 0x7d, 0x0f, 12, 17, 0xf7};
    REQUIRE(seqFromSysex(copyTrack, 6, r));
    CHECK(r.kind == SeqRequest::Kind::copyTrack);
    CHECK(r.track == 12);
    CHECK(r.step == 17);
    const std::uint8_t clear[] = {0xf0, 0x7d, 0x10, 4, 1, 2, 0xf7};
    REQUIRE(seqFromSysex(clear, 7, r));
    CHECK(r.kind == SeqRequest::Kind::clear);
    CHECK(r.step == 1);
    CHECK(r.value == 2);
    const std::uint8_t write[] = {0xf0, 0x7d, 0x11, 16, 100, 90, 6, 60, 0xf7};
    REQUIRE(seqFromSysex(write, 9, r));
    CHECK(r.kind == SeqRequest::Kind::write);
    CHECK(r.step == 100);
    CHECK(r.value == 90);
    CHECK(r.extra == 6);
    CHECK(r.note == 60);
    const std::uint8_t page8Copy[] = {0xf0, 0x7d, 0x0e, 4, 0, 8, 0xf7};
    const std::uint8_t track18Copy[] = {0xf0, 0x7d, 0x0f, 12, 18, 0xf7};
    const std::uint8_t scope3[] = {0xf0, 0x7d, 0x10, 4, 3, 0, 0xf7}; // 33.D.2 : verrous du pas, sinon le pas
    const std::uint8_t scope4[] = {0xf0, 0x7d, 0x10, 4, 4, 0, 0xf7};
    const std::uint8_t mute[] = {0xf0, 0x7d, 0x11, 16, 100, 0, 6, 60, 0xf7};
    CHECK_FALSE(seqFromSysex(page8Copy, 7, r));
    CHECK_FALSE(seqFromSysex(track18Copy, 6, r));
    CHECK(seqFromSysex(scope3, 7, r));
    CHECK_FALSE(seqFromSysex(scope4, 7, r));
    // 33.G : CC verrouille sur les pads tenus d'une track de la DT2.
    const std::uint8_t lockCc[] = {0xf0, 0x7d, 0x12, 2, 74, 100, 0xf7};
    const std::uint8_t lockPart[] = {0xf0, 0x7d, 0x12, 16, 74, 100, 0xf7};
    REQUIRE(seqFromSysex(lockCc, 7, r));
    CHECK(r.kind == SeqRequest::Kind::lockCc);
    CHECK(r.track == 2);
    CHECK(r.step == 74);
    CHECK(r.value == 100);
    CHECK_FALSE(seqFromSysex(lockPart, 7, r));
    CHECK_FALSE(seqFromSysex(mute, 9, r));
    REQUIRE(seqFromSysex(view, 6, r));

    const SeqRequest before = r;
    const std::uint8_t track18[] = {0xf0, 0x7d, 0x09, 18, 3, 0xf7};
    const std::uint8_t page8[] = {0xf0, 0x7d, 0x0a, 0, 8, 0xf7};
    const std::uint8_t silent[] = {0xf0, 0x7d, 0x07, 16, 35, 0, 48, 0xf7}; // velocite 0
    const std::uint8_t shortPress[] = {0xf0, 0x7d, 0x07, 16, 35, 100, 0xf7};
    const std::uint8_t other[] = {0xf0, 0x7d, 0x05, 0, 0xf7, 0xf7};
    CHECK_FALSE(seqFromSysex(track18, 6, r));
    CHECK_FALSE(seqFromSysex(page8, 6, r));
    CHECK_FALSE(seqFromSysex(silent, 8, r));
    CHECK_FALSE(seqFromSysex(shortPress, 7, r));
    CHECK_FALSE(seqFromSysex(other, 6, r));
    CHECK(r.kind == before.kind);
    CHECK(r.track == before.track);
}

TEST_CASE("SEQ : l'etat de la page rendu a mr-brain", "[host][remote][seq]")
{
    namespace seq = misstables::host::seq;
    seq::PageView view;
    CHECK(misstables::host::remote::seqPageSysex(view).empty()); // aucune page demandee

    view.track = 17;
    view.page = 1;
    view.length = 128;
    view.head = 127;
    view.steps[0] = seq::stepTrig;
    view.steps[1] = seq::stepEmpty;
    const auto body = misstables::host::remote::seqPageSysex(view);
    REQUIRE(body.size() == 7 + 16);
    CHECK(body[0] == 0x7d);
    CHECK(body[1] == 0x0b);
    CHECK(body[2] == 17);
    CHECK(body[3] == 1);
    CHECK(body[4] == 127); // longueur - 1
    CHECK(body[5] == 1);
    CHECK(body[6] == 127);
    CHECK(body[7] == 2);
    CHECK(body[8] == 1);
    CHECK(body[9] == 0);

    view.head = -1;
    const auto stopped = misstables::host::remote::seqPageSysex(view);
    CHECK(stopped[5] == 0);
    CHECK(stopped[6] == 0);
}

TEST_CASE("telecommande : fichier, pattern et enregistrement des sequences (33.F)", "[host][remote]")
{
    using misstables::host::remote::SeqFileRequest;
    using misstables::host::remote::seqFileFromSysex;
    SeqFileRequest r;
    const std::uint8_t file[] = {0xf0, 0x7d, 0x14, '/', 'p', '/', 'a', '.', 's', 'e', 'q', '.', 'j', 's', 'o', 'n', 0xf7};
    REQUIRE(seqFileFromSysex(file, sizeof file, r));
    CHECK(r.kind == SeqFileRequest::Kind::file);
    CHECK(r.path == "/p/a.seq.json");
    const std::uint8_t relative[] = {0xf0, 0x7d, 0x14, 'p', '/', 'a', 0xf7};
    CHECK_FALSE(seqFileFromSysex(relative, sizeof relative, r));
    const std::uint8_t pattern[] = {0xf0, 0x7d, 0x15, 17, 0xf7};
    REQUIRE(seqFileFromSysex(pattern, sizeof pattern, r));
    CHECK(r.kind == SeqFileRequest::Kind::pattern);
    CHECK(r.program == 17);
    const std::uint8_t store[] = {0xf0, 0x7d, 0x16, 0, 0xf7};
    REQUIRE(seqFileFromSysex(store, sizeof store, r));
    CHECK(r.kind == SeqFileRequest::Kind::store);
    const std::uint8_t erase[] = {0xf0, 0x7d, 0x16, 1, 0xf7};
    REQUIRE(seqFileFromSysex(erase, sizeof erase, r));
    CHECK(r.kind == SeqFileRequest::Kind::erase);
    const std::uint8_t other[] = {0xf0, 0x7d, 0x16, 2, 0xf7};
    CHECK_FALSE(seqFileFromSysex(other, sizeof other, r));
    CHECK(misstables::host::remote::seqStateSysex(2, 17) == std::vector<std::uint8_t>{0x7d, 0x17, 2, 17});
    CHECK(misstables::host::remote::seqStateSysex(0, -1) == std::vector<std::uint8_t>{0x7d, 0x17, 0, 0x7f});
}

TEST_CASE("telecommande : vitesse et longueur au pas pres d'une sequence (33.H)", "[host][remote]")
{
    using misstables::host::remote::SeqRequest;
    using misstables::host::remote::seqFromSysex;
    SeqRequest r;
    const std::uint8_t speed[] = {0xf0, 0x7d, 0x18, 16, 6, 0xf7};
    REQUIRE(seqFromSysex(speed, sizeof speed, r));
    CHECK(r.kind == SeqRequest::Kind::speed);
    CHECK(r.step == 6);
    const std::uint8_t mute[] = {0xf0, 0x7d, 0x1c, 12, 1, 0xf7}; // slice 33.J
    REQUIRE(seqFromSysex(mute, sizeof mute, r));
    CHECK(r.kind == SeqRequest::Kind::mute);
    CHECK(r.track == 12);
    CHECK(r.step == 1);
    const std::uint8_t badMute[] = {0xf0, 0x7d, 0x1c, 12, 2, 0xf7};
    CHECK_FALSE(seqFromSysex(badMute, sizeof badMute, r));
    const std::uint8_t recOn[] = {0xf0, 0x7d, 0x1d, 16, 60, 90, 0xf7}; // slice 34.B
    REQUIRE(seqFromSysex(recOn, sizeof recOn, r));
    CHECK(r.kind == SeqRequest::Kind::recOn);
    CHECK(r.track == 16);
    CHECK(r.step == 60);
    CHECK(r.value == 90);
    const std::uint8_t recOff[] = {0xf0, 0x7d, 0x1f, 16, 60, 0xf7};
    REQUIRE(seqFromSysex(recOff, sizeof recOff, r));
    CHECK(r.kind == SeqRequest::Kind::recOff);
    CHECK(r.step == 60);
    const std::uint8_t recPressure[] = {0xf0, 0x7d, 0x1e, 16, 60, 77, 0xf7}; // slice 34.A
    REQUIRE(seqFromSysex(recPressure, sizeof recPressure, r));
    CHECK(r.kind == SeqRequest::Kind::recPressure);
    CHECK(r.step == 60);
    CHECK(r.value == 77);
    const std::uint8_t swing[] = {0xf0, 0x7d, 0x21, 0, 62, 0xf7}; // slice 34.C
    REQUIRE(seqFromSysex(swing, sizeof swing, r));
    CHECK(r.kind == SeqRequest::Kind::swing);
    CHECK(r.step == 62);
    const std::uint8_t badSwing[] = {0xf0, 0x7d, 0x21, 0, 76, 0xf7};
    CHECK_FALSE(seqFromSysex(badSwing, sizeof badSwing, r));
    const std::uint8_t click[] = {0xf0, 0x7d, 0x22, 1, 0xf7}; // slice 36
    bool on = false;
    REQUIRE(remote::metronomeFromSysex(click, sizeof click, on));
    CHECK(on);
    const std::uint8_t badClick[] = {0xf0, 0x7d, 0x22, 2, 0xf7};
    CHECK_FALSE(remote::metronomeFromSysex(badClick, sizeof badClick, on));
    const std::uint8_t shift[] = {0xf0, 0x7d, 0x20, 4, 1, 1, 0xf7}; // slice 35
    REQUIRE(seqFromSysex(shift, sizeof shift, r));
    CHECK(r.kind == SeqRequest::Kind::shift);
    CHECK(r.track == 4);
    CHECK(r.step == 1);
    CHECK(r.value == 1);
    const std::uint8_t badShift[] = {0xf0, 0x7d, 0x20, 4, 8, 1, 0xf7}; // page 9
    CHECK_FALSE(seqFromSysex(badShift, sizeof badShift, r));
    const std::uint8_t mute0[] = {0xf0, 0x7d, 0x1d, 16, 60, 0, 0xf7}; // velocite 0 : refuse
    CHECK_FALSE(seqFromSysex(mute0, sizeof mute0, r));
    const std::uint8_t tooFast[] = {0xf0, 0x7d, 0x18, 16, 7, 0xf7};
    CHECK_FALSE(seqFromSysex(tooFast, sizeof tooFast, r));
    const std::uint8_t steps[] = {0xf0, 0x7d, 0x19, 3, 127, 0xf7};
    REQUIRE(seqFromSysex(steps, sizeof steps, r));
    CHECK(r.kind == SeqRequest::Kind::steps);
    CHECK(r.track == 3);
    CHECK(r.step == 128);
}

TEST_CASE("telecommande : page du sequenceur et note d'un pas tenu (33.C.2)", "[host][remote]")
{
    remote::Command c;
    REQUIRE(remote::fromMidi(cc16, 110, 2, c));
    CHECK(c.kind == Kind::seqPage);
    CHECK(c.index == 2);
    REQUIRE(remote::fromMidi(cc16, 110, 0, c));
    CHECK(c.index == 0);
    CHECK_FALSE(remote::fromMidi(cc16, 110, 4, c));

    using misstables::host::remote::SeqRequest;
    SeqRequest r;
    const std::uint8_t note[] = {0xf0, 0x7d, 0x1b, 16, 5, 60, 1, 0xf7};
    REQUIRE(remote::seqFromSysex(note, sizeof note, r));
    CHECK(r.kind == SeqRequest::Kind::note);
    CHECK(r.track == 16);
    CHECK(r.step == 5);
    CHECK(r.value == 60);
    CHECK(r.note == 1);
    const std::uint8_t wrong[] = {0xf0, 0x7d, 0x1b, 16, 5, 60, 2, 0xf7};
    CHECK_FALSE(remote::seqFromSysex(wrong, sizeof wrong, r));
}
