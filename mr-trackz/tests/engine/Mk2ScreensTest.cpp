#include "engine/Mk2Screens.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <vector>

using mrtrackz::Screen;
using mrtrackz::Status;
namespace mk2 = mrtrackz::mk2;
namespace param = mrtrackz::param;

namespace
{
    int lit (const Screen& s, int x, int y, int w, int h)
    {
        int n = 0;
        for (int j = y; j < y + h; ++j)
            for (int i = x; i < x + w; ++i)
                n += s.get (i, j) ? 1 : 0;
        return n;
    }

    /** Ce que fait mk-brain a la reception : les 256 octets d'une tranche. */
    std::vector<std::uint8_t> unpack (const std::uint8_t* packed, int size)
    {
        std::vector<std::uint8_t> out;
        for (int at = 0; at < size;)
        {
            const std::uint8_t high = packed[at++];
            for (int i = 0; i < 7 && at < size; ++i)
                out.push_back ((std::uint8_t) (packed[at++] | ((high >> i & 1) << 7)));
        }
        return out;
    }
}

TEST_CASE ("ecran de 256 de large : 32 octets par ligne, bit de poids fort a gauche", "[screen][mk2]")
{
    Screen s (mk2::width);
    REQUIRE (s.columns() == 256);
    s.set (0, 0);
    s.set (255, 0);
    s.set (9, 1);
    s.set (256, 2); // hors de l'ecran
    REQUIRE (s.data()[0] == 0x80);
    REQUIRE (s.data()[31] == 0x01);
    REQUIRE (s.data()[32 + 1] == 0x40);
    REQUIRE (s.get (255, 0));
    REQUIRE_FALSE (s.get (256, 0));
    REQUIRE (lit (s, 0, 0, 256, 64) == 3);

    Screen box; // l'ecran de la boite garde ses 16 octets par ligne
    REQUIRE (box.columns() == Screen::width);
    box.set (127, 0);
    box.set (128, 0);
    REQUIRE (box.data()[15] == 0x01);
    REQUIRE (box.data()[16] == 0x00);
}

TEST_CASE ("SysEx d'une tranche : en-tete, 293 octets de 7 bits, aller-retour des 256 octets", "[mk2]")
{
    Screen s (mk2::width);
    for (int y = 0; y < Screen::height; ++y)
        for (int x = 0; x < mk2::width; ++x)
            s.set (x, y, (x * 7 + y * 13 + x * y) % 5 < 2);

    REQUIRE (mk2::chunkBytes == 256);
    REQUIRE (mk2::packedBytes == 293);
    REQUIRE (mk2::messageBytes == 299);

    for (int chunk : { 0, 3, 7 })
    {
        std::array<std::uint8_t, mk2::messageBytes> message {};
        REQUIRE (mk2::chunkMessage (s, 1, chunk, message.data()) == mk2::messageBytes);
        REQUIRE (message[0] == 0xF0);
        REQUIRE (message[1] == 0x7D);
        REQUIRE (message[2] == 0x01);
        REQUIRE (message[3] == 1);
        REQUIRE (message[4] == chunk);
        REQUIRE (message.back() == 0xF7);
        for (int i = 1; i < mk2::messageBytes - 1; ++i)
            REQUIRE (message[(std::size_t) i] < 0x80); // rien que des octets de donnees

        const auto bytes = unpack (message.data() + mk2::headerBytes, mk2::packedBytes);
        REQUIRE (bytes.size() == 256);
        for (int i = 0; i < 256; ++i)
            REQUIRE (bytes[(std::size_t) i] == s.data()[chunk * 256 + i]);
    }
}

TEST_CASE ("MK2 : etat a gauche, fondu a droite, une case par encodeur", "[screen][mk2]")
{
    Screen left (mk2::width), right (mk2::width);
    Status st;
    st.cases = mrtrackz::param::legacyCases; // les 8 cases d'origine
    mrtrackz::drawMk2 (left, right, st);
    REQUIRE (lit (left, 0, 0, 80, 16) > 0);    // --- : pas de tempo
    REQUIRE (lit (left, 176, 0, 80, 16) > 0);  // 2 BAR
    REQUIRE (lit (left, 90, 0, 76, 16) == 0);  // pas d'etat
    for (int column = 0; column < 4; ++column)
    {
        REQUIRE (lit (left, column * 64, 20, 64, 14) > 0);  // nom
        REQUIRE (lit (right, column * 64, 20, 64, 14) > 0);
        REQUIRE (lit (left, column * 64, 42, 64, 13) > 0);  // cadre de la barre
    }
    const int emptyKill = lit (right, 64, 44, 64, 9);
    REQUIRE (lit (right, 0, 0, 52, 16) > 0);    // A:01
    REQUIRE (lit (right, 204, 0, 52, 16) > 0);  // B:02
    const int cursorAtA = lit (right, 58, 2, 12, 12);
    REQUIRE (cursorAtA == 12 * 12);             // curseur en butee A

    st.bpm = 160.0;
    st.loop = true;
    st.loopBpm = 160.0;
    st.fader = 16;
    st.params[param::kill] = 1.0f; // encodeur 6 : deuxieme case de l'ecran droit
    st.params[param::filt] = -1.0f;
    mrtrackz::drawMk2 (left, right, st);
    REQUIRE (lit (left, 90, 0, 76, 16) > 0);              // LOOP
    REQUIRE (lit (right, 58, 2, 12, 12) == 0);
    REQUIRE (lit (right, 186, 2, 12, 12) == 12 * 12);     // curseur en butee B
    REQUIRE (lit (right, 64, 44, 64, 9) > emptyKill + 400); // barre de KILL pleine : 56 x 9
    REQUIRE (lit (left, 4, 44, 28, 9) == 28 * 9);         // FILT a fond a gauche du centre
    REQUIRE (lit (left, 33, 44, 26, 9) == 0);
}

TEST_CASE ("MK2 : reperes des verrous, scene tenue, menu a la place des cases de gauche", "[screen][mk2]")
{
    Screen left (mk2::width), right (mk2::width);
    Status st;
    st.cases = mrtrackz::param::legacyCases; // les 8 cases d'origine
    st.lockMask[1] = 1u << param::kill;
    st.locks[1][param::kill] = 1.0f;
    mrtrackz::drawMk2 (left, right, st);
    REQUIRE (lit (right, 64, 38, 64, 3) == 0);        // rien au-dessus : pas de verrou en A
    REQUIRE (lit (right, 64 + 32, 56, 32, 3) == 6);   // repere B sous la barre, a son bout droit
    REQUIRE (lit (right, 64, 56, 32, 3) == 0);

    st.heldSide = 1; // B tenu : KILL montre son verrou, les autres cases le nom seul
    mrtrackz::drawMk2 (left, right, st);
    REQUIRE (lit (right, 64, 44, 64, 9) > 400);
    REQUIRE (lit (right, 0, 40, 64, 20) == 0);
    REQUIRE (lit (left, 0, 40, 256, 20) == 0);
    REQUIRE (lit (left, 0, 20, 64, 14) > 0);
    REQUIRE (lit (right, 204, 0, 52, 16) > 26 * 16);  // B:02 en video inverse

    st.heldSide = -1;
    st.menu.page = mrtrackz::menu::Page::scene;
    st.menu.cursor = 1;
    mrtrackz::drawMk2 (left, right, st);
    REQUIRE (lit (left, 0, 0, 80, 16) > 0);                    // le bandeau reste
    REQUIRE (lit (left, 0, 18, 256, 14) > 0);                  // BACK, en clair
    REQUIRE (lit (left, 0, 18, 256, 14) < 500);
    REQUIRE (lit (left, 0, 32, 256, 16) > 256 * 16 / 2);       // CLR A choisie : bandeau allume
    REQUIRE (lit (right, 64, 42, 64, 13) > 0);                 // l'ecran droit garde ses cases

    st.menu.confirming = true; // OK ? seul en video inverse, a droite
    mrtrackz::drawMk2 (left, right, st);
    REQUIRE (lit (left, 0, 33, 120, 14) < 600);
    REQUIRE (lit (left, 210, 32, 46, 16) > 46 * 16 / 2);
}

TEST_CASE ("etat des scenes : SysEx de 10 octets, emplacements, cote tenu et scenes verrouillees", "[mk2][pads]")
{
    Status st;
    st.cases = mrtrackz::param::legacyCases; // les 8 cases d'origine
    st.scene = { -1, 13 };          // A:-- et B:14
    st.heldSide = 1;                // B tenu
    st.sceneMask = 1u << 0 | 1u << 7 | 1u << 15;

    std::array<std::uint8_t, mk2::sceneMessageBytes> message {};
    REQUIRE (mk2::sceneMessage (st, message.data()) == mk2::sceneMessageBytes);
    const std::array<std::uint8_t, mk2::sceneMessageBytes> expected { 0xF0, 0x7D, 0x02, 0, 14, 2, 0x01, 0x01, 0x02, 0xF7 };
    REQUIRE (message == expected);
}

// ---- Gabarit par scene (SPEC.md, « Slice 10 », 10.B)

namespace
{
    /** Pixels d'une case de 64 x 44 (nom et barre) de l'ecran gauche, colonne 0 a 3. */
    std::vector<bool> cell (const Screen& s, int column)
    {
        std::vector<bool> out;
        for (int y = 18; y < 62; ++y)
            for (int x = 0; x < 64; ++x)
                out.push_back (s.get (column * 64 + x, y));
        return out;
    }
}

TEST_CASE ("MK2 : la case montre le parametre de son gabarit, une case vide montre -- sans barre", "[screen][mk2][gabarit]")
{
    Status st;
    st.cases = mrtrackz::param::legacyCases; // les 8 cases d'origine
    st.params[param::kill] = 0.5f;
    Screen left (mk2::width), right (mk2::width);
    mrtrackz::drawMk2 (left, right, st);
    const auto filt = cell (left, 0);
    const auto kill = cell (right, 1); // KILL, case 6 : colonne 1 de l'ecran droit

    st.cases[0] = param::kill; // KILL en case 1, case 6 vide
    st.cases[5] = param::none;
    Screen left2 (mk2::width), right2 (mk2::width);
    mrtrackz::drawMk2 (left2, right2, st);
    REQUIRE (cell (left2, 0) == kill);
    REQUIRE (cell (left2, 0) != filt);
    REQUIRE (lit (right2, 64, 20, 64, 14) > 0);  // -- a la place du nom
    REQUIRE (lit (right2, 64, 38, 64, 24) == 0); // ni barre ni repere
}

TEST_CASE ("MK2 : pendant le choix d'une case, le candidat en video inverse, sans barre", "[screen][mk2][gabarit]")
{
    Status st;
    st.cases = mrtrackz::param::legacyCases; // les 8 cases d'origine
    Screen left (mk2::width), right (mk2::width);
    mrtrackz::drawMk2 (left, right, st);
    const int plain = lit (left, 0, 18, 64, 18);

    st.pickCase = 0;
    st.pickParam = param::lofi;
    Screen left2 (mk2::width), right2 (mk2::width);
    mrtrackz::drawMk2 (left2, right2, st);
    REQUIRE (left2.get (2, 18));                       // fond allume autour du nom
    REQUIRE (lit (left2, 0, 18, 64, 18) > 2 * plain);  // plus de pixels allumes qu'un nom seul
    REQUIRE (lit (left2, 0, 38, 64, 24) == 0);         // pas de barre
    REQUIRE (cell (left2, 1) == cell (left, 1));       // les autres cases ne bougent pas
}
