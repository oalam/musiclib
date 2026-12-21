#pragma once

#include "engine/Engine.h"

#include <array>
#include <atomic>

namespace misstrack::host
{

/** Case d'etat entre le fil audio et les autres (fenetre, fil de la MK2,
    ligne d'etat du terminal) : le fil audio y publie l'etat du moteur a la
    fin de chaque bloc, les autres le relisent quand ils veulent.

    Un atomique par champ, sans verrou : une lecture peut meler deux blocs
    voisins, ce qui ne se voit pas a l'ecran. */
class StatusCell final
{
public:
    using Overview = std::array<float, Engine::overviewBins>;

    StatusCell() noexcept
    {
        for (std::size_t i = 0; i < cases.size(); ++i)
            cases[i].store (param::defaultCases[i]);
    }

    /** Du fil audio (ou avant son depart). */
    void publish (const Engine& engine) noexcept;

    Status status() const noexcept;
    /** Cretes de la boucle figee (cf. Engine::overview). */
    void overview (Overview& out) const noexcept;

private:
    std::atomic<double> bpm { 0.0 };
    std::atomic<int> lengthBars { 2 }, loopBars { 0 }, fader { 0 };
    std::atomic<double> loopBpm { 0.0 };
    std::atomic<float> loopPhase { 0.0f };
    std::atomic<int> barsSinceFade { 0 }, program { -1 };
    std::array<std::atomic<float>, param::count> params {};
    std::atomic<int> menuPage { 0 }, menuCursor { 0 }, menuProject { 0 };
    std::atomic<bool> menuEditing { false }, menuConfirming { false };
    std::array<std::atomic<int>, 2> scene {};
    std::atomic<bool> heldStart { false };
    std::atomic<int> heldSide { -1 }, pickCase { -1 }, pickParam { param::none };
    std::array<std::atomic<int>, param::cases> cases {};
    std::atomic<std::uint64_t> sceneMask { 0 };
    std::atomic<int> bank { 0 };
    std::array<std::atomic<unsigned>, 2> lockMask {};
    std::array<std::array<std::atomic<float>, param::count>, 2> locks {};
    std::array<std::atomic<int>, menu::settingCount> menuValues {};
    std::atomic<int> overviewGeneration { 0 }, clips { 0 };
    std::atomic<float> loopPeak { 0.0f }, outPeak { 0.0f };
    // Vignettes d'effet (SPEC.md, « Slice 11 »)
    std::atomic<double> tick { 0.0 };
    std::atomic<double> motionTick { 0.0 };
    std::atomic<unsigned> dropHoles { 0 }, scatFlip { 0 };
    std::atomic<float> duckGain { 1.0f };
    std::atomic<float> noisePos { 0.0f }, chorPhase { 0.0f };
    std::atomic<std::uint64_t> scatSource { 0xfedcba9876543210ull }; // 16 rangs de 4 bits, la double croche 0 en poids faible
    std::array<std::atomic<float>, Engine::overviewBins> peaks {};
    std::atomic<bool> clockRunning { false }, countedFromStart { false }, loop { false }, recapturePending { false };
};

} // namespace misstrack::host
