# Changelog — libs

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `CMakeLists.txt`. Les entrées balisent la slice de
`../miss-tables/SPEC.md` entre crochets.

## [Non publié]

### Ajouté

- [31.A] `fx::Clip` : écrêteur à seuil réglé, coude, trois formes,
  seuils asymétriques, mélange et rattrapage ; calcul x4 par les
  demi-bandes de `Dist`.
- [31.B] `fx::Eq` : étagère basse, cloche, étagère haute et gain,
  dosés par un seul niveau ; `Eq::responseDb` pour les dessins.
- [31.C] `fx::Ceiling` : plafond en crête vraie (interpolation x4,
  anticipation de 48 échantillons, retard de 54), gain 1 exact sous le
  plafond ; `Ceiling::truePeak` pour les essais. `miss-track` n'appelle
  aucune des trois classes.

- [26.A] `fx::Chorus::updateHz` : la vitesse donnée en Hz ; `update`
  l'appelle, aucun son ne change. `fx::dist::names` : noms courts des
  12 types de `DIST`, pour les patchs et les écrans de `miss-tables`.
- [26.A] Constantes ouvertes par des réglages, remis à leur défaut par
  `prepare` : `Comb::setMaxFeedback`, `Noise::setRange` et `setRise`,
  `Gate::setOpen` et `setEdge`, `Drop::setMax` et `setEdge`,
  `Flanger::setDelays`, `setMix` et `setFeedbackHz`. Sans appel, le son
  ne change pas (`miss-track` ne les appelle pas).

## [0.12.0] - 2026-12-26

### Ajouté

- [8.G] `screen/Screen` : signe `>` dans la police, pour le nom des
  cases de la matrice de `miss-tables` (`1>2`, `OP1>OP2 PHASE`). Aucun
  dessin existant ne change (`miss-track` n'écrit pas ce signe).

## [0.11.0] - 2026-12-26

### Ajouté

- [13.B] `screen/Screen` : signe `=` dans la police, pour le bandeau
  « NOM LONG=valeur » de l'encodeur touché de `miss-tables`. Aucun
  dessin existant ne change (`miss-track` n'écrit pas ce signe).

## [0.10.0] - 2026-12-25

### Ajouté

- [7.D] `host/ClockFollower.h` (en-tête seul) : `host::ClockFollower`, le
  suiveur de clock MIDI venu de `miss-track/engine/ClockFollower`, sans
  changement de comportement. Tempo par droite de régression sur les
  384 derniers tops, reprise courte quand un top s'écarte d'un quart de
  tic, position comptée depuis le Start. `miss-tables` s'en sert pour
  ne plus laisser passer la gigue de l'émetteur. Ses 6 tests suivent
  (`tests/host/ClockFollowerTest.cpp`, 61 en tout).

## [0.9.0] - 2026-12-24

### Ajouté

- [7.E] `fx/Lfo.h` (en-tête seul, espace de noms `fx::lfo`) : le LFO de
  case, venu de `miss-track/engine/Params.h`. Périodes en tics
  (`ticks`, `names`, 8 crans), formes `TRI`, `SAW`, `SQR`, `RND`
  (`Wave`, `waveNames`), `shape (wave, tick, period)` sans état, course
  à fond (`reach`, la moitié de la course de la cible). 3 tests
  (`tests/fx/LfoTest.cpp`, 55 en tout).

## [0.8.0] - 2026-12-24

### Ajouté

- [8.D.1] `host/StatusCell.h` (en-tête seul) : `host::StatusCell<T>`, la
  case d'état sans verrou entre le fil audio et les autres, venue de
  `miss-track/host/StatusCell` et mise en patron sur le type de l'état.
  L'état est rangé par mots de 64 bits, un atomique par mot : `publish`
  du fil audio, `read` des autres, `T {}` avant toute publication. Le
  type doit se copier octet par octet. 3 tests
  (`tests/host/StatusCellTest.cpp`, 52 en tout), dont une lecture
  pendant que l'autre fil publie.

## [0.7.0] - 2026-12-24

### Ajouté

- [8.E.1] `screen/FxIcons.h` (en-tête seul, espace de noms
  `screen::fxicon`) : les vignettes des effets communs à `miss-track` et
  à `miss-tables` (`filt`, `kill`, `lofi`, `comb`, `comb2`, `echoes`
  pour DLY et FRZ, `rev`, `gain`, `noise`, `noise2`, `noiseCloud`,
  `chor`, `chor2`), venues de `miss-track/engine/Mk2Icons.cpp`. Chaque
  dessin reçoit ses valeurs en arguments et remplit la zone de sa
  `Pen`. 2 tests (`tests/screen/FxIconsTest.cpp`, 49 en tout).

## [0.6.0] - 2026-12-24

### Ajouté

- [8.C] `host/Keys.h` (en-tête seul, espace de noms `host::keys`) : la
  table des touches du Mac qui tiennent lieu des 8 encodeurs de la MK2
  (`A Z E R T Y U I` vers la droite, `Q S D F G H J K` vers la gauche,
  codes de touche de macOS, 8 pas par passage de l'horloge,
  `encoderOf`), venue de `miss-track/host/Keyboard.h` pour servir aussi
  à `miss-tables`. Testée par `miss-track` (`KeyboardTest`).

## [0.5.1] - 2026-12-24

### Corrigé

- [7.F.2] `fx::Dist` : la sortie est compensée sur un sinus à 0,1
  (`dist::reference`) au lieu de 0,25, le niveau d'une note seule dans
  `miss-tables`. À 0,25, tout son saturé sortait 4 à 14 dB plus fort
  qu'il n'entrait. `OVDR` reçoit +2 dB de retouche, `STOMP` perd la
  sienne. Mesuré sur quatre sons réels à drive 0,3, 0,6 et 1 : les 12
  types sortent à moins de 3,2 dB du son sans effet.

## [0.5.0] - 2026-12-24

### Ajouté

- [8.A] `screen::Pen` (`screen/Pen.h`, en-tête seul) : la boîte à dessin
  des vignettes, venue de `miss-track/engine/Mk2Icons.cpp`. Une zone de
  `w` x `h` pixels d'un `Screen` ; `set`, `fill`, `bar`, `frame`, `flip`,
  `curve` (trait continu ou pointillé), `column` (le curseur), `dots`.
  Rien ne s'écrit hors de la zone, sauf le curseur, qui déborde d'une
  ligne en haut et en bas. Un projet en dérive pour y ajouter ses
  valeurs et sa clock. 5 tests (`tests/screen/PenTest.cpp`, 47 en tout).

## [0.4.1] - 2026-12-24

### Ajouté

- [7.F.2] `fx::Dist::presence()` : niveau du fondu d'entrée dans le
  circuit (0 hors circuit, 1 en circuit), pour que l'appelant fonde de
  même ce qu'il place autour de l'effet (`miss-tables` : le filtre
  `PRE` / `POST`). Aucun calcul ne change : 42 tests verts, tests de
  `miss-track` inchangés.

### Modifié

- [7.F.2] `fx::Dist`, après l'écoute dans `miss-tables` : les replis
  (`LIN FOLD`, `SIN FOLD`) ont une course de drive de +12 à +30 dB
  (`dist::foldMinDb`, `foldMaxDb`) au lieu de 0 à +24 dB ; `OVDR` donne
  au grave les trois quarts des dB du drive (`dist::ovdrLowShare`) et
  sépare à 250 Hz (`dist::ovdrSplitHz`) au lieu de 700. Seuils du test
  de repliement recalés au niveau où une note entre (0,25).

## [0.4.0] - 2026-12-24

### Ajouté

- [7.F.1] `fx::Dist` (`fx/Dist`) : saturation à 12 types (`TUBE`,
  `SOFT`, `HARD`, `DIODE`, `OVDR`, `LIN FOLD`, `SIN FOLD`, `ASYM`,
  `RECT`, `ZERO SQ`, `SIN SHP`, `STOMP`), drive jusqu'à +36 dB, biais
  continu, mélange avec le son direct retardé, niveau de sortie
  compensé sur un sinus de référence. La forme est calculée à 4 fois la
  cadence par deux étages de `fx::HalfBand` (demi-bande à phase
  linéaire). Retard en circuit : 35 échantillons (0,73 ms) ; drive à
  0 : hors circuit, intact au bit près. Aucun projet ne la branche
  encore (`miss-tables` en 7.F.2). 8 tests (`tests/fx/DistTest.cpp`,
  42 en tout) : retard, bande passante, niveau, repliement mesuré,
  mélange, biais, fondu d'entrée.

## [0.3.0] - 2026-12-24

### Ajouté

- [7.C] `fx::Reverb::setSeconds` : la durée de la queue se règle en
  jeu (le gain des 8 lignes est refait, sans allocation). `prepare`
  passe par lui : la réverbe de `miss-track` (3 s) ne change pas d'un
  bit, référence `miss-track-fxref` identique. Le niveau de la queue en
  cours suit le gain d'un coup : à l'appelant de faire glisser la durée
  (`FxBus` de `miss-tables` le fait en 50 ms). 1 test (34 en tout).

## [0.2.0] - 2026-12-24

### Ajouté

- [7.A] `fx/` : les effets de `miss-track`, tirés de `engine/LoopFx` sans
  changement de son, une classe par effet (`Svf`, `Lofi`, `DjFilter`,
  `Kill`, `Gate`, `Drop`, `Duck`, `Comb`, `Noise`, `Flanger`, `Chorus`,
  `Delay` avec le gel et `RISE`, `Reverb`, `Limiter`), espace de noms
  `fx`, cible `oalam-fx`. Les crans et les plages des effets y vivent
  avec eux. La durée de la réverbe devient un argument de
  `Reverb::prepare` (3 s par défaut). 5 tests de forme
  (`tests/fx/FxTest.cpp`, 33 tests en tout).

## [0.1.0] - 2026-12-23

### Ajouté

- [0] `mk2/` (MK2 en HID, `mk2-probe`), `host/Queue.h` (file sans verrou,
  espace de noms `host`), `screen/Screen` (écran en mémoire et police,
  espace de noms `screen`), déplacés depuis `miss-track` sans changement
  de comportement, avec leurs tests (28). Cibles `oalam-mk2`,
  `oalam-mk2-hid`, `oalam-host`, `oalam-screen`, `oalam-libs-tests`.
