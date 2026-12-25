"""Surface de la MK2 réelle : rapports HID en évènements, trames en rapports (slice 32.A)."""

from __future__ import annotations

from mr_brain import display
from mr_brain.hid_mk2 import (
    PADS_REPORT_LEN,
    REPORT_LED_PADS,
    REPORT_PADS,
    LedState,
    Mk2Device,
    PadEvent,
)
from mr_brain.surface import Mk2Surface, Surface


class FakeHandle:
    def __init__(self, reports: list[bytes]) -> None:
        self.reports = reports
        self.written: list[bytes] = []
        self.closed = False

    def write(self, data: list[int]) -> int:
        self.written.append(bytes(data))
        return len(data)

    def read(self, max_length: int, timeout_ms: int = 0) -> list[int]:
        return list(self.reports.pop(0)) if self.reports else []

    def get_input_report(self, report_num: int, max_length: int) -> list[int]:
        return []

    def close(self) -> None:
        self.closed = True


def _pads_report(pad: int, pressure: int) -> bytes:
    data = bytearray(PADS_REPORT_LEN)
    data[0] = REPORT_PADS
    for k in range(16):
        value = pressure if k == pad else 0
        data[1 + 2 * k] = value & 0xFF
        data[2 + 2 * k] = k << 4 | value >> 8
    return bytes(data)


def _surface(reports: list[bytes]) -> tuple[Mk2Surface, FakeHandle]:
    handle = FakeHandle(reports)
    return Mk2Surface(Mk2Device(handle), pad_threshold=200), handle


def test_poll_decodes_a_pad_hit_and_its_release() -> None:
    surface, _ = _surface([_pads_report(3, 1500), _pads_report(3, 0)])
    assert surface.poll() == [PadEvent(3, True, 1500)]
    assert surface.poll() == [PadEvent(3, False, 0)]
    assert surface.poll() == []


def test_show_writes_the_eight_chunks_of_a_screen() -> None:
    surface, handle = _surface([])
    surface.show(1, display.image_to_frame(display.new_image()))
    assert len(handle.written) == display.N_CHUNKS
    assert all(report[0] == 0xE1 for report in handle.written)


def test_leds_and_close_reach_the_device() -> None:
    surface, handle = _surface([])
    surface.send_leds(LedState.off())
    assert handle.written[0][0] == REPORT_LED_PADS
    surface.close()
    assert handle.closed


def test_the_real_mk2_is_a_surface() -> None:
    surface: Surface = _surface([])[0]
    assert surface.poll(timeout_ms=0) == []
