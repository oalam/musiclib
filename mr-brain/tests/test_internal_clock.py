"""Clock interne : tops d'une DT2 absente, à tempo fixe (slice 32.C)."""

from __future__ import annotations

import pytest

from mr_brain.clock import ClockTracker
from mr_brain.internal_clock import MAX_CATCH_UP, ClockError, InternalClock
from mr_brain.midi_io import feed_clock

MS = 1_000_000


def test_period_at_160_bpm() -> None:
    # 60 s / (160 noires x 24 tops) = 15,625 ms
    assert InternalClock(160).period_ns == 15_625_000


@pytest.mark.parametrize("bpm", [0, 29.9, 301])
def test_tempo_out_of_range_is_refused(bpm: float) -> None:
    with pytest.raises(ClockError):
        InternalClock(bpm)


def test_nothing_before_start_then_ticks_at_their_ideal_time() -> None:
    clock = InternalClock(160)
    assert clock.due(50 * MS) == []
    assert [ev.kind for ev in clock.start(100 * MS)] == ["start"]
    assert clock.due(100 * MS + 15 * MS) == []  # le premier top suit le Start d'une période
    ticks = clock.due(100 * MS + 40 * MS)  # boucle en retard : 2 tops échus, datés à leur heure
    assert [ev.t_ns for ev in ticks] == [100 * MS + 15_625_000, 100 * MS + 31_250_000]
    assert clock.next_tick_ns == 100 * MS + 46_875_000


def test_stop_silences_and_start_restarts_from_zero() -> None:
    clock = InternalClock(120)
    clock.start(0)
    assert [ev.kind for ev in clock.toggle(10 * MS)] == ["stop"]
    assert clock.due(500 * MS) == []
    assert [ev.kind for ev in clock.toggle(600 * MS)] == ["start"]
    assert clock.next_tick_ns == 600 * MS + clock.period_ns


def test_a_long_stall_does_not_burst() -> None:
    clock = InternalClock(160)
    clock.start(0)
    late = (MAX_CATCH_UP + 10) * clock.period_ns
    assert len(clock.due(late)) == 1


def test_the_tracker_reads_the_tempo_and_the_position() -> None:
    clock, tracker = InternalClock(160), ClockTracker()
    events = clock.start(0)
    for k in range(1, 98):  # la boucle de jeu passe à chaque période
        events += clock.due(k * clock.period_ns)
    for ev in events:
        feed_clock(tracker, ev)
    assert tracker.bpm == pytest.approx(160.0, abs=0.01)
    assert tracker.ticks_since_start == 96  # 97 tops : positions 0 à 96, soit une mesure
