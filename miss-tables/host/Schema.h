#pragma once

#include "engine/Patch.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

// Schema de la voix (ARBITRAGES.md, « Slice 16 », 16.B) : ce que la fenetre
// dessine au-dessus des ecrans, calcule ici sans JUCE a partir du patch et de
// la page affichee. Un affichage par le web relirait la meme description.
// Les places a l'ecran restent a celui qui peint ; seul le rangement des
// operateurs, qui depend de la matrice, est donne ici.
namespace misstables::host
{
    struct Schema
    {
        enum Block
        {
            op1, op2, op3, op4, src, matrix, mixer, filter1, filter2, reso, amp,
            env1, env2, env3, lfo1, lfo2, lfo3, lfo4, steps, mod, fx, bus,
            blockCount,
            none = -1
        };

        struct Node
        {
            bool off = false;       // module coupe : source ou resonateur sans modele, enveloppe ou LFO sans route...
            bool modulates = false; // enveloppe ou LFO qui porte au moins une route
            std::string note;       // sous le nom : modele de la source, type du resonateur, position de la matrice
        };

        // Case non nulle de la matrice entendue a matrix.position.
        struct Cell
        {
            int from, to; // operateurs, de 0 a 3 ; from == to : reinjection
            CellType type;
            float depth; // de 0 a 1
        };

        // Place d'un operateur dans le cadre MATRIX, d'apres l'emplacement le
        // plus proche de la position (les blocs ne sautent pas pendant un
        // glissement). rank 0 : porteur, contre le MIXER ; rank n : a n cases
        // d'un porteur, vers la gauche. row : rang parmi ceux du meme rank.
        struct Place
        {
            int rank = 0, row = 0, rows = 1;
            bool carrier = true;
        };

        // Route de modulation du bloc qui a le focus : ce qu'il vise, ou ce qui le vise.
        struct Wire
        {
            Block from, to;
        };

        Block focus = none;
        std::array<Node, blockCount> nodes{};
        std::array<Place, numOps> places{};
        std::array<float, numOps> out{}; // niveaux de sortie entendus
        std::vector<Cell> cells;
        // Frise des emplacements de la matrice (slice 16.D) : ceux qui sont
        // pris, et le plus proche de la position (-1 : aucun n'est pris).
        std::array<bool, numSlots> slots{};
        int slot = -1;
        std::vector<Wire> wires;
        bool parallel = false; // filtres en parallele ; faux : en serie
    };

    // Nom ecrit dans le bloc : « OP 1 », « FILTER 2 », « MOD »...
    std::string_view blockName(Schema::Block block);
    // Bloc d'une page de la facade, par son nom (« OP2ENV », « LFO3 »,
    // « MOD4 », « FXDIST ») ; module : le nom du module courant, qui tranche
    // pour les pages au nom variable (SRC, STEPS). none si inconnu.
    Schema::Block blockOf(std::string_view module, std::string_view page);

    Schema describe(const Patch& patch, std::string_view module, std::string_view page);
}
