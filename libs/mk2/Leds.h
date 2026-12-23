#pragma once

#include "mk2/Input.h"

#include <array>
#include <cstdint>

namespace mk2
{

inline constexpr std::uint8_t reportLedPads = 0x80;
inline constexpr std::uint8_t reportLedGroups = 0x81;
inline constexpr std::uint8_t reportLedButtons = 0x82;

// Longueurs des donnees, sans l'octet d'identifiant.
inline constexpr int ledPadsLen = 49;
inline constexpr int ledGroupsLen = 57;
inline constexpr int ledButtonsLen = 32;

inline constexpr int groupCount = 8; // GROUP A a H
inline constexpr std::uint8_t ledMax = 0xFF;

struct Rgb
{
    std::uint8_t r = 0, g = 0, b = 0;
    bool operator== (const Rgb&) const = default;
};

/** Ou se trouve la LED d'un bouton : dans le rapport 0x82 (boutons), dans la
    queue du rapport 0x81 (transport, RESTART a SHIFT), ou nulle part
    (MASTER_PUSH ; GROUP A a H, en couleur, passent par `LedState::groups`). */
struct ButtonLed
{
    enum class Report : std::uint8_t { none, buttons, groups };

    Report report = Report::none;
    int index = 0; // dans les donnees du rapport, identifiant non compte
};

ButtonLed buttonLed (Button button) noexcept;

/** Les trois rapports de sortie, identifiant en tete, prets a ecrire. */
struct LedReports
{
    std::array<std::uint8_t, 1 + ledPadsLen> pads {};
    std::array<std::uint8_t, 1 + ledGroupsLen> groups {};
    std::array<std::uint8_t, 1 + ledButtonsLen> buttons {};
};

/** Image complete des LED, eteinte a la construction.
    `pads` suit l'index du rapport d'entree (cf. padIndex), `buttons`
    s'indexe par Button, de 0 a ledMax. */
struct LedState
{
    std::array<Rgb, padCount> pads {};
    std::array<Rgb, groupCount> groups {};
    std::array<std::uint8_t, buttonCount> buttons {};

    std::uint8_t& button (Button b) noexcept { return buttons[(std::size_t) b]; }

    LedReports reports() const noexcept;

    bool operator== (const LedState&) const = default;
};

} // namespace mk2
