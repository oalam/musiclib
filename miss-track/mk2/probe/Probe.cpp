// mk2-probe : verifie la bibliotheque mk2 sur la machine (SPEC.md, « Slice 7 », 7.B).
// Affiche chaque evenement de la MK2, allume le pad frappe selon sa pression,
// allume le bouton tenu, et pose une mire sur les deux ecrans. Ctrl-C pour
// sortir : LED et ecrans sont eteints en partant.

#include "mk2/Hidapi.h"

#include <atomic>
#include <csignal>
#include <cstdio>
#include <vector>

namespace
{
    std::atomic<bool> running { true };

    void stop (int) { running = false; }

    /** Mire : cadre, damier a gauche, bandes de 1, 2, 4 et 8 pixels ; un pave
        plein a gauche sur l'ecran 0, a droite sur l'ecran 1. */
    std::vector<std::uint8_t> pattern (int display)
    {
        std::vector<std::uint8_t> frame ((std::size_t) mk2::frameBytes, 0);
        const auto set = [&frame] (int x, int y)
        {
            frame[(std::size_t) (y * mk2::rowBytes + x / 8)] |= (std::uint8_t) (0x80 >> (x % 8));
        };

        for (int x = 0; x < mk2::displayWidth; ++x)
        {
            set (x, 0);
            set (x, mk2::displayHeight - 1);
        }
        for (int y = 0; y < mk2::displayHeight; ++y)
        {
            set (0, y);
            set (mk2::displayWidth - 1, y);
        }
        for (int y = 8; y < 32; ++y)
            for (int x = 8; x < 40; ++x)
                if ((x + y) % 2 == 0)
                    set (x, y);

        int x = 48;
        for (int w : { 1, 2, 4, 8 })
        {
            for (int n = 0; n < 3; ++n, x += 2 * w)
                for (int dx = 0; dx < w; ++dx)
                    for (int y = 8; y < 32; ++y)
                        set (x + dx, y);
            x += 6;
        }

        const int side = display == 0 ? 8 : mk2::displayWidth - 40;
        for (int y = 40; y < 56; ++y)
            for (int dx = 0; dx < 32; ++dx)
                set (side + dx, y);
        return frame;
    }

    void print (const mk2::Event& e)
    {
        switch (e.kind)
        {
            case mk2::Event::Kind::button:
            {
                const auto name = mk2::buttonName ((mk2::Button) e.index);
                std::printf ("bouton   %-16.*s %s\n", (int) name.size(), name.data(), e.pressed ? "appui" : "relache");
                break;
            }
            case mk2::Event::Kind::encoder:
                if (e.index == 0)
                    std::printf ("encodeur maitre           %+d (brut %d)\n", e.delta, e.value);
                else
                    std::printf ("encodeur %d                %+d (brut %d)\n", e.index, e.delta, e.value);
                break;
            case mk2::Event::Kind::pad:
                if (e.pressed)
                    std::printf ("pad      %2d (index %2d)    pression %d\n", mk2::padLabel (e.index), e.index, e.value);
                else
                    std::printf ("pad      %2d (index %2d)    relache\n", mk2::padLabel (e.index), e.index);
                break;
        }
    }
}

int main()
{
    std::signal (SIGINT, stop);
    std::signal (SIGTERM, stop);

    try
    {
        std::printf ("MK2 visibles : %d\n", mk2::countDevices());
        mk2::Device device = mk2::openDevice();
        std::printf ("MK2 ouverte. Mire sur les deux ecrans, pad 1 en vert. Ctrl-C pour sortir.\n");

        mk2::InputDecoder decoder;
        mk2::LedState leds;
        leds.pads[(std::size_t) mk2::padIndex (1)] = { 0, mk2::ledMax, 0 };
        device.send (leds);
        for (int display = 0; display < mk2::displayCount; ++display)
            device.sendFrame (display, pattern (display));

        while (running)
        {
            const auto events = decoder.feed (device.read (20));
            bool pressureOnly = true;
            for (const auto& e : events)
            {
                if (e.kind == mk2::Event::Kind::pad)
                {
                    auto& led = leds.pads[(std::size_t) e.index];
                    const bool wasLit = led.r != 0;
                    const auto level = (std::uint8_t) (e.pressed ? 32 + e.value * (mk2::ledMax - 32) / mk2::pressureMax : 0);
                    led = { level, level, level };
                    if (e.pressed && wasLit)
                        continue; // pression qui bouge : la LED suit, la console se tait
                }
                else if (e.kind == mk2::Event::Kind::button)
                {
                    const auto b = (mk2::Button) e.index;
                    if (b >= mk2::Button::groupA && b <= mk2::Button::groupH)
                        leds.groups[(std::size_t) (e.index - (int) mk2::Button::groupA)] =
                            e.pressed ? mk2::Rgb { mk2::ledMax, 0, mk2::ledMax } : mk2::Rgb {};
                    else
                        leds.button (b) = e.pressed ? mk2::ledMax : 0;
                }
                pressureOnly = false;
                print (e);
            }
            if (! events.empty())
            {
                device.send (leds);
                if (! pressureOnly)
                    std::fflush (stdout);
            }
        }

        device.send (mk2::LedState {});
        const std::vector<std::uint8_t> black ((std::size_t) mk2::frameBytes, 0);
        for (int display = 0; display < mk2::displayCount; ++display)
            device.sendFrame (display, black);
        std::printf ("\nLED et ecrans eteints.\n");
        return 0;
    }
    catch (const mk2::NotFoundError& e)
    {
        std::fprintf (stderr, "mk2-probe : %s\n", e.what());
        return 2;
    }
    catch (const mk2::Error& e)
    {
        std::fprintf (stderr, "mk2-probe : %s\n", e.what());
        return 1;
    }
}
