"""Transition `miss-track` jouée depuis `play` (slice 35.B) : des CC sur le canal 1 du
port virtuel `mr-brain trackz`, que l'app `miss-track` écoute quand elle n'a pas la MK2.

La table fait foi dans `miss-track/SPEC.md` (« Table des messages MIDI, MK2 → app ») et
dans `miss-track/engine/Messages.h` ; elle est recopiée ici à la main. Sans dépendance
au moteur : `engine.py` et `trackz.py` la consomment.
"""

from __future__ import annotations

from dataclasses import dataclass

PORT_NAME = "mr-brain trackz"  # port virtuel, en sortie (gestes) et en entrée (écrans)
CHANNEL = 0  # canal 1
CC_ENCODER_FIRST = 16  # encodeurs 1 à 8 : CC 16 à 23, en pas bruts (1024 par tour)
CC_MASTER = 24  # encodeur maître, en crans (16 par tour) : le fondu
CC_HOME = 31  # retour en A : le fondu revient en butée A d'un coup, la boucle est relâchée
CC_SCENE_FIRST = 56  # boutons d'écran 1 à 8 : CC 56 à 63, scène du type du bouton
RELATIVE_CENTER = 64
RELATIVE_MAX = 63  # déplacement porté par un message ; au-delà, plusieurs messages
PRESSED = 127
RELEASED = 0

# Types de scène des 8 boutons d'écran (slice 13 de miss-track), pour l'écran de la MK2.
SCENES = ("FILTER", "SPACE", "RISER", "ROLL", "CHOP", "CRUSH", "FREEZE", "LOOPER")


@dataclass(frozen=True, slots=True)
class Transit:
    """Une commande pour l'app `miss-track` : CC `control` de valeur `value`, canal 1."""

    control: int
    value: int


def relative(control: int, delta: int) -> list[Transit]:
    """Déplacement relatif : 64 + n vers la droite, 64 - n vers la gauche, au plus 63 pas
    par message."""
    out: list[Transit] = []
    while delta:
        n = max(-RELATIVE_MAX, min(RELATIVE_MAX, delta))
        out.append(Transit(control, RELATIVE_CENTER + n))
        delta -= n
    return out


def fader(delta: int) -> list[Transit]:
    """Encodeur maître tourné de `delta` crans : le fondu entre le direct et la boucle."""
    return relative(CC_MASTER, delta)


def effect(encoder: int, delta: int) -> list[Transit]:
    """Encodeur 1 à 8 tourné de `delta` pas bruts : la case d'effet de la scène."""
    return relative(CC_ENCODER_FIRST + encoder - 1, delta)


def scene(index: int, pressed: bool) -> Transit:
    """Bouton d'écran `index` (0 à 7), appuyé ou relâché : l'app pose la scène de ce type
    et tient B ; son reclic passe à la banque suivante."""
    return Transit(CC_SCENE_FIRST + index, PRESSED if pressed else RELEASED)


def home() -> list[Transit]:
    """Retour en A, comme un bouton : appui puis relâché."""
    return [Transit(CC_HOME, PRESSED), Transit(CC_HOME, RELEASED)]
