"""MK2 simulée : touches, clics et molette en évènements de la MK2 (slice 32.B)."""

from __future__ import annotations

from mr_brain.hid_mk2 import BUTTONS, N_PADS, ButtonEvent, EncoderEvent, PadEvent, pad_label
from mr_brain.sim import (
    ENCODER_REPEAT_NS,
    ENCODER_STEP,
    HARD_PRESSURE,
    HEIGHT,
    WHEEL_STEP,
    WIDTH,
    SimPanel,
    Target,
)

KEY_Q, KEY_A, KEY_W = 4, 20, 29  # légendes AZERTY : Q (rangée du milieu), A, W
KEY_T, KEY_G, KEY_SHIFT, KEY_ALT, KEY_SPACE, KEY_RIGHT = 23, 10, 225, 226, 44, 79


def _center(panel: SimPanel, target: Target) -> tuple[int, int]:
    x, y, w, h = panel.rects[target]
    return x + w // 2, y + h // 2


def test_key_rows_follow_the_pads_of_the_mk2() -> None:
    panel = SimPanel(2400)
    for code, label in ((KEY_A, 9), (KEY_Q, 5), (KEY_W, 1), (30, 13)):
        (event,) = panel.key(code, True, 0)
        assert isinstance(event, PadEvent)
        assert pad_label(event.index) == label


def test_a_held_key_holds_the_pad_and_ignores_system_repeats() -> None:
    panel = SimPanel(2400)
    assert panel.key(KEY_Q, True, 0) == [PadEvent(8, True, 2400)]
    assert panel.key(KEY_Q, True, 0) == []
    assert panel.held(Target("pad", 8))
    assert panel.key(KEY_Q, False, 0) == [PadEvent(8, False, 0)]


def test_alt_hits_hard() -> None:
    panel = SimPanel(2400)
    panel.key(KEY_ALT, True, 0)
    assert panel.key(KEY_Q, True, 0) == [PadEvent(8, True, HARD_PRESSURE)]


def test_encoder_key_steps_at_once_then_repeats_while_held() -> None:
    panel = SimPanel(2400)
    assert panel.key(KEY_T, True, 0) == [EncoderEvent(1, ENCODER_STEP, ENCODER_STEP)]
    assert panel.tick(ENCODER_REPEAT_NS - 1) == []
    assert [ev.delta for ev in panel.tick(2 * ENCODER_REPEAT_NS)] == [ENCODER_STEP] * 2  # type: ignore[union-attr]
    panel.key(KEY_T, False, 0)
    assert panel.tick(10 * ENCODER_REPEAT_NS) == []
    assert panel.key(KEY_G, True, 0) == [EncoderEvent(1, -ENCODER_STEP, 3 * ENCODER_STEP - 8)]


def test_master_encoder_and_buttons_on_keys() -> None:
    panel = SimPanel(2400)
    assert panel.key(KEY_RIGHT, True, 0) == [EncoderEvent(0, 1, 1)]
    assert panel.key(KEY_RIGHT, False, 0) == []
    assert panel.key(KEY_SHIFT, True, 0) == [ButtonEvent("SHIFT", True)]
    assert panel.key(229, True, 0) == []  # l'autre Maj : SHIFT déjà tenu
    assert panel.key(KEY_SHIFT, False, 0) == []
    assert panel.key(229, False, 0) == [ButtonEvent("SHIFT", False)]


def test_space_asks_for_the_transport_once() -> None:
    panel = SimPanel(2400)
    assert panel.key(KEY_SPACE, True, 0) == []
    assert panel.take_transport()
    assert not panel.take_transport()


def test_click_presses_for_the_time_of_the_click() -> None:
    panel = SimPanel(2400)
    x, y = _center(panel, Target("button", "PATTERN"))
    assert panel.mouse(x, y, 1, True) == [ButtonEvent("PATTERN", True)]
    assert panel.mouse(0, 0, 1, False) == [ButtonEvent("PATTERN", False)]  # relâché ailleurs


def test_right_click_latches_until_the_next_one() -> None:
    panel = SimPanel(2400)
    x, y = _center(panel, Target("pad", 0))
    assert panel.mouse(x, y, 3, True) == [PadEvent(0, True, 2400)]
    assert panel.mouse(x, y, 3, False) == []
    assert panel.key(30, True, 0) == []  # déjà tenu : la touche n'ajoute rien
    assert panel.key(30, False, 0) == []
    assert panel.mouse(x, y, 3, True) == [PadEvent(0, False, 0)]


def test_wheel_turns_the_encoder_under_the_pointer() -> None:
    panel = SimPanel(2400)
    x, y = _center(panel, Target("encoder", 3))
    assert panel.wheel(x, y, -2) == [EncoderEvent(3, -2 * WHEEL_STEP, 1024 - 2 * WHEEL_STEP)]
    assert panel.wheel(*_center(panel, Target("encoder", 0)), 1) == [EncoderEvent(0, 1, 1)]
    assert panel.wheel(*_center(panel, Target("pad", 0)), 1) == []


def test_click_on_the_master_encoder_is_its_push() -> None:
    panel = SimPanel(2400)
    assert panel.mouse(*_center(panel, Target("encoder", 0)), 1, True) == [
        ButtonEvent("MASTER_PUSH", True)
    ]
    assert panel.mouse(*_center(panel, Target("encoder", 2)), 1, True) == []


def test_every_control_is_drawn_once_inside_the_window() -> None:
    panel = SimPanel(2400)
    assert {t.key for t in panel.rects if t.kind == "button"} == set(BUTTONS)
    assert {t.key for t in panel.rects if t.kind == "pad"} == set(range(N_PADS))
    rects = list(panel.rects.values())
    for i, (x, y, w, h) in enumerate(rects):
        assert x >= 0 and x + w <= WIDTH and y >= 0 and y + h <= HEIGHT
        for ox, oy, ow, oh in rects[i + 1 :]:
            assert x + w <= ox or ox + ow <= x or y + h <= oy or oy + oh <= y


def test_ctrl_plays_the_rand_gesture_at_once() -> None:
    """Raccourci de la fenêtre : PATTERN tenu + NOTE REPEAT, d'une touche ou d'un clic."""
    from mr_brain.sim import KEY_RAND, Target

    panel = SimPanel(2000)
    chord = [("PATTERN", True), ("NOTE_REPEAT", True), ("NOTE_REPEAT", False), ("PATTERN", False)]
    events = panel.key(KEY_RAND, True, 0)
    assert [(e.name, e.pressed) for e in events if isinstance(e, ButtonEvent)] == chord
    assert panel.key(KEY_RAND, False, 0) == []
    x, y, w, h = panel.rects[Target("macro", "PREV")]
    events = panel.mouse(x + w // 2, y + h // 2, 1, True)
    names = [e.name for e in events if isinstance(e, ButtonEvent) and e.pressed]
    assert names == ["SHIFT", "PATTERN", "NOTE_REPEAT"]
