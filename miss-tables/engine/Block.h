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
    struct BlockInfo
    {
        std::string_view name; // valeur du reglage type / model, citee par les patchs
        // Un libelle par reglage de l'emplacement, dans l'ordre que fixe la
        // famille ; vide : la classe ne se sert pas du reglage. Lus par
        // l'ecran d'edition seulement.
        std::vector<std::string_view> labels;
    };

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
