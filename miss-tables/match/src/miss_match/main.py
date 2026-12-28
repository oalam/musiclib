"""Commande `miss-match`."""

from __future__ import annotations

import argparse
import json
import sys
import time
from collections.abc import Sequence
from pathlib import Path

from miss_match import __version__
from miss_match.bands import LONG, SHORT
from miss_match.dataset import (
    DATASETS,
    SHARD,
    DatasetError,
    ShardReport,
    generate,
    make_spec,
    read_spec,
)
from miss_match.draw import DrawError, Tier, draw_patch, make_sampler, playable
from miss_match.engine import (
    EngineVersionError,
    RenderError,
    engine_version,
    load_param_table,
    miss_tables_root,
    render_note,
)
from miss_match.evaluate import EvaluateError, SoundStats, evaluate_sound, match_reference
from miss_match.features import ENCODERS, FeatureError, extract
from miss_match.gap import GapError, measure_files, read_mono
from miss_match.mel import MelError
from miss_match.model import ModelError
from miss_match.targets import TargetError
from miss_match.train import (
    MODELS,
    EpochLog,
    TrainConfig,
    TrainError,
    load_model,
    pick_device,
    train,
)

FEATURES = Path("/Volumes/xtreme/miss-match/traits")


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
    dataset = commands.add_parser(
        "dataset", help="écrit ou complète un jeu d'exemples, hors du dépôt"
    )
    dataset.add_argument("--palier", choices=[tier.value for tier in Tier], default=Tier.B.value)
    dataset.add_argument("--nombre", type=int, default=100_000)
    dataset.add_argument("--graine", type=int, default=1)
    dataset.add_argument("--fils", type=int, default=8, help="processus de rendu (8)")
    dataset.add_argument("--lot", type=int, default=SHARD, help="exemples par lot (1000)")
    dataset.add_argument("--os", type=int, choices=[1, 2, 4], default=2, dest="oversampling")
    dataset.add_argument("--son", action="store_true", help="garde aussi le son, en plus du mel")
    dataset.add_argument(
        "--dossier", type=Path, help=f"dossier du jeu ({DATASETS}/<palier>-g<graine> par défaut)"
    )
    fit = commands.add_parser("train", help="entraîne un modèle sur un jeu d'exemples")
    fit.add_argument("jeu", type=Path, help="dossier du jeu d'exemples")
    fit.add_argument("--nom", required=True, help=f"nom du modèle, écrit dans {MODELS}/<nom>")
    fit.add_argument("--epoques", type=int, default=20)
    fit.add_argument("--lots", type=int, help="premiers lots pris pour l'entraînement (tous)")
    fit.add_argument("--a-part", type=int, default=2, help="derniers lots tenus à part (2)")
    fit.add_argument("--paquet", type=int, default=256, help="exemples par pas (256)")
    fit.add_argument("--dossier", type=Path, help="dossier du modèle, à la place de --nom")
    fit.add_argument("--traits", type=Path, help="dossier de traits lu à la place du mel")
    fit.add_argument(
        "--depart", type=Path, help="affinage : modèle gelé dont le lecteur sert de départ"
    )
    fit.add_argument(
        "--pas-encodeur", type=float, default=3e-5, help="affinage : pas de l'encodeur (3e-5)"
    )
    traits = commands.add_parser(
        "features", help="traits d'un encodeur pré-entraîné gelé, pour un jeu écrit avec --son"
    )
    traits.add_argument("jeu", type=Path, help="dossier du jeu d'exemples")
    traits.add_argument("--encodeur", choices=list(ENCODERS), required=True)
    traits.add_argument("--dossier", type=Path, help=f"dossier des traits ({FEATURES}/<jeu>-<e>)")
    traits.add_argument(
        "--entrees",
        action="store_true",
        help="garde les entrées du réseau, pour l'affinage (<jeu>-<e>-entrees)",
    )
    judge = commands.add_parser("evaluate", help="écart au son d'un modèle, exemples tenus à part")
    judge.add_argument("modele", type=Path, help="dossier ou nom du modèle")
    judge.add_argument("--nombre", type=int, default=500)
    judge.add_argument(
        "--jeu", type=Path, help="autre jeu : ses derniers lots servent d'exemples tenus à part"
    )
    judge.add_argument("--court", action="store_true", help="son bref : fenêtres de 0 à 70 ms")
    guess = commands.add_parser("predict", help="patch tiré d'un son par le modèle seul")
    guess.add_argument("modele", type=Path, help="dossier ou nom du modèle")
    guess.add_argument("reference", type=Path)
    guess.add_argument("sortie", type=Path, help="patch à écrire ; le rendu est écrit à côté")
    guess.add_argument("--note", type=int, default=33)
    guess.add_argument("--tenue", type=float, default=0.2, help="durée tenue, en secondes")
    guess.add_argument("--court", action="store_true", help="son bref : fenêtres de 0 à 70 ms")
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


def _dataset(args: argparse.Namespace) -> None:
    tier = Tier(args.palier)
    folder: Path = args.dossier or DATASETS / f"{tier.value}-g{args.graine}"
    sampler = make_sampler(load_param_table(), miss_tables_root() / "patches", args.graine)
    spec = make_spec(
        sampler,
        tier,
        args.graine,
        args.nombre,
        shard=args.lot,
        oversampling=args.oversampling,
        audio=args.son,
    )
    print(
        f"{folder} : {spec.count} exemples du palier {tier.value} en {spec.shards} lots, "
        f"mel {spec.mel.bands} x {spec.frames}, moteur {spec.engine}, x{spec.oversampling}"
    )
    seen = 0
    tenth = max(1, spec.shards // 10)

    def progress(report: ShardReport) -> None:
        nonlocal seen
        seen += 1
        if seen % tenth == 0:
            print(f"  {seen} lots écrits", flush=True)

    report = generate(spec, folder, workers=args.fils, on_shard=progress)
    settled = read_spec(folder)
    if settled is not None and settled.replayed:
        print(f"jeu commencé sous le moteur {', '.join(settled.replayed)} : rejeu identique")
    size = sum(path.stat().st_size for path in folder.iterdir() if path.is_file())
    print(
        f"{report.written} exemples écrits en {report.seconds:.1f} s, "
        f"{report.rejected} tirages muets retirés ; "
        f"le jeu tient {report.examples} exemples, {size / 1e6:.1f} Mo"
    )
    if report.written and report.seconds > 0.0:
        print(f"cadence : {report.written / report.seconds:.0f} exemples par seconde")


def _model_folder(given: Path) -> Path:
    return given if given.is_dir() else MODELS / given


def _train(args: argparse.Namespace) -> None:
    folder: Path = args.dossier or MODELS / args.nom
    config = TrainConfig(
        epochs=args.epoques,
        batch=args.paquet,
        val_shards=args.a_part,
        train_shards=args.lots,
        features=str(args.traits) if args.traits else None,
        encoder_lr=args.pas_encodeur,
        start=str(_model_folder(args.depart)) if args.depart else None,
    )

    def progress(log: EpochLog) -> None:
        print(
            f"  époque {log.epoch:3d} : perte {log.loss:.4f}, "
            f"à part : valeurs {log.val_units:.4f}, "
            f"classes {100.0 * log.val_classes:.1f} %, {log.seconds:.1f} s",
            flush=True,
        )

    card = train(args.jeu, folder, config, load_param_table(), on_epoch=progress)
    print(
        f"{folder} : {card.weights} poids, {card.examples} exemples, {config.epochs} époques "
        f"en {card.seconds:.0f} s sur {card.device}, moteur {card.engine}"
    )


def _features(args: argparse.Namespace) -> None:
    tail = "-entrees" if args.entrees else ""
    folder: Path = args.dossier or FEATURES / f"{args.jeu.name}-{args.encodeur}{tail}"
    started = time.perf_counter()

    def progress(shard: int) -> None:
        if (shard + 1) % 10 == 0:
            print(f"  {shard + 1} lots, {time.perf_counter() - started:.0f} s", flush=True)

    card = extract(
        args.jeu,
        folder,
        args.encodeur,
        device=pick_device(),
        inputs=args.entrees,
        on_shard=progress,
    )
    unit = "lignes" if args.entrees else "jetons"
    print(
        f"{folder} : {card.dataset.count} exemples, {card.tokens} {unit} de {card.dim} valeurs "
        f"({card.encoder}), {time.perf_counter() - started:.0f} s"
    )


def _print_stats(label: str, stats: SoundStats) -> None:
    print(
        f"{label} : bandes {stats.bands_db.median:.2f} dB "
        f"({stats.bands_db.q1:.2f} à {stats.bands_db.q3:.2f}), "
        f"multi-échelle {stats.spectral_db.median:.2f} dB "
        f"({stats.spectral_db.q1:.2f} à {stats.spectral_db.q3:.2f}), "
        f"enveloppe {stats.envelope.median:.3f} ; {stats.count} mesurés, {stats.silent} muets"
    )


def _evaluate(args: argparse.Namespace) -> None:
    model, card = load_model(_model_folder(args.modele))
    report = evaluate_sound(
        model,
        card,
        load_param_table(),
        args.jeu or Path(card.dataset_folder),
        args.nombre,
        windows=SHORT if args.court else LONG,
    )
    print("médiane (quartiles) sur les exemples tenus à part")
    _print_stats("modèle", report.model)
    _print_stats("hasard", report.chance)


def _predict(args: argparse.Namespace) -> None:
    model, card = load_model(_model_folder(args.modele))
    if card.engine != engine_version():
        print(
            f"attention : modèle fait pour miss-tables {card.engine}, "
            f"le moteur est en {engine_version()}"
        )
    report = match_reference(
        model,
        card,
        load_param_table(),
        args.reference,
        args.sortie,
        args.note,
        args.tenue,
        windows=SHORT if args.court else LONG,
    )
    print(f"{args.sortie} écrit, rendu dans {args.sortie.with_suffix('.wav')}")
    print(f"écart par bandes       : {report.bands_db:.2f} dB")
    print(f"écart multi-échelle    : {report.spectral_db:.2f} dB")
    print(f"enveloppe (1 = même)   : {report.envelope:.3f}")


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
        elif args.command == "dataset":
            _dataset(args)
        elif args.command == "train":
            _train(args)
        elif args.command == "features":
            _features(args)
        elif args.command == "evaluate":
            _evaluate(args)
        elif args.command == "predict":
            _predict(args)
    except (
        EngineVersionError,
        RenderError,
        GapError,
        DrawError,
        DatasetError,
        MelError,
        TargetError,
        TrainError,
        ModelError,
        EvaluateError,
        FeatureError,
    ) as error:
        print(f"miss-match : {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
