#include "engine/Icons.h"

#include "engine/Block.h"
#include "engine/Source.h"
#include "tests/engine/Helpers.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <string>

using namespace misstables;
using screen::Screen;

namespace
{
    constexpr int X = 3; // coin de la vignette dans l'ecran des essais
    constexpr int Y = 5;

    int lit(const Screen& s, int x, int y, int w, int h)
    {
        int n = 0;
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i)
                n += s.get(x + i, y + j) ? 1 : 0;
        return n;
    }
    int litAll(const Screen& s) { return lit(s, 0, 0, Screen::width, Screen::height); }
    int inZone(const Screen& s) { return lit(s, X, Y, icon::width, icon::height); }
    bool at(const Screen& s, int x, int y) { return s.get(X + x, Y + y); }

    Screen drawn(int id, const Patch& patch)
    {
        Screen s;
        icon::draw(s, X, Y, id, patch);
        return s;
    }
    bool same(const Screen& a, const Screen& b)
    {
        for (int i = 0; i < Screen::width * Screen::height / 8; ++i)
            if (a.data()[i] != b.data()[i])
                return false;
        return true;
    }
    float& set(Patch& patch, int id) { return patch.params[static_cast<std::size_t>(id)]; }
    // Rang allume le plus haut d'une colonne, ou -1.
    int top(const Screen& s, int x)
    {
        for (int y = 0; y < icon::height; ++y)
            if (at(s, x, y))
                return y;
        return -1;
    }
}

TEST_CASE("vignettes : chaque reglage a sa famille, rien ne sort de la zone", "[icons]")
{
    REQUIRE(icon::kindOf(param::ofOp(0, op::position)) == icon::Kind::wave);
    REQUIRE(icon::kindOf(param::ofOp(2, op::ratio)) == icon::Kind::tuning);
    REQUIRE(icon::kindOf(param::ofOp(3, op::decay)) == icon::Kind::envelope);
    REQUIRE(icon::kindOf(param::ampRelease) == icon::Kind::envelope);
    REQUIRE(icon::kindOf(param::ofEnv(1, env::sustain)) == icon::Kind::envelope);
    REQUIRE(icon::kindOf(param::ofLfo(0, lfo::shape)) == icon::Kind::lfo);
    REQUIRE(icon::kindOf(param::ofLfo(0, lfo::mode)) == icon::Kind::lfo);
    REQUIRE(icon::kindOf(param::ofFilter(1, flt::cutoff)) == icon::Kind::filter);
    REQUIRE(icon::kindOf(param::matrixPosition) == icon::Kind::matrix);
    REQUIRE(icon::kindOf(param::ampLevel) == icon::Kind::level);
    REQUIRE(icon::kindOf(param::ofOp(0, op::pan)) == icon::Kind::pan);
    REQUIRE(icon::kindOf(param::voiceMode) == icon::Kind::none);
    REQUIRE(icon::kindOf(-1) == icon::Kind::none);
    REQUIRE(icon::kindOf(icon::idCount) == icon::Kind::none);

    const Patch patch = defaultPatch();
    for (int id = -1; id <= icon::idCount; ++id) // reglages du patch, puis du bus
    {
        const Screen s = drawn(id, patch);
        REQUIRE(litAll(s) == inZone(s));
        if (id >= 0 && id < icon::idCount && icon::kindOf(id) != icon::Kind::none)
            REQUIRE(inZone(s) > 0);
        else
            REQUIRE(litAll(s) == 0);
    }
}

TEST_CASE("forme d'onde : le cycle lu, qui suit la position et les traitements", "[icons]")
{
    Patch patch = defaultPatch(); // sinus
    const Screen sine = drawn(param::ofOp(0, op::position), patch);
    for (int x = 0; x < icon::width; ++x)
        REQUIRE(top(sine, x) >= 0); // trait continu
    REQUIRE(top(sine, icon::width / 4) <= 2);                   // crete au quart du cycle
    REQUIRE(top(sine, 3 * icon::width / 4) >= icon::height - 4); // creux aux trois quarts

    // Liste de 8 formes : la position change la forme.
    Patch list = loadPatchFile(std::string(MISSTABLES_PATCHES) + "/essais/formes.json");
    set(list, param::ofOp(0, op::position)) = 0.0f;
    const Screen first = drawn(param::ofOp(0, op::position), list);
    set(list, param::ofOp(0, op::position)) = 3.0f / 7.0f; // quatrieme forme : la dent de scie
    REQUIRE_FALSE(same(first, drawn(param::ofOp(0, op::position), list)));
    REQUIRE(same(first, sine)); // premiere forme de la liste : le sinus

    // Un traitement par echantillon (FOLD) se voit dans le dessin.
    set(patch, param::ofOp(0, op::proc1Type)) = static_cast<float>(proc::fold);
    set(patch, param::ofOp(0, op::proc1Amount)) = 0.8f;
    REQUIRE_FALSE(same(sine, drawn(param::ofOp(0, op::proc1Amount), patch)));
}

TEST_CASE("accord : la forme repetee selon le ratio", "[icons]")
{
    Patch patch = defaultPatch();
    const int id = param::ofOp(0, op::ratio);
    const auto crests = [&]
    {
        const Screen s = drawn(id, patch);
        int n = 0;
        for (int x = 1; x < icon::width; ++x)
            n += top(s, x) <= 1 && top(s, x - 1) > 1 ? 1 : 0;
        return n;
    };
    REQUIRE(crests() == 1);
    set(patch, id) = 3.0f;
    REQUIRE(crests() == 3);
    REQUIRE(icon::label(id, patch) == "X3.00");
}

TEST_CASE("enveloppe : trace entier, segment du reglage en trait epais, tenue a la hauteur du sustain", "[icons]")
{
    Patch patch = defaultPatch();
    set(patch, param::ampAttack) = 0.5f;
    set(patch, param::ampDecay) = 0.5f;
    set(patch, param::ampSustain) = 0.5f;
    set(patch, param::ampRelease) = 0.5f;
    const Screen attack = drawn(param::ampAttack, patch);
    const Screen release = drawn(param::ampRelease, patch);
    REQUIRE(at(attack, 0, icon::height - 2)); // depart en bas
    REQUIRE(top(attack, 14) == 0);            // sommet a la fin de la montee (3 + 34 / 3 = 14 colonnes)
    REQUIRE(top(attack, 36) == 13);           // tenue : la moitie de 26 rangs
    REQUIRE(lit(attack, X + 36, Y, 1, icon::height) == 1);
    REQUIRE(lit(release, X + 36, Y, 1, icon::height) == 1);
    // Le trait epais double les colonnes de son segment seulement.
    REQUIRE(lit(attack, X, Y, 14, icon::height) > lit(release, X, Y, 14, icon::height));
    REQUIRE(lit(release, X + 44, Y, 14, icon::height) > lit(attack, X + 44, Y, 14, icon::height));
    // Les enveloppes d'operateur et les enveloppes libres passent par le meme dessin.
    for (const int first : {param::ofOp(1, op::attack), param::ofEnv(2, env::attack)})
    {
        for (int k = 0; k < 4; ++k)
            set(patch, first + k) = 0.5f;
        REQUIRE(same(drawn(first, patch), attack));
        REQUIRE(same(drawn(first + 3, patch), release));
    }
    REQUIRE(icon::label(param::ampAttack, patch) == "500MS");
    REQUIRE(icon::label(param::ampSustain, patch).empty());
}

TEST_CASE("LFO : les visuels de la page LFO des Elektron", "[icons][lfo]")
{
    Patch patch = defaultPatch();
    // WAVE et SPH : la forme entre deux accolades, sur un cycle.
    set(patch, param::ofLfo(0, lfo::shape)) = static_cast<float>(lfo::square);
    const Screen square = drawn(param::ofLfo(0, lfo::shape), patch);
    REQUIRE(top(square, 8) <= 1);
    REQUIRE(top(square, icon::width - 8) >= icon::height - 3);
    REQUIRE(lit(square, X + 1, Y + 3, 1, 8) == 8);                // accolade de gauche
    REQUIRE(lit(square, X + icon::width - 2, Y + 3, 1, 8) == 8);  // accolade de droite
    // Petit carre au depart quand la forme part d'un passage par zero (sinus, phase 0), pas a un quart de cycle.
    set(patch, param::ofLfo(0, lfo::shape)) = static_cast<float>(lfo::sine);
    const Screen zero = drawn(param::ofLfo(0, lfo::shape), patch);
    REQUIRE(lit(zero, X + 4, Y + icon::height / 2 - 1, 3, 3) == 9);
    set(patch, param::ofLfo(0, lfo::phase)) = 0.25f;
    REQUIRE(lit(drawn(param::ofLfo(0, lfo::shape), patch), X + 4, Y + icon::height / 2 - 1, 3, 3) < 9);

    // SPD : un cadran a deux sens ; l'aiguille passe a droite en positif, a gauche en negatif.
    const int speed = param::ofLfo(0, lfo::speed);
    const auto side = [&](float v, int dx) {
        set(patch, speed) = v;
        return lit(drawn(speed, patch), X + icon::width / 2 + (dx > 0 ? 3 : -9), Y + 5, 7, 12);
    };
    REQUIRE(side(48.0f, 1) > side(-48.0f, 1));
    REQUIRE(side(-48.0f, -1) > side(48.0f, -1));
    set(patch, speed) = 32.0f;
    REQUIRE(icon::label(speed, patch) == "32");
    REQUIRE(litAll(drawn(speed, patch)) == inZone(drawn(speed, patch)));

    // MULT : un cadre, « BPM » et le facteur dedans ; rien a cote du nom.
    const int mult = param::ofLfo(0, lfo::mult);
    REQUIRE(icon::label(mult, patch).empty());
    REQUIRE(icon::valueText(mult, patch) == "BPM16");
    const Screen bpm = drawn(mult, patch);
    set(patch, mult) = static_cast<float>(lfo::multSteps + 4);
    REQUIRE_FALSE(same(bpm, drawn(mult, patch))); // FIX16
    REQUIRE(litAll(bpm) == inZone(bpm));

    // FADE : croix sans fondu, rampe montante en fondu entrant, descendante en sortant.
    const int fade = param::ofLfo(0, lfo::fade);
    const Screen none = drawn(fade, patch);
    set(patch, fade) = -1.0f;
    const Screen in = drawn(fade, patch);
    set(patch, fade) = 1.0f;
    const Screen out = drawn(fade, patch);
    REQUIRE_FALSE(same(none, in));
    REQUIRE_FALSE(same(in, out));
    const int cx = X + icon::width / 2;
    REQUIRE(lit(in, cx + 4, Y + 5, 8, 6) > lit(out, cx + 4, Y + 5, 8, 6)); // en haut a droite : fondu entrant

    // MODE : un dessin par mode, le nom a cote.
    const int mode = param::ofLfo(0, lfo::mode);
    std::vector<Screen> modes;
    for (int m = 0; m < lfo::modeCount; ++m)
    {
        set(patch, mode) = static_cast<float>(m);
        const Screen s = drawn(mode, patch);
        for (const Screen& before : modes)
            REQUIRE_FALSE(same(before, s));
        REQUIRE(litAll(s) == inZone(s));
        modes.push_back(s);
    }
    REQUIRE(icon::label(mode, patch) == "HLF");
    // La forme se repete selon SPD x MULT : 32 x BPM16 = 512, 4 cycles par mesure.
    set(patch, param::ofLfo(0, lfo::phase)) = 0.0f;
    set(patch, param::ofLfo(0, lfo::shape)) = static_cast<float>(lfo::square);
    set(patch, speed) = 32.0f;
    set(patch, mult) = 4.0f;
    const Screen four = drawn(param::ofLfo(0, lfo::shape), patch);
    int rises = 0;
    for (int x = 6; x < icon::width - 4; ++x)
        rises += top(four, x) <= 1 && top(four, x - 1) > 1 ? 1 : 0;
    REQUIRE(rises == 3); // 4 creneaux : 3 montants apres le premier
    set(patch, speed) = 8.0f; // un seul cycle
    REQUIRE_FALSE(same(four, drawn(param::ofLfo(0, lfo::shape), patch)));
    set(patch, speed) = 0.0f; // a l'arret : un pointille entre les accolades
    REQUIRE(lit(drawn(param::ofLfo(0, lfo::shape), patch), X + 4, Y + icon::height / 2 - 2, icon::width - 8, 5) == (icon::width - 8) / 2);
    // SPD et MULT ne partagent plus un dessin large.
    REQUIRE(icon::findPage("LFO1")->groups.size() == 1);
}

TEST_CASE("filtre : une courbe par famille de type, coupure en abscisse, bosse selon res", "[icons]")
{
    Patch patch = defaultPatch();
    const int cutoff = param::ofFilter(0, flt::cutoff);
    REQUIRE(inZone(drawn(cutoff, patch)) == icon::width / 2); // OFF : pointille

    set(patch, param::ofFilter(0, flt::type)) = static_cast<float>(flt::ldr24);
    set(patch, cutoff) = 632.0f; // milieu de la plage en octaves
    const Screen low = drawn(cutoff, patch);
    REQUIRE(top(low, 2) == top(low, 10));                 // plat a gauche
    REQUIRE(top(low, icon::width - 1) == icon::height - 1); // au plancher a droite
    REQUIRE(icon::label(cutoff, patch) == "632");
    REQUIRE(icon::label(param::ofFilter(0, flt::type), patch) == "LP LDR24");

    set(patch, param::ofFilter(0, flt::res)) = 1.0f;
    const Screen peak = drawn(cutoff, patch);
    REQUIRE(top(peak, icon::width / 2) < top(low, icon::width / 2)); // la bosse a la coupure

    set(patch, param::ofFilter(0, flt::res)) = 0.0f;
    set(patch, param::ofFilter(0, flt::type)) = static_cast<float>(flt::ms20hp);
    const Screen high = drawn(cutoff, patch);
    REQUIRE(top(high, 0) == icon::height - 1);
    REQUIRE(top(high, icon::width - 3) == top(high, icon::width - 10));

    set(patch, cutoff) = 5000.0f;
    REQUIRE_FALSE(same(high, drawn(cutoff, patch)));
    REQUIRE(icon::label(cutoff, patch) == "5.0K");
}

TEST_CASE("matrice : un point par case vide, un carre selon la profondeur et le type, les sorties en barres", "[icons]")
{
    Patch patch = defaultPatch();
    MatrixState state{};
    state.out = {1.0f, 0.0f, 0.5f, 0.0f};
    patch.matrices.slots[0] = {true, state};
    const Screen empty = drawn(param::matrixPosition, patch);
    REQUIRE(lit(empty, X, Y, 28, 28) == 16);
    REQUIRE(lit(empty, X + 34, Y, 4, icon::height) == 4 * icon::height); // sortie 1 a fond
    REQUIRE(lit(empty, X + 40, Y, 4, icon::height) == 2);                // sortie 2 a zero : le pied
    REQUIRE(lit(empty, X + 46, Y, 4, icon::height) == 4 * icon::height / 2);

    state.depth[static_cast<std::size_t>(cellIndex(1, 0))] = 1.0f; // 2 module 1, a fond
    state.depth[static_cast<std::size_t>(cellIndex(2, 3))] = 0.3f;
    state.type[static_cast<std::size_t>(cellIndex(2, 3))] = CellType::sync;
    patch.matrices.slots[0] = {true, state};
    const Screen cells = drawn(param::matrixPosition, patch);
    REQUIRE(lit(cells, X, Y + 7, 7, 7) == 49);       // PHASE a fond : carre plein de 7
    REQUIRE(lit(cells, X + 21, Y + 14, 7, 7) == 8);  // SYNC a 0,3 : cadre de 3
}

TEST_CASE("niveau en barre, panoramique en noeud papillon", "[icons]")
{
    Patch patch = defaultPatch();
    set(patch, param::resoMix) = 0.5f;
    REQUIRE(lit(drawn(param::resoMix, patch), X + icon::width / 2 - 8, Y, 16, icon::height - 1) == 16 * 13);
    // Un niveau est un fader dans son cadre (slice 14.B) : il se remplit avec la valeur,
    // celui du bruit a moitie (des points).
    set(patch, param::ampLevel) = 0.2f;
    const int low = inZone(drawn(param::ampLevel, patch));
    set(patch, param::ampLevel) = 0.9f;
    const int high = inZone(drawn(param::ampLevel, patch));
    REQUIRE(high > low);
    REQUIRE_FALSE(same(drawn(param::ampLevel, patch), drawn(param::resoMix, patch)));
    set(patch, param::fxNoiseLevel) = 0.9f;
    REQUIRE(inZone(drawn(param::fxNoiseLevel, patch)) < high);
    set(patch, param::ofOp(0, op::level)) = 0.9f;
    REQUIRE(same(drawn(param::ofOp(0, op::level), patch), drawn(param::ampLevel, patch)));

    // Le noeud de la Digitakt II : deux triangles en contour, pointes au
    // centre. Au centre : image symetrique, rien de rempli.
    const int pan = param::ofOp(0, op::pan);
    const int cx = icon::width / 2, cy = icon::height / 2;
    const Screen centre = drawn(pan, patch);
    for (int y = 0; y < icon::height; ++y)
        for (int dx = 1; dx <= cx; ++dx)
            REQUIRE(at(centre, cx - dx, y) == at(centre, cx + dx, y));
    REQUIRE(at(centre, cx, cy));           // le noeud
    REQUIRE(at(centre, cx - 22, cy - 9));  // les coins du contour
    REQUIRE(at(centre, cx + 22, cy + 9));
    REQUIRE(!at(centre, cx - 15, cy));     // l'interieur vide
    REQUIRE(!at(centre, cx + 15, cy));

    // A gauche : le triangle de gauche se remplit, celui de droite reste vide.
    set(patch, pan) = -1.0f;
    const Screen left = drawn(pan, patch);
    REQUIRE(at(left, cx - 15, cy));
    REQUIRE(!at(left, cx + 15, cy));
    REQUIRE(inZone(left) > inZone(centre) + 100);
    // A mi-course a droite : rempli jusqu'au trait de position, pas au-dela.
    set(patch, pan) = 0.5f;
    const Screen half = drawn(pan, patch);
    REQUIRE(at(half, cx + 8, cy));
    REQUIRE(!at(half, cx + 15, cy));
    REQUIRE(!at(half, cx - 8, cy));
    REQUIRE(at(half, cx + 11, cy - 11)); // le trait depasse du noeud
}

TEST_CASE("pages : 8 cases par module, reglages valides, bandeau et noms ecrits", "[icons]")
{
    REQUIRE(icon::findPage("OP1") != nullptr);
    REQUIRE(icon::findPage("FILTER2") != nullptr);
    REQUIRE(icon::findPage("LFO4") != nullptr);
    REQUIRE(icon::findPage("NOPE") == nullptr);
    Patch patch = defaultPatch();
    // Une page de routes ne dessine que les routes posees : une par page.
    for (int p = 0; p < icon::routePages; ++p)
        setRoute(patch, p * 8, source::lfo1, param::ampLevel);
    for (const icon::Page& page : icon::pages())
    {
        for (std::size_t i = 0; i < page.ids.size(); ++i)
        {
            REQUIRE(page.ids[i] >= -1);
            REQUIRE(page.ids[i] < icon::allCount); // reglages du patch, du bus, puis nombre de pas d'un LFO
            REQUIRE(Screen::textWidth(page.names[i]) <= 24); // 4 signes : la valeur tient a cote
        }
        Screen left(Screen::maxWidth);
        Screen right(Screen::maxWidth);
        icon::drawPage(left, right, page, patch);
        REQUIRE(lit(left, 0, 0, 80, 12) > 0);                       // nom du module
        // Premiere case pleine (une page peut laisser vide sa case 1).
        int first = 0;
        while (first < 7 && page.ids[static_cast<std::size_t>(first)] < 0)
            ++first;
        REQUIRE(lit(first < 4 ? left : right, (first % 4) * icon::caseWidth, 18, icon::caseWidth, 46) > 0);
        REQUIRE(lit(left, 0, 12, Screen::maxWidth, 5) == 0);        // rien entre le bandeau et les cases
    }
}

TEST_CASE("case : une famille sans dessin ecrit sa valeur en gros", "[icons]")
{
    Patch patch = defaultPatch();
    Screen s;
    icon::drawCase(s, 3, 0, param::voiceMode, "MODE", patch);
    REQUIRE(lit(s, 3, 0, icon::width, icon::height) > 0);     // POLY
    REQUIRE(lit(s, 3, icon::nameY, icon::width, 7) > 0);      // le nom
    Screen empty;
    icon::drawCase(empty, 3, 0, -1, "", patch);
    REQUIRE(lit(empty, 3, 0, icon::width, icon::height) == 0);
}

TEST_CASE("effets : chaque case dessine l'effet qu'elle porte, la courbe de DIST suit le type", "[icons]")
{
    Patch patch = defaultPatch();
    const int type = param::ofFx(0, efx::type), val = param::ofFx(0, efx::value);
    REQUIRE(icon::kindOf(val) == icon::Kind::effect);
    REQUIRE(icon::effectTypeOf(val) == type);
    REQUIRE(icon::effectTypeOf(type) == -1);

    // Chaque effet de la table laisse un dessin dans la zone, et rien dehors.
    const int types = static_cast<int>(paramTable()[static_cast<std::size_t>(type)].max);
    for (int t = 0; t <= types; ++t)
    {
        INFO("effet " << t);
        patch.params[static_cast<std::size_t>(type)] = static_cast<float>(t);
        patch.params[static_cast<std::size_t>(val)] = 0.6f;
        const Screen s = drawn(val, patch);
        CHECK(inZone(s) > 0);
        CHECK(litAll(s) == inZone(s));
    }

    // DIST : la courbe change avec fx.dist.type et avec le drive.
    patch.params[static_cast<std::size_t>(type)] = static_cast<float>(efx::dist);
    const auto curve = [&](float drive, float kind)
    {
        patch.params[static_cast<std::size_t>(val)] = drive;
        patch.params[param::fxDistType] = kind;
        return drawn(val, patch);
    };
    const Screen tube = curve(0.6f, fx::dist::tube), hard = curve(0.6f, fx::dist::hard), rect = curve(0.6f, fx::dist::rect), soft = curve(0.1f, fx::dist::tube);
    int tubeHard = 0, tubeRect = 0, tubeSoft = 0;
    for (int y = 0; y < icon::height; ++y)
        for (int x = 0; x < icon::width; ++x)
        {
            tubeHard += at(tube, x, y) != at(hard, x, y);
            tubeRect += at(tube, x, y) != at(rect, x, y);
            tubeSoft += at(tube, x, y) != at(soft, x, y);
        }
    CHECK(tubeHard > 0);
    CHECK(tubeRect > 10);
    CHECK(tubeSoft > 0);
    CHECK(icon::label(val, patch) == "TUBE");

    // Le nom de l'effet s'ecrit sous la case, a la place du nom de la page.
    Screen named;
    icon::drawCase(named, X, Y, val, "FX1", patch);
    Screen expected;
    expected.text(X, Y + icon::nameY, "DIST");
    CHECK(lit(named, X, Y + icon::nameY, 24, Screen::glyphHeight) == lit(expected, X, Y + icon::nameY, 24, Screen::glyphHeight));

    // Bus : valeurs par defaut sans objet "bus", puis celles du patch.
    const int feedback = icon::busFirst + bus::delayFeedback;
    REQUIRE(icon::isBus(feedback));
    CHECK(icon::valueOf(patch, feedback) == 0.5f);
    const int few = inZone(drawn(feedback, patch));
    patch.bus = defaultBus();
    (*patch.bus)[bus::delayFeedback] = 0.9f;
    CHECK(inZone(drawn(feedback, patch)) > few); // plus d'echos visibles
    CHECK(icon::label(icon::busFirst + bus::reverbTime, patch) == "3.0S");
}

TEST_CASE("source en barres, resonateur : extinction, pente du spectre, point sur la corde", "[icons]")
{
    Patch patch = defaultPatch();
    const auto set = [&patch](int id, float v) { patch.params[static_cast<std::size_t>(id)] = v; };
    REQUIRE(icon::findPage("SRC") != nullptr);
    REQUIRE(icon::findPage("RESO") != nullptr);
    REQUIRE(icon::kindOf(param::srcTimbre) == icon::Kind::level);
    REQUIRE(icon::kindOf(param::srcModel) == icon::Kind::model);
    REQUIRE(icon::kindOf(param::resoDamping) == icon::Kind::resonator);

    // Barre de la source : plus haute avec la valeur.
    set(param::srcTimbre, 0.2f);
    const int low = inZone(drawn(param::srcTimbre, patch));
    set(param::srcTimbre, 0.9f);
    CHECK(inZone(drawn(param::srcTimbre, patch)) > low);

    // Extinction : la courbe tombe plus tard quand le resonateur sonne longtemps.
    const auto fallColumn = [&](float damping)
    {
        set(param::resoDamping, damping);
        const Screen s = drawn(param::resoDamping, patch);
        for (int x = 0; x < icon::width; ++x)
            for (int y = icon::height / 2; y < icon::height - 1; ++y)
                if (at(s, x, y))
                    return x; // premiere colonne ou la courbe passe sous la mi-hauteur
        return icon::width;
    };
    CHECK(fallColumn(0.9f) > fallColumn(0.1f));

    // Pente du spectre : plus de partiels hauts quand le son est brillant.
    set(param::resoBrightness, 0.1f);
    const int dark = inZone(drawn(param::resoBrightness, patch));
    set(param::resoBrightness, 0.9f);
    CHECK(inZone(drawn(param::resoBrightness, patch)) > dark);

    // Point sur la corde : le sommet suit la position.
    const auto peak = [&](float position)
    {
        set(param::resoPosition, position);
        const Screen s = drawn(param::resoPosition, patch);
        for (int x = 0; x < icon::width; ++x)
            if (at(s, x, 2))
                return x;
        return -1;
    };
    CHECK(peak(0.1f) < peak(0.5f));
    CHECK(peak(0.5f) < peak(0.9f));
    CHECK(icon::label(param::srcPitch, patch) == "+0.00");
}

// ---- Valeurs jouees (slice 8.D) ------------------------------------------

namespace
{
    Screen drawnLive(int id, const Patch& patch, const Live& live)
    {
        Screen s;
        icon::draw(s, X, Y, id, patch, &live);
        return s;
    }
    // Colonne de la vignette ou b differe de a sur toute la hauteur du curseur
    // (une ligne au-dessus et une au-dessous comprises) : -1 s'il n'y en a pas,
    // -2 s'il y en a plusieurs ou si un autre pixel differe.
    int cursor(const Screen& a, const Screen& b)
    {
        int found = -1;
        for (int x = 0; x < Screen::width; ++x)
        {
            int n = 0;
            for (int y = 0; y < Screen::height; ++y)
                n += a.get(x, y) != b.get(x, y) ? 1 : 0;
            if (n == 0)
                continue;
            if (n != icon::height + 2 || found != -1)
                return -2;
            found = x - X;
        }
        return found;
    }
    Patch envelopePatch()
    {
        Patch p = defaultPatch();
        set(p, param::ampAttack) = 0.2f;
        set(p, param::ampDecay) = 0.2f;
        set(p, param::ampSustain) = 0.5f;
        set(p, param::ampRelease) = 0.2f;
        return p;
    }
}

TEST_CASE("valeurs jouees : sans voix qui sonne, l'image est celle du patch", "[icons][live]")
{
    const Patch p = envelopePatch();
    Live live; // au repos
    live.envs[Live::ampEnv] = {Live::attack, 0.5f};
    live.ids[0] = param::ampLevel;
    live.values[0] = 0.1f;
    for (const int id : {static_cast<int>(param::ampAttack), static_cast<int>(param::ampLevel), param::ofLfo(0, lfo::shape), param::ofOp(0, op::position)})
        REQUIRE(same(drawn(id, p), drawnLive(id, p, live)));
}

TEST_CASE("valeurs jouees : une colonne inversee suit l'enveloppe sur ses 4 cases", "[icons][live]")
{
    const Patch p = envelopePatch();
    Live live;
    live.sounding = true;

    // Au repos (voix qui sonne, mais enveloppe finie) : pas de curseur.
    REQUIRE(same(drawn(param::ampAttack, p), drawnLive(param::ampAttack, p, live)));

    // La colonne avance avec les etapes : montee, chute, tenue, relachement.
    const std::array<Live::Env, 6> steps{{{Live::attack, 0.1f}, {Live::attack, 0.9f}, {Live::decay, 0.8f}, {Live::decay, 0.5f}, {Live::release, 0.4f}, {Live::release, 0.01f}}};
    int before = -1;
    for (const auto& step : steps)
    {
        live.envs[Live::ampEnv] = step;
        const int at = cursor(drawn(param::ampAttack, p), drawnLive(param::ampAttack, p, live));
        REQUIRE(at >= 0);
        REQUIRE(at < icon::width);
        REQUIRE(at > before);
        before = at;
        // La meme place sur les trois autres cases du trace.
        for (const int id : {param::ampDecay, param::ampSustain, param::ampRelease})
            REQUIRE(cursor(drawn(id, p), drawnLive(id, p, live)) == at);
    }

    // Chaque enveloppe lit la sienne : celle de l'ampli ne marque ni ENV1 ni l'operateur 1.
    REQUIRE(same(drawn(param::ofEnv(0, env::attack), p), drawnLive(param::ofEnv(0, env::attack), p, live)));
    REQUIRE(same(drawn(param::ofOp(0, op::attack), p), drawnLive(param::ofOp(0, op::attack), p, live)));
    live.envs[Live::opEnvFirst + 2] = {Live::attack, 0.5f};
    REQUIRE(cursor(drawn(param::ofOp(2, op::decay), p), drawnLive(param::ofOp(2, op::decay), p, live)) >= 0);
    live.envs[1] = {Live::attack, 0.5f};
    REQUIRE(cursor(drawn(param::ofEnv(1, env::release), p), drawnLive(param::ofEnv(1, env::release), p, live)) >= 0);
}

TEST_CASE("valeurs jouees : une colonne inversee parcourt la forme du LFO, depuis sa phase de depart", "[icons][live]")
{
    Patch p = defaultPatch();
    Live live;
    live.sounding = true;
    const int shape = param::ofLfo(1, lfo::shape);
    set(p, param::ofLfo(1, lfo::speed)) = 8.0f; // 8 x BPM16 = 128 : un cycle sur la largeur

    // La forme est entre deux accolades : 4 colonnes de marge de chaque cote.
    live.lfoPhase[1] = 0.0f;
    REQUIRE(cursor(drawn(shape, p), drawnLive(shape, p, live)) == 4);
    live.lfoPhase[1] = 0.5f;
    REQUIRE(cursor(drawn(shape, p), drawnLive(shape, p, live)) == icon::width / 2);
    REQUIRE(cursor(drawn(param::ofLfo(1, lfo::phase), p), drawnLive(param::ofLfo(1, lfo::phase), p, live)) == icon::width / 2);
    // SPD, MULT et FADE ne montrent pas un cycle : pas de curseur.
    for (const lfo::Param field : {lfo::speed, lfo::mult, lfo::fade})
        REQUIRE(same(drawn(param::ofLfo(1, field), p), drawnLive(param::ofLfo(1, field), p, live)));

    // Le trace part de lfoN.phase : a cette phase, la colonne est au bord gauche.
    set(p, param::ofLfo(1, lfo::phase)) = 0.25f;
    live.lfoPhase[1] = 0.25f;
    REQUIRE(cursor(drawn(shape, p), drawnLive(shape, p, live)) == 4);
}

TEST_CASE("valeurs jouees : le dessin d'un reglage module suit la valeur jouee, la valeur en clair reste celle du patch", "[icons][live]")
{
    Patch p = defaultPatch();
    const int cutoff = param::ofFilter(0, flt::cutoff);
    set(p, param::ofFilter(0, flt::type)) = static_cast<float>(flt::ldr24);
    set(p, cutoff) = 500.0f;
    Patch moved = p;
    set(moved, cutoff) = 4000.0f;

    Live live;
    live.sounding = true;
    live.ids[1] = cutoff;
    live.values[1] = 4000.0f;

    // La courbe est celle d'une coupure a 4 kHz...
    REQUIRE(!same(drawn(cutoff, p), drawn(cutoff, moved)));
    REQUIRE(same(drawnLive(cutoff, p, live), drawn(cutoff, moved)));
    // ... et les autres cases du filtre, qui montrent la meme courbe, la suivent.
    REQUIRE(same(drawnLive(param::ofFilter(0, flt::res), p, live), drawn(param::ofFilter(0, flt::res), moved)));

    // La case entiere : meme dessin que le patch deplace, valeur en clair du patch.
    Screen live1, patch1, moved1;
    icon::drawCase(live1, X, Y, cutoff, "CUT", p, &live);
    icon::drawCase(patch1, X, Y, cutoff, "CUT", p);
    icon::drawCase(moved1, X, Y, cutoff, "CUT", moved);
    for (int y = 0; y < Screen::height - Y; ++y)
        for (int x = 0; x < icon::width; ++x)
        {
            const bool text = y >= icon::nameY;
            REQUIRE(at(live1, x, y) == at(text ? patch1 : moved1, x, y));
        }

    // La page : un seul calcul du patch joue, meme resultat que case par case.
    const icon::Page* page = icon::findPage("FILTER1");
    REQUIRE(page != nullptr);
    Screen leftLive(Screen::maxWidth), rightLive(Screen::maxWidth), leftPatch(Screen::maxWidth), rightPatch(Screen::maxWidth);
    icon::drawPage(leftLive, rightLive, *page, p, &live);
    icon::drawPage(leftPatch, rightPatch, *page, p);
    REQUIRE(!same(leftLive, leftPatch));
    live.sounding = false;
    Screen leftIdle(Screen::maxWidth), rightIdle(Screen::maxWidth);
    icon::drawPage(leftIdle, rightIdle, *page, p, &live);
    REQUIRE(same(leftIdle, leftPatch));
    REQUIRE(same(rightIdle, rightPatch));
}

// --- Slice 8.F : dessins larges --------------------------------------------

TEST_CASE("groupes : cases voisines, sur un seul ecran, memes reglages d'un bout a l'autre", "[icons][wide]")
{
    int groups = 0;
    for (const icon::Page& page : icon::pages())
        for (const icon::Page::Group& group : page.groups)
        {
            INFO(page.module);
            ++groups;
            REQUIRE(group.count >= 2);
            REQUIRE(group.first >= 0);
            REQUIRE(group.first / 4 == (group.first + group.count - 1) / 4); // un dessin ne passe pas d'un ecran a l'autre
            for (int k = 0; k < group.count; ++k)
                REQUIRE(page.ids[static_cast<std::size_t>(group.first + k)] >= 0);
        }
    CHECK(groups > 0);
    REQUIRE(icon::findPage("FILTER1")->groups.size() == 1);
    REQUIRE(icon::findPage("AMP")->groups.size() == 1);
    REQUIRE(icon::findPage("LFO2")->groups.size() == 1); // SHP PHS ; SPD et MULT ont chacun leur dessin
    REQUIRE(icon::findPage("OP3")->groups.size() == 2);  // TBL POS, RAT DET
    REQUIRE(icon::findPage("BUS")->groups.empty()); // slice 26.B : TIME et FDBK ont quitte la page, chacun son dessin sur FX.DLY
    REQUIRE(icon::findPage("FX.DIST")->groups.size() == 1);
}

TEST_CASE("dessin large : une seule courbe sur les cases du groupe, un nom sous chaque encodeur", "[icons][wide]")
{
    Patch patch = defaultPatch();
    set(patch, param::ofFilter(0, flt::type)) = static_cast<float>(flt::ldr24);
    set(patch, param::ofFilter(0, flt::cutoff)) = 632.0f; // milieu de la course
    Screen left(Screen::maxWidth), right(Screen::maxWidth);
    icon::drawPage(left, right, *icon::findPage("FILTER1"), patch);
    // CUT et RES (cases 1 et 2, ordre des Elektron) : la courbe traverse la
    // limite des deux cases.
    const int y0 = 18;
    REQUIRE(lit(left, icon::caseWidth - 3, y0, 6, icon::height) > 0);
    // Un passe-bas : plat a gauche du groupe, eteint tout a droite en haut.
    REQUIRE(lit(left, 3, y0, 20, icon::height / 2) > 0);
    REQUIRE(lit(left, 2 * icon::caseWidth - 23, y0, 20, icon::height / 3) == 0);
    // Les deux noms, chacun sous son encodeur.
    REQUIRE(lit(left, 3, y0 + icon::nameY, 20, 7) > 0);
    REQUIRE(lit(left, icon::caseWidth + 3, y0 + icon::nameY, 20, 7) > 0);
    // TYP, a droite du groupe, garde sa case : rien entre le groupe et elle.
    REQUIRE(lit(left, 2 * icon::caseWidth - 3, y0, 6, icon::height) == 0);
    // DRV, ENV, KEY ne redessinent plus la courbe : barre et noeuds papillon.
    REQUIRE(icon::kindOf(param::ofFilter(0, flt::drive)) == icon::Kind::shape);
    REQUIRE(icon::kindOf(param::ofFilter(0, flt::env)) == icon::Kind::shape);
    REQUIRE(icon::kindOf(param::ofFilter(0, flt::key)) == icon::Kind::shape);

    // Enveloppe de l'ampli : un trace sur tout l'ecran de gauche, sans trait
    // epais ; a droite trois cases vides puis LVL en derniere case (slice 14.B).
    Screen ampLeft(Screen::maxWidth), ampRight(Screen::maxWidth);
    icon::drawPage(ampLeft, ampRight, *icon::findPage("AMP"), patch);
    for (int c = 0; c < 4; ++c)
        REQUIRE(lit(ampLeft, c * icon::caseWidth + 3, y0, icon::width, icon::height) > 0);
    REQUIRE(lit(ampLeft, icon::caseWidth - 3, y0, 6, icon::height) > 0);
    REQUIRE(lit(ampRight, 0, y0, 2 * icon::caseWidth, icon::height + 10) == 0); // case 7 : VOL (slice 22.B)
    REQUIRE(lit(ampRight, 3 * icon::caseWidth, y0, icon::caseWidth, icon::height) > 0);
}

TEST_CASE("pictogrammes : un dessin par modele de source et de resonateur, tous differents, dans la zone", "[icons][model]")
{
    Patch patch = defaultPatch();
    const auto sheet = [&](int id, int count)
    {
        std::vector<Screen> drawings;
        for (int m = 0; m < count; ++m)
        {
            set(patch, id) = static_cast<float>(m);
            drawings.push_back(drawn(id, patch));
            INFO("reglage " << id << ", modele " << m);
            REQUIRE(lit(drawings.back(), X, Y, icon::width, icon::height) > 10);
            REQUIRE(litAll(drawings.back()) == lit(drawings.back(), X, Y, icon::width, icon::height)); // rien hors de la zone
            for (std::size_t other = 0; other + 1 < drawings.size(); ++other)
                REQUIRE_FALSE(same(drawings[other], drawings.back()));
        }
    };
    REQUIRE(icon::kindOf(param::resoType) == icon::Kind::model);
    sheet(param::srcModel, src::modelCount);
    sheet(param::resoType, reso::typeCount);
    // Le nom du modele reste ecrit sous la case.
    set(patch, param::srcModel) = static_cast<float>(src::swarm);
    REQUIRE(icon::label(param::srcModel, patch) == "SWARM");
}

TEST_CASE("pages de pas : une barre par pas, vide au-dela du nombre de pas, curseur sur le pas joue", "[icons][steps]")
{
    Patch patch = defaultPatch();
    patch.params[static_cast<std::size_t>(param::ofLfo(0, lfo::shape))] = static_cast<float>(lfo::step);
    setStep(patch, lfo::lengthId(0), 3.0f);
    setStep(patch, lfo::stepId(0, 0), 24.0f);
    setStep(patch, lfo::stepId(0, 1), -12.0f);
    const icon::Page& page = icon::stepPage(0, 0);
    CHECK(page.module == "STEP1 1-8");
    CHECK(icon::stepPage(3, 7).module == "STEP4 57-64");
    CHECK(icon::stepPage(3, 7).ids[7] == icon::stepFirst + lfo::stepId(3, 63));
    CHECK(icon::kindOf(page.ids[0]) == icon::Kind::step);
    CHECK(icon::label(page.ids[0], patch) == "+24");
    CHECK(icon::label(page.ids[1], patch) == "-12");
    setStep(patch, lfo::stepId(0, 2), 7.25f);
    CHECK(icon::label(page.ids[2], patch) == "+7.25");

    Screen left(Screen::maxWidth);
    Screen right(Screen::maxWidth);
    icon::drawPage(left, right, page, patch);
    const int x = (icon::caseWidth - icon::width) / 2;
    const int top = 18, half = icon::height / 2;
    // Pas 1 a +24 : barre au-dessus du zero. Pas 2 a -12 : dessous.
    CHECK(lit(left, x, top, icon::width, half) > 10 * lit(left, x, top + half + 1, icon::width, half - 1) + 100);
    CHECK(lit(left, x + icon::caseWidth, top + half + 1, icon::width, half - 1) > 100);
    CHECK(lit(left, x + icon::caseWidth, top, icon::width, half) == 0);
    // Pas 4 a 8 : hors de la liste, pas de dessin.
    CHECK(lit(left, 3 * icon::caseWidth, top, icon::caseWidth, icon::height) == 0);
    CHECK(lit(right, 0, top, 4 * icon::caseWidth, icon::height) == 0);

    // En jeu : la vignette du pas que le LFO joue est inversee.
    Live live;
    live.sounding = true;
    live.lfoPhase[0] = 0.5f; // 3 pas : le deuxieme
    Screen playedLeft(Screen::maxWidth);
    Screen playedRight(Screen::maxWidth);
    icon::drawPage(playedLeft, playedRight, page, patch, &live);
    CHECK(lit(playedLeft, x + icon::caseWidth, top, icon::width, half) > icon::width * half / 2);
    CHECK(lit(playedLeft, x, top, icon::width, icon::height) == lit(left, x, top, icon::width, icon::height));

    // La page LFO1B porte le nombre de pas en 1re case (slice 32).
    const icon::Page* lfoPage = icon::findPage("LFO1B");
    REQUIRE(lfoPage != nullptr);
    CHECK(lfoPage->ids[0] == icon::stepFirst + lfo::lengthId(0));
    CHECK(icon::valueOf(patch, lfoPage->ids[0]) == 3.0f);
}

TEST_CASE("pages de SRC : celles du modele, puis la page commune", "[icons][source]")
{
    // Machine : une page par page declaree, chaque case a sa place, TUNE en page 1 encodeur A.
    const BlockInfo machine{"PROBE", {}, {{"swrm", "SWRM", "Swarm Waveform", 0.0f, 127.0f, 0.63f, 0, 1, 1},
                                          {"moct", "M.OCT", "Main Octave", 0.0f, -2.0f, 0.0f, 3, 1, 4},
                                          {"nlev", "NLEV", "Noise Level", 0.0f, 127.0f, 0.5f, 0, 3, 7}}};
    const auto pages = icon::buildSourcePages(&machine);
    REQUIRE(pages.size() == 4);
    CHECK(pages[0].module == "PROBE 1/3");
    CHECK(pages[1].module == "PROBE 2/3");
    CHECK(pages[2].module == "PROBE 3/3");
    CHECK(pages[0].ids[0] == param::srcPitch);
    CHECK(pages[0].names[0] == "TUNE");
    CHECK(pages[0].ids[1] == param::ofSourceCase(1));
    CHECK(pages[0].names[1] == "SWRM");
    CHECK(pages[0].ids[4] == param::ofSourceCase(4));
    CHECK(pages[0].names[4] == "M.OCT");
    CHECK(pages[0].ids[2] == -1); // place sans declaration : case vide
    for (const int id : pages[1].ids)
        CHECK(id == -1);
    CHECK(pages[2].ids[7] == param::ofSourceCase(23)); // page 3, encodeur H : case 24
    // Page commune : MDL en tete, LVL en derniere case, pas de PIT (TUNE est sur la page 1).
    CHECK(pages[3].module == "SRC");
    CHECK(pages[3].ids == std::array<int, 8>{param::srcModel, -1, -1, -1, -1, -1, -1, param::srcLevel});
    CHECK(pages[3].names[7] == "LVL");

    // Une machine qui prend la place de TUNE : la hauteur revient sur la page commune.
    BlockInfo taken = machine;
    taken.cases[0].encoder = 0;
    const auto other = icon::buildSourcePages(&taken);
    CHECK(other[0].ids[0] == param::ofSourceCase(0));
    CHECK(other.back().ids[1] == param::srcPitch);

    // Modele de Plaits : ses reglages sous leurs libelles, puis la page commune avec PIT.
    const auto& kick = icon::sourcePages(src::kick);
    REQUIRE(kick.size() == 2);
    CHECK(kick[0]->module == "KICK");
    CHECK(kick[0]->ids == std::array<int, 8>{param::srcHarmonics, param::srcTimbre, param::srcMorph, param::srcAux, -1, -1, -1, -1});
    CHECK(kick[0]->names[0] == "ATTACK");
    CHECK(kick[0]->names[3] == "VARIANT");
    CHECK(kick[1]->ids == std::array<int, 8>{param::srcModel, param::srcPitch, -1, -1, -1, -1, -1, param::srcLevel});
    CHECK(icon::sourcePages(src::fm6a)[0]->ids[3] == -1); // FM6 ne se sert pas de aux
    // OFF, ou hors table : la page commune seule.
    REQUIRE(icon::sourcePages(src::off).size() == 1);
    CHECK(icon::sourcePages(src::off)[0]->module == "SRC");
    CHECK(icon::sourcePages(99).size() == 1);
    CHECK(icon::findPage("SRC")->ids == kick[1]->ids);

    CHECK(icon::kindOf(param::ofSourceCase(20)) == icon::Kind::level);
    CHECK(icon::label(param::ofSourceCase(20), defaultPatch()).empty()); // case sans machine : pas de valeur en clair
}

TEST_CASE("cases de la source : un pictogramme par libelle, valeur de 0 a 127", "[icons][source]")
{
    // Le vocabulaire : le meme libelle donne le meme dessin d'un modele a l'autre.
    CHECK(icon::signOf("DECAY") == icon::Sign::decay);
    CHECK(icon::signOf("FORMANT") == icon::Sign::peak);
    CHECK(icon::signOf("WIDTH") == icon::Sign::width);
    CHECK(icon::signOf("RATIO") == icon::Sign::number);
    CHECK(icon::signOf("NOISE") == icon::Sign::noise);
    CHECK(icon::signOf("ATTACK") == icon::Sign::fader);
    CHECK(icon::signOf("SPREAD") == icon::Sign::spread);
    CHECK(icon::signOf("DENSITY") == icon::Sign::density);
    CHECK(icon::signOf("INVERSION") == icon::Sign::dial); // hors vocabulaire : le cadran
    // La quatrieme case d'un modele de Plaits est le fondu de ses deux sorties.
    for (int m = src::kick; m < src::modelCount; ++m)
        if (const std::string_view name = blockLabel(param::srcAux, m); !name.empty() && !sourceInfo(m)->machine())
        {
            INFO(name);
            CHECK(icon::signOf(name) == icon::Sign::mix);
        }

    const auto image = [](src::Model model, int id, float v) {
        Patch patch = defaultPatch();
        patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(model);
        patch.params[static_cast<std::size_t>(id)] = v;
        screen::Screen s;
        icon::draw(s, 0, 0, id, patch);
        std::vector<bool> pixels;
        for (int y = 0; y < icon::height; ++y)
            for (int x = 0; x < icon::width; ++x)
                pixels.push_back(s.get(x, y));
        return pixels;
    };
    // Chaque case d'un modele se dessine et suit sa valeur ; deux libelles, deux dessins.
    for (int m = src::kick; m < src::modelCount; ++m)
        for (int c = 0; c < 4; ++c)
        {
            const int id = param::ofSourceCase(c);
            if (blockLabel(id, m).empty())
                continue;
            INFO("modele " << m << ", case " << c + 1);
            const auto low = image(static_cast<src::Model>(m), id, 0.1f);
            CHECK(std::count(low.begin(), low.end(), true) > 4);
            CHECK(low != image(static_cast<src::Model>(m), id, 0.9f));
        }
    CHECK(image(src::grain, param::srcTimbre, 0.5f) != image(src::grain, param::srcMorph, 0.5f)); // FORMANT, WIDTH
    CHECK(image(src::kick, param::srcMorph, 0.5f) == image(src::snare, param::srcMorph, 0.5f));  // DECAY, DECAY

    // Valeur en clair : de 0 a 127 ; rien a cote du cadre chiffre, rien sans modele.
    Patch patch = defaultPatch();
    patch.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(src::grain);
    patch.params[static_cast<std::size_t>(param::srcTimbre)] = 1.0f;
    patch.params[static_cast<std::size_t>(param::srcMorph)] = 0.5f;
    CHECK(icon::label(param::srcTimbre, patch) == "127");
    CHECK(icon::label(param::srcMorph, patch) == "64");
    CHECK(icon::label(param::srcHarmonics, patch).empty()); // RATIO : le nombre est dans le cadre
    CHECK(icon::label(param::ofSourceCase(9), patch).empty());
}

TEST_CASE("TUNE et PIT : regle graduee, valeur a deux decimales dans le cadre, nom seul dessous", "[icons][source]")
{
    Patch patch = defaultPatch();
    REQUIRE(icon::kindOf(param::srcPitch) == icon::Kind::level);
    const auto image = [&](float semitones) {
        set(patch, param::srcPitch) = semitones;
        return drawn(param::srcPitch, patch);
    };
    const Screen zero = image(0.0f);
    CHECK(lit(zero, X, Y, icon::width, icon::height) > 40);
    CHECK(litAll(zero) == lit(zero, X, Y, icon::width, icon::height));
    CHECK_FALSE(same(zero, image(12.0f)));
    CHECK_FALSE(same(image(12.0f), image(12.5f))); // le centieme se lit dans le cadre
    CHECK_FALSE(same(image(-48.0f), image(48.0f)));
    set(patch, param::srcPitch) = 3.49f;
    CHECK(icon::label(param::srcPitch, patch) == "+3.49");
    set(patch, param::srcPitch) = -24.0f;
    CHECK(icon::label(param::srcPitch, patch) == "-24.00");
}

TEST_CASE("SWARMER : sa page, le dessin large DET MIX, ses pictogrammes", "[icons][source][swarmer]")
{
    const auto& pages = icon::sourcePages(src::swarmer);
    REQUIRE(pages.size() == 2);
    CHECK(pages[0]->module == "SWARMER 1/1");
    const char* names[]{"TUNE", "SWRM", "DET", "MIX", "M.OCT", "MAIN", "ANIM", "N.MOD"};
    for (std::size_t i = 0; i < 8; ++i)
        CHECK(pages[0]->names[i] == names[i]);
    CHECK(pages[0]->ids[0] == param::srcPitch);
    for (int i = 1; i < 8; ++i)
        CHECK(pages[0]->ids[static_cast<std::size_t>(i)] == param::ofSourceCase(i));
    REQUIRE(pages[0]->groups.size() == 1);
    CHECK(pages[0]->groups[0].first == 2);
    CHECK(pages[0]->groups[0].count == 2);
    CHECK(pages[1]->ids == std::array<int, 8>{param::srcModel, -1, -1, -1, -1, -1, -1, param::srcLevel});

    CHECK(icon::signOf("SWRM") == icon::Sign::wave);
    CHECK(icon::signOf("MAIN") == icon::Sign::wave);
    CHECK(icon::signOf("N.MOD") == icon::Sign::noise);

    // La page entiere : les sept barres suivent DET et MIX, la forme suit SWRM.
    Patch patch = defaultPatch();
    set(patch, param::srcModel) = static_cast<float>(src::swarmer);
    const auto sheet = [&](int c, float v) {
        for (int k = 0; k < numSourceCases; ++k)
            set(patch, param::ofSourceCase(k)) = srccase::def(sourceInfo(src::swarmer), k);
        set(patch, param::ofSourceCase(c)) = v;
        Screen left(Screen::maxWidth);
        Screen right(Screen::maxWidth);
        icon::drawPage(left, right, *pages[0], patch);
        std::vector<bool> pixels;
        for (const Screen* s : {&left, &right})
            for (int y = 0; y < Screen::height; ++y)
                for (int x = 0; x < Screen::maxWidth; ++x)
                    pixels.push_back(s->get(x, y));
        return pixels;
    };
    for (int c = 1; c <= 7; ++c)
    {
        INFO("case " << c + 1);
        CHECK(sheet(c, 0.0f) != sheet(c, 1.0f));
    }
    // Valeurs en clair : de 0 a 127, M.OCT en octaves.
    set(patch, param::ofSourceCase(4)) = 1.0f;
    CHECK(icon::label(param::ofSourceCase(4), patch) == "-2");
    set(patch, param::ofSourceCase(1)) = 80.0f / 127.0f;
    CHECK(icon::label(param::ofSourceCase(1), patch) == "80");
}

TEST_CASE("FM DRUM : ses quatre pages, ses dessins larges, ses pictogrammes", "[icons][source][fmdrum]")
{
    const auto& pages = icon::sourcePages(src::fmDrum);
    REQUIRE(pages.size() == 5);
    const char* names[4][8]{{"TUNE", "STIM", "SDEP", "ALGO", "OP.C", "OP.AB", "FDBK", "FOLD"},
                            {"RATIO", "DEC", "END", "MOD", "RATIO", "DEC", "END", "MOD"},
                            {"HOLD", "DEC", "PH.C", "LEV", "", "", "NRST", "NRM"},
                            {"NHLD", "NDEC", "TRAN", "TLEV", "BASE", "WDTH", "GRAN", "NLEV"}};
    for (std::size_t p = 0; p < 4; ++p)
    {
        CHECK(pages[p]->module == "FM DRUM " + std::to_string(p + 1) + "/4");
        for (std::size_t i = 0; i < 8; ++i)
        {
            CHECK(pages[p]->names[i] == names[p][i]);
            const int id = p == 0 && i == 0 ? static_cast<int>(param::srcPitch) : names[p][i][0] == 0 ? -1 : param::ofSourceCase(static_cast<int>(p * 8 + i));
            CHECK(pages[p]->ids[i] == id);
        }
    }
    CHECK(pages[4]->ids == std::array<int, 8>{param::srcModel, -1, -1, -1, -1, -1, -1, param::srcLevel});
    // Dessins larges : DEC END de chaque operateur (page 2), BASE WDTH (page 4) ; pas le DEC du corps.
    REQUIRE(pages[1]->groups.size() == 2);
    CHECK(pages[1]->groups[0].first == 1);
    CHECK(pages[1]->groups[1].first == 5);
    CHECK(pages[2]->groups.empty());
    REQUIRE(pages[3]->groups.size() == 1);
    CHECK(pages[3]->groups[0].first == 4);

    CHECK(icon::signOf("ALGO") == icon::Sign::algo);
    CHECK(icon::signOf("FDBK") == icon::Sign::feedback);
    CHECK(icon::signOf("NRST") == icon::Sign::toggle);
    CHECK(icon::signOf("OP.C") == icon::Sign::series);
    CHECK(icon::signOf("OP.AB") == icon::Sign::series);

    // Chaque case fait bouger le dessin de sa page.
    Patch patch = defaultPatch();
    set(patch, param::srcModel) = static_cast<float>(src::fmDrum);
    const BlockInfo* info = sourceInfo(src::fmDrum);
    const auto sheet = [&](int c, float v) {
        for (int k = 0; k < numSourceCases; ++k)
            set(patch, param::ofSourceCase(k)) = srccase::def(info, k);
        set(patch, param::ofSourceCase(c)) = v;
        Screen left(Screen::maxWidth);
        Screen right(Screen::maxWidth);
        icon::drawPage(left, right, *pages[static_cast<std::size_t>(c / 8)], patch);
        std::vector<bool> pixels;
        for (const Screen* s : {&left, &right})
            for (int y = 0; y < Screen::height; ++y)
                for (int x = 0; x < Screen::maxWidth; ++x)
                    pixels.push_back(s->get(x, y));
        return pixels;
    };
    for (const CaseInfo& c : info->cases)
    {
        INFO(c.key);
        CHECK(sheet(caseIndex(c), 0.0f) != sheet(caseIndex(c), 1.0f));
    }
    // Les sept algorithmes ont sept dessins.
    for (int a = 0; a < 7; ++a)
        for (int b = a + 1; b < 7; ++b)
            CHECK(sheet(3, caseValue(a, 7)) != sheet(3, caseValue(b, 7)));
    // Valeurs en clair : l'algorithme de 1 a 7, la phase en degres, le rapport dans son cadre.
    set(patch, param::ofSourceCase(3)) = caseValue(4, 7);
    CHECK(icon::label(param::ofSourceCase(3), patch) == "5");
    set(patch, param::ofSourceCase(18)) = 1.0f;
    CHECK(icon::label(param::ofSourceCase(18), patch) == "91");
    CHECK(icon::label(param::ofSourceCase(8), patch).empty());
}

TEST_CASE("cadre de page : points au bord droit, le courant en carre ; case sans reglage vide", "[icons][source][marks]")
{
    Patch patch = defaultPatch();
    set(patch, param::srcModel) = static_cast<float>(src::fmDrum);
    const auto& pages = icon::sourcePages(src::fmDrum);
    REQUIRE(pages.size() == 5);
    const int edge = Screen::maxWidth - 3; // marge a droite de la derniere vignette

    Screen plainLeft(Screen::maxWidth);
    Screen plainRight(Screen::maxWidth);
    icon::drawPage(plainLeft, plainRight, *pages[1], patch);
    CHECK(lit(plainRight, edge, 0, 3, Screen::height) == 0); // sans cadre : pas de point

    Screen left(Screen::maxWidth);
    Screen right(Screen::maxWidth);
    icon::drawPage(left, right, *pages[1], patch, nullptr, {5, 1, -1});
    // Quatre points d'un pixel et un carre de 3 x 3, le deuxieme depuis le haut.
    CHECK(lit(right, edge, 0, 3, Screen::height) == 4 + 9);
    CHECK(lit(right, edge, 0, 3, 18) == 0); // sous le bandeau
    int squareRow = -1, firstRow = -1;
    for (int y = 0; y < Screen::height; ++y)
    {
        if (firstRow < 0 && lit(right, edge, y, 3, 1) > 0)
            firstRow = y;
        if (squareRow < 0 && lit(right, edge, y, 3, 1) == 3)
            squareRow = y;
    }
    CHECK(squareRow > firstRow);
    CHECK(lit(right, edge, firstRow, 3, squareRow - firstRow) == 1); // un seul point au-dessus du carre
    // Le reste de la page ne bouge pas.
    CHECK(lit(right, 0, 0, edge, Screen::height) == lit(plainRight, 0, 0, edge, Screen::height));
    CHECK(same(left, plainLeft));

    // Une seule page : pas de point.
    Screen oneLeft(Screen::maxWidth);
    Screen oneRight(Screen::maxWidth);
    icon::drawPage(oneLeft, oneRight, *pages[1], patch, nullptr, {1, 0, -1});
    CHECK(lit(oneRight, edge, 0, 3, Screen::height) == 0);

    // Page commune d'une machine : MDL et LVL seuls, les six autres cases vides, sans tiret ni cadre.
    Screen commonLeft(Screen::maxWidth);
    Screen commonRight(Screen::maxWidth);
    icon::drawPage(commonLeft, commonRight, *pages[4], patch);
    CHECK(lit(commonLeft, 0, 18, icon::caseWidth, 46) > 0);
    CHECK(lit(commonLeft, icon::caseWidth, 18, 3 * icon::caseWidth, 46) == 0);
    CHECK(lit(commonRight, 0, 18, 3 * icon::caseWidth, 46) == 0);
    CHECK(lit(commonRight, 3 * icon::caseWidth, 18, icon::caseWidth, 46) > 0);
}

TEST_CASE("encodeur touche : nom long et valeur au bandeau, valeur a la place du nom sous le dessin", "[icons][source][marks]")
{
    Patch patch = defaultPatch();
    patch.name = "KICK-FM";
    set(patch, param::srcModel) = static_cast<float>(src::fmDrum);
    const BlockInfo* drum = sourceInfo(src::fmDrum);
    REQUIRE(drum != nullptr);
    for (int k = 0; k < numSourceCases; ++k)
        set(patch, param::ofSourceCase(k)) = srccase::def(drum, k);
    const auto& pages = icon::sourcePages(src::fmDrum);
    // Page 1 : TUNE, STIM, SDEP, ALGO sur l'ecran gauche.
    REQUIRE(pages[0]->names[2] == "SDEP");
    const int sdep = pages[0]->ids[2];
    set(patch, sdep) = 41.0f / 127.0f;
    CHECK(icon::longName(sdep, "SDEP", patch) == "SWEEP DEPTH");
    CHECK(icon::valueText(sdep, patch) == "41");
    CHECK(icon::longName(param::srcPitch, "TUNE", patch) == "TUNE");
    CHECK(icon::longName(param::srcPitch, "PIT", patch) == "PITCH");
    CHECK(icon::longName(param::srcModel, "MDL", patch) == "MODEL");
    CHECK(icon::longName(param::srcLevel, "LVL", patch) == "LEVEL");
    set(patch, param::srcPitch) = -12.0f;
    CHECK(icon::valueText(param::srcPitch, patch) == "-12.00");
    CHECK(icon::valueText(param::srcModel, patch) == "FM DRUM");
    // Modele de Plaits : le libelle du modele, la valeur de 0 a 127.
    Patch kick = defaultPatch();
    set(kick, param::srcModel) = static_cast<float>(src::kick);
    set(kick, param::srcHarmonics) = 1.0f;
    CHECK(icon::longName(param::srcHarmonics, "ATTACK", kick) == "ATTACK");
    CHECK(icon::valueText(param::srcHarmonics, kick) == "127");

    Screen left(Screen::maxWidth), right(Screen::maxWidth);
    icon::drawPage(left, right, *pages[0], patch, nullptr, {5, 0, -1});
    Screen touchedLeft(Screen::maxWidth), touchedRight(Screen::maxWidth);
    icon::drawPage(touchedLeft, touchedRight, *pages[0], patch, nullptr, {5, 0, 2});

    // Bandeau de l'ecran qui porte l'encodeur (C : le gauche) : « SWEEP DEPTH=41 », cale a
    // droite ; l'ecran droit garde le nom du patch.
    Screen expected(Screen::maxWidth);
    const std::string band = "SWEEP DEPTH=41";
    const int bandX = Screen::maxWidth - 3 - Screen::textWidth(band);
    expected.text(bandX, 3, band);
    bool bandSame = true;
    for (int y = 0; y < 12; ++y)
        for (int x = bandX - 3; x < Screen::maxWidth; ++x)
            bandSame = bandSame && expected.get(x, y) == touchedLeft.get(x, y);
    CHECK(bandSame);
    CHECK(lit(touchedRight, 0, 0, Screen::maxWidth, 12) == lit(right, 0, 0, Screen::maxWidth, 12));
    CHECK(lit(right, 0, 0, Screen::maxWidth, 12) > 0);
    // Encodeur de l'ecran droit (E) : le bandeau droit change, le gauche garde le module seul.
    Screen heldLeft(Screen::maxWidth), heldRight(Screen::maxWidth);
    icon::drawPage(heldLeft, heldRight, *pages[0], patch, nullptr, {5, 0, 4});
    CHECK(lit(heldLeft, 0, 0, Screen::maxWidth, 12) == lit(left, 0, 0, Screen::maxWidth, 12));
    CHECK(lit(heldRight, 0, 0, Screen::maxWidth, 12) != lit(right, 0, 0, Screen::maxWidth, 12));
    // Deux parties : P1 a gauche, P2 a droite, la partie visee en video inverse.
    icon::Marks two{5, 0, -1, {"NUEE-BASSE", "KICK"}, 1};
    Screen p1(Screen::maxWidth), p2(Screen::maxWidth);
    icon::drawPage(p1, p2, *pages[0], patch, nullptr, two);
    const int w1 = Screen::textWidth("P1:NUEE-BASSE"), w2 = Screen::textWidth("P2:KICK");
    Screen plain1(Screen::maxWidth);
    plain1.text(Screen::maxWidth - 3 - w1, 3, "P1:NUEE-BASSE");
    CHECK(lit(p1, Screen::maxWidth - 6 - w1, 0, w1 + 6, 12) == lit(plain1, Screen::maxWidth - 6 - w1, 0, w1 + 6, 12));
    Screen plain2(Screen::maxWidth);
    plain2.text(Screen::maxWidth - 3 - w2, 3, "P2:KICK");
    const int ink = lit(plain2, 0, 0, Screen::maxWidth, 12);
    CHECK(lit(p2, 0, 0, Screen::maxWidth, 12) == (w2 + 5) * (Screen::glyphHeight + 4) - ink); // cartouche plein, lettres eteintes
    two.parts[1].clear(); // partie 2 eteinte : rien a droite
    two.part = 0;
    Screen q1(Screen::maxWidth), q2(Screen::maxWidth);
    icon::drawPage(q1, q2, *pages[0], patch, nullptr, two);
    CHECK(lit(q2, 0, 0, Screen::maxWidth, 12) == 0);

    // Sous le dessin de SDEP : « 41 » au lieu de « SDEP » ; le dessin et les autres cases ne bougent pas.
    const int x = 2 * icon::caseWidth + (icon::caseWidth - icon::width) / 2;
    const int nameRow = 18 + icon::nameY;
    Screen value(Screen::maxWidth);
    value.text(x, nameRow, "41");
    bool nameSame = true;
    for (int y = nameRow; y < nameRow + Screen::glyphHeight; ++y)
        for (int col = 2 * icon::caseWidth; col < 3 * icon::caseWidth; ++col)
            nameSame = nameSame && value.get(col, y) == touchedLeft.get(col, y);
    CHECK(nameSame);
    CHECK(lit(touchedLeft, 0, 12, Screen::maxWidth, nameRow - 12) == lit(left, 0, 12, Screen::maxWidth, nameRow - 12));
    CHECK(lit(touchedLeft, 0, nameRow, 2 * icon::caseWidth, 10) == lit(left, 0, nameRow, 2 * icon::caseWidth, 10));
    CHECK(lit(touchedLeft, 3 * icon::caseWidth, nameRow, icon::caseWidth, 10) == lit(left, 3 * icon::caseWidth, nameRow, icon::caseWidth, 10));

    // Encodeur touche sur une case vide (page commune, encodeur B) : rien ne change.
    Screen a(Screen::maxWidth), b(Screen::maxWidth), c(Screen::maxWidth), d(Screen::maxWidth);
    icon::drawPage(a, b, *pages[4], patch, nullptr, {5, 4, -1});
    icon::drawPage(c, d, *pages[4], patch, nullptr, {5, 4, 1});
    CHECK(same(a, c));
    CHECK(same(b, d));

    // Dessin large (DEC END de l'operateur A, page 2) : la valeur prend la place du nom de la case touchee seule.
    const icon::Page& second = *pages[1];
    REQUIRE(!second.groups.empty());
    const int first = second.groups[0].first;
    Screen g1(Screen::maxWidth), g2(Screen::maxWidth), g3(Screen::maxWidth), g4(Screen::maxWidth);
    icon::drawPage(g1, g2, second, patch, nullptr, {5, 1, -1});
    icon::drawPage(g3, g4, second, patch, nullptr, {5, 1, first});
    const Screen& plain = first < 4 ? g1 : g2;
    const Screen& held = first < 4 ? g3 : g4;
    const int gx = (first % 4) * icon::caseWidth;
    CHECK(lit(plain, gx, nameRow, icon::caseWidth, 10) != lit(held, gx, nameRow, icon::caseWidth, 10));
    CHECK(lit(plain, gx + icon::caseWidth, nameRow, icon::caseWidth, 10) == lit(held, gx + icon::caseWidth, nameRow, icon::caseWidth, 10));
}

TEST_CASE("nom long : chaque reglage d'une page a le sien, 24 signes au plus", "[icons][marks]")
{
    const Patch patch = defaultPatch();
    for (const icon::Page& page : icon::pages())
        for (std::size_t i = 0; i < 8; ++i)
        {
            if (page.ids[i] < 0)
                continue;
            const std::string name = icon::longName(page.ids[i], page.names[i], patch);
            INFO(page.module << " " << page.names[i] << " : " << name);
            CHECK_FALSE(name.empty());
            CHECK(name.size() <= 24);
            // Un nom long, pas le nom court repris tel quel (hors la source, nommee en 13.B).
            if (page.module != "SRC")
                CHECK(name != page.names[i]);
        }
    CHECK(icon::longName(param::ampRelease, "REL", patch) == "AMP RELEASE");
    CHECK(icon::longName(param::ofFilter(0, flt::cutoff), "CUT", patch) == "FILTER1 CUTOFF");
    CHECK(icon::longName(param::ofOp(1, op::proc2Amount), "AMT2", patch) == "OP2 MUTANT 2 AMOUNT");
    CHECK(icon::longName(param::ofLfo(2, lfo::mode), "MODE", patch) == "LFO3 TRIG MODE");
    CHECK(icon::longName(param::resoBrightness, "BRT", patch) == "RESONATOR BRIGHTNESS");
    // Hors table : bus, pas d'un LFO, case d'effet (le nom de l'effet qu'elle porte).
    CHECK(icon::longName(icon::busFirst + bus::reverbTime, "REV", patch) == "REVERB TIME");
    CHECK(icon::longName(icon::stepFirst + lfo::lengthId(1), "LEN", patch) == "LFO2 STEPS");
    CHECK(icon::longName(icon::stepFirst + lfo::stepId(0, 11), "12", patch) == "LFO1 STEP 12");
    CHECK(icon::longName(param::ofFx(2, efx::value), "FX3", patch) == "FX3 EQ"); // l'effet de la chaine par defaut (slices 30 et 31)
    CHECK(icon::longName(param::ofFx(2, efx::value), "FX3", testing::bare(patch)) == "FX3 OFF");
}

TEST_CASE("valeur en clair : de 0 a 127 et de -64 a 63 sans unite, l'unite gardee sinon", "[icons][marks]")
{
    Patch patch = defaultPatch();
    set(patch, param::ampLevel) = 0.8f;
    CHECK(icon::valueText(param::ampLevel, patch) == "102"); // 0,8 x 127 = 101,6
    set(patch, param::ampSustain) = 1.0f;
    CHECK(icon::valueText(param::ampSustain, patch) == "127");
    set(patch, param::ofOp(0, op::pan)) = -1.0f;
    CHECK(icon::valueText(param::ofOp(0, op::pan), patch) == "-64");
    set(patch, param::ofOp(0, op::pan)) = 1.0f;
    CHECK(icon::valueText(param::ofOp(0, op::pan), patch) == "+63");
    set(patch, param::ofOp(0, op::pan)) = 0.0f;
    CHECK(icon::valueText(param::ofOp(0, op::pan), patch) == "+0");
    set(patch, param::ofOp(0, op::proc1Amount)) = 0.5f;
    CHECK(icon::label(param::ofOp(0, op::proc1Amount), patch) == "+32");
    // Plage de 0 a 0,9 : toute la plage de 0 a 127.
    set(patch, param::fxFlngFeedback) = 0.9f;
    CHECK(icon::valueText(param::fxFlngFeedback, patch) == "127");
    // Unites gardees : duree, Hz, demi-tons.
    set(patch, param::ampRelease) = 0.32f;
    CHECK(icon::valueText(param::ampRelease, patch) == "320MS");
    set(patch, param::ofFilter(0, flt::cutoff)) = 2500.0f;
    CHECK(icon::valueText(param::ofFilter(0, flt::cutoff), patch) == "2.5K");
    set(patch, param::resoPitch) = -7.0f;
    CHECK(icon::valueText(param::resoPitch, patch) == "-7.00");
    CHECK(icon::kindOf(param::resoPitch) == icon::Kind::level); // la regle graduee de TUNE
    // Case d'effet : de 0 a 127, de -64 a 63 pour un effet a deux sens.
    int filt = 0, lofi = 0;
    const ParamInfo& type = icon::infoOf(param::ofFx(0, efx::type));
    for (std::size_t k = 0; k < type.values.size(); ++k)
    {
        if (type.values[k] == "FILT")
            filt = static_cast<int>(k);
        if (type.values[k] == "LOFI")
            lofi = static_cast<int>(k);
    }
    REQUIRE(filt > 0);
    REQUIRE(lofi > 0);
    set(patch, param::ofFx(0, efx::type)) = static_cast<float>(lofi);
    set(patch, param::ofFx(0, efx::value)) = 0.5f;
    CHECK(icon::valueText(param::ofFx(0, efx::value), patch) == "64");
    set(patch, param::ofFx(0, efx::type)) = static_cast<float>(filt);
    set(patch, param::ofFx(0, efx::value)) = -0.5f;
    CHECK(icon::valueText(param::ofFx(0, efx::value), patch) == "-32");
    CHECK(icon::longName(param::ofFx(0, efx::value), "FX1", patch) == "FX1 FILT");
}

TEST_CASE("ordre des cases : un ecran = un objet, le niveau en derniere case", "[icons][pages]")
{
    const auto names = [](std::string_view module)
    {
        const icon::Page* page = icon::findPage(module);
        REQUIRE(page != nullptr);
        std::string all;
        for (std::size_t i = 0; i < 8; ++i)
            all += (i == 4 ? "/ " : "") + (page->names[i].empty() ? std::string("-") : std::string(page->names[i])) + " ";
        return all;
    };
    // Le tableau de la slice 14.B (ARBITRAGES.md), ligne par ligne.
    CHECK(names("OP1") == "TBL POS MRPH PHS / RAT DET PIT LVL ");
    CHECK(names("OP3ENV") == "ATK DEC SUS REL / - - PAN FLT2 ");
    CHECK(names("OP2MUT") == "MUT1 AMT1 - - / MUT2 AMT2 - - ");
    CHECK(names("AMP") == "ATK DEC SUS REL / - - VOL LVL ");
    CHECK(names("RESO") == "TYP PIT STRC BRT / DAMP POS - MIX ");
    // Pages de reglages des effets (slice 26.B), le tableau du cadrage ligne par ligne.
    CHECK(names("FX.FILT") == "RES - - - / - - - - ");
    CHECK(names("FX.COMB") == "NOTE FMAX - - / - - - - ");
    CHECK(names("FX.NOISE") == "TYP RES LOW HIGH / RISE - - LVL ");
    CHECK(names("FX.DIST") == "TYP BIAS - MIX / FLT SHP FREQ RES ");
    CHECK(names("FX.GATE") == "DIV OPEN EDGE - / - - - - ");
    CHECK(names("FX.DROP") == "MAX EDGE - - / - - - - ");
    CHECK(names("FX.FLNG") == "RATE FBK LONG SHRT / FHPF - - MIX ");
    CHECK(names("FX.LFO") == "RATE WAVE RCH - / - - - - ");
    // Delay, reverbe, chorus : les reglages qui existent, a leur place des Elektron (le reste en 26.E a 26.G).
    CHECK(names("FX.DLY") == "TIME X WID FDBK / HPF LPF REV VOL "); // slice 26.E : la page delay des Elektron
    CHECK(names("FX.REV") == "PRE DEC FREQ GAIN / HPF LPF - VOL "); // slice 26.F : la page reverbe des Elektron
    CHECK(names("FX.CHOR") == "DEP SPD HPF WID / DEL REV - VOL "); // slice 26.G : la page chorus des Elektron
    // FILTER1 en deux pages (slice 24) : la page 2 aux places du Digitone II
    // (DEL - - KEY.T / BASE WDTH BW.RT RSET), FILTER2 garde ses huit cases.
    // Slice 24.D : la page 2 case pour case, ROUT revenu en case 8 de la page 1.
    CHECK(names("FILTER1") == "CUT RES TYP ENV / MRPH DRV - ROUT ");
    CHECK(names("FILTER1B") == "DEL - - KEY / BASE WDTH BWRT RSET ");
    CHECK(names("FILTER2") == "CUT RES TYP ENV / MRPH DRV KEY ROUT ");
    CHECK(names("BUS") == "RISE DRV - - / - - - CEIL "); // slice 26.F : le coupe-bas commun est parti aux HPF du delay et de la reverbe
    // Un dessin large ne passe pas d'un ecran a l'autre, et ne couvre que des cases pleines.
    for (const icon::Page& page : icon::pages())
        for (const icon::Page::Group& group : page.groups)
        {
            INFO(page.module);
            CHECK((group.first < 4) == (group.first + group.count - 1 < 4));
            for (int k = 0; k < group.count; ++k)
                CHECK(page.ids[static_cast<std::size_t>(group.first + k)] >= 0);
        }
    // OPnMUT : un dessin de 2 cases par mutant ; le premier montre l'onde apres lui seul.
    const icon::Page* mut = icon::findPage("OP1MUT");
    REQUIRE(mut->groups.size() == 2);
    Patch patch = defaultPatch();
    set(patch, param::ofOp(0, op::proc2Type)) = 1.0f;
    set(patch, param::ofOp(0, op::proc2Amount)) = 0.8f;
    const Screen one = drawn(param::ofOp(0, op::proc1Type), patch);
    const Screen two = drawn(param::ofOp(0, op::proc2Type), patch);
    CHECK_FALSE(same(one, two));
    CHECK(same(one, drawn(param::ofOp(0, op::proc1Type), defaultPatch())));
}

TEST_CASE("filtre : TYP en pictogramme du type ; DRV, ENV, KEY et STRC ont leur dessin", "[icons][filter]")
{
    Patch patch = defaultPatch();
    const int type = param::ofFilter(0, flt::type);
    // Le pictogramme dit le type, pas le reglage : il ne bouge ni avec CUT ni avec RES.
    set(patch, type) = static_cast<float>(flt::ldr24);
    const Screen low = drawn(type, patch);
    set(patch, param::ofFilter(0, flt::cutoff)) = 200.0f;
    set(patch, param::ofFilter(0, flt::res)) = 0.9f;
    CHECK(same(low, drawn(type, patch)));
    CHECK_FALSE(same(drawn(param::ofFilter(0, flt::cutoff), patch), low));
    // Passe-bas, passe-haut, bande, 6 dB, peigne, voyelles : des pictogrammes differents.
    std::vector<Screen> seen{low};
    for (const int other : {flt::ms20hp, flt::bp3ler, flt::lp1pole, flt::lp8pole, flt::combPos, flt::vowel, flt::snh})
    {
        set(patch, type) = static_cast<float>(other);
        const Screen s = drawn(type, patch);
        INFO("type " << other);
        for (const Screen& before : seen)
            CHECK_FALSE(same(before, s));
        seen.push_back(s);
    }
    // Chaque dessin suit sa valeur et reste dans la zone.
    for (const int id : {param::ofFilter(0, flt::drive), param::ofFilter(0, flt::env), param::ofFilter(0, flt::key), static_cast<int>(param::resoStructure)})
    {
        INFO("reglage " << id);
        const ParamInfo& info = icon::infoOf(id);
        set(patch, id) = info.min + 0.2f * (info.max - info.min);
        const Screen a = drawn(id, patch);
        set(patch, id) = info.max;
        const Screen b = drawn(id, patch);
        CHECK_FALSE(same(a, b));
        CHECK(inZone(b) > 10);
        CHECK(litAll(b) == inZone(b));
    }
    // ENV : au-dessus du milieu en positif, dessous en negatif.
    const int env = param::ofFilter(0, flt::env);
    set(patch, env) = 1.0f;
    const Screen up = drawn(env, patch);
    set(patch, env) = -1.0f;
    const Screen down = drawn(env, patch);
    CHECK(lit(up, X, Y, icon::width, icon::height / 2 - 1) > lit(down, X, Y, icon::width, icon::height / 2 - 1));
}

TEST_CASE("route : une case ecrit la source, la destination et sa barre de profondeur ; libre, elle est vide", "[icons][route]")
{
    REQUIRE(icon::findPage("MOD1") != nullptr);
    REQUIRE(icon::findPage("MOD4") != nullptr);
    REQUIRE(icon::findPage("MOD1") == icon::findPage("MOD1 1-8"));
    REQUIRE(icon::findPage("MOD5") == nullptr);
    const icon::Page& page = *icon::findPage("MOD1");

    Patch patch = defaultPatch();
    setRoute(patch, 2, source::lfo2, param::ofFilter(0, flt::cutoff));
    const icon::RouteText text = icon::routeText(patch, 2);
    CHECK(text.source == "LFO2");
    CHECK(text.module == "FILTER1");
    CHECK(text.setting == "CUT");
    CHECK(icon::routeText(patch, 0).source.empty());
    CHECK(icon::longName(param::ofRoute(2), "3", patch) == "ROUTE 3");
    CHECK(icon::valueText(param::ofRoute(0), patch) == "FREE");

    // Noms des destinations hors page : macro, profondeur d'une autre route, hauteur de la voix.
    setRoute(patch, 3, source::opEnv1, param::ofMacro(4));
    CHECK(icon::routeText(patch, 3).source == "OP1.ENV");
    CHECK(icon::routeText(patch, 3).module == "MACRO");
    CHECK(icon::routeText(patch, 3).setting == "M5");
    setRoute(patch, 3, source::velocity, param::ofRoute(2));
    CHECK(icon::routeText(patch, 3).module == "ROUTE");
    CHECK(icon::routeText(patch, 3).setting == "R3");
    setRoute(patch, 3, source::key, param::voicePitch);
    CHECK(icon::routeText(patch, 3).module == "VOICE");
    CHECK(icon::routeText(patch, 3).setting == "PITCH");
    setRoute(patch, 3, source::none, -1);
    // Tout nom tient dans la largeur d'une vignette.
    for (const DestGroup& group : destGroups())
        for (const int id : group.ids)
        {
            setRoute(patch, 7, source::pressure, id);
            const icon::RouteText each = icon::routeText(patch, 7);
            CHECK(!each.setting.empty());
            CHECK(Screen::textWidth(each.module) <= icon::width);
            CHECK(Screen::textWidth(each.setting) <= icon::width);
        }
    setRoute(patch, 7, source::none, -1);

    const auto drawn = [&](float depth)
    {
        patch.params[static_cast<std::size_t>(param::ofRoute(2))] = depth;
        Screen left(Screen::maxWidth);
        Screen right(Screen::maxWidth);
        icon::drawPage(left, right, page, patch);
        return left;
    };
    const int caseX = 2 * icon::caseWidth + (icon::caseWidth - icon::width) / 2;
    const int barY = 18 + 3 * (Screen::glyphHeight + 1) + 1;
    const int middle = caseX + icon::width / 2;
    const auto bar = [&](const Screen& s, bool rightSide)
    {
        return lit(s, rightSide ? middle + 1 : caseX, barY, icon::width / 2, 1);
    };
    const Screen none = drawn(0.0f), up = drawn(0.5f), down = drawn(-0.5f), full = drawn(1.0f);
    // Les autres cases, routes libres, restent vides.
    CHECK(lit(up, 0, 18, 2 * icon::caseWidth, 46) == 0);
    CHECK(lit(up, 3 * icon::caseWidth, 18, icon::caseWidth, 46) == 0);
    // Trois lignes de texte au-dessus de la barre.
    CHECK(lit(up, caseX, 18, icon::width, Screen::glyphHeight) > 0);
    CHECK(lit(up, caseX, 18 + Screen::glyphHeight + 1, icon::width, Screen::glyphHeight) > 0);
    CHECK(lit(up, caseX, 18 + 2 * (Screen::glyphHeight + 1), icon::width, Screen::glyphHeight) > 0);
    // La barre part du milieu : a droite si positive, a gauche si negative.
    CHECK(bar(none, true) == 0);
    CHECK(bar(none, false) == 0);
    CHECK(bar(up, true) == 14);
    CHECK(bar(up, false) == 0);
    CHECK(bar(down, false) == 14);
    CHECK(bar(down, true) == 0);
    CHECK(bar(full, true) == 28);
    // Dessous : le rang de la route et la profondeur en clair.
    CHECK(lit(up, caseX, 18 + icon::nameY, icon::width, Screen::glyphHeight) > lit(none, caseX, 18 + icon::nameY, 8, Screen::glyphHeight));
}

TEST_CASE("reglages a choix : pilule d'interrupteur, mot sur une pilule ; titre de groupe sous l'enveloppe", "[icons][choice]")
{
    Patch patch = defaultPatch();
    // Les cinq reglages a choix court ; MODE d'un LFO garde son dessin Elektron.
    const int phase = param::ofOp(0, op::phase), morph = param::ofOp(0, op::morph);
    for (const int id : {phase, morph, static_cast<int>(param::fxDistFilter), static_cast<int>(param::fxDistShape), static_cast<int>(param::filterRouting)})
        REQUIRE(icon::kindOf(id) == icon::Kind::choice);
    REQUIRE(icon::kindOf(param::ofLfo(0, lfo::mode)) == icon::Kind::lfo);

    // PHS : la pilule, le bouton a droite sur RESET, a gauche sur FREE ; la valeur a cote du nom.
    const auto side = [&](float value, int from)
    {
        set(patch, phase) = value;
        return lit(drawn(phase, patch), X + from, Y, icon::width / 2, icon::height);
    };
    REQUIRE(side(0.0f, icon::width / 2) > side(0.0f, 0)); // RESET
    REQUIRE(side(1.0f, 0) > side(1.0f, icon::width / 2)); // FREE
    REQUIRE(icon::label(phase, patch) == "FREE");

    // Mot sur une pilule : le dessin change avec la valeur, rien a cote du nom,
    // la valeur revient a l'encodeur touche.
    for (const int id : {morph, static_cast<int>(param::fxDistFilter), static_cast<int>(param::fxDistShape), static_cast<int>(param::filterRouting)})
    {
        INFO(icon::infoOf(id).name);
        set(patch, id) = 0.0f;
        const Screen first = drawn(id, patch);
        set(patch, id) = 1.0f;
        const Screen second = drawn(id, patch);
        REQUIRE(inZone(first) > 0);
        REQUIRE(litAll(first) == inZone(first)); // rien hors de la zone
        REQUIRE_FALSE(same(first, second));
        REQUIRE(icon::label(id, patch).empty());
        REQUIRE(icon::valueText(id, patch) == icon::infoOf(id).values[1]);
    }

    // Titre de groupe : sous l'enveloppe, « ENV » entre deux traits, au milieu
    // de l'ecran ; les quatre noms reviennent a l'encodeur touche.
    const icon::Page& amp = *icon::findPage("AMP");
    REQUIRE(amp.groups[0].title == "ENV");
    REQUIRE(icon::findPage("OP2ENV")->groups[0].title == "ENV");
    REQUIRE(icon::findPage("ENV3")->groups[0].title == "ENV");
    REQUIRE(icon::findPage("FILTER1")->groups[0].title.empty());
    const int y0 = 18, lineY = y0 + icon::nameY + Screen::glyphHeight / 2;
    Screen left(Screen::maxWidth), right(Screen::maxWidth);
    icon::drawPage(left, right, amp, patch);
    REQUIRE(lit(left, 10, lineY, 80, 1) == 80);                       // le trait de gauche, d'un seul tenant
    REQUIRE(lit(left, 4 * icon::caseWidth - 90, lineY, 80, 1) == 80); // celui de droite
    REQUIRE(lit(left, 10, y0 + icon::nameY, 80, Screen::glyphHeight) == 80); // plus de nom sous les cases
    REQUIRE(lit(left, 2 * icon::caseWidth - 12, y0 + icon::nameY, 24, Screen::glyphHeight) > 24); // le titre
    Screen touchedLeft(Screen::maxWidth), touchedRight(Screen::maxWidth);
    icon::Marks marks;
    marks.touched = 3;
    icon::drawPage(touchedLeft, touchedRight, amp, patch, nullptr, marks);
    REQUIRE(lit(touchedLeft, 10, lineY, 80, 1) < 80);                                  // le trait a laisse la place
    REQUIRE(lit(touchedLeft, 3, y0 + icon::nameY, 20, Screen::glyphHeight) > 0);       // ATK
    REQUIRE(lit(touchedLeft, 3 * icon::caseWidth + 3, y0 + icon::nameY, 30, Screen::glyphHeight) > 0); // la valeur de REL
}

TEST_CASE("valeurs chiffrees : les 8 valeurs en gros a la place des dessins, le nom dessous", "[icons][marks][values]")
{
    Patch patch = defaultPatch();
    const icon::Page& amp = *icon::findPage("AMP");
    const int y0 = 18;
    Screen drawnLeft(Screen::maxWidth), drawnRight(Screen::maxWidth);
    icon::drawPage(drawnLeft, drawnRight, amp, patch);
    icon::Marks marks;
    marks.values = true;
    Screen left(Screen::maxWidth), right(Screen::maxWidth);
    icon::drawPage(left, right, amp, patch, nullptr, marks);
    // Plus de trace large : rien ne passe d'une case a l'autre, chaque case a sa valeur et son nom.
    for (int c = 1; c < 4; ++c)
        REQUIRE(lit(left, c * icon::caseWidth - 3, y0, 6, icon::caseHeight) == 0);
    for (int c = 0; c < 4; ++c)
    {
        REQUIRE(lit(left, c * icon::caseWidth + 3, y0, icon::width, icon::height) > 0);
        REQUIRE(lit(left, c * icon::caseWidth + 3, y0 + icon::nameY, icon::width, Screen::glyphHeight) > 0);
    }
    REQUIRE_FALSE(same(left, drawnLeft));
    // A droite : deux cases vides, VOL, puis LVL en chiffres, sans fader.
    REQUIRE(lit(right, 0, y0, 2 * icon::caseWidth, icon::caseHeight) == 0);
    REQUIRE(lit(right, 3 * icon::caseWidth + 3, y0, icon::width, icon::height) > 0);
    REQUIRE(lit(right, 3 * icon::caseWidth + 3, y0, icon::width, icon::height) < lit(drawnRight, 3 * icon::caseWidth + 3, y0, icon::width, icon::height));
}

TEST_CASE("page PERF : les macros des deux parties, une case par macro routee", "[icons][perf]")
{
    // ARBITRAGES.md, slice 23.
    Patch first = defaultPatch();
    first.name = "un";
    setRoute(first, 0, source::macro1, param::ofFilter(0, flt::cutoff));
    setRoute(first, 1, source::macro4, param::ofFilter(0, flt::res));
    first.params[param::ofMacro(0)] = 0.5f;
    CHECK(icon::macroRouted(first, 0));
    CHECK_FALSE(icon::macroRouted(first, 1));
    CHECK(icon::macroRouted(first, 3));

    Screen left(Screen::maxWidth), right(Screen::maxWidth);
    icon::drawPerf(left, right, &first, nullptr);
    const int under = 12; // sous la ligne des zones
    // Ligne du haut : une zone par bouton d'ecran, sur les deux ecrans.
    for (int c = 0; c < 4; ++c)
    {
        CHECK(lit(left, c * icon::caseWidth, 0, icon::caseWidth, 9) > 0);
        CHECK(lit(right, c * icon::caseWidth, 0, icon::caseWidth, 9) > 0);
    }
    // Partie 1 : macros 1 et 4 dessinees, 2 et 3 sans route, donc vides.
    CHECK(lit(left, 0, 24, icon::caseWidth, 40) > 0);
    CHECK(lit(left, icon::caseWidth, 24, 2 * icon::caseWidth, 40) == 0);
    CHECK(lit(left, 3 * icon::caseWidth, 24, icon::caseWidth, 40) > 0);
    // Partie 2 eteinte : rien sous la ligne des zones.
    CHECK(lit(right, 0, under, Screen::maxWidth, Screen::height - under) == 0);

    // La barre suit la valeur.
    Screen more(Screen::maxWidth), other(Screen::maxWidth);
    first.params[param::ofMacro(0)] = 1.0f;
    icon::drawPerf(more, other, &first, &first);
    CHECK(lit(more, 0, 24, icon::caseWidth, 9) > lit(left, 0, 24, icon::caseWidth, 9));
    CHECK(lit(other, 0, under, Screen::maxWidth, Screen::height - under) > 0);
}

// --- Slice 24 : page 2 de FILTER1, pied / largeur ---------------------------

TEST_CASE("FILTER1B : BASE et WDTH sous un seul dessin, le trapeze suit les deux reglages", "[icons][wide]")
{
    const icon::Page* page = icon::findPage("FILTER1B");
    REQUIRE(page != nullptr);
    REQUIRE(page->groups.size() == 1);
    CHECK(page->groups[0].first == 4);
    CHECK(page->groups[0].count == 2);
    CHECK(page->ids[4] == param::filterBase);
    CHECK(page->ids[5] == param::filterWidth);
    CHECK(icon::longName(param::filterBase, "BASE", defaultPatch()) == "FILTER BASE");
    CHECK(icon::valueText(param::filterWidth, defaultPatch()) == "127");

    const auto drawn = [page](float base, float width)
    {
        Patch patch = defaultPatch();
        set(patch, param::filterBase) = base;
        set(patch, param::filterWidth) = width;
        Screen left(Screen::maxWidth), right(Screen::maxWidth);
        icon::drawPage(left, right, *page, patch);
        return right;
    };
    const Screen open = drawn(0.0f, 1.0f), raised = drawn(0.5f, 1.0f), narrow = drawn(0.5f, 0.1f);
    REQUIRE(!same(open, raised));
    REQUIRE(!same(raised, narrow));
    // Le dessin traverse la limite des cases 5 et 6 (ecran de droite, cases 1 et 2).
    const int y0 = 18;
    CHECK(lit(open, icon::caseWidth - 3, y0, 6, icon::height) > 0);
}

TEST_CASE("FILTER1B : DEL, BWRT et RSET ont leur dessin, qui suit la valeur", "[icons]")
{
    const icon::Page* page = icon::findPage("FILTER1B");
    REQUIRE(page != nullptr);
    CHECK(page->ids[0] == param::env1Delay);
    CHECK(page->ids[6] == param::filterBw);
    CHECK(page->ids[7] == param::env1Reset);
    CHECK(icon::kindOf(param::env1Reset) == icon::Kind::choice);
    CHECK(icon::kindOf(param::filterBw) == icon::Kind::choice);
    CHECK(icon::valueText(param::filterBw, defaultPatch()) == "PRE");
    CHECK(icon::valueText(param::env1Reset, defaultPatch()) == "OFF");
    for (const int id : {static_cast<int>(param::env1Delay), static_cast<int>(param::filterBw), static_cast<int>(param::env1Reset)})
    {
        INFO(paramTable()[static_cast<std::size_t>(id)].name);
        Patch low = defaultPatch(), high = defaultPatch();
        set(high, id) = paramTable()[static_cast<std::size_t>(id)].max;
        Screen a(icon::width), b(icon::width);
        icon::draw(a, 0, 0, id, low);
        icon::draw(b, 0, 0, id, high);
        CHECK(lit(a, 0, 0, icon::width, icon::height) > 0);
        CHECK(!same(a, b));
    }
}

TEST_CASE("pages de reglages : chaque reglage d'effet hors case a sa case, chaque effet reglable sa page", "[icons][fx]")
{
    // Tout fx.* hors des 8 cases est sur une page FX.* (slice 26.B).
    for (int id = 0; id < param::count; ++id)
    {
        if (!param::isFxSetting(id))
            continue;
        INFO(paramTable()[static_cast<std::size_t>(id)].name);
        bool found = false;
        for (const icon::Page& page : icon::pages())
            if (page.module.rfind("FX.", 0) == 0)
                found = found || std::find(page.ids.begin(), page.ids.end(), id) != page.ids.end();
        const auto& clip = icon::clipPage(0).ids; // FX.CLIP est hors de pages() : une page par case (slice 31.A)
        found = found || std::find(clip.begin(), clip.end(), id) != clip.end();
        CHECK(found);
    }
    for (int type = efx::off; type < efx::typeCount; ++type)
    {
        const bool none = type == efx::off || type == efx::kill || type == efx::lofi || type == efx::gain;
        CHECK((icon::effectPage(type) == nullptr) == none);
    }
    // Le menu d'un patch : l'ordre des cases, puis BUS.
    // Chaine par defaut (slices 30 et 31) : DIST LOFI EQ CLIP CHOR DLY REV GAIN, dont LOFI et GAIN sans page.
    CHECK(icon::effectPages(defaultPatch()).size() == 7);
    CHECK(icon::effectPages(defaultPatch()).front()->module == "FX.DIST");
    Patch patch = testing::bare(defaultPatch());
    CHECK(icon::effectPages(patch).size() == 1);
    set(patch, param::ofFx(1, efx::type)) = static_cast<float>(efx::rev);
    set(patch, param::ofFx(5, efx::type)) = static_cast<float>(efx::gate);
    set(patch, param::ofFx(6, efx::type)) = static_cast<float>(efx::kill);
    const auto menu = icon::effectPages(patch);
    REQUIRE(menu.size() == 3);
    CHECK(menu[0]->module == "FX.REV");
    CHECK(menu[1]->module == "FX.GATE");
    CHECK(menu[2]->module == "BUS");
}

TEST_CASE("pages de reglages : pictogrammes du Digitone et valeurs en clair", "[icons][fx]")
{
    Patch patch = testing::bare(defaultPatch());
    // Chaque case pleine d'une page de reglages se dessine, et son dessin suit la valeur.
    for (const icon::Page& page : icon::pages())
    {
        if (page.module.rfind("FX.", 0) != 0)
            continue;
        for (const int id : page.ids)
        {
            if (id < 0 || id == param::fxDistFreq) // FREQ n'a de dessin qu'en large, avec RES
                continue;
            INFO(page.module << " " << icon::infoOf(id).name);
            const ParamInfo& info = icon::infoOf(id);
            Patch low = patch, high = patch;
            low.bus = defaultBus();
            high.bus = defaultBus();
            const auto put = [id](Patch& p, float v) {
                if (icon::isBus(id))
                    (*p.bus)[static_cast<std::size_t>(id - icon::busFirst)] = v;
                else
                    p.params[static_cast<std::size_t>(id)] = v;
            };
            put(low, info.min);
            put(high, info.max);
            Screen a, b;
            icon::draw(a, X, Y, id, low);
            icon::draw(b, X, Y, id, high);
            CHECK(inZone(a) > 0);
            bool differs = false;
            for (int j = 0; j < icon::height && !differs; ++j)
                for (int i = 0; i < icon::width && !differs; ++i)
                    differs = at(a, i, j) != at(b, i, j);
            CHECK(differs);
        }
    }
    // L'unite reelle quand elle parle ; un cran cale sur la clock dans son cadre, sans valeur a cote.
    set(patch, param::fxCombNote) = 10.0f;
    CHECK(icon::valueText(param::fxCombNote, patch) == "A#2");
    CHECK(icon::valueText(param::fxNoiseLow, patch) == "200");
    CHECK(icon::valueText(param::fxNoiseHigh, patch) == "12.0K");
    CHECK(icon::valueText(param::fxNoiseRise, patch) == "18DB");
    CHECK(icon::valueText(param::fxGateEdge, patch) == "1.5MS");
    CHECK(icon::valueText(icon::busFirst + bus::chorusSpeed, patch) == "0.60HZ"); // slice 26.G : la vitesse du chorus est au bus
    CHECK(icon::valueText(icon::busFirst + bus::chorusDepth, patch) == "4.0MS");
    CHECK(icon::kindOf(icon::busFirst + bus::chorusSpeed) == icon::Kind::effect);
    CHECK(icon::label(param::fxGateDiv, patch).empty());
    CHECK(icon::valueText(param::fxGateDiv, patch) == "3/16");
    CHECK(icon::valueText(param::fxLfoReach, patch) == "64"); // 0,5 de 0 a 127
    CHECK(icon::kindOf(param::fxDistType) == icon::Kind::effect);
    CHECK(icon::kindOf(icon::busFirst + bus::delayFeedback) == icon::Kind::level);
}

TEST_CASE("route vers un reglage de page d'effet : l'effet pour module", "[icons][fx][routes]")
{
    // Slice 26.C : RES existe sur trois pages, le module dit laquelle.
    Patch patch = defaultPatch();
    patch.routes[0] = {source::macro1, param::fxNoiseRes};
    patch.routes[1] = {source::lfo1, param::fxDistFreq};
    patch.routes[2] = {source::macro3, param::fxDistBias}; // slice 26.G : la vitesse du chorus, au bus, n'est plus une destination
    patch.routes[3] = {source::macro2, param::ofFx(2, efx::value)};
    CHECK(icon::routeText(patch, 0).module == "NOISE");
    CHECK(icon::routeText(patch, 0).setting == "RES");
    CHECK(icon::routeText(patch, 1).module == "DIST");
    CHECK(icon::routeText(patch, 1).setting == "FREQ");
    CHECK(icon::routeText(patch, 2).module == "DIST");
    CHECK(icon::routeText(patch, 2).setting == "BIAS");
    CHECK(icon::routeText(patch, 3).module == "FX"); // une case reste dans le module FX
}

TEST_CASE("page PERF : la valeur jouee d'une macro l'emporte sur celle du patch (slice 29)", "[icons][perf][cc]")
{
    Patch patch = defaultPatch();
    setRoute(patch, 0, source::macro1, param::ofFilter(0, flt::cutoff));
    patch.params[param::ofMacro(0)] = 0.0f;
    Screen base(Screen::maxWidth), other(Screen::maxWidth);
    icon::drawPerf(base, other, &patch, nullptr);
    icon::PerfValues heard{};
    Screen same(Screen::maxWidth), moved(Screen::maxWidth);
    icon::drawPerf(same, other, &patch, nullptr, &heard);
    CHECK(lit(same, 0, 24, icon::caseWidth, 9) == lit(base, 0, 24, icon::caseWidth, 9));
    heard[0][0] = 1.0f; // un CC a ouvert la macro, le patch dit toujours 0
    icon::drawPerf(moved, other, &patch, nullptr, &heard);
    CHECK(lit(moved, 0, 24, icon::caseWidth, 9) > lit(base, 0, 24, icon::caseWidth, 9));
}

TEST_CASE("page FX.CLIP : THR double le seuil de la case qui porte CLIP", "[icons][fx][clip]")
{
    // Chaine d'usine : CLIP en case 4. La page suit la case du patch.
    const auto pageOf = [](const Patch& patch) -> const icon::Page*
    {
        for (const icon::Page* page : icon::effectPages(patch))
            if (page->module == "FX.CLIP")
                return page;
        return nullptr;
    };
    const icon::Page* stock = pageOf(defaultPatch());
    REQUIRE(stock != nullptr);
    CHECK(stock->ids[0] == param::ofFx(3, efx::value));
    CHECK(stock->names[0] == "THR");
    CHECK(stock->ids[7] == param::fxClipGain);
    const Patch moved = parsePatch(R"({"params": {"fx2.type": "CLIP", "fx2.value": 0.5}})");
    REQUIRE(pageOf(moved) != nullptr);
    CHECK(pageOf(moved)->ids[0] == param::ofFx(1, efx::value));
    // La case ecrit son seuil en dBFS : 0,5 x -24 = -12 dB.
    CHECK(icon::valueText(param::ofFx(1, efx::value), moved) == "-12.0DB");
    CHECK(icon::effectPage(efx::eq)->module == "FX.EQ");
}

TEST_CASE("page LFO : DEST et DEP se lisent sur la route principale, la liste des cibles a l'encodeur touche (slice 32)", "[icons][lfo][routes]")
{
    const icon::Page* page = icon::findPage("LFO2");
    REQUIRE(page != nullptr);
    CHECK(page->ids[3] == icon::lfoDestFirst + 1);
    CHECK(page->ids[7] == icon::lfoDepthFirst + 1);
    Patch patch = defaultPatch();
    CHECK(icon::valueOf(patch, icon::lfoDestFirst + 1) == -1.0f);
    CHECK(icon::valueOf(patch, icon::lfoDepthFirst + 1) == 0.0f);
    CHECK(icon::valueText(icon::lfoDepthFirst + 1, patch) == "---");

    // Deux routes du LFO 2 : la premiere fait foi.
    setRoute(patch, 5, source::lfo2, param::ofFilter(0, flt::cutoff));
    patch.params[static_cast<std::size_t>(param::ofRoute(5))] = 0.5f;
    setRoute(patch, 9, source::lfo2, param::ampLevel);
    CHECK(icon::mainRoute(patch, 1) == 5);
    CHECK(icon::lfoRoutes(patch, 1) == 2);
    CHECK(icon::mainRoute(patch, 0) == -1);
    CHECK(icon::valueOf(patch, icon::lfoDestFirst + 1) == static_cast<float>(param::ofFilter(0, flt::cutoff)));
    CHECK(icon::valueOf(patch, icon::lfoDepthFirst + 1) == 0.5f);
    const icon::RouteText text = icon::routeText(patch, 5);
    CHECK(icon::valueText(icon::lfoDestFirst + 1, patch) == text.module + " " + text.setting);
    CHECK(icon::valueText(icon::lfoDepthFirst + 1, patch) == "+32");
    CHECK(icon::destText(patch, param::ofFilter(0, flt::cutoff)).setting == text.setting);

    // La cible n'est jamais la profondeur de la route elle-meme.
    for (const auto& ids : icon::offeredDests(patch, 5))
        CHECK(std::find(ids.begin(), ids.end(), param::ofRoute(5)) == ids.end());

    // Encodeur de DEST touche : la liste prend la place des trois premieres cases de l'ecran gauche.
    Screen left(Screen::maxWidth), right(Screen::maxWidth), listLeft(Screen::maxWidth), listRight(Screen::maxWidth);
    icon::drawPage(left, right, *page, patch);
    icon::Marks marks;
    marks.touched = 3;
    icon::drawPage(listLeft, listRight, *page, patch, nullptr, marks);
    const int rows = Screen::height - 18;
    CHECK(lit(listLeft, 0, 18, 3 * icon::caseWidth, rows) != lit(left, 0, 18, 3 * icon::caseWidth, rows));
    CHECK(lit(listLeft, 0, 18 + 2 * 9 - 1, 3 * icon::caseWidth - 4, 9) > (3 * icon::caseWidth - 4) * 9 / 2); // la ligne du milieu en video inverse
    // Sans route, pas de liste.
    const icon::Page* first = icon::findPage("LFO1");
    Screen a(Screen::maxWidth), b(Screen::maxWidth), c(Screen::maxWidth), d(Screen::maxWidth);
    icon::drawPage(a, b, *first, patch);
    icon::drawPage(c, d, *first, patch, nullptr, marks);
    CHECK(lit(c, 0, 18, 3 * icon::caseWidth, rows) == lit(a, 0, 18, 3 * icon::caseWidth, rows));
}
