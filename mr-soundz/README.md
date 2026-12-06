# mr-soundz

Lecteur natif de samples et de morceaux du vault `music/`, en C++ / JUCE. Le
moteur est un plugin audio : le même code sort en app autonome, en VST3 et en
AU. Cadrage, décisions et phases : [SPEC.md](SPEC.md).

État : slice 0 faite (squelette qui sort du silence, fenêtre vide).

## Prérequis

- macOS, Command Line Tools (`xcode-select --install`). Xcode complet non requis.
- CMake 3.25 ou plus : `brew install cmake`.
- Réseau au premier `configure` : JUCE 9.0.6 et Catch2 3.16.1 sont récupérés
  par FetchContent, versions épinglées dans `CMakeLists.txt`.

## Build

Le dossier de build vit hors du vault, dans `~/.cache/mr-soundz/build`
(environ 450 Mo), pour qu'Obsidian n'indexe pas les sources de JUCE.

```bash
cmake --preset default              # configure (Release)
cmake --build --preset default -j 8 # app + VST3 + AU + tests
```

Produits, dans `~/.cache/mr-soundz/build/MrSoundz_artefacts/Release/` :

| Cible | Fichier |
|---|---|
| App autonome | `Standalone/mr-soundz.app` |
| VST3 | `VST3/mr-soundz.vst3` |
| Audio Unit | `AU/mr-soundz.component` |

Lancer l'app :

```bash
open ~/.cache/mr-soundz/build/MrSoundz_artefacts/Release/Standalone/mr-soundz.app
```

Les plugins ne sont pas copiés dans `~/Library/Audio/Plug-Ins`
(`COPY_PLUGIN_AFTER_BUILD FALSE`) : copie à la main tant que la slice 4 n'est
pas faite. `-DMRSOUNDZ_BUILD_AU=OFF` saute la cible AU.

Le preset `debug` construit en Debug dans `~/.cache/mr-soundz/build-debug`.

## Tests

Catch2, arborescence en miroir de `src/` (`src/plugin/PluginProcessor.cpp` →
`tests/plugin/PluginProcessorTest.cpp`). Aucun service réel requis.

```bash
ctest --preset default                               # tout
ctest --preset default -R "silence"                  # un test, par nom
~/.cache/mr-soundz/build/mr-soundz-tests "[plugin]"  # un fichier, par tag
```

## Arborescence

```
CMakeLists.txt       cibles plugin et tests, dépendances épinglées
CMakePresets.json    presets default (Release) et debug
src/plugin/          PluginProcessor (thread audio), PluginEditor (fenêtre),
                     PluginEntry (point d'entrée des enveloppes JUCE)
tests/               en miroir de src/
```
