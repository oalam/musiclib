# Changelog — mr-soundz

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). Chaque slice
de `SPEC.md` § Phases = une entrée balisée `[N]` et une version mineure. La
version vit dans `CMakeLists.txt` (`project(... VERSION)`).

## [0.1.0] - 2026-12-06

### Ajouté

- [0] Squelette JUCE 9.0.6 par CMake : cibles app autonome, VST3 et AU
  depuis un même `AudioProcessor` qui sort du silence, fenêtre vide
  redimensionnable. Build hors du vault par presets
  (`~/.cache/mr-soundz/build`). Deux tests Catch2 sur le processeur.
