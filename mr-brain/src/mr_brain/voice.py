"""Seconde voix d'ASEQ (slice 30.G, SEQUENCEUR.md « Seconde voix ») : pure, sans horloge
ni MIDI.

La voix B est déduite de la voix A : aucune séquence à écrire. `Vox` porte les réglages
de la page `VOX` (sans les tracks, qui suivent la session) ; les fonctions disent à quel
pas B joue, d'où vient son coup et à quelle hauteur.

Compte des pas : `n` est le pas de la division depuis le départ du transport, comme dans
`aseq.Sequence` ; une position `p` est un pas de la boucle du rythme, de 0 à `length - 1`.
"""

from __future__ import annotations

import random
from collections.abc import Set

from pydantic import BaseModel, Field, model_validator

from mr_brain.arp import accented, shift
from mr_brain.aseq import STEPS, Sequence, place

FOLW, GAPS, HALF, EUCL, ACNT, CALL = "FOLW", "GAPS", "HALF", "EUCL", "ACNT", "CALL"
RHYTHMS = (FOLW, GAPS, HALF, EUCL, ACNT, CALL)  # dans l'ordre de l'encodeur
MIRR, REVR, PEDL, CHRD, LAST = "MIRR", "REVR", "PEDL", "CHRD", "LAST"
MELODIES = (FOLW, MIRR, REVR, PEDL, CHRD, LAST)
PLAYED = (FOLW, ACNT, CALL)  # B rejoue ce que A a vraiment joué ; les autres lisent la ligne écrite
DLY_MAX = STEPS - 1
INT_MIN, INT_MAX = -14, 14  # écart de registre, en degrés ; 7 = une octave
HITS_ALL = 0
VEL_MIN, VEL_STEP = 10, 5  # vélocité de B, en % de celle de A
CHORD_DEGREES = (0, 2, 4)  # degrés 1, 3 et 5 de l'accord, comptés depuis 0
# Correction des rencontres, écarts en demi-tons ramenés à l'octave.
STRONG = frozenset({0, 7})  # premier temps : octave ou quinte
ROUGH = frozenset({1, 2, 10, 11})  # ailleurs : seconde et septième à déplacer
SWEET = frozenset({3, 4, 8, 9})  # vers une tierce ou une sixte


def _clamp(value: int, low: int, high: int) -> int:
    return max(low, min(high, value))


class Vox(BaseModel):
    """Réglages de la page `VOX`, encodeurs 2 à 8, et coups de B coupés aux pads."""

    rhy: str = FOLW
    dly: int = Field(0, ge=0, le=DLY_MAX)
    mel: str = FOLW
    interval: int = Field(7, ge=INT_MIN, le=INT_MAX)
    hits: int = Field(HITS_ALL, ge=0, le=STEPS)  # 0 : `ALL`
    cor: bool = True
    vel: int = Field(70, ge=VEL_MIN, le=100)
    cuts: list[bool] = Field(default_factory=lambda: [False] * STEPS)  # par position de pad

    @model_validator(mode="after")
    def _known(self) -> Vox:
        if self.rhy not in RHYTHMS or self.mel not in MELODIES:
            raise ValueError("seconde voix : rythme ou mélodie inconnus")
        if len(self.cuts) != STEPS:
            raise ValueError(f"seconde voix : {STEPS} coupures attendues")
        return self

    def turn_rhy(self, delta: int) -> str:
        self.rhy = RHYTHMS[_clamp(RHYTHMS.index(self.rhy) + delta, 0, len(RHYTHMS) - 1)]
        return self.rhy

    def turn_dly(self, delta: int) -> int:
        self.dly = _clamp(self.dly + delta, 0, DLY_MAX)
        return self.dly

    def turn_mel(self, delta: int) -> str:
        self.mel = MELODIES[_clamp(MELODIES.index(self.mel) + delta, 0, len(MELODIES) - 1)]
        return self.mel

    def turn_interval(self, delta: int) -> int:
        self.interval = _clamp(self.interval + delta, INT_MIN, INT_MAX)
        return self.interval

    def turn_hits(self, delta: int) -> int:
        self.hits = _clamp(self.hits + delta, HITS_ALL, STEPS)
        return self.hits

    def turn_cor(self, delta: int) -> bool:
        self.cor = delta > 0
        return self.cor

    def turn_vel(self, delta: int) -> int:
        self.vel = _clamp(self.vel + VEL_STEP * delta, VEL_MIN, 100)
        return self.vel

    @property
    def hits_label(self) -> str:
        return "ALL" if self.hits == HITS_ALL else str(self.hits)


# Tirage de `play --random` : valeurs où les deux voix s'entendent, posées sans écoute.
RANDOM_DLY = (2, 3, 4, 6, 8)  # `FOLW` et `ACNT` : jamais 0, B ne double pas A
RANDOM_INT = (-7, -3, 0, 2, 4, 7)
RANDOM_HITS = (3, 4, 5, 6, 7)  # `EUCL` et `GAPS`
RANDOM_VEL = (70, 80, 90, 100)


def generate(rng: random.Random) -> Vox:
    """Une seconde voix tirée au hasard : rythme, mélodie, retard, écart, nombre de coups."""
    rhy = rng.choice(RHYTHMS)
    vox = Vox(rhy=rhy, mel=rng.choice(MELODIES), interval=rng.choice(RANDOM_INT))
    if rhy in (FOLW, ACNT):
        vox.dly = rng.choice(RANDOM_DLY)
    elif rhy in (HALF, EUCL):
        vox.dly = rng.choice((0, *RANDOM_DLY))
    if rhy in (EUCL, GAPS):
        vox.hits = rng.choice(RANDOM_HITS)
    vox.vel = rng.choice(RANDOM_VEL)
    return vox


def _feeds(seq: Sequence, vox: Vox, step: int) -> bool:
    """Le pas écrit `step` de A peut donner un coup à B."""
    if vox.rhy == GAPS:
        return not seq.on[step]
    if vox.rhy == ACNT:
        return seq.on[step] and accented(seq.typ[step])
    return seq.on[step]


def _kept(seq: Sequence, vox: Vox, step: int) -> bool:
    """`HITS` : les coups possibles répartis au plus égal, par la règle de `PLS`. Le coup
    possible de rang `j` sur `total` joue si `(j x HITS) modulo total < HITS`."""
    total = sum(_feeds(seq, vox, s) for s in range(seq.length))
    if vox.hits == HITS_ALL or vox.hits >= total:
        return True
    rank = sum(_feeds(seq, vox, s) for s in range(step))
    return (rank * vox.hits) % total < vox.hits


def source(seq: Sequence, vox: Vox, n: int) -> int | None:
    """Pas `m` de A d'où vient le coup de B au pas `n`, d'après la ligne écrite, `HITS` et
    les coupures ; None : B ne joue pas. En `FOLW`, `ACNT` et `CALL`, B joue ce que A a
    vraiment joué au pas `m` : s'il s'est tu (`PRB`, `CND`, `RND`), B se tait aussi."""
    length = seq.length
    if vox.cuts[n % length]:
        return None
    if vox.rhy == EUCL:  # sans regarder A : `HITS` coups répartis dans `LEN`
        if n < vox.dly:
            return None
        count = length if vox.hits == HITS_ALL else min(vox.hits, length)
        return n if ((n - vox.dly) % length * count) % length < count else None
    if vox.rhy == HALF:  # la ligne de A deux fois plus lentement
        late = n - vox.dly
        if late < 0 or late % 2:
            return None
        m = late // 2
    elif vox.rhy in (GAPS, CALL):  # `DLY` sans effet
        if vox.rhy == CALL and not call_turn(seq, n):
            return None
        m = n
    else:
        m = n - vox.dly
        if m < 0:
            return None
    step = m % length
    return m if _feeds(seq, vox, step) and _kept(seq, vox, step) else None


def call_turn(seq: Sequence, n: int) -> bool:
    """`CALL` : un tour sur deux, le second, B joue à la place de A."""
    return (n // seq.length) % 2 == 1


def shows(seq: Sequence, vox: Vox, position: int, cut: bool = False) -> bool:
    """La position (pad) porte un coup de B, coupures ignorées si `cut`. `HALF` et `CALL`
    courent sur deux tours : la position est allumée si l'un des deux y joue."""
    probe = vox.model_copy(update={"cuts": [False] * STEPS}) if cut else vox
    laps = 2 if vox.rhy in (HALF, CALL) else 1
    first = (vox.dly // seq.length + 1) * seq.length  # passé l'entrée de B
    return any(
        source(seq, probe, first + lap * seq.length + position) is not None for lap in range(laps)
    )


def source_step(seq: Sequence, vox: Vox, position: int) -> int:
    """Pas de A que règle un pad tenu en page `VOX` : celui d'où vient le coup de cette
    position ; en `GAPS`, `EUCL` et `CALL`, le pas de même position."""
    if vox.rhy in (FOLW, ACNT):
        return (position - vox.dly) % seq.length
    if vox.rhy == HALF:
        late = position - vox.dly
        return (late // 2) % seq.length
    return position % seq.length


def degrees(seq: Sequence, vox: Vox, m: int, played: int) -> int:
    """Déplacement de B avant `INT`, en degrés depuis la note de la source. `played` : le
    déplacement de A au pas `m`. `LAST` ne passe pas par ici (B reprend une note de A)."""
    if vox.mel == MIRR:
        return -played
    if vox.mel == PEDL:
        return 0
    if vox.mel == REVR:  # la mélodie lue de la fin d'`OLEN` au début
        span = seq.melody_length
        return seq.degrees(m - m % span + span - 1 - m % span)
    if vox.mel == CHRD:  # la note de l'accord la plus proche, celle du bas à égalité
        tones = [o * 7 + d for o in range(-4, 5) for d in CHORD_DEGREES]
        return min(tones, key=lambda tone: (abs(tone - played), tone))
    return played


def pitch(source_note: int, moved: int, lift: int, scale: Set[int]) -> int:
    """Hauteur de B : source + mélodie de B + registre de sa track."""
    return place(source_note, moved + lift, scale)


def correct(a: int, b: int, downbeat: bool, scale: Set[int]) -> int:
    """`COR`, quand les deux voix attaquent au même pas : B va au degré le plus proche qui
    donne, sur le premier temps de la mesure, une octave ou une quinte ; ailleurs, une
    tierce ou une sixte à la place d'une seconde ou d'une septième. Vers le haut à égalité."""
    gap = (b - a) % 12
    if gap in STRONG or (not downbeat and gap not in ROUGH):
        return b
    wanted = STRONG if downbeat else SWEET
    for reach in range(1, 8):
        for moved in (shift(b, reach, scale), shift(b, -reach, scale)):
            if 0 <= moved <= 127 and (moved - a) % 12 in wanted:
                return moved
    return b
