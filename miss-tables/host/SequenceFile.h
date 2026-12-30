#pragma once

#include "host/Sequence.h"

#include <filesystem>
#include <map>
#include <string>
#include <string_view>

// Fichier des sequences d'un projet (ARBITRAGES.md, « Slice 33 », proposition
// 21 et question 6) : `<projet>.seq.json`, a cote du `patterns.yaml` de
// mr-brain, une entree par pattern de la DT2 (`A01` a `H16`). Sans JUCE.
//
//   { "version": 1,
//     "patterns": {
//       "A01": { "tracks": {
//         "part1": { "length": 32,
//                    "steps": { "1": { "notes": [48], "vel": 100, "len": 1, "at": 0 },
//                               "4": { "notes": [48, 51, 55], "vel": 90, "len": 2.5, "at": 64 } } },
//         "13": { "length": 16, "steps": {} } } } } }
//
// Tracks : "1" a "16" pour la DT2, "part1" et "part2" pour le synthe. Pas :
// de "1" a la longueur ; un pas absent n'a pas de trig. `notes` : de 1 a 4
// numeros MIDI ; `vel` de 1 a 127 ; `len` en pas, de 0.0625 a 128 ; `at` de 0
// a 127. `locks` (33.D, parties seulement, cle absente sans verrou) : valeur
// par nom de reglage, en unites du patch, { "filter1.cutoff": 2400 } ; au
// plus 32 reglages distincts par sequence. Une track absente, ou sans trig et de 16 pas, est la sequence de
// depart : elle n'est pas ecrite.
namespace misstables::host::seq
{
    using Bank = std::map<std::string, Set>;

    inline constexpr int fileVersion = 1;

    // `A01` a `H16` : une banque de A a H, un rang de 01 a 16.
    bool validPattern(std::string_view name) noexcept;

    // Lecture stricte : une cle inconnue, une valeur hors plage ou un texte
    // mal forme refusent le fichier entier, `out` inchange. Rend l'erreur, ou
    // une chaine vide.
    std::string parseBank(std::string_view json, Bank& out);
    std::string bankJson(const Bank& bank);

    // Fichier absent : banque vide, sans erreur.
    std::string loadBank(const std::filesystem::path& file, Bank& out);
    // Ecrit a cote puis renomme. Faux : rien n'est ecrit.
    bool saveBank(const std::filesystem::path& file, const Bank& bank) noexcept;
}
