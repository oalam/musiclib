"""Lien avec le moteur de miss-tables : où il est, quelle version il porte.

L'outil rend ses exemples avec `miss-tables-render` et n'écrit un patch que
pour la version du moteur qui les a rendus (ARBITRAGES.md, slice 15,
proposition 10). Ce module donne cette version, lue dans `CMakeLists.txt`.
"""

from __future__ import annotations

import re
from pathlib import Path

_PROJECT_LINE = re.compile(r"project\s*\(\s*MissTables\s+VERSION\s+(\d+\.\d+\.\d+)")


class EngineVersionError(Exception):
    """La version de miss-tables n'a pas pu être lue."""


def miss_tables_root() -> Path:
    """Dossier `miss-tables/` : le parent de `match/`."""
    return Path(__file__).resolve().parents[3]


def engine_version(root: Path | None = None) -> str:
    """Version de miss-tables, lue dans la ligne `project(...)` de son CMakeLists.txt."""
    cmake = (root or miss_tables_root()) / "CMakeLists.txt"
    try:
        text = cmake.read_text(encoding="utf-8")
    except OSError as error:
        raise EngineVersionError(f"{cmake} illisible : {error}") from error
    found = _PROJECT_LINE.search(text)
    if found is None:
        raise EngineVersionError(f"pas de ligne project(MissTables VERSION ...) dans {cmake}")
    return found.group(1)
