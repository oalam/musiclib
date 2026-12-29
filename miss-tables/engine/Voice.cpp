#include "engine/Voice.h"

#include "engine/Params.h"
#include "engine/TableBank.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace misstables
{
    namespace
    {
        // Lecture d'un cycle de `size` points (plus un), phase dans [0, 1[.
        inline float readCycle(const float* cycle, int size, float phase)
        {
            const float x = phase * static_cast<float>(size);
            const int i = static_cast<int>(x);
            return cycle[i] + (cycle[i + 1] - cycle[i]) * (x - static_cast<float>(i));
        }
    }

    Voice::Voice()
        : morphCycles_(static_cast<std::size_t>(numOps * 2) * (Wavetable::size + 1), 0.0f)
    {
    }

    void Voice::start(int note, float velocity, const Patch& patch, double rate, std::uint64_t age,
                      const Controls& controls)
    {
        const float* params = patch.params.data();
        steps_ = &patch.steps;
        // La note reprend une voix qui sonne encore (MONO sans silence entre
        // deux notes, voix volee) : repartir de zero ferait un clic. Les
        // enveloppes remontent de la ou elles sont, les oscillateurs gardent
        // leur phase, les filtres leur etat, les niveaux glissent.
        const bool running = active();
        restart_ = running;
        mod_ = patch.params;
        note_ = note;
        velocity_ = velocity;
        pressure_ = 0.0f;
        rate_ = rate;
        age_ = age;
        fresh_ = true;
        glide_ = 0.0f;
        // Accent : decide a la note, par la velocite.
        const float amount = params[param::accentAmount];
        accent_ = amount > 0.0f && velocity >= params[param::accentThreshold] ? amount : 0.0f;
        accentGain_ = std::pow(10.0f, accent::gainDb * accent_ / 20.0f);
        for (int o = 0; o < numOps; ++o)
        {
            auto& op = ops_[static_cast<std::size_t>(o)];
            // RESET : phase a zero a chaque note. FREE : l'oscillateur de la
            // voix repart d'ou il s'etait arrete.
            if (!running)
            {
                if (params[param::ofOp(o, op::phase)] < 0.5f)
                    op.phase = 0.0;
                op.dcIn = 0.0f;
                op.dcOut = 0.0f;
                op.last = 0.0f;
                op.before = 0.0f;
                op.env.reset();
            }
            op.morphTable = nullptr;
            op.env.set(params[param::ofOp(o, op::attack)], params[param::ofOp(o, op::decay)],
                       params[param::ofOp(o, op::sustain)], params[param::ofOp(o, op::release)], rate);
            op.env.gate(true);
        }
        for (int e = 0; e < numEnvs; ++e)
        {
            auto& env = envs_[static_cast<std::size_t>(e)];
            // env1.reset sur ON (slice 24.D) : l'enveloppe 1 repart de zero meme
            // quand la note reprend une voix qui sonne.
            if (!running || (e == 0 && params[param::env1Reset] > 0.5f))
                env.reset();
            // L'accent raccourcit la chute de l'enveloppe 1, celle des filtres.
            const float cut = e == 0 ? 1.0f - accent::decayCut * accent_ : 1.0f;
            env.set(params[param::ofEnv(e, env::attack)], params[param::ofEnv(e, env::decay)] * cut,
                    params[param::ofEnv(e, env::sustain)], params[param::ofEnv(e, env::release)], rate);
            // env1.delay (slice 24.D) : l'attaque de l'enveloppe 1 attend.
            env.gate(true, e == 0 ? static_cast<int>(static_cast<double>(params[param::env1Delay]) * rate) : 0);
        }
        for (int l = 0; l < numLfos; ++l)
        {
            auto& lfo = lfos_[static_cast<std::size_t>(l)];
            // FRE et HLD : le LFO de la voix continue d'ou il s'etait arrete.
            // TRG, ONE, HLF : il repart de sa phase de depart.
            const int mode = static_cast<int>(params[param::ofLfo(l, lfo::mode)]);
            if (mode == lfo::trg || mode == lfo::one || mode == lfo::hlf)
                lfo.phase = static_cast<double>(params[param::ofLfo(l, lfo::phase)]);
            lfo.travelled = 0.0;
            lfo.seconds = 0.0;
            lfo.seed = lfo.seed * 1664525u + 1013904223u + static_cast<std::uint32_t>(age * 7919u + static_cast<std::uint64_t>(l));
            lfo.held = static_cast<float>(lfo.seed >> 8) / 8388608.0f - 1.0f;
            lfo.sampled = lfoShape(l, static_cast<float>(lfo.phase - std::floor(lfo.phase))); // HLD
        }
        if (!running)
            amp_.reset();
        amp_.set(params[param::ampAttack], params[param::ampDecay], params[param::ampSustain],
                 params[param::ampRelease], rate);
        amp_.gate(true);
        dcCoef_ = static_cast<float>(1.0 - 2.0 * std::numbers::pi * dcCutoff / rate);

        // Premieres valeurs : posees d'un coup, sans glissement.
        modulate(patch, controls, 0);
        update(patch);
        for (int o = 0; o < numOps; ++o)
        {
            auto& op = ops_[static_cast<std::size_t>(o)];
            op.procAmount = {mod_[static_cast<std::size_t>(param::ofOp(o, op::proc1Amount))],
                             mod_[static_cast<std::size_t>(param::ofOp(o, op::proc2Amount))]};
            if (running)
                continue;
            op.curLevel = op.level;
            op.curLeft = op.left;
            op.curRight = op.right;
            op.curShare = op.share;
        }
        if (!running)
            curGain_ = gain_;
        heard_ = patch.matrices.at(mod_[param::matrixPosition]);
    }

    void Voice::glideTo(int note)
    {
        glide_ += static_cast<float>(note_ - note);
        note_ = note;
    }

    void Voice::advanceGlide(int n)
    {
        if (glide_ == 0.0f)
            return;
        const double samples = static_cast<double>(mod_[param::voiceGlide]) * rate_;
        glide_ = samples < 1.0 ? 0.0f : glide_ * static_cast<float>(std::exp(-4.6 * n / samples));
        if (std::abs(glide_) < 0.001f) // un millieme de demi-ton : arrive
            glide_ = 0.0f;
    }

    void Voice::release()
    {
        amp_.gate(false);
        for (auto& op : ops_)
            op.env.gate(false);
        for (auto& env : envs_)
            env.gate(false);
    }

    void Voice::kill()
    {
        amp_.reset();
        note_ = -1;
    }

    void Voice::forgetTable(const Wavetable* table)
    {
        for (auto& op : ops_)
            if (op.morphTable == table)
                op.morphTable = nullptr;
    }

    void Voice::live(Live& out) const
    {
        out.sounding = active();
        for (int e = 0; e < numEnvs; ++e)
            out.envs[static_cast<std::size_t>(e)] = {envs_[static_cast<std::size_t>(e)].stage(), envs_[static_cast<std::size_t>(e)].value()};
        for (int o = 0; o < numOps; ++o)
            out.envs[static_cast<std::size_t>(Live::opEnvFirst + o)] = {ops_[static_cast<std::size_t>(o)].env.stage(), ops_[static_cast<std::size_t>(o)].env.value()};
        out.envs[Live::ampEnv] = {amp_.stage(), amp_.value()};
        for (int l = 0; l < numLfos; ++l)
        {
            const double phase = lfos_[static_cast<std::size_t>(l)].phase;
            out.lfoPhase[static_cast<std::size_t>(l)] = static_cast<float>(phase - std::floor(phase));
        }
        for (std::size_t k = 0; k < out.ids.size(); ++k)
        {
            const int id = out.ids[k];
            out.values[k] = id >= 0 && id < param::count ? mod_[static_cast<std::size_t>(id)] : 0.0f;
        }
    }

    float Voice::lfoShape(int l, float p) const
    {
        switch (static_cast<int>(mod_[static_cast<std::size_t>(param::ofLfo(l, lfo::shape))]))
        {
            case lfo::triangle: return p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
            case lfo::ramp:     return 2.0f * p - 1.0f;
            case lfo::saw:      return 1.0f - 2.0f * p;
            case lfo::square:   return p < 0.5f ? 1.0f : -1.0f;
            case lfo::random:   return lfos_[static_cast<std::size_t>(l)].held;
            case lfo::step:
            {
                // Un cycle parcourt toute la liste, pas de meme duree, sans fondu entre eux.
                if (steps_ == nullptr)
                    return 0.0f;
                const StepList& steps = (*steps_)[static_cast<std::size_t>(l)];
                if (steps.count <= 0)
                    return 0.0f;
                const int i = std::clamp(static_cast<int>(p * static_cast<float>(steps.count)), 0, steps.count - 1);
                return steps.values[static_cast<std::size_t>(i)];
            }
            default:            return std::sin(2.0f * std::numbers::pi_v<float> * p);
        }
    }

    float Voice::lfoValue(int l) const
    {
        const auto& lfo = lfos_[static_cast<std::size_t>(l)];
        const int mode = static_cast<int>(mod_[static_cast<std::size_t>(param::ofLfo(l, lfo::mode))]);
        float value = lfo.sampled;
        if (mode != lfo::hld)
        {
            double p = lfo.phase - std::floor(lfo.phase);
            // ONE et HLF arretes au bout de leur course : la fin du cycle, pas
            // son retour au debut.
            const double limit = mode == lfo::one ? 1.0 : 0.5;
            if ((mode == lfo::one || mode == lfo::hlf) && lfo.travelled >= limit && p == 0.0)
                p = 0.999999;
            value = lfoShape(l, static_cast<float>(p));
        }
        // Fondu : positif, le LFO s'eteint apres la note ; negatif, il arrive.
        const float fade = mod_[static_cast<std::size_t>(param::ofLfo(l, lfo::fade))];
        if (fade != 0.0f)
        {
            const auto t = static_cast<float>(std::min(1.0, lfo.seconds / lfo::fadeSeconds(fade)));
            value *= fade > 0.0f ? 1.0f - t : t;
        }
        return value;
    }

    int Voice::fastSlot(int dest)
    {
        if (dest == param::voicePitch)
            return slotPitch;
        if (dest == param::ampLevel)
            return slotGain;
        if (dest < 0 || dest >= numOps * param::perOp)
            return -1;
        const int o = dest / param::perOp;
        switch (dest % param::perOp)
        {
            case op::ratio:    return slotRatio + o;
            case op::detune:   return slotDetune + o;
            case op::pitch:    return slotOpPitch + o;
            case op::level:    return slotLevel + o;
            case op::position: return slotPosition + o;
            default:           return -1;
        }
    }

    void Voice::advanceLfo(int l, int samples, double hz, int mode)
    {
        auto& lfo = lfos_[static_cast<std::size_t>(l)];
        double move = hz * samples / rate_;
        if (mode == lfo::one || mode == lfo::hlf) // un cycle ou un demi-cycle, puis l'arret
        {
            const double left = (mode == lfo::one ? 1.0 : 0.5) - lfo.travelled;
            if (std::abs(move) > left)
                move = left <= 0.0 ? 0.0 : std::copysign(left, move);
            lfo.travelled += std::abs(move);
        }
        lfo.phase += move;
        lfo.seconds += samples / rate_;
        if (lfo.phase >= 1.0 || lfo.phase < 0.0)
        {
            lfo.phase -= std::floor(lfo.phase);
            lfo.seed = lfo.seed * 1664525u + 1013904223u;
            lfo.held = static_cast<float>(lfo.seed >> 8) / 8388608.0f - 1.0f;
        }
    }

    void Voice::modulate(const Patch& patch, const Controls& controls, int advance)
    {
        steps_ = &patch.steps;
        // Les sources avancent avec les valeurs entendues au bloc precedent
        // (un LFO peut donc regler la vitesse d'un autre).
        std::array<float, source::count> src{};
        for (int e = 0; e < numEnvs; ++e)
        {
            auto& env = envs_[static_cast<std::size_t>(e)];
            for (int i = 0; i < advance; ++i)
                env.next();
            src[static_cast<std::size_t>(source::env1 + e)] = env.value();
        }
        // LFO lus par une route rapide : calcules a chaque echantillon.
        std::array<bool, numLfos> traced{};
        const bool canTrace = advance <= maxBlock;
        if (canTrace)
            for (const Route& route : patch.routes)
                if (route.source >= source::lfo1 && route.source < source::lfo1 + numLfos && fastSlot(route.dest) >= 0)
                    traced[static_cast<std::size_t>(route.source - source::lfo1)] = true;
        traceLen_ = canTrace ? advance : 0;
        for (int l = 0; l < numLfos; ++l)
        {
            const auto i = static_cast<std::size_t>(l);
            const int mode = static_cast<int>(mod_[static_cast<std::size_t>(param::ofLfo(l, lfo::mode))]);
            const double hz = lfo::hertz(mod_[static_cast<std::size_t>(param::ofLfo(l, lfo::speed))],
                                         static_cast<int>(mod_[static_cast<std::size_t>(param::ofLfo(l, lfo::mult))]), controls.tempo);
            traced[i] = traced[i] && std::abs(hz) >= controls.fastLfoHz;
            if (traced[i])
                for (int s = 0; s < advance; ++s)
                {
                    trace_[i][static_cast<std::size_t>(s)] = lfoValue(l);
                    advanceLfo(l, 1, hz, mode);
                }
            else
                advanceLfo(l, advance, hz, mode);
            src[static_cast<std::size_t>(source::lfo1 + l)] = lfoValue(l);
        }
        for (int o = 0; o < numOps; ++o)
            src[static_cast<std::size_t>(source::opEnv1 + o)] = ops_[static_cast<std::size_t>(o)].env.value();
        src[source::ampEnv] = amp_.value();
        src[source::velocity] = velocity_;
        src[source::pressure] = pressure_;
        src[source::key] = std::clamp(static_cast<float>(note_ - 60) / 48.0f, -1.0f, 1.0f);
        src[source::wheel] = controls.wheel;
        src[source::bend] = controls.bend;
        for (int m = 0; m < numMacros; ++m)
            src[static_cast<std::size_t>(source::macro1 + m)] = patch.params[static_cast<std::size_t>(param::ofMacro(m))];
        sources_ = src;

        mod_ = patch.params;
        fastCount_ = 0;
        fastSlots_ = 0;
        const auto& table = paramTable();
        // D'abord les routes qui reglent la profondeur d'une autre route, puis
        // les autres : un seul niveau, une route moduleee ne module pas a son
        // tour une profondeur avec sa valeur modulee.
        for (int pass = 0; pass < 2; ++pass)
            for (int r = 0; r < numRoutes; ++r)
            {
                const Route& route = patch.routes[static_cast<std::size_t>(r)];
                if (route.source == source::none || route.dest < 0)
                    continue;
                const bool onRoute = route.dest >= param::routeFirst && route.dest < param::routeFirst + numRoutes;
                if (onRoute != (pass == 0))
                    continue;
                const float depth = pass == 0 ? patch.params[static_cast<std::size_t>(param::ofRoute(r))]
                                              : mod_[static_cast<std::size_t>(param::ofRoute(r))];
                if (depth == 0.0f)
                    continue;
                const auto& info = table[static_cast<std::size_t>(route.dest)];
                const int lfoIndex = route.source - source::lfo1;
                const int slot = fastSlot(route.dest);
                if (slot >= 0 && lfoIndex >= 0 && lfoIndex < numLfos && traced[static_cast<std::size_t>(lfoIndex)])
                {
                    // Route rapide : appliquee a chaque echantillon dans render.
                    fast_[static_cast<std::size_t>(fastCount_++)] = {slot, lfoIndex, depth * (info.max - info.min)};
                    fastSlots_ |= 1u << slot;
                    continue;
                }
                float& v = mod_[static_cast<std::size_t>(route.dest)];
                const float amount = depth * src[static_cast<std::size_t>(route.source)];
                if (info.octaves) // valeur en Hz : la route compte en octaves
                    v = std::clamp(v * std::pow(info.max / info.min, amount), info.min, info.max);
                else
                    v = std::clamp(v + amount * (info.max - info.min), info.min, info.max);
            }
    }

    void Voice::update(const Patch& patch)
    {
        const float* params = mod_.data();
        const double base = 440.0 * std::pow(2.0, (static_cast<double>(note_) + static_cast<double>(glide_) - 69.0
                                                  + static_cast<double>(params[param::voicePitch])) / 12.0);
        hertz_ = base;
        for (int o = 0; o < numOps; ++o)
        {
            auto& op = ops_[static_cast<std::size_t>(o)];
            const double frequency = base * static_cast<double>(params[param::ofOp(o, op::ratio)])
                                     * std::pow(2.0, static_cast<double>(params[param::ofOp(o, op::detune)]) / 1200.0
                                                         + static_cast<double>(params[param::ofOp(o, op::pitch)]) / 12.0);
            op.step = frequency / rate_;
            op.mip = Wavetable::levelFor(frequency, rate_);
            const auto* list = patch.wavelists[static_cast<std::size_t>(o)].get(); // la liste de formes l'emporte
            op.table = list != nullptr ? list : &tableBank().at(static_cast<int>(params[param::ofOp(o, op::table)]));
            op.level = params[param::ofOp(o, op::level)];
            op.position = params[param::ofOp(o, op::position)];
            const float angle = (params[param::ofOp(o, op::pan)] + 1.0f) * std::numbers::pi_v<float> * 0.25f;
            op.left = std::cos(angle);
            op.right = std::sin(angle);
            op.share = params[param::ofOp(o, op::toFilter2)];
        }
        gain_ = velocity_ * params[param::ampLevel] * accentGain_;
        resonance_ = {static_cast<float>(note_) + glide_ - 69.0f + params[param::voicePitch] + params[param::resoPitch],
                      params[param::resoStructure], params[param::resoBrightness], params[param::resoDamping],
                      params[param::resoPosition], params[param::resoMix]};
        source_.model = static_cast<int>(params[param::srcModel]);
        source_.note = static_cast<float>(note_) + glide_ + params[param::voicePitch] + params[param::srcPitch];
        std::copy_n(params + param::srcCaseFirst, numSourceCases, source_.cases.begin());
        source_.level = params[param::srcLevel];
        source_.accent = velocity_;
        source_.gate = held();

        // Filtres : cutoff en demi-tons autour de 440 Hz, plus l'enveloppe 1
        // et le suivi de clavier, cables sans route.
        const double top = std::min(static_cast<double>(flt::maxHz), 0.45 * rate_);
        const auto highest = static_cast<float>(12.0 * std::log2(top / 440.0));
        const auto lowest = static_cast<float>(12.0 * std::log2(static_cast<double>(flt::minHz) / 440.0));
        for (int f = 0; f < numFilters; ++f)
        {
            auto& s = filters_[static_cast<std::size_t>(f)];
            const float pitch = 12.0f * std::log2(params[param::ofFilter(f, flt::cutoff)] / 440.0f)
                                + params[param::ofFilter(f, flt::env)] * envs_[0].value() * flt::envSemitones
                                + accent_ * envs_[0].value() * accent::filterSemitones
                                + params[param::ofFilter(f, flt::key)] * (static_cast<float>(note_ - flt::keyCentre) + glide_);
            s.pitch = std::clamp(pitch, lowest, highest);
            s.res = params[param::ofFilter(f, flt::res)];
            s.drive = params[param::ofFilter(f, flt::drive)];
            s.morph = params[param::ofFilter(f, flt::morph)];
        }
        bandBase_ = params[param::filterBase];
        bandWidth_ = params[param::filterWidth];
    }

    bool Voice::bandNeutral() const { return BaseWidth::neutral(bandBase_, bandWidth_); }

    void Voice::shapeBandOut(VoiceBus& bus, int n)
    {
        if (bandNeutral())
        {
            bandIdle_ = true;
            return;
        }
        n = std::min(n, VoiceBus::size);
        const bool clear = bandIdle_ || (bus.fresh && !bus.restart);
        bandIdle_ = false;
        for (std::size_t side = 0; side < 2; ++side)
        {
            band_[1][side].reset(); // la seconde paire ne sert qu'en PRE et en parallele
            BaseWidth& band = band_[0][side];
            if (clear)
                band.reset();
            band.set(bandBase_, bandWidth_, rate_);
            float* const x = side == 0 ? bus.outLeft.data() : bus.outRight.data();
            for (int s = 0; s < n; ++s)
                x[s] = band.process(x[s]);
        }
    }

    void Voice::shapeBand(VoiceBus& bus, int n, bool parallel)
    {
        if (BaseWidth::neutral(bandBase_, bandWidth_)) // etat neutre : rien n'est calcule
        {
            bandIdle_ = true;
            return;
        }
        n = std::min(n, VoiceBus::size);
        const bool clear = bandIdle_ || (bus.fresh && !bus.restart);
        bandIdle_ = false;
        const int inputs = parallel ? numFilters : 1;
        if (!parallel) // en serie les deux entrees vont au meme filtre : une seule passe
            for (int s = 0; s < n; ++s)
            {
                const auto i = static_cast<std::size_t>(s);
                bus.left[0][i] += bus.left[1][i];
                bus.right[0][i] += bus.right[1][i];
                bus.left[1][i] = bus.right[1][i] = 0.0f;
            }
        for (std::size_t f = 0; f < numFilters; ++f)
            for (std::size_t side = 0; side < 2; ++side)
            {
                BaseWidth& band = band_[f][side];
                if (clear || static_cast<int>(f) >= inputs)
                    band.reset();
                if (static_cast<int>(f) >= inputs)
                    continue;
                band.set(bandBase_, bandWidth_, rate_);
                float* const x = side == 0 ? bus.left[f].data() : bus.right[f].data();
                for (int s = 0; s < n; ++s)
                    x[s] = band.process(x[s]);
            }
    }

    void Voice::process(VoiceBus& bus, int n, const Patch& patch, const Controls& controls)
    {
        n = std::min(n, VoiceBus::size);
        modulate(patch, controls, n);
        advanceGlide(n);
        update(patch);
        const MatrixState target = patch.matrices.at(mod_[param::matrixPosition]);
        float* const l[numFilters]{bus.left[0].data(), bus.left[1].data()};
        float* const r[numFilters]{bus.right[0].data(), bus.right[1].data()};
        renderInto(l, r, bus.amp.data(), n, heard_, target);
        heard_ = target;
        bus.filter = filters_;
        bus.resonance = resonance_;
        bus.source = source_;
        bus.fresh = fresh_;
        bus.restart = fresh_ && restart_;
        fresh_ = false;
    }

    void Voice::process(float* left, float* right, int n, const Patch& patch, const Controls& controls)
    {
        modulate(patch, controls, n);
        advanceGlide(n);
        update(patch);
        const MatrixState target = patch.matrices.at(mod_[param::matrixPosition]);
        render(left, right, n, heard_, target);
        heard_ = target;
    }

    void Voice::render(float* left, float* right, int n, const MatrixState& from, const MatrixState& to)
    {
        const auto size = static_cast<std::size_t>(n);
        std::vector<float> l1(size), l2(size), r1(size), r2(size), amp(size);
        float* const l[numFilters]{l1.data(), l2.data()};
        float* const r[numFilters]{r1.data(), r2.data()};
        renderInto(l, r, amp.data(), n, from, to);
        for (std::size_t s = 0; s < size; ++s)
        {
            left[s] += (l1[s] + l2[s]) * amp[s];
            right[s] += (r1[s] + r2[s]) * amp[s];
        }
    }

    void Voice::renderInto(float* const* left, float* const* right, float* ampOut, int n, const MatrixState& from,
                           const MatrixState& to)
    {
        // Cases actives, rangees par type. Le type d'une case est celui de
        // l'arrivee du bloc ; si le depart en a un autre (saut de position plus
        // large que le passage par zero), la profondeur repart de zero.
        struct Cell { int source; int target; float depth; float step; };
        std::array<Cell, numCells> phases;
        std::array<Cell, numCells> rings;
        std::array<Cell, numCells> syncs;
        int phaseCount = 0;
        int ringCount = 0;
        int syncCount = 0;
        const float inv = 1.0f / static_cast<float>(n);
        for (int c = 0; c < numCells; ++c)
        {
            const auto i = static_cast<std::size_t>(c);
            const CellType type = to.depth[i] != 0.0f ? to.type[i] : from.type[i];
            const float d0 = from.type[i] == type ? from.depth[i] : 0.0f;
            const float d1 = to.type[i] == type ? to.depth[i] : 0.0f;
            if (d0 == 0.0f && d1 == 0.0f)
                continue;
            const int source = c / numOps;
            const int target = c % numOps;
            if (type == CellType::phase)
                phases[static_cast<std::size_t>(phaseCount++)] = {source, target, d0 * maxIndex, (d1 - d0) * maxIndex * inv};
            else if (type == CellType::ring)
                rings[static_cast<std::size_t>(ringCount++)] = {source, target, d0, (d1 - d0) * inv};
            else if (source != target) // le sync d'un operateur sur lui-meme est sans effet
                syncs[static_cast<std::size_t>(syncCount++)] = {source, target, d0, (d1 - d0) * inv};
        }
        std::array<float, numOps> out = from.out;
        std::array<float, numOps> outStep;
        std::array<float, numOps> levelStep;
        std::array<float, numOps> leftStep;
        std::array<float, numOps> rightStep;
        std::array<float, numOps> shareStep;
        for (std::size_t o = 0; o < numOps; ++o)
        {
            shareStep[o] = (ops_[o].share - ops_[o].curShare) * inv;
            outStep[o] = (to.out[o] - from.out[o]) * inv;
            levelStep[o] = (ops_[o].level - ops_[o].curLevel) * inv;
            leftStep[o] = (ops_[o].left - ops_[o].curLeft) * inv;
            rightStep[o] = (ops_[o].right - ops_[o].curRight) * inv;
        }
        const float gainStep = (gain_ - curGain_) * inv;

        // Routes rapides. La hauteur d'abord : multiplicateur du pas de chaque
        // operateur, echantillon par echantillon ; la copie de la table est
        // celle de la note la plus haute atteinte dans le bloc.
        const bool fast = fastCount_ > 0 && n == traceLen_;
        const bool fastPitch = fast && (fastSlots_ & ((1u << slotLevel) - 1u)) != 0u;
        const bool fastRest = fast && (fastSlots_ >> slotLevel) != 0u;
        const auto& table = paramTable();
        const auto clampTo = [&table](int id, float v) {
            const auto& info = table[static_cast<std::size_t>(id)];
            return std::clamp(v, info.min, info.max);
        };
        std::array<std::array<float, maxBlock>, numOps> mul;
        std::array<int, numOps> mip;
        for (std::size_t o = 0; o < numOps; ++o)
            mip[o] = ops_[o].mip;
        if (fastPitch)
        {
            const float basePitch = mod_[param::voicePitch];
            std::array<float, numOps> highest;
            highest.fill(0.0f);
            for (int s = 0; s < n; ++s)
            {
                std::array<float, slotLevel> sum{};
                for (int c = 0; c < fastCount_; ++c)
                {
                    const Fast& f = fast_[static_cast<std::size_t>(c)];
                    if (f.slot < slotLevel)
                        sum[static_cast<std::size_t>(f.slot)] += f.amount * trace_[static_cast<std::size_t>(f.lfo)][static_cast<std::size_t>(s)];
                }
                const float common = (fastSlots_ & 1u) != 0u
                                         ? std::exp2((clampTo(param::voicePitch, basePitch + sum[slotPitch]) - basePitch) / 12.0f)
                                         : 1.0f;
                for (int o = 0; o < numOps; ++o)
                {
                    float m = common;
                    if ((fastSlots_ & (1u << (slotDetune + o))) != 0u)
                    {
                        const float base = mod_[static_cast<std::size_t>(param::ofOp(o, op::detune))];
                        m *= std::exp2((clampTo(param::ofOp(o, op::detune), base + sum[static_cast<std::size_t>(slotDetune + o)]) - base) / 1200.0f);
                    }
                    if ((fastSlots_ & (1u << (slotOpPitch + o))) != 0u)
                    {
                        const float base = mod_[static_cast<std::size_t>(param::ofOp(o, op::pitch))];
                        m *= std::exp2((clampTo(param::ofOp(o, op::pitch), base + sum[static_cast<std::size_t>(slotOpPitch + o)]) - base) / 12.0f);
                    }
                    if ((fastSlots_ & (1u << (slotRatio + o))) != 0u)
                    {
                        const float base = mod_[static_cast<std::size_t>(param::ofOp(o, op::ratio))];
                        m *= clampTo(param::ofOp(o, op::ratio), base + sum[static_cast<std::size_t>(slotRatio + o)]) / base;
                    }
                    mul[static_cast<std::size_t>(o)][static_cast<std::size_t>(s)] = m;
                    highest[static_cast<std::size_t>(o)] = std::max(highest[static_cast<std::size_t>(o)], m);
                }
            }
            for (std::size_t o = 0; o < numOps; ++o)
                mip[o] = Wavetable::levelFor(ops_[o].step * rate_ * static_cast<double>(highest[o]), rate_);
        }
        const float baseAmp = mod_[param::ampLevel];

        // Morphing spectral : le cycle de l'operateur est recalcule quand sa
        // position, son niveau de bande ou sa table a bouge, puis fondu avec
        // le precedent. Une route rapide vers la position y est lue au debut
        // du bloc seulement.
        std::array<bool, numOps> spectral;
        for (int o = 0; o < numOps; ++o)
        {
            const auto i = static_cast<std::size_t>(o);
            auto& op = ops_[i];
            // Un traitement spectral impose le cycle calcule, meme sur une
            // table d'un cycle ou en melange simple.
            MorphOptions options;
            options.mix = mod_[static_cast<std::size_t>(param::ofOp(o, op::morph))] < 0.5f;
            options.stages[0] = {static_cast<int>(mod_[static_cast<std::size_t>(param::ofOp(o, op::proc1Type))]),
                                 mod_[static_cast<std::size_t>(param::ofOp(o, op::proc1Amount))]};
            options.stages[1] = {static_cast<int>(mod_[static_cast<std::size_t>(param::ofOp(o, op::proc2Type))]),
                                 mod_[static_cast<std::size_t>(param::ofOp(o, op::proc2Amount))]};
            for (auto& stage : options.stages) // les types par echantillon ne passent pas par le cycle calcule
                if (const ProcessorEntry* entry = processorAt(stage.type); entry == nullptr || !entry->spectral())
                    stage = {};
            const bool staged = options.anyStage();
            spectral[i] = staged || (op.table->frames() > 1 && !options.mix);
            if (!spectral[i])
            {
                op.morphTable = nullptr;
                continue;
            }
            float position = op.position;
            if (fastRest && (fastSlots_ & (1u << (slotPosition + o))) != 0u)
            {
                for (int c = 0; c < fastCount_; ++c)
                    if (fast_[static_cast<std::size_t>(c)].slot == slotPosition + o)
                        position += fast_[static_cast<std::size_t>(c)].amount * trace_[static_cast<std::size_t>(fast_[static_cast<std::size_t>(c)].lfo)][0];
                position = clampTo(param::ofOp(o, op::position), position);
            }
            const int level = morphLevel(mip[i], rate_); // bande du cycle : celle du x1 (slice 27.D)
            const bool first = op.morphTable == nullptr;
            bool moved = op.morphTable != op.table || op.morphLevel != level || std::abs(position - op.morphPosition) > 1.0e-4f
                         || options.mix != op.morphOptions.mix;
            for (int s = 0; s < proc::perOp; ++s)
                moved = moved || options.stages[s].type != op.morphOptions.stages[s].type
                        || std::abs(options.stages[s].amount - op.morphOptions.stages[s].amount) > 1.0e-4f;
            if (!first && (op.morphRemaining > 0 || !moved))
                continue;
            if (!first)
            {
                op.morphHalf ^= 1;
                op.morphSizeBefore = op.morphSize;
                op.morphRemaining = n * morphBlocks;
                op.morphMix = 0.0f;
                op.morphStep = 1.0f / static_cast<float>(op.morphRemaining);
            }
            else
                op.morphRemaining = 0;
            op.table->morph(position, level, morphCycle(o, op.morphHalf), morphWork_, options);
            ++morphCount_;
            op.morphOptions = options;
            op.morphTable = op.table;
            op.morphLevel = level;
            op.morphSize = Wavetable::morphSize(level);
            op.morphPosition = position;
        }

        // Traitements par echantillon : la dose glisse sur le bloc. Les
        // fonctions viennent de la table des traitements ; nullptr : l'etage
        // n'agit pas a cet endroit.
        struct Stage
        {
            float (*phase)(float, float, float&);
            float (*wave)(float, float);
            float amount;
            float step;
        };
        std::array<std::array<Stage, proc::perOp>, numOps> stages;
        std::array<bool, numOps> staged{};
        for (int o = 0; o < numOps; ++o)
        {
            const auto i = static_cast<std::size_t>(o);
            const int types[proc::perOp]{static_cast<int>(mod_[static_cast<std::size_t>(param::ofOp(o, op::proc1Type))]),
                                         static_cast<int>(mod_[static_cast<std::size_t>(param::ofOp(o, op::proc2Type))])};
            const float amounts[proc::perOp]{mod_[static_cast<std::size_t>(param::ofOp(o, op::proc1Amount))],
                                             mod_[static_cast<std::size_t>(param::ofOp(o, op::proc2Amount))]};
            for (std::size_t k = 0; k < proc::perOp; ++k)
            {
                float& current = ops_[i].procAmount[k];
                const ProcessorEntry* entry = processorAt(types[k]);
                const bool active = entry != nullptr && entry->perSample() && (amounts[k] != 0.0f || current != 0.0f);
                stages[i][k] = {active ? entry->phase : nullptr, active ? entry->wave : nullptr, current, (amounts[k] - current) * inv};
                staged[i] = staged[i] || active;
                current = amounts[k];
            }
        }

        for (int s = 0; s < n; ++s)
        {
            // Niveau, position de table et pas de chaque operateur a cet
            // echantillon ; les routes rapides s'ajoutent aux valeurs du bloc.
            std::array<float, numOps> level;
            std::array<float, numOps> position;
            std::array<double, numOps> step;
            float gainDelta = 0.0f;
            for (std::size_t o = 0; o < numOps; ++o)
            {
                level[o] = ops_[o].curLevel;
                position[o] = ops_[o].position;
                step[o] = fastPitch ? ops_[o].step * static_cast<double>(mul[o][static_cast<std::size_t>(s)]) : ops_[o].step;
            }
            if (fastRest)
            {
                std::array<float, slotCount - slotLevel> sum{};
                for (int c = 0; c < fastCount_; ++c)
                {
                    const Fast& f = fast_[static_cast<std::size_t>(c)];
                    if (f.slot >= slotLevel)
                        sum[static_cast<std::size_t>(f.slot - slotLevel)] += f.amount * trace_[static_cast<std::size_t>(f.lfo)][static_cast<std::size_t>(s)];
                }
                for (int o = 0; o < numOps; ++o)
                {
                    const auto i = static_cast<std::size_t>(o);
                    level[i] += clampTo(param::ofOp(o, op::level), ops_[i].level + sum[i]) - ops_[i].level;
                    position[i] = clampTo(param::ofOp(o, op::position), position[i] + sum[static_cast<std::size_t>(numOps) + i]);
                }
                gainDelta = velocity_ * (clampTo(param::ampLevel, baseAmp + sum[slotGain - slotLevel]) - baseAmp);
            }

            std::array<float, numOps> pm{};
            for (int c = 0; c < phaseCount; ++c)
            {
                auto& cell = phases[static_cast<std::size_t>(c)];
                const auto& src = ops_[static_cast<std::size_t>(cell.source)];
                // Reinjection : moyenne des deux dernieres sorties, pour qu'elle
                // ne parte pas en bruit a forte profondeur.
                const float signal = cell.source == cell.target ? 0.5f * (src.last + src.before) : src.last;
                pm[static_cast<std::size_t>(cell.target)] += cell.depth * signal;
                cell.depth += cell.step;
            }

            std::array<float, numOps> now;
            // Temps ecoule depuis le retour a zero de la phase, en fraction
            // d'echantillon ; negatif si l'operateur n'a pas boucle.
            std::array<float, numOps> wrapped;
            for (std::size_t o = 0; o < numOps; ++o)
            {
                auto& op = ops_[o];
                float phase = static_cast<float>(op.phase) + pm[o];
                phase -= std::floor(phase);
                if (phase >= 1.0f) // arrondi : 1 - epsilon + epsilon
                    phase = 0.0f;
                float window = 1.0f;
                if (staged[o])
                {
                    for (const Stage& stage : stages[o])
                        if (stage.phase != nullptr)
                            phase = stage.phase(stage.amount, phase, window);
                    if (phase >= 1.0f || phase < 0.0f)
                        phase = 0.0f;
                }
                float wave;
                if (spectral[o])
                {
                    wave = readCycle(morphCycle(static_cast<int>(o), op.morphHalf), op.morphSize, phase);
                    if (op.morphRemaining > 0)
                    {
                        const float before = readCycle(morphCycle(static_cast<int>(o), op.morphHalf ^ 1), op.morphSizeBefore, phase);
                        wave = before + (wave - before) * op.morphMix;
                        op.morphMix += op.morphStep;
                        --op.morphRemaining;
                    }
                }
                else
                    wave = op.table->read(mip[o], position[o], phase);
                if (staged[o])
                {
                    wave *= window;
                    for (Stage& stage : stages[o])
                    {
                        if (stage.wave != nullptr)
                            wave = stage.wave(stage.amount, wave);
                        stage.amount += stage.step;
                    }
                }
                now[o] = wave * op.env.next() * level[o];
                op.curLevel += levelStep[o];
                op.phase += step[o];
                wrapped[o] = -1.0f;
                if (op.phase >= 1.0)
                {
                    op.phase -= std::floor(op.phase);
                    wrapped[o] = static_cast<float>(op.phase / step[o]);
                }
            }

            // Anneau : fondu du direct vers cible x source. Sur la diagonale,
            // l'operateur est multiplie par lui-meme, au meme echantillon (sa
            // sortie precedente, deja passee par l'anneau, resterait a zero), et
            // la tension continue du carre est retiree par un passe-haut.
            for (int c = 0; c < ringCount; ++c)
            {
                auto& cell = rings[static_cast<std::size_t>(c)];
                auto& tgt = ops_[static_cast<std::size_t>(cell.target)];
                float& v = now[static_cast<std::size_t>(cell.target)];
                if (cell.source == cell.target)
                {
                    const float product = cell.depth * v * v;
                    tgt.dcOut = product - tgt.dcIn + dcCoef_ * tgt.dcOut;
                    tgt.dcIn = product;
                    v = v * (1.0f - cell.depth) + tgt.dcOut;
                }
                else
                    v *= 1.0f - cell.depth + cell.depth * ops_[static_cast<std::size_t>(cell.source)].last;
                cell.depth += cell.step;
            }

            // Sync : la phase de la cible, a l'instant ou la source a boucle,
            // est ramenee vers zero d'une fraction egale a la profondeur (1 :
            // hard sync), puis avance du temps ecoule depuis.
            for (int c = 0; c < syncCount; ++c)
            {
                auto& cell = syncs[static_cast<std::size_t>(c)];
                const float since = wrapped[static_cast<std::size_t>(cell.source)];
                if (since >= 0.0f)
                {
                    auto& tgt = ops_[static_cast<std::size_t>(cell.target)];
                    const double travelled = static_cast<double>(since) * step[static_cast<std::size_t>(cell.target)];
                    double atWrap = tgt.phase - travelled;
                    if (atWrap < 0.0)
                        atWrap += 1.0;
                    tgt.phase = atWrap * (1.0 - static_cast<double>(cell.depth)) + travelled;
                    tgt.phase -= std::floor(tgt.phase);
                }
                cell.depth += cell.step;
            }

            // Chaque operateur partage sa sortie entre les deux filtres.
            float l = 0.0f;
            float r = 0.0f;
            float l2 = 0.0f;
            float r2 = 0.0f;
            for (std::size_t o = 0; o < numOps; ++o)
            {
                auto& op = ops_[o];
                const float heard = now[o] * out[o];
                const float hl = heard * op.curLeft;
                const float hr = heard * op.curRight;
                const float sl = hl * op.curShare;
                const float sr = hr * op.curShare;
                l += hl - sl;
                r += hr - sr;
                l2 += sl;
                r2 += sr;
                op.curShare += shareStep[o];
                op.curLeft += leftStep[o];
                op.curRight += rightStep[o];
                out[o] += outStep[o];
                op.before = op.last;
                op.last = now[o];
            }

            ampOut[s] = amp_.next() * (curGain_ + gainDelta);
            curGain_ += gainStep;
            left[0][s] = l;
            right[0][s] = r;
            left[1][s] = l2;
            right[1][s] = r2;
        }
        for (auto& op : ops_) // sans derive d'arrondi d'un bloc a l'autre
        {
            op.curLevel = op.level;
            op.curLeft = op.left;
            op.curRight = op.right;
            op.curShare = op.share;
        }
        curGain_ = gain_;
    }
}
