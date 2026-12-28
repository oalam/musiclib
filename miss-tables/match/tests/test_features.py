"""Traits d'un encodeur gelé, sans encodeur réel : un faux rend 3 jetons de 8 valeurs."""

from __future__ import annotations

from pathlib import Path

import numpy as np
import pytest
import soundfile as sf
import torch
from test_dataset import FakeRender
from test_train import SMALL

from miss_match.dataset import generate, make_spec, read_spec
from miss_match.draw import Tier, make_sampler
from miss_match.evaluate import evaluate_sound, match_reference
from miss_match.features import (
    INPUT_STAGE,
    Body,
    Encoder,
    FeatureError,
    Inputs,
    Parts,
    Sound,
    Tokens,
    extract,
    load_features,
    prepare,
    read_card,
)
from miss_match.params import ParamTable
from miss_match.train import TrainConfig, TrainError, load_model, train


class FakeEncoder:
    def __init__(self) -> None:
        self.calls = 0

    def __call__(self, sound: Sound) -> Tokens:
        self.calls += 1
        assert np.abs(sound).max(axis=1) == pytest.approx(1.0, abs=1e-3)  # niveau retiré
        cuts = np.array_split(np.abs(sound), 3 * 8, axis=1)
        levels = np.stack([cut.mean(axis=1) for cut in cuts], axis=1)
        out: Tokens = levels.reshape(len(sound), 3, 8).astype(np.float16)
        return out


def fake_parts(name: str, rate: int) -> Parts:
    """Faux encodeur en deux temps : 4 lignes de 6 valeurs, un réseau d'une couche -> 4 x 8."""
    assert name == "faux"

    def front(sound: Sound) -> Inputs:
        cuts = np.array_split(np.abs(sound), 4 * 6, axis=1)
        levels = np.stack([cut.mean(axis=1) for cut in cuts], axis=1)
        out: Inputs = levels.reshape(len(sound), 4, 6).astype(np.float32)
        return out

    torch.manual_seed(5)
    return Parts(front, Body(torch.nn.Linear(6, 8), lambda net, lines: net(lines)))


def make(table: ParamTable, patches: Path, folder: Path, audio: bool) -> Path:
    sampler = make_sampler(table, patches, 0)
    spec = make_spec(sampler, Tier.A, 3, 30, engine="9.9.9", shard=10, audio=audio)
    generate(spec, folder, sampler=sampler, render_batch=FakeRender())
    return folder


@pytest.fixture
def dataset(table: ParamTable, patches: Path, tmp_path: Path) -> Path:
    return make(table, patches, tmp_path / "jeu", True)


def test_traits_ecrits_et_gardes(dataset: Path, tmp_path: Path) -> None:
    fake = FakeEncoder()
    card = extract(dataset, tmp_path / "traits", "faux", encoder=fake, batch=4)
    assert (card.encoder, card.tokens, card.dim) == ("faux", 3, 8)
    assert fake.calls == 9  # 3 lots de 10 par paquets de 4
    assert read_card(tmp_path / "traits") == card
    assert load_features(tmp_path / "traits", range(1, 3)).shape == (20, 3, 8)
    extract(dataset, tmp_path / "traits", "faux", encoder=fake, batch=4)
    assert fake.calls == 9  # rien n'est recalculé
    with pytest.raises(FeatureError):
        extract(dataset, tmp_path / "traits", "autre", encoder=fake)


def test_un_jeu_sans_son_est_refuse(table: ParamTable, patches: Path, tmp_path: Path) -> None:
    mute = make(table, patches, tmp_path / "muet", False)
    with pytest.raises(FeatureError):
        extract(mute, tmp_path / "traits", "faux", encoder=FakeEncoder())


def test_niveau_retire(dataset: Path) -> None:
    card_spec = read_spec(dataset)
    assert card_spec is not None
    quiet = np.full((1, 10), 0.01)
    sound = prepare(quiet, card_spec)
    assert sound.shape == (1, round(card_spec.seconds * card_spec.mel.rate))
    assert sound.max() == pytest.approx(1.0)


def test_entraine_et_juge_sur_les_traits(table: ParamTable, dataset: Path, tmp_path: Path) -> None:
    traits = tmp_path / "traits"
    extract(dataset, traits, "faux", encoder=FakeEncoder())
    config = TrainConfig.model_validate({**SMALL, "epochs": 1, "features": str(traits)})
    card = train(dataset, tmp_path / "modele", config, table, device="cpu")
    assert (card.spec.kind, card.spec.tokens, card.spec.feature_dim) == ("jetons", 3, 8)
    model, read = load_model(tmp_path / "modele", device="cpu")
    assert read == card
    fake = FakeRender()
    report = evaluate_sound(model, card, table, dataset, 6, render_batch=fake)
    assert (fake.notes, report.model.count) == (18, 6)

    def loader(name: str, device: str, rate: int) -> Encoder:
        assert (name, rate) == ("faux", 48000)
        return FakeEncoder()

    ref = tmp_path / "ref.wav"
    sf.write(ref, 0.3 * np.sin(np.arange(24000) * 0.05), 48000)
    out = tmp_path / "essai" / "tire.json"
    gap = match_reference(
        model, card, table, ref, out, 60, 0.2, render_batch=FakeRender(), encoder=loader
    )
    assert out.exists() and np.isfinite(gap.bands_db)


def test_des_traits_d_un_autre_jeu_sont_refuses(
    table: ParamTable, patches: Path, dataset: Path, tmp_path: Path
) -> None:
    extract(dataset, tmp_path / "traits", "faux", encoder=FakeEncoder())
    sampler = make_sampler(table, patches, 0)
    other = make_spec(sampler, Tier.A, 4, 30, engine="9.9.9", shard=10)
    generate(other, tmp_path / "autre", sampler=sampler, render_batch=FakeRender())
    config = TrainConfig.model_validate({**SMALL, "features": str(tmp_path / "traits")})
    with pytest.raises(TrainError):
        train(tmp_path / "autre", tmp_path / "modele", config, table, device="cpu")


def test_affinage_de_l_encodeur(table: ParamTable, dataset: Path, tmp_path: Path) -> None:
    front = fake_parts("faux", 48000).front
    entrees = tmp_path / "entrees"
    kept = extract(dataset, entrees, "faux", encoder=front, inputs=True)
    assert (kept.stage, kept.tokens, kept.dim) == (INPUT_STAGE, 4, 6)
    with pytest.raises(FeatureError):  # le même dossier ne tient pas aussi les jetons
        extract(dataset, entrees, "faux", encoder=front)

    # Départ : un lecteur entraîné sur les jetons de l'encodeur gelé.
    body = fake_parts("faux", 0).body

    def frozen(sound: Sound) -> Tokens:
        with torch.no_grad():
            out: Tokens = body(torch.from_numpy(front(sound))).numpy().astype(np.float16)
        return out

    extract(dataset, tmp_path / "jetons", "faux", encoder=frozen)
    gele = TrainConfig.model_validate({**SMALL, "epochs": 1, "features": str(tmp_path / "jetons")})
    train(dataset, tmp_path / "gele", gele, table, device="cpu")

    config = TrainConfig.model_validate(
        {**SMALL, "epochs": 1, "features": str(entrees), "start": str(tmp_path / "gele")}
    )
    card = train(dataset, tmp_path / "affine", config, table, device="cpu", parts=fake_parts)
    assert (card.spec.kind, card.spec.encoder) == ("affine", "faux")
    assert (card.spec.tokens, card.spec.feature_dim) == (4, 8)
    model, read = load_model(tmp_path / "affine", device="cpu", parts=fake_parts)
    assert read == card
    moved = model.state_dict()["body.net.weight"]
    assert not torch.equal(moved, fake_parts("faux", 0).body.state_dict()["net.weight"])
    fake = FakeRender()
    report = evaluate_sound(model, card, table, dataset, 6, render_batch=fake)
    assert (fake.notes, report.model.count) == (18, 6)
    ref = tmp_path / "ref.wav"
    sf.write(ref, 0.3 * np.sin(np.arange(24000) * 0.05), 48000)
    out = tmp_path / "essai" / "tire.json"
    gap = match_reference(
        model, card, table, ref, out, 60, 0.2, render_batch=FakeRender(), parts=fake_parts
    )
    assert out.exists() and np.isfinite(gap.bands_db)

    # Un modèle de départ d'une autre forme est refusé.
    bad = TrainConfig.model_validate({**config.model_dump(), "dim": 2 * config.dim})
    with pytest.raises(TrainError):
        train(dataset, tmp_path / "autre", bad, table, device="cpu", parts=fake_parts)
