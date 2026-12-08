"""Façade MK2 du prototype Mac de mr-trackz : évènements HID → CC sur un port virtuel.

La table des messages est tenue dans `mr-trackz/SPEC.md` (« Slice 1 », table des
messages MIDI) et fait foi ; ce module la consomme. mk-brain ne fait que traduire :
SHIFT, l'accélération des encodeurs et le sens des gestes sont interprétés par l'app.
"""

from __future__ import annotations

from collections.abc import Set

from mk_brain.engine import ControlChange
from mk_brain.hid_mk2 import GROUPS, LED_MAX, RGB, ButtonEvent, EncoderEvent, Event, LedState

PORT_NAME = "mk-brain trackz"
CHANNEL = 0  # canal 1

CC_ENCODER_FIRST = 16  # encodeurs 1 à 8 : CC 16 à 23, en pas bruts (1024 par tour)
CC_MASTER = 24  # encodeur maître, en crans (16 par tour)
BUTTON_CC: dict[str, int] = {
    "MASTER_PUSH": 25,
    "SHIFT": 26,
    "GROUP_A": 27,
    "GROUP_B": 28,
    "REC": 29,
    "ERASE": 30,
}

RELATIVE_CENTER = 64
RELATIVE_MAX = 63  # déplacement porté par un message ; au-delà, plusieurs messages
PRESSED = 127
RELEASED = 0

LIT_BUTTONS: tuple[str, ...] = ("GROUP_A", "GROUP_B", "REC")  # LED tenues par mk-brain
LED_REST = 0x18
GROUP_REST: RGB = (LED_REST, LED_REST, LED_REST)
GROUP_HELD: RGB = (LED_MAX, LED_MAX, LED_MAX)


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
    """Messages d'un évènement de la MK2 ; rien pour les pads et les boutons hors table."""
    if isinstance(ev, EncoderEvent):
        control = CC_MASTER if ev.index == 0 else CC_ENCODER_FIRST + ev.index - 1
        return relative(control, ev.delta)
    if isinstance(ev, ButtonEvent) and ev.name in BUTTON_CC:
        return [ControlChange(CHANNEL, BUTTON_CC[ev.name], PRESSED if ev.pressed else RELEASED)]
    return []


def leds(held: Set[str]) -> LedState:
    """GROUP A, GROUP B et REC : faibles au repos, pleins tant qu'ils sont tenus."""
    state = LedState.off()
    for name in LIT_BUTTONS:
        on = name in held
        if name.startswith("GROUP_"):
            state.groups[GROUPS.index(name[-1])] = GROUP_HELD if on else GROUP_REST
        else:
            state.buttons[name] = LED_MAX if on else LED_REST
    return state
