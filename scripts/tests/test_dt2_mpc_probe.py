from __future__ import annotations

import pytest

from dt2_mpc_probe import ProbeError, channels_hits, schedule, slices_hits


def test_channels_hits_on_track_channels() -> None:
    hits = channels_hits()
    assert {h.channel for h in hits} == {1, 3, 5}
    assert [h.step for h in hits if h.channel == 1] == [1, 5, 9, 13]


def test_slices_hits_consecutive_notes() -> None:
    hits = slices_hits(5, 60, 4)
    assert [(h.step, h.note) for h in hits] == [(1, 60), (2, 61), (3, 62), (4, 63)]


@pytest.mark.parametrize(("channel", "base", "count"), [(16, 60, 4), (5, 125, 4), (5, 60, 17)])
def test_slices_hits_rejects(channel: int, base: int, count: int) -> None:
    with pytest.raises(ProbeError):
        slices_hits(channel, base, count)


def test_schedule_note_off_half_step_later() -> None:
    sched = schedule(slices_hits(5, 60, 2))
    assert sched[0] == [("note_on", 4, 60, 100)]
    assert sched[3] == [("note_off", 4, 60, 0)]
    assert sched[6] == [("note_on", 4, 61, 100)]
