#include "engine/Params.h"

#include "fx/Chorus.h"
#include "fx/Clip.h"
#include "fx/Eq.h"

#include "engine/Block.h"
#include "engine/Filters.h"
#include "engine/Processor.h"
#include "engine/Effects.h"
#include "engine/Resonator.h"
#include "engine/Source.h"
#include "engine/TableBank.h"

#include <cmath>
#include <utility>

namespace misstables
{
    namespace
    {
        // Chaque bloc declare ses parametres ; la table est leur mise bout a bout.
        void declareOperator(std::vector<ParamInfo>& t, int o)
        {
            const std::string p = "op" + std::to_string(o + 1) + ".";
            const auto lastTable = static_cast<float>(TableBank::capacity - 1); // indice dans la banque
            t.push_back({p + "ratio", 0.25f, 32.0f, 1.0f, true});
            t.push_back({p + "detune", -100.0f, 100.0f, 0.0f, true}); // cents
            t.push_back({p + "level", 0.0f, 1.0f, 1.0f, true});
            t.push_back({p + "pan", -1.0f, 1.0f, 0.0f, true});
            std::vector<std::string> tables;
            for (int i = 0; i < factoryTableCount(); ++i)
                tables.emplace_back(factoryTableName(i));
            t.push_back({p + "table", 0.0f, lastTable, 0.0f, false, tables});
            t.push_back({p + "position", 0.0f, 1.0f, 0.0f, true});
            t.push_back({p + "env.attack", 0.0f, 10.0f, 0.001f, true}); // secondes
            t.push_back({p + "env.decay", 0.0f, 10.0f, 0.2f, true});
            t.push_back({p + "env.sustain", 0.0f, 1.0f, 1.0f, true});
            t.push_back({p + "env.release", 0.0f, 10.0f, 0.05f, true});
            t.push_back({p + "phase", phaseReset, phaseFree, phaseReset, false, {"RESET", "FREE"}});
            t.push_back({p + "filter2", 0.0f, 1.0f, 0.0f, true}); // part envoyee au filtre 2 (en parallele)
            // Fondu entre deux cycles d'une table : melange simple ou morphing spectral.
            t.push_back({p + "morph", 0.0f, 1.0f, static_cast<float>(op::morphSpec), false, {"MIX", "SPEC"}});
            // Deux traitements en serie (SPEC.md, slice 6.A).
            for (int s = 1; s <= proc::perOp; ++s)
            {
                const std::string q = p + "proc" + std::to_string(s) + ".";
                t.push_back({q + "type", 0.0f, static_cast<float>(processorTable().size()), 0.0f, false, blockNames(processorTable())});
                t.push_back({q + "amount", -1.0f, 1.0f, 0.0f, true});
            }
            t.push_back({p + "pitch", -24.0f, 24.0f, 0.0f, true}); // demi-tons, en plus de ratio et detune
        }

        void declareAmp(std::vector<ParamInfo>& t)
        {
            t.push_back({"amp.attack", 0.0f, 10.0f, 0.002f, true});
            t.push_back({"amp.decay", 0.0f, 10.0f, 0.2f, true});
            t.push_back({"amp.sustain", 0.0f, 1.0f, 1.0f, true});
            t.push_back({"amp.release", 0.0f, 10.0f, 0.05f, true});
            t.push_back({"amp.level", 0.0f, 1.0f, 0.8f, true});
        }

        void declareMatrix(std::vector<ParamInfo>& t)
        {
            t.push_back({"matrix.position", 1.0f, static_cast<float>(numSlots), 1.0f, true});
        }

        // Modulation (SPEC.md, « Modulation : 32 routes »).
        void declareModulation(std::vector<ParamInfo>& t)
        {
            t.push_back({"voice.pitch", -24.0f, 24.0f, 0.0f, true}); // demi-tons
            for (int e = 0; e < numEnvs; ++e)
            {
                const std::string p = "env" + std::to_string(e + 1) + ".";
                t.push_back({p + "attack", 0.0f, 10.0f, 0.001f, true});
                t.push_back({p + "decay", 0.0f, 10.0f, 0.2f, true});
                t.push_back({p + "sustain", 0.0f, 1.0f, 0.0f, true});
                t.push_back({p + "release", 0.0f, 10.0f, 0.05f, true});
            }
            for (int l = 0; l < numLfos; ++l)
            {
                const std::string p = "lfo" + std::to_string(l + 1) + ".";
                t.push_back({p + "speed", -64.0f, 63.0f, 32.0f, true});
                std::vector<std::string> mults;
                for (const char* base : {"BPM", "FIX"})
                    for (const char* x : {"1", "2", "4", "8", "16", "32", "64", "128", "256", "512", "1K", "2K"})
                        mults.push_back(std::string(base) + x);
                t.push_back({p + "mult", 0.0f, static_cast<float>(lfo::multCount - 1), 4.0f, false, mults}); // BPM16
                t.push_back({p + "shape", 0.0f, static_cast<float>(lfo::shapeCount - 1), 0.0f, false,
                             {"sine", "triangle", "ramp", "saw", "square", "random", "step"}});
                t.push_back({p + "mode", 0.0f, static_cast<float>(lfo::modeCount - 1), 0.0f, false,
                             {"FRE", "TRG", "HLD", "ONE", "HLF"}});
                t.push_back({p + "fade", -1.0f, 1.0f, 0.0f, true});  // positif : fondu sortant ; negatif : entrant
                t.push_back({p + "phase", 0.0f, 1.0f, 0.0f, true}); // phase de depart, en fraction de cycle
            }
            for (int m = 0; m < numMacros; ++m)
                t.push_back({"macro" + std::to_string(m + 1), 0.0f, 1.0f, 0.0f, true});
            for (int r = 0; r < numRoutes; ++r)
                t.push_back({"route" + std::to_string(r + 1) + ".depth", -1.0f, 1.0f, 0.0f, true});
        }

        // Filtres (SPEC.md, « Filtres : slice 4 »).
        void declareFilters(std::vector<ParamInfo>& t)
        {
            for (int f = 0; f < numFilters; ++f)
            {
                const std::string p = "filter" + std::to_string(f + 1) + ".";
                t.push_back({p + "type", 0.0f, static_cast<float>(filterTable().size()), 0.0f, false, blockNames(filterTable())});
                t.push_back({p + "cutoff", flt::minHz, flt::maxHz, flt::maxHz, true, {}, true}); // Hz
                t.push_back({p + "res", 0.0f, 1.0f, 0.0f, true});
                t.push_back({p + "drive", 0.0f, 1.0f, 0.0f, true});
                t.push_back({p + "morph", 0.0f, 1.0f, 0.0f, true}); // types SVF : 0 passe-bas, 0,5 bande ou notch, 1 passe-haut
                t.push_back({p + "env", -1.0f, 1.0f, 0.0f, true});  // profondeur de l'enveloppe 1 ; 1 = toute la plage
                t.push_back({p + "key", -2.0f, 2.0f, 0.0f, true});  // suivi de clavier ; 1 = un demi-ton par demi-ton
            }
            t.push_back({"filter.routing", 0.0f, 1.0f, 0.0f, false, {"SER", "PAR"}});
        }

        // Jeu a une voix et accent (SPEC.md, slice 6.B).
        void declarePlay(std::vector<ParamInfo>& t)
        {
            t.push_back({"voice.mode", 0.0f, static_cast<float>(voice::modeCount - 1), 0.0f, false, {"POLY", "MONO", "LEGATO"}});
            t.push_back({"voice.glide", 0.0f, 2.0f, 0.0f, true}); // secondes pour 99 % du chemin
            t.push_back({"accent.threshold", 0.0f, 1.0f, accent::defaultThreshold, true}); // velocite, lue a la note
            t.push_back({"accent.amount", 0.0f, 1.0f, 0.0f, true});                        // lu a la note
        }

        // Resonateur par voix (SPEC.md, slice 6.D).
        void declareResonator(std::vector<ParamInfo>& t)
        {
            t.push_back({"resonator.type", 0.0f, static_cast<float>(resonatorTable().size()), 0.0f, false, blockNames(resonatorTable())});
            t.push_back({"resonator.pitch", -24.0f, 24.0f, 0.0f, true});    // demi-tons par rapport a la note
            t.push_back({"resonator.structure", 0.0f, 1.0f, 0.25f, true});  // rapport entre les partiels
            t.push_back({"resonator.brightness", 0.0f, 1.0f, 0.5f, true});
            t.push_back({"resonator.damping", 0.0f, 1.0f, 0.3f, true});     // 0 : s'eteint vite, 1 : sonne longtemps
            t.push_back({"resonator.position", 0.0f, 1.0f, 0.25f, true});   // point d'excitation
            t.push_back({"resonator.mix", 0.0f, 1.0f, 0.5f, true});         // 0 : son direct, 1 : resonne seul
        }

        // Source par voix (SPEC.md, slice 6.E ; 32 cases : ARBITRAGES.md, slice 13.A).
        void declareSource(std::vector<ParamInfo>& t)
        {
            // Les valeurs viennent de la table des sources (slice 6.F.1).
            t.push_back({"source.model", 0.0f, static_cast<float>(sourceTable().size()), 0.0f, false, blockNames(sourceTable())});
            t.push_back({"source.pitch", -48.0f, 48.0f, 0.0f, true}); // demi-tons par rapport a la note
            t.push_back({"source.harmonics", 0.0f, 1.0f, 0.5f, true});
            t.push_back({"source.timbre", 0.0f, 1.0f, 0.5f, true});
            t.push_back({"source.morph", 0.0f, 1.0f, 0.5f, true});
            t.push_back({"source.aux", 0.0f, 1.0f, 0.0f, true});   // 0 : sortie principale, 1 : auxiliaire
            // Cases 5 a 32 (slice 13.A) : sans effet tant que le modele ne s'en sert pas.
            for (int c = 4; c < numSourceCases; ++c)
                t.push_back({"source.m" + std::to_string(c + 1), 0.0f, 1.0f, 0.0f, true});
            t.push_back({"source.level", 0.0f, 1.0f, 0.8f, true});
        }

        // Reglages d'effet qui etaient des seconds poses dans une case
        // (ARBITRAGES.md, slice 26.A). Defauts : les neutres des seconds
        // d'avant, le son d'un patch qui n'en cite aucun ne change pas.
        void declareEffectSettings(std::vector<ParamInfo>& t)
        {
            const auto names = [](const auto& list) { return std::vector<std::string>(list.begin(), list.end()); };
            const auto choice = [&](const char* name, const auto& list, int def)
            {
                t.push_back({name, 0.0f, static_cast<float>(list.size() - 1), static_cast<float>(def), false, names(list)});
            };
            // Note du peigne, en demi-tons au-dessus de do 2 ; fa 2.
            t.push_back({"fx.comb.note", 0.0f, static_cast<float>(fx::comb::notes - 1), 5.0f, true});
            // Ancienne vitesse du chorus de la partie. Sans effet depuis la
            // slice 26.G : le chorus est commun, sa vitesse est chorus.speed du
            // bus, et un ancien patch y est converti a la lecture. La ligne
            // garde sa place pour que le rang des reglages suivants ne bouge
            // pas ; hors des routes et des scenes.
            t.push_back({"fx.chor.rate", static_cast<float>(fx::chorus::slowHz), static_cast<float>(fx::chorus::fastHz),
                         static_cast<float>(fx::chorus::hz(469.0 / 1024.0)), false});
            choice("fx.noise.type", fx::noise::names, fx::noise::up);
            choice("fx.dist.type", fx::dist::names, fx::dist::tube);
            choice("fx.gate.div", fx::gate::names, 1);   // 3/16 de mesure
            choice("fx.flng.rate", fx::flanger::names, 1); // 4 mesures
            choice("fx.lfo.rate", fx::lfo::names, 3);    // 1 mesure
            // Les 12 constantes de libs/fx ouvertes (slice 26.A) ; leurs
            // defauts sont ces constantes, le son ne change pas.
            t.push_back({"fx.comb.max", 0.0f, 0.99f, fx::Comb::maxFeedback, true}); // reinjection a fond de course
            t.push_back({"fx.noise.low", 20.0f, 2000.0f, static_cast<float>(fx::noise::lowHz), true, {}, true});      // Hz
            t.push_back({"fx.noise.high", 1000.0f, 20000.0f, static_cast<float>(fx::noise::highHz), true, {}, true}); // Hz
            t.push_back({"fx.noise.rise", 0.0f, 36.0f, static_cast<float>(fx::noise::riseDb), true});                // dB
            t.push_back({"fx.gate.open", 0.05f, 0.95f, static_cast<float>(fx::gate::open), true}); // part de la division
            t.push_back({"fx.gate.edge", 0.5f, 20.0f, static_cast<float>(1000.0 * fx::edgeSeconds), true}); // ms, GATE et DROP
            t.push_back({"fx.drop.max", 0.0f, 1.0f, fx::Drop::max, true});
            t.push_back({"fx.flng.long", 1.0f, 10.0f, static_cast<float>(fx::flanger::longMs), true});  // ms
            t.push_back({"fx.flng.short", 0.1f, 5.0f, static_cast<float>(fx::flanger::shortMs), true}); // ms
            t.push_back({"fx.flng.hpf", 20.0f, 2000.0f, static_cast<float>(fx::Flanger::feedbackHz), true, {}, true}); // Hz
            t.push_back({"fx.flng.mix", 0.0f, 1.0f, fx::flanger::mix, true});
            t.push_back({"fx.lfo.reach", 0.0f, 1.0f, fx::lfo::reach, true});
            // CLIP (slice 31.A) : le seuil est la valeur de la case. Coude a 0 :
            // ecretage dur ; rattrapage de 0 a 1 pour 0 a +24 dB.
            t.push_back({"fx.clip.knee", 0.0f, 1.0f, 0.0f, true});
            choice("fx.clip.shape", fx::clip::names, fx::clip::hard);
            t.push_back({"fx.clip.asym", -1.0f, 1.0f, 0.0f, true}); // > 0 : seuil du bas abaisse, jusqu'a 12 dB ; < 0 : celui du haut
            t.push_back({"fx.clip.mix", 0.0f, 1.0f, 1.0f, true});
            t.push_back({"fx.clip.gain", 0.0f, 1.0f, 0.0f, true});
            // EQ (slice 31.B) : etagere basse, cloche, etagere haute, gain de
            // sortie ; gains en dB, a 0 par defaut (courbe plate), doses par
            // la valeur de la case.
            const float span = static_cast<float>(fx::eq::gainDb);
            t.push_back({"fx.eq.low.freq", 40.0f, 800.0f, 120.0f, true, {}, true});      // Hz
            t.push_back({"fx.eq.low.gain", -span, span, 0.0f, true});
            t.push_back({"fx.eq.mid.freq", 200.0f, 8000.0f, 1000.0f, true, {}, true});   // Hz
            t.push_back({"fx.eq.mid.gain", -span, span, 0.0f, true});
            t.push_back({"fx.eq.mid.q", 0.3f, 8.0f, 0.7f, true, {}, true});              // course en octaves : fine pres des cloches larges
            t.push_back({"fx.eq.high.freq", 1500.0f, 16000.0f, 6000.0f, true, {}, true}); // Hz
            t.push_back({"fx.eq.high.gain", -span, span, 0.0f, true});
            t.push_back({"fx.eq.gain", -span, span, 0.0f, true});
        }

        // Effets de la partie (SPEC.md, slice 7.B).
        void declareEffects(std::vector<ParamInfo>& t)
        {
            for (int c = 0; c < efx::cases; ++c)
            {
                const std::string prefix = "fx" + std::to_string(c + 1) + ".";
                // Les valeurs viennent de la table des effets.
                // Defaut : l'effet de la chaine d'usine pour cette case (slice 30).
                t.push_back({prefix + "type", 0.0f, static_cast<float>(effectTable().size()), static_cast<float>(efx::chain[static_cast<std::size_t>(c)]), false, blockNames(effectTable())});
                t.push_back({prefix + "value", -1.0f, 1.0f, 0.0f, true}); // de 0 a 1 ; de -1 a 1 pour FILT, GAIN et LFO
            }
            t.push_back({"fx.filt.res", 0.0f, 1.0f, 0.2f, true});    // resonance de FILT
            t.push_back({"fx.noise.level", 0.0f, 1.0f, 0.25f, true}); // 1 : -6 dBFS en crete ; 0,25 : au niveau de la marge de sortie
            t.push_back({"fx.noise.res", 0.5f, 16.0f, 4.0f, true});  // Q des filtres de NOISE (4 : bosse de 12 dB)
            // DIST (slice 7.F.2) : melange, filtre avant ou apres la forme, biais.
            t.push_back({"fx.dist.mix", 0.0f, 1.0f, 1.0f, true});    // part du son traite
            t.push_back({"fx.dist.filter", 0.0f, static_cast<float>(efx::distFilterCount - 1), 0.0f, false, {"OFF", "PRE", "POST"}});
            t.push_back({"fx.dist.freq", 20.0f, 20000.0f, 2000.0f, true, {}, true}); // Hz
            t.push_back({"fx.dist.res", 0.0f, 1.0f, 0.2f, true});
            t.push_back({"fx.dist.shape", 0.0f, static_cast<float>(efx::distShapeCount - 1), 0.0f, false, {"LP", "BP", "HP"}});
            t.push_back({"fx.dist.bias", -1.0f, 1.0f, 0.0f, true});  // continu ajoute avant la forme
            // FLNG (slice 7.D) : reinjection quand l'effet est a fond.
            t.push_back({"fx.flng.feedback", 0.0f, 0.9f, fx::Flanger::defaultFeedback, true});
            // LFO de case (slice 7.E) : sa forme, celles de miss-track.
            t.push_back({"fx.lfo.wave", 0.0f, static_cast<float>(fx::lfo::waves - 1), 0.0f, false,
                         {fx::lfo::waveNames.begin(), fx::lfo::waveNames.end()}});
        }

        // Filtre pied / largeur de la voix (ARBITRAGES.md, slice 24) : neutre
        // par defaut (pied a 0, largeur a 1), le bloc est alors saute.
        void declareBaseWidth(std::vector<ParamInfo>& t)
        {
            t.push_back({"filter.base", 0.0f, 1.0f, 0.0f, true});  // pied : 20 Hz x 1000^base
            t.push_back({"filter.width", 0.0f, 1.0f, 1.0f, true}); // haut de bande : width x 10 octaves au-dessus
            // Slice 24.D : la page 2 du filtre du Digitone II (DEL, RSET, BW.RT).
            t.push_back({"env1.delay", 0.0f, 10.0f, 0.0f, true});  // secondes avant l'attaque, lues a la note
            t.push_back({"env1.reset", 0.0f, 1.0f, 0.0f, false, {"OFF", "ON"}});  // ON : repart de zero meme sur une voix qui sonne
            t.push_back({"filter.bw", 0.0f, 1.0f, 0.0f, false, {"PRE", "POST"}}); // pied / largeur avant ou apres les filtres a types
        }

        // Nom long d'un reglage (ARBITRAGES.md, slice 14.A, point 4) : l'objet
        // puis le reglage, 24 signes au plus. Vide pour une case de la source.
        std::string titleOf(std::string_view name)
        {
            using Pair = std::pair<std::string_view, std::string_view>;
            // Noms entiers qui ne suivent pas la regle « objet + reglage ».
            static constexpr Pair whole[]{
                {"matrix.position", "Matrix Position"}, {"voice.pitch", "Voice Pitch"}, {"voice.mode", "Voice Mode"},
                {"voice.glide", "Glide Time"}, {"accent.threshold", "Accent Threshold"}, {"accent.amount", "Accent Amount"},
                {"filter.routing", "Filter Routing"}, {"filter.base", "Filter Base"}, {"filter.width", "Filter Width"},
                {"env1.delay", "Filter Env Delay"}, {"env1.reset", "Filter Env Reset"}, {"filter.bw", "BW Routing"}, {"source.model", "Source Model"}, {"source.pitch", "Source Pitch"},
                {"source.level", "Source Level"}, {"fx.filt.res", "FX Filter Resonance"}, {"fx.noise.level", "FX Noise Level"},
                {"fx.noise.res", "FX Noise Resonance"}, {"fx.dist.mix", "Dist Mix"}, {"fx.dist.filter", "Dist Filter"},
                {"fx.dist.freq", "Dist Filter Frequency"}, {"fx.dist.res", "Dist Filter Resonance"}, {"fx.dist.shape", "Dist Filter Shape"},
                {"fx.dist.bias", "Dist Bias"}, {"fx.flng.feedback", "Flanger Feedback"}, {"fx.lfo.wave", "FX LFO Waveform"},
                {"fx.comb.note", "Comb Note"}, {"fx.chor.rate", "Chorus Rate"}, {"fx.noise.type", "FX Noise Type"},
                {"fx.dist.type", "Dist Type"}, {"fx.gate.div", "Gate Division"}, {"fx.flng.rate", "Flanger Sweep"},
                {"fx.lfo.rate", "FX LFO Period"}, {"fx.comb.max", "Comb Max Feedback"}, {"fx.noise.low", "FX Noise Low Frequency"},
                {"fx.noise.high", "FX Noise High Frequency"}, {"fx.noise.rise", "FX Noise Rise"}, {"fx.gate.open", "Gate Open"},
                {"fx.gate.edge", "Gate Edge"}, {"fx.drop.max", "Drop Max"}, {"fx.flng.long", "Flanger Long Delay"},
                {"fx.flng.short", "Flanger Short Delay"}, {"fx.flng.hpf", "Flanger Feedback HPF"}, {"fx.flng.mix", "Flanger Mix"},
                {"fx.lfo.reach", "FX LFO Reach"}, {"fx.clip.knee", "Clip Knee"}, {"fx.clip.shape", "Clip Shape"},
                {"fx.clip.asym", "Clip Asymmetry"}, {"fx.clip.mix", "Clip Mix"}, {"fx.clip.gain", "Clip Makeup Gain"},
                {"fx.eq.low.freq", "EQ Low Frequency"}, {"fx.eq.low.gain", "EQ Low Gain"}, {"fx.eq.mid.freq", "EQ Mid Frequency"},
                {"fx.eq.mid.gain", "EQ Mid Gain"}, {"fx.eq.mid.q", "EQ Mid Q"}, {"fx.eq.high.freq", "EQ High Frequency"},
                {"fx.eq.high.gain", "EQ High Gain"}, {"fx.eq.gain", "EQ Output Gain"}};
            for (const auto& [key, title] : whole)
                if (name == key)
                    return std::string(title);
            const auto dot = name.find('.');
            const std::string_view head = name.substr(0, dot);
            const std::string_view tail = dot == std::string_view::npos ? std::string_view{} : name.substr(dot + 1);
            if (head == "source")
                return {};
            // L'objet : « op1 » s'ecrit « Op1 », « lfo2 » « LFO2 », « macro3 » « Macro 3 ».
            static constexpr Pair objects[]{{"op", "Op"}, {"amp", "Amp"}, {"env", "Env"}, {"lfo", "LFO"}, {"filter", "Filter"},
                                            {"resonator", "Resonator"}, {"fx", "FX"}, {"macro", "Macro "}, {"route", "Route "}};
            std::string title;
            for (const auto& [key, word] : objects)
                if (head.substr(0, key.size()) == key)
                {
                    title = std::string(word) + std::string(head.substr(key.size()));
                    break;
                }
            if (tail.empty())
                return title;
            const bool isLfo = head.substr(0, 3) == "lfo", isOp = head.substr(0, 2) == "op";
            static constexpr Pair settings[]{
                {"ratio", "Ratio"}, {"detune", "Detune"}, {"level", "Level"}, {"pan", "Pan"}, {"table", "Wavetable"}, {"position", "Position"},
                {"env.attack", "Attack"}, {"env.decay", "Decay"}, {"env.sustain", "Sustain"}, {"env.release", "Release"},
                {"attack", "Attack"}, {"decay", "Decay"}, {"sustain", "Sustain"}, {"release", "Release"},
                {"filter2", "Filter 2 Send"}, {"proc1.type", "Mutant 1 Type"}, {"proc1.amount", "Mutant 1 Amount"},
                {"proc2.type", "Mutant 2 Type"}, {"proc2.amount", "Mutant 2 Amount"}, {"pitch", "Pitch"},
                {"speed", "Speed"}, {"mult", "Multiplier"}, {"shape", "Waveform"}, {"fade", "Fade"},
                {"type", "Type"}, {"cutoff", "Cutoff"}, {"res", "Resonance"}, {"drive", "Drive"}, {"env", "Env Depth"}, {"key", "Key Track"},
                {"structure", "Structure"}, {"brightness", "Brightness"}, {"damping", "Damping"}, {"mix", "Mix"},
                {"depth", "Depth"}, {"value", "Amount"}};
            std::string_view setting;
            if (tail == "phase")
                setting = isLfo ? "Start Phase" : "Phase Reset";
            else if (tail == "mode")
                setting = "Trig Mode";
            else if (tail == "morph")
                setting = isOp ? "Morph Mode" : "Morph";
            else
                for (const auto& [key, word] : settings)
                    if (tail == key)
                    {
                        setting = word;
                        break;
                    }
            return setting.empty() ? title : title + " " + std::string(setting);
        }

        std::vector<ParamInfo> build()
        {
            std::vector<ParamInfo> t;
            for (int o = 0; o < numOps; ++o)
                declareOperator(t, o);
            declareAmp(t);
            declareMatrix(t);
            declareModulation(t);
            declareFilters(t);
            declarePlay(t);
            declareResonator(t);
            declareSource(t);
            declareEffects(t);
            declareBaseWidth(t);
            declareEffectSettings(t);
            for (ParamInfo& info : t)
                info.title = titleOf(info.name);
            return t;
        }
    }

    const std::vector<ParamInfo>& paramTable()
    {
        static const std::vector<ParamInfo> table = build();
        return table;
    }

    int findParam(std::string_view name)
    {
        const auto& t = paramTable();
        for (std::size_t i = 0; i < t.size(); ++i)
            if (t[i].name == name)
                return static_cast<int>(i);
        return -1;
    }

    bool lockable(int id)
    {
        const auto& t = paramTable();
        if (id < 0 || id >= static_cast<int>(t.size()))
            return false;
        // `fxN.type` : l'effet d'une case.
        const std::string& name = t[static_cast<std::size_t>(id)].name;
        const bool caseType = name.size() > 7 && name.starts_with("fx") && name[2] >= '0' && name[2] <= '9' && name.ends_with(".type");
        return !caseType;
    }

    namespace
    {
        enum class Curve { linear, octaves, time };

        bool endsWith(std::string_view text, std::string_view tail)
        {
            return text.size() >= tail.size() && text.substr(text.size() - tail.size()) == tail;
        }

        Curve curveOf(const ParamInfo& info)
        {
            if (info.octaves)
                return Curve::octaves;
            if (info.min == 0.0f && (endsWith(info.name, ".attack") || endsWith(info.name, ".decay") || endsWith(info.name, ".release") || endsWith(info.name, ".delay")))
                return Curve::time;
            return Curve::linear;
        }
    }

    void efx::fillChain(std::array<int, cases>& types, const std::array<bool, cases>& cited)
    {
        std::array<bool, typeCount> taken{};
        std::array<bool, cases> placed = cited;
        for (std::size_t c = 0; c < cases; ++c)
            if (cited[c] && types[c] > off && types[c] < typeCount)
                taken[static_cast<std::size_t>(types[c])] = true;
        // D'abord les cases dont l'effet de chaine est libre.
        for (std::size_t c = 0; c < cases; ++c)
        {
            const auto want = static_cast<std::size_t>(chain[c]);
            if (placed[c] || taken[want])
                continue;
            types[c] = chain[c];
            taken[want] = true;
            placed[c] = true;
        }
        // Puis les autres : premier effet de la chaine absent, sinon premier type absent.
        for (std::size_t c = 0; c < cases; ++c)
        {
            if (placed[c])
                continue;
            int pick = off;
            for (const int each : chain)
                if (pick == off && !taken[static_cast<std::size_t>(each)])
                    pick = each;
            for (int each = off + 1; each < typeCount && pick == off; ++each)
                if (!taken[static_cast<std::size_t>(each)])
                    pick = each;
            types[c] = pick;
            taken[static_cast<std::size_t>(pick)] = true;
        }
    }

    double courseOf(const ParamInfo& info, double v)
    {
        const double min = info.min, max = info.max;
        switch (curveOf(info))
        {
            case Curve::octaves: return std::log(v / min) / std::log(max / min);
            case Curve::time:    return std::cbrt(v / max);
            case Curve::linear:  break;
        }
        return (v - min) / (max - min);
    }

    double atCourse(const ParamInfo& info, double t)
    {
        const double min = info.min, max = info.max;
        switch (curveOf(info))
        {
            case Curve::octaves: return min * std::pow(max / min, t);
            case Curve::time:    return max * t * t * t;
            case Curve::linear:  break;
        }
        return min + t * (max - min);
    }
}
