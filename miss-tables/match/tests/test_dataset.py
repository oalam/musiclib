"""Jeu d'exemples sans le moteur : le rendu est remplacé par un sinus écrit sur disque."""

from __future__ import annotations

import json
from collections.abc import Sequence
from pathlib import Path

import numpy as np
import pytest
import soundfile as sf

from miss_match.dataset import (
    DatasetError,
    DatasetSpec,
    generate,
    load_shard,
    make_spec,
    read_spec,
    shard_done,
)
from miss_match.dataset import draw_example as example
from miss_match.draw import Sampler, Tier, make_sampler
from miss_match.engine import NoteJob
from miss_match.params import ParamTable


class FakeRender:
    """Écrit un sinus à la hauteur de la note ; muet quand la note est un multiple de `mute`."""

    def __init__(self, mute: int = 0) -> None:
        self.mute = mute
        self.calls = 0
        self.notes = 0

    def __call__(self, jobs: Sequence[NoteJob], oversampling: int) -> None:
        self.calls += 1
        for job in jobs:
            self.notes += 1
            n = round((job.duration + job.tail) * 48000)
            hz = 440.0 * 2.0 ** ((job.note - 69) / 12.0)
            x = 0.5 * np.sin(2.0 * np.pi * hz * np.arange(n) / 48000.0)
            if self.mute and job.note % self.mute == 0:
                x = np.zeros(n)
            sf.write(str(job.wav), np.stack([x, x], axis=1), 48000, subtype="PCM_16")


@pytest.fixture
def sampler(table: ParamTable, patches: Path) -> Sampler:
    return make_sampler(table, patches, 0)


def spec_of(sampler: Sampler, count: int = 25, shard: int = 10, **more: object) -> DatasetSpec:
    return make_spec(sampler, Tier.B, 3, count, engine="9.9.9", shard=shard, **more)  # type: ignore[arg-type]


def test_un_exemple_ne_depend_que_de_son_rang(sampler: Sampler) -> None:
    spec = spec_of(sampler)
    seventh = example(sampler, spec, 7)
    for index in range(5):
        example(sampler, spec, index)
    assert example(sampler, spec, 7) == seventh
    assert example(sampler, spec, 7, attempt=1) != seventh
    assert example(sampler, spec, 8).patch != seventh.patch


def test_le_jeu_s_ecrit_et_se_relit(sampler: Sampler, tmp_path: Path) -> None:
    spec = spec_of(sampler)
    report = generate(spec, tmp_path, sampler=sampler, render_batch=FakeRender())
    assert (report.examples, report.written, report.rejected) == (25, 25, 0)
    assert read_spec(tmp_path) == spec
    assert spec.shards == 3
    last = load_shard(tmp_path, 2)
    assert list(last.index) == [20, 21, 22, 23, 24]
    assert last.mel.shape == (5, 128, 141)
    assert last.audio is None
    assert int(last.mel[:, :, 0].max()) > 100  # le sinus s'y voit
    assert last.patches[0] == example(sampler, spec, 20)
    assert [int(n) for n in last.note] == [p.note for p in last.patches]
    assert not list(tmp_path.glob("*.partiel.npz"))


def test_les_muets_sont_retires(sampler: Sampler, tmp_path: Path) -> None:
    spec = spec_of(sampler, count=40, shard=40)
    fake = FakeRender(mute=3)
    report = generate(spec, tmp_path, sampler=sampler, render_batch=fake)
    shard = load_shard(tmp_path, 0)
    assert report.rejected > 0
    assert report.rejected == fake.notes - 40
    assert all(int(note) % 3 != 0 for note in shard.note)
    assert int(shard.attempt.max()) >= 1
    for slot in (0, 17, 39):
        assert shard.patches[slot] == example(sampler, spec, slot, int(shard.attempt[slot]))


def test_un_rang_toujours_muet_arrete_le_jeu(sampler: Sampler, tmp_path: Path) -> None:
    with pytest.raises(DatasetError, match="muet après 8 tirages"):
        generate(spec_of(sampler, count=3), tmp_path, sampler=sampler, render_batch=FakeRender(1))
    assert not shard_done(spec_of(sampler, count=3), tmp_path, 0)


def test_memes_exemples_quelle_que_soit_la_taille_des_lots(
    sampler: Sampler, tmp_path: Path
) -> None:
    a, b = tmp_path / "a", tmp_path / "b"
    by_ten, by_seven = spec_of(sampler, shard=10), spec_of(sampler, shard=7)
    generate(by_ten, a, sampler=sampler, render_batch=FakeRender(mute=3))
    generate(by_seven, b, sampler=sampler, render_batch=FakeRender(mute=3))
    left = np.concatenate([load_shard(a, k).mel for k in range(by_ten.shards)])
    right = np.concatenate([load_shard(b, k).mel for k in range(by_seven.shards)])
    assert np.array_equal(left, right)
    patches_a = [p for k in range(by_ten.shards) for p in load_shard(a, k).patches]
    patches_b = [p for k in range(by_seven.shards) for p in load_shard(b, k).patches]
    assert patches_a == patches_b


def test_reprise_et_agrandissement(sampler: Sampler, tmp_path: Path) -> None:
    fake = FakeRender()
    generate(spec_of(sampler, count=15), tmp_path, sampler=sampler, render_batch=fake)
    first = load_shard(tmp_path, 0).mel
    grown = generate(spec_of(sampler, count=25), tmp_path, sampler=sampler, render_batch=fake)
    assert grown.written == 15  # le lot 1 passe de 5 à 10 exemples, le lot 2 en reçoit 5
    assert np.array_equal(load_shard(tmp_path, 0).mel, first)
    assert len(load_shard(tmp_path, 1).index) == 10
    again = generate(spec_of(sampler, count=25), tmp_path, sampler=sampler, render_batch=fake)
    assert again.written == 0
    assert read_spec(tmp_path) == spec_of(sampler, count=25)


def test_un_jeu_fait_autrement_n_est_pas_complete(
    sampler: Sampler, table: ParamTable, patches: Path, tmp_path: Path
) -> None:
    fake = FakeRender()
    generate(spec_of(sampler), tmp_path, sampler=sampler, render_batch=fake)
    with pytest.raises(DatasetError, match="ne le réduit pas"):
        generate(spec_of(sampler, count=10), tmp_path, sampler=sampler, render_batch=fake)
    with pytest.raises(DatasetError, match="oversampling"):
        generate(spec_of(sampler, oversampling=1), tmp_path, sampler=sampler, render_batch=fake)
    # Un autre moteur avec autre chose de changé : pas de rejeu, refus.
    other = make_spec(sampler, Tier.B, 3, 25, engine="9.9.10", shard=10, oversampling=1)
    with pytest.raises(DatasetError, match="engine"):
        generate(other, tmp_path, sampler=sampler, render_batch=fake)
    # Un patch de plus dans la bibliothèque : le tirage ne rend plus les mêmes exemples.
    more = {"name": "z", "params": {"op1.ratio": 3}}
    (patches / "bass" / "z.json").write_text(json.dumps(more), encoding="utf-8")
    changed = make_sampler(table, patches, 0)
    with pytest.raises(DatasetError, match="library"):
        generate(spec_of(changed), tmp_path, sampler=changed, render_batch=fake)
    with pytest.raises(DatasetError, match="bibliothèque patches/ modifiée"):
        generate(spec_of(sampler, count=30), tmp_path, sampler=changed, render_batch=fake)


def test_le_son_est_garde_sur_demande(sampler: Sampler, tmp_path: Path) -> None:
    spec = spec_of(sampler, count=4, audio=True)
    generate(spec, tmp_path, sampler=sampler, render_batch=FakeRender())
    shard = load_shard(tmp_path, 0)
    assert shard.audio is not None
    assert shard.audio.shape == (4, 72000)  # 1,5 s à 48 kHz
    assert 16000 < int(np.abs(shard.audio).max()) <= 16384  # le sinus à 0,5


def test_lot_illisible(tmp_path: Path) -> None:
    with pytest.raises(DatasetError):
        load_shard(tmp_path, 0)
    (tmp_path / "jeu.json").write_text("{", encoding="utf-8")
    with pytest.raises(DatasetError):
        read_spec(tmp_path)


def test_un_autre_moteur_passe_par_rejeu(sampler: Sampler, tmp_path: Path) -> None:
    """15.C : même son sous un autre moteur, le jeu s'agrandit et garde l'ancienne version."""
    generate(spec_of(sampler, count=20), tmp_path, sampler=sampler, render_batch=FakeRender())
    newer = make_spec(sampler, Tier.B, 3, 30, engine="9.9.10", shard=10)
    report = generate(newer, tmp_path, sampler=sampler, render_batch=FakeRender())
    assert report.written == 10
    settled = read_spec(tmp_path)
    assert settled is not None
    assert (settled.engine, settled.replayed, settled.count) == ("9.9.10", ["9.9.9"], 30)
    # Relancée, la commande ne rejoue plus rien et garde l'historique.
    again = generate(newer, tmp_path, sampler=sampler, render_batch=FakeRender())
    assert again.written == 0
    kept = read_spec(tmp_path)
    assert kept is not None and kept.replayed == ["9.9.9"]


def test_un_autre_moteur_au_son_different_est_refuse(sampler: Sampler, tmp_path: Path) -> None:
    generate(spec_of(sampler, count=20), tmp_path, sampler=sampler, render_batch=FakeRender())
    newer = make_spec(sampler, Tier.B, 3, 30, engine="9.9.10", shard=10)
    with pytest.raises(DatasetError, match="ne sont plus les mêmes"):
        generate(newer, tmp_path, sampler=sampler, render_batch=FakeRender(mute=1))
    known = read_spec(tmp_path)
    assert known is not None and (known.engine, known.count) == ("9.9.9", 20)
