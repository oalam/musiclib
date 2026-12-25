#pragma once

#include "host/Parts.h"

#include <array>
#include <filesystem>
#include <string>
#include <string_view>

// Ce que l'hote garde d'un lancement a l'autre (SPEC.md, « Slice 9 : deux
// parties », proposition 8) : pour chaque partie, le chemin de son patch, son
// canal MIDI, son niveau et son panoramique. Fichier `session.json` du
// dossier de reglages de l'hote. Sans JUCE.
//
//   { "parts": [ { "patch": "/chemin/rolling.json", "channel": 13, "level": 1.0, "pan": 0.0 },
//                { "patch": "", "channel": 14, "level": 1.0, "pan": 0.0 } ] }
//
// Un chemin vide : pas de patch (la partie 2 reste eteinte, la partie 1 prend
// le patch par defaut du moteur).
namespace misstables::host
{
    struct SessionPart
    {
        std::string patch;   // chemin absolu, vide : aucun
        int channel = 1;     // de 1 a 16
        float level = 1.0f;  // de 0 a 1
        float pan = 0.0f;    // de -1 a 1
    };

    struct Session
    {
        std::array<SessionPart, numParts> parts{SessionPart{{}, defaultChannels[0]}, SessionPart{{}, defaultChannels[1]}};
    };

    inline constexpr const char* sessionFileName = "session.json";
    inline constexpr const char* legacyFileName = "last-patch.txt"; // avant la slice 9 : le chemin d'un seul patch

    // Lecture tolerante : un texte mal forme, une cle absente ou une valeur
    // hors plage laissent la valeur de depart. Ne leve pas : un fichier abime
    // ne doit pas empecher l'hote de se lancer.
    Session parseSession(std::string_view json) noexcept;
    std::string sessionJson(const Session& session);

    // `folder`/session.json ; s'il n'existe pas, l'ancien `last-patch.txt`
    // donne le patch de la partie 1 ; sans aucun des deux, la session de depart.
    Session loadSession(const std::filesystem::path& folder) noexcept;
    // Cree le dossier au besoin, ecrit a cote puis renomme. Faux : rien n'est ecrit.
    bool saveSession(const std::filesystem::path& folder, const Session& session) noexcept;
}
