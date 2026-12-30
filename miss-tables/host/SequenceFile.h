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
// `speed` (33.H, cle absente a 1X) : "1/8X", "1/4X", "1/2X", "3/4X", "1X",
// "3/2X" ou "2X", le multiplicateur de vitesse de la track.
// Page `TRIG` (33.C), cles d'un pas, absentes a leur valeur de depart :
// `prob` de 0 a 99 (%), `cond` ("PRE", "/PRE", "NEI", "/NEI", "1ST", "/1ST",
// "LST", "/LST", "1:2" a "8:8", "/1:2" a "/8:8"), `fill` ("ON" ou "OFF"),
// `micro` de -23 a 23 (24es de pas), `retrig` { "rate": "1/32", "len": 1,
// "vfad": 0 } (`rate` : 1/1 a 1/80 ; `len` en pas, 128 = INF ; `vfad` de -64
// a 64).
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

    // Nom d'une condition de trig (seq::condPre...) : "PRE", "/1ST", "3:4" ;
    // vide pour condNone ou hors plage. condFromName : -1 si le nom est inconnu.
    std::string condName(int cond);
    int condFromName(std::string_view name) noexcept;

    // Nom du pattern d'un Program Change de la DT2 : 0 = `A01`, 127 = `H16`.
    // Hors plage : chaine vide.
    std::string patternName(int program);

    // Sauvegarde par pattern (33.F, propositions 21 a 23) : la banque du
    // projet en memoire, le pattern en cours et le temoin `SAVED` /
    // `UNSAVED`. Sans fil ni disque : l'hote lit et ecrit le fichier, et passe
    // ici les sequences en place avec le compte de retouches du sequenceur
    // (Sequencer::edits).
    //
    // Quitter un pattern retouche sans l'enregistrer garde ses sequences dans
    // la banque en memoire (comme la DT2 garde un pattern retouche) ; elles
    // sont ecrites au prochain enregistrement, perdues si l'app ferme avant.
    class Store
    {
    public:
        enum class State { noFile = 0, saved = 1, unsaved = 2, error = 3 };

        // Vrai : ce fichier n'est pas celui en place, ou sa lecture a echoue ;
        // l'hote le lit puis appelle opened().
        bool wants(const std::filesystem::path& file) const { return file != file_ || !loaded_; }

        // Fichier lu (loadBank). `error` non vide : la banque en place est
        // videe et rien ne pourra etre ecrit, pour ne pas ecraser un fichier
        // que la lecture stricte refuse. Rend les sequences du pattern en
        // cours a charger, ou nullptr (pas d'entree : celles en place restent).
        const Set* opened(std::filesystem::path file, Bank bank, std::string error, const Set& inPlace, std::uint32_t edits);

        // Pattern annonce par mr-brain (Program Change de la DT2, 0 a 127).
        // Rend les sequences a charger, ou nullptr : pattern sans entree
        // (celles en place restent, proposition 22), pattern deja en cours,
        // fichier pas encore lu.
        const Set* arrive(int program, const Set& inPlace, std::uint32_t edits);

        // Les sequences en place deviennent l'entree du pattern en cours.
        // Faux : pas de fichier lu, ou pas de pattern ; rien ne change. Vrai :
        // l'hote ecrit bank() dans file().
        bool store(const Set& inPlace, std::uint32_t edits);
        // L'entree du pattern en cours est retiree ; les sequences en place restent.
        bool erase(const Set& inPlace, std::uint32_t edits);
        // L'ecriture du fichier a echoue : le pattern reste `UNSAVED`.
        void failed() noexcept { clean_ = false; }

        State state(std::uint32_t edits) const noexcept;
        int program() const noexcept { return program_; } // -1 : aucun pattern annonce
        const Bank& bank() const noexcept { return bank_; }
        const std::filesystem::path& file() const noexcept { return file_; }
        const std::string& error() const noexcept { return error_; }

    private:
        std::filesystem::path file_;
        Bank bank_;
        std::string error_;
        bool loaded_ = false;
        int program_ = -1;
        bool clean_ = true;       // les sequences en place sont celles du fichier (ou le jeu de depart)
        std::uint32_t mark_ = 0;  // compte de retouches a l'arrivee, ou au dernier enregistrement
        std::map<std::string, bool> kept_; // patterns gardes en memoire, pas encore ecrits
    };
}
