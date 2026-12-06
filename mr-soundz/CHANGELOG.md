# Changelog — mr-soundz

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). Chaque slice
de `SPEC.md` § Phases = une entrée balisée `[N]` et une version mineure. La
version vit dans `CMakeLists.txt` (`project(... VERSION)`).

## [0.4.0] - 2026-12-06

### Ajouté

- [1.C] Boucle au tempo : `SamplePlayer::setLoopPeriod` relance le sample à
  chaque période, à l'échantillon près et sans allocation sur le thread
  audio ; case Boucle (touche L), BPM global et division sous la forme
  d'onde, zone rejouée marquée.

### Modifié

- [1.C] Forme d'onde : deux couloirs en stéréo, règle en millisecondes, zoom
  à la molette ou au pincement, enveloppe anticrénelée puis courbe du
  signal au zoom fort. 5 tests de plus (31 au total).

## [0.3.0] - 2026-12-06

### Ajouté

- [1.B] Dossiers libres : dropdown de sources en haut à gauche, boutons
  + et - pour gérer la liste, parcours direct d'un dossier du disque sans
  API ni manifeste (`FolderSource`), liste et source courante gardées dans
  les réglages de l'app (`FolderList`). 5 tests de plus (26 au total).

## [0.2.0] - 2026-12-06

### Ajouté

- [1] Lecteur de samples : cases et candidats lus dans `scripts/api.py`
  (`ApiClient`), fichiers lus directement sur le disque média
  (`MediaPaths`), décodage en arrière-plan avec cache de 512 Mo et
  préchargement de quatre voisins (`SampleCache`), lecture sans verrou ni
  allocation sur le thread audio avec fondu de coupure et
  rééchantillonnage (`SamplePlayer`).
- [1] Interface : liste des cases, liste des candidats, forme d'onde avec
  tête de lecture. Flèches haut / bas et gauche / droite, espace, clic dans
  la forme d'onde, R pour recharger. Messages d'erreur en bas de fenêtre.
- [1] 19 tests Catch2 sur le moteur et les données (21 au total).

## [0.1.0] - 2026-12-06

### Ajouté

- [0] Squelette JUCE 9.0.6 par CMake : cibles app autonome, VST3 et AU
  depuis un même `AudioProcessor` qui sort du silence, fenêtre vide
  redimensionnable. Build hors du vault par presets
  (`~/.cache/mr-soundz/build`). Deux tests Catch2 sur le processeur.
