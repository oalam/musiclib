# libs — bibliothèques C++ partagées

Code commun à `miss-track` et `miss-tables`, sans JUCE ni moteur. Sorti de
`miss-track` le 2026-12-23 (slice 0 de `../miss-tables/SPEC.md`, qui fait
foi pour le découpage).

| Dossier | Cible CMake | Contenu |
|---|---|---|
| `mk2/` | `oalam-mk2` | Maschine MK2 en HID, étage pur : rapports d'entrée (`Input`), LED (`Leds`), écrans (`Display`), périphérique derrière une poignée abstraite (`Device`) |
| `mk2/Hidapi`, `mk2/probe/` | `oalam-mk2-hid`, `mk2-probe` | la poignée par hidapi, et l'outil de vérification sur la machine |
| `host/` | `oalam-host` | en-têtes seuls. `Queue.h` : file sans verrou à un écrivain et un lecteur ; `StatusCell.h` : case d'état sans verrou, du fil audio vers les autres ; `Keys.h` : touches du Mac qui tiennent lieu des 8 encodeurs ; `ClockFollower.h` : suivi de la clock MIDI (tempo par régression, position depuis le Start) |
| `screen/` | `oalam-screen` | `Screen` : écran monochrome en mémoire, police 5 x 7 ; `Pen` : boîte à dessin d'une vignette (zone, barre, cadre, courbe, curseur) |
| `fx/` | `oalam-fx` | les effets de `miss-track`, une classe par effet (espace de noms `fx`) : `Svf`, `Lofi`, `DjFilter`, `Kill`, `Gate`, `Drop`, `Duck`, `Comb`, `Noise`, `Flanger`, `Chorus`, `Delay`, `Reverb`, `Limiter`, `Dist` (avec `HalfBand`) |
| `tests/` | `oalam-libs-tests` | tests, en miroir de `fx/`, `mk2/`, `host/` et `screen/` |

## Utiliser depuis un projet

```cmake
set(OALAM_LIBS_BUILD_MK2_HID OFF CACHE BOOL "" FORCE)   # sans hidapi ni mk2-probe
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../libs ${CMAKE_CURRENT_BINARY_DIR}/libs)
target_link_libraries(ma-cible PRIVATE oalam-host)
```

Les inclusions partent de `libs/` : `#include "mk2/Device.h"`,
`#include "host/Queue.h"`, `#include "screen/Screen.h"`,
`#include "fx/Delay.h"`.

## Effets (`fx/`)

Toutes les classes ont la même forme : `prepare (sampleRate)` alloue, hors
fil audio ; `update (...)` reçoit les valeurs jouées (de 0 à 1, Hz, tics) et
refait les coefficients, à la cadence de contrôle de l'appelant ;
`process (left, right)` traite un échantillon. Pas de fonction virtuelle,
pas d'allocation hors de `prepare`, aucune dépendance hors de la
bibliothèque standard. Les crans et les plages d'un effet sont dans son
en-tête (`fx::gate::ticks`, `fx::comb::notes`...).

`fx::Dist` (slice 7.F.1 de `miss-tables`) est le seul effet qui retarde le
son : sa forme est calculée à 4 fois la cadence, et les filtres de montée
et de descente coûtent `Dist::latency()` échantillons (35). Il n'est pas
dans `LoopFx` : `miss-track` ne s'en sert pas.

`fx::Reverb` fait exception pour sa durée : fixée par `prepare`, elle se
change en jeu par `setSeconds` (slice 7.C de `miss-tables`).

Le lissage des valeurs, l'ordre des effets et la règle du limiteur restent
à l'appelant (`LoopFx` dans `miss-track`). Le son est couvert par les tests
de `LoopFx` et par la référence `miss-track-fxref` (README de `miss-track`).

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
