---
tags: [projet, spec, juce, samples]
statut: draft
cree: 2026-12-06
---

# SPEC — mr-soundz : lecteur natif de samples et de morceaux, moteur C++ JUCE

## En une phrase

Une app Mac native (C++ / JUCE) qui parcourt la bibliothèque de samples du
vault et les joue sans attente, en lisant les fichiers directement sur le
disque. Le moteur est écrit comme un plugin audio dès le départ : le même
code sort en app autonome, en VST3 et en AU.

```
scripts/api.py (FastAPI, 127.0.0.1:8765)        /Volumes/xtreme/Samples/...
   cases, candidats, statuts, tags                     fichiers WAV / FLAC
            |  HTTP, métadonnées seulement                  |  lecture directe
            v                                               v
   +------------------------- mr-soundz --------------------------+
   |  interface JUCE (liste, forme d'onde)   moteur AudioProcessor |
   +---------------------------------------------------------------+
            |  app autonome (CoreAudio, sortie au choix)  |  VST3 / AU (hôte)
```

Deux buts, dans cet ordre :

1. **Vitesse d'écoute.** Passer d'un sample au suivant au clavier, son et
   forme d'onde immédiats.
2. **Apprentissage du développement de plugins.** Thread audio temps réel,
   `AudioProcessor`, paramètres, formats VST3 / AU, validation dans un hôte.

## D'où on part

- **Front web (`web/`, phase 7.C de [[SPEC]])** : Svelte + wavesurfer.js.
  Chaque sample est rechargé par HTTP puis décodé dans le navigateur à chaque
  déplacement du curseur (`web/src/lib/SampleView.svelte`), et un morceau
  est décodé en entier avant d'être prêt (`web/src/lib/Player.svelte`). Le
  front web reste en service ; mr-soundz ne le remplace pas.
- **API (`scripts/api.py`)** : reste la seule source des métadonnées et le
  seul endroit où s'écrivent les décisions (statut, étoiles, tags,
  rangement). mr-soundz ne lit ni n'écrit le manifeste lui-même.
- **Chemins** : `scripts/paths.py` fait foi. Un sample est désigné par son
  champ `source`, relatif à `<MUSIC_MEDIA_ROOT>/Samples/` (défaut
  `/Volumes/xtreme`).

## Décisions arbitrées (2026-12-06)

- **JUCE natif, pas Tauri.** Révise la mention « natif Mac ensuite via
  Tauri » de la phase 7.C : une coquille Tauri garde le moteur web, donc la
  même latence de chargement.
- **Interface JUCE native**, pas le front Svelte dans une WebView.
- **Moteur écrit comme `AudioProcessor` dès la première slice**, cibles
  Standalone, VST3 et AU.
- **Projet séparé dans `music/mr-soundz/`**, avec son `SPEC.md`, son
  `README.md` et son `CHANGELOG.md`, sur le modèle de `mk-brain/`.
- **Mac d'abord.** Windows est une slice ultérieure ; d'ici là, aucun appel
  propre à macOS hors de JUCE.

## Architecture

```
mr-soundz/
  CMakeLists.txt          JUCE récupéré par FetchContent, version épinglée
  CMakePresets.json       build hors du vault (~/.cache/mr-soundz/build)
  src/
    engine/               moteur, sans dépendance à l'interface
      SamplePlayer        voix de lecture, appelée depuis le thread audio
      SampleCache         décodage hors thread audio, samples gardés en mémoire
    plugin/
      PluginProcessor     AudioProcessor : possède le moteur
      PluginEditor        fenêtre principale
      PluginEntry         point d'entrée des enveloppes JUCE
    ui/                   composants (liste des cases, liste des samples, forme d'onde)
    data/
      ApiClient           appels HTTP à scripts/api.py, hors thread audio
      MediaPaths          résolution de `source` vers un chemin absolu
  tests/                  en miroir de src/
```

Règles du moteur, non négociables parce que ce sont celles d'un plugin :

- **Rien de bloquant dans le callback audio** : pas d'allocation, pas de
  verrou, pas d'entrée-sortie disque ni réseau.
- **Décodage en arrière-plan.** Un sample est décodé en entier en mémoire
  par un thread de travail, puis passé au thread audio par un échange de
  pointeur sans verrou.
- **Préchargement des voisins** du curseur dans la liste, pour que le
  suivant soit déjà en mémoire.
- **Rééchantillonnage** à la fréquence de la sortie quand elle diffère de
  celle du fichier.

## Phases

| Slice | Contenu | Statut |
|---|---|---|
| 0 | Squelette : CMake, JUCE épinglé, cibles Standalone / VST3 / AU, processeur qui sort du silence, fenêtre vide, un test qui tourne | fait (v0.1.0) |
| 1 | Lecteur de samples : cases et candidats lus dans l'API, lecture immédiate au clavier, forme d'onde, sortie audio au choix | à venir |
| 2 | Décisions d'écoute : garder / jeter, étoiles, tags, écrits par l'API | à cadrer |
| 3 | Morceaux : lecture en streaming des FLAC de `Mix/`, forme d'onde en cache, cues | à cadrer |
| 4 | Plugin dans Live : paramètres automatisables, tempo de l'hôte, validation `pluginval` | à cadrer |
| 5 | Windows | à cadrer |

### Slice 0 — squelette

- `cmake --preset default && cmake --build --preset default` produit
  `mr-soundz.app`, `mr-soundz.vst3` et `mr-soundz.component`, hors du vault.
- L'app s'ouvre, affiche une fenêtre vide et le dialogue de réglage audio de
  JUCE (choix de la sortie, taille de buffer).
- Les tests s'exécutent par `ctest --preset default`.
- `README.md` documente : prérequis, build, lancer tous les tests, un
  fichier, un test.

### Slice 1 — lecteur de samples

À l'écran : à gauche les cases (`GET /api/samples`, une ligne par dossier
final, par exemple `DRUMS/BD/HARD`), au centre les candidats de la case
(`GET /api/samples/cell?folder=...`), en bas la forme d'onde du sample
courant.

- **Flèches haut / bas** : sample précédent / suivant, lecture immédiate.
- **Flèches gauche / droite** : case précédente / suivante.
- **Espace** : rejouer ou arrêter.
- **Clic dans la forme d'onde** : lecture depuis ce point.
- Forme d'onde par `AudioThumbnail`, avec cache sur disque hors du vault.
- Sortie audio choisie dans le dialogue de JUCE et mémorisée, pour envoyer
  le son vers la DT2 en USB.
- API absente ou disque non monté : message clair à l'écran, pas de
  plantage. L'app ne démarre pas `api.py` elle-même à ce stade.

Hors périmètre de la slice 1 : morceaux, décisions d'écoute, filtres de la
barre du front web (tags, BPM, note, kit), boucle, retrig, édition.

Critère de réussite : parcourir une case de 100 samples flèche tenue sans
trou ni attente perceptible, et un test du moteur qui vérifie le rendu d'un
sample connu échantillon par échantillon.

## Questions ouvertes

1. **Outils de build** : réglé à la slice 0. CMake seul installé par
   Homebrew (ni Ninja ni Xcode) ; les trois cibles, AU comprise, se
   construisent avec les Command Line Tools. Reste à vérifier : chargement
   du VST3 et de l'AU dans un hôte, et signature (slice 4).
2. **Version de JUCE** : réglé, 9.0.6 épinglée (dernière stable au
   2026-12-06), Catch2 3.16.1.
3. **Licences.** JUCE : AGPL ou licence personnelle gratuite sous un seuil
   de revenus, conditions de JUCE 9 à relire. SDK VST3 : licence à vérifier (MIT depuis fin 2025, de
   mémoire). Sans incidence tant que rien n'est diffusé.
4. **Bibliothèque de tests** : Catch2 par FetchContent, retenue à la
   slice 0 faute d'objection ; à revoir si besoin.
5. **Démarrage de l'API** par l'app (lancer `scripts/api.py` depuis le venv
   à l'ouverture) : utile, mais lie l'app au repo. À trancher après la
   slice 1.
6. **Filtres** de la barre du front web : lesquels reprendre, et à quelle
   slice.

## Liens internes

- [[SPEC]] — phase 7.C (front web) et 7.J (bibliothèque de samples)
- `scripts/api.py`, `scripts/paths.py`
