# libs — bibliothèques C++ partagées

Code commun à `miss-track` et `miss-tables`, sans JUCE ni moteur. Sorti de
`miss-track` le 2026-12-23 (slice 0 de `../miss-tables/SPEC.md`, qui fait
foi pour le découpage).

| Dossier | Cible CMake | Contenu |
|---|---|---|
| `mk2/` | `oalam-mk2` | Maschine MK2 en HID, étage pur : rapports d'entrée (`Input`), LED (`Leds`), écrans (`Display`), périphérique derrière une poignée abstraite (`Device`) |
| `mk2/Hidapi`, `mk2/probe/` | `oalam-mk2-hid`, `mk2-probe` | la poignée par hidapi, et l'outil de vérification sur la machine |
| `host/` | `oalam-host` | `Queue.h` : file sans verrou à un écrivain et un lecteur (en-tête seul) |
| `screen/` | `oalam-screen` | `Screen` : écran monochrome en mémoire, police 5 x 7 |
| `tests/` | `oalam-libs-tests` | tests, en miroir de `mk2/`, `host/` et `screen/` |

## Utiliser depuis un projet

```cmake
set(OALAM_LIBS_BUILD_MK2_HID OFF CACHE BOOL "" FORCE)   # sans hidapi ni mk2-probe
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../libs ${CMAKE_CURRENT_BINARY_DIR}/libs)
target_link_libraries(ma-cible PRIVATE oalam-host)
```

Les inclusions partent de `libs/` : `#include "mk2/Device.h"`,
`#include "host/Queue.h"`, `#include "screen/Screen.h"`.

Options : `OALAM_LIBS_BUILD_MK2_HID` (hidapi et `mk2-probe`, `ON` par
défaut), `OALAM_LIBS_BUILD_TESTS` (`ON` quand `libs/` se construit seul,
`OFF` par défaut dans un projet ; `miss-track` la met à `ON`).

## Build et tests, seul

Dossier de build hors du vault : `~/.cache/oalam-libs/build`. Réseau au
premier `configure` (Catch2, hidapi).

```bash
cmake --preset default
cmake --build --preset default
ctest --preset default                                 # tout (28 tests)
ctest --preset default -R "pixels"                     # un test, par nom
~/.cache/oalam-libs/build/oalam-libs-tests "[queue]"   # un fichier, par tag
```

Tags : `[mk2]` (`[input]`, `[leds]`, `[display]`, `[device]`), `[queue]`,
`[screen]`.
