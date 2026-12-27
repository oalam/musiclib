"""Évaluation au son sans le moteur : le rendu est un sinus à la hauteur de la note."""

from __future__ import annotations

from pathlib import Path

import numpy as np
import pytest
import soundfile as sf
from test_dataset import FakeRender
from test_train import SMALL

from miss_match.dataset import generate, make_spec
from miss_match.draw import Tier, make_sampler
from miss_match.evaluate import EvaluateError, evaluate_sound, match_reference
from miss_match.params import ParamTable
from miss_match.train import TrainConfig, load_model, train


@pytest.fixture
def trained(table: ParamTable, patches: Path, tmp_path: Path) -> Path:
    sampler = make_sampler(table, patches, 0)
    spec = make_spec(sampler, Tier.A, 3, 30, engine="9.9.9", shard=10)
    generate(spec, tmp_path / "jeu", sampler=sampler, render_batch=FakeRender())
    config = TrainConfig.model_validate({**SMALL, "epochs": 1})
    train(tmp_path / "jeu", tmp_path / "modele", config, table, device="cpu")
    return tmp_path


def test_ecart_au_son(table: ParamTable, trained: Path) -> None:
    model, card = load_model(trained / "modele", device="cpu")
    fake = FakeRender()
    report = evaluate_sound(model, card, table, trained / "jeu", 6, render_batch=fake)
    assert fake.notes == 18  # vrai, prédit, hasard
    # Le faux rendu ne dépend que de la note : vrai et prédit sont le même son.
    assert (report.model.count, report.model.silent) == (6, 0)
    assert report.model.bands_db.median == pytest.approx(0.0, abs=1e-9)
    assert report.model.envelope.median == pytest.approx(1.0)


def test_patch_tire_d_un_fichier(table: ParamTable, trained: Path) -> None:
    model, card = load_model(trained / "modele", device="cpu")
    x = 0.5 * np.sin(2.0 * np.pi * 55.0 * np.arange(24000) / 48000.0)
    sf.write(str(trained / "ref.wav"), x, 48000, subtype="PCM_16")
    out = trained / "sortie" / "essai.json"
    report = match_reference(
        model, card, table, trained / "ref.wav", out, 33, 0.2, render_batch=FakeRender()
    )
    assert out.exists() and out.with_suffix(".wav").exists()
    assert report.bands_db >= 0.0
    sf.write(str(trained / "ref44.wav"), x, 44100, subtype="PCM_16")
    with pytest.raises(EvaluateError):
        match_reference(
            model, card, table, trained / "ref44.wav", out, 33, 0.2, render_batch=FakeRender()
        )


def test_exemples_tenus_a_part_d_un_jeu_agrandi(
    table: ParamTable, patches: Path, trained: Path
) -> None:
    """Le jeu agrandi après l'entraînement : ses derniers lots n'ont pas été vus."""
    model, card = load_model(trained / "modele", device="cpu")
    sampler = make_sampler(table, patches, 0)
    bigger = make_spec(sampler, Tier.A, 3, 50, engine="9.9.9", shard=10)
    generate(bigger, trained / "jeu", sampler=sampler, render_batch=FakeRender())
    report = evaluate_sound(model, card, table, trained / "jeu", 6, render_batch=FakeRender())
    assert report.model.count == 6
    other = make_spec(sampler, Tier.A, 4, 30, engine="9.9.9", shard=10)
    generate(other, trained / "autre", sampler=sampler, render_batch=FakeRender())
    with pytest.raises(EvaluateError):
        evaluate_sound(model, card, table, trained / "autre", 6, render_batch=FakeRender())
