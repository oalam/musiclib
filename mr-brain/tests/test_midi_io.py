from __future__ import annotations

import mido
import pytest

from mr_brain import midi_io
from mr_brain.config import Config
from mr_brain.engine import Aftertouch, ControlChange, Engine, NoteOff, NoteOn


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


def test_router_sends_track_18_to_the_synth_on_its_part_channel() -> None:
    dt2, synth = FakePort(), FakePort()
    router = midi_io.Router(midi_io.Dt2Out(dt2), midi_io.Dt2Out(synth), (13, 14))
    router.send(NoteOn(12, 60, 100))  # track 13 : DT2, canal inchangé
    router.send(NoteOn(16, 36, 90))  # track 17 : partie 1, canal 13
    router.send(NoteOn(17, 60, 100))  # track 18 : partie 2, canal 14
    router.send(NoteOff(17, 60))
    router.send(Aftertouch(17, 50))
    assert [str(m) for m in dt2.sent] == ["note_on channel=12 note=60 velocity=100 time=0"]
    assert [str(m) for m in synth.sent] == [
        "note_on channel=12 note=36 velocity=90 time=0",
        "note_on channel=13 note=60 velocity=100 time=0",
        "note_off channel=13 note=60 velocity=0 time=0",
        "aftertouch channel=13 value=50 time=0",
    ]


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


def test_router_without_the_synth_port_drops_tracks_17_and_18() -> None:
    dt2 = FakePort()
    router = midi_io.Router(midi_io.Dt2Out(dt2), None, (13, 14))
    router.send(NoteOn(17, 60, 100))
    router.send(midi_io.Realtime("clock"))
    router.send(NoteOn(0, 60, 100))
    assert [str(m) for m in dt2.sent] == ["note_on channel=0 note=60 velocity=100 time=0"]


def test_router_with_the_synth_in_place_of_the_dt2_plays_every_track_there() -> None:
    synth = FakePort()
    out = midi_io.Dt2Out(synth)
    router = midi_io.Router(out, out, (13, 14))  # play --synth
    router.send(NoteOn(4, 60, 100))
    router.send(NoteOn(16, 60, 100))
    assert [str(m) for m in synth.sent] == [
        "note_on channel=4 note=60 velocity=100 time=0",
        "note_on channel=12 note=60 velocity=100 time=0",
    ]


def test_relay_copies_clock_and_transport_only() -> None:
    kinds = ("clock", "start", "continue", "stop", "sysex", "program_change", "control_change")
    relayed = [midi_io.relay(midi_io.MidiIn(k, 0)) for k in kinds]  # type: ignore[arg-type]
    assert relayed[:4] == [midi_io.Realtime(k) for k in kinds[:4]]  # type: ignore[arg-type]
    assert relayed[4:] == [None, None, None]
