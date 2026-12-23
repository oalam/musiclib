# Changelog — miss-tables

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `CMakeLists.txt` : mineure par slice, patch pour un correctif. Chaque
entrée balise sa slice de SPEC.md entre crochets.

## [0.3.0] - 2026-12-23

### Ajouté

- [2] Cases **anneau** calculées : fondu du direct vers « cible x source »
  (`cible x ((1 - d) + d x source)`). Sur la diagonale, l'opérateur est
  multiplié par lui-même et un passe-haut à 20 Hz retire la tension
  continue.
- [2] Cases **sync** calculées : à chaque cycle de la source, la phase de
  la cible est ramenée vers zéro d'une fraction égale à la profondeur
  (1 = hard sync), à la fraction d'échantillon près. Sans effet sur la
  diagonale.
- [2] Préréglages de matrice `RING` et `HYDRA` : les 8 préréglages
  d'usine existent.
- [2] Paramètre `opN.phase` : `RESET` (défaut) ou `FREE`.
- [2] Patchs `ring`, `sync` et `hydra` ; situation `HYDRA` au banc.
- [2] MANUEL.md : types de case, phase à la note, « Quoi écouter ».
  7 tests de plus, 48 au total.

### Limites connues

- Écoutés en rendu hors ligne : `ring` (utilisable), `sync` (glissement
  sans marche), `hydra` (saturait un peu sur l'accord, `amp.level` baissé
  à 0,5, à réécouter). Jamais écoutés : anneau sur la diagonale,
  `opN.phase` en `FREE`.
- Le sync n'est pas limité en bande : son repliement est laissé au
  suréchantillonnage (x2 ou x4).

## [0.2.0] - 2026-12-23

### Ajouté

- [1.B] App Mac `miss-tables` (JUCE 9.0.6, option `MISSTABLES_BUILD_APP`) :
  sortie audio courante du Mac à 48 kHz, notes par le port MIDI virtuel
  `miss-tables`, par les entrées cochées dans `Audio / MIDI...` ou par le
  clavier de la fenêtre. Patch donné au lancement, sinon le dernier
  chargé ; boutons `Patch...` et `Reload` ; choix x1 / x2 / x4 ;
  voix actives, charge moyenne et pire bloc à l'écran.
- [1.B] `host/Player` (sans JUCE) : note on, note off, CC 120 / 123, tous
  canaux ; file sans verrou de `../libs/host/` ; rendu par tranches de 64
  au plus, chaque note posée à sa place dans le bloc de la carte (retard
  constant d'un bloc). 6 tests, 41 au total.
- [1.B] MANUEL.md, partie 5 « Jouer le synthé sur le Mac ».

### Modifié

- [0] Le projet prend `../libs/` par `add_subdirectory` (file sans verrou).

### Limites connues

- L'app a été lancée (elle démarre, charge un patch, ouvre son port MIDI),
  mais **aucune note n'a été jouée ni écoutée**.
- Pitch bend, molette, pression et clock ignorés. Un seul canal logique :
  tous les canaux MIDI jouent la même partie.
- Carte à une autre fréquence que 48 kHz : pas de conversion, alerte à
  l'écran.
- Posé sans arbitrage : x2 au lancement de l'app, clavier dans la fenêtre,
  bouton `Reload`, aucune entrée MIDI matérielle cochée au départ.

## [0.1.0] - 2026-12-23

### Ajouté

- [1.A] Moteur hors ligne : une partie, réservoir de 16 voix, 4 opérateurs
  à table par voix, matrice 4 x 4 en modulation de phase calculée
  échantillon par échantillon (cycles et réinjection admis), enveloppe de
  niveau par opérateur et enveloppe d'ampli.
- [1.A] Tables d'onde gardées en spectre, lues dans des copies limitées en
  bande (une par octave). Six tables d'usine : `sine`, `triangle`, `saw`,
  `square`, `sinesaw`, `skewsine`.
- [1.A] Liste de 8 emplacements de matrice, position de 1.0 à 8.0,
  emplacements vides sautés, changement de type par passage par zéro.
  Préréglages `PARA`, `STACK`, `STACK FB`, `2 X 2`, `3 > 1`, `2 > 1 + 1`.
- [1.A] Paramètres déclarés par nom (46 paramètres) et patch JSON
  (`patches/para.json`, `stack.json`, `glide.json`), erreurs levées en
  `PatchError`.
- [1.A] Suréchantillonnage x1, x2 ou x4 du bloc opérateurs + matrice.
- [1.A] `miss-tables-bench` (banc de charge) et `miss-tables-render`
  (rendu WAV d'un patch).
- [1.A] MANUEL.md, première partie.

### Limites connues

- Les cases de type sync et anneau sont lues dans les patchs mais muettes ;
  `RING` et `HYDRA` ne sont pas dans les préréglages.
- Le plancher de 4 voix par partie n'a pas d'objet avec une seule partie.
- La phase des opérateurs repart de zéro à chaque note (réglage à venir).
- Rien n'a été écouté : les profondeurs d'usine (0,5 ; réinjection 0,4),
  l'indice de modulation maximal (2 cycles) et la marge de sortie (0,25)
  sont posés sans écoute.
