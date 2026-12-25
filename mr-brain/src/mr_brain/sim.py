"""MK2 simulée (slice 32.B) : une fenêtre et le clavier du Mac à la place de la MK2.

`SimPanel` est pur : il traduit touches, clics et molette en évènements de la
MK2 (`PadEvent`, `ButtonEvent`, `EncoderEvent`) et se teste sans fenêtre.
`SimSurface` l'habille avec pygame (extra `sim` de pyproject.toml) et réalise
`surface.Surface`.

Les touches sont lues à leur place physique (scancodes USB), nommées ici par
leur légende AZERTY. Pads à gauche, encodeurs à droite : un pad tenu d'une
main, un encodeur tourné de l'autre.
"""

from __future__ import annotations

import time
from dataclasses import dataclass
from typing import TYPE_CHECKING, Any, Literal

from mr_brain import display
from mr_brain.hid_mk2 import (
    BUTTONS,
    ENCODER_RANGE,
    GROUPS,
    LED_MAX,
    MASTER_RANGE,
    N_ENCODERS,
    N_PADS,
    ButtonEvent,
    EncoderEvent,
    Event,
    LedState,
    PadEvent,
    pad_label,
)

if TYPE_CHECKING:
    from mr_brain.engine import Engine

# --- Clavier : scancodes USB (place physique), légendes AZERTY -------------------

PAD_KEYS: tuple[tuple[int, str], ...] = (
    (30, "&"), (31, "é"), (32, '"'), (33, "'"),  # pads 13 à 16 (index 0 à 3)
    (20, "A"), (26, "Z"), (8, "E"), (21, "R"),  # pads 9 à 12
    (4, "Q"), (22, "S"), (7, "D"), (9, "F"),  # pads 5 à 8
    (29, "W"), (27, "X"), (6, "C"), (25, "V"),  # pads 1 à 4
)  # fmt: skip
ENCODER_UP_KEYS: tuple[tuple[int, str], ...] = (
    (23, "T"), (28, "Y"), (24, "U"), (12, "I"), (18, "O"), (19, "P"), (47, "^"), (48, "$"),
)  # fmt: skip
ENCODER_DOWN_KEYS: tuple[tuple[int, str], ...] = (
    (10, "G"), (11, "H"), (13, "J"), (14, "K"), (15, "L"), (51, "M"), (52, "ù"), (49, "`"),
)  # fmt: skip
ENCODER_DOWN_ALIASES: dict[int, int] = {50: 49}  # clavier ISO : même touche, autre code
DISPLAY_KEYS: tuple[tuple[int, str], ...] = (
    (34, "("), (35, "§"), (36, "è"), (37, "!"), (38, "ç"), (39, "à"), (45, ")"), (46, "-"),
)  # fmt: skip
BUTTON_KEYS: dict[int, tuple[str, str]] = {
    43: ("PAD_MODE", "Tab"),
    5: ("PATTERN", "B"),
    17: ("NAVIGATE", "N"),
    16: ("DUPLICATE", ","),
    54: ("NOTE_REPEAT", ";"),
    55: ("SELECT", ":"),
    56: ("MUTE", "="),
    42: ("ERASE", "Ret"),
    225: ("SHIFT", "Maj"),
    229: ("SHIFT", "Maj"),
    40: ("MASTER_PUSH", "Ent"),
    81: ("TRANSPORT_LEFT", "bas"),  # octave du clavier
    82: ("TRANSPORT_RIGHT", "haut"),
    53: ("BROWSE_LEFT", "@"),  # pages d'encodeurs : les deux touches du bord gauche
    100: ("BROWSE_RIGHT", "<"),
    41: ("SWING", "Ech"),  # page TIME d'ASEQ
}
# Raccourcis de la fenêtre : un geste de la MK2 à plusieurs boutons, joué d'un coup.
# (nom, touche écrite, boutons tenus dans l'ordre, bouton frappé)
MACROS: tuple[tuple[str, str, tuple[str, ...], str], ...] = (
    ("RAND", "Ctrl", ("PATTERN",), "NOTE_REPEAT"),
    ("PREV", "M+Ctrl", ("SHIFT", "PATTERN"), "NOTE_REPEAT"),
)
KEY_RAND = 224  # Ctrl gauche ; avec Maj tenue, le moteur y lit `PREV`
KEY_MASTER_LEFT = 80
KEY_MASTER_RIGHT = 79
KEY_TRANSPORT = 44  # Espace
KEYS_HARD = (226, 230)  # Alt : frappe forte

ENCODER_STEP = 8  # unités brutes par pas d'une touche tenue (1024 par tour)
ENCODER_REPEAT_NS = 30_000_000  # un pas toutes les 30 ms : 267 unités / s
WHEEL_STEP = 24  # un cran de molette : une valeur à choix (arp.raw_per_choice)
HARD_PRESSURE = 4095

# --- Disposition de la fenêtre -----------------------------------------------------

SCALE = 2
SCREEN_W = display.WIDTH * SCALE
SCREEN_H = display.HEIGHT * SCALE
MARGIN = 10
SCREEN_Y = 44
SCREEN_X = (MARGIN, MARGIN + SCREEN_W + 20)
WIDTH = SCREEN_X[1] + SCREEN_W + MARGIN
LOWER_Y = 250
HEIGHT = 650

Kind = Literal["button", "pad", "encoder", "macro"]


@dataclass(frozen=True, slots=True)
class Target:
    kind: Kind
    key: str | int  # nom du bouton, index du pad, index de l'encodeur (0 = maître)


Rect = tuple[int, int, int, int]


class SimError(Exception):
    """Fenêtre impossible à ouvrir (pygame absent)."""


# Boutons rangés comme sur la MK2 : les blocs de gauche par rangées, la colonne des modes
# le long des pads. Un bouton absent de ces tables est posé en dessous.
BUTTON_ROWS: tuple[tuple[int, tuple[str, ...]], ...] = (
    (LOWER_Y, ("CONTROL", "STEP", "BROWSE", "SAMPLING")),
    (LOWER_Y + 36, ("BROWSE_LEFT", "BROWSE_RIGHT", "ALL", "AUTO_WRITE")),
    (LOWER_Y + 90, ("VOLUME", "SWING", "TEMPO", "NOTE_REPEAT")),
    (LOWER_Y + 126, ("MASTER_LEFT", "MASTER_RIGHT", "ENTER", "MASTER_PUSH")),
    (LOWER_Y + 180, ("RESTART", "TRANSPORT_LEFT", "TRANSPORT_RIGHT", "GRID")),
    (LOWER_Y + 216, ("PLAY", "REC", "ERASE", "SHIFT")),
)
MODE_COLUMN = (
    *("SCENE", "PATTERN", "PAD_MODE", "NAVIGATE"),
    *("DUPLICATE", "SELECT", "SOLO", "MUTE"),
)
SECTIONS = (
    (LOWER_Y + 76, "MASTER"),
    (LOWER_Y + 166, "TRANSPORT"),
    (LOWER_Y + 256, "ASEQ : hasard (la ligne ; page VOX : la voix B)"),
)
MACRO_Y = LOWER_Y + 270
SPARE_Y = LOWER_Y + 306
BUTTON_W, BUTTON_PITCH = 100, 106
# Noms écrits sur les boutons : ce qu'ils font ici, quand l'identifiant est trop long.
BUTTON_NAMES = {
    "BROWSE_LEFT": "PAGE <",
    "BROWSE_RIGHT": "PAGE >",
    "TRANSPORT_LEFT": "OCT -",
    "TRANSPORT_RIGHT": "OCT +",
    "MASTER_LEFT": "M <",
    "MASTER_RIGHT": "M >",
    "MASTER_PUSH": "M PUSH",
    "NOTE_REPEAT": "NOTE REP",
    "AUTO_WRITE": "AUTO WR",
}


def _layout() -> dict[Target, Rect]:
    rects: dict[Target, Rect] = {}
    for k in range(N_ENCODERS):
        x = SCREEN_X[k // 4] + (k % 4) * (SCREEN_W // 4)
        rects[Target("button", f"DISPLAY_{k + 1}")] = (x + 2, MARGIN, SCREEN_W // 4 - 4, 28)
        rects[Target("encoder", k + 1)] = (x + 2, SCREEN_Y + SCREEN_H + 6, SCREEN_W // 4 - 4, 56)
    for y, names in BUTTON_ROWS:
        for i, name in enumerate(names):
            rects[Target("button", name)] = (MARGIN + i * BUTTON_PITCH, y, BUTTON_W, 30)
    for i, name in enumerate(MODE_COLUMN):
        rects[Target("button", name)] = (598, LOWER_Y + i * 45, 94, 39)
    for i, (name, *_) in enumerate(MACROS):
        rects[Target("macro", name)] = (MARGIN + i * BUTTON_PITCH, MACRO_Y, BUTTON_W, 30)
    placed = {str(t.key) for t in rects}
    spare = [b for b in BUTTONS if b not in placed and not b.startswith("GROUP_")]
    for i, name in enumerate(spare):
        rects[Target("button", name)] = (
            MARGIN + (i % 4) * BUTTON_PITCH, SPARE_Y + (i // 4) * 36, BUTTON_W, 30,
        )  # fmt: skip
    rects[Target("encoder", 0)] = (440, LOWER_Y, 150, 70)
    for g, letter in enumerate(GROUPS):
        rects[Target("button", f"GROUP_{letter}")] = (
            440 + (g % 4) * 38, LOWER_Y + 90 + (g // 4) * 42, 34, 36,
        )  # fmt: skip
    for index in range(N_PADS):
        rects[Target("pad", index)] = (700 + (index % 4) * 90, LOWER_Y + (index // 4) * 90, 84, 84)
    return rects


class SimPanel:
    """État de la MK2 simulée : qui tient quoi, et les évènements qui en sortent."""

    def __init__(self, pressure: int) -> None:
        self.pressure = pressure
        self.rects = _layout()
        self.labels: dict[Target, str] = {}
        self._keys: dict[int, Target] = {}
        self._turn_keys: dict[int, tuple[int, int]] = {}  # scancode → (encodeur, sens)
        for index, (code, label) in enumerate(PAD_KEYS):
            self._bind(code, Target("pad", index), label)
        for k, (code, label) in enumerate(DISPLAY_KEYS):
            self._bind(code, Target("button", f"DISPLAY_{k + 1}"), label)
        for code, (name, label) in BUTTON_KEYS.items():
            self._bind(code, Target("button", name), label)
        for k in range(N_ENCODERS):
            up, down = ENCODER_UP_KEYS[k], ENCODER_DOWN_KEYS[k]
            self._turn_keys[up[0]] = (k + 1, 1)
            self._turn_keys[down[0]] = (k + 1, -1)
            self.labels[Target("encoder", k + 1)] = f"{down[1]} {up[1]}"
        for alias, code in ENCODER_DOWN_ALIASES.items():
            self._turn_keys[alias] = self._turn_keys[code]
        self.labels[Target("encoder", 0)] = "< >"
        for n, name in enumerate(("ALL", "AUTO_WRITE"), 1):  # étiquettes de la MK2 (slice 33)
            self.labels[Target("button", name)] = f"SYN {n}"
        for name, label, *_ in MACROS:
            self.labels[Target("macro", name)] = label
        self._keys[KEY_RAND] = Target("macro", MACROS[0][0])
        self._holders: dict[Target, set[str]] = {}
        self._turning: dict[int, int] = {}  # scancode tenu → heure du prochain pas
        self._raw = [0] * (N_ENCODERS + 1)
        self._mouse: Target | None = None
        self._hard = 0  # touches Alt tenues
        self._transport = False
        self.dirty = True

    def _bind(self, code: int, target: Target, label: str) -> None:
        self._keys[code] = target
        self.labels[target] = label

    # --- lecture -------------------------------------------------------------

    def held(self, target: Target) -> bool:
        return bool(self._holders.get(target))

    def hit(self, x: int, y: int) -> Target | None:
        for target, (rx, ry, rw, rh) in self.rects.items():
            if rx <= x < rx + rw and ry <= y < ry + rh:
                return target
        return None

    def take_transport(self) -> bool:
        """Vrai une fois par appui sur Espace."""
        asked, self._transport = self._transport, False
        return asked

    # --- entrées -------------------------------------------------------------

    def key(self, scancode: int, down: bool, now_ns: int) -> list[Event]:
        if scancode in KEYS_HARD:
            self._hard += 1 if down else -1
            return []
        if scancode == KEY_TRANSPORT:
            self._transport = self._transport or down
            return []
        if scancode in (KEY_MASTER_LEFT, KEY_MASTER_RIGHT):
            return [self._turn(0, 1 if scancode == KEY_MASTER_RIGHT else -1)] if down else []
        if scancode in self._turn_keys:
            if not down:
                self._turning.pop(scancode, None)
                return []
            if scancode in self._turning:  # répétition du système : déjà tenue
                return []
            self._turning[scancode] = now_ns + ENCODER_REPEAT_NS
            index, sign = self._turn_keys[scancode]
            return [self._turn(index, sign * ENCODER_STEP)]
        target = self._keys.get(scancode)
        return [] if target is None else self._hold(target, f"key{scancode}", down)

    def mouse(self, x: int, y: int, button: int, down: bool) -> list[Event]:
        """Bouton 1 : appui le temps du clic. Bouton 3 : tenu jusqu'au clic suivant."""
        if button == 1:
            if down:
                target = self.hit(x, y)
                if target is None:
                    return []
                if target.kind == "encoder":  # clic sur le maître : son appui
                    if target.key != 0:
                        return []
                    target = Target("button", "MASTER_PUSH")
                self._mouse = target
                return self._hold(target, "mouse", True)
            target, self._mouse = self._mouse, None
            return [] if target is None else self._hold(target, "mouse", False)
        if button == 3 and down:
            target = self.hit(x, y)
            if target is None or target.kind == "encoder":
                return []
            return self._hold(target, "latch", "latch" not in self._holders.get(target, set()))
        return []

    def wheel(self, x: int, y: int, notches: int) -> list[Event]:
        target = self.hit(x, y)
        if target is None or target.kind != "encoder" or notches == 0:
            return []
        index = int(target.key)
        return [self._turn(index, notches if index == 0 else notches * WHEEL_STEP)]

    def tick(self, now_ns: int) -> list[Event]:
        """Pas des encodeurs dont la touche reste tenue."""
        events: list[Event] = []
        for scancode, due in self._turning.items():
            index, sign = self._turn_keys[scancode]
            while due <= now_ns:
                events.append(self._turn(index, sign * ENCODER_STEP))
                due += ENCODER_REPEAT_NS
            self._turning[scancode] = due
        return events

    # --- cuisine -------------------------------------------------------------

    def _turn(self, index: int, delta: int) -> EncoderEvent:
        span = MASTER_RANGE if index == 0 else ENCODER_RANGE
        self._raw[index] = (self._raw[index] + delta) % span
        self.dirty = True
        return EncoderEvent(index, delta, self._raw[index])

    def _hold(self, target: Target, source: str, down: bool) -> list[Event]:
        holders = self._holders.setdefault(target, set())
        was = bool(holders)
        if down:
            holders.add(source)
        else:
            holders.discard(source)
        if bool(holders) == was:
            return []
        self.dirty = True
        if target.kind == "macro":  # tout le geste à l'appui, rien au relâché
            if not down:
                return []
            _, _, held, hit = next(m for m in MACROS if m[0] == target.key)
            chord = [*held, hit]
            return [
                *(ButtonEvent(name, True) for name in chord),
                *(ButtonEvent(name, False) for name in reversed(chord)),
            ]
        if target.kind == "pad":
            pressure = HARD_PRESSURE if self._hard > 0 else self.pressure
            return [PadEvent(int(target.key), down, pressure if down else 0)]
        return [ButtonEvent(str(target.key), down)]


# --- Fenêtre ---------------------------------------------------------------------

HELP = (
    "Touches en clair sur chaque commande   |   Espace = transport   Alt = frappe forte   "
    "clic droit = tenu   molette = encodeur"
)
CAP = (236, 232, 214)  # touche du clavier : pastille claire, lisible sur toute LED
HINT_INK = (255, 200, 0)


def hint(engine: Engine) -> str:
    """Ce qu'on peut faire maintenant, dit en touches : la ligne d'aide du bas de la fenêtre."""
    if engine.selector is not None:
        return "Projet : flèches gauche / droite pour choisir, Entrée pour charger"
    if engine.aseq:
        if engine.vox_page and engine.vox_track is None:
            page = "page VOX : tenir T (TRK) fait entrer la voix B, G la retire"
        elif engine.vox_page:
            page = "page VOX : Ctrl = voix B au hasard, Y RHY, U DLY, I MEL   Maj + N échange"
        elif engine.time_page:
            page = "page TIME : Y GRV et U AMT le groove, I SRC lance les accidents"
        elif engine.seq_page:
            page = "page SEQ : Ctrl = ligne au hasard, Maj + Ctrl = la précédente, pad = pas"
        else:
            page = "page de la track"
        return f"ASEQ, {page}   |   pages : @ et < (SEQ, VOX, track), Ech (TIME)"
    if engine.arp:
        return (
            "ARPG : ; pour le maintien, une touche de pad pour la note, puis N = ASEQ "
            "(le séquenceur)   |   B tenu : réglages de l'arpège"
        )
    return (
        "Pour le séquenceur : B (ARPG), ; (maintien), une touche de pad, N (ASEQ)   |   "
        "clic SYN 1 ou SYN 2 : jouer miss-tables   |   Espace : transport"
    )


FLIP_NS = 16_000_000  # fenêtre redessinée au plus 60 fois par seconde


class SimSurface:
    """La fenêtre : réalise `surface.Surface`, plus `closed` et `take_transport`."""

    def __init__(self, pressure: int) -> None:
        try:
            import pygame
        except ImportError as exc:
            raise SimError(
                "pygame absent : installer l'extra `sim` (pip install -e '.[sim]')"
            ) from exc
        self._pg: Any = pygame
        pygame.display.init()
        pygame.font.init()
        self._win = pygame.display.set_mode((WIDTH, HEIGHT))
        pygame.display.set_caption("mr-brain : MK2 simulée")
        self._font = pygame.font.SysFont("menlo,dejavusansmono,courier", 11)
        self._cap_font = pygame.font.SysFont("menlo,dejavusansmono,courier", 12, bold=True)
        self.hint = ""  # aide du moment (`hint(engine)`), écrite par la boucle de `play`
        self.panel = SimPanel(pressure)
        self.closed = False
        self._leds = LedState.off()
        self._screens: list[Any] = [None, None]
        self._last_flip = 0

    def take_transport(self) -> bool:
        return self.panel.take_transport()

    def poll(self, timeout_ms: int = 1) -> list[Event]:
        pg = self._pg
        now = time.perf_counter_ns()
        events: list[Event] = []
        for ev in pg.event.get():
            if ev.type == pg.QUIT:
                self.closed = True
            elif ev.type in (pg.KEYDOWN, pg.KEYUP):
                events += self.panel.key(ev.scancode, ev.type == pg.KEYDOWN, now)
            elif ev.type in (pg.MOUSEBUTTONDOWN, pg.MOUSEBUTTONUP):
                x, y = ev.pos
                events += self.panel.mouse(x, y, ev.button, ev.type == pg.MOUSEBUTTONDOWN)
            elif ev.type == pg.MOUSEWHEEL:
                x, y = pg.mouse.get_pos()
                events += self.panel.wheel(x, y, ev.y)
        events += self.panel.tick(now)
        if self.panel.dirty and now - self._last_flip >= FLIP_NS:
            self._draw()
            self._last_flip = now
        if not events:
            time.sleep(timeout_ms / 1000)
        return events

    def send_leds(self, leds: LedState) -> None:
        self._leds = leds
        self.panel.dirty = True

    def show(self, screen: int, frame: bytes) -> None:
        from PIL import Image

        image = Image.frombytes("1", (display.WIDTH, display.HEIGHT), frame).convert("RGB")
        image = image.resize((SCREEN_W, SCREEN_H), Image.Resampling.NEAREST)
        self._screens[screen] = self._pg.image.frombuffer(image.tobytes(), image.size, "RGB")
        self.panel.dirty = True

    def close(self) -> None:
        self._pg.quit()

    # --- dessin --------------------------------------------------------------

    def _text(self, text: str, x: int, y: int, color: tuple[int, int, int]) -> None:
        self._win.blit(self._font.render(text, True, color), (x, y))

    def _cap(self, text: str, x: int, y: int, right: bool = False) -> None:
        """Touche du clavier, en pastille. `right` : `x` est son bord droit."""
        if not text:
            return
        image = self._cap_font.render(text, True, (20, 20, 20))
        width = image.get_width() + 8
        left = x - width if right else x
        self._pg.draw.rect(self._win, CAP, (left, y, width, 16), border_radius=3)
        self._win.blit(image, (left + 4, y + 1))

    def _color(self, target: Target) -> tuple[int, int, int]:
        if target.kind == "pad":
            rgb = self._leds.pads[int(target.key)]
            return rgb if any(rgb) else (36, 36, 36)
        name = str(target.key)
        if name.startswith("GROUP_"):
            rgb = self._leds.groups[GROUPS.index(name[-1])]
            return rgb if any(rgb) else (36, 36, 36)
        level = 40 + 180 * self._leds.buttons.get(name, 0) // LED_MAX
        return (level, level, level)

    def _draw(self) -> None:
        pg, win, panel = self._pg, self._win, self.panel
        win.fill((16, 16, 16))
        for s, surf in enumerate(self._screens):
            pg.draw.rect(win, (0, 0, 0), (SCREEN_X[s], SCREEN_Y, SCREEN_W, SCREEN_H))
            if surf is not None:
                win.blit(surf, (SCREEN_X[s], SCREEN_Y))
        for y, title in SECTIONS:
            self._text(title, MARGIN, y, (110, 110, 110))
        for target, rect in panel.rects.items():
            x, y, w, h = rect
            label = panel.labels.get(target, "")
            if target.kind == "encoder":  # touche de gauche : moins ; de droite : plus
                cx, cy = x + w // 2, y + h // 2 - 4
                pg.draw.circle(win, (90, 90, 90), (cx, cy), 18, 2)
                name = "MASTER" if target.key == 0 else str(target.key)
                self._text(name, cx - 3 * len(name), cy - 6, (150, 150, 150))
                down, _, up = label.partition(" ")
                self._cap(down, cx - 26, cy - 8, right=True)
                self._cap(up, cx + 26, cy - 8)
                continue
            color = self._color(target)
            pg.draw.rect(win, color, rect, border_radius=4)
            if panel.held(target):
                pg.draw.rect(win, HINT_INK, rect, 3, border_radius=4)
            ink = (0, 0, 0) if sum(color) > 380 else (220, 220, 220)
            if target.kind == "pad":
                self._text(str(pad_label(int(target.key))), x + 5, y + 4, ink)
                self._cap(label, x + 5, y + h - 21)
                continue
            key = str(target.key)
            name = BUTTON_NAMES.get(key, key.removeprefix("DISPLAY_").removeprefix("GROUP_"))
            self._text(name.replace("_", " "), x + 4, y + 2, ink)
            if label.startswith("SYN"):  # sous-titre de la MK2, pas une touche
                self._text(label, x + 4, y + h - 14, ink)
            elif label:
                self._cap(label, x + w - 4, y + h - 18, right=True)
        self._text(self.hint, MARGIN, HEIGHT - 36, HINT_INK)
        self._text(HELP, MARGIN, HEIGHT - 20, (150, 150, 150))
        pg.display.flip()
        panel.dirty = False
