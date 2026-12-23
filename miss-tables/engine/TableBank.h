#pragma once

#include "engine/Wavetable.h"

#include <array>
#include <atomic>
#include <filesystem>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>

// Banque de tables d'onde (SPEC.md, « Tables a plusieurs cycles : slice 5 ») :
// les tables d'usine, puis les fichiers WAV lus a la demande. Un patch cite
// une table par son nom ; le moteur la tient par son indice dans la banque.
// Une table ajoutee ne bouge plus et n'est jamais retiree : le fil audio lit
// la banque sans verrou pendant qu'un autre fil y ajoute.
namespace misstables
{
    class TableError : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error;
    };

    // Fichier WAV de 1 a 256 cycles de 2 048 echantillons mis bout a bout :
    // PCM 16, 24 ou 32 bits ou flottant 32 bits, premier canal. Leve
    // TableError. Hors temps reel.
    Wavetable readWavetableFile(const std::filesystem::path& path);

    class TableBank
    {
    public:
        static constexpr int capacity = 256;
        static constexpr int maxFrames = 256;

        TableBank(); // les tables d'usine, dans leur ordre

        int count() const { return count_.load(std::memory_order_acquire); }
        std::string_view name(int index) const { return entries_[static_cast<std::size_t>(index)].name; }
        int find(std::string_view name) const; // -1 si inconnue

        // Indice hors de la banque : la table 0 (sinus).
        const Wavetable& at(int index) const
        {
            return *entries_[static_cast<std::size_t>(index >= 0 && index < count() ? index : 0)].table;
        }

        // Indice de la nouvelle table. Leve TableError si le nom est pris ou
        // la banque pleine.
        int add(std::string name, Wavetable table);

        // Indice de la table `name` : deja dans la banque, sinon lue dans
        // folder/name.wav puis folder/tiers/name.wav (folder vide : aucune
        // lecture). Leve TableError.
        int resolve(std::string_view name, const std::filesystem::path& folder);

    private:
        struct Entry
        {
            std::string name;
            const Wavetable* table = nullptr;
            std::unique_ptr<const Wavetable> owned;
        };

        std::array<Entry, capacity> entries_;
        std::atomic<int> count_{0};
        std::mutex mutex_; // un seul fil ajoute a la fois
    };

    // La banque du processus.
    TableBank& tableBank();
}
