#include "engine/Wavetable.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <cstdint>
#include <numbers>

using Catch::Approx;
using namespace misstables;

TEST_CASE("la table sinus se lit comme un sinus")
{
    const auto& sine = factoryTable(findFactoryTable("sine"));
    for (const float phase : {0.0f, 0.1f, 0.25f, 0.6f, 0.9f})
        CHECK(sine.read(0, 0.0f, phase) == Approx(std::sin(2.0f * std::numbers::pi_v<float> * phase)).margin(1.0e-3));
}

TEST_CASE("le niveau suit la note pour ne pas replier")
{
    CHECK(Wavetable::levelFor(20.0, 48000.0) == 0);
    CHECK(Wavetable::levelFor(20000.0, 48000.0) == Wavetable::levels - 1);
    const int level = Wavetable::levelFor(440.0, 48000.0);
    CHECK(Wavetable::harmonicsAt(level) * 440.0 <= 24000.0);
    CHECK(Wavetable::harmonicsAt(level - 1) * 440.0 > 24000.0);
    // surechantillonne, la meme note garde plus d'harmoniques
    CHECK(Wavetable::levelFor(440.0, 192000.0) < level);
}

TEST_CASE("le spectre de chaque cycle est garde")
{
    const auto& saw = factoryTable(findFactoryTable("saw"));
    REQUIRE(saw.frames() == 1);
    REQUIRE(saw.spectrum().size() == static_cast<std::size_t>(Wavetable::bins));
    // harmonique k d'une scie : 2 / (pi k), soit |X[k]| = a_k N / 2
    const float expected = 2.0f / (std::numbers::pi_v<float> * 3.0f) * Wavetable::size * 0.5f;
    CHECK(std::abs(saw.spectrum()[3]) == Approx(expected));
}

TEST_CASE("une copie limitee en bande ne contient que ses harmoniques")
{
    const auto& saw = factoryTable(findFactoryTable("saw"));
    const int level = 6; // 16 harmoniques
    std::vector<std::complex<float>> x(Wavetable::size);
    for (int n = 0; n < Wavetable::size; ++n)
        x[static_cast<std::size_t>(n)] = saw.read(level, 0.0f, static_cast<float>(n) / Wavetable::size);
    fft(x, false);
    CHECK(std::abs(x[16]) > 1.0f);
    for (std::size_t k = 17; k < 1024; ++k)
        REQUIRE(std::abs(x[k]) < 0.05f);
}

TEST_CASE("une table a plusieurs cycles se lit par sa position")
{
    std::vector<float> cycles(2 * Wavetable::size);
    for (int n = 0; n < Wavetable::size; ++n)
    {
        const float w = 2.0f * std::numbers::pi_v<float> * static_cast<float>(n) / Wavetable::size;
        cycles[static_cast<std::size_t>(n)] = std::sin(w);
        cycles[static_cast<std::size_t>(Wavetable::size + n)] = std::sin(2.0f * w);
    }
    const auto table = Wavetable::fromCycles(cycles, 2);
    CHECK(table.read(0, 0.0f, 0.25f) == Approx(1.0f).margin(1.0e-3));
    CHECK(table.read(0, 1.0f, 0.125f) == Approx(1.0f).margin(1.0e-3));
    CHECK(table.read(0, 0.5f, 0.125f) == Approx(0.5f * (std::sin(std::numbers::pi_v<float> / 4.0f) + 1.0f)).margin(1.0e-3));
}

TEST_CASE("les tables d'usine se trouvent par leur nom")
{
    CHECK(factoryTableCount() == 10);
    CHECK(findFactoryTable("sinesaw") >= 0);
    CHECK(findFactoryTable("skewsine") >= 0);
    CHECK(findFactoryTable("inconnue") == -1);
    CHECK(factoryTableName(0) == "sine");
}

namespace
{
    std::vector<float> morphed(const Wavetable& table, float position, int level, const MorphOptions& options = {})
    {
        std::vector<float> out(static_cast<std::size_t>(Wavetable::morphSize(level)) + 1);
        MorphWork work;
        table.morph(position, level, out.data(), work, options);
        return out;
    }
}

TEST_CASE("l'espace de travail du calcul de cycle reste aligne, meme copie")
{
    // pffft veut des tampons alignes (slice 27.B) ; une voix copiee garde
    // un espace de travail valide, a sa propre adresse.
    MorphWork work;
    MorphWork copy = work;
    for (MorphWork* w : {&work, &copy})
        for (int i = 0; i < MorphWork::parts; ++i)
        {
            float* p = w->part(i);
            CHECK(reinterpret_cast<std::uintptr_t>(p) % MorphWork::alignment == 0);
            CHECK(p >= w->transform.data());
            CHECK(p + Wavetable::size <= w->transform.data() + w->transform.size());
        }
    CHECK(copy.part(0) != work.part(0));
}

TEST_CASE("sur un cycle de la table, le morphing spectral rend ce cycle")
{
    const auto& pwm = factoryTable(findFactoryTable("pwm"));
    // Tous les niveaux : chaque taille de transformee (64 a 2 048 points) y passe.
    for (int level = 0; level < Wavetable::levels; ++level)
    {
        const int n = Wavetable::morphSize(level);
        if (level > 0) // niveau 0 : 1 023 harmoniques dans 2 048 points, comme en melange
            CHECK(n >= 4 * Wavetable::harmonicsAt(level));
        const float position = 21.0f / 63.0f;
        const auto cycle = morphed(pwm, position, level);
        REQUIRE(cycle.back() == cycle.front());
        for (int i = 0; i < n; i += 7)
            REQUIRE(cycle[static_cast<std::size_t>(i)]
                    == Approx(pwm.read(level, position, static_cast<float>(i) / static_cast<float>(n))).margin(5.0e-3));
    }
}

TEST_CASE("la ou le melange annule deux phases opposees, le morphing garde le niveau")
{
    std::vector<float> cycles(2 * Wavetable::size);
    for (int n = 0; n < Wavetable::size; ++n)
    {
        const float w = 2.0f * std::numbers::pi_v<float> * static_cast<float>(n) / Wavetable::size;
        cycles[static_cast<std::size_t>(n)] = std::sin(w);
        cycles[static_cast<std::size_t>(Wavetable::size + n)] = -std::sin(w);
    }
    const Wavetable table = Wavetable::fromCycles(cycles, 2);
    const auto peak = [](const std::vector<float>& x) {
        float p = 0.0f;
        for (const float v : x)
            p = std::max(p, std::abs(v));
        return p;
    };
    CHECK(std::abs(table.read(0, 0.5f, 0.25f)) < 1.0e-3f); // melange : silence a mi-chemin
    for (const float position : {0.0f, 0.3f, 0.5f, 0.7f, 1.0f})
        CHECK(peak(morphed(table, position, 0)) == Approx(1.0f).margin(1.0e-3));
}

TEST_CASE("le morphing interpole l'amplitude de chaque harmonique")
{
    // harmo : au cycle 9 les harmoniques 1 a 10, au cycle 10 le 11e entre.
    // A mi-chemin il est a la moitie de son amplitude d'arrivee.
    const auto& harmo = factoryTable(findFactoryTable("harmo"));
    const auto amplitude = [&harmo](float position) {
        const auto cycle = morphed(harmo, position, 0);
        std::vector<std::complex<float>> x(cycle.begin(), cycle.end() - 1);
        fft(x, false);
        return std::abs(x[11]);
    };
    const float full = amplitude(10.0f / 63.0f);
    CHECK(amplitude(9.0f / 63.0f) < 0.01f * full);
    CHECK(amplitude(9.5f / 63.0f) == Approx(0.5f * full).epsilon(0.02));
}

namespace
{
    // Amplitude des harmoniques d'un cycle calcule (niveau 0 : tout le spectre).
    std::vector<float> harmonicsOf(const std::vector<float>& cycle)
    {
        std::vector<std::complex<float>> x(cycle.begin(), cycle.end() - 1);
        fft(x, false);
        std::vector<float> m(x.size() / 2);
        for (std::size_t k = 0; k < m.size(); ++k)
            m[k] = std::abs(x[k]) * 2.0f / static_cast<float>(x.size());
        return m;
    }

    MorphOptions with(int type, float amount, int type2 = proc::off, float amount2 = 0.0f)
    {
        MorphOptions o;
        o.stages[0] = {type, amount};
        o.stages[1] = {type2, amount2};
        return o;
    }
}

TEST_CASE("un traitement a zero ou eteint ne change pas le cycle")
{
    const auto& saw = factoryTable(findFactoryTable("saw"));
    const auto plain = morphed(saw, 0.0f, 0);
    for (const int type : {proc::off, proc::stretch, proc::smear, proc::formant})
        CHECK(morphed(saw, 0.0f, 0, with(type, 0.0f)) == plain);
    CHECK(morphed(saw, 0.0f, 0, with(proc::off, 0.7f)) == plain);
    // une table d'un cycle se calcule comme elle se lit
    for (int i = 0; i < Wavetable::size; i += 13)
        REQUIRE(plain[static_cast<std::size_t>(i)] == Approx(saw.read(0, 0.0f, static_cast<float>(i) / Wavetable::size)).margin(5.0e-3));
}

TEST_CASE("FORMANT decale l'enveloppe du spectre d'une octave")
{
    const auto& saw = factoryTable(findFactoryTable("saw"));
    const auto plain = harmonicsOf(morphed(saw, 0.0f, 0));
    const auto up = harmonicsOf(morphed(saw, 0.0f, 0, with(proc::formant, 1.0f)));
    const auto down = harmonicsOf(morphed(saw, 0.0f, 0, with(proc::formant, -1.0f)));
    // L'energie est gardee : les niveaux se comparent entre eux.
    CHECK(up[20] / up[10] == Approx(plain[10] / plain[5]).epsilon(0.01)); // le 20 prend la place du 10
    CHECK(up[7] / up[10] == Approx(0.5f * (plain[3] + plain[4]) / plain[5]).epsilon(0.01));
    CHECK(up[1] < 1.0e-4f); // sous le fondamental de la source : rien
    CHECK(down[10] / down[5] == Approx(plain[20] / plain[10]).epsilon(0.01));
    const auto energy = [](const std::vector<float>& m) {
        float e = 0.0f;
        for (const float v : m)
            e += v * v;
        return e;
    };
    // vers le haut, 3 dB de moins a amount = 1 : 10^(-3 / 10) = 0,501 en energie
    CHECK(energy(up) == Approx(energy(plain) * std::pow(10.0f, -proc::formantTrimDb / 10.0f)).epsilon(0.02));
    CHECK(energy(down) == Approx(energy(plain)).epsilon(0.02));
}

TEST_CASE("STRETCH envoie l'harmonique k en k puissance e, le fondamental reste")
{
    const auto& saw = factoryTable(findFactoryTable("saw"));
    const auto plain = harmonicsOf(morphed(saw, 0.0f, 0));
    const auto wide = harmonicsOf(morphed(saw, 0.0f, 0, with(proc::stretch, 1.0f))); // e = 2
    CHECK(wide[9] / wide[1] == Approx(plain[3] / plain[1]).epsilon(0.01));
    CHECK(wide[100] / wide[1] == Approx(plain[10] / plain[1]).epsilon(0.01));
    const auto tight = harmonicsOf(morphed(saw, 0.0f, 0, with(proc::stretch, -1.0f))); // e = 1 / 2
    CHECK(tight[3] / tight[1] == Approx(plain[9] / plain[1]).epsilon(0.01));
}

TEST_CASE("SMEAR tourne les phases sans toucher aux niveaux")
{
    const auto& saw = factoryTable(findFactoryTable("saw"));
    const auto plain = morphed(saw, 0.0f, 0);
    const auto smeared = morphed(saw, 0.0f, 0, with(proc::smear, 0.5f));
    const auto a = harmonicsOf(plain);
    const auto b = harmonicsOf(smeared);
    for (const std::size_t k : {1u, 2u, 17u, 200u, 900u})
        CHECK(b[k] == Approx(a[k]).epsilon(0.01));
    float difference = 0.0f;
    for (std::size_t i = 0; i < plain.size(); ++i)
        difference = std::max(difference, std::abs(plain[i] - smeared[i]));
    CHECK(difference > 0.2f); // la forme, elle, a change
}

TEST_CASE("deux traitements passent l'un apres l'autre")
{
    const auto& saw = factoryTable(findFactoryTable("saw"));
    const auto plain = harmonicsOf(morphed(saw, 0.0f, 0));
    // deux octaves de formants : 1 + 1
    const auto twice = harmonicsOf(morphed(saw, 0.0f, 0, with(proc::formant, 1.0f, proc::formant, 1.0f)));
    CHECK(twice[40] / twice[20] == Approx(plain[10] / plain[5]).epsilon(0.02));
}
