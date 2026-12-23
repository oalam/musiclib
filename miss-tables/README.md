# miss-tables

Synthé à tables d'onde joué par `mr-brain`. Le cadrage est dans
[SPEC.md](SPEC.md) (fait foi), le mode d'emploi dans [MANUEL.md](MANUEL.md),
l'historique dans [CHANGELOG.md](CHANGELOG.md).

État : slices 1.A, 0 et 1.B faites (v0.2.0). Le synthé se joue en MIDI
dans une app Mac ; pas de filtres ni d'effets, pas de page d'édition (le
patch se règle dans son fichier JSON).

## Ce qui existe

| Dossier | Contenu |
|---|---|
| `engine/` | moteur C++ sans JUCE ni accès au matériel : tables d'onde (`Wavetable`), enveloppe (`Envelope`), matrice 4 x 4 et liste de 8 emplacements (`Matrix`), voix à 4 opérateurs (`Voice`), réservoir de 16 voix (`Synth`), paramètres déclarés par nom (`Params`), lecture d'un patch JSON (`Patch`), décimateur du suréchantillonnage (`Decimator`) |
| `host/` | entre un hôte et le moteur, sans JUCE (`Player`) : évènements de jeu, traduction du MIDI, file vers le fil audio, rendu par tranches qui pose chaque note à sa place dans le bloc |
| `app/` | app Mac (JUCE) : `SynthHost` (sortie audio, entrées MIDI, port virtuel `miss-tables`), `MainComponent` (fenêtre) |
| `../libs/` | bibliothèques partagées avec `miss-track` ; seule `host/Queue.h` (file sans verrou) sert ici |
| `bench/` | `miss-tables-bench`, banc de charge hors ligne |
| `tools/` | `miss-tables-render`, rendu d'un patch dans un fichier WAV |
| `patches/` | un fichier JSON par patch |
| `tests/` | tests Catch2, en miroir de `engine/` et de `host/` |

## Construire

Le build se fait hors du vault, dans `~/.cache/miss-tables/build`. Catch2,
nlohmann/json et JUCE (9.0.6) sont téléchargés par CMake à la première
configuration.

```bash
cd miss-tables
cmake --preset default
cmake --build --preset default -j 8
cmake --preset default -DMISSTABLES_BUILD_APP=OFF   # moteur, outils et tests seuls, sans JUCE
```

Pour ne pas télécharger JUCE une seconde fois quand `miss-track` est déjà
construit :

```bash
cmake --preset default -DFETCHCONTENT_SOURCE_DIR_JUCE=$HOME/.cache/mr-trackz/build/_deps/juce-src
```

## Lancer l'app

```bash
open ~/.cache/miss-tables/build/MissTables_artefacts/Release/miss-tables.app --args "$PWD/patches/stack.json"
```

Sortie audio courante du Mac, notes par le port MIDI virtuel `miss-tables`,
par une entrée cochée dans `Audio / MIDI...` ou par le clavier de la
fenêtre. Réglages gardés dans `~/Library/Application Support/miss-tables/`
(`audio.xml`, `last-patch.txt`). Mode d'emploi : [MANUEL.md](MANUEL.md),
partie 5.

## Tests

```bash
ctest --preset default                                    # tout
~/.cache/miss-tables/build/miss-tables-tests --list-tests # la liste des tests
~/.cache/miss-tables/build/miss-tables-tests "la position glisse*"   # un test, par son nom
ctest --preset default -R "prereglages"                   # les tests dont le nom contient un mot
~/.cache/miss-tables/build/miss-tables-tests "[player]"   # un fichier de `tests/host/`, par tag
```

Les tests d'un fichier portent sur une classe (`tests/engine/MatrixTest.cpp`
pour `engine/Matrix`) ; ceux de `engine/` se lancent par leurs noms, ceux
de `tests/host/PlayerTest.cpp` portent les tags `[host]`, `[midi]` et
`[player]`. L'app (`app/`) n'a pas de test.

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
