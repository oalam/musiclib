"""Écrans de miss-tables sur la MK2 (slice 34.D) : l'app dessine ses deux écrans de
256 × 64 et les envoie en SysEx sur son port de sortie, par tranches de 8 lignes.

Même format que les écrans de miss-track vers `mr-brain trackz` (`trackz.py`) :
`7D 01 <écran> <tranche> <293 octets de 7 bits>`, sans F0 ni F7. La table fait foi dans
`miss-tables/host/ScreenLink.h` (slice 21.D).
"""

from __future__ import annotations

from collections.abc import Sequence

from PIL import Image

from mr_brain import display
from mr_brain.trackz import (
    PACKED_BYTES,
    SYSEX_CHUNK,
    SYSEX_HEADER,
    SYSEX_MANUFACTURER,
    unpack,
)

STALE_NS = 3_000_000_000  # l'app redit tout chaque seconde : au-delà, elle est fermée


class SynthScreens:
    """Les deux écrans de l'app, tenus à jour tranche par tranche."""

    def __init__(self) -> None:
        self._frames = [bytearray(display.FRAME_BYTES) for _ in range(display.N_DISPLAYS)]
        self._seen: int | None = None  # instant de la dernière tranche reçue

    def feed(self, data: Sequence[int], now: int) -> bool:
        """Un SysEx de l'app (sans F0 ni F7). Faux : ce n'est pas une tranche valide."""
        if len(data) != SYSEX_HEADER + PACKED_BYTES:
            return False
        if data[0] != SYSEX_MANUFACTURER or data[1] != SYSEX_CHUNK:
            return False
        screen, chunk = data[2], data[3]
        if screen >= display.N_DISPLAYS or chunk >= display.N_CHUNKS:
            return False
        at = chunk * display.CHUNK_BYTES
        self._frames[screen][at : at + display.CHUNK_BYTES] = unpack(data[SYSEX_HEADER:])
        self._seen = now
        return True

    def fresh(self, now: int) -> bool:
        """L'app a écrit il y a peu : ses écrans valent d'être montrés."""
        return self._seen is not None and now - self._seen <= STALE_NS

    def image(self, screen: int) -> Image.Image:
        """L'écran 0 (gauche) ou 1, tel que l'app l'a dessiné."""
        return Image.frombytes("1", (display.WIDTH, display.HEIGHT), bytes(self._frames[screen]))
