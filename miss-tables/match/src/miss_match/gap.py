"""Mesure d'écart entre un son de référence et un rendu (ARBITRAGES.md, slice 15, point V7).

Trois mesures, toutes prises depuis l'attaque et indépendantes du niveau :

- l'écart par bandes de `cale_fmdrum.py` (`miss_match.bands`), qui reste le juge ;
- un écart spectral multi-échelle, en dB ;
- la ressemblance de l'enveloppe RMS, de -1 à 1.

Aucune ne porte sur les réglages : on juge le son.
"""

from __future__ import annotations

from pathlib import Path

import numpy as np
import numpy.typing as npt
import soundfile as sf
from numpy.lib.stride_tricks import sliding_window_view
from pydantic import BaseModel

from miss_match.bands import LONG, Samples, Window, band_features, band_gap, from_attack

# Fenêtres de l'écart multi-échelle, en secondes : 64 à 2 048 échantillons à 48 kHz.
SCALES = tuple(n / 48000.0 for n in (64, 128, 256, 512, 1024, 2048))
# Bandes de l'écart multi-échelle : 48 bandes géométriques de 50 Hz à 20 kHz.
EDGES: Samples = np.geomspace(50.0, 20000.0, 49)
SPECTRAL_FLOOR = -60.0  # dB sous la bande la plus forte du son
ENVELOPE_FRAME = 0.010  # secondes
ENVELOPE_HOP = 0.005
LONGEST = 4.0  # secondes comparées au plus (proposition 6 : une note de 4 s au plus)
SILENT = 1e-4  # crête sous laquelle un son est tenu pour muet (celle de cale_fmdrum.py)


class GapError(Exception):
    """Son illisible ou muet : pas de mesure possible."""


class GapReport(BaseModel):
    """Les trois mesures d'un rendu contre sa référence."""

    bands_db: float  # écart par bandes, le juge : 0 = identique
    spectral_db: float  # écart spectral multi-échelle : 0 = identique
    envelope: float  # ressemblance de l'enveloppe RMS : 1 = même forme


def read_mono(path: Path) -> tuple[Samples, int]:
    """Lit un fichier son, canaux moyennés."""
    try:
        data, rate = sf.read(str(path), always_2d=True, dtype="float64")
    except (OSError, RuntimeError) as error:
        raise GapError(f"son illisible : {path}") from error
    return np.asarray(data.mean(axis=1), dtype=np.float64), int(rate)


def _span(x: Samples, rate: int, seconds: float) -> Samples:
    """Le son depuis l'attaque, ramené à `seconds` par coupe ou silence ajouté."""
    n = round(seconds * rate)
    x = from_attack(x)[:n]
    return np.pad(x, (0, n - len(x)))


def _band_levels(x: Samples, rate: int, seconds: float) -> tuple[Samples, npt.NDArray[np.bool_]]:
    """Niveau en dB par trame et par bande pour une fenêtre de `seconds`, et les bandes résolues."""
    size = max(16, round(seconds * rate))
    hop = max(1, size // 4)
    fft = 2 * size  # même pas en Hz d'une cadence à l'autre, à l'arrondi de la fenêtre près
    if len(x) < size:
        x = np.pad(x, (0, size - len(x)))
    frames = sliding_window_view(x, size)[::hop] * np.hanning(size)
    power = np.abs(np.fft.rfft(frames, fft, axis=1)) ** 2
    band = np.searchsorted(EDGES, np.fft.rfftfreq(fft, 1.0 / rate), side="right") - 1
    count = len(EDGES) - 1
    resolved = np.array([bool((band == b).any()) for b in range(count)])
    energy = np.stack([power[:, band == b].sum(axis=1) for b in range(count)], axis=1)
    top = float(energy.max())
    if top <= 0.0:
        return np.full(energy.shape, SPECTRAL_FLOOR), resolved
    return np.maximum(10.0 * np.log10(energy / top + 1e-12), SPECTRAL_FLOOR), resolved


def spectral_gap(ref: Samples, ref_rate: int, got: Samples, got_rate: int) -> float:
    """Écart spectral multi-échelle, en dB : moyenne des écarts de niveau par bande et par trame.

    Chaque échelle est une durée de fenêtre, non un nombre d'échantillons : deux sons de
    cadences différentes se comparent sans rééchantillonnage. Les cases où les deux sons
    sont au plancher ne comptent pas.
    """
    seconds = min(LONGEST, len(from_attack(ref)) / ref_rate)
    a, b = _span(ref, ref_rate, seconds), _span(got, got_rate, seconds)
    gaps = []
    for scale in SCALES:
        la, ra = _band_levels(a, ref_rate, scale)
        lb, rb = _band_levels(b, got_rate, scale)
        frames = min(len(la), len(lb))
        la, lb = la[:frames][:, ra & rb], lb[:frames][:, ra & rb]
        heard = np.maximum(la, lb) > SPECTRAL_FLOOR
        if heard.any():
            gaps.append(float(np.abs(la - lb)[heard].mean()))
    return float(np.mean(gaps)) if gaps else 0.0


def _envelope(x: Samples, rate: int) -> Samples:
    size, hop = round(ENVELOPE_FRAME * rate), round(ENVELOPE_HOP * rate)
    if len(x) < size:
        x = np.pad(x, (0, size - len(x)))
    return np.asarray(np.sqrt((sliding_window_view(x, size)[::hop] ** 2).mean(axis=1)))


def envelope_similarity(ref: Samples, ref_rate: int, got: Samples, got_rate: int) -> float:
    """Corrélation des enveloppes RMS (trames de 10 ms) ; 0 si l'une est plate."""
    seconds = min(LONGEST, len(from_attack(ref)) / ref_rate)
    a = _envelope(_span(ref, ref_rate, seconds), ref_rate)
    b = _envelope(_span(got, got_rate, seconds), got_rate)
    frames = min(len(a), len(b))
    a, b = a[:frames], b[:frames]
    if frames < 2 or a.std() == 0.0 or b.std() == 0.0:
        return 0.0
    return float(np.corrcoef(a, b)[0, 1])


def measure(
    ref: Samples, ref_rate: int, got: Samples, got_rate: int, windows: list[Window] | None = None
) -> GapReport:
    """Les trois mesures de `got` contre `ref`. `windows` : fenêtres de l'écart par bandes."""
    for name, x in (("référence", ref), ("rendu", got)):
        if x.size == 0 or float(np.abs(x).max()) < SILENT:
            raise GapError(f"{name} muet")
    chosen = windows or LONG
    return GapReport(
        bands_db=band_gap(
            band_features(got, got_rate, chosen), band_features(ref, ref_rate, chosen)
        ),
        spectral_db=spectral_gap(ref, ref_rate, got, got_rate),
        envelope=envelope_similarity(ref, ref_rate, got, got_rate),
    )


def measure_files(
    reference: Path, rendered: Path, windows: list[Window] | None = None
) -> GapReport:
    """`measure` sur deux fichiers son."""
    ref, ref_rate = read_mono(reference)
    got, got_rate = read_mono(rendered)
    return measure(ref, ref_rate, got, got_rate, windows)
