#pragma once

#include "fx/Svf.h"

#include <array>
#include <cmath>
#include <vector>

namespace fx
{

namespace delay
{
    inline constexpr int riseSemitones = 12; // RISE : de - 12 a + 12 demi-tons par tour de la reinjection
    /** Demi-tons ajoutes par tour pour la valeur de RISE (de -1 a 1) ; 0 : hors circuit. */
    inline int riseSteps (float value) noexcept { return (int) std::lround (value * (float) riseSemitones); }
}

/** Delay stereo : une ligne par canal, retour colore (aigu adouci, grave allege) et borne.

    Gel (`freeze` de 0 a 1) : l'entree se ferme, la reinjection monte a 100 %, la couleur du retour
    s'efface : le fragment qui vient de passer tourne sans s'user.

    RISE : decaleur de hauteur dans la reinjection. Une prise de la ligne, en avance de la moitie
    de la fenetre, entre dans une ligne courte relue par deux tetes dont le retard glisse (dents de
    scie decalees d'une demi-fenetre, fondues en sin^2) ; le retard moyen des tetes, une
    demi-fenetre, rattrape l'avance de la prise : les echos restent sur leur temps. Avant le
    decalage, un passe-bas vers le haut (ce qui passerait la moitie de la frequence
    d'echantillonnage se replierait) ou un passe-haut vers le bas (le grave ne s'entasse pas).

    Ping-pong et filtres de boucle (miss-tables, slice 26.E), hors circuit par defaut : sans eux
    le traitement est celui d'avant, echantillon par echantillon. Ping-pong : l'entree, sommee en
    mono, entre dans la ligne gauche ; chaque ligne reinjecte dans l'autre, les echos alternent
    gauche, droite. Filtres : un passe-haut et un passe-bas 12 dB sur ce qui entre dans la ligne
    (entree et reinjection) ; chaque tour les repasse. */
class Delay final
{
public:
    static constexpr double riseWindowSeconds = 0.04;
    static constexpr double riseLowHz = 40.0;   // vers le bas : rien sous 40 Hz ne retourne dans la ligne
    static constexpr float riseGlide = 0.002f;  // la reinjection passe au signal decale en 10 ms environ

    static constexpr double loopLowPassOff = 20000.0; // passe-bas de boucle : hors circuit a partir de la

    /** Alloue la ligne : une seconde par defaut (une noire a 60 BPM, bien au-dela du 1/4 a 120). */
    void prepare (double sampleRate, double maxSeconds = 1.0);
    void clear() noexcept;
    /** Faux tant que `start` n'a pas pose le temps (tempo inconnu). */
    bool running() const noexcept { return delayOn; }
    /** `length` : temps du delay, en echantillons. */
    void start (double length) noexcept { delayOn = true; delayLength = length; }
    /** Demi-tons de RISE par tour ; 0 : hors circuit. A la cadence de controle. */
    void updateRise (int steps) noexcept;
    /** Ping-pong : les echos alternent gauche, droite. A la cadence de controle. */
    void setPingPong (bool on) noexcept { pingPong = on; }
    /** Filtres de boucle, en Hz. `highPassHz` <= 0 et `lowPassHz` >= `loopLowPassOff` : hors
        circuit. A la cadence de controle. */
    void setLoopFilters (double highPassHz, double lowPassHz) noexcept;
    /** Un echantillon. `length` : temps voulu, en echantillons (la ligne y glisse, sans clic).
        `feedback` : reinjection hors gel. Les sorties sont le retour, sans le signal d'entree. */
    void process (float inL, float inR, float& outL, float& outR, double length, float freeze, float feedback) noexcept;

private:
    void riseShift (float& fbL, float& fbR) noexcept;

    double rate = 48000.0;
    std::vector<float> delayL, delayR;
    int delayWrite = 0;
    double delayLength = 0.0;
    float dampLowL = 0.0f, dampLowR = 0.0f, dampHighL = 0.0f, dampHighR = 0.0f;
    float dampLowCoeff = 0.0f, dampHighCoeff = 0.0f;
    bool delayOn = false;

    std::vector<float> riseL, riseR;
    std::array<Svf, 2> riseFilter;
    int riseWrite = 0, riseWindow = 1920, riseSteps = 0;
    bool riseOn = false, riseUp = true;
    float riseMix = 0.0f;
    double risePhase = 0.0, riseStep = 0.0;

    bool pingPong = false;
    std::array<Svf, 2> loopHigh, loopLow;
    double loopHighHz = 0.0, loopLowHz = loopLowPassOff;
};

} // namespace fx
