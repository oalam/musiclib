"""Entraînement d'un modèle sur un jeu d'exemples, et prédiction (slice 15.C).

Exemple : `train(jeu, dossier, TrainConfig(epochs=20))` lit les lots de
`/Volumes/xtreme/miss-match/jeux/a-g1/`, garde les 2 derniers (2 000 exemples)
à part, entraîne sur les 98 autres et écrit `modele.pt` et `modele.json`
(la fiche : forme, cibles, jeu, version du moteur, relevé par époque).

Les exemples tenus à part sont les derniers lots du jeu : ils ne changent pas
quand le jeu grandit par l'avant (`train_shards`), ce qui permet de tracer
l'écart en fonction de la taille (V6).
"""

from __future__ import annotations

import math
import time
from collections.abc import Callable, Sequence
from pathlib import Path

import numpy as np
import numpy.typing as npt
import torch
from pydantic import BaseModel, ConfigDict, ValidationError
from torch import Tensor, nn

from miss_match import __version__
from miss_match.dataset import DatasetSpec, load_shard, read_spec
from miss_match.draw import PatchJson
from miss_match.mel import Mel
from miss_match.model import MelTransformer, ModelSpec
from miss_match.params import ParamTable
from miss_match.targets import Classes, Layout, Units, decode, encode, make_layout

MODELS = Path.home() / ".cache/miss-tables/match/modeles"
CARD_FILE = "modele.json"
WEIGHTS_FILE = "modele.pt"


class TrainError(Exception):
    """Jeu trop petit ou sans fiche, modèle illisible."""


class TrainConfig(BaseModel):
    model_config = ConfigDict(frozen=True)

    epochs: int = 20
    batch: int = 256
    lr: float = 3e-4
    weight_decay: float = 0.01
    warmup: float = 0.05  # part des pas en montée du pas d'apprentissage
    val_shards: int = 2  # derniers lots du jeu, tenus à part
    train_shards: int | None = None  # premiers lots pris ; None : tous les autres
    seed: int = 1
    dim: int = 256
    depth: int = 6
    heads: int = 4


class EpochLog(BaseModel):
    epoch: int
    loss: float  # sur les exemples d'entraînement
    val_units: float  # erreur moyenne des valeurs de 0 à 1, sur les exemples tenus à part
    val_classes: float  # part des classes justes
    seconds: float  # durée de l'époque


class ModelCard(BaseModel):
    """Fiche d'un modèle (`modele.json`) : de quoi le relire et savoir ce qu'il vaut."""

    spec: ModelSpec
    layout: Layout
    dataset: DatasetSpec
    dataset_folder: str
    config: TrainConfig
    examples: int
    weights: int  # nombre de poids
    device: str
    seconds: float
    logs: list[EpochLog]
    tool: str = __version__

    @property
    def engine(self) -> str:
        """Version de miss-tables pour laquelle le modèle vaut (proposition 10)."""
        return self.dataset.engine


class Examples(BaseModel):
    model_config = ConfigDict(arbitrary_types_allowed=True)

    mel: Mel  # [exemples, bandes, trames]
    note: npt.NDArray[np.int16]
    held: npt.NDArray[np.float32]
    units: Units  # [exemples, valeurs]
    classes: Classes  # [exemples, choix]


def val_range(spec: DatasetSpec, config: TrainConfig) -> range:
    """Les lots tenus à part : les derniers du jeu."""
    return range(spec.shards - config.val_shards, spec.shards)


def load_examples(
    folder: Path, shards: Sequence[int], layout: Layout, table: ParamTable
) -> Examples:
    """Lit des lots et range leurs patchs en cibles."""
    mels, notes, helds, units, classes = [], [], [], [], []
    for shard in shards:
        lot = load_shard(folder, shard)
        mels.append(lot.mel)
        notes.append(lot.note)
        helds.append(lot.held)
        for drawn in lot.patches:
            unit, rank = encode(layout, table, drawn)
            units.append(unit)
            classes.append(rank)
    return Examples(
        mel=np.concatenate(mels),
        note=np.concatenate(notes),
        held=np.concatenate(helds),
        units=np.stack(units),
        classes=np.stack(classes),
    )


def pick_device() -> str:
    return "mps" if torch.backends.mps.is_available() else "cpu"


def _tensors(examples: Examples, device: str) -> tuple[Tensor, Tensor, Tensor, Tensor, Tensor]:
    return (
        torch.from_numpy(examples.mel).to(device),
        torch.from_numpy(examples.note.astype(np.float32)).to(device),
        torch.from_numpy(examples.held).to(device),
        torch.from_numpy(examples.units).to(device),
        torch.from_numpy(examples.classes).to(device),
    )


def _loss(units: Tensor, scores: list[Tensor], want_units: Tensor, want: Tensor) -> Tensor:
    loss = nn.functional.l1_loss(units, want_units)
    for head, score in enumerate(scores):
        loss = loss + nn.functional.cross_entropy(score, want[:, head]) / len(scores)
    return loss


@torch.no_grad()
def _validate(
    model: MelTransformer, data: tuple[Tensor, Tensor, Tensor, Tensor, Tensor], batch: int
) -> tuple[float, float]:
    """Erreur moyenne des valeurs et part des classes justes."""
    model.eval()
    mel, note, held, want_units, want = data
    error, right = 0.0, 0.0
    for first in range(0, len(mel), batch):
        cut = slice(first, first + batch)
        units, scores = model(mel[cut], note[cut], held[cut])
        error += float((units - want_units[cut]).abs().sum())
        for head, score in enumerate(scores):
            right += float((score.argmax(dim=1) == want[cut, head]).sum())
    heads = max(1, want.shape[1])
    return error / max(1, want_units.numel()), right / (len(mel) * heads)


def train(
    dataset: Path,
    folder: Path,
    config: TrainConfig,
    table: ParamTable,
    *,
    device: str | None = None,
    on_epoch: Callable[[EpochLog], None] | None = None,
) -> ModelCard:
    """Entraîne un modèle sur le jeu de `dataset` ; écrit poids et fiche dans `folder`."""
    spec = read_spec(dataset)
    if spec is None:
        raise TrainError(f"pas de jeu d'exemples dans {dataset}")
    held_out = val_range(spec, config)
    first = range(held_out.start if config.train_shards is None else config.train_shards)
    if config.val_shards < 1 or not first or first.stop > held_out.start:
        raise TrainError(
            f"{spec.shards} lots : il en faut {config.val_shards} à part "
            f"et au moins un pour l'entraînement"
        )
    used = device or pick_device()
    torch.manual_seed(config.seed)
    layout = make_layout(table, spec.tier)
    seen = _tensors(load_examples(dataset, first, layout, table), used)
    apart = _tensors(load_examples(dataset, held_out, layout, table), used)
    shape = ModelSpec(
        bands=spec.mel.bands,
        frames=spec.frames,
        step_db=spec.mel.step_db,
        dim=config.dim,
        depth=config.depth,
        heads=config.heads,
        continuous=len(layout.continuous),
        classes=layout.classes,
    )
    model = MelTransformer(shape).to(used)
    optimizer = torch.optim.AdamW(
        model.parameters(), lr=config.lr, weight_decay=config.weight_decay
    )
    count = len(seen[0])
    steps = config.epochs * math.ceil(count / config.batch)
    rise = max(1, round(config.warmup * steps))

    def pace(step: int) -> float:
        if step < rise:
            return (step + 1) / rise
        return 0.5 * (1.0 + math.cos(math.pi * (step - rise) / max(1, steps - rise)))

    schedule = torch.optim.lr_scheduler.LambdaLR(optimizer, pace)
    logs: list[EpochLog] = []
    started = time.perf_counter()
    mel, note, held, want_units, want = seen
    for epoch in range(1, config.epochs + 1):
        model.train()
        lap = time.perf_counter()
        order = torch.randperm(count, device=used)
        total = torch.zeros((), device=used)
        for start in range(0, count, config.batch):
            cut = order[start : start + config.batch]
            units, scores = model(mel[cut], note[cut], held[cut])
            loss = _loss(units, scores, want_units[cut], want[cut])
            optimizer.zero_grad(set_to_none=True)
            loss.backward()  # type: ignore[no-untyped-call]
            nn.utils.clip_grad_norm_(model.parameters(), 1.0)
            optimizer.step()
            schedule.step()
            total += loss.detach() * len(cut)
        error, right = _validate(model, apart, config.batch)
        log = EpochLog(
            epoch=epoch,
            loss=float(total) / count,
            val_units=error,
            val_classes=right,
            seconds=time.perf_counter() - lap,
        )
        logs.append(log)
        if on_epoch is not None:
            on_epoch(log)
    card = ModelCard(
        spec=shape,
        layout=layout,
        dataset=spec,
        dataset_folder=str(dataset),
        config=config,
        examples=count,
        weights=sum(p.numel() for p in model.parameters()),
        device=used,
        seconds=time.perf_counter() - started,
        logs=logs,
    )
    folder.mkdir(parents=True, exist_ok=True)
    torch.save(model.state_dict(), folder / WEIGHTS_FILE)
    (folder / CARD_FILE).write_text(card.model_dump_json(indent=2) + "\n", encoding="utf-8")
    return card


def load_model(folder: Path, device: str | None = None) -> tuple[MelTransformer, ModelCard]:
    """Relit un modèle écrit par `train`."""
    try:
        card = ModelCard.model_validate_json((folder / CARD_FILE).read_text(encoding="utf-8"))
        state = torch.load(folder / WEIGHTS_FILE, map_location="cpu", weights_only=True)
    except (OSError, ValidationError, RuntimeError) as error:
        raise TrainError(f"modèle illisible : {folder}") from error
    model = MelTransformer(card.spec)
    model.load_state_dict(state)
    model.to(device or pick_device()).eval()
    return model, card


@torch.no_grad()
def predict(
    model: MelTransformer,
    card: ModelCard,
    table: ParamTable,
    mel: Mel,
    note: npt.NDArray[np.int16],
    held: npt.NDArray[np.float32],
    names: Sequence[str],
    batch: int = 256,
) -> list[PatchJson]:
    """Les patchs que le modèle tire des mel [exemples, bandes, trames]."""
    device = next(model.parameters()).device
    patches: list[PatchJson] = []
    for first in range(0, len(mel), batch):
        cut = slice(first, first + batch)
        units, scores = model(
            torch.from_numpy(mel[cut]).to(device),
            torch.from_numpy(note[cut].astype(np.float32)).to(device),
            torch.from_numpy(held[cut].astype(np.float32)).to(device),
        )
        ranks = (
            torch.stack([score.argmax(dim=1) for score in scores], dim=1)
            if scores
            else torch.zeros((len(units), 0), dtype=torch.long)
        )
        for row, (unit, rank) in enumerate(
            zip(units.cpu().numpy(), ranks.cpu().numpy(), strict=True)
        ):
            patches.append(decode(card.layout, table, unit, rank, names[first + row]))
    return patches
