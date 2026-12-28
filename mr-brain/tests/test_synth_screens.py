from __future__ import annotations

from mr_brain import display
from mr_brain.synth_screens import STALE_NS, SynthScreens

SECOND = 1_000_000_000


def pack(rows: bytes) -> list[int]:
    """Tassage de `miss-tables/host/ScreenLink.h` : groupes de 7 précédés des poids forts."""
    out: list[int] = []
    for at in range(0, len(rows), 7):
        group = rows[at : at + 7]
        out.append(sum((b >> 7) << i for i, b in enumerate(group)))
        out.extend(b & 0x7F for b in group)
    return out


def chunk(screen: int, index: int, rows: bytes) -> list[int]:
    return [0x7D, 0x01, screen, index, *pack(rows)]


def test_a_chunk_lands_in_its_screen() -> None:
    screens = SynthScreens()
    assert not screens.fresh(0)
    rows = bytes([0x80, 0x7F, 0xFF] + [0] * 252 + [0xC3])
    assert screens.feed(chunk(1, 3, rows), SECOND)
    frame = display.image_to_frame(screens.image(1))
    assert frame[3 * 256 : 4 * 256] == rows
    assert frame[: 3 * 256] == bytes(3 * 256)  # les autres tranches ne bougent pas
    assert display.image_to_frame(screens.image(0)) == bytes(display.FRAME_BYTES)


def test_other_sysex_are_ignored() -> None:
    screens = SynthScreens()
    rows = bytes(256)
    assert not screens.feed([0x7D, 0x02, 0, 0, 0, 0, 0, 0], 0)  # autre message
    assert not screens.feed(chunk(2, 0, rows), 0)  # pas de troisième écran
    assert not screens.feed(chunk(0, 8, rows), 0)  # pas de neuvième tranche
    assert not screens.feed(chunk(0, 0, rows)[:-1], 0)  # tronqué
    assert not screens.fresh(0)


def test_screens_go_stale_when_the_app_stops() -> None:
    screens = SynthScreens()
    screens.feed(chunk(0, 0, bytes(256)), SECOND)
    assert screens.fresh(SECOND + STALE_NS)
    assert not screens.fresh(SECOND + STALE_NS + 1)


def test_a_partial_band_writes_only_its_columns() -> None:
    """miss-tables v0.73.0 : `7D 03 <écran> <tranche> <col> <count>`, 8 lignes de `count`
    octets. Le reste de la tranche ne bouge pas."""
    screens = SynthScreens()
    screens.feed(chunk(0, 2, bytes([0x11] * 256)), 0)
    cols = bytes(range(0x80, 0x80 + 16))  # 8 lignes de 2 colonnes
    assert screens.feed([0x7D, 0x03, 0, 2, 5, 2, *pack(cols)], SECOND)
    assert screens.fresh(SECOND + STALE_NS)
    band = display.image_to_frame(screens.image(0))[2 * 256 : 3 * 256]
    for row in range(8):
        line = band[row * 32 : (row + 1) * 32]
        assert line[5:7] == cols[row * 2 : row * 2 + 2]
        assert line[:5] == bytes([0x11] * 5) and line[7:] == bytes([0x11] * 25)
    assert not screens.feed([0x7D, 0x03, 0, 2, 31, 2, *pack(cols)], 0)  # déborde de la ligne
    assert not screens.feed([0x7D, 0x03, 0, 8, 5, 2, *pack(cols)], 0)  # pas de neuvième tranche
    assert not screens.feed([0x7D, 0x03, 0, 2, 5, 2, *pack(cols)][:-1], 0)  # tronqué
    assert not screens.feed([0x7D, 0x03, 0, 2, 5, 0], 0)  # aucune colonne
