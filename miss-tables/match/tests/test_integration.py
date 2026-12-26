"""Essais avec le vrai `miss-tables-render` : sautés s'il n'est pas compilé."""

from __future__ import annotations

import json
from pathlib import Path

import numpy as np
import pytest

from miss_match.dataset import load_shard
from miss_match.draw import AMP_KEYS, FILTER_KEYS, OP_KEYS, Tier, draw_patch, make_sampler, playable
from miss_match.engine import (
    NoteJob,
    RenderError,
    load_param_table,
    miss_tables_root,
    render_note,
    render_notes,
)
from miss_match.gap import measure, read_mono
from miss_match.main import main

pytestmark = pytest.mark.integration


def test_la_table_du_moteur_porte_les_reglages_du_tirage(render: Path) -> None:
    table = load_param_table(render)
    for o in range(1, table.operators + 1):
        for key in (*OP_KEYS, "filter2", "proc1.type", "proc2.amount"):
            table.param(f"op{o}.{key}")
    for name in (*AMP_KEYS, "env1.attack", "filter.routing", "resonator.mix", "fx8.value"):
        table.param(name)
    for key in FILTER_KEYS:
        table.param(f"filter2.{key}")
    assert len(table.source("FM DRUM").cases) > 20
    assert table.cell_types == ["phase", "sync", "ring"]


@pytest.mark.parametrize("tier", list(Tier))
def test_les_patchs_tires_se_rendent_et_s_entendent(
    render: Path, tmp_path: Path, tier: Tier
) -> None:
    sampler = make_sampler(load_param_table(render), miss_tables_root() / "patches", seed=11)
    heard = 0
    for index in range(40):
        drawn = draw_patch(sampler, tier, index)
        patch, wav = tmp_path / "p.json", tmp_path / f"{index}.wav"
        patch.write_text(json.dumps(drawn.patch), encoding="utf-8")
        render_note(patch, wav, drawn.note, drawn.duration, tail=drawn.tail, render=render)
        samples, rate = read_mono(wav)
        assert rate == 48000
        assert len(samples) == pytest.approx((drawn.duration + drawn.tail) * rate, abs=64)
        heard += playable(samples)
    assert heard >= 32  # 80 % au moins : le reste est rejeté par le générateur (15.B)


def test_permuter_les_operateurs_ne_change_pas_le_son(render: Path, tmp_path: Path) -> None:
    """La prémisse de la forme canonique (V2), jugée au rendu sur une matrice sans réinjection."""
    perm = [2, 0, 3, 1]
    params = {
        "op1.ratio": 1,
        "op2.ratio": 2,
        "op2.table": "saw",
        "op3.ratio": 3.5,
        "op3.level": 0.6,
    }
    cells = [(2, 1, 0.5), (3, 2, 0.4), (4, 1, 0.3)]
    out = [0.8, 0.0, 0.3, 0.0]
    moved_params = {f"op{perm[int(k[2]) - 1] + 1}{k[3:]}": v for k, v in params.items()}
    moved_out = [0.0] * 4
    for o, level in enumerate(out):
        moved_out[perm[o]] = level
    sounds = []
    for name, p, c, levels in (
        ("a", params, cells, out),
        (
            "b",
            moved_params,
            [(perm[f - 1] + 1, perm[t - 1] + 1, d) for f, t, d in cells],
            moved_out,
        ),
    ):
        matrix = {"cells": [{"from": f, "to": t, "depth": d} for f, t, d in c], "out": levels}
        path = tmp_path / f"{name}.json"
        path.write_text(json.dumps({"name": name, "params": p, "matrices": [matrix]}), "utf-8")
        render_note(path, path.with_suffix(".wav"), 48, 0.3, render=render)
        sounds.append(read_mono(path.with_suffix(".wav")))
    (a, rate), (b, _) = sounds
    assert float(np.abs(a - b).max()) < 1e-3
    assert measure(a, rate, b, rate).bands_db < 0.01


def test_commandes_params_et_draw(
    render: Path, tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    assert main(["params"]) == 0
    assert "source FM DRUM (machine)" in capsys.readouterr().out
    assert main(["draw", str(tmp_path), "--palier", "a", "--nombre", "3", "--rendre"]) == 0
    assert len(list(tmp_path.glob("*.json"))) == 3 and len(list(tmp_path.glob("*.wav"))) == 3
    assert "patchs sur 3 s'entendent" in capsys.readouterr().out


@pytest.mark.parametrize("tier", list(Tier))
def test_le_lot_rend_les_memes_octets_que_la_note_seule(
    render: Path, tmp_path: Path, tier: Tier
) -> None:
    sampler = make_sampler(load_param_table(render), miss_tables_root() / "patches", seed=5)
    jobs = []
    for index in range(6):
        drawn = draw_patch(sampler, tier, index)
        patch = tmp_path / f"{index}.json"
        patch.write_text(json.dumps(drawn.patch), encoding="utf-8")
        jobs.append(
            NoteJob(
                patch=patch,
                wav=tmp_path / f"lot-{index}.wav",
                note=drawn.note,
                duration=drawn.duration,
            )
        )
        render_note(patch, tmp_path / f"seul-{index}.wav", drawn.note, drawn.duration)
    peaks = render_notes(jobs)
    assert len(peaks) == 6
    for index in range(6):
        alone = (tmp_path / f"seul-{index}.wav").read_bytes()
        assert (tmp_path / f"lot-{index}.wav").read_bytes() == alone


def test_un_patch_refuse_fait_echouer_le_lot(render: Path, tmp_path: Path) -> None:
    bad = tmp_path / "faux.json"
    bad.write_text("{", encoding="utf-8")
    with pytest.raises(RenderError):
        render_notes([NoteJob(patch=bad, wav=tmp_path / "x.wav", note=48, duration=0.2)])


def test_dataset_rejoue_a_l_identique_sur_plusieurs_fils(
    render: Path, tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    args = ["dataset", "--palier", "c", "--nombre", "60", "--graine", "4"]
    assert main([*args, "--lot", "20", "--fils", "3", "--dossier", str(tmp_path / "a")]) == 0
    assert main([*args, "--lot", "60", "--fils", "1", "--dossier", str(tmp_path / "b")]) == 0
    left = np.concatenate([load_shard(tmp_path / "a", k).mel for k in range(3)])
    right = load_shard(tmp_path / "b", 0)
    assert np.array_equal(left, right.mel)
    assert int(right.mel.max(axis=(1, 2)).min()) > 0  # aucun exemple muet
    capsys.readouterr()
    assert main([*args, "--lot", "20", "--fils", "3", "--dossier", str(tmp_path / "a")]) == 0
    assert "0 exemples écrits" in capsys.readouterr().out


def test_un_patch_decode_rejoue_le_meme_son(render: Path, tmp_path: Path) -> None:
    """15.C : cibles puis patch décodé donnent, au moteur, le son du patch tiré."""
    from miss_match.targets import decode, encode, make_layout

    table = load_param_table(render)
    layout = make_layout(table, Tier.A)
    assert (len(layout.continuous), layout.classes) == (31, [7, 2, 2])
    sampler = make_sampler(table, miss_tables_root() / "patches", 5)
    gaps = []
    for index in range(6):
        drawn = draw_patch(sampler, Tier.A, index)
        back = decode(layout, table, *encode(layout, table, drawn), "retour")
        sounds = []
        for name, patch in (("tire", drawn.patch), ("retour", back)):
            path = tmp_path / f"{name}-{index}.json"
            path.write_text(json.dumps(patch), encoding="utf-8")
            render_note(path, path.with_suffix(".wav"), drawn.note, drawn.duration, render=render)
            sounds.append(read_mono(path.with_suffix(".wav")))
        if playable(sounds[0][0]):
            gaps.append(measure(*sounds[0], *sounds[1]).bands_db)
    assert gaps and max(gaps) < 0.5
