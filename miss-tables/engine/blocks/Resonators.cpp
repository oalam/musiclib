// Table des resonateurs (SPEC.md, slices 6.F.2 et 6.H) et modeles repris du
// module Rings (Mutable Instruments, licence MIT, third_party/mutable), tels
// quels. Seul fichier du moteur a inclure le code de Rings.

#include "engine/Resonator.h"

#include "engine/Decimator.h"

#include "rings/dsp/fm_voice.h"
#include "rings/dsp/fx/reverb.h"
#include "rings/dsp/resonator.h"
#include "rings/dsp/string.h"
#include "stmlib/dsp/units.h"
#include "stmlib/utils/random.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>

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

        // Ce que Rings fait du son entrant avant ses cordes (rings/dsp/part.cc,
        // Part::Process et Part::RenderStringVoice, branche « entree
        // externe ») : niveau selon le nombre de cordes, passe-bas regle par
        // brightness, continu coupe.
        class Excitation
        {
        public:
            void reset()
            {
                filter_.Init();
                dcBlocker_.Init(1.0f - 10.0f / static_cast<float>(sampleRate));
            }

            void process(float* inOut, std::size_t count, float brightness, int strings)
            {
                const float gain = 1.0f / std::sqrt(2.0f * static_cast<float>(strings));
                for (std::size_t i = 0; i < count; ++i)
                    inOut[i] *= gain;
                const float cutoff = brightness * (2.0f - brightness);
                filter_.set_f_q<stmlib::FREQUENCY_DIRTY>(std::min(0.4f * stmlib::SemitonesToRatio((cutoff - 1.0f) * 108.0f), 0.499f), 0.8f);
                filter_.Process<stmlib::FILTER_MODE_LOW_PASS>(inOut, inOut, count);
                dcBlocker_.Process(inOut, count);
            }

        private:
            stmlib::Svf filter_;
            stmlib::DCBlocker dcBlocker_;
        };

        // Remet une corde a zero. Un echantillon de silence suit : Init laisse
        // src_phase_ sans valeur, Process la pose a la hauteur par defaut. Le
        // tirage qu'il fait dans le generateur commun de stmlib est rendu,
        // pour que creer les cordes ne decale pas le bruit des modeles de
        // Plaits.
        void initString(rings::String& string, bool dispersion)
        {
            string.Init(dispersion);
            const uint32_t seed = stmlib::Random::state();
            float silent = 0.0f;
            float out = 0.0f;
            float aux = 0.0f;
            string.Process(&silent, &out, &aux, 1);
            stmlib::Random::Seed(seed);
        }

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
                initString(string_, true); // avec dispersion : l'inharmonicite de structure
                excitation_.reset();
                bridge_.reset();
            }

            void process(const Setting& setting, const float* in, float* left, float* right, int n) override
            {
                const int frames = bridge_.down(setting.factor, in, n, input_);
                const auto count = static_cast<std::size_t>(frames);
                const float structure = std::clamp(setting.structure, 0.0f, 1.0f);
                const float brightness = std::clamp(setting.brightness, 0.0f, 1.0f);
                excitation_.process(input_.data(), count, brightness, 1);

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
            Excitation excitation_;
            RateBridge bridge_;
            RateBridge::Buffer input_{};
            RateBridge::Buffer out_{};
            RateBridge::Buffer aux_{};
        };

        // Huit cordes sympathiques par voix, toutes mises en vibration par le
        // son de la voix (Rings sans pinceur interne, en monophonie). Leur
        // accordage est recopie de rings/dsp/part.cc
        // (Part::ComputeSympatheticStringsNotes et la table d'accords de
        // Bryan Noll que le module compile) ; le reste vient de
        // Part::RenderStringVoice. Libre (SYMPA) : structure ecarte les
        // cordes le long d'une echelle d'octaves et de quintes, trois d'entre
        // elles sont doublees a quelques centiemes. Accords (SYMPA Q) :
        // structure choisit un des 11 accords. Somme des cordes a gauche, de
        // leurs micros a droite.
        class SympatheticResonator final : public ResonatorModel
        {
        public:
            static constexpr std::size_t numStrings = 8;
            static constexpr int numChords = 11;

            explicit SympatheticResonator(bool chords) : chords_(chords) { reset(); }

            void reset() override
            {
                for (auto& s : strings_)
                    initString(s, false);
                excitation_.reset();
                bridge_.reset();
            }

            void process(const Setting& setting, const float* in, float* left, float* right, int n) override
            {
                const int frames = bridge_.down(setting.factor, in, n, input_);
                const auto count = static_cast<std::size_t>(frames);
                const float structure = std::clamp(setting.structure, 0.0f, 1.0f);
                const float brightness = std::clamp(setting.brightness, 0.0f, 1.0f);
                const float damping = std::clamp(setting.damping, 0.0f, 1.0f);
                excitation_.process(input_.data(), count, brightness, static_cast<int>(numStrings));

                std::array<float, numStrings> notes{}; // demi-tons autour de la note
                if (chords_)
                    chord(structure, notes);
                else
                    spread(structure, notes);

                std::fill_n(out_.begin(), count, 0.0f); // String::Process ajoute a ses sorties
                std::fill_n(aux_.begin(), count, 0.0f);
                const double base = setting.frequency * setting.factor;
                for (std::size_t i = 0; i < numStrings; ++i)
                {
                    rings::String& s = strings_[i];
                    const float index = static_cast<float>(i) / static_cast<float>(numStrings);
                    s.set_frequency(static_cast<float>(std::clamp(base * static_cast<double>(stmlib::SemitonesToRatio(notes[i])), 1.0e-5, 0.25)));
                    s.set_dispersion(0.0f);
                    s.set_brightness(brightness);
                    s.set_position(std::clamp(setting.position, 0.0f, 1.0f));
                    s.set_damping(damping + index * (0.95f - damping)); // les dernieres cordes sonnent plus longtemps
                    s.Process(input_.data(), out_.data(), aux_.data(), count);
                }
                for (std::size_t i = 0; i < count; ++i)
                {
                    out_[i] *= level;
                    aux_[i] *= level;
                }
                bridge_.up(setting.factor, out_, aux_, frames, left, right);
            }

            static std::unique_ptr<ResonatorModel> makeFree() { return std::make_unique<SympatheticResonator>(false); }
            static std::unique_ptr<ResonatorModel> makeChords() { return std::make_unique<SympatheticResonator>(true); }

        private:
            // Gain du modele dans Rings (1,0) rapporte a celui du MODAL et de
            // STRING (1,4), que porte Resonators::wetGain, soit 0,71 ; puis
            // recale a 0,55 sur la crete des rendus, pour sortir au niveau de
            // STRING.
            static constexpr float level = 0.55f;

            static float squash(float x)
            {
                if (x < 0.5f)
                {
                    x *= 2.0f;
                    x *= x;
                    x *= x;
                    x *= x;
                    x *= x;
                    return 0.5f * x;
                }
                x = 2.0f - 2.0f * x;
                x *= x;
                x *= x;
                x *= x;
                x *= x;
                return 1.0f - 0.5f * x;
            }

            static void spread(float parameter, std::array<float, numStrings>& destination)
            {
                // L'echelle : octaves et quintes justes autour de la note.
                constexpr std::array<float, 9> scale{0.0f, -12.0f, -7.01955f, 0.0f, 7.01955f, 12.0f, 19.01955f, 24.0f, 24.0f};
                constexpr std::array<float, 4> detunings{0.013f, 0.011f, 0.007f, 0.017f};
                constexpr std::size_t detuned = (numStrings - 1) >> 1;
                constexpr std::size_t firstDetuned = numStrings - detuned;
                for (std::size_t i = 0; i < firstDetuned; ++i)
                {
                    float note = 3.0f; // la premiere corde reste sur la note
                    if (i != 0)
                    {
                        note = parameter * 7.0f;
                        parameter += (1.0f - parameter) * 0.2f;
                    }
                    const auto integral = std::min(static_cast<std::size_t>(note), scale.size() - 2);
                    const float fractional = squash(note - static_cast<float>(integral));
                    destination[i] = scale[integral] + (scale[integral + 1] - scale[integral]) * fractional;
                    if (i + firstDetuned < numStrings)
                        destination[i + firstDetuned] = destination[i] + detunings[i & 3];
                }
            }

            static void chord(float structure, std::array<float, numStrings>& destination)
            {
                // Table de Bryan Noll (BRYAN_CHORDS, rings/dsp/dsp.h), 8 cordes.
                static constexpr float table[numChords][numStrings] = {
                    {-12.0f, -0.01f, 0.0f, 0.01f, 0.02f, 11.98f, 11.99f, 12.0f}, // OCT
                    {-12.0f, -5.0f, 0.0f, 6.99f, 7.0f, 11.99f, 12.0f, 19.0f},    // 5
                    {-12.0f, -5.0f, 0.0f, 5.0f, 7.0f, 11.99f, 12.0f, 17.0f},     // sus4
                    {-12.0f, -5.0f, 0.0f, 3.0f, 7.0f, 3.01f, 12.0f, 19.0f},      // m
                    {-12.0f, -5.0f, 0.0f, 3.0f, 7.0f, 3.01f, 10.0f, 19.0f},      // m7
                    {-12.0f, -5.0f, 0.0f, 3.0f, 14.0f, 3.01f, 10.0f, 19.0f},     // m9
                    {-12.0f, -5.0f, 0.0f, 3.0f, 7.0f, 3.01f, 10.0f, 17.0f},      // m11
                    {-12.0f, -5.0f, 0.0f, 2.0f, 7.0f, 9.0f, 16.0f, 19.0f},       // 69
                    {-12.0f, -5.0f, 0.0f, 4.0f, 7.0f, 11.0f, 14.0f, 19.0f},      // M9
                    {-12.0f, -5.0f, 0.0f, 4.0f, 7.0f, 11.0f, 10.99f, 19.0f},     // M7
                    {-12.0f, -5.0f, 0.0f, 4.0f, 7.0f, 11.99f, 12.0f, 19.0f},     // M
                };
                const int index = std::clamp(static_cast<int>(structure * static_cast<float>(numChords - 1) + 0.5f), 0, numChords - 1);
                std::copy_n(table[index], numStrings, destination.begin());
            }

            bool chords_;
            std::array<rings::String, numStrings> strings_;
            Excitation excitation_;
            RateBridge bridge_;
            RateBridge::Buffer input_{};
            RateBridge::Buffer out_{};
            RateBridge::Buffer aux_{};
        };

        // Un oscillateur FM a deux operateurs par voix, a la hauteur de la
        // note : le son de la voix ne le traverse pas, il en regle le niveau
        // (suiveur d'enveloppe) et la quantite de modulation (suiveur de
        // brillance). Reglages passes comme dans rings/dsp/part.cc
        // (Part::RenderFMVoice, sans l'enveloppe interne du pinceur) : le son
        // entre tel quel, sans le passe-bas des cordes. structure : rapport du
        // modulateur ; brightness : quantite de modulation ; damping : duree
        // de l'extinction ; position : reinjection (sous 0,5 sur la phase du
        // modulateur, au-dessus sur le modulateur lui-meme).
        class FmResonator final : public ResonatorModel
        {
        public:
            FmResonator() { reset(); }

            void reset() override
            {
                // Init laisse previous_sample_ sans valeur : l'objet part de zero.
                std::memset(static_cast<void*>(&voice_), 0, sizeof(voice_));
                voice_.Init();
                bridge_.reset();
            }

            void process(const Setting& setting, const float* in, float* left, float* right, int n) override
            {
                const int frames = bridge_.down(setting.factor, in, n, input_);
                if (frames <= 0)
                    return;
                const auto count = static_cast<std::size_t>(frames);
                // Le suiveur de Rings attend un son proche de la pleine echelle :
                // en dessous la modulation ne s'ouvre pas. Borne a 1, pour que
                // sa mesure de brillance ne s'inverse pas.
                for (std::size_t i = 0; i < count; ++i)
                    input_[i] = std::clamp(input_[i] * inputGain, -1.0f, 1.0f);
                voice_.set_frequency(static_cast<float>(std::clamp(setting.frequency * setting.factor, 1.0e-5, 0.25)));
                voice_.set_ratio(std::clamp(setting.structure, 0.0f, 0.9995f));
                voice_.set_brightness(std::clamp(setting.brightness, 0.0f, 1.0f));
                voice_.set_feedback_amount(std::clamp(setting.position, 0.0f, 1.0f));
                voice_.set_position(0.0f);
                // Au-dela de 0,9 Rings passe en oscillateur tenu, qui ne
                // s'eteint plus : la course du reglage s'arrete a 0,9.
                voice_.set_damping(std::clamp(setting.damping, 0.0f, 1.0f) * maxDamping);
                voice_.Process(input_.data(), out_.data(), aux_.data(), count);
                // Rings sort porteuse + demi-modulateur d'un cote, demi-modulateur
                // de l'autre. Ici la porteuse est au centre, le modulateur en
                // opposition de phase sur les cotes.
                for (std::size_t i = 0; i < count; ++i)
                {
                    const float l = out_[i] * level;
                    const float r = (out_[i] - 2.0f * aux_[i]) * level;
                    out_[i] = l;
                    aux_[i] = r;
                }
                bridge_.up(setting.factor, out_, aux_, frames, left, right);
            }

            static std::unique_ptr<ResonatorModel> make() { return std::make_unique<FmResonator>(); }

        private:
            static constexpr float maxDamping = 0.9f;
            // Une voix sort autour de 0,15 : portee a 0,6 a l'entree du suiveur.
            static constexpr float inputGain = 4.0f;
            // Gain du modele dans Rings (0,7) rapporte a celui du MODAL et de
            // STRING (1,4), que porte Resonators::wetGain.
            static constexpr float level = 0.5f;

            rings::FMVoice voice_;
            RateBridge bridge_;
            RateBridge::Buffer input_{};
            RateBridge::Buffer out_{};
            RateBridge::Buffer aux_{};
        };

        // La corde de STRING suivie de la reverbe de Rings, une par voix
        // (SPEC.md, slice 6.H.4). Reglages recopies de rings/dsp/part.cc
        // (Part::RenderStringVoice et la fin de Part::Process) : la course de
        // damping est courbee pour la corde (d x (2 - d)), damping regle
        // aussi la duree et la part de reverbe, brightness son passe-bas.
        // Ecarts avec le module, regles a l'ecoute du 2026-12-24 : course de
        // la corde plafonnee, part de reverbe relevee en bas de course, son
        // direct au centre, reverbe seule inversee a droite.
        class StringReverbResonator final : public ResonatorModel
        {
        public:
            StringReverbResonator() : memory_(std::make_unique<Memory>()) { reset(); }

            void reset() override
            {
                initString(string_, true);
                excitation_.reset();
                bridge_.reset();
                // Init laisse les memoires des passe-bas de la boucle sans
                // valeur : l'objet part de zero. Init vide la ligne a retard.
                std::memset(static_cast<void*>(&reverb_), 0, sizeof(reverb_));
                reverb_.Init(memory_->data());
            }

            void process(const Setting& setting, const float* in, float* left, float* right, int n) override
            {
                const int frames = bridge_.down(setting.factor, in, n, input_);
                if (frames <= 0)
                    return;
                const auto count = static_cast<std::size_t>(frames);
                const float structure = std::clamp(setting.structure, 0.0f, 1.0f);
                const float brightness = std::clamp(setting.brightness, 0.0f, 1.0f);
                const float damping = std::clamp(setting.damping, 0.0f, 1.0f);
                const float position = std::clamp(setting.position, 0.0f, 1.0f);
                excitation_.process(input_.data(), count, brightness, 1);

                const float dispersion = structure < 0.24f ? (structure - 0.24f) * 4.166f : (structure > 0.26f ? (structure - 0.26f) * 1.35135f : 0.0f);
                string_.set_frequency(static_cast<float>(std::clamp(setting.frequency * setting.factor, 1.0e-5, 0.25)));
                string_.set_dispersion(dispersion);
                string_.set_brightness(brightness);
                string_.set_damping(std::min(damping * (2.0f - damping), maxStringDamping));
                string_.set_position(position);
                std::fill_n(out_.begin(), count, 0.0f); // String::Process ajoute a ses sorties
                std::fill_n(aux_.begin(), count, 0.0f);
                string_.Process(input_.data(), out_.data(), aux_.data(), count);

                // Corde et micro a parts egales des deux cotes : le son
                // direct est au centre, la largeur vient de la reverbe.
                for (std::size_t i = 0; i < count; ++i)
                {
                    const float mid = 0.5f * (out_[i] + aux_[i]);
                    out_[i] = mid;
                    aux_[i] = mid;
                    input_[i] = mid;
                }
                const float amount = amountFloor + damping * amountSpan;
                reverb_.set_amount(amount);
                reverb_.set_diffusion(0.625f);
                reverb_.set_time(0.35f + timeSpan * damping);
                reverb_.set_input_gain(0.2f);
                reverb_.set_lp(0.3f + brightness * 0.6f);
                reverb_.Process(out_.data(), aux_.data(), count);
                // La reverbe rend direct x (1 - part) + reverbe x part. Le
                // cote droit de la reverbe seule est inverse : image large,
                // et le son direct reste entier en mono.
                const float dry = 1.0f - amount;
                for (std::size_t i = 0; i < count; ++i)
                {
                    out_[i] *= level;
                    aux_[i] = (2.0f * dry * input_[i] - aux_[i]) * level;
                }
                bridge_.up(setting.factor, out_, aux_, frames, left, right);
            }

            static std::unique_ptr<ResonatorModel> make() { return std::make_unique<StringReverbResonator>(); }

        private:
            using Memory = std::array<uint16_t, 32768>; // la ligne a retard de la reverbe : 64 Ko
            // La reverbe remplace une part du son direct par un son etale :
            // la crete baisse. Recale sur la crete des rendus, pour sortir au
            // niveau de STRING.
            static constexpr float level = 1.8f;
            // Rings courbe la course de damping pour la corde ; au-dela de ce
            // plafond elle ne s'allonge plus, la reverbe fait la queue.
            static constexpr float maxStringDamping = 0.9f;
            static constexpr float timeSpan = 0.63f;
            static constexpr float amountFloor = 0.3f;
            static constexpr float amountSpan = 0.3f;

            rings::String string_;
            Excitation excitation_;
            RateBridge bridge_;
            rings::Reverb reverb_;
            std::unique_ptr<Memory> memory_;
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
            {{"SYMPA", {"INTERVAL", "BRIGHT", "DAMPING", "POSITION"}}, &SympatheticResonator::makeFree},
            {{"SYMPA Q", {"CHORD", "BRIGHT", "DAMPING", "POSITION"}}, &SympatheticResonator::makeChords},
            {{"FM", {"RATIO", "BRIGHT", "DAMPING", "FEEDBACK"}}, &FmResonator::make},
            {{"STRING REV", {"INHARM", "BRIGHT", "DAMPING", "POSITION"}}, &StringReverbResonator::make},
        };
        return table;
    }
}
