#pragma once

#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

// Catalogue des tables d'onde par dossier, sans JUCE (ARBITRAGES.md,
// « Slice 12 : tables de fichier a l'encodeur TBL ») : ce que l'encodeur TBL
// parcourt. Il ne lit que les noms ; la lecture d'un fichier reste a la
// banque (engine/TableBank).
namespace misstables::host
{
    class TableCatalog
    {
    public:
        TableCatalog(); // les tables d'usine seules

        // Relit les noms de `tables` et de `tables/tiers` (meme espace de
        // noms : « tiers » n'apparait pas). Un dossier = un groupe, nomme par
        // son chemin relatif (« akwf/violin ») ; les fichiers poses a la
        // racine forment le groupe « ». Les dossiers dont le nom commence par
        // « _ » ou « . » sont ignores, avec tout ce qu'ils contiennent. Un
        // fichier du nom d'une table d'usine est ignore. Dossier vide ou
        // absent : les tables d'usine seules. Sans effet si `tables` est
        // deja le dossier lu.
        void scan(const std::filesystem::path& tables);
        const std::filesystem::path& folder() const { return folder_; }

        int groupCount() const { return static_cast<int>(groups_.size()); }
        // Groupe de la table `name`, « usine » pour le premier ; vide si la
        // table n'est dans aucun groupe.
        std::string_view groupOf(std::string_view name) const;

        // Table a `notches` crans de `current` dans son dossier, bornee aux
        // deux bouts, les fichiers refuses sautes. Rien si elle ne bouge
        // pas. Une table hors catalogue part de la premiere table d'usine.
        std::optional<std::string> step(std::string_view current, int notches) const;
        // Premiere table lisible du dossier suivant (+1) ou precedent (-1),
        // borne aux deux bouts ; l'usine est le premier dossier.
        std::optional<std::string> stepFolder(std::string_view current, int direction) const;

        // Fichier refuse a la lecture : il n'est plus propose jusqu'au
        // prochain scan d'un autre dossier.
        void reject(std::string_view name) { rejected_.emplace(name); }

    private:
        struct Group
        {
            std::string folder;
            std::vector<std::string> names;
        };
        // Rang du groupe et rang dans le groupe ; {0, -1} hors catalogue.
        std::pair<int, int> locate(std::string_view name) const;
        bool refused(const std::string& name) const { return rejected_.find(name) != rejected_.end(); }

        std::filesystem::path folder_;
        std::vector<Group> groups_;
        std::set<std::string, std::less<>> rejected_;
    };
}
