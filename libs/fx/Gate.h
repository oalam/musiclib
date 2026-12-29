#pragma once

#include <array>
#include <cstdint>

namespace fx
{

// Crans du second de GATE : la division, en tics de la clock (24 par noire).
namespace gate
{
    inline constexpr int divisions = 5;
    inline constexpr std::array<int, divisions> ticks { 24, 18, 12, 8, 6 }; // 1/4, 3/16, 1/8, 1/8 ternaire, 1/16 de mesure
    inline constexpr std::array<const char*, divisions> names { "1/4", "3/16", "1/8", "1/8T", "1/16" };
    inline constexpr double open = 0.25; // part de la division ou la porte est ouverte (essai du 2026-12-10 : la moitie ne coupait que des queues)
}

inline constexpr double edgeSeconds = 0.0015; // lissage des bords de GATE et de DROP : ferme en 5 ms environ

/** GATE : porte calee sur la clock, bords lisses. Sans tempo, hors circuit. */
class Gate final
{
public:
    void prepare (double sampleRate) noexcept;
    /** Part de la division ou la porte est ouverte (miss-tables, slice 26 : `fx.gate.open`), et
        lissage des bords, en secondes (`fx.gate.edge`). Remis a leur defaut par `prepare`. */
    void setOpen (double part) noexcept { gateOpen = part; }
    void setEdge (double seconds) noexcept;
    /** `timed` : le tempo est connu. `amount` de 0 a 1 : profondeur de la fermeture. `division` en tics. */
    void update (bool timed, float amount, int division) noexcept
    {
        gateOn = timed && amount > 0.0f;
        gateFloor = 1.0f - amount;
        gateDivision = division;
        if (! gateOn)
            gateGain = 1.0f;
    }
    bool on() const noexcept { return gateOn; }
    /** `clockTick` : position de la clock a cet echantillon, en tics. */
    void process (float& left, float& right, double clockTick) noexcept;

private:
    double rate = 48000.0, edgeTime = edgeSeconds, gateOpen = gate::open;
    float edge = 1.0f;
    bool gateOn = false;
    float gateFloor = 1.0f, gateGain = 1.0f;
    int gateDivision = 12;
};

/** DROP : des trous tires par double croche, sur un motif d'une mesure. Sans tempo, hors circuit. */
class Drop final
{
public:
    static constexpr int slots = 16;     // un tirage par double croche
    static constexpr float max = 0.9f;   // a fond : 90 % de trous

    void prepare (double sampleRate) noexcept;
    /** Part de trous a fond de course, de 0 a 1 (miss-tables, slice 26 : `fx.drop.max`), et lissage
        des bords, en secondes (`fx.gate.edge`, commun a GATE). Remis a leur defaut par `prepare`. */
    void setMax (float part) noexcept { dropMax = part; }
    void setEdge (double seconds) noexcept;
    /** Tire un nouveau motif de trous. */
    void reseed() noexcept;
    void update (bool timed, float amount) noexcept
    {
        dropOn = timed && amount > 0.0f;
        dropDensity = dropMax * amount;
        if (! dropOn)
            dropGain = 1.0f;
    }
    bool on() const noexcept { return dropOn; }
    /** Bit i : la double croche i de la mesure est coupee. */
    std::uint16_t holes() const noexcept;
    void process (float& left, float& right, double clockTick) noexcept;

private:
    double rate = 48000.0, edgeTime = edgeSeconds;
    float edge = 1.0f, dropMax = max;
    bool dropOn = false;
    float dropDensity = 0.0f, dropGain = 1.0f;
    std::array<float, slots> dropDraws {};
    std::uint32_t dropState = 0x9e3779b9u;
};

} // namespace fx
