"""Commandes de la MK2 vers l'app miss-tables (slice 34.C) : des CC sur le canal réservé
du port du synthé, jamais vers la DT2.

La table fait foi dans `miss-tables/SPEC.md` (« Commandes de la MK2 », slice 21.A) et
dans `miss-tables/host/Remote.h` ; elle est recopiée ici à la main, les deux programmes
ne partagent pas de code.
"""

from __future__ import annotations

from collections.abc import Sequence
from dataclasses import dataclass

CHANNEL = 16  # canal réservé du port, de 1 à 16, hors des canaux des parties
CC_ENCODER = 16  # 16 à 23 : encodeurs 1 à 8, pas bruts en relatif (réglage à crans)
CC_PART = 102  # 0 : partie 1, 1 : partie 2
CC_ZONE = 103  # 0 à 7 : zone du bouton d'écran 1 à 8
CC_PAGE = 104  # valeur relative : page suivante ou précédente
CC_BROWSER = 105  # 127 : liste des patchs ouverte (BROWSE tenu), 0 : fermée (34.E)
CC_PATCH = 106  # valeur relative : patch suivant ou précédent dans la famille, un cran chacun
CC_FAMILY = 107  # valeur relative : famille suivante ou précédente
CC_PERF = 108  # 127 : page PERF, les macros 1 à 4 des deux parties (slice 37)
CC_AIM = 109  # 127 : visée d'un LFO armée (AUTO WRITE tenu), 0 : relâchée (slice 41)
MAX_STEPS = 63  # pas par message, dans un sens ou dans l'autre
CC_ENCODER_FAST = 24  # 24 à 31 : les mêmes, pas accélérés (réglage continu)
CC_ENCODER_FINE = 32  # 32 à 39 : les mêmes, SHIFT tenu, pas bruts (réglage fin)
CC_ENCODER_ALT = 40  # 40 à 47 : les mêmes, CONTROL tenu, pas bruts : le `Ctrl` de l'app (38)
COURSE = 1024  # pas de l'app pour toute la plage d'un réglage continu (`Facade::course`)

# Zones des 8 boutons d'écran, dans l'ordre du signal (slice 21 de miss-tables,
# proposition 2). Les noms servent à l'écran de la MK2 ; l'app tient les siens.
ZONES = ("OP", "MATRIX", "SRC", "FILTER", "AMP", "ENV", "LFO", "FX")


@dataclass(frozen=True, slots=True)
class Remote:
    """Une commande : CC `control` de valeur `value` sur le canal réservé."""

    control: int
    value: int


SYSEX_ID = 0x7D  # identifiant hors commerce, celui des écrans
SYSEX_PREPARE = 0x04  # 7D 04 <partie> <nom en ASCII> : l'app lit le patch, rien ne change
SYSEX_APPLY = 0x05  # 7D 05 <partie> : l'app joue le patch préparé


@dataclass(frozen=True, slots=True)
class PatchSysex:
    """Un patch demandé à l'app par son nom (slice 39, 28.B de miss-tables) : SysEx du
    port du synthé, `data` sans F0 ni F7."""

    data: tuple[int, ...]


def patch_prepare(part: int, name: str) -> PatchSysex:
    """Prépare `name` (chemin sous `patches/`, sans `.json`) pour la partie 0 ou 1."""
    return PatchSysex((SYSEX_ID, SYSEX_PREPARE, part, *name.encode("ascii")))


def patch_apply(part: int) -> PatchSysex:
    """Joue le patch préparé de la partie 0 ou 1."""
    return PatchSysex((SYSEX_ID, SYSEX_APPLY, part))


SYSEX_PLACE = 0x06  # 7D 06 <partie> <état> <nom> : l'app dit le patch en place (28.C)
STATE_OFF = 0  # partie éteinte
STATE_SAVED = 1  # patch en place, tel que son fichier
STATE_EDITED = 2  # patch en place, retouché depuis sa lecture


def patch_in_place(data: Sequence[int]) -> tuple[int, int, str] | None:
    """SysEx de l'app (sans F0 ni F7) → (partie, état, nom) ; None : autre message.
    Nom vide : la partie est éteinte, ou son patch ne vient pas de `patches/`."""
    if len(data) < 4 or data[0] != SYSEX_ID or data[1] != SYSEX_PLACE:
        return None
    if data[2] > 1 or data[3] > STATE_EDITED:
        return None
    return data[2], data[3], bytes(data[4:]).decode("ascii", errors="replace")


def relative(steps: int) -> int:
    """Pas signés (de -63 à 63, hors 0) en complément à deux sur 7 bits : 1 à 63 vers la
    droite, 65 à 127 vers la gauche."""
    return steps & 0x7F


def part(index: int) -> Remote:
    """Partie visée : 0 ou 1."""
    return Remote(CC_PART, index)


def zone(index: int) -> Remote:
    """Bouton d'écran `index` (0 à 7). La même zone renvoyée vaut un appui répété."""
    return Remote(CC_ZONE, index)


def perf() -> Remote:
    """Page PERF de l'app : encodeurs 1 à 4, macros de la partie 1 ; 5 à 8, partie 2."""
    return Remote(CC_PERF, 127)


def page(step: int) -> Remote:
    """Page suivante (`step` > 0) ou précédente de la zone affichée."""
    return Remote(CC_PAGE, relative(1 if step > 0 else -1))


def turn(encoder: int, steps: int, base: int = CC_ENCODER) -> list[Remote]:
    """Encodeur 1 à 8 tourné de `steps` pas : un message par tranche de 63 pas. `base` :
    l'échelle, `CC_ENCODER` (pas bruts, que l'app prend pour une case à crans),
    `CC_ENCODER_FAST` (pas accélérés, pour une case continue), `CC_ENCODER_FINE` ou
    `CC_ENCODER_ALT` (CONTROL tenu : ce que la case porte, l'effet d'une case `FX`)."""
    control = base + encoder - 1
    out: list[Remote] = []
    while steps:
        chunk = max(-MAX_STEPS, min(MAX_STEPS, steps))
        out.append(Remote(control, relative(chunk)))
        steps -= chunk
    return out


def browser(opened: bool) -> Remote:
    """Liste des patchs de la partie visée : ouverte tant que BROWSE est tenu."""
    return Remote(CC_BROWSER, 127 if opened else 0)


def aim(armed: bool) -> Remote:
    """Visée de la cible d'un LFO (32.B de miss-tables) : armée tant qu'AUTO WRITE est
    tenu. L'app n'arme que sur une page `LFOn` ; le premier encodeur tourné, sur
    n'importe quelle page, désigne la cible."""
    return Remote(CC_AIM, 127 if armed else 0)


def patch(steps: int) -> list[Remote]:
    """Encodeur maître tourné de `steps` crans, BROWSE tenu : autant de patchs plus loin
    dans la famille, chargés à chaque cran par l'app."""
    return turn(1, steps, CC_PATCH)


def family(step: int) -> Remote:
    """Famille de patchs suivante (`step` > 0) ou précédente."""
    return Remote(CC_FAMILY, relative(1 if step > 0 else -1))
