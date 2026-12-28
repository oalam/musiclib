"""Traits d'un encodeur audio pré-entraîné, calculés une fois par jeu (slice 15.C2).

Exemple : `extract(jeu, dossier, "dac")` lit le son des lots de
`/Volumes/xtreme/miss-match/jeux/a-son-g1/` (jeu écrit avec `--son`), le passe
dans l'encodeur gelé de DAC et écrit `lot-00042.npy` (68 jetons de 1 024
valeurs par exemple, sur 16 bits) et la fiche `traits.json`. `train` lit ces
jetons à la place du mel : seul le lecteur (`TokenTransformer`) s'entraîne.

Candidats du banc (ARBITRAGES.md, point V1 de la veille) :

- `dac` : encodeur de Descript Audio Codec 44,1 kHz, avant quantification ;
- `clap` : encodeur audio de LAION-CLAP (48 kHz, mel plafonné à 14 kHz), le
  son répété sur ses 10 s d'entrée ;
- `ast-bandes` : AST à 16 kHz (aveugle au-dessus de 8 kHz) sur la première
  seconde, plus un jeton d'énergie par bandes à 48 kHz (`bands.py`).

Le niveau est retiré à l'entrée (crête ramenée à 1), comme pour le mel.

Étape 2, affinage : chaque encodeur est en deux temps (`Parts`). `front` est
le calcul fixe (rééchantillonnage, mel), `body` le réseau. `extract(...,
inputs=True)` garde les sorties de `front` (`a-son-g1-dac-entrees/`) ; `train`
met alors `body` devant le lecteur et entraîne les deux.
`transformers` et `torchaudio` ne sont demandés qu'ici (`uv sync --extra banc`).
"""

from __future__ import annotations

import os
from collections.abc import Callable, Sequence
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Protocol

import numpy as np
import numpy.typing as npt
import torch
from pydantic import BaseModel, ValidationError
from torch import Tensor, nn

from miss_match import __version__
from miss_match.bands import FLOOR, LONG, band_features, from_attack
from miss_match.dataset import DatasetSpec, load_shard, read_spec

WEIGHTS = Path("/Volumes/xtreme/miss-match/poids/hub")  # hors du disque du Mac
CARD_FILE = "traits.json"
AST_FRAMES = 96  # trames de 10 ms lues par AST : 0,96 s
AST_GRID = (12, 101)  # pavés d'AST en fréquence et en temps, pour 10,24 s

Sound = npt.NDArray[np.float32]  # [exemples, échantillons], crête à 1
Tokens = npt.NDArray[np.float16]  # [exemples, jetons, valeurs]
Inputs = npt.NDArray[np.float32]  # [exemples, lignes, valeurs] : ce que lit le réseau
TOKEN_STAGE = "jetons"  # `FeatureCard.stage` : sorties de l'encodeur gelé
INPUT_STAGE = "entrees"  # entrées du réseau, pour l'affinage


class FeatureError(Exception):
    """Encodeur inconnu ou non installé, jeu sans son, traits illisibles."""


class FeatureCard(BaseModel):
    """Fiche d'un dossier de traits (`traits.json`)."""

    encoder: str
    tokens: int
    dim: int
    dataset: DatasetSpec
    dataset_folder: str
    stage: str = TOKEN_STAGE
    tool: str = __version__


class Encoder(Protocol):
    def __call__(self, sound: Sound) -> Tokens: ...


class Body(nn.Module):
    """Le réseau d'un encodeur : entrées [lot, lignes, valeurs] -> jetons [lot, jetons, valeurs]."""

    def __init__(self, net: nn.Module, run: Callable[[nn.Module, Tensor], Tensor]) -> None:
        super().__init__()
        self.net = net
        self.run = run

    def forward(self, inputs: Tensor) -> Tensor:
        return self.run(self.net, inputs)


@dataclass(frozen=True)
class Parts:
    """Un encodeur en deux temps : calcul fixe, puis réseau."""

    front: Callable[[Sound], Inputs]
    body: nn.Module


def prepare(samples: npt.NDArray[np.floating[Any]], spec: DatasetSpec) -> Sound:
    """Sons [exemples, échantillons] à la durée du jeu, crête ramenée à 1."""
    total = round(spec.seconds * spec.mel.rate)
    sound = np.zeros((len(samples), total), dtype=np.float32)
    cut = samples[:, :total]
    sound[:, : cut.shape[1]] = cut
    peak = np.abs(sound).max(axis=1, keepdims=True)
    out: Sound = (sound / np.maximum(peak, 1e-4)).astype(np.float32)
    return out


def _libraries() -> tuple[Any, Any]:
    try:
        import torchaudio
        import transformers
    except ImportError as error:
        raise FeatureError("encodeurs du banc absents : uv sync --extra banc") from error
    return transformers, torchaudio


def _dac(rate: int) -> Parts:
    hub, audio = _libraries()
    net = hub.DacModel.from_pretrained("descript/dac_44khz", cache_dir=WEIGHTS).encoder

    def front(sound: Sound) -> Inputs:
        wave = audio.functional.resample(torch.from_numpy(sound), rate, 44100)
        out: Inputs = wave.unsqueeze(1).numpy()  # une ligne : la forme d'onde à 44,1 kHz
        return out

    def run(net: nn.Module, wave: Tensor) -> Tensor:
        latent: Tensor = net(wave)
        return latent.transpose(1, 2)

    return Parts(front, Body(net, run))


def _clap(rate: int) -> Parts:
    hub, _ = _libraries()
    name = "laion/larger_clap_general"
    extractor = hub.ClapFeatureExtractor.from_pretrained(name, cache_dir=WEIGHTS)
    if rate and extractor.sampling_rate != rate:
        raise FeatureError(f"CLAP lit du {extractor.sampling_rate} Hz, le jeu est à {rate} Hz")
    # Le modèle entier, puis sa moitié audio : chargée seule (`ClapAudioModel`), elle ne
    # retrouve pas ses poids dans le fichier et reste tirée au hasard, sans erreur.
    net = hub.ClapModel.from_pretrained(name, cache_dir=WEIGHTS).audio_model

    def front(sound: Sound) -> Inputs:
        mel = extractor(list(sound), sampling_rate=rate, return_tensors="pt")["input_features"]
        if mel.shape[1] != 1:
            raise FeatureError(f"mel de CLAP de forme inattendue : {tuple(mel.shape)}")
        out: Inputs = mel[:, 0].numpy()  # [lot, trames, bandes]
        return out

    def run(net: nn.Module, mel: Tensor) -> Tensor:
        hidden: Tensor = net(input_features=mel.unsqueeze(1)).last_hidden_state
        return hidden.flatten(2).transpose(1, 2)

    return Parts(front, Body(net, run))


def _ast_bands(rate: int) -> Parts:
    hub, audio = _libraries()
    name = "MIT/ast-finetuned-audioset-10-10-0.4593"
    extractor = hub.ASTFeatureExtractor.from_pretrained(name, cache_dir=WEIGHTS)
    net = hub.ASTModel.from_pretrained(name, cache_dir=WEIGHTS)
    # AST attend 10,24 s : on ne garde que les places des pavés de la première seconde.
    columns = (AST_FRAMES - 16) // 10 + 1
    place = net.embeddings.position_embeddings.data
    grid = place[:, 2:].reshape(1, *AST_GRID, -1)[:, :, :columns].flatten(1, 2)
    net.embeddings.position_embeddings = torch.nn.Parameter(torch.cat([place[:, :2], grid], 1))

    def front(sound: Sound) -> Inputs:
        low = audio.functional.resample(torch.from_numpy(sound), rate, extractor.sampling_rate)
        mel = extractor(
            list(low.numpy()), sampling_rate=extractor.sampling_rate, return_tensors="pt"
        )["input_values"][:, :AST_FRAMES].numpy()
        # Ligne de bandes, après le mel : 16 bandes x 3 fenêtres à 48 kHz, de 0 à 1.
        extra = np.zeros((len(sound), 1, mel.shape[2]), dtype=np.float32)
        for row, one in enumerate(sound):
            levels = band_features(from_attack(one.astype(np.float64)), rate, LONG)
            extra[row, 0, : levels.size] = 1.0 - levels.ravel() / FLOOR
        out: Inputs = np.concatenate([mel, extra], axis=1).astype(np.float32)
        return out

    def run(net: nn.Module, lines: Tensor) -> Tensor:
        hidden: Tensor = net(input_values=lines[:, :AST_FRAMES]).last_hidden_state[:, 2:]
        # Jeton de bandes : la ligne de bandes en tête d'un vecteur nul de la largeur d'AST.
        extra = nn.functional.pad(lines[:, AST_FRAMES:], (0, hidden.shape[2] - lines.shape[2]))
        return torch.cat([hidden, extra], dim=1)

    return Parts(front, Body(net, run))


ENCODERS: dict[str, Callable[[int], Parts]] = {
    "dac": _dac,
    "clap": _clap,
    "ast-bandes": _ast_bands,
}


def load_parts(name: str, rate: int) -> Parts:
    """Les deux temps d'un encodeur ; `rate` nul : le réseau seul servira."""
    if name not in ENCODERS:
        raise FeatureError(f"encodeur inconnu : {name} (connus : {', '.join(ENCODERS)})")
    return ENCODERS[name](rate)


def load_encoder(name: str, device: str, rate: int) -> Encoder:
    """L'encodeur gelé, d'un seul tenant : son -> jetons."""
    parts = load_parts(name, rate)
    body = parts.body.to(device).eval()

    @torch.no_grad()
    def encode(sound: Sound) -> Tokens:
        tokens = body(torch.from_numpy(parts.front(sound)).to(device))
        out: Tokens = tokens.cpu().numpy().astype(np.float16)
        return out

    return encode


def token_shape(body: nn.Module, inputs: npt.NDArray[Any]) -> tuple[int, int]:
    """Jetons et valeurs par jeton que `body` rend pour ces entrées."""
    with torch.no_grad():
        tokens = body(torch.from_numpy(inputs[:1]).float())
    return int(tokens.shape[1]), int(tokens.shape[2])


def read_card(folder: Path) -> FeatureCard:
    try:
        return FeatureCard.model_validate_json((folder / CARD_FILE).read_text(encoding="utf-8"))
    except (OSError, ValidationError) as error:
        raise FeatureError(f"pas de traits dans {folder}") from error


def _lot(folder: Path, shard: int) -> Path:
    return folder / f"lot-{shard:05d}.npy"


def extract(
    dataset: Path,
    folder: Path,
    name: str,
    *,
    encoder: Encoder | Callable[[Sound], Inputs] | None = None,
    device: str = "cpu",
    batch: int = 50,
    inputs: bool = False,
    on_shard: Callable[[int], None] | None = None,
) -> FeatureCard:
    """Écrit les traits de chaque lot du jeu ; un lot déjà écrit est gardé.

    Avec `inputs`, ce sont les entrées du réseau (`Parts.front`) qui sont gardées,
    sur 16 bits, pour l'affinage.
    """
    spec = read_spec(dataset)
    if spec is None or not spec.audio:
        raise FeatureError(f"{dataset} : il faut un jeu d'exemples écrit avec le son (--son)")
    folder.mkdir(parents=True, exist_ok=True)
    known = read_card(folder) if (folder / CARD_FILE).exists() else None
    stage = INPUT_STAGE if inputs else TOKEN_STAGE
    if known is not None and (
        known.encoder != name or known.dataset != spec or known.stage != stage
    ):
        raise FeatureError(f"{folder} tient les traits d'un autre jeu ou d'un autre encodeur")
    encode: Callable[[Sound], npt.NDArray[Any]]
    if encoder is not None:
        encode = encoder
    elif inputs:
        encode = load_parts(name, spec.mel.rate).front
    else:
        encode = load_encoder(name, device, spec.mel.rate)
    shape: tuple[int, int] | None = (known.tokens, known.dim) if known else None
    for shard in range(spec.shards):
        if _lot(folder, shard).exists():
            continue
        audio = load_shard(dataset, shard).audio
        if audio is None:
            raise FeatureError(f"lot {shard} de {dataset} sans son")
        sound = prepare(audio.astype(np.float32) / 32767.0, spec)
        tokens = np.concatenate(
            [encode(sound[first : first + batch]) for first in range(0, len(sound), batch)]
        ).astype(np.float16)
        if shape is not None and tokens.shape[1:] != shape:
            raise FeatureError(f"lot {shard} : traits de forme {tokens.shape[1:]}, attendu {shape}")
        shape = (tokens.shape[1], tokens.shape[2])
        partial = folder / f"lot-{shard:05d}.partiel.npy"
        np.save(partial, tokens)
        os.replace(partial, _lot(folder, shard))
        if on_shard is not None:
            on_shard(shard)
    if shape is None:
        raise FeatureError(f"{dataset} : aucun lot")
    card = FeatureCard(
        encoder=name,
        tokens=shape[0],
        dim=shape[1],
        dataset=spec,
        dataset_folder=str(dataset),
        stage=stage,
    )
    (folder / CARD_FILE).write_text(card.model_dump_json(indent=2) + "\n", encoding="utf-8")
    return card


def load_features(folder: Path, shards: Sequence[int]) -> Tokens:
    """Les traits des lots `shards`, dans un seul tableau."""
    card = read_card(folder)
    sizes = [card.dataset.span(shard)[1] - card.dataset.span(shard)[0] for shard in shards]
    out = np.empty((sum(sizes), card.tokens, card.dim), dtype=np.float16)
    first = 0
    for shard, size in zip(shards, sizes, strict=True):
        try:
            out[first : first + size] = np.load(_lot(folder, shard))
        except (OSError, ValueError) as error:
            raise FeatureError(f"traits illisibles : {_lot(folder, shard)}") from error
        first += size
    return out
