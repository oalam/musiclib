from __future__ import annotations

import os
import shutil
import signal
import subprocess
from pathlib import Path

import pytest

from mr_brain import main as cli
from mr_brain.boot import EXIT_ERROR, EXIT_NO_HARDWARE
from mr_brain.hid_mk2 import Mk2NotFoundError, Mk2OpenError
from mr_brain.midi_io import MidiError, MidiPortNotFoundError

STOPPED_SH = Path(__file__).resolve().parents[1] / "deploy" / "stopped.sh"


def _play_raising(monkeypatch: pytest.MonkeyPatch, exc: Exception) -> int:
    def cmd_play(
        dry_run: bool,
        project_path: Path | None,
        raw_per_step: int | None,
        show_speed: bool,
        **_: object,
    ) -> int:
        raise exc

    monkeypatch.setattr(cli, "cmd_play", cmd_play)
    return cli.main(["play"])


@pytest.mark.parametrize(
    "exc", [Mk2NotFoundError("pas de MK2"), MidiPortNotFoundError("pas de DT2")]
)
def test_missing_hardware_has_its_own_exit_code(
    monkeypatch: pytest.MonkeyPatch, exc: Exception
) -> None:
    assert _play_raising(monkeypatch, exc) == EXIT_NO_HARDWARE


@pytest.mark.parametrize("exc", [Mk2OpenError("tenue"), MidiError("backend")])
def test_other_errors_keep_the_error_code(monkeypatch: pytest.MonkeyPatch, exc: Exception) -> None:
    assert _play_raising(monkeypatch, exc) == EXIT_ERROR


def _stopped(tmp_path: Path, result: str, code: str, status: str) -> str | None:
    """Lance une copie de deploy/stopped.sh ; rend le contenu de state/fails."""
    deploy = tmp_path / "deploy"
    deploy.mkdir(exist_ok=True)
    shutil.copy(STOPPED_SH, deploy / "stopped.sh")
    env = {**os.environ, "SERVICE_RESULT": result, "EXIT_CODE": code, "EXIT_STATUS": status}
    subprocess.run(["sh", str(deploy / "stopped.sh")], env=env, check=True)
    fails = tmp_path / "state" / "fails"
    return fails.read_text().strip() if fails.exists() else None


def test_stopped_counts_code_failures(tmp_path: Path) -> None:
    assert _stopped(tmp_path, "exit-code", "exited", str(EXIT_ERROR)) == "1"
    assert _stopped(tmp_path, "signal", "killed", "SEGV") == "2"


def test_stopped_ignores_success_and_missing_hardware(tmp_path: Path) -> None:
    assert _stopped(tmp_path, "success", "exited", "0") is None
    assert _stopped(tmp_path, "exit-code", "exited", str(EXIT_NO_HARDWARE)) is None


@pytest.mark.parametrize("sig", [signal.SIGINT, signal.SIGTERM])
def test_stop_signal_sets_a_flag_and_never_raises(sig: signal.Signals) -> None:
    """Ctrl-C et l'arrêt du service lèvent un drapeau : aucune exception ne peut tomber
    pendant la sauvegarde de la session."""
    previous = {s: signal.getsignal(s) for s in (signal.SIGINT, signal.SIGTERM)}
    stop = cli._Stop()
    try:
        stop.install()
        assert not stop.requested()
        os.kill(os.getpid(), sig)
        assert stop.requested()
    finally:
        for s, handler in previous.items():
            signal.signal(s, handler)


def test_play_passes_the_encoder_travel_to_try(monkeypatch: pytest.MonkeyPatch) -> None:
    seen: list[int | None] = []

    def cmd_play(
        dry_run: bool,
        project_path: Path | None,
        raw_per_step: int | None,
        show_speed: bool,
        **_: object,
    ) -> int:
        seen.append(raw_per_step)
        return 0

    monkeypatch.setattr(cli, "cmd_play", cmd_play)
    assert cli.main(["play", "--raw-per-step", "8"]) == 0
    assert cli.main(["play"]) == 0
    assert seen == [8, None]
    with pytest.raises(SystemExit):
        cli.main(["play", "--raw-per-step", "0"])


def test_play_passes_the_dt2_port_to_use(monkeypatch: pytest.MonkeyPatch) -> None:
    seen: list[object] = []

    def cmd_play(dry_run: bool, project_path: Path | None, **rest: object) -> int:
        seen.append(rest["port"])
        return 0

    monkeypatch.setattr(cli, "cmd_play", cmd_play)
    assert cli.main(["play", "--port", "Maschine Controller MK2"]) == 0
    assert cli.main(["play"]) == 0
    assert seen == ["Maschine Controller MK2", None]


def test_version_comes_from_the_repository(tmp_path: Path) -> None:
    pyproject = tmp_path / "pyproject.toml"
    pyproject.write_text('[project]\nversion = "9.8.7"\n', encoding="utf-8")
    assert cli._version(pyproject) == "9.8.7"
    assert cli._version(tmp_path / "absent.toml") != "9.8.7"  # repli sur le paquet installé


def test_trackz_runs_its_own_command(monkeypatch: pytest.MonkeyPatch) -> None:
    seen: list[bool] = []

    def cmd_trackz(show: bool) -> int:
        seen.append(show)
        return 0

    monkeypatch.setattr(cli, "cmd_trackz", cmd_trackz)
    assert cli.main(["trackz", "--show"]) == 0
    assert seen == [True]
