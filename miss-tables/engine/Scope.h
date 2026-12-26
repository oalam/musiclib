#pragma once

#include "engine/Config.h"

#include <array>
#include <cstdint>

// Oscilloscope de sortie (ARBITRAGES.md, « Slice 16 », 16.C) : une periode du
// son d'une partie, prise apres l'ampli et le resonateur, avant ses effets et
// le bus. Sans JUCE : le moteur releve, l'hote publie, la fenetre peint.
namespace misstables
{
    // Une periode prete a tracer. Taille fixe, sans pointeur : elle passe du
    // fil audio a la fenetre par une case sans verrou (libs/host/StatusCell.h).
    struct ScopeFrame
    {
        static constexpr int columns = 256;

        // Nombre de colonnes a tracer. 0 : rien (aucune note jouee encore,
        // periode pas encore entiere, valeur non numerique) : trait plat.
        int points = 0;
        // Crete de la periode ; 1 = plein niveau de la sortie.
        float peak = 0.0f;
        // Hauteur de la note qui cale la periode, en Hz.
        float hertz = 0.0f;
        // Plus bas et plus haut echantillon de chaque colonne. Une periode
        // de `columns` echantillons au plus : un echantillon par colonne, les
        // deux valeurs sont egales.
        std::array<float, columns> low{};
        std::array<float, columns> high{};
    };

    // Releve du fil audio : garde les derniers echantillons (gauche et droite
    // moyennes) et l'endroit ou la derniere periode entiere finit.
    class Scope
    {
    public:
        // Deux periodes de la note la plus grave (note 0 : 5 871 echantillons).
        static constexpr int size = 16384;

        // Ajoute un bloc. voice : age de la derniere voix declenchee parmi
        // celles qui sonnent (Voice::age), 0 si aucune ; hertz : sa hauteur.
        // Sans voix, la hauteur de la derniere note est gardee : la queue du
        // resonateur se trace a la meme periode. Une autre voix repart en
        // debut de periode.
        void push(const float* left, const float* right, int frames, double hertz, std::uint64_t voice) noexcept;

        // La derniere periode entiere. Du meme fil que push.
        void read(ScopeFrame& out) const noexcept;

        // Oublie tout : trait plat jusqu'a la prochaine note.
        void clear() noexcept;

    private:
        std::array<float, size> ring_{};
        std::uint64_t written_ = 0; // echantillons recus depuis le depart
        std::uint64_t anchor_ = 0;  // rang du premier echantillon apres la derniere periode entiere
        std::uint64_t voice_ = 0;
        double hertz_ = 0.0;
        double phase_ = 0.0; // de 0 a 1 dans la periode, a la fin du dernier bloc
    };
}
