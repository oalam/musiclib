"""Page `TIME` d'ASEQ (slice 30.I, SEQUENCEUR.md « Faire bouger le rythme ») : pur.

Deux choses, sans horloge ni MIDI :

- le **groove** : un retard (ou une avance) et une vélocité par quart de temps, dosés par
  `AMT` ;
- l'**accident** : à la fin de chaque groupe de `EVRY` mesures, pendant `HOLD`, la boucle
  change de longueur, de rotation, de division ou de nombre de coups. Il part d'un pas 1
  et finit sur une barre de mesure.

Le calcul est celui de la maquette `docs/maquette-aseq.html`. Rien n'est tiré à la volée :
le hasard dépend du rang du groupe de mesures (ou du pas), les mêmes mesures redonnent les
mêmes accidents.
"""

from __future__ import annotations

import math
from dataclasses import dataclass

from pydantic import BaseModel, Field, model_validator

from mr_brain.clock import TICKS_PER_BAR, TICKS_PER_BEAT, TICKS_PER_STEP
from mr_brain.repeat import DIVISIONS

OFF = "OFF"
HUMN = "HUMN"
# Groove : par quart de temps, (décalage en fraction de double croche, vélocité). Valeurs
# de la maquette, posées sans écoute sur la DT2. `HUMN` : tiré par pas.
GROOVES: dict[str, tuple[tuple[float, ...], tuple[float, ...]] | None] = {
    OFF: ((0, 0, 0, 0), (1, 1, 1, 1)),
    "TRIB": ((0, 0.06, 0, 0.1), (1, 0.5, 0.8, 0.6)),
    "GALO": ((0, 0, 0.1, -0.08), (1, 0.3, 0.85, 0.95)),
    "PUSH": ((0, -0.08, -0.12, -0.06), (1, 0.75, 0.95, 0.7)),
    "DRAG": ((0, 0.1, 0.14, 0.08), (1, 0.7, 0.9, 0.65)),
    HUMN: None,
}
GROOVE_NAMES = tuple(GROOVES)  # dans l'ordre de l'encodeur
HUMN_SPREAD, HUMN_FLOOR = 0.2, 0.7  # écart total en double croche, vélocité la plus basse
AMT_STEP = 5
RAND, SINE, RAMP = "RAND", "SINE", "RAMP"
SOURCES = (OFF, RAND, SINE, RAMP)
SINE_CYCLE, RAMP_STAIRS = 8, 4  # en accidents
HOLDS: dict[str, float] = {"1/2": 0.5, "1": 1.0, "2": 2.0, "4": 4.0}  # en mesures
HOLD_NAMES = tuple(HOLDS)
EVERY = (2, 4, 8, 16)  # en mesures
LEN, ROT, DIV, PLS, ANY = "LEN", "ROT", "DIV", "PLS", "ANY"
DESTS = (LEN, ROT, DIV, PLS, ANY)
DPTH_MIN, DPTH_STEP = 5, 5
LENGTHS = (14, 12, 10, 7, 6, 5, 3)  # longueurs d'un accident `LEN`, de la plus douce
ROT_REACH = PLS_REACH = 6  # crans de rotation, coups ajoutés ou retirés à `DPTH` 100 %
DIV_REACH = 2  # divisions d'écart à `DPTH` 100 %
DIVISION_NAMES = tuple(name for name, _ in DIVISIONS)
FAST = DIVISION_NAMES.index("1/32")  # à partir d'ici, rare avec `SRC` à `RAND`
FAST_ODDS = 0.25
TRIPLET = DIVISION_NAMES.index("1/16T")  # repli d'une accélération refusée


def _clamp(value: int, low: int, high: int) -> int:
    return max(low, min(high, value))


def _pick[T](options: tuple[T, ...], current: T, delta: int) -> T:
    return options[_clamp(options.index(current) + delta, 0, len(options) - 1)]


def _half_up(value: float) -> int:
    """Arrondi de la maquette (`Math.round`), pour des valeurs positives."""
    return math.floor(value + 0.5)


def noise(n: int, salt: int) -> float:
    """Hasard rejouable de la maquette : entre 0 et 1, le même pour les mêmes `n`, `salt`."""
    x = math.sin(n * 127.1 + salt * 311.7) * 43758.5453
    return x - math.floor(x)


class Time(BaseModel):
    """Réglages de la page `TIME`, encodeurs 2 à 8 (le 1, `SWNG`, est le swing du Pi)."""

    grv: str = OFF
    amt: int = Field(60, ge=0, le=100)
    src: str = OFF
    hold: str = "1"
    evry: int = 4
    dest: str = LEN
    dpth: int = Field(60, ge=DPTH_MIN, le=100)

    @model_validator(mode="after")
    def _known(self) -> Time:
        if self.grv not in GROOVES or self.src not in SOURCES or self.dest not in DESTS:
            raise ValueError("page TIME : groove, source ou destination inconnus")
        if self.hold not in HOLDS or self.evry not in EVERY:
            raise ValueError("page TIME : HOLD ou EVRY inconnu")
        return self

    def turn_grv(self, delta: int) -> str:
        self.grv = _pick(GROOVE_NAMES, self.grv, delta)
        return self.grv

    def turn_amt(self, delta: int) -> int:
        self.amt = _clamp(self.amt + AMT_STEP * delta, 0, 100)
        return self.amt

    def turn_src(self, delta: int) -> str:
        self.src = _pick(SOURCES, self.src, delta)
        return self.src

    def turn_hold(self, delta: int) -> str:
        self.hold = _pick(HOLD_NAMES, self.hold, delta)
        return self.hold

    def turn_evry(self, delta: int) -> int:
        self.evry = _pick(EVERY, self.evry, delta)
        return self.evry

    def turn_dest(self, delta: int) -> str:
        self.dest = _pick(DESTS, self.dest, delta)
        return self.dest

    def turn_dpth(self, delta: int) -> int:
        self.dpth = _clamp(self.dpth + DPTH_STEP * delta, DPTH_MIN, 100)
        return self.dpth

    @property
    def span(self) -> float:
        """Durée de l'accident, en mesures : `HOLD`, sans dépasser `EVRY`."""
        return min(HOLDS[self.hold], float(self.evry))


@dataclass(frozen=True, slots=True)
class Accident:
    """Ce qui change pendant un accident. `origin` : son pas 1, en ticks depuis le Start."""

    k: int  # rang du groupe de `EVRY` mesures
    origin: float
    label: str  # à l'écran : `SIG 7/16`, `ROT +3`, `DIV 1/32`, `PLS 9`
    length: int | None = None
    rot: int = 0
    division: str | None = None
    pulses: int | None = None


def feel(time: Time, position: float, step: int) -> tuple[float, float]:
    """Groove du pas à `position` (ticks) : (décalage en ticks, facteur de vélocité).
    `step` : rang du pas, clé du tirage de `HUMN`."""
    if time.grv == OFF:
        return 0.0, 1.0
    shape = GROOVES[time.grv]
    if shape is None:
        late = (noise(step, 21) - 0.5) * HUMN_SPREAD
        loud = HUMN_FLOOR + (1 - HUMN_FLOOR) * noise(step, 22)
    else:
        quarter = int(position % TICKS_PER_BEAT / TICKS_PER_STEP + 1e-9)
        late, loud = shape[0][quarter], shape[1][quarter]
    dose = time.amt / 100
    return late * TICKS_PER_STEP * dose, 1 + (loud - 1) * dose


def drive(time: Time, k: int) -> float:
    """Valeur de `SRC` pour l'accident `k`, de -1 à 1."""
    if time.src == RAND:
        return (-1 if noise(k, 12) < 0.5 else 1) * (0.35 + 0.65 * noise(k, 11))
    if time.src == SINE:
        return round(math.sin(2 * math.pi * (k + 1) / SINE_CYCLE), 2)
    if time.src == RAMP:
        return (k % RAMP_STAIRS + 1) / RAMP_STAIRS
    return 0.0


def group(time: Time, bar: float) -> int | None:
    """Rang du groupe de mesures dont l'accident couvre `bar` (mesures depuis le Start,
    0 = la première) ; None hors d'un accident."""
    if time.src == OFF or bar % time.evry < time.evry - time.span - 1e-6:
        return None
    return int(bar / time.evry + 1e-9)


def accident(time: Time, k: int, length: int, pulses: int, division: str) -> Accident | None:
    """L'accident du groupe `k` pour une boucle de `length` pas dont `pulses` allumés, jouée
    en `division`. None : rien ne change cette fois (sinus à zéro, valeur déjà en place)."""
    amount = drive(time, k) * time.dpth / 100
    if not amount:
        return None
    size, sign = abs(amount), -1 if amount < 0 else 1
    dest = time.dest
    if dest == ANY:
        rank = int(noise(k, 13) * 4) if time.src == RAND else k % 4
        dest = DESTS[rank]
    origin = (k * time.evry + time.evry - time.span) * TICKS_PER_BAR
    if dest == LEN:
        shorter = [x for x in LENGTHS if x < length]
        if not shorter:
            return None
        new = shorter[min(len(shorter) - 1, int(size * len(shorter)))]
        return Accident(k, origin, f"SIG {new}{division[1:]}", length=new)
    if dest == ROT:
        turn = sign * max(1, _half_up(size * ROT_REACH))
        return Accident(k, origin, f"ROT {turn:+d}", rot=turn)
    if dest == DIV:
        here = DIVISION_NAMES.index(division)
        there = _clamp(here + sign * max(1, _half_up(size * DIV_REACH)), 0, len(DIVISIONS) - 1)
        if time.src == RAND and there >= FAST and there > here and noise(k, 14) >= FAST_ODDS:
            there = TRIPLET if here < TRIPLET else here - 1
        if there == here:
            return None
        return Accident(k, origin, f"DIV {DIVISION_NAMES[there]}", division=DIVISION_NAMES[there])
    count = _clamp(pulses + sign * max(1, _half_up(size * PLS_REACH)), 1, length)
    if count == pulses:
        return None
    return Accident(k, origin, f"PLS {count}", pulses=count)


def accident_at(time: Time, bar: float, length: int, pulses: int, division: str) -> Accident | None:
    """L'accident en cours à `bar` (mesures depuis le Start), s'il y en a un."""
    k = group(time, bar)
    return None if k is None else accident(time, k, length, pulses, division)
