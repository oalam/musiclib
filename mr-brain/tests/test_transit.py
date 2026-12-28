"""Table des messages de la transition miss-track (slice 35.B)."""

from __future__ import annotations

from mr_brain import transit
from mr_brain.transit import Transit


def test_fader_and_effects_are_relative_around_64() -> None:
    assert transit.fader(2) == [Transit(24, 66)]
    assert transit.fader(-1) == [Transit(24, 63)]
    assert transit.effect(1, 5) == [Transit(16, 69)]
    assert transit.effect(8, -70) == [Transit(23, 1), Transit(23, 57)]  # 63 pas, puis 7
    assert transit.fader(0) == []


def test_scene_buttons_and_home() -> None:
    assert transit.scene(0, True) == Transit(56, 127)
    assert transit.scene(7, False) == Transit(63, 0)
    assert transit.home() == [Transit(31, 127), Transit(31, 0)]
    assert len(transit.SCENES) == 8
