"""Clock interne (slice 32.C) : les tops d'une DT2 absente, fabriqués à tempo fixe.

Elle rend les mêmes messages que le port de la DT2 (`MidiIn` : `start`, `clock`,
`stop`), datés à leur heure théorique : la boucle de jeu les donne au moteur
par `feed_engine`, comme ceux de la DT2. Le premier top suit le Start d'une
période et porte la position 0 (norme MIDI).
"""

from __future__ import annotations

from mr_brain.midi_io import MidiIn

TICKS_PER_QUARTER = 24
MIN_BPM = 30.0
MAX_BPM = 300.0
MAX_CATCH_UP = 48  # boucle bloquée plus de 2 noires : la clock repart d'ici, sans rafale


class ClockError(Exception):
    """Tempo hors bornes."""


class InternalClock:
    def __init__(self, bpm: float) -> None:
        if not MIN_BPM <= bpm <= MAX_BPM:
            raise ClockError(f"tempo {bpm:g} BPM hors bornes ({MIN_BPM:g} à {MAX_BPM:g})")
        self.bpm = bpm
        self.period_ns = round(60e9 / (bpm * TICKS_PER_QUARTER))
        self.running = False
        self._next_ns = 0

    def set_bpm(self, bpm: float) -> None:
        """Slice 45 : tempo changé en route. Le prochain top garde son heure, les suivants
        prennent la nouvelle période."""
        if not MIN_BPM <= bpm <= MAX_BPM:
            raise ClockError(f"tempo {bpm:g} BPM hors bornes ({MIN_BPM:g} à {MAX_BPM:g})")
        self.bpm = bpm
        self.period_ns = round(60e9 / (bpm * TICKS_PER_QUARTER))

    @property
    def next_tick_ns(self) -> int:
        """Heure du prochain top : celui que l'hôte envoie d'avance au synthé."""
        return self._next_ns

    def start(self, now_ns: int) -> list[MidiIn]:
        self.running = True
        self._next_ns = now_ns + self.period_ns
        return [MidiIn("start", now_ns)]

    def stop(self, now_ns: int) -> list[MidiIn]:
        self.running = False
        return [MidiIn("stop", now_ns)]

    def toggle(self, now_ns: int) -> list[MidiIn]:
        return self.stop(now_ns) if self.running else self.start(now_ns)

    def due(self, now_ns: int) -> list[MidiIn]:
        """Tops échus à `now_ns`, chacun à son heure théorique."""
        if not self.running:
            return []
        if now_ns - self._next_ns > MAX_CATCH_UP * self.period_ns:
            self._next_ns = now_ns
        ticks: list[MidiIn] = []
        while self._next_ns <= now_ns:
            ticks.append(MidiIn("clock", self._next_ns))
            self._next_ns += self.period_ns
        return ticks
