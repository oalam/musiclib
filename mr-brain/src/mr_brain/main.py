"""CLI mr-brain : `spike` (slice 0, HID), `play` (slices 1-5, pads → DT2), `clock` (slice 2),
`trackz` (slice 28, MK2 → port MIDI virtuel pour miss-track)."""

from __future__ import annotations

import argparse
import signal
import sys
import time
import tomllib
from importlib import metadata
from pathlib import Path
from typing import TYPE_CHECKING

from mr_brain import display, remote, render
from mr_brain.boot import EXIT_ERROR, EXIT_NO_HARDWARE
from mr_brain.clock import ClockTracker
from mr_brain.config import ConfigError, track_label
from mr_brain.hid_mk2 import (
    BUTTON_LEDS,
    BUTTONS,
    ENCODER_RANGE,
    GROUPS,
    LED_MAX,
    N_ENCODERS,
    N_PADS,
    REPORT_PADS,
    TRANSPORT_LEDS,
    ButtonEvent,
    EncoderEvent,
    InputDecoder,
    LedState,
    Mk2Device,
    Mk2Error,
    Mk2NotFoundError,
    PadEvent,
    enumerate_mk2,
    pad_label,
)
from mr_brain.internal_clock import ClockError
from mr_brain.midi_io import MidiError, MidiPortNotFoundError
from mr_brain.project import ProjectError
from mr_brain.sim import SimError
from mr_brain.surface import Mk2Surface, Surface
from mr_brain.synth_screens import SynthScreens

if TYPE_CHECKING:
    from mr_brain.midi_io import MidiIn
    from mr_brain.sim import SimSurface

RAINBOW: list[tuple[int, int, int]] = [
    (255, 0, 0), (255, 128, 0), (255, 255, 0), (0, 255, 0),
    (0, 255, 255), (0, 0, 255), (128, 0, 255), (255, 0, 255),
]  # fmt: skip
OFF = (0, 0, 0)
SPLASH_SWEEP_NS = 600_000_000  # écran d'accueil : durée du balayage, puis image fixe
FRAME_NS = 50_000_000  # écrans redessinés au plus toutes les 50 ms, envoyés s'ils changent
SCREEN_REPEAT_NS = 1_000_000_000  # une image inchangée est redite à la MK2 chaque seconde


def cmd_list() -> int:
    infos = enumerate_mk2()
    if not infos:
        print("aucune MK2 en HID")
        return 1
    for info in infos:
        print(
            f"{info.get('product_string')} · interface {info.get('interface_number')} · "
            f"usage_page 0x{info.get('usage_page', 0):04x} · path {info.get('path')!r}"
        )
    return 0


PYPROJECT = Path(__file__).resolve().parents[2] / "pyproject.toml"


def _version(pyproject: Path = PYPROJECT) -> str:
    """Version affichée à l'accueil : celle du dépôt (l'installation éditable garde
    la version du jour de l'installation), à défaut celle du paquet installé."""
    try:
        return str(tomllib.loads(pyproject.read_text(encoding="utf-8"))["project"]["version"])
    except (OSError, tomllib.TOMLDecodeError, KeyError):
        pass
    try:
        return metadata.version("mr-brain")
    except metadata.PackageNotFoundError:
        return ""


def _show(dev: Mk2Device, screen: int, image: object) -> None:
    from PIL import Image

    assert isinstance(image, Image.Image)
    for report in display.frame_reports(screen, display.image_to_frame(image)):
        dev.write(report)


def _led_chase(dev: Mk2Device, step_s: float) -> None:
    """Allume chaque LED une à une, dans l'ordre des tables : vérifie leur position."""
    for name in [*BUTTON_LEDS, *TRANSPORT_LEDS]:
        dev.send_leds(LedState(LedState.off().pads, LedState.off().groups, {name: LED_MAX}))
        time.sleep(step_s)
    for g in range(len(GROUPS)):
        leds = LedState.off()
        leds.groups[g] = RAINBOW[g]
        dev.send_leds(leds)
        time.sleep(step_s)
    for p in range(N_PADS):
        leds = LedState.off()
        leds.pads[p] = RAINBOW[p % len(RAINBOW)]
        dev.send_leds(leds)
        time.sleep(step_s)


def cmd_spike(chase: bool, raw: bool, step_s: float) -> int:
    dev = Mk2Device.open()
    decoder = InputDecoder()
    leds = LedState.off()
    seen_buttons: set[str] = set()
    seen_pads: set[int] = set()
    seen_encoders: set[int] = set()
    held: set[int] = set()
    log: list[str] = ["spike slice 0", "touchez tout ; Ctrl-C = bilan"]
    last_raw_pads = b""
    screen_dirty = True
    last_draw = 0.0
    try:
        _show(dev, 0, display.mire(0))
        _show(dev, 1, display.mire(1))
        if chase:
            _led_chase(dev, step_s)
        dev.send_leds(leds)
        print("prêt : appuyez sur chaque bouton, pad et encodeur. Ctrl-C pour le bilan.")
        while True:
            report = dev.read(timeout_ms=10)
            if report and raw and (report[0] != REPORT_PADS or report != last_raw_pads):
                print("raw", report.hex(" "))
                if report[0] == REPORT_PADS:
                    last_raw_pads = report
            changed_leds = False
            for ev in decoder.feed(report):
                if isinstance(ev, ButtonEvent):
                    seen_buttons.add(ev.name)
                    leds.buttons[ev.name] = LED_MAX if ev.pressed else 0
                    if ev.name.startswith("GROUP_"):
                        g = GROUPS.index(ev.name[-1])
                        leds.groups[g] = RAINBOW[g] if ev.pressed else (0, 0, 0)
                    msg = f"{ev.name} {'on' if ev.pressed else 'off'}"
                    changed_leds = True
                elif isinstance(ev, EncoderEvent):
                    seen_encoders.add(ev.index)
                    who = "MAITRE" if ev.index == 0 else f"ENC{ev.index}"
                    msg = f"{who} {ev.delta:+d} ({ev.raw})"
                else:
                    assert isinstance(ev, PadEvent)
                    level = min(255, ev.pressure // 16)
                    leds.pads[ev.index] = (level, level // 2, 255 - level) if ev.pressed else OFF
                    changed_leds = True
                    if ev.pressed and ev.index in held:
                        continue  # pression qui varie : LED seulement, pas de log
                    (held.add if ev.pressed else held.discard)(ev.index)
                    seen_pads.add(ev.index)
                    msg = (
                        f"pad idx {ev.index} (label {pad_label(ev.index)}) "
                        f"{'on ' + str(ev.pressure) if ev.pressed else 'off'}"
                    )
                    changed_leds = True
                print(msg)
                log.append(msg)
                screen_dirty = True
            if changed_leds:
                dev.send_leds(leds)
            now = time.monotonic()
            if screen_dirty and now - last_draw > 0.05:
                _show(dev, 1, display.text_image(log))
                screen_dirty, last_draw = False, now
    except KeyboardInterrupt:
        pass
    finally:
        try:
            dev.send_leds(LedState.off())
            for s in range(display.N_DISPLAYS):
                _show(dev, s, display.new_image())
        finally:
            dev.close()

    print("\n--- bilan ---")
    print(f"boutons vus  {len(seen_buttons)}/{len(BUTTONS)}")
    print("  jamais vus :", ", ".join(b for b in BUTTONS if b not in seen_buttons) or "-")
    print(f"pads vus     {len(seen_pads)}/{N_PADS}")
    print("  jamais vus :", ", ".join(str(p) for p in range(N_PADS) if p not in seen_pads) or "-")
    print(f"encodeurs vus {len(seen_encoders)}/{N_ENCODERS + 1} (0 = maître)")
    print(
        "  jamais vus :",
        ", ".join(str(e) for e in range(N_ENCODERS + 1) if e not in seen_encoders) or "-",
    )
    return 0


def _clock_line(clock: ClockTracker) -> str:
    bpm = f"{clock.bpm:5.1f}" if clock.bpm else "  -- "
    pos = clock.position()
    return f"{bpm} bpm  {'>' if clock.running else '[]'}  {pos or '-'}"


class _Stop:
    """Arrêt demandé par SIGINT (Ctrl-C) ou SIGTERM (arrêt du service) : un drapeau lu par
    la boucle de jeu, jamais d'exception. Une exception levée par le signal pouvait tomber
    pendant la sauvegarde de la session et la faire perdre (vu sur le Pi le 2026-11-11)."""

    def __init__(self) -> None:
        self._requested = False

    def __call__(self, signum: int, frame: object) -> None:
        self._requested = True

    def requested(self) -> bool:
        """À appeler, pas à lire en attribut : c'est à l'entrée d'une fonction Python que
        l'interpréteur passe la main au signal en attente, donc le drapeau est à jour même
        juste après une lecture HID coupée par ce signal."""
        return self._requested

    def install(self) -> None:
        for sig in (signal.SIGINT, signal.SIGTERM):
            signal.signal(sig, self)


def _positive(text: str) -> int:
    value = int(text)
    if value < 1:
        raise argparse.ArgumentTypeError(f"{text} : entier d'au moins 1 attendu")
    return value


def cmd_play(
    dry_run: bool,
    project_path: Path | None,
    raw_per_step: int | None = None,
    show_speed: bool = False,
    sim: bool = False,
    synth: bool = False,
    randomize: bool = False,
    bpm: float | None = None,
    port: str | None = None,
) -> int:
    """`sim` : fenêtre à la place de la MK2. `synth` : clock interne à `bpm` et sortie
    vers le port de l'app miss-tables, à la place de la DT2 (slice 32). `port` : nom du
    port MIDI de la DT2, à la place de `midi.port_hint`. `synth` et `port` ensemble : la
    DT2 reste (sa clock, le kit, les CC), les notes des parties du synthé partent droit
    vers l'app sans passer par elle."""
    from mr_brain import transit
    from mr_brain.boot import in_service, mark_ready, poweroff, read_sync
    from mr_brain.config import load_config
    from mr_brain.engine import Engine, Timed
    from mr_brain.internal_clock import InternalClock
    from mr_brain.journal import Journal, free_gb, load_armed, open_journal, save_armed
    from mr_brain.layouts import describe_note
    from mr_brain.midi_io import (
        Dt2In,
        Dt2Out,
        Realtime,
        Router,
        SysexIn,
        VirtualOut,
        VirtualSysexIn,
        Wire,
        feed_engine,
        relay,
    )
    from mr_brain.presets import load_bank, load_seq_bank, save_bank, save_seq_bank
    from mr_brain.project import load_project
    from mr_brain.scheduler import Scheduler
    from mr_brain.selection import Selector, list_projects, read_last, write_last
    from mr_brain.session import SAVE_EVERY_NS, Session, load_session, save_session
    from mr_brain.state_sync import SshRemote, SyncError, sync_state

    cfg = load_config()
    if port is not None:  # DT2 sur un autre port (prise DIN de la MK2), config intacte
        cfg = cfg.model_copy(update={"midi": cfg.midi.model_copy(update={"port_hint": port})})
        print(f"port de la DT2 : {port!r}")
    if raw_per_step is not None:  # essai d'une course fixe, sans toucher à la config
        encoders = cfg.encoders.model_copy(update={"raw_per_step": raw_per_step, "accel": None})
        cfg = cfg.model_copy(update={"encoders": encoders})
        turns = 127 * raw_per_step / ENCODER_RANGE
        print(f"course fixe des encodeurs : {raw_per_step} par cran, 0-127 en {turns:.2f} tour")
    project = None if project_path is None else load_project(project_path)
    clock = ClockTracker()

    def sync(moment: str) -> None:
        """Sessions et presets échangés avec le Pi (Mac seulement) ; jamais bloquant."""
        if in_service() or not cfg.pi.host:
            return
        ssh = SshRemote(cfg.pi.host, cfg.pi.state_dir, cfg.pi.timeout_s)
        try:
            for line in sync_state(ssh) or ["rien à copier"]:
                print(f"synchro Pi ({moment}) : {line}")
        except SyncError as exc:
            print(f"synchro Pi ({moment}) : sans le Pi ({exc})")

    sync("lancement")  # avant de lire la session et les presets

    def catalog() -> Selector:
        return Selector(list_projects(), read_last(), read_sync(), free_gb())

    engine = Engine(cfg, clock, project, catalog)
    if project_path is not None:  # slice 39 : patchs du synthé par pattern
        from mr_brain.patterns import PatternsError, load_patterns, patterns_path

        table_path = patterns_path(project_path)
        try:
            engine.set_patterns(load_patterns(table_path), table_path)
        except PatternsError as exc:
            print(f"patchs par pattern ignorés : {exc}")
    engine.synth_direct = synth  # sans DT2, les tracks 13 et 14 sont au synthé (34.C)
    engine.arp_user = load_bank(cfg.arp)  # presets sauvés depuis la MK2, avant la session
    engine.armed = load_armed()  # projets dont la session s'enregistre (REC à la sélection)
    journal: Journal | None = None
    version = _version()

    def record(project_name: str | None) -> None:
        """Ferme le journal en cours ; en ouvre un si le projet chargé est armé."""
        nonlocal journal
        if journal is not None:
            journal.close()
            if journal.failed:
                print(f"journal de session : écriture en échec ({journal.directory})")
        journal, engine.journal = None, None
        if project_name is not None and project_name in engine.armed:
            journal = open_journal(project_name, version)
            engine.journal = journal.write
            print(f"journal de session : {journal.directory}")

    name = None if project_path is None else project_path.stem  # session de ce projet
    saved: Session | None = None
    if name is not None:
        engine.seq_user = load_seq_bank(name, cfg.arp)  # banque de séquences du projet (30.D)
    if name is not None and (saved := load_session(name)) is not None:
        engine.restore(saved)
        print(f"session {name} reprise")
    if project is None:  # démarrage : sélection, le dernier joué présélectionné
        engine.open_selection()
    last_save = 0
    direct = synth and port is not None  # DT2 présente, synthé joué sans passer par elle
    alone = synth and not direct  # le synthé à la place de la DT2
    internal = InternalClock(cfg.sim.bpm if bpm is None else bpm) if alone else None
    if internal is not None:
        engine.tempo = internal.bpm  # 45 : TEMPO + encodeur maître le règle
    out: Dt2Out | None  # DT2 ; avec --synth, le synthé à sa place
    synth_out: Dt2Out | None  # relais de la DT2 : clock, tracks MIDI 13 et 14, PC (34.A)
    inp: Dt2In | None
    if alone:  # le synthé à la place de la DT2 : rien à lire, la clock est fabriquée ici
        out, inp = Dt2Out.open(cfg.sim.synth_port), None
        synth_out = out
    elif dry_run:
        out = synth_out = inp = None
    else:
        out = Dt2Out.open(cfg.midi.port_hint)
        inp = Dt2In.open(cfg.midi.port_hint)
        try:
            synth_out = Dt2Out.open(cfg.sim.synth_port)
        except MidiPortNotFoundError:  # le Pi, ou l'app fermée : on joue sans
            if direct:  # demandé par --synth : sans l'app, rien à jouer en direct
                raise
            synth_out = None
            print(f"port {cfg.sim.synth_port!r} absent : rien ne sera relayé au synthé")
    # 34.D : les écrans que l'app dessine, lus sur son port de sortie (même nom)
    screens_in: SysexIn | None = None
    synth_screens = SynthScreens()
    if synth_out is not None:
        try:
            screens_in = SysexIn.open(cfg.sim.synth_port)
        except MidiError:  # app d'avant la 21.D : les zones restent écrites par mr-brain
            print(f"port d'entrée {cfg.sim.synth_port!r} absent : pas d'écrans du synthé")
    # 35.B : port virtuel pour l'app miss-track, qui l'écoute quand `play` tient la MK2 ;
    # ses écrans en reviennent par le port d'entrée du même nom
    trackz_out: Dt2Out | None = None
    trackz_in: VirtualSysexIn | None = None
    track_screens = SynthScreens()
    if not dry_run:
        try:
            trackz_out = VirtualOut.open(transit.PORT_NAME)
            trackz_in = VirtualSysexIn.open(transit.PORT_NAME)
        except MidiError as exc:  # pas de port virtuel sur ce système : on joue sans
            print(f"port {transit.PORT_NAME!r} non créé ({exc}) : pas de transition miss-track")
    router = Router(out, synth_out, cfg.synth.channels, trackz_out, direct=direct)
    if randomize:  # après la session : elle ne doit pas reprendre la main
        print(f"--random : {engine.randomize()}")
    sched: Scheduler[Wire] | None = Scheduler(router.send) if out is not None else None
    window: SimSurface | None = None
    dev: Surface
    if sim:
        from mr_brain.sim import SimSurface

        dev = window = SimSurface(cfg.sim.pressure)
    else:
        dev = Mk2Surface.open(cfg.velocity.threshold)

    def feed_internal(msgs: list[MidiIn]) -> None:
        """Clock interne : au moteur comme les messages de la DT2, et au synthé. Le top
        suivant part d'avance, à son heure, par l'ordonnanceur."""
        assert internal is not None and sched is not None
        for ev in msgs:
            feed_engine(engine, ev)
            if ev.kind == "clock":
                sched.at(internal.next_tick_ns, Realtime("clock"))
            elif ev.kind == "start":
                sched.at(ev.t_ns, Realtime("start"))
                sched.at(internal.next_tick_ns, Realtime("clock"))
                print(f"start {internal.bpm:g} bpm")
            elif ev.kind == "stop":
                sched.at(ev.t_ns, Realtime("stop"))
                print("stop")

    last = "-"
    message: tuple[str, int] | None = None  # dernier geste de contrôle, 2e ligne du bandeau gauche
    notice: tuple[str, int] | None = None  # message d'un geste du mode synthé (écrans de l'app)
    shown: list[bytes] = [b"", b""]  # dernière image envoyée par écran
    shown_at = [0, 0]  # instant de cet envoi
    last_draw = 0
    splash_start = time.perf_counter_ns()
    splash_end = splash_start + round(cfg.play.splash_ms * 1e6)  # un appui le ferme avant

    def emit(msgs: list[Timed]) -> None:
        nonlocal last
        for t, m in msgs:
            if sched is not None:
                sched.at(t, m)  # un seul fil écrit sur le port, même pour l'immédiat
        if msgs and engine.last_played is not None:
            pad, note, vel = engine.last_played
            where = track_label(engine.track)
            text = f"{describe_note(engine.layout, pad, note)} {where} vel {vel}"
            sheet = engine.sheet  # tonique et mode de la banque courante
            if sheet is not None:
                key, bank = sheet
                text = f"{key} {bank.tonique} {cfg.scale(bank.mode).name} : {text}"
            if text != last or engine.last_decision:
                last = text
                print(f"{last}   {engine.last_decision}")
                engine.last_decision = ""

    target = f"synthé ({cfg.sim.synth_port})" if alone else "essai sans DT2" if dry_run else "DT2"
    if direct:
        target += f" + synthé ({cfg.sim.synth_port}) en direct sur les canaux des parties"
    elif not synth and synth_out is not None:
        target += f" + synthé ({cfg.sim.synth_port}) par les tracks MIDI 13 et 14"
    print(
        f"play : {target}{' ; MK2 simulée' if sim else ''} ; pads en clavier ; "
        "PAD MODE = clavier, SHIFT + PAD MODE = SEQ ; GROUP = banque ; SHIFT + BROWSE = projet ; "
        "SHIFT + PLAY / GROUP n = recalage de la phrase ; Ctrl-C"
    )
    stop = _Stop()
    stop.install()  # Ctrl-C et arrêt du service : sortie de boucle, sans exception
    engine.poweroff_enabled = in_service()  # SHIFT + ERASE 2 s : sur le Pi seulement
    try:
        if sched is not None:
            sched.start()
        mark_ready()  # ce commit démarre : retour arrière possible vers lui
        record(name)  # matériel ouvert : pas de dossier de session par relance du service
        if internal is not None and project is not None:  # le transport part au lancement
            feed_internal(internal.start(time.perf_counter_ns()))
        while not stop.requested() and not (window is not None and window.closed):
            try:
                hid_events = dev.poll(timeout_ms=1)
            except OSError:  # lecture HID coupée par le signal d'arrêt (hidraw sur le Pi)
                if stop.requested():
                    break
                raise
            now = time.perf_counter_ns()
            if screens_in is not None:
                for data in screens_in.drain():
                    if (place := remote.patch_in_place(data)) is not None:
                        engine.on_synth_patch(*place, now)  # 39.B : patch en place dans l'app
                    elif (seq_state := remote.seq_page(data)) is not None:
                        engine.on_seq_page(seq_state, now)  # 40.B : état de la page de SEQ
                    elif (kept := remote.seq_state(data)) is not None:
                        engine.on_seq_state(*kept, now)  # 33.F : séquences SAVED / UNSAVED
                    elif data and data[0] >= 0x80:  # 40.D : note ou CC d'une SEQ, vers la DT2
                        emit(engine.on_seq_relay(data, now))
                    elif (freed := remote.seq_free_cc(data)) is not None:
                        emit(engine.on_seq_free(*freed, now))  # 40.D : fin d'un verrou de CC
                    else:
                        synth_screens.feed(data, now)
            if trackz_in is not None:
                for data in trackz_in.drain():
                    track_screens.feed(data, now)
            if inp is not None:
                for ev in inp.drain():
                    feed_engine(engine, ev)
                    relayed = relay(ev, cfg.synth.channels) if sched is not None else None
                    if sched is not None and relayed is not None:
                        sched.at(ev.t_ns, relayed)  # clock, tracks MIDI 13 et 14, Program Change
                        if ev.kind == "note_on" and ev.data[2] > 0:  # témoin de la page PERF
                            engine.on_synth_note(cfg.synth.channels.index(ev.data[0] + 1), now)
                    if ev.kind in ("start", "stop"):
                        print(f"{ev.kind} {_clock_line(clock)}")
            if internal is not None:
                if window is not None and window.take_transport():  # Espace
                    feed_internal(internal.toggle(now))
                if engine.tempo is not None and engine.tempo != internal.bpm:  # 45 : TEMPO
                    internal.set_bpm(engine.tempo)
                feed_internal(internal.due(now))
            for hid_ev in hid_events:
                if not isinstance(hid_ev, EncoderEvent) and hid_ev.pressed:
                    splash_end = now  # premier appui : l'accueil laisse la place
                emit(engine.handle(hid_ev, now))
            emit(engine.tick(now))
            if engine.poweroff:
                print("extinction demandée (SHIFT + ERASE)")
                break
            if engine.last_control:
                last = engine.last_control
                message = (last, now)
                speed = f"   ({engine.faders.speed:.0f} brut/s)" if show_speed else ""
                print(f"{last}{speed}")
                engine.last_control = ""
            if engine.synth_notice:  # geste du mode synthé : incrusté sur l'écran de l'app
                notice = (engine.synth_notice, now)
                engine.synth_notice = ""
            if engine.loaded is not None:  # projet choisi : sa session reprise
                write_last(engine.loaded)
                name, engine.loaded = engine.loaded, None
                engine.seq_user = load_seq_bank(name, cfg.arp)
                if (saved := load_session(name)) is not None:
                    engine.restore(saved)
                    print(f"session {name} reprise")
                record(name)  # changement de projet : l'ancien journal se ferme
                if internal is not None and not internal.running:
                    # sans projet au lancement : un Start fermerait l'écran de sélection
                    feed_internal(internal.start(now))
            if engine.armed_dirty:  # REC à la sélection : retenu d'un démarrage à l'autre
                engine.armed_dirty = False
                save_armed(engine.armed)
            if engine.arp_bank_dirty:  # preset sauvé : écrit tout de suite, hors session
                engine.arp_bank_dirty = False
                save_bank(engine.arp_user)
            if engine.seq_bank_dirty:  # séquence sauvée : écrite tout de suite ; sans projet,
                engine.seq_bank_dirty = False  # la banque reste en mémoire
                if name is not None:
                    save_seq_bank(name, engine.seq_user)
            if name is not None and now - last_save >= SAVE_EVERY_NS:
                last_save = now
                snap = engine.snapshot()
                if snap != saved:
                    save_session(name, snap)
                    saved = snap
            for line in engine.log:
                print(f"{line}   ({_clock_line(clock)})")
            engine.log.clear()
            if engine.leds_dirty:
                dev.send_leds(engine.leds())
                if window is not None:
                    from mr_brain.sim import hint

                    window.hint = hint(engine)
            if now - last_draw < FRAME_NS:
                continue
            last_draw = now
            warn = "TRANSFER OPEN?" if clock.transfer_suspected(now) else ""
            if clock.bpm is None and not dry_run and not (internal and not internal.running):
                warn = warn or "no clock"
            if now < splash_end:  # accueil : le jeu tourne déjà dessous
                progress = (now - splash_start) / SPLASH_SWEEP_NS
                images = tuple(render.splash(s, version, progress) for s in (0, 1))
            elif engine.transit and track_screens.fresh(now):  # 35.B : ceux de miss-track
                images = (track_screens.image(0), track_screens.image(1))
            elif engine.app_screens and synth_screens.fresh(now):  # 34.D : ceux de l'app
                images = render.synth_overlay(  # + pattern, rangé ou non, messages
                    (synth_screens.image(0), synth_screens.image(1)), engine, now, notice
                )
            else:
                left = render.left(engine, now, message, warn)  # cadre en clavier
                images = (left, render.right(engine, now))
            for screen, img in enumerate(images):
                frame = display.image_to_frame(img)
                # image inchangée : redite chaque seconde, la MK2 ne la garde pas toujours
                # (écrans du synthé, 34.D : une page au repos ne change jamais)
                if frame != shown[screen] or now - shown_at[screen] > SCREEN_REPEAT_NS:
                    dev.show(screen, frame)
                    shown[screen] = frame
                    shown_at[screen] = now
    finally:
        if name is not None:  # derniers réglages, même après Ctrl-C ou l'arrêt du service
            save_session(name, engine.snapshot())
        record(None)  # journal vidé sur le disque
        try:
            dev.send_leds(LedState.off())
            # extinction : le message reste affiché, la MK2 garde l'image une fois le Pi arrêté
            texts = ("POWER OFF", "unplug in 15 s") if engine.poweroff else ("", "")
            for s, text in enumerate(texts):
                image = display.big_text_image(text, 28) if text else display.new_image()
                dev.show(s, display.image_to_frame(image))
        finally:
            dev.close()
            if sched is not None:
                if synth_out is not None:  # le synthé relâche tout
                    synth_out.send(Realtime("stop"))
                sched.close()
            if out is not None:
                out.close()
            if synth_out is not None and synth_out is not out:
                synth_out.close()
            if inp is not None:
                inp.close()
            if screens_in is not None:
                screens_in.close()
            if trackz_out is not None:
                trackz_out.close()
            if trackz_in is not None:
                trackz_in.close()
    sync("arrêt")  # le travail de cette séance part vers le Pi
    print(f"clock, écart d'arrivée des ticks à la prévision : {clock.prediction_error.summary()}")
    if sched is not None:
        print(f"envoi vs cible : {sched.errors.summary()} ; abandonnés : {sched.dropped}")
    if engine.poweroff and not poweroff():
        print("erreur : extinction refusée (sudo systemctl poweroff)", file=sys.stderr)
        return 1
    return 0


def cmd_clock(bench_note: int | None, every: int) -> int:
    """Banc d'horloge : BPM, transport, gigue d'arrivée ; option envoi calé sur la grille."""
    from mr_brain.config import load_config
    from mr_brain.engine import MidiOut, NoteOff, NoteOn
    from mr_brain.midi_io import Dt2In, Dt2Out, feed_clock
    from mr_brain.scheduler import Scheduler

    cfg = load_config()
    channel = cfg.midi.auto_channel - 1
    clock = ClockTracker()
    inp = Dt2In.open(cfg.midi.port_hint)
    out = Dt2Out.open(cfg.midi.port_hint) if bench_note is not None else None
    sched: Scheduler[MidiOut] | None = Scheduler(out.send) if out is not None else None
    if sched is not None:
        sched.start()
    next_pos: int | None = None
    last_print = 0.0
    print(
        "clock : Ctrl-C pour le bilan"
        + (f" ; banc : note {bench_note} tous les {every} ticks" if sched else "")
    )
    try:
        while True:
            for ev in inp.drain():
                feed_clock(clock, ev)
                if ev.kind in ("start", "stop", "continue"):
                    print(ev.kind)
                    next_pos = None
            k = clock.ticks_since_start
            if sched is not None and bench_note is not None and k is not None:
                if next_pos is None:
                    next_pos = (k // every + 1) * every
                # confié 20 ms avant la cible, prise sur la droite de régression
                t = clock.position_time(next_pos)
                if t is not None and t - time.perf_counter_ns() < 20_000_000:
                    sched.at(int(t), NoteOn(channel, bench_note, 100))
                    sched.at(int(t) + 20_000_000, NoteOff(channel, bench_note))
                    next_pos += every
            now = time.monotonic()
            if now - last_print > 1.0:
                warn = (
                    "  TRANSFER OUVERT ?"
                    if clock.transfer_suspected(time.perf_counter_ns())
                    else ""
                )
                print(_clock_line(clock) + warn)
                last_print = now
            time.sleep(0.0005)
    except KeyboardInterrupt:
        pass
    finally:
        if sched is not None:
            sched.close()
        if out is not None:
            out.close()
        inp.close()
    print("\n--- bilan ---")
    print(f"BPM final : {clock.bpm}")
    print(f"arrivée des ticks vs prévision : {clock.prediction_error.summary()}")
    if sched is not None:
        print(f"envoi vs cible : {sched.errors.summary()} ; abandonnés : {sched.dropped}")
    return 0


def cmd_trackz(show: bool) -> int:
    """Façade MK2 de miss-track : traduit la MK2 en CC sur un port virtuel, sans DT2 ni moteur,
    et affiche les écrans que l'app renvoie par tranches en SysEx."""
    from mr_brain import trackz
    from mr_brain.midi_io import VirtualOut, VirtualSysexIn

    dev = Mk2Device.open()
    out: VirtualOut | None = None
    screens: VirtualSysexIn | None = None
    stop = _Stop()
    decoder = InputDecoder()
    held: set[str] = set()
    pads_down: set[int] = set()
    scenes: trackz.SceneState | None = None  # connu quand l'app miss-track l'envoie
    try:
        out = VirtualOut.open(trackz.PORT_NAME)
        screens = VirtualSysexIn.open(trackz.PORT_NAME)
        stop.install()
        _show(dev, 0, display.big_text_image("TRACKZ"))
        _show(dev, 1, display.new_image())
        dev.send_leds(trackz.leds(held))
        print(
            f"trackz : port MIDI virtuel {trackz.PORT_NAME!r} ouvert, canal 1 ; Ctrl-C pour finir"
        )
        while not stop.requested():
            leds_dirty = False
            for ev in decoder.feed(dev.read(timeout_ms=5)):
                msgs = (
                    trackz.pad_messages(ev, pads_down)
                    if isinstance(ev, PadEvent)
                    else trackz.translate(ev)
                )
                for msg in msgs:
                    out.send(msg)
                    if show:
                        print(f"CC {msg.control:3d}  {msg.value:3d}")
                if isinstance(ev, ButtonEvent) and ev.name in trackz.LIT_BUTTONS:
                    (held.add if ev.pressed else held.discard)(ev.name)
                    leds_dirty = True
            for data in screens.drain():  # écrans dessinés par l'app, poussés tels quels
                report = trackz.screen_report(data)
                if report is not None:
                    dev.write(report)
                    continue
                state = trackz.scene_state(data)
                if state is not None and state != scenes:
                    scenes = state
                    leds_dirty = True
            if leds_dirty:
                dev.send_leds(trackz.leds(held, scenes))
    finally:
        try:
            dev.send_leds(LedState.off())
            for s in (0, 1):
                _show(dev, s, display.new_image())
        finally:
            dev.close()
            if out is not None:
                out.close()
            if screens is not None:
                screens.close()
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="mr-brain")
    sub = parser.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list", help="lister les interfaces HID de la MK2")
    sp = sub.add_parser("spike", help="banc d'essai slice 0 : mire, LED, décodage")
    sp.add_argument("--no-chase", action="store_true", help="sauter le balayage des LED")
    sp.add_argument("--raw", action="store_true", help="afficher les rapports bruts en hexa")
    sp.add_argument("--step", type=float, default=0.15, help="pas du balayage LED (s)")
    pp = sub.add_parser("play", help="slice 1 : pads → notes DT2 sur l'AUTO CHANNEL")
    pp.add_argument("--dry-run", action="store_true", help="sans DT2 : notes affichées seulement")
    pp.add_argument(
        "--sim", action="store_true", help="slice 32 : fenêtre et clavier du Mac, sans la MK2"
    )
    pp.add_argument(
        "--synth",
        action="store_true",
        help="slice 32 : sans DT2, clock interne et notes vers le port de l'app miss-tables ; "
        "avec --port : DT2 gardée, les notes des parties du synthé vont droit à l'app",
    )
    pp.add_argument(
        "--bpm", type=float, default=None, help="tempo de la clock interne (sim.bpm sinon)"
    )
    pp.add_argument(
        "--port",
        default=None,
        help="port MIDI de la DT2 (sous-chaîne de son nom), à la place de midi.port_hint : "
        "'Maschine Controller MK2' pour la DT2 branchée aux prises DIN de la MK2",
    )
    pp.add_argument(
        "--random",
        action="store_true",
        help="ASEQ à deux voix dès le lancement, ligne et seconde voix tirées au hasard",
    )
    pp.add_argument(
        "--project",
        type=Path,
        default=None,
        help="projet chargé sans passer par la sélection (ex. projects/solaris.yaml)",
    )
    pp.add_argument(
        "--raw-per-step",
        type=_positive,
        default=None,
        help="essai d'une course fixe, sans accélération : unités brutes d'encodeur par "
        "cran de CC, à la place de encoders.raw_per_step (8 = 0-127 en un tour)",
    )
    pp.add_argument(
        "--show-speed",
        action="store_true",
        help="console : vitesse de l'encodeur tourné (unités brutes / s), pour régler "
        "encoders.accel.slow et fast",
    )
    vp = sub.add_parser("convert", help="slice 6 : doctrine du set → projects/<set>.yaml")
    vp.add_argument("doctrine", type=Path, help="doctrine du set (front matter mrbrain:)")
    cp = sub.add_parser("clock", help="slice 2 : horloge DT2, BPM, gigue ; banc d'envoi")
    cp.add_argument("--bench-note", type=int, help="note envoyée sur la grille (ex. 3 = track 4)")
    cp.add_argument(
        "--every", type=int, default=24, help="intervalle du banc en ticks (24 = noire)"
    )
    tp = sub.add_parser(
        "trackz", help="slice 28 : MK2 → CC sur un port MIDI virtuel, pour l'app miss-track"
    )
    tp.add_argument("--show", action="store_true", help="console : chaque message envoyé")
    args = parser.parse_args(argv)
    try:
        if args.cmd == "list":
            return cmd_list()
        if args.cmd == "play":
            return cmd_play(
                dry_run=args.dry_run,
                project_path=args.project,
                raw_per_step=args.raw_per_step,
                show_speed=args.show_speed,
                sim=args.sim,
                synth=args.synth,
                randomize=args.random,
                bpm=args.bpm,
                port=args.port,
            )
        if args.cmd == "convert":
            from mr_brain.convert import write_project

            print(f"écrit : {write_project(args.doctrine)}")
            return 0
        if args.cmd == "trackz":
            return cmd_trackz(show=args.show)
        if args.cmd == "clock":
            return cmd_clock(bench_note=args.bench_note, every=args.every)
        return cmd_spike(chase=not args.no_chase, raw=args.raw, step_s=args.step)
    except (Mk2NotFoundError, MidiPortNotFoundError) as exc:
        # matériel absent : le service relance et attend, sans retour arrière
        print(f"matériel absent : {exc}", file=sys.stderr)
        return EXIT_NO_HARDWARE
    except (Mk2Error, ConfigError, MidiError, ProjectError, SimError, ClockError) as exc:
        print(f"erreur : {exc}", file=sys.stderr)
        return EXIT_ERROR


if __name__ == "__main__":
    sys.exit(main())
