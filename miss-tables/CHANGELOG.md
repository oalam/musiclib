# Changelog — miss-tables

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `CMakeLists.txt` : mineure par slice, patch pour un correctif. Chaque
entrée balise sa slice de SPEC.md entre crochets.

## [0.6.0] - 2026-12-23

### Ajouté

- [3.C] **LFO en bande audio.** Une route d'un LFO vers `voice.pitch`,
  `opN.ratio`, `opN.detune`, `opN.level`, `opN.position` ou `amp.level`
  est calculée à chaque échantillon dès que le LFO tourne à 20 Hz ou
  plus. En dessous, et pour toute autre destination, le calcul reste
  d'une valeur par bloc, glissée.
- [3.C] `Synth::setFastLfoHz` : seuil du calcul par échantillon (20 Hz
  d'usine, 0 = toujours).
- [3.C] Banc : situations `8 r. ech.`, `LFO hauteur`, `3 LFO audio`,
  `3 LFO bloc`.
- [3.C] Patchs `cloche`, `grogne`, `montee`. 6 tests de plus, 71 au
  total.

### Limites connues

- Écoutés en rendu hors ligne seulement (`cloche`, `montee`, `grogne`
  réglé à l'écoute) ; jamais joués dans l'app.
- `opN.position` suit le LFO à l'échantillon, mais reste sans effet
  audible : les 6 tables d'usine n'ont qu'un cycle.
- Un LFO vers la hauteur compte en demi-tons : la note monte un peu avec
  la profondeur (440 Hz devient 442,1 Hz à plus ou moins 2,4 demi-tons).
- Formes `square`, `ramp`, `saw` et `random` à vitesse audio : sans
  limitation de bande, le repliement est laissé au suréchantillonnage.
- Position de matrice, panoramique et autres destinations : toujours par
  bloc, donc en escalier sous un LFO rapide.

## [0.5.0] - 2026-12-23

### Ajouté

- [3.B] Modes de LFO `HLD` (valeur prise à la note et tenue), `ONE` (un
  cycle puis l'arrêt), `HLF` (un demi-cycle), en plus de `FRE` et `TRG`.
- [3.B] `lfoN.fade` : fondu bipolaire (positif sortant, négatif entrant),
  durée de fade² x 10 s. `lfoN.phase` : phase de départ.
- [3.B] Tempo : `Synth::setTempo`, mesuré par `host/Player` sur la clock
  MIDI (24 tops par noire), retour à 120 BPM après 2 s sans top.
  L'outil de rendu joue à 160 BPM.
- [3.B] Patchs `gate` et `rampe`. 7 tests de plus, 65 au total.

### Modifié

- [3.B] **Vitesse des LFO à la manière d'Elektron** : `lfoN.speed`
  (-64 à 63) x `lfoN.mult` (`BPM1` à `BPM2K` calés sur le tempo, `FIX1` à
  `FIX2K` sur la base fixe de 120 BPM) remplacent `lfoN.rate` en Hz.
  speed x mult = 128 donne un cycle par mesure. Le patch `breathe` est
  réécrit.

### Limites connues

- Écoutés en rendu hors ligne : `gate` (en place, sans clic), `rampe`
  (glissement par note et vibrato retardé conformes), `breathe` (difficile
  à juger). Clock MIDI jamais essayée avec un vrai
  émetteur. La règle « 128 = une mesure » est celle du manuel Elektron
  de mémoire : à vérifier sur la DT2.
- Au-dessus de quelques dizaines de Hz (multiplicateurs élevés), le LFO
  est calculé une fois par bloc et sonne en escalier : c'est l'objet de
  la 3.C.
- Pas de `SLEW` pour la forme `random`.

## [0.4.0] - 2026-12-23

### Ajouté

- [3.A] **32 routes de modulation** par patch (`routes` dans le JSON) :
  source, destination, profondeur de -1 à 1. Une route ajoute
  profondeur x source x plage du paramètre. La profondeur est un
  paramètre (`routeN.depth`) : une route peut régler celle d'une autre.
- [3.A] Sources, toutes par voix : 3 enveloppes libres ADSR (`env1` à
  `env3`), 4 LFO (`lfo1` à `lfo4` ; formes sine, triangle, ramp, saw,
  square, random ; modes `FRE` et `TRG`), enveloppes des opérateurs et de
  l'ampli, vélocité, pression, suivi de clavier, molettes, 8 macros.
- [3.A] Paramètre `voice.pitch` (-24 à +24 demi-tons).
- [3.A] La position de matrice est lue par voix ; niveaux, panoramiques
  et gain glissent sur le bloc.
- [3.A] MIDI : pression par note et de canal, molette de modulation
  (CC 1), molette de hauteur.
- [3.A] Patchs `breathe` et `pluck` ; situation « 8 routes » au banc.
- [3.A] MANUEL.md, partie « Modulation ». 10 tests de plus, 58 au total.

### Modifié

- [3.A] `Voice::start` prend le patch ; `Voice::process` fait un bloc
  complet (modulation, puis rendu). Un paramètre à choix cite ses valeurs
  par leur nom dans la table des paramètres.
- [3.A] Charge de base en hausse d'environ un quart (16 voix, `STACK FB`,
  x2 : 40 µs avant, 51 µs après), due aux glissements par échantillon et
  à la matrice par voix. Les routes elles-mêmes ne se mesurent pas.

### Limites connues

- Écoutés en rendu hors ligne : `breathe` (bon), `pluck` (chute plutôt
  lisse). Molette et pression jamais essayées au contrôleur. Posé sans
  arbitrage : calcul une
  fois par bloc (1,33 ms), plage du LFO 0,02 à 150 Hz, suivi de clavier
  centré sur la note 60 et plein à 4 octaves, noms des sources.
- Les macros n'ont pas encore de commande MIDI (table NRPN à écrire) :
  elles se règlent dans le patch.
- La molette de hauteur ne fait rien sans route.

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
