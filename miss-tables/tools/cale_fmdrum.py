"""Cale un patch FM DRUM sur un sample de reference (ARBITRAGES.md, « Etat de la 13.E »).

Tire des jeux de reglages de la machine, rend chacun par miss-tables-render,
mesure l'ecart au sample (energie par 16 bandes de 300 Hz a 20 kHz, sur
3 fenetres de temps depuis l'attaque), puis affine les meilleurs par mutations.
Ecrit le patch le plus proche. La machine ne lit pas de sample : la reference
est une cible de spectre et de chute, pas un son recopie.

Usage : cale_fmdrum.py <reference.wav> <sortie.json> [--court] [--tirage 500]
                       [--tours 14] [--bruit 127] [--graine 909] [--render chemin]
  --court   son bref (charley ferme, clap) : fenetres de 0-12, 12-30, 30-70 ms et
            amp.release de 0,1 s ; sinon 0-40, 40-100, 100-180 ms et 0,6 s
  --bruit   plafond de NLEV, de 0 a 127

Le calage porte sur la premiere note de la phrase de l'outil de rendu (note 33).
A lancer avec un Python qui a numpy et soundfile (music/scripts/.venv)."""
from __future__ import annotations

import argparse
import json
import random
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from itertools import count
from pathlib import Path

import numpy as np
import soundfile as sf

BANDS = np.geomspace(300.0, 20000.0, 17)  # 16 bandes en progression geometrique
FLOOR = -50.0   # plancher des energies, en dB
QUIET = -40.0   # sous ce niveau dans la reference, une bande pese 0,3
NOTE = 0.185    # duree lue dans le rendu : une croche de la phrase a 160 BPM
KEPT = 6        # jeux gardes d'un tour a l'autre
KIDS = 14       # mutations par jeu garde
LONG = [(0.0, 0.04), (0.04, 0.1), (0.1, 0.18)]
SHORT = [(0.0, 0.012), (0.012, 0.03), (0.03, 0.07)]

# Reglages libres, en valeurs d'ecran : (min, max). SDEP reste a 0 (pas de descente de hauteur).
RANGES: dict[str, tuple[float, float]] = {
    "pitch": (7, 40), "algo": (1, 7), "opc": (0, 127), "opab": (0, 127), "fdbk": (0, 100), "fold": (0, 40),
    "ratioa": (0.5, 12.0), "ratiob": (0.5, 12.0), "moda": (0, 127), "modb": (0, 127),
    "deca": (10, 126), "decb": (10, 126), "enda": (0, 127), "endb": (0, 127),
    "hold": (0, 40), "dec": (15, 100), "body": (0, 120), "nhld": (0, 40), "ndec": (15, 100), "nlev": (0, 127),
    "base": (40, 110), "wdth": (8, 70), "gran": (0, 40), "tran": (0, 127), "tlev": (0, 90),
}
CONTINUOUS = ("ratioa", "ratiob")
Settings = dict[str, float]


class CalageError(Exception):
    """Reference illisible ou rendu impossible."""


def features(x: np.ndarray, rate: int, windows: list[tuple[float, float]]) -> np.ndarray:
    """Energie en dB par fenetre et par bande, rapportee a l'energie de la premiere fenetre."""
    x = x[int(np.argmax(np.abs(x) > 0.02 * np.abs(x).max())):]  # depuis l'attaque
    rows = []
    for start, end in windows:
        n, first = int(round((end - start) * rate)), int(round(start * rate))
        seg = x[first:first + n]
        seg = np.pad(seg, (0, n - len(seg))) * np.hanning(n)
        power = np.abs(np.fft.rfft(seg, 8192)) ** 2
        freq = np.fft.rfftfreq(8192, 1.0 / rate)
        rows.append([power[(freq >= lo) & (freq < hi)].sum() for lo, hi in zip(BANDS[:-1], BANDS[1:])])
    energy = np.array(rows)
    return np.maximum(10.0 * np.log10(energy / energy[0].sum() + 1e-12), FLOOR)


def to_patch(g: Settings, name: str, release: float) -> dict[str, object]:
    """Le patch d'un jeu de reglages : les cases valent de 0 a 1."""
    params: dict[str, object] = {
        "op1.level": 0.0, "op2.level": 0.0, "op3.level": 0.0, "op4.level": 0.0,
        "amp.attack": 0.0, "amp.decay": 0.3, "amp.sustain": 1.0, "amp.release": release, "amp.level": 1.0,
        "source.model": "FM DRUM", "source.level": 1.0, "source.pitch": int(g["pitch"]), "source.sdep": 0.0,
        "source.algo": round((int(g["algo"]) - 1) / 6.0, 4),
    }
    for key, value in g.items():
        if key in CONTINUOUS:
            params["source." + key] = round((value - 0.25) / 15.75, 4)  # RATIO : de 0.25 a 16.00
        elif key not in ("pitch", "algo"):
            params["source." + key] = round(value / 127.0, 4)
    return {"name": name, "params": params}


def draw(rng: random.Random, ranges: dict[str, tuple[float, float]]) -> Settings:
    return {k: round(rng.uniform(lo, hi), 2) if k in CONTINUOUS else float(rng.randint(int(lo), int(hi)))
            for k, (lo, hi) in ranges.items()}


def mutate(rng: random.Random, g: Settings, amount: float, ranges: dict[str, tuple[float, float]]) -> Settings:
    """Deplace 1 a 4 reglages d'une fraction `amount` de leur plage."""
    child = dict(g)
    for key in rng.sample(list(ranges), rng.randint(1, 4)):
        lo, hi = ranges[key]
        if key == "algo":
            child[key] = float(rng.randint(1, 7))
            continue
        moved = min(hi, max(lo, g[key] + rng.gauss(0.0, amount * (hi - lo))))
        child[key] = round(moved, 2) if key in CONTINUOUS else float(round(moved))
    return child


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("reference", type=Path)
    parser.add_argument("sortie", type=Path)
    parser.add_argument("--court", action="store_true")
    parser.add_argument("--tirage", type=int, default=500)
    parser.add_argument("--tours", type=int, default=14)
    parser.add_argument("--bruit", type=int, default=127)
    parser.add_argument("--graine", type=int, default=909)
    parser.add_argument("--render", type=Path, default=Path.home() / ".cache/miss-tables/build/miss-tables-render")
    args = parser.parse_args()
    if not args.render.exists():
        raise CalageError(f"outil absent : {args.render} (cmake --build --preset default --target miss-tables-render)")

    windows = SHORT if args.court else LONG
    release = 0.1 if args.court else 0.6
    ranges = dict(RANGES)
    ranges["nlev"] = (0, min(127, max(0, args.bruit)))
    try:
        ref, rate = sf.read(str(args.reference), always_2d=True)
    except (OSError, RuntimeError) as e:
        raise CalageError(f"reference illisible : {args.reference}") from e
    target = features(ref.mean(axis=1), rate, windows)
    weight = np.where(target > QUIET, 1.0, 0.3)
    rank = count()

    with tempfile.TemporaryDirectory() as tmp:
        def gap(patch_file: Path) -> float:
            """Ecart moyen pondere, en dB, entre le rendu du patch et la reference."""
            wav = Path(tmp) / f"{next(rank)}.wav"
            subprocess.run([str(args.render), str(patch_file), str(wav), "--os", "2"], capture_output=True, check=False)
            if not wav.exists():
                return 99.0
            y, rendered = sf.read(str(wav), always_2d=True)
            wav.unlink()
            y = y.mean(axis=1)[:int(NOTE * rendered)]
            if np.abs(y).max() < 1e-4:
                return 99.0
            return float((np.abs(features(y, rendered, windows) - target) * weight).sum() / weight.sum())

        def score(g: Settings) -> tuple[float, Settings]:
            patch_file = Path(tmp) / f"{next(rank)}.json"
            patch_file.write_text(json.dumps(to_patch(g, "x", release)))
            return gap(patch_file), g

        rng = random.Random(args.graine)
        with ThreadPoolExecutor(8) as pool:
            best = sorted(pool.map(score, [draw(rng, ranges) for _ in range(args.tirage)]), key=lambda r: r[0])[:KEPT]
            print(f"tirage de {args.tirage} : ecart {best[0][0]:.2f} dB")
            for turn in range(args.tours):
                amount = 0.15 * 0.82 ** turn
                kids = [mutate(rng, g, amount, ranges) for _, g in best for _ in range(KIDS)]
                best = sorted(best + list(pool.map(score, kids)), key=lambda r: r[0])[:KEPT]
        print(f"apres {args.tours} tours : ecart {best[0][0]:.2f} dB")
        if args.sortie.exists():
            print(f"patch en place avant calage : ecart {gap(args.sortie):.2f} dB")

    args.sortie.write_text(json.dumps(to_patch(best[0][1], args.sortie.stem, release), indent=2, ensure_ascii=False) + "\n")
    print(f"ecrit : {args.sortie}")
    print(" ".join(f"{k}={v:g}" for k, v in best[0][1].items()))


if __name__ == "__main__":
    main()
