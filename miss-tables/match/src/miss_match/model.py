"""Modèle entraîné de zéro : un petit transformeur qui lit le mel d'une note (slice 15.C, V1).

Exemple, palier a : le mel de 128 bandes x 150 trames est découpé en 8 x 15
pavés de 16 bandes x 10 trames (53 ms) ; 6 couches de 256 valeurs plus loin,
deux têtes rendent 31 valeurs de 0 à 1 et les classes de 3 réglages à crans.

- Le niveau est retiré à l'entrée (dB sous la bande la plus forte du son, sur
  `DEPTH_DB`) : les mesures d'écart ne le voient pas, et un son de référence
  n'arrive pas au niveau des rendus du moteur.
- La note jouée et la durée tenue entrent à côté du mel : sans elles, la
  hauteur de la source et la note se confondent.
"""

from __future__ import annotations

import torch
from pydantic import BaseModel, ConfigDict
from torch import Tensor, nn

DEPTH_DB = 80.0  # profondeur gardée sous la bande la plus forte
NOTE_CENTER = 60.0
NOTE_SPAN = 24.0


class ModelSpec(BaseModel):
    """Forme du modèle ; écrite dans sa fiche, elle suffit à le reconstruire."""

    model_config = ConfigDict(frozen=True)

    kind: str = "mel-zero"
    bands: int
    frames: int
    step_db: float
    patch_bands: int = 16
    patch_frames: int = 10
    dim: int = 256
    depth: int = 6
    heads: int = 4
    continuous: int  # sorties de 0 à 1
    classes: list[int]  # tailles des têtes à choix


class ModelError(Exception):
    """Forme de modèle ou d'entrée incohérente."""


class MelTransformer(nn.Module):
    def __init__(self, spec: ModelSpec) -> None:
        super().__init__()
        if spec.bands % spec.patch_bands:
            raise ModelError(f"{spec.bands} bandes ne se découpent pas par {spec.patch_bands}")
        self.spec = spec
        self.pad = -spec.frames % spec.patch_frames
        tokens = (spec.bands // spec.patch_bands) * ((spec.frames + self.pad) // spec.patch_frames)
        size = (spec.patch_bands, spec.patch_frames)
        self.embed = nn.Conv2d(1, spec.dim, kernel_size=size, stride=size)
        self.played = nn.Linear(2, spec.dim)  # note et durée tenue
        self.place = nn.Parameter(torch.zeros(1, tokens + 1, spec.dim))
        nn.init.trunc_normal_(self.place, std=0.02)
        layer = nn.TransformerEncoderLayer(
            spec.dim,
            spec.heads,
            dim_feedforward=4 * spec.dim,
            dropout=0.0,
            activation="gelu",
            batch_first=True,
            norm_first=True,
        )
        self.encoder = nn.TransformerEncoder(layer, spec.depth, enable_nested_tensor=False)
        self.norm = nn.LayerNorm(spec.dim)
        self.units = nn.Linear(spec.dim, spec.continuous)
        self.choices = nn.Linear(spec.dim, sum(spec.classes))

    def forward(self, mel: Tensor, note: Tensor, held: Tensor) -> tuple[Tensor, list[Tensor]]:
        """`mel` [lot, bandes, trames] tel que gardé sur disque ; rend valeurs et scores."""
        db = mel.float() * self.spec.step_db
        under = db - db.amax(dim=(1, 2), keepdim=True)
        x = under.clamp(min=-DEPTH_DB) / (DEPTH_DB / 2.0) + 1.0  # de -1 à 1
        x = nn.functional.pad(x, (0, self.pad), value=-1.0).unsqueeze(1)
        tokens = self.embed(x).flatten(2).transpose(1, 2)
        played = torch.stack([(note.float() - NOTE_CENTER) / NOTE_SPAN, held.float()], dim=1)
        tokens = torch.cat([self.played(played).unsqueeze(1), tokens], dim=1) + self.place
        pooled = self.norm(self.encoder(tokens).mean(dim=1))
        scores = self.choices(pooled)
        return torch.sigmoid(self.units(pooled)), list(scores.split(self.spec.classes, dim=1))
