from __future__ import annotations

import json
from pathlib import Path
from typing import Any

import numpy as np
import pytest

from miss_match.draw import (
    FX_SKIPPED,
    HELD,
    NOTES,
    CanonicalError,
    DrawError,
    Sampler,
    Tier,
    canonical,
    draw_patch,
    make_sampler,
    playable,
    read_library,
)
from miss_match.params import ParamTable


def write(folder: Path, name: str, params: dict[str, Any]) -> None:
    folder.mkdir(parents=True, exist_ok=True)
    (folder / name).write_text(json.dumps({"name": name, "params": params}), encoding="utf-8")


@pytest.fixture
def patches(tmp_path: Path) -> Path:
    root = tmp_path / "patches"
    write(
        root / "bass", "a.json", {"op1.ratio": 2, "op1.table": "saw", "filter1.type": "LP Ladder"}
    )
    write(root / "bass", "b.json", {"op1.ratio": 0.5, "op2.table": "perso", "fx1.type": "DIST"})
    write(
        root / "perc", "c.json", {"source.model": "FM DRUM", "source.dec": 0.7, "amp.release": 0.6}
    )
    write(root / "essais", "d.json", {"op1.ratio": 31})
    return root


@pytest.fixture
def sampler(table: ParamTable, patches: Path) -> Sampler:
    return make_sampler(table, patches, seed=4)


def test_bibliotheque_hors_essais(table: ParamTable, patches: Path) -> None:
    library = read_library(table, patches)
    assert library.patches == 3
    assert sorted(library.values["op1.ratio"]) == [0.5, 1.0, 2.0]  # le défaut pour le patch c
    assert sorted(library.values["op1.table"]) == [0.0, 0.0, 1.0]
    assert len(library.values["op2.table"]) == 2  # « perso », table de fichier, n'est pas relevée
    assert library.cases["FM DRUM"]["source.dec"] == [0.7]


def test_bibliotheque_d_un_modele(table: ParamTable, patches: Path) -> None:
    drums = read_library(table, patches, model="FM DRUM")
    assert drums.patches == 1 and drums.values["amp.release"] == [0.6]


def test_patch_illisible(table: ParamTable, tmp_path: Path) -> None:
    (tmp_path / "x.json").write_text("{", encoding="utf-8")
    with pytest.raises(DrawError):
        read_library(table, tmp_path)


def test_tirage_rejouable(table: ParamTable, patches: Path) -> None:
    first = [draw_patch(make_sampler(table, patches, 9), Tier.C, i) for i in range(3)]
    again = [draw_patch(make_sampler(table, patches, 9), Tier.C, i) for i in range(3)]
    assert first == again


@pytest.mark.parametrize("tier", list(Tier))
def test_valeurs_dans_les_plages(sampler: Sampler, table: ParamTable, tier: Tier) -> None:
    cases = {case.name for source in table.sources for case in source.cases}
    for index in range(150):
        drawn = draw_patch(sampler, tier, index)
        assert NOTES[tier][0] <= drawn.note <= NOTES[tier][1]
        assert HELD[tier][0] <= drawn.duration <= HELD[tier][1]
        for name, value in drawn.patch["params"].items():
            if name in cases:
                assert 0.0 <= value <= 1.0
                continue
            info = table.param(name)
            if isinstance(value, str):
                assert value in info.values
            else:
                assert info.min <= value <= info.max
            if name.endswith(".attack"):
                assert value <= drawn.duration


def test_palier_a_fm_drum_seule(sampler: Sampler) -> None:
    params = draw_patch(sampler, Tier.A, 0).patch["params"]
    assert params["source.model"] == "FM DRUM"
    assert all(params[f"op{o}.level"] == 0.0 for o in range(1, 5))
    assert (params["source.algo"] * 6) % 1 == pytest.approx(0.0, abs=1e-3)  # sur un cran


def test_palier_b_un_operateur_entendu_et_rien_du_palier_c(sampler: Sampler) -> None:
    for index in range(100):
        patch = draw_patch(sampler, Tier.B, index).patch
        matrix = patch["matrices"][0]
        heard = [o for o, out in enumerate(matrix["out"], start=1) if out > 0.0]
        assert heard and all(patch["params"][f"op{o}.level"] > 0.0 for o in heard)
        assert not any(
            name.startswith(("source.", "filter2.", "resonator.", "fx")) or ".proc" in name
            for name in patch["params"]
        )


def test_palier_c_blocs_eteints_une_fois_sur_deux(sampler: Sampler) -> None:
    drawn = [draw_patch(sampler, Tier.C, index).patch["params"] for index in range(400)]
    for marker in ("resonator.type", "filter2.type", "source.model", "fx1.type", "op1.proc1.type"):
        share = sum(marker in params for params in drawn) / len(drawn)
        assert 0.35 < share < 0.65, marker
    kinds = [
        params[f"fx{c}.type"] for params in drawn for c in range(1, 4) if f"fx{c}.type" in params
    ]
    assert not FX_SKIPPED & set(kinds)
    for params in drawn:  # un second ne vient qu'après son principal
        for c in range(1, 4):
            if params.get(f"fx{c}.type") == "COMB2":
                assert params[f"fx{c - 1}.type"] == "COMB"


def test_forme_canonique_range_et_eteint(table: ParamTable) -> None:
    patch = {
        "name": "x",
        "params": {
            "op1.ratio": 3.0,
            "op2.ratio": 7.0,  # ne module personne et ne sort pas : éteint
            "op3.ratio": 1.0,
            "op4.ratio": 2.0,
            "op4.table": "saw",
            "amp.release": 0.3,
        },
        "matrices": [
            {
                "cells": [
                    {"from": 4, "to": 3, "depth": 0.5, "type": "phase"},
                    {"from": 1, "to": 4, "depth": 0.2, "type": "ring"},
                    {"from": 3, "to": 2, "depth": 0.9, "type": "phase"},
                ],
                "out": [0.0, 0.0, 0.8, 0.0],
            }
        ],
    }
    ranged = canonical(patch, table)
    params = ranged["params"]
    assert (params["op1.ratio"], params["op2.ratio"], params["op3.ratio"]) == (1.0, 2.0, 3.0)
    assert params["op2.table"] == "saw" and params["op4.level"] == 0.0
    assert "op4.ratio" not in params and params["amp.release"] == 0.3
    assert ranged["matrices"][0]["out"] == [0.8, 0.0, 0.0, 0.0]
    assert [(c["from"], c["to"]) for c in ranged["matrices"][0]["cells"]] == [(2, 1), (3, 2)]
    assert canonical(ranged, table) == ranged


def test_forme_canonique_refuse(table: ParamTable) -> None:
    with pytest.raises(CanonicalError):
        canonical({"params": {}, "matrices": [{"preset": "PARA"}]}, table)
    with pytest.raises(CanonicalError):
        canonical({"params": {}, "matrices": [{"cells": []}], "routes": []}, table)
    with pytest.raises(CanonicalError):
        canonical({"params": {}}, table)


def test_jouable() -> None:
    assert playable(np.full(100, 0.01))
    assert not playable(np.full(100, 0.001))
    assert not playable(np.array([0.5, np.nan]))
    assert not playable(np.zeros(0))
