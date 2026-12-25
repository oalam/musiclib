#include "host/PatchBrowser.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
using misstables::host::siblingFolder;
using misstables::host::siblingPatch;

namespace
{
    // Bibliotheque d'essai dans le dossier temporaire, retiree a la fin du test.
    struct Library
    {
        fs::path root = fs::temp_directory_path() / "miss-tables-patch-browser-test";

        Library()
        {
            fs::remove_all(root);
            for (const char* file : { "bass/reese.json", "bass/sub.json", "bass/wobble.json", "bass/notes.txt",
                                      "exp/braise.json", "pad/verre.json", "pad/choeur.json" })
            {
                fs::create_directories((root / file).parent_path());
                std::ofstream(root / file) << "{}";
            }
            fs::create_directories(root / "vide");
        }
        ~Library() { fs::remove_all(root); }
    };
}

TEST_CASE("Patch voisin : ordre alphabetique du dossier, en boucle", "[host][browser]")
{
    const Library library;
    const fs::path bass = library.root / "bass";

    REQUIRE(siblingPatch(bass / "reese.json", 1) == bass / "sub.json");
    REQUIRE(siblingPatch(bass / "sub.json", -1) == bass / "reese.json");
    REQUIRE(siblingPatch(bass / "wobble.json", 1) == bass / "reese.json"); // les autres fichiers sont ignores
    REQUIRE(siblingPatch(bass / "reese.json", -1) == bass / "wobble.json");
}

TEST_CASE("Patch voisin : rien pour un patch seul ou sans fichier", "[host][browser]")
{
    const Library library;

    REQUIRE_FALSE(siblingPatch(library.root / "exp" / "braise.json", 1));
    REQUIRE_FALSE(siblingPatch(library.root / "bass" / "absent.json", 1));
    REQUIRE_FALSE(siblingPatch({}, 1)); // le patch par defaut du moteur n'a pas de fichier
}

TEST_CASE("Dossier voisin : premier patch du dossier suivant, dossiers vides sautes", "[host][browser]")
{
    const Library library;
    const fs::path root = library.root;

    REQUIRE(siblingFolder(root / "bass" / "sub.json", 1) == root / "exp" / "braise.json");
    REQUIRE(siblingFolder(root / "exp" / "braise.json", 1) == root / "pad" / "choeur.json");
    REQUIRE(siblingFolder(root / "pad" / "verre.json", 1) == root / "bass" / "reese.json"); // « vide » saute, boucle
    REQUIRE(siblingFolder(root / "bass" / "sub.json", -1) == root / "pad" / "choeur.json");
    REQUIRE_FALSE(siblingFolder({}, 1));
}
