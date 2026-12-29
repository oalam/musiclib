from __future__ import annotations

from PIL import Image
from test_engine import MS, PAD1, SECOND, Bench, advance, design, running_clock

from mr_brain import render
from mr_brain.config import Config
from mr_brain.display import HEIGHT, WIDTH, new_image
from mr_brain.engine import Engine
from mr_brain.hid_mk2 import ButtonEvent, EncoderEvent, PadEvent
from mr_brain.project import Project

BAND_PIXEL = (WIDTH - 2, 2)  # coin du bandeau droit, hors texte


def at_bar(cfg: Config, bar: int) -> Engine:
    """Transport lancé, mesure `bar` de la phrase."""
    eng = Engine(cfg, running_clock(1))
    eng.on_start()
    advance(eng, 1, (bar - 1) * 96 + 10)
    return eng


def test_countdown_inverts_right_band(cfg: Config) -> None:
    assert not render.right(at_bar(cfg, 14), 0).getpixel(BAND_PIXEL)
    assert render.right(at_bar(cfg, 15), 0).getpixel(BAND_PIXEL)  # cap 16 : -2


def test_tail_inverts_progress_bar(cfg: Config) -> None:
    probe = (1, 25)  # à gauche de la barre de progression
    assert not render.right(at_bar(cfg, 20), 0).getpixel(probe)
    assert render.right(at_bar(cfg, 29), 0).getpixel(probe)  # 4 dernières mesures


def test_repeat_shows_divisions_under_display_buttons(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.handle(ButtonEvent("NOTE_REPEAT", True), 0)
    assert eng.division == "1/16"  # 4e division : 4e case du bandeau gauche, inversée
    img = render.left(eng, 0)
    assert img.getpixel((3 * render.COL + 1, 1)) and not img.getpixel((1, 1))


def test_touched_column_is_inverted_above_its_encoder(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.handle(
        EncoderEvent(6, cfg.encoders.raw_per_step, 0), 0
    )  # encodeur 6 : 2e colonne de l'écran droit
    probe = (render.COL + 1, render.BAND + 2)
    assert render.right(eng, 0).getpixel(probe)
    assert not render.left(eng, 0).getpixel(probe)
    assert not render.right(eng, SECOND).getpixel(probe)


def test_pad_hit_shown_in_both_layouts(cfg: Config) -> None:
    mpc = Engine(cfg)
    before = render.left(mpc, 0).tobytes()
    mpc.handle(PadEvent(PAD1, True, 2500), 0)
    mpc.tick(3 * MS)
    assert render.left(mpc, 3 * MS).tobytes() != before  # MPC : label, track, tranche
    assert render.left(mpc, 3 * MS + SECOND).tobytes() == before  # retombé sur les mutes
    eng = design(cfg)
    before = render.left(eng, 0).tobytes()
    eng.handle(PadEvent(PAD1, True, 2500), 0)
    eng.tick(3 * MS)
    assert render.left(eng, 3 * MS).tobytes() != before
    assert render.left(eng, 3 * MS + SECOND).tobytes() == before


MINUTE = 60_000_000_000  # ns


def _cell(track: int) -> int:
    """Abscisse du centre de la case de mute de `track`."""
    return render._mute_x0(track) + 5


def test_mute_strip_open_muted_and_selected(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.faders.muted.update({1: False, 3: True})
    img = render.left(eng, 0)
    mid, under = render.MUTE_TOP + 4, render.MUTE_BOTTOM + 2
    assert img.getpixel((_cell(1), mid))  # track 1 ouverte : case pleine
    assert not img.getpixel((_cell(3), mid))  # track 3 mutée : case vide
    assert img.getpixel((_cell(1), under))  # track 1 sélectionnée : soulignée
    assert not img.getpixel((_cell(2), under))


def test_mute_strip_unknown_track_is_hatched(cfg: Config) -> None:
    """Pas de mute vu depuis le changement de pattern : case tramée, ni pleine ni vide."""
    eng = Engine(cfg)
    eng.faders.muted.update({1: False, 3: True})
    img = render.left(eng, 0)
    mid = render.MUTE_TOP + 4

    def row(track: int) -> list[bool]:
        return [bool(img.getpixel((_cell(track) + dx, mid))) for dx in (-1, 0, 1, 2)]

    assert row(1) == [True] * 4 and row(3) == [False] * 4
    assert sorted(row(2)) == [False, False, True, True]  # un pixel sur deux


def test_play_time_in_minutes_from_first_start(cfg: Config) -> None:
    eng = Engine(cfg)
    assert eng.play_minutes(0) is None
    stopped = render.right(eng, 0).tobytes()
    eng = Engine(cfg, running_clock(30))
    eng.tick(5 * MINUTE)  # premier tick transport lancé : origine du temps de jeu
    eng.tick(9 * MINUTE)
    assert eng.play_minutes(5 * MINUTE) == 0 and eng.play_minutes(47 * MINUTE + 59) == 42
    assert render.right(eng, 5 * MINUTE).tobytes() != render.right(eng, 47 * MINUTE).tobytes()
    assert stopped != render.right(eng, 5 * MINUTE).tobytes()
    eng.set_project(None)  # autre projet : le temps de jeu repart
    assert eng.play_minutes(50 * MINUTE) is None


def test_mute_strip_marks_playing_sixteenth(cfg: Config) -> None:
    """Carré intérieur, en inverse de sa case, sur la double croche en cours."""
    mid = render.MUTE_TOP + 4
    eng = at_bar(cfg, 3)  # 10 ticks dans la mesure : 2e double croche
    eng.faders.muted.update({1: False, 2: False, 3: True})
    img = render.left(eng, 0)
    assert not img.getpixel((_cell(2), mid)) and img.getpixel((_cell(1), mid))
    advance(eng, 2 * 96 + 10, 2 * 96 + 16)  # 3e double croche, case mutée
    assert render.left(eng, 0).getpixel((_cell(3), mid))
    stopped = Engine(cfg)
    stopped.faders.muted[2] = False
    assert render.left(stopped, 0).getpixel((_cell(2), mid))  # à l'arrêt : rien


def test_mute_strip_dotted_line_between_beats(cfg: Config) -> None:
    """Pointillé vertical entre les cases 4/5, 8/9 et 12/13, à 1 px de chaque case,
    dépassant de la rangée ; rien entre les autres cases."""
    img = render.left(Engine(cfg), 0)
    top, bottom = render.BEAT_LINE
    for track in (5, 9, 13):
        x = render._mute_x0(track) - 2
        column = [bool(img.getpixel((x, y))) for y in range(top, bottom + 1)]
        assert column == [i % 2 == 0 for i in range(len(column))]
        assert not img.getpixel((x - 1, render.MUTE_TOP + 4))
        assert not img.getpixel((x + 1, render.MUTE_TOP + 4))
    for track in (2, 6, 16):
        assert not img.getpixel((render._mute_x0(track) - 2, top))
    assert render._mute_x0(16) + 10 < WIDTH


def test_mode_tag_always_shown(cfg: Config) -> None:
    """MPC, KEYS ou SOLO en haut à droite de l'écran droit ; NOTE REPEAT tenu : sous
    les divisions."""
    eng = Engine(cfg)
    mpc = render.right(eng, 0).crop(render.TAG_BOX).tobytes()
    eng.handle(ButtonEvent("SOLO", True), 0)
    solo = render.right(eng, 0).crop(render.TAG_BOX).tobytes()
    assert solo != mpc
    eng.handle(ButtonEvent("NOTE_REPEAT", True), 0)
    held = render.right(eng, 0).crop(render.TAG_BOX_REPEAT)
    assert held.getpixel((1, 1)) and held.tobytes() != mpc
    eng.handle(ButtonEvent("NOTE_REPEAT", False), 0)
    eng.handle(ButtonEvent("SOLO", False), 0)  # 36.B : SOLO ne vaut que tenu
    assert eng.mode_name == "MPC"
    assert render.right(eng, 0).crop(render.TAG_BOX).tobytes() == mpc


def test_design_left_is_framed(cfg: Config) -> None:
    corner = (0, HEIGHT - 1)
    assert not render.left(Engine(cfg), 0).getpixel(corner)
    assert render.left(design(cfg), 0).getpixel(corner)


def test_dt2_column_pattern_inverted_and_track(cfg: Config) -> None:
    """Colonne DT2 : pattern noir sur blanc, puis `TR 11`, la track sélectionnée."""
    eng = Engine(cfg)
    column = (0, render.PATTERN_H, render.COLUMN - 3, render.BAND)
    one = render.left(eng, 0)
    assert one.getpixel((1, 1))  # fond blanc du pattern
    eng.track = 11
    assert render.left(eng, 0).crop(column).tobytes() != one.crop(column).tobytes()


# --- slice 5.D : menu du design -----------------------------------------------


def test_keyboard_uses_mpc_bands_with_frame(cfg: Config, project: Project) -> None:
    """Slice 9 : le clavier reprend les bandeaux du MPC ; seul le cadre les distingue."""
    mpc = Engine(cfg, project=project)
    kbd = design(cfg, project=project)
    left_mpc, left_kbd = render.left(mpc, 0), render.left(kbd, 0)
    corner = (WIDTH - 1, 0)
    assert left_kbd.getpixel(corner) and not left_mpc.getpixel(corner)  # cadre
    inner = (1, 1, WIDTH - 1, render.BAND)
    assert left_kbd.crop(inner).tobytes() == left_mpc.crop(inner).tobytes()
    beside_tag = (0, 0, render.TAG_BOX[0] - 2, HEIGHT)  # hors étiquette du mode
    right_kbd, right_mpc = render.right(kbd, 0), render.right(mpc, 0)
    assert right_kbd.crop(beside_tag).tobytes() == right_mpc.crop(beside_tag).tobytes()


def test_design_hit_shows_note_and_degree(cfg: Config, project: Project) -> None:
    from test_engine import btn, press

    from mr_brain.layouts import degree_name, flat_note

    eng = design(cfg, project=project)
    btn(eng, "GROUP_D")
    eng.group = 0  # chromatique (surcharge de la disposition phrygienne)
    assert (flat_note(70), degree_name(eng.layout, 73)) == ("Bb5", "minor 3rd")
    assert degree_name(eng.layout, 72) == "2nd, out of scale"
    quiet = render.left(eng, 0).tobytes()
    press(eng, 0, pressure=600)
    assert render.left(eng, 10 * MS).tobytes() != quiet  # bandeau de frappe
    assert render.left(eng, 2 * SECOND).tobytes() == quiet  # retombé sur les mutes


def test_ascii_text_strips_accents() -> None:
    assert render.ascii_text("Cœur du set, ça s'ouvre, bémol") == "Coeur du set, ca s'ouvre, bemol"


def test_live_announce_for_two_seconds_then_bank_and_tonic_on_the_left(
    cfg: Config, project: Project
) -> None:
    eng = Engine(cfg, project=project)
    plain, bare = render.right(eng, 0).tobytes(), render.left(eng, 0).tobytes()
    eng.on_program_change(3 * 16)  # D01 : D-AVIRUS annoncée
    eng.tick(0)
    assert render.right(eng, 10 * MS).tobytes() != plain
    assert render.right(eng, 3 * SECOND).tobytes() == plain  # annonce retombée
    assert render.left(eng, 3 * SECOND).tobytes() != bare  # pattern, banque et tonalité


def test_selection_takes_both_screens(cfg: Config, project: Project) -> None:
    from test_engine import _catalog

    eng = Engine(cfg, catalog=_catalog(project))
    left, right = render.left(eng, 0).tobytes(), render.right(eng, 0).tobytes()
    eng.open_selection()
    assert render.left(eng, 0).tobytes() != left
    assert render.right(eng, 0).tobytes() != right


def test_selection_shows_sync_status(cfg: Config, project: Project) -> None:
    from test_engine import _catalog

    eng = Engine(cfg, catalog=_catalog(project))
    eng.open_selection()
    assert eng.selector is not None
    plain = render.left(eng, 0).tobytes()
    eng.selector.sync = "sync a1b2c3d"
    assert render.left(eng, 0).tobytes() != plain  # statut en haut à droite


def test_font_cache_keeps_the_same_pixels() -> None:
    """Le cache de texte (rendu trop lent sur le Pi) ne change aucun pixel."""
    from PIL import Image, ImageDraw, ImageFont

    cached = render._font(16)
    assert cached is render._font(16)
    images = []
    for font in (ImageFont.load_default(size=16), cached, cached):
        img = Image.new("1", (120, 30))
        d = ImageDraw.Draw(img)
        d.text((3, 2), "PHR 01", font=font, fill=1)
        images.append((img.tobytes(), d.textbbox((0, 0), "PHR 01", font=font)))
        assert d.textlength("PHR 01", font=font) == d.textlength("PHR 01", font=cached)
    assert images[0] == images[1] == images[2]
    assert any(key[:2] == ("getmask2", "PHR 01") for key in cached._cache)  # type: ignore[union-attr]


def test_arp_config_shows_divisions_and_settings(cfg: Config) -> None:
    """PATTERN tenu en ARPG : divisions en haut des deux écrans, ORD / OCT / GATE sur le
    gauche ; relâché, les écrans principaux reviennent."""
    eng = Engine(cfg)
    keys = render.left(eng, 0).tobytes()
    eng.handle(ButtonEvent("PATTERN", True), 0)
    menu = render.left(eng, 0)
    assert menu.tobytes() != keys
    before = menu.crop((0, render.BAND + 1, WIDTH, HEIGHT)).tobytes()
    eng.arp_octaves = 3
    assert render.left(eng, 0).crop((0, render.BAND + 1, WIDTH, HEIGHT)).tobytes() != before
    top = render.right(eng, 0).crop((0, 0, WIDTH, render.BAND)).tobytes()
    under = (0, render.BAND + 1, WIDTH, HEIGHT)
    beside = (render.COL, render.TAG_TOP, WIDTH, render.BAND)  # à droite de l'étiquette ARPG
    empty = render.right(eng, 0).crop(beside).tobytes()
    eng.arp_motif = "GALO"  # le motif choisi : ses 16 pas sous les divisions de l'écran droit
    galop = render.right(eng, 0).crop(beside).tobytes()
    eng.arp_motif = "LONG"
    assert len({empty, galop, render.right(eng, 0).crop(beside).tobytes()}) == 3
    views = [render.right(eng, 0).crop(under).tobytes()]
    eng.handle(EncoderEvent(5, cfg.arp.raw_per_choice, 0), 0)  # INV : le renversement
    views.append(render.right(eng, 0).crop(under).tobytes())
    for name, value in (("arp_chord", "7th"), ("arp_progression", "1637"), ("arp_bars", "4")):
        setattr(eng, name, value)  # CHD, PRG, BAR au-dessus des encodeurs 6 à 8
        views.append(render.right(eng, 0).crop(under).tobytes())
    assert len(set(views)) == 5
    eng.handle(ButtonEvent("PATTERN", False), SECOND)
    assert eng.arp and render.right(eng, 0).crop((0, 0, WIDTH, render.BAND)).tobytes() != top


def test_left_band_shows_the_chord_of_the_progression(cfg: Config) -> None:
    """Progression qui joue : degrés et accord en cours à la place de la banque ; le
    degré en cours change l'image, la fin de l'arpège rend la ligne d'avant."""
    eng = Engine(cfg)
    eng.handle(ButtonEvent("PATTERN", True), 0)
    eng.handle(ButtonEvent("PATTERN", False), MS)
    top = (render.COLUMN, 0, WIDTH, render.MUTE_TOP - 3)
    idle = render.left(eng, SECOND).crop(top).tobytes()
    eng.arp_progression = "1637"
    assert render.left(eng, SECOND).crop(top).tobytes() == idle  # rien ne joue encore
    views = []
    for rank, tones in ((0, [60, 63, 67]), (1, [56, 60, 63]), (1, [56, 59, 63])):
        eng._arp_degree, eng._arp_tones = rank, tones
        views.append(render.left(eng, SECOND).crop(top).tobytes())
    assert len({idle, *views}) == 4
    eng._leave_arp()
    assert render.left(eng, SECOND).crop(top).tobytes() == idle


def test_splash_sweeps_from_left_to_right() -> None:
    assert render.splash(0, "1.2.3", 0.0).getbbox() == (0, 0, 1, HEIGHT)  # le front seul
    assert render.splash(1, "1.2.3", 0.5).getbbox() == (0, 0, 1, HEIGHT)
    half = render.splash(0, "1.2.3", 0.5)
    assert half == render.splash(0, "1.2.3")  # écran gauche entier à mi-course
    assert half.getpixel((WIDTH - 1, render.SPLASH_RULE))  # le filet file vers l'écran droit


def test_splash_shows_the_version_on_the_right_only() -> None:
    assert render.splash(0, "1.2.3") == render.splash(0)
    assert render.splash(1, "1.2.3") != render.splash(1)


def test_loop_tag_blinks_on_the_beat(cfg: Config) -> None:
    b = Bench(cfg)
    eng = b.eng
    b.hit(100)
    b.lift(110)
    assert eng.screen_tag == "REC" and not eng.loop_blink  # REC reste fixe
    b.tap("REC")
    b.to(193)  # première moitié du temps
    assert eng.screen_tag == "LOOP" and not eng.loop_blink
    full = render.right(eng, b.now)
    b.to(206)  # seconde moitié (ticks 12 à 23 du temps)
    assert eng.loop_blink
    assert render.right(eng, b.now) != full


def test_recording_session_shows_a_dot_on_the_right_screen(cfg: Config) -> None:
    eng = Engine(cfg)
    plain = render.right(eng, 0).tobytes()
    eng.journal = lambda kind, ticks, fields: None
    assert render.right(eng, 0).tobytes() != plain
    assert render.left(eng, 0).tobytes() == render.left(Engine(cfg), 0).tobytes()


def test_selection_shows_armed_session_and_free_space(cfg: Config, project: Project) -> None:
    from test_engine import _catalog

    eng = Engine(cfg, catalog=_catalog(project))
    eng.open_selection()
    assert eng.selector is not None
    plain = render.right(eng, 0).tobytes()
    eng.armed = {"solaris"}
    armed = render.right(eng, 0).tobytes()
    assert armed != plain
    eng.selector.free_gb = 21.4
    assert render.right(eng, 0).tobytes() != armed


def test_aseq_right_screen_draws_the_sequence(cfg: Config) -> None:
    """ASEQ au repos : la séquence prend le bandeau droit, 16 px par pas. LEN à 12 : un
    trait à la limite ; un pas éteint n'est plus qu'un point ; un accent monte plus haut."""
    eng = Engine(cfg, running_clock(80))
    for name, down in (("SHIFT", True), ("PATTERN", True), ("PATTERN", False), ("SHIFT", False)):
        eng.handle(ButtonEvent(name, down), 0)  # SHIFT + PATTERN : ASEQ (36.A)
    eng.seq.length = 12
    eng.seq.on[1] = False
    eng.seq.typ[2] = "X"
    img = render.right(eng, SECOND)
    mid = render.SEQ_MID
    assert img.getpixel((12 * render.SEQ_CELL - 1, 2))  # limite de LEN
    assert img.getpixel((3, mid)) and img.getpixel((3, mid - 2))  # pas 1 : un bloc
    assert not img.getpixel((16 + 3, mid)) and img.getpixel((16 + 6, mid))  # pas 2 : un point
    assert img.getpixel((32 + 3, mid - 4)) and not img.getpixel((3, mid - 4))  # pas 3 : accent
    assert not img.getpixel((13 * 16 + 3, mid))  # au-delà de LEN
    eng.handle(ButtonEvent("PATTERN", True), SECOND)  # config de l'arpège : les divisions
    assert render.right(eng, SECOND) != img


def test_aseq_key_and_scal_mark_the_bank_and_blink_while_waiting(
    cfg: Config, project: Project
) -> None:
    """PATTERN tenu en ASEQ : `KEY` et `SCAL` en vidéo inverse tant qu'ils sont ceux de la
    bank ; une valeur qui attend la mesure clignote. Au repos, écarté de la bank : la
    tonalité jouée et `BANK Bb PHRG` dans le bandeau gauche."""
    eng = Engine(cfg, running_clock(80), project)
    for name in ("GROUP_D", "SHIFT", "PATTERN"):
        eng.handle(ButtonEvent(name, True), 0)
    for name in ("GROUP_D", "PATTERN", "SHIFT"):
        eng.handle(ButtonEvent(name, False), 0)
    rest = render.left(eng, 10 * SECOND)
    eng.handle(ButtonEvent("PATTERN", True), 0)
    on_bank = render.left(eng, 10 * SECOND)
    assert eng.arp_marks() == {2: "bank", 3: "bank"}
    eng._key_pending = -5  # comme l'encodeur 3 tourné pendant que la ligne joue
    lit = render.left(eng, 10 * SECOND)
    dark = render.left(eng, 10 * SECOND + render.BLINK_NS)
    assert lit != on_bank and dark != lit
    eng.handle(ButtonEvent("PATTERN", False), SECOND)
    eng.tick(SECOND)  # rien ne joue : appliqué tout de suite
    assert eng.harmony == ("F PHRG", "Bb PHRG")
    assert render.left(eng, 10 * SECOND) != rest


def test_second_voice_row_on_the_right_screen(cfg: Config) -> None:
    """Slice 30.G : B active, une rangée fine en haut du bandeau droit montre ses coups."""
    from mr_brain.engine import Engine

    eng = Engine(cfg)
    eng.arp = eng.aseq = True
    eng.mode = "ASEQ"
    eng.seq.on = [i in (0, 3, 6, 10, 12) for i in range(16)]
    plain = render.right(eng, 0)
    eng.vox_track, eng.vox_lead = 14, 13
    eng.vox.dly = 2
    shown = render.right(eng, 0)
    assert shown.getpixel((2 * 16 + 4, 0)) and not plain.getpixel((2 * 16 + 4, 0))
    assert not shown.getpixel((1 * 16 + 4, 0))
    eng.vox.cuts[2] = True
    assert not render.right(eng, 0).getpixel((2 * 16 + 4, 0))


def test_accident_tag_on_the_right_screen(cfg: Config) -> None:
    """Slice 30.I : tant que l'accident dure, ce qui change est écrit en vidéo inverse."""
    from mr_brain.timing import Accident

    eng = Engine(cfg)
    eng.arp = eng.aseq = True
    eng.mode = "ASEQ"
    plain = render.right(eng, 0)
    eng.fx = Accident(0, 0.0, "SIG 7/16", length=7)
    shown = render.right(eng, 0)
    box = render.FX_BOX
    assert shown.getpixel((box[0], box[1])) and shown.getpixel((box[2], box[3]))
    assert shown.tobytes() != plain.tobytes()


def test_synth_track_shows_zones_instead_of_faders(cfg: Config) -> None:
    """34.C, 35.A : calque du synthé, les 8 zones sous les écrans, la choisie en vidéo inverse."""
    eng = Engine(cfg)
    eng.synth_direct = True
    eng.track = 13  # la track 13 seule n'ouvre plus le synthé : les faders restent
    faders = render.left(eng, 0).tobytes()
    eng.mode = "SYNTH"
    zones = render.left(eng, 0).tobytes()
    assert zones != faders
    eng.handle(ButtonEvent("DISPLAY_2", True), 0)
    assert render.left(eng, 0).tobytes() != zones


def _perf(cfg: Config) -> Engine:
    """Page PERF du mode synthé, pattern A12, partie 1 visée, un patch dans chaque partie."""
    from mr_brain import remote

    eng = Engine(cfg)
    eng.on_program_change(11)
    eng.mode = "SYNTH"
    eng.perf = True
    eng.on_synth_patch(0, remote.STATE_SAVED, "pad/brume", 0)
    eng.on_synth_patch(1, remote.STATE_SAVED, "lead/corne", 0)
    return eng


def _blank() -> tuple[Image.Image, Image.Image]:
    return (new_image(), new_image())


def _named() -> tuple[Image.Image, Image.Image]:
    """Deux écrans de l'app avec un nom de patch : 40 px d'encre sur la rangée du nom."""
    from PIL import ImageDraw

    images = _blank()
    for img in images:
        ImageDraw.Draw(img).rectangle((3, 14, 42, 19), fill=1)
    return images


def test_synth_overlay_tags_both_screens_and_inverts_the_focused_patch_name(cfg: Config) -> None:
    eng = _perf(cfg)
    assert eng.synth_part == 0
    left, right = render.synth_overlay(_named(), eng, 0)
    row = render.TAG_ROW[0]
    # partie visée : le nom en vidéo inverse (fond blanc, encre noire), 3 px de marge
    assert left.getpixel((0, row)) and not left.getpixel((10, 16)) and left.getpixel((45, 16))
    assert not left.getpixel((47, 16))  # pas au-delà du nom
    assert not right.getpixel((0, row)) and right.getpixel((10, 16))  # l'autre : inchangé
    for img in (left, right):  # l'étiquette, jamais en vidéo inverse, à droite de la rangée
        tag = img.crop((WIDTH - render.TAG_ROOM, row, WIDTH, render.TAG_ROW[1] + 1))
        assert tag.getbbox() is not None and not img.getpixel((WIDTH - 2, row))
    assert left.crop((0, 0, WIDTH, row)).getbbox() is None  # rien au-dessus de la rangée


def test_synth_overlay_leaves_the_patch_list_and_other_pages_alone(cfg: Config) -> None:
    eng = _perf(cfg)
    eng.browsing = True  # la liste des patchs occupe l'écran gauche
    left, right = render.synth_overlay(_blank(), eng, 0)
    assert left.getbbox() is None and right.getbbox() is not None
    eng.browsing, eng.perf = False, False  # page d'une zone : le bandeau de l'app y est
    assert all(img.getbbox() is None for img in render.synth_overlay(_blank(), eng, 0))


def test_synth_overlay_notice_on_the_left_screen_for_a_while(cfg: Config) -> None:
    eng = Engine(cfg)
    eng.mode = "SYNTH"
    left, right = render.synth_overlay(_blank(), eng, MS, ("A12 SAVED", 0))
    assert left.getpixel((0, 0)) and left.getpixel((WIDTH - 1, render.NOTICE_H))
    assert not left.getpixel((0, render.NOTICE_H + 1)) and right.getbbox() is None
    late = render.synth_overlay(_blank(), eng, render.MESSAGE_NS, ("A12 SAVED", 0))
    assert late[0].getbbox() is None


def test_synth_overlay_dot_on_the_screen_of_the_part_that_gets_notes(cfg: Config) -> None:
    from mr_brain.engine import SYNTH_NOTE_NS

    eng = _perf(cfg)
    eng.on_synth_note(1, 0)  # une note de la track 14 vient de partir à la partie 2
    dot = render.NOTE_DOT[:2]
    left, right = render.synth_overlay(_blank(), eng, MS)
    assert right.getpixel(dot) and not left.getpixel(dot)
    late = render.synth_overlay(_blank(), eng, SYNTH_NOTE_NS)
    assert not late[1].getpixel(dot)
    eng.perf = False  # hors de la page PERF : rien
    eng.on_synth_note(1, 0)
    assert render.synth_overlay(_blank(), eng, MS)[1].getbbox() is None
