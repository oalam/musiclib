#pragma once

#include <array>

namespace fx
{

namespace eq
{
    inline constexpr double gainDb = 12.0; // course des gains : de -12 a +12 dB
    inline constexpr double shelfQ = 0.7071; // etageres sans bosse
}

/** EQ : egaliseur a trois bandes, etagere basse, cloche medium, etagere haute, puis un gain.

    `amount` dose la courbe entiere : tous les gains en dB sont multiplies par lui. A 0 l'effet est
    hors circuit et le signal sort intact ; il entre dans le circuit etat vide, avec des gains
    encore nuls (la valeur est lissee par l'appelant), donc sans clic. */
class Eq final
{
public:
    struct Settings
    {
        float amount = 0.0f;
        float lowHz = 120.0f, lowDb = 0.0f;
        float midHz = 1000.0f, midDb = 0.0f, midQ = 0.7f;
        float highHz = 6000.0f, highDb = 0.0f;
        float gainDb = 0.0f;
        bool operator== (const Settings&) const = default;
    };

    void prepare (double sampleRate) noexcept;
    /** A la cadence de controle. Les coefficients ne sont recalcules que si un reglage a change. */
    void update (const Settings& settings) noexcept;
    bool on() const noexcept { return eqOn; }
    void process (float& left, float& right) noexcept;
    /** Gain de la courbe a une frequence, en dB, gain de sortie compris : pour les essais et les dessins. */
    static double responseDb (const Settings& settings, double hz, double sampleRate) noexcept;

    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    };

private:
    struct State
    {
        float z1 = 0.0f, z2 = 0.0f;
    };
    double rate = 48000.0;
    Settings set;
    std::array<Biquad, 3> bands;
    std::array<std::array<State, 3>, 2> states {};
    float gain = 1.0f;
    bool eqOn = false;
};

} // namespace fx
