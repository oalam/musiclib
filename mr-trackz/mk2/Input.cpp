#include "mk2/Input.h"

#include <string>

namespace mk2
{

namespace
{
    constexpr std::array<std::string_view, buttonCount> names {
        "DISPLAY_1", "DISPLAY_2", "DISPLAY_3", "DISPLAY_4",
        "DISPLAY_5", "DISPLAY_6", "DISPLAY_7", "DISPLAY_8",
        "CONTROL", "STEP", "BROWSE", "SAMPLING",
        "BROWSE_LEFT", "BROWSE_RIGHT", "ALL", "AUTO_WRITE",
        "VOLUME", "SWING", "TEMPO", "MASTER_LEFT",
        "MASTER_RIGHT", "ENTER", "NOTE_REPEAT", "MASTER_PUSH",
        "GROUP_A", "GROUP_B", "GROUP_C", "GROUP_D",
        "GROUP_E", "GROUP_F", "GROUP_G", "GROUP_H",
        "RESTART", "TRANSPORT_LEFT", "TRANSPORT_RIGHT", "GRID",
        "PLAY", "REC", "ERASE", "SHIFT",
        "SCENE", "PATTERN", "PAD_MODE", "NAVIGATE",
        "DUPLICATE", "SELECT", "SOLO", "MUTE",
    };

    /** Ecart signe le plus court entre deux lectures d'un compteur qui boucle. */
    constexpr int wrapDelta (int before, int now, int span) noexcept
    {
        return ((now - before + span / 2) % span + span) % span - span / 2;
    }
}

std::string_view buttonName (Button button) noexcept
{
    const auto i = (std::size_t) button;
    return i < names.size() ? names[i] : std::string_view {};
}

int padLabel (int index)
{
    if (index < 0 || index >= padCount)
        throw ReportError ("index de pad hors bornes : " + std::to_string (index));
    return (3 - index / 4) * 4 + index % 4 + 1;
}

int padIndex (int label)
{
    if (label < 1 || label > padCount)
        throw ReportError ("numero de pad hors bornes : " + std::to_string (label));
    return (3 - (label - 1) / 4) * 4 + (label - 1) % 4;
}

InputDecoder::InputDecoder (int padThresholdToUse) noexcept : threshold (padThresholdToUse) {}

Events InputDecoder::feed (std::span<const std::uint8_t> report)
{
    Events out;
    if (report.empty())
        return out;

    if (report[0] == reportButtons)
    {
        if ((int) report.size() < buttonsReportLen)
            throw ReportError ("rapport boutons trop court : " + std::to_string (report.size()) + " octets");
        buttonsReport (report, out);
    }
    else if (report[0] == reportPads)
    {
        if ((int) report.size() < padsReportMinLen)
            throw ReportError ("rapport pads trop court : " + std::to_string (report.size()) + " octets");
        padsReport (report, out);
    }
    return out;
}

void InputDecoder::buttonsReport (std::span<const std::uint8_t> data, Events& out) noexcept
{
    std::uint64_t bits = 0;
    for (int i = 0; i < 6; ++i) // octets 1 a 6, petit-boutiste : bit n = bouton n
        bits |= (std::uint64_t) data[(std::size_t) (1 + i)] << (8 * i);

    const std::uint64_t changed = bits ^ buttons;
    for (int i = 0; i < buttonCount; ++i)
        if ((changed >> i & 1) != 0)
            out.push (Event::button ((Button) i, (bits >> i & 1) != 0));
    buttons = bits;

    std::array<int, 1 + encoderCount> values {};
    values[0] = data[8] & 0x0F;
    for (int k = 0; k < encoderCount; ++k)
    {
        const auto at = (std::size_t) (9 + 2 * k);
        values[(std::size_t) (k + 1)] = data[at] | (data[at + 1] & 0x03) << 8;
    }

    if (encodersKnown)
        for (int i = 0; i <= encoderCount; ++i)
        {
            const int before = encoders[(std::size_t) i];
            const int now = values[(std::size_t) i];
            if (before != now)
                out.push (Event::encoder (i, wrapDelta (before, now, i == 0 ? masterRange : encoderRange), now));
        }
    encoders = values;
    encodersKnown = true;
}

void InputDecoder::padsReport (std::span<const std::uint8_t> data, Events& out) noexcept
{
    for (int k = 0; k < padCount; ++k)
    {
        const int low = data[(std::size_t) (1 + 2 * k)];
        const int high = data[(std::size_t) (2 + 2 * k)];
        const auto pad = (std::size_t) (high >> 4);
        const int pressure = (high & 0x0F) << 8 | low;
        const bool pressed = pressure > threshold;

        if (pressed)
            out.push (Event::pad ((int) pad, true, pressure));
        else if (pads[pad])
            out.push (Event::pad ((int) pad, false, 0));
        pads[pad] = pressed;
    }
}

} // namespace mk2
