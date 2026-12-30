"""Ports MIDI de la DT2 (mido + python-rtmidi : CoreMIDI sur Mac, ALSA sur Pi)."""

from __future__ import annotations

import queue
import time
from collections.abc import Callable
from dataclasses import dataclass
from typing import Any, Literal

import mido

from mr_brain.clock import ClockTracker
from mr_brain.engine import (
    Aftertouch,
    ControlChange,
    Engine,
    MidiOut,
    NoteOff,
    NoteOn,
    PitchBend,
    ProgramChange,
)
from mr_brain.remote import CHANNEL as REMOTE_CHANNEL
from mr_brain.remote import PatchSysex, Remote
from mr_brain.transit import CHANNEL as TRANSIT_CHANNEL
from mr_brain.transit import Transit

InKind = Literal[
    "clock",
    "start",
    "continue",
    "stop",
    "sysex",
    "program_change",
    "control_change",
    "note_on",  # 34.A : ce qu'une track MIDI de la DT2 émet, à relayer au synthé
    "note_off",
    "pitchwheel",
    "aftertouch",
]


@dataclass(frozen=True, slots=True)
class MidiIn:
    """Message reçu de la DT2, horodaté dans le callback rtmidi."""

    kind: InKind
    t_ns: int
    data: tuple[int, ...] = ()


@dataclass(frozen=True, slots=True)
class Realtime:
    """Message temps réel envoyé au synthé : clock interne (slice 32.C) ou clock de la
    DT2 relayée (slice 33.A)."""

    kind: Literal["clock", "start", "continue", "stop"]


@dataclass(frozen=True, slots=True)
class ToSynth:
    """Message de la DT2 recopié tel quel vers le port du synthé, sur son canal (34.A)."""

    msg: MidiOut


Wire = MidiOut | Realtime | ToSynth  # tout ce qui part sur un port de sortie


class MidiError(Exception):
    """Backend absent ou port DT2 inutilisable."""


class MidiPortNotFoundError(MidiError):
    """Aucun port MIDI ne porte le nom attendu : DT2 débranchée ou éteinte."""


def output_names() -> list[str]:
    try:
        return list(mido.get_output_names())
    except Exception as exc:  # backend rtmidi absent ou CoreMIDI en erreur
        raise MidiError(f"backend MIDI indisponible : {exc}") from exc


def input_names() -> list[str]:
    try:
        return list(mido.get_input_names())
    except Exception as exc:
        raise MidiError(f"backend MIDI indisponible : {exc}") from exc


def find_port(hint: str, names: list[str] | None = None) -> str:
    names = output_names() if names is None else names
    for name in names:
        if hint.lower() in name.lower():
            return name
    raise MidiPortNotFoundError(f"aucun port contenant {hint!r} ; vus : {names or 'aucun'}")


def to_mido(msg: Wire) -> Any:
    if isinstance(msg, Realtime):
        return mido.Message(msg.kind)
    if isinstance(msg, NoteOn):
        return mido.Message("note_on", channel=msg.channel, note=msg.note, velocity=msg.velocity)
    if isinstance(msg, NoteOff):
        return mido.Message("note_off", channel=msg.channel, note=msg.note, velocity=0)
    if isinstance(msg, ControlChange):
        return mido.Message(
            "control_change", channel=msg.channel, control=msg.control, value=msg.value
        )
    if isinstance(msg, PitchBend):
        return mido.Message("pitchwheel", channel=msg.channel, pitch=msg.pitch)
    if isinstance(msg, Aftertouch):
        return mido.Message("aftertouch", channel=msg.channel, value=msg.value)
    if isinstance(msg, Remote):  # commande de la MK2 vers l'app du synthé (34.C)
        return mido.Message(
            "control_change", channel=REMOTE_CHANNEL - 1, control=msg.control, value=msg.value
        )
    if isinstance(msg, PatchSysex):  # patch demandé à l'app par son nom (39.A)
        return mido.Message("sysex", data=msg.data)
    if isinstance(msg, Transit):  # commande de la MK2 vers l'app miss-track (35.B)
        return mido.Message(
            "control_change", channel=TRANSIT_CHANNEL, control=msg.control, value=msg.value
        )
    assert isinstance(msg, ProgramChange)
    return mido.Message("program_change", channel=msg.channel, program=msg.program)


class Dt2Out:
    def __init__(self, port: Any) -> None:
        self._port = port

    @classmethod
    def open(cls, hint: str) -> Dt2Out:
        name = find_port(hint)
        try:
            return cls(mido.open_output(name))
        except OSError as exc:
            raise MidiError(f"ouverture de {name!r} impossible : {exc}") from exc

    def send(self, msg: Wire) -> None:
        self._port.send(to_mido(msg))

    def close(self) -> None:
        self._port.close()


class Router:
    """Deux destinations. Le canal d'un message du moteur vaut track - 1 : il part vers
    `dt2`, sur ce canal. Vont au synthé : le temps réel, les commandes de la MK2 pour
    l'app (`Remote`, 34.C), ce que la DT2 émet et qu'on lui recopie (`ToSynth`, 34.A), et
    le bend et la pression des tracks `channels`, en double.
    Un port absent (`None`) : le message est perdu, sans erreur.

    `play --synth` passe le port du synthé aux deux places : les 16 tracks y jouent sur
    leur canal, comme en slice 32. `direct` (`play --synth --port`) : les notes des
    tracks `channels` vont au synthé seul, sans passer par la DT2."""

    def __init__(
        self,
        dt2: Dt2Out | None,
        synth: Dt2Out | None,
        channels: tuple[int, int],
        trackz: Dt2Out | None = None,
        direct: bool = False,
    ) -> None:
        self._direct = direct
        self._dt2 = dt2
        self._synth = synth
        self._trackz = trackz  # port virtuel `mr-brain trackz`, pour l'app miss-track (35.B)
        self._channels = channels  # de 1 à 16, comme dans la config

    def send(self, msg: Wire) -> None:
        if isinstance(msg, ToSynth):
            port, msg = self._synth, msg.msg
        elif isinstance(msg, Realtime | Remote | PatchSysex):  # commandes pour l'app (34.C, 39.A)
            port = self._synth
        elif isinstance(msg, Transit):  # 35.B : transition, vers l'app miss-track
            port = self._trackz
        elif (
            self._direct and isinstance(msg, NoteOn | NoteOff) and msg.channel + 1 in self._channels
        ):
            port = self._synth  # jouée en direct : la DT2 ne la voit pas
        else:
            port = self._dt2
            # 34.A : bend et pression joués sur une track du synthé. La DT2 ne les renvoie
            # pas (sonde A) : ils partent aussi au synthé. Les notes, elles, reviennent.
            direct = isinstance(msg, PitchBend | Aftertouch) and msg.channel + 1 in self._channels
            if direct and self._synth is not None and self._synth is not port:
                self._synth.send(msg)
        if port is not None:
            port.send(msg)


def relay(ev: MidiIn, channels: tuple[int, ...] = ()) -> Realtime | ToSynth | None:
    """Ce que la DT2 émet et que le synthé doit recevoir. Tops et transport (33.A). Depuis
    la 34.A : les Program Change, quel que soit leur canal, et ce qui sort des tracks MIDI
    sur les canaux `channels` des parties (de 1 à 16) : notes, CC, bend, pression."""
    if ev.kind == "program_change":
        return ToSynth(ProgramChange(*ev.data))
    if ev.kind in _RELAYED and ev.data and ev.data[0] + 1 in channels:
        return ToSynth(_RELAYED[ev.kind](*ev.data))
    if ev.kind == "clock":
        return Realtime("clock")
    if ev.kind == "start":
        return Realtime("start")
    if ev.kind == "continue":
        return Realtime("continue")
    if ev.kind == "stop":
        return Realtime("stop")
    return None


_RELAYED: dict[str, Callable[..., MidiOut]] = {
    "note_on": NoteOn,  # vélocité 0 comprise : la DT2 éteint ses notes ainsi
    "note_off": NoteOff,
    "control_change": ControlChange,
    "pitchwheel": PitchBend,
    "aftertouch": Aftertouch,
}


class VirtualOut(Dt2Out):
    """Port de sortie virtuel créé par mr-brain, qu'une autre app écoute (`mr-brain trackz`)."""

    @classmethod
    def open(cls, name: str) -> VirtualOut:
        try:
            return cls(mido.open_output(name, virtual=True))
        except Exception as exc:  # backend sans port virtuel, CoreMIDI ou ALSA en erreur
            raise MidiError(f"création du port virtuel {name!r} impossible : {exc}") from exc


class VirtualSysexIn:
    """Port d'entrée virtuel créé par mr-brain, où une autre app écrit des SysEx
    (`mr-brain trackz` : les écrans dessinés par miss-track). Le callback ne fait qu'empiler."""

    def __init__(self, port: Any, inbox: queue.SimpleQueue[tuple[int, ...]]) -> None:
        self._port = port
        self.inbox = inbox

    @classmethod
    def open(cls, name: str) -> VirtualSysexIn:
        inbox: queue.SimpleQueue[tuple[int, ...]] = queue.SimpleQueue()

        def callback(msg: Any) -> None:
            if msg.type == "sysex":
                inbox.put(tuple(msg.data))

        try:
            return cls(mido.open_input(name, virtual=True, callback=callback), inbox)
        except Exception as exc:  # backend sans port virtuel, CoreMIDI ou ALSA en erreur
            raise MidiError(f"création du port virtuel {name!r} impossible : {exc}") from exc

    def drain(self) -> list[tuple[int, ...]]:
        """SysEx reçus depuis le dernier appel, sans F0 ni F7."""
        out: list[tuple[int, ...]] = []
        while True:
            try:
                out.append(self.inbox.get_nowait())
            except queue.Empty:
                return out

    def close(self) -> None:
        self._port.close()


class SysexIn(VirtualSysexIn):
    """Port d'entrée d'une autre app, ouvert par son nom : ses SysEx (34.D : les écrans
    dessinés par miss-tables), sans F0 ni F7, et ses notes et CC de canal (40.D), octets
    bruts."""

    @classmethod
    def open(cls, hint: str) -> SysexIn:
        name = find_port(hint, input_names())
        inbox: queue.SimpleQueue[tuple[int, ...]] = queue.SimpleQueue()

        def callback(msg: Any) -> None:
            if msg.type == "sysex":
                inbox.put(tuple(msg.data))
            elif msg.type in ("note_on", "note_off", "control_change"):
                # 40.D : notes et CC des séquences SEQ des tracks de la DT2, à relayer ;
                # l'octet d'état (0x80 et plus) les distingue d'un SysEx (0x7D en tête)
                inbox.put(tuple(msg.bytes()))

        try:
            return cls(mido.open_input(name, callback=callback), inbox)
        except OSError as exc:
            raise MidiError(f"ouverture de {name!r} impossible : {exc}") from exc


class Dt2In:
    """Entrée DT2 : le callback ne fait qu'horodater et empiler (fil MIDI in de la SPEC)."""

    KINDS: frozenset[str] = frozenset(InKind.__args__)  # type: ignore[attr-defined]

    def __init__(self, port: Any, inbox: queue.SimpleQueue[MidiIn]) -> None:
        self._port = port
        self.inbox = inbox

    @classmethod
    def open(cls, hint: str) -> Dt2In:
        name = find_port(hint, input_names())
        inbox: queue.SimpleQueue[MidiIn] = queue.SimpleQueue()

        def callback(msg: Any) -> None:
            t = time.perf_counter_ns()
            if msg.type in cls.KINDS:
                data: tuple[int, ...] = ()
                if msg.type == "sysex":
                    data = tuple(msg.data)
                elif msg.type == "program_change":
                    data = (msg.channel, msg.program)
                elif msg.type == "control_change":
                    data = (msg.channel, msg.control, msg.value)
                elif msg.type == "note_on":
                    data = (msg.channel, msg.note, msg.velocity)
                elif msg.type == "note_off":
                    data = (msg.channel, msg.note)
                elif msg.type == "pitchwheel":
                    data = (msg.channel, msg.pitch)
                elif msg.type == "aftertouch":
                    data = (msg.channel, msg.value)
                inbox.put(MidiIn(msg.type, t, data))

        try:
            return cls(mido.open_input(name, callback=callback), inbox)
        except OSError as exc:
            raise MidiError(f"ouverture de {name!r} impossible : {exc}") from exc

    def drain(self) -> list[MidiIn]:
        out: list[MidiIn] = []
        while True:
            try:
                out.append(self.inbox.get_nowait())
            except queue.Empty:
                return out

    def close(self) -> None:
        self._port.close()


def feed_clock(clock: ClockTracker, ev: MidiIn) -> None:
    if ev.kind == "clock":
        clock.tick(ev.t_ns)
    elif ev.kind == "start":
        clock.start(ev.t_ns)
    elif ev.kind == "continue":
        clock.cont(ev.t_ns)
    elif ev.kind == "stop":
        clock.stop(ev.t_ns)
    elif ev.kind == "sysex":
        clock.sysex(ev.data, ev.t_ns)


def feed_engine(engine: Engine, ev: MidiIn) -> None:
    """Horloge d'abord, puis transport et Program Change vers le moteur."""
    feed_clock(engine.clock, ev)
    if ev.kind == "start":
        engine.on_start()
    elif ev.kind == "stop":
        engine.on_stop()
    elif ev.kind == "continue":
        engine.on_continue()
    elif ev.kind == "program_change":
        engine.on_program_change(ev.data[1])
    elif ev.kind == "control_change":
        engine.on_control_change(*ev.data)
