from __future__ import annotations

from pathlib import Path

import numpy as np
import pytest
import soundfile as sf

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


def test_gap(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    t = np.arange(24000) / 48000
    sf.write(str(tmp_path / "a.wav"), np.sin(2 * np.pi * 440 * t) * np.exp(-8 * t), 48000)
    assert main(["gap", str(tmp_path / "a.wav"), str(tmp_path / "a.wav"), "--court"]) == 0
    assert "0.00 dB" in capsys.readouterr().out


def test_gap_fichier_absent(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    assert main(["gap", str(tmp_path / "a.wav"), str(tmp_path / "b.wav")]) == 1
    assert "son illisible" in capsys.readouterr().err


def test_outil_absent(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch, capsys: pytest.CaptureFixture[str]
) -> None:
    monkeypatch.setenv("MISS_TABLES_RENDER", str(tmp_path / "absent"))
    assert main(["params"]) == 1
    assert main(["draw", str(tmp_path / "t")]) == 1
    assert "outil absent" in capsys.readouterr().err
