#include "data/FolderList.h"

#include <catch2/catch_test_macros.hpp>

using mrsoundz::FolderList;

TEST_CASE ("la liste des dossiers est gardee d'un lancement a l'autre", "[data][folderlist]")
{
    const auto settings = juce::File::createTempFile (".settings");
    const juce::File a ("/tmp/samples/a"), b ("/tmp/samples/b");

    {
        FolderList list (settings);
        REQUIRE (list.folders().isEmpty());
        REQUIRE (list.current() == juce::File());

        REQUIRE (list.add (a));
        REQUIRE (list.add (b));
        REQUIRE_FALSE (list.add (a));   // doublon
        list.setCurrent (b);
    }

    {
        FolderList list (settings);
        REQUIRE (list.folders().size() == 2);
        REQUIRE (list.folders()[0] == a);
        REQUIRE (list.current() == b);

        list.remove (b);                // retirer le dossier courant ramene a la bibliotheque
        REQUIRE (list.current() == juce::File());
    }

    {
        FolderList list (settings);
        REQUIRE (list.folders().size() == 1);
        REQUIRE (list.current() == juce::File());
    }

    settings.deleteFile();
}

TEST_CASE ("un dossier hors liste ne peut pas devenir courant", "[data][folderlist]")
{
    const auto settings = juce::File::createTempFile (".settings");
    FolderList list (settings);
    list.setCurrent (juce::File ("/tmp/inconnu"));
    REQUIRE (list.current() == juce::File());
    settings.deleteFile();
}
