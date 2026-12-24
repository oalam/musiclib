#pragma once

#include "screen/Screen.h"

#include <algorithm>
#include <cmath>

namespace screen
{

/** Boite a dessin d'une vignette : une zone de `w` x `h` pixels d'un ecran, coin haut gauche
    en (`x0`, `y0`). Les coordonnees des dessins partent de ce coin ; rien ne s'ecrit hors de
    la zone, sauf le curseur (`column`), qui deborde d'une ligne en haut et en bas.

    Venue de miss-track (`engine/Mk2Icons.cpp`) pour servir aussi a miss-tables (SPEC.md de
    miss-tables, « Slice 8 »). Un projet en derive pour y ajouter ce que ses dessins lisent
    (valeurs, clock). */
struct Pen
{
    Screen& screen;
    int x0, y0;
    int w, h;

    void set (int x, int y) const noexcept
    {
        if (x >= 0 && x < w && y >= 0 && y < h)
            screen.set (x0 + x, y0 + y);
    }
    void fill (int x, int y, int width, int height) const noexcept
    {
        for (int j = 0; j < height; ++j)
            for (int i = 0; i < width; ++i)
                set (x + i, y + j);
    }
    /** Barre posee sur le bas de la zone. */
    void bar (int x, int width, float height) const noexcept
    {
        const int rows = (int) std::lround (height);
        fill (x, h - rows, width, rows);
    }
    void frame (int x, int y, int width, int height) const noexcept
    {
        fill (x, y, width, 1);
        fill (x, y + height - 1, width, 1);
        fill (x, y, 1, height);
        fill (x + width - 1, y, 1, height);
    }
    /** Inverse un pixel ; deborde d'une ligne en haut et en bas, pour le curseur. */
    void flip (int x, int y) const noexcept
    {
        if (x >= 0 && x < w && y >= -1 && y <= h)
            screen.set (x0 + x, y0 + y, ! screen.get (x0 + x, y0 + y));
    }
    /** Courbe : `f` rend la hauteur, de 0 (bas) a 1 (haut), pour x de 0 a 1. Trait continu,
        ou un pixel sur deux avec `dotted` (le neutre). */
    template <typename F>
    void curve (F f, bool dotted = false) const noexcept
    {
        int before = -1;
        for (int i = 0; i < w; ++i)
        {
            const float level = std::clamp ((float) f ((float) i / (float) (w - 1)), 0.0f, 1.0f);
            const int y = (int) std::lround ((1.0f - level) * (float) (h - 1));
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
    /** Colonne inversee : le curseur. */
    void column (int x) const noexcept
    {
        for (int y = -1; y <= h; ++y)
            flip (x, y);
    }
    /** Ligne pointillee, un pixel sur trois. */
    void dots (int y) const noexcept
    {
        for (int i = 0; i < w; i += 3)
            set (i, y);
    }
};

} // namespace screen
