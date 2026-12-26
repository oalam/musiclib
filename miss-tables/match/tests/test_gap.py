from __future__ import annotations

from pathlib import Path

import numpy as np
import pytest
import soundfile as sf

from miss_match.bands import Samples
from miss_match.gap import (
    GapError,
    envelope_similarity,
    measure,
    measure_files,
    read_mono,
    spectral_gap,
)

RATE = 48000


def tone(hz: float, decay: float = 8.0, rate: int = RATE, seconds: float = 0.5) -> Samples:
    t = np.arange(round(seconds * rate)) / rate
    return np.sin(2 * np.pi * hz * t) * np.exp(-decay * t)


def test_un_son_contre_lui_meme() -> None:
    x = tone(440.0)
    report = measure(x, RATE, 0.25 * x, RATE)
    assert report.bands_db < 1e-6
    assert report.spectral_db < 1e-6
    assert report.envelope == pytest.approx(1.0)


def test_l_ecart_spectral_separe_les_timbres() -> None:
    x = tone(440.0)
    assert spectral_gap(x, RATE, tone(460.0), RATE) < spectral_gap(x, RATE, tone(5000.0), RATE)


def test_l_enveloppe_separe_les_chutes() -> None:
    x = tone(440.0, decay=8.0)
    close = envelope_similarity(x, RATE, tone(440.0, decay=9.0), RATE)
    far = envelope_similarity(x, RATE, tone(440.0, decay=80.0), RATE)
    assert far < close <= 1.0


def test_deux_cadences_se_comparent() -> None:
    report = measure(tone(1000.0), RATE, tone(1000.0, rate=44100), 44100)
    assert report.spectral_db < 1.0
    assert report.envelope > 0.99


def test_son_muet_refuse() -> None:
    with pytest.raises(GapError):
        measure(tone(440.0), RATE, np.zeros(1000), RATE)


def test_fichiers(tmp_path: Path) -> None:
    stereo = np.stack([tone(440.0), tone(440.0)], axis=1)
    sf.write(str(tmp_path / "a.wav"), stereo, RATE)
    sf.write(str(tmp_path / "b.wav"), tone(880.0), RATE)
    mono, rate = read_mono(tmp_path / "a.wav")
    assert rate == RATE and mono.ndim == 1
    assert measure_files(tmp_path / "a.wav", tmp_path / "b.wav").spectral_db > 1.0
    with pytest.raises(GapError):
        read_mono(tmp_path / "absent.wav")
