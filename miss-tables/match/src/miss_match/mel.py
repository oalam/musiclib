"""Spectrogramme mel d'un exemple, tel qu'il est gardé sur disque (ARBITRAGES.md, slice 15.B ; V6).

Exemple : une note de 1,5 s à 48 kHz donne un tableau de 128 bandes x 141
trames d'un octet, soit 18 ko, là où le son en prend 144.

On garde le mel et pas le son (V6). Les niveaux sont en dB, rangés sur un octet
par pas de 0,5 dB de -100 à +27,5 dB ; 0 dB est le niveau d'un sinus à pleine
échelle, à quelques dB près. `decode` rend les dB.
"""

from __future__ import annotations

from functools import lru_cache

import numpy as np
import numpy.typing as npt
from pydantic import BaseModel, ConfigDict

from miss_match.bands import Samples

Mel = npt.NDArray[np.uint8]


class MelError(Exception):
    """Réglages de mel incohérents (bande vide, plage de fréquences hors de la cadence)."""


class MelSpec(BaseModel):
    """Réglages du mel d'un jeu d'exemples ; écrits dans sa fiche, ils ne changent plus."""

    model_config = ConfigDict(frozen=True)

    rate: int = 48000
    window: int = 2048  # fenêtre de Hann : 42,7 ms
    fft: int = 4096  # fenêtre complétée de zéros : un point tous les 11,7 Hz
    hop: int = 512  # pas entre deux trames : 10,7 ms
    bands: int = 128
    fmin: float = 20.0
    fmax: float = 20000.0
    floor_db: float = -100.0
    step_db: float = 0.5

    def frames(self, seconds: float) -> int:
        """Nombre de trames qui couvrent `seconds`."""
        return max(1, -(-round(seconds * self.rate) // self.hop))


def _to_mel(hz: npt.NDArray[np.float64]) -> npt.NDArray[np.float64]:
    return np.asarray(2595.0 * np.log10(1.0 + hz / 700.0), dtype=np.float64)


def _to_hz(mel: npt.NDArray[np.float64]) -> npt.NDArray[np.float64]:
    return np.asarray(700.0 * (10.0 ** (mel / 2595.0) - 1.0), dtype=np.float64)


@lru_cache(maxsize=8)
def filterbank(spec: MelSpec) -> npt.NDArray[np.float64]:
    """Les `bands` triangles du mel sur les points de la transformée : [bandes, fft / 2 + 1]."""
    if not 0.0 < spec.fmin < spec.fmax <= spec.rate / 2:
        raise MelError(f"plage {spec.fmin:g} à {spec.fmax:g} Hz hors de 0 à {spec.rate / 2:g} Hz")
    edges = _to_hz(
        np.linspace(
            _to_mel(np.array([spec.fmin]))[0], _to_mel(np.array([spec.fmax]))[0], spec.bands + 2
        )
    )
    points = np.fft.rfftfreq(spec.fft, 1.0 / spec.rate)
    lo, mid, hi = edges[:-2, None], edges[1:-1, None], edges[2:, None]
    bank = np.maximum(0.0, np.minimum((points - lo) / (mid - lo), (hi - points) / (hi - mid)))
    if not bool((bank.sum(axis=1) > 0.0).all()):
        raise MelError(
            f"bande vide : {spec.bands} bandes pour une transformée de {spec.fft} points"
        )
    return np.asarray(bank, dtype=np.float64)


def log_mel(samples: Samples, spec: MelSpec, frames: int) -> Mel:
    """Mel de `samples` sur `frames` trames depuis le premier échantillon : [bandes, trames]."""
    bank = filterbank(spec)
    needed = (frames - 1) * spec.hop + spec.window
    x = np.zeros(needed, dtype=np.float64)
    kept = min(needed, len(samples))
    x[:kept] = samples[:kept]
    window = np.hanning(spec.window)
    starts = np.arange(frames) * spec.hop
    cut = x[starts[:, None] + np.arange(spec.window)[None, :]] * window
    power = np.abs(np.fft.rfft(cut, n=spec.fft, axis=1)) ** 2 * (2.0 / window.sum()) ** 2
    energy = power @ bank.T  # [trames, bandes]
    db = 10.0 * np.log10(np.maximum(energy, 1e-20))
    steps = np.clip(np.round((db - spec.floor_db) / spec.step_db), 0, 255)
    return np.asarray(steps.T, dtype=np.uint8)


def decode(mel: Mel, spec: MelSpec) -> npt.NDArray[np.float32]:
    """Les niveaux en dB d'un mel gardé sur un octet."""
    return np.asarray(mel.astype(np.float32) * spec.step_db + spec.floor_db, dtype=np.float32)
