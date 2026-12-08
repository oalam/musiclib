from __future__ import annotations

import pytest

from mk_brain import trackz
from mk_brain.engine import ControlChange
from mk_brain.hid_mk2 import (
    GROUPS,
    LED_MAX,
    TRANSPORT_LEDS,
    ButtonEvent,
    EncoderEvent,
    PadEvent,
)


def _values(msgs: list[ControlChange]) -> list[int]:
    return [m.value for m in msgs]


@pytest.mark.parametrize("index", range(1, 9))
def test_encoders_1_to_8_send_cc_16_to_23_relative(index: int) -> None:
    assert trackz.translate(EncoderEvent(index, 3, 0)) == [ControlChange(0, 15 + index, 67)]
    assert trackz.translate(EncoderEvent(index, -3, 0)) == [ControlChange(0, 15 + index, 61)]


def test_master_encoder_sends_cc_24_relative_in_detents() -> None:
    assert trackz.translate(EncoderEvent(0, 1, 5)) == [ControlChange(0, 24, 65)]
    assert trackz.translate(EncoderEvent(0, -2, 3)) == [ControlChange(0, 24, 62)]


@pytest.mark.parametrize(
    ("name", "control"),
    [
        ("MASTER_PUSH", 25),
        ("SHIFT", 26),
        ("GROUP_A", 27),
        ("GROUP_B", 28),
        ("REC", 29),
        ("ERASE", 30),
    ],
)
def test_buttons_send_127_on_press_and_0_on_release(name: str, control: int) -> None:
    assert trackz.translate(ButtonEvent(name, True)) == [ControlChange(0, control, 127)]
    assert trackz.translate(ButtonEvent(name, False)) == [ControlChange(0, control, 0)]


def test_pads_and_other_buttons_send_nothing() -> None:
    assert trackz.translate(PadEvent(0, True, 2000)) == []
    assert trackz.translate(ButtonEvent("PLAY", True)) == []
    assert trackz.translate(ButtonEvent("GROUP_C", True)) == []


@pytest.mark.parametrize(
    ("delta", "values"),
    [
        (63, [127]),
        (-63, [1]),
        (64, [127, 65]),  # 63 + 1
        (-150, [1, 1, 40]),  # -63 - 63 - 24
        (0, []),
    ],
)
def test_large_moves_are_split_and_sum_to_the_move(delta: int, values: list[int]) -> None:
    msgs = trackz.relative(16, delta)
    assert _values(msgs) == values
    assert sum(v - 64 for v in values) == delta
    assert all(1 <= v <= 127 for v in values)


def test_leds_are_dim_at_rest_and_full_while_held() -> None:
    rest = trackz.leds(set())
    assert rest.groups[GROUPS.index("A")] == trackz.GROUP_REST
    assert rest.groups[GROUPS.index("B")] == trackz.GROUP_REST
    assert rest.groups[GROUPS.index("C")] == (0, 0, 0)
    assert rest.buttons == {"REC": trackz.LED_REST}

    held = trackz.leds({"GROUP_B", "REC"})
    assert held.groups[GROUPS.index("A")] == trackz.GROUP_REST
    assert held.groups[GROUPS.index("B")] == trackz.GROUP_HELD
    assert held.reports()[1][1 + TRANSPORT_LEDS["REC"]] == LED_MAX
