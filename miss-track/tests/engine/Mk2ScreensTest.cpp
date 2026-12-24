#include "engine/Mk2Icons.h"
#include "engine/Mk2Screens.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

using misstrack::Screen;
using misstrack::Status;
namespace mk2 = misstrack::mk2;
namespace param = misstrack::param;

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

    /** Ce que fait mr-brain a la reception : les 256 octets d'une tranche. */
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
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    misstrack::drawMk2 (left, right, st);
    REQUIRE (lit (left, 0, 0, 80, 16) > 0);    // --- : pas de tempo
    REQUIRE (lit (left, 176, 0, 80, 16) > 0);  // 2 BAR
    REQUIRE (lit (left, 90, 0, 76, 16) == 0);  // pas d'etat
    for (int column = 0; column < 4; ++column)
    {
        REQUIRE (lit (left, column * 64, 54, 64, 7) > 0);   // nom, sous la vignette
        REQUIRE (lit (right, column * 64, 54, 64, 7) > 0);
        REQUIRE (lit (left, column * 64, 18, 64, 28) > 0);  // vignette
        REQUIRE (lit (right, column * 64, 18, 64, 28) > 0);
    }
    const int openKill = lit (right, 64, 18, 64, 28);       // KILL au neutre : un trait pointille
    REQUIRE (lit (left, 3 + 29, 18, 29, 14) > 0);           // FILT au neutre : trait pointille, dans la moitie haute
    REQUIRE (lit (right, 229, 0, 24, 16) > 0);  // -- : aucune scene en B, cale a droite
    REQUIRE (lit (right, 152, 0, 76, 16) == 0); // rien entre le fondu et le repere
    REQUIRE (lit (right, 3, 1, 148, 1) == 148); // cadre du fondu : du bord gauche, 148 de large
    const int cursorAtA = lit (right, 4, 2, 12, 12);
    REQUIRE (cursorAtA == 12 * 12);             // curseur en butee A

    st.bpm = 160.0;
    st.loop = true;
    st.loopBpm = 160.0;
    st.fader = 16;
    st.params[param::kill] = 1.0f; // encodeur 6 : deuxieme case de l'ecran droit
    st.params[param::filt] = -1.0f;
    misstrack::drawMk2 (left, right, st);
    REQUIRE (lit (left, 90, 0, 76, 16) > 0);              // LOOP
    REQUIRE (lit (right, 4, 2, 12, 12) == 0);
    REQUIRE (lit (right, 138, 2, 12, 12) == 12 * 12);     // curseur en butee B : 3 + 1 + (148 - 2 - 12)
    REQUIRE (lit (right, 64, 18, 64, 28) > openKill + 100); // KILL a fond : le coupe-bas, plein sous la courbe
    REQUIRE (lit (left, 3 + 29, 18, 29, 14) == 0);        // FILT a fond a gauche : passe-bas ferme, rien en haut a droite
    REQUIRE (lit (left, 3, 18, 6, 14) > 0);
}

TEST_CASE ("MK2 : reperes des verrous, scene tenue, menu a la place des cases de gauche", "[screen][mk2]")
{
    Screen left (mk2::width), right (mk2::width);
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    st.lockMask[1] = 1u << param::kill;
    st.locks[1][param::kill] = 1.0f;
    misstrack::drawMk2 (left, right, st);
    REQUIRE (lit (right, 64, 47, 64, 2) == 0);        // pas de repere A
    REQUIRE (lit (right, 64 + 32, 50, 32, 2) == 4);   // repere B sous la vignette, a son bout droit
    REQUIRE (lit (right, 64, 50, 32, 2) == 0);
    const int playedKill = lit (right, 64, 18, 64, 28); // la vignette montre la valeur jouee : KILL au neutre

    st.heldSide = 1; // B tenu : KILL montre son verrou, les autres cases le nom seul
    misstrack::drawMk2 (left, right, st);
    REQUIRE (lit (right, 64, 18, 64, 28) > playedKill + 100); // la vignette montre le verrou : KILL a fond
    REQUIRE (lit (right, 0, 16, 64, 36) == 0);        // sans verrou : ni vignette ni repere
    REQUIRE (lit (left, 0, 16, 256, 36) == 0);
    REQUIRE (lit (left, 0, 54, 64, 7) > 0);           // le nom reste
    REQUIRE (lit (right, 227, 0, 28, 16) > 14 * 16);  // le repere (`--`, aucune scene ici) en video inverse

    st.heldSide = -1;
    st.menu.page = misstrack::menu::Page::scene;
    st.menu.cursor = 1;
    misstrack::drawMk2 (left, right, st);
    REQUIRE (lit (left, 0, 0, 80, 16) > 0);                    // le bandeau reste
    REQUIRE (lit (left, 0, 18, 256, 14) > 0);                  // BACK, en clair
    REQUIRE (lit (left, 0, 18, 256, 14) < 500);
    REQUIRE (lit (left, 0, 32, 256, 16) > 256 * 16 / 2);       // CLR B choisie : bandeau allume
    REQUIRE (lit (right, 64, 18, 64, 28) > 0);                 // l'ecran droit garde ses cases

    st.menu.confirming = true; // OK ? seul en video inverse, a droite
    misstrack::drawMk2 (left, right, st);
    REQUIRE (lit (left, 0, 33, 120, 14) < 600);
    REQUIRE (lit (left, 210, 32, 46, 16) > 46 * 16 / 2);
}

TEST_CASE ("MK2 : repere de la scene, nom du type et lettre de la banque, cale a droite du fondu", "[screen][mk2][slice13]")
{
    char text[12];
    misstrack::sceneText (18, text, sizeof text); // rang 2 x 8 + 3 = 19
    REQUIRE (std::string_view (text) == "RISER C");
    misstrack::sceneText (0, text, sizeof text);
    REQUIRE (std::string_view (text) == "FILTER A");
    misstrack::sceneText (63, text, sizeof text);
    REQUIRE (std::string_view (text) == "LOOPER H");
    misstrack::sceneText (-1, text, sizeof text);
    REQUIRE (std::string_view (text) == "--");
    for (const char* name : misstrack::Scenes::typeNames)
        for (const char* c = name; *c != 0; ++c)
            REQUIRE (Screen::hasGlyph (*c));

    Screen left (mk2::width), right (mk2::width);
    Status st;
    st.scene = { 5, 6 * 8 + 6 }; // FREEZE G, le plus long : 94 pixels, de 159 a 252 ; la scene en A ne s'affiche pas
    misstrack::drawMk2 (left, right, st);
    REQUIRE (lit (right, 159, 0, 94, 16) > 0);
    REQUIRE (lit (right, 152, 0, 6, 16) == 0);  // 8 pixels entre le fondu et le repere
    REQUIRE (lit (right, 253, 0, 3, 16) == 0);
    const int freeze = lit (right, 151, 0, 105, 16);

    st.scene = { 5, 3 }; // ROLL A, plus court : cale a droite, le fondu ne bouge pas
    misstrack::drawMk2 (left, right, st);
    REQUIRE (lit (right, 152, 0, 30, 16) == 0); // ROLL A : 70 pixels, de 183 a 252
    REQUIRE (lit (right, 151, 0, 105, 16) != freeze);
    REQUIRE (lit (right, 3, 1, 148, 1) == 148);
}

TEST_CASE ("MK2 : scene tenue, fader cote A, la case montre le depart ; sans depart, le nom seul", "[screen][mk2][slice14]")
{
    Screen left (mk2::width), right (mk2::width);
    Status st;
    st.cases = misstrack::param::legacyCases;
    st.scene = { -1, 5 };
    st.heldSide = 1;
    st.lockMask = { 1u << param::kill, 1u << param::kill | 1u << param::lofi }; // KILL : depart et arrivee ; LOFI : arrivee seule
    st.locks[0][param::kill] = 0.0f;
    st.locks[1][param::kill] = 1.0f;
    st.locks[1][param::lofi] = 1.0f;

    misstrack::drawMk2 (left, right, st); // fader cote B : les arrivees
    const int arrival = lit (right, 64, 18, 64, 28);
    REQUIRE (lit (right, 128, 18, 64, 28) > 0); // LOFI : son arrivee

    st.heldStart = true; // fader cote A : les departs
    misstrack::drawMk2 (left, right, st);
    REQUIRE (lit (right, 64, 18, 64, 28) > 0);
    REQUIRE (lit (right, 64, 18, 64, 28) < arrival - 100); // KILL au depart (0), plus a fond
    REQUIRE (lit (right, 128, 18, 64, 28) == 0);            // LOFI n'a pas de depart : le nom seul
    REQUIRE (lit (right, 128, 54, 64, 7) > 0);
}

TEST_CASE ("etat des scenes : SysEx de 10 octets, emplacements, cote tenu et scenes verrouillees", "[mk2][pads]")
{
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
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

TEST_CASE ("MK2 : la case montre le parametre de son gabarit, une case vide montre -- sans vignette", "[screen][mk2][gabarit]")
{
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    st.params[param::kill] = 0.5f;
    Screen left (mk2::width), right (mk2::width);
    misstrack::drawMk2 (left, right, st);
    const auto filt = cell (left, 0);
    const auto kill = cell (right, 1); // KILL, case 6 : colonne 1 de l'ecran droit

    st.cases[0] = param::kill; // KILL en case 1, case 6 vide
    st.cases[5] = param::none;
    Screen left2 (mk2::width), right2 (mk2::width);
    misstrack::drawMk2 (left2, right2, st);
    REQUIRE (cell (left2, 0) == kill);
    REQUIRE (cell (left2, 0) != filt);
    REQUIRE (lit (right2, 64, 54, 64, 7) > 0);   // -- a la place du nom
    REQUIRE (lit (right2, 64, 16, 64, 36) == 0); // ni vignette ni repere
}

TEST_CASE ("MK2 : pendant le choix d'une case, le candidat en video inverse, sans vignette", "[screen][mk2][gabarit]")
{
    Status st;
    st.cases = misstrack::param::legacyCases; // les 8 cases d'origine
    Screen left (mk2::width), right (mk2::width);
    misstrack::drawMk2 (left, right, st);
    const int plain = lit (left, 0, 18, 64, 18);

    st.pickCase = 0;
    st.pickParam = param::lofi;
    Screen left2 (mk2::width), right2 (mk2::width);
    misstrack::drawMk2 (left2, right2, st);
    REQUIRE (left2.get (2, 18));                       // fond allume autour du nom
    REQUIRE (lit (left2, 0, 18, 64, 18) > 2 * plain);  // plus de pixels allumes qu'un nom seul
    REQUIRE (lit (left2, 0, 38, 64, 24) == 0);         // pas de barre
    REQUIRE (cell (left2, 1) == cell (left, 1));       // les autres cases ne bougent pas
}

// ---- Vignettes d'effet (slice 11)

TEST_CASE ("vignettes : un second a son dessin, change celui de son principal, et la valeur s'ecrit dans les deux cases", "[screen][mk2][vignettes]")
{
    Status st;
    st.cases = { param::gate, param::gate2, param::none, param::none, param::none, param::none, param::none, param::none };
    st.params[param::gate] = 0.5f;
    st.params[param::gate2] = 0.5f; // 1/8 de mesure
    Screen left (mk2::width), right (mk2::width);
    misstrack::drawMk2 (left, right, st);
    bool same = true;
    for (int y = 18; y < 46; ++y)
        for (int x = 0; x < 64; ++x)
            same = same && left.get (x, y) == left.get (64 + x, y);
    REQUIRE (! same);                                 // GATE2 n'est pas le dessin de GATE
    REQUIRE (lit (left, 64 + 3, 18, 58, 28) > 0);
    REQUIRE (lit (left, 3 + 36, 54, 22, 7) > 0);      // 1/8, a droite du nom de GATE
    REQUIRE (lit (left, 64 + 3 + 36, 54, 22, 7) > 0); // et de GATE2
    REQUIRE (left.get (3 + 7, 18));        // GATE : la porte s'ouvre a la 2e croche (12 tics sur 96 : 7 pixels sur 58)
    REQUIRE (left.get (64 + 3 + 7, 18));   // GATE2 : un trait au meme endroit

    st.params[param::gate2] = 0.0f;        // 1/4 de mesure : les deux dessins changent
    Screen left2 (mk2::width), right2 (mk2::width);
    misstrack::drawMk2 (left2, right2, st);
    REQUIRE (! left2.get (3 + 7, 18));
    REQUIRE (left2.get (3 + 14, 18));      // ouverte a la 2e noire
    REQUIRE (! left2.get (64 + 3 + 7, 18));
    REQUIRE (left2.get (64 + 3 + 14, 18));
}

TEST_CASE ("vignettes : chaque parametre a un dessin, qui change avec sa valeur", "[screen][mk2][vignettes]")
{
    auto drawn = [] (int index, float value)
    {
        Status st;
        st.bpm = 160.0;
        st.cases = { (std::int8_t) index, param::none, param::none, param::none, param::none, param::none, param::none, param::none };
        st.params[param::rtrg] = 0.4f; // un principal en circuit, pour les seconds qui en dependent
        st.params[(std::size_t) index] = value;
        if (index == param::drop)
            st.dropHoles = value > 0.5f ? 0x0f0f : 0x0001; // DROP, SCAT et SCAT2 lisent le motif du moteur
        if (index == param::scat && value > 0.5f)
            st.scatSource[3] = 9;
        if (index == param::scat2 && value > 0.5f)
            st.scatFlip = 0x0008;
        Screen left (mk2::width), right (mk2::width);
        misstrack::drawMk2 (left, right, st);
        std::vector<bool> out;
        for (int y = 18; y < 46; ++y)
            for (int x = 3; x < 61; ++x)
                out.push_back (left.get (x, y));
        return out;
    };
    for (int index = 0; index < param::count; ++index)
    {
        INFO (param::names[(std::size_t) index]);
        const bool bipolar = param::bipolar[(std::size_t) index];
        const auto low = drawn (index, bipolar ? -0.6f : 0.2f), high = drawn (index, 0.9f);
        REQUIRE (std::count (high.begin(), high.end(), true) > 0);
        REQUIRE (low != high);
    }
}

TEST_CASE ("vignettes : le curseur suit la clock, DROP montre les trous du moteur, rien ne bouge sans tempo", "[screen][mk2][vignettes]")
{
    Status st;
    st.cases = { param::drop, param::gate, param::none, param::none, param::none, param::none, param::none, param::none };
    st.params[param::drop] = 0.5f;
    st.params[param::gate] = 1.0f;
    st.dropHoles = 0x0002; // la double croche 2 de la mesure est un trou
    Screen a (mk2::width), b (mk2::width), right (mk2::width);
    st.tick = 0.0;
    misstrack::drawMk2 (a, right, st);
    st.tick = 48.0;
    misstrack::drawMk2 (b, right, st);
    REQUIRE (lit (a, 0, 16, 128, 32) == lit (b, 0, 16, 128, 32)); // sans tempo : pas de curseur
    REQUIRE (lit (a, 3 + 1, 18 + 1, 6, 12) == 6 * 12);            // double croche 1 : pleine
    REQUIRE (lit (a, 3 + 8, 18 + 1, 6, 12) == 2 * 6 + 2 * 10);    // double croche 2 : un cadre

    st.bpm = 160.0;
    st.tick = 0.0;
    misstrack::drawMk2 (a, right, st);
    st.tick = 48.0; // mi-mesure
    misstrack::drawMk2 (b, right, st);
    REQUIRE (lit (a, 3 + 1, 18 + 1, 6, 12) < 6 * 12);   // la case courante de DROP, creusee
    REQUIRE (lit (b, 3 + 1, 18 + 1, 6, 12) == 6 * 12);
    REQUIRE (a.get (64 + 3, 17));                       // curseur de GATE : colonne inversee, qui deborde d'une ligne
    REQUIRE (! b.get (64 + 3, 17));
    REQUIRE (b.get (64 + 3 + 29, 17));                  // a mi-mesure, au milieu de la vignette
    REQUIRE (b.get (64 + 3 + 29, 46));
}

TEST_CASE ("vignette du LFO : le point qui avance suit l'origine des rampes, pas le Start", "[mk2screens][lfo]")
{
    auto draw = [] (double tick, double motionTick)
    {
        Status st;
        st.cases = { param::filt, param::lfo, param::lfo2, param::none, param::none, param::none, param::none, param::none };
        st.params[param::lfo] = 1.0f;
        st.params[param::lfo2] = 0.19f; // 4B : une periode de 384 tics
        st.bpm = 160.0;
        st.tick = tick;
        st.motionTick = motionTick;
        Screen left (mk2::width), right (mk2::width);
        misstrack::drawMk2 (left, right, st);
        return left;
    };
    auto same = [] (const Screen& a, const Screen& b)
    {
        for (int y = 16; y < 48; ++y) // la vignette de la case 2
            for (int x = 64; x < 128; ++x)
                if (a.get (x, y) != b.get (x, y))
                    return false;
        return true;
    };
    REQUIRE (same (draw (96.0, 0.0), draw (288.0, 0.0)));        // meme instant depuis l'origine : meme dessin, ou qu'en soit la clock
    REQUIRE_FALSE (same (draw (288.0, 0.0), draw (288.0, 192.0))); // une demi-periode plus loin : le point a avance
}

TEST_CASE ("vignette du LFO : une rampe SAW sur une periode ne trace pas de montant, a aucun instant", "[mk2screens][lfo]")
{
    for (const double motionTick : { 0.0, 0.1, 123.456, 191.3, 300.7, 383.99, 1000.3 })
    {
        Status st;
        st.cases = { param::filt, param::lfo, param::lfo2, param::none, param::none, param::none, param::none, param::none };
        st.params[param::lfo] = 1.0f;
        st.params[param::lfo2] = 0.19f; // 4B : une periode dans la vignette
        st.menu.values[misstrack::menu::lfoWave] = param::lfoSaw;
        st.bpm = 160.0;
        st.tick = st.motionTick = motionTick;
        Screen left (mk2::width), right (mk2::width);
        misstrack::drawMk2 (left, right, st);
        int tallest = 0;
        for (int x = 64; x < 128; ++x)
            tallest = std::max (tallest, lit (left, x, 16, 1, 32));
        REQUIRE (tallest < 12); // la diagonale et le point qui avance ; le saut de fin de periode ferait un montant de toute la hauteur
    }
}

TEST_CASE ("empreinte des vignettes : chaque dessin, a plusieurs valeurs et instants, au pixel pres", "[mk2screens][icons]")
{
    // Garde-fou des deplacements de code (boite a dessin dans libs/screen, slice 8.A
    // de miss-tables) : l'empreinte ne change que si un dessin change, et se releve alors ici.
    std::uint64_t hash = 1469598103934665603ull; // FNV-1a
    for (const double bpm : { 0.0, 160.0 })
        for (const double tick : { 0.0, 37.5, 250.25 })
            for (const float value : { -1.0f, -0.4f, 0.0f, 0.19f, 0.5f, 0.83f, 1.0f })
            {
                Status st;
                st.bpm = bpm;
                st.tick = tick;
                st.motionTick = tick + 11.0;
                st.params.fill (value);
                for (int index = 0; index < param::count; ++index)
                {
                    Screen s;
                    misstrack::icon::draw (s, 3, 5, index, st.params, st);
                    for (int i = 0; i < Screen::width * Screen::height / 8; ++i)
                        hash = (hash ^ s.data()[i]) * 1099511628211ull;
                }
            }
    INFO ("empreinte : " << hash);
    REQUIRE (hash == 7081244650163063066ull);
}
