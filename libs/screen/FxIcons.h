#pragma once

#include "fx/Comb.h"
#include "fx/Noise.h"
#include "screen/Pen.h"

#include <algorithm>
#include <cmath>

// Vignettes des effets communs a miss-track et a miss-tables (SPEC.md de
// miss-tables, « 8.E : lots 2 et 3 ») : FILT, KILL, LOFI, COMB, CHOR, NOISE,
// GAIN, DLY, REV et leurs seconds. Venues de miss-track
// (`engine/Mk2Icons.cpp`) ; chaque dessin recoit ses valeurs en arguments, et
// remplit la zone de la boite a dessin (`p.w` x `p.h`). Un bit par pixel :
// pointille ou cadre vide au neutre.
namespace screen::fxicon
{
    inline constexpr float pi = 3.14159265f;

    /** FILT : passe-bas (valeur negative) ou passe-haut (positive), bosse selon la resonance, en %. */
    inline void filt (const Pen& p, float b, float resonancePercent) noexcept
    {
        if (b == 0.0f)
            return p.curve ([] (float) { return 0.65f; }, true);
        const float cutoff = b < 0.0f ? 1.0f + 0.9f * b : 0.9f * b;
        const float bump = 0.15f + 0.006f * resonancePercent;
        p.curve ([=] (float f)
                 {
                     const float d = 9.0f * (b < 0.0f ? f - cutoff : cutoff - f);
                     return 0.65f * (1.0f / (1.0f + std::exp (1.6f * d)) + bump * std::exp (-3.0f * d * d));
                 });
    }

    /** KILL : coupe-bas raide (24 dB), sans bosse, plein sous la courbe : ce qui reste du son. */
    inline void kill (const Pen& p, float v) noexcept
    {
        if (v <= 0.0f)
            return p.curve ([] (float) { return 0.65f; }, true);
        const float cutoff = 0.8f * v;
        for (int i = 0; i < p.w; ++i)
        {
            const float f = (float) i / (float) (p.w - 1);
            p.bar (i, 1, 1.0f + 0.65f * (float) (p.h - 1) / (1.0f + std::exp (-28.0f * (f - cutoff))));
        }
    }

    /** LOFI : une onde qui sature, puis se met en marches. */
    inline void lofi (const Pen& p, float v) noexcept
    {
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

    /** COMB : les dents du peigne, hautes comme la quantite, plus serrees quand la note monte. */
    inline void comb (const Pen& p, float v, int note) noexcept
    {
        const float spacing = (float) p.w / (4.0f + 0.25f * (float) note);
        for (float x = 0.5f * spacing; x < (float) p.w; x += spacing)
            p.bar ((int) std::lround (x) - 1, 2, 3.0f + v * (float) (p.h - 3));
        p.fill (0, p.h - 1, p.w, 1);
    }

    /** COMB2, la note : une reglette de do 2 a do 5, un trait haut par octave, et le repere de la note. */
    inline void comb2 (const Pen& p, int note) noexcept
    {
        constexpr int notes = ::fx::comb::notes;
        for (int n = 0; n < notes; ++n)
            p.fill (n * (p.w - 1) / (notes - 1), n % 12 == 0 ? p.h - 8 : p.h - 2, 1, n % 12 == 0 ? 8 : 2);
        const int x = note * (p.w - 1) / (notes - 1);
        p.fill (x - 1, 0, 3, p.h - 10);
        p.fill (x - 3, 0, 7, 3);
    }

    /** DLY et FRZ : le coup sec puis ses repetitions, ecartees de `step` colonnes (le temps du
        delay) ; chaque repetition baisse de `feedback`, sauf gelee. */
    inline void echoes (const Pen& p, float v, float feedback, int step, bool frozen) noexcept
    {
        p.bar (0, 3, (float) p.h * (frozen ? 1.0f - v : 1.0f));
        p.dots (p.h - 1);
        float level = v;
        for (int x = step; x < p.w - 2; x += step)
        {
            if ((float) p.h * level >= 1.0f)
                p.bar (x, 3, (float) p.h * level);
            if (! frozen)
                level *= feedback;
        }
        if (frozen && v >= 0.98f) // a fond : on n'entend plus que le fragment gele
            p.frame (step - 3, 0, p.w - step + 3, p.h);
    }

    /** REV : le coup sec et sa queue qui s'eteint. */
    inline void rev (const Pen& p, float v) noexcept
    {
        p.bar (0, 2, (float) p.h);
        p.dots (p.h - 1);
        for (int x = 4; x < p.w; x += 2)
        {
            const float h = (float) p.h * v * std::exp (-2.6f * (float) x / (float) p.w) * (0.75f + 0.25f * std::sin (2.3f * (float) x));
            if (h >= 1.0f)
                p.bar (x, 1, h);
        }
    }

    /** GAIN : un coin qui se remplit depuis le milieu (0 dB), vers la droite en plus, la gauche en moins. */
    inline void gain (const Pen& p, float b) noexcept
    {
        const int mid = p.w / 2, reach = (int) std::lround (std::abs (b) * (float) mid);
        for (int i = 0; i < p.w; ++i)
        {
            const int h = 1 + i * (p.h - 1) / (p.w - 1);
            const bool lit = b > 0.0f ? (i >= mid && i < mid + reach) : (i < mid && i >= mid - reach);
            if (lit)
                p.fill (i, p.h - h, 1, h);
            else
                p.set (i, p.h - h); // le coin, en contour
        }
        for (int y = 0; y < p.h; y += 2) // 0 dB
            p.set (mid, y);
    }

    /** Nuage de points du souffle dans la bande de `w` colonnes a partir de `x`, haut de `h` lignes au
        bout droit : il s'epaissit de gauche a droite. Chaque forme (`fx::noise::Type`) a son grain :
        WHT plein, PNK moins dense, UP colle au bas, DOWN et HP au haut, BP en bande qui monte, CRSH en
        paves, DUST clairseme. Les points ne bougent pas. */
    inline void noiseCloud (const Pen& p, int type, int x, int w, int h) noexcept
    {
        namespace n = ::fx::noise;
        for (int i = 0; i < w; ++i)
        {
            const float part = w > 1 ? (float) i / (float) (w - 1) : 1.0f;
            const int rows = std::max (1, (int) std::lround ((float) h * (0.15f + 0.85f * part)));
            for (int j = 0; j < rows; ++j)
            {
                const int ci = type == n::crush ? i / 3 : i, cj = type == n::crush ? j / 3 : j;
                auto hash = (unsigned) (ci * 73 + cj * 151 + ci * cj * 31 + 7) * 2654435761u;
                hash ^= hash >> 15;
                const unsigned density = type == n::pink ? 5u : (type == n::dust ? 11u : 3u);
                if (hash % density != 0)
                    continue;
                int y = p.h - 1 - j; // UP, WHT, PNK, CRSH, DUST : pose sur le bas
                if (type == n::down || type == n::high)
                    y = p.h - h + j; // l'aigu d'abord : accroche en haut
                else if (type == n::band)
                    y = p.h - 1 - (int) std::lround (part * (float) (h - 1)) + (j % 5) - 2; // une bande qui monte
                p.set (x + i, y);
            }
        }
    }

    /** NOISE : le nuage de sa forme, dessine jusqu'a `position` (de 0 a 1) ; pointille au-dela.
        `target` de 0 a 1 : un trait marque la valeur visee, que la montee n'a pas encore atteinte ;
        negatif : pas de trait. */
    inline void noise (const Pen& p, float position, int type, float target = -1.0f) noexcept
    {
        if (target >= 0.0f)
            p.fill (std::min (p.w - 1, (int) std::lround (target * (float) p.w)), 0, 1, 4);
        for (int i = 0; i < p.w; i += 3)
            p.set (i, p.h - 1);
        if (position <= 0.0f)
            return;
        const int reach = std::max (2, (int) std::lround (position * (float) p.w));
        noiseCloud (p, type, 0, reach, std::max (2, (int) std::lround (position * (float) p.h)));
    }

    /** NOISE2, la forme : une reglette d'une case par forme, celle qui joue pleine, et son nuage dessous. */
    inline void noise2 (const Pen& p, int type) noexcept
    {
        constexpr int types = ::fx::noise::types;
        const int cell = p.w / types;
        for (int t = 0; t < types; ++t)
        {
            if (t == type)
                p.fill (t * cell + 1, 0, cell - 2, 4);
            else
                p.frame (t * cell + 1, 0, cell - 2, 4);
        }
        noiseCloud (p, type, 0, p.w, p.h - 7);
    }

    /** CHOR : les deux voix, deux ondes en quadrature dont l'ampleur suit la quantite ; elles
        defilent de `turn` (en cycles). A 0 : deux traits plats, pointilles. */
    inline void chor (const Pen& p, float v, float turn) noexcept
    {
        for (int voice = 0; voice < 2; ++voice)
        {
            const float center = voice == 0 ? 0.7f : 0.3f, shift = voice == 0 ? 0.0f : 0.25f;
            p.curve ([&] (float x) { return center + 0.25f * v * std::sin (2.0f * pi * (1.5f * x + turn + shift)); }, v == 0.0f);
        }
    }

    /** CHOR2, la vitesse : une onde de 1 a 8 cycles sur la largeur. */
    inline void chor2 (const Pen& p, float value) noexcept
    {
        const float cycles = 1.0f + 7.0f * std::clamp (value, 0.0f, 1.0f);
        p.dots (p.h / 2);
        p.curve ([cycles] (float x) { return 0.5f + 0.42f * std::sin (2.0f * pi * cycles * x); });
    }
}
