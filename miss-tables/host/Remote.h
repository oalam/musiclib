#pragma once

#include "host/Sequence.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// Commandes de la MK2 recues par le port MIDI de l'app (ARBITRAGES.md,
// « Slice 21 », 21.A) : mr-brain les envoie en CC sur un canal reserve, hors
// des canaux des parties. La fenetre les suit comme elle suit le clavier du
// Mac. Un tour d'encodeur arrive en trois echelles : mr-brain ne sait pas ce
// que la case regle, l'app choisit. Une quatrieme plage porte le tour fait
// CONTROL tenu (slice 25). Sans JUCE : commun a l'app Mac et, plus tard, a l'hote du Pi 5.
//
// La table est tenue a la main dans SPEC.md (« Commandes de la MK2 ») et dans
// mr-brain (src/mr_brain/remote.py) : les deux programmes ne partagent pas de
// code.
namespace misstables::host::remote
{
    inline constexpr int channel = 16; // de 1 a 16
    inline constexpr int encoders = 8;

    // CC du canal reserve.
    inline constexpr int ccEncoder = 16;     // 16 a 23 : encodeurs 1 a 8, pas bruts (reglage a crans)
    inline constexpr int ccEncoderFast = 24; // 24 a 31 : les memes, pas acceleres (reglage continu)
    inline constexpr int ccEncoderFine = 32; // 32 a 39 : les memes, SHIFT tenu, pas bruts (reglage fin)
    inline constexpr int ccEncoderAlt = 40;  // 40 a 47 : les memes, CONTROL tenu, pas bruts : le Ctrl du clavier (slice 25)
    inline constexpr int ccPart = 102;       // 0 : partie 1, 1 : partie 2
    inline constexpr int ccZone = 103;       // 0 a 7 : zone du bouton d'ecran 1 a 8 ; 8 : zone MOD elargie (ENV puis LFO, 33.C.2)
    inline constexpr int ccPage = 104;       // valeur relative : page suivante ou precedente
    inline constexpr int ccBrowser = 105;    // 127 : liste des patchs ouverte (BROWSE tenu), 0 : fermee (21.E)
    inline constexpr int ccPatch = 106;      // valeur relative : patchs plus loin dans la famille, un par cran
    inline constexpr int ccFamily = 107;     // valeur relative : famille suivante ou precedente
    inline constexpr int ccPerf = 108;       // 127 : page PERF, les macros des deux parties (slice 23)
    inline constexpr int ccAim = 109;        // 127 : visee armee (AUTO WRITE tenu), 0 : relachee (slice 32.B)
    inline constexpr int ccSeqPage = 110;    // page du sequenceur a l'ecran (33.C.2) : 0 aucune, 1 TRIG1, 2 TRIG2, 3 SETUP

    struct Command
    {
        enum class Kind { part, zone, page, turn, browser, patch, family, perf, aim, seqPage };
        // raw : pour une case a crans ; fast : pour une case continue ; fine : reglage fin, toute case ;
        // alt : CONTROL tenu, ce que la case porte (l'effet d'une case FX), comme Ctrl au clavier.
        enum class Scale { raw, fast, fine, alt };
        Kind kind = Kind::part;
        int index = 0;     // part : 0 ou 1 ; zone : 0 a 7 ; turn : encodeur 0 a 7 ; browser : 1 ouverte, 0 fermee ; aim : 1 armee, 0 relachee ; seqPage : 0 a 3
        int steps = 0;     // page, family : +1 ou -1 ; turn : pas de la facade, signes ; patch : crans, signes
        Scale scale = Scale::raw; // turn
    };

    // Valeur relative, en complement a deux sur 7 bits : 1 a 63 = +1 a +63,
    // 65 a 127 = -63 a -1. 0 et 64 : rien.
    constexpr int relative(int value) noexcept
    {
        return value >= 1 && value <= 63 ? value : value >= 65 && value <= 127 ? value - 128 : 0;
    }

    // Un message MIDI vers une commande. Faux : ce n'est pas une commande
    // (autre canal, autre message, CC hors table, valeur hors plage ou sans
    // effet), out inchange ; le message suit alors son chemin de jeu.
    constexpr bool fromMidi(std::uint8_t status, std::uint8_t data1, std::uint8_t data2, Command& out) noexcept
    {
        if (status != (0xb0 | (channel - 1)) || data1 > 127 || data2 > 127)
            return false;
        const int cc = data1, value = data2;
        if (cc >= ccEncoder && cc < ccEncoderAlt + encoders)
        {
            if (relative(value) == 0)
                return false;
            const int scale = (cc - ccEncoder) / encoders;
            out = {Command::Kind::turn, (cc - ccEncoder) % encoders, relative(value), static_cast<Command::Scale>(scale)};
            return true;
        }
        if (cc == ccPart && value <= 1)
        {
            out = {Command::Kind::part, value, 0, Command::Scale::raw};
            return true;
        }
        if (cc == ccZone && value <= 8) // 8 : la zone MOD elargie (Facade::modZone, 33.C.2)
        {
            out = {Command::Kind::zone, value, 0, Command::Scale::raw};
            return true;
        }
        if (cc == ccPage && relative(value) != 0)
        {
            out = {Command::Kind::page, 0, relative(value) > 0 ? 1 : -1, Command::Scale::raw};
            return true;
        }
        if (cc == ccBrowser && (value == 0 || value == 127))
        {
            out = {Command::Kind::browser, value == 127 ? 1 : 0, 0, Command::Scale::raw};
            return true;
        }
        if (cc == ccPatch && relative(value) != 0)
        {
            out = {Command::Kind::patch, 0, relative(value), Command::Scale::raw};
            return true;
        }
        if (cc == ccFamily && relative(value) != 0)
        {
            out = {Command::Kind::family, 0, relative(value) > 0 ? 1 : -1, Command::Scale::raw};
            return true;
        }
        if (cc == ccPerf && value == 127)
        {
            out = {Command::Kind::perf, 0, 0, Command::Scale::raw};
            return true;
        }
        if (cc == ccSeqPage && value <= 3)
        {
            out = {Command::Kind::seqPage, value, 0, Command::Scale::raw};
            return true;
        }
        if (cc == ccAim && (value == 0 || value == 127))
        {
            out = {Command::Kind::aim, value == 127 ? 1 : 0, 0, Command::Scale::raw};
            return true;
        }
        return false;
    }

    // Slice 28.B : un patch demande par son nom, en deux temps, pour que
    // mr-brain le change a la barre ou la DT2 change de pattern (sa slice 39).
    //   F0 7D 04 <partie 0 ou 1> <nom en ASCII> F7 : prepare (lecture du fichier)
    //   F0 7D 05 <partie 0 ou 1> F7               : applique le patch prepare
    // Le nom est le chemin sous patches/, sans « .json » (pad/brume).
    inline constexpr std::uint8_t sysexId = 0x7d;
    inline constexpr std::uint8_t sysexPrepare = 0x04;
    inline constexpr std::uint8_t sysexApply = 0x05;
    inline constexpr int nameMax = 96;

    struct PatchRequest
    {
        enum class Kind { prepare, apply };
        Kind kind = Kind::prepare;
        int part = 0;
        std::string name; // prepare seulement
    };

    // Nom recevable : lettres, chiffres, « - », « _ », et « / » entre deux
    // segments non vides. Ni point ni « / » en tete : on ne sort pas de patches/.
    inline bool validPatchName(const std::string& name) noexcept
    {
        if (name.empty() || static_cast<int>(name.size()) > nameMax || name.front() == '/' || name.back() == '/')
            return false;
        char before = '/';
        for (const char c : name)
        {
            const bool word = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
            if (!word && !(c == '/' && before != '/'))
                return false;
            before = c;
        }
        return true;
    }

    // Un SysEx entier, F0 et F7 compris, vers une demande. Faux : ce n'en est
    // pas une (autre message, partie ou nom irrecevable), out inchange.
    inline bool patchFromSysex(const std::uint8_t* data, int size, PatchRequest& out)
    {
        if (data == nullptr || size < 5 || data[0] != 0xf0 || data[size - 1] != 0xf7 || data[1] != sysexId || data[3] > 1)
            return false;
        if (data[2] == sysexApply && size == 5)
        {
            out = {PatchRequest::Kind::apply, data[3], {}};
            return true;
        }
        if (data[2] != sysexPrepare)
            return false;
        std::string name(reinterpret_cast<const char*>(data + 4), static_cast<std::size_t>(size - 5));
        if (!validPatchName(name))
            return false;
        out = {PatchRequest::Kind::prepare, data[3], std::move(name)};
        return true;
    }

    // Slice 28.C : l'app dit a mr-brain le patch de chaque partie, sur son
    // port de sortie, pour qu'il le range par pattern et ne redemande pas un
    // patch deja en place.
    //   F0 7D 06 <partie 0 ou 1> <etat> <nom en ASCII> F7
    // Nom vide : le patch ne vient pas de patches/ (ou la partie est eteinte).
    inline constexpr std::uint8_t sysexPatchName = 0x06;
    inline constexpr int stateOff = 0;    // partie eteinte
    inline constexpr int stateSaved = 1;  // patch en place, tel que son fichier
    inline constexpr int stateEdited = 2; // patch en place, retouche depuis sa lecture

    // Nom d'un fichier de patch sous `root` (pad/brume) ; vide s'il n'y est
    // pas, s'il n'est pas un .json ou si son nom n'est pas recevable.
    inline std::string patchNameOf(const std::filesystem::path& root, const std::filesystem::path& file)
    {
        if (root.empty() || file.extension() != ".json")
            return {};
        auto relative = file.lexically_normal().lexically_relative(root.lexically_normal());
        relative.replace_extension();
        const std::string name = relative.generic_string();
        return validPatchName(name) ? name : std::string{};
    }

    // Corps du SysEx, sans F0 ni F7.
    inline std::vector<std::uint8_t> patchNameSysex(int part, int state, const std::string& name)
    {
        std::vector<std::uint8_t> body{sysexId, sysexPatchName, static_cast<std::uint8_t>(part & 1), static_cast<std::uint8_t>(state & 3)};
        if (validPatchName(name))
            body.insert(body.end(), name.begin(), name.end());
        return body;
    }

    // Slice 33.B : sequenceur `SEQ`. mr-brain dit a l'app les pads de pas et
    // la page qu'il affiche ; l'app lui rend l'etat de cette page pour les LED.
    //   F0 7D 07 <track> <pas> <velocite 1 a 127> <note> F7 : pad de pas frappe
    //   F0 7D 08 <track> <pas> <pression 0 a 127> F7        : pad tenu, appuye plus fort
    //   F0 7D 09 <track> <pas> F7                           : pad relache
    //   F0 7D 0A <track> <page 0 a 7> F7                    : page affichee
    //   F0 7D 0C <track> <pages 1 a 8> F7                   : longueur, en pages
    //   F0 7D 0D <track> <pas source> <pas cible> F7        : pas recopie (33.E)
    //   F0 7D 0E <track> <page source> <page cible> F7      : page recopiee
    //   F0 7D 0F <track source> <track cible> F7            : sequence recopiee
    //   F0 7D 10 <track> <0 pas, 1 page, 2 tout> <rang> F7  : vider
    //   F0 7D 11 <track> <pas> <velocite> <quarts de pas> <note> F7 : note ecrite
    // Track : de 0 a 15 pour la DT2, 16 et 17 pour les parties. Pas : de 0 a
    // 127 dans la sequence. Note : la derniere jouee sur la track, que
    // mr-brain connait pour les 18 tracks.
    inline constexpr std::uint8_t sysexSeqPress = 0x07;
    inline constexpr std::uint8_t sysexSeqPressure = 0x08;
    inline constexpr std::uint8_t sysexSeqRelease = 0x09;
    inline constexpr std::uint8_t sysexSeqView = 0x0a;
    inline constexpr std::uint8_t sysexSeqPage = 0x0b;
    // Slice 33.G, tracks de la DT2 :
    //   F0 7D 12 <track 0 a 15> <cc> <valeur> F7  vers l'app : pad de pas tenu +
    //     encodeur de mr-brain, le CC est verrouille sur les pads tenus de la track
    //   F0 7D 13 <track> <cc> F7                  vers mr-brain : le verrou du CC
    //     cesse, mr-brain rend a la DT2 la valeur de la track
    // Les notes et les CC verrouilles partent en messages de canal (canal =
    // track), sur le meme port.
    inline constexpr std::uint8_t sysexSeqLockCc = 0x12;
    inline constexpr std::uint8_t sysexSeqFreeCc = 0x13;
    inline constexpr std::uint8_t sysexSeqLength = 0x0c;
    inline constexpr std::uint8_t sysexSeqCopyStep = 0x0d;
    inline constexpr std::uint8_t sysexSeqCopyPage = 0x0e;
    inline constexpr std::uint8_t sysexSeqCopyTrack = 0x0f;
    inline constexpr std::uint8_t sysexSeqClear = 0x10;
    inline constexpr std::uint8_t sysexSeqWrite = 0x11;
    // Slice 33.H, page `SETUP` :
    //   F0 7D 18 <track> <vitesse 0 a 6> F7   : multiplicateur, rang de seq::speedTicks
    //   F0 7D 19 <track> <longueur - 1> F7    : longueur au pas pres, de 1 a 128
    // Slice 33.C : F0 7D 1A <track, ignoree> <0 ou 1> F7, `FILL` tenu sur la MK2.
    inline constexpr std::uint8_t sysexSeqFill = 0x1a;
    // Mute d'une sequence (slice 33.J) : F0 7D 1C <track> <0 ou 1> F7, 1 = mutee.
    inline constexpr std::uint8_t sysexSeqMute = 0x1c;
    inline constexpr std::uint8_t sysexSeqSpeed = 0x18;
    inline constexpr std::uint8_t sysexSeqSteps = 0x19;
    //   F0 7D 1B <track> <pas> <note> <0 ou 1> F7 : note frappee au clavier pad de pas
    //     tenu (33.C.2) ; 1 : elle remplace les notes du pas, 0 : elle s'ajoute a l'accord
    inline constexpr std::uint8_t sysexSeqNote = 0x1b;
    // Slice 34.B, enregistrement en direct (REC en mode `SEQ` sur la MK2) :
    //   F0 7D 1D <track> <note> <velocite 1 a 127> F7 : note jouee au clavier
    //   F0 7D 1F <track> <note> F7                    : la meme, relachee
    // L'app les date a leur reception sur sa position de lecture. 7D 1E est
    // garde pour la pression (34.A).
    inline constexpr std::uint8_t sysexSeqRecOn = 0x1d;
    inline constexpr std::uint8_t sysexSeqRecOff = 0x1f;
    // Slice 35, decalage d'une page (SHIFT + fleche du transport en `SEQ`) :
    //   F0 7D 20 <track> <page 0 a 7> <0 gauche, 1 droite> F7
    inline constexpr std::uint8_t sysexSeqShift = 0x20;
    // Slice 34.A : F0 7D 1E <track> <note> <pression 0 a 127> F7, pression
    // d'une note tenue en enregistrement.
    // Slice 34.C : F0 7D 21 <track, ignoree> <swing 50 a 75> F7, swing des sequences.
    // Slice 36 : F0 7D 22 <0 ou 1> F7, metronome coupe ou en service (metronomeFromSysex).
    inline constexpr std::uint8_t sysexSeqRecPressure = 0x1e;
    inline constexpr std::uint8_t sysexSeqSwing = 0x21;
    inline constexpr std::uint8_t sysexMetronome = 0x22;

    // Vrai : `data` est le message du metronome, `on` son etat.
    inline bool metronomeFromSysex(const std::uint8_t* data, int size, bool& on) noexcept
    {
        if (data == nullptr || size != 5 || data[0] != 0xf0 || data[4] != 0xf7 || data[1] != sysexId || data[2] != sysexMetronome || data[3] > 1)
            return false;
        on = data[3] == 1;
        return true;
    }

    struct SeqRequest
    {
        enum class Kind { press, pressure, release, view, length, copyStep, copyPage, copyTrack, clear, write, lockCc, speed, steps, fill, note, mute, recOn, recOff, shift, recPressure, swing };
        Kind kind = Kind::view;
        int track = 0;
        int step = 0;  // view : la page ; length : le nombre de pages
        int value = 0; // press : la velocite ; pressure : la pression
        int note = 0;  // press et write
        int extra = 0; // write : la duree, en quarts de pas
        // copyStep, copyPage : step = la source, value = la cible. copyTrack :
        // track = la source, step = la cible. clear : step = l'etendue
        // (seq::Sequencer::clearStep...), value = le rang. write : step,
        // value = la velocite, note, extra.
        // note (33.C.2) : value = la note, note = 1 si elle remplace celles du pas.
        // recOn, recOff (34.B) : step = la note jouee, value = la velocite.
        // shift (35) : step = la page, value = 1 a droite, 0 a gauche.
        // recPressure (34.A) : step = la note, value = la pression. swing (34.C) : step = le swing.
    };

    // Un SysEx entier, F0 et F7 compris. Faux : ce n'en est pas un (autre
    // message, taille, track, page ou velocite hors plage), out inchange.
    inline bool seqFromSysex(const std::uint8_t* data, int size, SeqRequest& out) noexcept
    {
        if (data == nullptr || size < 6 || data[0] != 0xf0 || data[size - 1] != 0xf7 || data[1] != sysexId)
            return false;
        for (int i = 3; i < size - 1; ++i)
            if (data[i] > 127)
                return false;
        if (data[3] >= seq::tracks)
            return false;
        const int track = data[3], step = data[4];
        if (data[2] == sysexSeqPress && size == 8 && data[5] >= 1)
            out = {SeqRequest::Kind::press, track, step, data[5], data[6]};
        else if (data[2] == sysexSeqPressure && size == 7)
            out = {SeqRequest::Kind::pressure, track, step, data[5], 0};
        else if (data[2] == sysexSeqRelease && size == 6)
            out = {SeqRequest::Kind::release, track, step, 0, 0};
        else if (data[2] == sysexSeqView && size == 6 && step < seq::maxPages)
            out = {SeqRequest::Kind::view, track, step, 0, 0};
        else if (data[2] == sysexSeqLength && size == 6 && step >= 1 && step <= seq::maxPages)
            out = {SeqRequest::Kind::length, track, step, 0, 0};
        else if (data[2] == sysexSeqCopyStep && size == 7)
            out = {SeqRequest::Kind::copyStep, track, step, data[5], 0};
        else if (data[2] == sysexSeqCopyPage && size == 7 && step < seq::maxPages && data[5] < seq::maxPages)
            out = {SeqRequest::Kind::copyPage, track, step, data[5], 0};
        else if (data[2] == sysexSeqCopyTrack && size == 6 && step < seq::tracks)
            out = {SeqRequest::Kind::copyTrack, track, step, 0, 0};
        else if (data[2] == sysexSeqClear && size == 7 && step <= seq::Sequencer::clearLocks)
            out = {SeqRequest::Kind::clear, track, step, data[5], 0};
        else if (data[2] == sysexSeqLockCc && size == 7 && track < seq::dtTracks)
            out = {SeqRequest::Kind::lockCc, track, step, data[5], 0};
        else if (data[2] == sysexSeqSpeed && size == 6 && step < seq::speeds)
            out = {SeqRequest::Kind::speed, track, step, 0, 0};
        else if (data[2] == sysexSeqMute && size == 6 && step <= 1)
            out = {SeqRequest::Kind::mute, track, step, 0, 0};
        else if (data[2] == sysexSeqFill && size == 6 && step <= 1)
            out = {SeqRequest::Kind::fill, track, step, 0, 0};
        else if (data[2] == sysexSeqNote && size == 8 && data[6] <= 1)
            out = {SeqRequest::Kind::note, track, step, data[5], data[6]};
        else if (data[2] == sysexSeqRecOn && size == 7 && data[5] >= 1)
            out = {SeqRequest::Kind::recOn, track, step, data[5], 0};
        else if (data[2] == sysexSeqRecOff && size == 6)
            out = {SeqRequest::Kind::recOff, track, step, 0, 0};
        else if (data[2] == sysexSeqRecPressure && size == 7)
            out = {SeqRequest::Kind::recPressure, track, step, data[5], 0};
        else if (data[2] == sysexSeqSwing && size == 6 && step >= seq::swingMin && step <= seq::swingMax)
            out = {SeqRequest::Kind::swing, track, step, 0, 0};
        else if (data[2] == sysexSeqShift && size == 7 && step < seq::maxPages && data[5] <= 1)
            out = {SeqRequest::Kind::shift, track, step, data[5], 0};
        else if (data[2] == sysexSeqSteps && size == 6)
            out = {SeqRequest::Kind::steps, track, step + 1, 0, 0};
        else if (data[2] == sysexSeqWrite && size == 9 && data[5] >= 1 && data[6] >= 1)
            out = {SeqRequest::Kind::write, track, step, data[5], data[7], data[6]};
        else
            return false;
        return true;
    }

    // Slice 33.F : sauvegarde par pattern. mr-brain tient le projet et recoit
    // les Program Change de la DT2 ; l'app tient le fichier des sequences.
    //   F0 7D 14 <chemin en ASCII> F7   vers l'app : fichier `<projet>.seq.json`
    //   F0 7D 15 <programme 0 a 127> F7 vers l'app : pattern en cours (0 = A01),
    //     date par mr-brain a la barre ou la DT2 change ; son entree est chargee
    //   F0 7D 16 <0 ou 1> F7            vers l'app : 0 range les sequences en
    //     place sous le pattern en cours et ecrit le fichier, 1 retire l'entree
    //   F0 7D 17 <etat> <programme, 7F sans pattern> F7 vers mr-brain : etat
    //     (seq::Store::State : 0 pas de fichier, 1 SAVED, 2 UNSAVED, 3 fichier refuse)
    inline constexpr std::uint8_t sysexSeqFile = 0x14;
    inline constexpr std::uint8_t sysexSeqPattern = 0x15;
    inline constexpr std::uint8_t sysexSeqStore = 0x16;
    inline constexpr std::uint8_t sysexSeqState = 0x17;
    inline constexpr int pathMax = 512;

    struct SeqFileRequest
    {
        enum class Kind { file, pattern, store, erase };
        Kind kind = Kind::file;
        int program = 0;  // pattern seulement
        std::string path; // file seulement : chemin absolu
    };

    // Un SysEx entier, F0 et F7 compris. Faux : ce n'en est pas un, ou chemin
    // vide, relatif, trop long, hors ASCII imprimable ; out inchange.
    inline bool seqFileFromSysex(const std::uint8_t* data, int size, SeqFileRequest& out)
    {
        if (data == nullptr || size < 5 || data[0] != 0xf0 || data[size - 1] != 0xf7 || data[1] != sysexId)
            return false;
        if (data[2] == sysexSeqPattern && size == 5 && data[3] <= 127)
        {
            out = {SeqFileRequest::Kind::pattern, data[3], {}};
            return true;
        }
        if (data[2] == sysexSeqStore && size == 5 && data[3] <= 1)
        {
            out = {data[3] == 0 ? SeqFileRequest::Kind::store : SeqFileRequest::Kind::erase, 0, {}};
            return true;
        }
        if (data[2] != sysexSeqFile || size - 4 > pathMax || data[3] != '/')
            return false;
        for (int i = 3; i < size - 1; ++i)
            if (data[i] < 0x20 || data[i] > 0x7e)
                return false;
        out = {SeqFileRequest::Kind::file, 0, std::string(reinterpret_cast<const char*>(data + 3), static_cast<std::size_t>(size - 4))};
        return true;
    }

    // Corps du SysEx, sans F0 ni F7. `program` < 0 : aucun pattern annonce.
    inline std::vector<std::uint8_t> seqStateSysex(int state, int program)
    {
        return {sysexId, sysexSeqState, static_cast<std::uint8_t>(state & 3), static_cast<std::uint8_t>(program < 0 || program > 127 ? 0x7f : program)};
    }

    // L'etat de la page affichee, de l'app vers mr-brain, quand il change :
    //   F0 7D 0B <track> <page> <longueur - 1> <lecture 0 ou 1> <pas en cours> <16 etats> F7
    // Longueur de 1 a 128 ; pas en cours de 0 a 127 dans la sequence, lu
    // seulement si lecture = 1 ; etat d'un pas : 0 au-dela de la longueur,
    // 1 vide, 2 trig. Corps du SysEx, sans F0 ni F7 ; vide sans page demandee.
    inline std::vector<std::uint8_t> seqPageSysex(const seq::PageView& view)
    {
        if (view.track < 0)
            return {};
        std::vector<std::uint8_t> body{sysexId, sysexSeqPage, static_cast<std::uint8_t>(view.track), static_cast<std::uint8_t>(view.page),
                                       static_cast<std::uint8_t>((view.length < 1 ? 1 : view.length) - 1),
                                       static_cast<std::uint8_t>(view.head >= 0 ? 1 : 0), static_cast<std::uint8_t>(view.head >= 0 ? view.head : 0)};
        body.insert(body.end(), view.steps.begin(), view.steps.end());
        return body;
    }
}
