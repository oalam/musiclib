#include "engine/Synth.h"
#include "engine/Voice.h"

#include "Helpers.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "stmlib/utils/random.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

using Catch::Approx;
using namespace misstables;

namespace
{
    // La source Plaits seule : les operateurs ne sortent pas.
    Patch sourceOnly(src::Model model)
    {
        Patch p = defaultPatch();
        p.matrices.slots[0].state.out = {0.0f, 0.0f, 0.0f, 0.0f};
        p.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(model);
        // Une machine part de ses defauts, comme a la lecture d'un patch qui ne cite que le modele.
        if (const BlockInfo* info = sourceInfo(model); info != nullptr && info->machine())
            for (int c = 0; c < numSourceCases; ++c)
                p.params[static_cast<std::size_t>(param::ofSourceCase(c))] = srccase::def(info, c);
        return p;
    }
}

TEST_CASE("source OFF : le son ne change pas")
{
    Synth plain;
    Synth off;
    Patch p = defaultPatch();
    p.params[static_cast<std::size_t>(param::srcLevel)] = 1.0f; // sans effet tant que le modele est OFF
    off.loadPatch(p);
    plain.noteOn(57, 1.0f);
    off.noteOn(57, 1.0f);
    CHECK(testing::run(plain, 50) == testing::run(off, 50));
}

TEST_CASE("chaque modele de la source sonne, reste fini, a tous les surechantillonnages")
{
    for (const int os : {1, 2, 4})
        for (int m = src::kick; m < src::modelCount; ++m)
        {
            Synth synth(os);
            synth.loadPatch(sourceOnly(static_cast<src::Model>(m)));
            synth.noteOn(48, 1.0f);
            const auto x = testing::run(synth, 150);
            INFO("modele " << m << ", x" << os);
            CHECK(testing::rms(x) > 0.001f);
            for (const float s : x)
                REQUIRE(std::isfinite(s));
        }
}

TEST_CASE("source.level a 0 se tait, et le niveau suit la valeur")
{
    const auto level = [](float value) {
        Synth synth;
        Patch p = sourceOnly(src::swarm);
        p.params[static_cast<std::size_t>(param::srcLevel)] = value;
        synth.loadPatch(p);
        synth.noteOn(48, 1.0f);
        return testing::rms(testing::run(synth, 300), 4800);
    };
    CHECK(level(0.0f) == 0.0f);
    CHECK(level(0.4f) == Approx(0.5f * level(0.8f)).epsilon(0.2)); // essaim tire au hasard : deux rendus different
}

TEST_CASE("la source suit la note, et passe par le filtre 1")
{
    // NOISE : bruit filtre accorde sur la note ; une octave plus haut, plus d'aigu.
    const auto bright = [](int note, float cutoff) {
        Synth synth;
        Patch p = sourceOnly(src::swarm);
        if (cutoff > 0.0f)
        {
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::type))] = static_cast<float>(flt::ldr24);
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::cutoff))] = cutoff;
        }
        synth.loadPatch(p);
        synth.noteOn(note, 1.0f);
        const auto x = testing::run(synth, 300);
        double d = 0.0;
        for (std::size_t i = 4801; i < x.size(); ++i)
            d += std::abs(static_cast<double>(x[i] - x[i - 1]));
        return static_cast<float>(d) / testing::rms(x, 4800); // pente moyenne : mesure de l'aigu
    };
    CHECK(bright(72, 0.0f) > 1.3f * bright(48, 0.0f));
    CHECK(bright(48, 200.0f) < 0.5f * bright(48, 0.0f));
}

TEST_CASE("une percussion de la source frappe a chaque note")
{
    Synth synth;
    synth.loadPatch(sourceOnly(src::kick));
    synth.noteOn(36, 1.0f);
    const float first = testing::rms(testing::run(synth, 40));
    testing::run(synth, 1500); // 2 s : la frappe est eteinte
    const float quiet = testing::rms(testing::run(synth, 40));
    synth.noteOff(36);
    testing::run(synth, 200);
    synth.noteOn(36, 1.0f);
    const float second = testing::rms(testing::run(synth, 40));
    CHECK(first > 0.01f);
    CHECK(quiet < 0.1f * first);
    CHECK(second == Approx(first).epsilon(0.2));
}

TEST_CASE("FM6 : chaque note frappe, les trois banques different")
{
    const auto strike = [](src::Model model, float patch) {
        Synth synth;
        Patch p = sourceOnly(model);
        p.params[static_cast<std::size_t>(param::srcHarmonics)] = patch;
        synth.loadPatch(p);
        synth.noteOn(48, 1.0f);
        auto x = testing::run(synth, 60);
        synth.noteOff(48);
        testing::run(synth, 200);
        synth.noteOn(48, 1.0f);
        const auto y = testing::run(synth, 60);
        x.insert(x.end(), y.begin(), y.end());
        return x;
    };
    const auto a = strike(src::fm6a, 0.0f);
    const std::vector<float> first(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(a.size() / 2));
    const std::vector<float> second(a.begin() + static_cast<std::ptrdiff_t>(a.size() / 2), a.end());
    CHECK(testing::rms(first) > 0.01f);
    CHECK(testing::rms(second) == Approx(testing::rms(first)).epsilon(0.3));
    CHECK(a != strike(src::fm6b, 0.0f));
    CHECK(a != strike(src::fm6c, 0.0f));
    CHECK(a != strike(src::fm6a, 1.0f)); // source.harmonics choisit le patch
}

TEST_CASE("CHIPTUNE tient son accord sans frappe, STRING s'eteint seule")
{
    const auto tail = [](src::Model model) {
        Synth synth;
        Patch p = sourceOnly(model);
        p.params[static_cast<std::size_t>(param::srcMorph)] = 0.2f;
        synth.loadPatch(p);
        synth.noteOn(60, 1.0f);
        const float head = testing::rms(testing::run(synth, 40));
        testing::run(synth, 3000); // 4 s
        return testing::rms(testing::run(synth, 40)) / head;
    };
    CHECK(tail(src::chiptune) > 0.5f);
    CHECK(tail(src::pluckedString) < 0.1f);
}

TEST_CASE("table des sources : source.model en tire ses valeurs, dans l'ordre de l'enumeration")
{
    const auto& table = sourceTable();
    REQUIRE(static_cast<int>(table.size()) == src::modelCount - 1);
    const ParamInfo& model = paramTable()[static_cast<std::size_t>(param::srcModel)];
    CHECK(model.max == static_cast<float>(table.size()));
    REQUIRE(model.values.size() == table.size() + 1);
    CHECK(model.values[0] == "OFF");
    const char* names[]{"KICK", "SNARE", "HAT", "GRAIN", "SWARM", "SPEECH", "NOISE", "PARTICLE",
                         "CHORD", "ADDITIVE", "STRING", "MODAL", "FM6 A", "FM6 B", "FM6 C", "CHIPTUNE", "STRING MACHINE", "SWARMER", "FM DRUM"};
    for (int m = src::kick; m < src::modelCount; ++m)
    {
        CHECK(table[static_cast<std::size_t>(m - 1)].info.name == names[m - 1]);
        CHECK(model.values[static_cast<std::size_t>(m)] == names[m - 1]);
    }
}

TEST_CASE("libelles de la source : un par reglage du modele en service, rien ailleurs")
{
    CHECK(blockLabel(param::srcHarmonics, src::kick) == "ATTACK");
    CHECK(blockLabel(param::srcMorph, src::kick) == "DECAY");
    CHECK(blockLabel(param::srcTimbre, src::swarm) == "DENSITY");
    CHECK(blockLabel(param::srcAux, src::particle) == "RAW");
    for (int m = src::kick; m <= src::stringMachine; ++m) // les modeles de Plaits
        for (int id = param::srcHarmonics; id <= param::srcAux; ++id)
        {
            // FM6 : les deux sorties sont les memes, source.aux ne sert pas.
            const bool unused = id == param::srcAux && m >= src::fm6a && m <= src::fm6c;
            CHECK(blockLabel(id, m).empty() == unused);
        }
    CHECK(blockLabel(param::srcHarmonics, src::chord) == "CHORD");
    CHECK(blockLabel(param::srcMorph, src::pluckedString) == "DECAY");
    CHECK(blockLabel(param::srcHarmonics, src::fm6b) == "PATCH");
    CHECK(blockLabel(param::srcAux, src::chiptune) == "BASS");
    CHECK(blockLabel(param::srcHarmonics, src::off).empty());
    CHECK(blockLabel(param::srcHarmonics, src::modelCount).empty());
    CHECK(blockLabel(param::srcPitch, src::kick).empty()); // commun a tous les modeles
    CHECK(blockLabel(param::ampLevel, src::kick).empty());
}

TEST_CASE("source : le modele choisi en jeu (setParam) s'entend, note tenue ou note suivante")
{
    for (int m = src::kick; m < src::modelCount; ++m)
    {
        Synth plain;
        Synth edited;
        plain.noteOn(57, 1.0f);
        edited.noteOn(57, 1.0f);
        testing::run(plain, 20);
        testing::run(edited, 20);
        edited.setParam(param::srcModel, static_cast<float>(m));
        // Une machine arrive avec ses defauts (geste MDL de la facade).
        if (const BlockInfo* info = sourceInfo(m); info->machine())
            for (int c = 0; c < numSourceCases; ++c)
                edited.setParam(param::ofSourceCase(c), srccase::def(info, c));
        INFO("modele " << m);
        CHECK(testing::run(plain, 60) != testing::run(edited, 60));
        plain.noteOff(57);
        edited.noteOff(57);
        testing::run(plain, 200);
        testing::run(edited, 200);
        plain.noteOn(50, 1.0f);
        edited.noteOn(50, 1.0f);
        CHECK(testing::run(plain, 60) != testing::run(edited, 60));
    }
}

namespace
{
    // Empreinte d'un rendu : FNV-1a sur les bits de chaque echantillon.
    std::uint64_t fingerprint(const std::vector<float>& x)
    {
        std::uint64_t h = 1469598103934665603ull;
        for (const float s : x)
        {
            std::uint32_t bits = 0;
            std::memcpy(&bits, &s, sizeof bits);
            for (int b = 0; b < 4; ++b)
            {
                h ^= (bits >> (8 * b)) & 0xffu;
                h *= 1099511628211ull;
            }
        }
        return h;
    }

    // Deux notes d'un modele, reglages hors de leurs defauts, fondu des deux
    // sorties compris. Le tirage au hasard de Plaits, commun au processus,
    // repart de la meme graine : l'empreinte ne depend pas des essais d'avant.
    std::uint64_t modelFingerprint(int model, int os)
    {
        stmlib::Random::Seed(0x13a13au);
        Synth synth(os);
        Patch p = sourceOnly(static_cast<src::Model>(model));
        p.params[static_cast<std::size_t>(param::srcHarmonics)] = 0.4f;
        p.params[static_cast<std::size_t>(param::srcTimbre)] = 0.6f;
        p.params[static_cast<std::size_t>(param::srcMorph)] = 0.3f;
        p.params[static_cast<std::size_t>(param::srcAux)] = 0.25f;
        p.params[static_cast<std::size_t>(param::srcPitch)] = 3.0f;
        synth.loadPatch(p);
        synth.noteOn(48, 0.9f);
        auto x = testing::run(synth, 60);
        synth.noteOff(48);
        const auto tail = testing::run(synth, 20);
        synth.noteOn(55, 0.6f);
        const auto next = testing::run(synth, 40);
        x.insert(x.end(), tail.begin(), tail.end());
        x.insert(x.end(), next.begin(), next.end());
        return fingerprint(x);
    }
}

// Rendus de reference des 17 modeles de Plaits (ARBITRAGES.md, slice 13.A,
// point 10), pris avant la prise a machines : elle ne doit pas changer un
// echantillon. Empreintes relevees sur Mac (arm64, clang) ; sur une autre
// cible, un ecart de dernier bit de la bibliotheque mathematique les
// changerait sans que le son change : les y relever de nouveau.
TEST_CASE("modeles de Plaits : rendus de reference identiques a l'echantillon")
{
    // Par modele, dans l'ordre de la table : sans surechantillonnage, puis en x2.
    const std::uint64_t reference[][2]{
            {0xbb23959614fef630ull, 0xf5819ad08ef6b815ull},
            {0x7f20883862c72a1full, 0x695b29de2cae3501ull},
            {0x34b28469d2d350aeull, 0xa5851f585085dde5ull},
            {0xd9aa30a7e3068928ull, 0x01b822a18196905full},
            {0x908a23bd4aa15f2cull, 0xa1d54c2430674949ull},
            {0xfb1b884153832f4full, 0xb048c24ec0962c00ull},
            {0xfdd4eefe1fb84bd6ull, 0x1e453ba1855c2981ull},
            {0x8e8d72f722c30afaull, 0x8601abe798d72c13ull},
            {0x7e66a1ac6dcba2d2ull, 0x8822eef6385f1398ull},
            {0xa121fd873d187d56ull, 0x5272064428a12abbull},
            {0xcd60a4ee2e992006ull, 0xaafefb52f224602dull},
            {0x8758d79b641c7f2aull, 0x00c476c95a5f86e5ull},
            {0x3b5c5f8a1eca0ab6ull, 0x6818b971d01dc65eull},
            {0xccd57e056b338c6dull, 0xba2a81f2e1289faaull},
            {0x2b22b02b8abb7295ull, 0x43c636c0a29dc552ull},
            {0x57750067a6081f29ull, 0x6d6c30f6b4f6e61full},
            {0x00d54ee47bffb2e8ull, 0x66b59908a936c79bull},
    };
    for (int m = src::kick; m <= src::stringMachine; ++m)
    {
        INFO("modele " << m);
        CHECK(modelFingerprint(m, 1) == reference[m - 1][0]);
        CHECK(modelFingerprint(m, 2) == reference[m - 1][1]);
    }
}

namespace
{
    // Machine d'essai : note ce qu'elle recoit, sort 0,5 en principale et 1 en
    // auxiliaire.
    struct Seen
    {
        int renders = 0;
        int strikes = 0;
        bool gate = false;
        std::array<float, numSourceCases> cases{};
    };
    Seen seen;

    class Probe final : public SourceModel
    {
    public:
        void reset() override {}
        void render(const Frame& frame, float* out, float* aux, int n) override
        {
            ++seen.renders;
            seen.strikes += frame.strike ? 1 : 0;
            seen.gate = frame.gate;
            std::copy_n(frame.cases, numSourceCases, seen.cases.begin());
            std::fill_n(out, n, 0.5f);
            std::fill_n(aux, n, 1.0f);
        }
        static std::unique_ptr<SourceModel> make() { return std::make_unique<Probe>(); }
    };

    BlockInfo probeMachine()
    {
        return {"PROBE", {}, {{"swrm", "SWRM", "Swarm Waveform", 0.0f, 127.0f, 0.63f, 0, 1, 1},
                              {"det", "DET", "Swarm Detune", 0.0f, 127.0f, 0.5f, 0, 1, 2},
                              {"moct", "M.OCT", "Main Octave", 0.0f, -2.0f, 0.0f, 3, 1, 4}}};
    }

    // Un bloc de la voix 0 a travers une banque de sources, cote gauche.
    std::vector<float> throughSources(Sources& sources, std::array<VoiceBus, numVoices>& buses, bool fresh)
    {
        buses[0].active = true;
        buses[0].fresh = fresh;
        buses[0].left[0].fill(0.0f);
        buses[0].right[0].fill(0.0f);
        sources.process(buses, blockSize, 1);
        return {buses[0].left[0].begin(), buses[0].left[0].begin() + blockSize};
    }
}

TEST_CASE("prise a machines : la machine recoit la porte et ses 32 cases, sa case 4 n'est pas un fondu")
{
    const std::vector<SourceEntry> machines{{probeMachine(), &Probe::make}};
    const std::vector<SourceEntry> plain{{{"PLAIN", {"A", "B", "C", "D"}}, &Probe::make}};
    auto buses = std::make_unique<std::array<VoiceBus, numVoices>>();
    VoiceBus::Source& source = (*buses)[0].source;
    source.model = 1;
    source.level = 1.0f;
    source.gate = true;
    for (int c = 0; c < numSourceCases; ++c)
        source.cases[static_cast<std::size_t>(c)] = static_cast<float>(c) / 31.0f;
    source.cases[3] = 1.0f;  // un modele de Plaits n'entendrait que sa sortie auxiliaire
    source.cases[31] = 1.5f; // hors plage : bornee

    seen = {};
    Sources sources(machines);
    const auto held = throughSources(sources, *buses, true);
    CHECK(seen.renders == blockSize / Sources::chunk);
    CHECK(seen.strikes == 1);
    CHECK(seen.gate);
    CHECK(seen.cases[6] == 6.0f / 31.0f);
    CHECK(seen.cases[30] == 30.0f / 31.0f);
    CHECK(seen.cases[31] == 1.0f);
    CHECK(held.back() == Catch::Approx(0.5f * 0.7071f)); // sortie principale seule, au centre

    // Relachement : la machine le voit, sans nouvelle frappe.
    source.gate = false;
    throughSources(sources, *buses, false);
    CHECK_FALSE(seen.gate);
    CHECK(seen.strikes == 1);

    // Le meme modele sans cases declarees : la case 4 fond vers l'auxiliaire.
    Sources blended(plain);
    CHECK(throughSources(blended, *buses, true).back() == Catch::Approx(1.0f * 0.7071f));
}

TEST_CASE("la voix donne a la source sa porte et ses cases, routes de modulation comprises")
{
    Patch p = sourceOnly(src::kick);
    p.params[static_cast<std::size_t>(param::ofSourceCase(6))] = 0.3f;
    p.params[static_cast<std::size_t>(param::ofMacro(0))] = 1.0f;
    p.routes[0] = {source::macro1, param::ofSourceCase(20)};
    p.params[static_cast<std::size_t>(param::ofRoute(0))] = 0.25f;
    Voice voice;
    auto bus = std::make_unique<VoiceBus>();
    voice.start(60, 1.0f, p, sampleRate, 1);
    voice.process(*bus, blockSize, p, {});
    CHECK(bus->source.gate);
    CHECK(bus->source.cases[0] == 0.5f); // harmonics, a son defaut
    CHECK(bus->source.cases[6] == 0.3f);
    CHECK(bus->source.cases[20] == Approx(0.25f)); // une case est une destination comme les autres
    voice.release();
    voice.process(*bus, blockSize, p, {});
    CHECK_FALSE(bus->source.gate);
}

TEST_CASE("cases de la source : noms acceptes, nom ecrit, valeur par defaut")
{
    const BlockInfo machine = probeMachine();
    const BlockInfo& kick = sourceTable()[src::kick - 1].info;

    // Lecture : mN partout, les quatre noms de Plaits pour les cases 1 a 4, les noms de la machine.
    CHECK(srccase::find(&kick, "m7") == 6);
    CHECK(srccase::find(nullptr, "m32") == 31);
    CHECK(srccase::find(&kick, "m33") == -1);
    CHECK(srccase::find(&kick, "m0") == -1);
    CHECK(srccase::find(&kick, "m07") == -1);
    CHECK(srccase::find(&kick, "morph") == 2);
    CHECK(srccase::find(&machine, "aux") == 3);
    // La place donne la case, comme sur le Digitone : page 1, encodeurs B, C et E.
    CHECK(srccase::find(&machine, "swrm") == 1);
    CHECK(srccase::find(&machine, "det") == 2);
    CHECK(srccase::find(&machine, "moct") == 4);
    BlockInfo paged = probeMachine();
    paged.cases[2].page = 3; // page 3, encodeur E : case 21
    CHECK(srccase::find(&paged, "moct") == 20);
    CHECK(srccase::name(&paged, 20) == "moct");
    CHECK(srccase::find(&kick, "det") == -1); // nom d'une autre machine
    CHECK(srccase::find(&machine, "DET") == -1);

    // Ecriture : une seule forme par case.
    CHECK(srccase::name(&machine, 1) == "swrm");
    CHECK(srccase::name(&machine, 0) == "m1"); // places sans declaration : la place de TUNE (source.pitch)...
    CHECK(srccase::name(&machine, 3) == "m4"); // ... et l'encodeur D
    CHECK(srccase::name(&kick, 0) == "harmonics");
    CHECK(srccase::name(&kick, 3) == "aux");
    CHECK(srccase::name(&kick, 4) == "m5");
    CHECK(srccase::name(nullptr, 31) == "m32");
    for (int c = 0; c < numSourceCases; ++c) // le nom ecrit se relit
    {
        CHECK(srccase::find(&machine, srccase::name(&machine, c)) == c);
        CHECK(srccase::find(&kick, srccase::name(&kick, c)) == c);
    }

    // Defaut : celui de la machine, 0 pour une case qu'elle ne declare pas ; sinon celui de la table.
    CHECK(srccase::def(&machine, 1) == 0.63f);
    CHECK(srccase::def(&machine, 0) == 0.0f);
    CHECK(srccase::def(&machine, 3) == 0.0f);
    CHECK(caseAt(machine, 4)->label == "M.OCT");
    CHECK(caseAt(machine, 5) == nullptr);
    CHECK(srccase::def(&kick, 0) == 0.5f);
    CHECK(srccase::def(&kick, 3) == 0.0f);
    CHECK(srccase::def(nullptr, 10) == 0.0f);

    // Nom court : celui de la machine a la place des libelles de Plaits (table en service : Plaits seul).
    CHECK(blockLabel(param::ofSourceCase(4), src::kick).empty());
    CHECK(sourceInfo(src::off) == nullptr);
    CHECK(sourceInfo(src::modelCount) == nullptr);
    CHECK(sourceInfo(src::kick) == &kick);
}

TEST_CASE("declaration d'une machine : controlee, et toute la table est en regle")
{
    for (const SourceEntry& entry : sourceTable())
        CHECK(srccase::check(entry.info) == "");
    CHECK(srccase::check(probeMachine()) == "");

    const auto broken = [](auto&& change) {
        BlockInfo info = probeMachine();
        change(info);
        return !srccase::check(info).empty();
    };
    CHECK(broken([](BlockInfo& i) { i.cases[1].key = "swrm"; }));     // nom en double
    CHECK(broken([](BlockInfo& i) { i.cases[1].key = "Det"; }));      // majuscule
    CHECK(broken([](BlockInfo& i) { i.cases[1].key = ""; }));
    CHECK(broken([](BlockInfo& i) { i.cases[1].key = "level"; }));    // reglage commun
    CHECK(broken([](BlockInfo& i) { i.cases[1].key = "timbre"; }));   // nom de Plaits
    CHECK(broken([](BlockInfo& i) { i.cases[1].key = "m12"; }));      // nom d'une case numerotee
    CHECK(broken([](BlockInfo& i) { i.cases[1].label = "DETUN"; }));  // 5 lettres sans point
    CHECK(broken([](BlockInfo& i) { i.cases[1].label = ""; }));
    CHECK(broken([](BlockInfo& i) { i.cases[1].title = ""; }));
    CHECK(broken([](BlockInfo& i) { i.cases[1].def = 1.2f; }));
    CHECK(broken([](BlockInfo& i) { i.cases[2].steps = 1; }));
    CHECK(broken([](BlockInfo& i) { i.cases[1].page = 5; }));
    CHECK(broken([](BlockInfo& i) { i.cases[1].encoder = 8; }));
    CHECK(broken([](BlockInfo& i) { i.cases[1].encoder = 1; }));      // place deja prise par SWRM
    CHECK(broken([](BlockInfo& i) {
        i.cases[2].page = 5;
    })); // hors des 4 pages : pas de case 33
}

TEST_CASE("case a crans : la course de 0 a 1 se partage en parts egales")
{
    CHECK(caseStep(0.0f, 3) == 0);
    CHECK(caseStep(0.33f, 3) == 0);
    CHECK(caseStep(0.34f, 3) == 1);
    CHECK(caseStep(0.67f, 3) == 2);
    CHECK(caseStep(1.0f, 3) == 2);
    CHECK(caseStep(-0.2f, 3) == 0);
    CHECK(caseStep(1.4f, 7) == 6);
}

TEST_CASE("geste MDL : les cases reviennent aux defauts des qu'une machine est en jeu")
{
    const BlockInfo machine = probeMachine();
    BlockInfo second = probeMachine();
    const BlockInfo& kick = sourceTable()[src::kick - 1].info;
    const BlockInfo& snare = sourceTable()[src::snare - 1].info;
    CHECK(srccase::resets(&kick, &machine));
    CHECK(srccase::resets(&machine, &kick));
    CHECK(srccase::resets(&machine, &second));
    CHECK(srccase::resets(&machine, nullptr));
    CHECK(srccase::resets(nullptr, &machine));
    CHECK_FALSE(srccase::resets(&kick, &snare)); // de Plaits a Plaits : les reglages sont gardes
    CHECK_FALSE(srccase::resets(&kick, nullptr));
    CHECK_FALSE(srccase::resets(&machine, &machine));
}

TEST_CASE("case d'une machine : valeur affichee sur sa plage, par crans pour une case a crans")
{
    const BlockInfo machine = probeMachine();
    const CaseInfo& swrm = machine.cases[0]; // 0 a 127
    const CaseInfo& moct = machine.cases[2]; // 0, -1, -2
    CHECK(caseShown(swrm, 0.0f) == 0.0f);
    CHECK(caseShown(swrm, 1.0f) == 127.0f);
    CHECK(caseShown(swrm, 0.5f) == Approx(63.5f));
    CHECK(caseShown(swrm, 1.3f) == 127.0f);
    CHECK(caseShown(moct, 0.0f) == 0.0f);
    CHECK(caseShown(moct, 0.5f) == -1.0f);
    CHECK(caseShown(moct, 1.0f) == -2.0f);
    // La valeur qui pose un cran retombe dans ce cran.
    for (const int steps : {2, 3, 7, 91})
        for (int k = 0; k < steps; ++k)
            CHECK(caseStep(caseValue(k, steps), steps) == k);
}

// ---- SWARMER (ARBITRAGES.md, slice 13.C) ------------------------------------

namespace
{
    Patch swarmer(std::initializer_list<std::pair<const char*, float>> cases = {})
    {
        Patch p = sourceOnly(src::swarmer);
        const BlockInfo* info = sourceInfo(src::swarmer);
        for (int c = 0; c < numSourceCases; ++c)
            p.params[static_cast<std::size_t>(param::ofSourceCase(c))] = srccase::def(info, c);
        for (const auto& [key, value] : cases)
        {
            const int index = srccase::find(info, key);
            REQUIRE(index >= 0);
            p.params[static_cast<std::size_t>(param::ofSourceCase(index))] = value;
        }
        return p;
    }

    std::vector<float> heard(const Patch& p, int note = 48, int blocks = 200)
    {
        Synth synth;
        synth.loadPatch(p);
        synth.noteOn(note, 1.0f);
        return testing::run(synth, blocks);
    }
}

TEST_CASE("SWARMER : une page, TUNE en A puis sept cases aux places du Digitone", "[source][swarmer]")
{
    const BlockInfo* info = sourceInfo(src::swarmer);
    REQUIRE(info != nullptr);
    CHECK(info->name == "SWARMER");
    REQUIRE(info->machine());
    CHECK(srccase::check(*info).empty());
    const char* labels[]{"SWRM", "DET", "MIX", "M.OCT", "MAIN", "ANIM", "N.MOD"};
    const char* keys[]{"swrm", "det", "mix", "moct", "main", "anim", "nmod"};
    const float defaults[]{80.0f, 64.0f, 100.0f, 0.0f, 80.0f, 0.0f, 0.0f};
    CHECK(caseAt(*info, 0) == nullptr); // la place de TUNE : source.pitch, pas une case
    for (int c = 1; c <= 7; ++c)
    {
        const CaseInfo* declared = caseAt(*info, c);
        REQUIRE(declared != nullptr);
        CHECK(declared->label == labels[c - 1]);
        CHECK(declared->key == keys[c - 1]);
        CHECK(declared->page == 1);
        CHECK(srccase::def(info, c) == Approx(defaults[c - 1] / 127.0f));
        CHECK(blockLabel(param::ofSourceCase(c), src::swarmer) == labels[c - 1]);
    }
    CHECK(info->cases.size() == 7);
    const CaseInfo* octave = caseAt(*info, 4);
    CHECK(octave->steps == 3);
    CHECK(caseShown(*octave, 0.0f) == 0.0f);
    CHECK(caseShown(*octave, 0.5f) == -1.0f);
    CHECK(caseShown(*octave, 1.0f) == -2.0f);
}

TEST_CASE("SWARMER : MIX a 0 ne laisse que le principal, DET et l'essaim n'y changent rien", "[source][swarmer]")
{
    const auto alone = heard(swarmer({{"mix", 0.0f}}));
    CHECK(testing::rms(alone) > 0.01f);
    CHECK(alone == heard(swarmer({{"mix", 0.0f}, {"det", 1.0f}, {"swrm", 0.0f}, {"anim", 1.0f}, {"nmod", 1.0f}})));
    CHECK(alone != heard(swarmer({{"mix", 1.0f}})));
    // Le principal change de forme avec MAIN.
    CHECK(alone != heard(swarmer({{"mix", 0.0f}, {"main", 0.0f}})));
    // De 120 a 127, le carre est tenu.
    CHECK(heard(swarmer({{"mix", 0.0f}, {"main", 120.0f / 127.0f}})) == heard(swarmer({{"mix", 0.0f}, {"main", 1.0f}})));
}

TEST_CASE("SWARMER : M.OCT descend le principal d'une puis de deux octaves, TUNE transpose", "[source][swarmer]")
{
    // Principal seul : M.OCT a -1 sonne comme la note une octave plus bas.
    const auto low = heard(swarmer({{"mix", 0.0f}}), 36);
    CHECK(heard(swarmer({{"mix", 0.0f}, {"moct", 0.5f}}), 48) == low);
    CHECK(heard(swarmer({{"mix", 0.0f}, {"moct", 1.0f}}), 60) == low);
    // TUNE (source.pitch) a -12 aussi.
    Patch tuned = swarmer({{"mix", 0.0f}});
    tuned.params[static_cast<std::size_t>(param::srcPitch)] = -12.0f;
    CHECK(heard(tuned, 48) == low);
}

TEST_CASE("SWARMER : DET, ANIM et N.MOD font bouger l'essaim", "[source][swarmer]")
{
    // Niveau du son par dixiemes de seconde : sans desaccord il est stable, avec il bat.
    const auto wobble = [](const std::vector<float>& x) {
        const std::size_t part = x.size() / 10;
        float low = 1.0e9f, high = 0.0f;
        for (std::size_t k = 0; k < 10; ++k)
        {
            const float r = testing::rms(std::vector<float>(x.begin() + static_cast<std::ptrdiff_t>(k * part), x.begin() + static_cast<std::ptrdiff_t>((k + 1) * part)));
            low = std::min(low, r);
            high = std::max(high, r);
        }
        return high / std::max(low, 1.0e-6f);
    };
    const auto still = heard(swarmer({{"det", 0.0f}}), 48, 800);
    CHECK(wobble(still) < 1.05f);
    CHECK(wobble(heard(swarmer({{"det", 1.0f}}), 48, 800)) > 1.2f);
    CHECK(still != heard(swarmer({{"det", 0.0f}, {"anim", 1.0f}}), 48, 800));
    CHECK(still != heard(swarmer({{"det", 0.0f}, {"nmod", 1.0f}}), 48, 800));
    for (const float s : heard(swarmer({{"det", 1.0f}, {"anim", 1.0f}, {"nmod", 1.0f}, {"mix", 1.0f}}), 96, 400))
        REQUIRE(std::isfinite(s));
}

// ---- FM DRUM (ARBITRAGES.md, slice 13.D) ------------------------------------

namespace
{
    Patch fmDrum(std::initializer_list<std::pair<const char*, float>> cases = {})
    {
        Patch p = sourceOnly(src::fmDrum);
        const BlockInfo* info = sourceInfo(src::fmDrum);
        for (const auto& [key, value] : cases)
        {
            const int index = srccase::find(info, key);
            REQUIRE(index >= 0);
            p.params[static_cast<std::size_t>(param::ofSourceCase(index))] = value;
        }
        return p;
    }

    // Niveau efficace de la part [from, to[ du son, en fractions de sa duree.
    float part(const std::vector<float>& x, float from, float to)
    {
        const auto a = static_cast<std::ptrdiff_t>(from * static_cast<float>(x.size()));
        const auto b = static_cast<std::ptrdiff_t>(to * static_cast<float>(x.size()));
        return testing::rms(std::vector<float>(x.begin() + a, x.begin() + b));
    }

    constexpr float algoAt(int number) { return caseValue(number - 1, 7); }
}

TEST_CASE("FM DRUM : quatre pages, TUNE en A puis 29 cases aux places du Digitone", "[source][fmdrum]")
{
    const BlockInfo* info = sourceInfo(src::fmDrum);
    REQUIRE(info != nullptr);
    CHECK(info->name == "FM DRUM");
    REQUIRE(info->machine());
    CHECK(srccase::check(*info).empty());
    CHECK(info->cases.size() == 29);
    struct Place { const char* key; const char* label; };
    const Place places[32]{
        {nullptr, nullptr}, {"stim", "STIM"}, {"sdep", "SDEP"}, {"algo", "ALGO"}, {"opc", "OP.C"}, {"opab", "OP.AB"}, {"fdbk", "FDBK"}, {"fold", "FOLD"},
        {"ratioa", "RATIO"}, {"deca", "DEC"}, {"enda", "END"}, {"moda", "MOD"}, {"ratiob", "RATIO"}, {"decb", "DEC"}, {"endb", "END"}, {"modb", "MOD"},
        {"hold", "HOLD"}, {"dec", "DEC"}, {"phc", "PH.C"}, {"body", "LEV"}, {nullptr, nullptr}, {nullptr, nullptr}, {"nrst", "NRST"}, {"nrm", "NRM"},
        {"nhld", "NHLD"}, {"ndec", "NDEC"}, {"tran", "TRAN"}, {"tlev", "TLEV"}, {"base", "BASE"}, {"wdth", "WDTH"}, {"gran", "GRAN"}, {"nlev", "NLEV"}};
    for (int c = 0; c < 32; ++c)
    {
        INFO("case " << c + 1);
        const CaseInfo* declared = caseAt(*info, c);
        if (places[c].key == nullptr)
        {
            CHECK(declared == nullptr); // TUNE (source.pitch) et les deux places vides de la page 3
            continue;
        }
        REQUIRE(declared != nullptr);
        CHECK(declared->key == places[c].key);
        CHECK(declared->label == places[c].label);
        CHECK(srccase::find(info, places[c].key) == c);
    }
    // Les cases a crans et les plages qui ne vont pas de 0 a 127.
    const CaseInfo* algo = caseAt(*info, 3);
    CHECK(algo->steps == 7);
    CHECK(caseShown(*algo, 0.0f) == 1.0f);
    CHECK(caseShown(*algo, 1.0f) == 7.0f);
    const CaseInfo* phase = caseAt(*info, 18);
    CHECK(phase->steps == 92);
    CHECK(caseShown(*phase, 1.0f) == 91.0f);
    CHECK(caseAt(*info, 22)->steps == 2);
    CHECK(caseAt(*info, 23)->steps == 2);
    const CaseInfo* ratio = caseAt(*info, 8);
    CHECK(ratio->decimals == 2);
    CHECK(caseShown(*ratio, ratio->def) == Approx(1.0f));
    CHECK(caseShown(*ratio, 1.0f) == 16.0f);
    // Defaut du Digitone : la chute du corps a l'infini.
    CHECK(srccase::def(info, 17) == 1.0f);
}

TEST_CASE("FM DRUM : le corps suit la note, TUNE et le balayage", "[source][fmdrum]")
{
    const auto flat = heard(fmDrum({{"sdep", 0.0f}}), 36);
    CHECK(testing::rms(flat) > 0.01f);
    Patch tuned = fmDrum({{"sdep", 0.0f}});
    tuned.params[static_cast<std::size_t>(param::srcPitch)] = -12.0f;
    CHECK(heard(tuned, 48) == flat);
    // Le balayage part de plus haut et retombe sur la note : le debut change, pas la fin.
    const auto swept = heard(fmDrum({{"sdep", 1.0f}, {"stim", 0.2f}}), 36, 800);
    const auto still = heard(fmDrum({{"sdep", 0.0f}, {"stim", 0.2f}}), 36, 800);
    const auto crossings = [](const std::vector<float>& x, float from, float to) {
        int count = 0;
        for (auto i = static_cast<std::size_t>(from * static_cast<float>(x.size())) + 2; i < static_cast<std::size_t>(to * static_cast<float>(x.size())); i += 2)
            count += (x[i - 2] < 0.0f) != (x[i] < 0.0f) ? 1 : 0;
        return count;
    };
    CHECK(crossings(swept, 0.0f, 0.02f) > 2 * crossings(still, 0.0f, 0.02f));
    CHECK(std::abs(crossings(swept, 0.8f, 1.0f) - crossings(still, 0.8f, 1.0f)) <= 2);
}

TEST_CASE("FM DRUM : enveloppe du corps, maintien puis chute, dernier cran de DEC a l'infini", "[source][fmdrum]")
{
    // Defaut : DEC a l'infini, le corps tient.
    const auto held = heard(fmDrum({{"sdep", 0.0f}}), 48, 800);
    CHECK(part(held, 0.8f, 1.0f) == Approx(part(held, 0.1f, 0.3f)).epsilon(0.02));
    // DEC court : le corps s'eteint.
    const auto shortBody = heard(fmDrum({{"sdep", 0.0f}, {"dec", 0.3f}}), 48, 800);
    CHECK(part(shortBody, 0.8f, 1.0f) < 0.001f * part(shortBody, 0.0f, 0.02f));
    // HOLD retarde la chute.
    const auto kept = heard(fmDrum({{"sdep", 0.0f}, {"dec", 0.3f}, {"hold", 0.7f}}), 48, 800);
    CHECK(part(kept, 0.3f, 0.4f) > 100.0f * part(shortBody, 0.3f, 0.4f));
    CHECK(part(kept, 0.9f, 1.0f) < 0.01f * part(kept, 0.3f, 0.4f));
    // LEV a 0 : plus de corps, et sans bruit ni transitoire plus rien.
    CHECK(testing::rms(heard(fmDrum({{"body", 0.0f}}))) == 0.0f);
}

TEST_CASE("FM DRUM : les sept algorithmes, ce que B module et qui est reinjecte", "[source][fmdrum]")
{
    const auto with = [](int algo, std::initializer_list<std::pair<const char*, float>> more) {
        Patch p = fmDrum({{"algo", algoAt(algo)}, {"sdep", 0.0f}});
        const BlockInfo* info = sourceInfo(src::fmDrum);
        for (const auto& [key, value] : more)
            p.params[static_cast<std::size_t>(param::ofSourceCase(srccase::find(info, key)))] = value;
        return heard(p, 48, 100);
    };
    for (int algo = 1; algo <= 7; ++algo)
    {
        INFO("algorithme " << algo);
        // A module C dans tous les algorithmes.
        CHECK(with(algo, {}) != with(algo, {{"moda", 0.6f}}));
        for (const float s : with(algo, {{"moda", 1.0f}, {"modb", 1.0f}, {"fdbk", 1.0f}, {"fold", 1.0f}, {"opc", 0.4f}, {"opab", 0.9f}}))
            REQUIRE(std::isfinite(s));
    }
    // 1, 2, 3 : B module C. 4 : B ne passe que par A, sans dose de A il ne s'entend pas.
    for (const int algo : {1, 2, 3})
        CHECK(with(algo, {}) != with(algo, {{"modb", 0.6f}}));
    CHECK(with(4, {}) == with(4, {{"modb", 0.6f}}));
    CHECK(with(4, {{"moda", 0.6f}}) != with(4, {{"moda", 0.6f}, {"modb", 0.6f}}));
    // 3 se distingue de 1 (B module aussi A) et de 4 (B module aussi C).
    CHECK(with(3, {{"moda", 0.6f}, {"modb", 0.6f}}) != with(1, {{"moda", 0.6f}, {"modb", 0.6f}}));
    CHECK(with(3, {{"moda", 0.6f}, {"modb", 0.6f}}) != with(4, {{"moda", 0.6f}, {"modb", 0.6f}}));
    // 5 a 7 : B second porteur, MOD B est son niveau ; il sonne sans le corps.
    for (const int algo : {5, 6, 7})
    {
        CHECK(testing::rms(with(algo, {{"body", 0.0f}, {"modb", 1.0f}, {"endb", 1.0f}})) > 0.01f);
        CHECK(testing::rms(with(algo, {{"body", 0.0f}})) == 0.0f);
    }
    CHECK(testing::rms(with(1, {{"body", 0.0f}, {"modb", 1.0f}, {"endb", 1.0f}})) == 0.0f);
    // B porteur ne passe pas par le repli.
    CHECK(with(5, {{"body", 0.0f}, {"modb", 1.0f}}) == with(5, {{"body", 0.0f}, {"modb", 1.0f}, {"fold", 1.0f}}));
    // Reinjection : sur B seul (1, 5), sur A seul (6).
    CHECK(with(1, {{"moda", 0.6f}}) == with(1, {{"moda", 0.6f}, {"fdbk", 0.8f}}));           // B reinjecte, sans dose : inaudible
    CHECK(with(1, {{"modb", 0.6f}}) != with(1, {{"modb", 0.6f}, {"fdbk", 0.8f}}));
    CHECK(with(6, {{"moda", 0.6f}}) != with(6, {{"moda", 0.6f}, {"fdbk", 0.8f}}));
    CHECK(with(2, {{"moda", 0.6f}}) != with(2, {{"moda", 0.6f}, {"fdbk", 0.8f}}));
    // Formes : OP.C change le corps nu, OP.AB seulement ce qui est module.
    CHECK(with(1, {}) != with(1, {{"opc", 0.5f}}));
    CHECK(with(1, {}) == with(1, {{"opab", 0.5f}}));
    CHECK(with(1, {{"moda", 0.6f}}) != with(1, {{"moda", 0.6f}, {"opab", 0.5f}}));
    // Rapport, chute et niveau de fin de la modulation.
    CHECK(with(1, {{"moda", 0.6f}}) != with(1, {{"moda", 0.6f}, {"ratioa", 0.3f}}));
    CHECK(with(1, {{"moda", 0.6f}}) != with(1, {{"moda", 0.6f}, {"deca", 0.9f}}));
    CHECK(with(1, {{"moda", 0.6f}}) != with(1, {{"moda", 0.6f}, {"enda", 0.5f}}));
    // Repli et phase de depart de C.
    CHECK(with(1, {}) != with(1, {{"fold", 0.5f}}));
    CHECK(with(1, {}) != with(1, {{"phc", caseValue(90, 92)}}));
}

TEST_CASE("FM DRUM : bruit, transitoire et leur filtre", "[source][fmdrum]")
{
    const auto layer = [](std::initializer_list<std::pair<const char*, float>> more, int blocks = 100) {
        Patch p = fmDrum({{"body", 0.0f}});
        const BlockInfo* info = sourceInfo(src::fmDrum);
        for (const auto& [key, value] : more)
            p.params[static_cast<std::size_t>(param::ofSourceCase(srccase::find(info, key)))] = value;
        return heard(p, 48, blocks);
    };
    // Le bruit : son niveau, sa chute, son maintien.
    const auto noise = layer({{"nlev", 1.0f}}, 800);
    CHECK(part(noise, 0.0f, 0.02f) > 0.01f);
    CHECK(part(noise, 0.8f, 1.0f) < 0.001f * part(noise, 0.0f, 0.02f));
    const auto keptNoise = layer({{"nlev", 1.0f}, {"nhld", 0.7f}}, 800);
    CHECK(part(keptNoise, 0.3f, 0.4f) > 100.0f * part(noise, 0.3f, 0.4f));
    // GRAN : du blanc au grain clairseme, la plupart des echantillons a zero.
    const auto sparse = layer({{"nlev", 1.0f}, {"nhld", 1.0f}, {"gran", 1.0f}, {"wdth", 1.0f}}, 400);
    CHECK(testing::rms(sparse) > 0.0f);
    CHECK(testing::rms(layer({{"nlev", 1.0f}, {"nhld", 1.0f}, {"gran", 1.0f}})) != testing::rms(layer({{"nlev", 1.0f}, {"nhld", 1.0f}})));
    // NRM : C module le bruit en anneau.
    CHECK(layer({{"nlev", 1.0f}}) != layer({{"nlev", 1.0f}, {"nrm", 1.0f}}));
    // Le transitoire : son niveau, son choix ; il dure moins de 25 ms.
    CHECK(testing::rms(layer({})) == 0.0f);
    const auto click = layer({{"tlev", 1.0f}}, 400);
    CHECK(part(click, 0.0f, 0.02f) > 1.0e-4f);
    CHECK(part(click, 0.5f, 1.0f) < 1.0e-6f);
    CHECK(click != layer({{"tlev", 1.0f}, {"tran", 0.5f}}, 400));
    CHECK(layer({{"tlev", 1.0f}, {"tran", 0.5f}}, 400) != layer({{"tlev", 1.0f}, {"tran", 1.0f}}, 400));
    // Le filtre : le pied retire le grave, la largeur retire l'aigu.
    const auto dark = layer({{"tlev", 1.0f}, {"tran", 1.0f}}, 40); // salve assombrie : le pied a 10 kHz n'en laisse presque rien
    CHECK(testing::rms(layer({{"tlev", 1.0f}, {"tran", 1.0f}, {"base", 0.9f}}, 40)) < 0.5f * testing::rms(dark));
    const auto burst = layer({{"tlev", 1.0f}, {"tran", 6.0f / 7.0f}}, 40); // salve blanche : 3 octaves au-dessus de 20 Hz
    CHECK(testing::rms(layer({{"tlev", 1.0f}, {"tran", 6.0f / 7.0f}, {"wdth", 0.3f}}, 40)) < 0.5f * testing::rms(burst));
}

TEST_CASE("FM DRUM : NRST rejoue le meme bruit a chaque note", "[source][fmdrum]")
{
    const auto twice = [](float nrst) {
        Synth synth;
        Patch p = fmDrum({{"body", 0.0f}, {"nlev", 1.0f}, {"nrst", nrst}});
        p.params[static_cast<std::size_t>(param::ampRelease)] = 0.01f;
        synth.loadPatch(p);
        synth.noteOn(48, 1.0f);
        const auto first = testing::run(synth, 30);
        synth.noteOff(48);
        testing::run(synth, 400);
        synth.noteOn(48, 1.0f);
        const auto second = testing::run(synth, 30);
        float gap = 0.0f;
        for (std::size_t i = 0; i < first.size(); ++i)
            gap = std::max(gap, std::abs(first[i] - second[i]));
        return gap;
    };
    CHECK(twice(1.0f) < 1.0e-4f);
    CHECK(twice(0.0f) > 0.01f);
}

TEST_CASE("FM DRUM : reste fini aux extremes, a toutes les notes", "[source][fmdrum]")
{
    for (const int note : {12, 48, 96, 120})
        for (const float v : {0.0f, 1.0f})
        {
            Patch p = sourceOnly(src::fmDrum);
            for (int c = 0; c < numSourceCases; ++c)
                p.params[static_cast<std::size_t>(param::ofSourceCase(c))] = v;
            for (const float s : heard(p, note, 100))
                REQUIRE(std::isfinite(s));
        }
}
