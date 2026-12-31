#include "host/TrigPages.h"

#include "engine/Icons.h"
#include "host/SequenceFile.h"

#include <algorithm>
#include <cstdio>

namespace misstables::host::trig
{
    namespace
    {
        using screen::Screen;
        namespace field = seq::field;

        constexpr int bandY = 3;
        constexpr int caseY = 18;

        // Texte centre dans la vignette, en gros s'il y tient.
        void big(Screen& s, int x, int y, const std::string& text)
        {
            const int scale = Screen::textWidth(text, 2) <= icon::width ? 2 : 1;
            s.text(x + (icon::width - Screen::textWidth(text, scale)) / 2, y + (icon::height - Screen::glyphHeight * scale) / 2, text, scale);
        }

        // Cadenas du Digitone : la case ne se regle que sur un trig tenu.
        void padlock(Screen& s, int x, int y)
        {
            const int cx = x + icon::width / 2, cy = y + icon::height / 2;
            s.frame(cx - 7, cy - 2, 14, 11);
            s.fill(cx - 4, cy - 9, 8, 1);
            s.fill(cx - 4, cy - 9, 1, 7);
            s.fill(cx + 3, cy - 9, 1, 7);
            s.fill(cx - 1, cy + 2, 2, 3);
        }

        std::string signedText(int value) { return (value > 0 ? "+" : "") + std::to_string(value); }

        void drawField(Screen& s, int x, int y, int what, const seq::TrigView& view)
        {
            const seq::Step& v = view.values;
            const bool held = view.step >= 0;
            if (!settable(what, view) && (what == field::fill || what == field::cond || what == field::micro))
            {
                padlock(s, x, y);
                return;
            }
            switch (what)
            {
                case field::note:         icon::drawNumberAt(s, x, y, held ? noteName(v.notes[0]) : std::string("KB")); break;
                case field::velocity:     icon::drawSignAt(s, x, y, icon::Sign::fader, held ? static_cast<float>(v.velocity) / 127.0f : 0.0f); break;
                case field::length:       icon::drawSignAt(s, x, y, icon::Sign::dial, static_cast<float>(seq::lengthRank(v.length)) / static_cast<float>(seq::lengthNotches - 1)); break;
                case field::retrig:       icon::drawSignAt(s, x, y, icon::Sign::toggle, v.retrig != 0 ? 1.0f : 0.0f); break;
                case field::fade:         icon::drawSignAt(s, x, y, icon::Sign::dial, static_cast<float>(v.retrigFade + 64) / 128.0f); break;
                case field::retrigLength:
                case field::rate:         icon::drawNumberAt(s, x, y, valueText(what, view)); break;
                default:                  big(s, x, y, valueText(what, view)); break;
            }
        }

        // Sous le dessin : le nom a gauche, la valeur a droite quand le dessin ne l'ecrit pas.
        void drawNames(Screen& s, int x, int y, int what, const seq::TrigView& view)
        {
            const std::string_view name = nameOf(what);
            s.text(x, y + icon::nameY, name);
            const bool drawn = what == field::prob || what == field::fill || what == field::cond || what == field::micro
                               || what == field::retrigLength || what == field::rate;
            std::string text = drawn ? std::string{} : valueText(what, view);
            if (what == field::note)
                text = view.step >= 0 && view.values.count > 1 ? "+" + std::to_string(view.values.count - 1) : std::string{};
            if (!text.empty() && Screen::textWidth(name) + 4 + Screen::textWidth(text) <= icon::width)
                s.text(x + icon::width - Screen::textWidth(text), y + icon::nameY, text);
        }

        // Texte cale a droite du bandeau ; `lit` : en video inverse.
        void tag(Screen& s, const std::string& text, bool lit)
        {
            const int w = Screen::textWidth(text);
            const int x = s.columns() - 3 - w;
            s.fill(x - 3, bandY - 2, w + 5, Screen::glyphHeight + 4, lit);
            s.text(x, bandY, text, 1, !lit);
        }

        void drawSetup(Screen& left, Screen& right, const seq::TrigView& view)
        {
            const int pages = (view.length + seq::pageSteps - 1) / seq::pageSteps;
            left.text(3, caseY + 6, "LENGTH " + std::to_string(view.length) + " STEPS / " + std::to_string(pages) + (pages > 1 ? " PAGES" : " PAGE"));
            left.text(3, caseY + 20, std::string("SPEED ") + seq::speedNames[view.speed < seq::speeds ? view.speed : seq::speedDefault]);
            // Ecran droit, encodeurs E et F, comme la figure du Digitone en mode PER TRACK
            // (la police de l'ecran n'a pas de parenthese : la lettre seule).
            const auto column = [&right](int c, std::string_view name, const std::string& value, const std::string& small, std::string_view letter)
            {
                const int x = c * icon::caseWidth;
                right.text(x + (icon::caseWidth - Screen::textWidth(name)) / 2, caseY, name);
                const int w = Screen::textWidth(value, 2) + (small.empty() ? 0 : 1 + Screen::textWidth(small));
                const int at = x + (icon::caseWidth - w) / 2;
                right.text(at, caseY + 11, value, 2);
                if (!small.empty())
                    right.text(at + Screen::textWidth(value, 2) + 1, caseY + 11 + Screen::glyphHeight, small);
                right.text(x + (icon::caseWidth - Screen::textWidth(letter)) / 2, caseY + 31, letter);
            };
            column(0, "LENGTH", std::to_string(view.length), "/" + std::to_string(pages * seq::pageSteps), "E");
            column(1, "SPEED", seq::speedNames[view.speed < seq::speeds ? view.speed : seq::speedDefault], {}, "F");
        }
    }

    int fieldAt(Page page, int encoder) noexcept
    {
        static constexpr std::array<int, 8> first{field::note, field::velocity, field::length, field::prob, -1, -1, field::fill, field::cond};
        static constexpr std::array<int, 8> second{field::retrig, field::fade, field::retrigLength, field::rate, field::micro, -1, -1, -1};
        static constexpr std::array<int, 8> setup{-1, -1, -1, -1, field::steps, field::speed, -1, -1};
        if (encoder < 0 || encoder >= 8)
            return -1;
        const auto at = static_cast<std::size_t>(encoder);
        return page == Page::trig1 ? first[at] : page == Page::trig2 ? second[at] : page == Page::setup ? setup[at] : -1;
    }

    std::string_view nameOf(int what) noexcept
    {
        static constexpr std::array<std::string_view, field::count> names{"NOTE", "VEL", "LEN", "PROB", "FILL", "COND", "RTRG", "VFAD", "LEN", "RATE", "MICR", "LENGTH", "SPEED"};
        return what >= 0 && what < field::count ? names[static_cast<std::size_t>(what)] : std::string_view{};
    }

    int stepsPer(int what) noexcept
    {
        // Une course d'environ 1024 pas pour toute la plage d'une case longue
        // (Facade::course) ; 64 par cran (Facade::notch) pour une case courte.
        static constexpr std::array<int, field::count> per{64, 8, 24, 10, 64, 16, 64, 8, 24, 64, 16, 8, 64};
        return what >= 0 && what < field::count ? per[static_cast<std::size_t>(what)] : 64;
    }

    bool settable(int what, const seq::TrigView& view) noexcept
    {
        if (what < 0 || what >= field::count || view.track < 0)
            return false;
        if (view.step >= 0 || what == field::steps || what == field::speed)
            return true;
        return what == field::length || what == field::prob || what == field::retrig || what == field::fade
            || what == field::retrigLength || what == field::rate;
    }

    std::string noteName(int note)
    {
        static constexpr std::array<const char*, 12> names{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        const int n = std::clamp(note, 0, 127);
        return names[static_cast<std::size_t>(n % 12)] + std::to_string(n / 12); // 60 = C5
    }

    std::string lengthText(float length, bool retrig)
    {
        if (retrig && length >= seq::maxLength)
            return "INF";
        char text[16];
        std::snprintf(text, sizeof text, "%.3f", static_cast<double>(length));
        std::string out = text;
        out.erase(out.find_last_not_of('0') + 1);
        if (!out.empty() && out.back() == '.')
            out.pop_back();
        return out;
    }

    std::string trackName(int track)
    {
        const int shown = seq::shownTrack(track);
        if (shown < 0)
            return {};
        if (shown >= seq::dtTracks)
            return "SYN" + std::to_string(shown - seq::dtTracks + 1);
        return (shown < 9 ? "T0" : "T") + std::to_string(shown + 1);
    }

    std::string valueText(int what, const seq::TrigView& view)
    {
        const seq::Step& v = view.values;
        const bool held = view.step >= 0;
        switch (what)
        {
            case field::note:         return held ? noteName(v.notes[0]) : std::string("KB");
            case field::velocity:     return held ? std::to_string(v.velocity) : std::string("PAD");
            case field::length:       return lengthText(v.length, false);
            case field::prob:         return std::to_string(v.prob) + "%";
            case field::fill:         return v.fill == seq::fillOn ? "ON" : v.fill == seq::fillOff ? "OFF" : "--";
            case field::cond:         return v.cond == seq::condNone ? std::string("--") : seq::condName(v.cond);
            case field::retrig:       return v.retrig != 0 ? "ON" : "OFF";
            case field::fade:         return signedText(v.retrigFade);
            case field::retrigLength: return lengthText(v.retrigLength, true);
            case field::rate:         return "1/" + std::to_string(seq::retrigDens[v.retrigRate < seq::retrigRates ? v.retrigRate : seq::retrigRateDefault]);
            case field::micro:        return signedText(v.micro);
            case field::steps:        return std::to_string(view.length);
            case field::speed:        return seq::speedNames[view.speed < seq::speeds ? view.speed : seq::speedDefault];
            default:                  return {};
        }
    }

    int Turner::notches(int encoder, int what, int steps) noexcept
    {
        if (encoder < 0 || encoder >= 8)
            return 0;
        const int per = stepsPer(what);
        int& rest = rest_[static_cast<std::size_t>(encoder)];
        rest += steps;
        const int out = rest / per; // vers zero : le reste garde son signe
        rest -= out * per;
        return out;
    }

    void draw(Screen& left, Screen& right, Page page, const seq::TrigView& view)
    {
        if (page == Page::none || view.track < 0)
            return;
        const std::string track = trackName(view.track);
        if (page == Page::setup)
        {
            left.text(3, bandY, track + " PAGE SETUP");
            tag(right, "PER TRACK", false);
            drawSetup(left, right, view);
            return;
        }
        left.text(3, bandY, track + (page == Page::trig1 ? " TRIG 1/2" : " RETRIG 2/2"));
        // Pad de pas tenu : les valeurs de ce pas ; sinon celles des prochains trigs.
        tag(right, view.step >= 0 ? "STEP " + std::to_string(view.step + 1) : std::string("NEXT TRIGS"), view.step >= 0);
        for (int e = 0; e < 8; ++e)
        {
            const int what = fieldAt(page, e);
            if (what < 0)
                continue;
            Screen& s = e < 4 ? left : right;
            const int x = (e % 4) * icon::caseWidth + (icon::caseWidth - icon::width) / 2;
            drawField(s, x, caseY, what, view);
            drawNames(s, x, caseY, what, view);
        }
    }
}
