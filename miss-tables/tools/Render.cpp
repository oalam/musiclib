// miss-tables-render : rendu hors ligne d'un patch dans un fichier WAV, pour
// ecouter le moteur avant que l'app existe (SPEC.md, critere de fin de la 1.A).
//
//   miss-tables-render <patch.json> <sortie.wav> [--os 1|2|4] [--sweep] [--acid] [--tail secondes] [--part2 <patch.json>]
//
// Joue une phrase fixe a 160 BPM : 16 croches sur une octave grave, puis un
// accord tenu. --sweep fait glisser matrix.position du premier au dernier
// emplacement utilise sur la duree du rendu. --acid joue a la place 4 mesures
// de doubles-croches avec accents et notes liees (slice 6.B). --tail ajoute
// du silence joue apres la phrase, pour entendre finir la queue du bus delay /
// reverbe (slice 7.C). --part2 charge un second patch dans la partie 2
// (slice 9) : elle rejoue la ligne de croches en canon, une croche plus tard
// et une octave plus haut, puis tient la note du haut sur l'accord. Sans
// effet avec --acid.
//
//   miss-tables-render <patch.json> <sortie.wav> --note <midi> [--dur secondes] [--vel 0..1] [--tail secondes] [--os 1|2|4]
//
// Joue une seule note a la place de la phrase (ARBITRAGES.md, slice 15.A) :
// enfoncee au premier echantillon, relachee apres --dur secondes (1 par
// defaut), puis --tail secondes de queue (0,5 par defaut). C'est le rendu des
// exemples de miss-match.
//
//   miss-tables-render --notes <liste.tsv> [--os 1|2|4]
//
// Rend un lot de notes seules (ARBITRAGES.md, slice 15.B) : une ligne par
// note, `patch<TAB>sortie.wav<TAB>note<TAB>duree<TAB>velocite<TAB>queue`. Les
// tables d'usine ne sont calculees qu'une fois (75 ms sur les 77 d'un rendu
// d'une note), puis chaque note est rendue dans un processus fils : elle part
// du meme etat qu'un lancement neuf, donc le fichier est identique a l'octet
// a celui de --note, quel que soit son rang dans le lot. Une ligne
// `sortie.wav<TAB>crete` par note sur la sortie standard ; code 1 si une note
// au moins a echoue.
//
//   miss-tables-render --migrate <patch.json>...
//
// Recrit sur place les patchs qui portent encore un ancien second dans une
// case (COMB2, CHOR2, NOISE2, DIST2, GATE2, FLNG2, LFO2 ; ARBITRAGES.md,
// slice 26.D) sous les noms de reglage de la slice 26 (fx.comb.note,
// fx.dist.type...), par la conversion de la sauvegarde (updatePatchJson).
// De meme pour l'ancien coupe-bas commun du bus, « lowcut » (slice 26.F),
// recrit en delay.hpf et reverb.hpf, et pour l'ancienne vitesse du chorus
// de la partie, fx.chor.rate (slice 26.G), recrite en chorus.speed du bus.
// Un patch sans ancien second n'est pas touche : rejouable. Un fichier
// n'est ecrit que si le patch relu a les memes reglages qu'avant.
//
//   miss-tables-render --params
//
// Ecrit sur la sortie standard la table des reglages en JSON, pour miss-match
// (slice 15.A) : chaque parametre (nom, plage, defaut, choix), les cases dont
// chaque modele de source se sert, les types de case de la matrice.

#include "engine/Source.h"
#include "engine/Synth.h"
#include "engine/TableBank.h"
#include "engine/Wavetable.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

namespace
{
    using namespace misstables;

    void put(std::ofstream& f, std::uint32_t v, int bytes)
    {
        for (int i = 0; i < bytes; ++i)
            f.put(static_cast<char>((v >> (8 * i)) & 0xffu));
    }

    bool writeWav(const std::string& path, const std::vector<float>& interleaved)
    {
        std::ofstream f(path, std::ios::binary);
        if (!f)
            return false;
        const auto bytes = static_cast<std::uint32_t>(interleaved.size() * 2);
        f.write("RIFF", 4);
        put(f, 36 + bytes, 4);
        f.write("WAVEfmt ", 8);
        put(f, 16, 4);
        put(f, 1, 2); // PCM
        put(f, 2, 2); // stereo
        put(f, static_cast<std::uint32_t>(sampleRate), 4);
        put(f, static_cast<std::uint32_t>(sampleRate) * 4, 4);
        put(f, 4, 2);
        put(f, 16, 2);
        f.write("data", 4);
        put(f, bytes, 4);
        for (const float x : interleaved)
            put(f, static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(std::clamp(x, -1.0f, 1.0f) * 32767.0f))), 2);
        return static_cast<bool>(f);
    }

    // Une note seule : enfoncee au premier echantillon, relachee au premier
    // bloc qui commence a `held` secondes ou apres, puis `tail` secondes de
    // queue. Rend la crete ; `out` recoit le son entrelace.
    float playNote(Synth& synth, int note, double held, float velocity, double tail, std::vector<float>& out)
    {
        const int release = static_cast<int>(std::lround(held * sampleRate));
        const int total = release + static_cast<int>(tail * sampleRate);
        out.clear();
        out.reserve(static_cast<std::size_t>(total) * 2);
        std::array<float, blockSize> l{};
        std::array<float, blockSize> r{};
        float peak = 0.0f;
        for (int at = 0; at < total; at += blockSize)
        {
            if (at == 0)
                synth.noteOn(note, velocity);
            else if (at >= release && at - release < blockSize)
                synth.noteOff(note);
            synth.process(l.data(), r.data(), blockSize);
            for (std::size_t i = 0; i < blockSize; ++i)
            {
                out.push_back(l[i]);
                out.push_back(r[i]);
                peak = std::max({peak, std::abs(l[i]), std::abs(r[i])});
            }
        }
        return peak;
    }

    // Charge le patch, joue la note, ecrit le fichier. Rend la crete, ou une
    // valeur negative apres avoir dit l'erreur.
    float renderNote(const std::string& patchPath, const std::string& wavPath, int os, int note, double held, float velocity, double tail)
    {
        Synth synth(os);
        synth.setTempo(160.0);
        try
        {
            synth.loadPatch(loadPatchFile(patchPath));
        }
        catch (const PatchError& e)
        {
            std::fprintf(stderr, "%s\n", e.what());
            return -1.0f;
        }
        std::vector<float> out;
        const float peak = playNote(synth, note, held, velocity, tail, out);
        if (!writeWav(wavPath, out))
        {
            std::fprintf(stderr, "ecriture impossible : %s\n", wavPath.c_str());
            return -1.0f;
        }
        return peak;
    }

    // --notes : un lot de notes seules, pour le jeu d'exemples de miss-match
    // (slice 15.B). Seuls les calculs sans etat sont faits avant les fils
    // (tables d'usine, tables du morphing) : un fils part donc de l'etat d'un
    // lancement neuf, bruits des machines compris.
    int renderNotes(const char* listPath, int os)
    {
        std::ifstream list(listPath);
        if (!list)
        {
            std::fprintf(stderr, "liste illisible : %s\n", listPath);
            return 1;
        }
        Wavetable::prepareMorph();
        tableBank();
        int failed = 0;
        std::string line;
        for (int row = 1; std::getline(list, line); ++row)
        {
            if (line.empty())
                continue;
            std::vector<std::string> cells;
            std::istringstream fields(line);
            for (std::string cell; std::getline(fields, cell, '\t');)
                cells.push_back(cell);
            if (cells.size() != 6)
            {
                std::fprintf(stderr, "%s, ligne %d : 6 champs attendus, %zu lus\n", listPath, row, cells.size());
                ++failed;
                continue;
            }
            const int note = std::clamp(std::atoi(cells[2].c_str()), 0, 127);
            const double held = std::clamp(std::atof(cells[3].c_str()), 0.0, 60.0);
            const float velocity = std::clamp(static_cast<float>(std::atof(cells[4].c_str())), 0.0f, 1.0f);
            const double tail = std::clamp(std::atof(cells[5].c_str()), 0.0, 60.0);
            std::fflush(stdout);
            std::fflush(stderr);
            const pid_t child = fork();
            if (child < 0)
            {
                std::fprintf(stderr, "processus fils impossible, ligne %d\n", row);
                return 1;
            }
            if (child == 0)
            {
                const float peak = renderNote(cells[0], cells[1], os, note, held, velocity, tail);
                if (peak >= 0.0f)
                    std::printf("%s\t%.6f\n", cells[1].c_str(), static_cast<double>(peak));
                std::fflush(stdout);
                std::fflush(stderr);
                _exit(peak >= 0.0f ? 0 : 1);
            }
            int status = 0;
            if (waitpid(child, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
                ++failed;
        }
        return failed == 0 ? 0 : 1;
    }

    // Texte JSON d'un nom : guillemets et barres obliques inverses proteges.
    std::string jsonText(std::string_view text)
    {
        std::string out = "\"";
        for (const char c : text)
        {
            if (c == '"' || c == '\\')
                out += '\\';
            out += c;
        }
        return out + "\"";
    }

    // --params : la table des reglages, pour miss-match (slice 15.A).
    void printParams()
    {
        std::printf("{\n  \"sampleRate\": %d,\n  \"params\": [\n", static_cast<int>(sampleRate));
        const auto& table = paramTable();
        for (std::size_t i = 0; i < table.size(); ++i)
        {
            const ParamInfo& p = table[i];
            std::printf("    {\"name\": %s, \"min\": %.9g, \"max\": %.9g, \"def\": %.9g, \"continuous\": %s, \"octaves\": %s, \"values\": [",
                        jsonText(p.name).c_str(), static_cast<double>(p.min), static_cast<double>(p.max), static_cast<double>(p.def),
                        p.continuous ? "true" : "false", p.octaves ? "true" : "false");
            for (std::size_t v = 0; v < p.values.size(); ++v)
                std::printf("%s%s", v == 0 ? "" : ", ", jsonText(p.values[v]).c_str());
            std::printf("]}%s\n", i + 1 < table.size() ? "," : "");
        }
        // Les cases dont chaque modele de source se sert : celles qu'une
        // machine declare, celles qu'un modele de Plaits libelle.
        std::printf("  ],\n  \"sources\": [\n");
        const auto& sources = sourceTable();
        for (std::size_t m = 0; m < sources.size(); ++m)
        {
            const BlockInfo& info = sources[m].info;
            std::printf("    {\"name\": %s, \"machine\": %s, \"cases\": [", jsonText(info.name).c_str(), info.machine() ? "true" : "false");
            bool first = true;
            for (int c = 0; c < numSourceCases; ++c)
            {
                const CaseInfo* declared = caseAt(info, c);
                const bool labelled = !info.machine() && static_cast<std::size_t>(c) < info.labels.size()
                                      && !info.labels[static_cast<std::size_t>(c)].empty();
                if (declared == nullptr && !labelled)
                    continue;
                std::printf("%s\n      {\"index\": %d, \"name\": %s, \"def\": %.9g, \"steps\": %d, \"shownMin\": %.9g, \"shownMax\": %.9g}",
                            first ? "" : ",", c, jsonText("source." + srccase::name(&info, c)).c_str(),
                            static_cast<double>(srccase::def(&info, c)), declared != nullptr ? declared->steps : 0,
                            declared != nullptr ? static_cast<double>(declared->shownMin) : 0.0,
                            declared != nullptr ? static_cast<double>(declared->shownMax) : 1.0);
                first = false;
            }
            std::printf("%s]}%s\n", first ? "" : "\n    ", m + 1 < sources.size() ? "," : "");
        }
        std::printf("  ],\n  \"cellTypes\": [\"phase\", \"sync\", \"ring\"],\n  \"operators\": %d\n}\n", numOps);
    }
}

namespace
{
    // --migrate : un fichier ; 1 : recrit, 0 : rien a faire, -1 : echec.
    int migrate(const std::filesystem::path& path)
    {
        std::ifstream in(path);
        std::ostringstream buffer;
        buffer << in.rdbuf();
        const std::string text = buffer.str();
        bool legacy = false;
        // « lowcut » : l'ancien coupe-bas commun du bus (slice 26.F).
        for (const char* second : {"\"COMB2\"", "\"CHOR2\"", "\"NOISE2\"", "\"DIST2\"", "\"GATE2\"", "\"FLNG2\"", "\"LFO2\"", "\"lowcut\"", "\"fx.chor.rate\""})
            legacy = legacy || text.find(second) != std::string::npos;
        if (!in || !legacy)
            return in ? 0 : -1;
        try
        {
            const auto tables = misstables::tableFolderOf(path);
            const misstables::Patch before = misstables::parsePatch(text, tables);
            const std::string out = misstables::updatePatchJson(text, before, tables);
            const misstables::Patch after = misstables::parsePatch(out, tables);
            bool same = after.params == before.params && after.bus == before.bus;
            for (std::size_t r = 0; same && r < before.routes.size(); ++r)
                same = after.routes[r].source == before.routes[r].source
                       && (before.routes[r].source == misstables::source::none || after.routes[r].dest == before.routes[r].dest);
            if (!same)
            {
                std::fprintf(stderr, "%s : le patch relu differe, fichier laisse tel quel\n", path.string().c_str());
                return -1;
            }
            std::ofstream(path) << out;
            return 1;
        }
        catch (const std::exception& e)
        {
            std::fprintf(stderr, "%s : %s\n", path.string().c_str(), e.what());
            return -1;
        }
    }
}

int main(int argc, char** argv)
{
    if (argc >= 3 && std::strcmp(argv[1], "--migrate") == 0)
    {
        int written = 0, failed = 0;
        for (int i = 2; i < argc; ++i)
        {
            const int done = migrate(argv[i]);
            written += done > 0 ? 1 : 0;
            failed += done < 0 ? 1 : 0;
            if (done > 0)
                std::printf("%s\n", argv[i]);
        }
        std::printf("%d patchs recrits sur %d, %d echecs\n", written, argc - 2, failed);
        return failed == 0 ? 0 : 1;
    }
    if (argc == 2 && std::strcmp(argv[1], "--params") == 0)
    {
        printParams();
        return 0;
    }
    if (argc >= 3 && std::strcmp(argv[1], "--notes") == 0)
    {
        int factor = 1;
        for (int i = 3; i + 1 < argc; ++i)
            if (std::strcmp(argv[i], "--os") == 0)
                factor = std::atoi(argv[++i]);
        return renderNotes(argv[2], factor);
    }
    if (argc < 3)
    {
        std::fprintf(stderr, "usage : miss-tables-render <patch.json> <sortie.wav> [--os 1|2|4] [--sweep] [--acid] [--tail secondes] [--part2 <patch.json>]\n"
                             "        miss-tables-render <patch.json> <sortie.wav> --note <midi> [--dur secondes] [--vel 0..1] [--tail secondes] [--os 1|2|4]\n"
                             "        miss-tables-render --notes <liste.tsv> [--os 1|2|4]\n"
                             "        miss-tables-render --migrate <patch.json>...\n"
                             "        miss-tables-render --params\n");
        return 2;
    }
    int os = 1;
    bool sweep = false;
    bool acid = false;
    double tail = -1.0; // non donne : 0 pour la phrase, 0,5 s pour une note seule
    int single = -1;    // --note : la note jouee seule
    double held = 1.0;
    float velocity = 0.9f;
    const char* second = nullptr;
    for (int i = 3; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--acid") == 0)
            acid = true;
        else if (std::strcmp(argv[i], "--sweep") == 0)
            sweep = true;
        else if (std::strcmp(argv[i], "--os") == 0 && i + 1 < argc)
            os = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--part2") == 0 && i + 1 < argc)
            second = argv[++i];
        else if (std::strcmp(argv[i], "--tail") == 0 && i + 1 < argc)
            tail = std::clamp(std::atof(argv[++i]), 0.0, 60.0);
        else if (std::strcmp(argv[i], "--note") == 0 && i + 1 < argc)
            single = std::clamp(std::atoi(argv[++i]), 0, 127);
        else if (std::strcmp(argv[i], "--dur") == 0 && i + 1 < argc)
            held = std::clamp(std::atof(argv[++i]), 0.0, 60.0);
        else if (std::strcmp(argv[i], "--vel") == 0 && i + 1 < argc)
            velocity = std::clamp(static_cast<float>(std::atof(argv[++i])), 0.0f, 1.0f);
    }
    if (tail < 0.0)
        tail = single >= 0 ? 0.5 : 0.0;

    Synth synth(os);
    synth.setTempo(160.0); // la phrase est a 160 BPM : les LFO cales la suivent
    int slots = 1;
    try
    {
        const Patch patch = loadPatchFile(argv[1]);
        slots = std::max(1, patch.matrices.usedCount());
        synth.loadPatch(patch);
        if (second != nullptr)
            synth.loadPatch(1, loadPatchFile(second));
    }
    catch (const PatchError& e)
    {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }

    // 160 BPM : une croche = 48 000 * 60 / 160 / 2 = 9 000 echantillons.
    constexpr int eighth = 9000;
    constexpr std::array<int, 8> line{33, 33, 45, 33, 36, 33, 40, 31};
    constexpr std::array<int, 4> chord{45, 52, 57, 60};
    // --acid : 4 mesures de doubles-croches (4 500 echantillons), avec notes
    // accentuees (velocite 1 contre 0,6) et notes liees a la suivante.
    struct Step { int note; bool accent; bool slide; };
    constexpr int sixteenth = eighth / 2;
    constexpr std::array<Step, 16> acidLine{{{33, true, false},  {33, false, false}, {45, false, true},  {33, false, false},
                                             {36, true, true},   {33, false, false}, {33, false, false}, {40, false, true},
                                             {45, true, false},  {33, false, false}, {31, false, true},  {33, true, false},
                                             {33, false, false}, {48, false, true},  {45, false, true},  {33, false, false}}};
    const int phrase = acid ? 64 * sixteenth : 16 * eighth;
    // --note : la note tient `release` echantillons, puis la queue.
    const int release = static_cast<int>(std::lround(held * sampleRate));
    const int total = single >= 0 ? release + static_cast<int>(tail * sampleRate)
                                  : phrase + (acid ? 1 : 4) * static_cast<int>(sampleRate) + static_cast<int>(tail * sampleRate);

    std::vector<float> out;
    out.reserve(static_cast<std::size_t>(total) * 2);
    std::array<float, blockSize> l{};
    std::array<float, blockSize> r{};
    float peak = 0.0f;
    for (int at = 0; at < total; at += blockSize)
    {
        // Evenements cales au bloc : suffisant pour une ecoute.
        const int step = at / eighth;
        const int inStep = at % eighth;
        if (single >= 0)
        {
            // Relachee au premier bloc qui commence a `release` ou apres.
            if (at == 0)
                synth.noteOn(single, velocity);
            else if (at >= release && at - release < blockSize)
                synth.noteOff(single);
        }
        else if (acid)
        {
            // Une note liee est relachee apres le depart de la suivante.
            const int s = at / sixteenth;
            const int in = at % sixteenth;
            const auto& now = acidLine[static_cast<std::size_t>(s % 16)];
            const auto& before = acidLine[static_cast<std::size_t>((s + 15) % 16)];
            if (at < phrase && in < blockSize)
                synth.noteOn(now.note, now.accent ? 1.0f : 0.6f);
            if (s > 0 && s <= 64 && before.slide && before.note != now.note && in >= sixteenth / 4 && in < sixteenth / 4 + blockSize)
                synth.noteOff(before.note);
            if (at < phrase && !now.slide && in >= sixteenth / 2 && in < sixteenth / 2 + blockSize)
                synth.noteOff(now.note);
        }
        else if (at < phrase)
        {
            const int note = line[static_cast<std::size_t>(step % 8)];
            if (inStep < blockSize)
                synth.noteOn(note, 0.9f);
            else if (inStep >= eighth * 3 / 4 && inStep < eighth * 3 / 4 + blockSize)
                synth.noteOff(note);
        }
        else if (at - phrase < blockSize)
            for (const int note : chord)
                synth.noteOn(note, 0.7f);
        // Partie 2 : la meme ligne, une croche plus tard et une octave plus
        // haut ; sa derniere note tombe sur l'accord et tient avec lui.
        if (single >= 0)
        {
        }
        else if (second != nullptr && !acid && at >= eighth && at < phrase + eighth)
        {
            const int late = at - eighth;
            const int note = line[static_cast<std::size_t>((late / eighth) % 8)] + 12;
            const bool last = late / eighth == 15;
            if (late % eighth < blockSize)
                synth.noteOn(1, note, 0.8f);
            else if (!last && late % eighth >= eighth * 3 / 4 && late % eighth < eighth * 3 / 4 + blockSize)
                synth.noteOff(1, note);
        }
        else if (at - phrase >= 2 * static_cast<int>(sampleRate) && at - phrase < 2 * static_cast<int>(sampleRate) + blockSize)
            synth.allNotesOff();

        if (sweep)
            synth.setParam(param::matrixPosition,
                           1.0f + static_cast<float>(slots - 1) * static_cast<float>(at) / static_cast<float>(total));
        synth.process(l.data(), r.data(), blockSize);
        for (std::size_t i = 0; i < blockSize; ++i)
        {
            out.push_back(l[i]);
            out.push_back(r[i]);
            peak = std::max({peak, std::abs(l[i]), std::abs(r[i])});
        }
    }
    if (!writeWav(argv[2], out))
    {
        std::fprintf(stderr, "ecriture impossible : %s\n", argv[2]);
        return 1;
    }
    std::printf("%s : %.1f s, surechantillonnage x%d, crete %.3f (%.1f dBFS)\n", argv[2],
                static_cast<double>(total) / sampleRate, synth.oversampling(), static_cast<double>(peak),
                20.0 * std::log10(std::max(static_cast<double>(peak), 1.0e-9)));
    return 0;
}
