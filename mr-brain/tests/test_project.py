from __future__ import annotations

import json
from pathlib import Path

import pytest

from mr_brain.project import Project, ProjectError, load_project, note_name


def test_solaris_banks(project: Project) -> None:
    assert [k[0] for k in project.banks] == list("BCDEF")
    key, bank = project.bank(3) or ("", None)
    assert key == "D-AVIRUS" and bank is not None
    assert (bank.tonique, bank.tonic, bank.mode) == ("A#", 10, "phrygien")
    assert project.phrase(bank) == 32  # defaults
    assert project.bank(7) is None  # H libre


BANK = {"title": "T", "desc": "D", "tempo": 160, "tonique": "F", "mode": "eolien"}


def _load(tmp_path: Path, banks: dict[str, object], **extra: object) -> Project:
    path = tmp_path / "p.yaml"
    path.write_text(json.dumps({"name": "x", "banks": banks, **extra}), encoding="utf-8")
    return load_project(path)


def test_flat_tonic_and_bank_phrase(tmp_path: Path) -> None:
    p = _load(tmp_path, {"C-X": {**BANK, "tonique": "Bb", "phrase": 64}})
    bank = p.banks["C-X"]
    assert (bank.tonique, p.phrase(bank)) == ("A#", 64)


def test_bank_declares_its_synth_tracks(tmp_path: Path, project: Project) -> None:
    """34.C : `synth` dit quelles tracks de la banque jouent miss-tables ; absent : aucune."""
    p = _load(tmp_path, {"C-X": {**BANK, "synth": [13, 14]}, "D-X": BANK})
    assert p.banks["C-X"].synth == [13, 14] and p.banks["D-X"].synth is None
    assert all(b.synth is None for b in project.banks.values())  # le projet du dépôt


@pytest.mark.parametrize(
    "banks",
    [
        {"A-X": {**BANK, "tonique": "H"}},  # tonique illisible
        {"A-X": {**BANK, "mode": "lydien"}},  # mode inconnu
        {"A-X": {**BANK, "paliers": 2}},  # clé inconnue
        {"A-X": {**BANK, "synth": [13, 13]}},  # track au synthé citée deux fois
        {"A-X": {**BANK, "synth": [17]}},  # track hors de 1 à 16
        {"A-X": {k: v for k, v in BANK.items() if k != "desc"}},  # champ obligatoire
        {"I-X": BANK},  # lettre hors A-H
        {"A-X": BANK, "A-Y": BANK},  # deux clés pour A
    ],
)
def test_invalid_project_raises(tmp_path: Path, banks: dict[str, object]) -> None:
    with pytest.raises(ProjectError):
        _load(tmp_path, banks)


def test_missing_file_raises(tmp_path: Path) -> None:
    with pytest.raises(ProjectError):
        load_project(tmp_path / "absent.yaml")


def test_note_name() -> None:
    assert (note_name("Bb"), note_name("C")) == ("A#", "C")
    with pytest.raises(ValueError):
        note_name("H")
