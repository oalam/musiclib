#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string_view>

/** Bibliotheque `mk2` : la Maschine MK2 lue et pilotee en HID, sans mr-brain
    (SPEC.md, « Slice 7 »). Etage pur : aucun acces au peripherique ici, tout
    se teste sur des rapports d'exemple.

    Source de verite du protocole : `mr-brain/src/mr_brain/hid_mk2.py`,
    verifie sur la machine. Les tests reprennent les memes rapports que
    `mr-brain/tests/test_hid_mk2.py`. */
namespace mk2
{

inline constexpr std::uint16_t vendorId = 0x17CC;
inline constexpr std::uint16_t productId = 0x1140;

inline constexpr std::uint8_t reportButtons = 0x01;
inline constexpr std::uint8_t reportPads = 0x20;

inline constexpr int buttonsReportLen = 25; // identifiant compris
inline constexpr int padsReportLen = 65;
inline constexpr int padsReportMinLen = 1 + 2 * 16; // ce que le decodage lit

inline constexpr int padCount = 16;
inline constexpr int encoderCount = 8;     // sous les ecrans ; le maitre est a part
inline constexpr int encoderRange = 1024;  // 10 bits
inline constexpr int masterRange = 16;     // 4 bits
inline constexpr int padThreshold = 200;   // sur 4095, valeur de cabl
inline constexpr int pressureMax = 4095;

/** Erreur liee a la Maschine MK2. */
class Error : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

/** Rapport HID inattendu (longueur, index hors bornes). */
class ReportError : public Error
{
public:
    using Error::Error;
};

/** Boutons, dans l'ordre des bits du rapport 0x01 (enum Button de cabl). */
enum class Button : std::uint8_t
{
    display1, display2, display3, display4,
    display5, display6, display7, display8,
    control, step, browse, sampling,
    browseLeft, browseRight, all, autoWrite,
    volume, swing, tempo, masterLeft,
    masterRight, enter, noteRepeat, masterPush, // « Main » chez cabl = appui maitre
    groupA, groupB, groupC, groupD,
    groupE, groupF, groupG, groupH,
    restart, transportLeft, transportRight, grid,
    play, rec, erase, shift,
    scene, pattern, padMode, navigate,
    duplicate, select, solo, mute,
};

inline constexpr int buttonCount = 48;

/** Nom du bouton, celui de mr-brain (`SHIFT`, `GROUP_A`, `MASTER_PUSH`...). */
std::string_view buttonName (Button button) noexcept;

/** Numero imprime du pad (1 en bas a gauche) depuis l'index du rapport.
    L'index 0 est le pad 13, en haut a gauche. Leve ReportError hors de 0-15. */
int padLabel (int index);

/** Inverse de padLabel : index du rapport (et de la LED) depuis le numero
    imprime, de 1 a 16. Leve ReportError hors bornes. */
int padIndex (int label);

/** Un evenement d'entree. Les champs lus dependent de `kind` :
    - button  : `index` = (int) Button, `pressed` ;
    - encoder : `index` 0 = encodeur maitre, 1 a 8 = sous les ecrans,
                `delta` signe, `value` = lecture brute ;
    - pad     : `index` du rapport (cf. padLabel), `pressed`, `value` =
                pression sur 12 bits, 0 au relachement. */
struct Event
{
    enum class Kind : std::uint8_t { button, encoder, pad };

    Kind kind {};
    int index = 0;
    bool pressed = false;
    int delta = 0;
    int value = 0;

    static constexpr Event button (Button b, bool isPressed) noexcept
    {
        return { Kind::button, (int) b, isPressed, 0, 0 };
    }
    static constexpr Event encoder (int index, int delta, int raw) noexcept
    {
        return { Kind::encoder, index, false, delta, raw };
    }
    static constexpr Event pad (int index, bool isPressed, int pressure) noexcept
    {
        return { Kind::pad, index, isPressed, 0, pressure };
    }

    bool operator== (const Event&) const = default;
};

/** Evenements d'un rapport, sans allocation : au plus 48 boutons et 9
    encodeurs (57) pour un rapport 0x01, 16 pads pour un rapport 0x20. */
class Events
{
public:
    static constexpr int capacity = 64;

    int size() const noexcept { return count; }
    bool empty() const noexcept { return count == 0; }
    const Event& operator[] (int i) const noexcept { return items[(std::size_t) i]; }
    const Event* begin() const noexcept { return items.data(); }
    const Event* end() const noexcept { return items.data() + count; }

    void push (const Event& e) noexcept
    {
        if (count < capacity)
            items[(std::size_t) count++] = e;
    }

private:
    std::array<Event, capacity> items {};
    int count = 0;
};

/** Transforme les rapports bruts en evenements, en gardant l'etat precedent.

    Premiere lecture des encodeurs : sert de reference, aucun evenement. Un
    pad enfonce rend un evenement a chaque rapport (sa pression bouge), son
    relachement un seul. */
class InputDecoder
{
public:
    explicit InputDecoder (int padThresholdToUse = padThreshold) noexcept;

    /** `report` commence par l'identifiant du rapport. Rapport vide ou
        d'identifiant inconnu : aucun evenement. Rapport 0x01 ou 0x20 trop
        court : ReportError, l'etat n'a pas bouge. */
    Events feed (std::span<const std::uint8_t> report);

private:
    void buttonsReport (std::span<const std::uint8_t> data, Events& out) noexcept;
    void padsReport (std::span<const std::uint8_t> data, Events& out) noexcept;

    int threshold;
    std::uint64_t buttons = 0;
    std::array<int, 1 + encoderCount> encoders {};
    bool encodersKnown = false;
    std::array<bool, padCount> pads {};
};

} // namespace mk2
