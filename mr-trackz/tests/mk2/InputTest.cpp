#include "mk2/Input.h"

#include <catch2/catch_test_macros.hpp>

#include <map>
#include <vector>

// Memes rapports d'exemple que mk-brain/tests/test_hid_mk2.py : les deux
// lectures du protocole ne doivent pas diverger.

using mk2::Button;
using mk2::Event;
using mk2::InputDecoder;

namespace
{
    using Report = std::vector<std::uint8_t>;

    Report buttonsReport (std::uint64_t bits = 0, int master = 0, const std::vector<int>& encoders = {})
    {
        Report data ((std::size_t) mk2::buttonsReportLen, 0);
        data[0] = 0x01;
        for (std::size_t i = 0; i < 6; ++i)
            data[1 + i] = (std::uint8_t) (bits >> (8 * i));
        data[8] = (std::uint8_t) master;
        for (std::size_t k = 0; k < encoders.size(); ++k)
        {
            data[9 + 2 * k] = (std::uint8_t) (encoders[k] & 0xFF);
            data[10 + 2 * k] = (std::uint8_t) (encoders[k] >> 8);
        }
        return data;
    }

    Report padsReport (const std::map<int, int>& pressures)
    {
        Report data ((std::size_t) mk2::padsReportLen, 0);
        data[0] = 0x20;
        for (int k = 0; k < 16; ++k)
        {
            const auto found = pressures.find (k);
            const int v = found == pressures.end() ? 0 : found->second;
            data[(std::size_t) (1 + 2 * k)] = (std::uint8_t) (v & 0xFF);
            data[(std::size_t) (2 + 2 * k)] = (std::uint8_t) ((k << 4) | (v >> 8));
        }
        return data;
    }

    std::vector<Event> feed (InputDecoder& dec, const Report& report)
    {
        const auto events = dec.feed (report);
        return { events.begin(), events.end() };
    }

    std::uint64_t bit (Button b) { return std::uint64_t { 1 } << (int) b; }
}

TEST_CASE ("bouton : un evenement a l'appui, un au relachement, rien entre les deux", "[mk2][input]")
{
    InputDecoder dec;
    CHECK (feed (dec, buttonsReport (bit (Button::shift))) == std::vector { Event::button (Button::shift, true) });
    CHECK (feed (dec, buttonsReport (bit (Button::shift))).empty());
    CHECK (feed (dec, buttonsReport (0)) == std::vector { Event::button (Button::shift, false) });
}

TEST_CASE ("boutons : ordre des bits et noms de mk-brain", "[mk2][input]")
{
    CHECK ((int) Button::display1 == 0);
    CHECK ((int) Button::masterPush == 23);
    CHECK ((int) Button::groupA == 24);
    CHECK ((int) Button::shift == 39);
    CHECK ((int) Button::mute == mk2::buttonCount - 1);
    CHECK (mk2::buttonName (Button::shift) == "SHIFT");
    CHECK (mk2::buttonName (Button::groupB) == "GROUP_B");
    CHECK (mk2::buttonName (Button::masterPush) == "MASTER_PUSH");
    CHECK (mk2::buttonName (Button::mute) == "MUTE");

    InputDecoder dec;
    const auto events = feed (dec, buttonsReport (bit (Button::display1) | bit (Button::mute)));
    CHECK (events == std::vector { Event::button (Button::display1, true), Event::button (Button::mute, true) });
}

TEST_CASE ("encodeurs : la premiere lecture sert de reference", "[mk2][input]")
{
    InputDecoder dec;
    CHECK (feed (dec, buttonsReport (0, 0, std::vector<int> (8, 500))).empty());
}

TEST_CASE ("encodeurs : le compteur boucle dans les deux sens", "[mk2][input]")
{
    InputDecoder dec;
    feed (dec, buttonsReport (0, 15, { 1023, 0, 0, 0, 0, 0, 0, 0 }));
    const auto events = feed (dec, buttonsReport (0, 0, { 1, 1022, 0, 0, 0, 0, 0, 0 }));
    CHECK (events == std::vector {
                         Event::encoder (0, 1, 0),     // 15 -> 0 : +1
                         Event::encoder (1, 2, 1),     // 1023 -> 1 : +2
                         Event::encoder (2, -2, 1022), // 0 -> 1022 : -2
                     });
}

TEST_CASE ("pad : seuil, pression, relachement", "[mk2][input]")
{
    InputDecoder dec (200);
    CHECK (feed (dec, padsReport ({ { 3, 150 } })).empty());
    CHECK (feed (dec, padsReport ({ { 3, 2000 } })) == std::vector { Event::pad (3, true, 2000) });
    CHECK (feed (dec, padsReport ({ { 3, 2100 } })) == std::vector { Event::pad (3, true, 2100) });
    CHECK (feed (dec, padsReport ({})) == std::vector { Event::pad (3, false, 0) });
    CHECK (feed (dec, padsReport ({})).empty());
}

TEST_CASE ("pad : rapport de 33 octets accepte, pression sur 12 bits", "[mk2][input]")
{
    InputDecoder dec;
    auto report = padsReport ({ { 15, mk2::pressureMax } });
    report.resize ((std::size_t) mk2::padsReportMinLen);
    CHECK (feed (dec, report) == std::vector { Event::pad (15, true, 4095) });
}

TEST_CASE ("rapport trop court : ReportError, et l'etat n'a pas bouge", "[mk2][input]")
{
    InputDecoder dec;
    CHECK_THROWS_AS (dec.feed (Report { 0x01, 0x00 }), mk2::ReportError);
    CHECK_THROWS_AS (dec.feed (Report { 0x20, 0x00 }), mk2::ReportError);
    CHECK_THROWS_AS (dec.feed (Report { 0x01, 0x00 }), mk2::Error);
    CHECK (feed (dec, buttonsReport (0, 0, std::vector<int> (8, 500))).empty()); // toujours la reference
}

TEST_CASE ("rapport vide ou inconnu : ignore", "[mk2][input]")
{
    InputDecoder dec;
    CHECK (dec.feed (Report {}).empty());
    CHECK (dec.feed (Report { 0x99, 0x00, 0x00 }).empty());
}

TEST_CASE ("numero imprime des pads : 13 en haut a gauche, 1 en bas a gauche", "[mk2][input]")
{
    CHECK (mk2::padLabel (0) == 13);
    CHECK (mk2::padLabel (3) == 16);
    CHECK (mk2::padLabel (4) == 9);
    CHECK (mk2::padLabel (12) == 1);
    CHECK (mk2::padLabel (15) == 4);
    CHECK_THROWS_AS (mk2::padLabel (16), mk2::ReportError);
    CHECK_THROWS_AS (mk2::padLabel (-1), mk2::ReportError);

    for (int index = 0; index < mk2::padCount; ++index)
        CHECK (mk2::padIndex (mk2::padLabel (index)) == index);
    CHECK_THROWS_AS (mk2::padIndex (0), mk2::ReportError);
    CHECK_THROWS_AS (mk2::padIndex (17), mk2::ReportError);
}
