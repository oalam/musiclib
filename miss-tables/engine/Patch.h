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
    };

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
    // de pas mal formee.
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
    // resultat rend les parametres de `edited`. Leve PatchError si `json` ne
    // se lit pas.
    std::string updatePatchJson(std::string_view json, const Patch& edited, const std::filesystem::path& tableFolder = {});
}
