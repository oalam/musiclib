#include "engine/Icons.h"

#include "engine/Source.h"

#include "engine/Effects.h"
#include "engine/Filters.h"
#include "engine/Processor.h"
#include "engine/TableBank.h"
#include "screen/FxIcons.h"
#include "screen/Pen.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <mutex>

namespace misstables::icon
{
    namespace
    {
        using screen::Pen;
        using screen::Screen;

        constexpr int W = width;
        constexpr int H = height;
        constexpr float pi = 3.14159265f;

        // Ce qu'un indice de reglage designe.
        struct Target
        {
            enum Group { other, op, amp, env, lfo, filter, matrix } group = other;
            int index = 0; // operateur, enveloppe, LFO ou filtre
            int field = 0; // rang dans le groupe (op::Param, env::Param...)
        };

        Target targetOf(int id)
        {
            if (id < 0 || id >= param::count)
                return {};
            if (id < numOps * param::perOp)
                return {Target::op, id / param::perOp, id % param::perOp};
            if (id >= param::ampAttack && id <= param::ampRelease)
                return {Target::amp, 0, id - param::ampAttack};
            if (id == param::matrixPosition)
                return {Target::matrix, 0, 0};
            if (id >= param::envFirst && id < param::lfoFirst)
                return {Target::env, (id - param::envFirst) / env::count, (id - param::envFirst) % env::count};
            if (id >= param::lfoFirst && id < param::macroFirst)
                return {Target::lfo, (id - param::lfoFirst) / lfo::count, (id - param::lfoFirst) % lfo::count};
            if (id >= param::filterFirst && id < param::filterRouting)
                return {Target::filter, (id - param::filterFirst) / flt::count, (id - param::filterFirst) % flt::count};
            return {};
        }

        float value(const Patch& patch, int id) { return valueOf(patch, id); }

        // TUNE et PIT de la source, PIT du resonateur : une hauteur en demi-tons,
        // ecrite et reglee comme TUNE sur le Digitone (slices 13.C et 14.A).
        bool isTune(int id) { return id == param::srcPitch || id == param::resoPitch; }

        // Reglage d'effet a crans cales sur la clock (slice 26.B) : sa valeur
        // dans le cadre ouvert du Digitone, comme un rapport.
        bool isFramed(int id) { return id == param::fxGateDiv || id == param::fxFlngRate || id == param::fxLfoRate; }
        // Ancien second repris sur la page de son effet avec sa vignette (slice 26, proposition 11).
        bool isSecond(int id) { return id == param::fxCombNote || id == param::fxNoiseType || id == param::fxDistType || id == param::fxChorRate; }

        // Case d'effet (0 a 7) dont id est la valeur, -1 sinon.
        int fxCaseOf(int id)
        {
            const int at = id - param::fxFirst;
            return at >= 0 && at < efx::cases * efx::count && at % efx::count == efx::value ? at / efx::count : -1;
        }

        // ---- Forme d'onde ------------------------------------------------

        // La forme lue par l'operateur o sur `cycles` cycles, un point par
        // colonne, ramenee a une crete de 1. Meme calcul que la voix
        // (Voice.cpp) : cycle au niveau le plus riche, traitements du spectre
        // puis traitements par echantillon.
        std::array<float, W> waveOf(const Patch& patch, int o, float cycles)
        {
            static std::once_flag prepared;
            std::call_once(prepared, [] { Wavetable::prepareMorph(); });

            const auto* list = patch.wavelists[static_cast<std::size_t>(o)].get();
            const Wavetable& table = list != nullptr ? *list : tableBank().at(static_cast<int>(value(patch, param::ofOp(o, op::table))));
            const float position = value(patch, param::ofOp(o, op::position));

            MorphOptions options;
            options.mix = value(patch, param::ofOp(o, op::morph)) < 0.5f;
            options.stages[0] = {static_cast<int>(value(patch, param::ofOp(o, op::proc1Type))), value(patch, param::ofOp(o, op::proc1Amount))};
            options.stages[1] = {static_cast<int>(value(patch, param::ofOp(o, op::proc2Type))), value(patch, param::ofOp(o, op::proc2Amount))};
            struct Stage
            {
                const ProcessorEntry* entry = nullptr;
                float amount = 0.0f;
            };
            std::array<Stage, proc::perOp> stages;
            for (std::size_t k = 0; k < proc::perOp; ++k)
            {
                const ProcessorEntry* entry = processorAt(options.stages[k].type);
                if (entry != nullptr && entry->perSample() && options.stages[k].amount != 0.0f)
                    stages[k] = {entry, options.stages[k].amount};
                if (entry == nullptr || !entry->spectral())
                    options.stages[k] = {};
            }

            const bool spectral = options.anyStage() || (table.frames() > 1 && !options.mix);
            const int size = Wavetable::morphSize(0);
            std::vector<float> cycle;
            if (spectral)
            {
                cycle.resize(static_cast<std::size_t>(size) + 1);
                MorphWork work;
                table.morph(position, 0, cycle.data(), work, options);
            }

            std::array<float, W> out{};
            float peak = 0.0f;
            for (int i = 0; i < W; ++i)
            {
                float phase = cycles * static_cast<float>(i) / static_cast<float>(W);
                phase -= std::floor(phase);
                float window = 1.0f;
                for (const Stage& stage : stages)
                    if (stage.entry != nullptr && stage.entry->phase != nullptr)
                        phase = stage.entry->phase(stage.amount, phase, window);
                if (phase >= 1.0f || phase < 0.0f)
                    phase = 0.0f;
                float wave;
                if (spectral)
                {
                    const float at = phase * static_cast<float>(size);
                    const auto k = static_cast<std::size_t>(at);
                    wave = cycle[k] + (cycle[k + 1] - cycle[k]) * (at - static_cast<float>(k));
                }
                else
                    wave = table.read(0, position, phase);
                wave *= window;
                for (const Stage& stage : stages)
                    if (stage.entry != nullptr && stage.entry->wave != nullptr)
                        wave = stage.entry->wave(stage.amount, wave);
                out[static_cast<std::size_t>(i)] = wave;
                peak = std::max(peak, std::abs(wave));
            }
            if (peak > 1.0e-6f)
                for (float& x : out)
                    x /= peak;
            return out;
        }

        void drawWave(const Pen& pen, const Patch& patch, int o, float cycles)
        {
            const auto wave = waveOf(patch, o, cycles);
            const bool silent = std::all_of(wave.begin(), wave.end(), [](float x) { return x == 0.0f; });
            // Les W points de la forme, relies : en dessin large (slice 8.F) la
            // courbe passe entre deux points au lieu de faire des marches. A 58
            // colonnes, x tombe sur un point : l'image d'une case ne change pas.
            pen.curve([&wave](float x)
                      {
                          const float at = x * static_cast<float>(W - 1);
                          const auto k = static_cast<std::size_t>(std::min(static_cast<int>(at), W - 2));
                          return 0.5f + 0.46f * (wave[k] + (wave[k + 1] - wave[k]) * (at - static_cast<float>(k)));
                      },
                      silent);
        }

        // ---- Enveloppe ---------------------------------------------------

        struct Adsr
        {
            float attack, decay, sustain, release;
        };

        Adsr adsrOf(const Patch& patch, const Target& t)
        {
            int first = param::ampAttack;
            if (t.group == Target::op)
                first = param::ofOp(t.index, op::attack);
            else if (t.group == Target::env)
                first = param::ofEnv(t.index, env::attack);
            return {value(patch, first), value(patch, first + 1), value(patch, first + 2), value(patch, first + 3)};
        }

        // Montee, chute, tenue, relachement : la tenue prend un quart de la
        // largeur, les trois durees se partagent le reste au prorata de leur
        // racine (une attaque de 1 ms reste visible a cote d'une chute de 2 s),
        // 3 colonnes au moins chacune. part : segment en trait epais, de 0
        // (montee) a 3 (relachement), ou -1.
        struct EnvShape
        {
            int a, d, hold, r; // colonnes de chaque segment
        };

        EnvShape envShape(const Adsr& e, int w = W)
        {
            const int hold = w / 4;
            const float roots[3] = {std::sqrt(std::max(0.0f, e.attack)), std::sqrt(std::max(0.0f, e.decay)), std::sqrt(std::max(0.0f, e.release))};
            const float sum = std::max(1.0e-6f, roots[0] + roots[1] + roots[2]);
            const int spare = w - hold - 9;
            const int a = 3 + static_cast<int>(static_cast<float>(spare) * roots[0] / sum);
            const int d = 3 + static_cast<int>(static_cast<float>(spare) * roots[1] / sum);
            return {a, d, hold, w - hold - a - d};
        }

        // Colonne du trace ou l'enveloppe en est (slice 8.D), -1 au repos. La
        // place se deduit du niveau, pas du temps : sur la montee, le niveau
        // lui-meme ; sur une chute, la part du chemin parcourue (99 % au bout
        // du segment). Chute finie : la colonne s'arrete au debut de la tenue.
        int envColumn(const Adsr& e, const Live::Env& now, int w = W)
        {
            const EnvShape s = envShape(e, w);
            const auto along = [](float left) { return left <= 0.0f ? 1.0f : std::clamp(-std::log(left) / 4.6f, 0.0f, 1.0f); };
            switch (now.stage)
            {
                case Live::attack: return std::clamp(static_cast<int>(std::lround(now.level * static_cast<float>(s.a - 1))), 0, s.a - 1);
                case Live::decay: return s.a + static_cast<int>(std::lround(along(e.sustain < 1.0f ? (now.level - e.sustain) / (1.0f - e.sustain) : 0.0f) * static_cast<float>(s.d)));
                case Live::release: return s.a + s.d + s.hold + static_cast<int>(std::lround(along(e.sustain > 0.0f ? now.level / e.sustain : now.level) * static_cast<float>(s.r - 1)));
                default: return -1;
            }
        }

        void drawEnvelope(const Pen& pen, const Adsr& e, int part)
        {
            const int w = pen.w; // 58 pour une case, plus pour un dessin large (slice 8.F)
            const auto [a, d, hold, r] = envShape(e, w);
            const int ends[4] = {a, a + d, a + d + hold, a + d + hold + r};

            const auto level = [&](int i)
            {
                if (i < ends[0])
                    return static_cast<float>(i) / static_cast<float>(std::max(1, a - 1));
                if (i < ends[1])
                    return e.sustain + (1.0f - e.sustain) * std::exp(-4.6f * static_cast<float>(i - ends[0] + 1) / static_cast<float>(d));
                if (i < ends[2])
                    return e.sustain;
                return e.sustain * std::exp(-4.6f * static_cast<float>(i - ends[2] + 1) / static_cast<float>(r));
            };
            const auto row = [&](int i) { return static_cast<int>(std::lround((1.0f - std::clamp(level(i), 0.0f, 1.0f)) * static_cast<float>(H - 2))); };

            int before = row(0);
            for (int i = 0; i < w; ++i)
            {
                const int y = row(i);
                const int segment = i < ends[0] ? 0 : (i < ends[1] ? 1 : (i < ends[2] ? 2 : 3));
                for (int k = std::min(before, y); k <= std::max(before, y); ++k)
                {
                    pen.set(i, k);
                    if (segment == part) // epais : un pixel dessous et un a droite, pour qu'un montant se voie aussi
                    {
                        pen.set(i, k + 1);
                        pen.set(i + 1, k);
                    }
                }
                before = y;
            }

            // A la maniere de la Digitakt II : une poignee carree a chaque
            // point de cassure, et un pointille qui descend des deux poignees
            // du segment que la case regle.
            const int points[5] = {0, a - 1, a + d - 1, a + d + hold - 1, w - 1};
            for (int k = 0; k < 5; ++k)
            {
                const int px = points[k], py = row(px);
                pen.frame(px - 1, py - 1, 3, 3);
                if (part >= 0 && (k == part || k == part + 1))
                    for (int y = py + 3; y < H; y += 2)
                        pen.set(px, y);
            }
        }

        // ---- LFO ---------------------------------------------------------

        float lfoShape(int shape, float p)
        {
            switch (shape)
            {
                case lfo::sine: return std::sin(2.0f * pi * p);
                case lfo::triangle: return p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
                case lfo::ramp: return 2.0f * p - 1.0f;
                case lfo::saw: return 1.0f - 2.0f * p;
                case lfo::square: return p < 0.5f ? 1.0f : -1.0f;
                default: break;
            }
            // random : 8 paliers fixes par cycle, pour que l'image ne change pas d'un rendu a l'autre.
            constexpr float steps[8] = {0.3f, -0.7f, 0.9f, -0.2f, 0.6f, -1.0f, 0.1f, -0.5f};
            return steps[static_cast<std::size_t>(std::clamp(static_cast<int>(p * 8.0f), 0, 7))];
        }

        // shape, mode, phase : un cycle, depart a lfoN.phase. speed, mult :
        // ce que le LFO parcourt en une mesure de 4 temps (speed x mult = 128 :
        // un cycle), 8 cycles au plus ; a l'envers si speed est negatif.
        // fade : un cycle par quart de largeur, niveau en rampe sur la part
        // |fade| de la largeur (entrant si negatif, sortant si positif).
        // Marge de la forme d'un LFO de chaque cote, pour ses accolades.
        constexpr int lfoInset = 4;

        // Cycles du LFO l par mesure, signe compris : SPD x MULT / 128.
        float lfoCycles(const Patch& patch, int l)
        {
            const auto mult = static_cast<int>(patch.params[static_cast<std::size_t>(param::ofLfo(l, lfo::mult))]);
            return patch.params[static_cast<std::size_t>(param::ofLfo(l, lfo::speed))] * static_cast<float>(1 << (mult % lfo::multSteps)) / 128.0f;
        }

        void drawLfo(const Pen& pen, const Patch& patch, const Target& t)
        {
            const auto of = [&](lfo::Param p) { return value(patch, param::ofLfo(t.index, p)); };
            const int shape = static_cast<int>(of(lfo::shape));
            const float start = of(lfo::phase);
            const StepList steps = patch.steps[static_cast<std::size_t>(t.index)];
            // Les visuels de la page LFO des Elektron (manuel de la Digitakt II,
            // « MOD PAGE 1 », releve du 2026-12-26) : un cadran a deux sens pour
            // SPD, un cadre a deux lignes pour MULT, un cadre pour FADE et pour
            // MODE, la forme entre deux accolades pour WAVE et SPH.
            constexpr int cx = W / 2;
            constexpr int boxLeft = cx - 15, boxWide = 31, boxTop = 1, boxTall = H - 2;
            const auto box = [&] {
                pen.frame(boxLeft, boxTop, boxWide, boxTall);
                pen.fill(boxLeft, boxTop + 1, boxWide, 1); // bord haut double
            };
            const Pen inside{pen.screen, pen.x0 + boxLeft + 3, pen.y0 + boxTop + 4, boxWide - 6, boxTall - 7};
            if (t.field == lfo::speed)
            {
                // Cadran a deux sens : l'aiguille en haut a 0, le moins a gauche, le plus a droite.
                constexpr float radius = 10.0f;
                constexpr int cy = H / 2 - 2;
                for (int a = 0; a < 360; a += 4)
                {
                    const float r = static_cast<float>(a) * pi / 180.0f;
                    pen.set(cx + static_cast<int>(std::lround(std::sin(r) * radius)), cy - static_cast<int>(std::lround(std::cos(r) * radius)));
                }
                const float r = std::clamp(of(lfo::speed) / 64.0f, -1.0f, 1.0f) * 135.0f * pi / 180.0f;
                for (int k = 0; k <= 18; ++k)
                {
                    const float along = radius * static_cast<float>(k) / 18.0f;
                    pen.fill(cx + static_cast<int>(std::lround(std::sin(r) * along)), cy - static_cast<int>(std::lround(std::cos(r) * along)), 2, 2);
                }
                pen.fill(cx - 17, H - 4, 4, 1);                       // moins
                pen.fill(cx + 13, H - 4, 5, 1);                       // plus
                pen.fill(cx + 15, H - 6, 1, 5);
                return;
            }
            if (t.field == lfo::mult)
            {
                // « BPM » ou « FIX » en haut, le facteur dessous.
                const ParamInfo& info = infoOf(param::ofLfo(t.index, lfo::mult));
                const auto rank = static_cast<std::size_t>(std::max(0.0f, of(lfo::mult)));
                const std::string name = rank < info.values.size() ? info.values[rank] : std::string{};
                const std::string base = name.substr(0, std::min<std::size_t>(3, name.size()));
                const std::string factor = name.size() > 3 ? name.substr(3) : std::string{};
                box();
                pen.screen.text(pen.x0 + cx - Screen::textWidth(base) / 2, pen.y0 + boxTop + 5, base);
                pen.screen.text(pen.x0 + cx - Screen::textWidth(factor) / 2, pen.y0 + boxTop + 15, factor);
                return;
            }
            if (t.field == lfo::fade)
            {
                // Sans fondu : une croix sur un pointille. Sinon la rampe : montante
                // pour un fondu entrant (negatif), descendante pour un sortant.
                const float fade = of(lfo::fade);
                box();
                if (fade == 0.0f)
                {
                    for (int k = -2; k <= 2; ++k)
                    {
                        pen.set(cx + k, H / 2 - 1 + k);
                        pen.set(cx + k, H / 2 - 1 - k);
                    }
                    for (int x = boxLeft + 4; x < boxLeft + boxWide - 3; x += 2)
                        pen.set(x, boxTop + boxTall - 4);
                    return;
                }
                const float span = std::abs(fade);
                inside.curve([=](float x) {
                    const float in = std::min(1.0f, x / span);
                    return fade < 0.0f ? in : 1.0f - in;
                });
                return;
            }
            if (t.field == lfo::mode)
            {
                // Le parcours du LFO apres une note : libre, relance, tenu, un
                // cycle, un demi-cycle ; le triangle marque la note.
                const int mode = static_cast<int>(of(lfo::mode));
                box();
                inside.curve([mode](float x) {
                    const float wave = 0.5f + 0.42f * std::sin(2.0f * pi * 2.0f * x);
                    switch (mode)
                    {
                        case lfo::hld: return x < 0.33f ? 0.8f : (x < 0.66f ? 0.3f : 0.6f);
                        case lfo::one: return x < 0.5f ? wave : 0.5f;
                        case lfo::hlf: return x < 0.25f ? wave : 0.5f;
                        default: return wave;
                    }
                });
                if (mode != lfo::fre)
                    for (int k = 0; k < 3; ++k)
                        pen.fill(boxLeft + 4 + k, boxTop + boxTall - 3 - (2 - k), 5 - 2 * k, 1);
                return;
            }
            // WAVE et SPH : la forme entre deux accolades, depuis la phase de
            // depart ; un petit carre au debut quand elle part d'un passage par zero.
            const auto brace = [&](int x, int side) {
                pen.fill(x, 3, 1, H / 2 - 4);
                pen.fill(x, H / 2 + 1, 1, H / 2 - 4);
                pen.set(x - side, H / 2);
                pen.set(x + side, 2);
                pen.set(x + side, H - 3);
            };
            brace(1, 1);
            brace(pen.w - 2, -1);
            const Pen curve{pen.screen, pen.x0 + lfoInset, pen.y0, pen.w - 2 * lfoInset, H};
            const auto at = [&](float p) {
                // Forme a pas : la liste du patch, un palier par pas.
                if (shape != lfo::step)
                    return lfoShape(shape, p);
                return steps.count > 0 ? steps.values[static_cast<std::size_t>(std::clamp(static_cast<int>(p * static_cast<float>(steps.count)), 0, steps.count - 1))] : 0.0f;
            };
            // La largeur du dessin vaut une mesure : la forme s'y repete selon
            // SPD x MULT (128 = un cycle par mesure), a l'envers si SPD est
            // negatif, 8 cycles au plus ; a l'arret, un pointille.
            const float cycles = std::clamp(lfoCycles(patch, t.index), -8.0f, 8.0f);
            if (cycles == 0.0f)
                return curve.curve([](float) { return 0.5f; }, true);
            curve.curve([&](float x) {
                float p = start + cycles * x * 0.999f;
                p -= std::floor(p);
                return 0.5f + 0.46f * at(p);
            });
            if (std::abs(at(start - std::floor(start))) < 0.05f)
                curve.fill(0, H / 2 - 1, 3, 3);
        }

        // ---- Filtre ------------------------------------------------------

        struct Family
        {
            enum Shape { flat, low, band, high, notch, comb, vowel, steps, morphBand, morphNotch } shape = flat;
            int poles = 2;
        };

        Family familyOf(int type)
        {
            switch (type)
            {
                case flt::lp1pole: return {Family::low, 1};
                case flt::fat12:
                case flt::ldr12:
                case flt::ms20lp:
                case flt::lpStn:
                case flt::lpGate:
                case flt::diode12:
                case flt::lpCWarp:
                case flt::lpRWarp: return {Family::low, 2};
                case flt::lp3ler: return {Family::low, 3};
                case flt::ldr24:
                case flt::fat24:
                case flt::diode24: return {Family::low, 4};
                case flt::lp8pole: return {Family::low, 8};
                case flt::ms20hp:
                case flt::hpStn: return {Family::high, 2};
                case flt::hp3ler: return {Family::high, 3};
                case flt::bp3ler:
                case flt::bpStn:
                case flt::bpCWarp:
                case flt::bpRWarp: return {Family::band, 2};
                case flt::svfBand: return {Family::morphBand, 2};
                case flt::svfNotch: return {Family::morphNotch, 2};
                case flt::combPos:
                case flt::combNeg: return {Family::comb, 2};
                case flt::snh: return {Family::steps, 2};
                case flt::vowel: return {Family::vowel, 2};
                default: return {}; // OFF, passe-tout : le niveau ne bouge pas
            }
        }

        // Courbe de reponse dessinee, pas mesuree : abscisse en octaves de 20 Hz
        // a 20 kHz, 60 dB sur la hauteur, pente selon le nombre de poles, bosse
        // a la coupure selon res (18 dB a fond).
        // `emblem` (case TYP) : le pictogramme du type, sa forme a une coupure
        // au milieu et une resonance moyenne, quels que soient CUT et RES : il
        // dit le type (pente selon les poles, bande, creux, peigne, voyelles),
        // la courbe large a cote dit le reglage.
        void drawFilter(const Pen& pen, const Patch& patch, const Target& t, bool emblem = false)
        {
            const auto of = [&](flt::Param p) { return value(patch, param::ofFilter(t.index, p)); };
            const int type = static_cast<int>(of(flt::type));
            const Family family = familyOf(type);
            const float res = emblem ? 0.35f : of(flt::res);
            const float morph = of(flt::morph);
            const float span = std::log2(flt::maxHz / flt::minHz);              // octaves sur la largeur
            const float cut = emblem ? 0.5f * span : std::log2(std::max(flt::minHz, of(flt::cutoff)) / flt::minHz); // octaves depuis 20 Hz

            if (family.shape == Family::flat)
                return pen.curve([](float) { return 0.6f; }, type == flt::off);
            if (family.shape == Family::steps) // echantillonneur-bloqueur : des paliers, plus serres quand la cadence monte
            {
                const float count = 3.0f + 13.0f * cut / span;
                return pen.curve([=](float x) { return 0.5f + 0.4f * std::sin(2.0f * pi * (std::floor(x * count) + 0.5f) / count); });
            }

            const auto db = [](float ratio, int poles) { return -10.0f * std::log10(1.0f + std::pow(ratio, 2.0f * static_cast<float>(poles))); };
            const auto bump = [=](float octaves) { return 18.0f * res * std::exp(-8.0f * octaves * octaves); };
            pen.curve([=](float x)
                      {
                          const float octaves = x * span - cut; // distance a la coupure
                          const float ratio = std::pow(2.0f, octaves);
                          const float lowDb = db(ratio, family.poles);
                          const float highDb = db(1.0f / ratio, family.poles);
                          const float bandDb = lowDb + highDb + 6.0f;
                          const float notchDb = std::max(-60.0f, 20.0f * std::log10(std::min(1.0f, std::abs(octaves) * 1.5f) + 1.0e-3f));
                          float gain = 0.0f;
                          switch (family.shape)
                          {
                              case Family::low: gain = lowDb; break;
                              case Family::high: gain = highDb; break;
                              case Family::band: gain = bandDb; break;
                              case Family::notch: gain = notchDb; break;
                              case Family::morphBand:
                              case Family::morphNotch:
                              {
                                  const float middle = family.shape == Family::morphBand ? bandDb : notchDb;
                                  gain = morph < 0.5f ? lowDb + (middle - lowDb) * 2.0f * morph : middle + (highDb - middle) * (2.0f * morph - 1.0f);
                                  break;
                              }
                              case Family::comb: // dents a partir de la hauteur du peigne, creusees par res
                                  return 0.6f - (0.15f + 0.35f * res) * (0.5f - 0.5f * std::cos(2.0f * pi * std::pow(2.0f, octaves)));
                              case Family::vowel: // trois formants qui glissent avec morph
                              {
                                  float sumDb = -30.0f;
                                  for (const float centre : {0.38f, 0.58f, 0.74f})
                                  {
                                      const float d = (x - centre - 0.12f * (morph - 0.5f)) * 14.0f;
                                      sumDb = std::max(sumDb, -30.0f * d * d);
                                  }
                                  return 0.6f + sumDb / 60.0f;
                              }
                              default: break;
                          }
                          return 0.6f + (gain + bump(octaves)) / 60.0f;
                      });
        }

        // ---- Matrice -----------------------------------------------------

        // Grille 4 x 4 a gauche : une ligne par source, une colonne par cible,
        // un carre par case, cote selon la profondeur. PHASE : plein ; SYNC :
        // cadre ; RING : damier. Case a zero : un point. A droite, les 4
        // niveaux de sortie en barres.
        void drawMatrix(const Pen& pen, const Patch& patch)
        {
            const MatrixState m = patch.matrices.at(value(patch, param::matrixPosition));
            constexpr int cell = 7;
            for (int source = 0; source < numOps; ++source)
                for (int target = 0; target < numOps; ++target)
                {
                    const auto c = static_cast<std::size_t>(cellIndex(source, target));
                    const int cx = target * cell + cell / 2;
                    const int cy = source * cell + cell / 2;
                    const float depth = std::clamp(m.depth[c], 0.0f, 1.0f);
                    if (depth <= 0.0f)
                    {
                        pen.set(cx, cy);
                        continue;
                    }
                    const int half = std::clamp(static_cast<int>(std::lround(depth * 3.0f)), 1, 3); // cote 3, 5 ou 7
                    const int side = 2 * half + 1;
                    switch (m.type[c])
                    {
                        case CellType::phase: pen.fill(cx - half, cy - half, side, side); break;
                        case CellType::sync: pen.frame(cx - half, cy - half, side, side); break;
                        case CellType::ring:
                            for (int j = -half; j <= half; ++j)
                                for (int i = -half; i <= half; ++i)
                                    if ((i + j) % 2 == 0)
                                        pen.set(cx + i, cy + j);
                            break;
                    }
                }
            for (int o = 0; o < numOps; ++o)
            {
                const int x = 34 + o * 6;
                pen.set(x + 1, H - 1); // pied de la barre, meme a zero
                pen.set(x + 2, H - 1);
                pen.bar(x, 4, std::clamp(m.out[static_cast<std::size_t>(o)], 0.0f, 1.0f) * static_cast<float>(H));
            }
        }

        // ---- Niveau et place ---------------------------------------------

        float normalized(int id, const Patch& patch)
        {
            const ParamInfo& info = infoOf(id);
            return info.max > info.min ? (value(patch, id) - info.min) / (info.max - info.min) : 0.0f;
        }

        void drawLevel(const Pen& pen, float level)
        {
            pen.dots(H - 1);
            pen.bar(W / 2 - 8, 16, level * static_cast<float>(H));
        }

        // Le noeud papillon de la Digitakt II : deux triangles en contour,
        // pointes au centre. Le cote vers lequel le son part se remplit depuis
        // le centre, jusqu'au trait de position ; au centre, le noeud seul.
        void drawPan(const Pen& pen, float place)
        {
            constexpr int cx = W / 2, cy = H / 2, reach = 22, half = 9; // demi-largeur et demi-hauteur du noeud
            const auto spread = [](int dx) { return (std::abs(dx) * half + reach / 2) / reach; }; // demi-hauteur a dx du centre
            for (int dx = -reach; dx <= reach; ++dx)
            {
                const int s = spread(dx);
                pen.set(cx + dx, cy - s);
                pen.set(cx + dx, cy + s);
            }
            pen.fill(cx - reach, cy - half, 1, 2 * half + 1);
            pen.fill(cx + reach, cy - half, 1, 2 * half + 1);
            pen.fill(cx - 1, cy - 1, 3, 3); // le noeud
            const int at = static_cast<int>(std::lround((std::clamp(place, 0.0f, 1.0f) * 2.0f - 1.0f) * static_cast<float>(reach)));
            for (int dx = std::min(0, at); dx <= std::max(0, at); ++dx)
                pen.fill(cx + dx, cy - spread(dx), 1, 2 * spread(dx) + 1);
            if (at != 0) // le trait de position depasse du noeud
                pen.fill(cx + at, cy - half - 2, 1, 2 * half + 5);
        }

        // ---- Texte -------------------------------------------------------

        // Dans les signes de l'ecran : capitales, signes absents retires.
        std::string shown(std::string_view text, std::size_t most = 9)
        {
            std::string out;
            for (const char c : text)
            {
                const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
                if (Screen::hasGlyph(upper) && out.size() < most)
                    out += upper;
            }
            return out;
        }

        std::string number(const char* format, double v)
        {
            char buffer[24];
            std::snprintf(buffer, sizeof buffer, format, v);
            return buffer;
        }

        std::string hertz(float hz)
        {
            return hz >= 1000.0f ? number("%.1fK", static_cast<double>(hz) / 1000.0) : number("%.0f", static_cast<double>(hz));
        }

        std::string seconds(float s)
        {
            return s < 1.0f ? number("%.0fMS", static_cast<double>(s) * 1000.0) : number("%.1fS", static_cast<double>(s));
        }

        std::string choice(int id, const Patch& patch)
        {
            const ParamInfo& info = infoOf(id);
            const auto at = static_cast<std::size_t>(std::max(0.0f, value(patch, id)));
            return at < info.values.size() ? info.values[at] : std::string{};
        }

        // Valeur d'un reglage continu sans unite, ecrite comme sur les machines
        // Elektron (ARBITRAGES.md, slice 14, arbitrage du 2026-12-26) : de 0 a
        // 127 pour une plage qui part de 0 (niveau, dose, resonance), de -64 a
        // 63 pour une plage symetrique de -1 a 1 (panoramique, profondeur).
        // Vide pour un reglage qui garde son unite (duree, Hz, demi-tons,
        // suivi de clavier) : l'appelant l'ecrit. Le patch garde ses unites.
        std::string elektron(int id, const Patch& patch)
        {
            // Case ou sortie de la matrice (slice 8.G) : de 0 a 127.
            if (isMatrix(id))
                return number("%.0f", std::round(static_cast<double>(std::clamp(valueOf(patch, id), 0.0f, 1.0f)) * 127.0));
            const ParamInfo& info = infoOf(id);
            if (isStep(id) || !info.continuous || info.octaves)
                return {};
            const float v = value(patch, id);
            if (const int c = fxCaseOf(id); c >= 0)
            {
                // Case d'effet : de -64 a 63 pour un effet a deux sens (FILT, GAIN, LFO), sinon de 0 a 127.
                const auto type = static_cast<std::size_t>(value(patch, param::ofFx(c, efx::type)));
                const bool bipolar = type >= 1 && type <= effectTable().size() && effectTable()[type - 1].bipolar;
                return bipolar ? number("%+.0f", std::clamp(std::round(static_cast<double>(v) * 64.0), -64.0, 63.0))
                               : number("%.0f", std::round(static_cast<double>(std::clamp(v, 0.0f, 1.0f)) * 127.0));
            }
            if (info.min == 0.0f && info.max <= 1.0f)
                return number("%.0f", std::round(static_cast<double>(std::clamp(v / info.max, 0.0f, 1.0f)) * 127.0));
            if (info.min == -1.0f && info.max == 1.0f)
                return number("%+.0f", std::clamp(std::round(static_cast<double>(v) * 64.0), -64.0, 63.0));
            return {};
        }

        // Valeur en clair d'un reglage sans ecriture propre : a la maniere
        // Elektron s'il est sans unite, sinon le nombre.
        std::string plain(int id, const Patch& patch)
        {
            if (std::string text = elektron(id, patch); !text.empty())
                return text;
            const ParamInfo& info = infoOf(id);
            return number(info.max - info.min > 4.0f ? "%.0f" : "%.2f", static_cast<double>(value(patch, id)));
        }
    }

    namespace
    {
        // ---- Effets et bus (slice 8.E.2) ---------------------------------

        // Rang d'un reglage a crans (fx.dist.type...), borne a ses n crans, comme PartFx.
        int rank(const Patch& patch, int id, int n) { return std::clamp(static_cast<int>(std::lround(value(patch, id))), 0, n - 1); }

        // Ecart entre deux echos, en colonnes : le temps du delay du bus sur une mesure.
        int echoStep(const Patch& patch, int w = W)
        {
            const int steps = std::clamp(static_cast<int>(std::lround(value(patch, busFirst + bus::delayTime))), 1, bus::timeSteps);
            return std::max(2, w * steps / bus::timeSteps);
        }


        // DIST : la courbe de transfert mesuree sur fx::Dist lui-meme. Un
        // sinus de 100 Hz au niveau d'une note seule (0,2) traverse l'effet ;
        // chaque echantillon de la derniere periode pose un point, entree en
        // abscisse, sortie en ordonnee (ramenee a sa crete). Un type sans
        // memoire trace une courbe ; un type a memoire (OVDR, ZERO SQ, STOMP),
        // une boucle fine. Drive a 0 : hors circuit, diagonale pointillee.
        void drawDist(const Pen& pen, int type, float drive, float bias)
        {
            for (int i = 0; i < W; i += 3) // axe du zero
                pen.set(i, H / 2);
            if (drive <= 0.0f)
                return pen.curve([](float x) { return x; }, true);
            constexpr int period = 480, periods = 6; // 100 Hz a 48 kHz
            constexpr float level = 0.2f;
            fx::Dist dist;
            dist.prepare(sampleRate);
            dist.update(drive, type, 1.0f, bias);
            std::array<float, period * periods> in{}, out{};
            for (std::size_t n = 0; n < in.size(); ++n)
            {
                in[n] = level * std::sin(2.0f * pi * static_cast<float>(n % period) / static_cast<float>(period));
                float left = in[n], right = in[n];
                dist.process(left, right);
                out[n] = left;
            }
            const std::size_t from = in.size() - period, late = static_cast<std::size_t>(fx::Dist::latency());
            float peak = 1.0e-6f;
            for (std::size_t n = from; n < in.size(); ++n)
                peak = std::max(peak, std::abs(out[n]));
            for (std::size_t n = from; n < in.size(); ++n)
            {
                const float x = 0.5f + 0.5f * in[n - late] / level;
                const float y = 0.5f + 0.48f * out[n] / peak;
                pen.set(static_cast<int>(std::lround(x * static_cast<float>(W - 1))), static_cast<int>(std::lround((1.0f - y) * static_cast<float>(H - 1))));
            }
        }

        // CLIP (slice 31.A) : un sinus ecrete. Le seuil descend avec la case
        // (dessine de la crete a un cinquieme de la crete), le coude, la
        // forme et l'asymetrie sont ceux de la page. A 0 : sinus pointille.
        void drawClip(const Pen& pen, const Patch& patch, float amount)
        {
            for (int i = 0; i < pen.w; i += 3) // axe du zero
                pen.set(i, H / 2);
            if (amount <= 0.0f)
                return pen.curve([](float x) { return 0.5f + 0.45f * std::sin(2.0f * pi * x); }, true);
            const float knee = value(patch, param::fxClipKnee), asym = value(patch, param::fxClipAsym);
            const int shape = rank(patch, param::fxClipShape, fx::clip::shapes);
            const float threshold = 1.0f - 0.8f * std::clamp(amount, 0.0f, 1.0f);
            const float lowered = threshold * (1.0f - 0.75f * std::abs(std::clamp(asym, -1.0f, 1.0f))); // 12 dB a fond
            const float high = asym < 0.0f ? lowered : threshold, low = asym > 0.0f ? lowered : threshold;
            pen.curve([=](float x)
                      {
                          const float s = std::sin(2.0f * pi * x);
                          const float y = s >= 0.0f ? high * fx::clip::curve(s / high, knee, shape) : -low * fx::clip::curve(-s / low, knee, shape);
                          return 0.5f + 0.45f * y;
                      });
        }

        // Les reglages d'EQ d'un patch, doses par amount.
        fx::Eq::Settings eqOf(const Patch& patch, float amount)
        {
            return {amount, value(patch, param::fxEqLowFreq), value(patch, param::fxEqLowGain), value(patch, param::fxEqMidFreq), value(patch, param::fxEqMidGain),
                    value(patch, param::fxEqMidQ), value(patch, param::fxEqHighFreq), value(patch, param::fxEqHighGain), value(patch, param::fxEqGain)};
        }

        // EQ (slice 31.B) : la courbe jouee, de 20 Hz a 20 kHz, +/- 15 dB de
        // haut en bas. A 0 : la ligne plate, en pointille.
        void drawEq(const Pen& pen, const Patch& patch, float amount)
        {
            if (amount <= 0.0f)
                return pen.curve([](float) { return 0.5f; }, true);
            const fx::Eq::Settings settings = eqOf(patch, std::clamp(amount, 0.0f, 1.0f));
            pen.curve([&settings](float x)
                      {
                          const double hz = 20.0 * std::pow(1000.0, static_cast<double>(x));
                          return 0.5f + static_cast<float>(fx::Eq::responseDb(settings, hz, sampleRate)) / 30.0f;
                      });
        }

        // La case d'effet c : le dessin de l'effet qu'elle porte.
        void drawEffect(const Pen& pen, const Patch& patch, int c)
        {
            namespace fi = screen::fxicon;
            const int type = static_cast<int>(value(patch, param::ofFx(c, efx::type)));
            const float v = value(patch, param::ofFx(c, efx::value));
            switch (type)
            {
                case efx::off: // case libre : cadre pointille
                    for (int i = 0; i < W; i += 2)
                    {
                        pen.set(i, 0);
                        pen.set(i, H - 1);
                    }
                    for (int j = 0; j < H; j += 2)
                    {
                        pen.set(0, j);
                        pen.set(W - 1, j);
                    }
                    break;
                case efx::filt: fi::filt(pen, v, 100.0f * value(patch, param::fxFiltRes)); break;
                case efx::kill: fi::kill(pen, v); break;
                case efx::lofi: fi::lofi(pen, v); break;
                case efx::comb: fi::comb(pen, v, rank(patch, param::fxCombNote, fx::comb::notes)); break;
                case efx::chor: fi::chor(pen, v, 0.0f); break;
                case efx::noise: fi::noise(pen, std::max(0.0f, v), rank(patch, param::fxNoiseType, fx::noise::types)); break;
                case efx::gain: fi::gain(pen, v); break;
                case efx::dly: fi::echoes(pen, std::max(0.0f, v), value(patch, busFirst + bus::delayFeedback), echoStep(patch), false); break;
                case efx::rev: fi::rev(pen, std::max(0.0f, v)); break;
                case efx::dist: drawDist(pen, rank(patch, param::fxDistType, fx::dist::types), v, value(patch, param::fxDistBias)); break;
                case efx::clip: drawClip(pen, patch, v); break;
                case efx::eq: drawEq(pen, patch, v); break;
                default: drawLevel(pen, std::clamp(std::abs(v), 0.0f, 1.0f)); break; // effet sans dessin : sa valeur en barre
            }
        }

        // Un ancien second sur la page de son effet (slice 26.B) : sa
        // vignette d'avant, celle de miss-track. DIST : la courbe de la
        // forme a la dose de sa case, a mi-course si aucune case ne la porte.
        void drawSecond(const Pen& pen, const Patch& patch, int id)
        {
            namespace fi = screen::fxicon;
            if (id == param::fxCombNote)
                fi::comb2(pen, rank(patch, id, fx::comb::notes));
            else if (id == param::fxNoiseType)
                fi::noise2(pen, rank(patch, id, fx::noise::types));
            else if (id == param::fxChorRate)
                fi::chor2(pen, normalized(id, patch));
            else if (id == param::fxDistType)
            {
                float dose = 0.5f;
                for (int c = 0; c < efx::cases; ++c)
                    if (static_cast<int>(value(patch, param::ofFx(c, efx::type))) == efx::dist)
                    {
                        dose = value(patch, param::ofFx(c, efx::value));
                        break;
                    }
                drawDist(pen, rank(patch, id, fx::dist::types), dose, value(patch, param::fxDistBias));
            }
        }

        // Un reglage du bus : les echos du delay, la queue de la reverbe.
        void drawBus(const Pen& pen, const Patch& patch, int b)
        {
            namespace fi = screen::fxicon;
            if (b == bus::delayTime)
                fi::echoes(pen, 1.0f, value(patch, busFirst + bus::delayFeedback), echoStep(patch, pen.w), false);
            else if (b == bus::reverbTime)
                fi::rev(pen, 0.25f + 0.75f * normalized(busFirst + b, patch));
            else if (b == bus::chorusSpeed)
                fi::chor2(pen, normalized(busFirst + b, patch));
        }
    }

    namespace
    {
        // ---- Resonateur (slice 8.E.3) ------------------------------------

        void drawResonator(const Pen& pen, const Patch& patch, int id)
        {
            const float v = std::clamp(value(patch, id), 0.0f, 1.0f);
            if (id == param::resoDamping)
            {
                // L'extinction : 0 s'eteint vite, 1 sonne longtemps.
                pen.dots(H - 1);
                const float rate = 14.0f - 13.0f * v;
                pen.curve([rate](float x) { return std::exp(-rate * x); });
            }
            else if (id == param::resoBrightness)
            {
                // La pente du spectre : 12 partiels, les aigus plus bas quand le son est sombre.
                pen.dots(H - 1);
                for (int n = 0; n < 12; ++n)
                    pen.bar(2 + n * 4, 2, std::max(1.0f, static_cast<float>(H) * std::exp(-0.45f * static_cast<float>(n) * (1.0f - v))));
            }
            else
            {
                // Le point d'excitation : une corde tendue entre deux chevalets, tiree a cet endroit.
                const int base = H - 4, top = 3;
                const int at = 3 + static_cast<int>(std::lround(v * static_cast<float>(W - 7)));
                pen.fill(0, base - 3, 2, 7);
                pen.fill(W - 2, base - 3, 2, 7);
                pen.curve([&](float x)
                          {
                              const float px = x * static_cast<float>(W - 1);
                              const float a = static_cast<float>(at);
                              const float rise = px <= a ? px / std::max(1.0f, a) : (static_cast<float>(W - 1) - px) / std::max(1.0f, static_cast<float>(W - 1) - a);
                              const float y = static_cast<float>(base) - rise * static_cast<float>(base - top);
                              return 1.0f - y / static_cast<float>(H - 1);
                          });
                pen.fill(at - 1, top - 1, 3, 3);
            }
        }

        // Dessins propres a un reglage (retours du 2026-12-26) :
        //  - DRV d'un filtre : la courbe de transfert, droite a 0 (pointille),
        //    de plus en plus ecrasee ;
        //  - ENV : la silhouette d'une enveloppe au-dessus de la ligne du
        //    milieu (profondeur positive, la coupure monte) ou dessous ;
        //  - KEY : la coupure selon la note, une droite dont la pente suit le
        //    reglage, sur un clavier ; a plat (pointille) sans suivi ;
        //  - STRC du resonateur : huit partiels, serres vers le grave ou
        //    etires vers l'aigu.
        void drawShape(const Pen& pen, const Patch& patch, int id)
        {
            const float v = value(patch, id);
            if (id == param::resoStructure)
            {
                pen.dots(H - 1);
                const float stretch = 0.5f + 1.5f * std::clamp(v, 0.0f, 1.0f);
                for (int k = 1; k <= 8; ++k)
                {
                    const float place = std::pow(static_cast<float>(k) / 8.0f, stretch);
                    const int x = 1 + static_cast<int>(std::lround(place * static_cast<float>(W - 4)));
                    pen.bar(x, 2, static_cast<float>(H) * (1.0f - 0.09f * static_cast<float>(k - 1)));
                }
                return;
            }
            const Target t = targetOf(id);
            if (t.field == flt::drive)
            {
                const float gain = 1.0f + 9.0f * std::clamp(v, 0.0f, 1.0f);
                pen.fill(W / 2, 2, 1, H - 4); // les axes
                pen.dots(H / 2);
                pen.curve([gain](float x) { return 0.5f + 0.45f * std::tanh(gain * (2.0f * x - 1.0f)) / std::tanh(gain); }, v <= 0.0f);
                return;
            }
            if (t.field == flt::env)
            {
                const float depth = std::clamp(v, -1.0f, 1.0f);
                pen.dots(H / 2);
                if (depth == 0.0f)
                    return;
                pen.curve([depth](float x)
                          {
                              // Attaque, chute, tenue, relachement.
                              const float e = x < 0.15f ? x / 0.15f
                                            : x < 0.45f ? 1.0f - 0.5f * (x - 0.15f) / 0.3f
                                            : x < 0.75f ? 0.5f
                                            : 0.5f * (1.0f - x) / 0.25f;
                              return 0.5f + 0.46f * depth * e;
                          });
                return;
            }
            // KEY : de -2 a 2, 1 = un demi-ton par demi-ton.
            const float slope = std::clamp(v / 2.0f, -1.0f, 1.0f);
            for (int x = 2; x < W - 2; x += 7) // les touches
                pen.fill(x, H - 4, 5, 3);
            pen.curve([slope](float x) { return 0.55f + 0.4f * slope * (2.0f * x - 1.0f); }, slope == 0.0f);
        }
    }

    namespace
    {
        // ---- Pictogrammes des modeles (source, resonateur) ----------------
        // Un dessin par modele au lieu de son nom en gros ; le nom reste en
        // clair sous la case. Traits a la main, dans la zone de 58 x 28.

        void line(const Pen& pen, int xa, int ya, int xb, int yb)
        {
            const int steps = std::max({std::abs(xb - xa), std::abs(yb - ya), 1});
            for (int i = 0; i <= steps; ++i)
                pen.set(xa + static_cast<int>(std::lround(static_cast<float>((xb - xa) * i) / static_cast<float>(steps))),
                        ya + static_cast<int>(std::lround(static_cast<float>((yb - ya) * i) / static_cast<float>(steps))));
        }

        // Ellipse en contour, ou la part de l'angle de `from` a `to` (en tours).
        void ring(const Pen& pen, int cx, int cy, float rx, float ry, float from = 0.0f, float to = 1.0f)
        {
            const int steps = static_cast<int>(8.0f * (rx + ry));
            for (int i = 0; i <= steps; ++i)
            {
                const float a = 2.0f * pi * (from + (to - from) * static_cast<float>(i) / static_cast<float>(steps));
                pen.set(cx + static_cast<int>(std::lround(rx * std::cos(a))), cy + static_cast<int>(std::lround(ry * std::sin(a))));
            }
        }

        void disc(const Pen& pen, int cx, int cy, int r)
        {
            for (int y = -r; y <= r; ++y)
                for (int x = -r; x <= r; ++x)
                    if (x * x + y * y <= r * r + r / 2)
                        pen.set(cx + x, cy + y);
        }

        // Corde tendue de xa a xb, en fuseau de `lobes` ventres : les deux
        // positions extremes de la vibration.
        void spindle(const Pen& pen, int xa, int xb, int y, float swing, int lobes)
        {
            for (int x = xa; x <= xb; ++x)
            {
                const float t = static_cast<float>(x - xa) / static_cast<float>(xb - xa);
                const int d = static_cast<int>(std::lround(swing * std::abs(std::sin(pi * static_cast<float>(lobes) * t))));
                pen.set(x, y - d);
                pen.set(x, y + d);
            }
        }

        // Tirage fixe de 0 a 1 : les nuages de points ne changent pas d'un rendu a l'autre.
        float scatter(int i)
        {
            auto h = static_cast<std::uint32_t>(i) * 2654435761u;
            h ^= h >> 15;
            h *= 2246822519u;
            h ^= h >> 13;
            return static_cast<float>(h & 0xffffu) / 65535.0f;
        }

        // Six operateurs FM en `rows` rangees de la base au sommet, relies de proche en proche.
        void fmStack(const Pen& pen, std::initializer_list<int> rows)
        {
            const int count = static_cast<int>(rows.size());
            const int pitch = count > 2 ? 9 : 12;
            int r = 0;
            int below = 0;
            for (const int n : rows)
            {
                const int y = H - 7 - r * pitch;
                for (int k = 0; k < n; ++k)
                {
                    const int x = W / 2 - (n * 12 - 6) / 2 + k * 12;
                    pen.frame(x, y, 6, 6);
                    if (r == 0)
                        pen.fill(x + 2, y + 2, 2, 2); // porteuse : celle qu'on entend
                    else
                    {
                        const int target = W / 2 - (below * 12 - 6) / 2 + std::min(k, below - 1) * 12;
                        line(pen, x + 3, y + 6, target + 3, y + pitch - 1);
                    }
                }
                below = n;
                ++r;
            }
        }

        void drawSourceModel(const Pen& pen, int model)
        {
            const int cx = W / 2;
            switch (model)
            {
                case src::kick: // grosse caisse de face : fut, peau, pieds, et la mailloche
                    ring(pen, cx - 4, 13, 12.0f, 12.0f);
                    ring(pen, cx - 4, 13, 8.0f, 8.0f);
                    disc(pen, cx - 4, 13, 2);
                    line(pen, cx - 13, 23, cx - 16, 27);
                    line(pen, cx + 5, 23, cx + 8, 27);
                    line(pen, cx + 12, 26, cx + 20, 10);
                    disc(pen, cx + 20, 9, 2);
                    break;
                case src::snare: // caisse claire de profil, timbre en zigzag, deux baguettes
                    pen.frame(cx - 16, 12, 32, 12);
                    for (int x = cx - 14; x < cx + 13; x += 6)
                    {
                        line(pen, x, 22, x + 3, 14);
                        line(pen, x + 3, 14, x + 6, 22);
                    }
                    line(pen, cx - 20, 2, cx - 2, 10);
                    line(pen, cx + 20, 2, cx + 2, 10);
                    break;
                case src::hat: // charleston : deux cymbales face a face sur leur pied
                    line(pen, cx, 2, cx, 27);
                    line(pen, cx - 16, 12, cx, 8);
                    line(pen, cx, 8, cx + 16, 12);
                    line(pen, cx - 16, 14, cx, 18);
                    line(pen, cx, 18, cx + 16, 14);
                    line(pen, cx - 8, 27, cx + 8, 27);
                    break;
                case src::grain: // trois grains : une onde sous sa fenetre
                    pen.curve([](float x)
                              {
                                  const float g = x * 3.0f - std::floor(x * 3.0f);
                                  const float window = 0.5f - 0.5f * std::cos(2.0f * pi * g);
                                  return 0.5f + 0.45f * window * window * std::sin(2.0f * pi * 5.0f * g);
                              });
                    break;
                case src::swarm: // nuee : des chevrons en vol
                    for (int i = 0; i < 9; ++i)
                    {
                        const int x = 6 + static_cast<int>(scatter(i) * 44.0f);
                        const int y = 4 + static_cast<int>(scatter(i + 40) * 18.0f);
                        line(pen, x - 3, y + 2, x, y);
                        line(pen, x, y, x + 3, y + 2);
                    }
                    break;
                case src::speech: // bulle de parole et ses trois points
                    pen.frame(cx - 18, 3, 36, 16);
                    line(pen, cx - 8, 19, cx - 12, 25);
                    line(pen, cx - 12, 25, cx - 2, 19);
                    for (int k = -1; k <= 1; ++k)
                        pen.fill(cx + k * 8 - 1, 10, 3, 3);
                    break;
                case src::noise: // bruit : des hauteurs tirees au sort
                    for (int x = 2; x < W - 2; ++x)
                    {
                        const int tall = 1 + static_cast<int>(scatter(x + 100) * 11.0f);
                        if (x % 2 == 0)
                            pen.fill(x, 14 - tall, 1, 2 * tall);
                    }
                    break;
                case src::particle: // poussiere : des grains epars, gros et fins
                    for (int i = 0; i < 26; ++i)
                    {
                        const int x = 3 + static_cast<int>(scatter(i + 200) * 51.0f);
                        const int y = 2 + static_cast<int>(scatter(i + 300) * 23.0f);
                        const int size = i % 5 == 0 ? 3 : (i % 2 == 0 ? 2 : 1);
                        pen.fill(x, y, size, size);
                    }
                    break;
                case src::chord: // accord : trois notes empilees sur une portee
                    for (int y = 4; y <= 24; y += 5)
                        for (int x = 4; x < W - 4; ++x)
                            pen.set(x, y);
                    for (const int y : {19, 14, 9})
                    {
                        pen.fill(cx - 4, y - 2, 7, 4); // un rang vide entre deux tetes
                        pen.fill(cx - 5, y - 1, 9, 2);
                    }
                    line(pen, cx + 4, 19, cx + 4, 0);
                    break;
                case src::additive: // additif : les harmoniques en barres qui decroissent
                    pen.dots(H - 1);
                    for (int k = 0; k < 9; ++k)
                        pen.bar(3 + k * 6, 3, static_cast<float>(H) * (k % 3 == 2 ? 0.75f : 1.0f) / (1.0f + 0.45f * static_cast<float>(k)));
                    break;
                case src::pluckedString: // corde pincee : tiree en pointe par un mediator
                    pen.fill(3, 8, 2, 14);
                    pen.fill(W - 5, 8, 2, 14);
                    line(pen, 5, 15, 20, 6);
                    line(pen, 20, 6, W - 6, 15);
                    for (int x = 6; x < W - 6; x += 2)
                        pen.set(x, 15);
                    line(pen, 17, 0, 20, 5);
                    line(pen, 23, 0, 20, 5);
                    line(pen, 17, 0, 23, 0);
                    break;
                case src::modal: // modal : une cloche et son battant
                    ring(pen, cx, 16, 9.0f, 14.0f, 0.5f, 1.0f);
                    line(pen, cx - 9, 16, cx - 13, 22);
                    line(pen, cx + 9, 16, cx + 13, 22);
                    line(pen, cx - 13, 22, cx + 13, 22);
                    disc(pen, cx, 25, 2);
                    pen.fill(cx - 1, 0, 3, 2);
                    break;
                case src::fm6a: fmStack(pen, {3, 3}); break;    // trois piles de deux
                case src::fm6b: fmStack(pen, {2, 2, 2}); break; // deux piles de trois
                case src::fm6c: fmStack(pen, {3, 2, 1}); break; // pyramide
                case src::chiptune: // puce : un arpege en marches carrees
                {
                    int before = -1;
                    for (int x = 2; x < W - 2; ++x)
                    {
                        const int step = (x - 2) / 14; // 4 notes qui montent
                        const bool high = (x - 2) % 6 < 3;
                        const int y = 22 - step * 5 - (high ? 5 : 0);
                        if (before >= 0)
                            line(pen, x, before, x, y);
                        pen.set(x, y);
                        before = y;
                    }
                    break;
                }
                case src::stringMachine: // clavier a cordes : touches, et les archets au-dessus
                    pen.frame(4, 12, W - 8, 15);
                    for (int k = 1; k < 7; ++k)
                    {
                        const int x = 4 + k * (W - 8) / 7;
                        line(pen, x, 12, x, 26);
                        if (k != 3)
                            pen.fill(x - 2, 12, 4, 9);
                    }
                    for (const int y : {2, 6})
                        for (int x = 6; x < W - 6; ++x)
                            pen.set(x, y + static_cast<int>(std::lround(1.5f * std::sin(static_cast<float>(x) * 0.45f))));
                    break;
                case src::swarmer: // essaim : la barre du principal et ses six voisines, par paires
                    pen.fill(cx - 1, 2, 3, H - 4);
                    for (int k = 1; k <= 3; ++k)
                        for (const int side : {-1, 1})
                            pen.fill(cx + side * (2 + k * k * 2) - 1, 6 + k * 3, 3, H - 8 - k * 3);
                    break;
                case src::fmDrum: // tambour : un fut vu de trois quarts, une baguette
                    ring(pen, cx, 9, 15.0f, 4.0f);
                    ring(pen, cx, 21, 15.0f, 4.0f, 0.0f, 0.5f);
                    line(pen, cx - 15, 9, cx - 15, 21);
                    line(pen, cx + 15, 9, cx + 15, 21);
                    line(pen, cx + 4, 8, cx + 22, 1);
                    break;
                default: pen.dots(H / 2); break; // OFF
            }
        }

        void drawResonatorType(const Pen& pen, int type)
        {
            const int cx = W / 2;
            const auto posts = [&] { pen.fill(2, 6, 2, 17); pen.fill(W - 4, 6, 2, 17); };
            switch (type)
            {
                case reso::modal: // plaque vibrante : figure de Chladni, lignes de noeuds
                    ring(pen, cx, 14, 13.0f, 13.0f);
                    ring(pen, cx, 14, 6.0f, 6.0f);
                    for (int k = 0; k < 13; k += 2)
                    {
                        pen.set(cx - 13 + k, 14);
                        pen.set(cx + 13 - k, 14);
                        pen.set(cx, 1 + k);
                        pen.set(cx, 27 - k);
                    }
                    break;
                case reso::string: // une corde entre deux chevalets, en deux ventres
                    posts();
                    spindle(pen, 4, W - 5, 14, 7.0f, 2);
                    break;
                case reso::sympa: // cordes sympathiques : une corde jouee, les autres qui fremissent
                    posts();
                    spindle(pen, 4, W - 5, 8, 4.0f, 1);
                    for (const int y : {16, 20, 24})
                        for (int x = 4 + y % 3; x < W - 4; x += 3)
                            pen.fill(x, y, 2, 1);
                    break;
                case reso::sympaQ: // les memes, accordees : des frettes en travers
                    posts();
                    for (const int y : {8, 13, 18, 23})
                        line(pen, 4, y, W - 5, y);
                    for (const int x : {14, 26, 36, 44})
                        pen.fill(x, 5, 2, 21);
                    break;
                case reso::fm: // une onde dont la frequence respire
                    pen.curve([](float x) { return 0.5f + 0.42f * std::sin(2.0f * pi * (4.0f * x + 1.1f * std::sin(2.0f * pi * x))); });
                    break;
                case reso::stringRev: // la corde, puis sa trainee qui se disperse
                    pen.fill(2, 6, 2, 17);
                    spindle(pen, 4, 26, 14, 6.0f, 1);
                    pen.fill(27, 6, 2, 17);
                    for (int x = 31; x < W - 1; x += 2)
                    {
                        const float fall = std::exp(-2.0f * static_cast<float>(x - 31) / static_cast<float>(W - 31));
                        const int tall = static_cast<int>(std::lround(12.0f * fall * (0.4f + 0.6f * scatter(x + 500))));
                        pen.fill(x, 14 - tall, 1, 2 * tall + 1);
                    }
                    break;
                default: pen.dots(H / 2); break; // OFF
            }
        }
    }

    const ParamInfo& infoOf(int id)
    {
        if (isMatrix(id))
        {
            static const ParamInfo cell{"matrix.cell", 0.0f, 1.0f, 0.0f, true};
            static const ParamInfo out{"matrix.out", 0.0f, 1.0f, 0.0f, true};
            return isMatrixOut(id) ? out : cell;
        }
        if (isStep(id))
        {
            static const ParamInfo length{"steps.length", 1.0f, static_cast<float>(lfo::maxSteps), 1.0f, false};
            static const ParamInfo step{"steps.value", -lfo::stepSpan, lfo::stepSpan, 0.0f, false};
            return lfo::isLength(id - stepFirst) ? length : step;
        }
        if (isLevel(id))
        {
            static const ParamInfo level{"level", patchlevel::minDb, patchlevel::maxDb, 0.0f, true};
            return level;
        }
        if (isLfoDepth(id)) // la profondeur d'une route
            return paramTable()[static_cast<std::size_t>(param::ofRoute(0))];
        if (isLfoDest(id))
        {
            static const ParamInfo dest{"lfo.dest", -1.0f, static_cast<float>(param::count - 1), -1.0f, false};
            return dest;
        }
        return isBus(id) ? busTable()[static_cast<std::size_t>(id - busFirst)] : paramTable()[static_cast<std::size_t>(id)];
    }

    std::vector<std::vector<int>> offeredDests(const Patch& patch, int route)
    {
        const BlockInfo* model = sourceInfo(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)]));
        const auto offered = [&](int id)
        {
            if (id == param::ofRoute(route))
                return false;
            if (!param::isSourceCase(id))
                return true;
            if (model == nullptr)
                return false;
            const int c = id - param::srcCaseFirst;
            return model->machine() ? caseAt(*model, c) != nullptr
                                    : c < 4 && static_cast<std::size_t>(c) < model->labels.size() && !model->labels[static_cast<std::size_t>(c)].empty();
        };
        std::vector<std::vector<int>> groups;
        for (const DestGroup& group : destGroups())
        {
            std::vector<int> ids;
            for (const int id : group.ids)
                if (offered(id))
                    ids.push_back(id);
            groups.push_back(std::move(ids));
        }
        return groups;
    }

    int mainRoute(const Patch& patch, int lfo)
    {
        for (int r = 0; r < numRoutes; ++r)
            if (patch.routes[static_cast<std::size_t>(r)].source == source::lfo1 + lfo)
                return r;
        return -1;
    }

    int lfoRoutes(const Patch& patch, int lfo)
    {
        int count = 0;
        for (const Route& route : patch.routes)
            count += route.source == source::lfo1 + lfo ? 1 : 0;
        return count;
    }

    float valueOf(const Patch& patch, int id)
    {
        if (isMatrix(id))
            return matrixOf(patch, id - matrixFirst);
        if (isStep(id))
            return stepOf(patch, id - stepFirst);
        if (isLevel(id))
            return patch.levelDb;
        if (isLfoDest(id) || isLfoDepth(id))
        {
            const int r = mainRoute(patch, id - (isLfoDest(id) ? lfoDestFirst : lfoDepthFirst));
            if (r < 0)
                return isLfoDest(id) ? -1.0f : 0.0f;
            return isLfoDest(id) ? static_cast<float>(patch.routes[static_cast<std::size_t>(r)].dest) : patch.params[static_cast<std::size_t>(param::ofRoute(r))];
        }
        if (isBus(id))
            return patch.bus ? (*patch.bus)[static_cast<std::size_t>(id - busFirst)] : busTable()[static_cast<std::size_t>(id - busFirst)].def;
        return patch.params[static_cast<std::size_t>(id)];
    }

    int fxCaseOfType(int id)
    {
        const int at = id - param::fxFirst;
        return at >= 0 && at < efx::cases * efx::count && at % efx::count == efx::type ? at / efx::count : -1;
    }

    int effectTypeOf(int id)
    {
        const int c = fxCaseOf(id);
        return c < 0 ? -1 : param::ofFx(c, efx::type);
    }

    Kind kindOf(int id)
    {
        if (isMatrix(id)) // dessin propre a la case (drawCaseWith)
            return Kind::none;
        if (isStep(id))
            return isStepValue(id) ? Kind::step : Kind::none;
        if (isLevel(id))
            return Kind::level;
        if (isLfoDest(id) || isLfoDepth(id)) // dessin propre a la case (drawCaseWith)
            return Kind::none;
        if (fxCaseOf(id) >= 0)
            return Kind::effect;
        if (id == param::srcModel || id == param::resoType)
            return Kind::model;
        if (isBus(id))
        {
            if (id - busFirst == bus::delayPing) // X : la pilule d'interrupteur
                return Kind::choice;
            if (id - busFirst == bus::chorusSpeed) // SPD : le dessin de l'ancien second du chorus
                return Kind::effect;
            if (id - busFirst == bus::drive || id - busFirst == bus::delayFeedback // FDBK : les losanges du Digitone (slice 26.B)
                || id - busFirst >= bus::delayWidth // pages du delay (slice 26.E) et de la reverbe (26.F) : pictogrammes de settingSign
                || id - busFirst == bus::reverbHpf)
                return Kind::level;
            return id - busFirst == bus::delayTime || id - busFirst == bus::reverbTime ? Kind::effect : Kind::none;
        }
        if (id == param::filterBase || id == param::filterWidth) // case seule ; en page, le dessin large de la bande
            return Kind::level;
        if (id == param::env1Delay) // dessin propre (drawDelay)
            return Kind::level;
        if (id == param::env1Reset || id == param::filterBw)
            return Kind::choice;
        if (id == param::fxFiltRes || id == param::fxNoiseLevel || id == param::fxNoiseRes || id == param::fxDistMix || id == param::fxDistRes || id == param::fxFlngFeedback)
            return Kind::level;
        if (id == param::fxDistBias || id == param::fxClipAsym // un reglage a deux sens : le curseur autour du milieu
            || id == param::fxEqLowGain || id == param::fxEqMidGain || id == param::fxEqHighGain || id == param::fxEqGain)
            return Kind::pan;
        if (id == param::fxClipShape)
            return Kind::choice;
        if (id >= param::fxClipKnee && id <= param::fxEqGain) // pictogrammes de settingSign
            return Kind::level;
        if (id == param::fxDistFilter || id == param::fxDistShape || id == param::filterRouting || id == param::fxLfoWave)
            return Kind::choice;
        // Pages de reglages des effets (slice 26.B) : les anciens seconds
        // gardent leur vignette, les autres prennent un pictogramme du
        // vocabulaire du Digitone (settingSign) ou le cadre d'un nombre.
        if (isSecond(id))
            return Kind::effect;
        if (isFramed(id) || (id >= param::fxCombMax && id <= param::fxLfoReach))
            return Kind::level;
        // Source : pas de dessin par modele, ses 32 cases en barres (slices 8.E.3 et 13.B).
        if (id == param::resoStructure)
            return Kind::shape;
        if (param::isSourceCase(id))
            return Kind::level;
        if (id == param::resoDamping || id == param::resoBrightness || id == param::resoPosition)
            return Kind::resonator;
        const Target t = targetOf(id);
        switch (t.group)
        {
            case Target::op:
                switch (t.field)
                {
                    case op::table:
                    case op::position:
                    case op::proc1Type:
                    case op::proc1Amount:
                    case op::proc2Type:
                    case op::proc2Amount: return Kind::wave;
                    case op::ratio:
                    case op::detune:
                    case op::pitch: return Kind::tuning;
                    case op::attack:
                    case op::decay:
                    case op::sustain:
                    case op::release: return Kind::envelope;
                    case op::level:
                    case op::toFilter2: return Kind::level;
                    case op::pan: return Kind::pan;
                    case op::morph:
                    case op::phase: return Kind::choice;
                    default: return Kind::none;
                }
            case Target::amp:
            case Target::env: return Kind::envelope;
            case Target::lfo: return Kind::lfo;
            case Target::filter:
                // La courbe ne dit rien de ces trois reglages : une barre pour la
                // saturation, un noeud papillon pour les deux profondeurs a signe
                // (slice 8.F : plus de courbe redessinee a l'identique).
                if (t.field == flt::drive || t.field == flt::env || t.field == flt::key)
                    return Kind::shape;
                return Kind::filter;
            case Target::matrix: return Kind::matrix;
            default: break;
        }
        if (id == param::ampLevel || id == param::srcLevel || id == param::resoMix)
            return Kind::level;
        if (isTune(id)) // TUNE, PIT : la regle graduee (slices 13.C et 14.A)
            return Kind::level;
        return Kind::none;
    }

    Patch played(const Patch& patch, const Live& live)
    {
        Patch out = patch;
        if (live.sounding)
            for (std::size_t k = 0; k < live.ids.size(); ++k)
                if (live.ids[k] >= 0 && live.ids[k] < param::count)
                    out.params[static_cast<std::size_t>(live.ids[k])] = live.values[k];
        return out;
    }

    namespace
    {
        // patch : celui que le dessin lit (le patch joue quand live est donne).
        // w : largeur du dessin, plus de 58 pour un groupe de cases (slice 8.F).
        void drawWith(screen::Screen& screen, int x, int y, int id, const Patch& patch, const Live* live, int w = W);
    }

    Sign signOf(std::string_view label)
    {
        struct Entry { std::string_view label; Sign sign; };
        static constexpr Entry vocabulary[]{
            // Niveaux et bruits.
            {"ATTACK", Sign::fader}, {"LEV", Sign::fader}, {"LEVEL", Sign::fader}, {"TLEV", Sign::fader},
            {"NOISE", Sign::noise}, {"NLEV", Sign::noise}, {"N.MOD", Sign::noise},
            // Chutes et durees.
            {"DECAY", Sign::decay}, {"DEC", Sign::decay}, {"NDEC", Sign::decay}, {"LENGTH", Sign::decay}, {"ENV", Sign::decay},
            // Filtres, formants, brillance.
            {"TONE", Sign::peak}, {"HPF", Sign::peak}, {"FORMANT", Sign::peak}, {"FILTER", Sign::peak}, {"BRIGHT", Sign::peak},
            {"HARMONIC", Sign::peak},
            {"WIDTH", Sign::width}, {"RES", Sign::width}, {"SHAPE", Sign::width}, {"WDTH", Sign::width},
            // Etalement et densite.
            {"SPREAD", Sign::spread}, {"CHORUS", Sign::spread}, {"DET", Sign::spread}, {"DTUN", Sign::spread},
            {"DENSITY", Sign::density}, {"GRAN", Sign::density},
            // Fondu des deux sorties (source.aux) : le libelle nomme la seconde.
            {"VARIANT", Sign::mix}, {"FILTERED", Sign::mix}, {"SINES", Sign::mix}, {"RAW", Sign::mix}, {"2 BANDS", Sign::mix},
            {"ROOT", Sign::mix}, {"ORGAN", Sign::mix}, {"EXCITER", Sign::mix}, {"BASS", Sign::mix}, {"RIGHT", Sign::mix}, {"MIX", Sign::mix},
            // Numeros et rapports.
            {"RATIO", Sign::number}, {"PATCH", Sign::number},
            // Formes d'onde continues (SWARMER).
            {"SWRM", Sign::wave}, {"MAIN", Sign::wave},
            // FM DRUM.
            {"ALGO", Sign::algo}, {"FDBK", Sign::feedback}, {"NRST", Sign::toggle}, {"NRM", Sign::toggle},
            {"OP.C", Sign::series}, {"OP.AB", Sign::series}, {"MOD", Sign::fader},
        };
        for (const Entry& entry : vocabulary)
            if (entry.label == label)
                return entry.sign;
        return Sign::dial;
    }

    namespace
    {
        // Une valeur dans un cadre ouvert en haut, en gros quand elle y tient ;
        // letter : l'operateur que la valeur regle (A, B), dans l'ouverture.
        void drawNumber(const Pen& pen, const std::string& text, std::string_view letter = {})
        {
            constexpr int left = 8, wide = W - 16;
            pen.fill(left, 2, 1, H - 3);
            pen.fill(left + wide - 1, 2, 1, H - 3);
            pen.fill(left, H - 2, wide, 1);
            pen.fill(left, 2, 6, 1);
            pen.fill(left + wide - 6, 2, 6, 1);
            const int scale = Screen::textWidth(text, 2) <= wide - 4 ? 2 : 1;
            const int top = letter.empty() ? (H - Screen::glyphHeight * scale) / 2 + 1 : (scale == 2 ? 9 : 13);
            pen.screen.text(pen.x0 + (W - Screen::textWidth(text, scale)) / 2, pen.y0 + top, text, scale);
            if (!letter.empty())
                pen.screen.text(pen.x0 + (W - Screen::textWidth(letter)) / 2, pen.y0, letter);
        }

        // Pictogramme d'un reglage de page d'effet (slice 26.B), dans le
        // vocabulaire releve sur le Digitone II : une reinjection en losanges,
        // une frequence en bosse qui se deplace, une part en curseur...
        // Faux : le reglage n'en a pas.
        bool settingSign(int id, Sign& sign)
        {
            if (id == busFirst + bus::delayFeedback || id == param::fxCombMax || id == param::fxFlngFeedback)
                sign = Sign::feedback;
            else if (id == busFirst + bus::delayWidth || id == busFirst + bus::chorusWidth)
                sign = Sign::spread;
            else if (id == busFirst + bus::chorusHpf)
                sign = Sign::peak;
            else if (id == busFirst + bus::chorusDepth || id == busFirst + bus::chorusDelay || id == busFirst + bus::chorusReverb
                     || id == busFirst + bus::chorusVolume)
                sign = Sign::fader;
            else if (id == busFirst + bus::delayHpf || id == busFirst + bus::delayLpf || id == busFirst + bus::reverbHpf
                     || id == busFirst + bus::reverbLpf || id == busFirst + bus::reverbFreq)
                sign = Sign::peak;
            else if (id == busFirst + bus::delayReverb || id == busFirst + bus::delayVolume || id == busFirst + bus::reverbGain
                     || id == busFirst + bus::reverbVolume)
                sign = Sign::fader;
            else if (id == busFirst + bus::reverbPre)
                sign = Sign::dial;
            else if (id == param::fxFiltRes || id == param::fxNoiseRes || id == param::fxGateOpen)
                sign = Sign::width;
            else if (id == param::fxNoiseLow || id == param::fxNoiseHigh || id == param::fxFlngHpf)
                sign = Sign::peak;
            else if (id == param::fxDistMix || id == param::fxFlngMix || id == param::fxClipMix)
                sign = Sign::mix;
            else if (id == param::fxClipKnee || id == param::fxEqMidQ)
                sign = Sign::width;
            else if (id == param::fxClipGain || id == busFirst + bus::ceiling)
                sign = Sign::fader;
            else if (id == param::fxEqLowFreq || id == param::fxEqMidFreq || id == param::fxEqHighFreq)
                sign = Sign::peak;
            else if (id == param::fxNoiseRise || id == param::fxLfoReach)
                sign = Sign::fader;
            else if (id == param::fxGateEdge)
                sign = Sign::decay;
            else if (id == param::fxDropMax)
                sign = Sign::density;
            else if (id == param::fxFlngLong || id == param::fxFlngShort)
                sign = Sign::dial;
            else
                return false;
            return true;
        }

        // Les pictogrammes des cases de la source. v de 0 a 1.
        void drawSign(const Pen& pen, Sign sign, float v)
        {
            constexpr int cx = W / 2, cy = H / 2;
            const auto bump = [](float x, float centre, float sigma) { const float d = (x - centre) / sigma; return std::exp(-0.5f * d * d); };
            switch (sign)
            {
                case Sign::fader:
                case Sign::noise:
                {
                    // Fader dans son cadre ; un bruit le remplit de points.
                    constexpr int left = cx - 7, wide = 15, top = 1, tall = H - 2;
                    pen.frame(left, top, wide, tall);
                    const int rows = static_cast<int>(std::lround(v * static_cast<float>(tall - 4)));
                    for (int j = 0; j < rows; ++j)
                        for (int i = 0; i < wide - 4; ++i)
                            if (sign == Sign::fader || (i + j) % 2 == 0)
                                pen.set(left + 2 + i, top + tall - 3 - j);
                    pen.fill(left - 3, top + tall - 3 - rows, wide + 6, 1); // la poignee
                    break;
                }
                case Sign::decay:
                {
                    // Pente de chute : montee franche, puis une chute d'autant plus longue.
                    pen.dots(H - 1);
                    const float tau = 0.04f + 0.5f * v * v;
                    pen.fill(4, 2, 1, H - 3);
                    pen.curve([tau](float x) { return x < 4.0f / static_cast<float>(W - 1) ? 0.0f : 0.92f * std::exp(-(x - 4.0f / static_cast<float>(W - 1)) / tau); });
                    break;
                }
                case Sign::peak:
                    // Bosse qui va du grave (gauche) a l'aigu (droite).
                    pen.curve([&](float x) { return 0.04f + 0.85f * bump(x, 0.12f + 0.76f * v, 0.07f); });
                    break;
                case Sign::width:
                    // Bosse centree, etroite puis large.
                    pen.curve([&](float x) { return 0.04f + 0.85f * bump(x, 0.5f, 0.03f + 0.3f * v); });
                    break;
                case Sign::spread:
                    // Cinq lignes parties d'un point, qui s'ecartent avec la valeur
                    // (en racine : l'eventail se lit des les petites valeurs).
                    for (int k = -2; k <= 2; ++k)
                        for (int x = 4; x < W - 4; ++x)
                            pen.set(x, cy + static_cast<int>(std::lround(static_cast<float>(k) * 6.0f * std::sqrt(v) * static_cast<float>(x - 4) / static_cast<float>(W - 9))));
                    break;
                case Sign::density:
                {
                    // Nuage de points en boule, de 2 a 60 points ; tirage fixe.
                    std::uint32_t state = 0x2545f491u;
                    const auto next = [&state] { state = state * 1664525u + 1013904223u; return static_cast<float>(state >> 8) / 16777216.0f; };
                    const int count = 2 + static_cast<int>(std::lround(v * 58.0f));
                    for (int i = 0; i < count; ++i)
                    {
                        const float angle = next() * 6.2831853f;
                        const float radius = std::sqrt(next());
                        pen.set(cx + static_cast<int>(std::lround(std::cos(angle) * radius * 20.0f)), cy + static_cast<int>(std::lround(std::sin(angle) * radius * 12.0f)));
                    }
                    break;
                }
                case Sign::mix:
                {
                    // Deux bornes reliees, sortie principale a gauche en plein,
                    // seconde sortie a droite en contour ; le curseur entre elles.
                    constexpr int left = 8, right = W - 9;
                    pen.fill(left - 5, cy - 4, 5, 9);
                    pen.frame(right + 1, cy - 4, 5, 9);
                    for (int x = left + 2; x < right; x += 2)
                        pen.set(x, cy);
                    const int at = left + 3 + static_cast<int>(std::lround(v * static_cast<float>(right - left - 6)));
                    pen.fill(at - 1, cy - 9, 3, 19);
                    break;
                }
                case Sign::dial:
                {
                    // Cadran : trois quarts de cercle, aiguille de -135 a +135 degres.
                    constexpr float radius = 12.0f;
                    for (int a = -135; a <= 135; a += 3)
                    {
                        const float r = static_cast<float>(a) * 3.14159265f / 180.0f;
                        pen.set(cx + static_cast<int>(std::lround(std::sin(r) * radius)), cy + 1 - static_cast<int>(std::lround(std::cos(r) * radius)));
                    }
                    const float r = (v * 270.0f - 135.0f) * 3.14159265f / 180.0f;
                    for (int k = 0; k <= 20; ++k)
                    {
                        const float along = radius * static_cast<float>(k) / 20.0f;
                        pen.fill(cx + static_cast<int>(std::lround(std::sin(r) * along)), cy + 1 - static_cast<int>(std::lround(std::cos(r) * along)), 2, 2);
                    }
                    break;
                }
                case Sign::wave:
                {
                    // Un cycle : sinus a 0, triangle a 40, scie a 80, carre a 120 sur 127,
                    // fondus entre eux (les reperes de SWARMER).
                    const float at = std::min(v * 127.0f, 120.0f) / 40.0f;
                    const int first = std::min(static_cast<int>(at), 2);
                    const float blend = at - static_cast<float>(first);
                    const auto shape = [](int which, float x)
                    {
                        switch (which)
                        {
                            case 0: return std::sin(6.2831853f * x);
                            case 1: return x < 0.25f ? 4.0f * x : (x < 0.75f ? 2.0f - 4.0f * x : 4.0f * x - 4.0f);
                            case 2: return 1.0f - 2.0f * x;
                            default: return x < 0.5f ? 1.0f : -1.0f;
                        }
                    };
                    pen.curve([&](float x)
                    {
                        const float a = shape(first, x);
                        return 0.5f + 0.42f * (a + (shape(first + 1, x) - a) * blend);
                    });
                    break;
                }
                case Sign::number:
                    drawNumber(pen, number("%.0f", std::round(static_cast<double>(v) * 127.0)));
                    break;
                case Sign::algo:
                {
                    // A en haut a gauche, B en haut a droite, C en bas ; un trait
                    // par modulation, double bordure sur l'operateur reinjecte,
                    // un trait vers le bas quand B gagne la sortie.
                    struct Wiring { bool bToA, bToC, fbA, fbB, bOut; };
                    static constexpr Wiring wirings[]{{false, true, false, true, false}, {false, true, true, true, false},
                                                      {true, true, false, true, false},  {true, false, false, true, false},
                                                      {false, false, false, true, true}, {false, false, true, false, true},
                                                      {false, false, true, true, true}};
                    const Wiring& wiring = wirings[static_cast<std::size_t>(caseStep(v, 7))];
                    constexpr int ax = 10, bx = 37, cx3 = 23, top = 2, low = 17, bw = 11, bh = 10;
                    const auto box = [&](int x, int y, std::string_view letter, bool doubled) {
                        pen.frame(x, y, bw, bh);
                        if (doubled)
                            pen.frame(x - 2, y - 2, bw + 4, bh + 4);
                        pen.screen.text(pen.x0 + x + 3, pen.y0 + y + 2, letter);
                    };
                    box(ax, top, "A", wiring.fbA);
                    box(bx, top, "B", wiring.fbB);
                    box(cx3, low, "C", false);
                    line(pen, ax + bw / 2, top + bh + 2, cx3 + 2, low - 1); // A module toujours C
                    if (wiring.bToC)
                        line(pen, bx + bw / 2, top + bh + 2, cx3 + bw - 3, low - 1);
                    if (wiring.bToA)
                        line(pen, ax + bw + 2, top + bh / 2, bx - 3, top + bh / 2);
                    if (wiring.bOut)
                        line(pen, bx + bw / 2, top + bh + 2, bx + bw / 2, H - 1);
                    break;
                }
                case Sign::feedback:
                {
                    // Un losange, puis des losanges emboites a mesure que la valeur monte.
                    const int count = 1 + std::min(3, static_cast<int>(v * 4.0f));
                    for (int k = 0; k < count; ++k)
                    {
                        const int r = 4 + 3 * k;
                        line(pen, cx - 2 * r, cy, cx, cy - r);
                        line(pen, cx, cy - r, cx + 2 * r, cy);
                        line(pen, cx + 2 * r, cy, cx, cy + r);
                        line(pen, cx, cy + r, cx - 2 * r, cy);
                    }
                    break;
                }
                case Sign::toggle:
                {
                    // Pilule : le bouton a gauche (non), a droite (oui).
                    constexpr int wide = 26, tall = 13, left = cx - wide / 2, top = cy - tall / 2;
                    pen.fill(left + 2, top, wide - 4, 1);
                    pen.fill(left + 2, top + tall - 1, wide - 4, 1);
                    pen.fill(left, top + 2, 1, tall - 4);
                    pen.fill(left + wide - 1, top + 2, 1, tall - 4);
                    for (const int x : {left + 1, left + wide - 2})
                        for (const int y : {top + 1, top + tall - 2})
                            pen.set(x, y);
                    pen.fill(v >= 0.5f ? left + wide - 12 : left + 3, top + 3, 9, tall - 6);
                    break;
                }
                case Sign::series:
                    pen.curve([v](float x) { return 0.5f + 0.42f * fmDrumShape(v, x); });
                    break;
            }
        }
    }

    namespace
    {
        // TUNE et PIT (source.pitch), a la maniere du Digitone : la valeur dans
        // un cadre, en demi-tons a deux decimales, et une regle graduee ou
        // glisse un repere. Une graduation par octave, celle du zero plus haute.
        void drawTune(const Pen& pen, float semitones, float span)
        {
            constexpr int cx = W / 2;
            constexpr int left = 4, right = W - 5, base = H - 3;
            const std::string text = number("%+.2f", static_cast<double>(semitones));
            constexpr int frameW = 44, frameH = 13;
            pen.frame(cx - frameW / 2, 0, frameW, frameH);
            pen.screen.text(pen.x0 + cx - Screen::textWidth(text) / 2, pen.y0 + 3, text);
            pen.fill(left, base, right - left + 1, 1);
            const int octaves = static_cast<int>(span / 12.0f);
            for (int k = -octaves; k <= octaves; ++k)
            {
                const int x = cx + static_cast<int>(std::lround(static_cast<float>(k) * 12.0f / span * static_cast<float>(right - cx)));
                pen.fill(x, base - (k == 0 ? 4 : 2), 1, k == 0 ? 4 : 2);
            }
            const int at = cx + static_cast<int>(std::lround(std::clamp(semitones / span, -1.0f, 1.0f) * static_cast<float>(right - cx)));
            pen.fill(at - 1, base - 8, 3, 11);
        }

        // DET et MIX de SWARMER en un dessin large : la barre du principal au
        // centre, les six de l'essaim par paires, qui s'ecartent avec DET et
        // dont la hauteur suit MIX (a 0, il n'en reste que des points).
        void drawSwarmBars(const Pen& pen, float det, float mix);

        // DEC et END d'un operateur de FM DRUM en un dessin large : la chute
        // de la modulation, qui s'arrete a son niveau de fin.
        void drawDecayEnd(const Pen& pen, float decay, float end)
        {
            pen.dots(H - 1);
            const float tau = 0.04f + 0.5f * decay * decay;
            pen.curve([tau, end](float x) { return 0.92f * (end + (1.0f - end) * std::exp(-x / tau)); });
        }

        // BASE et WDTH de FM DRUM en un dessin large : la bande que le filtre
        // laisse au bruit et au transitoire, du grave (gauche) a l'aigu. Un
        // trapeze, qui devient un pic quand la largeur tombe.
        void drawBand(const Pen& pen, float base, float width)
        {
            const float low = 0.04f + 0.92f * base;
            const float high = std::min(0.96f, low + 0.92f * width);
            pen.curve([low, high](float x) {
                return 0.04f + 0.85f * std::clamp(std::min((x - low) / 0.05f + 1.0f, (high - x) / 0.05f + 1.0f), 0.0f, 1.0f);
            });
        }

        // Reglage a choix court (slice 14.C). Deux etats oui / non : la pilule
        // d'interrupteur du Digitone, le bouton a droite quand la phase repart
        // a chaque note (RESET), a gauche quand elle court (FREE). Sinon le
        // mot de la valeur sur une pilule, large comme le mot.
        void drawChoice(const Pen& pen, const Patch& patch, int id)
        {
            if (const Target t = targetOf(id); t.group == Target::op && t.field == op::phase)
                return drawSign(pen, Sign::toggle, value(patch, id) < 0.5f ? 1.0f : 0.0f);
            if (id == param::env1Reset || id == busFirst + bus::delayPing) // RSET du Digitone, X du delay : la pilule, bouton a droite sur ON
                return drawSign(pen, Sign::toggle, value(patch, id) < 0.5f ? 0.0f : 1.0f);
            if (id == param::filterBw) // BW.RT du Digitone : le mot sur deux lignes, PRE FLTR ou POST FLTR
            {
                const std::string where = shown(choice(id, patch));
                const std::string_view what = "FLTR";
                const int top = H / 2 - Screen::glyphHeight - 1;
                pen.screen.text(pen.x0 + (W - Screen::textWidth(where)) / 2, pen.y0 + top, where);
                pen.screen.text(pen.x0 + (W - Screen::textWidth(what)) / 2, pen.y0 + top + Screen::glyphHeight + 2, what);
                return;
            }
            const std::string word = shown(choice(id, patch));
            constexpr int tall = 13, top = H / 2 - tall / 2;
            const int wide = std::max(26, Screen::textWidth(word) + 12), left = (W - wide) / 2;
            pen.fill(left + 2, top, wide - 4, 1);
            pen.fill(left + 2, top + tall - 1, wide - 4, 1);
            pen.fill(left, top + 2, 1, tall - 4);
            pen.fill(left + wide - 1, top + 2, 1, tall - 4);
            for (const int x : {left + 1, left + wide - 2})
                for (const int y : {top + 1, top + tall - 2})
                    pen.set(x, y);
            pen.screen.text(pen.x0 + (W - Screen::textWidth(word)) / 2, pen.y0 + top + (tall - Screen::glyphHeight) / 2, word);
        }

        void drawSwarmBars(const Pen& pen, float det, float mix)
        {
            const int cx = pen.w / 2;
            pen.fill(cx - 1, 1, 3, H - 2);
            const float reach = static_cast<float>(pen.w / 2 - 6);
            const int rows = static_cast<int>(std::lround(mix * static_cast<float>(H - 6)));
            constexpr float spread[]{0.27f, 0.62f, 1.0f}; // les ecarts inegaux des trois paires
            for (int k = 0; k < 3; ++k)
                for (const int side : {-1, 1})
                {
                    // Serrees contre le principal a DET 0, la paire la plus large au bord a fond.
                    const int x = cx + side * (4 * (k + 1) + static_cast<int>(std::lround(spread[k] * det * (reach - 12.0f))));
                    pen.fill(x - 1, H - 2 - std::max(rows, 1), 3, std::max(rows, 1));
                }
        }
    }

    void draw(screen::Screen& screen, int x, int y, int id, const Patch& patch, const Live* live)
    {
        if (live != nullptr && live->sounding)
            drawWith(screen, x, y, id, played(patch, *live), live);
        else
            drawWith(screen, x, y, id, patch, nullptr);
    }

    namespace
    {
    // Filtre de la saturation (fx.dist.freq, fx.dist.res), dessine en large
    // seulement : passe-bas, passe-bande ou passe-haut a 2 poles selon
    // fx.dist.shape, bosse selon res ; en pointille quand le filtre est OFF.
    void drawDistFilter(const Pen& pen, const Patch& patch)
    {
        const int shape = static_cast<int>(value(patch, param::fxDistShape));
        const float res = value(patch, param::fxDistRes);
        const float span = std::log2(20000.0f / 20.0f);
        const float cut = std::log2(std::clamp(value(patch, param::fxDistFreq), 20.0f, 20000.0f) / 20.0f);
        const bool off = static_cast<int>(value(patch, param::fxDistFilter)) == 0;
        const auto db = [](float ratio) { return -10.0f * std::log10(1.0f + std::pow(ratio, 4.0f)); };
        pen.curve([=](float x)
                  {
                      const float octaves = x * span - cut;
                      const float ratio = std::pow(2.0f, octaves);
                      const float gain = shape == 0 ? db(ratio) : (shape == 2 ? db(1.0f / ratio) : db(ratio) + db(1.0f / ratio) + 6.0f);
                      return 0.6f + (gain + 18.0f * res * std::exp(-8.0f * octaves * octaves)) / 60.0f;
                  },
                  off);
    }

    void drawWith(screen::Screen& screen, int x, int y, int id, const Patch& patch, const Live* live, int w)
    {
        const Pen pen{screen, x, y, w, H};
        const bool wide = w > W;
        if (wide && (id == param::fxDistFreq || id == param::fxDistRes))
            return drawDistFilter(pen, patch);
        if (id == param::env1Delay) // DEL (slice 24.D) : la courbe reste a plat, puis l'attaque part
        {
            const float wait = 0.75f * std::cbrt(std::clamp(value(patch, id) / infoOf(id).max, 0.0f, 1.0f));
            return pen.curve([wait](float x) { return 0.06f + 0.85f * std::clamp((x - wait) / 0.2f, 0.0f, 1.0f); });
        }
        if (wide && id == param::filterBase) // pied / largeur de la voix (slice 24) : le trapeze de FM DRUM
            return drawBand(pen, std::clamp(value(patch, param::filterBase), 0.0f, 1.0f), std::clamp(value(patch, param::filterWidth), 0.0f, 1.0f));
        if (wide && param::isSourceCase(id)) // deux cases d'une machine, groupees par buildSourcePages
        {
            const std::string_view first = blockLabel(id, static_cast<int>(value(patch, param::srcModel)));
            const float a = std::clamp(value(patch, id), 0.0f, 1.0f), b = std::clamp(value(patch, id + 1), 0.0f, 1.0f);
            if (first == "DEC")
                return drawDecayEnd(pen, a, b);
            if (first == "BASE")
                return drawBand(pen, a, b);
            return drawSwarmBars(pen, a, b);
        }
        const Target t = targetOf(id);
        switch (kindOf(id))
        {
            case Kind::wave:
                // Mutant 1 (slice 14.B, un mutant par ecran) : l'onde apres lui
                // seul ; le mutant 2 montre le resultat des deux.
                if (t.field == op::proc1Type || t.field == op::proc1Amount)
                {
                    Patch alone = patch;
                    alone.params[static_cast<std::size_t>(param::ofOp(t.index, op::proc2Type))] = 0.0f;
                    drawWave(pen, alone, t.index, 1.0f);
                    break;
                }
                drawWave(pen, patch, t.index, 1.0f);
                break;
            case Kind::tuning: drawWave(pen, patch, t.index, std::min(16.0f, value(patch, param::ofOp(t.index, op::ratio)))); break;
            case Kind::envelope:
            {
                const Adsr e = adsrOf(patch, t);
                // En large, le trace sert les 4 cases : pas de segment en trait epais.
                drawEnvelope(pen, e, wide ? -1 : t.field - (t.group == Target::op ? static_cast<int>(op::attack) : 0));
                if (live != nullptr)
                {
                    const int which = t.group == Target::op ? Live::opEnvFirst + t.index : (t.group == Target::env ? t.index : Live::ampEnv);
                    if (const int at = envColumn(e, live->envs[static_cast<std::size_t>(which)], w); at >= 0)
                        pen.column(at);
                }
                break;
            }
            case Kind::lfo:
                drawLfo(pen, patch, t);
                // La colonne de la phase jouee n'a de sens que sur un cycle entier dans le dessin.
                if (live != nullptr && (t.field == lfo::shape || t.field == lfo::phase) && lfoCycles(patch, t.index) == 1.0f)
                {
                    // Le trace part de la phase de depart : la colonne aussi.
                    float p = live->lfoPhase[static_cast<std::size_t>(t.index)] - value(patch, param::ofLfo(t.index, lfo::phase));
                    p -= std::floor(p);
                    pen.column(std::min(w - 1, lfoInset + static_cast<int>(p * static_cast<float>(w - 2 * lfoInset))));
                }
                break;
            case Kind::filter: drawFilter(pen, patch, t, t.field == flt::type && !wide); break;
            case Kind::shape: drawShape(pen, patch, id); break;
            case Kind::choice: drawChoice(pen, patch, id); break;
            case Kind::matrix: drawMatrix(pen, patch); break;
            case Kind::level:
                // Case de la source nommee par son modele : son pictogramme.
                if (param::isSourceCase(id))
                    if (const std::string_view name = blockLabel(id, static_cast<int>(value(patch, param::srcModel))); !name.empty())
                    {
                        // Rapport d'une machine : sa valeur affichee dans le cadre, a la lettre de son operateur.
                        const BlockInfo* model = sourceInfo(static_cast<int>(value(patch, param::srcModel)));
                        const CaseInfo* declared = model != nullptr ? caseAt(*model, id - param::srcCaseFirst) : nullptr;
                        if (declared != nullptr && signOf(name) == Sign::number)
                        {
                            const char last = declared->key.back();
                            drawNumber(pen, number(declared->decimals == 2 ? "%.2f" : "%.0f", static_cast<double>(caseShown(*declared, value(patch, id)))),
                                       last == 'a' ? "A" : last == 'b' ? "B" : "");
                            break;
                        }
                        drawSign(pen, signOf(name), std::clamp(value(patch, id), 0.0f, 1.0f));
                        break;
                    }
                if (isTune(id))
                {
                    drawTune(pen, value(patch, id), infoOf(id).max);
                    break;
                }
                // Un niveau est un fader (slice 14.B), celui du bruit rempli de points.
                if (id == param::ampLevel || id == param::srcLevel || (t.group == Target::op && t.field == op::level))
                {
                    drawSign(pen, Sign::fader, std::clamp(normalized(id, patch), 0.0f, 1.0f));
                    break;
                }
                if (id == param::fxNoiseLevel)
                {
                    drawSign(pen, Sign::noise, std::clamp(normalized(id, patch), 0.0f, 1.0f));
                    break;
                }
                if (isFramed(id)) // division ou duree calee sur la clock : la valeur dans le cadre
                {
                    drawNumber(pen, shown(choice(id, patch)));
                    break;
                }
                if (Sign sign{}; settingSign(id, sign))
                {
                    // Une frequence se place en octaves, comme sa course a l'encodeur.
                    const ParamInfo& info = infoOf(id);
                    const float at = info.octaves ? std::log(std::max(value(patch, id), info.min) / info.min) / std::log(info.max / info.min)
                                                  : normalized(id, patch);
                    drawSign(pen, sign, std::clamp(at, 0.0f, 1.0f));
                    break;
                }
                drawLevel(pen, normalized(id, patch));
                break;
            case Kind::pan: drawPan(pen, normalized(id, patch)); break;
            case Kind::effect:
                if (isBus(id))
                    drawBus(pen, patch, id - busFirst);
                else if (isSecond(id))
                    drawSecond(pen, patch, id);
                else
                    drawEffect(pen, patch, fxCaseOf(id));
                break;
            case Kind::step:
            {
                // Barre depuis la ligne du zero, pleine hauteur a +/- 24
                // demi-tons. Le pas que le LFO joue : vignette inversee.
                const int l = lfo::lfoOfStep(id - stepFirst);
                const int index = lfo::indexOfStep(id - stepFirst);
                const StepList& steps = patch.steps[static_cast<std::size_t>(l)];
                const int mid = H / 2;
                const int rows = static_cast<int>(std::lround(steps.values[static_cast<std::size_t>(index)] * static_cast<float>(mid - 1)));
                pen.dots(mid);
                if (rows > 0)
                    pen.fill(w / 4, mid - rows, w / 2, rows);
                else if (rows < 0)
                    pen.fill(w / 4, mid + 1, w / 2, -rows);
                else
                    pen.fill(w / 4, mid, w / 2, 1);
                if (live != nullptr && steps.count > 0
                    && static_cast<int>(value(patch, param::ofLfo(l, lfo::shape))) == lfo::step
                    && std::clamp(static_cast<int>(live->lfoPhase[static_cast<std::size_t>(l)] * static_cast<float>(steps.count)), 0, steps.count - 1) == index)
                    for (int column = 0; column < w; ++column)
                        pen.column(column);
                break;
            }
            case Kind::resonator: drawResonator(pen, patch, id); break;
            case Kind::model:
                if (id == param::srcModel)
                    drawSourceModel(pen, static_cast<int>(value(patch, id)));
                else
                    drawResonatorType(pen, static_cast<int>(value(patch, id)));
                break;
            case Kind::none: break;
        }
    }
    }

    std::string label(int id, const Patch& patch)
    {
        if (id < 0 || id >= allCount || isLfoDest(id) || isLfoDepth(id)) // DEST, DEP : la case ecrit tout
            return {};
        if (isMatrix(id))
            return elektron(id, patch);
        if (isStep(id))
        {
            // Nombre de pas : en gros par drawCase. Pas : demi-tons, deux
            // decimales seulement quand il n'est pas entier.
            if (!isStepValue(id))
                return {};
            const float v = valueOf(patch, id);
            return shown(number(v == std::round(v) ? "%+.0f" : "%+.2f", static_cast<double>(v)));
        }
        if (isLevel(id)) // niveau du patch, en dB
            return shown(number("%+.1f", static_cast<double>(valueOf(patch, id))));
        const Target t = targetOf(id);
        const float v = value(patch, id);
        const ParamInfo& info = infoOf(id);
        if (const int c = fxCaseOf(id); c >= 0)
        {
            // DIST : le type en clair, la courbe seule ne le nomme pas.
            if (static_cast<int>(value(patch, param::ofFx(c, efx::type))) == efx::dist)
                return fx::dist::names[static_cast<std::size_t>(rank(patch, param::fxDistType, fx::dist::types))];
            // CLIP : le seuil en dBFS, c'est lui que la case regle.
            if (static_cast<int>(value(patch, param::ofFx(c, efx::type))) == efx::clip)
                return v <= 0.0f ? std::string("OFF") : shown(number("%.1fDB", fx::clip::floorDb * static_cast<double>(std::min(v, 1.0f))));
            return {};
        }
        if (isBus(id))
        {
            switch (id - busFirst)
            {
                case bus::delayTime: return shown(number("%.0f", static_cast<double>(v)));
                case bus::delayHpf: return v <= 0.0f ? std::string("OFF") : shown(hertz(v));
                case bus::delayLpf: return v >= static_cast<float>(fx::Delay::loopLowPassOff) ? std::string("OFF") : shown(hertz(v));
                case bus::delayRise: return shown(number("%+.0f", static_cast<double>(v)));
                case bus::reverbHpf: return v <= 0.0f ? std::string("OFF") : shown(hertz(v));
                case bus::reverbLpf: return v >= static_cast<float>(fx::Reverb::lowPassOff) ? std::string("OFF") : shown(hertz(v));
                case bus::reverbFreq: return shown(hertz(v));
                case bus::reverbPre: return shown(number("%.0fMS", static_cast<double>(v)));
                case bus::reverbTime: return shown(seconds(v));
                case bus::chorusDepth: return shown(number("%.1fMS", static_cast<double>(v)));
                case bus::chorusSpeed: return shown(number("%.2fHZ", static_cast<double>(v)));
                case bus::chorusHpf: return v <= 0.0f ? std::string("OFF") : shown(hertz(v));
                case bus::ceiling: return shown(number("%+.1fDB", static_cast<double>(v)));
                default: return {};
            }
        }
        if (id == param::fxDistFreq || id == param::fxNoiseLow || id == param::fxNoiseHigh || id == param::fxFlngHpf
            || id == param::fxEqLowFreq || id == param::fxEqMidFreq || id == param::fxEqHighFreq)
            return shown(hertz(v));
        // CLIP et EQ (slice 31) : les dB en clair.
        if (id == param::fxEqLowGain || id == param::fxEqMidGain || id == param::fxEqHighGain || id == param::fxEqGain)
            return shown(number("%+.1fDB", static_cast<double>(v)));
        if (id == param::fxEqMidQ)
            return shown(number("%.2f", static_cast<double>(v)));
        if (id == param::fxClipGain)
            return shown(number("%+.1fDB", fx::clip::gainDb * static_cast<double>(v)));
        // Pages de reglages des effets (slice 26.B) : l'unite reelle quand elle parle.
        if (id == param::fxCombNote)
        {
            // De do 2 a do 5, a l'anglaise comme le reste de l'ecran : F2, A#2.
            constexpr std::array<std::string_view, 12> notes{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
            const int note = rank(patch, id, fx::comb::notes);
            return std::string(notes[static_cast<std::size_t>(note % 12)]) + std::to_string(2 + note / 12);
        }
        if (id == param::fxChorRate)
            return shown(number("%.2fHZ", static_cast<double>(v)));
        if (id == param::fxNoiseRise)
            return shown(number("%.0fDB", static_cast<double>(v)));
        if (id == param::fxGateEdge || id == param::fxFlngLong || id == param::fxFlngShort)
            return shown(number("%.1fMS", static_cast<double>(v)));
        if (isFramed(id)) // le cadre porte deja la valeur
            return {};
        if (isTune(id)) // demi-tons a deux decimales, comme TUNE sur le Digitone
            return shown(number("%+.2f", static_cast<double>(v)));
        // Case d'une machine : sa valeur sur la plage affichee (slice 13.B).
        if (param::isSourceCase(id))
        {
            const BlockInfo* model = sourceInfo(static_cast<int>(value(patch, param::srcModel)));
            const CaseInfo* declared = model != nullptr ? caseAt(*model, id - param::srcCaseFirst) : nullptr;
            if (declared != nullptr)
            {
                if (signOf(declared->label) == Sign::number) // le cadre porte deja le nombre
                    return {};
                return shown(number(declared->decimals == 2 ? "%.2f" : "%.0f", static_cast<double>(caseShown(*declared, v))));
            }
            // Reglage d'un modele de Plaits : de 0 a 127, comme sur les machines
            // Elektron ; rien a cote du cadre qui porte deja le nombre.
            const std::string_view name = model != nullptr ? blockLabel(id, static_cast<int>(value(patch, param::srcModel))) : std::string_view{};
            if (name.empty() || signOf(name) == Sign::number)
                return {};
            return shown(number("%.0f", std::round(static_cast<double>(std::clamp(v, 0.0f, 1.0f)) * 127.0)));
        }
        // MULT d'un LFO : le cadre du dessin porte deja la valeur.
        if (t.group == Target::lfo && t.field == lfo::mult)
            return {};
        // Mot sur une pilule (slice 14.C) : le dessin porte deja la valeur.
        // La pilule d'interrupteur ne la nomme pas : RESET ou FREE a cote du nom.
        if (kindOf(id) == Kind::choice && !(t.group == Target::op && t.field == op::phase))
            return {};
        if (!info.values.empty())
        {
            if (t.group == Target::op && t.field == op::table && patch.wavelists[static_cast<std::size_t>(t.index)] != nullptr)
                return "LIST"; // la liste de formes l'emporte sur la table
            if (t.group == Target::op && t.field == op::table)
            {
                // Table de fichier (slice 12.A) : son nom sans dossier ; trop
                // long, sa fin, qui porte le numero dans les banques.
                const std::string_view name = tableBank().name(static_cast<int>(v));
                const std::string last = shown(name.substr(name.find_last_of('/') + 1), 64);
                return last.size() > 9 ? last.substr(last.size() - 9) : last;
            }
            return shown(choice(id, patch));
        }
        switch (t.group)
        {
            case Target::op:
                switch (t.field)
                {
                    case op::ratio: return shown(number("X%.2f", static_cast<double>(v)));
                    case op::detune: return shown(number("%+.0fC", static_cast<double>(v)));
                    case op::pitch: return shown(number("%+.1f", static_cast<double>(v)));
                    case op::attack:
                    case op::decay:
                    case op::release: return shown(seconds(v));
                    // En clair : le dessin ne bouge pas sur une table a une seule forme ou sans mutant choisi.
                    case op::position:
                    case op::proc1Amount:
                    case op::proc2Amount: return shown(elektron(id, patch));
                    default: return {};
                }
            case Target::amp:
            case Target::env: return t.field == env::sustain ? std::string{} : shown(seconds(v));
            case Target::lfo:
                if (t.field == lfo::speed)
                    return shown(number("%.0f", static_cast<double>(v)));
                return {};
            case Target::filter:
                switch (t.field)
                {
                    case flt::cutoff: return shown(hertz(v));
                    case flt::drive:
                    case flt::env: return shown(elektron(id, patch)); // en clair : le dessin ne le montre pas
                    case flt::key: return shown(number("%+.0f", static_cast<double>(v) * 100.0)); // en centiemes : 100 = un demi-ton par demi-ton
                    default: return {};
                }
            default: return {};
        }
    }

    std::string valueText(int id, const Patch& patch)
    {
        if (id < 0 || id >= allCount)
            return {};
        if (isMatrix(id))
            return elektron(id, patch);
        // DEST et DEP d'un LFO (slice 32) : la cible « FILTER1 CUT », la
        // profondeur de -64 a 63 ; sans route, « --- ».
        if (isLfoDest(id) || isLfoDepth(id))
        {
            const int r = mainRoute(patch, id - (isLfoDest(id) ? lfoDestFirst : lfoDepthFirst));
            if (r < 0)
                return "---";
            const RouteText text = routeText(patch, r);
            return isLfoDest(id) ? text.module + " " + text.setting : elektron(param::ofRoute(r), patch);
        }
        const float v = valueOf(patch, id);
        // Route (slice 8.H) : toute la route au bandeau, « LFO2 FILTER1 CUT +25 » ; libre : « FREE ».
        if (isRouteDepth(id))
        {
            const RouteText text = routeText(patch, id - param::routeFirst);
            if (text.source.empty())
                return "FREE";
            return text.source + " " + text.module + " " + text.setting + " " + elektron(id, patch);
        }
        if (isTune(id))
            return shown(number("%+.2f", static_cast<double>(v)));
        if (param::isSourceCase(id))
        {
            const BlockInfo* model = sourceInfo(static_cast<int>(value(patch, param::srcModel)));
            const CaseInfo* declared = model != nullptr ? caseAt(*model, id - param::srcCaseFirst) : nullptr;
            if (declared != nullptr)
                return shown(number(declared->decimals == 2 ? "%.2f" : "%.0f", static_cast<double>(caseShown(*declared, v))));
            return shown(number("%.0f", std::round(static_cast<double>(std::clamp(v, 0.0f, 1.0f)) * 127.0)));
        }
        // Case d'effet : sa dose, le repos n'ecrit que le type de DIST.
        if (const int c = fxCaseOf(id); c >= 0)
        {
            if (static_cast<int>(value(patch, param::ofFx(c, efx::type))) == efx::clip) // CLIP : son seuil en dBFS
                return label(id, patch);
            return shown(elektron(id, patch));
        }
        if (std::string text = label(id, patch); !text.empty())
            return text;
        const ParamInfo& info = infoOf(id);
        if (!info.values.empty() && !isStep(id))
            return shown(choice(id, patch));
        return shown(plain(id, patch));
    }

    RouteText routeText(const Patch& patch, int route)
    {
        if (route < 0 || route >= numRoutes)
            return {};
        const Route& r = patch.routes[static_cast<std::size_t>(route)];
        if (r.source == source::none || r.dest < 0 || r.dest >= param::count)
            return {};
        RouteText text = destText(patch, r.dest);
        text.source = shown(sourceName(r.source));
        return text;
    }

    RouteText destText(const Patch& patch, int dest)
    {
        if (dest < 0 || dest >= param::count)
            return {};
        RouteText text;
        const int group = destGroupOf(dest);
        const std::string& fullName = infoOf(dest).name;
        text.module = group >= 0 ? destGroups()[static_cast<std::size_t>(group)].name : shown(fullName.substr(0, fullName.find('.')));
        // Le nom de la case qui porte ce reglage sur sa page ; une case de la
        // source prend le libelle que lui donne le modele du patch.
        if (param::isSourceCase(dest))
        {
            const BlockInfo* model = sourceInfo(static_cast<int>(value(patch, param::srcModel)));
            const CaseInfo* declared = model != nullptr ? caseAt(*model, dest - param::srcCaseFirst) : nullptr;
            const std::string_view label = declared != nullptr ? std::string_view(declared->label)
                                                               : blockLabel(dest, static_cast<int>(value(patch, param::srcModel)));
            text.setting = shown(label.empty() ? std::string_view(fullName).substr(fullName.find('.') + 1) : label);
            return text;
        }
        if (isRouteDepth(dest))
        {
            text.setting = "R" + std::to_string(dest - param::routeFirst + 1);
            return text;
        }
        // Reglage de page d'un effet (slice 26.C) : l'effet pour module,
        // « NOISE RES », la meme case RES existant sur trois pages.
        if (param::isFxSetting(dest))
            for (const Page& page : pages())
                for (std::size_t k = 0; page.module.rfind("FX.", 0) == 0 && k < page.ids.size(); ++k)
                    if (page.ids[k] == dest)
                    {
                        text.module = page.module.substr(3);
                        text.setting = shown(page.names[k]);
                        return text;
                    }
        if (dest >= param::macroFirst && dest < param::macroFirst + numMacros)
        {
            text.setting = "M" + std::to_string(dest - param::macroFirst + 1);
            return text;
        }
        for (const Page& page : pages())
            for (std::size_t k = 0; k < page.ids.size(); ++k)
                if (page.ids[k] == dest && !page.names[k].empty())
                {
                    text.setting = shown(page.names[k]);
                    return text;
                }
        if (dest == param::srcPitch)
            text.setting = "PIT";
        else
        {
            const auto dot = fullName.rfind('.');
            text.setting = shown(std::string_view(fullName).substr(dot == std::string::npos ? 0 : dot + 1));
        }
        return text;
    }

    std::string longName(int id, std::string_view name, const Patch& patch)
    {
        constexpr std::size_t most = 24;
        if (id < 0 || id >= allCount)
            return shown(name, most);
        if (isLfoDest(id))
            return "LFO" + std::to_string(id - lfoDestFirst + 1) + " DESTINATION";
        if (isLfoDepth(id))
            return "LFO" + std::to_string(id - lfoDepthFirst + 1) + " DEPTH";
        // Route (slice 8.H) : « ROUTE 3 », la valeur dit le reste.
        if (isRouteDepth(id))
            return "ROUTE " + std::to_string(id - param::routeFirst + 1);
        // Matrice (slice 8.G) : « OP1>OP2 PHASE », « OP3 OUT ».
        if (isMatrix(id))
        {
            const int sub = id - matrixFirst;
            if (isMatrixOut(id))
                return "OP" + std::to_string(sub - mtx::outFirst + 1) + " OUT";
            constexpr std::array<std::string_view, 3> types{"PHASE", "SYNC", "RING"};
            const auto type = static_cast<std::size_t>(std::clamp(static_cast<int>(matrixOf(patch, mtx::typeFirst + sub)), 0, 2));
            return "OP" + std::to_string(sub / numOps + 1) + ">OP" + std::to_string(sub % numOps + 1) + " " + std::string(types[type]);
        }
        // Hors table (slice 14.A, point 4) : pas d'un LFO, bus, case d'effet.
        if (isStep(id))
        {
            const int sub = id - stepFirst;
            const std::string lfoName = "LFO" + std::to_string(lfo::lfoOfStep(sub) + 1);
            return lfo::isLength(sub) ? lfoName + " STEPS" : lfoName + " STEP " + std::to_string(lfo::indexOfStep(sub) + 1);
        }
        if (isLevel(id))
            return "PATCH VOLUME";
        if (isBus(id))
        {
            constexpr std::array<std::string_view, bus::count> titles{"DELAY TIME", "DELAY FEEDBACK", "DELAY RISE", "REVERB HPF", "REVERB TIME", "BUS OVERDRIVE",
                                                                             "DELAY PINGPONG", "DELAY WIDTH", "DELAY HPF", "DELAY LPF", "DELAY REVERB SEND", "DELAY VOLUME",
                                                                             "REVERB PREDELAY", "REVERB SHELF FREQ", "REVERB SHELF GAIN", "REVERB LPF", "REVERB VOLUME",
                                                                             "CHORUS DEPTH", "CHORUS SPEED", "CHORUS HPF", "CHORUS WIDTH", "CHORUS DELAY SEND", "CHORUS REVERB SEND",
                                                                             "CHORUS VOLUME", "OUTPUT CEILING"};
            return std::string(titles[static_cast<std::size_t>(id - busFirst)]);
        }
        if (const int c = fxCaseOf(id); c >= 0)
        {
            const std::string effect = shown(choice(param::ofFx(c, efx::type), patch), most);
            return "FX" + std::to_string(c + 1) + " " + (effect.empty() ? std::string("OFF") : effect);
        }
        if (id == param::srcModel)
            return "MODEL";
        if (id == param::srcLevel)
            return "LEVEL";
        if (id == param::srcPitch)
            return name == "TUNE" ? "TUNE" : "PITCH";
        if (id >= 0 && param::isSourceCase(id))
            if (const BlockInfo* model = sourceInfo(static_cast<int>(value(patch, param::srcModel))); model != nullptr)
                if (const CaseInfo* declared = caseAt(*model, id - param::srcCaseFirst); declared != nullptr && !declared->title.empty())
                    return shown(declared->title, most);
        if (const ParamInfo& info = infoOf(id); !info.title.empty())
            return shown(info.title, most);
        return shown(name, most);
    }

    namespace
    {
    // Sous la vignette : le nom a gauche, la valeur en clair a droite.
    // Encodeur touche (`touched` non vide) : la valeur seule, a la place du nom.
    void drawNames(screen::Screen& screen, int x, int y, std::string_view name, const std::string& text, const std::string& touched = {})
    {
        if (!touched.empty())
        {
            screen.text(x, y + nameY, touched);
            return;
        }
        screen.text(x, y + nameY, name);
        if (!text.empty())
        {
            // Une valeur trop longue pour tenir a cote du nom prend sa place.
            if (Screen::textWidth(name) + 4 + Screen::textWidth(text) > width)
                screen.fill(x, y + nameY, width, Screen::glyphHeight, false);
            screen.text(x + width - Screen::textWidth(text), y + nameY, text);
        }
    }

    // patch : les noms et les valeurs en clair ; heard : ce que le dessin lit.
    void drawCaseWith(screen::Screen& screen, int x, int y, int id, std::string_view name, const Patch& patch, const Patch& heard, const Live* live, bool touched = false)
    {
        // Case sans reglage : vide, sans cadre (slice 13.B, point 5).
        if (id < 0 || id >= allCount)
            return;
        // Route (slice 8.H) : la source en haut, la destination sur deux
        // lignes, puis la barre de profondeur, qui part du milieu (a gauche
        // si negative) ; dessous, le rang de la route et la profondeur en
        // clair. Route libre : case vide.
        if (isRouteDepth(id))
        {
            const RouteText route = routeText(patch, id - param::routeFirst);
            if (route.source.empty())
                return;
            constexpr int line = Screen::glyphHeight + 1;
            screen.text(x, y, route.source);
            screen.text(x, y + line, route.module);
            screen.text(x, y + 2 * line, route.setting);
            constexpr int barY = 3 * line + 1; // 3 pixels de haut, sous les trois lignes
            const int middle = x + width / 2;
            for (int k = 0; k < width; k += 2)
                screen.set(x + k, y + barY + 1);
            const int reach = static_cast<int>(std::lround(std::clamp(valueOf(heard, id), -1.0f, 1.0f) * static_cast<float>(width / 2 - 1)));
            screen.fill(std::min(middle, middle + reach), y + barY, std::abs(reach) + 1, 3);
            screen.fill(middle, y + barY - 1, 1, 5);
            drawNames(screen, x, y, name, elektron(id, patch));
            return;
        }
        // DEST d'un LFO (slice 32), comme sur le Digitone : un cadre, le
        // module puis le reglage sur deux lignes ; « --- » sans route. Sous
        // le cadre, « +2 » quand deux autres routes partent du meme LFO.
        if (isLfoDest(id))
        {
            const int lfo = id - lfoDestFirst;
            const RouteText route = routeText(patch, mainRoute(patch, lfo));
            constexpr int line = Screen::glyphHeight + 2, boxW = width - 6, boxH = 2 * line + 4;
            const int left = x + (width - boxW) / 2;
            screen.frame(left, y + 2, boxW, boxH);
            screen.fill(left, y + 3, boxW, 1); // bord haut double
            const auto centred = [&](std::string text, int row)
            {
                while (!text.empty() && Screen::textWidth(text) > boxW - 4)
                    text.pop_back();
                screen.text(x + (width - Screen::textWidth(text)) / 2, y + 6 + row * line, text);
            };
            if (route.source.empty())
                centred("---", 0);
            else
            {
                centred(route.module, 0);
                centred(route.setting, 1);
            }
            const int more = lfoRoutes(patch, lfo) - 1;
            drawNames(screen, x, y, name, more > 0 ? "+" + std::to_string(more) : std::string{});
            return;
        }
        // DEP d'un LFO : le cadran a deux sens de SPD, l'aiguille en haut a
        // 0 ; sans route, le cadran seul.
        if (isLfoDepth(id))
        {
            const int r = mainRoute(patch, id - lfoDepthFirst);
            const Pen pen{screen, x, y, width, H};
            constexpr float radius = 10.0f;
            constexpr int cx = width / 2, cy = H / 2 - 2;
            for (int a = 0; a < 360; a += 4)
            {
                const float at = static_cast<float>(a) * pi / 180.0f;
                pen.set(cx + static_cast<int>(std::lround(std::sin(at) * radius)), cy - static_cast<int>(std::lround(std::cos(at) * radius)));
            }
            if (r >= 0)
            {
                const float turn = std::clamp(valueOf(heard, id), -1.0f, 1.0f) * 135.0f * pi / 180.0f;
                for (int k = 0; k <= 18; ++k)
                {
                    const float along = radius * static_cast<float>(k) / 18.0f;
                    pen.fill(cx + static_cast<int>(std::lround(std::sin(turn) * along)), cy - static_cast<int>(std::lround(std::cos(turn) * along)), 2, 2);
                }
            }
            pen.fill(cx - 17, H - 4, 4, 1); // moins
            pen.fill(cx + 13, H - 4, 5, 1); // plus
            pen.fill(cx + 15, H - 6, 1, 5);
            drawNames(screen, x, y, name, r < 0 ? std::string{} : elektron(param::ofRoute(r), patch));
            return;
        }
        // Matrice (slice 8.G) : le carre de la case, cote selon la profondeur,
        // motif selon le type comme dans la grille de POS (PHASE plein, SYNC
        // en cadre, RING en damier, un point a zero) ; un niveau de sortie
        // en fader. Dessous, le nom (« 1>2 », « OUT1 ») et la valeur de 0 a
        // 127. Aucun emplacement pris : case vide.
        if (isMatrix(id))
        {
            if (patch.matrices.nearest(valueOf(patch, param::matrixPosition)) < 0)
                return;
            const float v = std::clamp(valueOf(patch, id), 0.0f, 1.0f);
            if (isMatrixOut(id))
                drawSign(Pen{screen, x, y, width, H}, Sign::fader, v);
            else
            {
                const int cx = x + width / 2, cy = y + height / 2;
                const int half = v <= 0.0f ? 0 : std::clamp(static_cast<int>(std::lround(v * 12.0f)), 1, 12);
                const int side = 2 * half + 1;
                switch (static_cast<CellType>(static_cast<int>(matrixOf(patch, mtx::typeFirst + id - matrixFirst))))
                {
                    case CellType::phase: screen.fill(cx - half, cy - half, side, side); break;
                    case CellType::sync:
                        screen.fill(cx - half, cy - half, side, 1);
                        screen.fill(cx - half, cy + half, side, 1);
                        screen.fill(cx - half, cy - half, 1, side);
                        screen.fill(cx + half, cy - half, 1, side);
                        break;
                    case CellType::ring:
                        for (int j = -half; j <= half; ++j)
                            for (int i = -half; i <= half; ++i)
                                if ((i + j) % 2 == 0)
                                    screen.set(cx + i, cy + j);
                        break;
                }
            }
            const std::string text = elektron(id, patch);
            drawNames(screen, x, y, name, text, touched ? text : std::string{});
            return;
        }
        // Pas au-dela du nombre de pas de la liste.
        if (isStepValue(id) && lfo::indexOfStep(id - stepFirst) >= patch.steps[static_cast<std::size_t>(lfo::lfoOfStep(id - stepFirst))].count)
        {
            screen.text(x, y + nameY, "--");
            return;
        }
        // Une case d'effet porte le nom de son effet.
        std::string effectName;
        if (const int typeId = effectTypeOf(id); typeId >= 0)
        {
            effectName = shown(choice(typeId, patch));
            if (effectName.empty())
                effectName = "OFF";
            name = effectName;
        }
        // TUNE, PIT : la valeur est deja dans le cadre du dessin, le nom reste seul dessous.
        const std::string text = isTune(id) ? std::string{} : label(id, patch);
        if (kindOf(id) == Kind::none)
        {
            // Pas de dessin : la valeur en gros dans la zone de la vignette.
            const std::string big = !text.empty() ? text : shown(plain(id, patch));
            const int scale = Screen::textWidth(big, 2) <= width ? 2 : 1;
            screen.text(x + (width - Screen::textWidth(big, scale)) / 2, y + (height - Screen::glyphHeight * scale) / 2, big, scale);
            screen.text(x, y + nameY, touched ? std::string_view(big) : name);
            return;
        }
        drawWith(screen, x, y, id, heard, live);
        drawNames(screen, x, y, name, text, touched ? valueText(id, patch) : std::string{});
    }

    // Un groupe de cases voisines qui montrent le meme objet (slice 8.F) : un
    // seul dessin sur toute leur largeur, a la maniere des ecrans Elektron ;
    // sous chaque encodeur, le nom et la valeur en clair de sa case.
    void drawGroup(screen::Screen& screen, int x, int y, const Page& page, const Page::Group& group, const Patch& patch, const Patch& heard, const Live* live, int touched)
    {
        const auto first = static_cast<std::size_t>(group.first);
        const int wide = group.count * caseWidth - (caseWidth - width);
        drawWith(screen, x, y, page.ids[first], heard, live, wide);
        // Titre de groupe entre deux traits (slice 14.C), tant qu'aucun
        // encodeur du groupe n'est touche.
        if (!group.title.empty() && (touched < group.first || touched >= group.first + group.count))
        {
            const int w = Screen::textWidth(group.title);
            const int at = x + (wide - w) / 2, lineY = y + nameY + Screen::glyphHeight / 2;
            screen.text(at, y + nameY, group.title);
            screen.fill(x, lineY, at - 4 - x, 1);
            screen.fill(at + w + 3, lineY, x + wide - (at + w + 3), 1);
            return;
        }
        for (int k = 0; k < group.count; ++k)
        {
            const auto at = first + static_cast<std::size_t>(k);
            drawNames(screen, x + k * caseWidth, y, page.names[at], label(page.ids[at], patch),
                      static_cast<int>(at) == touched ? valueText(page.ids[at], patch) : std::string{});
        }
    }
    }

    void drawCase(screen::Screen& screen, int x, int y, int id, std::string_view name, const Patch& patch, const Live* live)
    {
        if (live != nullptr && live->sounding)
            drawCaseWith(screen, x, y, id, name, patch, played(patch, *live), live);
        else
            drawCaseWith(screen, x, y, id, name, patch, patch, nullptr);
    }

    const std::vector<Page>& pages()
    {
        static const std::vector<Page> table = []
        {
            std::vector<Page> t;
            for (int o = 0; o < numOps; ++o)
            {
                const std::string n = "OP" + std::to_string(o + 1);
                const auto of = [o](op::Param p) { return param::ofOp(o, p); };
                // Un ecran = un objet, le niveau en derniere case de l'ecran de
                // son objet (ARBITRAGES.md, slice 14.B) : l'onde a gauche, la
                // hauteur et le niveau a droite.
                t.push_back({n, {of(op::table), of(op::position), of(op::morph), of(op::phase), of(op::ratio), of(op::detune), of(op::pitch), of(op::level)},
                             {"TBL", "POS", "MRPH", "PHS", "RAT", "DET", "PIT", "LVL"}, {{0, 2}, {4, 3}}});
                // L'enveloppe a gauche, la sortie a droite.
                t.push_back({n + "ENV", {of(op::attack), of(op::decay), of(op::sustain), of(op::release), -1, -1, of(op::pan), of(op::toFilter2)},
                             {"ATK", "DEC", "SUS", "REL", "", "", "PAN", "FLT2"}, {{0, 4, "ENV"}}});
                // Un mutant par ecran : le type, puis la dose, en un dessin de 2 cases.
                t.push_back({n + "MUT", {of(op::proc1Type), of(op::proc1Amount), -1, -1, of(op::proc2Type), of(op::proc2Amount), -1, -1},
                             {"MUT1", "AMT1", "", "", "MUT2", "AMT2", "", ""}, {{0, 2}, {4, 2}}});
            }
            t.push_back({"MATRIX", {param::matrixPosition, -1, -1, -1, -1, -1, -1, -1}, {"POS", "", "", "", "", "", "", ""}});
            // Cases de la matrice (slice 8.G) : sources OP 1 et OP 2 sur MATRIXA,
            // OP 3 et OP 4 sur MATRIXB, quatre cibles par ecran ; les quatre
            // niveaux de sortie sur MATRIXOUT. Les noms vivent dans une liste
            // statique : Page::names ne garde que des vues.
            {
                static const std::vector<std::string> cellNames = []
                {
                    std::vector<std::string> n;
                    for (int from = 1; from <= numOps; ++from)
                        for (int to = 1; to <= numOps; ++to)
                            n.push_back(std::to_string(from) + ">" + std::to_string(to));
                    return n;
                }();
                for (int p = 0; p < 2; ++p)
                {
                    Page page;
                    page.module = p == 0 ? "MATRIXA" : "MATRIXB";
                    for (int k = 0; k < 8; ++k)
                    {
                        page.ids[static_cast<std::size_t>(k)] = matrixFirst + p * 8 + k;
                        page.names[static_cast<std::size_t>(k)] = cellNames[static_cast<std::size_t>(p * 8 + k)];
                    }
                    t.push_back(std::move(page));
                }
                const int out = matrixFirst + mtx::outFirst;
                t.push_back({"MATRIXOUT", {out, out + 1, out + 2, out + 3, -1, -1, -1, -1}, {"OUT1", "OUT2", "OUT3", "OUT4", "", "", "", ""}});
            }
            // MIXER (slice 8.C) : la place de chaque operateur et sa part envoyee au filtre 2.
            t.push_back({"MIXER", {param::ofOp(0, op::pan), param::ofOp(1, op::pan), param::ofOp(2, op::pan), param::ofOp(3, op::pan),
                                   param::ofOp(0, op::toFilter2), param::ofOp(1, op::toFilter2), param::ofOp(2, op::toFilter2), param::ofOp(3, op::toFilter2)},
                         {"PAN1", "PAN2", "PAN3", "PAN4", "F2 1", "F2 2", "F2 3", "F2 4"}});
            // Rangee des Elektron (FREQ RESO TYPE ENV) : coupure, resonance, type, enveloppe.
            for (int f = 0; f < numFilters; ++f)
            {
                const auto of = [f](flt::Param p) { return param::ofFilter(f, p); };
                if (f == 0)
                {
                    // FILTER1 a deux pages (ARBITRAGES.md, slice 24), aux places de
                    // la page 2 du filtre du Digitone II (DEL - - KEY.T / BASE WDTH
                    // BW.RT RSET) : le suivi de clavier en case 4, le pied /
                    // largeur de la voix en cases 5 et 6 sous un seul dessin, le
                    // routage des deux filtres a la place de BW.RT.
                    // Slice 24.D : la page 2 case pour case (DEL, KEY, BASE, WDTH,
                    // BWRT, RSET) ; ROUT revient en case 8 de la page 1.
                    t.push_back({"FILTER1", {of(flt::cutoff), of(flt::res), of(flt::type), of(flt::env), of(flt::morph), of(flt::drive), -1, param::filterRouting},
                                 {"CUT", "RES", "TYP", "ENV", "MRPH", "DRV", "", "ROUT"}, {{0, 2}}});
                    t.push_back({"FILTER1B", {param::env1Delay, -1, -1, of(flt::key), param::filterBase, param::filterWidth, param::filterBw, param::env1Reset},
                                 {"DEL", "", "", "KEY", "BASE", "WDTH", "BWRT", "RSET"}, {{4, 2}}});
                    continue;
                }
                t.push_back({"FILTER" + std::to_string(f + 1), {of(flt::cutoff), of(flt::res), of(flt::type), of(flt::env), of(flt::morph), of(flt::drive), of(flt::key), param::filterRouting},
                             {"CUT", "RES", "TYP", "ENV", "MRPH", "DRV", "KEY", "ROUT"}, {{0, 2}}});
            }
            // L'enveloppe sur l'ecran de gauche, ou son trace tient en entier ;
            // le niveau en derniere case (slice 14.B).
            t.push_back({"AMP", {param::ampAttack, param::ampDecay, param::ampSustain, param::ampRelease, -1, -1, levelId, param::ampLevel}, {"ATK", "DEC", "SUS", "REL", "", "", "VOL", "LVL"}, {{0, 4, "ENV"}}});
            for (int e = 0; e < numEnvs; ++e)
            {
                const auto of = [e](env::Param p) { return param::ofEnv(e, p); };
                t.push_back({"ENV" + std::to_string(e + 1), {of(env::attack), of(env::decay), of(env::sustain), of(env::release), -1, -1, -1, -1}, {"ATK", "DEC", "SUS", "REL", "", "", "", ""}, {{0, 4, "ENV"}}});
            }
            for (int l = 0; l < numLfos; ++l)
            {
                const auto of = [l](lfo::Param p) { return param::ofLfo(l, p); };
                // Case pour case la page LFO du Digitone II (slice 32,
                // DIGITONE.md « Page LFO ») : DEST et DEP sont deux vues
                // sur la route principale du LFO. Le nombre de pas, chasse
                // de la page, a la sienne (LFOnB).
                t.push_back({"LFO" + std::to_string(l + 1), {of(lfo::speed), of(lfo::mult), of(lfo::fade), lfoDestFirst + l, of(lfo::shape), of(lfo::phase), of(lfo::mode), lfoDepthFirst + l},
                             {"SPD", "MULT", "FADE", "DEST", "WAVE", "SPH", "MODE", "DEP"}, {{4, 2}}});
                t.push_back({"LFO" + std::to_string(l + 1) + "B", {stepFirst + lfo::lengthId(l), -1, -1, -1, -1, -1, -1, -1}, {"LEN", "", "", "", "", "", "", ""}, {}});
            }
            // Routes de modulation (slice 8.H) : 8 par page, la profondeur pour reglage de case.
            static const std::vector<std::string> routeNumbers = []
            {
                std::vector<std::string> n;
                for (int r = 1; r <= numRoutes; ++r)
                    n.push_back(std::to_string(r));
                return n;
            }();
            for (int p = 0; p < routePages; ++p)
            {
                Page page;
                page.module = "MOD" + std::to_string(p + 1) + " " + std::to_string(p * 8 + 1) + "-" + std::to_string(p * 8 + 8);
                for (int k = 0; k < 8; ++k)
                {
                    page.ids[static_cast<std::size_t>(k)] = param::ofRoute(p * 8 + k);
                    page.names[static_cast<std::size_t>(k)] = routeNumbers[static_cast<std::size_t>(p * 8 + k)];
                }
                t.push_back(std::move(page));
            }
            // Source : la page commune (slice 13.B), derniere du module SRC ;
            // les pages du modele viennent de sourcePages. Puis le resonateur.
            t.push_back(buildSourcePages(nullptr).back());
            // Le modele a gauche ; la tenue et le dosage a droite, MIX en derniere case.
            t.push_back({"RESO", {param::resoType, param::resoPitch, param::resoStructure, param::resoBrightness, param::resoDamping, param::resoPosition, -1, param::resoMix},
                         {"TYP", "PIT", "STRC", "BRT", "DAMP", "POS", "", "MIX"}});
            // Effets et bus (slice 8.E.2).
            t.push_back({"FX", {param::ofFx(0, efx::value), param::ofFx(1, efx::value), param::ofFx(2, efx::value), param::ofFx(3, efx::value),
                                param::ofFx(4, efx::value), param::ofFx(5, efx::value), param::ofFx(6, efx::value), param::ofFx(7, efx::value)},
                         {"FX1", "FX2", "FX3", "FX4", "FX5", "FX6", "FX7", "FX8"}});
            // Pages de reglages des effets (ARBITRAGES.md, slice 26, « Pages de
            // reglages ») : une page par effet, hors du module FX, ouvertes
            // par le menu des reglages (effectPages). Delay, reverbe et
            // chorus : chaque reglage a la place que lui donne la page des
            // Elektron ; les cases qui manquent viennent en 26.E a 26.G.
            const auto fxPage = [&t](std::string module, std::array<int, 8> ids, std::array<std::string_view, 8> names, std::vector<Page::Group> groups = {})
            {
                t.push_back({std::move(module), ids, names, std::move(groups)});
            };
            fxPage("FX.FILT", {param::fxFiltRes, -1, -1, -1, -1, -1, -1, -1}, {"RES", "", "", "", "", "", "", ""});
            fxPage("FX.COMB", {param::fxCombNote, param::fxCombMax, -1, -1, -1, -1, -1, -1}, {"NOTE", "FMAX", "", "", "", "", "", ""});
            fxPage("FX.NOISE", {param::fxNoiseType, param::fxNoiseRes, param::fxNoiseLow, param::fxNoiseHigh, param::fxNoiseRise, -1, -1, param::fxNoiseLevel},
                   {"TYP", "RES", "LOW", "HIGH", "RISE", "", "", "LVL"});
            // La distorsion a gauche, son filtre a droite.
            fxPage("FX.DIST", {param::fxDistType, param::fxDistBias, -1, param::fxDistMix, param::fxDistFilter, param::fxDistShape, param::fxDistFreq, param::fxDistRes},
                   {"TYP", "BIAS", "", "MIX", "FLT", "SHP", "FREQ", "RES"}, {{6, 2}});
            fxPage("FX.GATE", {param::fxGateDiv, param::fxGateOpen, param::fxGateEdge, -1, -1, -1, -1, -1}, {"DIV", "OPEN", "EDGE", "", "", "", "", ""});
            fxPage("FX.DROP", {param::fxDropMax, param::fxGateEdge, -1, -1, -1, -1, -1, -1}, {"MAX", "EDGE", "", "", "", "", "", ""});
            fxPage("FX.FLNG", {param::fxFlngRate, param::fxFlngFeedback, param::fxFlngLong, param::fxFlngShort, param::fxFlngHpf, -1, -1, param::fxFlngMix},
                   {"RATE", "FBK", "LONG", "SHRT", "FHPF", "", "", "MIX"});
            fxPage("FX.LFO", {param::fxLfoRate, param::fxLfoWave, param::fxLfoReach, -1, -1, -1, -1, -1}, {"RATE", "WAVE", "RCH", "", "", "", "", ""});
            // Case pour case la page delay des Elektron (slice 26.E).
            fxPage("FX.DLY", {busFirst + bus::delayTime, busFirst + bus::delayPing, busFirst + bus::delayWidth, busFirst + bus::delayFeedback,
                              busFirst + bus::delayHpf, busFirst + bus::delayLpf, busFirst + bus::delayReverb, busFirst + bus::delayVolume},
                   {"TIME", "X", "WID", "FDBK", "HPF", "LPF", "REV", "VOL"});
            // Case pour case la page reverbe des Elektron (slice 26.F).
            fxPage("FX.REV", {busFirst + bus::reverbPre, busFirst + bus::reverbTime, busFirst + bus::reverbFreq, busFirst + bus::reverbGain,
                              busFirst + bus::reverbHpf, busFirst + bus::reverbLpf, -1, busFirst + bus::reverbVolume},
                   {"PRE", "DEC", "FREQ", "GAIN", "HPF", "LPF", "", "VOL"});
            // Case pour case la page chorus des Elektron (slice 26.G) : le
            // chorus est un envoi commun, ses reglages sont ceux du bus.
            fxPage("FX.CHOR", {busFirst + bus::chorusDepth, busFirst + bus::chorusSpeed, busFirst + bus::chorusHpf, busFirst + bus::chorusWidth,
                               busFirst + bus::chorusDelay, busFirst + bus::chorusReverb, -1, busFirst + bus::chorusVolume},
                   {"DEP", "SPD", "HPF", "WID", "DEL", "REV", "", "VOL"});
            // Le bus, derniere page du menu des reglages : la montee du delay
            // et l'overdrive. Le coupe-bas commun a laisse la place aux HPF
            // du delay et de la reverbe (slice 26.F).
            // EQ (slice 31.B) : les trois bandes de gauche a droite, le gain
            // de sortie en derniere case.
            fxPage("FX.EQ", {param::fxEqLowFreq, param::fxEqLowGain, param::fxEqMidFreq, param::fxEqMidGain,
                             param::fxEqMidQ, param::fxEqHighFreq, param::fxEqHighGain, param::fxEqGain},
                   {"LO.F", "LO.G", "MD.F", "MD.G", "MD.Q", "HI.F", "HI.G", "GAIN"});
            // Le plafond de sortie en derniere case (slice 31.C).
            fxPage("BUS", {busFirst + bus::delayRise, busFirst + bus::drive, -1, -1, -1, -1, -1, busFirst + bus::ceiling},
                   {"RISE", "DRV", "", "", "", "", "", "CEIL"});
            return t;
        }();
        return table;
    }

    std::vector<Page> buildSourcePages(const BlockInfo* model)
    {
        const auto blank = [](std::string module) {
            Page page;
            page.module = std::move(module);
            page.ids.fill(-1);
            return page;
        };
        std::vector<Page> built;
        bool tune = false; // le modele porte TUNE sur sa page
        if (model != nullptr && model->machine())
        {
            int count = 1;
            for (const CaseInfo& c : model->cases)
                count = std::max(count, c.page);
            for (int p = 1; p <= count; ++p)
                built.push_back(blank(std::string(model->name) + " " + std::to_string(p) + "/" + std::to_string(count)));
            for (const CaseInfo& c : model->cases)
            {
                Page& page = built[static_cast<std::size_t>(c.page - 1)];
                page.ids[static_cast<std::size_t>(c.encoder)] = param::ofSourceCase(caseIndex(c));
                page.names[static_cast<std::size_t>(c.encoder)] = c.label;
            }
            // Deux cases voisines qui montrent le meme objet : un dessin large,
            // sur un meme ecran (les sept barres, la chute vers son niveau de
            // fin, la bande du filtre).
            constexpr std::pair<std::string_view, std::string_view> pairs[]{{"DET", "MIX"}, {"DEC", "END"}, {"BASE", "WDTH"}};
            for (Page& page : built)
                for (int i = 0; i < 7; ++i)
                    for (const auto& [first, second] : pairs)
                        if (i != 3 && page.names[static_cast<std::size_t>(i)] == first && page.names[static_cast<std::size_t>(i + 1)] == second)
                            page.groups.push_back({i, 2});
            if (built[0].ids[0] < 0)
            {
                built[0].ids[0] = param::srcPitch;
                built[0].names[0] = "TUNE";
                tune = true;
            }
        }
        else if (model != nullptr)
        {
            Page page = blank(std::string(model->name));
            for (std::size_t i = 0; i < model->labels.size() && i < 4; ++i)
                if (!model->labels[i].empty())
                {
                    page.ids[i] = param::ofSourceCase(static_cast<int>(i));
                    page.names[i] = model->labels[i];
                }
            built.push_back(std::move(page));
        }
        Page common = blank("SRC");
        common.ids[0] = param::srcModel;
        common.names[0] = "MDL";
        if (!tune)
        {
            common.ids[1] = param::srcPitch;
            common.names[1] = "PIT";
        }
        common.ids[7] = param::srcLevel;
        common.names[7] = "LVL";
        built.push_back(std::move(common));
        return built;
    }

    const std::vector<const Page*>& sourcePages(int model)
    {
        // Rang 0 : OFF, puis un jeu de pages par modele de la table.
        static const std::vector<std::vector<Page>> owned = []
        {
            std::vector<std::vector<Page>> all;
            all.push_back(buildSourcePages(nullptr));
            for (const SourceEntry& entry : sourceTable())
                all.push_back(buildSourcePages(&entry.info));
            return all;
        }();
        static const std::vector<std::vector<const Page*>> table = []
        {
            std::vector<std::vector<const Page*>> all;
            for (const auto& list : owned)
            {
                std::vector<const Page*> pointers;
                for (const Page& page : list)
                    pointers.push_back(&page);
                all.push_back(std::move(pointers));
            }
            return all;
        }();
        return table[static_cast<std::size_t>(model < 0 || model >= static_cast<int>(table.size()) ? 0 : model)];
    }

    const Page* findPage(std::string_view module)
    {
        for (const Page& page : pages())
            if (page.module == module || (page.module.rfind("MOD", 0) == 0 && page.module.substr(0, page.module.find(' ')) == module))
                return &page;
        return nullptr;
    }

    const Page& clipPage(int c)
    {
        static const std::vector<Page> table = []
        {
            std::vector<Page> t;
            for (int each = 0; each < efx::cases; ++each)
                t.push_back({"FX.CLIP", {param::ofFx(each, efx::value), param::fxClipKnee, param::fxClipShape, param::fxClipAsym, -1, -1, param::fxClipMix, param::fxClipGain},
                             {"THR", "KNEE", "SHP", "ASYM", "", "", "MIX", "GAIN"}, {}});
            return t;
        }();
        return table[static_cast<std::size_t>(std::clamp(c, 0, efx::cases - 1))];
    }

    const Page* effectPage(int type)
    {
        switch (type)
        {
            case efx::filt: return findPage("FX.FILT");
            case efx::comb: return findPage("FX.COMB");
            case efx::chor: return findPage("FX.CHOR");
            case efx::noise: return findPage("FX.NOISE");
            case efx::dly: return findPage("FX.DLY");
            case efx::rev: return findPage("FX.REV");
            case efx::dist: return findPage("FX.DIST");
            case efx::gate: return findPage("FX.GATE");
            case efx::drop: return findPage("FX.DROP");
            case efx::flng: return findPage("FX.FLNG");
            case efx::lfo: return findPage("FX.LFO");
            case efx::eq: return findPage("FX.EQ");
            case efx::clip: // la case de CLIP dans la chaine d'usine
                return &clipPage(static_cast<int>(std::find(efx::chain.begin(), efx::chain.end(), static_cast<int>(efx::clip)) - efx::chain.begin()));
            default: return nullptr; // OFF, et KILL, LOFI, GAIN : un niveau, rien d'autre a regler
        }
    }

    std::vector<const Page*> effectPages(const Patch& patch)
    {
        std::vector<const Page*> out;
        std::array<bool, efx::typeCount> seen{};
        for (int c = 0; c < efx::cases; ++c)
        {
            // Comme le moteur (engine/Effects.cpp) : un effet pose deux fois ne compte qu'a sa premiere case.
            const int type = std::clamp(static_cast<int>(valueOf(patch, param::ofFx(c, efx::type))), 0, efx::typeCount - 1);
            if (seen[static_cast<std::size_t>(type)])
                continue;
            seen[static_cast<std::size_t>(type)] = true;
            if (type == efx::clip) // sa page double le seuil : celui de cette case
                out.push_back(&clipPage(c));
            else if (const Page* page = effectPage(type))
                out.push_back(page);
        }
        out.push_back(findPage("BUS"));
        return out;
    }

    const Page& stepPage(int lfo, int index)
    {
        static const std::vector<std::string> numbers = []
        {
            std::vector<std::string> n;
            for (int i = 1; i <= lfo::maxSteps; ++i)
                n.push_back(std::to_string(i));
            return n;
        }();
        static const std::vector<Page> table = []
        {
            std::vector<Page> t;
            for (int l = 0; l < numLfos; ++l)
                for (int p = 0; p < stepPagesPerLfo; ++p)
                {
                    Page page;
                    page.module = "STEP" + std::to_string(l + 1) + " " + std::to_string(p * 8 + 1) + "-" + std::to_string(p * 8 + 8);
                    for (int k = 0; k < 8; ++k)
                    {
                        page.ids[static_cast<std::size_t>(k)] = stepFirst + lfo::stepId(l, p * 8 + k);
                        page.names[static_cast<std::size_t>(k)] = numbers[static_cast<std::size_t>(p * 8 + k)];
                    }
                    t.push_back(std::move(page));
                }
            return t;
        }();
        return table[static_cast<std::size_t>(std::clamp(lfo, 0, numLfos - 1) * stepPagesPerLfo + std::clamp(index, 0, stepPagesPerLfo - 1))];
    }

    const Page& noStepPage()
    {
        static const Page page{"STEPS", {-1, -1, -1, -1, -1, -1, -1, -1}, {"", "", "", "", "", "", "", ""}};
        return page;
    }

    bool macroRouted(const Patch& patch, int macro)
    {
        for (const Route& route : patch.routes)
            if (route.source == source::macro1 + macro)
                return true;
        return false;
    }

    void drawSignAt(screen::Screen& screen, int x, int y, Sign sign, float v)
    {
        drawSign(Pen{screen, x, y, W, H}, sign, std::clamp(v, 0.0f, 1.0f));
    }

    void drawNumberAt(screen::Screen& screen, int x, int y, const std::string& text)
    {
        drawNumber(Pen{screen, x, y, W, H}, text);
    }

    void drawPerf(screen::Screen& left, screen::Screen& right, const Patch* first, const Patch* second, const PerfValues* heard)
    {
        using screen::Screen;
        constexpr int zoneY = 1, lineY = 10, nameY = 13, barY = 24, barH = 9, labelY = 37, valueY = 48;
        const auto centred = [](Screen& s, int column, int y, std::string_view text)
        {
            s.text(column * caseWidth + (caseWidth - Screen::textWidth(text)) / 2, y, text);
        };
        const std::array<Screen*, 2> screens{&left, &right};
        const std::array<const Patch*, 2> patches{first, second};
        for (std::size_t which = 0; which < 2; ++which)
        {
            Screen& s = *screens[which];
            for (int c = 0; c < perf::macros; ++c)
                centred(s, c, zoneY, perf::zones[which * 4 + static_cast<std::size_t>(c)]);
            s.fill(0, lineY, Screen::maxWidth, 1);
            const Patch* patch = patches[which];
            if (patch == nullptr)
                continue;
            s.text(3, nameY, shown((which == 0 ? "P1 " : "P2 ") + patch->name, 30));
            for (int c = 0; c < perf::macros; ++c)
            {
                if (!macroRouted(*patch, c))
                    continue;
                const float set = heard != nullptr ? (*heard)[which][static_cast<std::size_t>(c)]
                                                    : patch->params[static_cast<std::size_t>(param::ofMacro(c))];
                const float v = std::clamp(set, 0.0f, 1.0f);
                const int x = c * caseWidth + 4;
                const int w = caseWidth - 8;
                s.fill(x, barY, w, barH);
                s.fill(x + 1, barY + 1, w - 2, barH - 2, false);
                s.fill(x + 2, barY + 2, static_cast<int>(std::lround(v * static_cast<float>(w - 4))), barH - 4);
                centred(s, c, labelY, perf::names[static_cast<std::size_t>(c)]);
                centred(s, c, valueY, std::to_string(static_cast<int>(std::lround(v * 127.0f))));
            }
        }
    }

    void drawPage(screen::Screen& left, screen::Screen& right, const Page& page, const Patch& patch, const Live* live, const Marks& marks)
    {
        if (live != nullptr && !live->sounding)
            live = nullptr;
        // Le patch joue, calcule une fois pour les 8 cases.
        const Patch heard = live != nullptr ? played(patch, *live) : Patch{};

        constexpr int bandY = 3;
        constexpr int caseY = 18;
        // Pages des cases de la matrice (slice 8.G) : l'emplacement regle, « MATRIXA 3/8 ».
        if (isMatrix(page.ids[0]))
        {
            const int slot = patch.matrices.nearest(valueOf(patch, param::matrixPosition));
            left.text(3, bandY, shown(page.module + " " + (slot < 0 ? std::string("-") : std::to_string(slot + 1)) + "/" + std::to_string(numSlots), 14));
        }
        else
            left.text(3, bandY, shown(page.module, 12));
        // Texte cale a droite du bandeau d'un ecran ; `lit` : en video inverse.
        // Il efface ce qu'il recouvre (un nom long peut mordre sur le nom du module).
        const auto tag = [](screen::Screen& s, const std::string& text, bool lit)
        {
            if (text.empty())
                return;
            const int w = Screen::textWidth(text);
            const int x = s.columns() - 3 - w;
            s.fill(x - 3, bandY - 2, w + 5, Screen::glyphHeight + 4, lit);
            s.text(x, bandY, text, 1, !lit);
        };
        // Encodeur touche sur une case qui porte un reglage : son nom long et
        // sa valeur au bandeau de l'ecran qui porte l'encodeur, comme sur le
        // Digitone, a la place du nom du patch ou de la partie.
        const int touched = marks.touched >= 0 && marks.touched < 8 && page.ids[static_cast<std::size_t>(marks.touched)] >= 0 ? marks.touched : -1;
        const std::string held = touched < 0 ? std::string{}
                                             : longName(page.ids[static_cast<std::size_t>(touched)], page.names[static_cast<std::size_t>(touched)], patch)
                                                   + (marks.notice.empty() ? "=" + valueText(page.ids[static_cast<std::size_t>(touched)], patch)
                                                                           : " " + marks.notice);
        const bool parts = marks.part >= 0;
        const auto part = [&](int which)
        {
            const std::string& name = marks.parts[static_cast<std::size_t>(which)];
            return name.empty() ? std::string{} : "P" + std::to_string(which + 1) + ":" + shown(name, 20);
        };
        if (touched >= 0 && touched < 4)
            tag(left, held, false);
        else if (parts)
            tag(left, part(0), marks.part == 0);
        if (!marks.aim.empty())
            tag(right, marks.aim, true);
        else if (touched >= 4)
            tag(right, held, false);
        else if (parts)
            tag(right, part(1), marks.part == 1);
        else
            tag(right, shown(patch.name, 20), false);
        // Points de page : une colonne dans la marge droite de l'ecran droit,
        // centree sur la hauteur des vignettes ; le point courant en carre.
        if (marks.pages >= 2)
        {
            const int gap = std::clamp((height - 3) / (marks.pages - 1), 1, 5);
            const int top = caseY + (height - gap * (marks.pages - 1)) / 2;
            const int column = right.columns() - 2;
            for (int p = 0; p < marks.pages; ++p)
            {
                if (p == marks.current)
                    right.fill(column - 1, top + p * gap - 1, 3, 3);
                else
                    right.set(column, top + p * gap);
            }
        }
        // Valeurs chiffrees (slice 14.D) : chaque case ecrit sa valeur en gros,
        // celle du patch, sans dessin ni groupe ; une route, sa profondeur.
        if (marks.values)
        {
            for (int i = 0; i < 8; ++i)
            {
                const auto k = static_cast<std::size_t>(i);
                const int id = page.ids[k];
                if (id < 0 || id >= allCount)
                    continue;
                screen::Screen& screen = i < 4 ? left : right;
                const int x = (i % 4) * caseWidth + (caseWidth - width) / 2;
                std::string big;
                if (isRouteDepth(id))
                    big = routeText(patch, id - param::routeFirst).source.empty() ? std::string{} : elektron(id, patch);
                else if (isStepValue(id) && lfo::indexOfStep(id - stepFirst) >= patch.steps[static_cast<std::size_t>(lfo::lfoOfStep(id - stepFirst))].count)
                    big = "--";
                else
                    big = valueText(id, patch);
                if (big.empty())
                    continue;
                const int scale = Screen::textWidth(big, 2) <= width ? 2 : 1;
                screen.text(x + (width - Screen::textWidth(big, scale)) / 2, caseY + (height - Screen::glyphHeight * scale) / 2, big, scale);
                std::string name(page.names[k]);
                if (const int typeId = effectTypeOf(id); typeId >= 0)
                    if (name = shown(choice(typeId, patch)); name.empty())
                        name = "OFF";
                screen.text(x, caseY + nameY, name);
            }
            return;
        }
        const Patch& read = live != nullptr ? heard : patch;
        std::array<bool, 8> grouped{};
        for (const Page::Group& group : page.groups)
        {
            drawGroup(group.first < 4 ? left : right, (group.first % 4) * caseWidth + (caseWidth - width) / 2, caseY, page, group, patch, read, live, touched);
            for (int k = 0; k < group.count; ++k)
                grouped[static_cast<std::size_t>(group.first + k)] = true;
        }
        for (int i = 0; i < 8; ++i)
        {
            const auto k = static_cast<std::size_t>(i);
            if (!grouped[k])
                drawCaseWith(i < 4 ? left : right, (i % 4) * caseWidth + (caseWidth - width) / 2, caseY, page.ids[k], page.names[k], patch, read, live, i == touched);
        }
        // Cases verrouillees sur le pas tenu (slice 33.D.2) : la ligne du nom en video inverse.
        for (int i = 0; i < 8; ++i)
        {
            if ((marks.locked >> i & 1) == 0)
                continue;
            screen::Screen& s = i < 4 ? left : right;
            for (int y = caseY + nameY - 1; y < caseY + nameY + Screen::glyphHeight + 1; ++y)
                for (int x = (i % 4) * caseWidth + 1; x < (i % 4 + 1) * caseWidth - 1; ++x)
                    s.set(x, y, !s.get(x, y));
        }
        // DEST d'un LFO touchee (slice 32, proposition 3) : la liste des
        // cibles sur l'ecran gauche, a la place des trois premieres cases ;
        // la cible en service au milieu, en video inverse, ses voisines
        // au-dessus et au-dessous, module puis reglage.
        if (touched >= 0 && touched < 8 && isLfoDest(page.ids[static_cast<std::size_t>(touched)]))
        {
            const int route = mainRoute(patch, page.ids[static_cast<std::size_t>(touched)] - lfoDestFirst);
            if (route < 0)
                return;
            std::vector<int> flat;
            for (const auto& ids : offeredDests(patch, route))
                flat.insert(flat.end(), ids.begin(), ids.end());
            const auto found = std::find(flat.begin(), flat.end(), patch.routes[static_cast<std::size_t>(route)].dest);
            if (found == flat.end())
                return;
            constexpr int line = Screen::glyphHeight + 2, rows = 5, wide = 3 * caseWidth - 4;
            const int at = static_cast<int>(found - flat.begin());
            left.fill(0, caseY - 2, 3 * caseWidth, Screen::height - caseY + 2, false);
            for (int row = 0; row < rows; ++row)
            {
                const int index = at + row - rows / 2;
                if (index < 0 || index >= static_cast<int>(flat.size()))
                    continue;
                const RouteText text = destText(patch, flat[static_cast<std::size_t>(index)]);
                const int y = caseY + row * line;
                const bool current = index == at;
                if (current)
                    left.fill(0, y - 1, wide, line);
                left.text(3, y, text.module + " " + text.setting, 1, !current);
            }
        }
    }
}
