#include "data/FolderSource.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
    struct Tree
    {
        juce::File root = juce::File::createTempFile ("mr-soundz-folder");

        Tree()
        {
            for (const auto* path : { "kick 10.wav", "kick 2.wav", "notes.txt", ".cache.wav",
                                      "01 BD/a.WAV", "01 BD/b.flac", "01 BD/deep/c.aif",
                                      "docs/readme.md" })
                root.getChildFile (path).create();
        }

        ~Tree() { root.deleteRecursively(); }
    };
}

TEST_CASE ("scanFolders ne garde que les dossiers qui contiennent de l'audio", "[data][folders]")
{
    const Tree tree;
    const auto cells = mrsoundz::FolderSource::scanFolders (tree.root);

    REQUIRE (cells.size() == 3);
    REQUIRE (cells[0].folder.isEmpty());        // la racine
    REQUIRE (cells[0].candidates == 2);         // ni le .txt ni le fichier cache
    REQUIRE (cells[1].folder == "01 BD");
    REQUIRE (cells[1].candidates == 2);
    REQUIRE (cells[2].folder == "01 BD/deep");
    REQUIRE (cells[2].candidates == 1);
}

TEST_CASE ("scanFolders sur un dossier absent rend une liste vide", "[data][folders]")
{
    REQUIRE (mrsoundz::FolderSource::scanFolders (juce::File ("/nulle/part/ici")).empty());
    REQUIRE (mrsoundz::FolderSource::listFiles (juce::File ("/nulle/part/ici")).empty());
}

TEST_CASE ("listFiles rend les fichiers audio du dossier en ordre naturel", "[data][folders]")
{
    const Tree tree;
    const auto entries = mrsoundz::FolderSource::listFiles (tree.root);

    REQUIRE (entries.size() == 2);
    REQUIRE (entries[0].name == "kick 2");      // 2 avant 10
    REQUIRE (entries[1].name == "kick 10");
    REQUIRE (entries[1].source == tree.root.getChildFile ("kick 10.wav").getFullPathName());
}
