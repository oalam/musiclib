"""Cibles du palier a : un patch tiré fait l'aller et retour."""

from __future__ import annotations

from pathlib import Path

import numpy as np
import pytest

from miss_match.draw import Tier, draw_patch, make_sampler
from miss_match.params import ParamTable
from miss_match.targets import TargetError, decode, encode, make_layout


def test_cibles_du_palier_a(table: ParamTable) -> None:
    layout = make_layout(table, Tier.A)
    names = [slot.name for slot in layout.continuous]
    assert names[:5] == ["amp.attack", "amp.decay", "amp.sustain", "amp.release", "source.pitch"]
    assert "source.dec" in names
    assert [(slot.name, slot.steps) for slot in layout.choices] == [("source.algo", 7)]
    assert layout.classes == [7]


def test_aller_et_retour(table: ParamTable, patches: Path) -> None:
    sampler = make_sampler(table, patches, 4)
    layout = make_layout(table, Tier.A)
    for index in range(20):
        drawn = draw_patch(sampler, Tier.A, index)
        units, classes = encode(layout, table, drawn)
        assert units.min() >= 0.0 and units.max() <= 1.0
        back = decode(layout, table, units, classes, "x")["params"]
        assert back.keys() == drawn.patch["params"].keys()
        for name, value in drawn.patch["params"].items():
            if isinstance(value, str):
                assert back[name] == value
            else:
                # float32 puis arrondi à 4 décimales ; les durées passent par un cube
                assert back[name] == pytest.approx(value, abs=2e-3)


def test_sorties_hors_plage_ramenees(table: ParamTable) -> None:
    layout = make_layout(table, Tier.A)
    units = np.full(len(layout.continuous), 1.7, dtype=np.float32)
    params = decode(layout, table, units, np.array([6]), "x")["params"]
    assert params["source.pitch"] == 48.0
    assert params["source.algo"] == 1.0


def test_paliers_non_codes_et_tailles(table: ParamTable) -> None:
    with pytest.raises(TargetError):
        make_layout(table, Tier.B)
    layout = make_layout(table, Tier.A)
    with pytest.raises(TargetError):
        decode(layout, table, np.zeros(1, dtype=np.float32), np.array([0]), "x")
