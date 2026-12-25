#include "host/TableCatalog.h"

#include "engine/Wavetable.h"

#include <catch2/catch_test_macros.hpp>

#include <fstream>

using namespace misstables;
using misstables::host::TableCatalog;
namespace fs = std::filesystem;

namespace
{
    // Le catalogue ne lit que les noms : des fichiers vides suffisent.
    fs::path tree(const char* name, std::initializer_list<const char*> files)
    {
        const fs::path root = fs::temp_directory_path() / "miss-tables-tests" / name;
        fs::remove_all(root);
        for (const char* file : files)
        {
            fs::create_directories((root / file).parent_path());
            std::ofstream(root / file) << "";
        }
        return root;
    }
}

TEST_CASE("catalogue : sans dossier, les tables d'usine seules, bornees aux deux bouts", "[catalogue]")
{
    TableCatalog catalog;
    CHECK(catalog.groupCount() == 1);
    CHECK(catalog.groupOf("saw") == "usine");
    CHECK(catalog.step(factoryTableName(0), 1) == std::string(factoryTableName(1)));
    CHECK_FALSE(catalog.step(factoryTableName(0), -1));
    CHECK(catalog.step(factoryTableName(0), 1000) == std::string(factoryTableName(factoryTableCount() - 1)));
    CHECK_FALSE(catalog.stepFolder("saw", 1));
    // Une table hors catalogue repart de la premiere table d'usine.
    CHECK(catalog.step("inconnue", 1) == std::string(factoryTableName(0)));
}

TEST_CASE("catalogue : un dossier par groupe, tiers fondu dans les noms, dossiers caches ignores", "[catalogue]")
{
    const auto root = tree("catalogue", {"racine.wav", "saw.wav", "lisez-moi.txt",
                                         "pack/b.wav", "pack/a.wav", "tiers/pack/c.wav",
                                         "tiers/akwf/violin/v2.wav", "tiers/akwf/violin/v1.wav",
                                         "tiers/akwf/_ecartes/x.wav", "tiers/.cache/y.wav"});
    TableCatalog catalog;
    catalog.scan(root);
    // usine, racine, akwf/violin, pack ; saw.wav cede a la table d'usine.
    CHECK(catalog.groupCount() == 4);
    CHECK(catalog.groupOf("racine") == "");
    CHECK(catalog.groupOf("akwf/violin/v1") == "akwf/violin");
    CHECK(catalog.groupOf("akwf/_ecartes/x").empty());

    // Dans un dossier : ordre alphabetique, tables/ et tables/tiers/ meles, borne.
    CHECK(catalog.step("pack/a", 1) == std::string("pack/b"));
    CHECK(catalog.step("pack/a", 5) == std::string("pack/c"));
    CHECK_FALSE(catalog.step("pack/c", 1));
    CHECK(catalog.step("pack/c", -2) == std::string("pack/a"));

    // D'un dossier a l'autre : la premiere table, usine en tete.
    CHECK(catalog.stepFolder("sine", 1) == std::string("racine"));
    CHECK(catalog.stepFolder("racine", 1) == std::string("akwf/violin/v1"));
    CHECK(catalog.stepFolder("akwf/violin/v2", 1) == std::string("pack/a"));
    CHECK_FALSE(catalog.stepFolder("pack/b", 1));
    CHECK(catalog.stepFolder("racine", -1) == std::string(factoryTableName(0)));

    // Un fichier refuse est saute, dans les deux parcours.
    catalog.reject("pack/b");
    CHECK(catalog.step("pack/a", 1) == std::string("pack/c"));
    catalog.reject("pack/a");
    CHECK(catalog.stepFolder("akwf/violin/v1", 1) == std::string("pack/c"));
}
