"""Table des réglages factice : les tests unitaires ne lancent pas le moteur."""

from __future__ import annotations

import json
import os
from pathlib import Path
from typing import Any

import pytest

from miss_match.engine import DEFAULT_RENDER, RENDER_ENV
from miss_match.params import ParamTable

TABLES = ["sine", "saw", "square"]
FILTERS = ["OFF", "LP Ladder", "HP MS20"]
EFFECTS = ["OFF", "FILT", "COMB", "COMB2", "DIST", "LFO", "LFO2"]


def _p(name: str, lo: float, hi: float, default: float, values: list[str] | None = None) -> Any:
    return {
        "name": name,
        "min": lo,
        "max": hi,
        "def": default,
        "continuous": values is None,
        "octaves": name.endswith("cutoff"),
        "values": values or [],
    }


def _table() -> dict[str, Any]:
    params: list[Any] = []
    for o in range(1, 5):
        p = f"op{o}."
        params += [
            _p(p + "ratio", 0.25, 32.0, 1.0),
            _p(p + "detune", -100.0, 100.0, 0.0),
            _p(p + "level", 0.0, 1.0, 1.0),
            _p(p + "table", 0.0, 63.0, 0.0, TABLES),
            _p(p + "position", 0.0, 1.0, 0.0),
            _p(p + "env.attack", 0.0, 10.0, 0.001),
            _p(p + "env.decay", 0.0, 10.0, 0.2),
            _p(p + "env.sustain", 0.0, 1.0, 1.0),
            _p(p + "env.release", 0.0, 10.0, 0.05),
            _p(p + "filter2", 0.0, 1.0, 0.0),
        ]
        for slot in (1, 2):
            params += [
                _p(f"{p}proc{slot}.type", 0.0, 2.0, 0.0, ["OFF", "FOLD", "FORMANT"]),
                _p(f"{p}proc{slot}.amount", -1.0, 1.0, 0.0),
            ]
    for group in ("amp", "env1"):
        params += [
            _p(f"{group}.attack", 0.0, 10.0, 0.002),
            _p(f"{group}.decay", 0.0, 10.0, 0.2),
            _p(f"{group}.sustain", 0.0, 1.0, 1.0),
            _p(f"{group}.release", 0.0, 10.0, 0.05),
        ]
    params.append(_p("amp.level", 0.0, 1.0, 0.8))
    for f in (1, 2):
        p = f"filter{f}."
        params += [
            _p(p + "type", 0.0, 2.0, 0.0, FILTERS),
            _p(p + "cutoff", 20.0, 20000.0, 20000.0),
            _p(p + "res", 0.0, 1.0, 0.0),
            _p(p + "drive", 0.0, 1.0, 0.0),
            _p(p + "morph", 0.0, 1.0, 0.0),
            _p(p + "env", -1.0, 1.0, 0.0),
            _p(p + "key", -2.0, 2.0, 0.0),
        ]
    params.append(_p("filter.routing", 0.0, 1.0, 0.0, ["SER", "PAR"]))
    params.append(_p("resonator.type", 0.0, 2.0, 0.0, ["OFF", "MODAL", "STRING"]))
    params.append(_p("resonator.pitch", -24.0, 24.0, 0.0))
    for key in ("structure", "brightness", "damping", "position", "mix"):
        params.append(_p(f"resonator.{key}", 0.0, 1.0, 0.5))
    params.append(_p("source.model", 0.0, 2.0, 0.0, ["OFF", "KICK", "FM DRUM"]))
    params.append(_p("source.pitch", -48.0, 48.0, 0.0))
    params.append(_p("source.level", 0.0, 1.0, 0.8))
    for c in range(1, 9):
        params += [
            _p(f"fx{c}.type", 0.0, 6.0, 0.0, EFFECTS),
            _p(f"fx{c}.value", -1.0, 1.0, 0.0),
        ]
    sources = [
        {
            "name": "KICK",
            "machine": False,
            "cases": [
                {"index": 0, "name": "source.harmonics", "def": 0.5},
                {"index": 1, "name": "source.timbre", "def": 0.5},
            ],
        },
        {
            "name": "FM DRUM",
            "machine": True,
            "cases": [
                {"index": 0, "name": "source.algo", "def": 0.0, "steps": 7},
                {"index": 1, "name": "source.dec", "def": 0.4, "shownMin": 0, "shownMax": 127},
            ],
        },
    ]
    return {
        "sampleRate": 48000,
        "params": params,
        "sources": sources,
        "cellTypes": ["phase", "sync", "ring"],
        "operators": 4,
    }


@pytest.fixture
def table() -> ParamTable:
    return ParamTable.model_validate(_table())


@pytest.fixture
def table_json() -> dict[str, Any]:
    return _table()


@pytest.fixture
def render() -> Path:
    """`miss-tables-render` compilé ; le test d'intégration est sauté s'il manque."""
    path = Path(os.environ.get(RENDER_ENV) or DEFAULT_RENDER)
    if not path.exists():
        pytest.skip(f"outil absent : {path}")
    return path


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
