"""Slice 30.G : seconde voix d'ASEQ, règles pures."""

from __future__ import annotations

import pytest

from mr_brain import voice
from mr_brain.aseq import Sequence
from mr_brain.voice import Vox

PHRYGIAN_BB = {(10 + i) % 12 for i in (0, 1, 3, 5, 7, 8, 10)}


def line() -> Sequence:
    """La ligne de l'exemple : coups aux pas 1, 4, 7, 11 et 13 (LEN 16)."""
    seq = Sequence()
    seq.on = [i in (0, 3, 6, 10, 12) for i in range(16)]
    return seq


def hits(seq: Sequence, vox: Vox, steps: int = 16, start: int = 16) -> list[int]:
    """Pas (comptés depuis 1) où B joue, sur `steps` pas à partir du second tour."""
    return [
        n - start + 1 for n in range(start, start + steps) if voice.source(seq, vox, n) is not None
    ]


def test_canon_two_steps_later() -> None:
    assert hits(line(), Vox(dly=2)) == [3, 6, 9, 13, 15]


def test_canon_enters_after_a() -> None:
    seq, vox = line(), Vox(dly=2)
    assert voice.source(seq, vox, 0) is None and voice.source(seq, vox, 1) is None
    assert voice.source(seq, vox, 2) == 0


def test_gaps_with_five_hits() -> None:
    vox = Vox(rhy="GAPS", hits=5, dly=2)  # DLY sans effet
    assert hits(line(), vox) == [2, 6, 9, 12, 15]


def test_gaps_never_meets_a() -> None:
    seq = line()
    assert not set(hits(seq, Vox(rhy="GAPS"))) & {1, 4, 7, 11, 13}
    assert len(hits(seq, Vox(rhy="GAPS"))) == 11


def test_half_speed_over_two_laps() -> None:
    assert hits(line(), Vox(rhy="HALF"), steps=32, start=0) == [1, 7, 13, 21, 25]


def test_euclid_ignores_a() -> None:
    assert hits(line(), Vox(rhy="EUCL", hits=3, dly=2)) == [3, 9, 14]
    assert len(hits(line(), Vox(rhy="EUCL"))) == 16  # ALL : tous les pas


def test_accents_only() -> None:
    seq = line()
    seq.typ[0] = "X"
    assert hits(seq, Vox(rhy="ACNT")) == [1]


def test_call_every_other_lap() -> None:
    seq, vox = line(), Vox(rhy="CALL", dly=3)
    assert hits(seq, vox, start=0) == []  # tour 1 : A
    assert hits(seq, vox, start=16) == [1, 4, 7, 11, 13]  # tour 2 : B à sa place
    assert voice.call_turn(seq, 16) and not voice.call_turn(seq, 32)


def test_hits_limits_the_canon() -> None:
    assert len(hits(line(), Vox(hits=2))) == 2


def test_cut_holds_to_the_pad_position() -> None:
    seq, vox = line(), Vox(dly=2)
    vox.cuts[5] = True  # le coup du pas 6
    assert hits(seq, vox) == [3, 9, 13, 15]
    assert voice.shows(seq, vox, 5, cut=True) and not voice.shows(seq, vox, 5)


def test_shows_and_source_step() -> None:
    seq, vox = line(), Vox(dly=2)
    assert [p + 1 for p in range(16) if voice.shows(seq, vox, p)] == [3, 6, 9, 13, 15]
    assert voice.source_step(seq, vox, 2) == 0  # le coup du pas 3 vient du pas 1
    assert voice.source_step(seq, Vox(rhy="GAPS"), 5) == 5
    assert voice.source_step(seq, Vox(rhy="HALF"), 6) == 3


def test_melodies() -> None:
    seq = line()
    for step, ofs in zip((0, 3, 6, 10, 12), (0, 0, 1, 4, 1), strict=True):
        seq.ofs[step] = ofs
    played = [seq.degrees(m) for m in (0, 3, 6, 10, 12)]
    assert [
        voice.degrees(seq, Vox(), m, p) for m, p in zip((0, 3, 6, 10, 12), played, strict=True)
    ] == [
        0,
        0,
        1,
        4,
        1,
    ]
    assert [voice.degrees(seq, Vox(mel="MIRR"), 0, p) for p in played] == [0, 0, -1, -4, -1]
    assert [voice.degrees(seq, Vox(mel="PEDL"), 0, p) for p in played] == [0, 0, 0, 0, 0]
    assert [voice.degrees(seq, Vox(mel="CHRD"), 0, p) for p in played] == [0, 0, 0, 4, 0]
    assert voice.degrees(seq, Vox(mel="CHRD"), 0, 3) == 2  # à égalité, la note du bas
    assert voice.degrees(seq, Vox(mel="REVR"), 3, 0) == seq.degrees(12)  # pas 4 lu au pas 13
    seq.olen = 4
    assert voice.degrees(seq, Vox(mel="REVR"), 4, 0) == seq.degrees(7)


def test_pitch_adds_the_register() -> None:
    assert voice.pitch(58, 0, 7, PHRYGIAN_BB) == 70  # une octave
    assert voice.pitch(58, 1, 0, PHRYGIAN_BB) == 59  # seconde mineure du phrygien


def test_correction() -> None:
    a = 58  # la#
    assert voice.correct(a, 70, True, PHRYGIAN_BB) == 70  # octave sur le temps : gardée
    assert (voice.correct(a, 61, True, PHRYGIAN_BB) - a) % 12 in (
        0,
        7,
    )  # tierce : vers la quinte ou l'octave
    assert voice.correct(a, 59, False, PHRYGIAN_BB) == 61  # seconde : tierce, vers le haut
    assert voice.correct(a, 63, False, PHRYGIAN_BB) == 63  # quarte : reste
    assert voice.correct(a, 61, False, PHRYGIAN_BB) == 61  # tierce : reste
    assert (voice.correct(a, 68, False, PHRYGIAN_BB) - a) % 12 in (3, 4, 8, 9)  # septième


def test_turns_are_bounded() -> None:
    vox = Vox()
    assert vox.turn_rhy(-3) == "FOLW" and vox.turn_rhy(9) == "CALL"
    assert vox.turn_mel(9) == "LAST"
    assert vox.turn_dly(99) == 15 and vox.turn_interval(99) == 14
    assert vox.turn_hits(99) == 16 and vox.turn_hits(-99) == 0 and vox.hits_label == "ALL"
    assert vox.turn_vel(-99) == 10 and vox.turn_vel(99) == 100
    assert vox.turn_cor(-1) is False and vox.turn_cor(1) is True


def test_unknown_values_are_refused() -> None:
    with pytest.raises(ValueError):
        Vox(rhy="JAZZ")
    with pytest.raises(ValueError):
        Vox(cuts=[False] * 3)
