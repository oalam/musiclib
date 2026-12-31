from __future__ import annotations

import pytest

from mr_brain import remote
from mr_brain.remote import Remote


def test_table_matches_miss_tables() -> None:
    """La table de `miss-tables/host/Remote.h`, recopiée à la main (21.A)."""
    assert remote.CHANNEL == 16
    assert (remote.CC_ENCODER, remote.CC_ENCODER_FAST, remote.CC_ENCODER_FINE) == (16, 24, 32)
    assert remote.CC_ENCODER_ALT == 40  # slice 38
    assert remote.COURSE == 1024
    assert (remote.CC_PART, remote.CC_ZONE, remote.CC_PAGE) == (102, 103, 104)
    assert len(remote.ZONES) == 8


def test_part_zone_and_page() -> None:
    assert remote.part(1) == Remote(102, 1)
    assert remote.zone(3) == Remote(103, 3)
    assert remote.page(1) == Remote(104, 1)
    assert remote.page(-1) == Remote(104, 127)
    assert remote.perf() == Remote(108, 127)  # slice 37


def test_turn_is_relative_in_twos_complement() -> None:
    assert remote.turn(1, 5) == [Remote(16, 5)]
    assert remote.turn(8, -2) == [Remote(23, 126)]
    assert remote.turn(3, 1, remote.CC_ENCODER_FINE) == [Remote(34, 1)]
    assert remote.turn(8, -1, remote.CC_ENCODER_ALT) == [Remote(47, 127)]
    assert remote.turn(1, 0) == []


def test_turn_splits_a_fast_gesture() -> None:
    """Au plus 63 pas par message : 64 vaudrait « rien » de l'autre côté."""
    assert remote.turn(2, 130) == [Remote(17, 63), Remote(17, 63), Remote(17, 4)]
    assert remote.turn(2, -64) == [Remote(17, 65), Remote(17, 127)]


def test_patch_browser_messages() -> None:
    """Choix du patch (34.E) : liste ouverte ou fermée, patch et famille en relatif."""
    assert remote.browser(True) == Remote(105, 127)
    assert remote.browser(False) == Remote(105, 0)
    assert remote.aim(True) == Remote(109, 127)
    assert remote.aim(False) == Remote(109, 0)
    assert remote.patch(2) == [Remote(106, 2)]
    assert remote.patch(-1) == [Remote(106, 127)]
    assert remote.family(1) == Remote(107, 1)
    assert remote.family(-1) == Remote(107, 127)


def test_patch_by_name_matches_miss_tables() -> None:
    """Slice 39.A : les deux SysEx de la 28.B de miss-tables (`host/Remote.h`)."""
    assert remote.patch_prepare(1, "pad/brume").data == (0x7D, 0x04, 1, *b"pad/brume")
    assert remote.patch_apply(0).data == (0x7D, 0x05, 0)


def test_patch_in_place_from_the_app() -> None:
    """Slice 39.B : le SysEx `7D 06` de la 28.C de miss-tables."""
    assert remote.patch_in_place((0x7D, 0x06, 1, 2, *b"pad/brume")) == (1, 2, "pad/brume")
    assert remote.patch_in_place((0x7D, 0x06, 0, 0)) == (0, 0, "")
    assert remote.patch_in_place((0x7D, 0x01, 0, 0, 1, 2)) is None  # tranche d'écran
    assert remote.patch_in_place((0x7D, 0x06, 2, 1)) is None  # partie 3
    assert remote.patch_in_place((0x7D, 0x06, 0, 3)) is None  # état inconnu


def test_seq_messages_to_the_app() -> None:
    """Slice 33.B de miss-tables : pads de pas et page affichée, SysEx `7D 07` à `7D 0A`."""
    assert remote.seq_press(16, 35, 100, 48).data == (0x7D, 0x07, 16, 35, 100, 48)
    assert remote.seq_pressure(17, 127, 90).data == (0x7D, 0x08, 17, 127, 90)
    assert remote.seq_release(0, 3).data == (0x7D, 0x09, 0, 3)
    assert remote.seq_view(12, 7).data == (0x7D, 0x0A, 12, 7)
    assert remote.seq_length(13, 8).data == (0x7D, 0x0C, 13, 8)
    for pages in (0, 9):
        with pytest.raises(remote.SeqRangeError):
            remote.seq_length(0, pages)
    assert remote.seq_copy_step(4, 0, 19).data == (0x7D, 0x0D, 4, 0, 19)
    assert remote.seq_copy_page(4, 0, 7).data == (0x7D, 0x0E, 4, 0, 7)
    assert remote.seq_copy_track(12, 17).data == (0x7D, 0x0F, 12, 17)
    assert remote.seq_clear(4, remote.CLEAR_PAGE, 2).data == (0x7D, 0x10, 4, 1, 2)
    assert remote.seq_clear(4, remote.CLEAR_ALL).data == (0x7D, 0x10, 4, 2, 0)
    assert remote.seq_write(16, 100, 90, 6, 60).data == (0x7D, 0x11, 16, 100, 90, 6, 60)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_copy_page(0, 0, 8)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_copy_track(0, 18)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_clear(0, 4)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_write(0, 0, 0, 4, 60)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_write(0, 0, 90, 0, 60)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_press(18, 0, 100, 48)  # track 19
    with pytest.raises(remote.SeqRangeError):
        remote.seq_press(0, 0, 0, 48)  # vélocité 0
    with pytest.raises(remote.SeqRangeError):
        remote.seq_press(0, 128, 100, 48)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_pressure(0, 0, 128)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_release(-1, 0)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_view(0, 8)


def test_seq_page_from_the_app() -> None:
    """Slice 33.B de miss-tables : l'état de la page, SysEx `7D 0B`."""
    steps = (2, 1, 1, 2) + (0,) * 12
    page = remote.seq_page((0x7D, 0x0B, 17, 1, 19, 1, 17, *steps))
    assert page == remote.SeqPage(track=17, page=1, length=20, head=17, steps=steps)
    stopped = remote.seq_page((0x7D, 0x0B, 0, 0, 127, 0, 0, *steps))
    assert stopped is not None
    assert stopped.length == 128
    assert stopped.head is None
    assert remote.seq_page((0x7D, 0x06, 1, 2, *b"pad/brume")) is None  # nom d'un patch
    assert remote.seq_page((0x7D, 0x0B, 18, 0, 15, 0, 0, *steps)) is None  # track 19
    assert remote.seq_page((0x7D, 0x0B, 0, 0, 15, 0, 0, *steps[:15])) is None  # 15 états
    locked = remote.seq_page((0x7D, 0x0B, 0, 0, 15, 0, 0, 3, *steps[1:]))  # miss-tables 33.D.2
    assert locked is not None and locked.steps[0] == remote.STEP_LOCKED
    assert remote.seq_page((0x7D, 0x0B, 0, 0, 15, 0, 0, 4, *steps[1:])) is None  # état inconnu


def test_seq_cc_locks_of_the_dt2_tracks() -> None:
    assert remote.seq_lock_cc(2, 74, 100).data == (0x7D, 0x12, 2, 74, 100)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_lock_cc(16, 74, 100)  # une partie du synthé
    with pytest.raises(remote.SeqRangeError):
        remote.seq_lock_cc(2, 74, 128)
    assert remote.seq_free_cc((0x7D, 0x13, 2, 74)) == (2, 74)
    assert remote.seq_free_cc((0x7D, 0x13, 16, 74)) is None
    assert remote.seq_free_cc((0x7D, 0x13, 2)) is None
    assert {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 15} == remote.RELAY_TRACKS


def test_seq_pages_and_chord_notes() -> None:
    assert remote.seq_show(2) == remote.Remote(110, 2)
    assert remote.seq_show(0) == remote.Remote(110, 0)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_show(4)
    assert remote.seq_note(16, 5, 60, True).data == (0x7D, 0x1B, 16, 5, 60, 1)
    assert remote.seq_note(4, 127, 48, False).data == (0x7D, 0x1B, 4, 127, 48, 0)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_note(4, 0, 128, False)
    assert remote.zone(remote.ZONE_MOD) == remote.Remote(103, 8)
