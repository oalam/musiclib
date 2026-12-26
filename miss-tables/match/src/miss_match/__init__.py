"""miss-match : un patch de miss-tables tiré d'un son de référence."""

from __future__ import annotations

from importlib.metadata import PackageNotFoundError, version

try:
    __version__ = version("miss-match")
except PackageNotFoundError:  # paquet non installé (lecture directe des sources)
    __version__ = "0.0.0"
