#pragma once

#include "fx/Dist.h"

#include <array>

namespace fx
{

namespace clip
{
    /** Formes du coude, dans l'ordre des crans (ARBITRAGES.md de miss-tables, slice 31). */
    enum Shape { hard, soft, tangent, shapes };
    inline constexpr std::array<const char*, shapes> names { "HARD", "SOFT", "TANH" };

    inline constexpr double floorDb = -24.0; // seuil quand la case est a fond
    inline constexpr double asymDb = 12.0;   // ASYM a fond : un des deux seuils 12 dB plus bas
    inline constexpr double gainDb = 24.0;   // GAIN de rattrapage a fond
    /** Seuil en plein niveau pour une valeur de case de 0 a 1 : de 0 a `floorDb`, en parts egales de dB. */
    float threshold (float amount) noexcept;
    /** La courbe, seuil ramene a 1 : `u` >= 0 entre, la sortie ne passe jamais 1. `knee` de 0
        (ecretage dur, quelle que soit la forme) a 1 (arrondi des le zero) : sous 1 - knee rien ne
        change, au-dela la forme arrondit. HARD rejoint le seuil le plus tot (cubique, a 1,5
        largeur de coude), SOFT plus tard (parabole, a 2 largeurs), TANH ne le touche jamais (tangente hyperbolique). */
    float curve (float u, float knee, int shape) noexcept;
}

/** CLIP : ecreteur a seuil regle, calcule a 4 fois la cadence par les demi-bandes de `Dist`.

    Rien n'est compense : ce qui depasse le seuil est coupe. Le seuil du haut et celui du bas
    peuvent differer (`asym`). Trajet : montee x4, courbe, descente x4, gain de rattrapage,
    melange avec le son direct retarde du retard des filtres. En circuit, l'effet retarde le son
    de `latency()` echantillons ; un fondu de 5 ms passe du son direct au son retarde.

    La descente x4 laisse de petits depassements entre le seuil et la crete de sortie (ondulation
    du filtre sur un signal a plat) : le seuil n'est pas un plafond garanti a l'echantillon. */
class Clip final
{
public:
    static constexpr double fadeSeconds = 0.005;
    static constexpr int latency() noexcept { return Dist::latency(); }

    void prepare (double sampleRate);
    /** `amount` de 0 (hors circuit) a 1 (seuil a `clip::floorDb`), `knee` de 0 a 1, `shape` :
        clip::Shape, `asym` de -1 (seuil du haut abaisse) a 1 (seuil du bas abaisse), `mix` de 0
        (direct) a 1, `gain` de 0 a 1 : rattrapage de 0 a `clip::gainDb`. A la cadence de controle. */
    void update (float amount, float knee, int shape, float asym, float mix, float gain) noexcept;
    bool on() const noexcept { return clipOn; }
    /** Hors circuit et fondu fini : le signal sort intact. */
    void process (float& left, float& right) noexcept;

private:
    struct Channel
    {
        HalfBand::State up1, up2, down2, down1;
        std::array<float, 64> dry {};
        float hold = 0.0f;
    };
    float shape (float x) const noexcept;
    void process (Channel& c, float& x) noexcept;

    HalfBand stage1, stage2;
    std::array<Channel, 2> channels;
    int dryAt = 0;
    int form = clip::hard;
    float high = 1.0f, low = 1.0f, knee = 0.0f, mix = 1.0f, makeup = 1.0f;
    float fade = 0.0f, fadeStep = 0.0f;
    bool clipOn = false;
};

} // namespace fx
