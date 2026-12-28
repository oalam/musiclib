"""Entraînement sans le moteur : petit jeu rendu par un sinus, petit modèle, sur le processeur."""

from __future__ import annotations

from pathlib import Path

import numpy as np
import pytest
from test_dataset import FakeRender

from miss_match.dataset import generate, make_spec
from miss_match.draw import Tier, make_sampler
from miss_match.params import ParamTable
from miss_match.targets import make_layout
from miss_match.train import (
    TrainConfig,
    TrainError,
    load_examples,
    load_model,
    predict,
    train,
)

SMALL = {"epochs": 2, "batch": 8, "dim": 16, "depth": 1, "heads": 2, "val_shards": 1}


@pytest.fixture
def dataset(table: ParamTable, patches: Path, tmp_path: Path) -> Path:
    sampler = make_sampler(table, patches, 0)
    spec = make_spec(sampler, Tier.A, 3, 30, engine="9.9.9", shard=10)
    folder = tmp_path / "jeu"
    generate(spec, folder, sampler=sampler, render_batch=FakeRender())
    return folder


def test_exemples_ranges_en_cibles(table: ParamTable, dataset: Path) -> None:
    layout = make_layout(table, Tier.A)
    examples = load_examples(dataset, [0, 1], layout, table)
    assert examples.mel.shape == (20, 128, 150)
    assert examples.units.shape == (20, len(layout.continuous))
    assert examples.classes.shape == (20, 1)


def test_entraine_ecrit_relit_predit(table: ParamTable, dataset: Path, tmp_path: Path) -> None:
    folder = tmp_path / "modele"
    card = train(dataset, folder, TrainConfig.model_validate(SMALL), table, device="cpu")
    assert (card.examples, len(card.logs), card.engine) == (20, 2, "9.9.9")
    model, read = load_model(folder, device="cpu")
    assert read == card
    lot = load_examples(dataset, [2], card.layout, table)
    names = [f"p{n}" for n in range(10)]
    first = predict(model, read, table, lot.mel, lot.note, lot.held, names)
    again = predict(model, read, table, lot.mel, lot.note, lot.held, names, batch=3)
    assert first == again
    assert first[0]["name"] == "p0" and first[0]["params"]["source.model"] == "FM DRUM"
    assert np.isfinite([log.loss for log in card.logs]).all()


def test_les_premiers_lots_seulement(table: ParamTable, dataset: Path, tmp_path: Path) -> None:
    config = TrainConfig.model_validate({**SMALL, "epochs": 1, "train_shards": 1})
    assert train(dataset, tmp_path / "m", config, table, device="cpu").examples == 10


def test_refus(table: ParamTable, dataset: Path, tmp_path: Path) -> None:
    with pytest.raises(TrainError):
        train(tmp_path / "vide", tmp_path / "m", TrainConfig(), table, device="cpu")
    config = TrainConfig.model_validate({**SMALL, "val_shards": 3})
    with pytest.raises(TrainError):
        train(dataset, tmp_path / "m", config, table, device="cpu")
    with pytest.raises(TrainError):
        load_model(tmp_path / "absent")


def test_reprise_apres_une_coupure(table: ParamTable, dataset: Path, tmp_path: Path) -> None:
    """Deux époques d'un trait, ou une époque, une coupure, puis la suite : mêmes poids."""
    config = TrainConfig.model_validate(SMALL)
    whole = train(dataset, tmp_path / "trait", config, table, device="cpu")

    class Cut(Exception):
        pass

    def stop(log: object) -> None:
        raise Cut

    folder = tmp_path / "coupe"
    with pytest.raises(Cut):
        train(dataset, folder, config, table, device="cpu", on_epoch=stop)
    assert (folder / "reprise.pt").exists()
    # Le modèle se lit déjà, à l'époque faite : de quoi le juger en cours de route.
    assert [log.epoch for log in load_model(folder, device="cpu")[1].logs] == [1]
    resumed = train(dataset, folder, config, table, device="cpu")
    assert not (folder / "reprise.pt").exists()
    assert [log.epoch for log in resumed.logs] == [1, 2]
    for a, b in zip(whole.logs, resumed.logs, strict=True):
        assert (a.loss, a.val_units) == pytest.approx((b.loss, b.val_units), rel=1e-5)
    other = TrainConfig.model_validate({**SMALL, "epochs": 3})
    with pytest.raises(Cut):
        train(dataset, folder, other, table, device="cpu", on_epoch=stop)
    with pytest.raises(TrainError):
        train(dataset, folder, config, table, device="cpu")
