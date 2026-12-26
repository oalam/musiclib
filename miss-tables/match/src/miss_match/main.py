"""Commande `miss-match`."""

from __future__ import annotations

import argparse
import json
import sys
from collections.abc import Sequence
from pathlib import Path

from miss_match import __version__
from miss_match.bands import LONG, SHORT
from miss_match.draw import DrawError, Tier, draw_patch, make_sampler, playable
from miss_match.engine import (
    EngineVersionError,
    RenderError,
    engine_version,
    load_param_table,
    miss_tables_root,
    render_note,
)
from miss_match.gap import GapError, measure_files, read_mono


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="miss-match",
        description="Un patch de miss-tables tiré d'un son de référence.",
    )
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("version", help="version de l'outil et du moteur de miss-tables")
    commands.add_parser("params", help="résumé de la table des réglages lue dans le moteur")
    gap = commands.add_parser("gap", help="écart d'un rendu à un son de référence")
    gap.add_argument("reference", type=Path)
    gap.add_argument("rendu", type=Path)
    gap.add_argument("--court", action="store_true", help="son bref : fenêtres de 0 à 70 ms")
    draw = commands.add_parser("draw", help="tire des patchs jouables dans un dossier")
    draw.add_argument("dossier", type=Path)
    draw.add_argument("--palier", choices=[tier.value for tier in Tier], default=Tier.B.value)
    draw.add_argument("--nombre", type=int, default=10)
    draw.add_argument("--graine", type=int, default=1)
    draw.add_argument(
        "--rendre", action="store_true", help="rend chaque patch et dit s'il s'entend"
    )
    return parser


def _version() -> None:
    engine = engine_version()
    print(f"miss-match {__version__}")
    print(f"miss-tables {engine}")


def _params() -> None:
    table = load_param_table()
    choices = sum(1 for info in table.params if not info.continuous)
    print(
        f"{len(table.params)} réglages : {len(table.params) - choices} continus, {choices} à choix"
    )
    for source in table.sources:
        kind = "machine" if source.machine else "modèle"
        print(f"source {source.name} ({kind}) : {len(source.cases)} cases")


def _gap(reference: Path, rendered: Path, short: bool) -> None:
    report = measure_files(reference, rendered, SHORT if short else LONG)
    print(f"écart par bandes       : {report.bands_db:.2f} dB")
    print(f"écart multi-échelle    : {report.spectral_db:.2f} dB")
    print(f"enveloppe (1 = même)   : {report.envelope:.3f}")


def _draw(folder: Path, tier: Tier, count: int, seed: int, render: bool) -> None:
    sampler = make_sampler(load_param_table(), miss_tables_root() / "patches", seed)
    folder.mkdir(parents=True, exist_ok=True)
    heard = 0
    for index in range(count):
        drawn = draw_patch(sampler, tier, index)
        path = folder / f"{drawn.patch['name']}.json"
        path.write_text(json.dumps(drawn.patch, indent=2, ensure_ascii=False) + "\n", "utf-8")
        line = f"{path.name} : note {drawn.note}, tenue {drawn.duration:g} s"
        if render:
            wav = path.with_suffix(".wav")
            render_note(
                path, wav, drawn.note, drawn.duration, velocity=drawn.velocity, tail=drawn.tail
            )
            ok = playable(read_mono(wav)[0])
            heard += ok
            line += ", s'entend" if ok else ", muet"
        print(line)
    if render:
        print(f"{heard} patchs sur {count} s'entendent")


def main(argv: Sequence[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        if args.command == "version":
            _version()
        elif args.command == "params":
            _params()
        elif args.command == "gap":
            _gap(args.reference, args.rendu, args.court)
        elif args.command == "draw":
            _draw(args.dossier, Tier(args.palier), args.nombre, args.graine, args.rendre)
    except (EngineVersionError, RenderError, GapError, DrawError) as error:
        print(f"miss-match : {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
