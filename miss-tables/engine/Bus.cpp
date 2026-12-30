#include "engine/Bus.h"

#include <algorithm>
#include <cmath>

namespace misstables
{
    const std::vector<ParamInfo>& busTable()
    {
        static const std::vector<ParamInfo> table{
            {"delay.time", 1.0f, static_cast<float>(bus::timeSteps), 24.0f, false}, // 128es de mesure, sur le tempo
            {"delay.feedback", 0.0f, 0.95f, 0.5f, true},
            {"delay.rise", -12.0f, 12.0f, 0.0f, false}, // demi-tons par tour de la reinjection
            {"reverb.hpf", 0.0f, 2000.0f, 0.0f, true},  // HPF : Hz, a l'entree de la reverbe ; 0 : hors circuit
            {"reverb.time", 0.3f, 12.0f, 3.0f, true},   // secondes pour -60 dB
            {"drive", 0.0f, 1.0f, 0.0f, true},          // overdrive de la somme ; 0 : hors circuit
            {"delay.ping", 0.0f, 1.0f, 0.0f, false, {"OFF", "ON"}}, // X : les echos alternent gauche, droite
            {"delay.width", -1.0f, 1.0f, 0.0f, true},   // WID : cotes du retour x (1 + width) ; -1 : mono
            {"delay.hpf", 0.0f, 2000.0f, 0.0f, true},   // Hz, dans la boucle ; 0 : hors circuit
            {"delay.lpf", 200.0f, 20000.0f, 20000.0f, true, {}, true}, // Hz, dans la boucle ; 20 000 : hors circuit
            {"delay.reverb", 0.0f, 1.0f, 0.0f, true},   // REV : envoi des echos a la reverbe
            {"delay.volume", 0.0f, 1.0f, 1.0f, true},   // VOL : niveau du retour
            {"reverb.pre", 0.0f, 250.0f, 0.0f, true},   // PRE : pre-delai, en ms
            {"reverb.freq", 500.0f, 16000.0f, 5000.0f, true, {}, true}, // FREQ : Hz, pied de l'etagere de la queue
            {"reverb.gain", 0.0f, 1.0f, 0.0f, true},    // GAIN : part des aigus gardee a chaque tour ; 0 : l'amorti d'origine
            {"reverb.lpf", 200.0f, 20000.0f, 20000.0f, true, {}, true}, // LPF : Hz, a l'entree ; 20 000 : hors circuit
            {"reverb.volume", 0.0f, 1.0f, fx::Reverb::returnLevel, true}, // VOL : niveau du retour
            {"chorus.depth", 0.0f, static_cast<float>(fx::chorus::maxDepthMs), static_cast<float>(fx::chorus::depthMs), true}, // DEP : ecart des voix, en ms
            {"chorus.speed", static_cast<float>(fx::chorus::slowHz), static_cast<float>(fx::chorus::fastHz),
             static_cast<float>(fx::chorus::hz(469.0 / 1024.0)), true, {}, true}, // SPD : Hz ; 0,6 Hz, le neutre de l'ancien CHOR2
            {"chorus.hpf", 0.0f, 2000.0f, static_cast<float>(fx::chorus::lowHz), true}, // HPF : Hz, rien n'entre en dessous ; 0 : hors circuit
            {"chorus.width", -1.0f, 1.0f, 0.0f, true},  // WID : cotes des voix x (1 + width) ; -1 : mono
            {"chorus.delay", 0.0f, 1.0f, 0.0f, true},   // DEL : envoi des voix au delay
            {"chorus.reverb", 0.0f, 1.0f, 0.0f, true},  // REV : envoi des voix a la reverbe
            {"chorus.volume", 0.0f, 1.0f, fx::chorus::mix, true}, // VOL : niveau des voix
            {"ceiling", bus::ceilingMinDb, 0.0f, bus::ceilingDb, true}, // CEIL : crete vraie permise en sortie, en dBFS
        };
        return table;
    }

    BusParams defaultBus()
    {
        BusParams p{};
        for (std::size_t i = 0; i < p.size(); ++i)
            p[i] = busTable()[i].def;
        return p;
    }

    bool carriesBus(const std::optional<BusParams>& bus)
    {
        return bus.has_value() && *bus != defaultBus();
    }

    int busOwner(const std::optional<BusParams>& first, const std::optional<BusParams>& second)
    {
        if (carriesBus(first))
            return 0;
        return carriesBus(second) ? 1 : -1;
    }

    int findBusParam(std::string_view name)
    {
        const auto& t = busTable();
        for (std::size_t i = 0; i < t.size(); ++i)
            if (t[i].name == name)
                return static_cast<int>(i);
        return -1;
    }

    void FxBus::prepare(double rate)
    {
        *this = FxBus();
        rate_ = rate;
        reverbGlide_ = 1.0f - static_cast<float>(std::exp(-static_cast<double>(controlInterval) / (reverbGlideSeconds * rate)));
        delay_.prepare(rate, bus::delayMaxSeconds);
        reverb_.prepare(rate, static_cast<double>(reverbSeconds_));
        drive_.prepare(rate);
        chorus_.prepare(rate);
    }

    void FxBus::update(const BusParams& params, double tempo)
    {
        const float steps = std::clamp(std::round(params[bus::delayTime]), 1.0f, static_cast<float>(bus::timeSteps));
        length_ = std::min(bus::delaySeconds(steps, tempo), bus::delayMaxSeconds) * rate_;
        delay_.setPingPong(params[bus::delayPing] >= 0.5f);
        delay_.setLoopFilters(static_cast<double>(params[bus::delayHpf]), static_cast<double>(params[bus::delayLpf]));
        width_ = std::clamp(params[bus::delayWidth], -1.0f, 1.0f);
        echoesToReverb_ = std::clamp(params[bus::delayReverb], 0.0f, 1.0f);
        delayVolume_ = std::clamp(params[bus::delayVolume], 0.0f, 1.0f);
        feedback_ = std::clamp(params[bus::delayFeedback], 0.0f, 0.95f);
        rise_ = std::clamp(static_cast<int>(std::lround(params[bus::delayRise])), -fx::delay::riseSemitones, fx::delay::riseSemitones);
        delay_.updateRise(delayOn_ ? rise_ : 0);

        chorus_.setSend(static_cast<double>(params[bus::chorusDepth]),
                        static_cast<double>(std::clamp(params[bus::chorusSpeed], static_cast<float>(fx::chorus::slowHz), static_cast<float>(fx::chorus::fastHz))),
                        static_cast<double>(params[bus::chorusHpf]));
        chorusWidth_ = std::clamp(params[bus::chorusWidth], -1.0f, 1.0f);
        chorusToDelay_ = std::clamp(params[bus::chorusDelay], 0.0f, 1.0f);
        chorusToReverb_ = std::clamp(params[bus::chorusReverb], 0.0f, 1.0f);
        chorusVolume_ = std::clamp(params[bus::chorusVolume], 0.0f, 1.0f);
        reverb_.setPreDelay(static_cast<double>(params[bus::reverbPre]) * 0.001);
        reverb_.setInputFilters(static_cast<double>(params[bus::reverbHpf]), static_cast<double>(params[bus::reverbLpf]));
        reverb_.setShelf(static_cast<double>(std::clamp(params[bus::reverbFreq], 500.0f, 16000.0f)), params[bus::reverbGain]);
        reverb_.setVolume(std::clamp(params[bus::reverbVolume], 0.0f, 1.0f));

        if (const float drive = std::clamp(params[bus::drive], 0.0f, 1.0f); drive != driveSet_)
        {
            driveSet_ = drive;
            drive_.update(drive, fx::dist::ovdr, 1.0f, 0.0f);
        }

        const float seconds = std::clamp(params[bus::reverbTime], 0.3f, 12.0f);
        if (seconds != reverbSeconds_)
        {
            // Reverbe eteinte : la duree se pose d'un coup. Sinon elle glisse,
            // pour que le niveau de la queue ne saute pas.
            reverbSeconds_ = reverb_.on() ? reverbSeconds_ + reverbGlide_ * (seconds - reverbSeconds_) : seconds;
            if (std::abs(seconds - reverbSeconds_) < 1.0e-3f)
                reverbSeconds_ = seconds;
            reverb_.setSeconds(static_cast<double>(seconds));
        }
    }

    void FxBus::process(float* left, float* right, const float* delaySend, const float* reverbSend, int frames,
                        const BusParams& params, double tempo, const float* chorusSend)
    {
        for (int i = 0; i < frames; ++i)
        {
            if (--countdown_ <= 0)
            {
                countdown_ = controlInterval;
                update(params, tempo);
            }
            const float toDelay = delaySend[i];
            const float toReverb = reverbSend[i];
            float dl = 0.0f;
            float dr = 0.0f;

            // Chorus : l'envoi dose ce qui entre, les voix sortent seules.
            // Envoi ferme, la ligne finit (21 ms), puis le chorus s'eteint.
            const float toChorus = chorusSend != nullptr ? chorusSend[i] : 0.0f;
            float cl = 0.0f;
            float cr = 0.0f;
            if (!chorusOn_ && toChorus > 0.0f)
            {
                chorusOn_ = true;
                chorusLevel_ = 0.0f;
                chorus_.clear();
            }
            if (chorusOn_)
            {
                const float inL = toChorus * left[i];
                const float inR = toChorus * right[i];
                chorus_.processSend(inL, inR, cl, cr);
                if (chorusWidth_ != 0.0f)
                {
                    const float mid = 0.5f * (cl + cr);
                    const float side = 0.5f * (cl - cr) * (1.0f + chorusWidth_);
                    cl = mid + side;
                    cr = mid - side;
                }
                chorusLevel_ = std::max({std::abs(cl), std::abs(cr), std::abs(inL), std::abs(inR), chorusLevel_ * 0.99995f});
                if (toChorus == 0.0f && chorusLevel_ < silence)
                    chorusOn_ = false;
            }
            const bool voicesToDelay = chorusOn_ && chorusToDelay_ > 0.0f;
            const bool voicesToReverb = chorusOn_ && chorusToReverb_ > 0.0f;

            // Delay : l'envoi dose ce qui entre, le retour sort a plein niveau.
            // Envoi ferme, la queue finit, puis la ligne est videe.
            if (!delayOn_ && (toDelay > 0.0f || voicesToDelay))
            {
                delayOn_ = true;
                delayLevel_ = 0.0f;
                delay_.start(length_);
                delay_.updateRise(rise_);
            }
            if (delayOn_)
            {
                float inL = toDelay * left[i];
                float inR = toDelay * right[i];
                if (voicesToDelay)
                {
                    inL += chorusToDelay_ * cl;
                    inR += chorusToDelay_ * cr;
                }
                delay_.process(inL, inR, dl, dr, length_, 0.0f, feedback_);
                delayLevel_ = std::max({std::abs(dl), std::abs(dr), std::abs(inL), std::abs(inR), delayLevel_ * 0.99995f});
                if (toDelay == 0.0f && !voicesToDelay && delayLevel_ < silence)
                {
                    delay_.clear();
                    delay_.updateRise(0);
                    delayOn_ = false;
                }
            }

            // Largeur du retour : les cotes x (1 + width). A 0, rien n'est
            // recalcule : le retour sort tel quel.
            if (width_ != 0.0f)
            {
                const float mid = 0.5f * (dl + dr);
                const float side = 0.5f * (dl - dr) * (1.0f + width_);
                dl = mid + side;
                dr = mid - side;
            }

            // Reverbe : la partie au niveau de son envoi REV, les echos du
            // delay au niveau de delay.reverb, pris avant le niveau du retour.
            const bool echoes = delayOn_ && echoesToReverb_ > 0.0f;
            if (!reverb_.on() && (toReverb > 0.0f || echoes || voicesToReverb))
                reverb_.start();
            if (!delayOn_ && !reverb_.on() && !chorusOn_)
            {
                drive_.process(left[i], right[i]); // bus eteint : le signal sort intact, hors overdrive
                continue;
            }
            float wl = 0.0f;
            float wr = 0.0f;
            if (reverb_.on())
            {
                float send = toReverb * 0.5f * (left[i] + right[i]) + echoesToReverb_ * 0.5f * (dl + dr);
                if (voicesToReverb)
                    send += chorusToReverb_ * 0.5f * (cl + cr);
                reverb_.process(send, wl, wr);
                if (toReverb == 0.0f && !echoes && !voicesToReverb && reverb_.level() < silence)
                    reverb_.clear();
            }
            left[i] += delayVolume_ * dl + wl;
            right[i] += delayVolume_ * dr + wr;
            if (chorusOn_)
            {
                left[i] += chorusVolume_ * cl;
                right[i] += chorusVolume_ * cr;
            }
            drive_.process(left[i], right[i]); // hors circuit a drive 0
        }
    }
}
