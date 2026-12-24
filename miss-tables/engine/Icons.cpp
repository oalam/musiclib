#include "engine/Icons.h"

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
            pen.curve([&wave](float x) { return 0.5f + 0.46f * wave[static_cast<std::size_t>(std::lround(x * static_cast<float>(W - 1)))]; }, silent);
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

        EnvShape envShape(const Adsr& e)
        {
            const int hold = W / 4;
            const float roots[3] = {std::sqrt(std::max(0.0f, e.attack)), std::sqrt(std::max(0.0f, e.decay)), std::sqrt(std::max(0.0f, e.release))};
            const float sum = std::max(1.0e-6f, roots[0] + roots[1] + roots[2]);
            const int spare = W - hold - 9;
            const int a = 3 + static_cast<int>(static_cast<float>(spare) * roots[0] / sum);
            const int d = 3 + static_cast<int>(static_cast<float>(spare) * roots[1] / sum);
            return {a, d, hold, W - hold - a - d};
        }

        // Colonne du trace ou l'enveloppe en est (slice 8.D), -1 au repos. La
        // place se deduit du niveau, pas du temps : sur la montee, le niveau
        // lui-meme ; sur une chute, la part du chemin parcourue (99 % au bout
        // du segment). Chute finie : la colonne s'arrete au debut de la tenue.
        int envColumn(const Adsr& e, const Live::Env& now)
        {
            const EnvShape s = envShape(e);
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
            const auto [a, d, hold, r] = envShape(e);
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
            for (int i = 0; i < W; ++i)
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
            const int points[5] = {0, a - 1, a + d - 1, a + d + hold - 1, W - 1};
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
        void drawLfo(const Pen& pen, const Patch& patch, const Target& t)
        {
            const auto of = [&](lfo::Param p) { return value(patch, param::ofLfo(t.index, p)); };
            const int shape = static_cast<int>(of(lfo::shape));
            const float start = of(lfo::phase);
            float cycles = 1.0f;
            float fade = 0.0f;
            if (t.field == lfo::speed || t.field == lfo::mult)
            {
                const auto mult = static_cast<int>(of(lfo::mult));
                cycles = of(lfo::speed) * static_cast<float>(1 << (mult % lfo::multSteps)) / 128.0f;
                cycles = std::clamp(cycles, -8.0f, 8.0f);
            }
            else if (t.field == lfo::fade)
            {
                cycles = 4.0f;
                fade = of(lfo::fade);
            }
            if (cycles == 0.0f)
                return pen.curve([](float) { return 0.5f; }, true);
            pen.curve([=](float x)
                      {
                          float p = start + cycles * x * 0.999f;
                          p -= std::floor(p);
                          float gain = 1.0f;
                          if (fade < 0.0f)
                              gain = std::min(1.0f, x / -fade);
                          else if (fade > 0.0f)
                              gain = std::max(0.0f, 1.0f - x / fade);
                          return 0.5f + 0.46f * gain * lfoShape(shape, p);
                      });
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
        void drawFilter(const Pen& pen, const Patch& patch, const Target& t)
        {
            const auto of = [&](flt::Param p) { return value(patch, param::ofFilter(t.index, p)); };
            const int type = static_cast<int>(of(flt::type));
            const Family family = familyOf(type);
            const float res = of(flt::res);
            const float morph = of(flt::morph);
            const float span = std::log2(flt::maxHz / flt::minHz);              // octaves sur la largeur
            const float cut = std::log2(std::max(flt::minHz, of(flt::cutoff)) / flt::minHz); // octaves depuis 20 Hz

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
    }

    namespace
    {
        // ---- Effets et bus (slice 8.E.2) ---------------------------------

        // Cran d'une valeur de 0 a 1 dans une liste de n crans egaux, comme PartFx.
        int notch(float v, int n) { return std::clamp(static_cast<int>(v * static_cast<float>(n)), 0, n - 1); }

        // Valeur du parametre d'effet `type` : celle de la premiere case qui
        // le porte, sinon son neutre.
        float effectValue(const Patch& patch, int type)
        {
            for (int c = 0; c < efx::cases; ++c)
                if (static_cast<int>(value(patch, param::ofFx(c, efx::type))) == type)
                    return value(patch, param::ofFx(c, efx::value));
            const auto at = static_cast<std::size_t>(type - 1);
            return at < effectTable().size() ? effectTable()[at].neutral : 0.0f;
        }

        // Ecart entre deux echos, en colonnes : le temps du delay du bus sur une mesure.
        int echoStep(const Patch& patch)
        {
            const auto at = static_cast<std::size_t>(std::clamp(static_cast<int>(value(patch, busFirst + bus::delayTime)), 0, 3));
            return std::max(4, W * bus::delayTicks[at] / 96);
        }

        constexpr std::array<const char*, fx::dist::types> distNames{"TUBE", "SOFT", "HARD", "DIODE", "OVDR", "LFOLD", "SFOLD", "ASYM", "RECT", "ZSQ", "SSHP", "STOMP"};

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
                case efx::comb: fi::comb(pen, v, notch(effectValue(patch, efx::comb2), fx::comb::notes)); break;
                case efx::comb2: fi::comb2(pen, notch(v, fx::comb::notes)); break;
                case efx::chor: fi::chor(pen, v, 0.0f); break;
                case efx::chor2: fi::chor2(pen, v); break;
                case efx::noise: fi::noise(pen, std::max(0.0f, v), notch(effectValue(patch, efx::noise2), fx::noise::types)); break;
                case efx::noise2: fi::noise2(pen, notch(v, fx::noise::types)); break;
                case efx::gain: fi::gain(pen, v); break;
                case efx::dly: fi::echoes(pen, std::max(0.0f, v), value(patch, busFirst + bus::delayFeedback), echoStep(patch), false); break;
                case efx::rev: fi::rev(pen, std::max(0.0f, v)); break;
                case efx::dist: drawDist(pen, notch(effectValue(patch, efx::dist2), fx::dist::types), v, value(patch, param::fxDistBias)); break;
                case efx::dist2:
                {
                    // Le type : sa courbe au drive de DIST, ou a mi-course s'il est a zero.
                    const float drive = effectValue(patch, efx::dist);
                    drawDist(pen, notch(v, fx::dist::types), drive > 0.0f ? drive : 0.5f, value(patch, param::fxDistBias));
                    break;
                }
                default: drawLevel(pen, std::clamp(std::abs(v), 0.0f, 1.0f)); break; // effet sans dessin : sa valeur en barre
            }
        }

        // Un reglage du bus : les echos du delay, la queue de la reverbe.
        void drawBus(const Pen& pen, const Patch& patch, int b)
        {
            namespace fi = screen::fxicon;
            if (b == bus::delayTime || b == bus::delayFeedback)
                fi::echoes(pen, 1.0f, value(patch, busFirst + bus::delayFeedback), echoStep(patch), false);
            else if (b == bus::reverbTime)
                fi::rev(pen, 0.25f + 0.75f * normalized(busFirst + b, patch));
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
    }

    const ParamInfo& infoOf(int id)
    {
        return isBus(id) ? busTable()[static_cast<std::size_t>(id - busFirst)] : paramTable()[static_cast<std::size_t>(id)];
    }

    float valueOf(const Patch& patch, int id)
    {
        if (isBus(id))
            return patch.bus ? (*patch.bus)[static_cast<std::size_t>(id - busFirst)] : busTable()[static_cast<std::size_t>(id - busFirst)].def;
        return patch.params[static_cast<std::size_t>(id)];
    }

    int effectTypeOf(int id)
    {
        const int c = fxCaseOf(id);
        return c < 0 ? -1 : param::ofFx(c, efx::type);
    }

    Kind kindOf(int id)
    {
        if (fxCaseOf(id) >= 0)
            return Kind::effect;
        if (isBus(id))
            return id - busFirst == bus::delayTime || id - busFirst == bus::delayFeedback || id - busFirst == bus::reverbTime ? Kind::effect : Kind::none;
        if (id == param::fxFiltRes || id == param::fxNoiseLevel || id == param::fxNoiseRes || id == param::fxDistMix || id == param::fxDistRes || id == param::fxFlngFeedback)
            return Kind::level;
        if (id == param::fxDistBias)
            return Kind::pan;
        // Source Plaits : pas de dessin par modele, ses reglages en barres (slice 8.E.3).
        if (id == param::srcHarmonics || id == param::srcTimbre || id == param::srcMorph || id == param::srcAux || id == param::resoStructure)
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
                    case op::morph:
                    case op::proc1Type:
                    case op::proc1Amount:
                    case op::proc2Type:
                    case op::proc2Amount: return Kind::wave;
                    case op::ratio:
                    case op::detune: return Kind::tuning;
                    case op::attack:
                    case op::decay:
                    case op::sustain:
                    case op::release: return Kind::envelope;
                    case op::level:
                    case op::toFilter2: return Kind::level;
                    case op::pan: return Kind::pan;
                    default: return Kind::none;
                }
            case Target::amp:
            case Target::env: return Kind::envelope;
            case Target::lfo: return t.field == lfo::mode ? Kind::none : Kind::lfo;
            case Target::filter: return Kind::filter;
            case Target::matrix: return Kind::matrix;
            default: break;
        }
        if (id == param::ampLevel || id == param::srcLevel || id == param::resoMix)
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
        void drawWith(screen::Screen& screen, int x, int y, int id, const Patch& patch, const Live* live);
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
    void drawWith(screen::Screen& screen, int x, int y, int id, const Patch& patch, const Live* live)
    {
        const Pen pen{screen, x, y, W, H};
        const Target t = targetOf(id);
        switch (kindOf(id))
        {
            case Kind::wave: drawWave(pen, patch, t.index, 1.0f); break;
            case Kind::tuning: drawWave(pen, patch, t.index, std::min(16.0f, value(patch, param::ofOp(t.index, op::ratio)))); break;
            case Kind::envelope:
            {
                const Adsr e = adsrOf(patch, t);
                drawEnvelope(pen, e, t.field - (t.group == Target::op ? static_cast<int>(op::attack) : 0));
                if (live != nullptr)
                {
                    const int which = t.group == Target::op ? Live::opEnvFirst + t.index : (t.group == Target::env ? t.index : Live::ampEnv);
                    if (const int at = envColumn(e, live->envs[static_cast<std::size_t>(which)]); at >= 0)
                        pen.column(at);
                }
                break;
            }
            case Kind::lfo:
                drawLfo(pen, patch, t);
                if (live != nullptr && (t.field == lfo::shape || t.field == lfo::phase))
                {
                    // Le trace part de la phase de depart : la colonne aussi.
                    float p = live->lfoPhase[static_cast<std::size_t>(t.index)] - value(patch, param::ofLfo(t.index, lfo::phase));
                    p -= std::floor(p);
                    pen.column(std::min(W - 1, static_cast<int>(p * static_cast<float>(W))));
                }
                break;
            case Kind::filter: drawFilter(pen, patch, t); break;
            case Kind::matrix: drawMatrix(pen, patch); break;
            case Kind::level: drawLevel(pen, normalized(id, patch)); break;
            case Kind::pan: drawPan(pen, normalized(id, patch)); break;
            case Kind::effect:
                if (isBus(id))
                    drawBus(pen, patch, id - busFirst);
                else
                    drawEffect(pen, patch, fxCaseOf(id));
                break;
            case Kind::resonator: drawResonator(pen, patch, id); break;
            case Kind::none: break;
        }
    }
    }

    std::string label(int id, const Patch& patch)
    {
        if (id < 0 || id >= idCount)
            return {};
        const Target t = targetOf(id);
        const float v = value(patch, id);
        const ParamInfo& info = infoOf(id);
        if (const int c = fxCaseOf(id); c >= 0)
        {
            // DIST et DIST2 : le type en clair, la courbe seule ne le nomme pas.
            const int type = static_cast<int>(value(patch, param::ofFx(c, efx::type)));
            if (type == efx::dist)
                return distNames[static_cast<std::size_t>(notch(effectValue(patch, efx::dist2), fx::dist::types))];
            if (type == efx::dist2)
                return distNames[static_cast<std::size_t>(notch(v, fx::dist::types))];
            return {};
        }
        if (isBus(id))
        {
            switch (id - busFirst)
            {
                case bus::delayTime: return shown(choice(id, patch));
                case bus::delayRise: return shown(number("%+.0f", static_cast<double>(v)));
                case bus::lowCut: return v <= 0.0f ? std::string("OFF") : shown(hertz(v));
                case bus::reverbTime: return shown(seconds(v));
                default: return {};
            }
        }
        if (id == param::fxDistFreq)
            return shown(hertz(v));
        if (id == param::srcPitch || id == param::resoPitch)
            return shown(number("%+.0f", static_cast<double>(v))); // demi-tons
        if (!info.values.empty())
        {
            if (t.group == Target::op && t.field == op::table && patch.wavelists[static_cast<std::size_t>(t.index)] != nullptr)
                return "LIST"; // la liste de formes l'emporte sur la table
            return shown(choice(id, patch));
        }
        switch (t.group)
        {
            case Target::op:
                switch (t.field)
                {
                    case op::ratio: return shown(number("X%.2f", static_cast<double>(v)));
                    case op::detune: return shown(number("%+.0fC", static_cast<double>(v)));
                    case op::attack:
                    case op::decay:
                    case op::release: return shown(seconds(v));
                    // En centiemes : le dessin ne bouge pas sur une table a une seule forme ou sans mutant choisi.
                    case op::position:
                    case op::proc1Amount:
                    case op::proc2Amount: return shown(number("%.0f", static_cast<double>(v) * 100.0));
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
                    case flt::env:
                    case flt::key: return shown(number("%.0f", static_cast<double>(v) * 100.0)); // en centiemes : le dessin ne le montre pas
                    default: return {};
                }
            default: return {};
        }
    }

    namespace
    {
    // patch : les noms et les valeurs en clair ; heard : ce que le dessin lit.
    void drawCaseWith(screen::Screen& screen, int x, int y, int id, std::string_view name, const Patch& patch, const Patch& heard, const Live* live)
    {
        if (id < 0 || id >= idCount)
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
        const std::string text = label(id, patch);
        if (kindOf(id) == Kind::none)
        {
            // Pas de dessin : la valeur en gros dans la zone de la vignette.
            const ParamInfo& info = infoOf(id);
            const std::string big = !text.empty() ? text : shown(number(info.max - info.min > 4.0f ? "%.0f" : "%.2f", static_cast<double>(value(patch, id))));
            const int scale = Screen::textWidth(big, 2) <= width ? 2 : 1;
            screen.text(x + (width - Screen::textWidth(big, scale)) / 2, y + (height - Screen::glyphHeight * scale) / 2, big, scale);
            screen.text(x, y + nameY, name);
            return;
        }
        drawWith(screen, x, y, id, heard, live);
        screen.text(x, y + nameY, name);
        if (!text.empty())
        {
            // Une valeur trop longue pour tenir a cote du nom prend sa place.
            if (Screen::textWidth(name) + 4 + Screen::textWidth(text) > width)
                screen.fill(x, y + nameY, width, Screen::glyphHeight, false);
            screen.text(x + width - Screen::textWidth(text), y + nameY, text);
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
                // Le niveau en premiere case, comme LEV sur la Digitakt II.
                t.push_back({n, {of(op::level), of(op::table), of(op::position), of(op::ratio), of(op::detune), of(op::pan), -1, -1},
                             {"LVL", "TBL", "POS", "RAT", "DET", "PAN", "", ""}});
                t.push_back({n + "ENV", {of(op::attack), of(op::decay), of(op::sustain), of(op::release), of(op::toFilter2), of(op::phase), of(op::morph), -1},
                             {"ATK", "DEC", "SUS", "REL", "FLT2", "PHS", "MRPH", ""}});
                // Les deux mutants de l'operateur : le type, puis la dose.
                t.push_back({n + "MUT", {of(op::proc1Type), of(op::proc1Amount), of(op::proc2Type), of(op::proc2Amount), -1, -1, -1, -1},
                             {"MUT1", "AMT1", "MUT2", "AMT2", "", "", "", ""}});
            }
            t.push_back({"MATRIX", {param::matrixPosition, -1, -1, -1, -1, -1, -1, -1}, {"POS", "", "", "", "", "", "", ""}});
            // MIXER (slice 8.C) : la place de chaque operateur et sa part envoyee au filtre 2.
            t.push_back({"MIXER", {param::ofOp(0, op::pan), param::ofOp(1, op::pan), param::ofOp(2, op::pan), param::ofOp(3, op::pan),
                                   param::ofOp(0, op::toFilter2), param::ofOp(1, op::toFilter2), param::ofOp(2, op::toFilter2), param::ofOp(3, op::toFilter2)},
                         {"PAN1", "PAN2", "PAN3", "PAN4", "F2 1", "F2 2", "F2 3", "F2 4"}});
            for (int f = 0; f < numFilters; ++f)
            {
                const auto of = [f](flt::Param p) { return param::ofFilter(f, p); };
                t.push_back({"FILTER" + std::to_string(f + 1), {of(flt::type), of(flt::cutoff), of(flt::res), of(flt::drive), of(flt::morph), of(flt::env), of(flt::key), param::filterRouting},
                             {"TYP", "CUT", "RES", "DRV", "MRPH", "ENV", "KEY", "ROUT"}});
            }
            t.push_back({"AMP", {param::ampLevel, param::ampAttack, param::ampDecay, param::ampSustain, param::ampRelease, -1, -1, -1}, {"LVL", "ATK", "DEC", "SUS", "REL", "", "", ""}});
            for (int e = 0; e < numEnvs; ++e)
            {
                const auto of = [e](env::Param p) { return param::ofEnv(e, p); };
                t.push_back({"ENV" + std::to_string(e + 1), {of(env::attack), of(env::decay), of(env::sustain), of(env::release), -1, -1, -1, -1}, {"ATK", "DEC", "SUS", "REL", "", "", "", ""}});
            }
            for (int l = 0; l < numLfos; ++l)
            {
                const auto of = [l](lfo::Param p) { return param::ofLfo(l, p); };
                t.push_back({"LFO" + std::to_string(l + 1), {of(lfo::shape), of(lfo::speed), of(lfo::mult), of(lfo::mode), of(lfo::fade), of(lfo::phase), -1, -1},
                             {"SHP", "SPD", "MULT", "MODE", "FADE", "PHS", "", ""}});
            }
            // Source Plaits et resonateur (slice 8.E.3).
            t.push_back({"SRC", {param::srcLevel, param::srcModel, param::srcPitch, param::srcHarmonics, param::srcTimbre, param::srcMorph, param::srcAux, -1},
                         {"LVL", "MDL", "PIT", "HARM", "TIMB", "MRPH", "AUX", ""}});
            t.push_back({"RESO", {param::resoType, param::resoPitch, param::resoStructure, param::resoBrightness, param::resoDamping, param::resoPosition, param::resoMix, -1},
                         {"TYP", "PIT", "STRC", "BRT", "DAMP", "POS", "MIX", ""}});
            // Effets et bus (slice 8.E.2).
            t.push_back({"FX", {param::ofFx(0, efx::value), param::ofFx(1, efx::value), param::ofFx(2, efx::value), param::ofFx(3, efx::value),
                                param::ofFx(4, efx::value), param::ofFx(5, efx::value), param::ofFx(6, efx::value), param::ofFx(7, efx::value)},
                         {"FX1", "FX2", "FX3", "FX4", "FX5", "FX6", "FX7", "FX8"}});
            t.push_back({"FX2", {param::fxFiltRes, param::fxNoiseLevel, param::fxNoiseRes, param::fxFlngFeedback, -1, -1, -1, -1}, {"FRES", "NLVL", "NRES", "FFBK", "", "", "", ""}});
            t.push_back({"FXDIST", {param::fxDistMix, param::fxDistFilter, param::fxDistFreq, param::fxDistRes, param::fxDistShape, param::fxDistBias, -1, -1},
                         {"MIX", "FLT", "FREQ", "RES", "SHP", "BIAS", "", ""}});
            t.push_back({"BUS", {busFirst + bus::delayTime, busFirst + bus::delayFeedback, busFirst + bus::delayRise, busFirst + bus::lowCut, busFirst + bus::reverbTime, -1, -1, -1},
                         {"TIME", "FBK", "RISE", "LCUT", "REV", "", "", ""}});
            return t;
        }();
        return table;
    }

    const Page* findPage(std::string_view module)
    {
        for (const Page& page : pages())
            if (page.module == module)
                return &page;
        return nullptr;
    }

    void drawPage(screen::Screen& left, screen::Screen& right, const Page& page, const Patch& patch, const Live* live)
    {
        if (live != nullptr && !live->sounding)
            live = nullptr;
        // Le patch joue, calcule une fois pour les 8 cases.
        const Patch heard = live != nullptr ? played(patch, *live) : Patch{};

        constexpr int bandY = 3;
        constexpr int caseY = 18;
        left.text(3, bandY, shown(page.module, 12));
        const std::string name = shown(patch.name, 20);
        right.text(right.columns() - 3 - Screen::textWidth(name), bandY, name);
        for (int i = 0; i < 8; ++i)
        {
            const auto k = static_cast<std::size_t>(i);
            drawCaseWith(i < 4 ? left : right, (i % 4) * caseWidth + (caseWidth - width) / 2, caseY, page.ids[k], page.names[k], patch, live != nullptr ? heard : patch, live);
        }
    }
}
