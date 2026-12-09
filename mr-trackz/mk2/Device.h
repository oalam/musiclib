#pragma once

#include "mk2/Display.h"
#include "mk2/Input.h"
#include "mk2/Leds.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>

namespace mk2
{

/** Aucune MK2 n'est visible en HID. */
class NotFoundError : public Error
{
public:
    using Error::Error;
};

/** La MK2 est visible mais ne s'ouvre pas (pilote NI qui la tient ?). */
class OpenError : public Error
{
public:
    using Error::Error;
};

/** Poignee HID, telle que hidapi la donne ; un faux la remplace dans les
    tests. Les trois appels rendent un nombre d'octets, negatif en cas
    d'erreur ; le premier octet est toujours l'identifiant du rapport. */
class HidHandle
{
public:
    virtual ~HidHandle() = default;

    virtual int write (std::span<const std::uint8_t> report) = 0;
    /** 0 : rien dans le delai. */
    virtual int read (std::span<std::uint8_t> out, int timeoutMs) = 0;
    /** GET_REPORT : etat courant du rapport d'entree `id`. */
    virtual int getInputReport (std::uint8_t id, std::span<std::uint8_t> out) = 0;
};

/** Acces a la MK2, memes appels sur Mac, Linux et Windows. Miroir de
    `Mk2Device` de `mk-brain/src/mk_brain/hid_mk2.py`.

    `pollButtons` : sur le Pi, la MK2 n'emet jamais le rapport 0x01 par
    interruption (constat du 2026-11-11, mk-brain/SPEC.md § Constats HID) ;
    l'etat des boutons et des encodeurs est alors demande par GET_REPORT
    apres chaque lecture, et rendu comme un rapport 0x01 quand il a change.

    Un seul fil a la fois par appel ; la lecture et l'ecriture peuvent venir
    de deux fils differents (hidapi le permet). */
class Device
{
public:
    explicit Device (std::unique_ptr<HidHandle> handle, bool pollButtons = false) noexcept;

    /** Un rapport d'entree, a donner a InputDecoder::feed ; vide si rien
        n'est arrive dans le delai. La vue tient jusqu'a la lecture suivante.
        Leve Error si la lecture est refusee (MK2 debranchee). */
    std::span<const std::uint8_t> read (int timeoutMs = 5);

    /** Leve Error si l'ecriture est refusee. */
    void write (std::span<const std::uint8_t> report);

    void send (const LedState& leds);

    /** Image entiere de 2048 octets sur l'ecran 0 (gauche) ou 1. */
    void sendFrame (int display, std::span<const std::uint8_t> frame);

private:
    bool poll();

    static constexpr int maxReport = 128;

    std::unique_ptr<HidHandle> handle;
    bool pollButtons;
    std::array<std::uint8_t, maxReport> buffer {};
    std::array<std::uint8_t, buttonsReportLen> lastButtons {};
    bool buttonsKnown = false;
    bool pending = false; // etat des boutons a rendre a la lecture suivante
};

} // namespace mk2
