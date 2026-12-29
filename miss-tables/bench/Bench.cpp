// miss-tables-bench : cout du moteur hors ligne, sans materiel audio.
// 48 kHz, blocs de 64 (1 333 microsecondes par bloc). Pour chaque facteur de
// surechantillonnage (x1, x2, x4) et chaque situation (matrices, modulation,
// filtres : « F type » = STACK FB dans un filtre), tient N notes et mesure le
// temps de calcul de chaque bloc.
//
//   miss-tables-bench [secondes par situation, 5 par defaut]
//   miss-tables-bench live : cout du releve de l'etat joue (slice 8.D) seul
//   miss-tables-bench morph [secondes] : cout d'un calcul de cycle
//     (Wavetable::morph) par niveau et par traitement, puis nombre de cycles
//     calcules par bloc dans les situations a spectre mobile (slice 27.A)
//
// Lecture : « charge » = temps de calcul / duree du bloc. Le pire bloc compte
// plus que la moyenne. Pas de seuil avant la mesure du Pi 5 (SPEC.md) : sur le
// Mac, le banc compare les variantes entre elles.

#include "engine/Synth.h"
#include "host/StatusCell.h" // libs/host/

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

namespace
{
    using namespace misstables;

    struct Case { const char* name; int cells; };

    Patch patchFor(const Case& c)
    {
        Patch p = defaultPatch();
        for (int o = 0; o < numOps; ++o)
        {
            p.params[static_cast<std::size_t>(param::ofOp(o, op::table))] = 2.0f; // scie : lecture la plus chargee en harmoniques
            p.params[static_cast<std::size_t>(param::ofOp(o, op::ratio))] = static_cast<float>(o + 1);
        }
        auto& s = p.matrices.slots[0].state;
        if (c.cells == 16) // toutes les cases actives : pire cas de la matrice
        {
            s.depth.fill(0.1f);
            s.out = {1.0f, 1.0f, 1.0f, 1.0f};
        }
        else if (c.cells == 4)
            matrixPreset("STACK FB", s);
        else if (c.cells == 3) // une case de chaque type : phase, sync, anneau
            matrixPreset("HYDRA", s);
        else if (c.cells == -8 || c.cells == -80) // STACK FB et 8 routes actives : cout de la modulation
        {
            matrixPreset("STACK FB", s);
            constexpr std::array<int, 8> dests{param::matrixPosition, param::voicePitch, param::ofOp(0, op::level),
                                               param::ofOp(1, op::level), param::ofOp(2, op::pan), param::ofOp(3, op::detune),
                                               param::ofOp(1, op::position), param::ampLevel};
            for (int r = 0; r < 8; ++r)
            {
                p.routes[static_cast<std::size_t>(r)] = {r < 4 ? source::lfo1 + r : source::env1 + r % 3, dests[static_cast<std::size_t>(r)]};
                p.params[static_cast<std::size_t>(param::ofRoute(r))] = 0.05f;
            }
        }
        else if (c.cells == -3 || c.cells == -30 || c.cells == -1) // LFO en bande audio vers hauteur, niveau, table
        {
            matrixPreset("STACK FB", s);
            constexpr std::array<int, 3> dests{param::voicePitch, param::ofOp(0, op::level), param::ofOp(1, op::position)};
            const int count = c.cells == -1 ? 1 : 3; // -1 : la seule route de hauteur
            for (int r = 0; r < count; ++r)
            {
                p.routes[static_cast<std::size_t>(r)] = {source::lfo1 + r, dests[static_cast<std::size_t>(r)]};
                p.params[static_cast<std::size_t>(param::ofRoute(r))] = 0.05f;
                p.params[static_cast<std::size_t>(param::ofLfo(r, lfo::speed))] = 25.0f + 7.0f * static_cast<float>(r);
                p.params[static_cast<std::size_t>(param::ofLfo(r, lfo::mult))] = static_cast<float>(lfo::multCount - 1); // FIX2K
            }
        }
        else if (c.cells >= 500 && c.cells < 600) // STACK FB plus la source Plaits : 500 + modele
        {
            matrixPreset("STACK FB", s);
            p.params[static_cast<std::size_t>(param::srcModel)] = static_cast<float>(c.cells - 500);
        }
        else if (c.cells == 400) // STACK FB dans le resonateur de Rings, 64 modes par voix
        {
            matrixPreset("STACK FB", s);
            p.params[static_cast<std::size_t>(param::resoType)] = static_cast<float>(reso::modal);
        }
        else if (c.cells > 400 && c.cells < 500) // STACK FB dans un autre modele de Rings : 400 + type
        {
            matrixPreset("STACK FB", s);
            p.params[static_cast<std::size_t>(param::resoType)] = static_cast<float>(c.cells - 400);
        }
        else if (c.cells >= 300) // STACK FB, les 4 operateurs entre deux cycles d'une table de 64
        {
            // 300 : melange simple ; 301 : morphing spectral, position fixe ;
            // 302 : morphing spectral, position promenee par un LFO lent.
            matrixPreset("STACK FB", s);
            for (int o = 0; o < numOps; ++o)
            {
                p.params[static_cast<std::size_t>(param::ofOp(o, op::table))] = static_cast<float>(findFactoryTable("pwm"));
                p.params[static_cast<std::size_t>(param::ofOp(o, op::position))] = 0.37f;
                p.params[static_cast<std::size_t>(param::ofOp(o, op::morph))] = c.cells == 300 ? 0.0f : 1.0f;
                if (c.cells == 303) // deux traitements spectraux modules sur une table d'un cycle
                {
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::table))] = static_cast<float>(findFactoryTable("saw"));
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::proc1Type))] = static_cast<float>(proc::stretch);
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::proc2Type))] = static_cast<float>(proc::smear);
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::proc1Amount))] = 0.3f;
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::proc2Amount))] = 0.3f;
                    p.routes[static_cast<std::size_t>(2 * o)] = {source::lfo1, param::ofOp(o, op::proc1Amount)};
                    p.routes[static_cast<std::size_t>(2 * o + 1)] = {source::lfo1, param::ofOp(o, op::proc2Amount)};
                    p.params[static_cast<std::size_t>(param::ofRoute(2 * o))] = 0.1f;
                    p.params[static_cast<std::size_t>(param::ofRoute(2 * o + 1))] = 0.1f;
                }
                if (c.cells == 304) // deux traitements par echantillon (FOLD puis RESO) sur une table d'un cycle
                {
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::table))] = static_cast<float>(findFactoryTable("saw"));
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::proc1Type))] = static_cast<float>(proc::fold);
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::proc2Type))] = static_cast<float>(proc::reso);
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::proc1Amount))] = -0.4f; // repli en sinus
                    p.params[static_cast<std::size_t>(param::ofOp(o, op::proc2Amount))] = 0.3f;
                }
                if (c.cells == 302)
                {
                    p.routes[static_cast<std::size_t>(o)] = {source::lfo1, param::ofOp(o, op::position)};
                    p.params[static_cast<std::size_t>(param::ofRoute(o))] = 0.3f;
                }
            }
        }
        else if (c.cells == -24 || c.cells == -240) // STACK FB dans un LP Fat24 et le pied / largeur (slice 24) : avant (PRE) ou apres (POST) le filtre
        {
            matrixPreset("STACK FB", s);
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::type))] = static_cast<float>(flt::fat24);
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::cutoff))] = 1200.0f;
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::res))] = 0.5f;
            p.params[static_cast<std::size_t>(param::filterBase)] = 0.3f;
            p.params[static_cast<std::size_t>(param::filterWidth)] = 0.4f;
            p.params[static_cast<std::size_t>(param::filterBw)] = c.cells == -240 ? 1.0f : 0.0f;
        }
        else if (c.cells >= 100) // STACK FB dans un filtre : 100 + type ; 200 + type : le meme, plus un SVF en serie
        {
            matrixPreset("STACK FB", s);
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::type))] = static_cast<float>(c.cells % 100);
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::cutoff))] = 1200.0f;
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::res))] = 0.5f;
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::drive))] = 0.3f;
            p.params[static_cast<std::size_t>(param::ofFilter(0, flt::env))] = 0.2f;
            if (c.cells >= 200)
            {
                p.params[static_cast<std::size_t>(param::ofFilter(1, flt::type))] = static_cast<float>(flt::svfBand);
                p.params[static_cast<std::size_t>(param::ofFilter(1, flt::cutoff))] = 300.0f;
                p.params[static_cast<std::size_t>(param::ofFilter(1, flt::morph))] = 1.0f;
            }
        }
        if (c.cells == 600) // STACK FB et un gabarit d'effets (slice 7.B) : 7 effets ; la case 5 tenait COMB2 avant la slice 26
        {
            matrixPreset("STACK FB", s);
            constexpr std::array<std::pair<efx::Type, float>, efx::cases> cases{{{efx::lofi, 0.4f}, {efx::filt, -0.3f}, {efx::kill, 0.5f},
                                                                               {efx::comb, 0.5f}, {efx::off, 0.0f}, {efx::chor, 0.8f},
                                                                               {efx::noise, 0.6f}, {efx::gain, -0.3f}}};
            for (int i = 0; i < efx::cases; ++i)
            {
                p.params[static_cast<std::size_t>(param::ofFx(i, efx::type))] = static_cast<float>(cases[static_cast<std::size_t>(i)].first);
                p.params[static_cast<std::size_t>(param::ofFx(i, efx::value))] = cases[static_cast<std::size_t>(i)].second;
            }
        }
        if (c.cells == 601) // le meme gabarit, GAIN et NOISE cedant leur case aux envois, bus en service (slice 7.C)
        {
            matrixPreset("STACK FB", s);
            constexpr std::array<std::pair<efx::Type, float>, efx::cases> cases{{{efx::lofi, 0.4f}, {efx::filt, -0.3f}, {efx::kill, 0.5f},
                                                                               {efx::comb, 0.5f}, {efx::off, 0.0f}, {efx::chor, 0.8f},
                                                                               {efx::dly, 0.5f}, {efx::rev, 0.5f}}};
            for (int i = 0; i < efx::cases; ++i)
            {
                p.params[static_cast<std::size_t>(param::ofFx(i, efx::type))] = static_cast<float>(cases[static_cast<std::size_t>(i)].first);
                p.params[static_cast<std::size_t>(param::ofFx(i, efx::value))] = cases[static_cast<std::size_t>(i)].second;
            }
            BusParams b = defaultBus();
            b[bus::delayRise] = 7.0f; // RISE en circuit : le delay le plus cher
            b[bus::reverbHpf] = 200.0f; // l'ancien coupe-bas commun : cote delay, delay.hpf plus bas
            b[bus::reverbPre] = 40.0f;  // slice 26.F : pre-delai, passe-bas de l'entree, etagere ouverte
            b[bus::reverbLpf] = 8000.0f;
            b[bus::reverbGain] = 0.5f;
            b[bus::delayPing] = 1.0f; // slice 26.E : ping-pong, filtres de boucle, largeur, echos vers la reverbe
            b[bus::delayHpf] = 200.0f;
            b[bus::delayLpf] = 6000.0f;
            b[bus::delayWidth] = 0.5f;
            b[bus::delayReverb] = 0.5f;
            p.bus = b;
        }
        if (c.cells == 602) // STACK FB et DIST seul (slice 7.F.2) : SIN FOLD, filtre apres la forme
        {
            matrixPreset("STACK FB", s);
            p.params[static_cast<std::size_t>(param::ofFx(0, efx::type))] = static_cast<float>(efx::dist);
            p.params[static_cast<std::size_t>(param::ofFx(0, efx::value))] = 0.6f;
            p.params[param::fxDistType] = static_cast<float>(fx::dist::sinFold);
            p.params[param::fxDistFilter] = static_cast<float>(efx::filterPost);
        }
        if (c.cells == 603) // STACK FB et les trois effets cales sur la clock (slice 7.D)
        {
            matrixPreset("STACK FB", s);
            constexpr std::array<std::pair<efx::Type, float>, 5> cases{{{efx::gate, 0.8f}, {efx::off, 0.0f}, {efx::drop, 0.4f},
                                                                      {efx::flng, 0.8f}, {efx::off, 0.0f}}};
            for (std::size_t i = 0; i < cases.size(); ++i)
            {
                p.params[static_cast<std::size_t>(param::ofFx(static_cast<int>(i), efx::type))] = static_cast<float>(cases[i].first);
                p.params[static_cast<std::size_t>(param::ofFx(static_cast<int>(i), efx::value))] = cases[i].second;
            }
        }
        return p;
    }

    void run(int os, const Case& c, int voices, double seconds)
    {
        Synth synth(os);
        synth.loadPatch(patchFor(c));
        if (c.cells == -30) // memes routes, calculees par bloc
            synth.setFastLfoHz(1.0e9);
        if (c.cells == -80) // LFO lents forces au calcul par echantillon (sans le seuil de 20 Hz)
            synth.setFastLfoHz(0.0);
        for (int v = 0; v < voices; ++v)
            synth.noteOn(36 + 2 * v, 0.8f);

        std::array<float, blockSize> l{};
        std::array<float, blockSize> r{};
        const int blocks = static_cast<int>(seconds * sampleRate / blockSize);
        std::vector<double> micros;
        micros.reserve(static_cast<std::size_t>(blocks));
        for (int b = 0; b < blocks; ++b)
        {
            const auto t0 = std::chrono::steady_clock::now();
            synth.process(l.data(), r.data(), blockSize);
            const auto t1 = std::chrono::steady_clock::now();
            micros.push_back(std::chrono::duration<double, std::micro>(t1 - t0).count());
        }
        const double blockMicros = 1.0e6 * blockSize / sampleRate;
        double mean = 0.0;
        for (const double m : micros)
            mean += m;
        mean /= static_cast<double>(micros.size());
        std::sort(micros.begin(), micros.end());
        const double p99 = micros[micros.size() * 99 / 100];
        const double worst = micros.back();
        std::printf("x%d  %-11s %2d voix  moyenne %7.1f us (%5.1f %%)  99 %% %7.1f us  pire %7.1f us (%5.1f %%)  par voix %5.2f %%\n",
                    os, c.name, voices, mean, 100.0 * mean / blockMicros, p99, worst, 100.0 * worst / blockMicros,
                    100.0 * mean / blockMicros / voices);
    }
}

namespace
{
    // Etat joue (slice 8.D) : ce que le fil audio ajoute a chaque bloc, le
    // releve de la derniere voix (Synth::live) et sa publication dans la case
    // sans verrou. 16 voix tenues, 8 reglages suivis.
    void runLive()
    {
        Synth synth(1);
        synth.loadPatch(patchFor({"8 routes", -8}));
        for (int v = 0; v < numVoices; ++v)
            synth.noteOn(36 + 2 * v, 0.8f);
        constexpr std::array<int, Live::cases> ids{param::matrixPosition, param::voicePitch, param::ofOp(0, op::level), param::ofOp(1, op::level),
                                                    param::ofOp(2, op::pan), param::ofOp(3, op::detune), param::ofOp(1, op::position), param::ampLevel};
        for (int k = 0; k < Live::cases; ++k)
            synth.watch(k, ids[static_cast<std::size_t>(k)]);
        std::array<float, blockSize> l{};
        std::array<float, blockSize> r{};
        for (int b = 0; b < 100; ++b)
            synth.process(l.data(), r.data(), blockSize);

        ::host::StatusCell<Live> cell;
        constexpr int rounds = 1000000;
        float sink = 0.0f;
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < rounds; ++i)
        {
            Live now;
            synth.live(now);
            cell.publish(now);
            sink += now.values[static_cast<std::size_t>(i % Live::cases)];
        }
        const auto t1 = std::chrono::steady_clock::now();
        const double nanos = std::chrono::duration<double, std::nano>(t1 - t0).count() / rounds;
        std::printf("etat joue : releve + publication %.1f ns par bloc (%.4f %% d'un bloc de 1333,3 us), %zu octets  [%g]\n",
                    nanos, 100.0 * nanos / (1.0e9 * blockSize / sampleRate), sizeof(Live), static_cast<double>(sink));
    }
}

namespace
{
    // Deux parties (slice 9) : 16 voix tenues, d'abord dans un seul patch,
    // puis 8 et 8 dans deux patchs. La seconde partie ajoute ses effets, sa
    // decimation et un second passage dans les banques de filtres.
    void runParts(double seconds)
    {
        const Case stack{"STACK FB", 4};
        const Case filtered{"Ldr24 + SVF", 200 + flt::ldr24};
        struct Split { const char* name; const Case* second; };
        const std::array<Split, 3> splits{{{"16 + 0", nullptr}, {"8 + 8 meme patch", &stack}, {"8 + 8 Ldr24 + SVF", &filtered}}};
        std::printf("miss-tables-bench parts : 16 voix, partie 1 en STACK FB, %.0f s par situation\n", seconds);
        for (const int os : {1, 2, 4})
            for (const auto& split : splits)
            {
                Synth synth(os);
                synth.loadPatch(0, patchFor(stack));
                if (split.second != nullptr)
                    synth.loadPatch(1, patchFor(*split.second));
                for (int v = 0; v < numVoices; ++v)
                    synth.noteOn(split.second != nullptr && v >= numVoices / 2 ? 1 : 0, 36 + 2 * v, 0.8f);
                std::array<float, blockSize> l{};
                std::array<float, blockSize> r{};
                const int blocks = static_cast<int>(seconds * sampleRate / blockSize);
                double total = 0.0;
                double worst = 0.0;
                for (int b = 0; b < blocks; ++b)
                {
                    const auto t0 = std::chrono::steady_clock::now();
                    synth.process(l.data(), r.data(), blockSize);
                    const auto t1 = std::chrono::steady_clock::now();
                    const double micros = std::chrono::duration<double, std::micro>(t1 - t0).count();
                    total += micros;
                    worst = std::max(worst, micros);
                }
                const double blockMicros = 1.0e6 * blockSize / sampleRate;
                const double mean = total / blocks;
                std::printf("x%d  %-18s voix %2d + %2d  moyenne %7.1f us (%5.1f %%)  pire %7.1f us (%5.1f %%)\n", os, split.name,
                            synth.activeVoices(0), synth.activeVoices(1), mean, 100.0 * mean / blockMicros, worst,
                            100.0 * worst / blockMicros);
            }
    }
}

namespace
{
    // Calcul de cycle (slice 27.A). D'abord Wavetable::morph seul, sur la
    // scie, par niveau (taille de la transformee, harmoniques gardes) et par
    // traitement ; la dose bouge a chaque passe, comme sous un LFO. Puis les
    // situations du banc ou le spectre bouge : cycles calcules par bloc
    // (Synth::morphCount) et cout de l'un d'eux, par l'ecart avec STACK FB.
    void runMorph(double seconds)
    {
        Wavetable::prepareMorph();
        const Wavetable& saw = factoryTable(findFactoryTable("saw"));
        MorphWork work;
        std::vector<float> out(Wavetable::size + 1);
        struct Chain { const char* name; int first; int second; };
        constexpr std::array<Chain, 5> chains{{{"sans", proc::off, proc::off}, {"STRETCH", proc::stretch, proc::off},
                                               {"SMEAR", proc::smear, proc::off}, {"FORMANT", proc::formant, proc::off},
                                               {"STRETCH + SMEAR", proc::stretch, proc::smear}}};
        constexpr int rounds = 2000;
        std::printf("miss-tables-bench morph : un calcul de cycle, table saw, doses a 0,3, %d passes\n", rounds);
        float sink = 0.0f;
        for (int level = 0; level <= 5; ++level)
            for (const auto& chain : chains)
            {
                MorphOptions options;
                options.stages[0] = {chain.first, 0.3f};
                options.stages[1] = {chain.second, 0.3f};
                const auto t0 = std::chrono::steady_clock::now();
                for (int i = 0; i < rounds; ++i)
                {
                    options.stages[0].amount = 0.3f + 0.0001f * static_cast<float>(i % 100);
                    saw.morph(0.0f, level, out.data(), work, options);
                    sink += out[7];
                }
                const auto t1 = std::chrono::steady_clock::now();
                std::printf("niveau %d  %4d points  %4d harmoniques  %-15s %7.2f us\n", level, Wavetable::morphSize(level),
                            Wavetable::harmonicsAt(level), chain.name, std::chrono::duration<double, std::micro>(t1 - t0).count() / rounds);
            }

        const auto measure = [seconds](int os, const Case& c, double& cyclesPerBlock) {
            Synth synth(os);
            synth.loadPatch(patchFor(c));
            for (int v = 0; v < numVoices; ++v)
                synth.noteOn(36 + 2 * v, 0.8f);
            std::array<float, blockSize> l{};
            std::array<float, blockSize> r{};
            for (int b = 0; b < 100; ++b) // attaque et premiers calculs hors de la mesure
                synth.process(l.data(), r.data(), blockSize);
            const int blocks = static_cast<int>(seconds * sampleRate / blockSize);
            const std::uint64_t before = synth.morphCount();
            const auto t0 = std::chrono::steady_clock::now();
            for (int b = 0; b < blocks; ++b)
                synth.process(l.data(), r.data(), blockSize);
            const auto t1 = std::chrono::steady_clock::now();
            cyclesPerBlock = static_cast<double>(synth.morphCount() - before) / blocks;
            return std::chrono::duration<double, std::micro>(t1 - t0).count() / blocks;
        };
        constexpr std::array<Case, 3> moving{{{"64 c. SPEC", 301}, {"SPEC balaye", 302}, {"2 trait.", 303}}};
        std::printf("cycles calcules par bloc, 16 voix, 4 operateurs (64 au plus), %.0f s par situation  [%g]\n", seconds,
                    static_cast<double>(sink));
        for (const int os : {1, 2, 4})
        {
            double none = 0.0;
            const double base = measure(os, {"STACK FB", 4}, none);
            for (const auto& c : moving)
            {
                double cycles = 0.0;
                const double mean = measure(os, c, cycles);
                std::printf("x%d  %-11s moyenne %7.1f us  STACK FB %6.1f us  cycles par bloc %5.1f  par cycle %6.2f us\n", os, c.name, mean,
                            base, cycles, cycles > 0.0 ? (mean - base) / cycles : 0.0);
            }
        }
    }
}

int main(int argc, char** argv)
{
    if (argc > 1 && std::strcmp(argv[1], "morph") == 0)
    {
        runMorph(argc > 2 ? std::atof(argv[2]) : 2.0);
        return 0;
    }
    if (argc > 1 && std::strcmp(argv[1], "parts") == 0)
    {
        runParts(argc > 2 ? std::atof(argv[2]) : 5.0);
        return 0;
    }
    if (argc > 1 && std::strcmp(argv[1], "live") == 0)
    {
        runLive();
        return 0;
    }
    const double seconds = argc > 1 ? std::atof(argv[1]) : 5.0;
    constexpr std::array<Case, 62> cases{{{"PARA", 0}, {"STACK FB", 4}, {"8 routes", -8}, {"8 r. ech.", -80}, {"LFO hauteur", -1},
                                         {"3 LFO audio", -3}, {"3 LFO bloc", -30}, {"HYDRA", 3}, {"16 cases", 16},
                                         {"F Ldr24", 100 + flt::ldr24}, {"F Fat12", 100 + flt::fat12}, {"F Fat24", 100 + flt::fat24},
                                         {"F MS20 LP", 100 + flt::ms20lp}, {"F MS20 HP", 100 + flt::ms20hp},
                                         {"F 3-Ler BP", 100 + flt::bp3ler}, {"F 3-Ler HP", 100 + flt::hp3ler},
                                         {"F SVF LBH", 100 + flt::svfBand}, {"F SVF LNH", 100 + flt::svfNotch},
                                         {"F 1 Pole", 100 + flt::lp1pole}, {"F 8 Pole", 100 + flt::lp8pole},
                                         {"F 3-Ler LP", 100 + flt::lp3ler}, {"F Ldr12", 100 + flt::ldr12},
                                         {"F Stn LP", 100 + flt::lpStn}, {"F Stn BP", 100 + flt::bpStn}, {"F Stn HP", 100 + flt::hpStn},
                                         {"F LP Gate", 100 + flt::lpGate}, {"F Vowel", 100 + flt::vowel},
                                         {"F Diode24", 100 + flt::diode24}, {"F Comb +", 100 + flt::combPos}, {"F S&H", 100 + flt::snh},
                                         {"F LP CWarp", 100 + flt::lpCWarp}, {"F LP RWarp", 100 + flt::lpRWarp},
                                         {"Ldr24 + SVF", 200 + flt::ldr24}, {"64 c. MIX", 300}, {"64 c. SPEC", 301}, {"SPEC balaye", 302}, {"2 trait.", 303}, {"FOLD + RESO", 304}, {"Resonateur", 400}, {"R. STRING", 400 + reso::string}, {"R. SYMPA", 400 + reso::sympa}, {"R. SYMPA Q", 400 + reso::sympaQ}, {"R. FM", 400 + reso::fm}, {"R. STR REV", 400 + reso::stringRev}, {"P. KICK", 500 + src::kick}, {"P. GRAIN", 500 + src::grain}, {"P. SWARM", 500 + src::swarm}, {"P. SPEECH", 500 + src::speech}, {"P. PARTICLE", 500 + src::particle}, {"P. CHORD", 500 + src::chord}, {"P. ADDITIVE", 500 + src::additive}, {"P. STRING", 500 + src::pluckedString}, {"P. MODAL", 500 + src::modal}, {"P. FM6", 500 + src::fm6a}, {"P. CHIPTUNE", 500 + src::chiptune}, {"P. STR MACH", 500 + src::stringMachine}, {"FX plein", 600}, {"FX + bus", 601}, {"FX DIST", 602}, {"FX clock", 603}, {"BW PRE", -24}, {"BW POST", -240}}};
    std::printf("miss-tables-bench : 48 kHz, blocs de 64 (1333,3 us), %.0f s par situation\n", seconds);
    for (const int os : {1, 2, 4})
    {
        for (const auto& c : cases)
            run(os, c, numVoices, seconds);
        run(os, cases[1], 1, seconds);
    }
    return 0;
}
