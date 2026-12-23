# miss-tables

Synthé à tables d'onde joué par `mr-brain`. Le cadrage est dans
[SPEC.md](SPEC.md) (fait foi), le mode d'emploi dans [MANUEL.md](MANUEL.md),
l'historique dans [CHANGELOG.md](CHANGELOG.md).

État : slice 1.A faite (v0.1.0). Le moteur tourne hors ligne : pas encore
d'app, pas de MIDI, pas de filtres ni d'effets.

## Ce qui existe

| Dossier | Contenu |
|---|---|
| `engine/` | moteur C++ sans JUCE ni accès au matériel : tables d'onde (`Wavetable`), enveloppe (`Envelope`), matrice 4 x 4 et liste de 8 emplacements (`Matrix`), voix à 4 opérateurs (`Voice`), réservoir de 16 voix (`Synth`), paramètres déclarés par nom (`Params`), lecture d'un patch JSON (`Patch`), décimateur du suréchantillonnage (`Decimator`) |
| `bench/` | `miss-tables-bench`, banc de charge hors ligne |
| `tools/` | `miss-tables-render`, rendu d'un patch dans un fichier WAV |
| `patches/` | un fichier JSON par patch |
| `tests/` | tests Catch2, en miroir de `engine/` |

## Construire

Le build se fait hors du vault, dans `~/.cache/miss-tables/build`. Catch2 et
nlohmann/json sont téléchargés par CMake à la première configuration.

```bash
cd miss-tables
cmake --preset default
cmake --build --preset default
```

## Tests

```bash
ctest --preset default                                    # tout
~/.cache/miss-tables/build/miss-tables-tests --list-tests # la liste des tests
~/.cache/miss-tables/build/miss-tables-tests "la position glisse*"   # un test, par son nom
ctest --preset default -R "prereglages"                   # les tests dont le nom contient un mot
```

Les tests d'un fichier portent sur une classe (`tests/engine/MatrixTest.cpp`
pour `engine/Matrix`) ; ils se lancent par leurs noms.

## Banc de charge

```bash
~/.cache/miss-tables/build/miss-tables-bench [secondes par situation]
```

48 kHz, blocs de 64, soit 64 / 48 000 = 1 333 µs par bloc. La charge est le
temps de calcul rapporté à cette durée. Pas de seuil avant la mesure du Pi 5
(SPEC.md) : sur le Mac, le banc compare les variantes.

Mesure du 2026-12-23 sur un Mac M4 Pro, 16 voix
tenues, 3 s par situation :

| Suréchantillonnage | `PARA` | `STACK FB` | 16 cases actives |
|---|---|---|---|
| x1 | 20 µs (1,5 %) | 22 µs (1,7 %) | 26 µs (1,9 %) |
| x2 | 18 µs (1,4 %) | 39 µs (2,9 %) | 50 µs (3,8 %) |
| x4 | 36 µs (2,7 %) | 78 µs (5,8 %) | 101 µs (7,6 %) |

Pire bloc relevé : 183 µs (13,8 %), en x4 avec 16 cases. Les chiffres x1
sont bruités (blocs de 20 µs).

## Écouter un patch

```bash
~/.cache/miss-tables/build/miss-tables-render patches/stack.json /tmp/stack.wav --os 2
~/.cache/miss-tables/build/miss-tables-render patches/glide.json /tmp/glide.wav --os 2 --sweep
```

Détail dans [MANUEL.md](MANUEL.md).
