from __future__ import annotations

import mido
import pytest

from mr_brain import midi_io
from mr_brain.config import Config
from mr_brain.engine import (
    Aftertouch,
    ControlChange,
    Engine,
    NoteOff,
    NoteOn,
    PitchBend,
    ProgramChange,
)


def test_find_port(monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setattr(midi_io, "output_names", lambda: ["IAC", "Elektron Digitakt II"])
    assert midi_io.find_port("digitakt") == "Elektron Digitakt II"
    with pytest.raises(midi_io.MidiPortNotFoundError):
        midi_io.find_port("Syntakt")


class FakePort:
    def __init__(self) -> None:
        self.sent: list[object] = []

    def send(self, msg: object) -> None:
        self.sent.append(msg)

    def close(self) -> None:
        pass


def test_send_converts_to_mido() -> None:
    port = FakePort()
    out = midi_io.Dt2Out(port)
    out.send(NoteOn(15, 0, 100))
    out.send(NoteOff(15, 0))
    out.send(Aftertouch(2, 90))  # aftertouch de canal (slice 10)
    assert [str(m) for m in port.sent] == [
        "note_on channel=15 note=0 velocity=100 time=0",
        "note_off channel=15 note=0 velocity=0 time=0",
        "aftertouch channel=2 value=90 time=0",
    ]


def test_feed_clock_dispatch() -> None:
    from mr_brain.clock import ClockTracker

    c = ClockTracker()
    midi_io.feed_clock(c, midi_io.MidiIn("start", 0))
    assert c.running
    midi_io.feed_clock(c, midi_io.MidiIn("sysex", 5, (0x00, 0x20, 0x3C)))
    assert c.transfer_suspected(10)
    midi_io.feed_clock(c, midi_io.MidiIn("stop", 10))
    assert not c.running


def test_feed_engine_dispatch(cfg: Config) -> None:
    eng = Engine(cfg)
    midi_io.feed_engine(eng, midi_io.MidiIn("start", 0))
    for k in range(100):
        midi_io.feed_engine(eng, midi_io.MidiIn("clock", k * 17_000_000))
    midi_io.feed_engine(eng, midi_io.MidiIn("program_change", 0, (0, 2)))
    assert eng.phrase.pending
    midi_io.feed_engine(eng, midi_io.MidiIn("stop", 0))
    assert not eng.phrase.pending and not eng.clock.running


def test_send_cc_and_program_change() -> None:
    from mr_brain.engine import ControlChange, ProgramChange

    port = FakePort()
    out = midi_io.Dt2Out(port)
    out.send(ControlChange(6, 74, 66))
    out.send(ProgramChange(9, 70))
    assert [str(m) for m in port.sent] == [
        "control_change channel=6 control=74 value=66 time=0",
        "program_change channel=9 program=70 time=0",
    ]


def test_virtual_out_creates_a_virtual_port(monkeypatch: pytest.MonkeyPatch) -> None:
    port = FakePort()
    seen: dict[str, object] = {}

    def open_output(name: str, virtual: bool = False) -> FakePort:
        seen.update(name=name, virtual=virtual)
        return port

    monkeypatch.setattr(mido, "open_output", open_output)
    out = midi_io.VirtualOut.open("mr-brain trackz")
    out.send(ControlChange(0, 24, 65))
    assert seen == {"name": "mr-brain trackz", "virtual": True}
    assert [(m.type, m.channel, m.control, m.value) for m in port.sent] == [  # type: ignore[attr-defined]
        ("control_change", 0, 24, 65)
    ]


def test_virtual_out_failure_is_a_midi_error(monkeypatch: pytest.MonkeyPatch) -> None:
    def open_output(name: str, virtual: bool = False) -> FakePort:
        raise NotImplementedError("pas de port virtuel")

    monkeypatch.setattr(mido, "open_output", open_output)
    with pytest.raises(midi_io.MidiError):
        midi_io.VirtualOut.open("mr-brain trackz")


def test_virtual_sysex_in_queues_sysex_only(monkeypatch: pytest.MonkeyPatch) -> None:
    seen: dict[str, object] = {}

    def open_input(name: str, virtual: bool = False, callback: object = None) -> FakePort:
        seen.update(name=name, virtual=virtual, callback=callback)
        return FakePort()

    monkeypatch.setattr(mido, "open_input", open_input)
    port = midi_io.VirtualSysexIn.open("mr-brain trackz")
    assert (seen["name"], seen["virtual"]) == ("mr-brain trackz", True)
    callback = seen["callback"]
    assert callable(callback)
    callback(mido.Message("sysex", data=[0x7D, 1, 0, 0]))
    callback(mido.Message("control_change", control=24, value=65))
    callback(mido.Message("sysex", data=[0x7D, 1, 1, 7]))
    assert port.drain() == [(0x7D, 1, 0, 0), (0x7D, 1, 1, 7)]
    assert port.drain() == []


def test_virtual_sysex_in_failure_is_a_midi_error(monkeypatch: pytest.MonkeyPatch) -> None:
    def open_input(name: str, virtual: bool = False, callback: object = None) -> FakePort:
        raise NotImplementedError("pas de port virtuel")

    monkeypatch.setattr(mido, "open_input", open_input)
    with pytest.raises(midi_io.MidiError):
        midi_io.VirtualSysexIn.open("mr-brain trackz")


def test_router_keeps_realtime_for_the_synth() -> None:
    dt2, synth = FakePort(), FakePort()
    router = midi_io.Router(midi_io.Dt2Out(dt2), midi_io.Dt2Out(synth), (13, 14))
    for msg in ("start", "clock", "continue", "stop"):
        router.send(midi_io.Realtime(msg))
    assert dt2.sent == []
    assert [str(m) for m in synth.sent] == [
        "start time=0",
        "clock time=0",
        "continue time=0",
        "stop time=0",
    ]


def test_router_with_the_synth_in_place_of_the_dt2_plays_every_track_there() -> None:
    synth = FakePort()
    out = midi_io.Dt2Out(synth)
    router = midi_io.Router(out, out, (13, 14))  # play --synth
    router.send(NoteOn(4, 60, 100))
    router.send(NoteOn(12, 60, 100))
    router.send(midi_io.Realtime("clock"))
    assert [str(m) for m in synth.sent] == [
        "note_on channel=4 note=60 velocity=100 time=0",
        "note_on channel=12 note=60 velocity=100 time=0",
        "clock time=0",
    ]


def test_relay_copies_clock_and_transport() -> None:
    kinds = ("clock", "start", "continue", "stop", "sysex")
    relayed = [midi_io.relay(midi_io.MidiIn(k, 0)) for k in kinds]  # type: ignore[arg-type]
    assert relayed[:4] == [midi_io.Realtime(k) for k in kinds[:4]]  # type: ignore[arg-type]
    assert relayed[4] is None


def test_relay_copies_midi_tracks_of_the_synth_channels_and_program_changes() -> None:
    """34.A : ce qu'émettent les tracks MIDI 13 et 14 de la DT2, et tout Program Change."""

    def relay(kind: str, *data: int) -> object:
        return midi_io.relay(midi_io.MidiIn(kind, 0, data), (13, 14))  # type: ignore[arg-type]

    to = midi_io.ToSynth
    assert relay("note_on", 12, 60, 100) == to(NoteOn(12, 60, 100))
    assert relay("note_on", 13, 60, 0) == to(NoteOn(13, 60, 0))  # note off de la DT2
    assert relay("note_off", 12, 60) == to(NoteOff(12, 60))
    assert relay("control_change", 12, 70, 100) == to(ControlChange(12, 70, 100))
    assert relay("pitchwheel", 13, -200) == to(PitchBend(13, -200))
    assert relay("aftertouch", 12, 40) == to(Aftertouch(12, 40))
    assert relay("program_change", 15, 111) == to(ProgramChange(15, 111))  # canal 16
    assert relay("note_on", 0, 60, 100) is None  # une autre track : rien
    assert relay("control_change", 8, 94, 1) is None
    assert midi_io.relay(midi_io.MidiIn("note_on", 0, (12, 60, 100))) is None  # sans canaux


def test_router_sends_relayed_messages_to_the_synth_only() -> None:
    dt2, synth = FakePort(), FakePort()
    router = midi_io.Router(midi_io.Dt2Out(dt2), midi_io.Dt2Out(synth), (13, 14))
    router.send(midi_io.ToSynth(NoteOn(12, 60, 100)))
    router.send(midi_io.ToSynth(ProgramChange(15, 111)))
    assert dt2.sent == []
    assert [str(m) for m in synth.sent] == [
        "note_on channel=12 note=60 velocity=100 time=0",
        "program_change channel=15 program=111 time=0",
    ]
    midi_io.Router(midi_io.Dt2Out(dt2), None, (13, 14)).send(midi_io.ToSynth(NoteOn(12, 60, 1)))
    assert dt2.sent == []  # sans le port du synthé : perdu, sans erreur
    # `play --synth --port` : les notes d'une partie vont droit au synthé, le kit à la DT2
    direct = midi_io.Router(midi_io.Dt2Out(dt2), midi_io.Dt2Out(synth), (13, 14), direct=True)
    n = len(synth.sent)
    direct.send(NoteOn(12, 60, 100))
    direct.send(NoteOff(12, 60))
    direct.send(NoteOn(0, 60, 100))
    assert len(synth.sent) == n + 2
    assert [str(m) for m in dt2.sent] == ["note_on channel=0 note=60 velocity=100 time=0"]


def test_router_doubles_bend_and_pressure_of_a_synth_track() -> None:
    """La DT2 ne renvoie ni le bend ni la pression (sonde A) : ils partent aux deux ports.
    Les notes ne partent qu'à la DT2, qui les renvoie."""
    dt2, synth = FakePort(), FakePort()
    router = midi_io.Router(midi_io.Dt2Out(dt2), midi_io.Dt2Out(synth), (13, 14))
    router.send(NoteOn(12, 60, 100))
    router.send(PitchBend(12, 500))
    router.send(Aftertouch(13, 40))
    router.send(Aftertouch(2, 40))  # track 3 : la DT2 seule
    assert len(dt2.sent) == 4
    assert [str(m) for m in synth.sent] == [
        "pitchwheel channel=12 pitch=500 time=0",
        "aftertouch channel=13 value=40 time=0",
    ]
    both = FakePort()
    out = midi_io.Dt2Out(both)
    midi_io.Router(out, out, (13, 14)).send(PitchBend(12, 500))  # play --synth : une fois
    assert len(both.sent) == 1


def test_router_sends_remote_commands_to_the_synth_on_channel_16() -> None:
    """34.C : une commande de la MK2 pour l'app ne part jamais vers la DT2."""
    from mr_brain.remote import Remote

    dt2, synth = FakePort(), FakePort()
    router = midi_io.Router(midi_io.Dt2Out(dt2), midi_io.Dt2Out(synth), (13, 14))
    router.send(Remote(103, 3))
    assert dt2.sent == []
    assert [str(m) for m in synth.sent] == ["control_change channel=15 control=103 value=3 time=0"]
    midi_io.Router(midi_io.Dt2Out(dt2), None, (13, 14)).send(Remote(103, 3))  # sans port : perdue
    assert dt2.sent == []


def test_router_sends_patch_requests_to_the_synth_as_sysex() -> None:
    """39.A : un patch demandé par son nom ne part jamais vers la DT2."""
    from mr_brain import remote

    dt2, synth = FakePort(), FakePort()
    router = midi_io.Router(midi_io.Dt2Out(dt2), midi_io.Dt2Out(synth), (13, 14))
    router.send(remote.patch_apply(1))
    assert dt2.sent == []
    assert [str(m) for m in synth.sent] == ["sysex data=(125,5,1) time=0"]
