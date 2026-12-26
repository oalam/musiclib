from __future__ import annotations

import numpy as np
import pytest

from miss_match.mel import MelError, MelSpec, decode, filterbank, log_mel


def test_aucune_bande_vide() -> None:
    for hop in (256, 512):
        bank = filterbank(MelSpec(hop=hop))
        assert bank.shape == (128, 2049)
        assert bool((bank.sum(axis=1) > 0.0).all())


def test_trames_par_palier() -> None:
    assert MelSpec(hop=512).frames(1.5) == 141  # 72 000 / 512 = 140,6
    assert MelSpec(hop=256).frames(0.8) == 150  # 38 400 / 256


def test_un_sinus_a_pleine_echelle_est_vers_0_db_dans_sa_bande() -> None:
    spec = MelSpec()
    t = np.arange(48000) / 48000.0
    mel = log_mel(np.sin(2.0 * np.pi * 1000.0 * t), spec, spec.frames(1.0))
    assert mel.shape == (128, 94)
    assert mel.dtype == np.uint8
    db = decode(mel, spec)[:, 40]
    edges = 700.0 * (10.0 ** (np.linspace(31.75, 3816.9, 130) / 2595.0) - 1.0)
    loudest = int(db.argmax())
    assert edges[loudest] < 1000.0 < edges[loudest + 2]
    assert -3.0 < float(db.max()) < 6.0
    assert float(db[0]) < -80.0  # rien dans le grave


def test_le_silence_est_au_plancher_et_un_son_court_est_complete() -> None:
    spec = MelSpec()
    assert int(log_mel(np.zeros(100), spec, 10).max()) == 0
    burst = log_mel(np.ones(600), spec, 10)
    assert int(burst[:, 0].max()) > 0
    assert int(burst[:, 5:].max()) == 0


def test_plage_hors_cadence() -> None:
    with pytest.raises(MelError):
        filterbank(MelSpec(fmax=30000.0))
    with pytest.raises(MelError):
        filterbank(MelSpec(fft=512, window=512))
