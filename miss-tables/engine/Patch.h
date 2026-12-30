#pragma once

#include "engine/Bus.h"
#include "engine/Matrix.h"
#include "engine/Mod.h"
#include "engine/Params.h"
#include "engine/Wavetable.h"

#include <array>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

// Patch : le son d'une partie, lu d'un fichier JSON ou les parametres sont
// ecrits par leur nom (SPEC.md, « Patchs »).
namespace misstables
{
    class PatchError : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error;
    };

    // Pas d'un LFO en forme `step` (SPEC.md, slice 11) : valeurs de -1 a 1
    // (demi-tons du fichier / lfo::stepSpan). Taille fixe : un patch se copie
    // sans allocation.
    struct StepList
    {
        std::array<float, lfo::maxSteps> values{};
        int count = 0; // 0 : pas de liste, la forme `step` rend 0
    };

    // CC de jeu (ARBITRAGES.md, slice 29) : ce qu'un CC recu sur le canal de
    // la partie regle. Valeur absolue, de 0 a 127 sur toute la course du
    // reglage ; c'est une valeur de jeu, le patch charge rend la sienne.
    namespace ccmap
    {
        inline constexpr int firstMacro = 70; // 70 a 77 : macros 1 a 8 (29.A)
        inline constexpr int firstCase = 80;  // 80 a 87 : niveau des cases FX1 a FX8 (29.B)
        constexpr bool isMacro(int number) noexcept { return number >= firstMacro && number < firstMacro + numMacros; }
        constexpr bool isCase(int number) noexcept { return number >= firstCase && number < firstCase + efx::cases; }
        // Table du patch (29.C) : 16 entrees au plus, le plafond des VAL
        // d'une track de la DT2. Numeros permis : 20 a 31 et 102 a 119.
        inline constexpr int entries = 16;
        constexpr bool allowed(int number) noexcept { return (number >= 20 && number <= 31) || (number >= 102 && number <= 119); }
        constexpr bool known(int number) noexcept { return isMacro(number) || isCase(number) || allowed(number); }
        // Cible d'une entree : rang d'un parametre du patch, busFirst + rang
        // d'un reglage du bus, ou level (niveau du patch, cle "level").
        inline constexpr int busFirst = param::count;
        inline constexpr int level = busFirst + bus::count;
        inline constexpr int targetCount = level + 1;
        constexpr bool isBus(int target) noexcept { return target >= busFirst && target < level; }
        // Valeur d'une case : de 0 a 1, ou de -1 a 1 (64 = 0) si elle est bipolaire.
        constexpr float caseValue(int raw, bool bipolar) noexcept
        {
            if (!bipolar)
                return static_cast<float>(raw) / 127.0f;
            const float v = static_cast<float>(raw - 64) / 63.0f;
            return v < -1.0f ? -1.0f : v;
        }
        // Rampe d'un reglage continu vers la valeur recue, en echantillons a
        // 48 kHz (5,3 ms) : un verrou ne claque pas, l'attaque de la note
        // garde sa valeur a 5 ms pres. A regler a l'ecoute.
        inline constexpr int glideSamples = 256;

        struct Entry
        {
            int number = -1; // -1 : entree libre
            int target = -1;
            bool operator==(const Entry&) const = default;
        };
    }
    using CcTable = std::array<ccmap::Entry, ccmap::entries>;
    // Table d'un patch sans objet "cc" : CC 20 frequence du filtre 1, CC 21
    // sa resonance, CC 22 niveau du patch.
    CcTable defaultCcTable();
    // Nom d'une cible dans le fichier : celui du parametre, « bus. » + celui
    // du reglage du bus, ou « level ». Vide, ou -1 : cible inconnue.
    std::string ccTargetName(int target);
    int findCcTarget(std::string_view name);

    struct Patch
    {
        std::string name;
        std::array<float, param::count> params{};
        MatrixList matrices;
        std::array<Route, numRoutes> routes{}; // profondeurs dans params (routeN.depth)
        // Liste de formes d'un operateur (SPEC.md, slice 5.C) : une table
        // faite de 1 a 8 cycles pioches dans la banque, que opN.position
        // parcourt. Nul : l'operateur lit sa table opN.table.
        std::array<std::shared_ptr<const Wavetable>, numOps> wavelists{};
        // Reglages du bus delay / reverbe (SPEC.md, slice 7.C), objet "bus"
        // facultatif. Absent : le moteur garde les siens.
        std::optional<BusParams> bus;
        // Listes de pas des LFO, objet "steps" facultatif.
        std::array<StepList, numLfos> steps{};
        // Niveau du patch (ARBITRAGES.md, slice 22.B), cle "level" a la
        // racine, en dB, facultative. Hors de `params` : un reglage
        // d'equilibre entre patchs, applique apres les inserts et GAIN.
        float levelDb = 0.0f;
        // Table de CC (slice 29.C), objet "cc" facultatif : numero de CC vers
        // nom de reglage. Absent : defaultCcTable().
        std::optional<CcTable> cc;
    };

    // La table que joue le patch : la sienne, sinon celle par defaut.
    CcTable ccTableOf(const Patch& patch);
    // Cible du CC `number` dans la table que joue le patch ; -1 : aucune.
    int ccTargetOf(const Patch& patch, int number);
    // Assigner un reglage depuis une page (slice 29.D) : pose `target` dans
    // la premiere entree libre, sur le plus petit numero permis encore libre,
    // et rend ce numero. Deja assigne : rend son numero, rien ne change. Un
    // patch sans objet "cc" part de la table par defaut, qui devient la
    // sienne. -1 : table pleine ou cible hors table.
    int assignCc(Patch& patch, int target);
    // Retire la cible de la table ; rend le numero libere, -1 si elle n'y
    // etait pas.
    int releaseCc(Patch& patch, int target);

    namespace patchlevel
    {
        inline constexpr float minDb = -24.0f;
        inline constexpr float maxDb = 12.0f;
    }

    // Valeurs par defaut de la table, emplacement 1 = PARA.
    Patch defaultPatch();

    // Leve PatchError : JSON invalide, parametre inconnu, valeur hors plage,
    // table ou prereglage inconnu, plus de 8 matrices, route mal formee,
    // liste de formes mal formee, reglage du bus inconnu ou hors plage, liste
    // de pas mal formee, table "cc" mal formee (numero hors de 20 a 31 et de
    // 102 a 119, cible inconnue ou citee deux fois, plus de 16 entrees).
    // Edition des pas en jeu (slice 11.B). id : lfo::lengthId ou lfo::stepId ;
    // hors de lfo::stepIds : sans effet, lecture a 0.
    //  - nombre de pas : borne de 1 a lfo::maxSteps. Un pas ajoute garde la
    //    valeur que la liste portait a ce rang (0 au depart) ;
    //  - pas : en demi-tons, borne a +/- lfo::stepSpan, lu arrondi au centieme.
    void setStep(Patch& patch, int id, float value);
    float stepOf(const Patch& patch, int id);

    // Edition d'une route en jeu (ARBITRAGES.md, slice 8.H). Rang hors de 0 a
    // numRoutes - 1 ou source hors table : sans effet.
    //  - source::none : la route est liberee, sa destination oubliee et sa
    //    profondeur remise a 0 ;
    //  - une source sur une route libre : la route nait avec une profondeur
    //    de 0, vers `dest`, ou vers op1.level si `dest` n'est pas un
    //    parametre continu ;
    //  - sinon la source et la destination changent, la profondeur reste ;
    //    un `dest` qui n'est pas un parametre continu garde la destination.
    void setRoute(Patch& patch, int route, int source, int dest);

    // Edition d'une matrice en jeu (ARBITRAGES.md, slice 8.G). `id` : rang de
    // mtx (engine/Matrix.h) : profondeur d'une case (cellIndex), niveau de
    // sortie d'un operateur (mtx::outFirst + op), type d'une case
    // (mtx::typeFirst + cellIndex, valeur = CellType). Profondeur et niveau
    // bornes de 0 a 1, type de PHASE a RING. Emplacement libre ou hors de
    // 0 a 7, rang hors de mtx::ids : sans effet.
    void setMatrix(Patch& patch, int slot, int id, float value);
    // Lecture dans l'emplacement que la fenetre regle (MatrixList::nearest
    // a matrix.position). Aucun emplacement pris, rang hors plage : 0.
    float matrixOf(const Patch& patch, int id);

    // tableFolder : le dossier ou lire les tables de fichier que le patch cite
    // (vide : tables deja dans la banque seulement).
    Patch parsePatch(std::string_view json, const std::filesystem::path& tableFolder = {});
    // Les tables de fichier sont lues dans « tables », a cote du dossier du patch.
    Patch loadPatchFile(const std::filesystem::path& path);
    // Dossier des tables d'un fichier de patch : le premier `tables`
    // rencontre en remontant de son dossier ; a defaut, le voisin direct.
    std::filesystem::path tableFolderOf(const std::filesystem::path& patchPath);

    // Sauver un patch regle en jeu (SPEC.md, slice 8.C) : rend le texte JSON
    // `json` ou chaque parametre de `edited` qui differe de ce que ce texte
    // donne a la lecture est ecrit par son nom (table et valeur a choix par
    // leur nom, profondeur d'une route dans sa route ; reglages du bus dans
    // l'objet "bus" quand `edited` en porte ; liste de pas d'un LFO dans
    // l'objet "steps" quand elle differe, au centieme de demi-ton ; liste
    // "routes" recrite en entier des qu'une source ou une destination
    // differe : une route libre au milieu en null, celles de fin omises,
    // slice 8.H ; un emplacement de matrice dont une case ou une sortie
    // differe est recrit en "cells" et "out", a la place du prereglage
    // qu'il citait, les autres emplacements restent tels quels, slice 8.G).
    // Le reste du texte
    // (listes de formes, bus, ordre des cles) est garde ; la
    // mise en page est refaite, une cle par ligne. Relu par parsePatch, le
    // resultat rend les parametres de `edited`. L'objet "cc" est recrit en
    // entier quand la table de CC differe (slice 29.C). Leve PatchError si
    // `json` ne se lit pas.
    std::string updatePatchJson(std::string_view json, const Patch& edited, const std::filesystem::path& tableFolder = {});
}
