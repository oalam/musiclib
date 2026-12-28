"""Ce que vaut un modèle, jugé au son (slice 15.C ; V7 : pas de mesure sur les réglages).

Exemple : sur 500 exemples tenus à part, on rend le patch vrai et le patch
prédit avec la même note, et l'on donne la médiane des trois mesures d'écart.
Repère « hasard » : le patch d'un autre exemple, joué à la même note.

`match_reference` fait la même chose pour un fichier son : le modèle en tire
un patch, on le rend, on mesure l'écart au fichier.
"""

from __future__ import annotations

import json
import tempfile
from collections.abc import Callable, Sequence
from pathlib import Path

import numpy as np
import numpy.typing as npt
from pydantic import BaseModel

from miss_match.bands import LONG, Window, from_attack
from miss_match.dataset import RenderBatch, load_shard, read_spec
from miss_match.draw import PatchJson
from miss_match.engine import NoteJob, render_notes
from miss_match.features import (
    INPUT_STAGE,
    Encoder,
    FeatureError,
    Parts,
    load_encoder,
    load_features,
    load_parts,
    prepare,
    read_card,
)
from miss_match.gap import GapError, GapReport, measure, read_mono
from miss_match.mel import log_mel
from miss_match.model import Reader
from miss_match.params import ParamTable
from miss_match.train import ModelCard, pick_device, predict, val_range


class EvaluateError(Exception):
    """Référence à une autre cadence que le jeu, ou rien à mesurer."""


class Spread(BaseModel):
    q1: float
    median: float
    q3: float


class SoundStats(BaseModel):
    count: int  # paires mesurées
    silent: int  # rendus muets, hors des médianes
    bands_db: Spread
    spectral_db: Spread
    envelope: Spread


class SoundReport(BaseModel):
    model: SoundStats
    chance: SoundStats  # le patch d'un autre exemple, à la même note


def _render(jobs: Sequence[NoteJob], oversampling: int) -> None:
    render_notes(jobs, oversampling=oversampling)


def _spread(values: list[float]) -> Spread:
    q1, median, q3 = (float(v) for v in np.percentile(values, [25, 50, 75]))
    return Spread(q1=q1, median=median, q3=q3)


def _stats(refs: Sequence[Path], gots: Sequence[Path], windows: list[Window]) -> SoundStats:
    reports: list[GapReport] = []
    silent = 0
    for ref, got in zip(refs, gots, strict=True):
        try:
            reports.append(measure(*read_mono(ref), *read_mono(got), windows))
        except GapError:
            silent += 1
    if not reports:
        raise EvaluateError("aucun rendu ne s'entend")
    return SoundStats(
        count=len(reports),
        silent=silent,
        bands_db=_spread([r.bands_db for r in reports]),
        spectral_db=_spread([r.spectral_db for r in reports]),
        envelope=_spread([r.envelope for r in reports]),
    )


def evaluate_sound(
    model: Reader,
    card: ModelCard,
    table: ParamTable,
    dataset: Path,
    count: int = 500,
    *,
    windows: list[Window] | None = None,
    render_batch: RenderBatch | None = None,
) -> SoundReport:
    """Écart au son du modèle sur `count` exemples tenus à part."""
    spec = read_spec(dataset)
    if spec is None:
        raise EvaluateError(f"pas de jeu d'exemples dans {dataset}")
    apart = val_range(spec, card.config)
    loose = {"count", "engine", "replayed", "tool"}  # ce qu'un jeu agrandi peut changer
    if spec.model_dump(exclude=loose) != card.dataset.model_dump(exclude=loose) or (
        apart.start < card.trained_shards
    ):
        raise EvaluateError(
            f"{dataset} n'est pas le jeu du modèle agrandi, ou ses derniers lots ont servi "
            "à l'entraînement"
        )
    lots = [load_shard(dataset, shard) for shard in apart]
    drawn = [patch for lot in lots for patch in lot.patches][:count]
    if len(drawn) < 2:
        raise EvaluateError("il faut au moins deux exemples tenus à part")
    mel: npt.NDArray[np.uint8] | npt.NDArray[np.float16]
    if card.config.features is not None:
        try:
            mel = load_features(Path(card.config.features), apart)[: len(drawn)]
        except FeatureError as error:
            raise EvaluateError(str(error)) from error
    else:
        mel = np.concatenate([lot.mel for lot in lots])[: len(drawn)]
    note = np.concatenate([lot.note for lot in lots])[: len(drawn)]
    held = np.concatenate([lot.held for lot in lots])[: len(drawn)]
    names = [f"p{n}" for n in range(len(drawn))]
    guessed = predict(model, card, table, mel, note, held, names, batch=card.config.batch)
    kinds: dict[str, list[PatchJson]] = {
        "vrai": [example.patch for example in drawn],
        "predit": guessed,
        "hasard": [drawn[(n + 1) % len(drawn)].patch for n in range(len(drawn))],
    }
    with tempfile.TemporaryDirectory(prefix="miss-match-eval-") as scratch:
        jobs: dict[str, list[NoteJob]] = {}
        for kind, patches in kinds.items():
            jobs[kind] = []
            for n, (patch, example) in enumerate(zip(patches, drawn, strict=True)):
                path = Path(scratch) / f"{kind}-{n}.json"
                path.write_text(json.dumps(patch), encoding="utf-8")
                jobs[kind].append(
                    NoteJob(
                        patch=path,
                        wav=path.with_suffix(".wav"),
                        note=example.note,
                        duration=example.duration,
                        velocity=example.velocity,
                        tail=example.tail,
                    )
                )
        every = [job for kind in jobs.values() for job in kind]
        (render_batch or _render)(every, card.dataset.oversampling)
        true = [job.wav for job in jobs["vrai"]]
        chosen = windows or LONG
        return SoundReport(
            model=_stats(true, [job.wav for job in jobs["predit"]], chosen),
            chance=_stats(true, [job.wav for job in jobs["hasard"]], chosen),
        )


def match_reference(
    model: Reader,
    card: ModelCard,
    table: ParamTable,
    reference: Path,
    out: Path,
    note: int,
    held: float,
    *,
    windows: list[Window] | None = None,
    render_batch: RenderBatch | None = None,
    encoder: Callable[[str, str, int], Encoder] | None = None,
    parts: Callable[[str, int], Parts] | None = None,
) -> GapReport:
    """Écrit dans `out` le patch tiré de `reference`, le rend à côté, rend son écart."""
    samples, rate = read_mono(reference)
    spec = card.dataset
    if rate != spec.mel.rate:
        raise EvaluateError(f"{reference} est à {rate} Hz, le modèle lit du {spec.mel.rate} Hz")
    mel: npt.NDArray[np.uint8] | npt.NDArray[np.float16]
    if card.config.features is not None:
        # Modèle sur jetons : le son passe par l'encodeur de ses traits.
        source = read_card(Path(card.config.features))
        sound = prepare(from_attack(samples)[None], spec)
        if source.stage == INPUT_STAGE:
            # Modèle affiné : il porte son encodeur, seul le calcul d'entrée reste à faire.
            mel = (parts or load_parts)(source.encoder, rate).front(sound).astype(np.float16)
        else:
            mel = (encoder or load_encoder)(source.encoder, pick_device(), rate)(sound)
    else:
        mel = log_mel(from_attack(samples), spec.mel, spec.frames)[None]
    patch = predict(
        model,
        card,
        table,
        mel,
        np.array([note], dtype=np.int16),
        np.array([held], dtype=np.float32),
        [out.stem],
    )[0]
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(patch, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    wav = out.with_suffix(".wav")
    job = NoteJob(patch=out, wav=wav, note=note, duration=held)
    (render_batch or _render)([job], spec.oversampling)
    return measure(samples, rate, *read_mono(wav), windows or LONG)
