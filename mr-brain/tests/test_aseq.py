"""Séquence d'ASEQ : rythme et mélodie à longueurs séparées (slice 30.A)."""

from __future__ import annotations

import random

import pytest

from mr_brain.aseq import CONDITIONS, OFS_MAX, Sequence, generate, pad_step, place

AEOLIAN_C = {0, 2, 3, 5, 7, 8, 10}


def test_pads_read_like_a_page() -> None:
    """Pas 1 en haut à gauche (pad 13), pas 16 en bas à droite (pad 4)."""
    assert [pad_step(p) for p in (13, 14, 15, 16, 9, 5, 1, 4)] == [0, 1, 2, 3, 4, 8, 12, 15]


def test_a_flat_sequence_plays_every_step_unmoved() -> None:
    seq = Sequence()
    assert all(seq.plays(n) for n in range(40))
    assert {seq.degrees(n) for n in range(40)} == {0}
    assert seq.cycle == 16


@pytest.mark.parametrize(
    ("length", "olen", "cycle"), [(16, 5, 80), (16, 3, 48), (16, 12, 48), (12, 8, 24)]
)
def test_the_two_loops_meet_again_after_their_lcm(length: int, olen: int, cycle: int) -> None:
    assert Sequence(length=length, olen=olen).cycle == cycle


def test_rhythm_and_melody_loop_at_their_own_length() -> None:
    """LEN 4, OLEN 3 : le silence du pas 2 revient tous les 4 pas, le décalage du pas 2
    tous les 3, même quand il tombe sur un silence."""
    seq = Sequence(length=4, olen=3)
    seq.toggle(1)
    seq.turn_ofs(1, 2)
    assert [seq.plays(n) for n in range(8)] == [True, False, True, True] * 2
    assert [seq.degrees(n) for n in range(7)] == [0, 2, 0, 0, 2, 0, 0]


def test_a_pad_sets_the_offset_its_first_lap_plays() -> None:
    """OLEN 5 : le pad du pas 8 règle le décalage 3, partagé avec les pas 3 et 13."""
    seq = Sequence(olen=5)
    assert seq.slot(7) == 2 == seq.slot(2) == seq.slot(12)
    assert seq.turn_ofs(7, 2) == 2 and seq.ofs[2] == 2
    assert seq.turn_ofs(7, 99) == OFS_MAX


def test_amp_scales_the_offsets_not_the_transposition() -> None:
    seq = Sequence(trs=1)
    seq.turn_ofs(0, 3)
    seq.turn_ofs(1, -3)
    assert (seq.degrees(0), seq.degrees(1), seq.degrees(2)) == (4, -2, 1)
    seq.amp = 50  # 1,5 arrondi à 2, en s'éloignant de zéro des deux côtés
    assert (seq.degrees(0), seq.degrees(1)) == (3, -1)
    seq.amp = 0
    assert (seq.degrees(0), seq.degrees(1)) == (1, 1)
    seq.amp = 200
    assert (seq.degrees(0), seq.degrees(1)) == (7, -5)


def test_settings_stop_at_their_bounds() -> None:
    seq = Sequence()
    assert seq.turn_length(-99) == 1 and seq.turn_length(99) == 16
    assert seq.turn_olen(-1) == 0 and seq.turn_olen(99) == 16
    assert seq.turn_trs(99) == 7 and seq.turn_trs(-99) == -7
    assert seq.turn_amp(99) == 200 and seq.turn_amp(-99) == 0


def test_place_moves_in_the_scale_and_folds_into_the_midi_range() -> None:
    assert place(60, 2, AEOLIAN_C) == 63  # do, ré, mi bémol
    assert place(60, -1, AEOLIAN_C) == 58  # si bémol
    assert place(124, 7, AEOLIAN_C) == 124  # une octave au-dessus sort de 0-127 : repliée
    assert place(2, -7, AEOLIAN_C) == 2


# --- réglages par pas (slice 30.B) ------------------------------------------------


def test_a_condition_plays_one_lap_out_of_b() -> None:
    """`2:4` : le pas joue au deuxième tour de chaque groupe de quatre, en longueurs de LEN."""
    seq = Sequence(length=10)
    seq.turn_cnd(0, CONDITIONS.index((2, 4)))
    assert seq.cnd_label(0) == "2:4"
    assert [n for n in range(0, 80, 10) if seq.due(n)] == [10, 50]
    assert all(seq.due(n) for n in range(1, 10))


def test_duration_goes_from_gate_to_percent_to_steps() -> None:
    seq = Sequence()
    assert seq.dur_label(6) == "=" and seq.dur_pct(6) is None and seq.dur_steps(6) == 1
    assert seq.turn_dur(6, 3) == "30%" and seq.dur_pct(6) == 30 and seq.dur_steps(6) == 1
    assert seq.turn_dur(6, 10) == "4S" and seq.dur_pct(6) is None and seq.dur_steps(6) == 4
    assert seq.turn_dur(6, 99) == "16S" and seq.turn_dur(6, -99) == "="


def test_a_long_note_is_cut_by_the_next_lit_step() -> None:
    """Pas 7 à 4 pas : entier si 8, 9 et 10 sont éteints, coupé à 2 si le 9 est rallumé."""
    seq = Sequence()
    seq.turn_dur(6, 13)
    assert seq.span(6) == 1  # le pas 8 joue
    for step in (7, 8, 9):
        seq.toggle(step)
    assert seq.span(6) == 4
    seq.toggle(8)
    assert seq.span(6) == 2


def test_type_and_chance_stay_in_range() -> None:
    seq = Sequence()
    assert [seq.turn_typ(0, 1) for _ in range(6)] == ["X", "r", "R", "t", "T", "T"]
    assert seq.turn_typ(0, -9) == "x"
    assert seq.turn_prb(0, -3) == 85 and seq.turn_prb(0, -99) == 0 and seq.turn_prb(0, 99) == 100


def test_erasing_a_step_brings_it_back_plain() -> None:
    seq = Sequence()
    seq.toggle(4)
    seq.turn_ofs(4, 3)
    seq.turn_typ(4, 1)
    seq.turn_dur(4, 12)
    seq.turn_prb(4, -4)
    seq.turn_cnd(4, 2)
    seq.reset_step(4)
    assert seq == Sequence()


def test_copying_a_step_leaves_a_shared_offset_alone() -> None:
    seq = Sequence()
    seq.turn_ofs(0, 2)
    seq.turn_typ(0, 1)
    seq.turn_dur(0, 5)
    seq.copy_step(0, 4)
    assert (seq.ofs[4], seq.typ[4], seq.dur_label(4)) == (2, "X", "50%")
    seq.turn_olen(5)  # mélodie sur 5 pas : le décalage du pas 8 est aussi celui du pas 3
    seq.copy_step(0, 7)
    assert seq.typ[7] == "X" and seq.ofs[seq.slot(7)] == 0


# --- chercher et varier (slice 30.E) ----------------------------------------------


def test_pulses_spread_the_hits_evenly() -> None:
    """5 coups sur 16 : pas 1, 5, 8, 11 et 14. Types et décalages restent en place."""
    seq = Sequence()
    seq.turn_typ(4, 1)
    seq.turn_ofs(4, 3)
    assert seq.pulses == 16 and seq.turn_pulses(-11) == 5
    assert [i + 1 for i in range(16) if seq.on[i]] == [1, 5, 8, 11, 14]
    assert seq.typ[4] == "X" and seq.ofs[4] == 3
    assert seq.turn_pulses(-99) == 0 and seq.turn_pulses(99) == 16


def test_rotation_turns_the_lit_steps_inside_the_loop() -> None:
    seq = Sequence(length=8)
    for step in range(1, 8):
        seq.toggle(step)  # un seul coup, au pas 1
    seq.turn_typ(0, 1)
    assert seq.turn_rot(3) == 3 and seq.on[:8] == [False] * 3 + [True] + [False] * 4
    assert seq.typ[0] == "X"  # l'accent reste calé sur le temps
    assert seq.turn_rot(7) == 2 and seq.on[2]  # sans fin : 10 crans sur 8 pas
    assert seq.turn_rot(-2) == 0 and seq.on[0]


def test_a_generated_line_keeps_its_anchor_and_the_settings() -> None:
    old = Sequence(length=12, trs=2, amp=150, rnd=20)
    lines = [generate(old, random.Random(seed)) for seed in range(40)]
    for new in lines:
        assert (new.length, new.trs, new.amp, new.rnd) == (12, 2, 150, 20)
        assert new.on[0] and new.ofs[0] == 0 and new.typ[0] == "X"
        assert new.pulses >= 2
    assert len({tuple(new.on) for new in lines}) > 10  # pas toujours la même
    assert old == Sequence(length=12, trs=2, amp=150, rnd=20)
