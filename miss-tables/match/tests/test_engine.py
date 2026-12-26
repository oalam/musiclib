from __future__ import annotations

import json
import re
from pathlib import Path
from typing import Any

import pytest

from miss_match.engine import (
    RENDER_ENV,
    EngineVersionError,
    RenderError,
    engine_version,
    load_param_table,
    render_note,
    render_path,
)


def test_version_lue_dans_le_cmake(tmp_path: Path) -> None:
    (tmp_path / "CMakeLists.txt").write_text(
        "cmake_minimum_required(VERSION 3.25)\nproject(MissTables VERSION 1.2.3 LANGUAGES C CXX)\n",
        encoding="utf-8",
    )
    assert engine_version(tmp_path) == "1.2.3"


def test_version_du_depot() -> None:
    assert re.fullmatch(r"\d+\.\d+\.\d+", engine_version())


def test_fichier_absent(tmp_path: Path) -> None:
    with pytest.raises(EngineVersionError):
        engine_version(tmp_path)


def test_ligne_absente(tmp_path: Path) -> None:
    (tmp_path / "CMakeLists.txt").write_text("project(Autre VERSION 1.0.0)\n", encoding="utf-8")
    with pytest.raises(EngineVersionError):
        engine_version(tmp_path)


def test_outil_absent(monkeypatch: pytest.MonkeyPatch, tmp_path: Path) -> None:
    monkeypatch.setenv(RENDER_ENV, str(tmp_path / "absent"))
    with pytest.raises(RenderError):
        render_path()


def _fake(tmp_path: Path, body: str) -> Path:
    tool = tmp_path / "render"
    tool.write_text(f"#!/bin/sh\n{body}\n", encoding="utf-8")
    tool.chmod(0o755)
    return tool


def test_table_lue_sur_la_sortie_de_l_outil(tmp_path: Path, table_json: dict[str, Any]) -> None:
    (tmp_path / "table.json").write_text(json.dumps(table_json), encoding="utf-8")
    tool = _fake(tmp_path, f'[ "$1" = "--params" ] && cat {tmp_path / "table.json"}')
    assert load_param_table(tool).param("op1.ratio").max == 32.0


def test_table_illisible_ou_outil_en_echec(tmp_path: Path) -> None:
    with pytest.raises(RenderError):
        load_param_table(_fake(tmp_path, "echo pas du json"))
    with pytest.raises(RenderError, match="patch illisible"):
        load_param_table(_fake(tmp_path, "echo 'patch illisible' >&2; exit 1"))


def test_rendu_d_une_note_passe_les_reglages(tmp_path: Path) -> None:
    tool = _fake(tmp_path, 'echo "$@" > "$2"')
    wav = tmp_path / "x.wav"
    render_note(tmp_path / "p.json", wav, 45, 0.25, tail=0.1, oversampling=1, render=tool)
    assert wav.read_text(encoding="utf-8").split()[2:] == (
        ["--note", "45", "--dur", "0.25", "--vel", "0.9", "--tail", "0.1", "--os", "1"]
    )
    with pytest.raises(RenderError):
        render_note(tmp_path / "p.json", tmp_path / "y.wav", 45, 0.25, render=_fake(tmp_path, ":"))
