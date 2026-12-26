from __future__ import annotations

import numpy as np

from miss_match.bands import (
    BANDS,
    FLOOR,
    LONG,
    SHORT,
    Samples,
    band_features,
    band_gap,
    from_attack,
)

RATE = 48000


def tone(hz: float, seconds: float = 0.3, decay: float = 20.0) -> Samples:
    t = np.arange(round(seconds * RATE)) / RATE
    return np.sin(2 * np.pi * hz * t) * np.exp(-decay * t)


def test_seize_bandes_trois_fenetres() -> None:
    assert band_features(tone(1000.0), RATE, LONG).shape == (3, len(BANDS) - 1)
    assert band_features(tone(1000.0), RATE, SHORT).shape == (3, 16)


def test_ecart_nul_avec_soi_meme_et_sans_egard_au_niveau() -> None:
    x = tone(2000.0)
    same = band_features(x, RATE, LONG)
    assert band_gap(same, same) == 0.0
    assert band_gap(band_features(0.1 * x, RATE, LONG), same) < 1e-6


def test_ecart_croit_avec_la_distance_en_frequence() -> None:
    target = band_features(tone(1000.0), RATE, LONG)
    near = band_gap(band_features(tone(1100.0), RATE, LONG), target)
    far = band_gap(band_features(tone(9000.0), RATE, LONG), target)
    assert 0.0 <= near < far


def test_le_silence_avant_l_attaque_ne_compte_pas() -> None:
    x = tone(3000.0)
    late = np.concatenate([np.zeros(4800), x])
    assert band_gap(band_features(late, RATE, LONG), band_features(x, RATE, LONG)) < 1e-6
    assert len(from_attack(late)) == len(from_attack(x))


def test_plancher_et_son_nul() -> None:
    assert band_features(tone(1000.0), RATE, LONG).min() >= FLOOR
    assert from_attack(np.zeros(100)).size == 100
