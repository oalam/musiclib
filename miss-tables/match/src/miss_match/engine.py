"""Lien avec le moteur de miss-tables : où il est, quelle version il porte.

L'outil rend ses exemples avec `miss-tables-render` et n'écrit un patch que
pour la version du moteur qui les a rendus (ARBITRAGES.md, slice 15,
proposition 10). Ce module donne cette version, lue dans `CMakeLists.txt`,
la table des réglages du moteur, le rendu d'une note (slice 15.A) et le rendu
d'un lot de notes (slice 15.B).
"""

from __future__ import annotations

import os
import re
import subprocess
import tempfile
from collections.abc import Sequence
from pathlib import Path

from pydantic import BaseModel, ValidationError

from miss_match.params import ParamTable

_PROJECT_LINE = re.compile(r"project\s*\(\s*MissTables\s+VERSION\s+(\d+\.\d+\.\d+)")


# Variable d'environnement qui donne un autre `miss-tables-render` que celui du build par défaut.
RENDER_ENV = "MISS_TABLES_RENDER"
DEFAULT_RENDER = Path.home() / ".cache/miss-tables/build/miss-tables-render"


class EngineVersionError(Exception):
    """La version de miss-tables n'a pas pu être lue."""


class RenderError(Exception):
    """`miss-tables-render` absent, ou rendu refusé (patch illisible, sortie non écrite)."""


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


def render_path() -> Path:
    """Chemin de `miss-tables-render` : `MISS_TABLES_RENDER`, sinon le build par défaut."""
    path = Path(os.environ.get(RENDER_ENV) or DEFAULT_RENDER)
    if not path.exists():
        raise RenderError(
            f"outil absent : {path} (cmake --build --preset default --target miss-tables-render)"
        )
    return path


def _run(args: list[str]) -> str:
    try:
        done = subprocess.run(args, capture_output=True, text=True, check=False)
    except OSError as error:
        raise RenderError(f"{args[0]} ne se lance pas : {error}") from error
    if done.returncode != 0:
        raise RenderError(done.stderr.strip() or f"{args[0]} : code {done.returncode}")
    return done.stdout


def load_param_table(render: Path | None = None) -> ParamTable:
    """La table des réglages, demandée au moteur par `miss-tables-render --params`."""
    text = _run([str(render or render_path()), "--params"])
    try:
        return ParamTable.model_validate_json(text)
    except ValidationError as error:
        raise RenderError(f"table des réglages illisible : {error}") from error


def render_note(
    patch: Path,
    wav: Path,
    note: int,
    duration: float,
    *,
    velocity: float = 0.9,
    tail: float = 0.5,
    oversampling: int = 2,
    render: Path | None = None,
) -> None:
    """Rend une note seule de `patch` dans `wav` : tenue `duration` s, puis `tail` s de queue."""
    _run(
        [
            str(render or render_path()),
            str(patch),
            str(wav),
            "--note",
            str(note),
            "--dur",
            f"{duration:g}",
            "--vel",
            f"{velocity:g}",
            "--tail",
            f"{tail:g}",
            "--os",
            str(oversampling),
        ]
    )
    if not wav.exists():
        raise RenderError(f"rendu non écrit : {wav}")


class NoteJob(BaseModel):
    """Une note à rendre dans un lot : le patch, le fichier à écrire, la note jouée."""

    patch: Path
    wav: Path
    note: int
    duration: float  # durée tenue, en secondes
    velocity: float = 0.9
    tail: float = 0.5


def render_notes(
    jobs: Sequence[NoteJob], *, oversampling: int = 2, render: Path | None = None
) -> list[float]:
    """Rend un lot de notes d'un seul lancement (`--notes`) ; rend la crête de chaque fichier.

    Chaque fichier est identique à l'octet à celui de `render_note` : le moteur
    rend chaque note dans un processus fils, qui part de l'état d'un lancement neuf.
    """
    if not jobs:
        return []
    for job in jobs:
        if "\t" in str(job.patch) or "\t" in str(job.wav):
            raise RenderError(f"tabulation dans un chemin : {job.patch} ou {job.wav}")
    with tempfile.TemporaryDirectory(prefix="miss-match-") as folder:
        listing = Path(folder) / "lot.tsv"
        listing.write_text(
            "".join(
                f"{job.patch}\t{job.wav}\t{job.note}\t{job.duration:g}"
                f"\t{job.velocity:g}\t{job.tail:g}\n"
                for job in jobs
            ),
            encoding="utf-8",
        )
        text = _run(
            [str(render or render_path()), "--notes", str(listing), "--os", str(oversampling)]
        )
    peaks: dict[str, float] = {}
    for line in text.splitlines():
        name, _, peak = line.rpartition("\t")
        try:
            peaks[name] = float(peak)
        except ValueError as error:
            raise RenderError(f"ligne de lot illisible : {line}") from error
    missing = [job.wav for job in jobs if str(job.wav) not in peaks or not job.wav.exists()]
    if missing:
        raise RenderError(f"{len(missing)} rendus non écrits, dont {missing[0]}")
    return [peaks[str(job.wav)] for job in jobs]
