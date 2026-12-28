from __future__ import annotations

from pathlib import Path

import pytest

from mr_brain.config import Config, ConfigError, load_config


def test_default_config_loads(cfg: Config) -> None:
    assert [lay.group for lay in cfg.layouts[:7]] == list("BCDEFGH")
    assert all(lay.group is None and lay.mode is None for lay in cfg.layouts[7:])
    assert cfg.midi.auto_channel == 16
    assert (cfg.mpc_pad(1).label, cfg.mpc_pad(1).track, cfg.mpc_pad(1).note) == ("BD", 1, 60)
    assert [p.track for p in cfg.mpc] == [1, 2, 3, 5, 8, 4, 7, 6, 9, 10, 11, 12, 13, 14, 15, 16]
    assert {p.note for p in cfg.mpc} == {60}
    same = [(1, 2, 9), (3, 6), (4, 7, 8), (11, 12, 13, 14)]  # pads apparentés : même couleur
    assert all(len({cfg.mpc_pad(n).color for n in group}) == 1 for group in same)
    assert cfg.mpc_pad(16).label == "AUTO"  # track 16 = AUTO CHANNEL : la track active


def test_mpc_table_validated(tmp_path: Path, cfg: Config) -> None:
    import yaml

    for change, match in (({"pad": 2}, "16 pads"), ({"track": 17}, "mpc")):
        raw = cfg.model_dump()
        raw["mpc"][0].update(change)
        bad = tmp_path / "bad.yaml"
        bad.write_text(yaml.safe_dump(raw))
        with pytest.raises(ConfigError, match=match):
            load_config(bad)


def test_invalid_scale_rejected(tmp_path: Path, cfg: Config) -> None:
    raw = cfg.model_dump()
    raw["layouts"][1]["intervals"] = [2, 0]
    bad = tmp_path / "bad.yaml"
    import yaml

    bad.write_text(yaml.safe_dump(raw))
    with pytest.raises(ConfigError, match="intervalles"):
        load_config(bad)


def test_missing_file() -> None:
    with pytest.raises(ConfigError):
        load_config(Path("/nonexistent.yaml"))


def test_arp_motifs_validated(tmp_path: Path, cfg: Config) -> None:
    import yaml

    assert cfg.arp.motif_names[0] == "OFF" and cfg.arp.motifs["GALO"] == "X.xx" * 4
    good = {"order": "up", "octaves": 1, "gate": 50, "division": "1/16", "motif": "GALO"}
    assert cfg.arp.presets["RUSH"].division == "1/32"
    for change, match in (
        ({"motifs": {"GALO": "X.xx" * 5}}, "16 attendus"),
        ({"motifs": {"GALOP": "X.xx" * 4}}, "4 caractères"),
        ({"motifs": {"OFF": "X.xx" * 4}}, "réservé"),
        ({"motif": "RIEN"}, "absent"),
        ({"progression": "2514"}, "absente"),
        ({"progressions": {"1800": [1, 8]}}, "de 1 à 7"),
        ({"progressions": {"LONGUE": [1, 4]}}, "4 caractères"),
        ({"presets": {"P": {**good, "progression": "2514"}}}, "absents"),
        ({"presets": {"TROPLONG": dict(good)}}, "4 caractères"),
        ({"presets": {"P": {**good, "motif": "RIEN"}}}, "absents"),
        ({"presets": {"P": {**good, "division": "1/5"}}}, "inconnue"),
        ({"presets": {"U03": dict(good)}}, "réservés"),
        ({"presets": {f"P{n}": dict(good) for n in range(17)}}, "16 au plus"),
    ):
        raw = cfg.model_dump()
        raw["arp"].update(change)
        bad = tmp_path / "bad.yaml"
        bad.write_text(yaml.safe_dump(raw))
        with pytest.raises(ConfigError, match=match):
            load_config(bad)


def test_encoder_accel_validated(tmp_path: Path, cfg: Config) -> None:
    import yaml

    assert cfg.encoders.accel is not None and cfg.encoders.accel.raw_per_step == 4
    for change, match in (
        ({"slow": 2000}, "fast doit dépasser slow"),
        ({"raw_per_step": 20}, "au plus encoders.raw_per_step"),
    ):
        raw = cfg.model_dump()
        raw["encoders"]["accel"].update(change)
        bad = tmp_path / "bad.yaml"
        bad.write_text(yaml.safe_dump(raw))
        with pytest.raises(ConfigError, match=match):
            load_config(bad)


def test_synth_channels_default_to_the_parts_of_miss_tables(cfg: Config) -> None:
    assert cfg.synth.channels == (13, 14)


@pytest.mark.parametrize("channels", [[13, 13], [0, 14], [13, 17]])
def test_synth_channels_are_two_distinct_midi_channels(cfg: Config, channels: list[int]) -> None:
    raw = cfg.model_dump()
    raw["synth"] = {"channels": channels}
    with pytest.raises(ValueError, match=r"synth\.channels"):
        Config.model_validate(raw)


def test_track_label_names_a_track_of_the_dt2() -> None:
    from mr_brain.config import track_label

    assert [track_label(t) for t in (3, 13, 16)] == ["T03", "T13", "T16"]


def test_the_repository_starts_in_keys() -> None:
    """`play.mode` : KEYS au lancement, à la demande de l'utilisateur (2026-12-28)."""
    from mr_brain.config import load_config
    from mr_brain.engine import Engine

    assert Engine(load_config()).mode_name == "KEYS"
