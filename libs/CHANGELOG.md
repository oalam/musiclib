# Changelog — libs

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `CMakeLists.txt`. Les entrées balisent la slice de
`../miss-tables/SPEC.md` entre crochets.

## [0.1.0] - 2026-12-23

### Ajouté

- [0] `mk2/` (MK2 en HID, `mk2-probe`), `host/Queue.h` (file sans verrou,
  espace de noms `host`), `screen/Screen` (écran en mémoire et police,
  espace de noms `screen`), déplacés depuis `miss-track` sans changement
  de comportement, avec leurs tests (28). Cibles `oalam-mk2`,
  `oalam-mk2-hid`, `oalam-host`, `oalam-screen`, `oalam-libs-tests`.
