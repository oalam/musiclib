"""Tri de tables/tiers/akwf : sous-dossiers par famille, doublons et surplus ecartes.
Usage : akwf_tri.py <dossier akwf> <dossier des ecartes> [--apply]"""
from __future__ import annotations
import re, shutil, sys, wave
from collections import defaultdict
from pathlib import Path
import numpy as np

H = 64          # harmoniques compares
DUP = 0.9995    # cosinus au-dela duquel deux spectres sont le meme timbre
CAP = 64        # tables gardees par dossier (64 x 0,27 s = 17 s de parcours)
DIVERS = 4      # dossiers pour les fichiers sans nom de famille

def spectrum(path: Path) -> np.ndarray | None:
    try:
        with wave.open(str(path)) as w:
            n, width, ch = w.getnframes(), w.getsampwidth(), w.getnchannels()
            raw = w.readframes(n)
    except (wave.Error, EOFError):
        return None
    if width != 2 or n < 16:
        return None
    x = np.frombuffer(raw, dtype="<i2").astype(np.float64).reshape(-1, ch)[:, 0]
    mag = np.abs(np.fft.rfft(x - x.mean()))[1:H + 1]
    mag = np.pad(mag, (0, H - len(mag)))
    total = np.linalg.norm(mag)
    return None if total < 1e-6 else mag / total

def family(name: str) -> str:
    stem = re.sub(r"[-_]?\d+$", "", Path(name).stem)
    if stem == "":
        return "divers"
    if re.fullmatch(r"(sin|saw|squ|tri)(\dbit)?", Path(name).stem):
        return "bits"
    return stem

def farthest(vectors: np.ndarray, keep: int) -> list[int]:
    """Echantillon le plus varie : chaque choix est le plus loin de ceux deja pris."""
    chosen = [0]
    dist = 1.0 - vectors @ vectors[0]
    while len(chosen) < min(keep, len(vectors)):
        nxt = int(np.argmax(dist))
        chosen.append(nxt)
        dist = np.minimum(dist, 1.0 - vectors @ vectors[nxt])
    return sorted(chosen)

def main() -> None:
    src, out, apply = Path(sys.argv[1]), Path(sys.argv[2]), "--apply" in sys.argv
    files = sorted(p for p in src.iterdir() if p.suffix == ".wav")
    groups: dict[str, list[tuple[Path, np.ndarray]]] = defaultdict(list)
    reasons: dict[str, int] = defaultdict(int)
    drop: list[Path] = []
    seen: list[np.ndarray] = []
    for p in files:
        s = spectrum(p)
        if s is None:
            drop.append(p); reasons["illisible ou muet"] += 1; continue
        if seen and float(np.max(np.stack(seen) @ s)) > DUP:
            drop.append(p); reasons["doublon de timbre"] += 1; continue
        seen.append(s)
        groups[family(p.name)].append((p, s))
    moves: list[tuple[Path, Path]] = []
    for fam, items in sorted(groups.items()):
        vec = np.stack([s for _, s in items])
        cap = CAP * DIVERS if fam == "divers" else CAP
        kept = farthest(vec, cap)
        for i, (p, _) in enumerate(items):
            if i not in kept:
                drop.append(p); reasons["surplus de sa famille"] += 1
        chosen = [items[i] for i in kept]
        if fam == "divers":  # du plus sombre au plus brillant, en dossiers egaux
            chosen.sort(key=lambda it: float(it[1] @ np.arange(1, H + 1)))
            size = -(-len(chosen) // DIVERS)
            for k, (p, _) in enumerate(chosen):
                moves.append((p, src / f"divers-{k // size + 1}" / p.name))
        else:
            moves += [(p, src / fam / p.name) for p, _ in chosen]
    folders = defaultdict(int)
    for _, to in moves:
        folders[to.parent.name] += 1
    print(f"{len(files)} fichiers ; gardes {len(moves)} dans {len(folders)} dossiers ; ecartes {len(drop)}")
    print("ecartes :", dict(reasons))
    print("dossiers :", ", ".join(f"{k} {v}" for k, v in sorted(folders.items())))
    if not apply:
        return
    out.mkdir(parents=True, exist_ok=True)
    for p in drop:
        shutil.move(str(p), str(out / p.name))
    for p, to in moves:
        to.parent.mkdir(exist_ok=True)
        shutil.move(str(p), str(to))

main()
