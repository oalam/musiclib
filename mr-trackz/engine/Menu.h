#pragma once

#include <array>
#include <cstddef>

namespace mrtrackz
{

/** Reglages de la rubrique `FX` du menu (SPEC.md, « Menu » et « Slice 3 », 3.D). */
namespace menu
{
    enum Setting { delayTime = 0, delayFeedback, resonance, retrigDivision, settingCount };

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
    } };

    inline constexpr std::array<int, 4> delayTicks { 6, 12, 18, 24 };
    inline constexpr std::array<int, 4> retrigTicks { 24, 12, 6, 3 };
    inline constexpr std::array<const char*, 4> delayNames { "1/16", "1/8", "3/16", "1/4" };
    inline constexpr std::array<const char*, 4> retrigNames { "1/4", "1/8", "1/16", "1/32" };

    enum class Page { closed, root, fx };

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
        Values values = initialValues();
    };

    /** Nombre de lignes d'une page, `BACK` comprise. */
    int lineCount (Page page) noexcept;
    /** Nom de la ligne ; la ligne 0 est toujours `BACK`. */
    const char* lineName (Page page, int line) noexcept;
    /** Reglage porte par la ligne, ou -1 (`BACK`, rubrique). */
    int settingOf (Page page, int line) noexcept;
    /** Valeur telle qu'elle s'affiche : `3/16`, `50%`. */
    void valueText (int setting, int value, char* out, std::size_t size) noexcept;
}

/** Menu de la boite : SELECT et son poussoir, sans timing (l'appui long est
    compte par le moteur, qui appelle `close`).

    Racine : `BACK`, `FX`. Page `FX` : `BACK` puis les 4 reglages. Un appui sur
    un reglage le met en edition : la molette change alors sa valeur, qui
    s'applique aussitot ; un nouvel appui en sort. La molette bute aux deux
    bouts, des listes comme des valeurs. */
class Menu final
{
public:
    /** Appui sur SELECT : ouvre le menu, puis valide la ligne choisie. */
    void press() noexcept;
    /** Molette, en crans. Rend vrai si un reglage a change. */
    bool turn (int steps) noexcept;
    /** Referme tout (appui long, bouton A ou B). */
    void close() noexcept;

    bool isOpen() const noexcept { return state.page != menu::Page::closed; }
    const menu::View& view() const noexcept { return state; }
    const menu::Values& values() const noexcept { return state.values; }

private:
    menu::View state;
};

} // namespace mrtrackz
