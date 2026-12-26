"""Commande `miss-match`."""

from __future__ import annotations

import argparse
import sys
from collections.abc import Sequence

from miss_match import __version__
from miss_match.engine import EngineVersionError, engine_version


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="miss-match",
        description="Un patch de miss-tables tiré d'un son de référence.",
    )
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("version", help="version de l'outil et du moteur de miss-tables")
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    if args.command == "version":
        try:
            engine = engine_version()
        except EngineVersionError as error:
            print(f"miss-match : {error}", file=sys.stderr)
            return 1
        print(f"miss-match {__version__}")
        print(f"miss-tables {engine}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
