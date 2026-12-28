"""Façade MK2 du prototype Mac de miss-track : évènements HID → CC sur un port virtuel.

La table des messages est tenue dans `miss-track/SPEC.md` (« Slice 1 », table des
messages MIDI) et fait foi ; ce module la consomme. mr-brain ne fait que traduire :
SHIFT, l'accélération des encodeurs et le sens des gestes sont interprétés par l'app.

Retour de l'app : les images des deux écrans, dessinées par l'app et reçues par
tranches de 8 lignes en SysEx (`miss-track/SPEC.md`, « Slice 4 », 4.D). mr-brain
les pousse telles quelles à la MK2. L'état des scènes (4.E) arrive de même et
allume les pads et GROUP A / GROUP B ; les couleurs se choisissent ici.
"""

from __future__ import annotations

from collections.abc import Sequence, Set
from dataclasses import dataclass

from mr_brain import display, transit
from mr_brain.engine import ControlChange
from mr_brain.hid_mk2 import (
    GROUPS,
    LED_MAX,
    N_PADS,
    RGB,
    ButtonEvent,
    EncoderEvent,
    Event,
    LedState,
    PadEvent,
    pad_label,
)

PORT_NAME = transit.PORT_NAME
CHANNEL = transit.CHANNEL  # canal 1 ; la table commune avec `play` est dans transit.py

CC_ENCODER_FIRST = transit.CC_ENCODER_FIRST  # encodeurs 1 à 8 : CC 16 à 23, en pas bruts
CC_MASTER = transit.CC_MASTER  # encodeur maître, en crans (16 par tour)
BUTTON_CC: dict[str, int] = {
    "MASTER_PUSH": 25,
    "SHIFT": 26,
    "GROUP_A": 27,
    "GROUP_B": 28,
    "REC": 29,
    "ERASE": 30,
}
CC_PAD_FIRST = 32  # pads 1 à 16 : CC 32 à 47, 127 à la frappe, 0 au relâchement

SYSEX_MANUFACTURER = 0x7D  # identifiant hors commerce
SYSEX_CHUNK = 0x01  # tranche d'écran : 7D 01 <écran> <tranche> <293 octets de 7 bits>
SYSEX_HEADER = 4
SYSEX_SCENES = 0x02  # état des scènes : 7D 02 <A> <B> <tenu> <m0> <m1> <m2>
SYSEX_SCENES_LEN = 8
PACKED_BYTES = display.CHUNK_BYTES + (display.CHUNK_BYTES + 6) // 7  # 256 + 37 = 293

RELATIVE_CENTER = 64
RELATIVE_MAX = 63  # déplacement porté par un message ; au-delà, plusieurs messages
PRESSED = 127
RELEASED = 0

LIT_BUTTONS: tuple[str, ...] = ("GROUP_A", "GROUP_B", "REC")  # LED tenues par mr-brain
LED_REST = 0x18
GROUP_REST: RGB = (LED_REST, LED_REST, LED_REST)
GROUP_HELD: RGB = (LED_MAX, LED_MAX, LED_MAX)

SIDES: tuple[str, str] = ("A", "B")
# Teinte de l'emplacement, pleine lumière : la scène en place et le bouton tenu.
SIDE_FULL: tuple[RGB, RGB] = ((LED_MAX, LED_MAX, LED_MAX), (LED_MAX, 0, LED_MAX))  # blanc, magenta
SIDE_REST: tuple[RGB, RGB] = ((LED_REST, LED_REST, LED_REST), (LED_REST, 0, LED_REST))
# Couleur faible d'une scène qui porte un verrou, par groupe de quatre (rangée du bas d'abord) :
# BEAT REPEATS rouge, STUTTER EFFECTS jaune, STRETCH EFFECTS vert, FILTERS bleu.
SCENE_GROUP_DIM: tuple[RGB, ...] = (
    (LED_REST, 0, 0),
    (LED_REST, LED_REST, 0),
    (0, LED_REST, 0),
    (0, 0, LED_REST),
)
PAD_INDEX: dict[int, int] = {pad_label(i): i for i in range(N_PADS)}  # numéro imprimé → index HID


@dataclass(frozen=True, slots=True)
class SceneState:
    """État des scènes envoyé par l'app : scène en place en A et en B (1 à 16, 0 = vide),
    emplacement tenu (0 = A, 1 = B, None) et scènes qui portent un verrou (bit n − 1)."""

    slots: tuple[int, int] = (0, 0)
    held: int | None = None
    used: int = 0


def relative(control: int, delta: int) -> list[ControlChange]:
    """CC relatifs d'un déplacement : 64 + n vers la droite, 64 − n vers la gauche.

    Un déplacement de plus de 63 pas part en plusieurs messages, dont la somme le rend.
    """
    out: list[ControlChange] = []
    while delta:
        n = max(-RELATIVE_MAX, min(RELATIVE_MAX, delta))
        out.append(ControlChange(CHANNEL, control, RELATIVE_CENTER + n))
        delta -= n
    return out


def translate(ev: Event) -> list[ControlChange]:
    """Messages d'un évènement de la MK2 ; rien pour les boutons hors table. Les pads
    passent par `pad_messages`, qui retient leur état."""
    if isinstance(ev, EncoderEvent):
        control = CC_MASTER if ev.index == 0 else CC_ENCODER_FIRST + ev.index - 1
        return relative(control, ev.delta)
    if isinstance(ev, ButtonEvent) and ev.name in BUTTON_CC:
        return [ControlChange(CHANNEL, BUTTON_CC[ev.name], PRESSED if ev.pressed else RELEASED)]
    return []


def pad_messages(ev: PadEvent, down: set[int]) -> list[ControlChange]:
    """CC d'un pad, à la frappe et au relâchement seulement : `down` retient les pads
    enfoncés, la MK2 répétant l'évènement tant que la pression change."""
    if ev.pressed == (ev.index in down):
        return []
    (down.add if ev.pressed else down.discard)(ev.index)
    control = CC_PAD_FIRST + pad_label(ev.index) - 1
    return [ControlChange(CHANNEL, control, PRESSED if ev.pressed else RELEASED)]


def scene_state(data: Sequence[int]) -> SceneState | None:
    """État des scènes porté par un SysEx de l'app (sans F0 ni F7), ou rien."""
    if len(data) != SYSEX_SCENES_LEN or data[0] != SYSEX_MANUFACTURER or data[1] != SYSEX_SCENES:
        return None
    a, b, held = data[2], data[3], data[4]
    if a > N_PADS or b > N_PADS or held > len(SIDES):
        return None
    used = data[5] | data[6] << 7 | (data[7] & 0x03) << 14
    return SceneState(slots=(a, b), held=held - 1 if held else None, used=used)


def leds(held: Set[str], scenes: SceneState | None = None) -> LedState:
    """LED de la façade.

    Sans état des scènes (l'app ne tourne pas) : GROUP A, GROUP B et REC faibles au
    repos, pleins tant qu'ils sont tenus. Avec : GROUP A et GROUP B prennent la teinte
    de leur emplacement, éteints s'il est vide, pleins tant qu'ils sont tenus ; un pad
    est éteint pour une scène vide, à la couleur faible de son groupe pour une scène
    qui porte un verrou, à la teinte pleine de l'emplacement pour la scène en place.
    A ou B tenu : seule la scène de cet emplacement est en pleine lumière.
    """
    state = LedState.off()
    state.buttons["REC"] = LED_MAX if "REC" in held else LED_REST
    for side, letter in enumerate(SIDES):
        on = f"GROUP_{letter}" in held
        if scenes is None:
            colour = GROUP_HELD if on else GROUP_REST
        elif on:
            colour = SIDE_FULL[side]
        else:
            colour = SIDE_REST[side] if scenes.slots[side] else (0, 0, 0)
        state.groups[GROUPS.index(letter)] = colour
    if scenes is None:
        return state
    for number in range(1, N_PADS + 1):
        if scenes.used >> (number - 1) & 1:
            state.pads[PAD_INDEX[number]] = SCENE_GROUP_DIM[(number - 1) // 4]
    for side in (1, 0) if scenes.held is None else (scenes.held,):  # A l'emporte sur B
        if scenes.slots[side]:
            state.pads[PAD_INDEX[scenes.slots[side]]] = SIDE_FULL[side]
    return state


def unpack(packed: Sequence[int]) -> bytes:
    """Octets de 8 bits d'une suite de groupes de 7 : chaque groupe est précédé d'un
    octet qui porte leurs bits de poids fort (bit i : octet i du groupe)."""
    out = bytearray()
    for at in range(0, len(packed), 8):
        high = packed[at]
        out.extend(b | ((high >> i & 1) << 7) for i, b in enumerate(packed[at + 1 : at + 8]))
    return bytes(out)


def screen_report(data: Sequence[int]) -> bytes | None:
    """Rapport HID de la tranche d'écran portée par un SysEx de l'app (sans F0 ni F7).

    Rien pour un SysEx qui n'est pas une tranche valide : autre identifiant, écran ou
    tranche hors bornes, longueur fausse.
    """
    if len(data) != SYSEX_HEADER + PACKED_BYTES:
        return None
    if data[0] != SYSEX_MANUFACTURER or data[1] != SYSEX_CHUNK:
        return None
    screen, chunk = data[2], data[3]
    if screen >= display.N_DISPLAYS or chunk >= display.N_CHUNKS:
        return None
    return display.chunk_report(screen, chunk, unpack(data[SYSEX_HEADER:]))
