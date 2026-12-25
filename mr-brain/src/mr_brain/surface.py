"""Surface de jeu : ce que la boucle de `play` attend de la MK2 (slice 32.A).

La boucle lit des évènements, pose des LED et montre une image par écran, sans
savoir si la MK2 est réelle (`Mk2Surface`, HID) ou simulée (`sim.SimSurface`,
fenêtre et clavier du Mac).
"""

from __future__ import annotations

from typing import Protocol

from mr_brain import display
from mr_brain.hid_mk2 import PAD_THRESHOLD, Event, InputDecoder, LedState, Mk2Device


class Surface(Protocol):
    def poll(self, timeout_ms: int = 1) -> list[Event]:
        """Évènements arrivés depuis le dernier appel ; attend au plus `timeout_ms`."""
        ...

    def send_leds(self, leds: LedState) -> None: ...

    def show(self, screen: int, frame: bytes) -> None:
        """Trame d'un écran, au format de `display.image_to_frame`."""
        ...

    def close(self) -> None: ...


class Mk2Surface:
    """La MK2 réelle : rapports HID décodés en évènements, trames en rapports."""

    def __init__(self, dev: Mk2Device, pad_threshold: int = PAD_THRESHOLD) -> None:
        self._dev = dev
        self._decoder = InputDecoder(pad_threshold=pad_threshold)

    @classmethod
    def open(cls, pad_threshold: int = PAD_THRESHOLD) -> Mk2Surface:
        return cls(Mk2Device.open(), pad_threshold)

    def poll(self, timeout_ms: int = 1) -> list[Event]:
        return self._decoder.feed(self._dev.read(timeout_ms=timeout_ms))

    def send_leds(self, leds: LedState) -> None:
        self._dev.send_leds(leds)

    def show(self, screen: int, frame: bytes) -> None:
        for report in display.frame_reports(screen, frame):
            self._dev.write(report)

    def close(self) -> None:
        self._dev.close()
