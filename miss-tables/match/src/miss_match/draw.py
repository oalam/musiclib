"""Tirage de patchs jouables pour les exemples (ARBITRAGES.md, slice 15.A ; veille V2, V4, V5).

Exemple : `draw_patch(sampler, Tier.B, 3)` rend un patch à 4 opérateurs, une
matrice, un filtre, avec la note et la durée à jouer.

- V5 : chaque réglage est tiré dans ce que la bibliothèque (`patches/`, hors
  `essais/`) en fait, élargi ; les blocs facultatifs sont éteints une fois sur deux.
- V4 : note tirée sur trois octaves (une pour les percussions), durée tirée,
  vélocité fixe.
- V2 : le patch est rangé sous une forme unique (`canonical`).
- Jouable : un opérateur au moins est entendu, aucune attaque ne dépasse la note ;
  `playable` juge le rendu.

Hors du tirage (proposition 4) : routes, LFO, liste de matrices, listes de
formes, seconde partie.
"""

from __future__ import annotations

import json
import random
from enum import StrEnum
from pathlib import Path
from typing import Any

import numpy as np
from pydantic import BaseModel

from miss_match.bands import Samples
from miss_match.params import CaseInfo, ParamInfo, ParamTable

PatchJson = dict[str, Any]

# Numéro du tirage : à monter dès qu'une graine ne donne plus les mêmes patchs
# (règle, constante ou ordre des tirages modifiés). Un jeu d'exemples le note et
# refuse d'être complété par un autre tirage (slice 15.B).
DRAW_VERSION = 1

# Tirage d'un réglage (V5). Une fois sur UNIFORM il est tiré dans toute sa plage ;
# sinon une valeur relevée dans la bibliothèque, gardée telle quelle une fois sur
# EXACT (les rapports entiers d'opérateur restent entiers), sinon déplacée d'un
# écart-type de SPREAD fois la plage.
UNIFORM = 0.2
EXACT = 0.5
SPREAD = 0.1
BLOCK_OFF = 0.5  # un bloc facultatif est éteint une fois sur deux
VELOCITY = 0.9
TAIL = 0.5  # queue rendue après la note, en secondes
LIBRARY_SKIPPED = "essais"
FM_DRUM = "FM DRUM"
OFF = "OFF"

# Réglages tirés par opérateur (palier b). Hors tirage : pan (la mesure est mono),
# pitch (double emploi avec ratio), phase et morph.
OP_KEYS = (
    "ratio",
    "detune",
    "level",
    "table",
    "position",
    "env.attack",
    "env.decay",
    "env.sustain",
    "env.release",
)
AMP_KEYS = ("amp.attack", "amp.decay", "amp.sustain", "amp.release")
ENV1_KEYS = ("env1.attack", "env1.decay", "env1.sustain", "env1.release")
FILTER_KEYS = ("type", "cutoff", "res", "drive", "morph", "env", "key")
RESONATOR_KEYS = ("pitch", "structure", "brightness", "damping", "position", "mix")
MUTANT_SLOTS = (1, 2)
# Matrice : chaque case sonne avec la probabilité CELL ; types tirés selon CELL_TYPES.
CELL = 0.15
CELL_TYPES = (("phase", 0.8), ("ring", 0.1), ("sync", 0.1))
HEARD = 0.5  # un opérateur sort avec cette probabilité, un au moins
HEARD_FLOOR = 0.3  # niveau minimal d'un opérateur entendu
FX_CASES = (1, 2, 3)  # nombre de cases d'effet quand le bloc est allumé
# Effets hors tirage : LFO de case (proposition 4).
FX_SKIPPED = frozenset({OFF, "LFO", "LFO2"})
PLAYABLE_PEAK = 10.0 ** (-50.0 / 20.0)  # crête sous laquelle un rendu est tenu pour muet


class Tier(StrEnum):
    """Les trois paliers de la proposition 3."""

    A = "a"  # percussions sur FM DRUM
    B = "b"  # 4 opérateurs, une matrice, filtre 1, ampli, enveloppes
    C = "c"  # b + mutants, source, filtre 2, résonateur, effets


# Note MIDI et durée tenue (V4) : (min, max) par palier.
NOTES: dict[Tier, tuple[int, int]] = {Tier.A: (28, 40), Tier.B: (36, 72), Tier.C: (36, 72)}
HELD: dict[Tier, tuple[float, float]] = {
    Tier.A: (0.05, 0.3),
    Tier.B: (0.1, 1.0),
    Tier.C: (0.1, 1.0),
}


class DrawError(Exception):
    """Bibliothèque illisible ou tirage impossible avec la table donnée."""


class CanonicalError(Exception):
    """Patch qui ne se range pas sous la forme canonique (préréglage, routes, listes)."""


class Library(BaseModel):
    """Ce que les patchs du dépôt font de chaque réglage, en valeurs du moteur."""

    patches: int
    values: dict[str, list[float]]  # par réglage, une valeur par patch (le défaut s'il est absent)
    cases: dict[str, dict[str, list[float]]]  # par modèle de source, par case


class DrawnPatch(BaseModel):
    """Un exemple à rendre : le patch et la note à jouer."""

    tier: Tier
    patch: PatchJson
    note: int
    duration: float  # durée tenue, en secondes
    velocity: float = VELOCITY
    tail: float = TAIL


def _number(info: ParamInfo, raw: object) -> float | None:
    """Valeur du moteur d'une valeur de patch ; None pour un nom hors table (table de fichier)."""
    if isinstance(raw, str):
        return float(info.values.index(raw)) if raw in info.values else None
    if isinstance(raw, bool) or not isinstance(raw, int | float):
        return None
    return float(raw)


def read_library(table: ParamTable, folder: Path, model: str | None = None) -> Library:
    """Relève la bibliothèque de `folder`, hors `essais/` ; `model` : ses seuls patchs."""
    values: dict[str, list[float]] = {info.name: [] for info in table.params}
    cases: dict[str, dict[str, list[float]]] = {
        source.name: {case.name: [] for case in source.cases} for source in table.sources
    }
    count = 0
    for path in sorted(folder.rglob("*.json")):
        if LIBRARY_SKIPPED in path.relative_to(folder).parts:
            continue
        try:
            params = json.loads(path.read_text(encoding="utf-8")).get("params", {})
        except (OSError, ValueError) as error:
            raise DrawError(f"patch illisible : {path}") from error
        used = params.get("source.model", OFF)
        if model is not None and used != model:
            continue
        count += 1
        for info in table.params:
            value = _number(info, params.get(info.name, info.default))
            if value is not None:
                values[info.name].append(value)
        if used in cases:
            for case in table.source(used).cases:
                raw = params.get(case.name, case.default)
                if isinstance(raw, int | float):
                    cases[used][case.name].append(float(raw))
    return Library(patches=count, values=values, cases=cases)


def to_unit(info: ParamInfo, value: float) -> float:
    """Place de 0 à 1 dans la plage : logarithmique pour les Hz, racine cubique pour les durées."""
    if info.octaves:
        return float(np.log(value / info.min) / np.log(info.max / info.min))
    unit = (value - info.min) / (info.max - info.min)
    return float(unit ** (1.0 / 3.0)) if _is_time(info) else unit


def from_unit(info: ParamInfo, unit: float) -> float:
    if info.octaves:
        return float(info.min * (info.max / info.min) ** unit)
    return info.min + (unit**3 if _is_time(info) else unit) * (info.max - info.min)


def _is_time(info: ParamInfo) -> bool:
    """Durée d'enveloppe : de 0 à 10 s, où presque tout se joue sous la seconde."""
    return info.min == 0.0 and info.max == 10.0


class Sampler:
    """Tire les réglages dans la bibliothèque élargie (V5)."""

    def __init__(self, table: ParamTable, library: Library, drums: Library, seed: int) -> None:
        self.table = table
        self.library = library  # toute la bibliothèque : paliers b et c
        self.drums = drums  # les seuls patchs FM DRUM : palier a
        self.rng = random.Random(seed)

    def continuous(self, info: ParamInfo, seen: list[float]) -> float:
        rng = self.rng
        if not seen or rng.random() < UNIFORM:
            return from_unit(info, rng.random())
        picked = rng.choice(seen)
        if rng.random() < EXACT:
            return picked
        unit = min(1.0, max(0.0, to_unit(info, picked) + rng.gauss(0.0, SPREAD)))
        return from_unit(info, unit)

    def choice(self, info: ParamInfo, seen: list[float], skipped: frozenset[str]) -> int:
        """Rang d'un réglage à choix, hors des noms de `skipped`."""
        allowed = [
            i for i in range(info.choices) if not (info.values and info.values[i] in skipped)
        ]
        kept = [int(v) for v in seen if int(v) in allowed]
        if not kept or self.rng.random() < UNIFORM:
            return self.rng.choice(allowed)
        return self.rng.choice(kept)

    def param(
        self, name: str, library: Library, skipped: frozenset[str] = frozenset()
    ) -> float | int | str:
        """Valeur tirée du réglage `name`, telle qu'un patch l'écrit."""
        info = self.table.param(name)
        seen = library.values.get(name, [])
        if info.continuous:
            return round(self.continuous(info, seen), 4)
        rank = self.choice(info, seen, skipped)
        return info.values[rank] if info.values else rank + int(info.min)

    def case(self, model: str, case: CaseInfo, library: Library) -> float:
        """Valeur de 0 à 1 d'une case de source ; une case à crans tombe sur un cran."""
        info = ParamInfo.model_validate(
            {"name": case.name, "min": 0.0, "max": 1.0, "def": case.default, "continuous": True}
        )
        value = self.continuous(info, library.cases.get(model, {}).get(case.name, []))
        if case.steps > 1:
            step = min(case.steps - 1, int(value * case.steps))
            value = step / (case.steps - 1)
        return round(value, 4)


def make_sampler(table: ParamTable, patches: Path, seed: int) -> Sampler:
    """Un tireur calé sur la bibliothèque de `patches`."""
    return Sampler(
        table, read_library(table, patches), read_library(table, patches, model=FM_DRUM), seed
    )


def _draw_source(sampler: Sampler, model: str, library: Library, params: PatchJson) -> None:
    params["source.model"] = model
    params["source.pitch"] = sampler.param("source.pitch", library)
    for case in sampler.table.source(model).cases:
        params[case.name] = sampler.case(model, case, library)


def _draw_matrix(sampler: Sampler) -> PatchJson:
    """Un emplacement de matrice en cases écrites, sans préréglage (`canonical` les permute)."""
    rng, ops = sampler.rng, sampler.table.operators
    names = [name for name, _ in CELL_TYPES if name in sampler.table.cell_types]
    weights = [weight for name, weight in CELL_TYPES if name in sampler.table.cell_types]
    cells = [
        {
            "from": source + 1,
            "to": target + 1,
            "depth": round(rng.random() ** 1.5, 4),
            "type": rng.choices(names, weights)[0],
        }
        for source in range(ops)
        for target in range(ops)
        if rng.random() < CELL
    ]
    out = [
        round(rng.uniform(HEARD_FLOOR, 1.0), 4) if rng.random() < HEARD else 0.0 for _ in range(ops)
    ]
    if not any(out):
        out[rng.randrange(ops)] = round(rng.uniform(HEARD_FLOOR, 1.0), 4)
    return {"cells": cells, "out": out}


def _draw_voice(sampler: Sampler, params: PatchJson) -> PatchJson:
    """Palier b : opérateurs, matrice, filtre 1, ampli, enveloppe 1. Rend la matrice."""
    library = sampler.library
    for o in range(1, sampler.table.operators + 1):
        for key in OP_KEYS:
            params[f"op{o}.{key}"] = sampler.param(f"op{o}.{key}", library)
    matrix = _draw_matrix(sampler)
    for o, out in enumerate(matrix["out"], start=1):
        if out > 0.0:  # un opérateur entendu ne se tait pas par son niveau
            params[f"op{o}.level"] = max(HEARD_FLOOR, float(params[f"op{o}.level"]))
    for name in (*AMP_KEYS, *ENV1_KEYS, *(f"filter1.{key}" for key in FILTER_KEYS)):
        params[name] = sampler.param(name, library)
    return matrix


def _draw_extras(sampler: Sampler, params: PatchJson) -> None:
    """Palier c : mutants, source, filtre 2, résonateur, effets, chacun éteint une fois sur deux."""
    rng, library, table = sampler.rng, sampler.library, sampler.table
    off = frozenset({OFF})
    ops = range(1, table.operators + 1)
    if rng.random() >= BLOCK_OFF:
        for o in ops:
            for slot in MUTANT_SLOTS:
                for key in ("type", "amount"):
                    name = f"op{o}.proc{slot}.{key}"
                    params[name] = sampler.param(name, library)
    if rng.random() >= BLOCK_OFF:
        model = sampler.param("source.model", library, off)
        _draw_source(sampler, str(model), library, params)
        params["source.level"] = sampler.param("source.level", library)
    if rng.random() >= BLOCK_OFF:
        params["filter2.type"] = sampler.param("filter2.type", library, off)
        for key in FILTER_KEYS[1:]:
            params[f"filter2.{key}"] = sampler.param(f"filter2.{key}", library)
        params["filter.routing"] = sampler.param("filter.routing", library)
        for o in ops:
            params[f"op{o}.filter2"] = sampler.param(f"op{o}.filter2", library)
    if rng.random() >= BLOCK_OFF:
        params["resonator.type"] = sampler.param("resonator.type", library, off)
        for key in RESONATOR_KEYS:
            params[f"resonator.{key}"] = sampler.param(f"resonator.{key}", library)
    if rng.random() >= BLOCK_OFF:
        kinds = table.param("fx1.type").values
        before = OFF
        for case in range(1, rng.choice(FX_CASES) + 1):
            kind = str(sampler.param(f"fx{case}.type", _pooled_fx(library, case), FX_SKIPPED))
            # Un second (COMB2) règle son principal (COMB) : sans lui juste avant,
            # on prend le principal.
            if kind.endswith("2") and kind[:-1] in kinds and before != kind[:-1]:
                kind = kind[:-1]
            params[f"fx{case}.type"] = kind
            params[f"fx{case}.value"] = sampler.param(f"fx{case}.value", library)
            before = kind


def _pooled_fx(library: Library, case: int) -> Library:
    """La bibliothèque où la case d'effet `case` voit les types de toutes les cases."""
    pooled = [
        v
        for name, seen in library.values.items()
        if name.endswith(".type") and name.startswith("fx")
        for v in seen
    ]
    return library.model_copy(update={"values": {**library.values, f"fx{case}.type": pooled}})


def drum_frame(table: ParamTable) -> PatchJson:
    """Ce qui ne se tire pas au palier a : opérateurs à 0, ampli et source à 1, FM DRUM."""
    frame: PatchJson = {f"op{o}.level": 0.0 for o in range(1, table.operators + 1)}
    frame.update({"amp.level": 1.0, "source.level": 1.0, "source.model": FM_DRUM})
    return frame


def draw_patch(sampler: Sampler, tier: Tier, index: int) -> DrawnPatch:
    """Tire le patch de rang `index` du palier `tier`, rangé sous sa forme canonique."""
    rng = sampler.rng
    note = rng.randint(*NOTES[tier])
    held = round(rng.uniform(*HELD[tier]), 3)
    params: PatchJson = {}
    patch: PatchJson = {"name": f"tirage-{tier.value}-{index:06d}", "params": params}
    if tier is Tier.A:
        if FM_DRUM not in {source.name for source in sampler.table.sources}:
            raise DrawError(f"modèle {FM_DRUM} absent de la table du moteur")
        params.update(drum_frame(sampler.table))
        for name in AMP_KEYS:
            params[name] = sampler.param(name, sampler.drums)
        _draw_source(sampler, FM_DRUM, sampler.drums, params)
    else:
        matrix = _draw_voice(sampler, params)
        if tier is Tier.C:
            _draw_extras(sampler, params)
        patch["matrices"] = [matrix]
        patch = canonical(patch, sampler.table)
        params = patch["params"]
    for name, value in params.items():  # jouable : aucune attaque plus longue que la note
        if name.endswith(".attack") and isinstance(value, float):
            params[name] = round(min(value, held), 4)
    return DrawnPatch(tier=tier, patch=patch, note=note, duration=held)


def _alive(ops: int, cells: list[PatchJson], out: list[float], levels: list[float]) -> list[bool]:
    """Opérateurs qui comptent dans le son : entendus, ou qui modulent un opérateur qui compte."""
    alive = [out[o] > 0.0 and levels[o] > 0.0 for o in range(ops)]
    changed = True
    while changed:
        changed = False
        for cell in cells:
            source, target = cell["from"] - 1, cell["to"] - 1
            reaches = source != target and alive[target] and cell["depth"] > 0.0
            if reaches and levels[source] > 0.0 and not alive[source]:
                alive[source] = changed = True
    return alive


def canonical(patch: PatchJson, table: ParamTable) -> PatchJson:
    """Range un patch sous une forme unique (V2).

    Permuter deux opérateurs avec les lignes et colonnes de la matrice donne le
    même son. Règle : un opérateur qui ne compte pas dans le son est éteint
    (niveau 0, autres réglages au défaut, ses cases retirées) ; les autres
    sont rangés par rapport croissant, puis rang de table, niveau décroissant,
    désaccord croissant ; les opérateurs éteints viennent en dernier.
    """
    matrices = patch.get("matrices")
    if "routes" in patch or "wavelists" in patch:
        raise CanonicalError(
            "routes et listes de formes citent les opérateurs : hors forme canonique"
        )
    if not isinstance(matrices, list) or len(matrices) != 1 or "preset" in matrices[0]:
        raise CanonicalError("la forme canonique attend une seule matrice en cases écrites")
    ops = table.operators
    params: PatchJson = patch.get("params", {})
    cells: list[PatchJson] = matrices[0].get("cells", [])
    out: list[float] = matrices[0].get("out", [0.0] * ops)

    def value(o: int, key: str) -> float:
        info = table.param(f"op{o + 1}.{key}")
        found = _number(info, params.get(info.name, info.default))
        return info.default if found is None else found

    alive = _alive(ops, cells, out, [value(o, "level") for o in range(ops)])
    order = sorted(
        range(ops),
        key=lambda o: (
            not alive[o],
            *(
                (value(o, "ratio"), value(o, "table"), -value(o, "level"), value(o, "detune"))
                if alive[o]
                else ()
            ),
        ),
    )
    place = {old: new for new, old in enumerate(order)}
    ranged: PatchJson = {}
    for new, old in enumerate(order):
        prefix = f"op{old + 1}."
        if not alive[old]:
            ranged[f"op{new + 1}.level"] = 0.0
            continue
        for name, written in params.items():
            if name.startswith(prefix):
                ranged[f"op{new + 1}.{name[len(prefix) :]}"] = written
    op_prefixes = tuple(f"op{o + 1}." for o in range(ops))
    ranged.update({name: v for name, v in params.items() if not name.startswith(op_prefixes)})
    kept = sorted(
        (
            {**cell, "from": place[cell["from"] - 1] + 1, "to": place[cell["to"] - 1] + 1}
            for cell in cells
            if alive[cell["from"] - 1] and alive[cell["to"] - 1] and cell["depth"] > 0.0
        ),
        key=lambda cell: (cell["from"], cell["to"]),
    )
    matrix = {"cells": kept, "out": [out[old] if alive[old] else 0.0 for old in order]}
    return {**patch, "params": ranged, "matrices": [matrix]}


def playable(samples: Samples) -> bool:
    """Vrai si le rendu s'entend : crête d'au moins -50 dBFS, aucune valeur non finie."""
    if samples.size == 0 or not bool(np.isfinite(samples).all()):
        return False
    return float(np.abs(samples).max()) >= PLAYABLE_PEAK
