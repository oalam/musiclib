"""Séquence du mode ASEQ (slices 30.A à 30.F, SEQUENCEUR.md) : pure, sans horloge ni MIDI.

Deux boucles lues sur le même compte de pas `n` (pas de la division écoulés depuis
le départ du transport) : le rythme (`on`, longueur `length`) dit si le pas joue,
la mélodie (`ofs`, longueur `olen`) de combien de degrés de la gamme la note de
l'arpège est déplacée. La mélodie avance à chaque pas, même sur un silence.

Chaque pas porte aussi un type (`x X r R t T`, vocabulaire des motifs), une durée `DUR`,
une chance `PRB` et une condition `CND` (30.B), gardés sous un pas éteint, et une
accumulation `ACC`, `MAX`, `MOD` (30.F) : des degrés ajoutés à chaque tour du rythme.
"""

from __future__ import annotations

import math
import random
from collections.abc import Set

from pydantic import BaseModel, Field, model_validator

from mr_brain.arp import ACCENT, CHANCE, NOTE, RATCHETS, REST, TIE, shift, ties_after
from mr_brain.timing import Accident, Time

STEPS = 16
OFS_MIN, OFS_MAX = -14, 14  # décalage d'un pas, en degrés de la gamme
TRS_MIN, TRS_MAX = -7, 7  # transposition de toute la ligne, en degrés
AMP_MAX, AMP_STEP = 200, 5  # ampleur de la mélodie, en %
OLEN_SAME = 0  # `=` : la mélodie suit la longueur du rythme
TYPES = (NOTE, ACCENT, *RATCHETS)  # x X r R t T, dans l'ordre de l'encodeur
# Durée d'un pas, en rang : 0 = `=` (le GATE de l'arpège), 1 à 10 = 10 à 100 % du pas,
# 11 à 25 = 2 à 16 pas.
DUR_GATE, DUR_PCT_MAX, DUR_MAX = 0, 10, 25
PRB_STEP = 5  # chance de jouer, en %
# Condition `a:b` : le pas joue au tour `a` de chaque groupe de `b` tours, de 1:1 à 4:4.
CONDITIONS = tuple((a, b) for b in range(1, 5) for a in range(1, b + 1))
RND_STEP = 5  # hasard, en %
# Accumulation d'un pas (30.F) : `ACC` degrés ajoutés par tour, jusqu'à l'écart `MAX` ;
# à la borne, `WRAP` repart de 0, `PEND` fait demi-tour.
ACC_MIN, ACC_MAX = -7, 7
MAX_MIN, MAX_MAX, MAX_DEFAULT = 1, 14, 7
WRAP, PEND = "WRAP", "PEND"
MODES = (WRAP, PEND)  # dans l'ordre de l'encodeur
# `RAND` (30.E), proportions de la maquette, posées sans écoute.
RAND_CELLS = (4, 8, 8)  # longueur de la cellule répétée
RAND_OFS = (0, 0, 0, 0, 1, -1, 2, 2, -2, 3, 4, -3, 7)  # décalages, surtout près de la note tenue
RAND_OLEN = (OLEN_SAME, OLEN_SAME, OLEN_SAME, 3, 5, 6, 7, 12)
RAND_PRB = (50, 75)
RAND_CND = ((1, 2), (2, 2), (1, 4))


def _clamp(value: int, low: int, high: int) -> int:
    return max(low, min(high, value))


def pad_step(pad: int) -> int:
    """Pas (0 à 15) du pad imprimé 1 à 16 : pas 1 en haut à gauche, une rangée par temps."""
    return (3 - (pad - 1) // 4) * 4 + (pad - 1) % 4


def place(note: int, degrees: int, scale: Set[int]) -> int:
    """`note` déplacée de `degrees` dans la gamme, ramenée par octaves dans 0-127."""
    moved = shift(note, degrees, scale)
    while moved > 127:
        moved -= 12
    while moved < 0:
        moved += 12
    return moved


class Sequence(BaseModel):
    on: list[bool] = Field(default_factory=lambda: [True] * STEPS)
    ofs: list[int] = Field(default_factory=lambda: [0] * STEPS)
    length: int = Field(STEPS, ge=1, le=STEPS)
    typ: list[str] = Field(default_factory=lambda: [NOTE] * STEPS)
    dur: list[int] = Field(default_factory=lambda: [DUR_GATE] * STEPS)
    prb: list[int] = Field(default_factory=lambda: [100] * STEPS)
    cnd: list[int] = Field(default_factory=lambda: [0] * STEPS)  # rang dans CONDITIONS
    acc: list[int] = Field(default_factory=lambda: [0] * STEPS)
    acc_max: list[int] = Field(default_factory=lambda: [MAX_DEFAULT] * STEPS)
    acc_mod: list[str] = Field(default_factory=lambda: [WRAP] * STEPS)
    olen: int = Field(OLEN_SAME, ge=0, le=STEPS)
    trs: int = Field(0, ge=TRS_MIN, le=TRS_MAX)
    amp: int = Field(100, ge=0, le=AMP_MAX)
    rnd: int = Field(0, ge=0, le=100)  # hasard joué, jamais écrit dans les pas
    rot: int = Field(0, ge=0, lt=STEPS)  # rotation affichée, depuis le dernier `PLS`
    time: Time = Field(default_factory=Time)  # page `TIME` (30.I) : groove et accidents

    @model_validator(mode="after")
    def _steps(self) -> Sequence:
        """Séquence relue d'un fichier (session, banque) : 16 pas, chaque réglage borné."""
        rows: tuple[list[bool] | list[int] | list[str], ...] = (
            *(self.on, self.ofs, self.typ, self.dur, self.prb, self.cnd),
            *(self.acc, self.acc_max, self.acc_mod),
        )
        if any(len(row) != STEPS for row in rows):
            raise ValueError(f"séquence : {STEPS} pas attendus")
        if any(kind not in TYPES for kind in self.typ):
            raise ValueError(f"séquence : type de pas inconnu ({''.join(TYPES)} attendus)")
        if any(mode not in MODES for mode in self.acc_mod):
            raise ValueError(f"séquence : mode d'accumulation inconnu ({WRAP} ou {PEND} attendu)")
        bounds = (
            (self.ofs, OFS_MIN, OFS_MAX),
            (self.dur, DUR_GATE, DUR_MAX),
            (self.prb, 0, 100),
            (self.cnd, 0, len(CONDITIONS) - 1),
            (self.acc, ACC_MIN, ACC_MAX),
            (self.acc_max, MAX_MIN, MAX_MAX),
        )
        if any(not low <= value <= high for row, low, high in bounds for value in row):
            raise ValueError("séquence : réglage d'un pas hors bornes")
        return self

    @property
    def melody_length(self) -> int:
        return self.olen or self.length

    @property
    def cycle(self) -> int:
        """Pas avant le retour au point de départ : ppcm des deux longueurs."""
        return math.lcm(self.length, self.melody_length)

    def during(self, fx: Accident) -> Sequence:
        """La séquence telle qu'elle joue pendant l'accident `fx` (30.I) : boucle raccourcie,
        coups tournés ou répartis autrement. Les pas écrits ne bougent pas : c'est une vue,
        à lire sans l'éditer."""
        on = list(self.on)
        for i in range(self.length):
            if fx.rot:
                on[i] = self.on[(i - fx.rot) % self.length]
            elif fx.pulses is not None:
                on[i] = (i * fx.pulses) % self.length < fx.pulses
        return self.model_copy(update={"length": fx.length or self.length, "on": on})

    def plays(self, n: int) -> bool:
        return self.on[n % self.length]

    def slot(self, step: int) -> int:
        """Rang du décalage que règle le pad du pas `step` : celui du premier tour."""
        return step % self.melody_length

    def degrees(self, n: int) -> int:
        """Déplacement du pas `n` : son décalage à l'ampleur `amp`, plus la transposition
        et l'accumulation du pas à ce tour."""
        scaled = self.ofs[n % self.melody_length] * self.amp / 100
        moved = int(math.copysign(math.floor(abs(scaled) + 0.5), scaled))
        return moved + self.trs + self.accumulated(n)

    def accumulated(self, n: int) -> int:
        """Accumulation du pas `n` (30.F) : `ACC` degrés de plus à chaque tour du rythme
        (`n // length`, compté depuis le départ du transport), sans dépasser l'écart `MAX`.
        `ACC` +1, `MAX` 7 : 0 à +7, soit 8 tours. À la borne, `WRAP` repart de 0, `PEND`
        redescend tour par tour."""
        step = n % self.length
        per = abs(self.acc[step])
        if per == 0:
            return 0
        values = self.acc_max[step] // per + 1  # valeurs prises, 0 compris
        lap = n // self.length
        if self.acc_mod[step] == WRAP or values < 2:
            rank = lap % values
        else:
            period = 2 * (values - 1)
            rank = lap % period
            rank = period - rank if rank >= values else rank
        return rank * self.acc[step]

    @property
    def pulses(self) -> int:
        """Pas allumés dans la boucle du rythme."""
        return sum(self.on[: self.length])

    def kind(self, n: int) -> str:
        return self.typ[n % self.length]

    def due(self, n: int) -> bool:
        """Condition du pas `n` : les tours se comptent en longueurs de `length`."""
        a, b = CONDITIONS[self.cnd[n % self.length]]
        return (n // self.length) % b == a - 1

    def chance(self, n: int) -> int:
        return self.prb[n % self.length]

    def dur_pct(self, step: int) -> int | None:
        """Durée du pas en % de pas (par coup d'un ratchet) ; None : `=` ou durée en pas."""
        rank = self.dur[step]
        return rank * 10 if DUR_GATE < rank <= DUR_PCT_MAX else None

    def dur_steps(self, step: int) -> int:
        """Durée du pas en pas entiers : 2 à 16, ou 1 s'il est réglé en % ou sur `=`."""
        return max(1, self.dur[step] - DUR_PCT_MAX + 1)

    def span(self, step: int) -> int:
        """Pas que la note tient vraiment : sa durée, coupée par le prochain pas allumé."""
        gap = 1
        while gap < self.length and not self.on[(step + gap) % self.length]:
            gap += 1
        return min(self.dur_steps(step), gap)

    def dur_label(self, step: int) -> str:
        pct = self.dur_pct(step)
        if pct is not None:
            return f"{pct}%"
        return "=" if self.dur[step] == DUR_GATE else f"{self.dur_steps(step)}S"

    def cnd_label(self, step: int) -> str:
        a, b = CONDITIONS[self.cnd[step]]
        return f"{a}:{b}"

    # --- édition : chaque réglage rend sa nouvelle valeur ---------------------------

    def toggle(self, step: int) -> bool:
        self.on[step] = not self.on[step]
        return self.on[step]

    def turn_ofs(self, step: int, delta: int) -> int:
        slot = self.slot(step)
        self.ofs[slot] = _clamp(self.ofs[slot] + delta, OFS_MIN, OFS_MAX)
        return self.ofs[slot]

    def turn_length(self, delta: int) -> int:
        self.length = _clamp(self.length + delta, 1, STEPS)
        return self.length

    def turn_olen(self, delta: int) -> int:
        self.olen = _clamp(self.olen + delta, OLEN_SAME, STEPS)
        return self.olen

    def turn_trs(self, delta: int) -> int:
        self.trs = _clamp(self.trs + delta, TRS_MIN, TRS_MAX)
        return self.trs

    def turn_amp(self, delta: int) -> int:
        self.amp = _clamp(self.amp + AMP_STEP * delta, 0, AMP_MAX)
        return self.amp

    def turn_typ(self, step: int, delta: int) -> str:
        self.typ[step] = TYPES[_clamp(TYPES.index(self.typ[step]) + delta, 0, len(TYPES) - 1)]
        return self.typ[step]

    def turn_dur(self, step: int, delta: int) -> str:
        self.dur[step] = _clamp(self.dur[step] + delta, DUR_GATE, DUR_MAX)
        return self.dur_label(step)

    def turn_prb(self, step: int, delta: int) -> int:
        self.prb[step] = _clamp(self.prb[step] + PRB_STEP * delta, 0, 100)
        return self.prb[step]

    def turn_cnd(self, step: int, delta: int) -> str:
        self.cnd[step] = _clamp(self.cnd[step] + delta, 0, len(CONDITIONS) - 1)
        return self.cnd_label(step)

    def turn_acc(self, step: int, delta: int) -> int:
        self.acc[step] = _clamp(self.acc[step] + delta, ACC_MIN, ACC_MAX)
        return self.acc[step]

    def turn_acc_max(self, step: int, delta: int) -> int:
        self.acc_max[step] = _clamp(self.acc_max[step] + delta, MAX_MIN, MAX_MAX)
        return self.acc_max[step]

    def turn_acc_mod(self, step: int, delta: int) -> str:
        rank = _clamp(MODES.index(self.acc_mod[step]) + delta, 0, len(MODES) - 1)
        self.acc_mod[step] = MODES[rank]
        return self.acc_mod[step]

    def reset_step(self, step: int) -> None:
        """ERASE tenu + pad : le pas revient à `x`, allumé, sans décalage, accumulation ni
        réglage."""
        self.on[step], self.typ[step], self.dur[step] = True, NOTE, DUR_GATE
        self.prb[step], self.cnd[step] = 100, 0
        self.acc[step], self.acc_max[step], self.acc_mod[step] = 0, MAX_DEFAULT, WRAP
        self.ofs[self.slot(step)] = 0

    def copy_step(self, source: int, target: int) -> None:
        """Tout le pas `source` sur `target`. Le décalage n'est copié que si la mélodie suit
        le rythme (`OLEN` à `=`) : sinon il est partagé par plusieurs pas."""
        self.on[target], self.typ[target] = self.on[source], self.typ[source]
        self.dur[target], self.prb[target] = self.dur[source], self.prb[source]
        self.cnd[target] = self.cnd[source]
        self.acc[target], self.acc_max[target] = self.acc[source], self.acc_max[source]
        self.acc_mod[target] = self.acc_mod[source]
        if self.olen == OLEN_SAME:
            self.ofs[self.slot(target)] = self.ofs[self.slot(source)]

    def take_motif(self, steps: str) -> None:
        """`MOT` (30.C) : le motif d'arpège `steps` copié dans le rythme : allumés, types,
        durées et longueur. Les décalages restent. Une liée devient de la durée (`X---` :
        un `X` de 4 pas, puis trois pas éteints), un `?` un `x` de `PRB` 50 %."""
        self.length, self.rot = len(steps), 0
        for i, kind in enumerate(steps):
            self.on[i] = kind not in (REST, TIE)
            if not self.on[i]:
                continue
            self.typ[i] = NOTE if kind == CHANCE else kind
            self.prb[i] = 50 if kind == CHANCE else 100
            ties = ties_after(steps, i)
            self.dur[i] = DUR_PCT_MAX + ties if ties else DUR_GATE

    def turn_rnd(self, delta: int) -> int:
        self.rnd = _clamp(self.rnd + RND_STEP * delta, 0, 100)
        return self.rnd

    def turn_pulses(self, delta: int) -> int:
        """`PLS` : ce nombre de coups répartis au plus égal dans `length` (euclidien). Seul
        l'état allumé ou éteint change ; types et décalages restent en place."""
        count = _clamp(self.pulses + delta, 0, self.length)
        for i in range(self.length):
            self.on[i] = (i * count) % self.length < count
        self.rot = 0
        return count

    def turn_rot(self, delta: int) -> int:
        """`ROT` : les pas allumés tournent de `delta` crans dans `length`, sans fin."""
        lit = self.on[: self.length]
        for i in range(self.length):
            self.on[i] = lit[(i - delta) % self.length]
        self.rot = (self.rot + delta) % self.length
        return self.rot


def generate(seq: Sequence, rng: random.Random) -> Sequence:
    """`RAND` : une nouvelle ligne, les réglages de la séquence (`LEN`, `TRS`, `AMP`, `RND`,
    page `TIME`) gardés. Une cellule de 4 ou 8 pas au rythme réparti comme `PLS`, répétée
    avec quelques variations ; le pas 1 allumé, accentué, sur la note tenue. Quelques notes
    longues dans les trous, parfois un ratchet, un `PRB`, un `CND`, et une mélodie plus
    courte."""
    new = Sequence(length=seq.length, trs=seq.trs, amp=seq.amp, rnd=seq.rnd)
    new.time = seq.time.model_copy()
    cell = rng.choice(RAND_CELLS)
    count = max(2, round(cell * (0.35 + rng.random() * 0.35)))
    turn = rng.randrange(cell)
    lit, offsets, degree = [], [], 0
    for i in range(cell):
        lit.append(((i - turn) % cell * count) % cell < count)
        if rng.random() < 0.6:
            degree = rng.choice(RAND_OFS)
        offsets.append(degree)
    for i in range(STEPS):
        again = i >= cell  # les reprises de la cellule varient un peu
        new.on[i] = lit[i % cell] != (again and rng.random() < 0.12)
        new.ofs[i] = rng.choice(RAND_OFS) if again and rng.random() < 0.2 else offsets[i % cell]
        if rng.random() < (0.35 if i % 4 == 2 else 0.12):
            new.typ[i] = ACCENT
    new.on[0], new.ofs[0], new.typ[0] = True, 0, ACCENT
    hits = [i for i in range(new.length) if new.on[i]]
    for i in hits:
        gap = 1
        while gap < new.length and not new.on[(i + gap) % new.length]:
            gap += 1
        if gap >= 2 and rng.random() < 0.35:  # note longue : elle remplit son trou, 4 pas au plus
            new.dur[i] = DUR_PCT_MAX + min(gap, 4) - 1
    rest = hits[1:]
    if rest and rng.random() < 0.4:
        new.typ[rng.choice(rest)] = "r"
    if rest and rng.random() < 0.4:
        new.prb[rng.choice(rest)] = rng.choice(RAND_PRB)
    if rest and rng.random() < 0.3:
        new.cnd[rng.choice(rest)] = CONDITIONS.index(rng.choice(RAND_CND))
    new.olen = rng.choice(RAND_OLEN)
    return new
