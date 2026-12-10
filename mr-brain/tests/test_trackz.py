from __future__ import annotations

import pytest

from mr_brain import trackz
from mr_brain.engine import ControlChange
from mr_brain.hid_mk2 import (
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
    assert trackz.translate(PadEvent(0, True, 2000)) == []  # les pads passent par pad_messages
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


def _pack(rows: bytes) -> list[int]:
    """Ce que fait l'app miss-track : groupes de 7 octets, précédés de leurs bits de poids fort."""
    out: list[int] = []
    for at in range(0, len(rows), 7):
        group = rows[at : at + 7]
        out.append(sum((b >> 7) << i for i, b in enumerate(group)))
        out.extend(b & 0x7F for b in group)
    return out


def _chunk_sysex(screen: int, chunk: int, rows: bytes) -> list[int]:
    return [0x7D, 0x01, screen, chunk, *_pack(rows)]


def test_unpack_restores_the_high_bits() -> None:
    rows = bytes((i * 37 + 11) % 256 for i in range(256))
    packed = _pack(rows)
    assert len(packed) == trackz.PACKED_BYTES == 293
    assert all(b < 0x80 for b in packed)
    assert trackz.unpack(packed) == rows


def test_screen_report_is_the_hid_report_of_the_chunk() -> None:
    rows = bytes((i * 5) % 256 for i in range(256))
    report = trackz.screen_report(_chunk_sysex(1, 3, rows))
    assert report is not None
    assert report[:9] == bytes([0xE1, 0, 0, 24, 0, 32, 0, 8, 0])  # écran droit, ligne 24
    assert report[9:] == rows


@pytest.mark.parametrize(
    "data",
    [
        [0x7E, 0x01, 0, 0, *([0] * 293)],  # autre identifiant
        [0x7D, 0x02, 0, 0, *([0] * 293)],  # autre commande
        [0x7D, 0x01, 2, 0, *([0] * 293)],  # écran inexistant
        [0x7D, 0x01, 0, 8, *([0] * 293)],  # tranche inexistante
        [0x7D, 0x01, 0, 0, *([0] * 292)],  # trop court
        [],
    ],
)
def test_screen_report_ignores_anything_else(data: list[int]) -> None:
    assert trackz.screen_report(data) is None


def test_pads_send_cc_32_to_47_once_per_press_and_release() -> None:
    down: set[int] = set()
    # index 0 = pad 13 (en haut à gauche) : CC 32 + 12
    assert trackz.pad_messages(PadEvent(0, True, 2000), down) == [ControlChange(0, 44, 127)]
    assert trackz.pad_messages(PadEvent(0, True, 2500), down) == []  # pression qui change
    assert trackz.pad_messages(PadEvent(0, False, 0), down) == [ControlChange(0, 44, 0)]
    assert trackz.pad_messages(PadEvent(0, False, 0), down) == []
    # index 12 = pad 1 (en bas à gauche)
    assert trackz.pad_messages(PadEvent(12, True, 2000), down) == [ControlChange(0, 32, 127)]


def test_scene_state_reads_slots_held_side_and_used_scenes() -> None:
    # ce que l'app envoie pour A:--, B:14, B tenu, scènes 1, 8 et 16 verrouillées
    state = trackz.scene_state([0x7D, 0x02, 0, 14, 2, 0x01, 0x01, 0x02])
    assert state == trackz.SceneState(slots=(0, 14), held=1, used=1 | 1 << 7 | 1 << 15)
    assert trackz.scene_state([0x7D, 0x02, 0, 14, 0, 0, 0, 0]) == trackz.SceneState(slots=(0, 14))


@pytest.mark.parametrize(
    "data",
    [
        [0x7D, 0x02, 0, 14, 2, 0, 0],  # trop court
        [0x7D, 0x03, 0, 14, 2, 0, 0, 0],  # autre commande
        [0x7D, 0x02, 17, 0, 0, 0, 0, 0],  # scène hors bornes
        [0x7D, 0x02, 0, 0, 3, 0, 0, 0],  # emplacement tenu hors bornes
    ],
)
def test_scene_state_ignores_anything_else(data: list[int]) -> None:
    assert trackz.scene_state(data) is None


def test_scene_leds_show_groups_dim_and_slots_in_two_tints() -> None:
    # A:01, B:14 ; scènes 1, 6 et 14 verrouillées, 15 aussi mais nulle part en place
    scenes = trackz.SceneState(slots=(1, 14), used=1 | 1 << 5 | 1 << 13 | 1 << 14)
    state = trackz.leds(set(), scenes)
    pad = trackz.PAD_INDEX
    assert state.pads[pad[1]] == trackz.SIDE_FULL[0]  # scène en A : blanc
    assert state.pads[pad[14]] == trackz.SIDE_FULL[1]  # scène en B : magenta
    assert state.pads[pad[6]] == trackz.SCENE_GROUP_DIM[1]  # STUTTER, faible
    assert state.pads[pad[15]] == trackz.SCENE_GROUP_DIM[3]  # FILTERS, faible
    assert state.pads[pad[2]] == (0, 0, 0)  # scène vide
    assert state.groups[GROUPS.index("A")] == trackz.SIDE_REST[0]
    assert state.groups[GROUPS.index("B")] == trackz.SIDE_REST[1]

    held_b = trackz.leds({"GROUP_B"}, trackz.SceneState(slots=(1, 14), held=1, used=scenes.used))
    assert held_b.pads[pad[14]] == trackz.SIDE_FULL[1]
    assert held_b.pads[pad[1]] == trackz.SCENE_GROUP_DIM[0]  # A n'est pas tenu : couleur du groupe
    assert held_b.groups[GROUPS.index("B")] == trackz.SIDE_FULL[1]


def test_empty_slot_turns_its_group_button_off() -> None:
    state = trackz.leds(set(), trackz.SceneState(slots=(0, 3)))
    assert state.groups[GROUPS.index("A")] == (0, 0, 0)
    assert state.groups[GROUPS.index("B")] == trackz.SIDE_REST[1]
    assert state.pads[trackz.PAD_INDEX[3]] == trackz.SIDE_FULL[1]
