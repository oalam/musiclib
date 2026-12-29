#pragma once

#include "fx/Svf.h"

#include <array>
#include <vector>

namespace fx
{

/** Reverbe : 8 lignes a retard bouclees par une matrice de Householder, 2 diffuseurs en entree.
    Entree mono, sortie stereo (le retour seul).

    Page de la reverbe des Elektron (miss-tables, slice 26.F), hors circuit par defaut : sans ces
    reglages le traitement est celui d'avant, echantillon par echantillon. Pre-delai et filtres de
    l'entree (passe-haut puis passe-bas 12 dB, avant le pre-delai) ; etagere de la queue : chaque
    ligne perd a chaque tour ce qui est au-dessus de `hz`, sauf la part `gain` ; niveau du retour. */
class Reverb final
{
public:
    static constexpr int lineCount = 8;
    static constexpr double defaultSeconds = 3.0; // duree de la queue (- 60 dB)
    static constexpr float returnLevel = 0.27f;   // envoi a fond : retour au niveau du signal (mesure du 2026-12-08)
    static constexpr double dampHz = 5000.0;      // amorti des aigus de la queue, par defaut
    static constexpr double preDelayMax = 0.25;   // secondes de ligne du pre-delai
    static constexpr double lowPassOff = 20000.0; // passe-bas de l'entree : hors circuit a partir de la

    void prepare (double sampleRate, double seconds = defaultSeconds);
    /** Duree de la queue (- 60 dB), en jeu : refait le gain des 8 lignes, sans allocation. La
        queue qui sonne deja prend la nouvelle pente, et son niveau suit le gain d'un coup : a
        l'appelant de faire glisser la duree s'il la change de loin. */
    void setSeconds (double seconds) noexcept;
    /** Pre-delai, en secondes, borne a `preDelayMax` ; 0 : hors circuit. Change en jeu, la
        lecture saute (sans fondu). A la cadence de controle. */
    void setPreDelay (double seconds) noexcept;
    /** Filtres de l'entree, en Hz. `highPassHz` <= 0 et `lowPassHz` >= `lowPassOff` : hors
        circuit. A la cadence de controle. */
    void setInputFilters (double highPassHz, double lowPassHz) noexcept;
    /** Etagere de la queue : au-dessus de `hz`, chaque tour ne garde que la part `gain` (de 0 a
        1). `dampHz` et 0 : l'amorti d'origine ; 1 : la queue garde ses aigus. */
    void setShelf (double hz, float gain) noexcept;
    /** Niveau du retour ; `returnLevel` par defaut. */
    void setVolume (float level) noexcept { reverbVolume = level; }
    /** Vide la queue et met la reverbe hors circuit. */
    void clear() noexcept;
    bool on() const noexcept { return reverbOn; }
    void start() noexcept { reverbOn = true; }
    /** Crete recente de l'entree et de la sortie : sous un seuil, la queue est eteinte. */
    float level() const noexcept { return reverbLevel; }
    void process (float in, float& outL, float& outR) noexcept;

private:
    struct Line
    {
        std::vector<float> buffer;
        int index = 0;
        float gain = 0.0f, low = 0.0f;
    };
    std::array<Line, lineCount> lines;
    std::array<Line, 2> diffusers;
    double rate = 48000.0;
    float reverbDamp = 0.0f, reverbLevel = 0.0f;
    bool reverbOn = false;

    double shelfHz = 0.0;
    float shelfGain = 0.0f, reverbVolume = returnLevel;
    std::vector<float> preBuffer;
    int preIndex = 0, preSamples = 0;
    Svf inHigh, inLow;
    double inHighHz = 0.0, inLowHz = lowPassOff;
};

/** Limiteur : attaque immediate, les deux canaux lies, retour lisse. Sans avance sur le signal,
    il baisse le gain a la premiere crete trop haute, qui sort aplatie, puis le laisse remonter
    lentement : les cretes suivantes passent entieres. */
class Limiter final
{
public:
    static constexpr float ceiling = 1.0f;   // plein niveau
    static constexpr double recovery = 10.0; // retour du gain : secondes pour remonter de 0 a 1 (1 dB en 1,1 s)

    void prepare (double sampleRate) noexcept
    {
        limiterGain = 1.0f;
        limiterStep = (float) (1.0 / (recovery * sampleRate));
    }
    /** `engaged` faux et gain revenu a 1 : le signal sort intact. */
    void process (float& left, float& right, bool engaged) noexcept;

private:
    float limiterGain = 1.0f, limiterStep = 0.0f;
};

} // namespace fx
