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
from miss_match.features import INPUT_STAGE, Parts, load_features, load_parts, token_shape
from miss_match.features import read_card as read_features
from miss_match.model import TOKENS, TUNED, ModelSpec, Reader, TunedTransformer, build_model
from miss_match.params import ParamTable
from miss_match.targets import Classes, Layout, Units, decode, encode, make_layout

MODELS = Path.home() / ".cache/miss-tables/match/modeles"
CARD_FILE = "modele.json"
WEIGHTS_FILE = "modele.pt"
RESUME_FILE = "reprise.pt"  # état de l'entraînement en cours, retiré à la fin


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
    features: str | None = None  # dossier de traits lu à la place du mel (15.C2)
    # Affinage (traits au stade `entrees`) : pas d'apprentissage de l'encodeur, et
    # dossier du modèle gelé dont le lecteur sert de départ.
    encoder_lr: float = 3e-5
    start: str | None = None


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
    def trained_shards(self) -> int:
        """Nombre de lots, pris depuis le premier, qui ont servi à l'entraînement."""
        if self.config.train_shards is not None:
            return self.config.train_shards
        return self.dataset.shards - self.config.val_shards

    @property
    def engine(self) -> str:
        """Version de miss-tables pour laquelle le modèle vaut (proposition 10)."""
        return self.dataset.engine


class Examples(BaseModel):
    model_config = ConfigDict(arbitrary_types_allowed=True)

    # Mel [exemples, bandes, trames] sur un octet, ou traits [exemples, jetons, valeurs].
    mel: npt.NDArray[np.uint8] | npt.NDArray[np.float16]
    note: npt.NDArray[np.int16]
    held: npt.NDArray[np.float32]
    units: Units  # [exemples, valeurs]
    classes: Classes  # [exemples, choix]


def val_range(spec: DatasetSpec, config: TrainConfig) -> range:
    """Les lots tenus à part : les derniers du jeu."""
    return range(spec.shards - config.val_shards, spec.shards)


def load_examples(
    folder: Path,
    shards: Sequence[int],
    layout: Layout,
    table: ParamTable,
    features: Path | None = None,
) -> Examples:
    """Lit des lots et range leurs patchs en cibles.

    Le mel est écrit lot après lot dans un seul tableau : un million d'exemples
    du palier a tient 19,2 Go, qu'une concaténation doublerait. Avec `features`,
    les traits de ce dossier prennent la place du mel.
    """
    spec = read_spec(folder)
    if spec is None:
        raise TrainError(f"pas de jeu d'exemples dans {folder}")
    sizes = [spec.span(shard)[1] - spec.span(shard)[0] for shard in shards]
    mel = np.empty((sum(sizes), spec.mel.bands, spec.frames), dtype=np.uint8)
    traits = load_features(features, shards) if features is not None else None
    notes, helds, units, classes = [], [], [], []
    first = 0
    for shard, size in zip(shards, sizes, strict=True):
        lot = load_shard(folder, shard)
        if lot.mel.shape != (size, *mel.shape[1:]):
            raise TrainError(f"lot {shard} de {folder} : forme inattendue {lot.mel.shape}")
        mel[first : first + size] = lot.mel
        first += size
        notes.append(lot.note)
        helds.append(lot.held)
        for drawn in lot.patches:
            unit, rank = encode(layout, table, drawn)
            units.append(unit)
            classes.append(rank)
    return Examples(
        mel=mel if traits is None else traits,
        note=np.concatenate(notes),
        held=np.concatenate(helds),
        units=np.stack(units),
        classes=np.stack(classes),
    )


def pick_device() -> str:
    return "mps" if torch.backends.mps.is_available() else "cpu"


def _tensors(examples: Examples, device: str) -> tuple[Tensor, Tensor, Tensor, Tensor, Tensor]:
    # Le mel reste en mémoire centrale : seuls les paquets passent sur `device`.
    return (
        torch.from_numpy(examples.mel),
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
    model: Reader, data: tuple[Tensor, Tensor, Tensor, Tensor, Tensor], batch: int
) -> tuple[float, float]:
    """Erreur moyenne des valeurs et part des classes justes."""
    model.eval()
    mel, note, held, want_units, want = data
    error, right = 0.0, 0.0
    for first in range(0, len(mel), batch):
        cut = slice(first, first + batch)
        units, scores = model(mel[cut].to(note.device), note[cut], held[cut])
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
    parts: Callable[[str, int], Parts] | None = None,
) -> ModelCard:
    """Entraîne un modèle sur le jeu de `dataset` ; écrit poids et fiche dans `folder`.

    L'état est gardé à chaque époque dans `reprise.pt` : relancé avec les mêmes
    réglages après une coupure, l'entraînement repart de la dernière époque finie.

    Si `config.features` tient des entrées d'encodeur (`features --entrees`), le
    réseau de l'encodeur est mis devant le lecteur et s'entraîne avec lui.
    """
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
    traits = Path(config.features) if config.features is not None else None
    source = read_features(traits) if traits is not None else None
    loose = {"count", "engine", "replayed", "tool"}  # ce qu'un jeu agrandi peut changer
    if source is not None and (
        source.dataset.model_dump(exclude=loose) != spec.model_dump(exclude=loose)
        or source.dataset.count < spec.count
    ):
        raise TrainError(f"{traits} ne tient pas les traits de {dataset}")
    seen = _tensors(load_examples(dataset, first, layout, table, traits), used)
    apart = _tensors(load_examples(dataset, held_out, layout, table, traits), used)
    body: nn.Module | None = None
    tokens, width = (source.tokens, source.dim) if source is not None else (0, 0)
    if source is not None and source.stage == INPUT_STAGE:
        body = (parts or load_parts)(source.encoder, spec.mel.rate).body
        tokens, width = token_shape(body, apart[0][:1].numpy())
    shape = ModelSpec(
        kind="mel-zero" if source is None else TUNED if body is not None else TOKENS,
        tokens=tokens,
        feature_dim=width,
        encoder=source.encoder if source is not None and body is not None else "",
        bands=spec.mel.bands,
        frames=spec.frames,
        step_db=spec.mel.step_db,
        dim=config.dim,
        depth=config.depth,
        heads=config.heads,
        continuous=len(layout.continuous),
        classes=layout.classes,
    )
    model = build_model(shape, body)
    if config.start is not None:
        _start_from(model, Path(config.start))
    model.to(used)
    tuned = {id(p) for p in model.body.parameters()} if isinstance(model, TunedTransformer) else ()
    groups = [
        {"params": [p for p in model.parameters() if id(p) not in tuned], "lr": config.lr},
        {"params": [p for p in model.parameters() if id(p) in tuned], "lr": config.encoder_lr},
    ]
    groups = [group for group in groups if group["params"]]
    bases = [float(group["lr"]) for group in groups]  # type: ignore[arg-type]
    optimizer = torch.optim.AdamW(groups, weight_decay=config.weight_decay)
    count = len(seen[0])
    steps = config.epochs * math.ceil(count / config.batch)
    rise = max(1, round(config.warmup * steps))

    def pace(step: int) -> float:
        if step < rise:
            return (step + 1) / rise
        return 0.5 * (1.0 + math.cos(math.pi * (step - rise) / max(1, steps - rise)))

    folder.mkdir(parents=True, exist_ok=True)
    logs: list[EpochLog] = []
    before = 0.0  # secondes d'entraînement faites avant une reprise
    resume = folder / RESUME_FILE
    if resume.exists():
        try:
            state = torch.load(resume, map_location="cpu", weights_only=True)
            # Comparée une fois relue : un état d'avant un nouveau réglage reste repris.
            kept = TrainConfig.model_validate_json(state["config"])
            if kept != config or state["examples"] != count:
                raise TrainError(
                    f"{resume} vient d'un autre entraînement : le retirer, ou un autre dossier"
                )
            model.load_state_dict(state["model"])
            optimizer.load_state_dict(state["optimizer"])
            logs = [EpochLog.model_validate(log) for log in state["logs"]]
            before = float(state["seconds"])
        except (OSError, RuntimeError, KeyError, ValidationError) as error:
            raise TrainError(f"reprise illisible : {resume}") from error
    started = time.perf_counter()
    mel, note, held, want_units, want = seen
    per_epoch = math.ceil(count / config.batch)
    for epoch in range(len(logs) + 1, config.epochs + 1):
        model.train()
        lap = time.perf_counter()
        # L'ordre d'une époque ne dépend que de la graine et de son rang : une reprise le retrouve.
        order = torch.randperm(count, generator=torch.Generator().manual_seed(config.seed + epoch))
        total = torch.zeros((), device=used)
        for rank, start in enumerate(range(0, count, config.batch)):
            for group, base in zip(optimizer.param_groups, bases, strict=True):
                group["lr"] = base * pace((epoch - 1) * per_epoch + rank)
            cut = order[start : start + config.batch].sort().values
            there = cut.to(used)
            units, scores = model(mel[cut].to(used), note[there], held[there])
            loss = _loss(units, scores, want_units[there], want[there])
            optimizer.zero_grad(set_to_none=True)
            loss.backward()  # type: ignore[no-untyped-call]
            nn.utils.clip_grad_norm_(model.parameters(), 1.0)
            optimizer.step()
            total += loss.detach() * len(cut)
        off, right = _validate(model, apart, config.batch)
        log = EpochLog(
            epoch=epoch,
            loss=float(total) / count,
            val_units=off,
            val_classes=right,
            seconds=time.perf_counter() - lap,
        )
        logs.append(log)
        partial = folder / (RESUME_FILE + ".partiel")
        torch.save(
            {
                "config": config.model_dump_json(),
                "examples": count,
                "model": model.state_dict(),
                "optimizer": optimizer.state_dict(),
                "logs": [entry.model_dump() for entry in logs],
                "seconds": before + time.perf_counter() - started,
            },
            partial,
        )
        partial.replace(resume)
        # Poids et fiche à chaque époque : un entraînement long se juge en cours de route
        # (`evaluate`), la fiche disant par son relevé combien d'époques sont faites.
        card = ModelCard(
            spec=shape,
            layout=layout,
            dataset=spec,
            dataset_folder=str(dataset),
            config=config,
            examples=count,
            weights=sum(p.numel() for p in model.parameters()),
            device=used,
            seconds=before + time.perf_counter() - started,
            logs=logs,
        )
        torch.save(model.state_dict(), partial)
        partial.replace(folder / WEIGHTS_FILE)
        (folder / CARD_FILE).write_text(card.model_dump_json(indent=2) + "\n", encoding="utf-8")
        if on_epoch is not None:
            on_epoch(log)
    resume.unlink(missing_ok=True)
    return load_card(folder)


def load_card(folder: Path) -> ModelCard:
    try:
        return ModelCard.model_validate_json((folder / CARD_FILE).read_text(encoding="utf-8"))
    except (OSError, ValidationError) as error:
        raise TrainError(f"modèle illisible : {folder}") from error


def _start_from(model: Reader, folder: Path) -> None:
    """Reprend dans `model` le lecteur d'un modèle déjà entraîné sur les jetons gelés."""
    try:
        state = torch.load(folder / WEIGHTS_FILE, map_location="cpu", weights_only=True)
        report = model.load_state_dict(state, strict=False)
    except (OSError, RuntimeError) as error:
        raise TrainError(f"modèle de départ illisible ou d'une autre forme : {folder}") from error
    if report.unexpected_keys or any(not key.startswith("body.") for key in report.missing_keys):
        raise TrainError(f"{folder} n'a pas le lecteur de ce modèle")


def load_model(
    folder: Path,
    device: str | None = None,
    *,
    parts: Callable[[str, int], Parts] | None = None,
) -> tuple[Reader, ModelCard]:
    """Relit un modèle écrit par `train`."""
    card = load_card(folder)
    try:
        state = torch.load(folder / WEIGHTS_FILE, map_location="cpu", weights_only=True)
    except (OSError, RuntimeError) as error:
        raise TrainError(f"modèle illisible : {folder}") from error
    body = parts(card.spec.encoder, 0).body if parts is not None and card.spec.encoder else None
    model = build_model(card.spec, body)
    model.load_state_dict(state)
    model.to(device or pick_device()).eval()
    return model, card


@torch.no_grad()
def predict(
    model: Reader,
    card: ModelCard,
    table: ParamTable,
    mel: npt.NDArray[np.uint8] | npt.NDArray[np.float16],
    note: npt.NDArray[np.int16],
    held: npt.NDArray[np.float32],
    names: Sequence[str],
    batch: int = 256,
) -> list[PatchJson]:
    """Les patchs que le modèle tire des mel [exemples, bandes, trames], ou des traits."""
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
