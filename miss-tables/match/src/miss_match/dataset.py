"""Jeu d'exemples : des paires (mel d'une note, patch qui l'a rendue), hors du dépôt.

Exemple : `generate(spec, folder)` avec un jeu de 100 000 exemples du palier b
écrit 100 lots de 1 000 dans `~/.cache/miss-tables/match/jeux/b-g1/` :
`lot-00042.npz` (mel, note, tenue) et `lot-00042.jsonl.gz` (les patchs).

ARBITRAGES.md, slice 15.B :

- rejouable : l'exemple de rang n ne dépend que de la graine, du palier, de n et
  du nombre de tirages refusés avant lui ; ni du nombre de fils, ni de la taille
  des lots, ni des autres exemples. On reprend un jeu interrompu, on l'agrandit ;
- les rendus muets sont rejetés (« État de la 15.A », point 7) : le rang est
  retiré, jusqu'à `ATTEMPTS` fois ;
- on garde le mel, pas le son (V6) ; `audio=True` garde aussi le son, pour les
  encodeurs du banc de la 15.C qui lisent une forme d'onde ;
- la fiche `jeu.json` note la version du moteur (proposition 10), celle du
  tirage et l'empreinte de la bibliothèque : un jeu ne se complète pas avec un
  autre moteur, un autre tirage ou une bibliothèque modifiée.
"""

from __future__ import annotations

import gzip
import hashlib
import json
import os
import tempfile
import time
from collections.abc import Callable, Sequence
from concurrent.futures import ProcessPoolExecutor, as_completed
from pathlib import Path

import numpy as np
import numpy.typing as npt
from pydantic import BaseModel, ConfigDict, ValidationError

from miss_match import __version__
from miss_match.draw import (
    DRAW_VERSION,
    HELD,
    TAIL,
    DrawnPatch,
    Sampler,
    Tier,
    draw_patch,
    make_sampler,
    playable,
)
from miss_match.engine import (
    NoteJob,
    engine_version,
    load_param_table,
    miss_tables_root,
    render_notes,
)
from miss_match.gap import read_mono
from miss_match.mel import Mel, MelSpec, log_mel

DATASETS = Path.home() / ".cache/miss-tables/match/jeux"
SPEC_FILE = "jeu.json"
SHARD = 1000  # exemples par lot
ATTEMPTS = 8  # tirages d'un même rang avant d'abandonner
REPLAY = 100  # exemples du premier lot rejoués pour accepter un autre moteur
# Pas du mel par palier : 5,3 ms pour les percussions, 10,7 ms pour les sons tenus.
HOPS: dict[Tier, int] = {Tier.A: 256, Tier.B: 512, Tier.C: 512}

RenderBatch = Callable[[Sequence[NoteJob], int], object]  # (notes, suréchantillonnage)


class DatasetError(Exception):
    """Jeu d'exemples illisible, incompatible avec la demande, ou exemple qui reste muet."""


class DatasetSpec(BaseModel):
    """Fiche d'un jeu d'exemples (`jeu.json`). Seul `count` peut grandir."""

    model_config = ConfigDict(frozen=True)

    tier: Tier
    seed: int
    count: int
    shard: int = SHARD
    oversampling: int = 2
    seconds: float  # durée couverte par le mel : plus longue tenue + queue
    frames: int
    mel: MelSpec
    audio: bool = False
    engine: str  # version de miss-tables qui rend les exemples
    draw: int = DRAW_VERSION
    library: str  # empreinte de ce que le tirage a relevé dans patches/
    tool: str = __version__  # version de miss-match, pour mémoire
    replayed: list[str] = []  # moteurs précédents du jeu, quittés après un rejeu identique

    @property
    def shards(self) -> int:
        return -(-self.count // self.shard)

    def span(self, shard: int) -> tuple[int, int]:
        """Rangs [premier, dernier exclu] des exemples du lot `shard`."""
        return shard * self.shard, min(self.count, (shard + 1) * self.shard)


class ShardReport(BaseModel):
    shard: int
    examples: int
    rejected: int  # tirages refusés parce que muets


class GenerateReport(BaseModel):
    examples: int  # exemples du jeu après la passe
    written: int  # exemples écrits par cette passe
    rejected: int  # tirages refusés par cette passe
    seconds: float


class Shard(BaseModel):
    """Un lot relu : `mel` est [exemples, bandes, trames], sur un octet (voir `mel.decode`)."""

    model_config = ConfigDict(arbitrary_types_allowed=True)

    index: npt.NDArray[np.int64]
    mel: Mel
    note: npt.NDArray[np.int16]
    held: npt.NDArray[np.float32]
    attempt: npt.NDArray[np.uint8]
    patches: list[DrawnPatch]
    audio: npt.NDArray[np.int16] | None = None


def library_print(sampler: Sampler) -> str:
    """Empreinte de la bibliothèque relevée par le tirage : elle change si `patches/` change."""
    text = sampler.library.model_dump_json() + sampler.drums.model_dump_json()
    return hashlib.sha256(text.encode("utf-8")).hexdigest()[:16]


def make_spec(
    sampler: Sampler,
    tier: Tier,
    seed: int,
    count: int,
    *,
    engine: str | None = None,
    shard: int = SHARD,
    oversampling: int = 2,
    audio: bool = False,
) -> DatasetSpec:
    """La fiche d'un jeu de `count` exemples du palier `tier`."""
    if count < 1 or shard < 1:
        raise DatasetError("il faut au moins un exemple et un exemple par lot")
    mel = MelSpec(hop=HOPS[tier])
    seconds = HELD[tier][1] + TAIL
    return DatasetSpec(
        tier=tier,
        seed=seed,
        count=count,
        shard=shard,
        oversampling=oversampling,
        seconds=seconds,
        frames=mel.frames(seconds),
        mel=mel,
        audio=audio,
        engine=engine if engine is not None else engine_version(),
        library=library_print(sampler),
    )


def read_spec(folder: Path) -> DatasetSpec | None:
    """La fiche du jeu de `folder`, ou None s'il n'y en a pas."""
    path = folder / SPEC_FILE
    if not path.exists():
        return None
    try:
        return DatasetSpec.model_validate_json(path.read_text(encoding="utf-8"))
    except (OSError, ValidationError) as error:
        raise DatasetError(f"fiche illisible : {path}") from error


def replay_matches(known: DatasetSpec, folder: Path, render_batch: RenderBatch) -> bool:
    """Vrai si les `REPLAY` premiers exemples du jeu, rejoués, donnent les mêmes mel à l'octet."""
    if not shard_done(known, folder, 0):
        return False
    lot = load_shard(folder, 0)
    with tempfile.TemporaryDirectory(prefix="miss-match-rejeu-") as scratch:
        jobs: list[NoteJob] = []
        for slot, example in enumerate(lot.patches[:REPLAY]):
            patch = Path(scratch) / f"{slot}.json"
            patch.write_text(json.dumps(example.patch), encoding="utf-8")
            jobs.append(
                NoteJob(
                    patch=patch,
                    wav=patch.with_suffix(".wav"),
                    note=example.note,
                    duration=example.duration,
                    velocity=example.velocity,
                    tail=example.tail,
                )
            )
        render_batch(jobs, known.oversampling)
        return all(
            bool((log_mel(read_mono(job.wav)[0], known.mel, known.frames) == lot.mel[slot]).all())
            for slot, job in enumerate(jobs)
        )


def _settle_spec(
    spec: DatasetSpec, folder: Path, replay: Callable[[DatasetSpec], bool] | None = None
) -> DatasetSpec:
    """Écrit la fiche, après avoir refusé de compléter un jeu fait autrement ; rend la fiche écrite.

    Un autre moteur seul ne condamne pas le jeu : si `replay` dit que ses
    exemples rejoués sont identiques, le son n'a pas changé ; la fiche prend
    la nouvelle version et garde l'ancienne dans `replayed`.
    """
    known = read_spec(folder)
    if known is not None:
        spec = spec.model_copy(update={"replayed": known.replayed})
        if known.count > spec.count:
            raise DatasetError(
                f"{folder} tient déjà {known.count} exemples : on agrandit un jeu, "
                "on ne le réduit pas"
            )
        same = known.model_copy(update={"count": spec.count, "tool": spec.tool})
        if same != spec:
            changed = sorted(
                name
                for name in DatasetSpec.model_fields
                if getattr(same, name) != getattr(spec, name)
            )
            if changed != ["engine"] or replay is None:
                raise DatasetError(
                    f"{folder} a été fait autrement ({', '.join(changed)}) : "
                    "un autre dossier, ou le jeu à refaire en entier"
                )
            if not replay(known):
                raise DatasetError(
                    f"{folder} a été rendu par le moteur {known.engine} et ses exemples "
                    f"rejoués par le {spec.engine} ne sont plus les mêmes : "
                    "un autre dossier, ou le jeu à refaire en entier"
                )
            spec = spec.model_copy(update={"replayed": [*known.replayed, known.engine]})
    folder.mkdir(parents=True, exist_ok=True)
    (folder / SPEC_FILE).write_text(spec.model_dump_json(indent=2) + "\n", encoding="utf-8")
    return spec


def example_key(spec: DatasetSpec, index: int, attempt: int) -> str:
    """Graine de l'exemple de rang `index` à son tirage numéro `attempt`."""
    return f"{spec.seed}:{spec.tier.value}:{index}:{attempt}"


def draw_example(sampler: Sampler, spec: DatasetSpec, index: int, attempt: int = 0) -> DrawnPatch:
    """Le patch et la note de l'exemple `index`, les mêmes à chaque appel."""
    sampler.rng.seed(example_key(spec, index, attempt))
    return draw_patch(sampler, spec.tier, index)


def _shard_stem(shard: int) -> str:
    return f"lot-{shard:05d}"


def shard_done(spec: DatasetSpec, folder: Path, shard: int) -> bool:
    """Vrai si le lot est écrit en entier pour la taille demandée."""
    path = folder / f"{_shard_stem(shard)}.npz"
    if not path.exists():
        return False
    first, last = spec.span(shard)
    try:
        with np.load(path) as data:
            return len(data["index"]) == last - first
    except (OSError, ValueError, KeyError):
        return False


def build_shard(
    spec: DatasetSpec, folder: Path, shard: int, sampler: Sampler, render_batch: RenderBatch
) -> ShardReport:
    """Tire, rend et écrit le lot `shard` ; un rendu muet est retiré."""
    first, last = spec.span(shard)
    count = last - first
    total = round(spec.seconds * spec.mel.rate)
    mel = np.zeros((count, spec.mel.bands, spec.frames), dtype=np.uint8)
    attempts = np.zeros(count, dtype=np.uint8)
    audio = np.zeros((count, total), dtype=np.int16) if spec.audio else None
    kept: dict[int, DrawnPatch] = {}
    pending = list(range(count))
    rejected = 0
    with tempfile.TemporaryDirectory(prefix="miss-match-lot-") as scratch:
        work = Path(scratch)
        for attempt in range(ATTEMPTS):
            if not pending:
                break
            drawn: list[DrawnPatch] = []
            jobs: list[NoteJob] = []
            for slot in pending:
                example = draw_example(sampler, spec, first + slot, attempt)
                patch = work / f"{slot}.json"
                patch.write_text(json.dumps(example.patch), encoding="utf-8")
                drawn.append(example)
                jobs.append(
                    NoteJob(
                        patch=patch,
                        wav=work / f"{slot}.wav",
                        note=example.note,
                        duration=example.duration,
                        velocity=example.velocity,
                        tail=example.tail,
                    )
                )
            render_batch(jobs, spec.oversampling)
            silent: list[int] = []
            for slot, example, job in zip(pending, drawn, jobs, strict=True):
                samples, rate = read_mono(job.wav)
                if rate != spec.mel.rate:
                    raise DatasetError(f"rendu à {rate} Hz, mel prévu à {spec.mel.rate} Hz")
                if not playable(samples):
                    silent.append(slot)
                    continue
                mel[slot] = log_mel(samples, spec.mel, spec.frames)
                attempts[slot] = attempt
                kept[slot] = example
                if audio is not None:
                    cut = samples[:total]
                    audio[slot, : len(cut)] = np.round(np.clip(cut, -1.0, 1.0) * 32767.0)
            rejected += len(silent)
            pending = silent
    if pending:
        raise DatasetError(
            f"exemple de rang {first + pending[0]} muet après {ATTEMPTS} tirages "
            f"({len(pending)} dans le lot {shard})"
        )
    examples = [kept[slot] for slot in range(count)]
    stem = folder / _shard_stem(shard)
    with gzip.open(f"{stem}.jsonl.gz", "wt", encoding="utf-8") as lines:
        for example in examples:
            lines.write(example.model_dump_json() + "\n")
    arrays: dict[str, npt.NDArray[np.generic]] = {
        "index": np.arange(first, last, dtype=np.int64),
        "mel": mel,
        "note": np.array([example.note for example in examples], dtype=np.int16),
        "held": np.array([example.duration for example in examples], dtype=np.float32),
        "attempt": attempts,
    }
    if audio is not None:
        arrays["audio"] = audio
    # Le .npz est écrit en dernier et d'un seul geste : sa présence dit que le lot est complet.
    partial = Path(f"{stem}.partiel.npz")
    np.savez_compressed(partial, **arrays)  # type: ignore[arg-type]
    os.replace(partial, f"{stem}.npz")
    return ShardReport(shard=shard, examples=count, rejected=rejected)


def load_shard(folder: Path, shard: int) -> Shard:
    """Relit un lot : tableaux et patchs, dans l'ordre des rangs."""
    stem = folder / _shard_stem(shard)
    try:
        with np.load(f"{stem}.npz") as data:
            arrays = {name: data[name] for name in data.files}
        with gzip.open(f"{stem}.jsonl.gz", "rt", encoding="utf-8") as lines:
            patches = [DrawnPatch.model_validate_json(line) for line in lines]
    except (OSError, ValueError, ValidationError) as error:
        raise DatasetError(f"lot illisible : {stem}") from error
    if len(patches) != len(arrays["index"]):
        raise DatasetError(f"lot incohérent : {stem}")
    return Shard(
        index=arrays["index"],
        mel=arrays["mel"],
        note=arrays["note"],
        held=arrays["held"],
        attempt=arrays["attempt"],
        patches=patches,
        audio=arrays.get("audio"),
    )


def _check_library(sampler: Sampler, spec: DatasetSpec) -> None:
    found = library_print(sampler)
    if found != spec.library:
        raise DatasetError(
            f"bibliothèque patches/ modifiée depuis la fiche ({found} au lieu de {spec.library}) : "
            "le tirage ne rendrait plus les mêmes exemples"
        )


def _render(jobs: Sequence[NoteJob], oversampling: int) -> None:
    render_notes(jobs, oversampling=oversampling)


_worker_sampler: Sampler | None = None


def _work(spec: DatasetSpec, folder: Path, shard: int) -> ShardReport:
    """Un lot, dans un processus du bassin : le tireur est fait une fois par processus."""
    global _worker_sampler
    if _worker_sampler is None:
        _worker_sampler = make_sampler(load_param_table(), miss_tables_root() / "patches", 0)
        _check_library(_worker_sampler, spec)
    return build_shard(spec, folder, shard, _worker_sampler, _render)


def generate(
    spec: DatasetSpec,
    folder: Path,
    *,
    workers: int = 8,
    sampler: Sampler | None = None,
    render_batch: RenderBatch | None = None,
    on_shard: Callable[[ShardReport], None] | None = None,
) -> GenerateReport:
    """Écrit les lots qui manquent au jeu de `folder`.

    Avec `sampler` ou `render_batch` donnés, ou un seul fil, tout se fait dans
    ce processus ; sinon `workers` processus se partagent les lots.
    """
    started = time.perf_counter()
    spec = _settle_spec(
        spec, folder, lambda known: replay_matches(known, folder, render_batch or _render)
    )
    todo = [shard for shard in range(spec.shards) if not shard_done(spec, folder, shard)]
    reports: list[ShardReport] = []

    def done(report: ShardReport) -> None:
        reports.append(report)
        if on_shard is not None:
            on_shard(report)

    if workers <= 1 or sampler is not None or render_batch is not None:
        local = sampler or make_sampler(load_param_table(), miss_tables_root() / "patches", 0)
        _check_library(local, spec)
        for shard in todo:
            done(build_shard(spec, folder, shard, local, render_batch or _render))
    elif todo:
        with ProcessPoolExecutor(max_workers=min(workers, len(todo))) as pool:
            futures = [pool.submit(_work, spec, folder, shard) for shard in todo]
            for future in as_completed(futures):
                done(future.result())
    return GenerateReport(
        examples=spec.count,
        written=sum(report.examples for report in reports),
        rejected=sum(report.rejected for report in reports),
        seconds=time.perf_counter() - started,
    )
