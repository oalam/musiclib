# Changelog — libs

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `CMakeLists.txt`. Les entrées balisent la slice de
`../miss-tables/SPEC.md` entre crochets.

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
