"""Cibles du modèle : un patch tiré devient des valeurs de 0 à 1 et des classes, et retour.

Exemple, palier a : le patch d'un charley donne 31 valeurs continues
(`amp.attack`, `source.pitch`, `source.deca`...) et 3 classes (`source.algo`
parmi 7, `source.nrst` et `source.nrm` parmi 2). `decode` refait le patch.

ARBITRAGES.md, slice 15.C (principe, point 2) : une valeur de 0 à 1 pour un
réglage continu, une classe pour un réglage à choix. Les plages se parcourent
comme au tirage (`draw.to_unit` : octaves pour les Hz, racine cubique pour les
durées). Seul le palier a est rangé ici ; les paliers b et c (matrice, blocs
éteints) viendront après le banc des encodeurs.
"""

from __future__ import annotations

import numpy as np
import numpy.typing as npt
from pydantic import BaseModel, ConfigDict

from miss_match.draw import (
    AMP_KEYS,
    FM_DRUM,
    DrawnPatch,
    PatchJson,
    Tier,
    drum_frame,
    from_unit,
    to_unit,
)
from miss_match.params import ParamTable

# Une case à crans devient une classe jusqu'à CLASS_STEPS crans ; au-delà (PHC,
# 92 crans) elle reste une valeur continue, ramenée au cran le plus proche.
CLASS_STEPS = 16

Units = npt.NDArray[np.float32]
Classes = npt.NDArray[np.int64]


class TargetError(Exception):
    """Palier sans cibles, ou patch qui ne porte pas les réglages attendus."""


class Slot(BaseModel):
    """Une cible : un réglage de la table (`case` faux) ou une case de source (0 à 1)."""

    model_config = ConfigDict(frozen=True)

    name: str
    case: bool = False
    steps: int = 0  # crans d'une case ; 0 : continue
    default: float = 0.0  # valeur d'une case que le patch n'écrit pas


class Layout(BaseModel):
    """Ordre des sorties du modèle pour un palier ; écrit dans la fiche du modèle."""

    model_config = ConfigDict(frozen=True)

    tier: Tier
    continuous: list[Slot]
    choices: list[Slot]

    @property
    def classes(self) -> list[int]:
        return [slot.steps for slot in self.choices]


def make_layout(table: ParamTable, tier: Tier) -> Layout:
    """Les cibles du palier `tier`, dans l'ordre de la table du moteur."""
    if tier is not Tier.A:
        raise TargetError(f"cibles du palier {tier.value} non codées (palier a seulement)")
    continuous = [Slot(name=name) for name in (*AMP_KEYS, "source.pitch")]
    choices: list[Slot] = []
    for case in table.source(FM_DRUM).cases:
        slot = Slot(name=case.name, case=True, steps=case.steps, default=case.default)
        (choices if 1 < case.steps <= CLASS_STEPS else continuous).append(slot)
    return Layout(tier=tier, continuous=continuous, choices=choices)


def _value(patch: PatchJson, slot: Slot, table: ParamTable) -> float:
    fallback = slot.default if slot.case else table.param(slot.name).default
    raw = patch.get("params", {}).get(slot.name, fallback)
    if isinstance(raw, bool) or not isinstance(raw, int | float):
        raise TargetError(f"{slot.name} : valeur non numérique ({raw!r})")
    return float(raw)


def encode(layout: Layout, table: ParamTable, drawn: DrawnPatch) -> tuple[Units, Classes]:
    """Les cibles d'un exemple : valeurs de 0 à 1, puis rangs de classe."""
    units = [
        _value(drawn.patch, slot, table)
        if slot.case
        else to_unit(table.param(slot.name), _value(drawn.patch, slot, table))
        for slot in layout.continuous
    ]
    classes = [
        round(_value(drawn.patch, slot, table) * (slot.steps - 1)) for slot in layout.choices
    ]
    return (
        np.clip(np.array(units, dtype=np.float32), 0.0, 1.0),
        np.array(classes, dtype=np.int64),
    )


def decode(
    layout: Layout, table: ParamTable, units: Units, classes: Classes, name: str
) -> PatchJson:
    """Le patch que disent les sorties du modèle, écrit comme le tirage l'écrit."""
    if len(units) != len(layout.continuous) or len(classes) != len(layout.choices):
        raise TargetError("sorties du modèle et cibles du palier de tailles différentes")
    params = drum_frame(table)
    for slot, unit in zip(layout.continuous, units, strict=True):
        value = min(1.0, max(0.0, float(unit)))
        if not slot.case:
            value = from_unit(table.param(slot.name), value)
        elif slot.steps > 1:
            value = round(value * (slot.steps - 1)) / (slot.steps - 1)
        params[slot.name] = round(value, 4)
    for slot, rank in zip(layout.choices, classes, strict=True):
        params[slot.name] = round(int(rank) / (slot.steps - 1), 4)
    return {"name": name, "params": params}
