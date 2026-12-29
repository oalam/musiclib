"""Patchs du synthé par pattern de la DT2 (slice 39) : `projects/<set>.patterns.yaml`.

Exemple : `A12: {13: pad/brume, 14: lead/corne}`. Quand la DT2 passe à A12, la track 13
(partie 1 de miss-tables) joue `pad/brume`, la track 14 `lead/corne`. Une entrée peut ne
nommer qu'une track ; un pattern sans entrée garde les patchs en place.

Le fichier est écrit par le geste de rangement de la MK2 (39.B) et lisible à la main. Il
est à part de `projects/<set>.yaml`, généré par `convert`.
"""

from __future__ import annotations

import os
import re
from pathlib import Path

import yaml
from pydantic import BaseModel, ConfigDict, ValidationError, field_validator

from mr_brain.phrase import BANKS

SUFFIX = ".patterns.yaml"
NAME_MAX = 96  # comme `nameMax` de miss-tables/host/Remote.h
_LABEL = re.compile(rf"^[{BANKS}](0[1-9]|1[0-6])$")
# Chemin sous `miss-tables/patches/`, sans `.json` : ni point, ni `/` en tête
_NAME = re.compile(r"^[A-Za-z0-9_-]+(/[A-Za-z0-9_-]+)*$")


class PatternsError(Exception):
    """Table des patchs par pattern illisible ou impossible à écrire."""


def valid_name(name: str) -> bool:
    """Nom de patch recevable par l'app (`validPatchName` de miss-tables)."""
    return len(name) <= NAME_MAX and _NAME.match(name) is not None


class PatternTable(BaseModel):
    """Pattern (`A12`) → track de la DT2 (13, 14) → nom du patch (`pad/brume`)."""

    model_config = ConfigDict(extra="forbid")

    patterns: dict[str, dict[int, str]] = {}

    @field_validator("patterns")
    @classmethod
    def _entries(cls, v: dict[str, dict[int, str]]) -> dict[str, dict[int, str]]:
        for label, entry in v.items():
            if not _LABEL.match(label):
                raise ValueError(f"pattern illisible : {label!r} (A01 à H16)")
            for track, name in entry.items():
                if not 1 <= track <= 16:
                    raise ValueError(f"{label} : track {track} hors de 1 à 16")
                if not valid_name(name):
                    raise ValueError(f"{label} : nom de patch irrecevable : {name!r}")
        return v

    def patches(self, label: str) -> dict[int, str]:
        """Patchs du pattern, par track ; vide sans entrée."""
        return dict(self.patterns.get(label, {}))

    def names(self) -> list[str]:
        """Tous les patchs cités, sans doublon, triés."""
        return sorted({name for entry in self.patterns.values() for name in entry.values()})


def patterns_path(project_path: Path) -> Path:
    """`projects/solaris.yaml` → `projects/solaris.patterns.yaml`."""
    return project_path.with_name(project_path.stem + SUFFIX)


def load_patterns(path: Path) -> PatternTable:
    """Table du fichier ; vide s'il n'existe pas encore."""
    if not path.exists():
        return PatternTable()
    try:
        raw = yaml.safe_load(path.read_text(encoding="utf-8")) or {}
        return PatternTable.model_validate({"patterns": raw})
    except (OSError, yaml.YAMLError, ValidationError) as exc:
        raise PatternsError(f"{path} : {exc}") from exc


def save_patterns(path: Path, table: PatternTable) -> None:
    """Écrit la table, patterns et tracks triés : la même table donne le même fichier.
    Écriture atomique (fichier voisin, puis remplacement)."""
    ordered = {
        label: dict(sorted(entry.items()))
        for label, entry in sorted(table.patterns.items())
        if entry
    }
    text = yaml.safe_dump(ordered, sort_keys=False, allow_unicode=True) if ordered else ""
    tmp = path.with_name(path.name + ".tmp")
    try:
        tmp.write_text(text, encoding="utf-8")
        os.replace(tmp, path)
    except OSError as exc:
        raise PatternsError(f"{path} : {exc}") from exc
