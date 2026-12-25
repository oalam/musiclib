"""Slice 30.I : page TIME d'ASEQ, groove et accidents, règles pures."""

from __future__ import annotations

import pytest
from pydantic import ValidationError

from mr_brain import timing
from mr_brain.aseq import Sequence
from mr_brain.timing import Time

BAR = 96


def ramp(dest: str = "LEN", dpth: int = 100) -> Time:
    return Time(src="RAMP", dest=dest, dpth=dpth)


def test_off_means_no_accident_and_no_groove() -> None:
    time = Time()
    assert all(timing.accident_at(time, bar, 16, 16, "1/16") is None for bar in range(32))
    assert timing.feel(time, 6.0, 1) == (0.0, 1.0)


def test_ramp_on_len_gives_12_7_5_then_3_steps() -> None:
    """Critère de fin : `RAMP`, `LEN`, `DPTH` 100 %, sur les mesures 4, 8, 12 et 16."""
    time = ramp()
    found = {b + 1: fx for b in range(16) if (fx := timing.accident_at(time, b, 16, 16, "1/16"))}
    assert {bar: fx.length for bar, fx in found.items()} == {4: 12, 8: 7, 12: 5, 16: 3}
    assert found[8].label == "SIG 7/16" and found[8].origin == 7 * BAR


def test_accident_fills_the_end_of_each_group() -> None:
    time = Time(src="RAMP", hold="1/2", evry=2)
    assert timing.group(time, 1.25) is None
    assert timing.group(time, 1.5) == 0 and timing.group(time, 3.75) == 1
    fx = timing.accident_at(time, 1.5, 16, 16, "1/16")
    assert fx is not None and fx.origin == 1.5 * BAR  # son pas 1 : le milieu de la mesure
    long = Time(src="RAMP", hold="4", evry=2)  # `HOLD` ne dépasse pas `EVRY`
    assert long.span == 2 and timing.group(long, 0) == 0


def test_len_needs_a_shorter_length() -> None:
    assert timing.accident(ramp(), 0, 3, 3, "1/16") is None
    fx = timing.accident(ramp(), 3, 8, 8, "1/8T")  # 7, 6, 5, 3 : la plus courte
    assert fx is not None and fx.length == 3 and fx.label == "SIG 3/8T"


def test_rot_div_and_pls() -> None:
    fx = timing.accident(ramp("ROT"), 1, 16, 5, "1/16")  # 0,5 x 6 crans
    assert fx is not None and (fx.rot, fx.label) == (3, "ROT +3")
    fx = timing.accident(ramp("DIV"), 0, 16, 5, "1/16")  # 0,25 : une division plus vite
    assert fx is not None and (fx.division, fx.label) == ("1/16T", "DIV 1/16T")
    fx = timing.accident(ramp("DIV"), 3, 16, 5, "1/16")
    assert fx is not None and fx.division == "1/32"
    assert timing.accident(ramp("DIV"), 3, 16, 5, "1/64") is None  # déjà au plus vite
    fx = timing.accident(ramp("PLS"), 3, 16, 5, "1/16")
    assert fx is not None and (fx.pulses, fx.label) == (11, "PLS 11")
    assert timing.accident(ramp("PLS"), 3, 4, 4, "1/16") is None  # déjà pleine


def test_any_takes_each_destination_in_turn() -> None:
    time = ramp("ANY")
    labels = [
        fx.label.split()[0] for k in range(4) if (fx := timing.accident(time, k, 16, 5, "1/16"))
    ]
    assert labels == ["SIG", "ROT", "DIV", "PLS"]


def test_sine_rests_when_it_crosses_zero() -> None:
    time = Time(src="SINE", dest="ROT", dpth=100)
    turns = [fx.rot if (fx := timing.accident(time, k, 16, 5, "1/16")) else 0 for k in range(8)]
    assert turns == [4, 6, 4, 0, -4, -6, -4, 0]


def test_rand_is_replayable_and_rarely_speeds_up() -> None:
    time = Time(src="RAND", dest="DIV", dpth=100)
    first = [timing.accident(time, k, 16, 5, "1/16") for k in range(200)]
    assert first == [timing.accident(time, k, 16, 5, "1/16") for k in range(200)]
    names = [fx.division for fx in first if fx is not None]
    fast = sum(name in ("1/32", "1/32T", "1/64") for name in names)
    assert 0 < fast < len(names) / 4 and "1/16T" in names and "1/8" in names
    assert (
        len({timing.accident(Time(src="RAND", dpth=100), k, 16, 5, "1/16") for k in range(40)}) > 4
    )


def test_groove_shifts_and_softens_each_quarter_of_a_beat() -> None:
    drag = Time(grv="DRAG", amt=100)
    late, loud = timing.feel(drag, 6.0, 1)
    assert (late, loud) == pytest.approx((0.6, 0.7))  # 0,1 double croche de 6 ticks
    assert timing.feel(drag, 24.0, 4) == (0.0, 1.0)  # le temps ne bouge pas
    push = Time(grv="PUSH", amt=50)
    late, loud = timing.feel(push, 12.0, 2)  # avance : la moitié de -0,12
    assert (late, loud) == pytest.approx((-0.36, 0.975))
    assert timing.feel(Time(grv="DRAG", amt=0), 6.0, 1) == (0.0, 1.0)


def test_humn_draws_by_step_within_bounds() -> None:
    time = Time(grv="HUMN", amt=100)
    feels = [timing.feel(time, n * 6.0, n) for n in range(64)]
    assert feels == [timing.feel(time, n * 6.0, n) for n in range(64)]
    assert all(-0.6 <= late <= 0.6 and 0.7 <= loud <= 1 for late, loud in feels)
    assert len(set(feels)) > 32


def test_encoders_stay_within_their_values() -> None:
    time = Time()
    assert (
        time.turn_grv(1) == "TRIB" and time.turn_grv(99) == "HUMN" and time.turn_grv(-99) == "OFF"
    )
    assert time.turn_amt(1) == 65 and time.turn_amt(99) == 100 and time.turn_amt(-99) == 0
    assert (
        time.turn_src(99) == "RAMP" and time.turn_hold(-99) == "1/2" and time.turn_hold(99) == "4"
    )
    assert time.turn_evry(-99) == 2 and time.turn_evry(99) == 16
    assert time.turn_dest(99) == "ANY" and time.turn_dpth(-99) == 5 and time.turn_dpth(99) == 100
    with pytest.raises(ValidationError):
        Time(grv="NOPE")
    with pytest.raises(ValidationError):
        Time(evry=3)


def test_sequence_view_during_an_accident_leaves_the_steps_alone() -> None:
    seq = Sequence()
    seq.on = [i in (0, 3, 6, 10, 12) for i in range(16)]
    written = list(seq.on)
    short = seq.during(timing.Accident(0, 0.0, "SIG 7/16", length=7))
    assert short.length == 7 and short.on == written
    turned = seq.during(timing.Accident(0, 0.0, "ROT +3", rot=3))
    assert [i for i in range(16) if turned.on[i]] == [3, 6, 9, 13, 15]
    spread = seq.during(timing.Accident(0, 0.0, "PLS 4", pulses=4))
    assert [i for i in range(16) if spread.on[i]] == [0, 4, 8, 12]
    assert seq.on == written and seq.length == 16
    assert Sequence.model_validate(seq.model_dump()).time == seq.time  # sauvée avec la séquence
