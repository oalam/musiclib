from __future__ import annotations

import re
from pathlib import Path

import pytest

from miss_match.engine import EngineVersionError, engine_version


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
