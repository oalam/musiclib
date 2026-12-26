#pragma once

#include <string>
#include <string_view>
#include <vector>

// Interface enfichable (SPEC.md, slice 6.F). Un emplacement (source,
// resonateur, traitement d'operateur, filtre) a des reglages fixes ; une
// classe enfichable y apporte un calcul, son nom et un libelle par reglage.
// Chaque famille tient sa table a la main : l'ordre de la table est l'ordre
// des valeurs du reglage type / model de l'emplacement, apres OFF. Ajouter un
// traitement = ecrire une classe et l'ajouter en fin de table.
namespace misstables
{
    // Une case de reglage qu'une machine declare (ARBITRAGES.md, slice 13.A).
    // Une machine est un modele de source a pages propres : jusqu'a 32 cases
    // de 0 a 1, nommees par elle. La place donne la case, comme sur le
    // Digitone : page 1 encodeur A = case 1 (source.m1), page 2 encodeur A =
    // case 9, page 4 encodeur H = case 32. Une place sans declaration est une
    // case dont la machine ne se sert pas.
    struct CaseInfo
    {
        std::string_view key;   // nom de patch, apres « source. » : minuscules et chiffres, unique dans la machine
        std::string_view label; // nom court, sous le dessin : 4 lettres, 5 avec un point (M.OCT)
        std::string_view title; // nom long, dans le bandeau
        float shownMin = 0.0f;  // plage affichee : la case a 0 et a 1
        float shownMax = 127.0f;
        float def = 0.0f;       // valeur par defaut de la case, de 0 a 1
        int steps = 0;          // 0 : continue ; sinon nombre de crans (au moins 2)
        int page = 1;           // place : page de 1 a 4, encodeur de 0 (A) a 7 (H)
        int encoder = 0;
        int decimals = 0;       // decimales de la valeur affichee (RATIO de FM DRUM : 2)
    };

    struct BlockInfo
    {
        std::string_view name; // valeur du reglage type / model, citee par les patchs
        // Un libelle par reglage de l'emplacement, dans l'ordre que fixe la
        // famille ; vide : la classe ne se sert pas du reglage. Lus par
        // l'ecran d'edition seulement.
        std::vector<std::string_view> labels;
        // Machine seulement : les cases dont elle se sert, dans l'ordre
        // qu'elle veut (la place de chacune dit sa case). Vide : la classe
        // s'en tient aux reglages fixes de son emplacement.
        std::vector<CaseInfo> cases{};

        bool machine() const { return !cases.empty(); }
    };

    // Rang de la case (0 a 31) que la place de c designe.
    constexpr int caseIndex(const CaseInfo& c) { return (c.page - 1) * 8 + c.encoder; }
    // La declaration de la case de rang index ; nul : la machine ne s'en sert pas.
    const CaseInfo* caseAt(const BlockInfo& info, int index);

    // Cran d'une case a crans pour une valeur de 0 a 1 : de 0 a steps - 1,
    // par parts egales (1 tombe dans le dernier cran).
    constexpr int caseStep(float value, int steps)
    {
        const int at = static_cast<int>(value * static_cast<float>(steps));
        return at < 0 ? 0 : at >= steps ? steps - 1 : at;
    }

    // Valeur affichee d'une case pour une valeur de 0 a 1 : sur sa plage
    // affichee, par crans egaux pour une case a crans (M.OCT : 0, -1, -2).
    constexpr float caseShown(const CaseInfo& c, float value)
    {
        const float t = c.steps > 1 ? static_cast<float>(caseStep(value, c.steps)) / static_cast<float>(c.steps - 1)
                                    : value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value;
        return c.shownMin + t * (c.shownMax - c.shownMin);
    }
    // Valeur de 0 a 1 qui pose une case a crans sur son cran step.
    constexpr float caseValue(int step, int steps) { return static_cast<float>(step) / static_cast<float>(steps - 1); }

    // Controle de la declaration d'une machine : texte de la premiere faute,
    // vide si tout est en regle. Noms de patch en minuscules et chiffres,
    // uniques, hors des noms que reserved cite ; nom court de 4 caracteres au
    // plus (5 avec un point, ou pour RATIO, ecrit ainsi sur le Digitone) ; defaut de 0 a 1 ; crans a 0 ou au moins 2 ;
    // place dans les 4 pages de 8, une case par place ; maxCases au plus.
    std::string checkCases(const BlockInfo& info, const std::vector<std::string_view>& reserved, int maxCases);

    // Libelle du reglage id pour la valeur type du reglage type / model de
    // son emplacement. Vide : reglage hors emplacement, valeur OFF ou hors
    // table, ou reglage dont la classe ne se sert pas.
    std::string_view blockLabel(int id, int type);

    // Les valeurs d'un reglage type / model : OFF puis le nom de chaque classe.
    template <class Table>
    std::vector<std::string> blockNames(const Table& table)
    {
        std::vector<std::string> names{"OFF"};
        for (const auto& entry : table)
            names.emplace_back(entry.info.name);
        return names;
    }
}
