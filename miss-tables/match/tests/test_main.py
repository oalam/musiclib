from __future__ import annotations

import pytest

from miss_match import __version__
from miss_match.engine import engine_version
from miss_match.main import main


def test_version(capsys: pytest.CaptureFixture[str]) -> None:
    assert main(["version"]) == 0
    out = capsys.readouterr().out.splitlines()
    assert out == [f"miss-match {__version__}", f"miss-tables {engine_version()}"]


def test_sans_commande() -> None:
    with pytest.raises(SystemExit):
        main([])
