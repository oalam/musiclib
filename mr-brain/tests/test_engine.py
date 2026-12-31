from __future__ import annotations

import random
from collections.abc import Callable, Iterable
from pathlib import Path

import pytest

from mr_brain import remote
from mr_brain.aseq import Sequence
from mr_brain.clock import ClockTracker
from mr_brain.config import Config
from mr_brain.engine import (
    KEYBOARD_GROUP,
    NOTE_OFF_MIN_NS,
    ControlChange,
    Engine,
    NoteOff,
    NoteOn,
    Timed,
)
from mr_brain.hid_mk2 import BUTTONS, LED_MAX, ButtonEvent, EncoderEvent, PadEvent, pad_label
from mr_brain.layouts import scale
from mr_brain.patterns import PatternTable
from mr_brain.presets import SeqSlot
from mr_brain.project import Bank, Project
from mr_brain.quantize import QUANTIZE_CYCLE
from mr_brain.remote import PatchSysex
from mr_brain.repeat import DIVISIONS
from mr_brain.selection import Entry, Selector
from mr_brain.session import Session

PAD1 = 12  # index HID du pad 1 (constat slice 0)
MS = 1_000_000
SECOND = 1_000_000_000
TICK = round(60e9 / (24 * 143))  # 143 BPM : 17 482 517 ns
CC_STEP = 15  # `encoders.raw_per_step` : unités brutes de la MK2 par cran de CC
APART = 100 * MS  # deux rotations ainsi espacées : gestes lents, sans accélération


def running_clock(ticks: int = 30) -> ClockTracker:
    """Horloge lancée : Start à t=0, tick k à k × TICK (le tick 0 suit le Start)."""
    c = ClockTracker()
    c.start(0)
    for k in range(ticks):
        c.tick(k * TICK)
    return c


def press(eng: Engine, t: int, pressure: int = 3000, pad: int = PAD1) -> list[Timed]:
    out = eng.handle(PadEvent(pad, True, pressure), t)
    return out + eng.tick(t + 3 * MS)


def btn(eng: Engine, name: str, pressed: bool = True, t: int = 0) -> None:
    assert name in BUTTONS
    eng.handle(ButtonEvent(name, pressed), t)


def set_division(eng: Engine, name: str, t: int = 0) -> None:
    """La division par le menu (34.B) : bouton d'écran 5, puis l'encodeur maître."""
    names = [d for d, _ in DIVISIONS]
    btn(eng, "DISPLAY_5", True, t)
    btn(eng, "DISPLAY_5", False, t)
    eng.handle(EncoderEvent(0, names.index(name) - names.index(eng.division), 0), t)
    assert eng.division == name


def keys(eng: Engine, t: int = 0) -> None:
    """PAD MODE : mode KEYS (36.A ; `MPC` retiré en 40.A)."""
    btn(eng, "PAD_MODE", t=t)
    btn(eng, "PAD_MODE", False, t=t)


def grid(eng: Engine, t: int = 0) -> None:
    """SHIFT + PAD MODE : mode SEQ (40.B)."""
    btn(eng, "SHIFT", t=t)
    btn(eng, "PAD_MODE", t=t)
    btn(eng, "PAD_MODE", False, t=t)
    btn(eng, "SHIFT", False, t=t)


def group(eng: Engine) -> str | None:
    """Disposition en cours (fonction : mypy ne fige pas la valeur entre deux gestes)."""
    return eng.layout.group


def design(
    cfg: Config, clock: ClockTracker | None = None, project: Project | None = None
) -> Engine:
    """Moteur aux pads en clavier (SHIFT + PAD MODE) ; le nom rappelle l'ancien mode design."""
    eng = Engine(cfg, clock, project)
    keys(eng)
    assert eng.mode == "KEYS"
    return eng


# --- slice 1, transport arrêté : immédiat -------------------------------------


def test_note_fires_after_window_with_peak(cfg: Config) -> None:
    eng = Engine(cfg)
    assert eng.handle(PadEvent(PAD1, True, 300), 0) == []
    assert eng.handle(PadEvent(PAD1, True, 3000), 1 * MS) == []
    assert eng.tick(int(2.5 * MS)) == [(int(2.5 * MS), NoteOn(0, 60, 127))]
    assert eng.handle(PadEvent(PAD1, True, 2000), 3 * MS) == []  # tenu : rien de plus
    assert eng.handle(PadEvent(PAD1, False, 0), 100 * MS) == [(100 * MS, NoteOff(0, 60))]


def test_short_hit_fires_on_release(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.handle(PadEvent(PAD1, True, 3000), 0)
    out = eng.handle(PadEvent(PAD1, False, 0), MS // 2)
    assert out == [(MS // 2, NoteOn(0, 60, 127)), (MS // 2 + NOTE_OFF_MIN_NS, NoteOff(0, 60))]


def test_pad_mode_is_keys_shift_pad_mode_is_seq_and_note_off_keeps_target(cfg: Config) -> None:
    """40.A : `MPC` retiré. PAD MODE = KEYS, SHIFT + PAD MODE = SEQ."""
    eng = Engine(cfg)
    assert eng.mode == "KEYS" and eng.leds().buttons["PAD_MODE"] == LED_MAX
    assert press(eng, 0) == [(3 * MS, NoteOn(0, 60, 127))]  # pad 1 : T1, chromatique C5
    grid(eng)  # SEQ pendant que le pad est tenu : sa note s'arrête au relâché, sans pas posé
    assert eng.mode_name == "SEQ" and eng.leds().buttons["PAD_MODE"] == LED_MAX
    assert eng.handle(PadEvent(PAD1, False, 0), 30 * MS) == [(30 * MS, NoteOff(0, 60))]
    keys(eng)  # PAD MODE seul revient en KEYS
    eng.track = 9
    assert press(eng, 40 * MS) == [(43 * MS, NoteOn(8, 60, 127))]  # chromatique C5 sur T9
    assert eng.mode == "KEYS" and eng.last_control == "Chroma"  # seule la gamme en message


def test_leds_lit_pad_and_active_group(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.handle(PadEvent(PAD1, True, 3000), 0)
    leds = eng.leds()
    assert leds.pads[PAD1] == cfg.track_colors[1]
    assert leds.pads[0] != cfg.track_colors[13]  # pad 13 au repos, atténué
    assert leds.groups == [(0, 0, 0)] * 8  # live arrêté : GROUP sans rôle
    assert leds.buttons["GRID"] > 0  # quantize 1/16 par défaut
    assert not eng.leds_dirty


# --- slice 3 : quantize, swing, repeat ---------------------------------------


def test_quantize_late_hit_goes_to_next_step(cfg: Config) -> None:
    eng = Engine(cfg, running_clock())
    t = 10 * TICK  # 4 ticks après le pas 6 : au pas 12
    out = press(eng, t)
    assert len(out) == 1
    target, msg = out[0]
    assert msg == NoteOn(0, 60, 127)
    assert target == pytest.approx(12 * TICK, abs=MS // 100)


def test_quantize_early_hit_is_immediate(cfg: Config) -> None:
    eng = Engine(cfg, running_clock())
    t = 7 * TICK  # 1 tick après le pas 6
    assert press(eng, t) == [(t + 3 * MS, NoteOn(0, 60, 127))]


def test_grid_cycles_and_off_is_immediate(cfg: Config) -> None:
    eng = Engine(cfg, running_clock())
    modes = []
    for _ in range(2):
        btn(eng, "GRID")
        modes.append(eng.quantize)
    assert modes == ["1/8", "off"]
    t = 10 * TICK
    assert press(eng, t) == [(t + 3 * MS, NoteOn(0, 60, 127))]


def test_swing_delays_odd_sixteenth(cfg: Config) -> None:
    eng = Engine(cfg, running_clock())
    btn(eng, "SWING")
    eng.handle(EncoderEvent(0, 25, 0), 0)
    eng.handle(EncoderEvent(0, 5, 0), 0)
    assert eng.swing == 75  # borné
    (target, _), *_ = press(eng, 4 * TICK)  # vers le pas 6, 16ᵉ impair
    assert target == pytest.approx(9 * TICK, abs=MS // 100)  # 6 + 3 ticks à 75 %


def test_note_off_never_before_quantized_note_on(cfg: Config) -> None:
    eng = Engine(cfg, running_clock())
    press(eng, 10 * TICK)
    out = eng.handle(PadEvent(PAD1, False, 0), 10 * TICK + 4 * MS)
    assert out[0][0] >= 12 * TICK + NOTE_OFF_MIN_NS - 1


def test_repeat_hits_on_division_grid(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(60))
    btn(eng, "NOTE_REPEAT")
    btn(eng, "DISPLAY_2")  # plus de division aux boutons d'écran (34.B) : focus du menu
    assert eng.division == "1/16" and eng.menu == 1
    turn_master(eng, -2)  # NOTE REPEAT tenu : l'encodeur maître règle la division
    assert eng.division == "1/8" and eng.track == 1 and eng.last_control == "DIV 1/8"
    out = press(eng, 13 * TICK)  # 1 tick après le 12 : premier coup au 12 (immédiat)
    ons = [t for t, m in out if isinstance(m, NoteOn)]
    assert ons and ons[0] == 13 * TICK + 3 * MS  # en retard sur 12 : envoyé tout de suite
    later = eng.tick(23 * TICK)
    ons = [t for t, m in later if isinstance(m, NoteOn)]
    assert ons == [pytest.approx(24 * TICK, abs=MS // 100)]
    assert eng.handle(PadEvent(PAD1, False, 0), 25 * TICK) == []  # note offs déjà planifiés
    assert eng.tick(40 * TICK) == []


def test_repeat_lock_with_shift(cfg: Config) -> None:
    eng = Engine(cfg, running_clock())
    btn(eng, "SHIFT")
    btn(eng, "NOTE_REPEAT")
    btn(eng, "NOTE_REPEAT", False)
    assert eng.repeat_active and eng.repeat_locked
    assert "R1/16*" in eng.status()
    btn(eng, "NOTE_REPEAT")
    assert not eng.repeat_locked


def test_repeat_needs_running_transport(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "NOTE_REPEAT")
    assert press(eng, 0) == [(3 * MS, NoteOn(0, 60, 127))]


# --- slice 4 : compteur de phrases -------------------------------------------


def advance(eng: Engine, start: int, end: int) -> None:
    """Fait avancer l'horloge du moteur de `start` à `end` (exclu) et lit l'état."""
    for k in range(start, end):
        eng.clock.tick(k * TICK)
    eng.tick((end - 1) * TICK)


def test_phrase_leds_follow_transport(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(1))
    eng.on_start()
    advance(eng, 1, 9 * 96 + 1)  # mesure 10, temps 1 : blocs A et B
    st = eng.phrase_state
    assert st is not None and st.bar == 10
    leds = eng.leds()
    assert leds.groups[:3] == [cfg.leds.phrase, cfg.leds.phrase, (0, 0, 0)]
    assert leds.buttons["PLAY"] > 0  # première moitié du temps : allumé
    advance(eng, 9 * 96 + 1, 9 * 96 + 13)  # seconde moitié du temps 1
    leds = eng.leds()
    assert leds.groups[:3] == [cfg.leds.phrase, (0, 0, 0), (0, 0, 0)]  # bloc en cours clignote
    assert leds.buttons["PLAY"] == 0  # PLAY clignote au tempo
    advance(eng, 9 * 96 + 13, 15 * 96 + 1)  # mesure 16 : dernière avant le cap
    st = eng.phrase_state
    assert st is not None and st.bar == 16 and st.blinking
    assert eng.leds().groups[:2] == [cfg.leds.phrase, cfg.leds.phrase_warn]  # orange
    eng.on_stop()
    eng.clock.stop(0)
    eng.tick(0)
    leds = eng.leds()
    assert leds.groups == [(0, 0, 0)] * 8  # live arrêté : éteints
    assert leds.buttons["PLAY"] == 0


def test_program_change_resets_at_next_bar(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(1))
    eng.on_start()
    advance(eng, 1, 3 * 96 + 86 + 1)  # 10 clocks avant la 5ᵉ mesure
    eng.on_program_change(16 * 3 + 3)
    assert eng.log == ["banque D (PC reçu)", "PC D04 -> mesure 1 à la barre 5"]
    assert eng.phrase_state is not None and eng.phrase_state.bar == 4
    advance(eng, 3 * 96 + 87, 4 * 96 + 1)
    assert eng.phrase_state is not None and eng.phrase_state.bar == 1
    assert eng.phrase.pattern == "D04"


def test_program_change_ignored_when_stopped(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.on_program_change(5)
    assert eng.log == ["banque A (PC reçu)"] and not eng.phrase.pending  # compteur inchangé


def test_shift_play_and_shift_group_recalibrate(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(1))
    eng.on_start()
    advance(eng, 1, 2 * 96 + 41)  # mesure 3
    btn(eng, "SHIFT")
    btn(eng, "GROUP_C")
    assert eng.group == KEYBOARD_GROUP and eng.bank is None  # SHIFT + GROUP : recalage seul
    advance(eng, 2 * 96 + 41, 3 * 96 + 1)
    assert eng.phrase_state is not None and eng.phrase_state.bar == 17
    btn(eng, "PLAY")
    advance(eng, 3 * 96 + 1, 4 * 96 + 1)
    assert eng.phrase_state is not None and eng.phrase_state.bar == 1
    btn(eng, "GROUP_H")  # bloc 8 = mesure 57, au-delà d'une phrase de 32 : ignoré
    assert not eng.phrase.pending


# --- slice 5.A : SELECT / MUTE + pad, encodeurs ---------------------------------

PAD7 = 10  # index HID du pad 7 (rangée 2 depuis le bas : index 8-11 = pads 5-8)


def test_select_then_encoder_sends_cc_on_track_channel(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "SELECT")
    assert eng.handle(PadEvent(PAD7, True, 2500), 0) == []  # pas de note
    assert eng.handle(PadEvent(PAD7, False, 0), MS) == []
    btn(eng, "SELECT", False)
    assert eng.track == 7
    from mr_brain.engine import ControlChange

    assert eng.handle(EncoderEvent(2, 2 * CC_STEP, 0), 2 * MS) == [
        (2 * MS, ControlChange(6, 54, 66))
    ]


def test_pad16_mute_refused_select_targets_active_track(cfg: Config) -> None:
    from mr_brain.engine import ControlChange

    eng = Engine(cfg)
    btn(eng, "MUTE")
    assert eng.handle(PadEvent(3, True, 2500), 0) == []  # index 3 = pad 16 : pas de mute
    assert eng.leds().pads[3] == (0, 0, 0)
    eng.handle(PadEvent(3, False, 0), MS)
    btn(eng, "MUTE", False)
    btn(eng, "SELECT")
    eng.handle(PadEvent(3, True, 2500), 300 * MS)  # au-delà de l'anti-rebond
    eng.handle(PadEvent(3, False, 0), 310 * MS)
    btn(eng, "SELECT", False)
    assert eng.track == 16 and eng.last_control == "T16 selected (DT2 active)"
    assert eng.handle(EncoderEvent(2, CC_STEP, 0), 0) == [(0, ControlChange(15, 54, 65))]


def test_mute_pad_mutes_the_seq_of_the_track_in_the_app_not_the_dt2(cfg: Config) -> None:
    from mr_brain.engine import ControlChange

    eng = Engine(cfg)
    btn(eng, "MUTE")
    out = eng.handle(PadEvent(PAD1, True, 2500), 0)
    assert _sysex(out) == [(0x7D, 0x1C, 0, 1)]  # 40.K : la séquence de la track 1, mutée
    assert not [m for _, m in out if isinstance(m, ControlChange)]  # rien vers la DT2
    assert eng.last_control == "T01 SEQ muted" and eng.seq_muted == {1}
    assert eng.leds().pads[PAD1] == (0, 0, 0)  # muté : éteint pendant MUTE
    assert eng.faders.muted.get(1) is None  # le mute de la DT2 n'est pas touché


def test_dt2_knob_on_auto_channel_goes_to_selected_track(cfg: Config) -> None:
    from mr_brain.engine import ControlChange

    midi = cfg.midi.model_copy(update={"knobs_on_track_channel": False})  # DT2 OUTPUT CH = AUTO
    eng = Engine(cfg.model_copy(update={"midi": midi}))
    eng.track = 7
    eng.on_control_change(15, 54, 74)  # bouton tourné sur la DT2 : arrive sur le canal 16
    eng.on_control_change(15, 110, 1)  # mute sur l'AUTO CHANNEL : track incertaine, ignoré
    assert not eng.faders.muted
    assert eng.handle(EncoderEvent(2, -CC_STEP, 0), 0) == [
        (0, ControlChange(6, 54, 73))
    ]  # sans saut


def test_program_change_marks_faders_stale_once(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.on_control_change(0, 54, 30)
    eng.on_program_change(3)
    assert eng.faders.view(1)[1].stale  # BR, encodeur 2
    eng.handle(EncoderEvent(2, CC_STEP, 0), 0)
    eng.on_program_change(3)  # même pattern (PC du Stop) : rien ne change
    assert not eng.faders.view(1)[1].stale


# --- slice 8 : mode unique (le kit `MPC` est retiré en 40.A) ---------------------


def test_group_chooses_the_bank_and_pads_stay_on_the_keyboard(cfg: Config) -> None:
    idx = {pad_label(i): i for i in range(16)}
    eng = Engine(cfg)
    eng.track = 12
    assert press(eng, 0, pad=idx[12]) == [(3 * MS, NoteOn(11, 71, 127))]  # pad 12 : T12, B5
    btn(eng, "GROUP_C")  # banque choisie, les pads restent au clavier
    assert eng.mode == "KEYS" and eng.bank == 2


def test_one_quantize_for_both_layouts(cfg: Config) -> None:
    eng = Engine(cfg)
    assert eng.quantize == cfg.play.quantize
    btn(eng, "GRID")
    q = eng.quantize
    keys(eng)
    assert eng.quantize == q and eng.layout.group == "B"  # clavier sans banque : chromatique


def test_control_no_longer_switches_mode(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "SHIFT")
    btn(eng, "CONTROL")
    eng.tick(SECOND)
    btn(eng, "MASTER_PUSH")
    assert eng.mode == "KEYS" and "CONTROL" not in eng.leds().buttons


def test_modifier_held_shows_track_grid(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "SELECT")
    eng.handle(PadEvent(PAD7, True, 2500), 0)
    eng.handle(PadEvent(PAD7, False, 0), MS)
    pads = eng.leds().pads
    assert pads[PAD7] == cfg.track_colors[7]  # pad n = track n pendant SELECT
    assert pads[PAD1] == (0, 0, 0)  # les autres éteints, comme sous MUTE
    btn(eng, "SELECT", False)
    assert eng.leds().pads[PAD7] == scale(eng._pad_full(7)[0], cfg.leds.dim)  # pad 7 au repos


def test_program_change_when_stopped_sets_current_pattern(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.on_program_change(16 + 1)
    assert (eng.phrase.pattern, eng.next_pattern) == ("B02", None)


# --- slice 5.D : design, banques et menu ------------------------------------------


def with_joker(project: Project) -> Project:
    """Copie du projet avec une banque G chromatique (solaris n'en a plus depuis le 2026-11-26)."""
    copy = project.model_copy(deep=True)
    copy.banks["G-JOKER"] = Bank(
        title="Jokers", desc="Secours", tempo=160, tonique="A#", mode="chromatique"
    )
    return copy


def turn_master(eng: Engine, delta: int) -> None:
    eng.handle(EncoderEvent(0, delta, 0), 0)


def test_design_group_is_bank(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=with_joker(project))
    assert eng.bank is None  # ni PC reçu ni GROUP
    btn(eng, "GROUP_D")
    assert eng.last_control == "D-AVIRUS  Bb Phrygian"
    assert eng.layout.group == "D"  # disposition calée sur le mode de la banque
    eng.group = KEYBOARD_GROUP  # surcharge (PAD MODE, menu GAMME) : chromatique
    assert press(eng, 0) == [(3 * MS, NoteOn(0, 70, 127))]  # chromatique depuis A#
    leds = eng.leds()
    assert leds.groups[3] == cfg.leds.bank  # choisie : blanc plein
    assert leds.groups[0] == (0, 0, 0)  # les autres éteintes (slice 9)
    from mr_brain.hid_mk2 import pad_label

    by_pad = {pad_label(i): rgb for i, rgb in enumerate(leds.pads)}
    assert by_pad[3] == (0, 0, 0)  # C : seconde majeure, hors la# phrygien, éteinte au repos
    assert by_pad[2] != (0, 0, 0)  # B : ♭2, dans la gamme
    assert leds.groups[7] == (0, 0, 0)  # pas de banque H
    btn(eng, "GROUP_H")
    assert (eng.snapshot().bank, eng.last_control) == (7, "bank H (not in project)")
    assert group(eng) == "B"  # banque absente : la surcharge tient
    btn(eng, "GROUP_G")  # G-JOKER : chromatique sur la# (slice 6.A)
    assert eng.last_control == "G-JOKER  Bb Chroma"
    assert eng.leds().groups[6] == cfg.leds.bank  # choisie : blanc plein
    eng.handle(PadEvent(PAD1, False, 0), 10 * MS)
    assert press(eng, 20 * MS)[0][1] == NoteOn(0, 70, 127)  # chromatique depuis A#


def test_design_without_project(cfg: Config) -> None:
    eng = design(cfg)
    btn(eng, "GROUP_C")
    assert (eng.layout.group, eng.last_control, eng.bank) == ("B", "bank C", 2)
    assert eng.leds().groups[2] == cfg.leds.bank


def test_program_change_sets_current_bank(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, project=project)
    eng.on_program_change(3 * 16 + 2)  # E03
    assert eng.bank == 3 and eng.layout.group == "D"  # clavier calé sur D-AVIRUS phrygien


def test_menu_master_applies_on_turn(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=project)
    btn(eng, "GROUP_C")
    assert eng.menu == 0  # focus sur GAMME au départ
    assert eng.leds().buttons["DISPLAY_1"] > eng.leds().buttons["DISPLAY_2"]
    assert "DISPLAY_6" not in eng.leds().buttons  # 5 entrées, plus de BANK
    turn_master(eng, 1)  # C-DAVYL éolien : Aeolian au départ, Phrygian juste après
    assert eng.menu_view()[0] == ("GAMME", "Phrygian", True)
    assert (eng.layout.group, eng.last_control) == ("D", "Phrygian")  # appliqué au cran
    turn_master(eng, -2)  # Aeolian, puis Chroma
    turn_master(eng, -1)  # en boucle : la dernière gamme
    assert eng.layout.name == cfg.layouts[-1].name
    btn(eng, "DISPLAY_3")  # QUANT : en boucle
    q = eng.quantize
    turn_master(eng, len(QUANTIZE_CYCLE))
    assert eng.quantize == q


def test_menu_push_cycles_focus(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=project)
    btn(eng, "MASTER_PUSH")  # GAMME -> TRACK
    assert eng.menu == 1
    turn_master(eng, 4)
    assert eng.track == 5
    btn(eng, "MASTER_PUSH")
    btn(eng, "MASTER_PUSH")
    btn(eng, "MASTER_PUSH")  # QUANT, PHRASE, DIV
    assert eng.menu_view()[4] == ("DIV", "1/16", True)
    turn_master(eng, 3)  # 1/16T, 1/32, 1/32T
    turn_master(eng, 9)  # bornée : pas de retour à 1/4 par le bout
    assert eng.division == "1/64" and eng.last_control == "DIV 1/64"
    btn(eng, "MASTER_PUSH")  # retour à GAMME
    assert eng.menu == 0
    btn(eng, "DISPLAY_7")  # pas d'entrée : focus inchangé
    assert eng.menu == 0


def test_menu_phrase_until_bank_change(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=project)
    btn(eng, "DISPLAY_4")  # PHRASE
    turn_master(eng, 1)
    assert eng.phrase.length == 64
    btn(eng, "GROUP_C")  # nouvelle banque : sa phrase
    assert eng.phrase.length == project.defaults.phrase
    btn(eng, "DISPLAY_4")
    turn_master(eng, 1)
    eng.on_program_change(2 * 16 + 1)  # C02 : la banque choisie, la surcharge tient
    assert eng.phrase.length == 64


def test_hit_kept_with_note_for_screen(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=project)
    btn(eng, "GROUP_D")
    press(eng, 0, pressure=3000)
    assert eng.last_hit is not None and eng.last_hit[1:3] == (70, 127)


def test_arrows_switch_encoder_page_and_pitch_bend(cfg: Config) -> None:
    from mr_brain.engine import ControlChange, PitchBend

    eng = Engine(cfg)
    btn(eng, "BROWSE_RIGHT")  # page 2 : LVL CUT RES ENV MW BC PB FBK
    assert eng.handle(EncoderEvent(7, 2 * CC_STEP, 0), 0) == []  # PB sans SHIFT : rien
    assert eng.last_control == "PB: hold SHIFT"
    btn(eng, "SHIFT")
    assert eng.handle(EncoderEvent(7, 2 * CC_STEP, 0), APART) == [
        (APART, PitchBend(0, 256))
    ]  # PB : 64 → 66
    assert eng.faders.view(1)[6].value == 66
    assert eng.handle(ButtonEvent("SHIFT", False), MS) == [(MS, PitchBend(0, 0))]  # au centre
    assert eng.faders.view(1)[6].value == 64
    assert eng.handle(ButtonEvent("SHIFT", False), MS) == []  # une seule remise
    btn(eng, "SHIFT")
    eng.handle(EncoderEvent(7, 2 * CC_STEP, 0), 2 * APART)
    btn(eng, "SHIFT", False)
    assert eng.faders.view(1)[6].value == 64  # PB revenu au centre
    assert eng.handle(EncoderEvent(2, CC_STEP, 0), 0) == [(0, ControlChange(0, 74, 65))]  # CUT
    btn(eng, "BROWSE_LEFT")
    assert eng.last_control == "page 1/2" and eng.leds().buttons["BROWSE_RIGHT"] > 0
    assert eng.handle(EncoderEvent(2, CC_STEP, 0), APART) == [
        (APART, ControlChange(0, 54, 65))
    ]  # BR


def test_transport_arrows_shift_octave_in_design(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=project)
    btn(eng, "GROUP_D")  # la#
    eng.group = KEYBOARD_GROUP  # chromatique depuis A#5 (70)
    btn(eng, "TRANSPORT_RIGHT")
    assert (eng.octave, eng.last_control) == (1, "octave +1")
    assert press(eng, 0) == [(3 * MS, NoteOn(0, 82, 127))]
    buttons = eng.leds().buttons
    assert buttons["TRANSPORT_RIGHT"] > buttons["TRANSPORT_LEFT"] > 0
    btn(eng, "TRANSPORT_RIGHT")  # 70 + 24 + 15 = 109 : passe
    btn(eng, "TRANSPORT_RIGHT")  # 70 + 36 + 15 = 121 : passe
    btn(eng, "TRANSPORT_RIGHT")  # 70 + 48 + 15 = 133 > 127 : refusé
    assert (eng.octave, eng.last_control) == (3, "octave limit +3")
    btn(eng, "GROUP_A")  # fa : 65 + 48 + 15 = 128 > 127, mais vers le bas ±4
    for _ in range(5):
        btn(eng, "TRANSPORT_LEFT")
    assert (eng.octave, eng.last_control) == (-4, "octave limit -4")
    btn(eng, "GROUP_C")  # nouvelle banque : retour sur sa tonique
    assert eng.octave == 0


def test_octave_bounded_by_midi_range(cfg: Config) -> None:
    from mr_brain.layouts import fits, shift_octave

    lay = cfg.layouts[1]  # chromatique depuis la base de la config
    assert fits(lay) and not fits(shift_octave(lay, 6)) and not fits(shift_octave(lay, -6))


# --- slice 6.B : contexte live suivi par Program Change -----------------------


def test_live_program_change_sets_bank_context_and_phrase_at_bar(
    cfg: Config, project: Project
) -> None:
    long_bank = project.model_copy(deep=True)
    long_bank.banks["D-AVIRUS"].phrase = 64
    eng = Engine(cfg, running_clock(1), long_bank)
    eng.on_start()
    advance(eng, 1, 3 * 96 + 86 + 1)
    eng.on_program_change(16 * 3 + 3)  # E04
    assert eng.sheet is not None and eng.sheet[0] == "D-AVIRUS"
    assert eng.phrase.length == 32  # pas avant la barre
    assert eng.announce is not None and eng.announce[2] is None
    eng.tick(5 * MS)
    assert eng.announce[2] == 5 * MS  # instant posé au tick
    advance(eng, 3 * 96 + 87, 4 * 96 + 1)
    assert eng.phrase.length == 64 and eng.phrase_state is not None
    assert eng.phrase_state.bar == 1


def test_live_program_change_stopped_applies_phrase_now(cfg: Config, project: Project) -> None:
    long_bank = project.model_copy(deep=True)
    long_bank.banks["C-DAVYL"].phrase = 64
    eng = Engine(cfg, project=long_bank)
    eng.on_program_change(2 * 16)  # C01
    assert eng.phrase.length == 64
    eng.on_program_change(7 * 16)  # H01 : banque absente du projet, phrase de la config
    assert eng.sheet is None and eng.phrase.length == cfg.play.phrase


def test_announce_only_on_bank_change(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, project=project)
    eng.on_program_change(3 * 16 + 2)  # E03
    eng.announce = None
    eng.on_program_change(3 * 16 + 3)  # D04 : même banque
    assert eng.announce is None
    eng.on_program_change(5 * 16)  # F01
    assert eng.announce is not None and eng.announce[0] == "F-OMINOUS"


def test_bank_follows_dt2_unless_same_pattern_bank(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=project)
    eng.on_program_change(3 * 16)  # D01 : banque D, comme GROUP D, annoncée
    assert eng.sheet is not None and eng.sheet[0] == "D-AVIRUS" and eng.announce is not None
    btn(eng, "GROUP_C")  # choix à la main (C-DAVYL éolien : disposition C)
    eng.on_program_change(3 * 16 + 1)  # D02 : la DT2 reste en D, le choix tient
    assert eng.sheet is not None and eng.sheet[0] == "C-DAVYL"
    eng.on_program_change(7 * 16)  # H01 : la DT2 passe en H, absente du projet
    assert eng.bank == 7 and eng.sheet is None and group(eng) == "C"  # disposition gardée


# --- slice 6.C : sélection de projet --------------------------------------------


def _catalog(project: Project) -> Callable[[], Selector]:
    path = Path("solaris.yaml")
    entries = [
        Entry("broken", path, "2026-11-09", None, "illisible"),
        Entry("solaris", path, "2026-11-09", project),
    ]
    return lambda: Selector(entries, "solaris")


def test_selection_loads_preselected_project(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, catalog=_catalog(project))
    eng.on_program_change(3 * 16)  # D01 reçu avant le chargement
    eng.open_selection()
    assert eng.selector is not None and eng.selector.index == 1
    btn(eng, "MASTER_PUSH")
    assert eng.selector is None and eng.project is project and eng.loaded == "solaris"
    assert eng.sheet is not None and eng.sheet[0] == "D-AVIRUS"  # contexte repris du PC


def test_selection_scroll_and_invalid_refused(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, catalog=_catalog(project))
    btn(eng, "SHIFT")
    btn(eng, "BROWSE_LEFT")
    assert eng.selector is not None
    btn(eng, "SHIFT", False)
    eng.handle(EncoderEvent(0, -1, 0), 0)
    btn(eng, "MASTER_PUSH")
    assert eng.selector is not None and eng.project is None  # « broken » ne se charge pas
    btn(eng, "SHIFT")
    btn(eng, "BROWSE_RIGHT")  # referme sans charger
    assert eng.selector is None and eng.faders.page_index == 0


def test_selection_refused_while_running(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, running_clock(), project, _catalog(project))
    eng.on_start()
    eng.open_selection()
    assert eng.selector is None and eng.last_control == "transport running: no project change"


def test_start_in_live_closes_selection(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, catalog=_catalog(project))
    eng.open_selection()
    eng.clock = running_clock()
    eng.tick(0)
    assert eng.selector is None


def test_starts_in_keys_without_bank(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, project=project)
    assert eng.mode == "KEYS" and eng.bank is None and eng.quantize == cfg.play.quantize


# --- session : derniers réglages ---------------------------------------------------


def test_snapshot_restore_round_trip(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=project)
    btn(eng, "GROUP_D")
    btn(eng, "TRANSPORT_RIGHT")  # octave +1
    btn(eng, "SELECT")
    eng.handle(PadEvent(PAD1 - 2, True, 2500), 0)  # pad 3
    btn(eng, "SELECT", False)
    eng.handle(EncoderEvent(5, 10 * CC_STEP, 0), 0)  # CUT de T03
    eng.on_program_change(3 * 16 + 3)  # E04
    eng.faders.muted[7] = True
    snap = eng.snapshot()

    fresh = Engine(cfg, project=project)
    fresh.restore(snap)
    assert fresh.snapshot() == snap
    assert fresh.phrase.pattern == "D04" and fresh.track == snap.track
    view = fresh.faders.view(snap.track)[4]
    assert view.stale and view.value == snap.faders[0].value  # hors prise : DT2 à confirmer


def test_restore_keeps_program_already_received(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, project=project)
    eng.on_program_change(2 * 16)  # C01 reçu de la DT2
    eng.restore(Session(program=3 * 16 + 3, bank=7))
    assert eng.last_program == 2 * 16 and eng.bank == 2  # la DT2 l'emporte


def test_restore_session_from_before_slice_8(cfg: Config, project: Project) -> None:
    old = Session.model_validate({"design_bank": 3, "group": 1, "octave": 0, "track": 3})
    eng = Engine(cfg, project=project)
    eng.restore(old)
    assert eng.bank == 3 and group(eng) == "D" and eng.track == 3


def test_session_keeps_layout_by_name_or_old_group(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=project)
    btn(eng, "GROUP_C")  # C-DAVYL éolien
    turn_master(eng, -2)  # Aeolian, Chroma, puis en boucle la dernière gamme (sans groupe)
    snap = eng.snapshot()
    assert snap.layout == cfg.layouts[-1].name
    fresh = Engine(cfg, project=project)
    fresh.restore(snap)
    assert fresh.layout.name == cfg.layouts[-1].name
    old = Engine(cfg, project=project)
    old.restore(Session(layout="E", bank=0))  # session d'avant : la lettre du groupe
    assert group(old) == "E"


def test_keyboard_layout_follows_bank_mode_until_gamme(cfg: Config, project: Project) -> None:
    eng = design(cfg, project=with_joker(project))
    assert group(eng) == "B"  # sans banque : chromatique
    btn(eng, "GROUP_D")
    assert group(eng) == "D"  # D-AVIRUS phrygien
    btn(eng, "DISPLAY_1")  # GAMME : surcharge
    turn_master(eng, 1)
    assert group(eng) == "E"
    eng.on_program_change(3 * 16 + 1)  # la DT2 en D, déjà choisie : la surcharge tient
    assert group(eng) == "E"
    eng.on_program_change(6 * 16)  # G-JOKER : chromatique
    assert group(eng) == "B"


def test_arrows_cycle_both_ways(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "BROWSE_LEFT")  # de la page 1 vers la dernière, en boucle
    assert eng.faders.page_index == 1 and eng.last_control == "page 2/2"
    btn(eng, "BROWSE_RIGHT")  # de la dernière vers la page 1
    assert eng.faders.page_index == 0


def test_dt2_knob_on_track_channel_selects_track(cfg: Config) -> None:
    eng = Engine(cfg)  # DT2 OUTPUT CH = TRACK CH
    eng.on_control_change(3, 54, 112)  # BR tourné sur la track 4 active
    assert eng.track == 4 and eng.last_control == "T04 selected (DT2)"
    assert eng.faders.view(4)[1].value == 112
    eng.on_control_change(6, 110, 1)  # mute de la track 7 : pas de sélection
    assert eng.track == 4 and eng.faders.muted[7]
    eng.on_control_change(15, 54, 90)  # track 16 (AUTO CHANNEL) : suivie aussi
    assert eng.track == 16 and eng.faders.view(16)[1].value == 90


# --- slice 9 : perform (SOLO), SHIFT + pad joue ------------------------------------


def test_shift_pad_plays_and_a_solo_tap_locks_nothing(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "SHIFT")
    assert press(eng, 0, pad=PAD7)[0][1] == NoteOn(0, 66, 127)  # plus de perform par SHIFT
    btn(eng, "SHIFT", False)
    eng.handle(PadEvent(PAD7, False, 0), 10 * MS)
    btn(eng, "SOLO")
    assert eng.mode_name == "SOLO"
    btn(eng, "SOLO", False)  # 36.B : SOLO ne vaut que tenu
    assert eng.mode_name == "KEYS"
    assert press(eng, SECOND, pad=PAD7)[0][1] == NoteOn(0, 66, 127)


def test_solo_held_groups_tracks_and_gives_everything_back(cfg: Config) -> None:
    from mr_brain.engine import ControlChange

    eng = Engine(cfg)
    eng.track = 9
    assert 0 < eng.leds().buttons["SOLO"] < LED_MAX
    btn(eng, "SOLO")
    assert eng.mode_name == "SOLO" and eng.leds().buttons["SOLO"] == LED_MAX
    assert press(eng, 0, pad=PAD7) == []  # pad 7 : T7 (grille des tracks), pas de note
    eng.handle(PadEvent(PAD7, False, 0), MS)
    assert press(eng, 2 * MS, pad=PAD1) == []  # pad 1 : T1 ajoutée
    eng.handle(PadEvent(PAD1, False, 0), 3 * MS)
    assert eng.perform_tracks == [7, 1] and eng.fader_track == 7
    by_pad = {pad_label(i): rgb for i, rgb in enumerate(eng.leds().pads)}
    assert by_pad[7] == by_pad[1] == cfg.leds.perform_on  # groupe : vert vif
    assert by_pad[2] == by_pad[16] == cfg.leds.perform_idle  # les autres : bleu faible
    assert eng.handle(EncoderEvent(2, 2 * CC_STEP, 0), 4 * MS) == [
        (4 * MS, ControlChange(6, 54, 66)),
        (4 * MS, ControlChange(0, 54, 66)),
    ]
    press(eng, 500 * MS, pad=PAD7)  # second tap (après l'anti-rebond) : T7 retirée
    eng.handle(PadEvent(PAD7, False, 0), 600 * MS)
    assert eng.perform_tracks == [1]
    # 36.B, relâché : groupe vidé, les deux valeurs tournées reviennent, pads rejoués
    assert eng.handle(ButtonEvent("SOLO", False), 650 * MS) == [
        (650 * MS, ControlChange(0, 54, 64)),
        (650 * MS, ControlChange(6, 54, 64)),
    ]
    assert eng.perform_tracks == [] and eng.fader_track == 9 and eng.mode_name == "KEYS"
    assert eng.faders.view(7)[1].value == 64
    assert press(eng, 700 * MS, pad=PAD7)[0][1] == NoteOn(8, 66, 127)
    assert eng.handle(ButtonEvent("SOLO", True), SECOND) == []  # rien à rendre deux fois
    assert eng.handle(ButtonEvent("SOLO", False), SECOND) == []


def test_solo_lock_keyboard_pad16_refused(cfg: Config) -> None:
    eng = design(cfg)
    btn(eng, "SOLO")
    assert press(eng, 0, pad=3) == []  # pad 16 : AUTO CHANNEL, ni note ni groupe
    assert eng.perform_tracks == []


def test_solo_tap_ignores_release_bounces(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "SOLO")
    eng.handle(PadEvent(PAD7, True, 2500), 0)  # tap : T7 ajoutée
    eng.handle(PadEvent(PAD7, False, 0), 200 * MS)
    eng.handle(PadEvent(PAD7, True, 600), 205 * MS)  # rebonds en levant le doigt
    eng.handle(PadEvent(PAD7, False, 0), 210 * MS)
    eng.handle(PadEvent(PAD7, True, 600), 215 * MS)
    eng.handle(PadEvent(PAD7, False, 0), 220 * MS)
    assert eng.perform_tracks == [7]
    eng.handle(PadEvent(PAD7, True, 2500), 500 * MS)  # vrai second tap : retirée
    assert eng.perform_tracks == []


def test_solo_pitch_bend_with_shift_recenters_group(cfg: Config) -> None:
    from mr_brain.engine import PitchBend

    eng = Engine(cfg)
    btn(eng, "BROWSE_RIGHT")  # page 2 : PB en encodeur 7
    btn(eng, "SOLO")
    for pad in (PAD1, PAD7):  # T1 et T7
        eng.handle(PadEvent(pad, True, 2500), 0)
        eng.handle(PadEvent(pad, False, 0), MS)
    assert eng.handle(EncoderEvent(7, 2 * CC_STEP, 0), 2 * MS) == []  # sans SHIFT : rien
    btn(eng, "SHIFT")
    assert eng.handle(EncoderEvent(7, 2 * CC_STEP, 0), 3 * MS) == [
        (3 * MS, PitchBend(0, 256)),
        (3 * MS, PitchBend(6, 256)),
    ]
    assert eng.handle(ButtonEvent("SHIFT", False), 4 * MS) == [
        (4 * MS, PitchBend(0, 0)),
        (4 * MS, PitchBend(6, 0)),
    ]


def test_mute_tap_ignores_release_bounces(cfg: Config) -> None:

    eng = Engine(cfg)
    btn(eng, "MUTE")
    assert _sysex(eng.handle(PadEvent(PAD7, True, 2500), 0)) == [(0x7D, 0x1C, 6, 1)]
    eng.handle(PadEvent(PAD7, False, 0), 200 * MS)
    assert eng.handle(PadEvent(PAD7, True, 600), 205 * MS) == []  # rebond : pas de démute
    eng.handle(PadEvent(PAD7, False, 0), 210 * MS)
    assert 7 in eng.seq_muted
    reopened = eng.handle(PadEvent(PAD7, True, 2500), 500 * MS)
    assert _sysex(reopened) == [(0x7D, 0x1C, 6, 0)]


def _hold_shift_erase(eng: Engine, t: int = 0) -> None:
    eng.handle(ButtonEvent("SHIFT", True), t)
    eng.handle(ButtonEvent("ERASE", True), t)


def test_shift_erase_held_two_seconds_requests_poweroff(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.poweroff_enabled = True
    _hold_shift_erase(eng)
    assert eng.last_control == "POWER OFF: hold 2 s"
    eng.tick(2 * SECOND - 1)
    assert not eng.poweroff
    eng.tick(2 * SECOND)
    assert eng.poweroff


def test_shift_erase_released_early_cancels_poweroff(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.poweroff_enabled = True
    _hold_shift_erase(eng)
    eng.handle(ButtonEvent("ERASE", False), SECOND)
    assert eng.last_control == "power off cancelled"
    eng.tick(3 * SECOND)
    assert not eng.poweroff


def test_shift_erase_ignored_outside_service(cfg: Config) -> None:
    eng = Engine(cfg)
    _hold_shift_erase(eng)
    eng.tick(3 * SECOND)
    assert not eng.poweroff
    assert eng.last_control == ""


def test_held_modifier_is_the_displayed_mode(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "MUTE")
    assert eng.mode_name == "MUTE"
    btn(eng, "MUTE", False)
    btn(eng, "SELECT")
    assert eng.mode_name == "SELECT"
    btn(eng, "SELECT", False)
    btn(eng, "SOLO")
    assert eng.mode_name == "SOLO" and eng.last_control == ""  # pas de « SOLO » en double


def test_shift_turn_is_temporary_and_cumulative(cfg: Config) -> None:
    from mr_brain.engine import ControlChange

    eng = Engine(cfg)
    step = cfg.encoders.raw_per_step
    (_, cc1), (_, cc2) = eng.faders.page[0], eng.faders.page[1]
    eng.handle(EncoderEvent(1, 3 * step, 0), 0)  # hors SHIFT : réglage gardé
    kept = eng.faders.value(1, cc1)
    start2 = eng.faders.value(1, cc2)
    btn(eng, "SHIFT")
    eng.handle(EncoderEvent(1, 5 * step, 0), APART)
    eng.handle(
        EncoderEvent(1, 2 * step, 0), 2 * APART
    )  # second geste : la valeur d'avant reste la 1re
    eng.handle(EncoderEvent(2, -4 * step, 0), 0)
    assert eng.faders.value(1, cc1) == kept + 7
    out = eng.handle(ButtonEvent("SHIFT", False), MS)
    assert {m for _, m in out} == {ControlChange(0, cc1, kept), ControlChange(0, cc2, start2)}
    assert (eng.faders.value(1, cc1), eng.faders.value(1, cc2)) == (kept, start2)
    assert eng.handle(ButtonEvent("SHIFT", True), 2 * MS) == []
    assert eng.handle(ButtonEvent("SHIFT", False), 3 * MS) == []  # rien à rendre


# --- slice 10 : aftertouch ----------------------------------------------------


def test_held_pad_pressure_sends_channel_aftertouch(cfg: Config) -> None:
    """Pad tenu : pas d'aftertouch à la frappe, puis la pression au-dessus du seuil,
    au plus un message par intervalle, et 0 au relâché."""
    from mr_brain.engine import Aftertouch

    at = cfg.aftertouch
    eng = Engine(cfg)
    assert press(eng, 0, pressure=3000) == [(3 * MS, NoteOn(0, 60, 127))]  # frappe seule
    late = 3 * MS + int(at.delay_ms * 1e6)
    assert eng.handle(PadEvent(PAD1, True, at.threshold), late) == []  # tenu sans appuyer
    full = eng.handle(PadEvent(PAD1, True, at.full_scale), late + MS)
    assert full == [(late + MS, Aftertouch(0, 127))]
    assert eng.handle(PadEvent(PAD1, True, at.threshold + 100), late + 2 * MS) == []  # trop tôt
    after = late + MS + int(at.interval_ms * 1e6)
    ((t, msg),) = eng.handle(PadEvent(PAD1, True, at.threshold + 100), after)
    assert t == after and isinstance(msg, Aftertouch) and 0 < msg.value < 127
    out = eng.handle(PadEvent(PAD1, False, 0), after + MS)  # relâché : retour à 0 immédiat
    assert (after + MS, Aftertouch(0, 0)) in out and NoteOff(0, 60) in [m for _, m in out]
    assert eng.tick(after + SECOND) == []


def test_keyboard_aftertouch_takes_strongest_pad(cfg: Config) -> None:
    from mr_brain.engine import Aftertouch

    at = cfg.aftertouch
    eng = design(cfg)
    channel = eng.track - 1
    press(eng, 0, pressure=at.threshold)  # frappes sous le seuil : rien avant la suite
    press(eng, 0, pressure=at.threshold, pad=PAD7)
    late = SECOND
    span = at.full_scale - at.threshold
    eng.handle(PadEvent(PAD1, True, at.threshold + span // 4), late)
    out = eng.handle(PadEvent(PAD7, True, at.full_scale), late + 20 * MS)
    assert out == [(late + 20 * MS, Aftertouch(channel, 127))]
    out = eng.handle(PadEvent(PAD7, False, 0), late + 40 * MS)  # reste le pad le plus léger
    values = [m.value for _, m in out if isinstance(m, Aftertouch)]
    assert values == [round(127 / 4)]


# --- slice 11 : arpégiateur ----------------------------------------------------


def _index(pad: int) -> int:
    """Index HID du pad imprimé `pad`."""
    return next(i for i in range(16) if pad_label(i) == pad)


def arp(cfg: Config, clock: ClockTracker | None = None) -> Engine:
    """Moteur en mode ARPG (PATTERN), horloge lancée par défaut."""
    eng = Engine(cfg, clock or running_clock(80))
    btn(eng, "PATTERN")
    btn(eng, "PATTERN", False)
    return eng


def _ons(out: list[Timed]) -> list[int]:
    return [m.note for _, m in out if isinstance(m, NoteOn)]


def test_pattern_enters_arpg_stays_there_and_pad_mode_goes_to_mpc(cfg: Config) -> None:
    eng = arp(cfg)
    assert eng.mode_name == "ARPG" and not eng.arp_menu
    assert eng.leds().buttons["PATTERN"] == LED_MAX
    btn(eng, "PATTERN", t=SECOND)  # 36.A : un appui bref ne sort plus du mode
    assert eng.arp and eng.arp_menu
    btn(eng, "PATTERN", False, t=SECOND + 100 * MS)
    assert eng.mode_name == "ARPG" and not eng.arp_menu
    keys(eng)
    assert eng.mode_name == "KEYS" and not eng.arp  # sans maintien : l'arpège s'arrête
    assert 0 < eng.leds().buttons["PATTERN"] < LED_MAX


def test_a_held_arpeggio_plays_on_in_the_background_of_another_mode(cfg: Config) -> None:
    """36.A : arpège maintenu, puis KEYS. Il continue, les pads jouent le clavier, PATTERN
    clignote ; revenu en ARPG, le maintien coupé l'arrête."""
    eng = arp(cfg, running_clock(300))
    btn(eng, "NOTE_REPEAT")
    press(eng, 1 * TICK, pad=_index(1))
    eng.handle(PadEvent(_index(1), False, 0), 2 * TICK)
    root = eng.target(1)[1]
    keys(eng, 3 * TICK)
    assert eng.mode_name == "KEYS" and eng.arp and eng.background
    assert not eng.repeat_active and eng.leds().buttons["NOTE_REPEAT"] == 0
    played = _arp_notes(eng, range(12, 48, 6))
    assert played and {note for _, note, _ in played} == {root}
    out = press(eng, 50 * TICK, pad=_index(2))  # le clavier, pas une note de plus dans l'arpège
    assert NoteOn(eng.track - 1, eng.target(2)[1], 127) in [m for _, m in out]
    eng.handle(PadEvent(_index(2), False, 0), 52 * TICK)
    assert len(eng._arp_notes) == 1
    btn(eng, "PATTERN", t=60 * TICK)
    btn(eng, "PATTERN", False, t=60 * TICK)
    assert eng.mode_name == "ARPG" and eng.arp_hold and not eng.background
    btn(eng, "NOTE_REPEAT", t=61 * TICK)  # maintien coupé : plus de note
    assert not eng.arp_hold and not eng.background
    assert _arp_notes(eng, range(72, 120, 6)) == []


def test_two_pads_whose_windows_end_in_the_same_tick_both_enter_the_arp(cfg: Config) -> None:
    """Deux frappes dont la fenêtre de vélocité s'écoule au même tick : `_fire` rappelle
    `tick`, qui fait partir la seconde ; la boucle ne doit pas la refaire partir
    (KeyError vu sur la MK2 le 2026-12-28)."""
    eng = arp(cfg, running_clock(300))
    eng.handle(PadEvent(_index(1), True, 3000), 10 * TICK)
    eng.handle(PadEvent(_index(2), True, 3000), 10 * TICK)
    eng.tick(10 * TICK + SECOND)
    assert len(eng._arp_notes) == 2


def test_pattern_held_is_the_arp_config(cfg: Config) -> None:
    """PATTERN tenu : config à l'écran, encodeurs 1-3 sur l'arpège ; relâché, le mode
    reste (appui long ou réglage fait) et les encodeurs retrouvent la track."""
    eng = arp(cfg)
    step = cfg.arp.raw_per_choice
    btn(eng, "PATTERN", t=SECOND)
    assert eng.handle(EncoderEvent(2, step, 0), SECOND) == [] and eng.arp_octaves == 2
    btn(eng, "PATTERN", False, t=SECOND + 100 * MS)  # bref, mais un réglage a été fait
    assert eng.arp and not eng.arp_menu
    assert eng.handle(EncoderEvent(1, cfg.encoders.raw_per_step, 0), 2 * SECOND) != []
    btn(eng, "PATTERN", t=3 * SECOND)
    btn(eng, "PATTERN", False, t=4 * SECOND)  # tenu 1 s sans rien régler : simple regard
    assert eng.arp


def test_arp_plays_held_pads_one_per_division(cfg: Config) -> None:
    """Trois pads tenus : montant, une note par double croche, note off à mi-division."""
    eng = arp(cfg)
    pads = [_index(p) for p in (1, 3, 5)]
    notes = [eng.target(p)[1] for p in (1, 3, 5)]
    t = 13 * TICK  # 1 tick après le 12 : première note tout de suite
    first = press(eng, t, pad=pads[0])
    assert first == [
        (t + 3 * MS, NoteOn(0, notes[0], 127)),
        (pytest.approx(15 * TICK, abs=MS // 100), NoteOff(0, notes[0])),
    ]
    assert _ons(press(eng, t, pad=pads[1]) + press(eng, t, pad=pads[2])) == []  # pas d'accord
    played: list[tuple[float, int]] = []
    for k in (18, 24, 30, 36):
        out = eng.tick(k * TICK - 10 * MS)
        played += [(tt / TICK, m.note) for tt, m in out if isinstance(m, NoteOn)]
    assert [n for _, n in played] == [notes[1], notes[2], notes[0], notes[1]]
    assert [pos for pos, _ in played] == pytest.approx([18, 24, 30, 36], abs=0.01)


def test_arp_release_stops_and_hold_keeps(cfg: Config) -> None:
    eng = arp(cfg)
    a, b = _index(1), _index(3)
    press(eng, 13 * TICK, pad=a)
    eng.handle(PadEvent(a, False, 0), 14 * TICK)
    assert eng.tick(18 * TICK) == []  # relâché, sans maintien : l'arpège s'arrête
    btn(eng, "NOTE_REPEAT")  # maintien
    assert eng.arp_hold and not eng.repeat_active
    assert eng.leds().buttons["NOTE_REPEAT"] == LED_MAX
    press(eng, 19 * TICK, pad=a)
    eng.handle(PadEvent(a, False, 0), 20 * TICK)
    note_a, note_b = eng.target(1)[1], eng.target(3)[1]
    assert _ons(eng.tick(24 * TICK - 10 * MS)) == [note_a]  # tient pad relâché
    press(eng, 25 * TICK, pad=b)  # aucun pad tenu : la nouvelle note remplace
    assert _ons(eng.tick(30 * TICK - 10 * MS) + eng.tick(36 * TICK - 10 * MS)) == [note_b, note_b]
    btn(eng, "NOTE_REPEAT", False)
    btn(eng, "NOTE_REPEAT")  # maintien coupé, pad b encore tenu : il reste
    assert _ons(eng.tick(42 * TICK - 10 * MS)) == [note_b]
    eng.handle(PadEvent(b, False, 0), 43 * TICK)
    assert eng.tick(48 * TICK) == []


def test_arp_gate_full_ends_before_next_note(cfg: Config) -> None:
    eng = arp(cfg)
    eng.arp_gate = 100
    out = press(eng, 13 * TICK, pad=_index(1))
    off = next(t for t, m in out if isinstance(m, NoteOff))
    assert off == pytest.approx(18 * TICK - NOTE_OFF_MIN_NS, abs=MS // 100)


def test_arp_needs_running_transport_and_stops_with_it(cfg: Config) -> None:
    eng = arp(cfg, ClockTracker())  # transport arrêté : le clavier joue
    note = eng.target(1)[1]
    assert press(eng, 0, pad=_index(1)) == [(3 * MS, NoteOn(0, note, 127))]
    eng = arp(cfg)
    btn(eng, "NOTE_REPEAT")
    press(eng, 13 * TICK, pad=_index(1))
    eng.on_stop()
    assert eng.tick(18 * TICK) == []


def test_arp_config_encoders_and_division_buttons(cfg: Config) -> None:
    eng = arp(cfg)
    btn(eng, "DISPLAY_2")  # 34.B : focus du menu, la division ne bouge plus
    assert eng.division == "1/16" and eng.leds().buttons["DISPLAY_2"] == LED_MAX
    btn(eng, "PATTERN", t=SECOND)
    turn_master(eng, -2)  # PATTERN tenu : l'encodeur maître règle la division
    assert eng.division == "1/8" and eng.track == 1
    step, gate_step = cfg.arp.raw_per_choice, cfg.arp.raw_per_gate_step
    assert eng.handle(EncoderEvent(2, step - 1, 0), 0) == [] and eng.arp_octaves == 1
    eng.handle(EncoderEvent(2, 1, 0), 0)  # la course s'accumule : une valeur par `step`
    assert eng.arp_octaves == 2
    eng.handle(EncoderEvent(2, 5 * step, 0), 0)
    assert eng.arp_octaves == 3  # borné
    eng.handle(EncoderEvent(3, -gate_step, 0), 0)
    assert eng.arp_gate == 45 and eng.last_control == "ARP GATE 45%"
    eng.handle(EncoderEvent(1, 3 * step, 0), 0)
    assert eng.arp_order == "played"
    eng.handle(EncoderEvent(4, step, 0), 0)  # MOT : OFF, puis les motifs de la config
    assert eng.arp_motif == cfg.arp.motif_names[1] and eng.last_control == "ARP MOT GALO"
    eng.handle(EncoderEvent(4, -5 * step, 0), 0)
    assert eng.arp_motif == "OFF" and eng.arp_steps is None  # borné
    assert eng.handle(EncoderEvent(7, step, 0), 0) == []  # rien n'est envoyé à la DT2
    assert eng.arp_progression == cfg.arp.progression_names[1]
    eng.handle(EncoderEvent(8, 9 * step, 0), 0)
    assert eng.arp_bars == "8" and eng.last_control == "ARP BAR 8"  # borné (8 : slice 30.A)
    btn(eng, "BROWSE_RIGHT")  # BROWSE : pages de son, comme partout
    assert eng.last_control == "page 2/2"


def test_arp_settings_survive_the_session(cfg: Config) -> None:
    eng = arp(cfg)
    eng.arp_order, eng.arp_octaves, eng.arp_gate, eng.division = "updown", 2, 80, "1/8T"
    other = Engine(cfg)
    other.restore(Session.model_validate(eng.snapshot().model_dump()))
    assert (other.arp_order, other.arp_octaves, other.arp_gate) == ("updown", 2, 80)
    assert other.division == "1/8T" and not other.arp and other.arp_motif == "OFF"
    other.restore(Session(arp_order="zigzag", arp_octaves=9, arp_gate=0, division="1/5"))
    assert (other.arp_order, other.arp_octaves, other.arp_gate) == ("updown", 2, 80)
    eng.arp_motif = "LONG"
    other.restore(Session.model_validate(eng.snapshot().model_dump()))
    assert other.arp_motif == "LONG"
    other.restore(Session(arp_motif="DISPARU"))
    assert other.arp_motif == "LONG"


def _arp_notes(eng: Engine, positions: Iterable[int]) -> list[tuple[float, int, int]]:
    """(position en ticks, note, vélocité) des note on de l'arpège à ces positions."""
    played: list[tuple[float, int, int]] = []
    for k in positions:
        out = eng.tick(k * TICK - 10 * MS)
        played += [(tt / TICK, m.note, m.velocity) for tt, m in out if isinstance(m, NoteOn)]
    return played


def test_arp_motif_rests_wait_and_plain_steps_are_softer(cfg: Config) -> None:
    """Motif GALO (`X.xx`), calé sur la mesure : le silence ne consomme pas de note, les
    pas `x` partent à `arp.unaccented` % de la vélocité du pad, les `X` à la pression."""
    eng = arp(cfg)
    eng.arp_motif = "GALO"
    notes = [eng.target(p)[1] for p in (1, 3, 5)]
    soft = round(127 * cfg.arp.unaccented / 100)
    first = press(eng, 13 * TICK, pad=_index(1))  # position 12 : pas 2 du motif, un `x`
    assert [m for _, m in first if isinstance(m, NoteOn)] == [NoteOn(0, notes[0], soft)]
    press(eng, 13 * TICK, pad=_index(3))
    press(eng, 13 * TICK, pad=_index(5))
    played = _arp_notes(eng, (18, 24, 30, 36, 42))
    assert [(n, v) for _, n, v in played] == [
        (notes[1], soft),  # pas 3 : x
        (notes[2], 127),  # pas 4 : X
        (notes[0], soft),  # pas 5 : silence, la note attend le pas 6
        (notes[1], soft),  # pas 7 : x
    ]
    assert [pos for pos, _, _ in played] == pytest.approx([18, 24, 36, 42], abs=0.01)


def test_arp_motif_ties_lengthen_the_note(cfg: Config) -> None:
    """Motif LONG (`X--- x-x- …`), gate 50 % : la note dure ses pas liés plus son gate."""
    eng = arp(cfg)
    eng.arp_motif = "LONG"
    note = eng.target(1)[1]
    first = press(eng, 1 * TICK, pad=_index(1))  # position 0 : X suivi de 3 liées
    assert first == [
        (1 * TICK + 3 * MS, NoteOn(0, note, 127)),
        (pytest.approx(21 * TICK, abs=MS // 100), NoteOff(0, note)),  # 3 × 6 + 3 ticks
    ]
    assert _arp_notes(eng, (6, 12, 18)) == []  # pas liés : pas de nouvelle attaque
    out = eng.tick(24 * TICK - 10 * MS)  # pas 4 : x suivi d'une liée
    assert [m for _, m in out] == [
        NoteOn(0, note, round(127 * cfg.arp.unaccented / 100)),
        NoteOff(0, note),
    ]
    assert [t / TICK for t, _ in out] == pytest.approx([24, 33], abs=0.01)  # 6 + 3 ticks


def test_arp_short_motif_turns_against_the_bar(cfg: Config) -> None:
    """Motif CINQ (`X.xx.`, 5 pas) : le pas joué est la position modulo 5, pas modulo 16 ;
    l'accent tombe sur les pas 0, 5, 10, 15, 20 du transport."""
    eng = arp(cfg)
    eng.arp_motif = "CINQ"
    note = eng.target(1)[1]
    soft = round(127 * cfg.arp.unaccented / 100)
    first = press(eng, 1 * TICK, pad=_index(1))  # position 0 : X
    assert _ons(first) == [note]
    played = _arp_notes(eng, range(6, 132, 6))  # pas 1 à 21
    assert [round(pos / 6) for pos, _, _ in played] == [2, 3, 5, 7, 8, 10, 12, 13, 15, 17, 18, 20]
    assert [v for _, _, v in played] == [soft, soft, 127] * 4


class _FixedDraw(random.Random):
    """Tirage figé pour les pas `?`."""

    def __init__(self, draw: float) -> None:
        super().__init__()
        self._draw = draw

    def random(self) -> float:
        return self._draw


def test_arp_chance_step_plays_once_in_two(cfg: Config) -> None:
    """Motif HASA (`X.?x …`) : le pas `?` joue, atténué, si le tirage passe ; sinon c'est
    un silence et la note attend le pas suivant."""
    soft = round(127 * cfg.arp.unaccented / 100)
    for draw, expected in ((0.2, [(12, 1), (18, 0)]), (0.8, [(18, 1)])):
        eng = arp(cfg)
        eng.arp_motif = "HASA"
        eng._rng = _FixedDraw(draw)
        notes = [eng.target(p)[1] for p in (1, 3)]
        press(eng, 1 * TICK, pad=_index(1))  # position 0 : X
        press(eng, 1 * TICK, pad=_index(3))
        played = _arp_notes(eng, (12, 18))  # pas 2 : ?, pas 3 : x
        assert [(round(pos), n, v) for pos, n, v in played] == [
            (pos, notes[i], soft) for pos, i in expected
        ]


def test_arp_ratchet_replays_the_note_inside_the_step(cfg: Config) -> None:
    """Motif RATC (`X.xr …`), 1/16, gate 50 % : le pas `r` joue deux fois la même note,
    atténuée, chaque coup durant un quart de pas ; l'arpège n'avance que d'une note."""
    eng = arp(cfg)
    eng.arp_motif = "RATC"
    notes = [eng.target(p)[1] for p in (1, 3)]
    soft = round(127 * cfg.arp.unaccented / 100)
    press(eng, 13 * TICK, pad=_index(1))  # position 12 : pas 2, un `x`
    press(eng, 13 * TICK, pad=_index(3))
    out = eng.tick(18 * TICK - 10 * MS)  # pas 3 : r
    assert [m for _, m in out] == [
        NoteOn(0, notes[1], soft),
        NoteOff(0, notes[1]),
        NoteOn(0, notes[1], soft),
        NoteOff(0, notes[1]),
    ]
    assert [t / TICK for t, _ in out] == pytest.approx([18, 19.5, 21, 22.5], abs=0.01)
    assert [(n, v) for _, n, v in _arp_notes(eng, (24,))] == [(notes[0], 127)]  # pas 4 : X


def test_arp_preset_recalls_the_settings(cfg: Config) -> None:
    """PATTERN tenu, pad n : le preset s'applique d'un coup ; un réglage retouché ne
    l'affiche plus comme courant, le dernier rappelé reste connu et suit la session."""
    eng = arp(cfg)
    names = list(cfg.arp.presets)
    btn(eng, "PATTERN", t=SECOND)
    assert eng.arp_preset_shown is None
    assert press(eng, SECOND, pad=_index(1)) == []
    first = cfg.arp.presets[names[0]]
    assert (eng.arp_order, eng.arp_octaves, eng.arp_gate, eng.division, eng.arp_motif) == (
        first.order,
        first.octaves,
        first.gate,
        first.division,
        first.motif,
    )
    assert eng.arp_preset_shown == names[0] and eng.last_control == f"ARP PRE {names[0]}"
    eng.handle(EncoderEvent(3, cfg.arp.raw_per_gate_step, 0), 0)  # GATE retouché
    assert eng.arp_preset_shown is None and eng.arp_preset == names[0]
    other = Engine(cfg)
    other.restore(Session.model_validate(eng.snapshot().model_dump()))
    assert other.arp_preset == names[0] and other.arp_gate == eng.arp_gate
    other.restore(Session(arp_preset="DISPARU"))
    assert other.arp_preset == names[0]


def test_arp_inversion_moves_the_low_notes_up_and_fix_holds_the_register(cfg: Config) -> None:
    """Encodeur 5 INV, PATTERN tenu. `1` : la fondamentale passe au-dessus. `FIX` sous une
    progression : les accords restent dans l'octave au-dessus du pad tenu."""
    eng = arp(cfg, running_clock(300))
    eng.group = next(i for i, lay in enumerate(cfg.layouts) if lay.name == "Aeolian")
    eng.division, eng.arp_chord = "1/4", "tri"
    step = cfg.arp.raw_per_choice
    btn(eng, "PATTERN", t=0)
    eng.handle(EncoderEvent(5, step, 0), 0)
    assert eng.arp_view()[4] == ("INV", "1") and eng.last_control == "ARP INV 1"
    eng.handle(EncoderEvent(5, 99 * step, 0), 0)
    assert eng.arp_view()[4] == ("INV", "FIX") and eng._arp_current().inversion == "fix"
    btn(eng, "PATTERN", False, t=SECOND)
    eng.arp_inversion, root = "1", eng.target(1)[1]
    first = press(eng, 1 * TICK, pad=_index(1))
    played = _ons(first) + [n for _, n, _ in _arp_notes(eng, (24, 48))]
    assert played == [root + 3, root + 7, root + 12]  # do mineur, premier renversement
    eng.arp_inversion, eng.arp_progression, eng.arp_bars = "fix", "1637", "1/2"
    played = [n for _, n, _ in _arp_notes(eng, range(72, 216, 24))]
    assert played == [
        root,  # 6 : la bémol majeur ramené au-dessus du pad (do mib lab), une note
        *[root + 3, root + 7],  # 3 : mi bémol majeur
        *[root + 2, root + 5],  # 7 : si bémol majeur, ré en bas (ré fa sib)
        root,  # 1 : do mineur
    ]
    other = Engine(cfg)
    other.restore(Session.model_validate(eng.snapshot().model_dump()))
    assert other.arp_inversion == "fix"
    other.restore(Session(arp_inversion="3"))
    assert other.arp_inversion == "fix"


def test_arp_bank_pads_recall_and_shift_saves(cfg: Config) -> None:
    """PATTERN tenu : pad n = rappel de l'emplacement n, SHIFT + pad n = sauvegarde des
    réglages courants ; les pads ne jouent pas, le relâché de PATTERN ne sort pas du mode."""
    eng = arp(cfg)
    names = list(cfg.arp.presets)
    btn(eng, "PATTERN", t=SECOND)

    def tap(pad: int, t: int) -> None:
        assert press(eng, t, pad=_index(pad)) == []
        eng.handle(PadEvent(_index(pad), False, 0), t + MS)

    assert press(eng, SECOND, pad=_index(2)) == [] and eng.arp_preset_shown == names[1]
    eng.handle(PadEvent(_index(2), False, 0), SECOND + MS)
    assert eng._arp_notes == {}  # pas de note dans l'arpège
    dim = eng.leds().pads
    assert dim[_index(2)] == cfg.leds.preset and dim[_index(16)] == (0, 0, 0)  # courant, vide
    assert (0, 0, 0) != dim[_index(1)] != cfg.leds.preset  # occupé : faible
    tap(16, 2 * SECOND)  # emplacement vide : rien ne change
    assert eng.arp_preset_shown == names[1] and eng.last_control == "ARP PRE 16 empty"
    eng.handle(EncoderEvent(3, -cfg.arp.raw_per_gate_step, 0), 0)  # réglage à l'oreille
    mine = (eng.arp_order, eng.arp_octaves, eng.arp_gate, eng.division, eng.arp_motif)
    btn(eng, "SHIFT", t=3 * SECOND)
    tap(9, 3 * SECOND)
    btn(eng, "SHIFT", False, t=3 * SECOND)
    assert eng.arp_bank_dirty and list(eng.arp_user) == [9]
    assert eng.arp_preset_shown == "U09" and eng.last_control == "ARP PRE U09 saved"
    tap(1, 4 * SECOND)
    assert eng.arp_preset_shown == names[0]
    tap(9, 5 * SECOND)
    assert (eng.arp_order, eng.arp_octaves, eng.arp_gate, eng.division, eng.arp_motif) == mine
    btn(eng, "PATTERN", False, t=5 * SECOND + 100 * MS)
    assert eng.arp  # un rappel compte comme un réglage


def test_arp_bank_saved_slot_wins_over_config(cfg: Config) -> None:
    eng = arp(cfg)
    names = list(cfg.arp.presets)
    eng.arp_user = {1: cfg.arp.presets[names[3]], 12: cfg.arp.presets[names[4]]}
    assert list(eng.arp_bank) == ["U01", *names[1:], "U12"]
    btn(eng, "PATTERN", t=SECOND)
    press(eng, SECOND, pad=_index(1))
    assert eng.arp_preset_shown == "U01" and eng.arp_motif == cfg.arp.presets[names[3]].motif
    press(eng, 2 * SECOND, pad=_index(12))
    assert eng.arp_preset_shown == "U12"
    other = Engine(cfg)
    other.arp_user = dict(eng.arp_user)
    other.restore(Session.model_validate(eng.snapshot().model_dump()))
    assert other.arp_preset_shown == "U12"


def test_arp_chord_one_pad_plays_a_chord_in_the_scale(cfg: Config) -> None:
    """Encodeur 6 CHD, PATTERN tenu : un pad tenu donne son accord, pris dans la gamme du
    clavier ; gardé dans les presets et la session."""
    eng = arp(cfg)
    eng.group = next(i for i, lay in enumerate(cfg.layouts) if lay.name == "Aeolian")
    btn(eng, "PATTERN", t=SECOND)
    eng.handle(EncoderEvent(6, cfg.arp.raw_per_choice, 0), 0)
    assert eng.arp_chord == "tri" and eng.last_control == "ARP CHD TRI"
    btn(eng, "PATTERN", False, t=2 * SECOND)
    root = eng.target(1)[1]  # do : do mi bémol sol en éolien
    first = press(eng, 13 * TICK, pad=_index(1))
    played = _ons(first) + [n for _, n, _ in _arp_notes(eng, (18, 24, 30))]
    assert played == [root, root + 3, root + 7, root]
    eng.arp_chord = "7th"
    assert [n for _, n, _ in _arp_notes(eng, (36, 42, 48, 54))] == [
        root,
        root + 3,
        root + 7,
        root + 10,
    ]
    assert eng._arp_current().chord == "7th"
    other = Engine(cfg)
    other.restore(Session.model_validate(eng.snapshot().model_dump()))
    assert other.arp_chord == "7th"
    other.restore(Session(arp_chord="jazz"))
    assert other.arp_chord == "7th"


def test_arp_progression_moves_the_held_pad_through_the_scale(cfg: Config) -> None:
    """PRG 1637, BAR 1/2, sans accord : le pad tenu suit les degrés, un par demi-mesure
    (48 ticks), calé sur le transport ; 6 et 7 passent sous le pad."""
    eng = arp(cfg, running_clock(300))
    eng.group = next(i for i, lay in enumerate(cfg.layouts) if lay.name == "Aeolian")
    eng.division, eng.arp_progression, eng.arp_bars = "1/4", "1637", "1/2"
    root = eng.target(1)[1]  # do éolien
    first = press(eng, 1 * TICK, pad=_index(1))  # position 0 : degré 1
    played = _ons(first) + [n for _, n, _ in _arp_notes(eng, range(24, 216, 24))]
    assert played == [
        *[root] * 2,  # 1
        *[root - 4] * 2,  # 6 : la bémol, sous le pad
        *[root + 3] * 2,  # 3 : mi bémol
        *[root - 2] * 2,  # 7 : si bémol, sous le pad
        root,  # la boucle reprend
    ]
    assert eng._arp_current().progression == "1637"
    other = Engine(cfg)
    other.restore(Session.model_validate(eng.snapshot().model_dump()))
    assert (other.arp_progression, other.arp_bars) == ("1637", "1/2")
    other.restore(Session(arp_progression="2514", arp_bars="16"))
    assert (other.arp_progression, other.arp_bars) == ("1637", "1/2")


def test_arp_progression_restarts_the_chord_on_each_change(cfg: Config) -> None:
    eng = arp(cfg, running_clock(200))
    eng.group = next(i for i, lay in enumerate(cfg.layouts) if lay.name == "Aeolian")
    eng.division, eng.arp_progression, eng.arp_bars, eng.arp_chord = "1/4", "1637", "1/2", "tri"
    root = eng.target(1)[1]
    first = press(eng, 1 * TICK, pad=_index(1))
    played = _ons(first) + [n for _, n, _ in _arp_notes(eng, range(24, 120, 24))]
    # do mineur (2 notes), puis la bémol majeur depuis sa fondamentale
    assert played == [root, root + 3, root - 4, root, root + 3]


def test_arp_now_follows_the_chord_of_the_progression(cfg: Config) -> None:
    """Accord en cours pour l'écran : degrés, rang, notes sur le premier pad tenu ; rien
    sans progression, ni une fois l'arpège sorti."""
    eng = arp(cfg, running_clock(200))
    eng.group = next(i for i, lay in enumerate(cfg.layouts) if lay.name == "Aeolian")
    eng.division, eng.arp_bars, eng.arp_chord = "1/4", "1/2", "tri"
    root = eng.target(1)[1]
    assert eng.arp_now is None
    press(eng, 1 * TICK, pad=_index(1))
    assert eng.arp_now is None  # PRG OFF
    eng.arp_progression = "1637"
    _arp_notes(eng, range(24, 72, 24))  # jusqu'au 2e accord
    assert eng.arp_now == ([1, 6, 3, 7], 1, [root - 4, root, root + 3])
    eng._leave_arp()
    assert eng.arp_now is None


def test_fast_encoder_gesture_travels_further(cfg: Config) -> None:
    """Accélération (`encoders.accel`) : la même rotation va plus loin en geste rapide."""
    slow, fast = Engine(cfg), Engine(cfg)
    for i in range(8):
        slow.handle(EncoderEvent(1, CC_STEP, 0), i * APART)
        fast.handle(EncoderEvent(1, CC_STEP, 0), i * 2 * MS)
    cc = slow.faders.page[0][1]
    assert slow.faders.value(1, cc) == 64 + 8
    assert fast.faders.value(1, cc) > 64 + 16


def test_fx_encoder_is_global_and_capped(cfg: Config) -> None:
    """FBK : feedback du délai, CC 24 sur FX CONTROL CH (canal 9), plafonné à 125."""
    from mr_brain.engine import ControlChange

    eng = Engine(cfg)
    btn(eng, "BROWSE_RIGHT")  # page 2, encodeur 8 = FBK
    eng.track = 4
    assert eng.handle(EncoderEvent(8, CC_STEP, 0), 0) == [(0, ControlChange(8, 24, 65))]
    assert eng.last_control == "FX FBK 65"
    eng.track = 2  # même valeur quelle que soit la track
    assert eng.faders.view(2)[7].value == 65
    out = eng.handle(EncoderEvent(8, 100 * CC_STEP, 0), APART)
    assert out == [(APART, ControlChange(8, 24, 125))]  # plafond
    assert eng.handle(EncoderEvent(8, CC_STEP, 0), 2 * APART) == []
    eng.on_control_change(8, 24, 40)  # FDBK tourné sur la DT2 : appris, track inchangée
    assert eng.track == 2 and eng.faders.view(2)[7].value == 40
    eng.on_control_change(3, 24, 90)  # CC 24 d'une track : pas le feedback
    assert eng.faders.view(2)[7].value == 40


def test_fx_encoder_sent_once_for_a_solo_group(cfg: Config) -> None:
    from mr_brain.engine import ControlChange

    eng = Engine(cfg)
    btn(eng, "BROWSE_RIGHT")
    btn(eng, "SOLO")
    for pad_index in (PAD7, 0):
        eng.handle(PadEvent(pad_index, True, 2000), 0)
        eng.handle(PadEvent(pad_index, False, 0), 10 * MS)
    assert len(eng.perform_tracks) == 2
    out = eng.handle(EncoderEvent(8, CC_STEP, 0), APART)
    assert out == [(APART, ControlChange(8, 24, 65))]


# --- boucle de gestes (slice 22) ------------------------------------------------

PADS = {pad_label(i): i for i in range(16)}  # pad 1-16 → index HID
BAR = 96
SUB = 16  # appels du moteur par tick d'horloge (un par ms environ, comme la boucle de la CLI)


class Bench:
    """Moteur sous horloge simulée, sans trou : `to(k)` joue tous les ticks jusqu'à `k`."""

    def __init__(self, cfg: Config, bars: int = 1) -> None:
        self.eng = Engine(cfg, running_clock(30))
        self.at = 29  # dernier tick joué
        eng = self.eng
        btn(eng, "REC", True)
        btn(eng, f"DISPLAY_{(1, 2, 4, 8).index(bars) + 1}", True)
        btn(eng, f"DISPLAY_{(1, 2, 4, 8).index(bars) + 1}", False)
        btn(eng, "REC", False)
        assert eng.loop is None and eng.loop_bars == bars  # REC tenu a réglé la longueur
        self.tap("REC")  # armée au tick 29 : la boucle part au tick 96
        assert eng.loop_tag == "ARM"

    @property
    def now(self) -> int:
        return self.at * TICK

    def to(self, tick: int) -> list[Timed]:
        out: list[Timed] = []
        for k in range(self.at + 1, tick + 1):
            self.eng.clock.tick(k * TICK)
            for j in range(SUB):
                out += self.eng.tick(k * TICK + j * TICK // SUB)
        self.at = max(self.at, tick)
        return out

    def tap(self, name: str) -> None:
        btn(self.eng, name, True, self.now)
        btn(self.eng, name, False, self.now)

    def hit(self, tick: int, pad: int = 1) -> list[Timed]:
        return self.to(tick) + press(self.eng, self.now, pad=PADS[pad])

    def lift(self, tick: int, pad: int = 1) -> list[Timed]:
        return self.to(tick) + self.eng.handle(PadEvent(PADS[pad], False, 0), self.now)

    def turn(self, tick: int, encoder: int = 1) -> list[Timed]:
        return self.to(tick) + self.eng.handle(EncoderEvent(encoder, CC_STEP, 0), self.now)

    def shift_pad(self, pad: int) -> list[Timed]:
        """SHIFT + pad, relâchés."""
        btn(self.eng, "SHIFT", True, self.now)
        out = self.eng.handle(PadEvent(PADS[pad], True, 2500), self.now)
        out += self.eng.handle(PadEvent(PADS[pad], False, 0), self.now)
        btn(self.eng, "SHIFT", False, self.now)
        return out


def ons(out: list[Timed]) -> list[int]:
    return [t for t, m in out if isinstance(m, NoteOn)]


def offs(out: list[Timed]) -> list[int]:
    return [t for t, m in out if isinstance(m, NoteOff)]


def test_loop_replays_a_note_at_the_same_place_each_lap(cfg: Config) -> None:
    b = Bench(cfg)
    b.to(100)
    assert b.eng.loop_tag == "REC"
    played = b.hit(108) + b.lift(120)  # pas 12 de la boucle : immédiat
    (first,), (first_off,) = ons(played), offs(played)
    out = b.to(96 * 4 + 90)
    assert ons(out) == pytest.approx([first + n * BAR * TICK for n in (1, 2, 3)], abs=1000)
    assert offs(out) == pytest.approx([first_off + n * BAR * TICK for n in (1, 2, 3)], abs=1000)
    assert b.eng.loop_bar == (1, 1)


def test_loop_needs_running_transport_and_rec_cancels_when_empty(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "REC", True)
    btn(eng, "REC", False)
    assert eng.loop is None and eng.last_control == "REC: start the DT2 first"
    b = Bench(cfg)
    b.to(40)
    b.tap("REC")  # encore armée, rien de joué
    assert b.eng.loop is None and b.eng.loop_tag is None


def test_loop_play_does_not_record_and_overdub_adds(cfg: Config) -> None:
    b = Bench(cfg)
    b.hit(108)
    b.lift(112)
    b.to(192)
    b.tap("REC")  # lecture seule
    assert b.eng.loop_tag == "LOOP"
    b.hit(230, pad=2)
    b.lift(234, pad=2)
    assert b.eng.loop is not None and len(b.eng.loop.gestures) == 1
    b.to(288)
    b.tap("REC")  # overdub
    b.hit(330, pad=2)
    b.lift(334, pad=2)
    assert len(b.eng.loop.gestures) == 2
    b.to(383)
    out = b.to(96 * 5 - 2)  # tour suivant : les deux notes
    assert len(ons(out)) == 2 and len(offs(out)) == 2


def test_loop_undo_cuts_the_held_note_and_redo_brings_it_back(cfg: Config) -> None:
    b = Bench(cfg)
    b.hit(108)
    b.lift(170)  # note longue, pas 12 à 74
    b.to(192 + 40)  # tour suivant, la boucle tient la note
    assert b.shift_pad(1) == []  # SHIFT + pad 1 ne joue pas
    assert b.eng.last_control == "UNDO pad T01"
    out = b.to(288 + 95)
    assert len(offs(out)) == 1 and offs(out)[0] < 234 * TICK  # coupée tout de suite
    assert ons(out) == []  # et plus rejouée
    b.shift_pad(1)
    assert b.eng.last_control == "nothing to undo"
    b.shift_pad(2)
    assert b.eng.last_control == "REDO pad T01"
    out = b.to(400)  # au-delà de l'anti-rebond du pad
    b.shift_pad(2)
    assert b.eng.last_control == "nothing to redo"
    out += b.to(479)
    assert len(ons(out)) == 1 and len(offs(out)) == 1


def test_shift_pad_plays_without_loop(cfg: Config) -> None:
    eng = Engine(cfg, running_clock())
    btn(eng, "SHIFT", True)
    assert ons(press(eng, 30 * TICK))


def test_loop_pad_held_over_the_wrap_is_released_in_the_loop(cfg: Config) -> None:
    b = Bench(cfg)
    b.hit(150)
    b.lift(200)  # tenu à travers le bouclage (tick 192)
    b.to(96 * 3 - 1)
    out = b.to(96 * 6 - 1)  # trois tours
    assert len(ons(out)) == len(offs(out)) == 3
    for on, off in zip(ons(out), offs(out), strict=True):
        assert on < off <= on + 42 * TICK  # relâchée au bouclage : pas 54 à 96


def test_loop_stop_cuts_notes_start_rewinds_and_erase_empties(cfg: Config) -> None:
    b = Bench(cfg)
    played = b.hit(108)
    b.lift(170)
    b.to(230)
    b.eng.clock.stop(b.now)
    b.eng.on_stop()
    out = b.eng.tick(b.now + MS)
    assert len(offs(out)) == 1
    assert b.eng.loop_state == "play" and b.eng.loop_tag is None
    b.eng.clock.start(b.now + 2 * MS)
    b.eng.on_start()
    out = b.to(230 + 60)  # Start : le tick 231 est la position 0, la boucle repart de son début
    assert ons(out) == pytest.approx([ons(played)[0] + (231 - 96) * TICK], abs=1000)
    b.tap("ERASE")
    assert b.eng.loop is None and b.eng.last_control == "LOOP erased"
    out = b.to(500)
    assert len(offs(out)) == 1 and ons(out) == []
    b.shift_pad(1)  # plus de boucle : SHIFT + pad 1 rejoue la note


def test_loop_replays_encoder_as_one_gesture_and_hand_wins_for_the_lap(cfg: Config) -> None:
    b = Bench(cfg)
    b.eng.track = 10
    sent: list[Timed] = []
    for k in range(4):  # un mouvement continu
        sent += b.turn(100 + k)
    assert b.eng.loop is not None and len(b.eng.loop.gestures) == 1
    sent += b.turn(140)  # 300 ms plus tard : autre geste
    assert len(b.eng.loop.gestures) == 2
    assert len(sent) == 5
    assert b.to(191) == []
    out = b.to(287)
    assert [m for _, m in out] == [m for _, m in sent]  # mêmes valeurs, au tour suivant
    b.turn(290)  # la main reprend le paramètre
    assert b.to(383) == []  # la boucle se tait jusqu'à la fin du tour
    # le geste de la main (pas 2) n'a couvert aucune valeur des anciens : tout rejoue
    assert len(b.to(479)) == 6
    b.shift_pad(1)
    assert b.eng.last_control == "UNDO LVL T10"


def test_loop_restores_arp_settings_at_each_lap(cfg: Config) -> None:
    b = Bench(cfg, bars=2)
    eng = b.eng
    btn(eng, "PATTERN", True)  # ARPG
    btn(eng, "PATTERN", False, t=SECOND)
    start = eng.division
    b.to(96 + 100)
    changed = "1/8" if start != "1/8" else "1/8T"
    set_division(eng, changed, b.now)  # division changée en mesure 2
    assert changed != start and eng.loop is not None
    assert eng.loop.gestures[-1].label == f"DIV {changed}"
    b.to(96 + 192 + 50)
    assert eng.division == start  # nouveau tour : photo de départ
    b.to(96 + 192 + 110)
    assert eng.division == changed  # rejouée à sa place
    b.shift_pad(1)
    assert eng.last_control == f"UNDO DIV {changed}"
    b.to(96 + 384 + 110)
    assert eng.division == changed  # annulé : plus rien ne ramène la division


def test_loop_replays_arp_pads(cfg: Config) -> None:
    b = Bench(cfg)
    btn(b.eng, "PATTERN", True)
    btn(b.eng, "PATTERN", False, t=SECOND)
    played = b.hit(108) + b.lift(150) + b.to(191)
    first = ons(played)
    assert len(first) >= 4
    out = b.to(287)
    # l'entrée du pad est appliquée à son passage, à un appel du moteur près
    assert ons(out) == pytest.approx([t + BAR * TICK for t in first], abs=1.2 * MS)
    assert len(offs(out)) == len(ons(out))
    assert b.eng.last_played is not None and b.eng.last_played[0] == 1  # pad d'origine


def test_loop_rec_led_and_screen_tag(cfg: Config) -> None:
    b = Bench(cfg)
    eng = b.eng
    assert eng.screen_tag == "ARM"
    b.to(100)
    assert eng.leds().buttons["REC"] == LED_MAX and eng.screen_tag == "REC"
    btn(eng, "MUTE", True)
    assert eng.screen_tag == "MUTE"
    btn(eng, "MUTE", False)
    b.hit(101)
    b.lift(104)
    b.tap("REC")
    assert 0 < eng.leds().buttons["REC"] < LED_MAX and eng.screen_tag == "LOOP"
    btn(eng, "REC", True)
    btn(eng, "DISPLAY_2", True)
    btn(eng, "REC", False)
    assert eng.last_control == "LOOP length: ERASE first" and eng.loop_state == "play"


def test_shift_rec_cuts_the_loop_and_brings_it_back(cfg: Config) -> None:
    b = Bench(cfg)
    eng = b.eng
    b.hit(100)
    b.lift(110)
    b.tap("REC")  # lecture seule
    assert ons(b.to(200)) != []  # tour 2 : la note est rejouée
    btn(eng, "SHIFT", True, b.now)
    b.tap("REC")
    btn(eng, "SHIFT", False, b.now)
    assert eng.loop_state == "off" and eng.screen_tag == "OFF" and eng.loop is not None
    assert eng.leds().buttons["REC"] == 0 and eng.last_control == "LOOP off"
    assert ons(b.to(400)) == []  # coupée : plus rien, la boucle reste
    b.tap("REC")  # REC seul la relance aussi, à la mesure suivante (tick 480), de son début
    assert eng.loop_tag == "LOOP" and eng.last_control == "LOOP on"
    assert ons(b.to(479)) == []
    assert len(ons(b.to(500))) == 1  # la note du tick 100 - 96 = 4, rejouée au tick 484


def test_shift_rec_without_a_loop_does_nothing(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(30))
    btn(eng, "SHIFT", True)
    btn(eng, "REC", True)
    btn(eng, "REC", False)
    btn(eng, "SHIFT", False)
    assert eng.loop is None and eng.last_control == "no loop"


# --- slice 25.A : journal de session ---------------------------------------------


class Tape:
    """Prise du journal : garde (événement, ticks, contenu)."""

    def __init__(self, eng: Engine) -> None:
        self.rows: list[tuple[str, int | None, dict[str, object]]] = []
        eng.journal = lambda kind, ticks, fields: self.rows.append((kind, ticks, fields))

    def of(self, kind: str) -> list[dict[str, object]]:
        return [fields for k, _, fields in self.rows if k == kind]


def test_rec_at_selection_arms_the_session_not_the_loop(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, catalog=_catalog(project))
    eng.open_selection()
    btn(eng, "REC")
    btn(eng, "REC", False)
    assert eng.armed == {"solaris"} and eng.armed_dirty
    assert eng.loop is None and eng.loop_state == "idle"  # la boucle de gestes n'a pas bougé
    assert eng.leds().buttons["REC"] > 0
    btn(eng, "REC")
    btn(eng, "REC", False)
    assert eng.armed == set() and eng.leds().buttons["REC"] == 0


def test_rec_at_selection_ignores_an_invalid_project(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, catalog=_catalog(project))
    eng.open_selection()
    assert eng.selector is not None
    eng.selector.scroll(-1)  # « broken »
    btn(eng, "REC")
    assert eng.armed == set() and not eng.armed_dirty


def test_journal_is_silent_without_a_sink(cfg: Config) -> None:
    eng = Engine(cfg)
    assert not eng.recording
    assert press(eng, 0)  # la note part, rien n'est noté ni ne lève


def test_journal_notes_hand_played_note_with_position(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(30))
    tape = Tape(eng)
    assert eng.recording
    press(eng, 20 * TICK)
    (note,) = tape.of("note")
    assert note["src"] == "mk2" and note["vel"] and note["track"]
    assert tape.rows[-1][1] == 29  # ticks depuis le Start


def test_journal_tells_mute_origins_apart(cfg: Config) -> None:
    eng = Engine(cfg)
    tape = Tape(eng)
    btn(eng, "MUTE")
    eng.handle(PadEvent(PAD1, True, 3000), 0)
    track = int(str(tape.of("mute")[0]["track"]))
    eng.on_control_change(track - 1, eng.faders.mute_cc, 0)  # rouvert sur la DT2
    assert tape.of("mute") == [
        {"track": track, "on": True, "scope": "seq", "src": "mk2"},
        {"track": track, "on": False, "scope": "pattern", "src": "dt2"},
    ]
    assert tape.of("cc") == []  # un mute n'est pas compté comme un CC


def test_journal_notes_dt2_global_mute_without_led_or_track(cfg: Config) -> None:
    eng = Engine(cfg)
    tape = Tape(eng)
    assert eng.faders.mute_cc == 110  # la MK2 joue le mute de pattern
    other = eng.track % 8 + 1
    eng.on_control_change(other - 1, 94, 1)  # mute global sur la DT2
    assert tape.of("mute") == [{"track": other, "on": True, "scope": "global", "src": "dt2"}]
    assert tape.of("cc") == [] and eng.track != other and not eng.faders.muted.get(other)


def test_pattern_change_forgets_mutes(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.on_control_change(2, eng.faders.mute_cc, 1)
    assert eng.faders.muted.get(3)
    eng.on_program_change(17)
    assert 3 not in eng.faders.muted  # jamais joué : inconnu, la DT2 n'envoie rien
    eng.on_program_change(18)
    eng.on_control_change(4, eng.faders.mute_cc, 1)
    eng.on_program_change(17)
    eng.on_program_change(18)
    assert eng.faders.muted == {5: True}  # pattern retrouvé : ses mutes vus reviennent


def test_mute_leds_show_the_seq_mutes_not_those_of_the_dt2(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.on_control_change(1, eng.faders.mute_cc, 1)  # track 2 : mutée sur la DT2
    btn(eng, "MUTE")
    eng.handle(PadEvent(PAD1, True, 2500), 0)  # track 1 : séquence mutée
    pads = {pad_label(i): rgb for i, rgb in enumerate(eng.leds().pads)}
    assert pads[1] == (0, 0, 0)
    assert pads[2] == cfg.track_colors[2] and pads[3] == cfg.track_colors[3]  # 40.K
    assert eng.faders.muted[2]  # le mute de la DT2 reste lu, pour l'écran


def test_journal_gesture_followed_from_dt2_names_its_source(cfg: Config) -> None:
    eng = Engine(cfg)
    tape = Tape(eng)
    other = eng.track % 8 + 1
    eng.on_control_change(other - 1, 74, 99)  # la DT2 sélectionne une autre track
    assert tape.of("geste")[-1]["src"] == "dt2" and tape.of("geste")[-1]["track"] == other


def test_journal_notes_cc_from_mk2_and_dt2(cfg: Config) -> None:
    eng = Engine(cfg)
    tape = Tape(eng)
    eng.handle(EncoderEvent(1, 4 * CC_STEP, 0), 0)
    eng.on_control_change(eng.track - 1, 74, 99)
    sources = [(row["src"], row["track"]) for row in tape.of("cc")]
    assert sources == [("mk2", eng.track), ("dt2", eng.track)]
    assert tape.of("cc")[1]["param"] == 74 and tape.of("cc")[1]["value"] == 99


def test_journal_notes_transport_pattern_and_bars(cfg: Config, project: Project) -> None:
    eng = Engine(cfg, ClockTracker(), project)
    tape = Tape(eng)
    eng.clock.start(0)
    eng.on_start()
    eng.on_program_change(16 + 2)  # B03
    advance(eng, 0, 2 * 96 + 2)
    eng.clock.stop(300 * TICK)
    eng.on_stop()
    assert [row["action"] for row in tape.of("transport")] == ["start", "stop"]
    assert tape.of("pattern") == [{"pattern": "B03", "bank": "B", "program": 18}]
    bars = tape.of("bar")
    assert [bar["n"] for bar in bars] == [3]  # `advance` ne lit l'état qu'à son dernier tick
    assert bars[0]["length"] == eng.phrase.length and bars[0]["bpm"]


def test_journal_notes_a_gesture_only_when_settings_change(cfg: Config) -> None:
    eng = Engine(cfg)
    tape = Tape(eng)
    btn(eng, "PATTERN")  # MPC → ARPG
    btn(eng, "PATTERN", False)  # relâché : rien ne change
    btn(eng, "SHIFT")
    btn(eng, "SHIFT", False)
    gestures = tape.of("geste")
    assert len(gestures) == 1
    assert gestures[0]["mode"] == eng.mode_name and gestures[0]["src"] == "mk2"
    btn(eng, "GRID")
    assert tape.of("geste")[-1]["quantize"] == eng.quantize and len(tape.of("geste")) == 2


def test_journal_notes_repeat_notes_as_repeat(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(30))
    tape = Tape(eng)
    btn(eng, "NOTE_REPEAT")
    press(eng, 20 * TICK)
    advance(eng, 30, 60)
    assert {str(row["src"]) for row in tape.of("note")} == {"repeat"}


# --- séquenceur : mode ASEQ (slice 30.A) -----------------------------------------

SIXTEENTH = 6  # ticks d'une double croche


def _nav(eng: Engine, t: int = 0) -> None:
    """SHIFT + PATTERN : entre en ASEQ (36.A ; NAVIGATE avant)."""
    btn(eng, "SHIFT", t=t)
    btn(eng, "PATTERN", t=t)
    btn(eng, "PATTERN", False, t=t)
    btn(eng, "SHIFT", False, t=t)


def aseq(cfg: Config) -> tuple[Engine, int]:
    """Do éolien tenu en ARPG (joué à la position 0), puis NAVIGATE : (moteur, note)."""
    eng = arp(cfg, running_clock(300))
    eng.group = next(i for i, lay in enumerate(cfg.layouts) if lay.name == "Aeolian")
    root = eng.target(1)[1]
    assert _ons(press(eng, 1 * TICK, pad=_index(1))) == [root]
    _nav(eng)
    eng.handle(PadEvent(_index(1), False, 0), 2 * TICK)  # relâché : la note reste tenue
    return eng, root


def _tap(eng: Engine, pad: int, t: int = 0) -> None:
    eng.handle(PadEvent(_index(pad), True, 3000), t)
    eng.handle(PadEvent(_index(pad), False, 0), t + 100 * MS)


def _steps(eng: Engine, first: int, last: int) -> dict[int, int]:
    """Note jouée par pas de la division, du pas `first` au pas `last` compris."""
    played = _arp_notes(eng, range(first * SIXTEENTH, (last + 1) * SIXTEENTH, SIXTEENTH))
    return {round(pos / SIXTEENTH): note for pos, note, _ in played}


def test_navigate_enters_aseq_and_comes_back_with_the_notes_held(cfg: Config) -> None:
    eng, root = aseq(cfg)
    assert eng.mode_name == "ASEQ" and eng.arp_hold and eng.seq_menu
    assert eng.leds().buttons["PATTERN"] == LED_MAX
    assert 0 < eng.leds().buttons["NAVIGATE"] < LED_MAX  # plus un mode : tenu, le clavier
    btn(eng, "NOTE_REPEAT")  # sans effet : notes toujours maintenues
    assert eng.arp_hold
    btn(eng, "PATTERN", t=SECOND)  # tenu : la config, le mode reste
    btn(eng, "PATTERN", False, t=2 * SECOND)
    assert eng.mode_name == "ASEQ"
    assert _steps(eng, 1, 2) == {1: root, 2: root}
    btn(eng, "PATTERN", t=3 * SECOND)  # 36.A, appui bref sans réglage : ARPG, notes gardées
    btn(eng, "PATTERN", False, t=3 * SECOND + 100 * MS)
    assert eng.mode_name == "ARPG" and eng.arp_hold and not eng.aseq
    assert _steps(eng, 3, 4) == {3: root, 4: root}  # l'arpège continue
    _nav(eng)
    assert eng.mode_name == "ASEQ"
    keys(eng)  # la séquence reste en fond
    assert eng.mode_name == "KEYS" and eng.aseq and eng.background
    assert _steps(eng, 5, 6) == {5: root, 6: root}
    assert eng.leds().buttons["NAVIGATE"] == 0


def test_navigate_from_mpc_without_notes_asks_for_them(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(80))
    _nav(eng)
    assert eng.mode_name == "ASEQ" and eng.last_control == "NOTES ?"
    assert eng.tick(40 * TICK) == []


def test_a_tapped_step_goes_silent_and_comes_back(cfg: Config) -> None:
    """Pad 14 = pas 2. Éteint, il se tait au tour suivant aussi ; rallumé, il revient."""
    eng, root = aseq(cfg)
    _tap(eng, 14)
    assert not eng.seq.on[1] and eng.last_control == "STEP 2 OFF"
    assert _steps(eng, 1, 18) == {n: root for n in range(2, 19) if n != 17}
    _tap(eng, 14)
    assert eng.seq.on[1]
    assert _steps(eng, 19, 34)[33] == root


def test_a_held_pad_sets_its_offset_in_scale_degrees(cfg: Config) -> None:
    """Pad 9 = pas 5, tenu, encodeur 1 de deux crans : deux degrés au-dessus (do, mi bémol
    en éolien). Le pas reste allumé, les autres ne bougent pas."""
    eng, root = aseq(cfg)
    step = cfg.arp.raw_per_choice
    eng.handle(PadEvent(_index(9), True, 3000), 0)
    assert eng.handle(EncoderEvent(1, 2 * step, 0), 50 * MS) == []
    assert eng.seq_view()[0] == ("OFS5", "+2") and eng.last_control == "STEP 5 OFS5 +2"
    eng.handle(PadEvent(_index(9), False, 0), 100 * MS)  # bref, mais un réglage a été fait
    assert eng.seq.on[4] and eng.seq_view()[0] == ("LEN", "16")
    assert _steps(eng, 1, 20) == {n: root + 3 if n in (4, 20) else root for n in range(1, 21)}


def test_a_long_hold_without_turning_leaves_the_step_alone(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    eng.handle(PadEvent(_index(9), True, 3000), 0)
    eng.handle(PadEvent(_index(9), False, 0), SECOND)
    assert eng.seq.on[4]


def test_len_loops_the_rhythm_against_the_bar(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    _tap(eng, 14)  # pas 2 éteint
    eng.handle(EncoderEvent(1, -6 * cfg.arp.raw_per_choice, 0), SECOND)
    assert eng.seq.length == 10 and eng.last_control == "SEQ LEN 10"
    assert sorted(set(range(1, 32)) - set(_steps(eng, 1, 31))) == [1, 11, 21, 31]


def test_olen_amp_and_trs_shape_the_melody(cfg: Config) -> None:
    """OLEN 3 : le décalage du pas 2 revient tous les 3 pas. AMP 0 % : une seule note.
    TRS +1 : toute la ligne un degré plus haut."""
    eng, root = aseq(cfg)
    step = cfg.arp.raw_per_choice
    eng.handle(EncoderEvent(4, 3 * step, 0), 0)
    assert eng.seq.olen == 3 and eng.seq.cycle == 48
    eng.handle(PadEvent(_index(14), True, 3000), SECOND)
    eng.handle(EncoderEvent(1, 4 * step, 0), SECOND)
    eng.handle(PadEvent(_index(14), False, 0), SECOND + 50 * MS)
    assert _steps(eng, 1, 6) == {1: root + 7, 2: root, 3: root, 4: root + 7, 5: root, 6: root}
    eng.handle(EncoderEvent(8, -20 * step, 0), 2 * SECOND)
    assert eng.seq.amp == 0 and set(_steps(eng, 7, 12).values()) == {root}
    eng.handle(EncoderEvent(7, step, 0), 3 * SECOND)
    assert eng.last_control == "SEQ TRS +1" and set(_steps(eng, 13, 18).values()) == {root + 2}


def test_aseq_pads_show_the_steps_and_the_playhead(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    _tap(eng, 14)
    eng.handle(EncoderEvent(1, -4 * cfg.arp.raw_per_choice, 0), SECOND)  # LEN 12
    _steps(eng, 1, 3)  # la lecture est au pas 4 (pad 16)
    pads = eng.leds().pads
    color = cfg.track_colors[eng.track]
    assert pads[_index(13)] == color  # allumé
    assert pads[_index(14)] not in (color, (0, 0, 0))  # éteint : couleur faible
    assert pads[_index(16)] == (LED_MAX, LED_MAX, LED_MAX)  # en cours de lecture
    assert pads[_index(1)] == (0, 0, 0)  # pas 13 : au-delà de LEN


def test_browse_leaves_the_seq_page_and_comes_back_after_the_track_pages(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    btn(eng, "BROWSE_RIGHT")
    assert eng.seq_menu and eng.vox_page and eng.last_control == "page VOX"  # 30.G
    btn(eng, "BROWSE_RIGHT")
    assert not eng.seq_menu and eng.last_control == f"page 1/{eng.faders.n_pages}"
    assert eng.handle(EncoderEvent(1, cfg.encoders.raw_per_step, 0), 0) != []  # un CC
    eng.handle(PadEvent(_index(14), True, 3000), SECOND)  # pad tenu : son pas, même ici
    assert eng.handle(EncoderEvent(2, cfg.arp.raw_per_choice, 0), SECOND) == []
    eng.handle(PadEvent(_index(14), False, 0), 2 * SECOND)
    assert eng.seq.typ[1] == "X" and not eng.seq_menu
    for _ in range(eng.faders.n_pages):
        btn(eng, "BROWSE_RIGHT")
    assert eng.seq_menu and eng.last_control == "page SEQ"


# --- séquenceur : réglages par pas (slice 30.B) --------------------------------------


def _hold_turn(eng: Engine, pad: int, encoder: int, clicks: int, t: int = 0) -> None:
    """Pad tenu, encodeur tourné de `clicks` crans, pad relâché."""
    eng.handle(PadEvent(_index(pad), True, 3000), t)
    eng.handle(EncoderEvent(encoder, clicks * eng.cfg.arp.raw_per_choice, 0), t + 50 * MS)
    eng.handle(PadEvent(_index(pad), False, 0), t + 100 * MS)


def _offs(eng: Engine, first: int, last: int) -> list[float]:
    """Positions (en ticks) des note off envoyés du pas `first` au pas `last` compris."""
    offs: list[float] = []
    for k in range(first * SIXTEENTH, (last + 1) * SIXTEENTH, SIXTEENTH):
        offs += [tt / TICK for tt, m in eng.tick(k * TICK - 10 * MS) if isinstance(m, NoteOff)]
    return offs


def test_a_condition_plays_the_step_one_lap_out_of_four(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    _hold_turn(eng, 13, 8, 7)  # pas 1 : 2:4
    assert eng.last_control == "STEP 1 CND 2:4"
    played = _steps(eng, 1, 80)
    assert [n for n in range(16, 81, 16) if n in played] == [16, 80]
    assert all(n in played for n in range(1, 81) if n % 16)


def test_a_chance_of_zero_mutes_the_step_without_switching_it_off(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    _hold_turn(eng, 14, 7, -20)  # pas 2 : 0 %
    assert eng.seq.on[1] and eng.last_control == "STEP 2 PRB 0%"
    assert sorted(set(range(1, 34)) - set(_steps(eng, 1, 33))) == [1, 17, 33]


def test_accent_and_ratchet_are_heard(cfg: Config) -> None:
    """Pas 2 en `X` : à la pression du pad ; pas 3 en `r` : deux coups dans le pas ; les
    pas `x` à `arp.unaccented` %. Le pad accentué passe au blanc."""
    eng, root = aseq(cfg)
    _hold_turn(eng, 14, 2, 1)
    _hold_turn(eng, 15, 2, 2)
    assert eng.seq.typ[1:3] == ["X", "r"] and eng.last_control == "STEP 3 TYP r"
    soft = round(127 * cfg.arp.unaccented / 100)
    played = _arp_notes(eng, range(SIXTEENTH, 4 * SIXTEENTH, SIXTEENTH))
    assert played == [(6, root, 127), (12, root, soft), (15, root, soft), (18, root, soft)]
    pads = eng.leds().pads
    assert pads[_index(14)] not in (cfg.track_colors[eng.track], (0, 0, 0))
    assert pads[_index(14)][0] == pads[_index(14)][1] == pads[_index(14)][2]


def test_a_duration_in_steps_holds_until_a_lit_step_cuts_it(cfg: Config) -> None:
    """Pas 7 à `4S`, pas 8, 9 et 10 éteints : la note tient jusqu'à l'attaque du 11. Le
    pas 9 rallumé la coupe à 2 pas."""
    eng, _ = aseq(cfg)
    _hold_turn(eng, 11, 3, 13)
    assert eng.last_control == "STEP 7 DUR 4S"
    for pad in (12, 5, 6):
        _tap(eng, pad)
    offs = _offs(eng, 1, 16)  # pas 7 à la position 36, pas 11 à la position 60
    assert not [o for o in offs if 39 < o <= 59] and [o for o in offs if 59 < o <= 60]
    _tap(eng, 5, 16 * SIXTEENTH * TICK)  # pas 9 rallumé : positions 132 (pas 7) et 144 (pas 9)
    offs = _offs(eng, 17, 32)
    assert not [o for o in offs if 135 < o <= 143] and [o for o in offs if 143 < o <= 144]


def test_a_held_pad_makes_its_step_climb_lap_after_lap(cfg: Config) -> None:
    """Slice 30.F. Pad 14 = pas 2, tenu : encodeurs 4 `ACC` +1, 5 `MAX` de 7 à 2, 6 `MOD`.
    Le pas monte d'un degré par tour (do, ré, mi bémol en éolien), puis fait demi-tour ;
    les autres pas restent sur la note tenue."""
    eng, root = aseq(cfg)
    step = cfg.arp.raw_per_choice
    eng.handle(PadEvent(_index(14), True, 3000), 0)
    eng.handle(EncoderEvent(4, step, 0), 20 * MS)
    assert eng.last_control == "STEP 2 ACC +1"
    eng.handle(EncoderEvent(5, -5 * step, 0), 40 * MS)
    assert eng.last_control == "STEP 2 MAX 2"
    eng.handle(EncoderEvent(6, step, 0), 60 * MS)
    assert eng.last_control == "STEP 2 MOD PEND"
    assert eng.seq_view()[3:6] == [("ACC", "+1"), ("MAX", "2"), ("MOD", "PEND")]
    eng.handle(PadEvent(_index(14), False, 0), 100 * MS)
    assert eng.seq.on[1]  # un réglage a été fait : le pas n'a pas basculé
    played = _steps(eng, 1, 81)
    assert [played[1 + 16 * lap] for lap in range(6)] == [
        root, root + 2, root + 3, root + 2, root, root + 2,
    ]  # fmt: skip
    assert {note for n, note in played.items() if n % 16 != 1} == {root}


def test_leaving_the_mode_ends_a_long_note(cfg: Config) -> None:
    eng, root = aseq(cfg)
    _hold_turn(eng, 13, 3, 25)  # pas 1 : 16 pas
    for pad in range(1, 17):
        if pad != 13:
            _tap(eng, pad)
    assert _steps(eng, 1, 17) == {16: root}
    btn(eng, "PATTERN")  # appui bref : ARPG, la séquence ne joue plus
    btn(eng, "PATTERN", False, 100 * MS)
    assert eng.mode_name == "ARPG"
    out = eng.tick(17 * SIXTEENTH * TICK)
    assert [m.note for _, m in out if isinstance(m, NoteOff)] == [root]


def test_erase_resets_a_step_or_the_whole_sequence(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    _hold_turn(eng, 13, 1, 2)
    _hold_turn(eng, 14, 2, 1)
    eng.handle(EncoderEvent(1, -6 * cfg.arp.raw_per_choice, 0), SECOND)
    btn(eng, "ERASE", t=2 * SECOND)
    _tap(eng, 14, 2 * SECOND)  # ERASE tenu + pad : ce pas seulement
    btn(eng, "ERASE", False, t=3 * SECOND)
    assert eng.seq.typ[1] == "x" and eng.seq.on[1] and eng.seq.ofs[0] == 2
    assert eng.seq.length == 10 and eng.last_control == "STEP 2 CLEAR"
    kept = eng.seq
    btn(eng, "ERASE", t=4 * SECOND)
    btn(eng, "ERASE", False, t=4 * SECOND + 100 * MS)  # bref, des notes : elles sortent d'abord
    assert not eng._arp_notes and eng.seq == kept and eng.last_control == "ARP CLEAR"
    assert eng.mode == "ASEQ" and eng.arp_hold
    btn(eng, "ERASE", t=5 * SECOND)
    btn(eng, "ERASE", False, t=5 * SECOND + 100 * MS)  # plus de notes : tout à plat
    assert eng.seq == Sequence() and eng.last_control == "SEQ CLEAR"


def test_duplicate_held_copies_the_first_pad_onto_the_next_ones(cfg: Config) -> None:
    eng, root = aseq(cfg)
    _hold_turn(eng, 13, 1, 2)
    _hold_turn(eng, 13, 2, 1)
    btn(eng, "DUPLICATE")
    for pad in (13, 9, 5, 1):  # pas 1, puis 5, 9 et 13
        _tap(eng, pad)
    btn(eng, "DUPLICATE", False)
    assert [eng.seq.typ[s] for s in (0, 4, 8, 12)] == ["X"] * 4
    assert [eng.seq.ofs[s] for s in (0, 4, 8, 12)] == [2] * 4
    assert all(eng.seq.on) and eng.last_control == "COPY 1 > 13"
    played = _arp_notes(eng, range(SIXTEENTH, 17 * SIXTEENTH, SIXTEENTH))
    assert [(p, n, v) for p, n, v in played if v == 127] == [
        (pos, root + 3, 127) for pos in (24, 48, 72, 96)
    ]


# --- séquenceur : chercher et varier (slice 30.E) ------------------------------------


def test_pls_and_rot_reshape_the_rhythm(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    step = cfg.arp.raw_per_choice
    eng.handle(EncoderEvent(2, -11 * step, 0), 0)
    assert eng.last_control == "SEQ PLS 5" and eng.seq_view()[1] == ("PLS", "5")
    assert sorted(n % 16 + 1 for n in _steps(eng, 16, 31)) == [1, 5, 8, 11, 14]
    eng.handle(EncoderEvent(3, step, 0), SECOND)
    assert eng.last_control == "SEQ ROT 1"
    assert sorted(n % 16 + 1 for n in _steps(eng, 32, 47)) == [2, 6, 9, 12, 15]


def test_rnd_moves_notes_but_never_step_one_and_writes_nothing(cfg: Config) -> None:
    eng, root = aseq(cfg)
    before = eng.seq.model_copy(deep=True)
    eng.handle(EncoderEvent(5, 20 * cfg.arp.raw_per_choice, 0), 0)
    assert eng.seq.rnd == 100 and eng.last_control == "SEQ RND 100%"
    played = _steps(eng, 1, 160)
    assert all(played[n] == root for n in range(16, 161, 16))  # le pas 1 : toujours là, intact
    assert len(played) < 160 and len(set(played.values())) > 2  # des silences, des écarts
    eng.handle(EncoderEvent(5, -20 * cfg.arp.raw_per_choice, 0), SECOND)
    assert eng.seq == before  # rien n'a été écrit
    assert _steps(eng, 161, 176) == {n: root for n in range(161, 177)}


def _rand(eng: Engine, back: bool = False) -> None:
    btn(eng, "PATTERN")
    if back:
        btn(eng, "SHIFT")
    btn(eng, "NOTE_REPEAT")
    btn(eng, "NOTE_REPEAT", False)
    if back:
        btn(eng, "SHIFT", False)
    btn(eng, "PATTERN", False, t=SECOND)


def test_rand_writes_a_new_line_on_the_next_bar_and_prev_brings_the_old_one(
    cfg: Config,
) -> None:
    eng, root = aseq(cfg)
    _hold_turn(eng, 14, 1, 2)
    first = eng.seq.model_copy(deep=True)
    _steps(eng, 1, 4)
    _rand(eng)
    assert eng.last_control == "RAND" and eng.mode_name == "ASEQ"
    assert eng.seq == first  # en attente de la mesure
    played = _steps(eng, 5, 16)
    assert played[5] == root and eng.seq != first and 16 in played  # pas 1 de la nouvelle
    second = eng.seq.model_copy(deep=True)
    _rand(eng, back=True)
    assert eng.last_control == "PREV"
    _steps(eng, 17, 32)
    assert eng.seq == first
    _rand(eng, back=True)
    assert eng.last_control == "PREV EMPTY" and second != first


def test_rand_is_immediate_when_nothing_plays(cfg: Config) -> None:
    eng = Engine(cfg, ClockTracker())
    _nav(eng)
    _rand(eng)
    assert eng.seq != Sequence() and eng.seq.typ[0] == "X"


# --- ASEQ, tranche 30.C : clavier, tonalité et gamme, motif, session ------------------


def test_navigate_held_turns_the_pads_into_the_keyboard(cfg: Config) -> None:
    """NAVIGATE tenu + deux pads : le premier remplace les notes, le second s'ajoute, la
    séquence ne bouge pas. Tenu sans être bref, NAVIGATE ne sort pas du mode."""
    eng, root = aseq(cfg)
    _tap(eng, 14)  # pas 2 éteint
    before = eng.seq.model_copy(deep=True)
    btn(eng, "NAVIGATE", t=SECOND)
    assert eng.leds().pads[_index(3)] != (0, 0, 0)  # le clavier, plus les pas
    assert eng.leds().pads[_index(1)] == (0, 0, 0)  # la note de l'arpège : éteinte hors de son pas
    third, fifth = eng.target(3)[1], eng.target(5)[1]
    press(eng, SECOND, pad=_index(3))
    press(eng, SECOND + 10 * MS, pad=_index(5))
    eng.handle(PadEvent(_index(3), False, 0), SECOND + 20 * MS)
    eng.handle(PadEvent(_index(5), False, 0), SECOND + 20 * MS)
    btn(eng, "NAVIGATE", False, t=SECOND + 30 * MS)  # bref, mais des pads ont été frappés
    assert eng.mode_name == "ASEQ" and eng.seq == before
    played = _steps(eng, 60, 75)
    assert set(played.values()) == {third, fifth} and root not in played.values()
    assert 65 not in played  # le pas 2 se tait toujours


def _pattern_turn(eng: Engine, encoder: int, clicks: int, shift: bool = False) -> None:
    """PATTERN tenu (et SHIFT), encodeur tourné de `clicks` crans, tout relâché."""
    btn(eng, "PATTERN")
    if shift:
        btn(eng, "SHIFT")
    eng.handle(EncoderEvent(encoder, clicks * eng.cfg.arp.raw_per_choice, 0), 0)
    if shift:
        btn(eng, "SHIFT", False)
    btn(eng, "PATTERN", False, t=SECOND)


def test_key_waits_for_the_bar_and_the_held_notes_follow(cfg: Config) -> None:
    """PATTERN tenu, encodeur 3 de cinq crans : fa. La ligne ne change qu'à la mesure
    suivante. PATTERN tenu + ERASE : retour à la tonalité de départ, sans rien effacer."""
    eng, root = aseq(cfg)
    _hold_turn(eng, 14, 1, 2)
    before = eng.seq.model_copy(deep=True)
    _steps(eng, 1, 4)
    btn(eng, "PATTERN")
    eng.handle(EncoderEvent(3, 5 * cfg.arp.raw_per_choice, 0), 0)
    assert eng.arp_view()[2] == ("KEY", "F") and eng.arp_marks()[2] == "wait"
    assert eng.key_shift == 0 and eng.last_control == "ARP KEY F"
    btn(eng, "PATTERN", False, t=SECOND)
    played = _steps(eng, 5, 20)
    assert played[15] == root and played[16] == root + 5 and eng.key_shift == 5
    assert played[17] == root + 5 + 3  # deux degrés au-dessus, en fa éolien
    btn(eng, "PATTERN", t=2 * SECOND)
    btn(eng, "ERASE", t=2 * SECOND)
    btn(eng, "ERASE", False, t=2 * SECOND)
    btn(eng, "PATTERN", False, t=3 * SECOND)
    assert eng.last_control == "KEY SCAL BANK" and eng.key_shift == 5
    assert _steps(eng, 21, 32)[32] == root and eng.key_shift == 0
    assert eng.seq == before and eng.mode_name == "ASEQ"


def test_scal_is_the_gamme_menu_and_keeps_the_degrees(cfg: Config) -> None:
    """Encodeur 4 d'un cran : d'éolien à phrygien. Le pas à +1 passe de ré à ré bémol."""
    eng, root = aseq(cfg)
    _hold_turn(eng, 14, 1, 1)
    assert _steps(eng, 1, 2)[1] == root + 2
    _pattern_turn(eng, 4, 1)
    assert eng.layout.name == "Aeolian" and eng.arp_view()[3] == ("SCAL", "PHRG")
    played = _steps(eng, 3, 18)
    assert eng.layout.name == "Phrygian" and (played[16], played[17]) == (root, root + 1)
    assert eng.menu_view()[0][1] == "Phrygian"  # le menu GAMME suit


def _harmony(eng: Engine) -> tuple[str, str | None]:
    """Fonction : mypy ne fige pas la valeur entre deux gestes."""
    return eng.harmony


def test_key_and_scal_show_the_bank_and_go_back_to_it(cfg: Config, project: Project) -> None:
    """Banque D (la# phrygien), transport arrêté : effet immédiat. La bank reste lisible,
    et un changement de banque rend la tonalité et la gamme de la nouvelle."""
    eng = Engine(cfg, project=project)
    btn(eng, "GROUP_D")
    _nav(eng)
    assert _harmony(eng) == ("Bb PHRG", None) and eng.arp_marks() == {2: "bank", 3: "bank"}
    _pattern_turn(eng, 3, -5)
    _pattern_turn(eng, 4, 2)
    assert _harmony(eng) == ("F HARM", "Bb PHRG") and eng.arp_marks() == {}
    assert eng.snapshot().key_shift == -5
    btn(eng, "GROUP_B")
    assert eng.key_shift == 0 and _harmony(eng)[1] is None


def test_mot_copies_the_motif_into_the_rhythm(cfg: Config) -> None:
    """PATTERN et SHIFT tenus, encodeur 4 : le motif choisi devient le rythme, les
    décalages restent. `LONG` : `X--- x-x- X--- xxx-`."""
    eng, _ = aseq(cfg)
    _hold_turn(eng, 14, 1, 2)
    clicks = cfg.arp.motif_names.index("LONG") - cfg.arp.motif_names.index(eng.arp_motif)
    _pattern_turn(eng, 4, clicks, shift=True)
    seq = eng.seq
    assert eng.arp_motif == "LONG" and seq.ofs[1] == 2
    assert [i for i in range(16) if seq.on[i]] == [0, 4, 6, 8, 12, 13, 14]
    assert (seq.typ[0], seq.dur_label(0), seq.dur_label(4), seq.dur_label(12)) == (
        "X",
        "4S",
        "2S",
        "=",
    )


def test_the_session_brings_the_sequence_back(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    _hold_turn(eng, 14, 1, 2)
    _tap(eng, 15)
    eng.handle(EncoderEvent(5, 4 * cfg.arp.raw_per_choice, 0), 0)  # RND : pas gardé
    _pattern_turn(eng, 3, 2)
    saved = Session.model_validate_json(eng.snapshot().model_dump_json())
    again = Engine(cfg)
    again.restore(saved)
    assert again.seq == eng.seq.model_copy(update={"rnd": 0}) and again.seq.rnd == 0
    assert again.seq.ofs[1] == 2 and not again.seq.on[2]
    _steps(eng, 1, 16)
    assert eng.snapshot().key_shift == 2 and again.key_shift == 0  # sauvé une fois appliqué


# --- ASEQ, tranche 30.D : capture et retour, banque de séquences ----------------------


def _dup(eng: Engine, shift: bool = False) -> None:
    if shift:
        btn(eng, "SHIFT")
    btn(eng, "DUPLICATE")
    btn(eng, "DUPLICATE", False)
    if shift:
        btn(eng, "SHIFT", False)


def test_duplicate_keeps_the_state_and_brings_it_back_on_the_bar(cfg: Config) -> None:
    eng, root = aseq(cfg)
    _hold_turn(eng, 14, 1, 2)
    _dup(eng)
    kept = eng.seq.model_copy(deep=True)
    assert eng.last_control == "SNAP" and eng.leds().buttons["DUPLICATE"] == LED_MAX
    eng.handle(EncoderEvent(1, -13 * cfg.arp.raw_per_choice, 0), 0)  # LEN à 3 : le break
    eng.handle(EncoderEvent(5, 8 * cfg.arp.raw_per_choice, 0), 0)
    btn(eng, "NAVIGATE", t=SECOND)  # et une autre note
    press(eng, SECOND, pad=_index(5))
    eng.handle(PadEvent(_index(5), False, 0), SECOND + 20 * MS)
    btn(eng, "NAVIGATE", False, t=2 * SECOND)
    _steps(eng, 60, 68)
    _dup(eng)
    assert eng.last_control == "RECALL" and eng.seq.length == 3  # attend la mesure
    played = _steps(eng, 69, 96)
    assert eng.seq == kept and (played[80], played[81]) == (root, root + 3)
    assert eng.leds().buttons["DUPLICATE"] == 0  # la capture est consommée
    _dup(eng)
    _dup(eng, shift=True)
    assert eng.last_control == "SNAP OFF"
    _dup(eng)
    assert eng.last_control == "SNAP"  # une nouvelle capture, pas un retour


def test_duplicate_held_with_pads_still_copies_a_step(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    btn(eng, "DUPLICATE")
    _tap(eng, 13)
    _tap(eng, 9)
    btn(eng, "DUPLICATE", False)
    assert eng.last_control == "COPY 1 > 5" and eng.leds().buttons["DUPLICATE"] == 0


def _bank(eng: Engine, pad: int, save: bool = False, t: int = SECOND) -> None:
    """PATTERN tenu (et SHIFT pour sauver), pad frappé à `t`, tout relâché."""
    btn(eng, "PATTERN", t=t)
    if save:
        btn(eng, "SHIFT")
    eng.handle(PadEvent(_index(pad), True, 3000), t)
    eng.handle(PadEvent(_index(pad), False, 0), t + 50 * MS)
    if save:
        btn(eng, "SHIFT", False)
    btn(eng, "PATTERN", False, t=t + SECOND)


def test_a_saved_sequence_comes_back_on_the_bar_and_prev_undoes_the_recall(
    cfg: Config,
) -> None:
    eng, root = aseq(cfg)
    _hold_turn(eng, 14, 1, 2)
    eng.handle(EncoderEvent(5, 4 * cfg.arp.raw_per_choice, 0), 0)  # RND : pas dans la banque
    _bank(eng, 3, save=True)
    line = eng.seq.model_copy(update={"rnd": 0})
    assert eng.last_control == "SEQ 03 SAVED" and eng.seq_bank_dirty
    assert eng.seq_user[3] == SeqSlot(seq=line, arp=eng.seq_user[3].arp, vox=eng.vox)
    eng.seq = Sequence(time=eng.seq.time)  # la séquence à plat (ERASE viderait d'abord les notes)
    set_division(eng, "1/8")
    flat, division = eng.seq.model_copy(deep=True), eng.division
    assert flat == Sequence() and division != eng.seq_user[3].arp.division
    _bank(eng, 4)
    assert eng.last_control == "SEQ 04 EMPTY" and eng.seq == flat
    _steps(eng, 1, 4)
    _bank(eng, 3, t=3 * SECOND)
    assert eng.last_control == "SEQ 03" and eng.seq == flat  # attend la mesure
    for k in range(4 * SIXTEENTH, 20 * SIXTEENTH):
        eng.tick(k * TICK - 10 * MS)
    assert eng.seq == line and eng.division == eng.seq_user[3].arp.division
    assert eng.seq_slot_shown == 3
    _rand(eng, back=True)  # PREV : la ligne d'avant le rappel, avec sa division
    for k in range(20 * SIXTEENTH, 36 * SIXTEENTH):
        eng.tick(k * TICK - 10 * MS)
    assert eng.seq == flat and eng.division == division and eng.seq_slot_shown is None
    assert root == eng.target(1)[1]


def test_bank_pads_show_the_slots_and_no_longer_edit_the_steps(cfg: Config) -> None:
    eng = Engine(cfg, ClockTracker())
    _nav(eng)
    _bank(eng, 3, save=True)
    assert eng.seq == Sequence()  # PATTERN tenu : le pad n'a basculé aucun pas
    btn(eng, "PATTERN")
    leds = eng.leds()
    assert leds.pads[_index(3)] == cfg.leds.preset  # en cours, intact : plein
    assert leds.pads[_index(4)] == (0, 0, 0)  # vide
    btn(eng, "PATTERN", False, t=SECOND)
    _tap(eng, 14)
    btn(eng, "PATTERN", t=2 * SECOND)
    assert eng.leds().pads[_index(3)] == scale(cfg.leds.preset, cfg.leds.dim)  # retouché
    _bank(eng, 3, t=4 * SECOND)  # transport arrêté : rappel immédiat
    assert eng.seq == Sequence() and eng.seq_slot_shown == 3


# --- séquenceur : seconde voix (slice 30.G) ------------------------------------------

LINE = (0, 3, 6, 10, 12)  # coups de la ligne de l'exemple, pas comptés depuis 0


def vox_engine(cfg: Config, track: int = 3) -> tuple[Engine, int]:
    """ASEQ sur la ligne de l'exemple, A sur la track 1, B sur `track`, page VOX ouverte."""
    eng, root = aseq(cfg)
    eng.seq.on = [i in LINE for i in range(16)]
    btn(eng, "BROWSE_RIGHT")
    assert eng.vox_page
    eng.handle(EncoderEvent(1, (track - 1) * cfg.arp.raw_per_choice, 0), 0)  # la 1 est à A
    assert (eng.vox_track, eng.vox_lead) == (track, 1)
    return eng, root


def _voices(eng: Engine, first: int, last: int) -> dict[int, dict[int, int]]:
    """Par canal du moteur : note jouée à chaque pas, du pas `first` au pas `last`."""
    played: dict[int, dict[int, int]] = {}
    eng.tick((first - 1) * SIXTEENTH * TICK - 10 * MS)  # les pas d'avant, rattrapés d'un coup
    for k in range(first * SIXTEENTH, (last + 1) * SIXTEENTH, SIXTEENTH):
        for tt, m in eng.tick(k * TICK - 10 * MS):
            step = round(tt / TICK / SIXTEENTH)
            if isinstance(m, NoteOn) and step >= first:
                played.setdefault(m.channel, {})[step] = m.note
    return played


def test_vox_is_off_until_trk_is_turned(cfg: Config) -> None:
    eng, _ = aseq(cfg)
    btn(eng, "BROWSE_RIGHT")
    assert eng.seq_view()[0] == ("TRK", "OFF") and not eng.vox_on
    assert set(_voices(eng, 16, 31)) == {0}
    eng.handle(EncoderEvent(1, cfg.arp.raw_per_choice, 0), SECOND)
    assert eng.vox_on and eng.last_control == "VOX TRK T02"  # la 1 porte A : sautée
    eng.handle(EncoderEvent(1, 99 * cfg.arp.raw_per_choice, 0), SECOND)
    assert eng.vox_track == 15  # ni la 16 (AUTO CHANNEL), ni le synthé sans son port
    eng.handle(EncoderEvent(1, -99 * cfg.arp.raw_per_choice, 0), SECOND)
    assert eng.vox_track is None


def test_vox_canon_two_steps_later_an_octave_up(cfg: Config) -> None:
    """L'exemple de SEQUENCEUR.md : `DLY` 2, `INT` +7. A aux pas 1, 4, 7, 11, 13 ; B aux
    pas 3, 6, 9, 13, 15, une octave plus haut, sur sa track."""
    eng, root = vox_engine(cfg)
    eng.vox.dly = 2
    played = _voices(eng, 16, 47)
    assert {n % 16 for n in played[0]} == set(LINE)
    assert {n: note for n, note in played[2].items() if n >= 32} == {
        32 + p: root + 12 for p in (2, 5, 8, 12, 14)
    }
    assert set(played) == {0, 2}


def test_vox_velocity_follows_a(cfg: Config) -> None:
    eng, _ = vox_engine(cfg)
    eng.vox.vel = 50
    by_channel: dict[int, set[int]] = {}
    for k in range(16 * SIXTEENTH, 32 * SIXTEENTH, SIXTEENTH):
        for _, m in eng.tick(k * TICK - 10 * MS):
            if isinstance(m, NoteOn):
                by_channel.setdefault(m.channel, set()).add(m.velocity)
    (a,), (b,) = by_channel[0], by_channel[2]
    assert b == max(1, round(a * 0.5))


def test_vox_gaps_never_attacks_with_a(cfg: Config) -> None:
    eng, _ = vox_engine(cfg)
    eng.vox.rhy, eng.vox.hits = "GAPS", 5
    played = _voices(eng, 16, 31)
    assert sorted(n - 16 for n in played[2]) == [1, 5, 8, 11, 14]
    assert not set(played[0]) & set(played[2])


def test_vox_call_takes_every_other_lap(cfg: Config) -> None:
    eng, root = vox_engine(cfg)
    eng.vox.rhy = "CALL"
    played = _voices(eng, 16, 47)  # tour 2 (B), tour 3 (A)
    assert sorted(played[2]) == [16 + p for p in LINE]
    assert sorted(played[0]) == [32 + p for p in LINE]
    assert set(played[2].values()) == {root + 12}


def test_vox_half_speed_and_mirror(cfg: Config) -> None:
    eng, root = vox_engine(cfg)
    eng.seq.ofs[3] = 2  # pas 4 : deux degrés au-dessus (mi bémol en do éolien)
    eng.vox.rhy, eng.vox.mel, eng.vox.interval = "HALF", "MIRR", 0
    played = _voices(eng, 16, 47)
    assert sorted(n for n in played[2] if n >= 32) == [32, 38, 44]  # pas 1, 4, 7 de A, doublés
    assert played[2][38] == root - 4  # le miroir : deux degrés au-dessous (la bémol)
    assert played[0][35] == root + 3


def test_vox_correction_moves_a_second_to_a_third(cfg: Config) -> None:
    """Pas 13 : A et B attaquent ensemble (B rejoue le pas 11, monté d'un degré)."""
    eng, root = vox_engine(cfg)
    eng.vox.dly, eng.vox.interval = 2, 0
    eng.seq.ofs[10] = 1  # ré contre do au pas 13 : une seconde
    assert _voices(eng, 32, 47)[2][44] == root + 3  # corrigée : mi bémol
    eng.vox.cor = False
    assert _voices(eng, 48, 63)[2][60] == root + 2


def test_vox_swap_waits_for_the_bar_and_keeps_each_track_register(cfg: Config) -> None:
    eng, root = vox_engine(cfg)
    eng.vox.dly = 2
    _voices(eng, 16, 20)
    btn(eng, "SHIFT", t=SECOND)
    btn(eng, "BROWSE_RIGHT", t=SECOND)  # 36.A : SHIFT + flèche sous BROWSE
    btn(eng, "BROWSE_RIGHT", False, t=SECOND)
    btn(eng, "SHIFT", False, t=SECOND)
    assert eng.aseq and eng.last_control == "SWAP"  # ni page tournée, ni sélection de projet
    assert eng.selector is None and eng.vox_page
    before = _voices(eng, 21, 31)
    assert set(before[0].values()) == {root}  # jusqu'à la mesure : rien ne change
    after = _voices(eng, 32, 47)
    assert {n % 16 for n in after[2]} == set(LINE) and set(after[2].values()) == {root + 12}
    assert {n % 16 for n in after[0] if n >= 34} == {2, 5, 8, 12, 14}
    assert set(after[0].values()) == {root}  # la réponse dans le registre de la track 1


def test_vox_pad_cuts_one_hit_and_erase_gives_them_back(cfg: Config) -> None:
    """Page VOX, `DLY` 2 : pad 15 = position 3, le premier coup de B."""
    eng, _ = vox_engine(cfg)
    eng.vox.dly = 2
    _tap(eng, 15)
    assert eng.vox.cuts[2] and eng.last_control == "VOX 3 CUT"
    assert eng.seq.on[2] is False  # A n'a pas bougé
    assert sorted(n - 32 for n in _voices(eng, 32, 47)[2]) == [5, 8, 12, 14]
    _tap(eng, 14, SECOND)  # position 2 : aucun coup de B, sans effet
    assert not eng.vox.cuts[1]
    btn(eng, "ERASE", t=2 * SECOND)
    btn(eng, "ERASE", False, t=2 * SECOND)
    assert not any(eng.vox.cuts) and eng.seq.on == [i in LINE for i in range(16)]


def test_vox_held_pad_tunes_the_step_of_a_it_comes_from(cfg: Config) -> None:
    eng, _ = vox_engine(cfg)
    eng.vox.dly = 2
    _hold_turn(eng, 15, 1, 2)  # position 3 : vient du pas 1 de A
    assert eng.seq.ofs[0] == 2 and eng.last_control == "STEP 1 OFS1 +2"


def test_session_saved_on_a_synth_track_comes_back_on_track_1(cfg: Config) -> None:
    """Fichier d'avant la 34.A : track 17 ou 18 et parties coupées, lus sans erreur."""
    old = Session.model_validate({"track": 18, "synth_muted": [17]})
    eng = Engine(cfg)
    eng.restore(old)
    assert eng.track == 1 and "ALL" not in eng.leds().buttons
    btn(eng, "ALL")  # plus de SYN 1 : le bouton est libre
    assert eng.track == 1


def test_session_with_a_voice_on_track_17_does_not_crash_aseq(cfg: Config) -> None:
    """Session d'avant la 34.A : seconde voix sur les tracks 17 et 18. L'entrée en ASEQ plantait
    en cherchant la couleur de LED de la track 17."""
    for old in ({"vox_track": 14, "vox_lead": 17}, {"vox_track": 18, "vox_lead": 17}):
        eng = Engine(cfg)
        eng.restore(Session.model_validate(old))
        assert eng.vox_lead == 13 and eng.vox_track in (14, None)
        _nav(eng)
        eng.leds()
        assert eng.aseq
    eng = Engine(cfg)
    eng.restore(Session.model_validate({"vox_track": 17, "vox_lead": 5}))
    assert eng.vox_track is None and eng.vox_lead == 5


# --- `play --random` : deux voix au hasard dès le lancement ----------------------------


def test_randomize_starts_two_voices_on_the_synth(cfg: Config) -> None:
    """34.A : les deux parties du synthé se jouent par les tracks 13 et 14 de la DT2."""
    eng = Engine(cfg, running_clock(300))
    eng._rng.seed(7)
    shown = eng.randomize()
    assert shown.startswith("A T13, B T14 : RHY ")
    assert eng.aseq and eng.vox_on and (eng.vox_lead, eng.vox_track) == (13, 14)
    assert eng.seq.on[0] and not eng._arp_notes  # la note attend le premier tick
    played = _voices(eng, 60, 123)  # quatre mesures : même `CALL` ou `HALF` s'y entendent
    assert set(played) == {12, 13}


def test_randomize_without_the_synth_takes_two_dt2_tracks(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(300))
    eng.track = 16  # AUTO CHANNEL : A va sur la 13
    for seed in range(20):  # toute seconde voix tirée fait sonner les deux tracks
        eng._rng.seed(seed)
        assert eng.randomize().startswith("A T13, B T14")
        first = 60 + seed * 64
        assert set(_voices(eng, first, first + 63)) == {12, 13}, eng.vox


def test_rand_on_the_vox_page_draws_the_second_voice(cfg: Config) -> None:
    eng, _ = vox_engine(cfg)
    line, before = eng.seq.model_copy(deep=True), eng.vox.model_copy(deep=True)
    drawn = set()
    for _ in range(12):
        btn(eng, "PATTERN")
        btn(eng, "NOTE_REPEAT")
        btn(eng, "NOTE_REPEAT", False)
        btn(eng, "PATTERN", False)
        drawn.add((eng.vox.rhy, eng.vox.mel, eng.vox.dly))
    assert len(drawn) > 3 and eng.vox != before
    assert eng.seq == line and eng._seq_pending is None and eng.aseq  # la ligne ne bouge pas
    assert eng.last_control.startswith("VOX RAND ")


# --- slice 34.C : zones du synthé aux boutons d'écran -------------------------

PAD13, PAD14 = 0, 1  # index HID des pads 13 et 14 (rangée du haut)


def synth_project(project: Project, tracks: list[int]) -> Project:
    """Le projet du dépôt, la banque B déclarant `tracks` au synthé."""
    banks = dict(project.banks)
    banks["B-FLATIRON"] = banks["B-FLATIRON"].model_copy(update={"synth": tracks})
    return project.model_copy(update={"banks": banks})


def select(eng: Engine, pad: int, t: int = 0) -> list[Timed]:
    btn(eng, "SELECT", True, t)
    out = eng.handle(PadEvent(pad, True, 2500), t)
    out += eng.handle(PadEvent(pad, False, 0), t)
    eng.handle(ButtonEvent("SELECT", False), t)
    return out


def test_selecting_a_synth_track_no_longer_opens_the_synth(cfg: Config, project: Project) -> None:
    """Retiré le 2026-12-28 : seul le calque de SCENE ouvre le synthé (35.A)."""
    from mr_brain.engine import ControlChange

    eng = Engine(cfg, None, synth_project(project, [13, 14]))
    eng.bank = 1  # B
    assert select(eng, PAD14) == [] and eng.synth_part is None
    assert select(eng, PAD13) == [] and eng.synth_part is None
    out = eng.handle(EncoderEvent(2, 2 * CC_STEP, 0), MS)  # encodeurs en CC de la DT2
    assert isinstance(out[0][1], ControlChange) and out[0][1].channel == 12
    btn(eng, "DISPLAY_5")  # boutons d'écran au menu
    assert eng.zone is None and eng.last_control == "DIV"


def test_screen_buttons_choose_a_zone_on_a_synth_track(cfg: Config, project: Project) -> None:
    from mr_brain.remote import Remote

    eng = Engine(cfg, None, synth_project(project, [13]))
    eng.bank = 1
    scene_tap(eng, -SECOND)  # calque du synthé, partie 1
    menu = eng.menu
    out = eng.handle(ButtonEvent("DISPLAY_4", True), MS)
    assert out == [(MS, Remote(102, 0)), (MS, Remote(103, 4))]  # la partie redite, la zone
    assert eng.zone == 3 and eng.menu == menu  # le menu ne bouge pas
    assert eng.last_control == "SYN1 AMP"  # 42 : ordre du Digitone, comme en SEQ
    assert eng.leds().buttons["DISPLAY_4"] == LED_MAX
    assert eng.handle(ButtonEvent("DISPLAY_4", True), 2 * MS)[-1] == (2 * MS, Remote(103, 4))


def test_encoders_and_browse_go_to_the_synth_page(cfg: Config, project: Project) -> None:
    from mr_brain.remote import Remote

    eng = Engine(cfg, None, synth_project(project, [13]))
    eng.bank = 1
    scene_tap(eng, -SECOND)  # calque du synthé, partie 1
    # deux échelles, l'app choisit : pas bruts (case à crans), puis pas accélérés (case
    # continue) ; geste lent : la course d'un CC, 5 × 1024 / (127 × 15) = 2,69, reste gardé
    assert eng.handle(EncoderEvent(2, 5, 0), MS) == [(MS, Remote(17, 5)), (MS, Remote(25, 2))]
    assert eng.handle(EncoderEvent(8, -3, 0), MS) == [(MS, Remote(23, 125)), (MS, Remote(31, 127))]
    btn(eng, "SHIFT")  # réglage fin : pas bruts, sans accélération
    assert eng.handle(EncoderEvent(1, 4, 0), MS) == [(MS, Remote(32, 4))]
    btn(eng, "SHIFT", False)
    # 38 : CONTROL tenu, le `Ctrl` de l'app (l'effet d'une case FX) ; pas bruts, devant SHIFT
    assert eng.leds().buttons["CONTROL"] == eng.leds().buttons["BROWSE"] != LED_MAX
    btn(eng, "CONTROL")
    assert eng.leds().buttons["CONTROL"] == LED_MAX
    assert eng.handle(EncoderEvent(8, 64, 0), MS) == [(MS, Remote(47, 63)), (MS, Remote(47, 1))]
    btn(eng, "SHIFT")
    assert eng.handle(EncoderEvent(1, -2, 0), MS) == [(MS, Remote(40, 126))]
    btn(eng, "SHIFT", False)
    btn(eng, "CONTROL", False)
    assert eng.handle(EncoderEvent(1, 4, 0), MS)[0] == (MS, Remote(16, 4))

    # geste rapide : l'accélération des CC, la même rotation va plus loin
    def steps(out: list[Timed]) -> int:
        return sum(m.value for _, m in out if isinstance(m, Remote) and m.control >= 24)

    raw = eng.handle(EncoderEvent(5, 16, 0), SECOND // 2)[0][1]

    slow = steps(eng.handle(EncoderEvent(3, 16, 0), SECOND))
    fast = sum(
        steps(eng.handle(EncoderEvent(4, 16, 0), 2 * SECOND + i * 5 * MS)) for i in range(20)
    )
    assert fast > 2 * 20 * slow
    # les pas bruts, eux, ne s'accélèrent pas
    assert eng.handle(EncoderEvent(5, 16, 0), SECOND // 2 + 5 * MS)[0][1] == raw
    page = eng.faders.page_index
    assert eng.handle(ButtonEvent("BROWSE_RIGHT", True), MS) == [(MS, Remote(104, 1))]
    assert eng.handle(ButtonEvent("BROWSE_LEFT", True), MS) == [(MS, Remote(104, 127))]
    assert eng.faders.page_index == page  # les pages de CC de la DT2 n'y ont pas cours


def test_track_13_stays_a_dt2_track_whatever_the_bank(cfg: Config, project: Project) -> None:
    from mr_brain.engine import ControlChange

    eng = Engine(cfg, None, synth_project(project, [13]))
    for bank in (1, 2):  # B la déclare au synthé, C non : même comportement
        eng.bank = bank
        assert select(eng, PAD13) == []
        out = eng.handle(EncoderEvent(2, 2 * CC_STEP, 0), MS)
        assert isinstance(out[0][1], ControlChange) and out[0][1].channel == 12
        assert eng.tick(2 * MS) == []


def test_play_synth_also_needs_the_layer(cfg: Config) -> None:
    from mr_brain.remote import Remote

    eng = Engine(cfg)
    eng.synth_direct = True  # `play --synth` : pas de DT2, pas de projet
    assert select(eng, PAD14) == [] and eng.synth_part is None
    scene_tap(eng)
    assert eng.handle(ButtonEvent("DISPLAY_7", True), SECOND)[-1] == (SECOND, Remote(103, 0))


def test_cc_of_a_synth_midi_track_does_not_move_the_selection(
    cfg: Config, project: Project
) -> None:
    """Les verrous de CC que la track MIDI 13 joue ne sont pas un bouton tourné sur la DT2."""
    eng = Engine(cfg, None, synth_project(project, [13]))
    eng.bank = 1
    eng.on_control_change(12, 74, 90)
    assert eng.track == 1
    eng.on_control_change(6, 74, 90)  # track audio : la MK2 suit, comme avant
    assert eng.track == 7


# --- slice 35.A : calque du synthé au bouton SCENE ----------------------------


def scene_tap(eng: Engine, t: int = 0) -> list[Timed]:
    out = eng.handle(ButtonEvent("SCENE", True), t)
    return out + eng.handle(ButtonEvent("SCENE", False), t + 100 * MS)


def test_scene_tap_latches_the_synth_layer_and_leaves_the_track(cfg: Config) -> None:
    from mr_brain.remote import Remote

    eng = Engine(cfg)  # sans projet : aucune banque ne déclare `synth`
    select(eng, PAD7)
    assert eng.synth_part is None and 0 < eng.leds().buttons["SCENE"] < LED_MAX
    assert scene_tap(eng)[0] == (0, Remote(102, 0))  # la partie 1 est dite dès l'appui
    assert eng.mode == "SYNTH" and eng.synth_page and eng.track == 7
    assert eng.mode_name == "SYN1" and eng.last_control == "SYN1"
    assert eng.leds().buttons["SCENE"] == LED_MAX
    assert eng.handle(ButtonEvent("DISPLAY_4", True), SECOND)[-1] == (SECOND, Remote(103, 4))
    assert eng.handle(EncoderEvent(2, 5, 0), SECOND)[0] == (SECOND, Remote(17, 5))
    assert eng.handle(ButtonEvent("BROWSE_RIGHT", True), SECOND) == [(SECOND, Remote(104, 1))]
    scene_tap(eng, 3 * SECOND)  # 36.A : SCENE ne sort pas du mode
    assert eng.mode == "SYNTH"
    keys(eng, 4 * SECOND)  # on en sort en entrant dans un autre
    assert eng.mode == "KEYS" and eng.synth_part is None
    assert eng.leds().buttons["PAD_MODE"] == LED_MAX


def test_scene_held_is_momentary_and_gives_the_mk2_back(cfg: Config) -> None:
    from mr_brain.engine import ControlChange
    from mr_brain.remote import Remote

    eng = Engine(cfg)
    select(eng, PAD7)
    btn(eng, "SCENE")
    assert eng.handle(EncoderEvent(2, 5, 0), 50 * MS)[0] == (50 * MS, Remote(17, 5))
    btn(eng, "SCENE", False, 100 * MS)  # relâché tôt, mais un geste a été fait
    assert eng.mode == "KEYS" and eng.synth_part is None  # le mode d'avant revient
    out = eng.handle(EncoderEvent(2, 2 * CC_STEP, 0), SECOND)  # retour aux CC de la DT2
    assert isinstance(out[0][1], ControlChange)
    btn(eng, "SCENE", True, 2 * SECOND)  # appui long sans geste : le mode synthé reste
    btn(eng, "SCENE", False, 3 * SECOND)
    assert eng.mode == "SYNTH"  # déjà au synthé : un geste SCENE tenu n'en sort pas
    btn(eng, "SCENE", True, 5 * SECOND)
    eng.handle(ButtonEvent("DISPLAY_2", True), 5 * SECOND)
    btn(eng, "SCENE", False, 5 * SECOND + 50 * MS)
    assert eng.mode == "SYNTH"
    btn(eng, "SCENE", True, 6 * SECOND)  # un mode choisi SCENE tenu reste au relâché
    keys(eng, 6 * SECOND)
    btn(eng, "SCENE", False, 7 * SECOND)
    assert eng.mode == "KEYS"


def test_shift_scene_swaps_the_part_of_the_layer(cfg: Config) -> None:
    from mr_brain.remote import Remote

    eng = Engine(cfg)
    btn(eng, "SHIFT")
    scene_tap(eng)  # hors du mode synthé : SHIFT + SCENE ne fait rien
    assert eng.mode == "KEYS" and eng.overlay_part == 0
    btn(eng, "SHIFT", False)
    scene_tap(eng, SECOND)
    btn(eng, "SHIFT", True, 2 * SECOND)
    out = eng.handle(ButtonEvent("SCENE", True), 2 * SECOND)
    assert out == [(2 * SECOND, Remote(102, 1))]  # la partie 2 est dite à l'app
    btn(eng, "SCENE", False, 2 * SECOND + 50 * MS)
    btn(eng, "SHIFT", False, 2 * SECOND + 60 * MS)
    assert eng.mode_name == "SYN2" and eng.overlay_part == 1 and eng.last_control == "SYN2"
    keys(eng, 3 * SECOND)
    scene_tap(eng, 4 * SECOND)  # de retour : la dernière partie choisie
    assert eng.synth_part == 1


def test_synth_mode_leaves_the_sequence_playing_and_scene_held_gives_aseq_back(
    cfg: Config,
) -> None:
    """36.A : depuis ASEQ, SCENE tenu + geste est momentané ; SCENE bref passe au synthé,
    la séquence en fond."""
    from mr_brain.remote import Remote

    eng, root = aseq(cfg)
    assert eng.handle(EncoderEvent(2, 5, 0), SECOND) == []  # page SEQ
    btn(eng, "SCENE", True, 2 * SECOND)
    assert eng.synth_page and not eng.seq_menu
    assert eng.handle(EncoderEvent(2, 5, 0), 2 * SECOND)[0] == (2 * SECOND, Remote(17, 5))
    btn(eng, "SCENE", False, 3 * SECOND)
    assert eng.mode == "ASEQ" and eng.seq_menu and eng.seq_page  # la page SEQ est rendue
    scene_tap(eng, 4 * SECOND)
    assert eng.mode == "SYNTH" and eng.aseq and eng.background
    assert _steps(eng, 1, 2) == {1: root, 2: root}


def test_pads_play_the_synth_part_in_synth_mode(cfg: Config) -> None:
    """36.C : en mode synthé, les pads sont le clavier de la partie visée, quelle que
    soit la track choisie ; une note jouée SCENE tenu rend le mode d'avant au relâché."""
    eng = Engine(cfg)
    select(eng, PAD7)
    scene_tap(eng)
    note = eng.layout.base  # pad 1 : la base de la disposition
    assert eng.target(1) == (12, note)
    assert press(eng, SECOND, pad=_index(1))[0][1] == NoteOn(12, note, 127)
    out = eng.handle(PadEvent(_index(1), False, 0), SECOND + 100 * MS)
    assert out == [(SECOND + 100 * MS, NoteOff(12, note))]
    btn(eng, "SHIFT", True, 2 * SECOND)  # SHIFT + SCENE : l'autre partie, canal 14
    btn(eng, "SCENE", True, 2 * SECOND)
    btn(eng, "SCENE", False, 2 * SECOND)
    btn(eng, "SHIFT", False, 2 * SECOND)
    assert eng.target(1) == (13, note)
    keys(eng, 3 * SECOND)
    btn(eng, "SCENE", True, 4 * SECOND)  # momentané depuis MPC : le pad joue le synthé
    assert press(eng, 4 * SECOND, pad=_index(1))[0][1] == NoteOn(13, note, 127)
    btn(eng, "SCENE", False, 5 * SECOND)
    assert eng.mode == "KEYS"
    out = eng.handle(PadEvent(_index(1), False, 0), 6 * SECOND)
    assert out == [(6 * SECOND, NoteOff(13, note))]  # la note tenue garde sa cible


def test_layer_yields_to_project_selection_and_perform(cfg: Config) -> None:
    eng = Engine(cfg)
    scene_tap(eng)
    btn(eng, "SOLO", True, SECOND)
    eng.handle(PadEvent(PAD7, True, 2500), SECOND)  # un pad dans le groupe SOLO
    eng.handle(PadEvent(PAD7, False, 0), SECOND)
    assert eng.mode == "SYNTH" and eng.synth_part is None  # SOLO verrouillé garde la main


# --- slice 34.E : choix du patch, BROWSE tenu ---------------------------------


def test_browse_held_opens_the_patch_list_and_the_master_scrolls(cfg: Config) -> None:
    from mr_brain.remote import Remote

    eng = Engine(cfg)
    scene_tap(eng, -SECOND)  # calque du synthé, partie 1
    menu = eng.menu
    out = eng.handle(ButtonEvent("BROWSE", True), MS)
    assert out == [(MS, Remote(102, 0)), (MS, Remote(105, 127))]  # la partie redite, la liste
    assert eng.browsing and eng.leds().buttons["BROWSE"] == LED_MAX
    assert eng.handle(EncoderEvent(0, 2, 0), 2 * MS) == [(2 * MS, Remote(106, 2))]
    assert eng.handle(EncoderEvent(0, -1, 0), 3 * MS) == [(3 * MS, Remote(106, 127))]
    assert eng.handle(ButtonEvent("MASTER_RIGHT", True), 4 * MS) == [(4 * MS, Remote(107, 1))]
    assert eng.handle(ButtonEvent("MASTER_LEFT", True), 5 * MS) == [(5 * MS, Remote(107, 127))]
    assert eng.menu == menu  # le menu ne bouge pas
    assert eng.handle(ButtonEvent("BROWSE", False), 6 * MS) == [(6 * MS, Remote(105, 0))]
    assert not eng.browsing
    assert eng.handle(ButtonEvent("MASTER_RIGHT", True), 7 * MS) == []  # BROWSE relâché : rien
    assert eng.handle(EncoderEvent(0, 1, 0), 8 * MS) == []  # l'encodeur maître rend le menu


def test_auto_write_held_arms_the_lfo_aim(cfg: Config) -> None:
    """Slice 41 : AUTO WRITE tenu en mode synthé, le CC 109 arme la visée dans l'app."""
    from mr_brain.remote import Remote

    eng = Engine(cfg)
    assert eng.leds().buttons["AUTO_WRITE"] == 0
    assert eng.handle(ButtonEvent("AUTO_WRITE", True), -2 * SECOND) == []  # hors synthé : rien
    assert not eng.aiming and eng.last_control == "AIM: no synth"
    eng.handle(ButtonEvent("AUTO_WRITE", False), -2 * SECOND + MS)
    scene_tap(eng, -SECOND)  # calque du synthé, partie 1
    assert 0 < eng.leds().buttons["AUTO_WRITE"] < LED_MAX
    out = eng.handle(ButtonEvent("AUTO_WRITE", True), MS)
    assert out == [(MS, Remote(102, 0)), (MS, Remote(109, 127))]  # la partie redite, la visée
    assert eng.aiming and eng.leds().buttons["AUTO_WRITE"] == LED_MAX
    # les encodeurs partent comme d'habitude : l'app en fait la cible
    turned = eng.handle(EncoderEvent(3, 1, 0), 2 * MS)
    assert (2 * MS, Remote(18, 1)) in turned
    assert eng.handle(ButtonEvent("AUTO_WRITE", False), 3 * MS) == [(3 * MS, Remote(109, 0))]
    assert not eng.aiming


def test_browse_needs_the_synth_and_works_under_the_layer(cfg: Config) -> None:
    from mr_brain.remote import Remote

    eng = Engine(cfg)
    select(eng, PAD7)
    assert eng.handle(ButtonEvent("BROWSE", True), MS) == []  # app muette : rien
    assert not eng.browsing and eng.last_control == "BROWSE: no synth"
    assert 0 < eng.leds().buttons["BROWSE"] < LED_MAX  # 47 : disponible dans tous les modes
    eng.handle(ButtonEvent("BROWSE", False), 2 * MS)
    btn(eng, "SCENE", True, SECOND)  # calque le temps de l'appui
    assert eng.handle(ButtonEvent("BROWSE", True), SECOND)[-1] == (SECOND, Remote(105, 127))
    eng.handle(EncoderEvent(0, 1, 0), SECOND)
    eng.handle(ButtonEvent("BROWSE", False), SECOND + 50 * MS)
    btn(eng, "SCENE", False, SECOND + 100 * MS)
    assert eng.mode == "KEYS"  # le choix du patch compte pour un geste : momentané


# --- slices 35.B et 35.C : transition miss-track sous SHIFT -------------------


def test_shift_screen_button_arms_the_transition_and_shift_release_goes_home(cfg: Config) -> None:
    from mr_brain.transit import Transit

    eng = Engine(cfg)
    select(eng, PAD7)
    menu = eng.menu
    btn(eng, "SHIFT")
    assert not eng.transit  # SHIFT seul garde ses rôles
    out = eng.handle(ButtonEvent("DISPLAY_3", True), MS)
    assert out == [(MS, Transit(58, 127))]  # la scène RISER est posée
    assert eng.transit and eng.last_control == "TRKZ RISER" and eng.menu == menu
    assert eng.leds().buttons["DISPLAY_3"] == LED_MAX
    assert eng.handle(ButtonEvent("DISPLAY_3", False), 2 * MS) == [(2 * MS, Transit(58, 0))]
    assert eng.handle(EncoderEvent(0, 2, 0), 3 * MS) == [(3 * MS, Transit(24, 66))]  # le fondu
    assert eng.handle(EncoderEvent(4, -3, 0), 4 * MS) == [(4 * MS, Transit(19, 61))]  # un effet
    out = eng.handle(ButtonEvent("SHIFT", False), 5 * MS)
    assert out == [(5 * MS, Transit(31, 127)), (5 * MS, Transit(31, 0))]  # retour en A
    assert not eng.transit and eng.last_control == "TRKZ OFF"
    assert eng.handle(EncoderEvent(0, 1, 0), 6 * MS) == []  # l'encodeur maître rend le menu


def test_a_scene_button_still_held_is_released_at_exit(cfg: Config) -> None:
    from mr_brain.transit import Transit

    eng = Engine(cfg)
    btn(eng, "SHIFT")
    eng.handle(ButtonEvent("DISPLAY_1", True), MS)
    out = eng.handle(ButtonEvent("SHIFT", False), 2 * MS)
    assert out[0] == (2 * MS, Transit(56, 0)) and out[1] == (2 * MS, Transit(31, 127))
    assert eng.handle(ButtonEvent("DISPLAY_1", False), 3 * MS) == []  # déjà dit à l'app


def test_master_push_locks_the_transition_and_a_shift_tap_leaves(cfg: Config) -> None:
    from mr_brain.transit import Transit

    eng = Engine(cfg)
    menu = eng.menu
    btn(eng, "SHIFT")
    eng.handle(ButtonEvent("DISPLAY_2", True), MS)
    eng.handle(ButtonEvent("DISPLAY_2", False), MS)
    assert eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS) == []
    eng.handle(ButtonEvent("MASTER_PUSH", False), 2 * MS)
    assert eng.transit_locked and eng.last_control == "TRKZ LOCK" and eng.menu == menu
    assert eng.handle(ButtonEvent("SHIFT", False), 3 * MS) == []  # SHIFT relâché ne sort plus
    assert eng.transit
    # mains libres : fondu, effets et scènes sans SHIFT
    assert eng.handle(EncoderEvent(0, 1, 0), SECOND) == [(SECOND, Transit(24, 65))]
    assert eng.handle(ButtonEvent("DISPLAY_5", True), SECOND) == [(SECOND, Transit(60, 127))]
    eng.handle(ButtonEvent("DISPLAY_5", False), SECOND)
    # SHIFT tenu avec un autre geste : pas une sortie
    btn(eng, "SHIFT", True, 2 * SECOND)
    eng.handle(EncoderEvent(1, 4, 0), 2 * SECOND + 50 * MS)
    assert eng.handle(ButtonEvent("SHIFT", False), 2 * SECOND + 100 * MS) == []
    assert eng.transit
    # SHIFT tenu longtemps, seul : pas une sortie non plus
    btn(eng, "SHIFT", True, 3 * SECOND)
    assert eng.handle(ButtonEvent("SHIFT", False), 4 * SECOND) == []
    assert eng.transit
    btn(eng, "SHIFT", True, 5 * SECOND)  # SHIFT bref : retour en A
    out = eng.handle(ButtonEvent("SHIFT", False), 5 * SECOND + 100 * MS)
    assert out == [
        (5 * SECOND + 100 * MS, Transit(31, 127)),
        (5 * SECOND + 100 * MS, Transit(31, 0)),
    ]
    assert not eng.transit


def test_transition_takes_over_the_synth_layer_and_gives_it_back(cfg: Config) -> None:
    from mr_brain.remote import Remote
    from mr_brain.transit import Transit

    eng = Engine(cfg)
    scene_tap(eng)  # calque du synthé allumé
    btn(eng, "SHIFT", True, SECOND)
    assert eng.handle(ButtonEvent("DISPLAY_4", True), SECOND) == [(SECOND, Transit(59, 127))]
    assert eng.handle(EncoderEvent(2, 5, 0), SECOND) == [(SECOND, Transit(17, 69))]
    eng.handle(ButtonEvent("SHIFT", False), 2 * SECOND)
    assert eng.mode == "SYNTH"
    assert eng.handle(EncoderEvent(2, 5, 0), 3 * SECOND)[0] == (3 * SECOND, Remote(17, 5))


def test_rec_and_screen_button_keeps_the_loop_length_under_shift(cfg: Config) -> None:
    eng = Engine(cfg)
    btn(eng, "REC")
    btn(eng, "SHIFT")
    assert eng.handle(ButtonEvent("DISPLAY_2", True), MS) == []
    assert not eng.transit


def test_scene_shows_the_perf_page_and_a_zone_leaves_it(cfg: Config) -> None:
    """Slice 37 : SCENE affiche la page PERF de l'app, à l'entrée comme en mode synthé."""
    from mr_brain.remote import Remote

    eng = Engine(cfg)
    out = scene_tap(eng)
    assert (0, Remote(108, 127)) in out and eng.perf and eng.zone is None
    assert eng.leds().buttons["DISPLAY_1"] == LED_MAX  # 42 : le bouton 1 = PERF
    assert all(eng.leds().buttons[f"DISPLAY_{i}"] < LED_MAX for i in range(2, 9))
    # encodeur 6 : macro 2 de la partie 2, par les mêmes CC, sans CC de partie
    turned = eng.handle(EncoderEvent(6, 3, 0), SECOND)
    assert turned[0] == (SECOND, Remote(21, 3)) and eng.last_control == "PERF ENC 6"
    assert all(m.control != 102 for _, m in turned)
    eng.handle(ButtonEvent("DISPLAY_4", True), 2 * SECOND)  # une zone la quitte
    assert not eng.perf and eng.zone == 3
    assert eng.leds().buttons["DISPLAY_4"] == LED_MAX
    back = scene_tap(eng, 3 * SECOND)  # SCENE, déjà en mode synthé : retour à PERF
    assert (3 * SECOND, Remote(108, 127)) in back and eng.perf and eng.zone is None
    eng.handle(ButtonEvent("BROWSE_RIGHT", True), 4 * SECOND)  # une flèche de page aussi
    assert not eng.perf


# --- slice 39.A : patchs du synthé par pattern de la DT2 -------------------------


def _patch_msgs(out: list[Timed]) -> list[tuple[int, tuple[int, ...]]]:
    kinds = (remote.SYSEX_PREPARE, remote.SYSEX_APPLY)
    return [(t, m.data) for t, m in out if isinstance(m, PatchSysex) and m.data[1] in kinds]


def _seq_file_msgs(out: list[Timed]) -> list[tuple[int, ...]]:
    """Messages de la sauvegarde par pattern (33.F de miss-tables)."""
    kinds = (remote.SYSEX_SEQ_FILE, remote.SYSEX_SEQ_PATTERN, remote.SYSEX_SEQ_STORE)
    return [m.data for _, m in out if isinstance(m, PatchSysex) and m.data[1] in kinds]


def _brume_corne() -> PatternTable:
    return PatternTable(patterns={"D04": {13: "pad/brume", 14: "lead/corne"}})


def test_set_patterns_prepares_every_patch_once_and_applies_nothing(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.set_patterns(_brume_corne())
    out = _patch_msgs(eng.tick(0))
    assert out == [
        (0, remote.patch_prepare(0, "lead/corne").data),
        (0, remote.patch_prepare(0, "pad/brume").data),
    ]


def test_pattern_patches_prepared_at_pc_and_applied_at_the_bar(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(1))
    eng.on_start()
    eng.set_patterns(_brume_corne())
    eng.tick(TICK)  # les préparations du chargement sont parties
    advance(eng, 1, 3 * 96 + 86 + 1)  # 10 clocks avant la 5ᵉ mesure
    eng.on_program_change(16 * 3 + 3)  # D04
    now = (3 * 96 + 86) * TICK
    assert _patch_msgs(eng.tick(now)) == [
        (now, remote.patch_prepare(0, "pad/brume").data),
        (now, remote.patch_prepare(1, "lead/corne").data),
    ]
    assert eng.log[-1] == "D04 : pad/brume, lead/corne à la barre 5"
    sent: list[tuple[int, tuple[int, ...]]] = []
    for k in range(3 * 96 + 87, 4 * 96 + 20):
        eng.clock.tick(k * TICK)
        sent += _patch_msgs(eng.tick(k * TICK))
    assert [data for _, data in sent] == [remote.patch_apply(0).data, remote.patch_apply(1).data]
    bar = 4 * 96 * TICK  # la barre où la DT2 change
    assert all(abs(t - bar) < TICK // 4 for t, _ in sent)
    # le même pattern redemandé : les patchs sont en place, rien ne part, aucune note coupée
    eng.on_program_change(16 * 3 + 3)
    assert _patch_msgs(eng.tick((4 * 96 + 20) * TICK)) == []


def test_pattern_patches_right_away_when_stopped(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.set_patterns(PatternTable(patterns={"A06": {14: "lead/corne"}}))
    eng.tick(0)
    eng.on_program_change(5)  # A06, entrée partielle : la partie 1 garde son patch
    assert _patch_msgs(eng.tick(7)) == [
        (7, remote.patch_prepare(1, "lead/corne").data),
        (7, remote.patch_apply(1).data),
    ]
    eng.on_program_change(6)  # A07, sans entrée : les patchs en place sont gardés
    assert _patch_msgs(eng.tick(8)) == []


def test_second_program_change_before_the_bar_wins(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(1))
    eng.on_start()
    eng.set_patterns(PatternTable(patterns={"A01": {13: "pad/brume"}, "A02": {13: "bass/sub"}}))
    eng.tick(TICK)
    advance(eng, 1, 3 * 96 + 80)
    eng.on_program_change(0)
    eng.on_program_change(1)
    sent: list[tuple[int, tuple[int, ...]]] = []
    for k in range(3 * 96 + 80, 4 * 96 + 20):
        eng.clock.tick(k * TICK)
        sent += _patch_msgs(eng.tick(k * TICK))
    assert [data for _, data in sent] == [
        remote.patch_prepare(0, "pad/brume").data,
        remote.patch_prepare(0, "bass/sub").data,  # remplace la préparation d'avant
        remote.patch_apply(0).data,  # un seul « applique »
    ]


def test_track_outside_the_synth_is_ignored(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.set_patterns(PatternTable(patterns={"A01": {5: "pad/brume"}}))
    eng.tick(0)
    eng.on_program_change(0)
    assert _patch_msgs(eng.tick(1)) == []


# --- slice 39.B : ranger et effacer depuis la MK2, patch en place dit par l'app ---


def _browsing(cfg: Config, tmp_path: Path, program: int | None = 11) -> Engine:
    """Calque du synthé, BROWSE tenu, pattern A12 reçu de la DT2, table vide sur disque."""
    eng = Engine(cfg)
    eng.set_patterns(PatternTable(), tmp_path / "solaris.patterns.yaml")
    if program is not None:
        eng.on_program_change(program)
    scene_tap(eng, -SECOND)
    eng.handle(ButtonEvent("BROWSE", True), MS)
    return eng


def test_store_writes_the_patches_in_place_for_the_current_pattern(
    cfg: Config, tmp_path: Path
) -> None:
    eng = _browsing(cfg, tmp_path)
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", MS)
    eng.on_synth_patch(1, remote.STATE_SAVED, "lead/corne", MS)
    eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)
    assert eng.last_control == "A12 SAVED"
    assert eng.patterns.patches("A12") == {13: "pad/brume", 14: "lead/corne"}
    path = tmp_path / "solaris.patterns.yaml"
    assert path.read_text(encoding="utf-8") == "A12:\n  13: pad/brume\n  14: lead/corne\n"
    # partie 2 éteinte, patch retouché : l'entrée est remplacée, la track 14 n'y est plus
    eng.on_synth_patch(0, remote.STATE_EDITED, "bass/sub", 3 * MS)
    eng.on_synth_patch(1, remote.STATE_OFF, "", 3 * MS)
    eng.handle(ButtonEvent("MASTER_PUSH", True), 4 * MS)
    assert eng.last_control == "A12 SAVED (PATCH NOT SAVED)"
    assert path.read_text(encoding="utf-8") == "A12:\n  13: bass/sub\n"


def test_store_is_refused_without_pattern_synth_or_library_patch(
    cfg: Config, tmp_path: Path
) -> None:
    path = tmp_path / "solaris.patterns.yaml"
    eng = _browsing(cfg, tmp_path, program=None)
    eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)
    assert eng.last_control == "NO PATTERN"
    eng = _browsing(cfg, tmp_path)
    eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)
    assert eng.last_control == "NO SYNTH"  # l'app n'a rien dit
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", MS)
    eng.on_synth_patch(1, remote.STATE_SAVED, "", MS)  # patch hors de patches/
    eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)
    assert eng.last_control == "SYN2: NOT IN PATCHES"
    eng.on_synth_patch(1, remote.STATE_OFF, "", MS)
    eng.handle(ButtonEvent("MASTER_PUSH", True), 5 * SECOND)  # l'app s'est tue depuis 5 s
    assert eng.last_control == "NO SYNTH"
    assert not path.exists() and eng.patterns.patterns == {}


def test_erase_removes_the_entry_and_keeps_the_gesture_loop(cfg: Config, tmp_path: Path) -> None:
    eng = _browsing(cfg, tmp_path)
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", MS)
    eng.on_synth_patch(1, remote.STATE_OFF, "", MS)
    eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)
    eng.handle(ButtonEvent("ERASE", True), 3 * MS)
    eng.handle(ButtonEvent("ERASE", False), 4 * MS)
    assert eng.last_control == "A12 ERASED" and eng.patterns.patterns == {}
    assert (tmp_path / "solaris.patterns.yaml").read_text(encoding="utf-8") == ""
    eng.handle(ButtonEvent("ERASE", True), 5 * MS)
    assert eng.last_control == "A12: NO ENTRY"


def test_patch_in_place_replaces_what_the_table_asked(cfg: Config) -> None:
    """Un patch chargé au Mac est vu : repasser sur le pattern le redemande."""
    eng = Engine(cfg)
    eng.set_patterns(PatternTable(patterns={"A06": {13: "pad/brume"}}))
    eng.tick(0)
    eng.on_program_change(5)
    assert len(_patch_msgs(eng.tick(1))) == 2  # prépare, applique
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", 2)
    eng.on_program_change(5)
    assert _patch_msgs(eng.tick(3)) == []  # en place : rien
    eng.on_synth_patch(0, remote.STATE_SAVED, "bass/sub", 4)  # changé au clavier du Mac
    eng.on_program_change(5)
    assert len(_patch_msgs(eng.tick(5))) == 2


def test_store_and_erase_leave_a_notice_for_the_synth_screens(cfg: Config, tmp_path: Path) -> None:
    """Le geste se fait sous les écrans de l'app : son message y est incrusté par main."""
    eng = _browsing(cfg, tmp_path)
    eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)
    assert eng.synth_notice == "NO SYNTH"
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", MS)
    eng.on_synth_patch(1, remote.STATE_OFF, "", MS)
    eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)
    assert eng.synth_notice == "A12 SAVED"
    eng.handle(ButtonEvent("ERASE", True), 3 * MS)
    assert eng.synth_notice == "A12 ERASED"


def test_pattern_tags_tell_pattern_saved_state_and_focused_part(
    cfg: Config, tmp_path: Path
) -> None:
    eng = _browsing(cfg, tmp_path)
    assert eng.perf and eng.synth_part == 0
    assert eng.pattern_tags(MS) == (None, None)  # l'app n'a rien dit
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", MS)
    eng.on_synth_patch(1, remote.STATE_SAVED, "lead/corne", MS)
    assert eng.pattern_tags(MS) == (("A12 UNSAVED", True), ("A12 UNSAVED", False))
    eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)
    assert eng.pattern_tags(2 * MS) == (("A12 SAVED", True), ("A12 SAVED", False))
    # un autre patch parcouru sur la partie 2, partie 1 éteinte : seule la 2 a une étiquette
    eng.on_synth_patch(0, remote.STATE_OFF, "", 3 * MS)
    eng.on_synth_patch(1, remote.STATE_SAVED, "bass/sub", 3 * MS)
    assert eng.pattern_tags(3 * MS) == (None, ("A12 UNSAVED", False))
    assert eng.pattern_tags(5 * SECOND) == (None, None)  # l'app s'est tue
    eng.perf = False  # une zone a quitté la page PERF : le bandeau de l'app y est
    assert eng.pattern_tags(3 * MS) == (None, None)


def test_pattern_tags_without_pattern(cfg: Config, tmp_path: Path) -> None:
    eng = _browsing(cfg, tmp_path, program=None)
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", MS)
    assert eng.pattern_tags(MS)[0] == ("NO PATTERN", True)


def test_arp_flashes_the_pad_of_the_note_it_plays(cfg: Config) -> None:
    """ARPG : le pad dont la note joue est plein le temps du pas, les autres pads de
    l'arpège éteints (0,45 de la couleur ne se distinguait pas du plein sur la MK2)."""
    eng = arp(cfg)
    a, b = _index(1), _index(3)
    full = [eng._pad_full(p)[0] for p in (1, 3)]
    back = [(0, 0, 0), (0, 0, 0)]
    press(eng, 13 * TICK, pad=a)
    press(eng, 13 * TICK, pad=b)
    eng.tick(13 * TICK + 4 * MS)  # la première note sonne : pad 1
    assert (eng.leds().pads[a], eng.leds().pads[b]) == (full[0], back[1])
    eng.leds_dirty = False
    eng.tick(18 * TICK - 10 * MS)  # la suivante est prête, pas encore jouée : tout en retrait
    assert eng.leds_dirty and (eng.leds().pads[a], eng.leds().pads[b]) == (back[0], back[1])
    eng.tick(18 * TICK + MS)  # elle sonne : pad 3
    assert (eng.leds().pads[a], eng.leds().pads[b]) == (back[0], full[1])
    eng.mode = "KEYS"  # l'arpège en fond d'un autre mode ne marque pas les pads
    assert eng.leds().pads[b] not in (full[1], back[1])


def test_erase_in_arpg_clears_the_arp_first_then_the_loop(cfg: Config) -> None:
    """ERASE bref en deux temps : les notes de l'arpège, maintien gardé, puis la boucle."""
    eng = arp(cfg)
    btn(eng, "NOTE_REPEAT")  # maintien
    btn(eng, "NOTE_REPEAT", False)
    a = _index(1)
    press(eng, 13 * TICK, pad=a)
    eng.handle(PadEvent(a, False, 0), 14 * TICK)
    assert eng._arp_notes
    btn(eng, "ERASE", t=15 * TICK)
    btn(eng, "ERASE", False, t=16 * TICK)
    assert not eng._arp_notes and eng.last_control == "ARP CLEAR"
    assert eng.mode == "ARPG" and eng.arp_hold
    assert _ons(eng.tick(24 * TICK)) == []  # plus rien ne joue
    note = eng.target(3)[1]
    press(eng, 25 * TICK, pad=_index(3))  # un pad : l'arpège repart
    assert _ons(eng.tick(30 * TICK - 10 * MS)) == [note]


def test_arp_flashes_the_pad_of_the_note_played_not_the_held_one(cfg: Config) -> None:
    """Accord : un seul pad tenu, trois notes ; c'est le pad de la note jouée qui s'allume."""
    eng = arp(cfg)
    eng.arp_chord = "tri"
    held = _index(1)
    press(eng, 13 * TICK, pad=held)
    lit: list[set[int]] = []
    for k in (18, 24):
        note = _ons(eng.tick(k * TICK - 10 * MS))[0]
        eng.tick(k * TICK + MS)  # la note sonne
        pads = eng.leds().pads
        want = {i for i in range(len(pads)) if eng.target(pad_label(i))[1] == note}
        on = {i for i in range(len(pads)) if pads[i] == eng._pad_full(pad_label(i))[0]}
        assert want and want <= on and held not in on  # le pad tenu reste éteint
        lit.append(want)
    assert lit[0] != lit[1]
    root = eng.target(1)[1]
    assert eng._pads_of(root + 24) >= eng._pads_of(root) == {1}  # hors des pads : autre octave


def test_arp_velocity_never_falls_under_the_strike_while_held(cfg: Config) -> None:
    """Pad tenu : la pression monte la vélocité au-dessus de la frappe, jamais en dessous."""
    eng = arp(cfg)
    pad = _index(1)
    first = press(eng, 13 * TICK, pressure=1800, pad=pad)
    strike = next(m.velocity for _, m in first if isinstance(m, NoteOn))
    assert 1 < strike < 127

    def played(k: int) -> int:
        return next(m.velocity for _, m in eng.tick(k * TICK - 10 * MS) if isinstance(m, NoteOn))

    eng.handle(PadEvent(pad, True, 600), 14 * TICK)  # le doigt se détend
    assert played(18) == strike
    eng.handle(PadEvent(pad, True, 3000), 19 * TICK)  # il appuie plus fort que la frappe
    assert played(24) == 127
    eng.handle(PadEvent(pad, True, 600), 25 * TICK)  # il relâche : retour à la frappe
    assert played(30) == strike


# --- slice 40.B : mode SEQ, façade du séquenceur de miss-tables --------------------


def _seq_state(
    track: int, page: int, length: int = 16, head: int | None = None, trigs: tuple[int, ...] = ()
) -> remote.SeqPage:
    """État rendu par l'app : `length` pas, trigs aux rangs `trigs` de la page."""
    first = page * 16
    steps = tuple(
        remote.STEP_BEYOND
        if first + i >= length
        else remote.STEP_TRIG
        if i in trigs
        else remote.STEP_EMPTY
        for i in range(16)
    )
    return remote.SeqPage(track, page, length, head, steps)


def _sysex(out: list[Timed]) -> list[tuple[int, ...]]:
    return [m.data for _, m in out if isinstance(m, remote.PatchSysex)]


def test_seq_mode_asks_the_app_for_the_page_of_the_selected_track(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.track = 5
    grid(eng)
    assert eng.mode_name == "SEQ" and eng.last_control == "SEQ T05 A"
    assert _sysex(eng.tick(MS)) == [(0x7D, 0x0A, 4, 0)]  # track 5, page A
    assert _sysex(eng.tick(2 * MS)) == []  # demandée une fois
    eng.on_seq_page(_seq_state(4, 0), 3 * MS)
    btn(eng, "SELECT", t=4 * MS)  # SELECT + pad 13 : la track change, la page est redemandée
    eng.handle(PadEvent(_index(13), True, 2500), 4 * MS)
    eng.handle(PadEvent(_index(13), False, 0), 5 * MS)
    btn(eng, "SELECT", False, t=5 * MS)
    assert _sysex(eng.tick(6 * MS)) == [(0x7D, 0x0A, 12, 0)]  # track 13 : la partie 1
    assert eng.grid_state is None  # l'état en main est celui de la track 5
    # l'app ne rend rien (relancée) : redemandée après 3 s
    assert _sysex(eng.tick(4 * SECOND)) == [(0x7D, 0x0A, 12, 0)]
    keys(eng, 5 * SECOND)
    assert _sysex(eng.tick(9 * SECOND)) == []  # hors de SEQ : plus rien


def test_seq_pad_sends_press_with_the_track_note_pressure_and_release(cfg: Config) -> None:
    eng = Engine(cfg)
    press(eng, 0, pad=_index(3))  # note jouée au clavier sur la track 1 : D5
    eng.handle(PadEvent(_index(3), False, 0), 10 * MS)
    grid(eng, 20 * MS)
    eng.tick(21 * MS)
    eng.on_seq_page(_seq_state(0, 0), 22 * MS)
    pad = _index(13)  # en haut à gauche : pas 1
    assert _sysex(eng.handle(PadEvent(pad, True, 3000), 30 * MS)) == []  # fenêtre de vélocité
    assert _sysex(eng.tick(33 * MS)) == [(0x7D, 0x07, 0, 0, 127, 62)]
    full = cfg.aftertouch.full_scale
    assert _sysex(eng.handle(PadEvent(pad, True, full), 400 * MS)) == [(0x7D, 0x08, 0, 0, 127)]
    assert _sysex(eng.handle(PadEvent(pad, True, full // 2), 500 * MS)) == []  # ne redescend pas
    assert _sysex(eng.handle(PadEvent(pad, False, 0), 600 * MS)) == [(0x7D, 0x09, 0, 0)]
    # appui plus court que la fenêtre : frappe et relâché partent ensemble, sans note MIDI
    eng.handle(PadEvent(_index(2), True, 3000), 700 * MS)  # pas 14
    out = eng.handle(PadEvent(_index(2), False, 0), 701 * MS)
    assert _sysex(out) == [(0x7D, 0x07, 0, 13, 127, 62), (0x7D, 0x09, 0, 13)]
    assert not [m for _, m in out if isinstance(m, NoteOn)]


def test_seq_trig_note_defaults_to_the_bank_tonic_and_navigate_plays_the_keyboard(
    cfg: Config,
) -> None:
    eng = Engine(cfg)
    eng.track = 9
    grid(eng)
    eng.tick(MS)
    eng.on_seq_page(_seq_state(8, 0), 2 * MS)
    tonic = eng.target(1)[1]  # rien joué sur la track 9 : le pad 1 du clavier
    eng.handle(PadEvent(_index(13), True, 3000), 10 * MS)
    assert _sysex(eng.tick(13 * MS)) == [(0x7D, 0x07, 8, 0, 127, tonic)]
    eng.handle(PadEvent(_index(13), False, 0), SECOND)
    btn(eng, "NAVIGATE", t=2 * SECOND)  # NAVIGATE tenu : le clavier
    out = press(eng, 2 * SECOND, pad=_index(5))
    assert [m for _, m in out] == [NoteOn(8, tonic + 4, 127)]
    eng.handle(PadEvent(_index(5), False, 0), 3 * SECOND)
    btn(eng, "NAVIGATE", False, t=3 * SECOND)
    eng.handle(PadEvent(_index(14), True, 3000), 4 * SECOND)  # pas 2 : la note jouée
    assert _sysex(eng.tick(4 * SECOND + 3 * MS))[-1] == (0x7D, 0x07, 8, 1, 127, tonic + 4)


def test_seq_pads_wait_for_the_app_and_leaving_releases_held_steps(cfg: Config) -> None:
    eng = Engine(cfg)
    grid(eng)
    eng.tick(MS)
    assert _sysex(press(eng, 10 * MS, pad=_index(13))) == []  # l'app n'a rien rendu
    assert eng.last_control == "SEQ: NO SYNTH"
    eng.handle(PadEvent(_index(13), False, 0), 20 * MS)
    eng.on_seq_page(_seq_state(0, 0), 30 * MS)
    press(eng, 40 * MS, pad=_index(13))
    out = eng.handle(ButtonEvent("PAD_MODE", True), 50 * MS)  # sortie de SEQ, pad tenu
    assert _sysex(out) == [(0x7D, 0x09, 0, 0)]
    assert eng.handle(PadEvent(_index(13), False, 0), 60 * MS) == []  # pas de note au relâché


def test_seq_group_buttons_are_pages_and_shift_group_sets_the_length(cfg: Config) -> None:
    eng = Engine(cfg)
    grid(eng)
    eng.tick(MS)
    btn(eng, "GROUP_C", t=2 * MS)
    assert eng.grid_page == 2 and eng.bank is None  # la banque n'est pas touchée en SEQ
    assert eng.last_control == "SEQ PAGE C"
    assert _sysex(eng.tick(3 * MS)) == [(0x7D, 0x0A, 0, 2)]
    eng.on_seq_page(_seq_state(0, 2, length=48), 4 * MS)
    eng.handle(PadEvent(_index(14), True, 3000), 5 * MS)  # pas 2 de la page C : pas 34
    assert _sysex(eng.tick(8 * MS)) == [(0x7D, 0x07, 0, 33, 127, eng.target(1)[1])]
    eng.handle(PadEvent(_index(14), False, 0), 9 * MS)
    btn(eng, "SHIFT", t=10 * MS)
    out = eng.handle(ButtonEvent("GROUP_B", True), 10 * MS)  # la séquence s'arrête à la page B
    btn(eng, "SHIFT", False, t=10 * MS)
    assert eng.grid_page == 1 and eng.last_control == "SEQ LEN 32"
    assert _sysex(out) == [(0x7D, 0x0C, 0, 2)]
    assert _sysex(eng.tick(11 * MS)) == [(0x7D, 0x0A, 0, 1)]  # la page B, redemandée


def test_seq_leds_show_steps_head_and_pages(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(300))
    eng.track = 3
    grid(eng)
    eng.tick(MS)
    color, dim = cfg.track_colors[3], cfg.leds.dim
    assert eng.leds().pads == [(0, 0, 0)] * 16  # l'app n'a rien rendu
    eng.on_seq_page(_seq_state(2, 0, length=24, head=17, trigs=(0, 5)), 2 * MS)
    leds = eng.leds()
    assert leds.pads[_index(13)] == color  # pas 1 : trig, plein
    assert leds.pads[_index(14)] == scale(color, dim)  # pas 2 : vide, faible
    assert leds.pads[_index(10)] == color  # pas 6
    beat = eng.phrase_state is None or eng.phrase_state.half_beat_on
    white = (LED_MAX, LED_MAX, LED_MAX)
    assert leds.groups[0] == color  # page affichée
    assert leds.groups[1] == (white if beat else scale(color, dim))  # page en lecture
    assert leds.groups[2:] == [(0, 0, 0)] * 6  # au-delà de la longueur
    assert leds.buttons["PAD_MODE"] == LED_MAX and leds.buttons["NAVIGATE"] == round(LED_MAX * dim)
    btn(eng, "GROUP_B", t=3 * MS)
    eng.tick(4 * MS)
    eng.on_seq_page(_seq_state(2, 1, length=24, head=17, trigs=(3,)), 5 * MS)
    leds = eng.leds()
    assert leds.pads[_index(14)] == white  # pas 18 : la tête de lecture
    assert leds.pads[_index(16)] == color  # pas 20 : trig
    assert leds.pads[_index(9)] == scale(color, dim)  # pas 21, vide
    assert leds.pads[_index(5)] == (0, 0, 0)  # pas 25 : au-delà de la longueur
    keys(eng, 6 * MS)
    assert eng.leds().groups != leds.groups  # hors de SEQ : GROUP revient au compteur


# --- slice 40.C : copier, vider, figer un arpège dans SEQ ---------------------------


def _grid_ready(cfg: Config, track: int = 1) -> Engine:
    """Moteur en SEQ, page A de `track` rendue par l'app."""
    eng = Engine(cfg)
    eng.track = track
    grid(eng)
    eng.tick(MS)
    eng.on_seq_page(_seq_state(track - 1, 0, length=32), 2 * MS)
    return eng


def _hit(eng: Engine, pad: int, t: int) -> list[tuple[int, ...]]:
    out = eng.handle(PadEvent(_index(pad), True, 3000), t)
    return _sysex(out + eng.handle(PadEvent(_index(pad), False, 0), t + MS))


def test_seq_duplicate_copies_steps_pages_and_the_whole_sequence(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    btn(eng, "DUPLICATE", t=SECOND)
    assert eng.leds().buttons["DUPLICATE"] == round(LED_MAX * cfg.leds.dim)
    assert _hit(eng, 13, SECOND) == [] and eng.last_control == "COPY STEP 1"  # la source
    assert eng.leds().buttons["DUPLICATE"] == LED_MAX
    assert _hit(eng, 15, SECOND + 10 * MS) == [(0x7D, 0x0D, 4, 0, 2)]  # vers le pas 3
    assert _sysex(eng.handle(ButtonEvent("GROUP_B", True), 2 * SECOND)) == []  # page B affichée
    eng.tick(2 * SECOND + MS)
    eng.on_seq_page(_seq_state(4, 1, length=32), 2 * SECOND + 2 * MS)
    assert _hit(eng, 13, 2 * SECOND + 10 * MS) == [(0x7D, 0x0D, 4, 0, 16)]  # pas 17
    btn(eng, "DUPLICATE", False, t=3 * SECOND)
    # DUPLICATE tenu, sans pad : le premier GROUP est la page source
    btn(eng, "DUPLICATE", t=4 * SECOND)
    assert _sysex(eng.handle(ButtonEvent("GROUP_A", True), 4 * SECOND)) == []
    assert eng.last_control == "COPY PAGE A"
    assert _sysex(eng.handle(ButtonEvent("GROUP_D", True), 4 * SECOND)) == [(0x7D, 0x0E, 4, 0, 3)]
    assert eng.grid_page == 3 and eng.last_control == "COPY PAGE A > D"
    # DUPLICATE + SELECT + pad 9 : la séquence entière vers la track 9, sans la sélectionner
    btn(eng, "SELECT", t=5 * SECOND)
    assert _hit(eng, 9, 5 * SECOND) == [(0x7D, 0x0F, 4, 8)]
    assert eng.track == 5 and eng.last_control == "COPY SEQ T05 > T09"
    btn(eng, "SELECT", False, t=6 * SECOND)
    btn(eng, "DUPLICATE", False, t=6 * SECOND)
    assert eng.leds().buttons["DUPLICATE"] == round(LED_MAX * cfg.leds.dim)


def test_seq_erase_clears_a_step_a_page_and_the_sequence_in_two_taps(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    btn(eng, "ERASE", t=SECOND)
    assert _hit(eng, 14, SECOND) == [(0x7D, 0x10, 4, 3, 1)]  # pas 2 : ses verrous, sinon le pas
    out = eng.handle(ButtonEvent("GROUP_B", True), SECOND)
    assert _sysex(out) == [(0x7D, 0x10, 4, 1, 1)] and eng.grid_page == 0  # la page B
    assert _sysex(eng.handle(ButtonEvent("ERASE", False), SECOND)) == []  # ERASE a servi
    btn(eng, "ERASE", t=2 * SECOND)  # bref, sans pad : demande
    assert _sysex(eng.handle(ButtonEvent("ERASE", False), 2 * SECOND)) == []
    assert eng.last_control == "SEQ CLEAR ? ERASE"
    btn(eng, "ERASE", t=3 * SECOND)  # second appui dans les 3 s : la séquence est vidée
    assert _sysex(eng.handle(ButtonEvent("ERASE", False), 3 * SECOND)) == [(0x7D, 0x10, 4, 2, 0)]
    btn(eng, "ERASE", t=4 * SECOND)  # la demande ne vaut qu'une fois
    assert _sysex(eng.handle(ButtonEvent("ERASE", False), 4 * SECOND)) == []
    btn(eng, "ERASE", t=9 * SECOND)  # plus de 3 s après : redemandé
    assert _sysex(eng.handle(ButtonEvent("ERASE", False), 9 * SECOND)) == []


def test_duplicate_pad_mode_freezes_the_arpeggio_into_seq(cfg: Config) -> None:
    eng = arp(cfg, running_clock(300))
    btn(eng, "NOTE_REPEAT")  # maintien
    first, third = eng.target(1)[1], eng.target(3)[1]
    press(eng, 1 * TICK, pad=_index(1))
    press(eng, 1 * TICK, pad=_index(3))
    btn(eng, "DUPLICATE", t=3 * TICK)
    out = _sysex(eng.handle(ButtonEvent("PAD_MODE", True), 3 * TICK))
    assert eng.mode == "SEQ" and not eng.arp and eng.last_control == "SEQ COPY T01"
    assert out[0] == (0x7D, 0x10, 0, 2, 0)  # la SEQ de la track est vidée d'abord
    writes = [d for d in out[1:] if d[1] == 0x11]
    assert out[-1][1] == 0x21  # 43.B : le swing est redit à l'entrée en SEQ
    assert len(writes) == len(out) - 2 == 128  # 8 mesures en doubles croches
    assert [d[3] for d in writes] == list(range(128))
    assert {d[6] for d in writes} == {first, third} and writes[0][6] != writes[1][6]
    assert {d[5] for d in writes} == {round(4 * eng.arp_gate / 100)}  # durée en quarts de pas
    assert _ons(eng.tick(40 * TICK)) == []  # l'arpège ne joue plus


def test_freeze_needs_notes_and_a_running_transport(cfg: Config) -> None:
    eng = arp(cfg, running_clock(300))
    btn(eng, "DUPLICATE")
    assert _sysex(eng.handle(ButtonEvent("PAD_MODE", True), TICK)) == []
    assert eng.mode == "ARPG" and eng.last_control == "SEQ COPY: NO NOTES"
    stopped = arp(cfg, ClockTracker())
    stopped.handle(PadEvent(_index(1), True, 3000), 0)
    stopped.tick(3 * MS)
    btn(stopped, "DUPLICATE")
    assert _sysex(stopped.handle(ButtonEvent("PAD_MODE", True), 4 * MS)) == []
    assert stopped.mode == "ARPG" and stopped.last_control.startswith("SEQ COPY:")


def test_seq_relay_sends_the_app_notes_and_locks_to_the_dt2_tracks(cfg: Config) -> None:
    eng = Engine(cfg)
    assert eng.on_seq_relay((0x90, 36, 110), MS) == [(MS, NoteOn(0, 36, 110))]  # track 1
    assert eng.on_seq_relay((0x80, 36, 0), MS) == [(MS, NoteOff(0, 36))]
    assert eng.on_seq_relay((0x9E, 60, 0), MS) == [(MS, NoteOff(14, 60))]  # track 15, vélocité 0
    assert eng.on_seq_relay((0x9C, 60, 100), MS) == []  # track 13 : une partie du synthé
    assert eng.on_seq_relay((0x9F, 40, 100), MS) == []  # track 16 : pas relayée
    assert eng.on_seq_relay((0x90, 36), MS) == []
    before = eng.faders.value(3, 74)
    assert eng.on_seq_relay((0xB2, 74, 100), MS) == [(MS, ControlChange(2, 74, 100))]
    assert eng.faders.value(3, 74) == before  # un verrou ne change pas la valeur de la track
    assert eng.on_seq_free(2, 74, MS) == [(MS, ControlChange(2, 74, before))]  # fin du verrou
    assert eng.on_seq_free(15, 74, MS) == []
    assert eng.on_seq_relay((0xB2, eng.faders.mute_cc, 1), MS) == []  # jamais un mute


def test_seq_pad_held_and_encoder_locks_a_cc_in_the_app(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    name, param = eng.faders.page[0]
    before = eng.faders.value(5, param)
    eng.handle(PadEvent(_index(14), True, 3000), SECOND)
    eng.tick(SECOND + 100 * MS)  # la frappe est partie à la fin de la fenêtre de vélocité
    out = eng.handle(EncoderEvent(1, 40, 0), SECOND + 500 * MS) + eng.tick(SECOND + 501 * MS)
    locks = [d for d in _sysex(out) if d[1] == 0x12]
    assert locks and locks[-1][:4] == (0x7D, 0x12, 4, param)
    assert all(not isinstance(m, ControlChange) for _, m in out)  # rien vers la DT2
    assert eng.faders.value(5, param) == before  # la valeur de la track ne bouge pas
    assert eng.last_control == f"T05 LOCK {name} {locks[-1][4]}"
    assert locks[-1][4] > before or before == 127
    eng.handle(PadEvent(_index(14), False, 0), 2 * SECOND)
    assert eng._grid_locks == {}


def test_seq_file_and_pattern_are_told_to_the_app(cfg: Config, tmp_path: Path) -> None:
    eng = Engine(cfg)
    eng.set_patterns(PatternTable(), tmp_path / "solaris.patterns.yaml")
    path = (tmp_path / "solaris.seq.json").resolve()
    assert eng.seq_path == path
    assert _seq_file_msgs(eng.tick(MS)) == [remote.seq_file(path).data]
    eng.on_program_change(11)  # transport arrêté : tout de suite
    assert _seq_file_msgs(eng.tick(2 * MS)) == [remote.seq_pattern(11).data]


def test_seq_pattern_is_told_at_the_bar_of_the_change(cfg: Config) -> None:
    eng = Engine(cfg, running_clock(1))
    eng.on_start()
    advance(eng, 1, 3 * 96 + 86 + 1)  # 10 clocks avant la 5ᵉ mesure
    eng.on_program_change(51)
    sent: list[tuple[int, tuple[int, ...]]] = []
    for k in range(3 * 96 + 87, 4 * 96 + 20):
        eng.clock.tick(k * TICK)
        out = eng.tick(k * TICK)
        sent += [(t, m.data) for t, m in out if isinstance(m, PatchSysex)]
    assert [data for _, data in sent] == [remote.seq_pattern(51).data]
    assert abs(sent[0][0] - 4 * 96 * TICK) < TICK // 4  # la barre où la DT2 change


def test_seq_file_is_told_again_to_an_app_without_file(cfg: Config, tmp_path: Path) -> None:
    eng = Engine(cfg)
    eng.set_patterns(PatternTable(), tmp_path / "solaris.patterns.yaml")
    eng.on_program_change(11)
    eng.tick(MS)
    eng.on_seq_state(remote.SEQ_NO_FILE, None, 2 * SECOND)  # app relancée
    path = (tmp_path / "solaris.seq.json").resolve()
    assert _seq_file_msgs(eng.tick(2 * SECOND)) == [
        remote.seq_file(path).data,
        remote.seq_pattern(11).data,
    ]
    eng.on_seq_state(remote.SEQ_NO_FILE, None, 2 * SECOND + MS)  # redite trop proche
    assert _seq_file_msgs(eng.tick(2 * SECOND + MS)) == []
    eng.on_seq_state(remote.SEQ_SAVED, 3, 4 * SECOND)  # pattern de l'app en retard
    assert _seq_file_msgs(eng.tick(4 * SECOND)) == [remote.seq_pattern(11).data]


def test_store_and_erase_reach_the_sequences_too(cfg: Config, tmp_path: Path) -> None:
    eng = _browsing(cfg, tmp_path)
    eng.tick(MS)
    out = eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)  # aucune partie dite : pas de patch
    assert _seq_file_msgs(out) == [remote.seq_store().data]
    assert eng.synth_notice == "NO SYNTH"
    out = eng.handle(ButtonEvent("ERASE", True), 3 * MS)
    assert _seq_file_msgs(out) == [remote.seq_store(erase=True).data]


def test_pattern_tag_is_unsaved_while_the_sequences_are(cfg: Config, tmp_path: Path) -> None:
    eng = _browsing(cfg, tmp_path)
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", MS)
    eng.handle(ButtonEvent("MASTER_PUSH", True), 2 * MS)
    assert eng._seq_saved(3 * MS)  # app muette sur ses séquences : le témoin ne dépend que du patch
    eng.on_seq_state(remote.SEQ_UNSAVED, 11, 3 * MS)
    assert not eng._seq_saved(3 * MS)
    eng.on_seq_state(remote.SEQ_SAVED, 11, 4 * MS)
    assert eng._seq_saved(4 * MS)


def test_seq_messages_of_the_file_table() -> None:
    assert remote.seq_pattern(17).data == (0x7D, 0x15, 17)
    assert remote.seq_store().data == (0x7D, 0x16, 0)
    assert remote.seq_store(erase=True).data == (0x7D, 0x16, 1)
    assert remote.seq_file(Path("/p/a.seq.json")).data[:3] == (0x7D, 0x14, ord("/"))
    with pytest.raises(remote.SeqRangeError):
        remote.seq_file(Path("projects/a.seq.json"))
    with pytest.raises(remote.SeqRangeError):
        remote.seq_file(Path("/données/a.seq.json"))
    assert remote.seq_state((0x7D, 0x17, 2, 17)) == (2, 17)
    assert remote.seq_state((0x7D, 0x17, 0, 0x7F)) == (0, None)
    assert remote.seq_state((0x7D, 0x17, 4, 0)) is None


def test_seq_messages_of_speed_and_length() -> None:
    assert remote.seq_speed(16, 6).data == (0x7D, 0x18, 16, 6)
    assert remote.seq_steps(3, 128).data == (0x7D, 0x19, 3, 127)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_speed(16, 7)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_steps(3, 0)


def test_step_held_is_the_fill_of_the_sequences(cfg: Config) -> None:
    """33.C de miss-tables : STEP tenu = `FILL`, dans tous les modes."""
    eng = Engine(cfg)
    assert 0 < eng.leds().buttons["STEP"] < LED_MAX
    out = eng.handle(ButtonEvent("STEP", True), MS)
    assert [m for _, m in out] == [remote.seq_fill(True)]
    assert eng.filling and eng.leds().buttons["STEP"] == LED_MAX
    out = eng.handle(ButtonEvent("STEP", False), 2 * MS)
    assert [m for _, m in out] == [remote.seq_fill(False)]
    assert not eng.filling
    assert remote.seq_fill(True).data == (0x7D, 0x1A, 0, 1)


# --- slice 40.H : pages TRIG et SETUP, zones du synthé et accords en SEQ ------------


from mr_brain.remote import Remote  # noqa: E402


def _remotes(out: list[Timed]) -> list[Remote]:
    return [m for _, m in out if isinstance(m, Remote)]


def test_seq_screen_button_1_walks_trig1_trig2_setup_then_the_track_pages(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    assert not eng.synth_page
    seen = []
    for i in range(4):
        out = eng.handle(ButtonEvent("DISPLAY_1", True), SECOND + i * MS)
        seen.append((_remotes(out), eng.last_control, eng.synth_page))
    assert seen == [
        ([Remote(110, 1)], "SEQ TRIG1", True),
        ([Remote(110, 2)], "SEQ TRIG2", True),
        ([Remote(110, 3)], "SEQ SETUP", True),
        ([Remote(110, 0)], "SEQ TRACK PAGES", False),
    ]
    eng.handle(ButtonEvent("DISPLAY_1", True), 2 * SECOND)
    assert eng.leds().buttons["DISPLAY_1"] == LED_MAX
    assert eng.leds().buttons["DISPLAY_2"] == 0  # track de la DT2 : boutons 2 à 6 sans effet
    assert _remotes(eng.handle(ButtonEvent("DISPLAY_3", True), 2 * SECOND + MS)) == []
    assert eng.grid_view == 1 and eng.grid_zone is None


def test_seq_screen_buttons_7_and_8_open_the_two_cc_pages_of_a_dt2_track(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    leds = eng.leds().buttons
    assert leds["DISPLAY_7"] == LED_MAX and 0 < leds["DISPLAY_8"] < LED_MAX  # page 1 affichée
    assert leds["DISPLAY_6"] == 0
    assert _remotes(eng.handle(ButtonEvent("DISPLAY_8", True), SECOND)) == []
    assert eng.faders.page_index == 1 and eng.last_control == "T05 PAGE 2"
    assert not eng.synth_page and eng.grid_zone is None
    leds = eng.leds().buttons
    assert leds["DISPLAY_8"] == LED_MAX and 0 < leds["DISPLAY_7"] < LED_MAX
    # depuis une page TRIG : l'app reprend ses écrans, les deux LED sont faibles entre-temps
    eng.handle(ButtonEvent("DISPLAY_1", True), 2 * SECOND)
    leds = eng.leds().buttons
    assert 0 < leds["DISPLAY_7"] < LED_MAX and 0 < leds["DISPLAY_8"] < LED_MAX
    out = _remotes(eng.handle(ButtonEvent("DISPLAY_7", True), 2 * SECOND + MS))
    assert out == [Remote(110, 0)]
    assert eng.grid_view == 0 and eng.faders.page_index == 0 and not eng.synth_page
    # l'encodeur 2 règle le CC de la page, vers la DT2
    name, cc = eng.faders.page[1]
    out = eng.handle(EncoderEvent(2, 60, 0), 3 * SECOND)
    assert any(isinstance(m, ControlChange) and m.control == cc for _, m in out), name


def test_seq_on_a_synth_track_opens_trig1_by_itself(cfg: Config) -> None:
    track = cfg.synth.channels[0]
    eng = Engine(cfg)
    eng.track = track
    grid(eng)
    assert Remote(110, 1) in _remotes(eng.tick(MS))  # pas de pages de CC sur une partie
    eng.on_seq_page(_seq_state(track - 1, 0, length=16, trigs=(0,)), 2 * MS)
    assert eng.grid_view == 1 and eng.synth_page
    # pad de pas tenu + encodeur : le tour va à la case de la page TRIG, pas en verrou de CC
    eng.handle(PadEvent(_index(13), True, 3000), SECOND)
    eng.tick(SECOND + 100 * MS)
    out = eng.handle(EncoderEvent(2, 5, 0), SECOND + 500 * MS) + eng.tick(SECOND + 501 * MS)
    assert Remote(17, 5) in _remotes(out)
    assert not [d for d in _sysex(out) if d[1] == 0x12]
    eng.handle(PadEvent(_index(13), False, 0), 2 * SECOND)
    # BROWSE ▶ ou ◀ : l'autre page TRIG (l'écran dit `TRIG 1/2`)
    assert _remotes(eng.handle(ButtonEvent("BROWSE_RIGHT", True), 2 * SECOND + MS)) == [
        Remote(110, 2)
    ]
    assert eng.last_control == "SEQ TRIG2"
    assert _remotes(eng.handle(ButtonEvent("BROWSE_LEFT", True), 2 * SECOND + 2 * MS)) == [
        Remote(110, 1)
    ]
    # le bouton 1 tourne sur TRIG1, TRIG2, SETUP, sans pages de track
    seen = []
    for i in range(3):
        eng.handle(ButtonEvent("DISPLAY_1", True), 3 * SECOND + i * MS)
        seen.append(eng.grid_view)
    assert seen == [2, 3, 1]
    # track de la DT2 : la page ouverte d'office se referme, les pages de CC reviennent
    eng = Engine(cfg)
    eng.track = track
    grid(eng)
    eng.tick(MS)
    eng.track = 5
    assert Remote(110, 0) in _remotes(eng.tick(2 * MS))
    assert eng.grid_view == 0 and not eng.synth_page
    # une page choisie à la main, elle, suit la track
    eng.handle(ButtonEvent("DISPLAY_1", True), SECOND)
    eng.track = track
    eng.tick(SECOND + MS)
    eng.track = 5
    eng.tick(SECOND + 2 * MS)
    assert eng.grid_view == 1


def test_seq_shift_scene_goes_to_the_other_synth_track(cfg: Config) -> None:
    first, second = cfg.synth.channels
    eng = _grid_ready(cfg, track=first)
    btn(eng, "SHIFT", t=SECOND)
    btn(eng, "SCENE", t=SECOND)
    btn(eng, "SCENE", False, t=SECOND)
    assert eng.mode == "SEQ" and eng.track == second and eng.grid_part == 1
    assert (0x7D, 0x0A, second - 1, 0) in _sysex(eng.tick(SECOND + MS))  # la page redemandée
    btn(eng, "SCENE", t=2 * SECOND)
    btn(eng, "SCENE", False, t=2 * SECOND)
    assert eng.track == first
    eng.track = 5  # une track de la DT2 : rien ne change
    btn(eng, "SCENE", t=3 * SECOND)
    btn(eng, "SCENE", False, t=3 * SECOND)
    assert eng.mode == "SEQ" and eng.track == 5


def test_seq_trig_page_sends_the_encoders_to_the_app_not_to_the_dt2(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    eng.handle(ButtonEvent("DISPLAY_1", True), SECOND)
    before = eng.faders.value(5, eng.faders.page[0][1])
    eng.handle(PadEvent(_index(14), True, 3000), SECOND + 10 * MS)
    eng.tick(SECOND + 100 * MS)
    out = eng.handle(EncoderEvent(1, 5, 0), SECOND + 500 * MS) + eng.tick(SECOND + 501 * MS)
    assert Remote(16, 5) in _remotes(out)  # pas bruts de l'encodeur 1 : la case NOTE
    assert not [d for d in _sysex(out) if d[1] == 0x12]  # pas un verrou de CC
    assert all(not isinstance(m, ControlChange) for _, m in out)
    assert eng.faders.value(5, eng.faders.page[0][1]) == before
    assert eng.last_control == "SEQ TRIG1 ENC 1"
    out = eng.handle(ButtonEvent("PAD_MODE", True), 2 * SECOND)  # sortie de SEQ vers KEYS
    assert eng.grid_view == 0
    assert Remote(110, 0) in _remotes(out)  # l'app rend ses écrans aux pages du patch


def test_seq_screen_buttons_open_the_synth_zones_in_elektron_order(cfg: Config) -> None:
    track = cfg.synth.channels[1]  # la partie 2
    eng = _grid_ready(cfg, track=track)
    assert eng.grid_view == 1  # 40.J : TRIG1 ouverte d'office sur une track du synthé
    zones = []
    for i in range(2, 9):
        out = _remotes(eng.handle(ButtonEvent(f"DISPLAY_{i}", True), SECOND + i * MS))
        if i == 2:
            assert out.pop(0) == Remote(110, 0)  # la page TRIG d'office est refermée
        assert out[0] == Remote(102, 1)  # la partie redite
        zones.append(out[1])
    # SRC, FLTR, AMP, FX, MOD (ENV puis LFO), OP, MATRIX
    assert zones == [Remote(103, z) for z in (2, 3, 4, 7, 8, 0, 1)]
    assert eng.last_control == "SYN2 MTRX" and eng.synth_page
    leds = eng.leds().buttons
    assert leds["DISPLAY_8"] == LED_MAX and 0 < leds["DISPLAY_2"] < LED_MAX
    out = _remotes(eng.handle(EncoderEvent(3, 2, 0), 2 * SECOND))
    assert Remote(18, 2) in out  # l'encodeur 3 va à la case de l'app
    out = _remotes(eng.handle(ButtonEvent("BROWSE_RIGHT", True), 2 * SECOND + MS))
    assert out == [Remote(104, 1)]  # la page suivante de la zone
    # TRIG depuis une zone, puis une zone depuis TRIG : l'app est prévenue
    assert _remotes(eng.handle(ButtonEvent("DISPLAY_1", True), 3 * SECOND)) == [Remote(110, 1)]
    assert eng.grid_zone is None
    out = _remotes(eng.handle(ButtonEvent("DISPLAY_2", True), 3 * SECOND + MS))
    assert out == [Remote(110, 0), Remote(102, 1), Remote(103, 2)]
    eng.track = 5  # une track de la DT2 : la zone ne vaut plus
    assert not eng.synth_page


def test_seq_held_step_and_keyboard_notes_make_a_chord(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    eng.handle(PadEvent(_index(14), True, 3000), SECOND)
    eng.tick(SECOND + 100 * MS)
    btn(eng, "NAVIGATE", t=SECOND + 200 * MS)
    out = press(eng, SECOND + 300 * MS, pad=_index(1))
    out += press(eng, SECOND + 400 * MS, pad=_index(3))
    notes = [d for d in _sysex(out) if d[1] == 0x1B]
    assert [d[:4] + d[5:] for d in notes] == [(0x7D, 0x1B, 4, 1, 1), (0x7D, 0x1B, 4, 1, 0)]
    assert notes[0][4] != notes[1][4]  # deux notes du clavier
    assert eng.last_control == f"SEQ NOTE {notes[1][4]}"


# --- slice 43.A : REC en SEQ, enregistrement en direct dans la séquence -----------------


def _rec(eng: Engine, t: int) -> None:
    btn(eng, "REC", True, t)
    btn(eng, "REC", False, t + MS)


def test_seq_rec_turns_the_pads_into_the_keyboard_and_sends_the_notes_to_the_app(
    cfg: Config,
) -> None:
    eng = _grid_ready(cfg, track=5)
    _rec(eng, SECOND)
    assert eng.grid_rec and eng.loop is None  # pas la boucle de gestes
    assert eng.loop_tag == "REC SEQ"
    out = press(eng, SECOND + 100 * MS, pad=_index(1))
    ons = [m for _, m in out if isinstance(m, NoteOn)]
    assert [m.channel for m in ons] == [4]  # la note sonne sur la track 5
    rec = [d for d in _sysex(out) if d[1] == 0x1D]
    assert rec == [(0x7D, 0x1D, 4, ons[0].note, ons[0].velocity)]
    assert not [d for d in _sysex(out) if d[1] == 0x07]  # aucun pad de pas
    out = eng.handle(PadEvent(_index(1), False, 0), SECOND + 400 * MS)
    out += eng.tick(SECOND + 401 * MS)
    assert [d for d in _sysex(out) if d[1] == 0x1F] == [(0x7D, 0x1F, 4, ons[0].note)]


def test_seq_rec_again_gives_the_steps_back_and_releases_the_held_notes(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    _rec(eng, SECOND)
    out = press(eng, SECOND + 100 * MS, pad=_index(2))
    note = next(d for d in _sysex(out) if d[1] == 0x1D)[3]
    out = eng.handle(ButtonEvent("REC", True), SECOND + 200 * MS)  # pad encore tenu
    out += eng.handle(ButtonEvent("REC", False), SECOND + 201 * MS)
    assert not eng.grid_rec and eng.loop_tag is None
    out += eng.tick(SECOND + 210 * MS)
    assert (0x7D, 0x1F, 4, note) in _sysex(out)
    eng.handle(PadEvent(_index(2), False, 0), SECOND + 300 * MS)
    out = eng.handle(PadEvent(_index(14), True, 3000), SECOND + 400 * MS)
    out += eng.tick(SECOND + 500 * MS)
    assert [d[1] for d in _sysex(out)] == [0x07]  # de nouveau un pad de pas


def test_seq_rec_ends_when_leaving_seq_and_rec_outside_seq_stays_the_loop(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    _rec(eng, SECOND)
    assert eng.grid_rec
    btn(eng, "PAD_MODE", t=SECOND + 100 * MS)  # PAD MODE seul : retour à KEYS
    btn(eng, "PAD_MODE", False, t=SECOND + 101 * MS)
    assert not eng.grid_mode and not eng.grid_rec
    _rec(eng, SECOND + 200 * MS)
    assert not eng.grid_rec  # hors SEQ : la boucle de gestes (transport arrêté : refusée)
    assert eng.last_control != "REC SEQ on"


def test_seq_rec_messages() -> None:
    assert remote.seq_rec_on(16, 60, 0).data == (0x7D, 0x1D, 16, 60, 1)
    assert remote.seq_rec_off(4, 60).data == (0x7D, 0x1F, 4, 60)
    with pytest.raises(remote.SeqRangeError):
        remote.seq_rec_on(18, 60, 100)


# --- slices 44, 46, 47 et 43.D ---------------------------------------------------------


def test_seq_shift_and_transport_arrows_rotate_the_shown_page(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    btn(eng, "SHIFT", t=SECOND)
    out = eng.handle(ButtonEvent("TRANSPORT_RIGHT", True), SECOND + MS)
    assert _sysex(out + eng.tick(SECOND + 2 * MS)) == [(0x7D, 0x20, 4, 0, 1)]
    assert eng.last_control == "SHIFT A >" and eng.octave == 0
    btn(eng, "SHIFT", False, t=SECOND + 3 * MS)
    btn(eng, "GROUP_B", t=SECOND + 4 * MS)
    eng.tick(SECOND + 5 * MS)
    btn(eng, "SHIFT", t=SECOND + 6 * MS)
    out = eng.handle(ButtonEvent("TRANSPORT_LEFT", True), SECOND + 7 * MS)
    assert (0x7D, 0x20, 4, 1, 0) in _sysex(out + eng.tick(SECOND + 8 * MS))
    assert eng.last_control == "SHIFT B <"
    btn(eng, "SHIFT", False, t=SECOND + 9 * MS)
    btn(eng, "TRANSPORT_RIGHT", t=SECOND + 10 * MS)  # sans SHIFT : l'octave du clavier
    assert eng.octave == 1
    with pytest.raises(remote.SeqRangeError):
        remote.seq_shift(4, 8, True)


def test_rec_held_in_seq_is_a_rehearsal_keyboard_and_arms_on_release(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    btn(eng, "REC", True, SECOND)
    assert not eng.grid_rec and eng.grid_keys and eng.last_control == "REC SEQ try"
    assert eng.leds().buttons["REC"] == LED_MAX
    out = press(eng, SECOND + 100 * MS, pad=_index(1))
    assert [m.channel for _, m in out if isinstance(m, NoteOn)] == [4]  # la note sonne
    assert _sysex(out) == []  # rien ne s'écrit : ni pad de pas, ni note enregistrée
    out = eng.handle(PadEvent(_index(1), False, 0), SECOND + 200 * MS)
    assert _sysex(out + eng.tick(SECOND + 201 * MS)) == []
    btn(eng, "REC", False, SECOND + 300 * MS)
    assert eng.grid_rec and eng.last_control == "REC SEQ on"
    out = press(eng, SECOND + 400 * MS, pad=_index(1))
    assert [d[1] for d in _sysex(out)] == [0x1D]
    # REC appuyé armé : l'écriture cesse dès l'appui, le relâché ne réarme pas
    out = eng.handle(ButtonEvent("REC", True), SECOND + 500 * MS)
    assert not eng.grid_rec and eng.grid_keys
    assert [d[1] for d in _sysex(out)] == [0x1F]
    btn(eng, "REC", False, SECOND + 600 * MS)
    assert not eng.grid_rec and not eng.grid_keys


def test_navigate_in_seq_chooses_the_chord_of_the_next_trigs(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    btn(eng, "NAVIGATE", t=SECOND)
    notes = []
    for i, pad in enumerate((1, 3, 5)):  # trois pads tenus ensemble
        out = press(eng, SECOND + (10 + 10 * i) * MS, pad=_index(pad))
        notes += [m.note for _, m in out if isinstance(m, NoteOn)]
    assert len(set(notes)) == 3 and eng.last_control == "SEQ CHORD 3"
    for i, pad in enumerate((1, 3, 5)):
        eng.handle(PadEvent(_index(pad), False, 0), SECOND + (100 + i) * MS)
    btn(eng, "NAVIGATE", False, t=SECOND + 200 * MS)
    eng.tick(SECOND + 201 * MS)
    assert _hit(eng, 13, SECOND + 300 * MS)[:3] == [
        (0x7D, 0x07, 4, 0, 127, notes[0]),
        (0x7D, 0x1B, 4, 0, notes[1], 0),
        (0x7D, 0x1B, 4, 0, notes[2], 0),
    ]
    # une note seule sous NAVIGATE remplace l'accord
    btn(eng, "NAVIGATE", t=2 * SECOND)
    press(eng, 2 * SECOND + 10 * MS, pad=_index(3))
    eng.handle(PadEvent(_index(3), False, 0), 2 * SECOND + 100 * MS)
    btn(eng, "NAVIGATE", False, t=2 * SECOND + 200 * MS)
    eng.tick(2 * SECOND + 201 * MS)
    assert [d[1] for d in _hit(eng, 14, 2 * SECOND + 300 * MS)] == [0x07, 0x09]


def test_chord_under_navigate_keeps_four_notes_at_most(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    btn(eng, "NAVIGATE", t=SECOND)
    for i, pad in enumerate((1, 2, 3, 4, 5)):
        press(eng, SECOND + (10 + 10 * i) * MS, pad=_index(pad))
    assert len(eng._grid_chords[5]) == 4 and eng.last_control == "SEQ CHORD 4"


def test_browse_outside_the_synth_aims_at_the_last_part(cfg: Config) -> None:
    from mr_brain.remote import Remote

    eng = Engine(cfg)
    select(eng, PAD7)
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", MS)  # l'app parle
    out = eng.handle(ButtonEvent("BROWSE", True), 2 * MS)
    assert _remotes(out + eng.tick(3 * MS)) == [Remote(102, 0), Remote(105, 127)]
    assert eng.browsing and eng.app_screens and not eng.synth_page  # écrans à l'app
    assert eng.last_control == "SYN1 BROWSE"
    assert _remotes(eng.handle(EncoderEvent(0, 1, 0), 4 * MS) + eng.tick(5 * MS)) == [
        Remote(106, 1)
    ]
    out = eng.handle(ButtonEvent("BROWSE", False), 6 * MS)
    assert _remotes(out + eng.tick(7 * MS)) == [Remote(105, 0)]
    assert not eng.app_screens
    # la track 14 choisie en SEQ : la partie 2 reste visée de retour en KEYS
    eng.track = cfg.synth.channels[1]
    grid(eng, SECOND)
    eng.tick(SECOND + MS)
    keys(eng, SECOND + 2 * MS)
    eng.track = 5
    eng.tick(SECOND + 3 * MS)
    out = eng.handle(ButtonEvent("BROWSE", True), SECOND + 4 * MS)
    assert Remote(102, 1) in _remotes(out + eng.tick(SECOND + 5 * MS))
    assert eng.last_control == "SYN2 BROWSE"


# --- slice 45, 43.B et pression de la 43.A ------------------------------------------------


def test_tempo_locks_the_master_encoder_and_the_metronome_when_mr_brain_is_the_clock(
    cfg: Config,
) -> None:
    eng = Engine(cfg)
    assert _sysex(eng.handle(ButtonEvent("TEMPO", True), MS)) == []  # DT2 maître : rien
    assert eng.last_control == "TEMPO: DT2 clock" and eng.leds().buttons["TEMPO"] == 0
    eng.tempo = 143.0  # posé par l'hôte quand il tient l'horloge
    out = eng.handle(ButtonEvent("TEMPO", True), 2 * MS)
    assert (0x7D, 0x22, 1) in _sysex(out) and eng.tempo_locked
    assert eng.leds().buttons["TEMPO"] == LED_MAX
    eng.handle(ButtonEvent("TEMPO", False), 3 * MS)  # un appui verrouille : il reste
    eng.handle(EncoderEvent(0, 5, 0), 4 * MS)
    assert eng.tempo == 148.0 and eng.last_control == "TEMPO 148.0"
    btn(eng, "SHIFT", t=5 * MS)
    eng.handle(EncoderEvent(0, -3, 0), 6 * MS)
    btn(eng, "SHIFT", False, t=7 * MS)
    assert eng.tempo == 147.7
    eng.handle(EncoderEvent(0, 100, 0), 8 * MS)
    assert eng.tempo == 200.0  # borné de 60 à 200
    out = eng.handle(ButtonEvent("TEMPO", True), 9 * MS)
    assert (0x7D, 0x22, 0) in _sysex(out) and not eng.tempo_locked
    eng.handle(EncoderEvent(0, 1, 0), 10 * MS)
    assert eng.tempo == 200.0  # l'encodeur maître a retrouvé son rôle


def test_internal_clock_takes_a_new_tempo_from_the_next_tick() -> None:
    from mr_brain.internal_clock import ClockError, InternalClock

    clock = InternalClock(120.0)
    clock.start(0)
    first = clock.next_tick_ns
    clock.set_bpm(150.0)
    assert clock.next_tick_ns == first and clock.period_ns == round(60e9 / (150 * 24))
    with pytest.raises(ClockError):
        clock.set_bpm(10.0)


def test_swing_goes_to_the_app_when_it_changes_and_on_entering_seq(cfg: Config) -> None:
    eng = Engine(cfg)
    assert _sysex(eng.handle(ButtonEvent("GRID", True), MS)) == []  # rien tant qu'il ne bouge pas
    btn(eng, "SWING", t=3 * MS)
    out = eng.handle(EncoderEvent(0, 4, 0), 4 * MS) + eng.tick(5 * MS)
    assert (0x7D, 0x21, 0, eng.swing) in _sysex(out)
    btn(eng, "SWING", False, t=6 * MS)
    btn(eng, "SHIFT", t=SECOND)
    out = eng.handle(ButtonEvent("PAD_MODE", True), SECOND)  # entrée en SEQ : redit
    assert (0x7D, 0x21, 0, eng.swing) in _sysex(out)


def test_seq_rec_sends_the_pressure_of_held_notes(cfg: Config) -> None:
    eng = _grid_ready(cfg, track=5)
    _rec(eng, SECOND)
    out = press(eng, SECOND + 100 * MS, pad=_index(1))
    note = next(d for d in _sysex(out) if d[1] == 0x1D)[3]
    full = cfg.aftertouch.full_scale
    out = eng.handle(PadEvent(_index(1), True, full), SECOND + 200 * MS)
    assert (0x7D, 0x1E, 4, note, 127) in _sysex(out)
    half = (cfg.aftertouch.threshold + full) // 2
    out = eng.handle(PadEvent(_index(1), True, half), SECOND + 201 * MS)
    assert not [d for d in _sysex(out) if d[1] == 0x1E]  # trop tôt après la précédente
    out = eng.handle(PadEvent(_index(1), True, full), SECOND + 300 * MS)
    assert not [d for d in _sysex(out) if d[1] == 0x1E]  # la valeur n'a pas changé
    out = eng.handle(PadEvent(_index(1), True, half), SECOND + 400 * MS)
    sent = [d for d in _sysex(out) if d[1] == 0x1E]
    assert len(sent) == 1 and 0 < sent[0][4] < 127
