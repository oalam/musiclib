#include "engine/Mk2Icons.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace misstrack::icon
{

namespace
{
    constexpr int W = width, H = height;
    constexpr float pi = 3.14159265f;

    struct Pen
    {
        Screen& screen;
        int x0, y0;
        const ParamValues& values;
        const Status& s;

        float v (int index) const noexcept { return values[(std::size_t) index]; }
        void set (int x, int y) const noexcept
        {
            if (x >= 0 && x < W && y >= 0 && y < H)
                screen.set (x0 + x, y0 + y);
        }
        void fill (int x, int y, int w, int h) const noexcept
        {
            for (int j = 0; j < h; ++j)
                for (int i = 0; i < w; ++i)
                    set (x + i, y + j);
        }
        /** Barre posee sur le bas de la zone. */
        void bar (int x, int w, float h) const noexcept
        {
            const int rows = (int) std::lround (h);
            fill (x, H - rows, w, rows);
        }
        void frame (int x, int y, int w, int h) const noexcept
        {
            fill (x, y, w, 1);
            fill (x, y + h - 1, w, 1);
            fill (x, y, 1, h);
            fill (x + w - 1, y, 1, h);
        }
        /** Inverse un pixel ; deborde d'une ligne en haut et en bas, pour le curseur. */
        void flip (int x, int y) const noexcept
        {
            if (x >= 0 && x < W && y >= -1 && y <= H)
                screen.set (x0 + x, y0 + y, ! screen.get (x0 + x, y0 + y));
        }
        /** Courbe : `f` rend la hauteur, de 0 (bas) a 1 (haut), pour x de 0 a 1. Pointillee au neutre. */
        template <typename F>
        void curve (F f, bool dotted = false) const noexcept
        {
            int before = -1;
            for (int i = 0; i < W; ++i)
            {
                const float h = std::clamp ((float) f ((float) i / (float) (W - 1)), 0.0f, 1.0f);
                const int y = (int) std::lround ((1.0f - h) * (float) (H - 1));
                if (dotted)
                {
                    if (i % 2 == 0)
                        set (i, y);
                }
                else
                {
                    const int from = before < 0 ? y : before;
                    for (int k = std::min (from, y); k <= std::max (from, y); ++k)
                        set (i, k);
                }
                before = y;
            }
        }
        void column (int x) const noexcept
        {
            for (int y = -1; y <= H; ++y)
                flip (x, y);
        }
        /** Curseur de la clock, a la part `phase` de la largeur ; rien sans tempo. */
        void cursor (double phase) const noexcept
        {
            if (clocked())
                column (std::min (W - 1, (int) (phase * W)));
        }
        void dots (int y) const noexcept
        {
            for (int i = 0; i < W; i += 3)
                set (i, y);
        }
        bool clocked() const noexcept { return s.bpm > 0.0; }
        /** Part parcourue d'une periode de `ticks` tics. */
        double phase (double ticks) const noexcept
        {
            const double p = std::fmod (s.tick, ticks) / ticks;
            return p < 0.0 ? p + 1.0 : p;
        }
        /** La meme pour le LFO et le cycle ROLL, comptes depuis leur origine (Status::motionTick). */
        double motionPhase (double ticks) const noexcept
        {
            const double p = std::fmod (s.motionTick, ticks) / ticks;
            return p < 0.0 ? p + 1.0 : p;
        }
        /** Double croche en cours dans la mesure, ou -1 sans tempo. */
        int slice() const noexcept { return clocked() ? std::min (15, (int) (phase (96.0) * 16.0)) : -1; }
    };

    void filt (const Pen& p) noexcept
    {
        const float b = p.v (param::filt);
        if (b == 0.0f)
            return p.curve ([] (float) { return 0.65f; }, true);
        const float cutoff = b < 0.0f ? 1.0f + 0.9f * b : 0.9f * b;
        const float bump = 0.15f + 0.006f * (float) p.s.menu.values[menu::resonance]; // FILT RES, en %
        p.curve ([=] (float f)
                 {
                     const float d = 9.0f * (b < 0.0f ? f - cutoff : cutoff - f);
                     return 0.65f * (1.0f / (1.0f + std::exp (1.6f * d)) + bump * std::exp (-3.0f * d * d));
                 });
    }

    void kill (const Pen& p) noexcept
    {
        // Coupe-bas raide (24 dB), sans bosse, plein sous la courbe : ce qui reste de la boucle.
        const float v = p.v (param::kill);
        if (v <= 0.0f)
            return p.curve ([] (float) { return 0.65f; }, true);
        const float cutoff = 0.8f * v;
        for (int i = 0; i < W; ++i)
        {
            const float f = (float) i / (float) (W - 1);
            p.bar (i, 1, 1.0f + 0.65f * (float) (H - 1) / (1.0f + std::exp (-28.0f * (f - cutoff))));
        }
    }

    void lofi (const Pen& p) noexcept
    {
        const float v = p.v (param::lofi);
        const float drive = 1.0f + 8.0f * std::min (v, 0.5f);
        const int steps = v > 0.5f ? (int) std::lround (16.0f - 24.0f * (v - 0.5f)) : 0; // de 16 a 4 marches
        p.curve ([=] (float x)
                 {
                     if (steps > 0)
                         x = std::floor (x * (float) steps) / (float) steps;
                     float y = std::tanh (drive * std::sin (4.0f * pi * x)) / std::tanh (drive);
                     if (steps > 0)
                     {
                         const float levels = std::max (2.0f, 0.5f * (float) steps);
                         y = std::round (y * levels) / levels;
                     }
                     return 0.5f + 0.46f * y;
                 }, v <= 0.0f);
    }

    void gate (const Pen& p) noexcept
    {
        const float v = p.v (param::gate);
        const int division = param::gateTicks[(std::size_t) param::notch (p.v (param::gate2), param::gateDivisions)];
        const int floor = (int) std::lround ((float) (H - 2) * (1.0f - v)); // niveau de la porte fermee
        for (int k = 0; k * division < 96; ++k)
        {
            const int x = k * division * W / 96;
            const int w = std::min (W, (k + 1) * division * W / 96) - x;
            p.fill (x, 0, std::max (2, (int) std::lround (w * param::gateOpen)), H); // porte ouverte
            if (v <= 0.0f)
                p.fill (x, 0, w, H);
            else
                for (int i = x; i < x + w; i += 2) // trame : ce qui passe porte fermee
                    for (int j = (i / 2) % 2; j < floor; j += 2)
                        p.set (i, H - 1 - j);
        }
        p.cursor (p.phase (96.0));
    }

    void drop (const Pen& p) noexcept
    {
        const int now = p.slice();
        for (int i = 0; i < 16; ++i)
        {
            const int x = (i % 8) * 7 + 1, y = (i / 8) * 14 + 1;
            if ((p.s.dropHoles >> i) & 1)
                p.frame (x, y, 6, 12); // trou
            else
                p.fill (x, y, 6, 12);
            if (i == now)
                for (int a = 1; a < 5; ++a)
                    for (int b = 1; b < 11; ++b)
                        p.flip (x + a, y + b);
        }
    }

    void duck (const Pen& p) noexcept
    {
        // Le reglage : un creux par temps, profond selon DUCK, qui remonte selon DUCK2 (de 60 a 600 ms,
        // a 95 %, cf. LoopFx). A droite, une barre : le gain reellement applique a l'instant.
        constexpr int meter = 4, plot = W - meter - 2;
        const float v = p.v (param::duck);
        const double backMs = param::duckFastMs * std::pow (param::duckSlowMs / param::duckFastMs, (double) p.v (param::duck2));
        const double beatMs = p.clocked() ? 60000.0 / p.s.bpm : 375.0;
        const auto tau = (float) (backMs / 3.0 / beatMs); // constante de temps, en part de temps
        int before = -1;
        for (int i = 0; i < plot; ++i)
        {
            const float beat = 4.0f * (float) i / (float) plot;
            const float h = 1.0f - 0.92f * v * std::exp (-(beat - std::floor (beat)) / tau);
            const int y = (int) std::lround ((1.0f - h) * (float) (H - 1));
            if (v <= 0.0f)
            {
                if (i % 2 == 0)
                    p.set (i, y);
            }
            else
            {
                const int from = before < 0 ? y : before;
                for (int k = std::min (from, y); k <= std::max (from, y); ++k)
                    p.set (i, k);
            }
            before = y;
        }
        if (p.clocked())
        {
            const int x = std::min (plot - 1, (int) (p.phase (96.0) * plot));
            for (int y = -1; y <= H; ++y)
                p.flip (x, y);
        }
        p.frame (W - meter, 0, meter, H);
        p.bar (W - meter, meter, (float) H * std::clamp (p.s.duckGain, 0.0f, 1.0f));
    }

    void comb (const Pen& p) noexcept
    {
        const float v = p.v (param::comb);
        const int note = param::notch (p.v (param::comb2), param::combNotes);
        const float spacing = (float) W / (4.0f + 0.25f * (float) note); // plus aigu : dents plus serrees
        for (float x = 0.5f * spacing; x < (float) W; x += spacing)
            p.bar ((int) std::lround (x) - 1, 2, 3.0f + v * (float) (H - 3));
        p.fill (0, H - 1, W, 1);
    }

    /** DLY et FRZ : le coup sec puis ses repetitions, ecartees du temps du delay. */
    void echoes (const Pen& p, bool frozen) noexcept
    {
        const float v = p.v (frozen ? param::frz : param::dly);
        const float feedback = 0.01f * (float) p.s.menu.values[menu::delayFeedback];
        const int step = std::max (4, W * menu::delayTicks[(std::size_t) p.s.menu.values[menu::delayTime]] / 96);
        p.bar (0, 3, (float) H * (frozen ? 1.0f - v : 1.0f));
        p.dots (H - 1);
        float level = v;
        for (int x = step; x < W - 2; x += step)
        {
            if ((float) H * level >= 1.0f)
                p.bar (x, 3, (float) H * level);
            if (! frozen)
                level *= feedback;
        }
        if (frozen && v >= 0.98f) // a fond : on n'entend plus que le fragment gele
            p.frame (step - 3, 0, W - step + 3, H);
    }

    void rev (const Pen& p) noexcept
    {
        const float v = p.v (param::rev);
        p.bar (0, 2, (float) H);
        p.dots (H - 1);
        for (int x = 4; x < W; x += 2)
        {
            const float h = (float) H * v * std::exp (-2.6f * (float) x / (float) W) * (0.75f + 0.25f * std::sin (2.3f * (float) x));
            if (h >= 1.0f)
                p.bar (x, 1, h);
        }
    }

    void rtrg (const Pen& p) noexcept
    {
        constexpr int h = 14;
        const float v = p.v (param::rtrg);
        const bool roll = p.s.menu.values[menu::retrigMode] == 1;
        const int rollBars = roll ? param::rollBars (v) : 0;
        const int count = roll ? 1 : SlicePlayer::retrigCountOf (v);
        if (count == 1 && rollBars == 0)
            return p.frame (0, 0, W, h); // hors circuit : la division entiere, vide
        // Une division en STEP ; en ROLL, le cycle : 1, 2, 4 puis 8 repetitions par noire, un quart chacun.
        const int groups = roll ? SlicePlayer::rollStages : 1;
        const float fall = p.v (param::rtrg2) * (float) (H - h);
        for (int group = 0; group < groups; ++group)
        {
            const int n = roll ? 1 << group : count;
            const int left = group * W / groups, span = (group + 1) * W / groups - left;
            for (int i = 0; i < n; ++i)
            {
                const int x = left + i * span / n;
                const int w = std::max (1, left + (i + 1) * span / n - x - 1);
                const int y = n > 1 ? (int) std::lround (fall * (float) i / (float) (n - 1)) : 0;
                if (i == 0 || w < 3)
                    p.fill (x, y, w, i == 0 ? h : h - 4); // la source pleine ; les repetitions trop fines, plus courtes
                else
                    p.frame (x, y, w, h);
            }
        }
        p.cursor (roll ? p.motionPhase (96.0 * rollBars)
                       : p.phase ((double) menu::retrigTicks[(std::size_t) p.s.menu.values[menu::retrigDivision]]));
    }

    void spd (const Pen& p) noexcept
    {
        if (p.v (param::spd) == 0.0f)
            return p.curve ([] (float x) { return x; }, true);
        // Position de lecture en fonction du temps : une dent par tour de la boucle.
        const auto speed = (float) SlicePlayer::speedOf (p.v (param::spd)); // de -1 (a l'envers) a 2
        float last = 0.0f;
        int before = -1;
        for (int i = 0; i < W; ++i)
        {
            float y = speed * (float) i / (float) (W - 1);
            y -= std::floor (y);
            if (speed < 0.0f && y == 0.0f)
                y = 1.0f;
            const int row = (int) std::lround ((1.0f - y) * (float) (H - 1));
            if (before >= 0 && std::abs (y - last) < 0.5f)
                for (int k = std::min (before, row); k <= std::max (before, row); ++k)
                    p.set (i, k);
            else
                p.set (i, row); // la boucle reboucle : nouvelle dent
            last = y;
            before = row;
        }
    }

    void scat (const Pen& p) noexcept
    {
        const int now = p.slice();
        for (int i = 0; i < 16; ++i)
        {
            const int source = p.s.scatSource[(std::size_t) i];
            const int x = i * W / 16, y = H - 4 - source * (H - 4) / 15;
            if ((p.s.scatFlip >> i) & 1)
                p.frame (x, y, 3, 4);     // lue a l'envers
            else if (source != i)
                p.fill (x, y, 3, 4);      // prise ailleurs
            else
                p.fill (x, y + 1, 3, 2);  // a sa place
            if (i == now)
                p.column (x + 1);
        }
    }

    void lfo (const Pen& p) noexcept
    {
        const float depth = p.v (param::lfo);
        const int wave = p.s.menu.values[menu::lfoWave];
        const int period = param::lfoTicks[(std::size_t) param::notch (p.v (param::lfo2), param::lfoRates)];
        // Plus le LFO est rapide, plus la vignette montre de periodes : de 1 (8 mesures) a 8 (1/16).
        constexpr std::array<int, param::lfoRates> cycles { 1, 1, 2, 2, 3, 4, 6, 8 };
        const double span = (double) cycles[(std::size_t) param::notch (p.v (param::lfo2), param::lfoRates)] * period;
        const double x = p.motionPhase (span);
        const double from = std::floor (p.s.motionTick / span) * span; // debut de la fenetre montree, en tics depuis l'origine : un multiple exact, sinon l'arrondi fait deborder la courbe sur la periode suivante
        auto at = [&] (double x) { return 0.5f + 0.46f * depth * param::lfoShape (wave, from + x * span, period); };
        p.dots (H / 2);
        p.curve ([&] (float x) { return at (std::min ((double) x, 0.9999)); }, depth == 0.0f);
        if (! p.clocked())
            return;
        const int cx = (int) std::lround (x * (W - 1)), cy = (int) std::lround ((1.0f - at (x)) * (float) (H - 1));
        for (int a = -2; a <= 2; ++a) // losange inverse : le point qui avance
            for (int b = -2; b <= 2; ++b)
                if (std::abs (a) + std::abs (b) < 4)
                    p.flip (cx + a, cy + b);
    }

    void gain (const Pen& p) noexcept
    {
        const float b = p.v (param::gain);
        const int mid = W / 2, reach = (int) std::lround (std::abs (b) * (float) mid);
        for (int i = 0; i < W; ++i)
        {
            const int h = 1 + i * (H - 1) / (W - 1);
            const bool lit = b > 0.0f ? (i >= mid && i < mid + reach) : (i < mid && i >= mid - reach);
            if (lit)
                p.fill (i, H - h, 1, h);
            else
                p.set (i, H - h); // le coin, en contour
        }
        for (int y = 0; y < H; y += 2) // 0 dB
            p.set (mid, y);
    }

    /** Nuage de points du souffle dans la bande de `w` colonnes a partir de `x`, haut de `h` lignes au
        bout droit : il s'epaissit de gauche a droite, comme la variation quand NOISE monte. Chaque
        forme a son grain : WHT plein, PNK moins dense, UP colle au bas, DOWN et HP au haut, BP en bande
        qui monte, CRSH en paves, DUST clairseme. Les points ne bougent pas. */
    void noiseCloud (const Pen& p, int type, int x, int w, int h) noexcept
    {
        for (int i = 0; i < w; ++i)
        {
            const float part = w > 1 ? (float) i / (float) (w - 1) : 1.0f;
            const int rows = std::max (1, (int) std::lround ((float) h * (0.15f + 0.85f * part)));
            for (int j = 0; j < rows; ++j)
            {
                const int ci = type == param::noiseCrush ? i / 3 : i, cj = type == param::noiseCrush ? j / 3 : j;
                auto hash = (unsigned) (ci * 73 + cj * 151 + ci * cj * 31 + 7) * 2654435761u;
                hash ^= hash >> 15;
                const unsigned density = type == param::noisePink ? 5u : (type == param::noiseDust ? 11u : 3u);
                if (hash % density != 0)
                    continue;
                int y = H - 1 - j; // UP, WHT, PNK, CRSH, DUST : pose sur le bas
                if (type == param::noiseDown || type == param::noiseHigh)
                    y = H - h + j; // l'aigu d'abord : accroche en haut
                else if (type == param::noiseBand)
                    y = H - 1 - (int) std::lround (part * (float) (h - 1)) + (j % 5) - 2; // une bande qui monte
                p.set (x + i, y);
            }
        }
    }

    /** NOISE : le nuage de sa forme, dessine jusqu'a la position de la variation ; pointille au-dela.
        Pour les valeurs jouees, la position est celle du moteur, retenue par NOISE TIME : le nuage
        grandit avec la montee ; un trait marque la valeur visee. */
    void noise (const Pen& p) noexcept
    {
        const float wanted = p.v (param::noise);
        const bool played = wanted == p.s.params[param::noise];
        const float position = played ? std::min (wanted, p.s.noisePos) : wanted;
        if (played && position < wanted)
            p.fill (std::min (W - 1, (int) std::lround (wanted * (float) W)), 0, 1, 4);
        const int type = param::notch (p.v (param::noise2), param::noiseTypes);
        for (int i = 0; i < W; i += 3)
            p.set (i, H - 1);
        if (position <= 0.0f)
            return;
        const int reach = std::max (2, (int) std::lround (position * (float) W));
        noiseCloud (p, type, 0, reach, std::max (2, (int) std::lround (position * (float) H)));
    }

    /** FLNG : les dents du peigne, hautes comme la quantite ; elles s'ecartent quand le retard
        raccourcit (le son monte) et se resserrent quand il rallonge, au pas du balayage joue. Sans
        tempo, le flanger est hors circuit : dents serrees, immobiles. */
    void flng (const Pen& p) noexcept
    {
        const float v = p.v (param::flng);
        const int period = param::flngTicks[(std::size_t) param::notch (p.v (param::flng2), param::flngRates)];
        const double x = p.clocked() ? param::flngSweep (p.s.motionTick, period) : 0.0;
        const float spacing = 4.0f + 10.0f * (float) x;
        for (float at = 0.5f * spacing; at < (float) W; at += spacing)
            p.bar ((int) std::lround (at), 1, 2.0f + v * (float) (H - 2));
        p.fill (0, H - 1, W, 1);
    }

    /** CHOR : les deux voix, deux ondes en quadrature dont l'ampleur suit la quantite ; elles defilent
        au pas de la modulation jouee (Status::chorPhase). A 0 : deux traits plats, pointilles. */
    void chor (const Pen& p) noexcept
    {
        const float v = p.v (param::chor);
        const float turn = p.v (param::chor) == p.s.params[param::chor] ? p.s.chorPhase : 0.0f;
        for (int voice = 0; voice < 2; ++voice)
        {
            const float center = voice == 0 ? 0.7f : 0.3f, shift = voice == 0 ? 0.0f : 0.25f;
            p.curve ([&] (float x) { return center + 0.25f * v * std::sin (2.0f * pi * (1.5f * x + turn + shift)); }, v == 0.0f);
        }
    }

    // ---- Seconds parametres : chacun son dessin, celui de ce qu'il regle.

    /** RISE : les echos, un trait par tour de la reinjection, chacun plus haut ou plus bas que le
        precedent, de la valeur reglee. Au centre : a plat, pointilles. */
    void rise (const Pen& p) noexcept
    {
        constexpr int echoes = 5;
        const int steps = param::riseSteps (p.v (param::rise));
        const int w = W / echoes;
        for (int k = 0; k < echoes; ++k)
        {
            const float h = 0.5f + 0.5f * (float) (k * steps) / (float) ((echoes - 1) * param::riseSemitones);
            const int y = (int) std::lround ((1.0f - h) * (float) (H - 2));
            if (steps != 0)
                p.fill (k * w, y, w - 2, 2);
            else
                for (int i = 0; i < w - 2; i += 2)
                    p.set (k * w + i, y);
        }
    }

    /** GRAIN : le point fige, un trait vertical, et autour de lui les grains, d'autant plus nombreux
        que la nappe prend le pas sur la boucle. A 0 : le trait seul, pointille. */
    void grain (const Pen& p) noexcept
    {
        const float v = p.v (param::grain);
        for (int y = 0; y < H; y += (v > 0.0f ? 1 : 2))
            p.set (W / 2, y);
        const int dots = (int) std::lround (v * 40.0f);
        std::uint32_t h = 0x6c8e9cf5u;
        for (int k = 0; k < dots; ++k)
        {
            h ^= h << 13;
            h ^= h >> 17;
            h ^= h << 5;
            const int reach = (int) (h % (std::uint32_t) (W / 2 - 2)), side = (h >> 8) & 1u ? 1 : -1;
            const int x = W / 2 + side * (1 + reach * reach / (W / 2 - 2)); // serres pres du point
            p.fill (x, (int) ((h >> 12) % (std::uint32_t) (H - 1)), 2, 2);
        }
    }

    /** GRAIN2, la taille : la cloche d'un grain, large comme sa duree (de 20 a 250 ms). */
    void grain2 (const Pen& p) noexcept
    {
        const float half = 0.5f * (0.12f + 0.88f * std::clamp (p.v (param::grain2), 0.0f, 1.0f));
        p.dots (H - 1);
        p.curve ([half] (float x)
                 {
                     const float d = std::abs (x - 0.5f);
                     return d >= half ? 0.0f : 0.45f + 0.45f * std::cos (pi * d / half);
                 });
    }

    /** CHOR2, la vitesse : une onde d'autant plus serree que la modulation est rapide, de 1 periode
        (0,1 Hz) a 8 (5 Hz) sur la largeur. */
    void chor2 (const Pen& p) noexcept
    {
        const float cycles = 1.0f + 7.0f * std::clamp (p.v (param::chor2), 0.0f, 1.0f);
        p.dots (H / 2);
        p.curve ([cycles] (float x) { return 0.5f + 0.42f * std::sin (2.0f * pi * cycles * x); });
    }

    /** FLNG2, la duree d'un balayage : une reglette de 6 crans, celui qui joue plein, et sous elle le
        triangle d'un aller-retour (le son monte puis redescend), avec le curseur de la clock. */
    void flng2 (const Pen& p) noexcept
    {
        const int rate = param::notch (p.v (param::flng2), param::flngRates);
        const int cell = W / param::flngRates;
        for (int t = 0; t < param::flngRates; ++t)
        {
            if (t == rate)
                p.fill (t * cell + 1, 0, cell - 2, 4);
            else
                p.frame (t * cell + 1, 0, cell - 2, 4);
        }
        p.curve ([] (float x) { return 0.75f * (float) param::flngSweep ((double) x, 1); });
        p.cursor (p.motionPhase ((double) param::flngTicks[(std::size_t) rate]));
    }

    /** NOISE2, la forme : son nuage en entier, et sous lui une reglette de 8 crans, celui qui joue plein. */
    void noise2 (const Pen& p) noexcept
    {
        const int type = param::notch (p.v (param::noise2), param::noiseTypes);
        const int cell = W / param::noiseTypes;
        for (int t = 0; t < param::noiseTypes; ++t)
        {
            if (t == type)
                p.fill (t * cell + 1, 0, cell - 2, 4);
            else
                p.frame (t * cell + 1, 0, cell - 2, 4);
        }
        noiseCloud (p, type, 0, W, H - 7);
    }

    /** GATE2, la division : un trait par ouverture de la porte, sur la grille des doubles croches. */
    void gate2 (const Pen& p) noexcept
    {
        const int division = param::gateTicks[(std::size_t) param::notch (p.v (param::gate2), param::gateDivisions)];
        for (int tick = 0; tick < 96; tick += 6)
            p.fill (tick * W / 96, H - 3, 1, 3);
        for (int tick = 0; tick < 96; tick += division)
            p.fill (tick * W / 96, 0, 2, H);
        p.cursor (p.phase (96.0));
    }

    /** DUCK2, le temps de retour : la remontee du niveau sur 600 ms, un pointille la ou elle est finie. */
    void duck2 (const Pen& p) noexcept
    {
        const double backMs = param::duckFastMs * std::pow (param::duckSlowMs / param::duckFastMs, (double) p.v (param::duck2));
        const auto back = (float) (backMs / param::duckSlowMs); // en part de la largeur
        p.curve ([=] (float x) { return 1.0f - std::exp (-3.0f * x / back); });
        const int at = std::min (W - 1, (int) std::lround (back * (float) (W - 1)));
        for (int y = 0; y < H; y += 3)
            p.set (at, y);
    }

    /** COMB2, la note : une regle de do 2 a do 5, un grand trait par octave, un repere sur la note. */
    void comb2 (const Pen& p) noexcept
    {
        const int note = param::notch (p.v (param::comb2), param::combNotes);
        for (int n = 0; n < param::combNotes; ++n)
            p.fill (n * (W - 1) / (param::combNotes - 1), n % 12 == 0 ? H - 8 : H - 2, 1, n % 12 == 0 ? 8 : 2);
        const int x = note * (W - 1) / (param::combNotes - 1);
        p.fill (x - 1, 0, 3, H - 10);
        p.fill (x - 3, 0, 7, 3);
    }

    /** LFO2, la periode : des blocs d'une periode, pleins puis vides, sur une mesure (un trait
        par temps) ou, au-dela d'une mesure, sur 8 mesures (un trait par mesure, plus haut). */
    void lfo2 (const Pen& p) noexcept
    {
        const int period = param::lfoTicks[(std::size_t) param::notch (p.v (param::lfo2), param::lfoRates)];
        const bool bars = period > 96;
        const int axis = bars ? 768 : 96, mark = bars ? 96 : 24, markH = bars ? 6 : 3, top = 2, h = H - 12;
        for (int tick = 0; tick < axis; tick += mark)
            p.fill (tick * W / axis, H - markH, 1, markH);
        for (int k = 0; k * period < axis; ++k)
        {
            const int x = k * period * W / axis;
            const int w = std::max (2, (k + 1) * period * W / axis - x);
            if (k % 2 == 0)
                p.fill (x, top, w, h);
            else if (w >= 3)
                p.frame (x, top, w, h);
        }
        p.cursor (p.phase ((double) axis));
    }

    /** RTRG2, la chute de hauteur : une marche par repetition, la derniere 2 octaves plus bas a fond. */
    void rtrg2 (const Pen& p) noexcept
    {
        const float fall = p.v (param::rtrg2);
        if (fall <= 0.0f)
            return p.curve ([] (float) { return 1.0f; }, true);
        const bool roll = p.s.menu.values[menu::retrigMode] == 1;
        const int count = roll ? 8 : std::max (2, SlicePlayer::retrigCountOf (p.v (param::rtrg)));
        for (int i = 0; i < count; ++i)
        {
            const int x = i * W / count, w = (i + 1) * W / count - x;
            const int y = (int) std::lround (fall * (float) (H - 2) * (float) i / (float) (count - 1));
            p.fill (x, y, w, 2);
            if (i + 1 < count) // contremarche
                p.fill (x + w - 1, y, 1, (int) std::lround (fall * (float) (H - 2) / (float) (count - 1)) + 2);
        }
    }

    /** SCAT2, l'envers : les 16 doubles croches, une pente montante pour une lecture a l'endroit,
        un bloc plein barre d'une pente descendante pour une lecture a l'envers. */
    void scat2 (const Pen& p) noexcept
    {
        const int now = p.slice();
        for (int i = 0; i < 16; ++i)
        {
            const int x = (i % 8) * 7 + 1, y = (i / 8) * 14 + 1;
            const bool reversed = (p.s.scatFlip >> i) & 1;
            if (reversed)
                p.fill (x, y, 6, 12);
            for (int a = 0; a < 6; ++a)
                for (int b = 0; b < 2; ++b)
                {
                    const int row = reversed ? y + 2 * a + b : y + 11 - 2 * a - b;
                    if (reversed)
                        p.flip (x + a, row);
                    else
                        p.set (x + a, row);
                }
            if (i == now)
                for (int b = 0; b < 12; ++b)
                    p.flip (x + 6, y + b);
        }
    }
}

void draw (Screen& screen, int x, int y, int index, const ParamValues& values, const Status& status) noexcept
{
    const Pen pen { screen, x, y, values, status };
    switch (index)
    {
        case param::filt: filt (pen); break;
        case param::dly: echoes (pen, false); break;
        case param::frz: echoes (pen, true); break;
        case param::rtrg: rtrg (pen); break;
        case param::spd: spd (pen); break;
        case param::kill: kill (pen); break;
        case param::lofi: lofi (pen); break;
        case param::rev: rev (pen); break;
        case param::gate: gate (pen); break;
        case param::duck: duck (pen); break;
        case param::drop: drop (pen); break;
        case param::comb: comb (pen); break;
        case param::lfo: lfo (pen); break;
        case param::scat: scat (pen); break;
        case param::gain: gain (pen); break;
        case param::noise: noise (pen); break;
        case param::noise2: noise2 (pen); break;
        case param::flng: flng (pen); break;
        case param::flng2: flng2 (pen); break;
        case param::chor: chor (pen); break;
        case param::chor2: chor2 (pen); break;
        case param::rise: rise (pen); break;
        case param::grain: grain (pen); break;
        case param::grain2: grain2 (pen); break;
        case param::gate2: gate2 (pen); break;
        case param::duck2: duck2 (pen); break;
        case param::comb2: comb2 (pen); break;
        case param::lfo2: lfo2 (pen); break;
        case param::rtrg2: rtrg2 (pen); break;
        case param::scat2: scat2 (pen); break;
        default: break;
    }
}

bool label (int index, const ParamValues& values, const Status& status, char* out, std::size_t size) noexcept
{
    const int drawn = param::principal (index) >= 0 ? param::principal (index) : index;
    const auto v = [&values] (int i) { return values[(std::size_t) i]; };
    switch (drawn)
    {
        case param::gate: return param::valueText (param::gate2, v (param::gate2), out, size);
        case param::comb: return param::valueText (param::comb2, v (param::comb2), out, size);
        case param::lfo: return param::valueText (param::lfo2, v (param::lfo2), out, size);
        case param::noise: return param::valueText (param::noise2, v (param::noise2), out, size);
        case param::flng: return param::valueText (param::flng2, v (param::flng2), out, size);
        case param::chor: return param::valueText (param::chor2, v (param::chor2), out, size);
        case param::grain: return param::valueText (param::grain2, v (param::grain2), out, size);
        case param::dly: // les demi-tons de RISE, s'il est en circuit
            return param::riseSteps (v (param::rise)) != 0 && param::valueText (param::rise, v (param::rise), out, size);
        case param::rtrg:
            if (status.menu.values[menu::retrigMode] == 1)
                return param::valueText (param::rtrg, v (param::rtrg), out, size, true);
            if (const int n = SlicePlayer::retrigCountOf (v (param::rtrg)); n > 1)
            {
                std::snprintf (out, size, "X%d", n); // la police de l'ecran n'a que des capitales
                return true;
            }
            return false;
        default: return false;
    }
}

} // namespace misstrack::icon
