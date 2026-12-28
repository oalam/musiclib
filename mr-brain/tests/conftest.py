from __future__ import annotations

import pytest

from mr_brain.config import Config, load_config
from mr_brain.project import Project, load_project


@pytest.fixture(scope="session")
def cfg() -> Config:
    """Config du dépôt, pads en MPC au lancement : les tests du moteur partent du kit
    (le dépôt lance en KEYS depuis la v0.85.0, `test_config.py` le vérifie)."""
    config = load_config()
    return config.model_copy(update={"play": config.play.model_copy(update={"mode": "MPC"})})


@pytest.fixture(scope="session")
def project() -> Project:
    return load_project()
