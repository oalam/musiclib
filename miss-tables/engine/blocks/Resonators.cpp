// Table des resonateurs (SPEC.md, slice 6.F.2) et resonateur modal repris du
// module Rings (Mutable Instruments, licence MIT, third_party/mutable), tel
// quel. Seul fichier du moteur a inclure le code de Rings.

#include "engine/Resonator.h"

#include "rings/dsp/resonator.h"

#include <algorithm>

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
    }

    // Libelles : structure, brightness, damping, position.
    const std::vector<ResonatorEntry>& resonatorTable()
    {
        static const std::vector<ResonatorEntry> table{
            {{"MODAL", {"STRUCT", "BRIGHT", "DAMPING", "POSITION"}}, &ModalResonator::make},
        };
        return table;
    }
}
