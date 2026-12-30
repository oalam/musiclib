from __future__ import annotations

import pytest

from mr_brain.config import Config, load_config
from mr_brain.project import Project, load_project


@pytest.fixture(scope="session")
def cfg() -> Config:
    """Config du dépôt, pads en clavier au lancement (`MPC` retiré en 40.A)."""
    return load_config()


@pytest.fixture(scope="session")
def project() -> Project:
    return load_project()
