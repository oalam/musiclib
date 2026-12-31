"""Commandes de la MK2 vers l'app miss-tables (slice 34.C) : des CC sur le canal réservé
du port du synthé, jamais vers la DT2.

La table fait foi dans `miss-tables/SPEC.md` (« Commandes de la MK2 », slice 21.A) et
dans `miss-tables/host/Remote.h` ; elle est recopiée ici à la main, les deux programmes
ne partagent pas de code.
"""

from __future__ import annotations

from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

CHANNEL = 16  # canal réservé du port, de 1 à 16, hors des canaux des parties
CC_ENCODER = 16  # 16 à 23 : encodeurs 1 à 8, pas bruts en relatif (réglage à crans)
CC_PART = 102  # 0 : partie 1, 1 : partie 2
CC_ZONE = 103  # 0 à 7 : zone du bouton d'écran 1 à 8 ; 8 : zone MOD élargie (`ZONE_MOD`)
CC_PAGE = 104  # valeur relative : page suivante ou précédente
CC_BROWSER = 105  # 127 : liste des patchs ouverte (BROWSE tenu), 0 : fermée (34.E)
CC_PATCH = 106  # valeur relative : patch suivant ou précédent dans la famille, un cran chacun
CC_FAMILY = 107  # valeur relative : famille suivante ou précédente
CC_PERF = 108  # 127 : page PERF, les macros 1 à 4 des deux parties (slice 37)
CC_AIM = 109  # 127 : visée d'un LFO armée (AUTO WRITE tenu), 0 : relâchée (slice 41)
CC_SEQ_PAGE = 110  # page du séquenceur à l'écran : 0 aucune, 1 TRIG1, 2 TRIG2, 3 SETUP (40.H)
ZONE_MOD = 8  # zone MOD élargie de l'app : ENV 1 à 3 puis LFO, STEPS, MOD (40.H)
SEQ_SCREENS = ("", "TRIG1", "TRIG2", "SETUP")
MAX_STEPS = 63  # pas par message, dans un sens ou dans l'autre
CC_ENCODER_FAST = 24  # 24 à 31 : les mêmes, pas accélérés (réglage continu)
CC_ENCODER_FINE = 32  # 32 à 39 : les mêmes, SHIFT tenu, pas bruts (réglage fin)
CC_ENCODER_ALT = 40  # 40 à 47 : les mêmes, CONTROL tenu, pas bruts : le `Ctrl` de l'app (38)
COURSE = 1024  # pas de l'app pour toute la plage d'un réglage continu (`Facade::course`)

# Zones des 8 boutons d'écran, dans l'ordre du signal (slice 21 de miss-tables,
# proposition 2). Les noms servent à l'écran de la MK2 ; l'app tient les siens.
ZONES = ("OP", "MATRIX", "SRC", "FILTER", "AMP", "ENV", "LFO", "FX")
# Boutons d'écran 1 à 8 du mode synthé (42) : l'ordre des touches du Digitone, comme en
# SEQ ; le 1 = page PERF des macros. Zone de l'app de chaque bouton, None : PERF.
SYNTH_SCREENS = ("PERF", "SRC", "FLTR", "AMP", "FX", "MOD", "OP", "MTRX")
SYNTH_ZONES = (None, 2, 3, 4, 7, ZONE_MOD, 0, 1)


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


# Séquenceur `SEQ` de l'app (slice 33.B de miss-tables, `host/Remote.h`) : les pads
# de pas et la page affichée vers l'app, l'état de la page en retour pour les LED.
SYSEX_SEQ_PRESS = 0x07  # 7D 07 <track> <pas> <vélocité 1 à 127> <note> : pad de pas frappé
SYSEX_SEQ_PRESSURE = 0x08  # 7D 08 <track> <pas> <pression 0 à 127> : pad tenu, appuyé plus fort
SYSEX_SEQ_RELEASE = 0x09  # 7D 09 <track> <pas> : pad relâché
SYSEX_SEQ_VIEW = 0x0A  # 7D 0A <track> <page 0 à 7> : page affichée
SYSEX_SEQ_LENGTH = 0x0C  # 7D 0C <track> <pages 1 à 8> : la séquence s'arrête à la fin de cette page
SYSEX_SEQ_COPY_STEP = 0x0D  # 7D 0D <track> <pas source> <pas cible>
SYSEX_SEQ_COPY_PAGE = 0x0E  # 7D 0E <track> <page source> <page cible>
SYSEX_SEQ_COPY_TRACK = 0x0F  # 7D 0F <track source> <track cible> : la séquence entière
SYSEX_SEQ_CLEAR = 0x10  # 7D 10 <track> <étendue> <rang>
# Enregistrement en direct (slice 43.A, 34.B de miss-tables) : REC armé en SEQ
SYSEX_SEQ_REC_ON = 0x1D  # 7D 1D <track> <note> <vélocité 1 à 127> : note jouée au clavier
SYSEX_SEQ_REC_OFF = 0x1F  # 7D 1F <track> <note> : la même, relâchée
SYSEX_SEQ_REC_PRESSURE = 0x1E  # 7D 1E <track> <note> <pression 0 à 127> : la même, pressée (34.A)
SYSEX_SEQ_SHIFT = 0x20  # 7D 20 <track> <page 0 à 7> <0 gauche, 1 droite> : page décalée d'un pas
SYSEX_SEQ_SWING = 0x21  # 7D 21 <track, ignorée> <swing 50 à 75> : swing des séquences (34.C)
SYSEX_METRONOME = 0x22  # 7D 22 <0 ou 1> : métronome de l'app coupé ou en service (slice 45)
SYSEX_SEQ_WRITE = 0x11  # 7D 11 <track> <pas> <vélocité> <quarts de pas> <note>
CLEAR_STEP, CLEAR_PAGE, CLEAR_ALL = 0, 1, 2  # étendue de `seq_clear`
CLEAR_LOCKS = 3  # miss-tables 33.D.2 : verrous du pas retirés ; sans verrou, le pas est vidé
SYSEX_SEQ_LOCK_CC = 0x12  # 7D 12 <track 0 à 15> <cc> <valeur> : verrou sur les pads tenus (40.D)
SYSEX_SEQ_FREE_CC = 0x13  # 7D 13 <track> <cc>, de l'app : fin du verrou, valeur de track à rendre
SEQ_DT_TRACKS = 16  # rangs 0 à 15 : les tracks de la DT2 ; 16 et 17 : les parties
RELAY_TRACKS = frozenset((*range(1, 13), 15))  # tracks dont l'app joue la SEQ vers la DT2 (40.D)
SYSEX_SEQ_PAGE = 0x0B  # 7D 0B <track> <page> <longueur - 1> <lecture> <pas> <16 états>
SEQ_TRACKS = 18  # 0 à 15 : tracks de la DT2 ; 16 et 17 : parties du synthé
SEQ_PAGES = 8
SEQ_PAGE_STEPS = 16
SEQ_CHORD_NOTES = 4  # notes d'un pas, au plus (`seq::maxNotes` de l'app)
STEP_BEYOND = 0  # au-delà de la longueur de la séquence
STEP_EMPTY = 1
STEP_TRIG = 2
STEP_LOCKED = 3  # trig qui porte au moins un verrou (miss-tables 33.D.2)


class SeqRangeError(ValueError):
    """Track, pas, page ou valeur hors de la table des messages du séquenceur."""


def _seq(kind: int, track: int, *values: int) -> PatchSysex:
    if not 0 <= track < SEQ_TRACKS or any(not 0 <= v <= 127 for v in values):
        raise SeqRangeError(f"SEQ message {kind:#04x}: track {track}, values {values}")
    return PatchSysex((SYSEX_ID, kind, track, *values))


def seq_press(track: int, step: int, velocity: int, note: int) -> PatchSysex:
    """Pad du pas `step` (0 à 127 dans la séquence) frappé à `velocity` (1 à 127) ;
    `note` : la dernière note jouée sur la track, celle d'un trig posé."""
    if velocity < 1:
        raise SeqRangeError(f"SEQ press: velocity {velocity}")
    return _seq(SYSEX_SEQ_PRESS, track, step, velocity, note)


def seq_pressure(track: int, step: int, value: int) -> PatchSysex:
    """Pad de pas tenu, appuyé plus fort : l'app garde la pression la plus forte."""
    return _seq(SYSEX_SEQ_PRESSURE, track, step, value)


def seq_release(track: int, step: int) -> PatchSysex:
    """Pad de pas relâché."""
    return _seq(SYSEX_SEQ_RELEASE, track, step)


def seq_view(track: int, page: int) -> PatchSysex:
    """Page (0 à 7) de la séquence de `track` affichée sur les pads : l'app rend son état."""
    if not 0 <= page < SEQ_PAGES:
        raise SeqRangeError(f"SEQ view: page {page}")
    return _seq(SYSEX_SEQ_VIEW, track, page)


def seq_length(track: int, pages: int) -> PatchSysex:
    """Longueur de la séquence de `track`, en pages (1 à 8) : une page gagnée est la copie
    de la précédente, raccourcir n'efface rien (l'app en décide)."""
    if not 1 <= pages <= SEQ_PAGES:
        raise SeqRangeError(f"SEQ length: {pages} pages")
    return _seq(SYSEX_SEQ_LENGTH, track, pages)


def seq_copy_step(track: int, source: int, target: int) -> PatchSysex:
    """Le pas `source` de la séquence de `track` recopié sur le pas `target` (0 à 127)."""
    return _seq(SYSEX_SEQ_COPY_STEP, track, source, target)


def seq_copy_page(track: int, source: int, target: int) -> PatchSysex:
    """La page `source` recopiée sur la page `target` (0 à 7) ; une cible au-delà de la
    longueur allonge la séquence jusqu'à elle."""
    if not (0 <= source < SEQ_PAGES and 0 <= target < SEQ_PAGES):
        raise SeqRangeError(f"SEQ copy: pages {source}, {target}")
    return _seq(SYSEX_SEQ_COPY_PAGE, track, source, target)


def seq_copy_track(source: int, target: int) -> PatchSysex:
    """La séquence entière de la track `source` recopiée sur la track `target`."""
    if not 0 <= target < SEQ_TRACKS:
        raise SeqRangeError(f"SEQ copy: track {target}")
    return _seq(SYSEX_SEQ_COPY_TRACK, source, target)


def seq_clear(track: int, scope: int, index: int = 0) -> PatchSysex:
    """Vider : `CLEAR_STEP` (le pas `index`), `CLEAR_PAGE` (la page `index`), `CLEAR_ALL`
    (tous les pas de la séquence, la longueur reste)."""
    if scope not in (CLEAR_STEP, CLEAR_PAGE, CLEAR_ALL, CLEAR_LOCKS):
        raise SeqRangeError(f"SEQ clear: scope {scope}")
    return _seq(SYSEX_SEQ_CLEAR, track, scope, index)


def seq_lock_cc(track: int, cc: int, value: int) -> PatchSysex:
    """40.D : pad de pas tenu + encodeur sur une track de la DT2 (0 à 15). L'app verrouille
    le CC sur les pads tenus de la track et l'émet au passage du pas."""
    if track >= SEQ_DT_TRACKS:
        raise SeqRangeError(f"SEQ lock: track {track} is a synth part")
    return _seq(SYSEX_SEQ_LOCK_CC, track, cc, value)


def seq_free_cc(data: Sequence[int]) -> tuple[int, int] | None:
    """`7D 13 <track> <cc>` reçu de l'app : le verrou du CC cesse, la valeur de la track
    est à rendre à la DT2. Rend (track de 0 à 15, cc), ou rien."""
    if len(data) != 4 or data[0] != SYSEX_ID or data[1] != SYSEX_SEQ_FREE_CC:
        return None
    if data[2] >= SEQ_DT_TRACKS or data[3] > 127:
        return None
    return data[2], data[3]


SYSEX_SEQ_MUTE = 0x1C  # 7D 1C <track> <0 ou 1> : mute de la séquence de la track (33.J)
SYSEX_SEQ_FILL = 0x1A  # 7D 1A <track, ignorée> <0 ou 1> : `FILL` des conditions de trig (33.C)
SYSEX_SEQ_SPEED = 0x18  # 7D 18 <track> <vitesse 0 à 6> : multiplicateur (33.H de miss-tables)
SYSEX_SEQ_STEPS = 0x19  # 7D 19 <track> <longueur - 1> : longueur au pas près, de 1 à 128
SEQ_SPEEDS = ("1/8X", "1/4X", "1/2X", "3/4X", "1X", "3/2X", "2X")  # `seq::speedNames` de l'app


def seq_note(track: int, step: int, note: int, replace: bool) -> PatchSysex:
    """Note frappée au clavier, pad de pas tenu (33.C.2 de miss-tables) : `replace`, elle
    remplace les notes du pas ; sinon elle s'ajoute à l'accord (4 notes au plus)."""
    return _seq(0x1B, track, step, note, int(replace))


def seq_fill(on: bool) -> PatchSysex:
    """`FILL` tenu : les trigs `FILL ON` de toutes les séquences jouent, les `FILL OFF`
    se taisent."""
    return _seq(SYSEX_SEQ_FILL, 0, 1 if on else 0)


def seq_rec_on(track: int, note: int, velocity: int) -> PatchSysex:
    """Note jouée au clavier, REC armé en SEQ (43.A) : l'app l'écrit dans la séquence de
    `track` (0 à 17), au pas le plus proche de sa position de lecture."""
    return _seq(SYSEX_SEQ_REC_ON, track, note, max(1, velocity))


def seq_rec_off(track: int, note: int) -> PatchSysex:
    """La note jouée en enregistrement est relâchée : l'app en tire la durée du trig."""
    return _seq(SYSEX_SEQ_REC_OFF, track, note)


def seq_rec_pressure(track: int, note: int, value: int) -> PatchSysex:
    """Pression d'une note tenue en enregistrement (43.A, 34.A de miss-tables) : l'app en
    tire la courbe de pression du trig."""
    return _seq(SYSEX_SEQ_REC_PRESSURE, track, note, value)


def seq_shift(track: int, page: int, right: bool) -> PatchSysex:
    """Slice 44 : les pas de la page `page` (0 à 7) de la séquence de `track` tournent
    d'un cran, en boucle, dans la longueur."""
    if not 0 <= page < SEQ_PAGES:
        raise SeqRangeError(f"SEQ shift: page {page}")
    return _seq(SYSEX_SEQ_SHIFT, track, page, 1 if right else 0)


def seq_swing(value: int) -> PatchSysex:
    """43.B : le swing de la MK2 (50 à 75 %), appliqué par l'app à ses séquences."""
    return _seq(SYSEX_SEQ_SWING, 0, value)


def metronome(on: bool) -> PatchSysex:
    """Slice 45 : métronome de l'app, un clic par temps tant qu'il est en service."""
    return PatchSysex((SYSEX_ID, SYSEX_METRONOME, 1 if on else 0))


def seq_mute(track: int, on: bool) -> PatchSysex:
    """Mute de la séquence `SEQ` de `track` (0 à 17) dans l'app (33.J de `miss-tables`) :
    elle avance en silence et reprend à sa place."""
    return _seq(SYSEX_SEQ_MUTE, track, 1 if on else 0)


def seq_speed(track: int, speed: int) -> PatchSysex:
    """Multiplicateur de vitesse de la séquence : rang de `SEQ_SPEEDS`."""
    if not 0 <= speed < len(SEQ_SPEEDS):
        raise SeqRangeError(f"SEQ speed: {speed}")
    return _seq(SYSEX_SEQ_SPEED, track, speed)


def seq_steps(track: int, steps: int) -> PatchSysex:
    """Longueur de la séquence au pas près, de 1 à 128."""
    if not 1 <= steps <= SEQ_PAGES * SEQ_PAGE_STEPS:
        raise SeqRangeError(f"SEQ length: {steps} steps")
    return _seq(SYSEX_SEQ_STEPS, track, steps - 1)


# Sauvegarde par pattern (33.F de miss-tables) : l'app tient le fichier des séquences,
# mr-brain lui dit où il est et quel pattern joue la DT2.
SYSEX_SEQ_FILE = 0x14  # 7D 14 <chemin absolu en ASCII> : fichier `<projet>.seq.json`
SYSEX_SEQ_PATTERN = 0x15  # 7D 15 <programme 0 à 127> : pattern en cours, son entrée est chargée
SYSEX_SEQ_STORE = (
    0x16  # 7D 16 <0 ou 1> : 0 range les séquences en place et écrit, 1 retire l'entrée
)
SYSEX_SEQ_STATE = 0x17  # 7D 17 <état> <programme, 7F sans pattern>, de l'app
SEQ_NO_FILE, SEQ_SAVED, SEQ_UNSAVED, SEQ_FILE_ERROR = 0, 1, 2, 3
SEQ_PATH_MAX = 512
SEQ_SUFFIX = ".seq.json"


def seq_file(path: Path) -> PatchSysex:
    """Annonce à l'app le fichier des séquences du projet. Chemin absolu, en ASCII
    imprimable, de `SEQ_PATH_MAX` caractères au plus."""
    text = str(path)
    if (
        not path.is_absolute()
        or len(text) > SEQ_PATH_MAX
        or any(not 0x20 <= ord(c) <= 0x7E for c in text)
    ):
        raise SeqRangeError(f"SEQ file: {text!r} (absolute ASCII path expected)")
    return PatchSysex((SYSEX_ID, SYSEX_SEQ_FILE, *text.encode("ascii")))


def seq_pattern(program: int) -> PatchSysex:
    """Pattern que joue la DT2 (Program Change, 0 = A01) : l'app charge ses séquences."""
    if not 0 <= program <= 127:
        raise SeqRangeError(f"SEQ pattern: program {program}")
    return PatchSysex((SYSEX_ID, SYSEX_SEQ_PATTERN, program))


def seq_store(erase: bool = False) -> PatchSysex:
    """Range les séquences en place sous le pattern en cours et écrit le fichier ;
    `erase` : retire l'entrée du pattern."""
    return PatchSysex((SYSEX_ID, SYSEX_SEQ_STORE, 1 if erase else 0))


def seq_state(data: Sequence[int]) -> tuple[int, int | None] | None:
    """`7D 17 <état> <programme>` reçu de l'app → (état `SEQ_*`, programme du pattern
    que l'app tient pour courant ou None) ; None : autre message."""
    if len(data) != 4 or data[0] != SYSEX_ID or data[1] != SYSEX_SEQ_STATE:
        return None
    if data[2] > SEQ_FILE_ERROR or data[3] > 127:
        return None
    return data[2], None if data[3] == 0x7F else data[3]


def seq_write(track: int, step: int, velocity: int, quarters: int, note: int) -> PatchSysex:
    """Une note écrite sur le pas `step` (0 à 127, même au-delà de la longueur), durée en
    quarts de pas (1 à 127). Sur un pas déjà écrit, elle s'ajoute à l'accord (4 au plus)."""
    if velocity < 1 or quarters < 1:
        raise SeqRangeError(f"SEQ write: velocity {velocity}, length {quarters}")
    return _seq(SYSEX_SEQ_WRITE, track, step, velocity, quarters, note)


@dataclass(frozen=True, slots=True)
class SeqPage:
    """État de la page affichée, rendu par l'app pour les LED."""

    track: int  # 0 à 17, la track demandée par `seq_view`
    page: int  # 0 à 7
    length: int  # longueur de la séquence, de 1 à 128
    head: int | None  # pas en cours, de 0 à 127 dans la séquence ; None : à l'arrêt
    steps: tuple[int, ...]  # 16 états : STEP_BEYOND, STEP_EMPTY, STEP_TRIG ou STEP_LOCKED


def seq_page(data: Sequence[int]) -> SeqPage | None:
    """SysEx de l'app (sans F0 ni F7) → état de la page ; None : autre message."""
    if len(data) != 7 + SEQ_PAGE_STEPS or data[0] != SYSEX_ID or data[1] != SYSEX_SEQ_PAGE:
        return None
    track, page, length, running, head = data[2:7]
    steps = tuple(data[7:])
    if (
        track >= SEQ_TRACKS
        or page >= SEQ_PAGES
        or running > 1
        or any(v > STEP_LOCKED for v in steps)
    ):
        return None
    return SeqPage(track, page, length + 1, head if running else None, steps)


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


def seq_show(page: int) -> Remote:
    """Page du séquenceur que l'app dessine (33.C.2 de miss-tables) : rang de `SEQ_SCREENS`,
    0 pour rendre les écrans aux pages de la track."""
    if not 0 <= page < len(SEQ_SCREENS):
        raise SeqRangeError(f"SEQ page {page}")
    return Remote(CC_SEQ_PAGE, page)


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
