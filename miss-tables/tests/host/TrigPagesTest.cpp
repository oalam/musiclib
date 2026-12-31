#include "host/TrigPages.h"

#include <catch2/catch_test_macros.hpp>

#include <string>

using namespace misstables::host;
namespace field = seq::field;

namespace
{
    int lit(const screen::Screen& s)
    {
        int count = 0;
        for (int y = 0; y < screen::Screen::height; ++y)
            for (int x = 0; x < s.columns(); ++x)
                count += s.get(x, y) ? 1 : 0;
        return count;
    }

    // Les cases d'une page, dans l'ordre des encodeurs, « - » pour une place vide.
    std::string names(trig::Page page)
    {
        std::string out;
        for (int e = 0; e < 8; ++e)
        {
            const int what = trig::fieldAt(page, e);
            out += (what < 0 ? std::string("-") : std::string(trig::nameOf(what))) + (e == 3 ? " / " : " ");
        }
        return out;
    }
}

TEST_CASE("pages TRIG : une case a la place de son encodeur, comme sur le Digitone (33.C.2)", "[host][trig]")
{
    CHECK(names(trig::Page::trig1) == "NOTE VEL LEN PROB / - - FILL COND ");
    CHECK(names(trig::Page::trig2) == "RTRG VFAD LEN RATE / MICR - - - ");
    CHECK(names(trig::Page::setup) == "- - - - / LENGTH SPEED - - ");
    CHECK(trig::fieldAt(trig::Page::none, 0) == -1);
    CHECK(trig::fieldAt(trig::Page::trig1, 8) == -1);
}

TEST_CASE("pages TRIG : valeurs en clair (33.C.2)", "[host][trig]")
{
    CHECK(trig::noteName(60) == "C5");
    CHECK(trig::noteName(49) == "C#4");
    CHECK(trig::lengthText(0.125f, false) == "0.125");
    CHECK(trig::lengthText(1.0f, false) == "1");
    CHECK(trig::lengthText(2.5f, true) == "2.5");
    CHECK(trig::lengthText(seq::maxLength, true) == "INF");
    CHECK(trig::lengthText(seq::maxLength, false) == "128");
    CHECK(trig::trackName(4) == "T05");
    CHECK(trig::trackName(13) == "SYN2");
    CHECK(trig::trackName(16) == "SYN1");

    seq::TrigView next; // sans pad tenu
    next.track = 4;
    next.length = 16;
    CHECK(trig::valueText(field::note, next) == "KB");
    CHECK(trig::valueText(field::prob, next) == "100%");
    CHECK(trig::settable(field::prob, next));
    CHECK_FALSE(trig::settable(field::cond, next));
    CHECK_FALSE(trig::settable(field::note, next));
    CHECK(trig::settable(field::steps, next));

    seq::TrigView held = next;
    held.step = 6;
    held.values.notes[0] = 62;
    held.values.count = 1;
    held.values.cond = seq::condRatio + 2; // 1:3 (apres 1:2 et 2:2)
    held.values.fill = seq::fillOff;
    held.values.micro = -5;
    held.values.retrigRate = 7;
    CHECK(trig::valueText(field::note, held) == "D5");
    CHECK(trig::valueText(field::cond, held) == "1:3");
    CHECK(trig::valueText(field::fill, held) == "OFF");
    CHECK(trig::valueText(field::micro, held) == "-5");
    CHECK(trig::valueText(field::rate, held) == "1/12");
    CHECK(trig::settable(field::cond, held));
    // Tout ce qui s'ecrit a un signe dans la police de l'ecran.
    for (int what = 0; what < field::count; ++what)
        for (const char c : trig::valueText(what, held) + std::string(trig::nameOf(what)))
            CHECK(screen::Screen::hasGlyph(c));
}

TEST_CASE("pages TRIG : les pas bruts rendus en crans, le reste garde (33.C.2)", "[host][trig]")
{
    trig::Turner turner;
    CHECK(turner.notches(0, field::note, 63) == 0);
    CHECK(turner.notches(0, field::note, 1) == 1);
    CHECK(turner.notches(0, field::note, -65) == -1);
    CHECK(turner.notches(0, field::note, -63) == -1);
    CHECK(turner.notches(1, field::velocity, 20) == 2); // 8 pas par cran, reste 4
    CHECK(turner.notches(1, field::velocity, 4) == 1);
    turner.reset();
    CHECK(turner.notches(1, field::velocity, 7) == 0);
    CHECK(turner.notches(9, field::velocity, 64) == 0);
}

TEST_CASE("pages TRIG : dessin sur les deux ecrans (33.C.2)", "[host][trig]")
{
    seq::TrigView view;
    screen::Screen left(256), right(256);
    trig::draw(left, right, trig::Page::trig1, view); // aucune track demandee : rien
    CHECK(lit(left) + lit(right) == 0);

    view.track = 4;
    view.length = 20;
    trig::draw(left, right, trig::Page::trig1, view);
    const int nextLeft = lit(left), nextRight = lit(right);
    CHECK(nextLeft > 0);
    CHECK(nextRight > 0);

    view.step = 3;
    view.values.notes[0] = 60;
    view.values.count = 1;
    view.values.cond = seq::condFirst;
    screen::Screen heldLeft(256), heldRight(256);
    trig::draw(heldLeft, heldRight, trig::Page::trig1, view);
    CHECK(lit(heldLeft) != nextLeft);   // la note et la velocite du pas
    CHECK(lit(heldRight) != nextRight); // cadenas remplaces par les valeurs, STEP 4 au bandeau

    for (const std::string text : {"T05 PAGE SETUP", "PER TRACK", "LENGTH 20 STEPS / 2 PAGES", "NEXT TRIGS", "RETRIG 2/2", "E", "F"})
        for (const char c : text)
            CHECK(screen::Screen::hasGlyph(c));
    for (const auto page : {trig::Page::trig2, trig::Page::setup})
    {
        screen::Screen l(256), r(256);
        trig::draw(l, r, page, view);
        CHECK(lit(l) > 0);
        CHECK(lit(r) > 0);
    }
}
