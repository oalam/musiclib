# mr-soundz

Lecteur natif de samples et de morceaux du vault `music/`, en C++ / JUCE. Le
moteur est un plugin audio : le même code sort en app autonome, en VST3 et en
AU. Cadrage, décisions et phases : [SPEC.md](SPEC.md).

État : slices 1 et 1.B codées (lecteur de samples, bibliothèque du manifeste
ou dossiers libres), à essayer.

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

## Utilisation

La dropdown en haut à gauche choisit la source. **+** ajoute un dossier de
samples du disque, **-** retire le dossier courant de la liste (sans rien
supprimer). Un dossier libre se parcourt sans API ni disque média :
sous-dossiers à gauche, fichiers audio au centre. La liste est gardée dans
`~/Library/Application Support/mr-soundz/folders.settings`.

La source « Bibliothèque (manifeste) » lit les cases et les candidats dans
`scripts/api.py`, et les fichiers audio sur le disque média. Il lui faut :

```bash
scripts/.venv/bin/python scripts/api.py   # depuis music/, port 8765
```

et le SSD monté (`/Volumes/xtreme`, marqueur `.music-media`).

| Geste | Effet |
|---|---|
| Flèches haut / bas | sample précédent / suivant, lecture immédiate |
| Flèches gauche / droite | case précédente / suivante |
| Espace | rejouer ou arrêter |
| Clic dans la forme d'onde | lecture depuis ce point |
| R | recharger la source (API ou dossier) |
| L | boucle au tempo : relance le sample à chaque division du BPM global |
| Molette ou pincement sur la forme d'onde | zoom centré sur le curseur |
| Défilement horizontal | déplacer la vue zoomée |
| Double clic sur la forme d'onde | vue entière |

BPM global et division de la boucle se règlent sous la forme d'onde.

Sortie audio : bouton « Options » de la fenêtre, choix mémorisé par JUCE.

| Variable | Défaut | Rôle |
|---|---|---|
| `MUSIC_MEDIA_ROOT` | `/Volumes/xtreme` | racine du disque média, comme `scripts/paths.py` |
| `MR_SOUNDZ_API` | `http://127.0.0.1:8765` | adresse de `scripts/api.py` |

Les erreurs (API injoignable, disque absent, fichier illisible) s'affichent
en bas de la fenêtre et sur la sortie d'erreur.

Les plugins ne sont pas copiés dans `~/Library/Audio/Plug-Ins`
(`COPY_PLUGIN_AFTER_BUILD FALSE`) : copie à la main tant que la slice 4 n'est
pas faite. `-DMRSOUNDZ_BUILD_AU=OFF` saute la cible AU.

Le preset `debug` construit en Debug dans `~/.cache/mr-soundz/build-debug`.

## Tests

Catch2, arborescence en miroir de `src/` (`src/engine/SamplePlayer.cpp` →
`tests/engine/SamplePlayerTest.cpp`). Ni API ni disque média requis : WAV
générés dans un dossier temporaire, JSON en dur. De l'interface (`src/ui/`),
seul le calcul des graduations est testé.

```bash
ctest --preset default                               # tout
ctest --preset default -R "rendu exact"             # un test, par nom
~/.cache/mr-soundz/build/mr-soundz-tests "[player]" # un fichier, par tag
```

Tags : `[player]`, `[cache]`, `[paths]`, `[api]`, `[folders]`,
`[folderlist]`, `[loop]`, `[waveform]`, `[plugin]` ; `[engine]` et
`[data]` pour un dossier entier.

```bash
~/.cache/mr-soundz/build/mr-soundz-tests "[engine]" # un dossier
```

## Arborescence

```
CMakeLists.txt       cibles plugin et tests, dépendances épinglées
CMakePresets.json    presets default (Release) et debug
src/engine/          SamplePlayer (thread audio), SampleCache (décodage en
                     arrière-plan), SampleData
src/data/            ApiClient (lecture de scripts/api.py), MediaPaths,
                     FolderSource (dossier libre), FolderList (réglages)
src/ui/              BrowserView (listes, clavier), WaveformView
src/plugin/          PluginProcessor, PluginEditor, PluginEntry (point
                     d'entrée des enveloppes JUCE)
tests/               en miroir de src/
```
