"""Banques sauvées depuis la MK2 : presets d'arpège (slice 14, `state/arp-presets.json`)
et séquences d'ASEQ (slice 30.D, `state/aseq-<projet>.json`, en fin de fichier).

Une banque pour tous les projets : emplacement 1-16 → réglages. Seuls les
emplacements écrits depuis la machine sont dans le fichier ; les autres
viennent de `arp.presets` de la config. Écrit à chaque sauvegarde.
"""

from __future__ import annotations

import json
import os
from pathlib import Path

from pydantic import BaseModel, ValidationError

from mr_brain.aseq import Sequence
from mr_brain.config import PRESET_SLOTS, ArpConfig, ArpPreset
from mr_brain.session import STATE_DIR
from mr_brain.voice import Vox

PATH = STATE_DIR / "arp-presets.json"


class PresetBank(BaseModel):
    slots: dict[int, ArpPreset] = {}


def user_name(slot: int) -> str:
    """Nom affiché d'un emplacement sauvé depuis la MK2 : U01 à U16."""
    return f"U{slot:02d}"


def usable(arp: ArpConfig, slots: dict[int, ArpPreset]) -> dict[int, ArpPreset]:
    """Emplacements valides : numéro 1-16, motif et progression encore dans la config."""
    return {n: p for n, p in sorted(slots.items()) if 1 <= n <= PRESET_SLOTS and arp.knows(p)}


def load_bank(arp: ArpConfig, path: Path = PATH) -> dict[int, ArpPreset]:
    """Emplacements sauvés ; fichier absent ou illisible : aucun (la config seule)."""
    try:
        raw = json.loads(path.read_text(encoding="utf-8"))
        return usable(arp, PresetBank.model_validate(raw).slots)
    except (OSError, json.JSONDecodeError, ValidationError):
        return {}


def save_bank(slots: dict[int, ArpPreset], path: Path = PATH) -> None:
    """Écriture atomique (fichier temporaire puis renommage) ; un échec n'arrête pas le jeu."""
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(".tmp")
        tmp.write_text(PresetBank(slots=slots).model_dump_json(indent=1), encoding="utf-8")
        os.replace(tmp, path)
    except OSError:
        pass


# --- banque de séquences d'ASEQ (slice 30.D) : 16 emplacements par projet ---------------


class SeqSlot(BaseModel):
    """Un emplacement : la séquence (`RND` à 0) et les réglages de l'arpège, division et
    progression comprises. Ni notes tenues, ni track, ni tonalité : celles du moment."""

    seq: Sequence
    arp: ArpPreset
    vox: Vox | None = None  # seconde voix (30.G), sans ses tracks ; None : banque d'avant


class SeqBank(BaseModel):
    slots: dict[int, SeqSlot] = {}


def seq_bank_path(project: str, directory: Path = STATE_DIR) -> Path:
    return directory / f"aseq-{project}.json"


def load_seq_bank(project: str, arp: ArpConfig, directory: Path = STATE_DIR) -> dict[int, SeqSlot]:
    """Emplacements sauvés du projet ; fichier absent ou illisible : aucun. Un emplacement
    dont le motif ou la progression a quitté la config est écarté."""
    try:
        raw = json.loads(seq_bank_path(project, directory).read_text(encoding="utf-8"))
        slots = SeqBank.model_validate(raw).slots
    except (OSError, json.JSONDecodeError, ValidationError):
        return {}
    return {n: s for n, s in sorted(slots.items()) if 1 <= n <= PRESET_SLOTS and arp.knows(s.arp)}


def save_seq_bank(project: str, slots: dict[int, SeqSlot], directory: Path = STATE_DIR) -> None:
    """Écriture atomique (fichier temporaire puis renommage) ; un échec n'arrête pas le jeu."""
    path = seq_bank_path(project, directory)
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(".tmp")
        tmp.write_text(SeqBank(slots=slots).model_dump_json(indent=1), encoding="utf-8")
        os.replace(tmp, path)
    except OSError:
        pass
