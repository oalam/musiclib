#!/usr/bin/env python3
"""Sonde LIVE REC pour le mode MPC de mr-brain : deux verifications sur la DT2.

1. `channels` : des notes sur les canaux propres des tracks 1, 3 et 5
   (kick, snare, hats) pendant qu'une AUTRE track est active. S'ecrivent-elles
   sur T1, T3 et T5 ? (fiche midi-config : « a verifier », le manuel ne decrit
   que l'AUTO CHANNEL.)
2. `slices` : sur une track en machine SLICE avec `SLICE` = `NOTE`, les notes
   `base`, `base`+1... jouent-elles les tranches 1, 2... et l'enregistrement
   les relit-il a l'identique ?

Comme dt2_midi.py : la DT2 mene, le script attend son Start puis cale chaque
pas sur son horloge (6 clocks par double-croche), un seul passage de 16 pas.
Un Start pendant l'envoi (PREROLL) le relance au pas 1.

Usage:
    python dt2_mpc_probe.py channels
    python dt2_mpc_probe.py slices --channel 5 --base 60
    python dt2_mpc_probe.py slices --channel 5 --base 0 --count 8
"""
from __future__ import annotations

import argparse
import sys
import threading
from typing import Any

from pydantic import BaseModel, Field

from dt2_midi import (
    CLOCKS_PER_STEP,
    SYSEX_WARNING,
    MidiUnavailable,
    close_ports,
    list_ports,
    open_mido_ports,
)

STEPS = 16
GATE_CLOCKS = 3  # note tenue un demi-pas
VELOCITY = 100
AUTO_CHANNEL = 16  # mr-brain/config/default.yaml (midi.auto_channel)


class Hit(BaseModel):
    step: int = Field(ge=1, le=STEPS)
    channel: int = Field(ge=1, le=16)
    note: int = Field(ge=0, le=127)
    label: str


class ProbeError(Exception):
    """Parametres de sonde invalides."""


def channels_hits() -> list[Hit]:
    """Kick T1 aux temps, snare T3 aux 2 et 4, hats T5 aux contretemps ; note 60."""
    hits = [Hit(step=s, channel=1, note=60, label="BD T1") for s in (1, 5, 9, 13)]
    hits += [Hit(step=s, channel=3, note=60, label="SD T3") for s in (5, 13)]
    hits += [Hit(step=s, channel=5, note=60, label="CH T5") for s in (3, 7, 11, 15)]
    return sorted(hits, key=lambda h: (h.step, h.channel))


def slices_hits(channel: int, base: int, count: int) -> list[Hit]:
    """Tranches 1..count, une par pas, sur les `count` premiers pas."""
    if not 1 <= count <= STEPS:
        raise ProbeError(f"count {count} hors 1-{STEPS}")
    if channel == AUTO_CHANNEL:
        raise ProbeError(f"canal {channel} = AUTO CHANNEL : choisir le canal propre de la track")
    if base + count - 1 > 127:
        raise ProbeError(f"notes {base}-{base + count - 1} hors 0-127")
    return [Hit(step=i + 1, channel=channel, note=base + i, label=f"tranche {i + 1}")
            for i in range(count)]


def schedule(hits: list[Hit]) -> dict[int, list[tuple[str, int, int, int]]]:
    """Clock -> messages (type, canal 0-15, note, velocite) ; un seul passage de 16 pas."""
    out: dict[int, list[tuple[str, int, int, int]]] = {}
    for h in hits:
        on = (h.step - 1) * CLOCKS_PER_STEP
        out.setdefault(on, []).append(("note_on", h.channel - 1, h.note, VELOCITY))
        out.setdefault(on + GATE_CLOCKS, []).append(("note_off", h.channel - 1, h.note, 0))
    return out


class Probe:
    """Callback MIDI : attend le Start, envoie au fil des clocks, s'arrete apres 16 pas."""

    def __init__(self, hits: list[Hit]) -> None:
        self.hits = hits
        self._sched = schedule(hits)
        self._total = STEPS * CLOCKS_PER_STEP
        self._clock = -1  # -1 : en attente du Start
        self._lock = threading.Lock()
        self.done = threading.Event()
        self.out: Any = None
        self.warned = False

    def on_message(self, msg: Any) -> None:
        import mido

        kind = getattr(msg, "type", "")
        with self._lock:
            if kind == "sysex" and not self.warned:
                self.warned = True
                print(SYSEX_WARNING, file=sys.stderr)
            if kind == "start" and not self.done.is_set():
                self._all_off()
                self._clock = 0
                print("Start recu : envoi")
                return
            if kind == "stop" and self._clock >= 0:
                self._all_off()
                self._clock = -1
                print("Stop recu avant la fin : relancer [RECORD] + [PLAY]")
                return
            if kind != "clock" or self._clock < 0 or self.out is None:
                return
            for typ, ch, note, vel in self._sched.get(self._clock, []):
                self.out.send(mido.Message(typ, channel=ch, note=note, velocity=vel))
            self._clock += 1
            if self._clock >= self._total:
                self._all_off()
                self._clock = -1
                self.done.set()

    def _all_off(self) -> None:
        if self.out is None:
            return
        import mido

        for h in self.hits:
            self.out.send(mido.Message("note_off", channel=h.channel - 1, note=h.note, velocity=0))


CHECKS = {
    "channels": (
        "Sur la DT2 : track 9 ACTIVE (pas 1, 3 ni 5), T1/T3/T5 vides sur ce pattern,\n"
        "LEN = 16 pas, puis [RECORD] + [PLAY].\n"
        "A noter ensuite : trigs sur T1 (1,5,9,13), T3 (5,13), T5 (3,7,11,15) ?\n"
        "Rien sur la track 9 ? A la relecture, le pattern rejoue-t-il pareil ?"
    ),
    "slices": (
        "Sur la DT2 : la track du canal choisi en machine SLICE, grille de tranches\n"
        "creee (CREATE SLICE GRID), parametre SLICE = NOTE ; une autre track active\n"
        "si le test channels a reussi, sinon cette track active. LEN = 16, [RECORD] + [PLAY].\n"
        "A noter : quelle tranche sonne pour chaque note (base, base+1...) ? Le trig\n"
        "enregistre porte-t-il un lock SLICE (ou une NOTE) et rejoue-t-il la meme tranche ?"
    ),
}


def main() -> int:
    parser = argparse.ArgumentParser(description="Sonde LIVE REC du mode MPC (mr-brain).")
    parser.add_argument("test", choices=sorted(CHECKS))
    parser.add_argument("--channel", type=int, default=5, help="slices : canal de la track (1-15)")
    parser.add_argument("--base", type=int, default=60, help="slices : note de la tranche 1")
    parser.add_argument("--count", type=int, default=8, help="slices : nombre de tranches")
    parser.add_argument("--port", help="port MIDI (defaut : la DT2 si presente)")
    args = parser.parse_args()

    try:
        hits = (channels_hits() if args.test == "channels"
                else slices_hits(args.channel, args.base, args.count))
    except ProbeError as exc:
        print(f"ERREUR : {exc}", file=sys.stderr)
        return 1
    ports = list_ports()
    port = args.port or ports.default
    if port is None:
        print(ports.error or "aucun port MIDI en entree + sortie", file=sys.stderr)
        return 1

    probe = Probe(hits)
    try:
        opened = open_mido_ports(port, probe.on_message)
    except MidiUnavailable as exc:
        print(f"ERREUR : {exc}", file=sys.stderr)
        return 1
    probe.out = opened[1]
    for h in hits:
        print(f"  pas {h.step:2d}  canal {h.channel:2d}  note {h.note:3d}  {h.label}")
    print(CHECKS[args.test])
    print(f"Port : {port}. En attente du Start (Ctrl-C pour annuler).")
    try:
        while not probe.done.wait(0.1):
            pass
        print("16 pas envoyes. Stopper la DT2 et verifier.")
        return 0
    except KeyboardInterrupt:
        print("annule")
        return 1
    finally:
        with probe._lock:
            probe._all_off()
        close_ports(opened)


if __name__ == "__main__":
    raise SystemExit(main())
