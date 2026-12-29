#pragma once

#include <array>
#include <vector>

namespace fx
{

namespace dist
{
    /** Types de DIST2, dans l'ordre des crans (SPEC.md de miss-tables, slice 7.F). */
    enum Type { tube, soft, hard, diode, ovdr, linFold, sinFold, asym, rect, zeroSq, sinShp, stomp, types };
    // Noms courts des types, dans l'ordre : ceux des ecrans et des patchs de miss-tables (`fx.dist.type`).
    inline constexpr std::array<const char*, types> names { "TUBE", "SOFT", "HARD", "DIODE", "OVDR", "LFOLD", "SFOLD", "ASYM", "RECT", "ZSQ", "SSHP", "STOMP" };

    inline constexpr double driveDb = 36.0;     // drive a fond : gain d'entree
    // Replis (LIN FOLD, SIN FOLD) : rien ne se replie sous 1, et une note seule entre vers 0,2.
    // La course part donc de +12 dB et s'arrete a +30 dB (au-dela, du bruit).
    inline constexpr double foldMinDb = 12.0;
    inline constexpr double foldMaxDb = 30.0;
    inline constexpr double ovdrSplitHz = 250.0; // OVDR : sous cette frequence, le grave est moins pousse
    inline constexpr double ovdrLowShare = 0.75; // OVDR : part des dB du drive donnee au grave
    inline constexpr double rectDriveDb = 12.0; // RECT : pousse plus fort, le signal redresse devient un continu
    inline constexpr int oversampling = 4;      // la forme est calculee a 4 fois la cadence
    // Niveau du sinus sur lequel la sortie est compensee : celui d'une note seule apres la marge
    // de sortie de miss-tables (0,06 a 0,07 efficace). A 0,25, tout son sature sortait 8 dB trop fort.
    inline constexpr float reference = 0.1f;
    /** Gain d'entree pour une valeur de drive de 0 a 1. */
    double driveGain (float drive, int type) noexcept;
}

/** Passe-bas demi-bande a phase lineaire (sinus cardinal fenetre de Kaiser), pour monter ou
    descendre d'un facteur 2. Un coefficient sur deux est nul, hors le central. */
class HalfBand final
{
public:
    static constexpr int historySize = 64; // puissance de 2, au-dessus du nombre de coefficients

    /** `taps` = 4 k + 3, au plus 63. Alloue. */
    void design (int taps, double attenuationDb);
    /** Retard du filtre, en echantillons de la cadence haute. */
    int centre() const noexcept { return mid; }

    struct State
    {
        std::array<float, historySize> history {};
        int at = 0;
    };
    /** Un echantillon entre, deux sortent (cadence double). */
    void up (State& s, float x, float& y0, float& y1) const noexcept;
    /** Deux echantillons entrent, un sort (cadence moitie). */
    float down (State& s, float v0, float v1) const noexcept;

private:
    std::vector<float> even; // coefficients de rang pair, de 0 a `mid` + 1
    int mid = 0;
};

/** DIST : saturation a 12 types, calculee a 4 fois la cadence pour limiter le repliement.

    Trajet : gain de drive et biais, montee x4 (deux etages demi-bande), forme du type, descente
    x4, retrait du continu, niveau compense, melange avec le son direct retarde du retard des
    filtres. L'effet retarde donc le son de `latency()` echantillons quand il est en circuit ;
    a l'entree et a la sortie du circuit, un fondu de 5 ms passe du son direct au son retarde.

    Le niveau de sortie est compense pour qu'un sinus au niveau `dist::reference` sorte au niveau
    ou il entre, quel que soit le drive. */
class Dist final
{
public:
    static constexpr int stage1Taps = 59;  // 48 <-> 96 kHz : passe 20 kHz, coupe a 28 kHz
    static constexpr int stage2Taps = 23;  // 96 <-> 192 kHz : bande de transition large
    static constexpr double attenuationDb = 80.0;
    static constexpr double fadeSeconds = 0.005;
    static constexpr double dcHz = 10.0;
    /** Retard de l'effet en circuit, en echantillons : 29 + 6 = 35 (0,73 ms a 48 kHz). */
    static constexpr int latency() noexcept { return (stage1Taps - 1) / 2 + ((stage2Taps - 1) / 2 + 1) / 2; }

    void prepare (double sampleRate);
    /** `drive` de 0 a 1 (0 : hors circuit), `type` : dist::Type, `mix` de 0 (direct) a 1,
        `bias` de -1 a 1 : continu ajoute avant la forme. A la cadence de controle. */
    void update (float drive, int type, float mix, float bias) noexcept;
    bool on() const noexcept { return distOn; }
    /** Fondu d'entree dans le circuit : 0 hors circuit, 1 en circuit. Pour fondre de meme ce que
        l'appelant place autour de l'effet (filtre avant ou apres). */
    float presence() const noexcept { return fade; }
    /** Hors circuit et fondu fini : le signal sort intact. */
    void process (float& left, float& right) noexcept;

private:
    struct Channel
    {
        HalfBand::State up1, up2, down2, down1;
        std::array<float, 64> dry {};
        float hold = 0.0f;                 // un echantillon de retard a 96 kHz : retard total entier
        float low = 0.0f, tone = 0.0f;     // OVDR : coupe-bas avant la forme, passe-bas apres
        float envelope = 0.0f;             // ZERO SQ : niveau suivi
        float scoopA = 0.0f, scoopB = 0.0f; // STOMP : medium creuse
        float dc = 0.0f;
    };
    float shape (Channel& c, float x) noexcept;
    float core (float d) const noexcept;
    void process (Channel& c, float& x) noexcept;

    HalfBand stage1, stage2;
    std::array<Channel, 2> channels;
    double rate = 48000.0;
    int dryAt = 0;
    int type = dist::tube;
    float gain = 1.0f, lowGain = 1.0f, amount = 0.0f, bias = 0.0f, mix = 1.0f, makeup = 1.0f;
    float fade = 0.0f, fadeStep = 0.0f;
    float lowCoeff = 0.0f, toneCoeff = 0.0f, envelopeDecay = 0.0f, dcCoeff = 0.0f;
    float scoopG = 0.0f, scoopK = 0.0f;
    bool distOn = false;
};

} // namespace fx
