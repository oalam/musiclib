#pragma once

#include <array>
#include <cstddef>

namespace misstrack
{

/** Reglages de la rubrique `FX` du menu et lignes de la rubrique `SCENE`
    (SPEC.md, « Menu », « Slice 3 » 3.D et « Slice 4 » 4.B). */
namespace menu
{
    enum Setting { delayTime = 0, delayFeedback, resonance, retrigDivision, lowCut, lfoWave, retrigMode, noiseLevel, noiseRes, noiseTime, flangerFeedback, settingCount };

    struct Item
    {
        const char* name;
        int min, max, step, initial; // un rang dans une liste, ou un pourcentage
    };

    inline constexpr std::array<Item, settingCount> items { {
        { "DLY TIME", 0, 3, 1, 2 },     // 1/16, 1/8, 3/16, 1/4 de mesure
        { "DLY FBK", 0, 100, 5, 50 },   // en %
        { "FILT RES", 0, 100, 5, 20 },  // en %
        { "RTRG DIV", 0, 3, 1, 1 },     // 1/4, 1/8, 1/16, 1/32 de mesure
        { "FX LOCUT", 0, 3, 1, 0 },     // coupe-bas a l'entree de DLY et de REV : OFF, 100, 200, 400 Hz
        { "LFO WAVE", 0, 3, 1, 0 },     // forme du LFO : TRI, SAW, SQR, RND (rangs de param::LfoWave)
        { "RTRG MODE", 0, 1, 1, 0 },    // STEP : le retrig de la 3.C ; ROLL : le grain raccourcit seul sur un cycle
        { "NOISE LVL", 0, 100, 5, 65 }, // niveau du souffle, en % : 100 % = - 6 dBFS en crete
        { "NOISE RES", 0, 1, 1, 0 },    // resonance du filtre des formes UP, DOWN, HP, BP : HI (marquee) ou LO
        { "NOISE TIME", 0, 4, 1, 3 },   // duree minimum de la montee de NOISE sur toute sa course : OFF, 1, 2, 4, 8 mesures
        { "FLNG FBK", 0, 90, 5, 60 },   // reinjection du flanger quand FLNG est a fond, en %
    } };

    inline constexpr std::array<int, 4> delayTicks { 6, 12, 18, 24 };
    inline constexpr std::array<int, 4> retrigTicks { 24, 12, 6, 3 };
    inline constexpr std::array<const char*, 4> delayNames { "1/16", "1/8", "3/16", "1/4" };
    inline constexpr std::array<const char*, 4> retrigNames { "1/4", "1/8", "1/16", "1/32" };
    inline constexpr std::array<int, 4> lowCutHz { 0, 100, 200, 400 };
    inline constexpr std::array<const char*, 4> lowCutNames { "OFF", "100", "200", "400" };
    inline constexpr std::array<const char*, 4> lfoWaveNames { "TRI", "SAW", "SQR", "RND" };
    inline constexpr std::array<const char*, 2> retrigModeNames { "STEP", "ROLL" };
    inline constexpr std::array<int, 5> noiseTicks { 0, 96, 192, 384, 768 };
    inline constexpr std::array<const char*, 5> noiseTimeNames { "OFF", "1B", "2B", "4B", "8B" };
    inline constexpr std::array<double, 2> noiseQ { 4.0, 0.707 }; // HI : bosse de 12 dB a la coupure ; LO : aucune
    inline constexpr std::array<const char*, 2> noiseResNames { "HI", "LO" };

    enum class Page { closed, root, fx, scene, project };

    inline constexpr int projectCount = 8;
    inline constexpr int projectLine = 1; // page `PROJECT` : la ligne `PROJ`, le numero vise

    /** Ce qu'un appui demande au moteur, une fois confirme. */
    enum class Action { none, clearSceneB, loadProject, saveProject };

    inline constexpr const char* confirmText = "OK ?";

    using Values = std::array<int, settingCount>;

    constexpr Values initialValues() noexcept
    {
        Values v {};
        for (std::size_t i = 0; i < v.size(); ++i)
            v[i] = items[i].initial;
        return v;
    }

    /** Ce que l'ecran lit du menu. */
    struct View
    {
        Page page = Page::closed;
        int cursor = 0;
        bool editing = false;
        bool confirming = false; // la ligne choisie attend un second appui
        Values values = initialValues();
        int project = 0;         // projet vise par `LOAD` et `SAVE`, de 0 a 7
    };

    /** Nombre de lignes d'une page, `BACK` comprise. */
    int lineCount (Page page) noexcept;
    /** Nom de la ligne ; la ligne 0 est toujours `BACK`. */
    const char* lineName (Page page, int line) noexcept;
    /** Reglage porte par la ligne, ou -1 (`BACK`, rubrique, action). */
    int settingOf (Page page, int line) noexcept;
    /** Action portee par la ligne, a confirmer par un second appui, ou `none`. */
    Action actionOf (Page page, int line) noexcept;
    /** Valeur telle qu'elle s'affiche : `3/16`, `50%`. */
    void valueText (int setting, int value, char* out, std::size_t size) noexcept;
}

/** Menu de la boite : SELECT et son poussoir, sans timing (l'appui long est
    compte par le moteur, qui appelle `close`).

    Racine : `BACK`, `FX`, `SCENE`. Page `FX` : `BACK` puis les 11 reglages. Un
    appui sur un reglage le met en edition : la molette change alors sa valeur,
    qui s'applique aussitot ; un nouvel appui en sort. La molette bute aux deux
    bouts, des listes comme des valeurs.

    Page `SCENE` : `BACK`, `CLR B` (`CLR A` retire en slice 13 : l'emplacement A
    n'est plus expose). Un premier appui demande
    confirmation, le second rend l'action au moteur ; la molette, `BACK` ou
    `close` annulent la demande.

    Page `PROJECT` : `BACK`, `PROJ` (numero vise, de 1 a 8, regle en edition
    comme un reglage), `LOAD`, `SAVE`, ces deux-la avec confirmation. */
class Menu final
{
public:
    /** Appui sur SELECT : ouvre le menu, puis valide la ligne choisie.
        Rend l'action confirmee par cet appui, a executer par le moteur. */
    menu::Action press() noexcept;
    /** Molette, en crans. Rend vrai si un reglage a change. */
    bool turn (int steps) noexcept;
    /** Referme tout (appui long, bouton A ou B). */
    void close() noexcept;

    bool isOpen() const noexcept { return state.page != menu::Page::closed; }
    const menu::View& view() const noexcept { return state; }
    const menu::Values& values() const noexcept { return state.values; }
    /** Reglages d'un projet charge, bornes a leurs courses. */
    void setValues (const menu::Values& values) noexcept;
    void setProject (int number) noexcept;

private:
    menu::View state;
};

} // namespace misstrack
