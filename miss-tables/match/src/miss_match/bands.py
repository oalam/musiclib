"""Écart par bandes : le juge de `tools/cale_fmdrum.py`, mis en commun.

Énergie par 16 bandes de 300 Hz à 20 kHz sur 3 fenêtres de temps depuis
l'attaque, rapportée à l'énergie de la première fenêtre : la mesure ne dépend
donc pas du niveau du son. `cale_fmdrum.py` lit ce module ; il ne dépend que
de numpy (ARBITRAGES.md, slice 15.A et point V7 de la veille).
"""

from __future__ import annotations

from itertools import pairwise

import numpy as np
import numpy.typing as npt

Samples = npt.NDArray[np.float64]
Window = tuple[float, float]

BANDS: Samples = np.geomspace(300.0, 20000.0, 17)  # 16 bandes en progression géométrique
FLOOR = -50.0  # plancher des énergies, en dB
QUIET = -40.0  # sous ce niveau dans la référence, une bande pèse 0,3
QUIET_WEIGHT = 0.3
ATTACK = 0.02  # l'attaque : premier échantillon au-dessus de 2 % de la crête
FFT = 8192
# Fenêtres en secondes depuis l'attaque : son long, son bref (charley fermé, clap).
LONG: list[Window] = [(0.0, 0.04), (0.04, 0.1), (0.1, 0.18)]
SHORT: list[Window] = [(0.0, 0.012), (0.012, 0.03), (0.03, 0.07)]


def from_attack(x: Samples) -> Samples:
    """Le son à partir de son attaque ; un son nul est rendu tel quel."""
    level = np.abs(x)
    if x.size == 0 or level.max() == 0.0:
        return x
    return x[int(np.argmax(level > ATTACK * level.max())) :]


def band_features(x: Samples, rate: int, windows: list[Window]) -> Samples:
    """Énergie en dB par fenêtre et par bande, rapportée à l'énergie de la première fenêtre."""
    x = from_attack(x)
    freq = np.fft.rfftfreq(FFT, 1.0 / rate)
    rows = []
    for start, end in windows:
        n, first = round((end - start) * rate), round(start * rate)
        seg = x[first : first + n]
        seg = np.pad(seg, (0, n - len(seg))) * np.hanning(n)
        power = np.abs(np.fft.rfft(seg, FFT)) ** 2
        rows.append([power[(freq >= lo) & (freq < hi)].sum() for lo, hi in pairwise(BANDS)])
    energy = np.array(rows)
    levels: Samples = np.maximum(10.0 * np.log10(energy / energy[0].sum() + 1e-12), FLOOR)
    return levels


def band_gap(features: Samples, target: Samples) -> float:
    """Écart pondéré, en dB, entre deux relevés de `band_features` ; `target` est la référence."""
    weight = np.where(target > QUIET, 1.0, QUIET_WEIGHT)
    return float((np.abs(features - target) * weight).sum() / weight.sum())
