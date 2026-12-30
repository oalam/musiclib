#include "engine/Synth.h"

#include "engine/TableBank.h"

#include <algorithm>
#include <cmath>

namespace misstables
{
    namespace
    {
        int validFactor(int f) { return f == 2 || f == 4 ? f : 1; }
        // Niveau du patch (slice 22.B) : dB vers facteur ; glissement d'une
        // dizaine de millisecondes a 48 kHz, pour qu'un cran d'encodeur ne claque pas.
        float patchGainOf(float db) { return db == 0.0f ? 1.0f : std::pow(10.0f, db / 20.0f); }
        constexpr float patchGainGlide = 0.002f;
    }

    Synth::Synth(int oversampling)
        : factor_(validFactor(oversampling)), rate_(sampleRate * factor_), parts_{{Part(factor_), Part(factor_)}}
    {
        Wavetable::prepareMorph();
        tableBank(); // les tables d'usine se calculent ici, pas a la premiere note
        parts_[1].patch = defaultPatch();
        loadPatch(0, defaultPatch());
    }

    void Synth::loadPatch(int part, const Patch& patch)
    {
        if (!valid(part))
            return;
        Part& target = parts_[static_cast<std::size_t>(part)];
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part || !voices_[v].active())
                voices_[v].kill();
        target.stackCount = 0;
        target.lead = -1;
        target.resonators.clear();
        target.scope.clear();
        target.fx.prepare(sampleRate);
        target.fxSources.fill(0.0f);
        // Le bus et le limiteur sont communs : ils ne repartent de zero que
        // si l'autre partie ne joue pas, pour ne pas couper sa queue.
        if (!parts_[static_cast<std::size_t>(1 - part)].on)
        {
            bus_.prepare(sampleRate);
            limiter_.prepare(sampleRate);
            ceiling_.prepare(sampleRate);
        }
        target.patch = patch;
        target.glides.fill({}); // les valeurs de jeu sont oubliees (slice 29)
        target.on = true;
        target.patchGain = target.patchGainNow = patchGainOf(patch.levelDb);
        chooseBus();
    }

    int Synth::busOwner() const
    {
        const auto of = [this](std::size_t p) { return p == 0 || parts_[p].on ? parts_[p].patch.bus : std::optional<BusParams>{}; };
        return ::misstables::busOwner(of(0), of(1));
    }

    void Synth::chooseBus()
    {
        const int owner = busOwner();
        busParams_ = owner < 0 ? defaultBus() : *parts_[static_cast<std::size_t>(owner)].patch.bus;
    }

    void Synth::clearPart(int part)
    {
        if (part != 1)
            return;
        Part& target = parts_[1];
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part)
                voices_[v].kill();
        target.stackCount = 0;
        target.lead = -1;
        target.resonators.clear();
        target.scope.clear();
        target.on = false;
        chooseBus(); // partie eteinte : elle compte pour « sans bus » (slice 28.A)
    }

    void Synth::setParam(int part, int id, float value)
    {
        if (!valid(part) || id < 0 || id >= param::count)
            return;
        const auto& info = paramTable()[static_cast<std::size_t>(id)];
        Part& target = parts_[static_cast<std::size_t>(part)];
        // Le dernier venu l'emporte : une rampe de CC en cours s'arrete.
        for (auto& each : target.glides)
            if (each.id == id)
                each = {};
        target.patch.params[static_cast<std::size_t>(id)] = std::clamp(value, info.min, info.max);
    }

    void Synth::glide(Part& target, int id, float value)
    {
        Part::Glide* slot = nullptr;
        for (auto& each : target.glides)
            if (each.id == id)
                slot = &each;
        for (auto& each : target.glides)
            if (slot == nullptr && each.id < 0)
                slot = &each;
        if (slot == nullptr) // toutes prises : la valeur est posee d'un coup
            target.patch.params[static_cast<std::size_t>(id)] = value;
        else
            *slot = {id, value, ccmap::glideSamples};
    }

    void Synth::advanceGlides(Part& target, int frames)
    {
        for (auto& each : target.glides)
        {
            if (each.id < 0)
                continue;
            float& now = target.patch.params[static_cast<std::size_t>(each.id)];
            if (frames >= each.left)
            {
                now = each.target;
                each = {};
                continue;
            }
            now += (each.target - now) * static_cast<float>(frames) / static_cast<float>(each.left);
            each.left -= frames;
        }
    }

    void Synth::controlChange(int part, int number, int raw)
    {
        if (!valid(part))
            return;
        Part& target = parts_[static_cast<std::size_t>(part)];
        raw = std::clamp(raw, 0, 127);
        const double course = static_cast<double>(raw) / 127.0;
        if (ccmap::isMacro(number))
        {
            glide(target, param::ofMacro(number - ccmap::firstMacro), static_cast<float>(course));
            return;
        }
        if (ccmap::isCase(number))
        {
            const int slot = number - ccmap::firstCase;
            const int type = static_cast<int>(target.patch.params[static_cast<std::size_t>(param::ofFx(slot, efx::type))]);
            if (type == efx::off)
                return; // case vide : rien a regler
            const bool bipolar = type == efx::filt || type == efx::gain || type == efx::lfo;
            glide(target, param::ofFx(slot, efx::value), ccmap::caseValue(raw, bipolar));
            return;
        }
        const int id = ccTargetOf(target.patch, number);
        if (id < 0)
            return;
        if (id == ccmap::level)
        {
            // Le gain rejoint deja sa cible en douceur (patchGainNow).
            target.patchGain = patchGainOf(static_cast<float>(patchlevel::minDb + course * (patchlevel::maxDb - patchlevel::minDb)));
            return;
        }
        const bool onBus = ccmap::isBus(id);
        const auto& info = onBus ? busTable()[static_cast<std::size_t>(id - ccmap::busFirst)] : paramTable()[static_cast<std::size_t>(id)];
        float value = static_cast<float>(atCourse(info, course));
        if (!info.continuous || !info.values.empty())
            value = std::round(value); // reglage a crans : le plus proche
        value = std::clamp(value, info.min, info.max);
        if (onBus)
            busParams_[static_cast<std::size_t>(id - ccmap::busFirst)] = value; // le bus qui joue, pas celui d'un patch
        else if (info.continuous)
            glide(target, id, value);
        else
            setParam(part, id, value);
    }

    void Synth::setCcEntry(int part, int index, int number, int target)
    {
        if (!valid(part) || index < 0 || index >= ccmap::entries)
            return;
        Patch& patch = parts_[static_cast<std::size_t>(part)].patch;
        if (!patch.cc)
            patch.cc = defaultCcTable();
        (*patch.cc)[static_cast<std::size_t>(index)] = number < 0 ? ccmap::Entry{} : ccmap::Entry{number, target};
    }

    void Synth::setStep(int part, int id, float value)
    {
        if (valid(part))
            misstables::setStep(parts_[static_cast<std::size_t>(part)].patch, id, value);
    }

    void Synth::setMatrix(int part, int slot, int id, float value)
    {
        if (valid(part))
            misstables::setMatrix(parts_[static_cast<std::size_t>(part)].patch, slot, id, value);
    }

    void Synth::setRoute(int part, int route, int source, int dest)
    {
        if (valid(part))
            misstables::setRoute(parts_[static_cast<std::size_t>(part)].patch, route, source, dest);
    }

    Route Synth::route(int part, int route) const
    {
        if (!valid(part) || route < 0 || route >= numRoutes)
            return {};
        return parts_[static_cast<std::size_t>(part)].patch.routes[static_cast<std::size_t>(route)];
    }

    bool Synth::usesTable(int index) const
    {
        for (const auto& part : parts_)
            for (int o = 0; o < numOps; ++o)
                if (static_cast<int>(part.patch.params[static_cast<std::size_t>(param::ofOp(o, op::table))]) == index)
                    return true;
        return false;
    }

    void Synth::forgetTable(const Wavetable* table)
    {
        for (auto& voice : voices_)
            voice.forgetTable(table);
    }

    float Synth::param(int part, int id) const
    {
        if (!valid(part) || id < 0 || id >= param::count)
            return 0.0f;
        return parts_[static_cast<std::size_t>(part)].patch.params[static_cast<std::size_t>(id)];
    }

    void Synth::setLevel(int part, float value)
    {
        if (valid(part))
            parts_[static_cast<std::size_t>(part)].level = std::clamp(value, 0.0f, 1.0f);
    }

    void Synth::setPan(int part, float value)
    {
        if (valid(part))
            parts_[static_cast<std::size_t>(part)].pan = std::clamp(value, -1.0f, 1.0f);
    }

    void Synth::setPatchLevel(int part, float db)
    {
        if (!valid(part))
            return;
        auto& target = parts_[static_cast<std::size_t>(part)];
        target.patch.levelDb = std::clamp(db, patchlevel::minDb, patchlevel::maxDb);
        target.patchGain = patchGainOf(target.patch.levelDb);
    }

    void Synth::setBus(int id, float value, int part)
    {
        if (id < 0 || id >= bus::count)
            return;
        const auto& info = busTable()[static_cast<std::size_t>(id)];
        busParams_[static_cast<std::size_t>(id)] = std::clamp(value, info.min, info.max);
        int owner = busOwner();
        if (owner < 0)
            owner = partOn(part) ? part : 0;
        parts_[static_cast<std::size_t>(owner)].patch.bus = busParams_;
    }

    float Synth::bus(int id) const
    {
        return id < 0 || id >= bus::count ? 0.0f : busParams_[static_cast<std::size_t>(id)];
    }

    int Synth::allocate(int part)
    {
        int chosen = -1;
        for (std::size_t v = 0; v < numVoices && chosen < 0; ++v)
            if (!voices_[v].active())
                chosen = static_cast<int>(v);
        if (chosen < 0)
        {
            // Reservoir plein : une voix de l'autre partie ne cede que si
            // celle-ci en garde au moins partFloor.
            std::array<int, numParts> count{};
            for (std::size_t v = 0; v < numVoices; ++v)
                ++count[static_cast<std::size_t>(owner_[v])];
            const auto older = [&](std::size_t v) {
                return chosen < 0 || voices_[v].age() < voices_[static_cast<std::size_t>(chosen)].age();
            };
            const auto mayYield = [&](std::size_t v) {
                return owner_[v] == part || count[static_cast<std::size_t>(owner_[v])] > partFloor;
            };
            for (std::size_t v = 0; v < numVoices; ++v) // la relachee la plus ancienne
                if (mayYield(v) && !voices_[v].held() && older(v))
                    chosen = static_cast<int>(v);
            if (chosen < 0)
                for (std::size_t v = 0; v < numVoices; ++v) // sinon la tenue la plus ancienne
                    if (mayYield(v) && older(v))
                        chosen = static_cast<int>(v);
        }
        owner_[static_cast<std::size_t>(chosen)] = part;
        return chosen;
    }

    int Synth::takeLead(int part)
    {
        Part& target = parts_[static_cast<std::size_t>(part)];
        if (target.lead >= 0 && owner_[static_cast<std::size_t>(target.lead)] == part)
            return target.lead;
        // La voix de meme rang que la partie si elle est libre ou deja a elle
        // (a une partie : toujours la voix 1), sinon une voix du reservoir.
        const auto own = static_cast<std::size_t>(part);
        if (owner_[own] == part || !voices_[own].active())
        {
            owner_[own] = part;
            target.lead = part;
        }
        else
            target.lead = allocate(part);
        return target.lead;
    }

    void Synth::noteOnMono(int part, int note, float velocity, bool legato)
    {
        Part& target = parts_[static_cast<std::size_t>(part)];
        // La note reprend sa place en haut de la pile ; pile pleine : la plus
        // ancienne sort.
        int kept = 0;
        for (int i = 0; i < target.stackCount; ++i)
            if (target.stack[static_cast<std::size_t>(i)].note != note)
                target.stack[static_cast<std::size_t>(kept++)] = target.stack[static_cast<std::size_t>(i)];
        if (kept == numVoices)
        {
            std::copy(target.stack.begin() + 1, target.stack.end(), target.stack.begin());
            --kept;
        }
        const bool tied = kept > 0;
        target.stack[static_cast<std::size_t>(kept)] = {note, velocity};
        target.stackCount = kept + 1;

        const auto leadAt = static_cast<std::size_t>(takeLead(part));
        Voice& lead = voices_[leadAt];
        for (std::size_t v = 0; v < numVoices; ++v) // restes d'un jeu en POLY
            if (v != leadAt && owner_[v] == part && voices_[v].held())
                voices_[v].release();
        if (legato && tied && lead.held())
            lead.glideTo(note);
        else
            lead.start(note, velocity, target.patch, rate_, ++clock_, target.controls);
    }

    bool Synth::noteOffMono(int part, int note, bool legato)
    {
        Part& target = parts_[static_cast<std::size_t>(part)];
        int at = -1;
        for (int i = 0; i < target.stackCount; ++i)
            if (target.stack[static_cast<std::size_t>(i)].note == note)
                at = i;
        if (at < 0)
            return false;
        const bool top = at == target.stackCount - 1;
        std::copy(target.stack.begin() + at + 1, target.stack.begin() + target.stackCount, target.stack.begin() + at);
        --target.stackCount;
        if (!top)
            return true;
        if (target.stackCount == 0)
        {
            // La voix a pu etre prise par l'autre partie : rien a relacher.
            if (target.lead >= 0 && owner_[static_cast<std::size_t>(target.lead)] == part
                && voices_[static_cast<std::size_t>(target.lead)].held())
                voices_[static_cast<std::size_t>(target.lead)].release();
            return true;
        }
        const Held& back = target.stack[static_cast<std::size_t>(target.stackCount - 1)];
        Voice& lead = voices_[static_cast<std::size_t>(takeLead(part))];
        if (legato && lead.held())
            lead.glideTo(back.note);
        else
            lead.start(back.note, back.velocity, target.patch, rate_, ++clock_, target.controls);
        return true;
    }

    void Synth::noteOn(int part, int note, float velocity)
    {
        if (!partOn(part))
            return;
        Part& target = parts_[static_cast<std::size_t>(part)];
        velocity = std::clamp(velocity, 0.0f, 1.0f);
        const int mode = static_cast<int>(target.patch.params[param::voiceMode]);
        if (mode != voice::poly)
        {
            noteOnMono(part, note, velocity, mode == voice::legato);
            return;
        }
        target.stackCount = 0;
        voices_[static_cast<std::size_t>(allocate(part))].start(note, velocity, target.patch, rate_, ++clock_, target.controls);
    }

    void Synth::noteOff(int part, int note)
    {
        if (!partOn(part))
            return;
        const int mode = static_cast<int>(parts_[static_cast<std::size_t>(part)].patch.params[param::voiceMode]);
        if (mode != voice::poly && noteOffMono(part, note, mode == voice::legato))
            return;
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part && voices_[v].held() && voices_[v].note() == note)
                voices_[v].release();
    }

    void Synth::allNotesOff()
    {
        for (int part = 0; part < numParts; ++part)
            allNotesOff(part);
    }

    void Synth::allNotesOff(int part)
    {
        if (!valid(part))
            return;
        parts_[static_cast<std::size_t>(part)].stackCount = 0;
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part && voices_[v].held())
                voices_[v].release();
    }

    void Synth::pressure(int part, int note, float value)
    {
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part && voices_[v].held() && voices_[v].note() == note)
                voices_[v].setPressure(std::clamp(value, 0.0f, 1.0f));
    }

    void Synth::channelPressure(int part, float value)
    {
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part && voices_[v].held())
                voices_[v].setPressure(std::clamp(value, 0.0f, 1.0f));
    }

    void Synth::renderPart(int part, float* left, float* right, int frames, double ticksPerSample)
    {
        Part& target = parts_[static_cast<std::size_t>(part)];
        advanceGlides(target, frames);
        const auto& params = target.patch.params;
        const int n = frames * factor_;
        std::fill_n(bufferLeft_.begin(), n, 0.0f);
        std::fill_n(bufferRight_.begin(), n, 0.0f);

        // Chaque voix de la partie remplit son bus ; la banque filtre les voix
        // par groupes de 4, applique l'ampli et ajoute au melange.
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            buses_[v].active = n > 0 && owner_[v] == part && voices_[v].active();
            if (buses_[v].active)
                voices_[v].process(buses_[v], n, target.patch, target.controls);
        }
        // Source de chaque voix, ajoutee a l'entree de son filtre 1.
        if (static_cast<int>(params[param::srcModel]) != src::off)
            target.sources.process(buses_, n, factor_);
        // Pied / largeur de chaque voix (slice 24), avant les filtres a types :
        // la source le traverse comme les operateurs.
        // filter.bw sur POST (slice 24.D) : il passe apres eux, sur la sortie
        // de chaque voix rendue a part ; sans voix a filtrer, chemin habituel.
        const bool parallel = params[param::filterRouting] > 0.5f;
        bool post = false;
        if (params[param::filterBw] > 0.5f)
            for (std::size_t v = 0; v < numVoices; ++v)
                post = post || (buses_[v].active && !voices_[v].bandNeutral());
        if (!post)
            for (std::size_t v = 0; v < numVoices; ++v)
                if (buses_[v].active)
                    voices_[v].shapeBand(buses_[v], n, parallel);
        const std::array<int, numFilters> types{static_cast<int>(params[param::ofFilter(0, flt::type)]),
                                                static_cast<int>(params[param::ofFilter(1, flt::type)])};
        // Resonateur en service : la banque rend chaque voix a part, le
        // resonateur de la voix la melange a sa version resonnee.
        const bool resonant = static_cast<int>(params[param::resoType]) != reso::off;
        target.filters.process(buses_, types, parallel, rate_, n, bufferLeft_.data(),
                               bufferRight_.data(), resonant || post);
        if (post)
            for (std::size_t v = 0; v < numVoices; ++v)
            {
                if (!buses_[v].active)
                    continue;
                voices_[v].shapeBandOut(buses_[v], n);
                if (!resonant) // sans resonateur, c'est ici que les voix se melangent
                    for (int s = 0; s < n; ++s)
                    {
                        const auto i = static_cast<std::size_t>(s);
                        bufferLeft_[i] += buses_[v].outLeft[i];
                        bufferRight_[i] += buses_[v].outRight[i];
                    }
            }
        target.resonators.process(buses_, static_cast<int>(params[param::resoType]), rate_, n, bufferLeft_.data(),
                                  bufferRight_.data());

        target.left.process(bufferLeft_.data(), left, frames);
        target.right.process(bufferRight_.data(), right, frames);
        for (int i = 0; i < frames; ++i)
        {
            left[i] *= headroom;
            right[i] *= headroom;
        }
        // Oscilloscope : le son de la partie avant ses effets, cale sur la
        // derniere voix declenchee parmi celles qui sonnent.
        const Voice* last = nullptr;
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part && voices_[v].active() && (last == nullptr || voices_[v].age() > last->age()))
                last = &voices_[v];
        target.scope.push(left, right, frames, last != nullptr ? last->hertz() : 0.0, last != nullptr ? last->age() : 0);
        // Effets de la partie, a la cadence de sortie.
        const bool routed = modulateFx(part);
        target.fx.process(left, right, frames, target.fxSettingsRouted ? target.fxParams : params, target.delaySend.data(), target.reverbSend.data(), position_,
                          ticksPerSample, routed ? &target.fxShift : nullptr, target.chorusSend.data());
        // Niveau du patch (slice 22.B) : a 0 dB et sans glissement en cours,
        // rien n'est touche. Les envois suivent : le bus lit ce signal.
        if (target.patchGain != 1.0f || target.patchGainNow != 1.0f)
        {
            for (int i = 0; i < frames; ++i)
            {
                target.patchGainNow += patchGainGlide * (target.patchGain - target.patchGainNow);
                left[i] *= target.patchGainNow;
                right[i] *= target.patchGainNow;
            }
            if (std::abs(target.patchGain - target.patchGainNow) < 1.0e-5f)
                target.patchGainNow = target.patchGain;
        }
        // Niveau et panoramique (balance) de la partie ; au neutre, rien n'est touche.
        if (target.level != 1.0f || target.pan != 0.0f)
        {
            const float gainLeft = target.level * (target.pan > 0.0f ? 1.0f - target.pan : 1.0f);
            const float gainRight = target.level * (target.pan < 0.0f ? 1.0f + target.pan : 1.0f);
            for (int i = 0; i < frames; ++i)
            {
                left[i] *= gainLeft;
                right[i] *= gainRight;
                target.delaySend[static_cast<std::size_t>(i)] *= target.level;
                target.reverbSend[static_cast<std::size_t>(i)] *= target.level;
                target.chorusSend[static_cast<std::size_t>(i)] *= target.level;
            }
        }
    }

    void Synth::process(float* left, float* right, int frames)
    {
        frames = std::clamp(frames, 0, blockSize);
        const double ticksPerSample = parts_[0].controls.tempo * 24.0 / (60.0 * sampleRate);
        renderPart(0, left, right, frames, ticksPerSample);
        Part& first = parts_[0];
        if (parts_[1].on)
        {
            const Part& second = parts_[1];
            renderPart(1, scratchLeft_.data(), scratchRight_.data(), frames, ticksPerSample);
            for (int i = 0; i < frames; ++i)
            {
                const auto k = static_cast<std::size_t>(i);
                left[i] += scratchLeft_[k];
                right[i] += scratchRight_[k];
                first.delaySend[k] += second.delaySend[k];
                first.reverbSend[k] += second.reverbSend[k];
                first.chorusSend[k] += second.chorusSend[k];
            }
        }
        position_ += static_cast<double>(frames) * ticksPerSample;
        // Bus delay / reverbe commun, puis le limiteur de sortie.
        bus_.process(left, right, first.delaySend.data(), first.reverbSend.data(), frames, busParams_, parts_[0].controls.tempo, first.chorusSend.data());
        if (ceilingOn_)
        {
            // Plafond en crete vraie (slice 31.C), regle par bus.ceiling.
            const float db = std::clamp(busParams_[bus::ceiling], bus::ceilingMinDb, 0.0f);
            const float ceiling = static_cast<float>(std::pow(10.0, static_cast<double>(db) / 20.0));
            for (int i = 0; i < frames; ++i)
                ceiling_.process(left[i], right[i], ceiling);
            return;
        }
        for (int i = 0; i < frames; ++i)
            limiter_.process(left[i], right[i], true);
    }

    bool Synth::modulateFx(int part)
    {
        const auto isCase = [](int dest) {
            return dest >= param::fxFirst && dest < param::fxFirst + efx::cases * efx::count
                   && (dest - param::fxFirst) % efx::count == efx::value;
        };
        const auto& table = paramTable();
        // Reglage de page d'effet qu'une route peut deplacer (slice 26.C).
        const auto isSetting = [&table](int dest) { return param::isFxSetting(dest) && table[static_cast<std::size_t>(dest)].continuous; };
        const auto live = [](const Route& route) { return route.source != source::none && route.dest >= 0; };
        Part& target = parts_[static_cast<std::size_t>(part)];
        const Patch& patch_ = target.patch;
        const Controls& controls_ = target.controls;
        auto& fxSources_ = target.fxSources;
        auto& fxShift_ = target.fxShift;
        const auto& routes = patch_.routes;
        const bool cases = std::any_of(routes.begin(), routes.end(), [&](const Route& route) { return live(route) && isCase(route.dest); });
        target.fxSettingsRouted = std::any_of(routes.begin(), routes.end(), [&](const Route& route) { return live(route) && isSetting(route.dest); });
        if (!cases && !target.fxSettingsRouted)
            return false;
        if (target.fxSettingsRouted)
            target.fxParams = patch_.params;

        // Sources de voix : celles de la derniere note jouee tant qu'elle
        // sonne, puis leur derniere valeur. Molettes et macros : en direct.
        const Voice* last = nullptr;
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part && voices_[v].age() > 0 && (last == nullptr || voices_[v].age() > last->age()))
                last = &voices_[v];
        if (last != nullptr && last->active())
            fxSources_ = last->sources();
        fxSources_[source::wheel] = controls_.wheel;
        fxSources_[source::bend] = controls_.bend;
        for (int m = 0; m < numMacros; ++m)
            fxSources_[static_cast<std::size_t>(source::macro1 + m)] = patch_.params[static_cast<std::size_t>(param::ofMacro(m))];

        // Comme dans la voix : une route ajoute profondeur x source x plage,
        // bornee a la plage ; sa profondeur peut etre reglee par une autre
        // route, sur un seul niveau.
        const auto apply = [&](float& v, int dest, float depth, int src) {
            const auto& info = table[static_cast<std::size_t>(dest)];
            const float amount = depth * fxSources_[static_cast<std::size_t>(src)];
            if (info.octaves) // valeur en Hz : la route compte en octaves
                v = std::clamp(v * std::pow(info.max / info.min, amount), info.min, info.max);
            else
                v = std::clamp(v + amount * (info.max - info.min), info.min, info.max);
        };
        fxShift_.fill(0.0f);
        for (int r = 0; r < numRoutes; ++r)
        {
            const Route& route = routes[static_cast<std::size_t>(r)];
            if (!live(route) || !(isCase(route.dest) || isSetting(route.dest)))
                continue;
            float depth = patch_.params[static_cast<std::size_t>(param::ofRoute(r))];
            for (int q = 0; q < numRoutes; ++q)
                if (live(routes[static_cast<std::size_t>(q)]) && routes[static_cast<std::size_t>(q)].dest == param::ofRoute(r))
                    apply(depth, param::ofRoute(r), patch_.params[static_cast<std::size_t>(param::ofRoute(q))],
                          routes[static_cast<std::size_t>(q)].source);
            if (depth == 0.0f)
                continue;
            if (isSetting(route.dest))
            {
                apply(target.fxParams[static_cast<std::size_t>(route.dest)], route.dest, depth, route.source);
                continue;
            }
            const auto c = static_cast<std::size_t>((route.dest - param::fxFirst) / efx::count);
            const float base = patch_.params[static_cast<std::size_t>(route.dest)];
            float v = base + fxShift_[c];
            apply(v, route.dest, depth, route.source);
            fxShift_[c] = v - base;
        }
        return cases;
    }

    void Synth::watch(int slot, int id)
    {
        if (slot >= 0 && slot < Live::cases)
            watched_[static_cast<std::size_t>(slot)] = id;
    }

    void Synth::live(Live& out, int part) const
    {
        out = {};
        out.ids = watched_;
        const Voice* last = nullptr;
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part && voices_[v].active() && (last == nullptr || voices_[v].age() > last->age()))
                last = &voices_[v];
        if (last != nullptr)
        {
            last->live(out);
            return;
        }
        for (std::size_t k = 0; k < out.ids.size(); ++k)
            out.values[k] = param(part, out.ids[k]);
    }

    void Synth::scope(ScopeFrame& out, int part) const
    {
        out = {};
        if (valid(part) && (part == 0 || parts_[static_cast<std::size_t>(part)].on))
            parts_[static_cast<std::size_t>(part)].scope.read(out);
    }

    int Synth::activeVoices() const
    {
        return static_cast<int>(std::count_if(voices_.begin(), voices_.end(), [](const Voice& v) { return v.active(); }));
    }

    std::uint64_t Synth::morphCount() const
    {
        std::uint64_t count = 0;
        for (const Voice& v : voices_)
            count += v.morphCount();
        return count;
    }

    int Synth::activeVoices(int part) const
    {
        int count = 0;
        for (std::size_t v = 0; v < numVoices; ++v)
            if (owner_[v] == part && voices_[v].active())
                ++count;
        return count;
    }
}
