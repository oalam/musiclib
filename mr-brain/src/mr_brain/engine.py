"""Moteur : seul propriétaire de l'état, sans HID ni MIDI (testable à l'horloge simulée).

Rend des messages datés `(instant_ns, message)` que l'ordonnanceur envoie.
- Slice 1 : pads → notes ; GROUP A-H choisit la disposition (provisoire,
  l'affectation définitive des GROUP se décide à la slice 5).
- Slice 3 : quantize « nearest » (GRID), swing (SWING + encodeur maître),
  note repeat (NOTE REPEAT tenu, SHIFT + NOTE REPEAT verrouille ; division à
  l'encodeur maître depuis la 34.B). Sans transport lancé : envoi immédiat, sans repeat.
- Slice 4 : compteur de phrases (`phrase.py`) ; Start, Stop et Program Change
  reçus de la DT2 ; SHIFT + PLAY = mesure 1 à la barre suivante, SHIFT +
  GROUP n = début du bloc n ; transport lancé, les LED GROUP montrent le
  compteur et PLAY pulse sur le 1.
- Slice 5.A : SELECT + pad = track des encodeurs, MUTE + pad = mute (CC 110, de pattern),
  PATTERN + GROUP A-H = banque (sans envoi), PATTERN + pad = Program
  Change dans la banque courante (refusé tant qu'elle est inconnue) ;
  8 encodeurs → CC sur le canal de la track, valeurs apprises de la DT2
  (`faders.py`). La track de l'AUTO CHANNEL n'est pas joignable par son
  canal : refusée.
- Slice 5.B : modes live / design (`modes.py`), bascule par SHIFT + CONTROL
  tenus 1 s puis appui sur l'encodeur maître, refusée en live transport
  lancé. Live : pads en rythmique, GROUP seul sans effet. Design :
  disposition au choix (GROUP ou PAD MODE, chromatique par défaut),
  encodeurs sur l'AUTO CHANNEL. Quantize propre à chaque mode (off en design).
- Slice 5.D : design avec un projet (`project.py`). GROUP A-H = banque du
  projet : sa tonique cale les dispositions, sa gamme marque le hors gamme
  de la chromatique, sa phrase règle le compteur ; PAD MODE fait défiler les
  dispositions. Menu : boutons d'écran 1-5 = GAMME, TRACK, QUANT, PHRASE, DIV ;
  l'encodeur maître règle l'entrée qui a le focus (GAMME au départ), appliquée
  à chaque cran ; son appui passe le focus à l'entrée suivante.
- Slice 6.B : en live, la banque du dernier PC reçu règle le contexte
  (`context`) : sa phrase s'applique avec la remise à 1 (tout de suite
  transport arrêté), sa tonique et son mode s'affichent, son titre et sa
  description s'annoncent 2 s au changement de banque (`announce`). En
  design, le PC reste sans effet sur la banque choisie.
- Slice 6.C : sélection de projet (`selection.py`) : SHIFT + BROWSE l'ouvre
  (refusée en live transport lancé) ou la ferme ; l'encodeur maître fait
  défiler, son appui charge le projet (`set_project`), `loaded` le nomme
  pour que la CLI le retienne.
- Session (`session.py`) : `snapshot` et `restore` des derniers réglages
  (banque, pattern, track, faders, mutes), sans rien envoyer à la DT2.
- Slice 8 : mode unique (live et design fusionnés, `modes.py` retiré). Pads
  en MPC (table `mpc`, retirés en 40.A) ou en clavier
  (disposition de la banque sur la track sélectionnée), PAD MODE bascule.
  Une banque courante (PC reçu ou GROUP seul), une quantize, menu et
  PATTERN + pad toujours disponibles. Les mentions live / design ci-dessus
  sont l'historique des slices 5-6.
- Slice 9 : PATTERN + pad retiré (la DT2 seule change de pattern) ; LED GROUP
  arrêté = la banque courante seule ; perform par SOLO : les pads ne jouent plus,
  un tap sur le pad n ajoute ou retire la track n au groupe des encodeurs (SOLO
  tenu seulement depuis la 36.B, tout est rendu au relâché) ; PB tenu par SHIFT ;
  écrans du clavier = ceux du MPC.
- Slice 22 : boucle de gestes (`loop.py`). REC arme la boucle (départ à la mesure
  suivante), puis lecture seule, puis overdub ; REC tenu + bouton d'écran 1-4 = 1, 2, 4,
  8 mesures (boucle vide) ; ERASE la vide ; SHIFT + pad 1 / 2 = annuler / rétablir le
  dernier geste. Les gestes rejoués passent par les mêmes chemins que la main, sur des
  pads virtuels (`_loop_real`) ; les notes directes sont planifiées en avance.
"""

from __future__ import annotations

import copy
import math
import random
from collections.abc import Callable
from dataclasses import dataclass, replace
from pathlib import Path
from typing import Literal

from mr_brain import remote, timing, transit, voice
from mr_brain.arp import (
    BARS,
    BARS_TICKS,
    CHANCE,
    CHANCE_ODDS,
    CHORD_LABELS,
    CHORDS,
    GATE_MAX,
    GATE_MIN,
    GATE_STEP,
    INVERSION_LABELS,
    INVERSIONS,
    MAX_OCTAVES,
    NOTE,
    ORDER_LABELS,
    ORDERS,
    REST,
    TIE,
    ArpBars,
    ArpChord,
    ArpInversion,
    ArpOrder,
    accented,
    degree_steps,
    hits,
    shift,
    spread,
    ties_after,
)
from mr_brain.arp import chord as arp_chord
from mr_brain.arp import sequence as arp_sequence
from mr_brain.aseq import OLEN_SAME, Sequence, generate, pad_step, place
from mr_brain.aseq import STEPS as SEQ_STEPS
from mr_brain.clock import TICKS_PER_BAR, TICKS_PER_STEP, ClockTracker
from mr_brain.config import (
    PITCH_BEND,
    PRESET_SLOTS,
    RGB,
    ArpPreset,
    Config,
    Layout,
    track_label,
)
from mr_brain.faders import Accel, Faders
from mr_brain.hid_mk2 import (
    GROUPS,
    LED_MAX,
    ButtonEvent,
    EncoderEvent,
    Event,
    LedState,
    PadEvent,
    pad_label,
)
from mr_brain.journal import Kind, Sink
from mr_brain.layouts import (
    FLAT_NAMES,
    N_PADS,
    fits,
    follow,
    for_bank,
    in_scale,
    pad_color,
    pad_note,
    scale,
    shift_octave,
    velocity,
)
from mr_brain.loop import EDGE as LOOP_EDGE
from mr_brain.loop import (
    LOOP_BARS,
    Gesture,
    Key,
    Loop,
    LoopBars,
    PadMode,
    PadOff,
    PadOn,
    Param,
    Setting,
    Value,
)
from mr_brain.loop import Pressure as PadPressure
from mr_brain.patterns import SUFFIX as PATTERNS_SUFFIX
from mr_brain.patterns import (
    PatternsError,
    PatternTable,
    load_patterns,
    patterns_path,
    save_patterns,
    valid_name,
)
from mr_brain.phrase import BLOCK_BARS, PhraseCounter, PhraseLength, PhraseState, pattern_label
from mr_brain.presets import SeqSlot, user_name
from mr_brain.project import Bank, Project
from mr_brain.quantize import (
    GRID_TICKS,
    QUANTIZE_CYCLE,
    QuantizeMode,
    clamp_swing,
    nearest,
    swing_offset,
)
from mr_brain.remote import SYNTH_SCREENS, SYNTH_ZONES, PatchSysex, Remote
from mr_brain.repeat import DIVISION_TICKS, DIVISIONS, GATE
from mr_brain.selection import Selector
from mr_brain.session import FaderValue, Session
from mr_brain.timing import Accident
from mr_brain.transit import Transit
from mr_brain.voice import Vox

NOTE_OFF_MIN_NS = 5_000_000  # note off au moins 5 ms après sa note on


@dataclass(frozen=True, slots=True)
class NoteOn:
    channel: int  # track - 1 : le canal de la track de la DT2
    note: int
    velocity: int


@dataclass(frozen=True, slots=True)
class NoteOff:
    channel: int
    note: int


@dataclass(frozen=True, slots=True)
class ControlChange:
    channel: int
    control: int
    value: int


@dataclass(frozen=True, slots=True)
class ProgramChange:
    channel: int
    program: int


@dataclass(frozen=True, slots=True)
class PitchBend:
    channel: int
    pitch: int  # -8192..8191, 0 = centre (mido)


@dataclass(frozen=True, slots=True)
class Aftertouch:
    """Aftertouch de canal (channel pressure) : une valeur pour toute la track."""

    channel: int
    value: int  # 0-127


MidiOut = (
    NoteOn
    | NoteOff
    | ControlChange
    | ProgramChange
    | PitchBend
    | Aftertouch
    | Remote
    | Transit
    | PatchSysex
)
MODIFIERS = ("MUTE", "SELECT", "SOLO")  # tenus, + pad : commande, pas de note (36.B)
# 40.H : boutons d'écran en mode SEQ, dans l'ordre des touches du Digitone. Le 1 ouvre les
# pages TRIG de l'app ; sur une track du synthé, les 2 à 8 ouvrent une zone de l'app.
GRID_SCREENS = ("TRIG", "SRC", "FLTR", "AMP", "FX", "MOD", "OP", "MTRX")
GRID_ZONES = (None, 2, 3, 4, 7, remote.ZONE_MOD, 0, 1)  # zones de l'app (`ZONES`), MOD élargie
GRID_TRACK_PAGES = 6  # 40.I : rang du bouton d'écran de la page 1 d'une track de la DT2 (le 7)
# slice 36.A : un seul mode à la fois, on en sort en entrant dans un autre
Mode = Literal["KEYS", "SEQ", "ARPG", "ASEQ", "SYNTH"]
KEYBOARD_GROUP = 0  # chromatique, disposition du clavier sans banque
RANDOM_VELOCITY = 100  # note tenue de `play --random`
SEQ_ACCENT = 0.5  # LED d'un pas accentué : blanc à mi-force, le pas lu reste le plus vif
SEQ_HISTORY = 16  # lignes remplacées par RAND que PREV peut rendre
KEY_MIN, KEY_MAX = -5, 6  # `KEY` : demi-tons depuis la tonalité de la bank, au plus près
SEQ_TAP_NS = 300_000_000  # ASEQ : pad relâché avant, sans encodeur tourné : pas basculé
SHIFT_TAP_NS = 300_000_000  # transition verrouillée : SHIFT bref, sans autre geste, en sort (35.C)
TEMPO_MIN, TEMPO_MAX = 60.0, 200.0  # 45 : bornes du tempo réglé par TEMPO + encodeur maître
REC_PRESSURE_NS = 20_000_000  # 43.A : sans clock, au plus une pression par pad toutes les 20 ms
PATCH_FRESH_NS = (
    3_000_000_000  # 39.B : au-delà, l'app ne dit plus ses patchs (elle les redit chaque seconde)
)
SEQ_TELL_NS = (
    1_000_000_000  # 33.F : le fichier des séquences est redit à l'app au plus chaque seconde
)
SYNTH_NOTE_NS = 200_000_000  # page PERF : témoin allumé après une note relayée à la partie
ARP_FLASH_MIN_NS = 40_000_000  # pad de la note que l'arpège joue : plein au moins 40 ms
ARP_TAP_NS = 300_000_000  # PATTERN relâché avant, en ASEQ : appui bref (ARPG), sinon config
POWEROFF_HOLD_NS = 2_000_000_000  # SHIFT + ERASE tenus : extinction du Pi
# mutes de la DT2, 1 = muté, 0 = ouvert ; `encoders.mute_cc` choisit celui que joue la MK2
MUTE_SCOPES = {94: "global", 110: "pattern"}
MAX_OCTAVE = 4  # clavier : décalage d'octave borné à ±4 (flèches de transport)
# boutons d'écran 1-5 (banque : GROUP) ; DIV : division du repeat, de l'arpège et d'ASEQ (34.B)
MENU = ("GAMME", "TRACK", "QUANT", "PHRASE", "DIV")
PHRASES: tuple[PhraseLength, ...] = (32, 64)
Timed = tuple[int, MidiOut]
LoopState = Literal["idle", "rec", "play", "off"]  # off : coupée, gardée (SHIFT + REC)
# pads virtuels de la boucle : au-delà des 16 pads, deux par frappe (tour pair, impair)
LOOP_KEY = 100
# réglages que la boucle garde et rejoue : nom → attribut du moteur
LOOP_SETTINGS = {
    "order": "arp_order",
    "octaves": "arp_octaves",
    "gate": "arp_gate",
    "motif": "arp_motif",
    "chord": "arp_chord",
    "progression": "arp_progression",
    "bars": "arp_bars",
    "inversion": "arp_inversion",
    "preset": "arp_preset",
    "division": "division",
    "hold": "arp_hold",
}


@dataclass
class _Attack:
    start: int
    peak: int


@dataclass
class _GridHold:
    """Pad de pas tenu en `SEQ` (40.B) : la track et le pas dits à l'app à la frappe, gardés
    jusqu'au relâché même si la page ou la track change."""

    track: int  # 0 à 15
    step: int  # 0 à 127 dans la séquence
    start: int
    peak: int  # pression la plus forte de la fenêtre de vélocité
    sent: int | None = None  # pression dite à l'app ; None : frappe pas encore envoyée
    chord: bool = False  # 40.H : une note du clavier a déjà remplacé celles du pas


@dataclass
class _Repeat:
    channel: int
    note: int
    next_pos: float


@dataclass
class _ArpNote:
    channel: int
    note: int
    velocity: int  # dernière vélocité jouée : celle des notes maintenues, pad relâché
    strike: int = 0  # vélocité de la frappe : plancher tant que le pad est tenu


@dataclass(frozen=True, slots=True)
class _Line:
    """Ligne d'ASEQ en attente de la mesure, ou gardée pour `PREV`. `arp` : réglages de
    l'arpège qui vont avec (rappel de banque, 30.D) ; None : ceux du moment restent."""

    seq: Sequence
    arp: ArpPreset | None = None
    slot: int | None = None  # emplacement de la banque d'où elle vient
    vox: Vox | None = None  # réglages de la seconde voix (30.G) ; None : ceux du moment


@dataclass(frozen=True, slots=True)
class _VoxHit:
    """Ce que la voix A a joué à un pas (30.G) : `FOLW`, `ACNT`, `CALL` et `LAST` le relisent."""

    source: int  # note de la source, avant la mélodie
    degrees: int  # déplacement de A : décalage, transposition, accumulation, hasard
    note: int  # note de A, avant le registre de sa track
    heard: int | None  # note envoyée ; None : A s'est tue (`CALL`, tour de B)
    velocity: int
    kind: str
    gate: int
    long: int


@dataclass(frozen=True, slots=True)
class _Snap:
    """Capture de DUPLICATE (30.D) : séquence, notes tenues, division et réglages de
    l'arpège, tonalité et gamme. Pas les CC."""

    seq: Sequence
    notes: dict[int, _ArpNote]
    arp: ArpPreset
    key: int
    group: int
    vox: Vox
    vox_tracks: tuple[int | None, int]  # (track de B, track de A)


@dataclass
class _Open:
    """Pad tenu par la main, en cours d'enregistrement dans la boucle."""

    gesture: Gesture
    hit: int
    pos: float  # position de la frappe, tours compris
    mode: PadMode


class Engine:
    def __init__(
        self,
        cfg: Config,
        clock: ClockTracker | None = None,
        project: Project | None = None,
        catalog: Callable[[], Selector] | None = None,
    ) -> None:
        self.cfg = cfg
        self.project = project
        self.catalog = catalog  # liste des projets pour la sélection (lue à chaque ouverture)
        self.selector: Selector | None = None  # sélection de projet ouverte
        self.loaded: str | None = None  # nom du dernier projet chargé par la sélection
        self._phrase_override: PhraseLength | None = None  # menu PHRASE ; None = celle de la banque
        self.menu = 0  # entrée de menu qui a le focus (index dans MENU) ; GAMME au départ
        self.clock = clock or ClockTracker()
        # 36.A : mode courant. `arp` et `aseq` disent ce qui joue (l'arpège, la séquence),
        # y compris en fond hors de leur mode ; `mode` dit à quoi servent pads et écrans.
        self.mode: Mode = cfg.play.mode  # au lancement : `play.mode`, KEYS par défaut
        self.group = KEYBOARD_GROUP  # disposition du clavier (index dans `cfg.layouts`)
        self.quantize: QuantizeMode = cfg.play.quantize
        self.swing = cfg.play.swing
        self.division: str = cfg.play.repeat
        self.repeat_held = False
        self.repeat_locked = False
        self.arp = False  # un arpège joue (mode ARPG ou ASEQ, ou laissé en fond)
        # PATTERN tenu : (instant de l'appui, appui qui a ouvert le mode ou servi à un
        # réglage) ; en ASEQ, un appui bref qui n'a servi à rien passe en ARPG au relâché
        self._pattern_down: tuple[int, bool] | None = None
        self.arp_order: ArpOrder = cfg.arp.order
        self.arp_octaves = cfg.arp.octaves
        self.arp_gate = cfg.arp.gate
        self.arp_motif = cfg.arp.motif  # nom du motif (slice 12), ou OFF
        self.arp_chord: ArpChord = cfg.arp.chord  # un pad = un accord (slice 15), ou off
        self.arp_progression = cfg.arp.progression  # nom de la progression (slice 16), ou OFF
        self.arp_bars: ArpBars = cfg.arp.bars  # durée de chaque accord, en mesures
        self.arp_inversion: ArpInversion = cfg.arp.inversion  # renversement (slice 21)
        self._arp_degree: int | None = None  # rang de l'accord en cours dans la progression
        self._arp_tones: list[int] = []  # son accord, sur le premier pad tenu (écran)
        self.arp_preset: str | None = None  # dernier preset rappelé (slice 13)
        # slice 14 : emplacements 1-16 sauvés depuis la MK2 (`state/arp-presets.json`), qui
        # l'emportent sur ceux de la config ; `arp_bank_dirty` : fichier à réécrire
        self.arp_user: dict[int, ArpPreset] = {}
        self.arp_bank_dirty = False
        self.arp_hold = False  # maintien (NOTE REPEAT) : l'arpège continue pads relâchés
        self._arp_notes: dict[int, _ArpNote] = {}  # pad → note, dans l'ordre d'appui
        # pads de la note que l'arpège joue : (pads, début, fin), et ceux que les LED montrent
        self._arp_flash: tuple[frozenset[int], int, int] | None = None
        self._arp_lit: frozenset[int] = frozenset()
        self._arp_pos: float | None = None  # position (ticks) de la prochaine note
        self._arp_step = 0
        self._arp_residue: dict[int, int] = {}  # encodeur de la page ARP → reste de rotation
        # slice 30.A : la séquence joue les notes tenues de l'arpège (mode ASEQ, ou en fond)
        self.aseq = False
        self.seq = Sequence()
        self.seq_page = True  # page SEQ sous les encodeurs ; BROWSE passe aux pages de la track
        # slice 30.G : seconde voix, déduite de la séquence. `vox_track` : track de B, None =
        # `OFF` ; `vox_lead` : track de A tant que B est active (sinon la track choisie).
        self.vox = Vox()
        self.vox_page = False  # page VOX sous les encodeurs, après SEQ
        # slice 30.I : page TIME (appui bref sur SWING), groove et accident en cours
        self.time_page = False
        self.fx: Accident | None = None  # l'accident qui joue, pour l'écran
        self._swing_down: tuple[int, bool] | None = None  # (appui, encodeur maître tourné)
        self._groove = (0.0, 1.0)  # du pas en cours : décalage en ticks, vélocité
        self._seed_note = False  # `play --random` : la note tenue attend le transport
        self.vox_track: int | None = None
        self.vox_lead = 13
        self._vox_swapped = False  # SHIFT + NAVIGATE : la ligne sur la track de B
        self._vox_swap_pending = False
        self._vox_hist: dict[int, _VoxHit] = {}  # 16 derniers pas joués par A
        self._vox_tail: tuple[int, int, float] | None = None  # note longue de B
        self._vox_last: int | None = None  # dernière note entendue de A (`LAST`)
        self._vox_src: tuple[int, int] | None = None  # dernière note de la source, vélocité
        self._seq_down: dict[int, tuple[int, bool]] = {}  # pad tenu → (appui, a servi à régler)
        self._seq_residue: dict[tuple[int, bool], int] = {}  # (encodeur, pad tenu) → reste
        self._seq_cursor: int | None = None  # pas du rythme en cours de lecture (LED)
        # slice 30.B : note longue (DUR en pas) en cours : (canal, note, position de sa fin)
        self._seq_tail: tuple[int, int, float] | None = None
        self._seq_copy: int | None = None  # DUPLICATE tenu : pas source de la copie
        # slice 30.E : RAND / PREV, ligne en attente de la mesure suivante (et s'il faut garder
        # celle qu'elle remplace) ; les 16 dernières lignes remplacées, en mémoire seulement
        self._seq_pending: tuple[_Line, bool] | None = None
        self._seq_history: list[_Line] = []
        # slice 30.C : NAVIGATE tenu en ASEQ = clavier ; tonalité `KEY` en demi-tons
        # depuis celle de la bank ; `KEY` et `SCAL` tournés, en attente de la mesure
        self.key_shift = 0
        self._key_pending: int | None = None
        self._group_pending: int | None = None
        # slice 30.D : banque de 16 séquences du projet (`state/aseq-<projet>.json`),
        # `seq_bank_dirty` : fichier à réécrire ; dernier emplacement rappelé ou sauvé ;
        # capture de DUPLICATE, et son retour en attente de la mesure
        self.seq_user: dict[int, SeqSlot] = {}
        self.seq_bank_dirty = False
        self.seq_slot: int | None = None
        self._snap: _Snap | None = None
        self._snap_back = False
        self._dup_down: tuple[int, bool] | None = None  # DUPLICATE : (appui, SHIFT tenu)
        self._seq_erase_used = False  # ERASE a servi à un pas : le relâché ne remet pas à plat
        self._rng = random.Random()
        self._held_buttons: set[str] = set()
        self._attacks: dict[int, _Attack] = {}  # pad 1-16 → attaque en cours de mesure
        self._sounding: dict[int, tuple[int, int, int]] = {}  # pad → (canal, note, instant du on)
        self._repeats: dict[int, _Repeat] = {}
        self._pressure: dict[int, int] = {}
        # aftertouch : dernier envoi par canal (valeur, instant) ; absent = au repos
        self._aftertouch_sent: dict[int, tuple[int, int]] = {}
        self.leds_dirty = True
        self.last_played: tuple[int, int, int] | None = None  # (pad, note, vélocité)
        self.last_decision = ""  # diagnostic quantize : position de la frappe et décision
        self.phrase = PhraseCounter(cfg.play.phrase)
        self.phrase_state: PhraseState | None = None
        self._phrase_leds: tuple[object, ...] = ()
        self.log: list[str] = []  # évènements du compteur, lus et vidés par la CLI
        enc = cfg.encoders
        pages = [[(e.name, e.param) for e in page] for page in enc.pages]
        accel = (
            None
            if enc.accel is None
            else Accel(
                enc.accel.raw_per_step,
                enc.accel.slow,
                enc.accel.fast,
                int(enc.accel.window_ms * 1e6),
            )
        )
        flat = [e for page in enc.pages for e in page]
        fixed = {e.param: cfg.midi.fx_channel for e in flat if e.fx}
        limits = {e.param: e.max for e in flat if e.max < 127}
        self.faders = Faders(pages, enc.mute_cc, enc.raw_per_step, accel, fixed, limits)
        self.track = 1  # track des encodeurs (SELECT + pad)
        # slice 34.C : track choisie au synthé, les boutons d'écran choisissent une zone de
        # miss-tables et les encodeurs règlent sa page, par des commandes sur son port
        self.synth_direct = False  # `play --synth` : pas de DT2, tracks 13 et 14 au synthé
        self.zone: int | None = None  # dernière zone choisie, pour l'écran et les LED
        self.perf = False  # slice 37 : l'app montre la page PERF (macros des deux parties)
        self.synth_notice = ""  # message à incruster sur les écrans de l'app, repris par main
        self.synth_note_at: dict[int, int] = {}  # dernière note relayée au synthé, par partie
        # commandes en attente pour les apps, rendues par handle et tick
        self._remote: list[Remote | Transit | PatchSysex] = []
        # slice 39 : patchs du synthé par pattern de la DT2
        self.patterns = PatternTable()
        self.patterns_path: Path | None = None  # fichier de la table, None : pas de projet
        # « applique » à envoyer à la barre : (ticks depuis le Start, [(partie, nom)])
        self._patch_due: tuple[int, list[tuple[int, str]]] | None = None
        # 33.F de miss-tables : séquences par pattern, fichier tenu par l'app
        self.seq_path: Path | None = None  # `<set>.seq.json`, à côté de la table des patchs
        self.seq_state: tuple[int, int | None, int] | None = None  # (état, programme, vu à)
        self._seq_due: tuple[int, int] | None = None  # (tics de la barre, programme)
        self._seq_told = -SEQ_TELL_NS  # dernière annonce du fichier à l'app
        # dernier patch demandé par la table, par partie ; None : inconnu (BROWSE, lancement)
        self._patch_asked: dict[int, str | None] = {}
        # 39.B : patch en place dit par l'app, par partie : (état, nom, instant reçu)
        self.synth_patches: dict[int, tuple[int, str, int]] = {}
        # 35.B, 35.C : transition miss-track. Armée : SHIFT tenu après un bouton d'écran.
        self.transit_armed = False
        self.transit_locked = False  # verrou : SHIFT relâché ne sort plus
        self.transit_scene: int | None = None  # dernier bouton de scène, pour les LED
        self._transit_down: set[str] = set()  # boutons d'écran tenus, relayés à l'app
        self._shift_tap: int | None = None  # verrou : date de l'appui de SHIFT, None s'il a servi
        self._part_sent: int | None = None  # partie visée dite à l'app, None : aucune
        self.browsing = False  # 34.E : BROWSE tenu, liste des patchs ouverte dans l'app
        self.aiming = False  # 41 : AUTO WRITE tenu, visée de la cible d'un LFO dans l'app
        self.seq_muted: set[int] = set()  # 40.K : tracks dont la séquence `SEQ` est mutée
        self.filling = False  # 33.C de miss-tables : STEP tenu, `FILL` des séquences `SEQ`
        self.overlay_part = 0  # partie visée en mode synthé, la dernière choisie
        # appui de SCENE : (mode d'avant, geste fait). Sans geste, le mode synthé reste au
        # relâché ; après un geste, le mode d'avant revient (momentané).
        self._scene_down: tuple[Mode, bool] | None = None
        self.last_program: int | None = None  # dernier PC reçu
        self.bank: int | None = None  # banque courante, 0 = A : PC reçu ou GROUP seul
        self.last_control = ""  # dernier geste de contrôle, pour l'écran
        self._consumed: set[int] = set()  # pads frappés avec un modificateur
        self.last_touch: tuple[int, int] | None = None  # (encodeur 1-8, instant) pour l'écran
        self.last_hit: tuple[int, int, int, int] | None = None  # (pad, note, vélocité, instant)
        # --- mode SEQ (slice 40.B) : façade du séquenceur de l'app miss-tables ---
        self.grid_page = 0  # page affichée sur les pads (0 à 7, GROUP A à H)
        self.grid: remote.SeqPage | None = None  # dernier état rendu par l'app
        self._grid_seen: int | None = None  # instant de cet état
        self._grid_sent: tuple[int, int] | None = None  # (track, page) demandés à l'app
        self._grid_asked = 0  # instant de la demande
        self._grid_down: dict[int, _GridHold] = {}  # pads de pas tenus
        self._grid_locks: dict[int, int] = {}  # 40.D : CC verrouillés par ce geste, vidé au relâché
        self.grid_view = 0  # 40.H : page du séquenceur à l'écran, rang de `remote.SEQ_SCREENS`
        # 43.A : REC armé en SEQ, les pads sont le clavier et ce qui est joué va à l'app
        self.grid_rec = False
        self._grid_rec_notes: dict[int, tuple[int, int]] = {}  # pad -> (track 0 à 17, note)
        self._grid_auto = False  # 40.J : `TRIG1` ouverte d'office sur une track du synthé
        self.grid_zone: int | None = None  # 40.H : bouton d'écran 2 à 8 choisi (rang 1 à 7)
        self._last_note: dict[int, int] = {}  # track → dernière note partie des pads
        self._grid_chords: dict[int, list[int]] = {}  # 46 : track → notes des prochains trigs
        self._chord_pads: set[int] = set()  # 46 : pads du clavier tenus sous NAVIGATE en SEQ
        self._grid_rec_stopped = False  # 43.D : REC appuyé armé, le relâché ne réarme pas
        self._aimed_part = 0  # 47 : dernière partie du synthé visée, pour BROWSE partout
        # 45 : tempo de l'horloge interne, None quand la DT2 tient l'horloge (l'hôte le pose
        # au lancement et le relit après chaque geste) ; TEMPO verrouillé : l'encodeur
        # maître le règle et le métronome de l'app sonne
        self.tempo: float | None = None
        self.tempo_locked = False
        # 43.B : swing dit à l'app, à chaque changement et à l'entrée en SEQ
        self._swing_sent: int | None = self.swing
        self._grid_rec_sent: dict[int, tuple[int, int]] = {}  # 43.A : pad → (pression dite, heure)
        # 40.C : source de DUPLICATE ("step" ou "page", track, rang) ; ERASE bref armé
        self._grid_copy: tuple[str, int, int] | None = None
        self._grid_erase_at: int | None = None
        # 36.B : SOLO tenu + pads = groupe de tracks que les encodeurs règlent ensemble ;
        # au relâché le groupe se vide et chaque valeur tournée revient
        self._latched: dict[int, int] = {}  # pads du groupe → track visée
        self._solo_saved: dict[tuple[int, int], int] = {}  # valeurs d'avant, à rendre
        self._released_at: dict[int, int] = {}  # SOLO : dernier relâché de chaque pad (rebonds)
        # SHIFT tenu : valeur d'avant de chaque (track, paramètre) tourné, rendue au relâché
        self._shift_saved: dict[tuple[int, int], int] = {}
        self._bent: set[int] = set()  # tracks dont le pitch bend est hors du centre (SHIFT tenu)
        self.poweroff_enabled = False  # vrai sous le service du Pi (posé par la CLI)
        self.poweroff = False  # extinction demandée : la CLI sort de la boucle et éteint
        self._poweroff_since: int | None = None  # début de l'appui SHIFT + ERASE
        self.octave = 0  # décalage d'octave du clavier (flèches de transport), remis à 0 par GROUP
        # annonce d'une nouvelle banque reçue par PC : (clé, fiche, instant) ; instant posé au tick
        self.announce: tuple[str, Bank, int | None] | None = None
        # --- boucle de gestes (slice 22), en mémoire seulement ---
        self.loop: Loop | None = None
        self.loop_state: LoopState = "idle"
        self.loop_bars: LoopBars = cfg.play.loop_bars  # longueur de la prochaine boucle
        self._loop_origin = 0  # ticks depuis le Start où la boucle a commencé (une barre)
        self._loop_pos: float | None = None  # position courante, tours compris (< 0 : armée)
        self._loop_lap = 0  # tour en cours
        self._loop_done = 0.0  # gestes appliqués jusqu'ici ; `_loop_ahead` : notes planifiées
        self._loop_ahead = 0.0
        self._loop_real: dict[int, int] = {}  # pad virtuel en cours → pad d'origine
        self._loop_open: dict[int, _Open] = {}  # pads tenus en cours d'enregistrement
        self._loop_turns: dict[object, tuple[Gesture, int]] = {}  # encodeur → geste en cours
        self._loop_chord: tuple[int, Gesture] | None = None  # pas de quantize du dernier accord
        self._loop_hand: dict[Key, int] = {}  # paramètre bougé à la main → tour où elle l'emporte
        self._rec_used = False  # REC tenu a servi à régler la longueur : pas de bascule au relâché
        self._erase_alone = False  # ERASE appuyé sans SHIFT : vide la boucle au relâché
        self._pending: list[Timed] = []  # note off de la boucle coupée, envoyés au prochain tick
        # --- journal de session (slice 25.A) ---
        self.journal: Sink | None = None  # prise posée par la CLI quand la session s'enregistre
        self.armed: set[str] = set()  # projets armés par REC à la sélection
        self.armed_dirty = False  # à écrire dans `state/` par la CLI
        self._journal_bar: int | None = None  # dernière mesure notée
        self._play_origin: int | None = None  # premier Start depuis le chargement du projet
        self._journal_state: tuple[object, ...] = ()  # derniers réglages notés (`geste`)

    @property
    def mode_name(self) -> str:
        """Mode courant, toujours affiché : MUTE, SELECT ou SOLO tenu, sinon le mode
        (`SYN1` ou `SYN2` au synthé)."""
        for name in MODIFIERS:  # tenu : le pad commande, comme les LED
            if name in self._held_buttons:
                return name
        return f"SYN{self.overlay_part + 1}" if self.mode == "SYNTH" else self.mode

    @property
    def grid_mode(self) -> bool:
        """Mode SEQ (40.B) : pads = les 16 pas d'une page de la séquence de la track
        sélectionnée, tenue par l'app `miss-tables` ; GROUP A à H = la page."""
        return self.mode == "SEQ"

    @property
    def grid_state(self) -> remote.SeqPage | None:
        """État de la page affichée, s'il vient bien de la track et de la page demandées."""
        page = self.grid
        if page is None or not self.grid_mode:
            return None
        return page if (page.track, page.page) == (self.track - 1, self.grid_page) else None

    @property
    def grid_part(self) -> int | None:
        """40.H : partie du synthé que la track sélectionnée séquence, None pour une track
        de la DT2."""
        channels = self.cfg.synth.channels
        return channels.index(self.track) if self.track in channels else None

    @property
    def grid_app(self) -> bool:
        """40.H : en SEQ, les écrans et les encodeurs sont à l'app : une page TRIG ou SETUP
        est ouverte, ou une zone du synthé sur une track qui le séquence."""
        if not self.grid_mode or self.selector is not None or self._latched:
            return False
        return self.grid_view != 0 or (self.grid_zone is not None and self.grid_part is not None)

    @property
    def grid_keys(self) -> bool:
        """En SEQ, les pads sont le clavier de la track : NAVIGATE tenu, REC armé (43.A)
        ou REC tenu (43.D, clavier d'essai : rien ne s'écrit avant le relâché)."""
        held = self._held_buttons
        return self.grid_mode and (self.grid_rec or "NAVIGATE" in held or "REC" in held)

    @property
    def app_screens(self) -> bool:
        """Les écrans montrent ceux de l'app : une page du synthé, ou la liste des patchs
        tant que BROWSE est tenu, dans tous les modes (47)."""
        return self.synth_page or self.browsing

    @property
    def arp_mode(self) -> bool:
        """Mode ARPG ou ASEQ : les pads du clavier entrent dans l'arpège, PATTERN tenu
        ouvre sa config. Faux quand l'arpège joue en fond d'un autre mode."""
        return self.mode in ("ARPG", "ASEQ")

    @property
    def seq_mode(self) -> bool:
        """Mode ASEQ : pads = pas, pages SEQ, VOX et TIME."""
        return self.mode == "ASEQ"

    @property
    def background(self) -> bool:
        """Un arpège maintenu ou une séquence joue en fond, hors de son mode (36.A)."""
        return self.arp and not self.arp_mode and bool(self._arp_notes)

    @property
    def sheet(self) -> tuple[str, Bank] | None:
        """Fiche de la banque courante (clé, banque), None sans banque ou hors projet."""
        if self.project is None or self.bank is None:
            return None
        return self.project.bank(self.bank)

    @property
    def layout(self) -> Layout:
        """Disposition du clavier, calée sur la banque courante et décalée d'octave."""
        lay = self.cfg.layouts[self.group]
        sheet = self.sheet
        if sheet is not None:
            bank = sheet[1]
            lay = for_bank(lay, self.cfg.scale(bank.mode), bank.tonic)
        if self.key_shift:  # `KEY` d'ASEQ : la tonalité s'écarte de celle de la bank
            lay = lay.model_copy(update={"base": lay.base + self.key_shift})
        return shift_octave(lay, self.octave)

    @property
    def _bank_group(self) -> int | None:
        """Disposition du mode de la banque courante ; None sans banque ou hors projet."""
        sheet = self.sheet
        return None if sheet is None else self.cfg.layouts.index(self.cfg.scale(sheet[1].mode))

    def _harmony_name(self, key: int, group: int) -> str:
        """`F HARM` : tonalité (bémols) et gamme en 4 lettres ; sans banque, depuis do."""
        sheet = self.sheet
        tonic = 0 if sheet is None else sheet[1].tonic
        return f"{FLAT_NAMES[(tonic + key) % 12]} {self.cfg.layouts[group].label}"

    @property
    def harmony(self) -> tuple[str, str | None]:
        """(tonalité et gamme jouées, celles de la bank si l'on s'en écarte, sinon None)."""
        played = self._harmony_name(self.key_shift, self.group)
        bank = self._bank_group
        if bank is None or (self.key_shift == 0 and self.group == bank):
            return played, None
        return played, self._harmony_name(0, bank)

    @property
    def running(self) -> bool:
        return self.clock.ticks_since_start is not None

    def play_minutes(self, now: int) -> int | None:
        """Minutes écoulées depuis le premier Start du projet, arrêts compris ; None avant."""
        if self._play_origin is None:
            return None
        return max(0, now - self._play_origin) // 60_000_000_000

    @property
    def next_pattern(self) -> str | None:
        """Prochain pattern, annoncé par la DT2 (PC reçu)."""
        nxt = self.phrase.next_pattern
        return None if nxt == self.phrase.pattern else nxt

    @property
    def perform_tracks(self) -> list[int]:
        """Tracks des encodeurs en perform (SOLO) : pads allumés, dans l'ordre des taps."""
        return list(self._latched.values())

    @property
    def perform_track(self) -> int | None:
        """Première track du groupe SOLO, None sans groupe."""
        return next(iter(self.perform_tracks), None)

    @property
    def fader_track(self) -> int:
        """Track dont les faders s'affichent : celle du perform, sinon la sélectionnée."""
        perform = self.perform_track
        return self.track if perform is None else perform

    @property
    def repeating(self) -> bool:
        """Un pad au moins répète (note repeat en cours)."""
        return bool(self._repeats)

    @property
    def repeat_active(self) -> bool:
        """NOTE REPEAT tenu ou verrouillé ; jamais en ARPG, où l'arpège le remplace."""
        return not self.arp_mode and (self.repeat_held or self.repeat_locked)

    @property
    def arp_menu(self) -> bool:
        """Config de l'arpège à l'écran et sous les encodeurs : ARPG, PATTERN tenu."""
        return self.arp_mode and "PATTERN" in self._held_buttons

    @property
    def seq_menu(self) -> bool:
        """Page SEQ à l'écran et sous les encodeurs : ASEQ, hors config de l'arpège. Un pad
        de pas tenu l'impose depuis les pages de la track : les encodeurs règlent ce pas."""
        shown = self.seq_page or self.vox_page or self.time_page or bool(self._seq_down)
        return self.seq_mode and shown and not self.arp_menu and not self._latched

    @property
    def vox_on(self) -> bool:
        """La seconde voix joue : ASEQ, `TRK` hors de `OFF`."""
        return self.aseq and self.vox_track is not None

    def _held_step(self, pad: int) -> int:
        """Pas de A que règle un pad tenu : le sien ; page `VOX`, celui d'où vient le coup
        de B à cette position."""
        step = pad_step(pad)
        return voice.source_step(self.seq, self.vox, step) if self.vox_page else step

    def vox_view(self) -> list[tuple[str, str]]:
        """Page VOX, encodeurs 1-8. SHIFT tenu : `TRK` règle et montre la track de A."""
        vox = self.vox
        if "SHIFT" in self._held_buttons:
            track = ("TRKA", track_label(self.vox_lead if self.vox_track else self.track))
        else:
            track = ("TRK", "OFF" if self.vox_track is None else track_label(self.vox_track))
        return [
            track,
            ("RHY", vox.rhy),
            ("DLY", "--" if vox.rhy in (voice.GAPS, voice.CALL) else str(vox.dly)),
            ("MEL", vox.mel),
            ("INT", f"{vox.interval:+d}"),
            ("HITS", vox.hits_label),
            ("COR", "ON" if vox.cor else "OFF"),
            ("VEL", f"{vox.vel}%"),
        ]

    def time_view(self) -> list[tuple[str, str]]:
        """Page TIME (30.I), encodeurs 1-8 : swing du Pi, groove, puis l'accident."""
        time = self.seq.time
        return [
            ("SWNG", f"{self.swing}%"),
            ("GRV", time.grv),
            ("AMT", f"{time.amt}%"),
            ("SRC", time.src),
            ("HOLD", f"{time.hold}B"),
            ("EVRY", f"{time.evry}B"),
            ("DEST", time.dest),
            ("DPTH", f"{time.dpth}%"),
        ]

    def seq_view(self) -> list[tuple[str, str]]:
        """Page SEQ, encodeurs 1-8 : (abrégé, valeur). Un pad tenu : les réglages de son pas
        (le dernier appuyé). Pages VOX et TIME sans pad tenu : leurs réglages."""
        seq = self.seq
        if self.vox_page and not self._seq_down:
            return self.vox_view()
        if self.time_page and not self._seq_down:
            return self.time_view()
        if self._seq_down:
            step = self._held_step(max(self._seq_down, key=lambda p: self._seq_down[p][0]))
            return [
                (f"OFS{seq.slot(step) + 1}", f"{seq.ofs[seq.slot(step)]:+d}"),
                ("TYP", seq.typ[step]),
                ("DUR", seq.dur_label(step)),
                ("ACC", f"{seq.acc[step]:+d}"),
                ("MAX", str(seq.acc_max[step])),
                ("MOD", seq.acc_mod[step]),
                ("PRB", f"{seq.prb[step]}%"),
                ("CND", seq.cnd_label(step)),
            ]
        return [
            ("LEN", str(seq.length)),
            ("PLS", str(seq.pulses)),
            ("ROT", str(seq.rot)),
            ("OLEN", "=" if seq.olen == OLEN_SAME else str(seq.olen)),
            ("RND", f"{seq.rnd}%"),
            ("GATE", f"{self.arp_gate}%"),
            ("TRS", f"{seq.trs:+d}"),
            ("AMP", f"{seq.amp}%"),
        ]

    def arp_view(self) -> list[tuple[str, str]]:
        """Config de l'arpège, encodeurs 1-8 : (abrégé, valeur affichée). En ASEQ (30.C),
        `KEY` et `SCAL` aux encodeurs 3 et 4 (la valeur en attente de la mesure, s'il y en
        a une) ; `MOT` reste au 4, SHIFT tenu."""
        third, fourth = ("GATE", f"{self.arp_gate}%"), ("MOT", self.arp_motif)
        if self.aseq:
            key = self.key_shift if self._key_pending is None else self._key_pending
            group = self.group if self._group_pending is None else self._group_pending
            name = self._harmony_name(key, group).split()
            third = ("KEY", name[0])
            if "SHIFT" not in self._held_buttons:
                fourth = ("SCAL", name[1])
        return [
            ("ORD", ORDER_LABELS[self.arp_order]),
            ("OCT", str(self.arp_octaves)),
            third,
            fourth,
            ("INV", INVERSION_LABELS[self.arp_inversion]),
            ("CHD", CHORD_LABELS[self.arp_chord]),
            ("PRG", self.arp_progression),
            ("BAR", self.arp_bars),
        ]

    def arp_marks(self) -> dict[int, Literal["bank", "wait"]]:
        """Cases de `arp_view` à marquer en ASEQ (rang 0-7) : `wait`, la valeur attend la
        mesure (elle clignote) ; `bank`, c'est celle de la bank (vidéo inverse)."""
        marks: dict[int, Literal["bank", "wait"]] = {}
        bank = self._bank_group
        if not self.aseq:
            return marks
        if self._key_pending is not None:
            marks[2] = "wait"
        elif bank is not None and self.key_shift == 0:
            marks[2] = "bank"
        if "SHIFT" in self._held_buttons:
            return marks
        if self._group_pending is not None:
            marks[3] = "wait"
        elif self.group == bank:
            marks[3] = "bank"
        return marks

    @property
    def arp_preset_shown(self) -> str | None:
        """Le dernier preset rappelé, si aucun réglage ne s'en est écarté."""
        preset = self.arp_bank.get(self.arp_preset or "")
        return self.arp_preset if preset == self._arp_current() else None

    def _arp_current(self) -> ArpPreset:
        """Les cinq réglages courants, tels qu'un preset les garde."""
        return ArpPreset(
            order=self.arp_order,
            octaves=self.arp_octaves,
            gate=self.arp_gate,
            division=self.division,
            motif=self.arp_motif,
            chord=self.arp_chord,
            progression=self.arp_progression,
            bars=self.arp_bars,
            inversion=self.arp_inversion,
        )

    def arp_slots(self) -> list[tuple[str, ArpPreset] | None]:
        """Les 16 emplacements de la banque, pad 1 à 16 : (nom, réglages), ou None si vide.
        Sauvé depuis la MK2 (`U03`) d'abord, sinon le preset de même rang de la config."""
        config = list(self.cfg.arp.presets.items())
        slots: list[tuple[str, ArpPreset] | None] = []
        for n in range(1, PRESET_SLOTS + 1):
            if n in self.arp_user:
                slots.append((user_name(n), self.arp_user[n]))
            else:
                slots.append(config[n - 1] if n <= len(config) else None)
        return slots

    @property
    def arp_bank(self) -> dict[str, ArpPreset]:
        """Emplacements occupés, dans l'ordre des pads : nom → réglages."""
        return dict(slot for slot in self.arp_slots() if slot is not None)

    def _arp_recall(self, name: str) -> None:
        self.arp_preset = name
        self._arp_apply(self.arp_bank[name])

    def _arp_apply(self, p: ArpPreset) -> None:
        self.arp_order, self.arp_octaves, self.arp_gate = p.order, p.octaves, p.gate
        self.division, self.arp_motif, self.arp_chord = p.division, p.motif, p.chord
        self.arp_progression, self.arp_bars = p.progression, p.bars
        self.arp_inversion = p.inversion
        self.leds_dirty = True

    def _preset_pad(self, pad: int, now: int) -> None:
        """PATTERN tenu en ARPG : pad n = rappel de l'emplacement n ; SHIFT + pad n = les
        réglages courants y sont écrits (slice 14)."""
        self._pattern_used()
        if "SHIFT" in self._held_buttons:
            self.arp_user[pad] = self._arp_current()
            self.arp_preset = user_name(pad)
            self.arp_bank_dirty = True
            self.last_control = f"ARP PRE {self.arp_preset} saved"
            return
        slot = self.arp_slots()[pad - 1]
        if slot is None:
            self.last_control = f"ARP PRE {pad:02d} empty"
            return
        before = self._loop_settings()
        self._arp_recall(slot[0])
        self.last_control = f"ARP PRE {slot[0]}"
        self._loop_changed(None, f"PRE {slot[0]}", before, now)

    @property
    def arp_now(self) -> tuple[list[int], int, list[int]] | None:
        """Progression qui joue : (ses degrés, rang de l'accord en cours, notes de cet
        accord sur le premier pad tenu). None sans progression ou sans arpège lancé."""
        degrees = self.cfg.arp.progressions.get(self.arp_progression)
        if degrees is None or self._arp_degree is None or not self._arp_tones:
            return None
        return degrees, self._arp_degree % len(degrees), self._arp_tones

    @property
    def arp_steps(self) -> str | None:
        """Les 16 pas du motif choisi ; None sans motif (OFF)."""
        return self.cfg.arp.motifs.get(self.arp_motif)

    # --- entrées ------------------------------------------------------------

    def handle(self, ev: Event, now: int) -> list[Timed]:
        out = self._handle(ev, now)
        self._journal_gesture()
        return out + self._remote_out(now)

    # --- transition miss-track (slices 35.B et 35.C) ------------------------------

    @property
    def transit(self) -> bool:
        """Transition en cours : encodeur maître = fondu, encodeurs = effets de la scène,
        écrans de l'app `miss-track`. Armée tant que SHIFT est tenu, ou verrouillée."""
        return self.transit_armed or self.transit_locked

    def _transit_scene(self, index: int, name: str) -> None:
        """Bouton d'écran sous SHIFT (ou transition verrouillée) : la scène de son type
        est posée dans l'app. Le premier arme la transition."""
        if not self.transit_locked:
            self.transit_armed = True
        self.transit_scene = index
        self._transit_down.add(name)
        self._remote.append(transit.scene(index, True))
        self.last_control = f"TRKZ {transit.SCENES[index]}"
        self.leds_dirty = True

    def _transit_exit(self) -> None:
        """Retour au direct, d'un coup : boutons de scène relâchés, fondu en butée A."""
        for name in sorted(self._transit_down):
            self._remote.append(transit.scene(int(name[-1]) - 1, False))
        self._transit_down.clear()
        self._remote += transit.home()
        self.transit_armed = self.transit_locked = False
        self.transit_scene = None
        self._shift_tap = None
        self.last_control = "TRKZ OFF"
        self.leds_dirty = True

    # --- zones du synthé (slice 34.C) ---------------------------------------------

    def part_of(self, track: int) -> int | None:
        """Partie de miss-tables que joue `track` (0 ou 1), None pour une track audio.
        Au synthé : un canal de `synth.channels` que la banque courante déclare (`synth`
        de sa fiche) ; sans déclaration, audio. `play --synth` : toujours au synthé."""
        if track not in self.cfg.synth.channels:
            return None
        sheet = self.sheet
        if not self.synth_direct and (sheet is None or track not in (sheet[1].synth or ())):
            return None
        return self.cfg.synth.channels.index(track)

    @property
    def synth_part(self) -> int | None:
        """Partie visée par les boutons d'écran et les encodeurs, None hors du mode
        synthé, sélection de projet ouverte ou groupe SOLO tenu."""
        if self.selector is not None or self._latched:
            return None
        # 35.A : la partie choisie, quelle que soit la track. Choisir la track 13 ou 14
        # n'ouvre pas le synthé (retiré le 2026-12-28) : seul SCENE le fait.
        return self.overlay_part if self.overlay_on else None

    @property
    def overlay_on(self) -> bool:
        """Mode synthé (36.A, le calque de la 35.A devenu un mode) : boutons d'écran,
        encodeurs, BROWSE et écrans vont à l'app."""
        return self.mode == "SYNTH"

    @property
    def synth_page(self) -> bool:
        """Les encodeurs règlent la page de miss-tables : mode synthé, ou page de l'app
        ouverte depuis le mode SEQ (40.H)."""
        return self.synth_part is not None or self.grid_app

    # --- modes exclusifs (slice 36.A) ----------------------------------------------

    def _enter(self, mode: Mode) -> None:
        """Entre dans `mode` ; on sort de l'ancien en entrant. Un arpège maintenu ou une
        séquence continue de jouer en fond hors d'ARPG et d'ASEQ ; ARPG reprend les notes
        de la séquence, ASEQ celles de l'arpège."""
        self._scene_down = None  # un mode choisi SCENE tenu : il reste au relâché
        self._left(self.mode, mode)
        self.mode = mode
        if mode == "ARPG":
            self.arp = True
            self.aseq = False
            self._seq_cursor = None
        elif mode == "ASEQ":
            self.arp = True
            self.aseq = self.arp_hold = self.seq_page = True  # notes toujours maintenues
            self.vox_page = self.time_page = False
            self._seq_cursor = None
            if not self._arp_notes:
                self.last_control = "NOTES ?"
        elif mode == "KEYS":  # le mode est déjà affiché : seule la gamme
            self.last_control = self.layout.name
        elif mode == "SEQ":  # la page est demandée à l'app au prochain tick (`_grid_sync`)
            self._grid_sent = None
            self._swing_sent = None  # 43.B : redit à l'entrée en SEQ (app relancée)
            self.last_control = f"SEQ {track_label(self.track)} {GROUPS[self.grid_page]}"
        if self.arp_mode:
            self.repeat_held = False
            self._repeats.clear()
        self.leds_dirty = True

    def _left(self, old: Mode, new: Mode) -> None:
        """Sortie de `old` vers `new`. Un arpège sans maintien s'arrête ; maintenu, il
        reste en fond, comme la séquence."""
        self._seq_down.clear()
        self._arp_residue.clear()
        if old == "SEQ" and new != "SEQ":  # pads de pas tenus : relâchés pour l'app
            self._grid_drop()
            self._grid_rec_end()  # 43.A : REC en SEQ ne survit pas au mode
        held = self.arp_hold and bool(self._arp_notes)
        if old == "ARPG" and new not in ("ARPG", "ASEQ") and not held:
            self._leave_arp()

    def _scene_gesture(self) -> None:
        """Geste du synthé fait SCENE tenu : le mode d'avant reviendra au relâché."""
        if self._scene_down is not None:
            self._scene_down = (self._scene_down[0], True)

    def _scene_pressed(self, shift: bool, now: int) -> None:
        """SCENE : le mode synthé vaut dès l'appui. SHIFT + SCENE, en mode synthé :
        l'autre partie."""
        if shift:
            if self.mode == "SYNTH":
                self.overlay_part = (self.overlay_part + 1) % len(self.cfg.synth.channels)
                self.last_control = f"SYN{self.overlay_part + 1}"
            elif self.grid_mode:  # en SEQ, la partie est celle de la track : 13 <-> 14
                channels = self.cfg.synth.channels
                if (part := self.grid_part) is None:
                    self.last_control = "SEQ: select a synth track first"
                else:
                    other = (part + 1) % len(channels)
                    self.track = channels[other]
                    self.last_control = f"SEQ {track_label(self.track)} SYN{other + 1}"
                    self.leds_dirty = True
            return
        self._scene_down = (self.mode, False)
        self.grid_view, self.grid_zone = 0, None  # 40.H : SCENE rend les écrans au synthé
        self.mode = "SYNTH"  # rien n'est quitté tant que SCENE est tenu
        # slice 37 : SCENE affiche la page PERF, à l'entrée comme déjà en mode synthé ;
        # aucune zone n'est allumée tant qu'elle est affichée
        self.perf = True
        self.zone = None
        self._remote.append(remote.perf())
        self.leds_dirty = True

    def _scene_released(self, now: int) -> None:
        """Relâché sans geste du synthé : le mode synthé reste, quelle que soit la durée
        de l'appui (le dessin des écrans de l'app retarde la lecture du relâché : une
        limite de 300 ms faisait manquer des appuis). Après un geste : le mode d'avant
        revient (momentané)."""
        down, self._scene_down = self._scene_down, None
        if down is None:
            return
        self.mode = down[0]
        if not down[1]:
            self._enter("SYNTH")
            self.last_control = f"SYN{self.overlay_part + 1}"
        self.leds_dirty = True

    def _zone(self, index: int, part: int) -> None:
        """Bouton d'écran sous le calque du synthé : sa zone dans l'app. La partie est
        redite à chaque appui (l'app a pu être relancée). Les pages d'ASEQ ne bougent pas."""
        self._scene_gesture()
        self._part_sent = part
        zone = SYNTH_ZONES[index]
        if zone is None:  # 42 : le bouton 1 rouvre la page PERF des macros
            self.zone, self.perf = None, True
            self._remote += [remote.part(part), remote.perf()]
        else:
            self.zone = index  # rang du bouton, pour l'écran et les LED
            self.perf = False  # une zone quitte la page PERF
            self._remote += [remote.part(part), remote.zone(zone)]
        self.last_control = f"SYN{part + 1} {SYNTH_SCREENS[index]}"
        self.leds_dirty = True

    def _synth_turn(self, index: int, delta: int, part: int, now: int) -> list[Remote]:
        """Encodeur 1-8 sur une track au synthé, vers la case de la page affichée par
        l'app. `mr-brain` ne sait pas ce que la case règle : le geste part en deux
        échelles et l'app choisit. Pas bruts pour une case à crans (sans accélération) ;
        pas accélérés pour une case continue, à la course des CC de la DT2 (`encoders`).
        SHIFT tenu : réglage fin, pas bruts, sans accélération. CONTROL tenu (38) : le
        `Ctrl` de l'app, pas bruts ; il change ce que la case porte (l'effet d'une case
        `FX`, la source d'une route) et passe devant SHIFT."""
        self.last_control = f"PERF ENC {index}" if self.perf else f"SYN{part + 1} ENC {index}"
        self._scene_gesture()
        if "CONTROL" in self._held_buttons:
            return remote.turn(index, delta, remote.CC_ENCODER_ALT)
        if "SHIFT" in self._held_buttons:
            return remote.turn(index, delta, remote.CC_ENCODER_FINE)
        fast = self.faders.span_steps(index, delta, remote.COURSE, now)
        return remote.turn(index, delta) + remote.turn(index, fast, remote.CC_ENCODER_FAST)

    def _remote_out(self, now: int) -> list[Timed]:
        """Commandes en attente, datées. La partie visée est dite à l'app dès qu'elle
        change (track choisie sur la MK2, banque reçue de la DT2)."""
        part = self.synth_part
        if part is not None:
            self._aimed_part = part  # 47 : le mode synthé vise sa partie
        if self.swing != self._swing_sent:  # 43.B : le swing de la MK2, appliqué par l'app
            self._swing_sent = self.swing
            self._remote.append(remote.seq_swing(self.swing))
        if part != self._part_sent and not self.browsing:  # BROWSE tenu garde sa partie
            self._part_sent = part
            if part is not None:
                self._remote.insert(0, remote.part(part))
        out: list[Timed] = [(now, m) for m in self._remote]
        self._remote.clear()
        return out

    # --- `play --random` ----------------------------------------------------------

    def randomize(self) -> str:
        """`play --random` : `ASEQ` à deux voix dès le lancement, tout tiré au hasard. A
        et B sur les tracks du synthé (`synth.channels`, 13 et 14 : les deux parties de
        miss-tables, 34.A). Une ligne de `RAND`, une seconde voix de `voice.generate`, la
        tonique de la gamme tenue dès que le transport tourne. Rend le résumé à afficher."""
        lead, other = self.cfg.synth.channels
        self.track = lead
        self._enter("ASEQ")
        self.seq, self.seq_slot = generate(self.seq, self._rng), None
        self.vox = voice.generate(self._rng)
        self.vox_lead, self.vox_track = lead, other
        self._vox_swapped = self._vox_swap_pending = False
        self._vox_hist.clear()
        self._arp_clear()
        self._seed_note = True
        self.leds_dirty = True
        vox = self.vox
        return (
            f"A {track_label(lead)}, B {track_label(other)} : RHY {vox.rhy}, DLY {vox.dly}, "
            f"MEL {vox.mel}, INT {vox.interval:+d}, HITS {vox.hits_label}, VEL {vox.vel}%"
        )

    def _handle(self, ev: Event, now: int) -> list[Timed]:
        if not (isinstance(ev, ButtonEvent) and ev.name == "SHIFT"):
            self._shift_tap = None  # un autre geste : SHIFT n'est plus un appui bref
        if isinstance(ev, ButtonEvent):
            self._button(ev, now)
            if ev.name == "SHIFT" and not ev.pressed:
                return self._release_shift(now)
            if ev.name == "SOLO" and not ev.pressed:
                return self._release_solo(now)
            return []
        if isinstance(ev, EncoderEvent):
            if ev.index == 0:
                if self.selector is not None:
                    self.selector.scroll(ev.delta)
                elif self.transit:  # 35.B : le fondu entre le direct et la boucle
                    self._remote += transit.fader(ev.delta)
                    self.last_control = "TRKZ fade " + ("+" if ev.delta > 0 else "-")
                elif self.browsing:  # 34.E : un patch par cran, chargé par l'app
                    self._remote += remote.patch(ev.delta)
                    self._patch_browsed()
                    self.last_control = "SYN patch " + ("+" if ev.delta > 0 else "-")
                elif "SWING" in self._held_buttons:
                    self.swing = clamp_swing(self.swing + ev.delta)
                    if self._swing_down is not None:  # le relâché n'ouvrira pas la page TIME
                        self._swing_down = (self._swing_down[0], True)
                elif self.tempo_locked and self.tempo is not None:  # 45 : 1 BPM, 0,1 sous SHIFT
                    step = 0.1 if "SHIFT" in self._held_buttons else 1.0
                    tempo = round(self.tempo + ev.delta * step, 1)
                    self.tempo = max(TEMPO_MIN, min(TEMPO_MAX, tempo))
                    self.last_control = f"TEMPO {self.tempo:.1f}"
                elif self.repeat_held or self.arp_menu:  # geste de jeu : la division (34.B)
                    self._turn_division(ev.delta, now)
                else:
                    self._turn_menu(ev.delta, now)
                return []
            return self._encoder(ev.index, ev.delta, now)
        return self._pad(pad_label(ev.index), ev, now)

    # --- journal de session (slice 25.A) ----------------------------------------

    @property
    def recording(self) -> bool:
        """La session s'enregistre : point dans le bandeau de l'écran droit."""
        return self.journal is not None

    def _j(self, kind: Kind, **fields: object) -> None:
        if self.journal is not None:
            self.journal(kind, self.clock.ticks_since_start, fields)

    def _j_mute(self, track: int, control: int, value: int, src: str) -> None:
        scope = MUTE_SCOPES.get(control, "global")
        self._j("mute", track=track, on=value != 0, scope=scope, src=src)

    def _journal_out(self, msgs: list[Timed], src: str) -> list[Timed]:
        """Note les notes, CC et mutes envoyés, avec leur origine ; rend la liste telle quelle.
        Note off, pitch bend et aftertouch ne sont pas notés."""
        if self.journal is None:
            return msgs
        for _, m in msgs:
            if isinstance(m, NoteOn):
                self._j("note", track=m.channel + 1, note=m.note, vel=m.velocity, src=src)
            elif isinstance(m, ControlChange) and m.control == self.faders.mute_cc:
                self._j_mute(m.channel + 1, m.control, m.value, src)
            elif isinstance(m, ControlChange):
                self._j("cc", track=m.channel + 1, param=m.control, value=m.value, src=src)
        return msgs

    def _journal_gesture(self, src: str = "mk2") -> None:
        """`geste` : les réglages de jeu, notés quand l'un d'eux change, quel que soit le
        bouton ou l'encodeur qui l'a changé ; `src` dit qui l'a changé (`dt2` : track ou
        banque suivie depuis la machine)."""
        if self.journal is None:
            return
        sheet = self.sheet
        state: tuple[object, ...] = (
            self.mode_name,
            None if sheet is None else sheet[0],
            self.track,
            self.quantize,
            self.division,
            self.loop_state,
            self.arp_preset_shown,
        )
        if state != self._journal_state:
            self._journal_state = state
            names = ("mode", "bank", "track", "quantize", "division", "loop", "arp_preset")
            self._j("geste", **dict(zip(names, state, strict=True)), src=src)

    def _toggle_armed(self) -> None:
        """REC à l'écran de sélection : la session du projet choisi sera enregistrée ou non."""
        assert self.selector is not None
        entry = self.selector.current
        if entry is None or entry.project is None:
            return
        self.armed ^= {entry.name}
        self.armed_dirty = True
        on = entry.name in self.armed
        self._note(f"{entry.name}: session rec {'on' if on else 'off'}")

    def _reachable(self, track: int) -> bool:
        if track == self.cfg.midi.auto_channel:
            self.last_control = f"T{track:02d} = AUTO CHANNEL: no own channel"
            return False
        return True

    @staticmethod
    def _param_out(channel: int, param: int, value: int) -> MidiOut:
        if param == PITCH_BEND:  # 0-127 → -8192..8191, 64 = centre
            return PitchBend(channel, max(-8192, min(8191, (value - 64) * 128)))
        return ControlChange(channel, param, value)

    def _encoder(self, index: int, delta: int, now: int) -> list[Timed]:
        """CC sur le canal de la track sélectionnée ; la 16 est l'AUTO CHANNEL, donc la
        track active de la DT2 (p-locks en LIVE REC). En perform : sur les tracks des pads
        du groupe SOLO. PB seulement SHIFT tenu, au centre au relâché de SHIFT.
        PATTERN tenu en ARPG : réglages de l'arpège, rien n'est envoyé."""
        if self.transit:  # 35.B : la case d'effet de la scène, rien vers la DT2
            self._remote += transit.effect(index, delta)
            self.last_control = f"TRKZ FX {index}"
            return []
        if self.arp_menu:
            self._arp_turn(index, delta, now)
            return []
        if self.seq_menu:
            self._seq_turn(index, delta, now)
            return []
        if (part := self.synth_part) is not None:  # 34.C : la page affichée par l'app
            return [(now, m) for m in self._synth_turn(index, delta, part, now)]
        if self.grid_app:  # 40.H : page TRIG, SETUP ou zone du synthé, réglée par l'app
            turns = self._synth_turn(index, delta, self.grid_part or 0, now)
            self.last_control = f"SEQ {self.grid_label} ENC {index}"
            return [(now, m) for m in turns]
        if self.grid_mode and self._grid_down:
            self._grid_lock(index, delta, now)
            return []
        if self.faders.page[index - 1][1] == PITCH_BEND and "SHIFT" not in self._held_buttons:
            self.last_control = "PB: hold SHIFT"
            return []
        if self._latched:
            return self._perform_turn(index, delta, now)
        self.last_touch = (index, now)
        name, param = self.faders.page[index - 1]
        track = self.faders.target(self.track, param)  # paramètre global : FX CONTROL CH
        before = self.faders.value(track, param)
        sent = self.faders.turn(track, index, delta, now)
        if sent is None:
            return []
        value = sent[1]
        self._keep_for_shift(track, param, before)
        who = "FX" if param in self.faders.fixed else f"T{track:02d}"
        self.last_control = f"{who} {name} {value}"
        if param == PITCH_BEND:
            self._bent.add(track)
        self._loop_param(("enc", index), f"{name} {who}", track, param, value, now)
        return self._journal_out([(now, self._param_out(track - 1, param, value))], "mk2")

    # --- arpégiateur : mode ARPG (slice 11) -------------------------------------

    def _pattern_pressed(self, now: int) -> None:
        """PATTERN : entre en ARPG ; SHIFT + PATTERN : en ASEQ (36.A). Tenu, il ouvre la
        config du mode. Déjà en ASEQ, sans SHIFT : la config tant qu'il est tenu, et ARPG
        au relâché s'il a été bref et n'a rien réglé."""
        if "SHIFT" in self._held_buttons:
            self._pattern_down = (now, True)
            if self.mode != "ASEQ":
                self._enter("ASEQ")
            return
        self._pattern_down = (now, self.mode != "ASEQ")
        if not self.arp_mode:
            self._enter("ARPG")

    def _pattern_released(self, now: int) -> None:
        down, self._pattern_down = self._pattern_down, None
        brief = down is not None and not down[1] and now - down[0] < ARP_TAP_NS
        if self.mode == "ASEQ" and brief:  # ARPG reprend les notes de la séquence
            self._enter("ARPG")
        self.leds_dirty = True

    def _pattern_used(self) -> None:
        """Un réglage fait PATTERN tenu : le relâché ne sortira pas du mode."""
        if self._pattern_down is not None:
            self._pattern_down = (self._pattern_down[0], True)

    def _leave_arp(self) -> None:
        """L'arpège et son maintien s'arrêtent (les note off sont déjà planifiés)."""
        self.arp = self.arp_hold = self.aseq = False
        self._seq_down.clear()
        self._arp_residue.clear()
        self._arp_clear()

    def _arp_clear(self) -> None:
        self._arp_notes.clear()
        self._arp_pos = None
        self._arp_step = 0
        self._arp_degree = None
        self._arp_tones = []
        self.leds_dirty = True

    def _pads_of(self, note: int) -> frozenset[int]:
        """Pads du clavier qui portent `note` (accord, progression, mélodie d'ASEQ : la note
        jouée n'est pas toujours celle du pad tenu). Hors des 16 pads : ceux de la même
        note à une autre octave."""
        notes = {pad: pad_note(self.layout, pad) for pad in range(1, N_PADS + 1)}
        exact = frozenset(pad for pad, n in notes.items() if n == note)
        return exact or frozenset(pad for pad, n in notes.items() if n % 12 == note % 12)

    def _arp_erase(self) -> None:
        """ERASE bref en ARPG ou ASEQ, des notes dans l'arpège : elles en sortent, pads tenus
        compris ; le maintien, la config, la séquence et la boucle de gestes restent. Les
        note off sont déjà planifiés ; une note longue d'ASEQ s'éteint au tick suivant."""
        self._arp_clear()
        self._note("ARP CLEAR")

    def _set_hold(self, hold: bool) -> None:
        """NOTE REPEAT en ARPG : maintien. Coupé, seules les notes des pads tenus restent."""
        self.arp_hold = hold
        if not self.arp_hold:
            for pad in [p for p in self._arp_notes if p not in self._pressure]:
                del self._arp_notes[pad]
            if not self._arp_notes:
                self._arp_clear()

    def _set_division(self, division: str) -> None:
        self.division = division
        if self._arp_pos is not None:  # arpège en cours : recalé sur la nouvelle grille
            div = DIVISION_TICKS[division]
            self._arp_pos = math.ceil(self._arp_pos / div) * div

    def _arp_turn(self, index: int, delta: int, now: int) -> None:
        """Encodeurs 1-8, PATTERN tenu en ARPG : ordre, octaves, gate, motif, preset, accord,
        progression, durée d'un accord.
        Course propre à la page (`arp.raw_per_choice`, `arp.raw_per_gate_step`) : au pas
        d'un CC, le moindre mouvement sautait plusieurs valeurs (essai du 2026-11-11)."""
        self._pattern_used()
        gate = index == 3 and not self.aseq
        per = self.cfg.arp.raw_per_gate_step if gate else self.cfg.arp.raw_per_choice
        acc = self._arp_residue.get(index, 0) + delta
        steps = int(acc / per)  # vers zéro, dans les deux sens
        self._arp_residue[index] = acc - steps * per
        if steps == 0:
            return
        self.last_touch = (index, now)
        before = self._loop_settings()
        if self.aseq and index == 3:  # KEY, au plus près de la tonalité de la bank
            key = self.key_shift if self._key_pending is None else self._key_pending
            key = max(KEY_MIN, min(KEY_MAX, key + steps))
            self._key_pending = None if key == self.key_shift else key
        elif self.aseq and index == 4 and "SHIFT" not in self._held_buttons:  # SCAL
            group = self.group if self._group_pending is None else self._group_pending
            group = max(KEYBOARD_GROUP + 1, min(len(self.cfg.layouts) - 1, group + steps))
            self._group_pending = None if group == self.group else group
        elif index == 1:
            i = max(0, min(len(ORDERS) - 1, ORDERS.index(self.arp_order) + steps))
            self.arp_order = ORDERS[i]
        elif index == 2:
            self.arp_octaves = max(1, min(MAX_OCTAVES, self.arp_octaves + steps))
        elif index == 3:
            self.arp_gate = max(GATE_MIN, min(GATE_MAX, self.arp_gate + GATE_STEP * steps))
        elif index == 4:
            names = self.cfg.arp.motif_names
            self.arp_motif = names[max(0, min(len(names) - 1, names.index(self.arp_motif) + steps))]
            motif = self.arp_steps
            if self.aseq and motif is not None:  # SHIFT tenu : le motif copié dans le rythme
                self.seq.take_motif(motif)
        elif index == 6:
            i = max(0, min(len(CHORDS) - 1, CHORDS.index(self.arp_chord) + steps))
            self.arp_chord = CHORDS[i]
        elif index == 7:
            names = self.cfg.arp.progression_names
            i = max(0, min(len(names) - 1, names.index(self.arp_progression) + steps))
            self.arp_progression = names[i]
        elif index == 8:
            self.arp_bars = BARS[max(0, min(len(BARS) - 1, BARS.index(self.arp_bars) + steps))]
        else:  # renversement (les presets se rappellent aux pads)
            i = INVERSIONS.index(self.arp_inversion) + steps
            self.arp_inversion = INVERSIONS[max(0, min(len(INVERSIONS) - 1, i))]
        self.leds_dirty = True  # le pad du preset courant s'éteint dès qu'un réglage s'en écarte
        name, value = self.arp_view()[index - 1]
        self.last_control = f"ARP {name} {value}"
        self._loop_changed(("arp", index), f"ARP {name}", before, now)
        if self._bar_pending and not self._seq_live:
            self._seq_bar()  # rien ne joue : tonalité et gamme tout de suite

    def _arp_add(self, pad: int, channel: int, note: int, vel: int, ticks: float) -> None:
        """Frappe en ARPG : la note entre dans l'arpège. En maintien, une frappe alors
        qu'aucun pad de l'arpège n'est tenu remplace les notes ; sinon elle s'ajoute."""
        if self.arp_hold and not any(p in self._pressure for p in self._arp_notes if p != pad):
            self._arp_notes.clear()
            self._arp_step = 0
        self._arp_notes.pop(pad, None)
        self._arp_notes[pad] = _ArpNote(channel, note, vel, vel)
        if self._arp_pos is None:
            self._arp_pos, _ = nearest(ticks, DIVISION_TICKS[self.division])
            self._arp_step = 0
        self.leds_dirty = True

    def _arp_tick(self, now: int, horizon: int, div: float) -> list[Timed]:
        """Notes de l'arpège à venir avant `horizon` : une par division, vélocité de la
        pression courante du pad (la dernière jouée s'il est relâché, en maintien).

        Motif (slice 12) : le pas est la position sur la grille de la division, modulo la
        longueur du motif (16 pas : calé sur la mesure en 1/16 ; moins : il tourne contre elle).
        Silence et liée ne consomment pas de note ; un pas
        `x` est atténué (`arp.unaccented`) ; les liées qui suivent allongent la note."""
        out: list[Timed] = []
        steps = None if self.aseq else self.arp_steps  # ASEQ : le rythme remplace le motif
        try:
            while self._arp_notes and self._arp_pos is not None:
                # accident de la page TIME (30.I) : sa grille part de son pas 1
                fx = self._accident(self._arp_pos) if self.aseq else None
                grid = DIVISION_TICKS[fx.division] if fx is not None and fx.division else div
                base = fx.origin if fx is not None else 0.0
                rank = (self._arp_pos - base) / grid
                if self.aseq and abs(rank - round(rank)) > 1e-6:
                    # réglage changé en cours d'accident : le pas suivant de la grille du moment
                    self._arp_pos = base + math.ceil(rank) * grid
                    continue
                step_n = round(rank)  # pas de la division, depuis le départ ou l'accident
                if self.aseq:  # groove : `_time_of` déplace tout le pas
                    self._groove = timing.feel(
                        self.seq.time, self._arp_pos, round(self._arp_pos / grid)
                    )
                t = self._time_of(self._arp_pos)
                if t is None or t >= horizon:
                    break
                if self._bar_pending and self._arp_pos % TICKS_PER_BAR < 0.01:
                    self._groove = (0.0, 1.0)
                    self._seq_bar()  # premier temps de la mesure : ce qui attendait prend effet
                    div = DIVISION_TICKS[self.division]
                    continue
                if fx != self.fx:  # l'accident commence ou finit : B ne relit pas l'autre grille
                    self.fx = fx
                    self._vox_hist.clear()
                    self.leds_dirty = True
                pos, live = self._arp_pos, self.seq
                if fx is not None:
                    self.seq = live.during(fx)  # le temps du pas : les deux voix le suivent
                try:
                    out += self._arp_play(step_n, t, now, grid, steps)
                    if self.vox_on:
                        out += self._vox_step(step_n, pos, now, grid)
                finally:
                    self.seq = live
        finally:
            self._groove = (0.0, 1.0)
        if not (self.aseq and self._arp_notes and self._arp_pos is not None and self.running):
            out += self._seq_tail_end(now)  # mode quitté, notes vidées, transport arrêté
            out += self._vox_tail_end(now)
            self.fx = None
        elif not self.vox_on:
            out += self._vox_tail_end(now)  # `TRK` revenu à `OFF`
        return out

    def _accident(self, position: float) -> Accident | None:
        """L'accident de la page TIME qui couvre `position`, pour la ligne en cours."""
        seq = self.seq
        bar = position / TICKS_PER_BAR
        return timing.accident_at(seq.time, bar, seq.length, seq.pulses, self.division)

    def _arp_play(
        self, step_n: int, t: int, now: int, div: float, steps: str | None
    ) -> list[Timed]:
        """Le pas `step_n` de l'arpège ou de la ligne d'ASEQ : ses notes, et la position de
        lecture avancée d'un pas."""
        out: list[Timed] = []
        assert self._arp_pos is not None
        if self.aseq:
            if step_n % self.seq.length != self._seq_cursor:
                self._seq_cursor = step_n % self.seq.length
                self.leds_dirty = True
            out += self._seq_tail_end(now, self._arp_pos)  # note longue arrivée à son terme
            if not self.seq.plays(step_n):  # silence : la source n'avance pas
                self._arp_pos += div
                return out
            out += self._seq_tail_end(now)  # un pas allumé coupe la note longue, joué ou non
            odds = self.seq.chance(step_n)
            if not self.seq.due(step_n) or (odds < 100 and self._rng.random() * 100 >= odds):
                self._arp_pos += div  # condition ou tirage perdu : comme un silence
                return out
            wander = 0  # hasard RND : jamais sur le pas 1, rien n'est écrit
            if self.seq.rnd and step_n % self.seq.length:
                share, cfg = self.seq.rnd / 100, self.cfg.arp.seq
                if self._rng.random() < share * cfg.rnd_rests / 100:
                    self._arp_pos += div
                    return out
                if self._rng.random() < share:
                    wander = self._rng.choice((-1, 1)) * self._rng.randint(1, cfg.rnd_shift)
        kind, ties = None, 0
        if self.aseq:
            kind = self.seq.kind(step_n)
        if steps is not None:
            index = round(self._arp_pos / div) % len(steps)
            kind = steps[index]
            # silence, liée, ou pas `?` perdu au tirage : la note attend le prochain pas joué
            if kind in (REST, TIE) or (kind == CHANCE and self._rng.random() >= CHANCE_ODDS):
                self._arp_pos += div
                return out
            ties = ties_after(steps, index)
        held = [(p, n.note) for p, n in self._arp_notes.items()]
        anchors = dict(held)  # notes des pads avant progression : repère de `INV FIX`
        lay = self.layout
        scale = {(lay.base + i) % 12 for i in lay.intervals}
        degrees = self.cfg.arp.progressions.get(self.arp_progression)
        if degrees is not None:  # progression : les pads tenus suivent les degrés
            rank = int((self._arp_pos + 0.01) // BARS_TICKS[self.arp_bars]) % len(degrees)
            if rank != self._arp_degree:  # nouvel accord : l'arpège repart de sa 1re note
                self._arp_degree = rank
                self._arp_step = 0
            move = degree_steps(degrees[rank])
            held = [(p, m) for p, n in held if (m := shift(n, move, scale)) in range(128)]
            if not held:  # tout est sorti de 0-127 : rien à jouer sur ce pas
                self._arp_pos += div
                return out
            self._arp_tones = arp_chord(held[0][1], self.arp_chord, scale)
        if self.arp_chord != "off" or self.arp_inversion != "off":
            # un pad = un accord, pris dans la gamme du clavier, renversé ou non
            held = spread(held, self.arp_chord, scale, self.arp_inversion, anchors)
        seq = arp_sequence(held, self.arp_order, self.arp_octaves)
        if self.arp_order == "random":
            pad, note = seq[self._rng.randrange(len(seq))]
        else:
            pad, note = seq[self._arp_step % len(seq)]
        origin, moved = note, 0
        if self.aseq:  # la mélodie déplace la note de la source, en degrés de la gamme
            moved = self.seq.degrees(step_n) + wander
            note = place(note, moved, scale)
        entry = self._arp_notes[pad]
        if pad in self._pressure and pad not in self._attacks:
            # la pression monte la vélocité au-dessus de la frappe, jamais en dessous : un
            # doigt qui se relâche après l'attaque ne fait plus tomber les notes
            pressed = velocity(self.cfg.velocity, self._pressure[pad])
            entry.velocity = max(entry.strike, pressed)
        vel = entry.velocity
        if kind is not None and not accented(kind):  # pas ordinaire : atténué
            vel = max(1, round(vel * self.cfg.arp.unaccented / 100))
        if self._groove[1] != 1.0:  # groove de la page TIME : vélocité du quart de temps
            vel = max(1, min(127, round(vel * self._groove[1])))
        count = hits(kind) if kind is not None else 1  # ratchet : la note rejouée dans le pas
        part = div / count
        gate, long = self.arp_gate, 1
        if self.aseq:  # durée du pas : `=` (GATE), % de pas par coup, ou pas entiers
            slot = step_n % self.seq.length
            gate = self.seq.dur_pct(slot) or gate
            long = self.seq.dur_steps(slot)
        channel = entry.channel
        if self.vox_on:  # seconde voix : A sur sa track fixée, son coup gardé pour B
            silent = self.vox.rhy == voice.CALL and voice.call_turn(self.seq, step_n)
            track = self._vox_tracks()[0]
            channel, lifted = track - 1, place(note, self._vox_lift(track), scale)
            self._vox_src = (origin, entry.velocity)
            self._vox_hist[step_n] = _VoxHit(
                origin, moved, note, None if silent else lifted, vel, kind or NOTE, gate, long
            )
            self._vox_hist.pop(step_n - SEQ_STEPS - 1, None)
            if silent:  # `CALL`, tour de B : A se tait, la source avance quand même
                self.last_played = (self._real(pad), note, vel)
                self._arp_pos += div
                self._arp_step += 1
                return out
            note = lifted
        first = max(self._time_of(self._arp_pos) or t, now)
        end = self._time_of(self._arp_pos + div * gate / 100) or first
        self._arp_flash = (self._pads_of(note), first, max(end, first + ARP_FLASH_MIN_NS))
        for h in range(count):
            start = self._arp_pos + part * h
            tied = div * ties if h == count - 1 else 0  # les liées prolongent le dernier coup
            on = max(self._time_of(start) or t, now)
            if long > 1 and h == count - 1:  # durée en pas : seul le dernier coup est tenu
                out.append((on, NoteOn(channel, note, vel)))
                self._seq_tail = (channel, note, self._arp_pos + long * div)
                self._j("note", track=channel + 1, note=note, vel=vel, src="arp")
                continue
            off = self._time_of(start + tied + part * gate / 100) or on
            nxt = self._time_of(start + tied + part)
            if nxt is not None:  # gate 100 % : coupée juste avant le coup suivant
                off = min(off, nxt - NOTE_OFF_MIN_NS)
            out.append((on, NoteOn(channel, note, vel)))
            out.append((max(off, on + NOTE_OFF_MIN_NS), NoteOff(channel, note)))
            self._j("note", track=channel + 1, note=note, vel=vel, src="arp")
        self.last_played = (self._real(pad), note, vel)
        self._arp_pos += div
        self._arp_step += 1
        return out

    # --- seconde voix (slice 30.G, SEQUENCEUR.md « Seconde voix ») ------------------

    def _vox_tracks(self) -> tuple[int, int]:
        """(track de la ligne, track de la réponse). SHIFT + NAVIGATE les échange."""
        assert self.vox_track is not None
        pair = (self.vox_lead, self.vox_track)
        return (pair[1], pair[0]) if self._vox_swapped else pair

    def _vox_lift(self, track: int) -> int:
        """Registre d'une track : `INT` reste attaché à celle que `TRK` a choisie."""
        return self.vox.interval if track == self.vox_track else 0

    def _vox_tail_end(self, now: int, position: float | None = None) -> list[Timed]:
        """Note off de la note longue de B. Avec `position` : si elle y est à son terme."""
        tail = self._vox_tail
        if tail is None or (position is not None and tail[2] > position + 0.01):
            return []
        self._vox_tail = None
        end = self._arp_pos if position is None else tail[2]
        t = self._time_of(end) if end is not None and self.running else None
        return [(now if t is None else max(now, t - NOTE_OFF_MIN_NS), NoteOff(tail[0], tail[1]))]

    def _vox_cut(self) -> None:
        """Track ou rôle changé : les notes longues des deux voix sont coupées sur leur
        ancienne track, au prochain tick."""
        for tail in (self._seq_tail, self._vox_tail):
            if tail is not None:
                self._pending.append((0, NoteOff(tail[0], tail[1])))
        self._seq_tail = self._vox_tail = None

    def _vox_step(self, step_n: int, pos: float, now: int, div: float) -> list[Timed]:
        """Le coup de la voix B au pas `step_n`, une fois celui de A joué."""
        vox, seq = self.vox, self.seq
        out = self._vox_tail_end(now, pos)
        heard = self._vox_hist.get(step_n)
        last = self._vox_last
        if heard is not None and heard.heard is not None:
            self._vox_last = heard.note
        m = voice.source(seq, vox, step_n)
        if m is None:
            return out
        unit = div
        if vox.rhy in voice.PLAYED:  # ce que A a vraiment joué au pas `m`
            hit = self._vox_hist.get(m)
            if hit is None:
                return out
            origin, moved, vel = hit.source, hit.degrees, hit.velocity
            kind, gate, long = hit.kind, hit.gate, hit.long
        else:  # la ligne écrite, sur la dernière note de la source
            if self._vox_src is None:
                return out
            origin, vel = self._vox_src
            moved, kind, gate, long = seq.degrees(m), NOTE, self.arp_gate, 1
            if vox.rhy == voice.HALF:  # augmentation : sans accumulation, durées doublées
                slot, unit = m % seq.length, 2 * div
                moved -= seq.accumulated(m)
                kind, long = seq.kind(m), seq.dur_steps(slot)
                gate = seq.dur_pct(slot) or gate
            if not accented(kind):
                vel = max(1, round(vel * self.cfg.arp.unaccented / 100))
        lay = self.layout
        scale = {(lay.base + i) % 12 for i in lay.intervals}
        track = self._vox_tracks()[1]
        lift = self._vox_lift(track)
        if vox.mel == voice.LAST:  # la note que A vient de jouer, avant ce pas
            if last is None:
                return out
            note = place(last, lift, scale)
        else:
            note = voice.pitch(origin, voice.degrees(seq, vox, m, moved), lift, scale)
        if vox.cor and heard is not None and heard.heard is not None:  # attaque commune
            note = voice.correct(heard.heard, note, pos % TICKS_PER_BAR < 0.01, scale)
        vel = max(1, round(vel * vox.vel / 100))
        channel = track - 1
        out += self._vox_tail_end(now)  # un nouveau coup de B coupe sa note longue
        count = hits(kind)
        part = unit / count
        for h in range(count):
            start = pos + part * h
            on = max(self._time_of(start) or now, now)
            self._j("note", track=track, note=note, vel=vel, src="vox")
            out.append((on, NoteOn(channel, note, vel)))
            if long > 1 and h == count - 1:  # durée en pas : tenue jusqu'à son terme
                self._vox_tail = (channel, note, pos + long * unit)
                continue
            off = self._time_of(start + part * gate / 100) or on
            nxt = self._time_of(start + part)
            if nxt is not None:
                off = min(off, nxt - NOTE_OFF_MIN_NS)
            out.append((max(off, on + NOTE_OFF_MIN_NS), NoteOff(channel, note)))
        return out

    def _vox_choices(self, other: int | None, off: bool) -> list[int | None]:
        """Tracks offertes à une voix : 1 à 15, sans celle de l'autre voix ; la 16 est
        l'AUTO CHANNEL. Le synthé se joue par les tracks MIDI 13 et 14 de la DT2 (34.A)."""
        tracks: list[int | None] = [None] if off else []
        tracks += [t for t in range(1, 16) if t != other]
        return tracks

    def _vox_turn_track(self, steps: int) -> str:
        """`TRK` : track de B, `OFF` compris ; SHIFT tenu : track de A."""
        lead = "SHIFT" in self._held_buttons
        if lead and self.vox_track is None:
            return "TRKA: TRK first"
        if lead:
            choices = self._vox_choices(self.vox_track, off=False)
            rank = choices.index(self.vox_lead) if self.vox_lead in choices else 0
            self._vox_cut()
            self.vox_lead = choices[max(0, min(len(choices) - 1, rank + steps))] or self.vox_lead
            return f"VOX TRKA {track_label(self.vox_lead)}"
        if self.vox_track is None:  # B entre : A reste sur la track choisie, si elle peut
            self._vox_swapped = False
            self._vox_hist.clear()
            self.vox_lead = self.track if self.track != self.cfg.midi.auto_channel else 13
        choices = self._vox_choices(self.vox_lead, off=True)
        rank = choices.index(self.vox_track) if self.vox_track in choices else 0
        self._vox_cut()
        self.vox_track = choices[max(0, min(len(choices) - 1, rank + steps))]
        return f"VOX TRK {'OFF' if self.vox_track is None else track_label(self.vox_track)}"

    def _vox_turn(self, index: int, steps: int, now: int) -> None:
        """Encodeurs de la page VOX, aucun pad tenu."""
        vox = self.vox
        if index == 1:
            self.last_control = self._vox_turn_track(steps)
        elif index == 2:
            self.last_control = f"VOX RHY {vox.turn_rhy(steps)}"
        elif index == 3:
            self.last_control = f"VOX DLY {vox.turn_dly(steps)}"
        elif index == 4:
            self.last_control = f"VOX MEL {vox.turn_mel(steps)}"
        elif index == 5:
            self.last_control = f"VOX INT {vox.turn_interval(steps):+d}"
        elif index == 6:
            vox.turn_hits(steps)
            self.last_control = f"VOX HITS {vox.hits_label}"
        elif index == 7:
            self.last_control = f"VOX COR {'ON' if vox.turn_cor(steps) else 'OFF'}"
        elif index == 8:
            self.last_control = f"VOX VEL {vox.turn_vel(steps)}%"
        else:
            return
        self.last_touch = (index, now)
        self.leds_dirty = True

    def _time_turn(self, index: int, steps: int, now: int) -> None:
        """Encodeurs de la page TIME (30.I), aucun pad tenu."""
        time = self.seq.time
        if index == 1:
            self.swing = clamp_swing(self.swing + steps)
            shown = f"SWNG {self.swing}%"
        elif index == 2:
            shown = f"GRV {time.turn_grv(steps)}"
        elif index == 3:
            shown = f"AMT {time.turn_amt(steps)}%"
        elif index == 4:
            shown = f"SRC {time.turn_src(steps)}"
        elif index == 5:
            shown = f"HOLD {time.turn_hold(steps)}B"
        elif index == 6:
            shown = f"EVRY {time.turn_evry(steps)}B"
        elif index == 7:
            shown = f"DEST {time.turn_dest(steps)}"
        elif index == 8:
            shown = f"DPTH {time.turn_dpth(steps)}%"
        else:
            return
        self.last_control = f"TIME {shown}"
        self.last_touch = (index, now)
        self.leds_dirty = True

    def _time_toggle(self) -> None:
        """SWING, appui bref en ASEQ : ouvre la page TIME, ou revient à la page SEQ."""
        self.time_page = not self.time_page
        self.seq_page, self.vox_page = not self.time_page, False
        self.last_control = f"page {'TIME' if self.time_page else 'SEQ'}"
        self.leds_dirty = True

    def _vox_swap(self) -> None:
        """SHIFT + flèche sous BROWSE, en ASEQ (36.A) : la ligne passe sur la track de B
        et la réponse sur celle de A, au premier temps de la mesure suivante ; tout de
        suite si rien ne joue."""
        self._vox_swap_pending = not self._vox_swap_pending
        self._note("SWAP" if self._vox_swap_pending else "SWAP OFF")
        if self._vox_swap_pending and not self._seq_live:
            self._seq_bar()

    def _seq_random(self, back: bool) -> None:
        """PATTERN tenu + NOTE REPEAT : `RAND`, une ligne tirée au hasard ; avec SHIFT :
        `PREV`, la ligne d'avant. À la mesure suivante ; tout de suite si rien ne joue. Un
        second appui avant la mesure remplace la ligne en attente."""
        self._pattern_used()
        if not back and self.vox_page:  # page VOX : c'est la seconde voix qui est tirée
            self.vox = voice.generate(self._rng)
            self._vox_cut()
            self._note(f"VOX RAND {self.vox.rhy} {self.vox.mel}")
            self.leds_dirty = True
            return
        if back:
            if not self._seq_history:
                self._note("PREV EMPTY")
                return
            self._seq_pending = (self._seq_history.pop(), False)
        else:
            self._seq_replace(_Line(generate(self.seq, self._rng)))
        self._note("PREV" if back else "RAND")
        if not self._seq_live:
            self._seq_swap()

    def _seq_replace(self, line: _Line) -> None:
        """`line` jouera à la mesure suivante, la ligne en cours ira à `PREV`. Elle remplace
        ce qui attendait ; un `PREV` en attente retourne d'où il vient."""
        if self._seq_pending is not None and not self._seq_pending[1]:
            self._seq_history.append(self._seq_pending[0])
        self._seq_pending = (line, True)

    def _seq_swap(self) -> None:
        if self._seq_pending is None:
            return
        new, keep = self._seq_pending
        self._seq_pending = None
        if keep:  # un rappel de banque change l'arpège : la ligne remplacée garde le sien
            arp = None if new.arp is None else self._arp_current()
            gone = _Line(self.seq, arp, self.seq_slot, self.vox.model_copy(deep=True))
            self._seq_history = [*self._seq_history, gone][-SEQ_HISTORY:]
        self.seq, self.seq_slot = new.seq, new.slot
        if new.vox is not None:
            self.vox = new.vox.model_copy(deep=True)
        if new.arp is not None:
            self._arp_apply(new.arp)
        self.leds_dirty = True

    @property
    def _seq_live(self) -> bool:
        """La ligne joue : un changement attend le premier temps de la mesure suivante."""
        return self.running and bool(self._arp_notes) and self._arp_pos is not None

    @property
    def _bar_pending(self) -> bool:
        return (
            self._seq_pending is not None
            or self._snap_back
            or self._vox_swap_pending
            or self._key_pending is not None
            or self._group_pending is not None
        )

    def _seq_bar(self) -> None:
        """Premier temps d'une mesure, ou tout de suite si rien ne joue : la ligne en
        attente (`RAND`, `PREV`, banque), puis `KEY` et `SCAL`, puis le retour de capture."""
        self._seq_swap()
        if self._vox_swap_pending:
            self._vox_swap_pending = False
            self._vox_swapped = not self._vox_swapped
            self._vox_cut()
            self.leds_dirty = True
        if self._key_pending is not None or self._group_pending is not None:
            self._harmony_apply()
        if self._snap_back and self._snap is not None:
            snap, self._snap = self._snap, None  # la capture est consommée
            self.seq, self.seq_slot = snap.seq, None
            self.vox = snap.vox
            self._vox_cut()
            self.vox_track, self.vox_lead = snap.vox_tracks
            self._arp_apply(snap.arp)
            self.key_shift, self.group = snap.key, snap.group
            if not fits(self.layout):
                self.octave = 0
            if self.running:  # arrêté, l'arpège ne tient aucune note
                self._arp_notes = snap.notes
                if not self._arp_notes:
                    self._arp_clear()
        self._snap_back = False
        self.leds_dirty = True

    def _harmony_apply(self) -> None:
        """`KEY` et `SCAL` en attente deviennent la tonalité et la gamme jouées (clavier
        compris) ; les notes tenues gardent leur degré et suivent."""
        old = self.layout
        if self._key_pending is not None:
            self.key_shift = self._key_pending
        if self._group_pending is not None:
            self.group = self._group_pending
        self._key_pending = self._group_pending = None
        if not fits(self.layout):
            self.octave = 0
        new = self.layout
        for entry in self._arp_notes.values():
            entry.note = follow(entry.note, old, new)
        self.leds_dirty = True

    def _harmony_reset(self) -> None:
        """PATTERN tenu + ERASE : tonalité et gamme reviennent à celles de la bank, à la
        mesure suivante. Sans banque : la tonalité seule."""
        self._pattern_used()
        bank = self._bank_group
        self._key_pending = 0 if self.key_shift else None
        self._group_pending = bank if bank is not None and bank != self.group else None
        self._note("KEY SCAL BANK")
        if not self._seq_live:
            self._seq_bar()

    def _seq_bank_pad(self, pad: int) -> None:
        """PATTERN tenu en ASEQ : pad n = rappel de la séquence n, à la mesure suivante ;
        SHIFT + pad n = la séquence en cours y est écrite, sans confirmation (30.D)."""
        self._pattern_used()
        if "SHIFT" in self._held_buttons:
            kept = self.seq.model_copy(deep=True, update={"rnd": 0})
            self.seq_user[pad] = SeqSlot(
                seq=kept, arp=self._arp_current(), vox=self.vox.model_copy(deep=True)
            )
            self.seq_slot = pad
            self.seq_bank_dirty = True
            self._note(f"SEQ {pad:02d} SAVED")
            return
        slot = self.seq_user.get(pad)
        if slot is None:
            self._note(f"SEQ {pad:02d} EMPTY")
            return
        self._seq_replace(_Line(slot.seq.model_copy(deep=True), slot.arp, pad, slot.vox))
        self._note(f"SEQ {pad:02d}")
        if not self._seq_live:
            self._seq_swap()

    @property
    def seq_slot_shown(self) -> int | None:
        """Le dernier emplacement rappelé ou sauvé, si la séquence est restée intacte."""
        slot = self.seq_user.get(self.seq_slot or 0)
        if slot is None or slot.arp != self._arp_current():
            return None
        if slot.vox is not None and slot.vox != self.vox:
            return None
        return self.seq_slot if slot.seq == self.seq.model_copy(update={"rnd": 0}) else None

    def _snap_toggle(self) -> None:
        """DUPLICATE bref : garde l'état ; à nouveau : le rend à la mesure suivante."""
        if self._snap is None:
            notes = {pad: replace(entry) for pad, entry in self._arp_notes.items()}
            seq, arp = self.seq.model_copy(deep=True), self._arp_current()
            self._snap = _Snap(
                *(seq, notes, arp, self.key_shift, self.group),
                self.vox.model_copy(deep=True),
                (self.vox_track, self.vox_lead),
            )
            self._note("SNAP")
            return
        self._snap_back = True
        self._note("RECALL")
        if not self._seq_live:
            self._seq_bar()

    def _seq_tail_end(self, now: int, position: float | None = None) -> list[Timed]:
        """Note off de la note longue d'ASEQ, juste avant la position de lecture. Avec
        `position` : seulement si la note y est arrivée à son terme."""
        tail = self._seq_tail
        if tail is None or (position is not None and tail[2] > position + 0.01):
            return []
        self._seq_tail = None
        end = self._arp_pos if position is None else tail[2]
        t = self._time_of(end) if end is not None and self.running else None
        off = now if t is None else max(now, t - NOTE_OFF_MIN_NS)
        return [(off, NoteOff(tail[0], tail[1]))]

    # --- séquenceur : mode ASEQ (slice 30.A, SEQUENCEUR.md) ----------------------------

    def _seq_pad(self, pad: int, ev: PadEvent, now: int) -> list[Timed]:
        """Pad en ASEQ : un pas. Appui bref, sans encodeur tourné : allumé ou éteint, au
        relâché. Tenu, ou encodeur tourné : le pas se règle, son état ne change pas."""
        if ev.pressed:
            step = pad_step(pad)
            if self.vox_page and not self.arp_menu:
                step = self._held_step(pad)  # ERASE, DUPLICATE et encodeurs : le pas de A lié
            if self.arp_menu:  # PATTERN tenu : la banque de séquences, les pas ne s'éditent plus
                self._consumed.add(pad)
                if not self._bounce(pad, now):
                    self._seq_bank_pad(pad)
            elif "ERASE" in self._held_buttons:  # ERASE tenu + pad : le pas revient à `x`
                self._consumed.add(pad)
                self._seq_erase_used = True
                self.seq.reset_step(step)
                self.last_control = f"STEP {step + 1} CLEAR"
            elif "DUPLICATE" in self._held_buttons:  # le premier pad est la source
                self._consumed.add(pad)
                if self._seq_copy is None:
                    self._seq_copy = step
                    self.last_control = f"COPY STEP {step + 1}"
                elif step != self._seq_copy:
                    self.seq.copy_step(self._seq_copy, step)
                    self.last_control = f"COPY {self._seq_copy + 1} > {step + 1}"
            elif pad not in self._seq_down:
                self._seq_down[pad] = (now, False)
            self.leds_dirty = True
            return []
        down = self._seq_down.pop(pad, None)
        if down is not None and not down[1] and now - down[0] < SEQ_TAP_NS:
            step = pad_step(pad)
            if self.vox_page:  # page VOX : le coup de B à cette position, coupé ou rendu
                if step < self.seq.length and voice.shows(self.seq, self.vox, step, cut=True):
                    self.vox.cuts[step] = not self.vox.cuts[step]
                    self.last_control = f"VOX {step + 1} {'CUT' if self.vox.cuts[step] else 'ON'}"
                self.leds_dirty = True
                return []
            state = "ON" if self.seq.toggle(step) else "OFF"
            self.last_control = f"STEP {step + 1} {state}"
        self.leds_dirty = True
        return []

    def _seq_turn(self, index: int, delta: int, now: int) -> None:
        """Encodeurs de la page SEQ. Aucun pad tenu : la séquence (1 LEN, 2 PLS, 3 ROT,
        4 OLEN, 5 RND, 6 GATE, 7 TRS, 8 AMP). Pad tenu : ce pas (1 OFS, 2 TYP, 3 DUR, 4 ACC,
        5 MAX, 6 MOD, 7 PRB, 8 CND), le même nombre de crans sur chacun."""
        held = sorted(self._seq_down)
        for pad in held:  # le relâché ne basculera pas le pas
            self._seq_down[pad] = (self._seq_down[pad][0], True)
        gate = index == 6 and not held
        per = self.cfg.arp.raw_per_gate_step if gate else self.cfg.arp.raw_per_choice
        acc = self._seq_residue.get((index, bool(held)), 0) + delta
        steps = int(acc / per)  # vers zéro, dans les deux sens
        self._seq_residue[(index, bool(held))] = acc - steps * per
        if steps == 0:
            return
        seq = self.seq
        if self.vox_page and not held:
            self._vox_turn(index, steps, now)
            return
        if self.time_page and not held:
            self._time_turn(index, steps, now)
            return
        if held:
            if not 1 <= index <= 8:
                return
            for pad in held:
                step = self._held_step(pad)
                if index == 1:
                    shown = f"OFS{seq.slot(step) + 1} {seq.turn_ofs(step, steps):+d}"
                elif index == 2:
                    shown = f"TYP {seq.turn_typ(step, steps)}"
                elif index == 3:
                    shown = f"DUR {seq.turn_dur(step, steps)}"
                elif index == 4:
                    shown = f"ACC {seq.turn_acc(step, steps):+d}"
                elif index == 5:
                    shown = f"MAX {seq.turn_acc_max(step, steps)}"
                elif index == 6:
                    shown = f"MOD {seq.turn_acc_mod(step, steps)}"
                elif index == 7:
                    shown = f"PRB {seq.turn_prb(step, steps)}%"
                else:
                    shown = f"CND {seq.turn_cnd(step, steps)}"
                self.last_control = f"STEP {step + 1} {shown}"
        elif index == 1:
            self.last_control = f"SEQ LEN {seq.turn_length(steps)}"
        elif index == 2:
            self.last_control = f"SEQ PLS {seq.turn_pulses(steps)}"
        elif index == 3:
            self.last_control = f"SEQ ROT {seq.turn_rot(steps)}"
        elif index == 5:
            self.last_control = f"SEQ RND {seq.turn_rnd(steps)}%"
        elif index == 4:
            olen = seq.turn_olen(steps)
            self.last_control = f"SEQ OLEN {'=' if olen == OLEN_SAME else olen}"
        elif index == 6:
            self.arp_gate = max(GATE_MIN, min(GATE_MAX, self.arp_gate + GATE_STEP * steps))
            self.last_control = f"SEQ GATE {self.arp_gate}%"
        elif index == 7:
            self.last_control = f"SEQ TRS {seq.turn_trs(steps):+d}"
        elif index == 8:
            self.last_control = f"SEQ AMP {seq.turn_amp(steps)}%"
        else:
            return
        self.last_touch = (index, now)
        self.leds_dirty = True

    # --- boucle de gestes : REC (slice 22) -----------------------------------------

    @property
    def loop_armed(self) -> bool:
        """REC appuyé, la boucle attend le premier temps de la mesure suivante."""
        return self.loop_state == "rec" and (self._loop_pos is None or self._loop_pos < 0)

    @property
    def loop_tag(self) -> str | None:
        """Étiquette de l'écran droit à la place du mode : ARM, REC, LOOP ou OFF."""
        if self.grid_mode and self.grid_rec:  # 43.A : enregistrement dans la séquence
            return "REC SEQ"
        if self.loop is None:
            return None
        if self.loop_state == "off":
            return "OFF"
        if self.loop_state == "rec":
            return "ARM" if self.loop_armed else "REC"
        return "LOOP" if self.running else None

    @property
    def loop_blink(self) -> bool:
        """Seconde moitié du temps, boucle armée ou en lecture : l'étiquette de l'écran
        s'éclipse (ARM et LOOP clignotent au temps, REC et OFF restent fixes)."""
        st = self.phrase_state
        blinks = self.screen_tag in ("ARM", "LOOP") and self.screen_tag == self.loop_tag
        return blinks and st is not None and not st.half_beat_on

    @property
    def screen_tag(self) -> str:
        """Étiquette de l'écran droit : MUTE ou SELECT tenu, sinon la boucle, sinon le mode."""
        name, tag = self.mode_name, self.loop_tag
        return name if tag is None or name in MODIFIERS else tag

    @property
    def loop_bar(self) -> tuple[int, int] | None:
        """(mesure en cours dans la boucle, longueur), None hors lecture."""
        if self.loop is None or self._loop_pos is None or self._loop_pos < 0:
            return None
        return int(self._loop_pos % self.loop.ticks // TICKS_PER_BAR) + 1, self.loop.bars

    def _real(self, pad: int) -> int:
        """Pad d'origine d'un pad virtuel de la boucle (écran, LED, console)."""
        return pad if pad < LOOP_KEY else self._loop_real.get(pad, 1)

    @staticmethod
    def _loop_key(hit: int, lap: int) -> int:
        """Pad virtuel d'une frappe rejouée : un par parité de tour, pour qu'une note tenue
        jusqu'au bouclage et sa reprise au tour suivant ne se marchent pas dessus."""
        return LOOP_KEY + 2 * hit + (lap & 1)

    def _loop_at(self, now: int) -> float | None:
        """Position dans la boucle, tours compris ; négative tant qu'elle est armée."""
        ticks = self.clock.ticks_at(now)
        return None if ticks is None else ticks - self._loop_origin

    def _loop_rec(self, pos: float | None) -> Loop | None:
        """La boucle, si elle enregistre à cette position."""
        if self.loop is None or self.loop_state != "rec" or pos is None or pos < 0:
            return None
        return self.loop

    def _rec_toggle(self, now: int) -> None:
        """REC : arme une boucle (départ à la mesure suivante), puis lecture seule, puis
        overdub, et ainsi de suite. Armée et vide, un second appui l'abandonne."""
        if self.loop is None:
            ticks = self.clock.ticks_since_start
            if ticks is None:
                self._note("REC: start the DT2 first")
                return
            self.loop = Loop(self.loop_bars)
            self.loop_state = "rec"
            self._loop_origin = (ticks // TICKS_PER_BAR + 1) * TICKS_PER_BAR
            self._loop_rewind()
            self._note(f"REC armed, {self.loop_bars} bars")
        elif self.loop_state == "off":
            self._loop_mute(now)
        elif self.loop_state == "rec":
            if self.loop_armed and self.loop.empty:
                self._loop_erase()
                self._note("REC cancelled")
            else:
                self._loop_close()
                self.loop_state = "play"
                self._note("LOOP play")
        else:
            self.loop_state = "rec"
            self._note("LOOP overdub")
        self.leds_dirty = True

    def _loop_mute(self, now: int) -> None:
        """SHIFT + REC : coupe la boucle sans la vider (notes arrêtées tout de suite), ou la
        relance en lecture, de son début, au premier temps de la mesure suivante."""
        if self.loop is None:
            self._note("no loop")
            return
        if self.loop_state != "off":
            self._loop_close()
            self._loop_silence()
            if self.loop.empty:  # armée, rien de joué : rien à garder
                self._loop_erase()
                self._note("REC cancelled")
                return
            self.loop_state = "off"
            self._loop_pos = None
            self._note("LOOP off")
        else:
            ticks = self.clock.ticks_since_start
            if ticks is None:
                self._note("LOOP: start the DT2 first")
                return
            self.loop_state = "play"
            self._loop_origin = (ticks // TICKS_PER_BAR + 1) * TICKS_PER_BAR
            self._loop_rewind()
            self._note("LOOP on")
        self.leds_dirty = True

    def _loop_length(self, index: int) -> None:
        """REC tenu + bouton d'écran 1-4 : 1, 2, 4, 8 mesures, boucle vide seulement."""
        if index >= len(LOOP_BARS):
            return
        if self.loop is not None and not self.loop.empty:
            self._note("LOOP length: ERASE first")
            return
        self.loop_bars = LOOP_BARS[index]
        if self.loop is not None:
            self.loop.resize(self.loop_bars)
            self._loop_lap = int(self._loop_done // self.loop.ticks)
        self._note(f"LOOP {self.loop_bars} bars")

    def _loop_rewind(self) -> None:
        """Début de la boucle : lecture depuis zéro, réglages à leur valeur de départ."""
        self._loop_pos = None
        self._loop_lap = 0
        self._loop_done = self._loop_ahead = 0.0
        self._loop_hand.clear()
        if self.loop is not None:
            self.loop.settle()
            self._loop_restore()
            self.loop.rebuild()

    def _loop_erase(self) -> None:
        """ERASE, changement de projet : boucle et piles vidées, notes coupées."""
        if self.loop is None:
            return
        self._loop_silence()
        self.loop = None
        self.loop_state = "idle"
        self._loop_pos = None
        self._loop_open.clear()
        self._loop_turns.clear()
        self._loop_chord = None
        self._loop_hand.clear()
        self.leds_dirty = True

    def _loop_stop(self) -> None:
        """Stop de la DT2 : lecture arrêtée, notes coupées ; la boucle reste, en lecture seule."""
        if self.loop is None or self.loop_state == "off":  # coupée : elle le reste
            return
        self._loop_close()
        self._loop_silence()
        if self.loop.empty:  # armée, rien de joué
            self._loop_erase()
            return
        self.loop_state = "play"
        self._loop_pos = None
        self.leds_dirty = True

    def _loop_close(self) -> None:
        """Fin d'enregistrement : les pads encore tenus sont relâchés dans la boucle."""
        for o in self._loop_open.values():
            self._loop_end(o, self._loop_pos)
        self._loop_open.clear()
        self._loop_turns.clear()
        self._loop_chord = None

    def _loop_silence(self) -> None:
        for key in list(self._loop_real):
            self._loop_cut(key)

    def _loop_cut(self, key: int) -> None:
        """Coupe ce qu'un pad virtuel tient : sa note (au prochain tick), sa place dans
        l'arpège, même maintenu, son repeat."""
        self._pressure.pop(key, None)
        self._repeats.pop(key, None)
        if self._arp_notes.pop(key, None) is not None and not self._arp_notes:
            self._arp_clear()
        if key in self._sounding:
            channel, note, on_at = self._sounding.pop(key)
            self._pending.append((on_at + NOTE_OFF_MIN_NS, NoteOff(channel, note)))
        self._loop_real.pop(key, None)
        self.leds_dirty = True

    def _loop_undo(self, undo: bool) -> None:
        """SHIFT + pad 1 : le dernier geste enregistré sort de la boucle, ses notes tenues
        coupées ; SHIFT + pad 2 : le dernier annulé revient, rejoué à son prochain passage."""
        loop = self.loop
        if loop is None:
            return
        verb = "UNDO" if undo else "REDO"
        g = loop.undo() if undo else loop.redo()
        if g is None:
            self._note(f"nothing to {verb.lower()}")
            return
        if undo:
            for hit in g.hits:
                for lap in (0, 1):
                    self._loop_cut(self._loop_key(hit, lap))
            # geste en cours (pad tenu, encodeur en mouvement) : clos, la main joue sans lui
            self._loop_open = {p: o for p, o in self._loop_open.items() if o.gesture is not g}
            self._loop_turns.clear()
            self._loop_chord = None
        self._note(f"{verb} {g.label}")

    # enregistrement : appelé là où la main vient d'agir

    def _loop_pad_on(
        self,
        pad: int,
        mode: PadMode,
        channel: int,
        note: int,
        vel: int,
        pressure: int,
        at: float,
        grid: float,
    ) -> None:
        """Frappe gardée à `at` (ticks depuis le Start) ; `grid` : la position visée sur la
        grille de l'arpège ou du repeat. Des pads frappés sur le même pas de quantize
        forment un seul geste (un accord)."""
        pos = at - self._loop_origin
        loop = self._loop_rec(pos)
        if loop is None:
            return
        step = round(pos / GRID_TICKS.get(self.quantize, TICKS_PER_STEP))
        if self._loop_chord is not None and self._loop_chord[0] == step:
            g = self._loop_chord[1]
        else:
            g = loop.open(f"pad T{channel + 1:02d}")
            self._loop_chord = (step, g)
        hit = loop.new_hit(g)
        action = PadOn(hit, pad, mode, channel, note, vel, pressure, grid - at)
        loop.add(g, pos, action, ahead=mode == "note")
        self._loop_open[pad] = _Open(g, hit, pos, mode)

    def _loop_pressure(self, pad: int, value: int, now: int) -> None:
        o = self._loop_open.get(pad)
        pos = self._loop_at(now)
        loop = self._loop_rec(pos)
        if o is None or loop is None or pos is None:
            return
        key: Key = ("pressure", o.hit, 0)
        loop.add(o.gesture, max(pos, o.pos), PadPressure(o.hit, value), key=key, dedupe=True)

    def _loop_pad_off(self, pad: int, now: int) -> None:
        o = self._loop_open.pop(pad, None)
        if o is not None:
            self._loop_end(o, self._loop_at(now))

    def _loop_end(self, o: _Open, at: float | None) -> None:
        """Relâché d'un pad enregistré : après sa frappe, et avant le bouclage (un pad tenu
        à cheval sur la fin de la boucle y est relâché, aucune note ne reste bloquée)."""
        loop = self.loop
        if loop is None:
            return
        end = (int(o.pos // loop.ticks) + 1) * loop.ticks - LOOP_EDGE
        pos = max(o.pos, min(end, max(o.pos + 0.01, o.pos if at is None else at)))
        loop.add(o.gesture, pos, PadOff(o.hit), ahead=o.mode == "note")

    def _loop_gesture(self, loop: Loop, slot: object, label: str, key: Key, now: int) -> Gesture:
        """Geste en cours de l'encodeur `slot`, clos par `play.loop_gap_ms` sans rotation.
        Sans `slot` (retour au relâché de SHIFT) : le geste qui a bougé ce paramètre."""
        if slot is None:
            for g, _ in self._loop_turns.values():
                if key in g.masks:
                    return g
            return loop.open(label)
        current = self._loop_turns.get(slot)
        if current is not None and now - current[1] <= int(self.cfg.play.loop_gap_ms * 1e6):
            g = current[0]
        else:
            g = loop.open(label)
        self._loop_turns[slot] = (g, now)
        return g

    def _loop_param(
        self, slot: object, label: str, track: int, param: int, value: int, now: int
    ) -> None:
        """Valeur d'encodeur envoyée par la main : elle l'emporte sur la boucle jusqu'à la
        fin du tour ; en enregistrement, elle entre dans le geste de l'encodeur."""
        pos = self._loop_at(now)
        if self.loop is None or pos is None or pos < 0:
            return
        key: Key = ("cc", track, param)
        self._loop_hand[key] = int(pos // self.loop.ticks)
        loop = self._loop_rec(pos)
        if loop is None:
            return
        g = self._loop_gesture(loop, slot, label, key, now)
        loop.add(g, pos, Param(track, param, value), key=key, dedupe=True, mask=True)

    def _loop_settings(self) -> dict[str, Value]:
        """Réglages que la boucle garde : arpège, division, maintien, preset rappelé."""
        return {name: getattr(self, attr) for name, attr in LOOP_SETTINGS.items()}

    def _loop_changed(self, slot: object, label: str, before: dict[str, Value], now: int) -> None:
        """Réglages changés par la main depuis `before` : un geste (un encodeur de choix
        tourné d'une traite reste le même geste). Leur valeur d'avant le premier geste
        enregistré est gardée : chaque tour en repart."""
        pos = self._loop_at(now)
        if self.loop is None or pos is None or pos < 0:
            return
        changed = {n: v for n, v in self._loop_settings().items() if before[n] != v}
        for name in changed:
            self._loop_hand[("set", name)] = int(pos // self.loop.ticks)
        loop = self._loop_rec(pos)
        if loop is None or not changed:
            return
        if slot is None:
            g = loop.open(label)
        else:
            g = self._loop_gesture(loop, slot, label, ("set", ""), now)
        for name, value in changed.items():
            loop.base.setdefault(name, before[name])
            loop.add(g, pos, Setting(name, value), key=("set", name), dedupe=True, mask=True)

    # lecture

    def _loop_set(self, name: str, value: Value) -> None:
        if name == "division" and isinstance(value, str):
            self._set_division(value)
        elif name == "hold":
            self._set_hold(bool(value))
        else:
            setattr(self, LOOP_SETTINGS[name], value)
        self.leds_dirty = True

    def _loop_restore(self) -> None:
        """Début de tour : les réglages que la boucle change repartent de leur valeur d'avant."""
        if self.loop is None:
            return
        for name in sorted(self.loop.touched()):
            if name in self.loop.base:
                self._loop_set(name, self.loop.base[name])

    def _loop_wrap(self) -> None:
        """Bouclage : pads tenus relâchés dans la boucle, réglages de départ, nouveaux gestes
        mis en lecture."""
        loop = self.loop
        if loop is None:
            return
        start = self._loop_lap * loop.ticks
        for pad, o in list(self._loop_open.items()):
            if o.pos < start:
                del self._loop_open[pad]
                self._loop_end(o, start)
        self._loop_hand = {k: lap for k, lap in self._loop_hand.items() if lap >= self._loop_lap}
        self._loop_restore()
        if loop.dirty:
            loop.rebuild()

    def _loop_tick(self, now: int, horizon: int) -> list[Timed]:
        """Gestes de la boucle arrivés à leur position : appliqués comme ceux de la main.
        Les notes directes sont confiées à l'ordonnanceur en avance, à leur instant exact."""
        out: list[Timed] = [(max(t, now), m) for t, m in self._pending]
        self._pending = []
        loop = self.loop
        pos = self._loop_at(now)
        if loop is None or pos is None or self.loop_state == "off":
            return out
        self._loop_pos = pos
        if pos < 0:
            return out
        while True:
            end = (self._loop_lap + 1) * loop.ticks
            bound = min(pos, end)
            for at, action, key in loop.due(self._loop_done, bound, False):
                out += self._loop_apply(loop, at, action, key, now)
            self._loop_done = max(self._loop_done, bound)
            if pos < end:
                break
            self._loop_lap += 1
            self._loop_wrap()
        ahead = (self.clock.ticks_at(horizon) or 0.0) - self._loop_origin
        if loop.dirty and ahead // loop.ticks > self._loop_ahead // loop.ticks:
            loop.rebuild()  # les notes du tour qui vient de s'enregistrer, dès son premier pas
        for at, action, _ in loop.due(self._loop_ahead, ahead, True):
            out += self._loop_note(loop, at, action, now)
        self._loop_ahead = max(self._loop_ahead, ahead)
        return out

    def _loop_apply(
        self, loop: Loop, at: float, action: object, key: Key | None, now: int
    ) -> list[Timed]:
        lap = int(at // loop.ticks)
        if isinstance(action, PadOn):
            pad = self._loop_key(action.hit, lap)
            self._loop_real[pad] = action.pad
            self._pressure[pad] = action.pressure
            grid = self._loop_origin + at + action.shift
            if action.mode == "arp":
                self._arp_add(pad, action.channel, action.note, action.velocity, grid)
            else:
                self._repeats[pad] = _Repeat(action.channel, action.note, grid)
            self.leds_dirty = True
            return []
        if isinstance(action, PadPressure):
            pad = self._loop_key(action.hit, lap)
            if pad in self._pressure:
                self._pressure[pad] = action.value
            return []
        if isinstance(action, PadOff):
            pad = self._loop_key(action.hit, lap)
            if pad not in self._pressure:
                return []
            out = self._release(pad, now)
            if pad not in self._arp_notes:  # maintien : la note reste dans l'arpège
                self._loop_real.pop(pad, None)
            return out
        if key is not None and self._loop_hand.get(key) == lap:
            return []  # réglage bougé à la main pendant ce tour : elle l'emporte
        if isinstance(action, Param):
            self.faders.received(action.track, action.param, action.value)
            self.leds_dirty = True
            out = [(now, self._param_out(action.track - 1, action.param, action.value))]
            return self._journal_out(out, "loop")
        if isinstance(action, Setting):
            self._loop_set(action.name, action.value)
        return []

    def _loop_note(self, loop: Loop, at: float, action: object, now: int) -> list[Timed]:
        """Note directe rejouée : note on et note off à leur instant exact."""
        pad = self._loop_key(getattr(action, "hit", 0), int(at // loop.ticks))
        t = self._time_of(self._loop_origin + at) or now
        if isinstance(action, PadOn):
            on = max(t, now)
            self._loop_real[pad] = action.pad
            self._pressure[pad] = action.pressure
            self._sounding[pad] = (action.channel, action.note, on)
            self.leds_dirty = True
            return self._journal_out(
                [(on, NoteOn(action.channel, action.note, action.velocity))], "loop"
            )
        if isinstance(action, PadOff) and pad in self._sounding:
            channel, note, on_at = self._sounding.pop(pad)
            self._pressure.pop(pad, None)
            self._loop_real.pop(pad, None)
            self.leds_dirty = True
            return [(max(t, now, on_at + NOTE_OFF_MIN_NS), NoteOff(channel, note))]
        return []

    # --- perform : SOLO -------------------------------------------------------

    def _latch(self, pad: int) -> None:
        """SOLO tenu : un tap ajoute la track n du pad n au groupe, un second la retire
        (grille des tracks)."""
        if self._latched.pop(pad, None) is not None:
            self.last_control = f"PERF -T{pad:02d}"
            return
        track = pad  # SOLO : pad n = track n
        if self._reachable(track):
            self._latched[pad] = track
            self.last_control = f"PERF +T{track:02d}"

    def _release_solo(self, now: int) -> list[Timed]:
        """SOLO relâché (36.B) : le groupe se vide, chaque paramètre tourné revient à sa
        valeur d'avant."""
        out: list[Timed] = []
        for (track, param), value in sorted(self._solo_saved.items()):
            self.faders.received(track, param, value)
            self._loop_param(None, "SOLO", track, param, value, now)
            out.append((now, self._param_out(track - 1, param, value)))
        self._solo_saved.clear()
        self._latched.clear()
        self.leds_dirty = True
        return self._journal_out(out, "mk2")

    def _perform_turn(self, index: int, delta: int, now: int) -> list[Timed]:
        """Encodeur en perform : même pas sur chaque track tenue."""
        self.last_touch = (index, now)
        steps = self.faders.steps(index, delta, now)
        if steps == 0:
            return []
        param = self.faders.page[index - 1][1]
        name = self.faders.page[index - 1][0]
        out: list[Timed] = []
        # paramètre global (FX CONTROL CH) : une seule cible, quel que soit le groupe
        targets = dict.fromkeys(self.faders.target(t, param) for t in self.perform_tracks)
        for track in targets:
            before = self.faders.value(track, param)
            value = self.faders.nudge(track, param, steps)
            if value is None:
                continue
            self._keep_for_shift(track, param, before)
            if param != PITCH_BEND:  # rendu au relâché de SOLO (le PB a son centre)
                self._solo_saved.setdefault((track, param), before)
            who = "FX" if param in self.faders.fixed else f"PERF T{track:02d}"
            self.last_control = f"{who} {name} {value}"
            if param == PITCH_BEND:
                self._bent.add(track)
            # un seul geste pour tout le groupe SOLO : il garde chaque track
            label = f"{name} {'FX' if param in self.faders.fixed else f'T{track:02d}'}"
            self._loop_param(("enc", index), label, track, param, value, now)
            out.append((now, self._param_out(track - 1, param, value)))
        return self._journal_out(out, "mk2")

    def _command(self, pad: int, now: int) -> list[Timed]:
        held = self._held_buttons
        if "SOLO" in held and not held & {"SELECT", "MUTE"}:
            self._latch(pad)
            return []
        if "SELECT" in held and self.grid_mode and "DUPLICATE" in held:
            # 40.C : la séquence entière de la track sélectionnée, vers la track du pad
            if pad != self.track:
                self._remote.append(remote.seq_copy_track(self.track - 1, pad - 1))
                self.last_control = f"COPY SEQ T{self.track:02d} > T{pad:02d}"
            return []
        if "SELECT" in held:  # la 16 = AUTO CHANNEL : la track active de la DT2
            self.track = pad
            auto = pad == self.cfg.midi.auto_channel
            self.last_control = f"T{pad:02d} selected" + (" (DT2 active)" if auto else "")
            return []
        if "MUTE" in held:
            if not self._reachable(pad):
                return []
            # 40.K : MUTE s'adresse au séquenceur `SEQ` de l'app, plus à la DT2 (arbitré le
            # 2026-12-31) ; les mutes de la DT2 se font sur la DT2, la MK2 les lit encore
            on = pad not in self.seq_muted
            self.seq_muted ^= {pad}
            self._remote.append(remote.seq_mute(pad - 1, on))
            self.last_control = f"T{pad:02d} SEQ {'muted' if on else 'unmuted'}"
            self._j("mute", track=pad, on=on, scope="seq", src="mk2")
            self.leds_dirty = True
            return []
        return []

    def on_control_change(self, channel: int, control: int, value: int) -> None:
        """CC reçu de la DT2 (canal 0-15) : bouton ou mute joué sur la machine.

        Mutes : sur le canal de la track ; sur l'AUTO CHANNEL, pas de track sûre,
        ignorés. Boutons, selon `OUTPUT CH` de la DT2 (`midi.knobs_on_track_channel`) :
        - TRACK CH (vérifié le 2026-11-09) : canal de la track active, la MK2 la
          sélectionne (sur l'AUTO CHANNEL, c'est la track 16) ;
        - AUTO CH : sans dire quelle track est active, la valeur va à la track
          sélectionnée sur la MK2.
        Paramètre global d'un encodeur `fx` (FX CONTROL CH) : valeur apprise, sans
        sélection de track.
        """
        track = channel + 1
        if self.faders.fixed.get(control) == track:  # réglage global tourné sur la DT2
            self.faders.received(track, control, value)
            self._j("cc", track=track, param=control, value=value, src="dt2")
            return
        auto = track == self.cfg.midi.auto_channel
        if control == self.faders.mute_cc or control in MUTE_SCOPES:
            if not auto:
                if control == self.faders.mute_cc:  # l'autre mute : journal seul, sans LED
                    self.faders.received(track, control, value)
                    self.leds_dirty = True
                self._j_mute(track, control, value, "dt2")
            return
        if self.part_of(track) is not None:
            return  # 34.C : CC d'une track MIDI au synthé (verrous du pattern), pas un bouton
        if auto and not self.cfg.midi.knobs_on_track_channel:
            track = self.track
        elif track != self.track:
            self.track = track  # suit la track active de la DT2
            self.last_control = f"T{track:02d} selected (DT2)"
        self.faders.received(track, control, value)
        self._journal_gesture("dt2")  # track suivie depuis la DT2
        self._j("cc", track=track, param=control, value=value, src="dt2")
        self.leds_dirty = True

    def on_start(self) -> None:
        self._journal_bar = None
        self._j("transport", action="start")
        self.phrase.start()
        if self.loop is not None:  # Start : la boucle repart de son début
            self._loop_origin = 0
            self._loop_rewind()

    def on_continue(self) -> None:
        self._j("transport", action="continue")

    def on_stop(self) -> None:
        self._j("transport", action="stop")
        self._journal_bar = None
        self._arp_clear()  # pas d'arpège à l'arrêt, même maintenu
        self._loop_stop()
        self.phrase.stop()
        self.phrase_state = None
        self.leds_dirty = True

    def on_program_change(self, program: int) -> None:
        """PC reçu : banque courante, faders hors prise ; transport lancé, mesure 1 à la barre
        suivante (arrêté : compteur inchangé).

        Une autre banque devient la banque courante, comme GROUP : disposition du clavier
        calée sur son mode, octave à 0, sa phrase avec la remise (arrêté : tout de suite),
        son titre annoncé 2 s. Un autre pattern de la même banque garde les surcharges.
        """
        if program != self.last_program:
            self.faders.pattern_changed(self.last_program, program)
            self.leds_dirty = True  # mutes du pattern retrouvé, ou inconnus
        # la DT2 change de banque, et pas vers celle déjà choisie (GROUP) : surcharges gardées
        moved = self.last_program is None or program // 16 != self.last_program // 16
        new_bank = moved and program // 16 != self.bank
        self.last_program = program
        if new_bank:
            self.log.append(f"banque {pattern_label(program)[0]} (PC reçu)")
            self._set_bank(program // 16)
        length = self._phrase_length()
        sheet = self.sheet
        if new_bank and sheet is not None:
            self.announce = (*sheet, None)
            self.last_control = f"{sheet[0]} (DT2)"
            self.log.append(f"{sheet[0]} : {sheet[1].title}, phrase {length}")
        label = pattern_label(program)
        self._j("pattern", pattern=label, bank=label[0], program=program)
        self._journal_gesture("dt2")  # banque suivie depuis la DT2
        ticks = self.clock.ticks_since_start
        if ticks is None:  # arrêté : pattern et phrase changés tout de suite, compteur inchangé
            self.phrase.pattern = label
            if length is not None:
                self.phrase.length = length
            self._recall_patches(label, None)
            self._seq_recall(program, None)
            return
        at = self.phrase.reset_next_bar(ticks, pattern=label, length=length)
        self.log.append(f"PC {label} -> mesure 1 à la barre {at + 1}")
        self._recall_patches(label, at)
        self._seq_recall(program, at)

    # --- slice 39 : patchs du synthé par pattern ----------------------------------

    def set_patterns(self, table: PatternTable, path: Path | None = None) -> None:
        """Table du projet. Chaque patch cité est préparé une fois par l'app : la première
        lecture d'une table de fichier y prend jusqu'à 0,25 s (28.B de miss-tables), plus
        que l'avance du Program Change. Rien n'est appliqué."""
        self.patterns = table
        self.patterns_path = path
        self._patch_due = None
        self._remote += [remote.patch_prepare(0, name) for name in table.names()]
        self.seq_path = None
        if path is not None:
            name = path.name.removesuffix(PATTERNS_SUFFIX) + remote.SEQ_SUFFIX
            self.seq_path = path.resolve().with_name(name)
        self._seq_due = None
        self._seq_tell()

    # --- 33.F de miss-tables : séquences par pattern -------------------------------

    def _seq_tell(self) -> None:
        """Annonce à l'app le fichier des séquences du projet, puis le pattern en cours."""
        if self.seq_path is None:
            return
        try:
            self._remote.append(remote.seq_file(self.seq_path))
        except remote.SeqRangeError as exc:
            self.log.append(str(exc))
            self.seq_path = None  # chemin que le SysEx ne porte pas : pas de sauvegarde
            return
        if self.last_program is not None and self._seq_due is None:
            self._remote.append(remote.seq_pattern(self.last_program))
        # 40.K : l'app (relancée, ou restée ouverte d'un lancement à l'autre) reprend les
        # mutes des séquences d'ici, qui fait foi
        self._remote += [remote.seq_mute(t - 1, t in self.seq_muted) for t in range(1, 17)]

    def _seq_recall(self, program: int, bar: int | None) -> None:
        """Program Change reçu : le pattern est annoncé à l'app à la barre `bar` où la DT2
        change (None : transport arrêté, tout de suite), au même instant que les patchs."""
        if bar is None:
            self._seq_due = None
            self._remote.append(remote.seq_pattern(program))
            return
        self._seq_due = (bar * TICKS_PER_BAR, program)

    def _seq_tick(self, now: int, horizon: int) -> list[Timed]:
        if self._seq_due is None:
            return []
        ticks, program = self._seq_due
        at: float = now
        if self.clock.ticks_since_start is not None:
            due = self.clock.position_time(ticks)
            if due is None or due >= horizon:
                return []
            at = due
        self._seq_due = None
        return [(max(int(at), now), remote.seq_pattern(program))]

    def on_seq_state(self, state: int, program: int | None, now: int) -> None:
        """L'app dit l'état de ses séquences (redit chaque seconde). Sans fichier (app
        relancée) : il lui est annoncé de nouveau. Pattern en retard sur la DT2, hors de
        l'attente d'une barre : il lui est redit."""
        self.seq_state = (state, program, now)
        if now - self._seq_told < SEQ_TELL_NS:
            return
        if state == remote.SEQ_NO_FILE and self.seq_path is not None:
            self._seq_told = now
            self._seq_tell()
        elif (
            self.last_program is not None and program != self.last_program and self._seq_due is None
        ):
            self._seq_told = now
            self._remote.append(remote.seq_pattern(self.last_program))

    def _seq_saved(self, now: int) -> bool:
        """Faux : l'app dit ses séquences retouchées, ou son fichier refusé. Une app qui
        ne dit rien (pas de `SEQ`, version d'avant) ne retient pas le témoin `SAVED`."""
        if self.seq_state is None or now - self.seq_state[2] > PATCH_FRESH_NS:
            return True
        return self.seq_state[0] in (remote.SEQ_SAVED, remote.SEQ_NO_FILE)

    # --- mode SEQ (slice 40.B) : façade du séquenceur de miss-tables ---------------

    @property
    def grid_label(self) -> str:
        """40.H : nom de la page de l'app ouverte depuis SEQ, vide sans page."""
        if self.grid_view:
            return remote.SEQ_SCREENS[self.grid_view]
        return GRID_SCREENS[self.grid_zone] if self.grid_zone is not None else ""

    def _grid_screen(self, index: int) -> None:
        """40.H : bouton d'écran `index` (0 à 7) en SEQ. Le 1 parcourt TRIG1, TRIG2, SETUP
        puis rend les pages de la track. Les 2 à 8, sur une track du synthé : une zone de
        l'app (le même bouton renvoyé vaut un appui répété) ; sur une track de la DT2 :
        les 7 et 8 ouvrent ses deux pages de CC (40.I), les 2 à 6 restent sans effet
        (arbitré le 2026-12-31)."""
        self._grid_auto = False  # une page choisie à la main reste en changeant de track
        if index == 0:
            self.grid_view = (self.grid_view + 1) % len(remote.SEQ_SCREENS)
            if not self.grid_view and self.grid_part is not None:
                self.grid_view = 1  # 40.J : pas de pages de track sur une partie du synthé
            self.grid_zone = None
            self._remote.append(remote.seq_show(self.grid_view))
            self.last_control = f"SEQ {self.grid_label or 'TRACK PAGES'}"
        elif (part := self.grid_part) is None:
            # track de la DT2 : 7 et 8 = ses pages de CC (40.I), 2 à 6 reportés
            page = index - GRID_TRACK_PAGES
            if not 0 <= page < self.faders.n_pages:
                self.last_control = f"SEQ {GRID_SCREENS[index]}: synth tracks only"
                return
            if self.grid_view:
                self.grid_view = 0
                self._remote.append(remote.seq_show(0))
            self.faders.page_index = page
            self.last_control = f"T{self.track:02d} PAGE {page + 1}"
        else:
            if self.grid_view:
                self.grid_view = 0
                self._remote.append(remote.seq_show(0))
            self.grid_zone = index
            zone = GRID_ZONES[index]
            assert zone is not None
            self._part_sent = part
            self._remote += [remote.part(part), remote.zone(zone)]
            self.last_control = f"SYN{part + 1} {GRID_SCREENS[index]}"
        self.leds_dirty = True

    def _grid_chord(self, note: int) -> None:
        """40.H : note frappée au clavier (NAVIGATE tenu), pads de pas tenus. La première
        note du geste remplace celles du pas, les suivantes s'ajoutent à l'accord."""
        for hold in self._grid_down.values():
            if hold.sent is None:
                self._grid_fire(hold)  # le trig est posé avant sa note
            self._remote.append(remote.seq_note(hold.track, hold.step, note, not hold.chord))
            hold.chord = True
        if self._grid_down:
            self.last_control = f"SEQ NOTE {note}"

    def _grid_lock(self, index: int, delta: int, now: int) -> None:
        """40.D : pad de pas tenu + encodeur sur une track de la DT2. Le CC de la case est
        verrouillé sur les pads tenus, dans l'app ; rien ne part vers la DT2 et la valeur
        de la track ne change pas. Le tour part de la valeur de la track, ou de celle
        posée par ce geste (`mr-brain` ne connaît pas un verrou déjà posé sur le pas)."""
        name, param = self.faders.page[index - 1]
        if param == PITCH_BEND or param in self.faders.fixed or not self._reachable(self.track):
            self.last_control = f"SEQ LOCK: no {name}"
            return
        steps = self.faders.steps(index, delta, now)
        if steps == 0:
            return
        before = self._grid_locks.get(param, self.faders.value(self.track, param))
        value = max(0, min(127, before + steps))
        self._grid_locks[param] = value
        self._remote.append(remote.seq_lock_cc(self.track - 1, param, value))
        self.last_control = f"T{self.track:02d} LOCK {name} {value}"

    def on_seq_relay(self, data: tuple[int, ...], now: int) -> list[Timed]:
        """40.D : note ou CC de canal émis par l'app pour la séquence `SEQ` d'une track de
        la DT2 (canal = track), relayé tel quel vers la DT2. Tracks 1 à 12 et 15 seulement
        (`remote.RELAY_TRACKS`) ; un CC relayé est un verrou de pas, la valeur de la track
        gardée par les faders ne change pas."""
        if len(data) != 3 or data[1] > 127 or data[2] > 127:
            return []
        kind, channel = data[0] & 0xF0, data[0] & 0x0F
        if channel + 1 not in remote.RELAY_TRACKS:
            return []
        if kind == 0x90 and data[2] > 0:
            return self._journal_out([(now, NoteOn(channel, data[1], data[2]))], "seq")
        if kind in (0x80, 0x90):
            return [(now, NoteOff(channel, data[1]))]
        if kind == 0xB0 and data[1] != self.faders.mute_cc:
            return self._journal_out([(now, ControlChange(channel, data[1], data[2]))], "seq")
        return []

    def on_seq_free(self, track: int, cc: int, now: int) -> list[Timed]:
        """40.D : le verrou d'un CC cesse (`7D 13` de l'app) : la valeur de la track, celle
        des faders, est rendue à la DT2. `track` de 0 à 15."""
        if track + 1 not in remote.RELAY_TRACKS or cc == self.faders.mute_cc:
            return []
        return [(now, ControlChange(track, cc, self.faders.value(track + 1, cc)))]

    def on_seq_page(self, page: remote.SeqPage, now: int) -> None:
        """L'app rend l'état de la page demandée (quand il change, redit chaque seconde)."""
        if page != self.grid:
            self.leds_dirty = True
        self.grid, self._grid_seen = page, now

    def _grid_tick(self, now: int, window: int) -> None:
        """Page demandée à l'app quand la track ou la page change, redemandée tant qu'elle
        ne rend rien (app relancée) ; frappes dont la fenêtre de vélocité est écoulée."""
        for hold in self._grid_down.values():
            if hold.sent is None and now - hold.start >= window:
                self._grid_fire(hold)
        if not self.grid_mode:
            return
        if (aimed := self.grid_part) is not None:
            self._aimed_part = aimed  # 47 : une track du synthé en SEQ vise sa partie
        # 40.J : une partie du synthé n'a pas de pages de CC. Sans page ni zone ouverte,
        # `TRIG1` s'ouvre d'office ; elle se referme en passant à une track de la DT2.
        if self.selector is None and not self._latched:
            if self.grid_part is not None and not self.grid_view and self.grid_zone is None:
                self.grid_view, self._grid_auto = 1, True
                self._remote.append(remote.seq_show(1))
                self.leds_dirty = True
            elif self.grid_part is None and self._grid_auto:
                self._grid_auto = False
                if self.grid_view:
                    self.grid_view = 0
                    self._remote.append(remote.seq_show(0))
                    self.leds_dirty = True
        want = (self.track - 1, self.grid_page)
        seen = self._grid_seen
        silent = seen is None or now - seen > PATCH_FRESH_NS
        if want != self._grid_sent or (silent and now - self._grid_asked > PATCH_FRESH_NS):
            if want != self._grid_sent:
                self.leds_dirty = True
            self._grid_sent, self._grid_asked = want, now
            self._remote.append(remote.seq_view(*want))
            if self.grid_view:  # 40.H : l'app a pu être relancée, sa page est redite
                self._remote.append(remote.seq_show(self.grid_view))

    def _grid_note(self, track: int) -> int:
        """Note d'un trig posé sur `track` : la dernière partie des pads sur cette track,
        sinon la tonique de la banque à l'octave du clavier (le pad 1 de `KEYS`)."""
        return self._last_note.get(track, pad_note(self.layout, 1))

    def _grid_fire(self, hold: _GridHold) -> None:
        vel = velocity(self.cfg.velocity, hold.peak)
        # 46 : l'accord choisi sous NAVIGATE ; le trig est posé avec sa première note
        # (`7D 07`), les autres s'ajoutent par le message d'accord (`7D 1B`)
        chord = self._grid_chords.get(hold.track + 1) or [self._grid_note(hold.track + 1)]
        hold.sent = 0
        self._remote.append(remote.seq_press(hold.track, hold.step, vel, chord[0]))
        for note in chord[1:]:
            self._remote.append(remote.seq_note(hold.track, hold.step, note, False))
        self.last_control = f"SEQ STEP {hold.step + 1}"

    def _grid_pad(self, pad: int, ev: PadEvent, now: int) -> list[Timed]:
        """Pad en SEQ : un pas de la page affichée, joué par l'app. La frappe part à la fin
        de la fenêtre de vélocité, avec la note de la track ; pad tenu, la pression suit,
        à l'échelle de l'aftertouch, seulement quand elle monte (l'app garde la plus
        forte) ; le relâché est dit à l'app, qui retire un pas déjà posé si l'appui est bref."""
        hold = self._grid_down.get(pad)
        if not ev.pressed:
            if hold is None:
                return []
            del self._grid_down[pad]
            if not self._grid_down:
                self._grid_locks.clear()  # 40.D : le geste de verrou est fini
            if hold.sent is None:  # relâché avant la fin de la fenêtre
                self._grid_fire(hold)
            self._remote.append(remote.seq_release(hold.track, hold.step))
            self.leds_dirty = True
            return []
        if hold is None:
            if self.grid_state is None:
                self._note("SEQ: NO SYNTH")  # l'app ne rend pas la page : rien à poser
                self._consumed.add(pad)
                return []
            step = self.grid_page * remote.SEQ_PAGE_STEPS + pad_step(pad)
            track = self.track - 1
            if "ERASE" in self._held_buttons:
                # 40.C, revu à la 33.D.2 de miss-tables : ERASE tenu + pad retire les verrous
                # du pas, ou vide le pas s'il n'en porte pas (l'app tranche)
                self._consumed.add(pad)
                self._seq_erase_used = True
                self._remote.append(remote.seq_clear(track, remote.CLEAR_LOCKS, step))
                self.last_control = f"SEQ STEP {step + 1} CLEAR"
                return []
            if "DUPLICATE" in self._held_buttons:  # 40.C : le premier pad est la source
                self._consumed.add(pad)
                source = self._grid_copy
                if source is None or source[:2] != ("step", track):
                    self._grid_copy = ("step", track, step)
                    self.last_control = f"COPY STEP {step + 1}"
                elif step != source[2]:
                    self._remote.append(remote.seq_copy_step(track, source[2], step))
                    self.last_control = f"COPY {source[2] + 1} > {step + 1}"
                return []
            self._grid_down[pad] = _GridHold(track, step, now, ev.pressure)
            self.leds_dirty = True
        elif hold.sent is None:
            hold.peak = max(hold.peak, ev.pressure)
        else:
            cfg = self.cfg.aftertouch
            span = cfg.full_scale - cfg.threshold
            value = round(127 * min(1.0, max(0.0, (ev.pressure - cfg.threshold) / span)))
            if value > hold.sent:
                hold.sent = value
                self._remote.append(remote.seq_pressure(hold.track, hold.step, value))
        return self.tick(now)

    def _grid_rec_press(self) -> None:
        """43.D : REC appuyé en SEQ. Tant qu'il est tenu, les pads sont le clavier de la
        track et rien ne s'écrit (clavier d'essai). REC déjà armé : l'écriture cesse dès
        l'appui, les notes tenues sont dites relâchées à l'app."""
        self._grid_rec_stopped = self.grid_rec
        if self.grid_rec:
            self._grid_rec_end()
            self._note("REC SEQ off")
        else:
            if self._grid_down:  # pads de pas tenus : relâchés avant de passer au clavier
                self._grid_drop()
            self._note("REC SEQ try")
        self.leds_dirty = True

    def _grid_rec_release(self) -> None:
        """43.A, revu en 43.D : REC relâché en SEQ arme l'enregistrement en direct, sauf
        si l'appui l'a désarmé. Armé, les pads sont le clavier de la track (celui de
        NAVIGATE tenu) et chaque note jouée ensuite part aussi vers l'app, qui l'écrit au
        pas le plus proche de la séquence de la track. Une note encore tenue de l'essai
        n'est pas écrite."""
        stopped, self._grid_rec_stopped = self._grid_rec_stopped, False
        if not stopped:
            self.grid_rec = True
            self._note("REC SEQ on")
        self.leds_dirty = True

    def _grid_rec_pressure(self, pad: int, pressure: int, now: int) -> None:
        """43.A : pression d'une note tenue en enregistrement, à l'échelle de l'aftertouch.
        Envoyée quand elle change, au plus une fois par tic d'horloge et par pad ; l'app en
        tire la courbe de pression du trig (34.A de miss-tables)."""
        rec = self._grid_rec_notes.get(pad)
        if rec is None:
            return
        cfg = self.cfg.aftertouch
        span = cfg.full_scale - cfg.threshold
        value = round(127 * min(1.0, max(0.0, (pressure - cfg.threshold) / span)))
        sent = self._grid_rec_sent.get(pad)
        period = self.clock.period_ns or REC_PRESSURE_NS
        if sent is not None and (value == sent[0] or now - sent[1] < period):
            return
        if sent is None and value == 0:
            return
        self._grid_rec_sent[pad] = (value, now)
        self._remote.append(remote.seq_rec_pressure(rec[0], rec[1], value))

    def _grid_rec_end(self) -> None:
        """Fin de l'enregistrement en direct : les notes encore tenues sont dites relâchées
        à l'app, qui en tire leur durée."""
        for _, rec in sorted(self._grid_rec_notes.items()):
            self._remote.append(remote.seq_rec_off(*rec))
        self._grid_rec_notes.clear()
        self._grid_rec_sent.clear()
        self.grid_rec = False

    def _grid_drop(self) -> None:
        """Sortie de SEQ pads tenus : leur relâché est dit à l'app."""
        for pad, hold in sorted(self._grid_down.items()):
            if hold.sent is not None:
                self._remote.append(remote.seq_release(hold.track, hold.step))
            self._consumed.add(pad)  # pas de note au relâché dans le mode suivant
        self._grid_down.clear()
        self._grid_locks.clear()
        if self.grid_view:  # 40.H : l'app rend ses écrans aux pages du patch
            self._remote.append(remote.seq_show(0))
        self.grid_view, self.grid_zone = 0, None
        self._grid_auto = False

    def _grid_group(self, index: int, shift: bool) -> None:
        """GROUP n en SEQ : la page n. SHIFT + GROUP n : la séquence s'arrête à la fin de
        la page n (l'app copie la page précédente dans une page gagnée)."""
        held, track = self._held_buttons, self.track - 1
        source = self._grid_copy
        if "ERASE" in held:  # 40.C : ERASE tenu + GROUP, la page est vidée
            self._seq_erase_used = True
            self._remote.append(remote.seq_clear(track, remote.CLEAR_PAGE, index))
            self.last_control = f"SEQ PAGE {GROUPS[index]} CLEAR"
        elif "DUPLICATE" in held and (source is None or source[0] == "page"):
            # 40.C : le premier GROUP est la page source, les suivants les cibles ; un pas
            # source déjà choisi : GROUP change de page, pour le coller ailleurs
            if source is None or source[1] != track:
                self._grid_copy = ("page", track, index)
                self.last_control = f"COPY PAGE {GROUPS[index]}"
            elif index != source[2]:
                self._remote.append(remote.seq_copy_page(track, source[2], index))
                self.last_control = f"COPY PAGE {GROUPS[source[2]]} > {GROUPS[index]}"
            self.grid_page = index
        elif shift:
            self._remote.append(remote.seq_length(track, index + 1))
            self.grid_page = min(self.grid_page, index)
            self.last_control = f"SEQ LEN {(index + 1) * remote.SEQ_PAGE_STEPS}"
        else:
            self.grid_page = index
            self.last_control = f"SEQ PAGE {GROUPS[index]}"
        self.leds_dirty = True

    def _grid_erase(self, now: int) -> None:
        """ERASE bref en SEQ, sans pad ni GROUP : en deux temps. Le premier demande, le
        second, dans les 3 s, vide tous les pas de la séquence de la track."""
        armed = self._grid_erase_at
        if armed is not None and now - armed < PATCH_FRESH_NS:
            self._grid_erase_at = None
            self._remote.append(remote.seq_clear(self.track - 1, remote.CLEAR_ALL))
            self._note(f"SEQ {track_label(self.track)} CLEAR")
        else:
            self._grid_erase_at = now
            self._note("SEQ CLEAR ? ERASE")

    def _grid_freeze(self, now: int) -> None:
        """DUPLICATE + PAD MODE en ARPG ou ASEQ : ce qui joue est figé dans la SEQ de sa
        track, l'arpège s'arrête et on entre en SEQ.

        Les 8 mesures qui suivent la prochaine barre sont déroulées sur une copie du moteur
        (mêmes tirages que ceux qui auraient joué), puis écrites dans l'app au pas de leur
        position depuis le Start, modulo 128 : quelle que soit la longueur de la SEQ, chaque
        page reçoit la mesure qui y serait tombée. Une note va au pas (double croche) le
        plus proche ; plusieurs notes sur un pas font un accord. Chaque canal joué remplace
        la SEQ de sa track (la seconde voix d'ASEQ garde la sienne)."""
        ticks = self.clock.ticks_at(now)
        if not self._arp_notes or self._arp_pos is None:
            self._note("SEQ COPY: NO NOTES")
            return
        if ticks is None:
            self._note("SEQ COPY: PLAY FIRST")  # transport arrêté : rien à dérouler
            return
        start = math.ceil(max(ticks, self._arp_pos) / TICKS_PER_BAR) * TICKS_PER_BAR
        end = self.clock.position_time(start + (remote.SEQ_PAGES + 1) * TICKS_PER_BAR)
        if end is None:
            self._note("SEQ COPY: PLAY FIRST")
            return
        journal, self.journal = self.journal, None  # la copie n'écrit pas dans la session
        try:
            ghost = copy.deepcopy(self)
        finally:
            self.journal = journal
        played = ghost._arp_tick(now, int(end), DIVISION_TICKS[self.division])
        total = remote.SEQ_PAGES * remote.SEQ_PAGE_STEPS
        ons: dict[tuple[int, int], tuple[int, float]] = {}  # (canal, note) → (pas, position)
        steps: dict[tuple[int, int], list[tuple[int, int, float]]] = {}
        lengths: dict[tuple[int, int, int], int] = {}
        for t, msg in sorted(played, key=lambda item: item[0]):
            pos = self.clock.ticks_at(t)
            if pos is None or not isinstance(msg, NoteOn | NoteOff):
                continue
            key = (msg.channel, msg.note)
            if isinstance(msg, NoteOff):
                if key in ons:
                    step, since = ons.pop(key)
                    quarters = round((pos - since) / TICKS_PER_STEP * 4)
                    lengths[(msg.channel, step, msg.note)] = max(1, min(127, quarters))
                continue
            rank = round((pos - start) / TICKS_PER_STEP)
            if not 0 <= rank < total:
                continue
            step = round(pos / TICKS_PER_STEP) % total
            ons[key] = (step, pos)
            steps.setdefault((msg.channel, step), []).append((msg.note, msg.velocity, pos))
        if not steps:
            self._note("SEQ COPY: NOTHING PLAYED")
            return
        channels = sorted({channel for channel, _ in steps})
        for channel in channels:
            self._remote.append(remote.seq_clear(channel, remote.CLEAR_ALL))
        for (channel, step), notes in sorted(steps.items()):
            for note, vel, _ in notes[:4]:
                quarters = lengths.get((channel, step, note), 4)
                self._remote.append(remote.seq_write(channel, step, vel, quarters, note))
        lead = next(iter(self._arp_notes.values())).channel
        self.track = (lead if lead in channels else channels[0]) + 1
        self._leave_arp()
        self._enter("SEQ")
        self._note(f"SEQ COPY {' '.join(track_label(c + 1) for c in channels)}")

    def _grid_groups(self, beat: bool) -> list[RGB]:
        """LED GROUP en SEQ : page affichée pleine, pages de la séquence faibles, au-delà
        éteintes ; la page en lecture clignote en blanc au temps."""
        color = self.cfg.track_colors[self.track]
        page = self.grid_state
        pages = 0 if page is None else -(-page.length // remote.SEQ_PAGE_STEPS)
        playing = None if page is None or page.head is None else page.head // remote.SEQ_PAGE_STEPS
        groups: list[RGB] = []
        for g in range(len(GROUPS)):
            if g == playing and beat:
                groups.append((LED_MAX, LED_MAX, LED_MAX))
            elif g == self.grid_page:
                groups.append(color)
            else:
                groups.append(scale(color, self.cfg.leds.dim) if g < pages else (0, 0, 0))
        return groups

    def _recall_patches(self, label: str, bar: int | None) -> None:
        """Program Change reçu : « prépare » tout de suite, « applique » à la barre `bar`
        où la DT2 change (None : transport arrêté, tout de suite). Pattern sans entrée,
        track hors du synthé, patch déjà demandé pour cette partie : rien. Un Program
        Change d'avant, pas encore appliqué, est abandonné."""
        channels = self.cfg.synth.channels
        wanted = [
            (channels.index(track), name)
            for track, name in sorted(self.patterns.patches(label).items())
            if track in channels and self._patch_asked.get(channels.index(track)) != name
        ]
        self._patch_due = None
        if not wanted:
            return
        self._remote += [remote.patch_prepare(part, name) for part, name in wanted]
        names = ", ".join(name for _, name in wanted)
        if bar is None:
            self._remote += [remote.patch_apply(part) for part, _ in wanted]
            self._patch_asked.update(wanted)
            self.log.append(f"{label} : {names}")
            return
        self._patch_due = (bar * TICKS_PER_BAR, wanted)
        self.log.append(f"{label} : {names} à la barre {bar + 1}")

    def _patch_tick(self, now: int, horizon: int) -> list[Timed]:
        """« Applique » des patchs préparés, daté à la barre du changement de pattern.
        Transport arrêté avant la barre : tout de suite, comme la DT2."""
        if self._patch_due is None:
            return []
        ticks, wanted = self._patch_due
        at: float = now
        if self.clock.ticks_since_start is not None:
            due = self.clock.position_time(ticks)
            if due is None or due >= horizon:
                return []
            at = due
        self._patch_due = None
        self._patch_asked.update(wanted)
        return [(max(int(at), now), remote.patch_apply(part)) for part, _ in wanted]

    def on_synth_patch(self, part: int, state: int, name: str, now: int) -> None:
        """39.B : l'app dit le patch d'une partie (redit chaque seconde). Il remplace le
        souvenir de ce que la table a demandé : un patch chargé au Mac est vu."""
        self.synth_patches[part] = (state, name, now)
        self._patch_asked[part] = name or None

    def _pattern_now(self) -> str | None:
        return None if self.last_program is None else pattern_label(self.last_program)

    def _patterns_write(self) -> bool:
        if self.patterns_path is None:
            self._synth_note("NO PROJECT")
            return False
        try:
            save_patterns(self.patterns_path, self.patterns)
        except PatternsError as exc:
            self.log.append(str(exc))
            self._synth_note("PATTERNS: write failed")
            return False
        return True

    def _patterns_store(self, now: int) -> None:
        """BROWSE tenu + appui sur l'encodeur maître : les patchs en place des parties
        allumées deviennent l'entrée du pattern en cours. Une partie éteinte n'y entre pas ;
        un patch hors de `patches/` refuse le geste ; un patch retouché est rangé par son
        nom, avec un avertissement."""
        label = self._pattern_now()
        if label is None:
            self._synth_note("NO PATTERN")
            return
        # 33.F : les séquences en place sont rangées par l'app sous le même pattern,
        # quoi que deviennent les patchs (parties éteintes, patch hors de `patches/`).
        self._remote.append(remote.seq_store())
        channels = self.cfg.synth.channels
        entry: dict[int, str] = {}
        edited = False
        for part, track in enumerate(channels):
            state, name, seen = self.synth_patches.get(
                part, (remote.STATE_OFF, "", -PATCH_FRESH_NS)
            )
            if now - seen > PATCH_FRESH_NS:
                self._synth_note("NO SYNTH")  # l'app ne dit plus ses patchs
                return
            if state == remote.STATE_OFF:
                continue
            if not valid_name(name):
                self._synth_note(f"SYN{part + 1}: NOT IN PATCHES")
                return
            entry[track] = name
            edited = edited or state == remote.STATE_EDITED
        if not entry:
            self._synth_note(f"{label}: SEQ ONLY, NO PATCH")
            return
        before = self.patterns
        self.patterns = PatternTable(patterns={**before.patterns, label: entry})
        if not self._patterns_write():
            self.patterns = before
            return
        self._synth_note(f"{label} SAVED" + (" (PATCH NOT SAVED)" if edited else ""))

    def _patterns_erase(self) -> None:
        """BROWSE tenu + ERASE : l'entrée du pattern en cours est retirée."""
        label = self._pattern_now()
        if label is not None:
            self._remote.append(remote.seq_store(erase=True))  # 33.F : l'entrée des séquences aussi
        if label is None or label not in self.patterns.patterns:
            self._synth_note("NO PATTERN" if label is None else f"{label}: NO ENTRY")
            return
        before = self.patterns
        kept = {k: v for k, v in before.patterns.items() if k != label}
        self.patterns = PatternTable(patterns=kept)
        if not self._patterns_write():
            self.patterns = before
            return
        self._synth_note(f"{label} ERASED")

    def _synth_note(self, msg: str) -> None:
        """Message d'un geste fait en mode synthé : la console, et `synth_notice`, que les
        écrans de l'app reçoivent en incrustation (le bandeau de mr-brain n'y est pas)."""
        self._note(msg)
        self.synth_notice = msg

    def on_synth_note(self, part: int, now: int) -> None:
        """Une note d'une track MIDI de la DT2 vient de partir à la partie `part` de l'app."""
        self.synth_note_at[part] = now

    def synth_playing(self, now: int) -> tuple[bool, ...]:
        """Page PERF : par partie, vrai si une note lui est partie il y a moins de
        `SYNTH_NOTE_NS` (témoin de l'écran). Faux partout hors de la page PERF."""
        shown = self.perf and self.synth_part is not None
        return tuple(
            shown and now - self.synth_note_at.get(part, -SYNTH_NOTE_NS) < SYNTH_NOTE_NS
            for part in range(len(self.cfg.synth.channels))
        )

    def pattern_tags(self, now: int) -> tuple[tuple[str, bool] | None, ...]:
        """Page PERF : par partie, l'étiquette de son écran, (texte, partie visée). Texte :
        le pattern en cours et `SAVED` si le patch en place est celui rangé pour ce pattern,
        `UNSAVED` sinon (pas d'entrée, ou un autre patch). None : rien à écrire (hors de la
        page PERF, partie éteinte, app muette)."""
        channels = self.cfg.synth.channels
        if not self.perf or self.synth_part is None:
            return (None,) * len(channels)
        label = self._pattern_now()
        stored = {} if label is None else self.patterns.patterns.get(label, {})
        tags: list[tuple[str, bool] | None] = []
        for part, track in enumerate(channels):
            state, name, seen = self.synth_patches.get(
                part, (remote.STATE_OFF, "", -PATCH_FRESH_NS)
            )
            if state == remote.STATE_OFF or now - seen > PATCH_FRESH_NS:
                tags.append(None)
                continue
            saved = bool(name) and stored.get(track) == name and self._seq_saved(now)
            text = "NO PATTERN" if label is None else f"{label} {'SAVED' if saved else 'UNSAVED'}"
            tags.append((text, part == self.synth_part))
        return tuple(tags)

    def _patch_browsed(self) -> None:
        """Patch choisi à BROWSE : celui de la partie visée n'est plus celui de la table."""
        self._patch_asked[self._aimed_part] = None  # 47 : BROWSE vise la dernière partie

    def _recalibrate(self, first_bar: int) -> bool:
        ticks = self.clock.ticks_since_start
        if ticks is None or first_bar > self.phrase.length:
            return False
        at = self.phrase.reset_next_bar(ticks, first_bar=first_bar)
        self.log.append(f"recalage -> mesure {first_bar} à la barre {at + 1}")
        return True

    # --- projet : sélection et chargement ---------------------------------------

    def open_selection(self) -> None:
        """Ouvre la liste des projets ; refusée transport lancé."""
        if self.running:
            self._note("transport running: no project change")
            return
        if self.catalog is None:
            self._note("no project list")
            return
        self.selector = self.catalog()
        self.leds_dirty = True

    def _load_selected(self) -> None:
        assert self.selector is not None
        entry = self.selector.current
        if entry is None or entry.project is None:
            self._note("no project" if entry is None else f"{entry.name}: invalid")
            return
        self.selector = None
        self.set_project(entry.project)
        path = patterns_path(entry.path)
        try:
            self.set_patterns(load_patterns(path), path)
        except PatternsError as exc:
            self.set_patterns(PatternTable(), path)
            self.log.append(str(exc))
            self._note("patterns: invalid file")
        self.loaded = entry.name
        self._note(f"project {entry.name}")

    def set_project(self, project: Project | None) -> None:
        """Change de projet : la banque courante (dernier PC ou GROUP) prend ses réglages."""
        self.project = project
        self._play_origin = None
        self.announce = None
        self._loop_erase()  # la boucle est un brouillon du projet quitté
        # ASEQ : séquence, lignes de PREV, capture et banque sont celles du projet quitté
        self.seq, self.seq_slot, self.seq_user = Sequence(), None, {}
        self._seq_pending, self._seq_history = None, []
        self._snap, self._snap_back = None, False
        if self.bank is not None:
            self._set_bank(self.bank)
        self._apply_phrase()
        self.leds_dirty = True

    # --- session : derniers réglages -------------------------------------------

    def snapshot(self) -> Session:
        values = self.faders.values()
        return Session(
            layout=self.cfg.layouts[self.group].name,
            octave=self.octave,
            bank=self.bank,
            program=self.last_program,
            track=self.track,
            page=self.faders.page_index,
            faders=[
                FaderValue(track=t, param=p, value=v)
                for (t, p), v in sorted(values.items())
                if p != PITCH_BEND  # ressort : toujours au centre au départ
            ],
            muted=sorted(t for t, m in self.faders.muted.items() if m),
            division=self.division,
            arp_order=self.arp_order,
            arp_octaves=self.arp_octaves,
            arp_gate=self.arp_gate,
            arp_motif=self.arp_motif,
            arp_chord=self.arp_chord,
            arp_progression=self.arp_progression,
            arp_bars=self.arp_bars,
            arp_inversion=self.arp_inversion,
            arp_preset=self.arp_preset,
            seq=self.seq.model_copy(deep=True, update={"rnd": 0}),  # `RND` repart à 0
            vox=self.vox.model_copy(deep=True),
            vox_track=self.vox_track,
            vox_lead=self.vox_lead,
            key_shift=self.key_shift,
        )

    def restore(self, session: Session) -> None:
        """Reprend une session sauvée ; ce que la DT2 a déjà dit (PC reçu) l'emporte.

        Sessions d'avant la slice 8 : `bank`, sinon `design_bank` (banque du design)."""
        if self.bank is None:
            saved = session.bank if session.bank is not None else session.design_bank
            if saved is not None:
                self._set_bank(saved)
        for i, lay in enumerate(self.cfg.layouts):  # par son nom, ou son groupe (avant)
            if session.layout is not None and session.layout in (lay.name, lay.group):
                self.group = i
                break
        self.key_shift = session.key_shift
        if session.seq is not None:
            self.seq = session.seq.model_copy(deep=True)
        if session.vox is not None:
            self.vox = session.vox.model_copy(deep=True)
        self.vox_track, self.vox_lead = session.vox_track, session.vox_lead
        if self.vox_lead > 16:  # 17, 18 : session d'avant la 34.A, la voix A revient en 13
            self.vox_lead = 13
        if self.vox_track is not None and self.vox_track > 16:  # la voix B s'éteint
            self.vox_track = None
        if self.vox_track == self.vox_lead:
            self.vox_track = None
        if abs(session.octave) <= MAX_OCTAVE:
            self.octave = session.octave
            if not fits(self.layout):
                self.octave = 0
        if self.last_program is None and session.program is not None:
            self.last_program = session.program
            self.phrase.pattern = pattern_label(session.program)
        self.track = session.track if session.track <= 16 else 1  # 17, 18 : avant la 34.A
        if session.page < self.faders.n_pages:
            self.faders.page_index = session.page
        values = {(f.track, f.param): f.value for f in session.faders}
        self.faders.restore(values, set(session.muted))
        if session.division in DIVISION_TICKS:
            self.division = session.division
        for order in ORDERS:
            if order == session.arp_order:
                self.arp_order = order
        if session.arp_octaves is not None and 1 <= session.arp_octaves <= MAX_OCTAVES:
            self.arp_octaves = session.arp_octaves
        if session.arp_gate is not None and GATE_MIN <= session.arp_gate <= GATE_MAX:
            self.arp_gate = session.arp_gate
        if session.arp_motif in self.cfg.arp.motif_names:
            self.arp_motif = session.arp_motif
        for kind in CHORDS:
            if kind == session.arp_chord:
                self.arp_chord = kind
        if session.arp_progression in self.cfg.arp.progression_names:
            self.arp_progression = session.arp_progression
        for bars in BARS:
            if bars == session.arp_bars:
                self.arp_bars = bars
        for inversion in INVERSIONS:
            if inversion == session.arp_inversion:
                self.arp_inversion = inversion
        if session.arp_preset in self.arp_bank:
            self.arp_preset = session.arp_preset
        self._apply_phrase()
        self.leds_dirty = True

    # --- banque courante et menu ----------------------------------------------

    def _set_bank(self, index: int) -> None:
        """Banque courante (GROUP, PC d'une autre banque, session) : octave à 0, phrase de
        la banque, disposition du clavier calée sur son mode (GAMME la surcharge ensuite,
        jusqu'au prochain changement de banque)."""
        self.bank, self._phrase_override, self.octave = index, None, 0
        self.key_shift, self._key_pending, self._group_pending = 0, None, None
        found = None if self.project is None else self.project.bank(index)
        if found is not None:
            self.group = self.cfg.layouts.index(self.cfg.scale(found[1].mode))
        self.leds_dirty = True

    def _phrase_length(self) -> PhraseLength:
        """Phrase : celle du menu, sinon celle de la banque courante, sinon la config."""
        if self._phrase_override is not None:
            return self._phrase_override
        sheet = self.sheet
        if sheet is None or self.project is None:
            return self.cfg.play.phrase
        return self.project.phrase(sheet[1])

    def _apply_phrase(self) -> None:
        self.phrase.length = self._phrase_length()

    def _choose_bank(self, index: int) -> None:
        """GROUP seul : banque courante, sans rien envoyer à la DT2."""
        self._set_bank(index)
        self._apply_phrase()
        found = None if self.project is None else self.project.bank(index)
        if found is None:
            absent = "" if self.project is None else " (not in project)"
            self.last_control = f"bank {GROUPS[index]}{absent}"
            return
        key, bank = found
        self.last_control = f"{key}  {FLAT_NAMES[bank.tonic]} {self.cfg.scale(bank.mode).name}"

    def _shift_octave(self, step: int) -> None:
        """Flèches de transport en clavier : ±1 octave, ±4 au plus, notes dans 0-127."""
        new = self.octave + step
        if abs(new) > MAX_OCTAVE or not fits(shift_octave(self.layout, step)):
            self.last_control = f"octave limit {self.octave:+d}"
            return
        self.octave = new
        self.last_control = f"octave {new:+d}"
        self.leds_dirty = True

    def _menu_track(self, index: int) -> None:
        self.track = index + 1

    def _menu_items(self, entry: int) -> tuple[list[str], int, Callable[[int], None]]:
        """Valeurs d'une entrée du menu, index de la valeur en cours, application."""
        name = MENU[entry]
        if name == "GAMME":
            labels = [lay.name for lay in self.cfg.layouts]
            return labels, self.group, self._menu_group
        if name == "TRACK":
            names = self.cfg.track_names
            labels = [f"T{t:02d} {names.get(t, '')}".rstrip() for t in range(1, 17)]
            return labels, self.track - 1, self._menu_track
        if name == "QUANT":
            labels = [f"Q {q}" for q in QUANTIZE_CYCLE]
            cur = QUANTIZE_CYCLE.index(self.quantize)
            return labels, cur, lambda i: setattr(self, "quantize", QUANTIZE_CYCLE[i])
        if name == "DIV":  # réglée par `_turn_division` : bornée, et gardée par la boucle
            divs = [d for d, _ in DIVISIONS]
            return divs, divs.index(self.division), lambda i: self._set_division(divs[i])

        def phrase(i: int) -> None:
            self._phrase_override = PHRASES[i]
            self._apply_phrase()

        return [f"{n} bars" for n in PHRASES], PHRASES.index(self.phrase.length), phrase

    def _menu_group(self, index: int) -> None:
        """Menu GAMME : tout de suite ; un `SCAL` d'ASEQ en attente de la mesure est oublié."""
        self.group, self._group_pending = index, None

    def menu_view(self) -> list[tuple[str, str, bool]]:
        """Pour l'écran : (entrée, valeur en cours, focus)."""
        view = []
        for entry, name in enumerate(MENU):
            labels, cur, _ = self._menu_items(entry)
            view.append((name, labels[cur] if labels else "-", entry == self.menu))
        return view

    def _focus_menu(self, entry: int) -> None:
        """Bouton d'écran 1-5 : focus sur son entrée ; 6-8 sans effet."""
        if entry < len(MENU):
            self.menu = entry
            self.last_control = MENU[entry]

    def _turn_division(self, delta: int, now: int) -> None:
        """La division à l'encodeur maître (34.B) : entrée DIV du menu, ou NOTE REPEAT ou
        PATTERN tenu quel que soit le focus. Bornée aux deux bouts, un geste pour la boucle."""
        names = [d for d, _ in DIVISIONS]
        new = names[max(0, min(len(names) - 1, names.index(self.division) + delta))]
        if new != self.division:
            before = self._loop_settings()
            self._set_division(new)
            self._pattern_used()
            self._loop_changed(None, f"DIV {new}", before, now)
            self.leds_dirty = True
        self.last_control = f"DIV {new}"

    def _turn_menu(self, delta: int, now: int) -> None:
        """Encodeur maître : la valeur de l'entrée qui a le focus, appliquée à chaque
        cran, en boucle (sauf la division, bornée)."""
        if MENU[self.menu] == "DIV":
            return self._turn_division(delta, now)
        labels, cur, apply = self._menu_items(self.menu)
        new = (cur + delta) % len(labels)
        if new != cur:
            apply(new)
            self.leds_dirty = True
        self.last_control = labels[new]

    def _keep_for_shift(self, track: int, param: int, before: int) -> None:
        """SHIFT tenu : retient la valeur d'avant le premier cran (le PB a son centre)."""
        if "SHIFT" in self._held_buttons and param != PITCH_BEND:
            self._shift_saved.setdefault((track, param), before)

    def _release_shift(self, now: int) -> list[Timed]:
        """SHIFT relâché : chaque paramètre tourné sous SHIFT revient à sa valeur d'avant,
        le pitch bend au centre sur chaque track où il est parti."""
        out: list[Timed] = []
        for (track, param), value in sorted(self._shift_saved.items()):
            self.faders.received(track, param, value)
            self._loop_param(None, "SHIFT", track, param, value, now)
            out.append((now, self._param_out(track - 1, param, value)))
        self._shift_saved.clear()
        for track in sorted(self._bent):
            self.faders.received(track, PITCH_BEND, 64)
            self._loop_param(None, "SHIFT", track, PITCH_BEND, 64, now)
            out.append((now, PitchBend(track - 1, 0)))
        self._bent.clear()
        self.leds_dirty = bool(out) or self.leds_dirty
        return self._journal_out(out, "mk2")

    def _note(self, msg: str | None) -> None:
        if msg:
            self.last_control = msg
            self.log.append(msg)
            self.leds_dirty = True

    def _button(self, ev: ButtonEvent, now: int) -> None:
        name = ev.name
        if not ev.pressed:
            self._held_buttons.discard(name)
            if name in ("SHIFT", "ERASE") and self._poweroff_since is not None:
                self._poweroff_since = None
                self.last_control = "power off cancelled"
            if name in MODIFIERS or name.startswith("BROWSE_"):
                self.leds_dirty = True
            if name == "PATTERN":
                self._pattern_released(now)
            if name == "SCENE":
                self._scene_released(now)
            if name in self._transit_down:  # 35.B : bouton de scène relâché, relayé à l'app
                self._transit_down.discard(name)
                self._remote.append(transit.scene(int(name[-1]) - 1, False))
            if name == "SHIFT" and self.transit_armed:  # 35.B : retour immédiat au direct
                self._transit_exit()
            elif name == "SHIFT" and self.transit_locked:  # 35.C : SHIFT bref en sort
                tap, self._shift_tap = self._shift_tap, None
                if tap is not None and now - tap < SHIFT_TAP_NS:
                    self._transit_exit()
            if name == "BROWSE" and self.browsing:  # 34.E : la liste se ferme, le patch reste
                self.browsing = False
                self._remote.append(remote.browser(False))
                self.leds_dirty = True
            if name == "STEP" and self.filling:  # 33.C de miss-tables : fin du `FILL`
                self.filling = False
                self._remote.append(remote.seq_fill(False))
                self.leds_dirty = True
            if name == "AUTO_WRITE" and self.aiming:  # 41 : fin de la visée
                self.aiming = False
                self._remote.append(remote.aim(False))
                self.leds_dirty = True
            if name == "REC" and not self._rec_used:
                if self.grid_mode:  # 43.A : en SEQ, REC arme l'enregistrement dans la séquence
                    self._grid_rec_release()
                else:
                    self._rec_toggle(now)
            if name == "NAVIGATE":
                self.leds_dirty = True
            if name == "SWING":
                down, self._swing_down = self._swing_down, None
                brief = down is not None and not down[1] and now - down[0] < SEQ_TAP_NS
                if self.seq_mode and brief:
                    self._time_toggle()
            if name == "DUPLICATE":
                down, self._dup_down = self._dup_down, None
                brief = down is not None and not down[1] and now - down[0] < SEQ_TAP_NS
                if self.seq_mode and brief and self._seq_copy is None:  # aucun pad frappé
                    self._snap_toggle()
                self._seq_copy = self._grid_copy = None
                self.leds_dirty = True
            if name == "ERASE" and self._erase_alone and self.grid_mode:
                self._erase_alone = False  # en SEQ, ERASE ne vide pas la boucle de gestes
                if not self._seq_erase_used:
                    self._grid_erase(now)
            if name == "ERASE" and self._erase_alone and self.seq_mode:
                self._erase_alone = False  # en ASEQ, ERASE ne vide pas la boucle de gestes
                if not self._seq_erase_used and self.vox_page:  # page VOX : coups de B rendus
                    self.vox.cuts = [False] * SEQ_STEPS
                    self._note("VOX CUTS CLEAR")
                elif not self._seq_erase_used and self._arp_notes:
                    self._arp_erase()  # en deux temps : les notes d'abord, la séquence ensuite
                elif not self._seq_erase_used:  # bref, sans pad : la séquence à plat
                    self.seq = Sequence(time=self.seq.time)  # la page TIME reste
                    self._note("SEQ CLEAR")
            if name == "ERASE" and self._erase_alone:
                self._erase_alone = False
                if self.arp_mode and self._arp_notes:
                    self._arp_erase()  # en deux temps : les notes d'abord, la boucle ensuite
                elif self.loop is not None:
                    self._loop_erase()
                    self._note("LOOP erased")
            if name == "NOTE_REPEAT":
                self.repeat_held = False
                if not self.repeat_locked:
                    self._repeats.clear()
                self.leds_dirty = True
            return
        self._held_buttons.add(name)
        held = self._held_buttons
        if name == "SWING":
            self._swing_down = (now, False)
        shift = "SHIFT" in held
        if self.poweroff_enabled and name in ("SHIFT", "ERASE") and {"SHIFT", "ERASE"} <= held:
            self._poweroff_since = now
            self._erase_alone = False
            self.last_control = "POWER OFF: hold 2 s"
            return
        if name == "ERASE" and self.browsing:  # 39.B : l'entrée du pattern en cours est retirée
            self._erase_alone = False  # la boucle de gestes n'est pas vidée au relâché
            self._patterns_erase()
            return
        if name == "ERASE" and self.seq_mode and self.arp_menu and not shift:
            self._erase_alone = False  # ni séquence à plat, ni boucle vidée au relâché
            self._harmony_reset()
            return
        if name == "SHIFT" and self.transit_locked:
            self._shift_tap = now
        if name in ("SHIFT", "ERASE"):  # ERASE seul vide la boucle, au relâché
            self._erase_alone = name == "ERASE" and not shift
            self._seq_erase_used = False
            return
        if name == "DUPLICATE":
            self._seq_copy = self._grid_copy = None
            self.leds_dirty = True
            self._dup_down = (now, shift)
            if shift and self.seq_mode and self._snap is not None:  # la capture est oubliée
                self._snap, self._snap_back = None, False
                self._note("SNAP OFF")
            return
        if name == "TEMPO":  # 45 : verrouille le réglage du tempo et le métronome de l'app
            if self.tempo is None:
                self.last_control = "TEMPO: DT2 clock"
                return
            self.tempo_locked = not self.tempo_locked
            self._remote.append(remote.metronome(self.tempo_locked))
            self.last_control = f"TEMPO {self.tempo:.1f}" if self.tempo_locked else "TEMPO off"
            self.leds_dirty = True
            return
        if name == "STEP":  # 33.C de miss-tables : `FILL` des séquences, dans tous les modes
            self.filling = True
            self._remote.append(remote.seq_fill(True))
            self.last_control = "SEQ FILL"
            self.leds_dirty = True
            return
        if name == "AUTO_WRITE":  # 41 : viser la cible du LFO affiché, le temps de l'appui
            part = self.synth_part
            if part is None:
                self.last_control = "AIM: no synth"
                return
            self.aiming = True
            self._scene_gesture()
            self._remote += [remote.part(part), remote.aim(True)]
            self._part_sent = part
            self.last_control = f"SYN{part + 1} LFO AIM"
            self.leds_dirty = True
            return
        if name == "BROWSE":  # 34.E : liste des patchs de la partie visée, le temps de l'appui
            # 47 : dans tous les modes. Hors d'une track du synthé : la dernière partie visée
            part = self.synth_part
            if part is None and self.grid_mode:
                part = self.grid_part
            if self.selector is not None or self._latched:
                self.last_control = "BROWSE: no synth"
                return
            if part is None:  # hors du synthé : seulement si l'app parle (elle se redit
                part = self._aimed_part  # chaque seconde)
                seen = max((at for _, _, at in self.synth_patches.values()), default=None)
                if seen is None or now - seen > PATCH_FRESH_NS:
                    self.last_control = "BROWSE: no synth"
                    return
            self._aimed_part = part
            self.browsing = True
            self._scene_gesture()
            self._remote += [remote.part(part), remote.browser(True)]
            self._part_sent = part
            self.last_control = f"SYN{part + 1} BROWSE"
            self.leds_dirty = True
            return
        if name in ("MASTER_LEFT", "MASTER_RIGHT"):  # 34.E : famille de patchs, BROWSE tenu
            if self.browsing:
                step = -1 if name == "MASTER_LEFT" else 1
                self._remote.append(remote.family(step))
                self._patch_browsed()
                self.last_control = "SYN family " + ("+" if step > 0 else "-")
                self.leds_dirty = True
            return
        if name == "MASTER_PUSH" and self.browsing:  # 39.B : ranger les patchs du pattern
            self._patterns_store(now)
            return
        if name == "SCENE":  # 35.A : calque du synthé
            self._scene_pressed(shift, now)
            self.leds_dirty = True
            return
        if name == "REC" and self.selector is not None:  # sélection : arme la session
            self._rec_used = True  # pas de boucle de gestes au relâché
            self._toggle_armed()
            return
        if name == "REC":  # bascule au relâché, sauf si l'appui a réglé la longueur
            if self.grid_mode and not shift:  # 43.D : clavier d'essai tant que REC est tenu
                self._grid_rec_press()
            self._rec_used = shift
            if shift:  # SHIFT + REC : boucle coupée ou relancée, dès l'appui
                self._loop_mute(now)
            return
        if "REC" in held and name.startswith("DISPLAY_"):
            self._rec_used = True
            self._loop_length(int(name[-1]) - 1)
            return
        # 35.B : SHIFT + bouton d'écran pose une scène de miss-track et arme la transition ;
        # verrouillée (35.C), les boutons d'écran la posent sans SHIFT
        if name.startswith("DISPLAY_") and self.selector is None and (shift or self.transit_locked):
            self._transit_scene(int(name[-1]) - 1, name)
            return
        if name == "MASTER_PUSH" and self.transit:  # 35.C : verrou, les mains sont libres
            if self.transit_armed:
                self.transit_armed, self.transit_locked = False, True
                self.last_control = "TRKZ LOCK"
                self.leds_dirty = True
            return
        if shift and name == "PLAY":
            self._recalibrate(1)
            return
        if name.startswith("GROUP_") and self.grid_mode:  # 40.B : page, SHIFT : longueur
            self._grid_group(GROUPS.index(name[-1]), shift)
            return
        if shift and name.startswith("GROUP_"):
            self._recalibrate(GROUPS.index(name[-1]) * BLOCK_BARS + 1)
            return
        if shift and name in ("BROWSE_LEFT", "BROWSE_RIGHT") and self.seq_mode:
            if self.vox_on:  # 36.A : échange des deux voix, en ASEQ seulement
                self._vox_swap()
            else:
                self._note("SWAP: no voice B")
            return
        if shift and name in ("BROWSE_LEFT", "BROWSE_RIGHT"):  # sélection de projet
            if self.selector is not None:
                self.selector = None
                self.leds_dirty = True
            else:
                self.open_selection()
            return
        if name == "MASTER_PUSH" and self.selector is not None:
            self._load_selected()
            return
        if name in ("BROWSE_LEFT", "BROWSE_RIGHT"):  # page d'encodeurs
            step = -1 if name == "BROWSE_LEFT" else 1
            # ASEQ : SEQ, VOX, puis les pages de la track, en boucle dans les deux sens
            page = self.faders.page_index
            part = self.synth_part
            if self.grid_app:  # 40.H : la page de la zone ; SETUP n'en a qu'une
                if not self.grid_view:
                    self._remote.append(remote.page(step))
                    self.last_control = f"SEQ {self.grid_label} PAGE"
                elif self.grid_view in (1, 2):  # l'écran dit `TRIG 1/2` : l'autre page TRIG
                    self.grid_view = 3 - self.grid_view
                    self._grid_auto = False
                    self._remote.append(remote.seq_show(self.grid_view))
                    self.last_control = f"SEQ {self.grid_label}"
                self.leds_dirty = True
                return
            elif part is not None:  # mode synthé : la page de la zone
                self._scene_gesture()
                self.perf = False  # une flèche de page quitte la page PERF
                self._remote.append(remote.page(step))
                self.last_control = f"SYN{part + 1} page {'+' if step > 0 else '-'}"
                self.leds_dirty = True
                return
            if self.seq_mode and self.time_page:  # depuis TIME : comme depuis SEQ
                self.time_page, self.seq_page = False, True
            if self.seq_mode and self.seq_page:
                self.seq_page, self.vox_page = False, step > 0
            elif self.seq_mode and self.vox_page:
                self.seq_page, self.vox_page = step < 0, False
            else:
                page = self.faders.cycle(step)  # en boucle
                edge = 0 if step > 0 else self.faders.n_pages - 1
                done = self.seq_mode and page == edge  # le tour fini : retour à SEQ ou à VOX
                self.seq_page, self.vox_page = done and step > 0, done and step < 0
            shown = f"{page + 1}/{self.faders.n_pages}"
            if self.seq_mode and (self.seq_page or self.vox_page):
                shown = "SEQ" if self.seq_page else "VOX"
            self.last_control = f"page {shown}"
            self.leds_dirty = True
            return
        if shift and name in ("TRANSPORT_LEFT", "TRANSPORT_RIGHT") and self.grid_mode:
            # 44 : la page affichée de la track tourne d'un pas, en boucle
            right = name == "TRANSPORT_RIGHT"
            self._remote.append(remote.seq_shift(self.track - 1, self.grid_page, right))
            self.last_control = f"SHIFT {GROUPS[self.grid_page]} {'>' if right else '<'}"
            self.leds_dirty = True
            return
        if name in ("TRANSPORT_LEFT", "TRANSPORT_RIGHT"):  # octave du clavier
            self._shift_octave(-1 if name == "TRANSPORT_LEFT" else 1)
            return
        if name.startswith("GROUP_"):
            self._choose_bank(GROUPS.index(name[-1]))
        elif name == "NAVIGATE":  # 36.A : plus un mode ; tenu en ASEQ, les pads = clavier
            self._seq_down.clear()
        elif name == "PATTERN":
            self._pattern_pressed(now)
        elif name == "PAD_MODE":  # 40.A : KEYS, SHIFT + PAD MODE : SEQ (`MPC` retiré)
            if "DUPLICATE" in held and self.arp_mode:  # 40.C : ce qui joue, figé dans SEQ
                self._grid_freeze(now)
            else:
                self._enter("SEQ" if shift else "KEYS")
        elif name == "GRID":
            i = QUANTIZE_CYCLE.index(self.quantize)
            self.quantize = QUANTIZE_CYCLE[(i + 1) % len(QUANTIZE_CYCLE)]
        elif name == "NOTE_REPEAT" and self.seq_mode:  # notes toujours maintenues en ASEQ
            if "PATTERN" in held:
                self._seq_random(back=shift)
        elif name == "NOTE_REPEAT" and self.arp_mode:
            before = self._loop_settings()
            self._set_hold(not self.arp_hold)
            self._loop_changed(None, "HOLD", before, now)
        elif name == "NOTE_REPEAT":
            if shift:
                self.repeat_locked = not self.repeat_locked
                if not self.repeat_locked:
                    self._repeats.clear()
            else:
                self.repeat_held = True
        elif name.startswith("DISPLAY_") and self.grid_mode:
            self._grid_screen(int(name[-1]) - 1)  # 40.H : ordre des touches du Digitone
        elif name.startswith("DISPLAY_") and (part := self.synth_part) is not None:
            self._zone(int(name[-1]) - 1, part)  # 34.C : zone du synthé
        elif name.startswith("DISPLAY_"):  # plus de divisions aux boutons d'écran (34.B)
            self._focus_menu(int(name[-1]) - 1)
        elif name == "MASTER_PUSH":  # focus à l'entrée suivante, en boucle
            self._focus_menu((self.menu + 1) % len(MENU))
        elif name in MODIFIERS:
            pass
        else:
            return
        self.leds_dirty = True

    def _bounce(self, pad: int, now: int) -> bool:
        """Appui moins de `play.tap_debounce_ms` après le relâché d'une commande (SOLO, SELECT,
        MUTE) sur ce pad : rebond du doigt qui se lève, ignoré."""
        released = self._released_at.get(pad)
        return released is not None and now - released < int(self.cfg.play.tap_debounce_ms * 1e6)

    def _pad(self, pad: int, ev: PadEvent, now: int) -> list[Timed]:
        if pad in self._consumed:  # frappé avec un modificateur : pas de note jusqu'au relâché
            if not ev.pressed:
                self._consumed.discard(pad)
                self._released_at[pad] = now
            return []
        if pad in self._grid_down:  # pad de pas tenu : à l'app jusqu'à son relâché
            return self._grid_pad(pad, ev, now)
        seq_pad = (self.seq_mode or self.grid_mode) and not self._held_buttons & set(MODIFIERS)
        if seq_pad and "NAVIGATE" in self._held_buttons:  # NAVIGATE tenu : le clavier (30.C)
            seq_pad = False
        if seq_pad and self.grid_keys:  # 43.A : REC armé, 43.D : REC tenu, le clavier
            seq_pad = False
        if seq_pad and pad not in self._pressure:  # tenu d'avant l'entrée : sa note, pas un pas
            if self.grid_mode:
                return self._grid_pad(pad, ev, now)
            return self._seq_pad(pad, ev, now)
        if ev.pressed and pad not in self._pressure and self.arp_menu:  # banque de presets
            self._consumed.add(pad)
            self.leds_dirty = True
            if not self._bounce(pad, now):
                self._preset_pad(pad, now)
            return []
        if (
            ev.pressed
            and pad in (1, 2)
            and pad not in self._pressure
            and self.loop is not None
            and "SHIFT" in self._held_buttons
        ):  # SHIFT + pad 1 / 2 : annuler / rétablir, dès qu'une boucle existe
            self._consumed.add(pad)
            if not self._bounce(pad, now):
                self._loop_undo(pad == 1)
            return []
        if ev.pressed and pad not in self._pressure and self._held_buttons & set(MODIFIERS):
            self._consumed.add(pad)
            self.leds_dirty = True
            return self._command(pad, now) if not self._bounce(pad, now) else []
        if ev.pressed:
            was_held = pad in self._pressure
            self._pressure[pad] = ev.pressure
            if pad in self._attacks:
                att = self._attacks[pad]
                att.peak = max(att.peak, ev.pressure)
            elif not was_held:  # pad tenu à la fin d'un repeat : pas de nouvelle frappe
                self._attacks[pad] = _Attack(now, ev.pressure)
                self.leds_dirty = True
                if self.mode == "SYNTH":  # 36.C : une note jouée SCENE tenu est un geste
                    self._scene_gesture()
            else:
                self._loop_pressure(pad, ev.pressure, now)
                self._grid_rec_pressure(pad, ev.pressure, now)
            return self.tick(now)
        # relâché
        out: list[Timed] = []
        if pad in self._attacks:
            out += self._fire(pad, now)
        self._loop_pad_off(pad, now)
        return out + self._release(pad, now) + self._aftertouch(now)

    def _release(self, pad: int, now: int) -> list[Timed]:
        """Relâché d'un pad, de la main ou rejoué par la boucle : sa note s'arrête."""
        self._pressure.pop(pad, None)
        self._chord_pads.discard(pad)
        self._grid_rec_sent.pop(pad, None)
        if (rec := self._grid_rec_notes.pop(pad, None)) is not None:  # 43.A : durée du trig
            self._remote.append(remote.seq_rec_off(*rec))
        out: list[Timed] = []
        if self._repeats.pop(pad, None) is not None:
            self.leds_dirty = True
        if pad in self._arp_notes and not self.arp_hold:  # sans maintien : la note sort
            del self._arp_notes[pad]
            if not self._arp_notes:
                self._arp_clear()
            self.leds_dirty = True
        if pad in self._sounding:
            channel, note, on_at = self._sounding.pop(pad)
            out.append((max(now, on_at + NOTE_OFF_MIN_NS), NoteOff(channel, note)))
            self.leds_dirty = True
        return out

    # --- temps ----------------------------------------------------------------

    def tick(self, now: int) -> list[Timed]:
        """Attaques dont la fenêtre de vélocité est écoulée, coups de repeat à venir."""
        if self._play_origin is None and self.running:
            self._play_origin = now  # le temps de jeu part du premier Start
        if self.selector is not None and self.running:
            self.selector = None  # Start : la sélection se ferme sur le projet en cours
            self._note("transport running: selection closed")
        if self.announce is not None and self.announce[2] is None:
            self.announce = (self.announce[0], self.announce[1], now)
        self._update_phrase()
        if self._poweroff_since is not None and now - self._poweroff_since >= POWEROFF_HOLD_NS:
            self._poweroff_since = None
            self.poweroff = True
        flash = self._arp_flash  # le pad de la note que l'arpège joue : plein le temps du pas
        sounding = flash is not None and flash[1] <= now < flash[2]
        playing = flash[0] if flash is not None and sounding else frozenset()
        if playing != self._arp_lit:
            self._arp_lit = playing
            self.leds_dirty = True
        window = int(self.cfg.velocity.window_ms * 1e6)
        out: list[Timed] = []
        for pad in [p for p, a in self._attacks.items() if now - a.start >= window]:
            if pad in self._attacks:  # `_fire` rappelle `tick` (arpège, repeat) : déjà parti
                out += self._fire(pad, now)
        horizon = now + int(self.cfg.play.horizon_ms * 1e6)
        out += self._patch_tick(now, horizon)
        out += self._seq_tick(now, horizon)
        self._grid_tick(now, window)
        out += self._loop_tick(now, horizon)  # avant l'arpège : il joue leurs réglages
        div = DIVISION_TICKS[self.division]
        for pad, rep in self._repeats.items():
            while (t := self._time_of(rep.next_pos)) is not None and t < horizon:
                vel = velocity(self.cfg.velocity, self._pressure.get(pad, 0))
                gate = self._time_of(rep.next_pos + div * GATE) or t + NOTE_OFF_MIN_NS
                out.append((max(t, now), NoteOn(rep.channel, rep.note, vel)))
                self._j("note", track=rep.channel + 1, note=rep.note, vel=vel, src="repeat")
                out.append((max(gate, now + NOTE_OFF_MIN_NS), NoteOff(rep.channel, rep.note)))
                self.last_played = (self._real(pad), rep.note, vel)
                rep.next_pos += div
        if self._seed_note and (ticks := self.clock.ticks_at(now)) is not None:
            self._seed_note = False  # `play --random` : la tonique entre, comme frappée
            channel, note = self.target(1)
            self._arp_add(1, channel, note, RANDOM_VELOCITY, ticks)
        if self._bar_pending and not self._seq_live:
            self._seq_bar()  # la ligne s'est tue en attendant la mesure : tout de suite
        out += self._arp_tick(now, horizon, div)
        return out + self._aftertouch(now) + self._remote_out(now)

    def _aftertouch(self, now: int) -> list[Timed]:
        """Pression des pads tenus → aftertouch de canal de leur track (slice 10).

        Un pad compte `aftertouch.delay_ms` après sa note, au-dessus de `threshold` : une
        frappe n'en envoie pas. Plusieurs pads sur un canal (clavier) : la pression la plus
        forte. Un message par canal et par `interval_ms`, seulement si la valeur change ;
        le retour à 0 au relâché part tout de suite. Les coups du NOTE REPEAT n'en envoient
        pas (leur pression règle déjà la vélocité)."""
        cfg = self.cfg.aftertouch
        delay, interval = int(cfg.delay_ms * 1e6), int(cfg.interval_ms * 1e6)
        levels: dict[int, int] = {}
        for pad, (channel, _, on_at) in self._sounding.items():
            if now - on_at < delay:
                continue
            span = cfg.full_scale - cfg.threshold
            x = min(1.0, max(0.0, (self._pressure.get(pad, 0) - cfg.threshold) / span))
            levels[channel] = max(levels.get(channel, 0), round(127 * x))
        out: list[Timed] = []
        for channel in sorted(set(levels) | set(self._aftertouch_sent)):
            value = levels.get(channel, 0)
            sent = self._aftertouch_sent.get(channel)
            if sent is None and value == 0:
                continue
            if sent is not None and (value == sent[0] or (value and now - sent[1] < interval)):
                continue
            out.append((now, Aftertouch(channel, value)))
            if value:
                self._aftertouch_sent[channel] = (value, now)
            else:
                del self._aftertouch_sent[channel]
        return out

    def _update_phrase(self) -> None:
        ticks = self.clock.ticks_since_start
        st = None if ticks is None else self.phrase.update(ticks)
        self.phrase_state = st
        if self.journal is not None and ticks is not None and st is not None:
            bar = ticks // TICKS_PER_BAR
            if bar != self._journal_bar:
                self._journal_bar = bar
                bpm = self.clock.bpm_smooth or self.clock.bpm
                self._j(
                    "bar",
                    n=bar + 1,
                    bpm=bpm,
                    phrase=st.phrase,
                    phrase_bar=st.bar,
                    length=st.length,
                )
                self._journal_gesture()  # boucle de gestes passée seule de REC à LOOP
        sig: tuple[object, ...] = (
            () if st is None else (st.blocks_lit, st.blinking, st.half_beat_on)
        )
        if sig != self._phrase_leds:
            self._phrase_leds = sig
            self.leds_dirty = True

    def _time_of(self, position: float) -> int | None:
        late = swing_offset(position, self.swing) + self._groove[0]
        t = self.clock.position_time(position + late)
        return None if t is None else int(t)

    def target(self, pad: int) -> tuple[int, int]:
        """(canal 0-15, note) du pad : note du clavier sur la track sélectionnée (la 16 =
        AUTO CHANNEL). En mode synthé (36.C) : sur le canal de la partie visée."""
        if self.mode == "SYNTH":
            return self.cfg.synth.channels[self.overlay_part] - 1, pad_note(self.layout, pad)
        return self.track - 1, pad_note(self.layout, pad)

    def _fire(self, pad: int, now: int) -> list[Timed]:
        att = self._attacks.pop(pad)
        channel, note = self.target(pad)
        vel = velocity(self.cfg.velocity, att.peak)
        self.last_played = (pad, note, vel)
        self.last_hit = (pad, note, vel, now)
        self._last_note[channel + 1] = note  # 40.B : la note d'un trig posé sur cette track
        chord = self._grid_chords.get(channel + 1)
        capture = self.grid_mode and "NAVIGATE" in self._held_buttons and not self._grid_down
        if capture and chord and self._chord_pads:
            # 46 : frappée pendant que d'autres sont tenues, la note entre dans l'accord
            # des prochains trigs de la track (4 notes au plus, la suivante sonne seulement)
            if note not in chord and len(chord) < remote.SEQ_CHORD_NOTES:
                chord.append(note)
            self.last_control = f"SEQ CHORD {len(chord)}"
        else:  # une note seule, ou la première d'un nouvel accord
            self._grid_chords[channel + 1] = [note]
        if capture:
            self._chord_pads.add(pad)
        if self.grid_mode and self._grid_down:  # 40.H : pad de pas tenu + NAVIGATE + clavier
            self._grid_chord(note)
        elif self.grid_mode and self.grid_rec:  # 43.A : la note va aussi à la séquence
            self._grid_rec_notes[pad] = (channel, note)
            self._remote.append(remote.seq_rec_on(channel, note, vel))
        ticks = self.clock.ticks_at(att.start)  # instant de la frappe, pas de la fin de fenêtre
        if ticks is None:  # transport arrêté : immédiat, pas de repeat
            self._sounding[pad] = (channel, note, now)
            return self._journal_out([(now, NoteOn(channel, note, vel))], "mk2")
        here = self.clock.ticks_at(now) or ticks  # position où le geste prend effet
        if self.arp_mode:  # la note entre dans l'arpège au lieu de sonner
            self._arp_add(pad, channel, note, vel, ticks)
            self._loop_pad_on(pad, "arp", channel, note, vel, att.peak, here, ticks)
            return self.tick(now)
        if self.repeat_active:
            pos, _ = nearest(ticks, DIVISION_TICKS[self.division])
            self._repeats[pad] = _Repeat(channel, note, pos)
            self._loop_pad_on(pad, "repeat", channel, note, vel, att.peak, here, pos)
            return self.tick(now)
        target = now
        sounds = here  # position où la note sonne : le pas visé si elle est retardée
        self.last_decision = f"frappe {ticks:.1f} ticks, Qoff"
        if self.quantize != "off":
            pos, immediate = nearest(ticks, GRID_TICKS[self.quantize])
            t = self._time_of(pos)
            if not immediate and t is not None:
                target = max(now, t)
                sounds = max(here, pos)
            ms = (ticks - pos) * (self.clock.period_ns or 0) / 1e6
            verdict = "immédiat" if immediate else "retardé"
            self.last_decision = f"frappe {ticks:.1f} -> pas {pos:.0f} ({ms:+.0f} ms) {verdict}"
        self._sounding[pad] = (channel, note, target)
        self._loop_pad_on(pad, "note", channel, note, vel, att.peak, sounds, sounds)
        return self._journal_out([(target, NoteOn(channel, note, vel))], "mk2")

    # --- sorties ----------------------------------------------------------------

    def status(self) -> str:
        q = "Qoff" if self.quantize == "off" else f"Q{self.quantize[2:]}"
        rep = f"  R{self.division}{'*' if self.repeat_locked else ''}" if self.repeat_active else ""
        return f"{track_label(self.track)}  {q}  SW{self.swing}{rep}"

    def _pad_full(self, pad: int) -> tuple[RGB, bool]:
        """Couleur pleine du pad et s'il est allumé au repos (hors gamme du clavier éteint)."""
        layout = self.layout
        return pad_color(self.cfg, layout, pad), in_scale(layout, pad)

    def leds(self) -> LedState:
        dim = self.cfg.leds.dim
        lit = set(self._attacks) | set(self._sounding) | set(self._repeats)
        lit = {self._real(p) for p in lit}  # gestes rejoués par la boucle : leur pad d'origine
        # en fond, l'arpège ne marque pas les pads d'un autre mode
        arp_pads = {self._real(p) for p in self._arp_notes} if self.arp_mode else set()
        held = self._held_buttons
        pads: list[RGB] = [(0, 0, 0)] * N_PADS
        slots, shown = self.arp_slots(), self.arp_preset_shown
        st = self.phrase_state
        beat = st is None or st.half_beat_on  # ce qui attend la mesure clignote au temps
        seq_shown = self.seq_slot_shown
        seq_wait = None if self._seq_pending is None else self._seq_pending[0].slot
        for index in range(N_PADS):
            pad = pad_label(index)
            track = self.cfg.track_colors[pad]  # modificateur tenu : pad n = track n
            auto = pad == self.cfg.midi.auto_channel
            if "MUTE" in held:  # 40.K : séquences `SEQ` ouvertes en couleur, mutées éteintes
                pads[index] = (0, 0, 0) if auto or pad in self.seq_muted else track
            elif "SELECT" in held:
                pads[index] = track if pad == self.track else (0, 0, 0)
            elif "SOLO" in held:  # le groupe en vert, le reste en bleu faible
                on = pad in self._latched
                pads[index] = self.cfg.leds.perform_on if on else self.cfg.leds.perform_idle
            elif self.seq_mode and self.arp_menu:
                # banque de séquences : occupé faible, en cours plein, rappel en attente clignotant
                if pad in self.seq_user:
                    full = self.cfg.leds.preset
                    if pad == seq_wait:
                        pads[index] = full if beat else (0, 0, 0)
                    else:
                        pads[index] = full if pad == seq_shown else scale(full, dim)
            elif self.grid_mode and not self.grid_keys:
                # 40.B : trig plein, pas vide faible, au-delà éteint, pas lu blanc
                page = self.grid_state
                step = pad_step(pad)
                color = self.cfg.track_colors[self.track]
                if page is None or page.steps[step] == remote.STEP_BEYOND:
                    pads[index] = (0, 0, 0)
                elif page.head == page.page * remote.SEQ_PAGE_STEPS + step:
                    pads[index] = (LED_MAX, LED_MAX, LED_MAX)
                else:
                    state = page.steps[step]
                    if state == remote.STEP_LOCKED:  # trig verrouillé : éclairci vers le blanc
                        pads[index] = (
                            (color[0] + LED_MAX) // 2,
                            (color[1] + LED_MAX) // 2,
                            (color[2] + LED_MAX) // 2,
                        )
                    else:
                        pads[index] = color if state == remote.STEP_TRIG else scale(color, dim)
            elif self.seq_mode and "NAVIGATE" not in held:
                # les 16 pas, à la couleur de la track ; NAVIGATE tenu : le clavier
                step = pad_step(pad)
                color = self.cfg.track_colors[self.vox_lead if self.vox_on else self.track]
                # seconde voix (30.G) : le coup de B à cette position, à la couleur de sa track
                answer = self.vox_on and step < self.seq.length
                answer = answer and voice.shows(self.seq, self.vox, step, cut=True)
                other = self.cfg.track_colors[self.vox_track or self.track]
                if step >= self.seq.length:
                    pads[index] = (0, 0, 0)
                elif step == self._seq_cursor and self.running:  # pas en cours de lecture
                    pads[index] = (LED_MAX, LED_MAX, LED_MAX)
                elif self.vox_page:  # page VOX : B en clair, coupé faible, A en retrait
                    linked = {self._held_step(p) for p in self._seq_down}
                    if answer and voice.source_step(self.seq, self.vox, step) in linked:
                        pads[index] = (LED_MAX, LED_MAX, LED_MAX)  # vient du pas tenu
                    elif answer:
                        pads[index] = scale(other, dim) if self.vox.cuts[step] else other
                    else:
                        pads[index] = scale(color, dim) if self.seq.on[step] else (0, 0, 0)
                elif not self.seq.on[step] and answer and not self.vox.cuts[step]:
                    pads[index] = scale(other, SEQ_ACCENT)  # pas éteint où B joue
                elif not self.seq.on[step]:
                    pads[index] = scale(color, dim)
                else:  # accent (X, R, T) : blanc, en retrait du pas lu
                    accent = scale((LED_MAX, LED_MAX, LED_MAX), SEQ_ACCENT)
                    pads[index] = accent if accented(self.seq.typ[step]) else color
            elif self.arp_menu:  # banque de presets : occupé faible, courant plein, vide éteint
                slot = slots[pad - 1]
                if slot is not None:
                    full = self.cfg.leds.preset
                    pads[index] = full if slot[0] == shown else scale(full, dim)
            elif self.arp_mode and pad in self._arp_lit:  # la note que l'arpège joue
                pads[index] = self._pad_full(pad)[0]
            elif pad in arp_pads:  # pad de l'arpège : éteint tant que sa note ne joue pas
                pads[index] = (0, 0, 0)
            else:
                full, rest = self._pad_full(pad)
                pads[index] = full if pad in lit else scale(full, dim if rest else 0)
        if self.grid_mode:  # 40.B : GROUP = pages de la séquence
            groups = self._grid_groups(beat)
        elif st is not None:  # un bouton de plus toutes les 8 mesures, les passés fixes
            color = self.cfg.leds.phrase
            groups = [color if g < st.blocks_lit else (0, 0, 0) for g in range(len(GROUPS))]
            # bloc en cours : clignote au temps, orange la dernière mesure avant un cap
            now_color = self.cfg.leds.phrase_warn if st.blinking else color
            groups[st.blocks_lit - 1] = now_color if st.half_beat_on else (0, 0, 0)
        else:  # arrêté : la banque courante seule allumée (slice 9)
            groups = [(0, 0, 0)] * len(GROUPS)
            if self.bank is not None:
                groups[self.bank] = self.cfg.leds.bank
        low = round(LED_MAX * dim)
        snap = self.seq_mode and self._snap is not None
        if self.loop is None or self.loop_state == "off":
            rec = 0
        elif self.loop_state == "play":
            rec = low
        elif self.loop_armed:  # armée : clignote au temps jusqu'au départ
            rec = LED_MAX if st is not None and st.half_beat_on else 0
        else:
            rec = LED_MAX
        if self.grid_mode:  # 43.A : pleine REC armé dans la séquence, faible sinon
            rec = LED_MAX if self.grid_rec or "REC" in held else low
        if self.selector is not None:  # sélection : la session du projet choisi est armée
            entry = self.selector.current
            rec = LED_MAX if entry is not None and entry.name in self.armed else 0
        arp_held = self.arp_mode and self.arp_hold
        buttons = {
            "REC": rec,
            "GRID": LED_MAX if self.quantize != "off" else 0,
            "NOTE_REPEAT": LED_MAX if self.repeat_active or arp_held else 0,
            # 36.A : chaque bouton d'entrée plein dans son mode ; PATTERN clignote au temps
            # tant qu'un arpège ou une séquence joue en fond
            "PATTERN": LED_MAX if self.arp_mode or (self.background and beat) else low,
            "NAVIGATE": LED_MAX
            if "NAVIGATE" in held
            else low
            if self.seq_mode or self.grid_mode
            else 0,
            # capture d'ASEQ : allumée tant qu'elle existe, clignote en attendant son retour
            "DUPLICATE": LED_MAX
            if (snap and (beat or not self._snap_back)) or self._grid_copy is not None
            else low
            if self.grid_mode
            else 0,
            "SWING": LED_MAX if self.swing > 50 or (self.seq_mode and self.time_page) else 0,
            "PLAY": LED_MAX if st is not None and st.half_beat_on else 0,  # au tempo
            "PAD_MODE": LED_MAX if self.mode in ("KEYS", "SEQ") else low,
            "SCENE": LED_MAX if self.overlay_on else low,  # mode synthé
        }
        for name in MODIFIERS:
            buttons[name] = LED_MAX if name in held else low
        for name in ("BROWSE_LEFT", "BROWSE_RIGHT"):  # cyclent : toujours disponibles
            buttons[name] = LED_MAX if name in held else low
        # 34.E : BROWSE disponible sur le synthé, flèches du maître tant qu'il est tenu
        buttons["BROWSE"] = LED_MAX if self.browsing else low  # 47 : dans tous les modes
        for name in ("MASTER_LEFT", "MASTER_RIGHT"):
            buttons[name] = (LED_MAX if name in held else low) if self.browsing else 0
        buttons["STEP"] = LED_MAX if self.filling else low  # `FILL` des séquences `SEQ`
        # 45 : TEMPO disponible quand `mr-brain` tient l'horloge, plein verrouillé
        buttons["TEMPO"] = LED_MAX if self.tempo_locked else low if self.tempo is not None else 0
        # 41 : AUTO WRITE disponible sur le synthé, plein tant que la visée est tenue
        available = low if self.synth_part is not None else 0
        buttons["AUTO_WRITE"] = LED_MAX if self.aiming else available
        if self.synth_part is not None:  # 38 : CONTROL tenu + encodeur, le `Ctrl` de l'app
            buttons["CONTROL"] = LED_MAX if "CONTROL" in held else low
        # octave du clavier : pleine du côté où l'on est décalé
        buttons["TRANSPORT_LEFT"] = LED_MAX if self.octave < 0 else low
        buttons["TRANSPORT_RIGHT"] = LED_MAX if self.octave > 0 else low
        if self.transit:  # 35.B : les 8 types de scène, la dernière posée pleine
            for i in range(len(transit.SCENES)):
                buttons[f"DISPLAY_{i + 1}"] = LED_MAX if i == self.transit_scene else low
        elif self.grid_mode:  # 40.H : TRIG, puis les zones du synthé sur ses tracks
            synth = self.grid_part is not None
            buttons["DISPLAY_1"] = LED_MAX if self.grid_view else low
            for i in range(1, len(GRID_SCREENS)):
                glow = LED_MAX if i == self.grid_zone and not self.grid_view else low
                buttons[f"DISPLAY_{i + 1}"] = glow if synth else 0
            if not synth:  # 40.I : 7 et 8 = les pages de CC de la track, l'affichée pleine
                for rank in range(min(self.faders.n_pages, len(GRID_SCREENS) - GRID_TRACK_PAGES)):
                    here = rank == self.faders.page_index and not self.grid_view
                    buttons[f"DISPLAY_{GRID_TRACK_PAGES + rank + 1}"] = LED_MAX if here else low
        elif self.synth_part is not None:  # 34.C : les 8 zones du synthé, la choisie pleine
            for i in range(len(SYNTH_SCREENS)):
                chosen = i == self.zone or (i == 0 and self.perf)
                buttons[f"DISPLAY_{i + 1}"] = LED_MAX if chosen else low
        else:
            for i in range(len(MENU)):
                buttons[f"DISPLAY_{i + 1}"] = LED_MAX if i == self.menu else low
        self.leds_dirty = False
        return LedState(pads=pads, groups=groups, buttons=buttons)
