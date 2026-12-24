// Table des resonateurs (SPEC.md, slices 6.F.2 et 6.H) et modeles repris du
// module Rings (Mutable Instruments, licence MIT, third_party/mutable), tels
// quels. Seul fichier du moteur a inclure le code de Rings.

#include "engine/Resonator.h"

#include "engine/Decimator.h"

#include "rings/dsp/resonator.h"
#include "rings/dsp/string.h"
#include "stmlib/dsp/units.h"
#include "stmlib/utils/random.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace misstables
{
    namespace
    {
        // 64 passe-bandes accordes sur la note font sonner la voix comme une
        // corde, une barre ou une plaque. Modes impairs a gauche, pairs a
        // droite, comme la sortie stereo de Rings.
        class ModalResonator final : public ResonatorModel
        {
        public:
            ModalResonator() { resonator_.Init(); }

            void reset() override { resonator_.Init(); }

            void process(const Setting& setting, const float* in, float* left, float* right, int n) override
            {
                resonator_.set_frequency(static_cast<float>(std::clamp(setting.frequency, 1.0e-4, 0.25)));
                resonator_.set_structure(std::clamp(setting.structure, 0.0f, 0.9995f));
                resonator_.set_brightness(std::clamp(setting.brightness, 0.0f, 1.0f));
                resonator_.set_damping(std::clamp(setting.damping, 0.0f, 0.9995f));
                resonator_.set_position(std::clamp(setting.position, 0.0f, 0.9995f));
                resonator_.Process(in, left, right, static_cast<std::size_t>(n));
            }

            static std::unique_ptr<ResonatorModel> make() { return std::make_unique<ModalResonator>(); }

        private:
            rings::Resonator resonator_;
        };

        // Pont de cadence d'un modele ecrit pour 48 kHz (SPEC.md, slice 6.H) :
        // l'entree du bloc descend a 48 kHz, le modele y tourne, ses deux
        // sorties remontent a la cadence du bloc. Duree et timbre ne dependent
        // pas du surechantillonnage. En x1 rien n'est filtre.
        class RateBridge
        {
        public:
            using Buffer = std::array<float, blockSize>;

            void reset()
            {
                for (auto& d : down_)
                    d.reset();
                for (auto& side : up_)
                    for (auto& u : side)
                        u.reset();
            }

            // Rend l'entree a 48 kHz dans low : n / factor echantillons.
            int down(int factor, const float* in, int n, Buffer& low)
            {
                const int frames = std::min(n / std::max(1, factor), blockSize);
                if (factor <= 1)
                    std::copy_n(in, frames, low.begin());
                else
                    down_[slot(factor)].process(in, low.data(), frames);
                return frames;
            }

            void up(int factor, const Buffer& a, const Buffer& b, int frames, float* left, float* right)
            {
                if (factor <= 1)
                {
                    std::copy_n(a.begin(), frames, left);
                    std::copy_n(b.begin(), frames, right);
                    return;
                }
                up_[0][slot(factor)].process(a.data(), left, frames);
                up_[1][slot(factor)].process(b.data(), right, frames);
            }

        private:
            static std::size_t slot(int factor) { return factor >= 4 ? 1 : 0; }

            std::array<Decimator, 2> down_{Decimator{2}, Decimator{4}};
            std::array<std::array<Interpolator, 2>, 2> up_{{{Interpolator{2}, Interpolator{4}}, {Interpolator{2}, Interpolator{4}}}};
        };

        // Une corde a retard (Karplus-Strong etendu) excitee par le son de la
        // voix. Le passage des quatre reglages a la corde est recopie de
        // rings/dsp/part.cc (Part::Process et Part::RenderStringVoice, cas
        // d'une seule corde sans pinceur interne) : la classe Part, qui porte
        // la polyphonie, le pinceur et le limiteur du module, n'est pas
        // reprise. Corde a gauche, micro place a `position` a droite, comme
        // les deux sorties de Rings.
        class StringResonator final : public ResonatorModel
        {
        public:
            StringResonator() { reset(); }

            void reset() override
            {
                string_.Init(true); // avec dispersion : l'inharmonicite de structure
                excitation_.Init();
                dcBlocker_.Init(1.0f - 10.0f / static_cast<float>(sampleRate));
                bridge_.reset();
                // Un echantillon de silence : Init laisse src_phase_ sans
                // valeur, Process la pose a la hauteur par defaut. Le tirage
                // qu'il fait dans le generateur commun de stmlib est rendu,
                // pour que creer les cordes ne decale pas le bruit des
                // modeles de Plaits.
                const uint32_t seed = stmlib::Random::state();
                float silent = 0.0f;
                float out = 0.0f;
                float aux = 0.0f;
                string_.Process(&silent, &out, &aux, 1);
                stmlib::Random::Seed(seed);
            }

            void process(const Setting& setting, const float* in, float* left, float* right, int n) override
            {
                const int frames = bridge_.down(setting.factor, in, n, input_);
                const auto count = static_cast<std::size_t>(frames);
                const float structure = std::clamp(setting.structure, 0.0f, 1.0f);
                const float brightness = std::clamp(setting.brightness, 0.0f, 1.0f);

                // Excitation : niveau d'une corde seule, passe-bas regle par
                // brightness (branche « entree externe » de Rings), continu coupe.
                const float gain = 1.0f / std::sqrt(2.0f);
                for (std::size_t i = 0; i < count; ++i)
                    input_[i] *= gain;
                const float cutoff = brightness * (2.0f - brightness);
                excitation_.set_f_q<stmlib::FREQUENCY_DIRTY>(std::min(0.4f * stmlib::SemitonesToRatio((cutoff - 1.0f) * 108.0f), 0.499f), 0.8f);
                excitation_.Process<stmlib::FILTER_MODE_LOW_PASS>(input_.data(), input_.data(), count);
                dcBlocker_.Process(input_.data(), count);

                // structure : sous 0,24 chevalet courbe (sitar), au-dessus de
                // 0,26 partiels ecartes (corde raide), entre les deux corde ideale.
                const float dispersion = structure < 0.24f ? (structure - 0.24f) * 4.166f : (structure > 0.26f ? (structure - 0.26f) * 1.35135f : 0.0f);
                string_.set_frequency(static_cast<float>(std::clamp(setting.frequency * setting.factor, 1.0e-5, 0.25)));
                string_.set_dispersion(dispersion);
                string_.set_brightness(brightness);
                string_.set_damping(std::clamp(setting.damping, 0.0f, 1.0f));
                string_.set_position(std::clamp(setting.position, 0.0f, 1.0f));
                std::fill_n(out_.begin(), count, 0.0f); // String::Process ajoute a ses sorties
                std::fill_n(aux_.begin(), count, 0.0f);
                string_.Process(input_.data(), out_.data(), aux_.data(), count);
                bridge_.up(setting.factor, out_, aux_, frames, left, right);
            }

            static std::unique_ptr<ResonatorModel> make() { return std::make_unique<StringResonator>(); }

        private:
            rings::String string_;
            stmlib::Svf excitation_;
            stmlib::DCBlocker dcBlocker_;
            RateBridge bridge_;
            RateBridge::Buffer input_{};
            RateBridge::Buffer out_{};
            RateBridge::Buffer aux_{};
        };
    }

    // Libelles : structure, brightness, damping, position.
    const std::vector<ResonatorEntry>& resonatorTable()
    {
        static const std::vector<ResonatorEntry> table{
            {{"MODAL", {"STRUCT", "BRIGHT", "DAMPING", "POSITION"}}, &ModalResonator::make},
            {{"STRING", {"INHARM", "BRIGHT", "DAMPING", "POSITION"}}, &StringResonator::make},
        };
        return table;
    }
}
