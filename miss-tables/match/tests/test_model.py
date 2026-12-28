"""Forme des sorties du transformeur, et entrée indifférente au niveau."""

from __future__ import annotations

import pytest
import torch

from miss_match.model import MelTransformer, ModelError, ModelSpec, TokenTransformer, build_model


def spec_of(**more: int | str) -> ModelSpec:
    base = {"bands": 32, "frames": 25, "dim": 16, "depth": 1, "heads": 2, "continuous": 5}
    return ModelSpec.model_validate({**base, "step_db": 0.5, "classes": [7, 2], **more})


def test_formes_des_sorties() -> None:
    model = MelTransformer(spec_of()).eval()
    mel = torch.randint(0, 255, (3, 32, 25), dtype=torch.uint8)
    units, scores = model(mel, torch.tensor([30.0, 33.0, 40.0]), torch.tensor([0.1, 0.2, 0.3]))
    assert units.shape == (3, 5)
    assert float(units.detach().min()) >= 0.0 and float(units.detach().max()) <= 1.0
    assert [score.shape for score in scores] == [(3, 7), (3, 2)]


def test_le_niveau_ne_compte_pas() -> None:
    model = MelTransformer(spec_of()).eval()
    mel = torch.randint(120, 200, (2, 32, 25), dtype=torch.uint8)
    note, held = torch.tensor([33.0, 36.0]), torch.tensor([0.1, 0.2])
    quiet, _ = model(mel, note, held)
    loud, _ = model(mel + 24, note, held)  # 12 dB de plus
    assert torch.allclose(quiet, loud, atol=1e-5)


def test_bandes_non_decoupables() -> None:
    with pytest.raises(ModelError):
        MelTransformer(spec_of(bands=30))


def test_modele_sur_jetons() -> None:
    spec = spec_of(kind="jetons", tokens=5, feature_dim=12)
    model = build_model(spec).eval()
    assert isinstance(model, TokenTransformer)
    units, scores = model(torch.randn(3, 5, 12).half(), torch.tensor([33, 60, 72]), torch.rand(3))
    assert units.shape == (3, spec.continuous) and len(scores) == len(spec.classes)
    assert isinstance(build_model(spec_of()), MelTransformer)
    with pytest.raises(ModelError):
        build_model(spec_of(kind="jetons"))
    with pytest.raises(ModelError):
        build_model(spec_of(kind="inconnu"))
