---
tags: [projet, spec, journal, miss-tables]
statut: journal
cree: 2026-12-25
---

# ARBITRAGES — miss-tables : cadrages, décisions, mesures et écoutes

Ce fichier est le journal du projet : les cadrages slice par slice, les
décisions datées de l'utilisateur, ce qui a été posé en codant sans
confirmation, les mesures du banc et les retours d'écoute.

- **D'où il vient** : c'est le texte de `SPEC.md` tel qu'il était le
  2026-12-25 (v0.49.0), déplacé ici en entier quand la spec a été
  réduite à la description de l'outil. Les titres sont gardés mot pour
  mot : un renvoi « SPEC.md, « Slice 9 : deux parties » » du code, du
  CHANGELOG ou du manuel se lit ici.
- **Ce qui fait foi** : [SPEC.md](SPEC.md) pour ce que fait l'outil et
  pour la cible ; ce fichier pour le pourquoi, le quand et les chiffres.
  Les descriptions qu'on lit ici sont celles du jour où elles ont été
  écrites ; elles ne sont plus tenues à jour.
- **Pour la suite** : un nouveau cadrage ou un nouvel arbitrage s'ajoute
  ici, dans la section de sa slice ou dans une section neuve ; la
  description qui en découle va dans `SPEC.md`.

Références : [HYDRASYNTH.md](HYDRASYNTH.md) (la machine dont on part),
[VEILLE.md](VEILLE.md) (formats, algorithmes, sources ouvertes),
[DUAL-VCO.md](DUAL-VCO.md) (machine du Syntakt, usage d'EZBOT).

## En une phrase

Un moteur de synthé à tables d'onde en C++, dans l'esprit de l'Hydrasynth
Desktop en plus évolué. C'est un instrument MIDI, comme la DT2 :
`mr-brain` le joue et l'édite depuis la MK2. Le même moteur tourne sur le
Mac (app) et dans une boîte autonome (Pi 5).

```
MK2 --HID--> mr-brain (Python) --MIDI--> DT2
             façade, séquenceur   |
                                  +--MIDI (port virtuel)--> miss-tables (C++)
                                     notes, pression, NRPN,  moteur de synthé
                                     clock, SysEx                 |
                                                                  v
                                              une paire stéréo (2 parties mêlées)
                                                                  |
                              DT2 AUDIO IN <----------------------+
DT2 MAIN OUT --> miss-track (C++) --> sono
                 boucle, transitions, effets
```

**Liaison `mr-brain` ↔ `miss-tables` : tout en MIDI (arbitré le
2026-12-23).** Sur le port virtuel passent les notes, la pression, les
NRPN, la clock et le Start / Stop relayés par `mr-brain` (pour les LFO
calés sur le tempo), et des SysEx pour ce qui n'est pas un paramètre :
charger un patch, créer une route, copier un emplacement de matrice,
décrire la liste des paramètres, renvoyer les écrans. Modèle : les
tables de `miss-track` (sa slice 1 pour les commandes, sa 4.D pour les
écrans). La table des SysEx est à écrire à la slice d'édition.

## D'où on part

- **`miss-track`** : moteur C++ sans JUCE, deux hôtes (app JUCE sur le
  Mac, binaire JACK sur le Pi), bibliothèque `mk2` (HID, LED, écrans),
  effets (`LoopFx`), dessin des écrans de la MK2.
- **`mr-brain`** : façade MK2 en Python, clock suivie, arpège, accords,
  progressions, boucle de gestes, mode `trackz` qui pilote `miss-track`.
- **Notes de lecture et veille** : HYDRASYNTH.md (architecture de
  référence), VEILLE.md (formats de tables, filtres ouverts), DUAL-VCO.md
  (machine du Syntakt, usage d'EZBOT).
- **Pi 3B** : `miss-track` y tient en 8 % d'un coeur, mais la sortie audio
  et l'USB n'y sont pas fiables (slice 8 de `miss-track`, banc Overwitch).

## Décisions arbitrées (2026-12-23)

1. **`mr-brain` est seul maître de la MK2.** `miss-tables` n'ouvre jamais
   la MK2 en HID. Notes, pression et paramètres lui arrivent en MIDI ; les
   pages d'édition du synthé sont un mode de `mr-brain`.
2. **Deux modes : Mac et boîte autonome**, avec le même moteur et le même
   câblage logique (port MIDI virtuel des deux côtés).
3. **La boîte autonome est un Pi 5.** À acheter par l'utilisateur. Pas de
   Daisy pour `miss-tables`.
4. **Bibliothèque partagée dans `music/libs/`, déplacée tout de suite**
   (pas de phase où `miss-tables` lierait les cibles de `miss-track` en
   place). C'est la slice 0.
5. **Pas de plugin VST3** (abandonné le 2026-12-23, après avoir été
   envisagé le matin : l'utilisateur ne veut pas de contrainte pour ça).
   Le moteur reste sans JUCE ni accès au matériel, comme celui de
   `miss-track`, parce qu'il a deux hôtes (Mac et Pi).
6. **Dans la boîte, `miss-track` tourne sur la Daisy et `miss-tables`
   sur le Pi 5** (confirmé le 2026-12-23 ; remplace « deux processus
   audio sur le Pi, reliés par JACK »). La Daisy est celle de la boîte
   réduite de `miss-track` (sa slice 9) : entrée depuis la DT2, sortie
   vers la sono. Le Pi 5 porte `mr-brain` et `miss-tables`, avec une
   seule carte son en sortie : le DAC Sabre I2S de l'utilisateur, vers
   les entrées de la DT2. Une carte, une horloge, pas de pont.

## Orientations et arbitrages du 2026-12-23

Chaque sous-section dit ce qui est arbitré. Ce qui reste en proposition
ou à préciser est repris en fin de document (« Questions ouvertes »).

### « Plus évolué » : vers le Leviasynth, et ouvert aux traitements d'autres synthés

Repère, d'après la page produit du Leviasynth Desktop
(https://www.ashunsoundmachines.com/leviasynth-desk, lue le 2026-12-23 ;
la page se contredit sur certains chiffres de modulation) :

| | Hydrasynth | Leviasynth |
|---|---|---|
| Voix | 8 | 16 |
| Oscillateurs par voix | 3, plus 4 Mutants en chaîne fixe | 8, reliés par un algorithme |
| Liaisons entre oscillateurs | une source FM ou sync par Mutant | plus de 140 algorithmes, algorithme libre gardé dans le patch, fondu entre 8 algorithmes |
| Traitements par oscillateur | 8 modes de Mutant | 7 types : PM, FM, PW, HTE Sync, trois distorsions de phase |
| Formes d'onde | 219 | plus de 300 |
| Filtres | 2 numériques, série ou parallèle | 1 numérique (18 modèles) puis 1 analogique 4 pôles |
| Enveloppes | 5 | 13 (une par oscillateur, plus les autres) |
| Parties | 1 | 2 couches, empilées ou en split, 16 voix partagées |
| Effets | 4 blocs communs | 4 blocs par partie |
| Séquenceur | arpégiateur | 3 pistes de 128 pas, plus l'arpégiateur |

Conséquence d'architecture (confirmée le 2026-12-23) : la voix n'est pas
une chaîne figée mais un assemblage de blocs interchangeables.

- **Opérateurs et algorithme.** Une voix = N opérateurs (un oscillateur à
  table, 2 emplacements de traitement en série, son enveloppe de niveau ;
  2 x 4 = 8 traitements par voix, arbitré le 2026-12-23) et un algorithme qui
  dit qui module qui et qui sort au mixeur. La structure de l'Hydrasynth
  (3 oscillateurs, 2 Mutants en chaîne sur deux d'entre eux) devient un
  algorithme parmi d'autres.
- **Traitements enfichables.** Chaque traitement (Mutant, mode de phase,
  filtre, effet) déclare ses paramètres de la même manière. Deux
  interfaces de calcul (arbitré le 2026-12-23) : **par échantillon**
  pour les traitements d'opérateur, **par bloc** pour les filtres et les
  effets. Ajouter un traitement venu d'un autre synthé = ajouter
  une classe et l'inscrire dans une table, sans toucher au moteur ni au
  format de patch.
- **Paramètres déclarés, pas câblés.** Pages d'édition de `mr-brain`,
  matrice de modulation, NRPN et patch se construisent sur la liste
  déclarée par les blocs.
- **Identité des paramètres (arbitré le 2026-12-23).** Chaque paramètre
  a un identifiant stable, son nom. Patchs et patterns figés du LIVE REC
  du Pi citent ce nom. Les numéros NRPN viennent d'une table fixe tenue
  à la main, pas de l'ordre de déclaration : ajouter un traitement
  n'en décale aucun.
- **Calcul de la matrice (arbitré le 2026-12-23).** Une matrice libre
  admet les cycles (1 > 2 et 2 > 1) et la réinjection. Les 4 opérateurs
  d'une voix se calculent donc ensemble, échantillon par échantillon ;
  chaque case lit la sortie de l'échantillon précédent de son opérateur
  source.
- **Format audio (arbitré le 2026-12-23)** : 48 kHz, blocs de 64
  échantillons, soit 64 / 48 000 = 1,33 ms par bloc.

### Algorithme : matrice libre 4 x 4, préréglages, glissement (arbitré le 2026-12-23)

Demande de l'utilisateur : une matrice libre avec préréglages, en grille
4 x 4, couplée à un paramètre qui glisse d'un préréglage à l'autre,
« pour bien garder le live comme focus principal ».

- **4 opérateurs par voix** (découle de la grille 4 x 4 ; le banc de
  charge dira si ça tient, pas l'inverse).
- **Matrice** : une case par couple « opérateur source vers opérateur
  cible », avec une profondeur. 4 x 4 = 16 cases = les 16 pads de la MK2.
  La diagonale est la réinjection d'un opérateur sur lui-même.
- **Préréglages** : des matrices toutes faites (schémas classiques, dont
  celui de l'Hydrasynth).
- **Glissement** : un paramètre passe d'une matrice à la suivante. Comme
  une matrice n'est que 16 profondeurs, glisser = interpoler 16 nombres :
  le coût est négligeable, contrairement à un fondu entre deux moteurs.
- **Une case = une profondeur et un type (arbitré le 2026-12-23)** :
  modulation de phase, sync ou anneau. Le pad montre le type par sa
  couleur et la profondeur par sa luminosité.
- **Sync progressif (arbitré le 2026-12-23).** La profondeur dose le
  sync : à 0 rien, à fond un hard sync ; entre les deux, à chaque cycle
  de la source, la phase de la cible n'est ramenée que d'une fraction
  vers zéro. Le glissement reste continu, comme pour la phase et
  l'anneau. Sur la diagonale, le type sync est sans effet.
- **Anneau (arbitré le 2026-12-23).** Fondu du direct vers l'anneau :
  sortie de la cible = cible x ((1 - d) + d x source). À d = 0,5, moitié
  direct, moitié anneau ; à 1, anneau pur. Sur la diagonale, l'anneau
  est calculé : l'opérateur est multiplié par lui-même (octave
  au-dessus) et un passe-haut retire la tension continue.

### Liste de matrices et glissement (arbitré le 2026-12-23)

Exemple : emplacement 1 = quatre opérateurs en parallèle, sans
modulation ; emplacement 2 = pile FM, 4 module 3 qui module 2 qui module
1, seul 1 sort. Position 1.0 : quatre voix d'orgue. Position 1.5 : les
sorties de 2, 3 et 4 sont à moitié, les modulations à moitié. Position
2.0 : un seul timbre FM. Un LFO lent sur la position fait respirer le
son entre les deux.

- **8 emplacements par patch**, position de 1.0 à 8.0. Un emplacement
  vide est sauté : les suivants remontent, comme dans la liste de formes
  de l'Hydrasynth.
- **Un emplacement = 16 cases + 4 niveaux de sortie**, soit
  16 + 4 = 20 nombres qui glissent ensemble (plus les 16 types). Les
  niveaux de sortie disent quels opérateurs s'entendent. Le `MIXER`
  garde le panoramique de chaque opérateur et le niveau général.
- **Changement de type : passage par zéro.** Quand deux emplacements
  voisins ont un type différent dans une case, la profondeur descend à
  zéro jusqu'à mi-course, le type change là, puis la profondeur remonte.
  Pas de saut de timbre, même coût de calcul. Ceci remplace la « bascule
  à mi-course » retenue plus tôt le même jour.
- **La position** est un paramètre comme un autre : destination de
  modulation (LFO, enveloppe, pression), paramètre de scène, enregistrée
  par le LIVE REC du Pi.

Disposition des pads dans le module `MATRIX` : une rangée
par opérateur source, `OP 1` en haut comme dans la répartition des
modules ; une colonne par opérateur cible. La diagonale est la
réinjection.

```
              cible
           OP1  OP2  OP3  OP4
source OP1 [13] [14] [15] [16]     13, 10, 7, 4 : réinjection
       OP2 [ 9] [10] [11] [12]     pad 9 : OP 2 module OP 1
       OP3 [ 5] [ 6] [ 7] [ 8]
       OP4 [ 1] [ 2] [ 3] [ 4]
```

Confirmé par l'utilisateur le 2026-12-23 (disposition des pads
ci-dessus comprise) :

- **Édition** : dans `MATRIX`, un encodeur règle la position (ce qu'on
  entend), un autre choisit l'emplacement édité (ce que montrent les
  pads). Pad tenu + encodeur : profondeur de la case ; un autre
  encodeur : son type. Les 4 niveaux de sortie sont sur 4 encodeurs de
  la même page.
- **Préréglages** : une liste de 8 matrices d'usine qu'on copie dans un
  emplacement, choisies à l'encodeur (liste arbitrée le 2026-12-23,
  ci-dessous).
- **Copier un emplacement** vers un autre, pour partir d'une variante.

**Les 8 préréglages d'usine (arbitrés le 2026-12-23).** « 2 > 1 » se
lit « OP 2 module OP 1 ». Les noms courts et les profondeurs d'usine
sont des propositions, à régler à l'écoute.

| N° | Nom | Cases actives | Opérateurs qui sortent |
|---|---|---|---|
| 1 | `PARA` | aucune | 1, 2, 3, 4 |
| 2 | `STACK` | 4 > 3, 3 > 2, 2 > 1 en phase | 1 |
| 3 | `STACK FB` | comme `STACK`, plus la réinjection 4 > 4 | 1 |
| 4 | `2 X 2` | 2 > 1, 4 > 3 en phase | 1, 3 |
| 5 | `3 > 1` | 2 > 1, 3 > 1, 4 > 1 en phase | 1 |
| 6 | `2 > 1 + 1` | 2 > 1, 3 > 1 en phase | 1, 4 |
| 7 | `RING` | 2 > 1, 4 > 3 en anneau | 1, 3 |
| 8 | `HYDRA` | 4 > 1 en phase (Mutant FM-Lin), 1 > 2 en sync à fond (Mutant OSC Sync), 2 > 3 en anneau à 0,5 (ring mod mêlé au direct) ; arbitré le 2026-12-23 | 1, 2, 3 |

### Modulation : 32 routes (arbitré le 2026-12-23)

Une liste de 32 routes par patch : source, destination, profondeur,
comme l'Hydrasynth (sources et destinations de référence dans
HYDRASYNTH.md). Une route se crée par le geste « pad source tenu +
paramètre touché ». Une route peut en moduler une autre.

**Arbitré le 2026-12-23 pour la slice 3 :**

- **Découpage.** 3.A : routes, enveloppes libres, LFO simples (`FRE`,
  `TRG`), vélocité, pression, suivi de clavier, molettes, macros.
  3.B : modes `HLD` / `ONE` / `HLF`, fondu, phase de départ, calage sur
  le tempo. 3.C : LFO en bande audio.
- **LFO toujours par voix**, même en `FRE` : chaque note a le sien, qui
  repart d'où la voix l'avait laissé. Pas de LFO commun à la partie.
- **Enveloppes libres en ADSR**, comme celles des opérateurs et de
  l'ampli. Retard, tenue, courbes et boucle de l'Hydrasynth : plus tard,
  sans casser les patchs.
- **`voice.pitch`**, de -24 à +24 demi-tons, commun aux 4 opérateurs :
  la destination d'un vibrato ou d'une chute de hauteur.

Posé en codant la 3.A, à confirmer :

- **Règle d'une route** : valeur = base + profondeur x source x plage du
  paramètre, bornée à la plage. Profondeur de -1 à 1.
- **Profondeur = paramètre `routeN.depth`**, donc destination possible ;
  un seul niveau de route sur route.
- **Sources** : `env1`-`3`, `lfo1`-`4`, `op1.env`-`op4.env`, `amp.env`,
  `velocity`, `pressure`, `key`, `wheel`, `bend`, `macro1`-`8` (25 ; ni
  LFO unipolaires, ni vélocité de relâchement, ni CC libres).
- **Destinations** : tout paramètre continu. Durées des enveloppes : la
  valeur de base est lue à la note, une route dessus est sans effet
  aujourd'hui.
- **Calcul une fois par bloc** (1,33 ms), par voix ; niveaux,
  panoramiques, gain et matrice glissent sur le bloc. Position de
  matrice par voix (répond en partie à la question ouverte 6).
- **LFO** : 6 formes ; `random` tire une valeur à chaque cycle. (La
  vitesse en Hz de la 3.A a été remplacée en 3.B.)
- **Suivi de clavier** : 0 à la note 60, plus ou moins 1 à 4 octaves.
- **Molette de hauteur** : source seulement, aucun câblage d'office.
- **Macros sans commande MIDI** en attendant la table NRPN (question 26).

**Arbitré le 2026-12-23 pour la 3.B :**

- **Le calage sur le tempo entre dans la 3.B**, avec la clock MIDI :
  l'hôte mesure le tempo (24 tops par noire) et retombe sur 120 BPM
  sans clock.
- **Vitesse en SPD x MULT, comme Elektron** : `lfoN.speed` (-64 à 63)
  x `lfoN.mult` (x1 à x2k, calé sur le tempo ou sur la base fixe de
  120 BPM). Remplace la vitesse en Hz de la 3.A.

Posé en codant la 3.B, à confirmer :

- **speed x mult = 128 = un cycle par mesure de 4 temps** (règle du
  manuel Elektron, citée de mémoire : à vérifier sur la DT2). Vitesse en
  Hz = speed x mult / 128 x tempo / 240.
- **Noms** `BPM1` à `BPM2K` et `FIX1` à `FIX2K` ; défaut 32 x `BPM16`
  (un cycle par temps).
- **`HLD`** : le LFO de la voix tourne, sa valeur est prise à la note.
  **`ONE` / `HLF`** : arrêt sur la valeur de fin de course.
- **Fondu** : durée de fade² x 10 s, linéaire, compté depuis la note
  dans tous les modes.
- **Phase de départ** de 0 à 1, pour `TRG`, `ONE`, `HLF`. Pas de `SLEW`
  pour `random`.
- **Clock** : intervalle lissé (un dixième par top), tempos de 30 à
  300 BPM, retour à 120 après 2 s sans top. Start / Stop ignorés.

**Arbitré le 2026-12-23 pour la 3.C :**

- **Destinations calculées par échantillon** : la hauteur
  (`voice.pitch`, `opN.ratio`, `opN.detune`), les niveaux (`opN.level`,
  `amp.level`) et la position de table (`opN.position`). Le panoramique,
  la position de matrice et le reste restent par bloc.
- **Bascule décidée sur le banc** : le calcul par échantillon d'un LFO
  lent coûte trop (8 routes, 16 voix, x2 : 51 µs par bloc, 86 µs par
  échantillon), d'où un seuil de vitesse.

Posé en codant la 3.C, à confirmer :

- **Seuil à 20 Hz** (`Controls::fastLfoHz`, `Synth::setFastLfoHz`) : le
  bas de la bande audio. Il se lit sur la vitesse courante du LFO, bloc
  par bloc ; un LFO dont la vitesse est modulée passe d'un calcul à
  l'autre en route.
- **Seules les routes dont la source est un LFO** sont rapides. Les
  enveloppes et les autres sources restent par bloc ; la profondeur
  d'une route rapide aussi (une valeur par bloc, sans glissement).
- **Bornes** : la somme des routes rapides d'une destination s'ajoute à
  la valeur du bloc, puis le tout est borné à la plage du paramètre.
- **Hauteur en demi-tons** : la fréquence suit 2^(profondeur x LFO), sa
  moyenne monte avec la profondeur (440 Hz devient 442,1 Hz à plus ou
  moins 2,4 demi-tons). La modulation de fréquence qui tient la note
  reste l'affaire des cases de phase de la matrice.
- **Copie de la table** : celle de la note la plus haute atteinte dans
  le bloc, une seule par bloc.
- **Formes à arêtes** (`square`, `ramp`, `saw`, `random`) sans
  limitation de bande, comme le sync : repliement laissé à x2 / x4.

**8 macros (arbitré le 2026-12-23).** Une macro est une source de plus
dans les 32 routes, pas un second système de modulation : elle n'a pas
de destinations à elle. Les 8 macros sont les 8 encodeurs d'une page du
module `PERF`. **En mode jeu, les 8 encodeurs de la MK2 sont les
8 macros du patch** de la track du synthé choisie (arbitré le
2026-12-23) : une seule page, chaque patch décide de ce qu'ils règlent.

### Filtres : slice 4 (cadrage du 2026-12-23)

Où on en est : la voix sort ses 4 opérateurs droit vers l'ampli. La
slice 4 pose entre les deux les 2 filtres par voix déjà arbitrés.

**Arbitré le 2026-12-23 :**

- **Tous les types de l'Hydrasynth** : les 16 du filtre 1 (ladder 12 et
  24 dB, les mêmes compensés dans le grave, LP Gate, MS20 passe-bas et
  passe-haut, 3-Ler et Steiner en passe-bas / passe-bande / passe-haut,
  1 pôle, 8 pôles, Vowel) et l'état variable à morph du filtre 2.
- **Code : `sst-filters`** (Surge), plutôt qu'une écriture maison.
  Conséquence : `miss-tables` devient GPL-3.0 s'il est diffusé (répond à
  la question ouverte 2).
- **Enveloppe et clavier câblés comme l'Hydrasynth** : `filterN.env`
  (profondeur de `env1`, bipolaire) et `filterN.key` (suivi de clavier)
  par filtre, sans route. LFO, vélocité et le reste passent par les
  32 routes.
- **Des types en plus, en complément de `miss-track`** (remarque de
  l'utilisateur). `miss-track` n'a qu'un filtre à état variable maison
  (`Svf` dans `LoopFx.h` : passe-bas / passe-haut de `FILT`, bandes de
  `KILL`, garde-fous des effets), sans modèle de caractère. Les modèles
  de caractère vivent donc ici.

**Relevé de `sst-filters`** (commit 83ca02c du 2026-12-20, cloné et lu,
rien de compilé) :

- En-têtes seuls, C++20, GPL-3.0. **Dépend de `sst-basic-blocks`**
  (GPL-3.0, pris sur `main` par défaut) et, hors x86, de **`simde`**
  (MIT) : la bibliothèque est écrite en SSE. Le Mac (M4) et le Pi 5 sont
  tous deux en ARM, `simde` est donc requis partout.
- **Calcule 4 voies à la fois** (`QuadFilterUnit`) ; les coefficients se
  refont par bloc et glissent, ce qui colle à l'arbitrage « filtres par
  bloc ». Une interface plus récente existe (`filters_plus_plus`), non
  lue.

| Type Hydrasynth | Dans `sst-filters` | Sinon |
|---|---|---|
| LP Ldr12 / Ldr24, LP Fat12 / Fat24 | Vintage Ladder, Legacy Ladder | |
| LP MS20, HP MS20 | K35 | |
| LP / BP / HP 3-Ler | Tri-Pole | |
| Filtre 2 (état variable à morph) | OB-Xd 12 dB ou Cytomic SVF | |
| LP / BP / HP Stn12 | absent | à écrire |
| LP Gate | absent | à écrire |
| LP 1 Pole, LP 8 Pole | absent tels quels | cascades à écrire |
| Vowel | absent | à écrire |
| hors Hydrasynth | diode ladder (303), peigne + et -, échantillonneur-bloqueur, cutoff warp, resonance warp, passe-tout | |

**Découpage confirmé le 2026-12-23** (il s'écarte de « tous les modèles
d'un coup » : 6 types sur 16 sont à écrire à la main) :

| Slice | Contenu |
|---|---|
| 4.A | Socle : les trois dépendances épinglées par commit ; 2 filtres par voix, en stéréo ; série ou parallèle ; part filtre 1 / filtre 2 par opérateur ; `filterN.type`, `.cutoff`, `.res`, `.drive`, `.env`, `.key` ; les types que `sst-filters` fournit (ladders, MS20, 3-Ler, état variable à morph) ; coût au banc |
| 4.B | Les types à écrire : Steiner, LP Gate, 1 pôle, 8 pôles, Vowel |
| 4.C | Les types hors Hydrasynth : diode ladder, peignes, échantillonneur-bloqueur, warps |

Arbitré le 2026-12-23, avant de coder la 4.A :

- **Les deux filtres choisissent dans la même liste** de types (sur
  l'Hydrasynth, le filtre 2 n'a que l'état variable).
- **`filterN.cutoff` en Hz** dans le patch (20 à 20 000), et non en
  demi-tons comme proposé. La modulation se convertit à chaque bloc :
  une route vers un paramètre en Hz compte en octaves (profondeur 1 =
  toute la plage, soit 10 octaves), l'enveloppe et le clavier aussi.
- **Filtres en stéréo, 4 voix regroupées par calcul** (et non 2 voies
  sur 4 par voix, comme proposé) : le panoramique par opérateur est
  avant les filtres ; un calcul à 4 voies traite le côté gauche de
  4 voix, un autre leur côté droit. La boucle des voix est revue : une
  voix écrit ses deux entrées de filtre et le gain de son ampli dans un
  bus, la banque de filtres (`engine/Filters`) fait le reste.
- **`sst-basic-blocks` épinglé sur un commit**, pas sur `main`.
- **Partage avec `miss-track`** : non prévu. La boîte porte `miss-track`
  sur la Daisy (Cortex-M7), où du SSE traduit et la GPL pèsent ; à
  rouvrir si l'app Mac de `miss-track` veut ces filtres.

**Fait en 4.A (v0.7.0, 2026-12-23), à savoir pour la suite :**

- Dépendances épinglées : `sst-filters` 83ca02c, `sst-basic-blocks`
  492c27f, `simde` 587e10c (archive avec empreinte SHA-256).
- Paramètres : `filterN.type`, `.cutoff`, `.res`, `.drive`, `.morph`,
  `.env`, `.key` (N = 1, 2), `filter.routing` (`SER`, `PAR`),
  `opN.filter2` (part de l'opérateur envoyée au filtre 2, en parallèle).
  **Posés sans confirmation** : les noms `filter.routing` et
  `opN.filter2`, le paramètre `filterN.morph` (requis par l'état
  variable), le type `OFF` par défaut (un patch sans filtre sonne comme
  avant, au bit près), `filterN.env` à 1 = 10 octaves, `filterN.key`
  de -2 à 2 centré sur le do 4, en série les deux entrées passent
  ensemble dans le filtre 1.
- Types livrés (10) : `OFF`, `LP Ldr24` (Vintage Ladder type 1),
  `LP Fat12` et `LP Fat24` (Legacy Ladder, dont le grave est compensé),
  `LP MS20` et `HP MS20` (K35, saturation légère), `BP 3-Ler` et
  `HP 3-Ler` (Tri-Pole), `SVF LBH` et `SVF LNH` (SVF de Cytomic, avec
  des coefficients de mélange faits ici pour le morph).
- **Écarts avec le relevé sur papier**, constatés à la mesure :
  - **`LP 3-Ler` n'est pas livré.** Le Tri-Pole de `sst-filters` ne
    donne aucun passe-bas exploitable : ses variantes « Low -> Low ->
    Low » laissent passer l'aigu (cutoff à 1 kHz : entre +1 et +3 dB à
    8 kHz, à 48 comme à 96 kHz). Renvoyé à la 4.B. Les variantes
    retenues pour `BP 3-Ler` (High -> Low -> High, sortie 2) et
    `HP 3-Ler` (High -> High -> High, sortie 3) ont été choisies sur
    mesure ; la résonance déplace la bosse du passe-bande vers l'aigu.
  - **`LP Ldr12` n'est pas livré** : `sst-filters` n'a pas de ladder
    12 dB sans compensation du grave (le Vintage Ladder n'existe qu'en
    24 dB). Renvoyé à la 4.B.
- **Drive** : gain d'entrée jusqu'à 24 dB puis écrêteur doux, fondu avec
  le direct, avant chaque filtre. Posé sans écoute, comme la saturation
  légère des MS20.
- Le Legacy Ladder plafonne son cutoff à 0,187 x la fréquence de calcul
  (9 kHz en x1, 18 kHz en x2).
- Coût au banc : voir README.md. Les types chers sont `LP Ldr24`
  (environ 5 µs par voix et par bloc en x1) et les 3-Ler (3 µs) ; les
  autres ne se distinguent pas du bruit de mesure.
- Écoute : rendus hors ligne de `filtre` et `deux-filtres` jugés bons
  par l'utilisateur le 2026-12-23. Les autres types (`LP Ldr24`, 3-Ler,
  `HP MS20`, `SVF LNH`) n'ont pas de patch d'écoute.

**96 kHz si le Pi 5 suit (orientation de l'utilisateur, 2026-12-23).**
Rien à coder avant la mesure du Pi 5. Le banc donne déjà le repère : le
facteur x2 calcule opérateurs, matrice et filtres à 96 kHz. À préciser
le moment venu : calcul à 96 kHz avec sortie à 48 kHz (c'est le x2
actuel), ou format de sortie à 96 kHz.

#### Slice 4.B : les types à écrire (cadrage du 2026-12-23)

Où on en est : 10 types livrés en 4.A. Il en manque 9 pour couvrir
l'Hydrasynth : `LP Ldr12`, `LP Gate`, `LP 3-Ler`, `LP Stn12`,
`BP Stn12`, `HP Stn12`, `LP 1 Pole`, `LP 8 Pole`, `Vowel`.

**Mesuré avant de cadrer** (cutoff 1 kHz, sinus à 0,1, 48 kHz, gain en
dB), pour savoir ce que `sst-filters` peut encore fournir :

| Modèle de `sst-filters` | 100 Hz | 1 kHz | 4 kHz | 16 kHz | Lecture |
|---|---|---|---|---|---|
| Legacy Ladder 6 dB | -0,2 | -3,0 | -12,2 | -22,4 | vrai 1 pôle, mais la résonance y fait une bosse (+15 dB à 0,7) |
| Legacy Ladder 18 dB | -0,2 | -9,0 | -36,6 | -67,4 | vrai 3 pôles, grave compensé |
| Clean 24 dB SVF | -0,1 | -6,0 | -49,0 | -113,8 | 24 dB propre ; deux à la suite font 48 dB |
| OB-Xd 24 dB, sorties 6 / 12 / 18 dB | -28,8 | -28,7 à -34,7 | -28,7 à -53,6 | -28,7 à -85,5 | niveau 29 dB trop bas, sortie 6 dB plate : inutilisable tel quel |
| OB-Xd Xpander LP1 / LP3 | -28,8 | -28,7 / -34,7 | -28,7 / -53,6 | -28,7 / -85,5 | même défaut |

**Modèles retenus** (proposés le 2026-12-23 ; l'utilisateur a répondu aux
trois questions ci-dessous sans objection sur le tableau) :

| Type | Modèle proposé | Écrit ici ? |
|---|---|---|
| `LP 1 Pole` | un pôle à zéro retard, sans résonance (`filterN.res` sans effet, comme sur l'Hydrasynth) | oui, 10 lignes |
| `LP 8 Pole` | deux Clean 24 dB SVF de `sst-filters` à la suite, résonance sur le second seulement | non, assemblage |
| `LP 3-Ler` | Legacy Ladder 18 dB de `sst-filters` : 3 pôles, mais ce n'est pas le circuit Threeler | non |
| `LP Ldr12` | ladder 4 pôles à zéro retard, sortie prise au 2e pôle, sans compensation du grave | oui |
| `LP Stn12`, `BP Stn12`, `HP Stn12` | Steiner-Parker : Sallen-Key 2 pôles à zéro retard d'après Zavalishin, écrêtage à diodes dans la boucle de résonance, les trois entrées du circuit donnant les trois réponses | oui, le plus gros morceau |
| `LP Gate` | passe-bas 2 pôles dont le cutoff et le gain suivent ensemble `filterN.cutoff` (fermé = silence et sourd, ouvert = fort et clair), `filterN.res` léger | oui |
| `Vowel` | 3 passe-bande en parallèle (formants) ; `filterN.morph` parcourt A-E-I-O-U, `filterN.cutoff` décale les formants, `filterN.res` les resserre | oui |

- **Les types écrits ici le sont à 4 voies**, avec la même signature que
  ceux de `sst-filters` (`QuadFilterUnitState`, coefficients glissés) :
  la banque de la 4.A les appelle sans cas particulier.
- **`Vowel` : `filterN.morph` sert de position de voyelle** plutôt qu'un
  paramètre `Control` de plus ; l'ordre des voyelles (`Vow Order`, 8
  ordres sur l'Hydrasynth) n'est pas repris, un seul ordre A-E-I-O-U.
- **Découpage** : 4.B1 les types sans écriture lourde (`LP 1 Pole`,
  `LP 8 Pole`, `LP 3-Ler`, `LP Ldr12`) ; 4.B2 Steiner ; 4.B3 `LP Gate`
  et `Vowel`. Chacune avec ses tests de réponse, son coût au banc et un
  patch d'écoute.

Arbitré le 2026-12-23 :

1. **`LP 3-Ler` = Legacy Ladder 18 dB** : accepté, bien que ce ne soit
   pas le circuit Threeler.
2. **`LP Gate` : `filterN.cutoff` ouvre la porte.**
3. **Ordre** laissé libre : 4.B1, puis 4.B2 (Steiner), puis 4.B3.

**Fait en 4.B1 (v0.8.0, 2026-12-23)** : `LP 1 Pole` et `LP Ldr12`
écrits dans `engine/Filters.cpp` à 4 voies, `LP 8 Pole` (second étage
d'état par filtre) et `LP 3-Ler`. Posé sans écoute dans `LP Ldr12` :
réinjection de 3,9 à résonance 1 (juste sous l'auto-oscillation) et
écrêteur doux à l'entrée de l'échelle. Coût au banc : aucun des quatre
ne se distingue du bruit de mesure (README.md). Patch d'écoute `poles`
(`LP Ldr12` à gauche, `LP 8 Pole` à droite), rendu sans écrêtage, à
écouter.

**Fait en 4.B2 (v0.9.0, 2026-12-23)** : `LP Stn12`, `BP Stn12`,
`HP Stn12`. **Écart avec le cadrage** : le coeur n'est pas le
Sallen-Key de Zavalishin mais un état variable à zéro retard (mêmes
réponses 12 dB pour les trois sorties), dont la boucle de résonance est
écrêtée : l'état de la bande passe par un écrêteur doux (niveau 2). La
résonance à fond dépasse l'amortissement nul (facteur 1,03) : le filtre
chante seul, borné par l'écrêteur (testé). Niveau d'écrêtage et
dépassement posés sans écoute. À reprendre en vrai Sallen-Key si le
caractère ne convient pas à l'écoute. Patch `steiner`.

**Fait en 4.B3 (v0.10.0, 2026-12-23)** : `LP Gate` et `Vowel`.

- `LP Gate` : passe-bas 2 pôles, niveau = carré de la position du cutoff
  dans sa plage (20 Hz : silence ; 632 Hz, milieu de la plage : un
  quart ; 20 kHz : direct). `filterN.env` en fait une porte frappée par
  l'enveloppe 1. Courbe du niveau posée sans écoute. Patch `porte`.
- `Vowel` : 3 passe-bande en parallèle, niveaux 1, 1/2, 1/4, formants
  d'école (voix d'homme) pour A, E, I, O, U. `filterN.morph` va de A (0)
  à U (1), I au milieu. **`filterN.cutoff` à fond (défaut) laisse les
  formants à leur place ; plus bas, ils descendent, jusqu'à 2 octaves à
  20 Hz** : choix fait ici, le cadrage disait seulement « décale ».
  `filterN.res` resserre les formants. Le niveau de sortie est bas
  (patch `voyelles` : crête à -17 dBFS) : pas de compensation, à voir à
  l'écoute.
- Coût au banc : Steiner, `LP Gate` et `Vowel` restent dans le bruit de
  mesure (README.md).

La 4.B est complète : 19 types, soit les 16 du filtre 1 de l'Hydrasynth
(dont `LP 3-Ler` par un autre circuit), les deux états variables du
filtre 2 et `OFF`.

#### Slice 4.C : les types hors Hydrasynth (cadrage du 2026-12-23)

Où on en est : `sst-filters` porte des modèles que l'Hydrasynth n'a pas.
Ils demandent peu de code : la banque de la 4.A les appelle tels quels,
sauf les peignes, qui veulent une ligne à retard par voie.

**Mesuré avant de cadrer** (cutoff 1 kHz, sinus à 0,1, 48 kHz, gain en
dB à 100 Hz / 1 kHz / 4 kHz) :

| Modèle | Résonance 0 | Résonance 0,7 | Lecture |
|---|---|---|---|
| Diode Ladder 24 dB | -2,8 / -29,3 / -66,8 | -7,2 / -13,7 / -54,1 | passe-bas net ; coupe bien plus bas que le cutoff demandé (-17,8 dB à 500 Hz sans résonance) |
| Diode Ladder 12 dB | -5,2 / -23,2 / -41,8 | -9,6 / -7,6 / -29,0 | idem |
| Cutoff Warp passe-bas, 1 étage tanh | 3,0 / -13,5 / -26,4 | 5,5 / 11,7 / -17,5 | fonctionne |
| Cutoff Warp passe-bas, 4 étages OJD | 13,0 / -55,1 / -106,3 | -8,6 / 16,0 / -96,8 | fonctionne, niveau très variable (+13 dB dans le grave) |
| Resonance Warp passe-bas, 1 étage tanh | -3,4 / -20,0 / -32,8 | -0,1 / 7,9 / -23,9 | fonctionne |
| Passe-tout | 0 / 0 / 0 | 0 / 0 / 0 | fonctionne (phase seule) |

Peignes et échantillonneur-bloqueur non mesurés (le premier veut ses
lignes à retard, le second ne se lit pas sur un sinus).

**Propositions, à confirmer avant de coder** :

| Type | Modèle de `sst-filters` | Remarque |
|---|---|---|
| `LP Diode` | Diode Ladder 24 dB | le filtre de la famille « acide type 303 » ; son cutoff décalé vers le grave est laissé tel quel |
| `Comb +`, `Comb -` | peignes à réinjection positive et négative, mélange continu | `filterN.cutoff` = hauteur du peigne, `filterN.res` = réinjection, `filterN.morph` = part du signal retardé ; avec `filterN.key` à 1 le peigne suit la note |
| `S&H` | échantillonneur-bloqueur | `filterN.cutoff` = cadence de l'échantillonnage |
| `LP CWarp`, `BP CWarp` | Cutoff Warp, 2 étages tanh | un type par réponse, saturateur fixe |
| `LP RWarp`, `BP RWarp` | Resonance Warp, 2 étages tanh | idem |
| `AP` | passe-tout 12 dB | utile surtout en parallèle avec l'autre filtre (phaser) |

- **Peignes** : une ligne de 2 048 échantillons par voie, soit
  2 filtres x 2 côtés x 16 voix x 8 ko = 512 ko, allouée une fois à la
  construction. Note la plus grave : 48 000 / 2 048 = 23 Hz en x1,
  47 Hz en x2, 94 Hz en x4.
- **En une seule slice** : 9 types, sans écriture de modèle.

Arbitré le 2026-12-23 :

1. **Warps : 4 types** (passe-bas et passe-bande de chaque famille,
   2 étages tanh).
2. **Diode : 24 dB et 12 dB** (`LP Diode24`, `LP Diode12`).
3. **`AP` gardé.**

**Fait en 4.C (v0.11.0, 2026-12-23)** : 10 types, `LP Diode24`,
`LP Diode12`, `Comb +`, `Comb -`, `S&H`, `LP CWarp`, `BP CWarp`,
`LP RWarp`, `BP RWarp`, `AP`. 94 tests verts.

- **Peignes, `filterN.morph`** : 0 = direct et retardé à parts égales
  (le peigne classique), 1 = retardé seul. Le cadrage disait « part du
  signal retardé » : à 0 le peigne n'aurait rien fait, d'où ce choix.
  La ligne à retard repart de zéro à chaque note.
- Coût au banc : README.md.
- Patchs d'écoute `acide` (`LP Diode24`) et `peigne` (`Comb +` qui suit
  la note). Warps, `S&H` et `AP` sans patch d'écoute.

La slice 4 est complète : 29 types de filtre, `OFF` compris.

### Tables à plusieurs cycles : slice 5 (cadrage du 2026-12-23)

**D'où on part.** Depuis la 1.A, `Wavetable` sait garder N cycles et
fondre de l'un à l'autre (`opN.position`, calculée par échantillon
depuis la 3.C), mais les 6 tables d'usine n'ont qu'un cycle : la
position ne s'entend pas. La slice 5 apporte les tables.

**Arbitré le 2026-12-23 :**

- **Trois sources de tables** : fichiers WAV 2048 x N, tables d'usine
  calculées, liste de 8 formes par opérateur à la manière de la
  Wavelist de l'Hydrasynth.
- **Dossier `miss-tables/tables/`**, à côté de `patches/`, dans le
  dépôt. Le sous-dossier `tables/tiers/` est ignoré par git : il reçoit
  les tables de banques sous droit d'auteur (Serum, packs).
- **4 tables d'usine calculées, 64 cycles chacune** :

  | Nom | Balayage de la position 0 à 1 |
  |---|---|
  | `harmo` | du sinus vers la scie : les harmoniques entrent un à un, de 1 à 64 |
  | `pwm` | impulsion dont la largeur va de 50 % (carré) à 3 % |
  | `fold` | sinus replié de plus en plus fort |
  | `formant` | une bosse d'harmoniques qui monte dans le spectre |

- **Morphing spectral entre deux cycles, calculé en direct par voix**
  (et non cuit au chargement). Le fondu se fait sur les amplitudes et
  les phases des harmoniques. Conséquence acceptée : en morphing
  spectral, `opN.position` ne suit plus un LFO audio à l'échantillon.

**Découpage.**

| Sous-slice | Contenu |
|---|---|
| 5.A | Banque de tables : fichiers WAV de `tables/`, 4 tables d'usine à 64 cycles, table citée par son nom dans le patch. Lecture par le mélange simple qui existe. |
| 5.B | Morphing spectral en direct : réglage par opérateur, calcul par voix, mesure au banc. |
| 5.C | Liste de 8 formes par opérateur. |
| 5.D | Lecture des vraies tables : taille de cycle écrite dans le fichier, cycle ramené à 2 048, reste ignoré (ajoutée le 2026-12-24). |

**5.A, propositions (posées en codant, à confirmer ou retirer).**

- **Fichier** : WAV mono (premier canal d'un fichier stéréo), PCM 16,
  24 ou 32 bits ou flottant 32 bits, de 1 à 256 cycles de
  2 048 échantillons mis bout à bout. Une longueur qui n'est pas un
  multiple de 2 048 est refusée (le fichier n'est pas à ce format). La
  fréquence d'échantillonnage du fichier est ignorée. Pas de mise à
  niveau : le fichier est lu tel quel, sa composante continue retirée.
- **Nom** : celui du fichier sans `.wav`. `"op1.table": "basse01"` lit
  `tables/basse01.wav`, sinon `tables/tiers/basse01.wav`. Un nom d'usine
  l'emporte sur un fichier du même nom.
- **Où est `tables/`** : à côté du dossier du patch
  (`patches/x.json` lit `tables/`).
- **Lecture au chargement du patch**, hors du fil audio. Une table lue
  reste en mémoire jusqu'à la fin du programme ; un fichier modifié
  n'est relu qu'au lancement suivant. 256 tables au plus par lancement.
- **Mémoire** : 11 copies par cycle x 2 049 valeurs x 4 octets = 90 ko
  par cycle, soit 5,8 Mo pour 64 cycles et 23 Mo pour 256.
- **Erreur** : table introuvable ou fichier refusé = patch refusé, avec
  le motif, comme pour un paramètre inconnu.
- **Tables d'usine calculées** : chaque cycle est ramené à une crête
  de 1.
- **`opN.table` n'a pas de numéro stable** au-delà des tables d'usine :
  seul le nom compte. À reprendre avec la table NRPN (question 26).

**Fait en 5.A, à savoir pour la suite.**

- **`engine/TableBank`** : la banque du processus, tables d'usine en
  tête. `opN.table` est un indice dans la banque (plage 0 à 255) ; le
  patch cite un nom, résolu au chargement.
- **Coût** (Mac, `STACK FB`, 16 voix, les 4 opérateurs entre deux
  cycles) : 56,9 µs contre 51,4 en x2, 114,1 contre 105,2 en x4.
- **Anciens patchs** : rendu de `stack` identique à l'octet près avant
  et après.
- **Posé sans écoute** : courbes des 4 tables d'usine (repli de pi / 2
  à 4 pi, bosse de formant large de 1 + centre / 8 harmoniques,
  fondamental tenu à 0,3 au moins).
- **Aucun fichier de table dans le dépôt** : la lecture des WAV n'est
  couverte que par les tests (fichiers écrits par le test).
- **Essai sur de vraies tables le 2026-12-24** : 57 fichiers WAV du
  dépôt de Surge XT (6 par dossier), 7 posés dans `tables/tiers/` et
  rendus avec `balayage` (`~/Desktop/miss-tables-tables/`).
  - Lus correctement : les tables à cycles de 2 048, qu'elles le
    déclarent par un bloc `clm ` (Serum : Venus Theory, Qonundrai) ou
    par un bloc `srge` (Surge : TNMG). Ocean Swift, d'abord compté ici,
    était lu de travers : ses cycles font 1 024, écrits dans la boucle
    du bloc `smpl` (constat de la 5.D).
  - Refusés : 20 fichiers sur 57, dont la longueur n'est pas un
    multiple de 2 048 (cycles de 128 ou 256 des E-mu, 32 échantillons
    en trop après 24 cycles chez Philippe Favre, tables `Generated` et
    `Sampled` de Surge).
  - **Lus de travers, sans erreur** : les tables à cycles de 4 096
    (A.Liv, `srge` 4096) sont prises pour deux fois plus de cycles de
    2 048 ; de même tout fichier à cycles de 128, 256, 512 ou 1 024
    dont la longueur tombe sur un multiple de 2 048 (2 E-mu sur 6).
  - Le lecteur ignorait la taille de cycle écrite dans le fichier
    (`clm `, `srge`, boucle du bloc `smpl`) : corrigé en 5.D.

**5.D faite le 2026-12-24** (v0.39.0, 247 tests verts dont 4 nouveaux),
demandée par l'utilisateur après l'essai ci-dessus : « code les 3
points », sans cadrage à part.

1. **Taille du cycle lue dans le fichier** : bloc `clm ` (texte
   `<!>2048 ...`), sinon bloc `srge` (version puis taille), sinon
   première boucle du bloc `smpl` (fin - début + 1).
2. **Cycle ramené à 2 048 par son spectre** : transformée directe du
   cycle sur ses `min((taille - 1) / 2, 1 023)` premiers harmoniques,
   posés dans un spectre de 2 048 points, transformée inverse. La forme
   ne change pas ; un cycle de plus de 2 048 perd ce qui dépasse, sans
   repliement.
3. **Reste en fin de fichier ignoré** quand la taille est écrite.

- **Essai** : sur les 490 WAV du dépôt de Surge XT, 468 lus (avant
  la 5.D, sur l'échantillon de 57 : 20 refusés, et une partie des 37
  acceptés lus de travers). Les 22 refus sont justes : 21 sons d'un coup des dossiers
  `Oneshot` des E-mu (pas des tables) et une table de plus de
  256 cycles (A.Liv, `crust-wave-6`).
- **Rendus de référence** : les 288 sont identiques à l'octet (aucun
  patch du dépôt ne lit de fichier).
- **Tables posées dans `tables/tiers/`** (ignoré par git, rien n'est
  redistribué) : les 468 de Surge XT (GPL-3.0, collections A.Liv, E-mu,
  Ocean Swift, Philippe Favre, Qonundrai, TNMG, Venus Theory) et les
  4 358 formes AKWF d'Adventure Kid (CC0, cycles isolés de 1 024 du
  dossier `AKWF--Surge/AKWF-1024`, toutes lues), soit 4 826 fichiers. Un
  sous-dossier par banque (demande de l'utilisateur, v0.39.1) : `a-liv`
  44, `akwf` 4 358, `emu` 31, `emu-vsco` 117, `ocean-swift-synthesis`
  50, `philippe-favre` 127, `qonundrai` 22, `surge` 10 (tables de base
  de Surge), `tnmg` 17, `venus-theory` 50. La table se cite avec son
  dossier : `venus-theory/acid-vt-acid-1`, `akwf/0001`. Les
  banques derrière Gumroad ou un e-mail (Devoted Cycles, KRC Mathwaves,
  kimura taro, Roikat) et les tables de Vital (format interne, compte)
  ne sont pas prises.
- **Posé en codant la 5.D**, à confirmer :
  - sans taille écrite : 2 048 si la longueur en est un multiple, sinon
    un fichier de 16 à 4 096 échantillons est un cycle isolé, sinon
    refus ;
  - tailles lues : de 16 à 8 192 échantillons par cycle ;
  - `clm ` l'emporte sur `srge`, `srge` sur `smpl` ;
  - plus de 256 cycles : toujours refusé, pas de table tronquée ;
  - une banque WaveEdit (64 x 256 sans taille écrite, 16 384
    échantillons) reste lue de travers comme 8 cycles de 2 048 : rien
    dans le fichier ne permet de le savoir ;
  - les fichiers `.wt` de Surge et `.vitaltable` de Vital ne sont pas
    lus ;
  - un nom de table peut porter des sous-dossiers (`banque/nom`, tout
    niveau), dans `tables/` comme dans `tables/tiers/` ; il ne sort
    jamais du dossier (`..`, segment vide et barre inverse refusés) ;
    le nom de la table dans la banque est le nom complet, dossier
    compris.
- Rendus d'écoute avec le patch `balayage` dans
  `~/Desktop/miss-tables-tables/` (7 tables, dont les 4 cas lus de
  travers ou refusés avant).

**5.B, cadrage (à confirmer avant de coder).**

- **Réglage `opN.morph`** : `MIX` (mélange simple des deux cycles
  voisins, lecture d'aujourd'hui, position à l'échantillon) ou `SPEC`
  (morphing spectral). Garder `MIX` laisse comparer à l'oreille et ne
  coûte rien aux tables d'un seul cycle. Valeur par défaut : à choisir.
- **Calcul** : pour chaque harmonique, amplitude interpolée en ligne
  droite, phase interpolée par le plus court chemin ; une transformée
  inverse donne le cycle entendu. Une fois par bloc, et seulement si la
  position ou l'octave de la note a bougé. Le cycle précédent et le
  nouveau sont fondus sur la durée du bloc, pour qu'aucune marche ne
  s'entende.
- **Taille de la transformée selon la note** : 2 048 points dans le
  grave, moins dans l'aigu (il y a moins d'harmoniques à garder).
- **Coût** : inconnu. Le banc le mesure d'abord (16 voix, 4 opérateurs
  balayés) ; si un coeur n'y suffit pas, mise à jour un bloc sur deux
  ou sur quatre.
- **Écart attendu avec `MIX`** : nul sur `harmo` et `formant`, dont
  tous les harmoniques gardent la même phase d'un cycle à l'autre ;
  audible sur `pwm`, `fold` et les tables de fichier.
- **Transformée** : celle du moteur, reprise pour le temps réel (sans
  allocation, tables de sinus précalculées). Une bibliothèque (pffft)
  seulement si la mesure le demande.

**Fait en 5.B, à savoir pour la suite.**

- **Codé tel que cadré ci-dessus**, sur le « go » de l'utilisateur, sans
  confirmation point par point. `opN.morph` vaut `SPEC` par défaut ; les
  patchs de la 5.A sonnent donc en morphing spectral.
- **Écoute du 2026-12-23 (rendus hors ligne, x2)** : `largeur` en `SPEC`
  jugé plus riche qu'en `MIX`, sans zézaiement pendant le balayage ;
  `SPEC` préféré, donc gardé par défaut. `repli`, `balayage` et
  `formant` sans retour ; notes hautes et x1 non comparés.
- **Coût mesuré, bien sous l'estimation du cadrage** (Mac M4 Pro,
  `STACK FB`, 16 voix, 4 opérateurs sur `pwm`, moyenne par bloc de
  1 333 µs) :

  | | x1 | x2 | x4 |
  |---|---|---|---|
  | une table d'un cycle | 24,1 µs | 50,9 µs | 102,6 µs |
  | `MIX`, entre deux cycles | 27,4 µs | 54,6 µs | 110,3 µs |
  | `SPEC`, position fixe | 25,8 µs | 52,7 µs | 109,4 µs |
  | `SPEC`, position promenée par un LFO | 78,4 µs | 165,8 µs (12,4 %) | 321,1 µs (24,1 %) |

  Une position fixe ne coûte rien (aucun recalcul). Promenée, les
  64 cycles recalculés par bloc coûtent (165,8 - 52,7) / 64 = 1,8 µs
  l'un en x2, 3,3 µs en x4. Pire bloc 380,9 µs en x4 (28,6 %).
- **Une mise à jour par bloc** (`Voice::morphBlocks = 1`) ; passer à 2
  ou 4 si le Pi 5 le demande : le fondu s'allonge d'autant.
- **Taille du cycle calculé** : 4 points par période de l'harmonique le
  plus haut (le cadrage ne fixait pas le chiffre), de 64 à 2 048 points.
  La lecture en mélange en a davantage dans l'aigu : à comparer à
  l'écoute sur des notes hautes.
- **Bande du cycle** : celle de la copie par octave qu'aurait lue le
  mélange, pas une coupe exacte à la note.
- **Route d'un LFO audio vers `opN.position` en `SPEC`** : lue une fois
  par bloc (750 fois par seconde), donc repliée au-dessus de 375 Hz.
  `MIX` garde le calcul par échantillon.
- **Phases opposées à mi-chemin** (cas limite) : la phase saute de celle
  du premier cycle à celle du second.
- **Transformée maison**, complexe, tables précalculées ; pas de pffft.
- **Mémoire** : 2 cycles de 2 049 valeurs par opérateur et par voix,
  soit 16 voix x 4 x 2 x 2 049 x 4 octets = 1 Mo, alloué à la
  construction ; par table à plusieurs cycles, 12 octets par harmonique
  et par cycle (0,8 Mo pour 64 cycles).

**5.C, cadrage (à confirmer avant de coder).**

- 8 emplacements par opérateur ; chacun cite une table et un cycle, ou
  reste vide ; les vides sont sautés, comme dans la liste de matrices.
- `opN.position` parcourt alors la liste de la première à la dernière
  forme.
- Écrit dans le patch, par opérateur ; un opérateur sans liste lit sa
  table `opN.table` comme avant.

**Fait en 5.C, à savoir pour la suite.**

- **Codé tel que cadré**, sur le « continue » de l'utilisateur, sans
  confirmation point par point.
- **Dans le patch** : `"wavelists": { "op1": [ { "table": "saw" },
  null, { "table": "harmo", "cycle": 32 } ] }`. `cycle` se compte à
  partir de 1 et vaut 1 par défaut. Une liste l'emporte sur `opN.table`.
- **La liste devient une table du patch** (`Patch::wavelists`), faite
  au chargement à partir des spectres piochés ; elle se lit comme une
  table de fichier, en `SPEC` ou en `MIX`.
- **`opN.position` reste de 0 à 1**, de la première à la dernière forme
  (et non de 1.0 à 8.0 comme le WaveScan de l'Hydrasynth) : avec
  8 formes, un pas de 1 / 7 = 0,143 par forme.
- **La liste n'est pas un paramètre** : elle ne se règle pas en jeu, pas
  de scène ni de NRPN. À reprendre avec la page d'édition `OP`.
- **Niveau** : chaque forme garde le niveau de sa table d'origine.
- **Écoute du 2026-12-23 (rendus hors ligne, x2, patch `formes`)** :
  les formes se reconnaissent au passage ; en `MIX` le son se creuse
  peut-être légèrement entre deux formes et le niveau y baisse un peu,
  pas en `SPEC`.

### Deux voies : deux instruments joués en même temps (arbitré le 2026-12-23)

Deux parties, chacune avec son patch, jouées en même temps par
`mr-brain` sur deux canaux MIDI. **16 voix partagées (arbitré le
2026-12-23)** : un réservoir commun réparti à la demande entre les deux
parties, comme le Leviasynth. **Vol de voix (arbitré le 2026-12-23)** :
quand le réservoir est plein, la voix relâchée la plus ancienne cède
d'abord, puis la plus ancienne tenue ; chaque partie garde un plancher
de 4 voix que l'autre ne peut pas lui prendre (4 + 4 = 8 voix
réservées, 16 - 8 = 8 voix libres). À préciser : le coût de l'unisson
dans ce réservoir. Une seule paire de sorties
physiques pour l'instant (« peut-être », dit l'utilisateur) : les deux
parties y sont mêlées et la paire entre dans les entrées audio de la DT2.

**Jeu depuis la MK2 (arbitré le 2026-12-23)** : parties empilées ou en
split de notes, comme les modes du Leviasynth. Empilées : un pad joue les
deux parties. Split : la partie dépend du pad joué (détail plus bas,
« Split »).

**Tracks 17 et 18 dans `mr-brain` (arbitré le 2026-12-23).** Les deux
parties sont deux tracks de plus dans la sélection de `mr-brain` :
track 17 = partie 1, track 18 = partie 2. Elles se jouent avec les mêmes
gestes que les 16 tracks de la DT2. Raison donnée par l'utilisateur :
c'est cohérent avec le fait que le synthé entre dans la DT2 par l'entrée
audio, il n'est pas une track de la DT2. Ceci remplace la réponse du
même jour « le synthé est une track de la DT2, on reste à 16 ».

Conséquences :

- La DT2 ne séquence pas le synthé. Ce qui se joue sur les tracks 17 et
  18 s'enregistre et se rejoue dans `mr-brain`, par des patterns figés
  qui suivent ceux de la DT2 (voir « LIVE REC du Pi »).
- Les notes vont de `mr-brain` à `miss-tables` par le port MIDI virtuel,
  un canal par partie.
- **Réglage `LINK` du projet (arbitré le 2026-12-23)**, trois valeurs :
  `OFF` (la track choisie joue sa partie seule, valeur par défaut),
  `STACK` (17 ou 18 joue les deux parties), `SPLIT` (les pads du bas
  jouent la partie 1, ceux du haut la partie 2).

**Split (arbitré le 2026-12-23)**

Exemple : limite après la rangée 1, track 17 choisie, arpège tenu. Les
4 pads du bas tiennent une basse arpégée sur la partie 1, deux octaves
plus bas ; les 12 pads du haut jouent un lead en direct sur la partie 2.

- **Limite réglable par rangée**, 8 / 8 par défaut : après la rangée 1,
  2 ou 3, soit 4 / 12, 8 / 8 ou 12 / 4 pads.
- **Chaque zone repart de la tonique, avec sa propre octave.** Une zone
  est un petit clavier dans la gamme de la banque ; l'octave se règle
  par zone.
- **L'arpège, le maintien et les encodeurs agissent sur la zone de la
  track choisie** ; l'autre zone se joue en direct.

La limite et les deux octaves se règlent dans le module `PART`, avec
`LINK` (arbitré le 2026-12-23). À préciser : la couleur des pads de
chaque zone.

**Choisir les tracks 17 et 18.** Dans `mr-brain`, une track se choisit
par SELECT + pad n, et les 16 pads sont pris par les 16 tracks de la
DT2. Les tracks 17 et 18 ont chacune leur bouton, `SYN 1` et `SYN 2`
(voir « Gestes sur la MK2 »).

**Pression (arbitré le 2026-12-23)** : pression polyphonique simple, une
valeur par note sur le canal de la partie. Pas de MPE.

Conséquences :

- Le synthé passe par la boucle et les transitions de `miss-track`
  **via la DT2**, comme le reste du set. Pas de liaison audio directe
  entre `miss-tables` et `miss-track`.
- Chaque partie a son niveau et son panoramique dans le synthé, puisque
  la DT2 ne reçoit qu'un mélange.
- `miss-tables` et `miss-track` ne sont pas sur la même carte dans la
  boîte (décision 6) : aucun lien audio direct entre eux.

#### Slice 9 : deux parties, un patch et un canal chacune (cadrée le 2026-12-25)

Exemple : l'app est lancée sur `patches/bass/rolling.json`. Touche `2`,
`Ctrl` + flèches jusqu'à `patches/lead/cri-fm.json` : la partie 2 reçoit
ce patch et s'allume. Dans `mr-brain`, la ligne d'`ASEQ` joue sur la
track 17 et sa seconde voix sur la 18 (tranche 30.G) : la basse sort de
la partie 1, la réponse de la partie 2, une octave plus haut. Touche
`1` : le clavier et les pages règlent de nouveau la basse.

Demandée le 2026-12-25 pour la seconde voix d'`ASEQ` : charger deux
patchs qui écoutent deux canaux MIDI. C'est la première tranche de
« Deux voies » ; le réservoir de 16 voix, le vol de voix et le plancher
de 4 voix par partie y sont déjà arbitrés.

**Arbitré le 2026-12-25 (réponses de l'utilisateur)** :

- **Canal réglable par partie.** La partie 2 est éteinte au départ :
  tant qu'elle n'a pas de patch, tous les canaux jouent la partie 1,
  comme aujourd'hui. Dès qu'elle a un patch, elle prend son canal et la
  partie 1 garde tous les autres.
- **Cette slice passe avant la 30.G** de `mr-brain`, pour que la seconde
  voix s'essaie tout de suite avec deux timbres.
- Les tracks 17 et 18 de `mr-brain` se cadrent en même temps (slice 33
  de `mr-brain/SPEC.md`), sans `LINK`, split ni `FREEZE`.

**Ce qui manque aujourd'hui** (relevé du 2026-12-25) :

- `engine::Synth` tient un seul patch, une seule table de paramètres et
  un seul `PartFx` ; `noteOn(note, velocity)` ne dit pas de partie.
- `host::Player` jette le canal des messages MIDI : toutes les notes
  vont à la partie unique.
- L'app garde un seul chemin dans `last-patch.txt`. Les pages, le
  clavier et `Cmd` + `S` visent ce patch.

**Propositions** (1, 3 et 5 à 6 confirmées par l'utilisateur le
2026-12-25 ; les autres à valider à l'essai) :

1. **Canaux de départ : 13 pour la partie 1, 14 pour la partie 2.** Ce
   sont les tracks de la doctrine pour les deux voix mélodiques. En
   `play --synth` de `mr-brain`, où les tracks 1 à 16 vont aussi au
   synthé, les tracks 13 et 14 sonnent donc comme la 17 et la 18. Le
   canal de la partie 1 ne sert qu'à `mr-brain` (track 17) : la partie 1
   écoute tout sauf le canal de la partie 2.
2. **Ce qui est par partie** : patch, paramètres, modulations (pression,
   molettes et bend du canal), inserts (`PartFx`), niveau et panoramique
   (`part.level`, `part.pan`, hors du patch). **Ce qui est commun** : le
   réservoir de 16 voix, le bus delay / réverbe, le limiteur, la clock
   et le tempo.
3. **Bus** : chaque partie y envoie par ses propres départs. Les
   réglages du bus restent au moteur ; un patch chargé dans la partie 2
   ne les change pas, même s'il porte un objet `bus` (sinon charger la
   réponse changerait l'écho de la ligne).
4. **`voice.mode` `MONO` ou `LEGATO`** : la partie prend une seule voix
   du réservoir, au lieu de « la voix 1 ».
5. **Dans la fenêtre du Mac** : touches `1` et `2` choisissent la partie
   visée. Pages, clavier dessiné, `Ctrl` + flèches (patch, dossier),
   `Reload` et `Cmd` + `S` agissent sur elle. L'écran gauche montre
   `P1` ou `P2` devant le nom du patch.
6. **Éteindre la partie 2** : `Shift` + `2`. Ses notes sont coupées et
   la partie 1 reprend tous les canaux.
7. **Canal d'une partie** : deux réglages de l'app (`CH 1`, `CH 2`),
   dans la fenêtre des réglages audio et MIDI. Pas dans le patch : un
   patch doit pouvoir se charger dans l'une ou l'autre partie.
8. **Gardé d'un lancement à l'autre** : `last-patch.txt` devient
   `session.json` (les deux chemins, les deux canaux, niveau et
   panoramique de chaque partie). L'ancien fichier est relu une fois
   s'il existe seul.
9. **Changement de patch d'une partie** : seules ses notes sont coupées,
   l'autre partie continue de sonner.
10. **Unisson** : hors de cette slice ; son coût dans le réservoir reste
    à préciser dans « Deux voies ».

**Découpage** :

| Tranche | Contenu | Ce qu'on peut vérifier à la fin |
|---|---|---|
| **9.A** | Moteur : `Synth` à deux parties, `noteOn(part, …)`, réservoir partagé, vol de voix et plancher de 4, inserts et niveau par partie ; tests ; rendu hors ligne à deux patchs | les rendus de référence à une partie identiques à l'octet ; un rendu à deux patchs à écouter |
| **9.B** | Hôte et app : canal vers partie dans `host::Player`, `session.json`, touches `1` / `2`, repère `P1` / `P2`, réglages `CH 1` / `CH 2` ; manuel | deux patchs joués depuis `mr-brain` sur deux canaux |

**Critère de fin** : partie 2 éteinte, rien ne change (rendus de
référence identiques, toutes les notes dans la partie 1). Deux patchs
chargés : une note sur le canal de la partie 2 sonne dans son patch,
une note sur tout autre canal dans celui de la partie 1. Les deux
parties tenues à 12 notes chacune : aucune ne tombe sous 4 voix. Le
banc donne la charge de 16 voix réparties sur deux patchs.

**État de la 9.A (codée le 2026-12-25, v0.46.0, à écouter)** :

- `engine::Synth` tient deux `Part` (patch, molettes, banques de source,
  de filtres et de résonateurs, décimateurs, `PartFx`, niveau,
  panoramique) ; `owner_` dit à quelle partie va chaque voix. Les
  banques sont par partie : deux patchs gardent chacun leurs types.
- Partie 2 éteinte : 381 rendus identiques à l'octet avant et après
  (127 patchs x 3 rendus : x2, `--acid`, x4 `--sweep --tail 2`).
- 11 tests `[parts]`, 276 verts. Banc `parts` : en x2, 16 voix dans une
  partie 54,6 µs, 8 + 8 dans deux 57,0 µs.
- Rendu à écouter :
  `~/Desktop/miss-tables-patchs/deux-parties/rolling+cri-fm.wav`
  (`bass/rolling` et `lead/cri-fm` en canon).
- **Posé sans arbitrage** : panoramique en balance (au centre, les deux
  côtés à plein) ; le niveau d'une partie vaut aussi pour ses envois au
  bus ; charger un patch ne remet le bus et le limiteur à zéro que si
  l'autre partie est éteinte ; la voix du jeu `MONO` est celle de même
  rang que la partie si elle est libre, sinon une voix du réservoir.
- **Non fait** : l'hôte et l'app ne connaissent pas la partie 2 (9.B).

**État de la 9.B (codée le 2026-12-25, v0.47.0, à essayer)** :

- `host::Player` : le canal de la partie 2 va à la partie 2 quand elle
  est allumée, tout le reste à la partie 1. `host::Event` porte le canal
  du message (`channel`) ou la partie visée par la fenêtre (`part`).
- `host::Session` (sans JUCE) lit et écrit `session.json` ; l'ancien
  `last-patch.txt` est relu tant que `session.json` n'existe pas.
- App : touches `1` / `2`, `Maj` + `2`, repère `P1` / `P2`, listes
  `CH 1` / `CH 2` dans `Audio / MIDI...`, ligne `patch` à deux parties.
- 11 tests `[parts]` et `[session]`, 287 verts. La fenêtre n'a pas été
  lancée : touches, repère, listes de canaux et `session.json` sont à
  essayer, puis deux patchs depuis `mr-brain` sur les canaux 13 et 14.
- **Posé sans arbitrage** :
  - le repère `P1` / `P2` est au bout du bandeau de l'écran gauche ; le
    nom du patch est sur l'écran droit, le repère ne peut pas être
    « devant » lui sur l'écran gauche comme l'écrit la proposition 5 ;
  - un relâchement suit la partie de l'enfoncement (pas de note collée
    quand la partie 2 s'allume ou change de canal, note tenue) ;
  - « tout relâcher » (CC 120, 123) ne relâche que la partie de son
    canal ;
  - un chemin en ligne de commande remplace le patch de la partie 1, la
    partie 2 reprend celui de la session ;
  - partie 2 visée et éteinte : `Alt` + flèches partent du patch de la
    partie 1, encodeurs et sauvegarde sans effet, écran `OFF` ;
  - `Maj` + `2` jette les réglages non sauvés de la partie 2 sans
    demander, comme `Reload` ;
  - un réglage du bus touché s'écrit dans le patch de la partie visée à
    ce moment-là ;
  - `1` et `2` sont lues par leur place sur le clavier (30 fois par
    seconde), pas par leur caractère : en AZERTY elles donnent `&` et
    `é`, et `Maj` + `2` donne `2`.
- **Non fait** : `level` et `pan` d'une partie n'ont pas de réglage dans
  la fenêtre ; ils se lisent dans `session.json` (hors du contenu de la
  tranche). L'hôte du Pi 5 ne lit pas encore `session.json`.

**Hors périmètre** : `LINK`, `STACK`, split, `FREEZE` et « LIVE REC du
Pi », mode d'édition sur la MK2, deux paires de sorties, plus de deux
parties, hôte du Pi 5.

### Scènes sur les paramètres du synthé (voulu sur le principe, 2026-12-23)

« Pourquoi pas, ça peut être très créatif. » Le principe des scènes et
verrous de `miss-track` (fondu entre deux jeux de valeurs) s'applique
aux paramètres d'une partie. À cadrer plus tard, hors des premières
slices. Conséquence dès maintenant : chaque paramètre déclare s'il est
continu ou non. **Seuls les paramètres continus entrent dans une scène
(arbitré le 2026-12-23)** ; les autres (type de filtre, table, mode de
LFO) gardent la valeur du patch, pour qu'un fondu ne fasse pas sauter
le timbre.

### Traitements venus d'autres synthés (familles arbitrées le 2026-12-23)

Les quatre familles proposées sont retenues par l'utilisateur, dans
l'ordre du tableau (ordre arbitré le 2026-12-23).

| Ordre | Famille | Contenu | Remarque |
|---|---|---|---|
| 1 | Spectral, à la Vital | étirement inharmonique, brouillage des phases, décalage de formants | impose de garder le spectre de chaque cycle : à décider dès la slice 1, d'où sa place en tête |
| 2 | Acide type 303 | filtre diode ladder, accent, slide, saturation dans la boucle du filtre | accent et slide touchent aussi le jeu depuis `mr-brain` |
| 3 | Repli d'onde et distorsion de phase | wavefolder côte Ouest, formes résonantes du Casio CZ | peu coûteux en calcul |
| 4 | Modèles Mutable Instruments | oscillateurs de Plaits, résonateur de Rings | code des modules STM32 sous licence MIT (vérifié le 2026-12-23 dans le README de pichenettes/eurorack) ; test du principe « enfichable » avec du code repris |

Conséquence : le format de table garde le spectre de chaque cycle
(proposition de VEILLE.md, point 1), sauf mesure contraire sur le banc.

### Traitements d'opérateur : slice 6 (cadrage du 2026-12-23)

Nom d'usage depuis le 2026-12-24 (choix de l'utilisateur) : « mutants ».
Le manuel les appelle ainsi (`manual/13-mutants.md`). Arbitré le même
jour : le nom ne sort pas du manuel. Les réglages `opN.procK.*`, le
code (`engine/Processor.h`) et le texte de cette section gardent
« traitement ».

Slice 6 choisie par l'utilisateur le 2026-12-23, première famille :
spectral, à la Vital (ordre des familles arbitré plus haut).

| Sous-slice       | Contenu                                                                                                                                                                       |
| ---------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 6.A              | Socle : 2 emplacements de traitement en série par opérateur ; famille spectrale : `STRETCH`, `SMEAR`, `FORMANT`                                                               |
| 6.B              | Famille acide : jeu à une voix (`voice.mode`, `voice.glide`) et accent. Le filtre diode et sa saturation existent depuis la 4.C (`LP Diode24`, `LP Diode12`, `filterN.drive`) |
| 6.C              | Famille repli et distorsion de phase, par échantillon : `FOLD`, `PD`, `RESO`, plus `DRIVE`                                                                                    |
| 6.D              | Famille Mutable, premier bloc : résonateur de Rings par voix, après les filtres                                                                                               |
| 6.E              | Source Plaits par voix : percussions, grains et essaim, parole, bruit et particules                                                                                           |
| 6.F              | Interface enfichable par classe : sources, résonateur, traitements d'opérateur, filtres (6.F.1 à 6.F.4)                                                                       |
| 6.G              | Modèles de Plaits restants (`CHORD`, `ADDITIVE`, `STRING`, `MODAL`, FM 6 opérateurs, `CHIPTUNE`, `STRING MACHINE`) : faite                                         |
| 6.H | Autres modèles de Rings (`STRING`, `SYMPA`, `SYMPA Q`, `FM`, `STRING REV`) : 6.H.1 (`STRING`) et 6.H.2 (`SYMPA`, `SYMPA Q`) faites, 6.H.3 (`FM`) et 6.H.4 (`STRING REV`) faites |

**6.A, posé en codant sur le « tout dans cette session » de
l'utilisateur, à confirmer ou retirer.**

- **Réglages** : `opN.proc1.type`, `opN.proc1.amount`, `opN.proc2.type`,
  `opN.proc2.amount`. `type` : `OFF`, `STRETCH`, `SMEAR`, `FORMANT`.
  `amount` de -1 à 1, 0 = sans effet, destination de modulation.
  `proc1` passe avant `proc2`.
- **Les traitements spectraux agissent sur le spectre du cycle**, là où
  la 5.B le recalcule : un opérateur qui en porte un passe par le cycle
  calculé, même sur une table d'un seul cycle. Ce n'est pas l'interface
  « par échantillon » prévue pour les traitements d'opérateur : elle
  viendra avec la famille repli / distorsion de phase.

  | Type | Ce qu'il fait | `amount` |
  |---|---|---|
  | `STRETCH` | étire ou resserre le spectre : l'harmonique k va en k^e, le fondamental ne bouge pas | e = 2^amount, de 0,5 à 2 |
  | `SMEAR` | brouille les phases : l'harmonique k tourne de amount x 2 pi x (k - 1)² / 256, les niveaux ne changent pas | à 1, l'harmonique 17 fait un tour |
  | `FORMANT` | décale l'enveloppe du spectre sans toucher à la note | 2^amount : une octave vers le bas ou vers le haut |

- **Le son reste périodique** : `STRETCH` range les niveaux sur d'autres
  harmoniques, il ne crée pas de partiels inharmoniques (un cycle ne
  peut pas en contenir).
- **Avec `opN.morph` en `MIX`** et un traitement : le fondu entre deux
  cycles reste un mélange simple, calculé sur les spectres ; la position
  est alors relue par bloc, comme en `SPEC`.
- **Énergie gardée** : après `STRETCH` ou `FORMANT`, les harmoniques
  entendus sont ramenés à l'énergie qu'ils avaient avant (gain borné
  à 4). Sans cela le patch `etirement` écrêtait (crête à +0,7 dBFS).
- **Coût** : nul tant que rien ne bouge ; à mesurer quand `amount` est
  modulé.

**Fait en 6.A, à savoir pour la suite.**

- **Dans `Wavetable::morph`** (`MorphOptions`, `MorphWork`) : les
  traitements passent sur les amplitudes et les phases des harmoniques,
  entre le fondu des deux cycles et la transformée inverse. Toute table
  garde maintenant amplitudes et phases, même à un cycle.
- **Coût mesuré** (Mac M4 Pro, `STACK FB`, 16 voix, les 4 opérateurs
  sur `saw` avec `STRETCH` puis `SMEAR`, les deux modulés par un LFO,
  moyenne par bloc de 1 333 µs) : 104,2 µs en x1 (7,8 %), 216,2 µs en
  x2 (16,2 %), 449,3 µs en x4 (33,7 %, pire bloc 647 µs, 48,5 %).
  Contre 24,5, 49,7 et 100,8 µs sans traitement. Avant de limiter le
  calcul aux harmoniques utiles, la même situation coûtait 489,8 µs en
  x1.
- **Le x4 avec 64 traitements modulés est lourd** : à surveiller sur le
  Pi 5 (`Voice::morphBlocks`, ou `STRETCH` sans puissance par
  harmonique).
- **Anciens patchs** : `stack` et `formes` rendent à l'identique, à
  l'octet près.
- **Posé sans écoute** : les trois courbes (exposant de `STRETCH`,
  tour à l'harmonique 17 de `SMEAR`, une octave de `FORMANT`), la phase
  prise au plus fort des deux voisins quand un niveau est lu entre deux
  harmoniques.
- **Écoute du 2026-12-23 (rendus à réglage fixe sur une scie, x2)** :
  `FORMANT` à +1 sonne plus fort que la scie nue et que `FORMANT` à -1
  (l'énergie est la même, mais elle monte là où l'oreille est plus
  sensible ; crête 0,360 contre 0,250) : rattrapage codé le même jour
  (v0.15.1, `proc::formantTrimDb`), 3 dB de moins à `amount` = 1, au
  prorata entre 0 et 1, rien en dessous de 0 ; crête ramenée à 0,255.
  3 dB confirmé à l'écoute par l'utilisateur (contre 2 et 4 dB). `SMEAR`
  fixe à 0,5 donne une différence de timbre jugée plutôt plaisante : il
  garde sa place.
- **`SMEAR` ne change pas les niveaux** : seul, sur un opérateur
  entendu directement, il s'entend surtout quand il bouge ; il change
  davantage le son d'un opérateur qui en module un autre ou qui entre
  dans un filtre poussé.

#### Slice 6.B : famille acide (arbitrée et codée le 2026-12-23)

Exemple : patch `slide`, une scie dans `LP Diode24`, `voice.mode` =
`LEGATO`, `voice.glide` = 0,06 s, `accent.amount` = 0,8. Sur la ligne de
`--acid`, les notes jouées à la vélocité 1 claquent, les notes tenues
jusqu'après le départ de la suivante glissent.

**Arbitré par l'utilisateur le 2026-12-23.**

- **Slide = mode `LEGATO` + temps de glissement.** Deux notes liées
  glissent sans relancer les enveloppes, comme sur une 303 ; une note
  détachée attaque normalement.
- **Accent = seuil de vélocité + un seul réglage**, qui pousse ensemble
  le niveau, l'ouverture du filtre et raccourcit sa chute. Pas de source
  `ACC` dans les routes.

**Posé en codant, à confirmer ou retirer.**

| Réglage | Rôle | Plage | Défaut |
|---|---|---|---|
| `voice.mode` | `POLY` : 16 voix. `MONO` : une voix, chaque note relance les enveloppes, sans glissement. `LEGATO` : une voix, note liée = glissement sans relance | `POLY`, `MONO`, `LEGATO` | `POLY` |
| `voice.glide` | temps du glissement (99 % du chemin, courbe exponentielle), entendu en `LEGATO` seulement | 0 à 2 s | 0 |
| `accent.threshold` | vélocité à partir de laquelle une note est accentuée | 0 à 1 | 100 / 127 = 0,787 |
| `accent.amount` | dose de l'accent ; 0 = pas d'accent | 0 à 1 | 0 |

- **Effets de l'accent à `amount` = 1**, au prorata en dessous : +2 dB
  de niveau ; +24 demi-tons d'ouverture des deux filtres, portés par
  l'enveloppe 1 (en plus de `filterN.env`, même à 0) ; chute de
  l'enveloppe 1 multipliée par 1 - 0,75 = 0,25.
- **L'accent se décide à la note** : seuil et dose sont lus au départ de
  la note, pas ensuite.
- **Note liée** : seule la hauteur change. Vélocité et accent restent
  ceux de la note qui a ouvert la phrase ; une note liée jouée fort
  n'accentue donc pas. Sur une 303 l'accent d'une note liée agit : écart
  assumé, à revoir à l'écoute.
- **Pile de notes** : en `MONO` et `LEGATO`, relâcher la note entendue
  rend la main à la précédente encore tenue (relancée en `MONO`, par
  glissement en `LEGATO`). 16 notes au plus, la plus ancienne sort.
- **Une seule voix** : la voix 1. Les voix d'un jeu en `POLY` encore
  tenues au passage en `MONO` sont relâchées à la première note.
- **Glissement** : calculé par bloc, comme une route lente vers la
  hauteur ; le suivi de clavier des filtres glisse avec lui, la source
  `key` des routes saute à la note visée.
- **Écoute du 2026-12-23 (rendus `6B-*.wav`)** : glissement à 0,06 s
  assez rapide. Accent jugé trop fort à +6 dB (la vélocité de la note
  accentuée ajoute déjà son niveau : 1 contre 0,6 = 4,4 dB) : ramené à
  +2 dB, choisi par l'utilisateur contre 0 et 3 dB. Chute raccourcie
  gardée, bien qu'inaudible sur des notes de 47 ms ; elle sert sur des
  notes longues ou liées.
- **Le vrai accent d'une 303** (condensateur qui s'empile d'un accent
  au suivant) n'est pas reproduit.
- **Anciens patchs** : aucun réglage neuf n'agit à sa valeur par défaut.
  Non vérifié par comparaison de rendus avant / après.

**Révisé le 2026-12-25 (v0.42.1), sur retour d'écoute de l'utilisateur**
(« certaines basses font des clics au changement de note ») : une note
qui reprend une voix encore sonnante ne la remet plus à zéro.
Enveloppes relancées depuis leur niveau courant, phases gardées même en
`RESET`, état des filtres gardé. Conséquence posée en codant, à
confirmer : en `MONO`, une tenue à 1 ne laisse plus entendre de creux
entre deux notes, et `RESET` ne vaut que pour une voix au repos.
Variante écartée pour l'instant : fondu court vers une seconde voix, qui
garderait le `RESET` à chaque note.

#### Slice 6.C : repli et distorsion de phase (arbitrée et codée le 2026-12-23)

Exemple : patch `cassure`, un sinus dont `PD` est poussé par
l'enveloppe 1 ; à chaque note le son part en scie puis revient au sinus.

**Arbitré par l'utilisateur le 2026-12-23.**

- **Quatre types** ajoutés à `opN.proc1.type` / `opN.proc2.type` :
  `FOLD`, `PD`, `RESO`, et `DRIVE` (hors du tableau des familles, en
  plus).
- **Repliement laissé au suréchantillonnage**, comme le sync de la
  slice 2 : aucune correction dans le traitement.

**Posé en codant, à confirmer ou retirer.**

| Type | Où | `amount` positif | `amount` négatif |
|---|---|---|---|
| `FOLD` | sur l'onde lue | repli en triangle, gain 1 + 7 x amount (8 à 1) | même gain, repli en sinus |
| `PD` | sur la phase | cassure avancée, de 0,5 à 0,5 - 0,49 = 0,01 : le sinus va vers la scie | cassure reculée, jusqu'à 0,99 : scie dans l'autre sens |
| `RESO` | sur la phase, plus une fenêtre | table relue 1 + 15 x amount fois par cycle (16 à 1), fenêtre en dent de scie | mêmes relectures, fenêtre en triangle |
| `DRIVE` | sur l'onde lue | tanh, gain 8 x amount, crête gardée à 1 | écrêtage dur, gain 1 + 7 x amount |

- **C'est l'interface « par échantillon »** prévue pour les traitements
  d'opérateur : deux fonctions de `Voice` (`procPhase`, `procWave`),
  appelées dans la boucle de la voix. Pas encore de classe par
  traitement ni de table d'inscription : à faire avec la famille
  Mutable, qui apportera du code repris. *Depuis la 6.F.3 : une classe
  par traitement dans `engine/blocks/Processors.cpp`, `procPhase` et
  `procWave` n'existent plus.*
- **Ordre dans un opérateur** : traitements spectraux (cycle calculé),
  puis traitements de phase à la lecture, puis traitements d'onde ;
  `proc1` avant `proc2` à l'intérieur de chaque sorte. L'ordre des deux
  emplacements ne compte donc qu'entre deux traitements de même sorte.
- **Avant l'enveloppe et le niveau de l'opérateur** : la dose de `FOLD`
  ou de `DRIVE` ne dépend pas de `opN.level`. Sur un vrai repli côte
  Ouest, le niveau d'entrée règle le repli ; ici c'est `amount` seul.
- **Neutres à 0**, exactement. Les formes qui ne le sont pas d'elles-mêmes
  (repli en sinus, fenêtre de `RESO`) arrivent sur le premier huitième de
  la course d'`amount`.
- **Dose** : relue par bloc et glissée sur le bloc ; pas de route rapide
  (LFO en bande audio) vers `amount`.
- **Coût mesuré** (Mac M4 Pro, `STACK FB`, 16 voix, les 4 opérateurs sur
  `saw` avec `FOLD` en sinus puis `RESO`, moyenne par bloc de 1 333 µs) :
  90,0 µs en x1 (6,8 %), 181,9 µs en x2 (13,6 %), 369,9 µs en x4
  (27,7 %, pire bloc 487,7 µs, 36,6 %). Contre 25,0, 52,8 et 104,0 µs
  sans traitement. Sinus et tanh de la bibliothèque standard, non
  optimisés.
- **Posé sans écoute** : gains (8), 16 relectures, bornes de la cassure,
  premier huitième.
- **Écoute du 2026-12-23 (rendus `6C-*.wav`)** : `FOLD` chante, `RESO`
  rappelle bien un filtre résonant : gardés tels quels. `PD` non jugé
  sur le patch `cassure` (rendus à dose fixe faits, en attente).
  `DRIVE` durcit : le patch `grain` promenait `amount` de -0,4 à 0,4 et
  passait donc la moitié du temps en écrêtage dur ; patch corrigé (dose
  de 0,1 à 0,4, tanh seul), rendus à dose fixe faits, en attente.

#### Slice 6.D : résonateur de Rings (arbitrée et codée le 2026-12-23)

Exemple : patch `corde`, une impulsion de scie de 30 ms dans le
résonateur seul (`resonator.mix` = 1) ; on n'entend plus la scie mais
une corde pincée à la hauteur de la note, qui sonne après la fin de la
voix.

**Arbitré par l'utilisateur le 2026-12-23.**

- **Rings seul** pour commencer ; les oscillateurs de Plaits attendent.
- **Un bloc à part après les filtres**, par voix, avec ses propres
  réglages (ni un type de filtre, ni un effet de partie).

**Posé en codant, à confirmer ou retirer.**

| Réglage | Rôle | Plage | Défaut |
|---|---|---|---|
| `resonator.type` | `OFF` : bloc absent, aucun coût. `MODAL` : résonateur modal de Rings | `OFF`, `MODAL` | `OFF` |
| `resonator.pitch` | hauteur du résonateur par rapport à la note, en demi-tons | -24 à 24 | 0 |
| `resonator.structure` | rapport entre les partiels : corde, barre, plaque, cloche | 0 à 1 | 0,25 |
| `resonator.brightness` | part des partiels aigus | 0 à 1 | 0,5 |
| `resonator.damping` | durée : 0 s'éteint vite, 1 sonne longtemps | 0 à 1 | 0,3 |
| `resonator.position` | point d'excitation : creuse certains partiels | 0 à 1 | 0,25 |
| `resonator.mix` | 0 : son direct, 1 : son résonné seul | 0 à 1 | 0,5 |

- **Code repris, pas réécrit** : `rings/dsp/resonator.cc` et ce dont il
  a besoin (`rings/resources.cc`, 6 en-têtes de `stmlib`), copiés sans
  modification dans `third_party/mutable/`, commits notés dans son
  README. Copie plutôt que téléchargement au build : le dépôt
  `eurorack` est lourd (plans des modules) pour 180 Ko utiles. Aucune
  conséquence de licence : MIT, compatible avec la GPL-3.0 déjà imposée
  par `sst-filters`.
- **`engine/Resonator`** : seul fichier du moteur à inclure ce code ;
  un résonateur de 64 modes par voix. La banque de filtres rend chaque
  voix à part (`VoiceBus::outLeft` / `outRight`) quand le bloc est en
  service.
- **Entrée mono** (demi-somme des deux côtés de la voix, après filtres
  et ampli), **sortie stéréo** : modes impairs à gauche, pairs à droite,
  comme la sortie stéréo de Rings.
- **Queue** : le résonateur d'une voix continue après la fin de sa
  note, jusqu'à passer sous 1e-4 de crête sur un bloc. Une voix reprise
  par une nouvelle note garde son résonateur en l'état (la corde est
  refrappée, pas étouffée). `Synth::activeVoices` ne compte pas les
  queues, `ringingVoices` si.
- **Réglages modulables par voix** (destinations de routes), relus par
  bloc ; seule la position est glissée par le code de Rings.
- **Calculé à la cadence suréchantillonnée**, comme les filtres : le
  coût double en x2.
- **Niveau** : son résonné multiplié par 1,5 (`Resonators::wetGain`),
  réglé sur la crête des rendus (4 saturait), pas à l'oreille.
- **L'interface enfichable par classe** n'est toujours pas écrite : le
  résonateur est un bloc à part, branché à la main dans `Synth`.
- **Coût mesuré** (Mac M4 Pro, `STACK FB`, 16 voix dans le résonateur,
  moyenne par bloc de 1 333 µs) : 74,0 µs en x1 (5,6 %), 146,6 µs en x2
  (11,0 %), 291,2 µs en x4 (21,8 %, pire bloc 369,5 µs, 27,7 %). Contre
  25,3, 51,1 et 104,0 µs sans résonateur. À mesurer sur le Pi 5 ; le
  nombre de modes (64) peut se réduire (`set_resolution`).
- **Écoute du 2026-12-23 (rendus `6D-*.wav`)** : `corde` sonne presque
  comme une corde, `plaque` est métallique, `caisse` gagne un corps.
  Le bloc est gardé tel quel. Niveau et valeurs par défaut sans
  remarque ; seuil de fin de queue non jugé.

#### Slice 6.E : source Plaits (arbitrée et codée le 2026-12-23)

Exemple : patch `grosse-caisse`, `source.model` = `KICK`, opérateurs
muets ; chaque note frappe la grosse caisse modélisée de Plaits, à la
hauteur de la note.

**Arbitré par l'utilisateur le 2026-12-23.**

- **Oscillateurs de Plaits**, choisis contre les autres modèles de
  Rings et contre l'interface enfichable.
- **Quatre groupes de modèles** : percussions (`KICK`, `SNARE`, `HAT`),
  grains et essaim (`GRAIN`, `SWARM`), parole (`SPEECH`), bruit et
  particules (`NOISE`, `PARTICLE`).
- **Une source par voix, mélangée aux opérateurs avant les filtres**,
  calculée par bloc : elle ne module pas les opérateurs et n'est pas
  modulée par eux.

**Posé en codant, à confirmer ou retirer.**

| Réglage | Rôle | Plage | Défaut |
|---|---|---|---|
| `source.model` | modèle ; `OFF` : aucun coût | `OFF`, `KICK`, `SNARE`, `HAT`, `GRAIN`, `SWARM`, `SPEECH`, `NOISE`, `PARTICLE` | `OFF` |
| `source.pitch` | hauteur par rapport à la note, en demi-tons | -48 à 48 | 0 |
| `source.harmonics`, `source.timbre`, `source.morph` | les trois réglages de Plaits, au sens propre à chaque modèle | 0 à 1 | 0,5 |
| `source.aux` | fondu de la sortie principale du modèle vers sa sortie auxiliaire | 0 à 1 | 0 |
| `source.level` | niveau de la source | 0 à 1 | 0,8 |

- **Code repris, pas réécrit** : 8 moteurs de `plaits/dsp/engine/` et
  ce dont ils ont besoin (56 fichiers de plus, 936 Ko avec Rings),
  copiés sans modification, mêmes commits que la 6.D. La voix complète
  de Plaits (porte passe-bas, enveloppe, limiteur) n'est pas reprise.
- **`engine/Plaits`** : les 8 moteurs existent pour chacune des
  16 voix (16 Ko de mémoire de travail par moteur, soit
  16 x 8 x 16 Ko = 2 Mo), créés au lancement.
- **Calculée à 48 kHz** (cadence fixée dans le code de Plaits), par
  tranches de 16 échantillons, puis ramenée à la cadence du moteur par
  interpolation linéaire : en x2 et x4 la source ne gagne rien au
  suréchantillonnage, les filtres si.
- **Entrée du filtre 1**, au centre ; pas de part vers le filtre 2.
- **Frappe** : chaque note frappe le modèle (percussions, mots de
  `SPEECH`). Une note liée en `LEGATO` ne refrappe pas. L'accent du
  modèle reçoit la vélocité.
- **Enveloppe** : la source passe par l'ampli de la voix comme les
  opérateurs ; une percussion demande donc `amp.sustain` à 1 et un
  relâchement assez long pour ne pas être coupée.
- **Niveaux de sortie** : ceux du module ; là où le module met un
  limiteur (`SWARM`, `SPEECH`, `NOISE`, `PARTICLE`), un tanh.
- **Réglages modulables par voix**, relus par bloc.
- **Coût mesuré** (Mac M4 Pro, `STACK FB` plus la source, 16 voix, x2,
  moyenne par bloc de 1 333 µs, 52,2 µs sans source) : `KICK` 84,9 µs
  (6,4 %), `GRAIN` 73,9 µs (5,5 %), `SWARM` 68,9 µs (5,2 %), `SPEECH`
  58,8 µs (4,4 %), `PARTICLE` 80,4 µs (6,0 %). Soit de 6,6 à 32,7 µs de
  plus pour 16 voix.
- **Écoute du 2026-12-23 (rendus `6E-*.wav`)** : `grosse-caisse`,
  `caisse-claire` et `parole` pas mal ; `grains` (riche) et `souffle`
  aimés ; `charley` à affiner (précision attendue) ; `essaim` beaucoup
  trop bruité ; `poussiere` sonne comme des bulles. Patchs `essaim`
  (grains longs qui se recouvrent, `morph` à 1, désaccord réduit) et
  `poussiere` (`morph` à 0,15, plus dense) retouchés ; rendus `-v2`
  réécoutés : « ça va dans le bon sens ». Rien de changé dans le moteur.
- **Posé avant écoute** : tout (niveaux, tanh, interpolation, les
  8 patchs, sens des trois réglages par modèle non documenté ici : voir
  le manuel de Plaits).

#### Slice 6.F : interface enfichable par classe (cadrée le 2026-12-23)

Exemple : ajouter le modèle `CHORD` de Plaits = écrire une classe
`ChordModel` dans `engine/blocks/` et l'ajouter à la table des sources.
`source.model` gagne la valeur `CHORD`, le patch peut la citer, l'écran
d'édition lit ses libellés. Rien d'autre ne bouge : ni `Synth`, ni
`Params`, ni le format de patch, ni la table NRPN.

**Arbitré par l'utilisateur le 2026-12-23.**

- **Contenu** : l'interface enfichable, choisie contre les autres
  modèles de Rings et de Plaits. Aucun son nouveau.
- **Emplacement fixe et libellés.** Les réglages restent ceux de
  l'emplacement (`source.harmonics`, `opN.proc1.amount`,
  `resonator.structure`, `filterN.morph`...). Une classe donne son nom,
  qui devient une valeur du réglage `type` ou `model` de l'emplacement,
  et un libellé par réglage de l'emplacement. Écarté : des réglages
  propres à chaque classe.
- **Quatre familles** passent sur l'interface : sources (8 modèles de
  Plaits), résonateur (`MODAL`), traitements d'opérateur (`STRETCH`,
  `SMEAR`, `FORMANT`, `FOLD`, `PD`, `RESO`, `DRIVE`), filtres
  (29 types).
- **Suite voulue** : les modèles de Plaits restants (`CHORD`,
  `ADDITIVE`, `STRING`, `MODAL`, FM 6 opérateurs, `CHIPTUNE`, `STRING
  MACHINE`), cochés le 2026-12-23, viendront en 6.G sur cette interface.

**Critère de fin, pour chaque sous-slice** : les 180 rendus de référence
(45 patchs en x1, x2, x4 et phrase `--acid` en x2, pris sur v0.19.0)
sortent identiques à l'octet ; le banc ne montre pas de surcoût.

| Sous-slice | Contenu |
|---|---|
| 6.F.1 | Socle (`engine/Block.h` : nom, libellés, table par famille) et famille des sources : une classe par modèle de Plaits |
| 6.F.2 | Famille du résonateur : une classe par type |
| 6.F.3 | Famille des traitements d'opérateur : une classe par traitement, spectral ou par échantillon |
| 6.F.4 | Famille des filtres : une classe par type |

**Proposé, à confirmer ou retirer.**

- **Une table par famille**, tenue à la main dans un seul fichier par
  famille ; l'ordre de la table est l'ordre des valeurs du réglage
  `type`. Une classe s'ajoute en fin de table : les valeurs déjà
  écrites dans les patchs (par nom) et dans les NRPN (par rang) ne
  bougent pas. Pas d'inscription automatique au chargement (ordre non
  garanti d'une unité de compilation à l'autre).
- **Libellés** : `blockLabel(réglage, valeur de type)` rend le libellé
  d'un réglage pour la classe en service, chaîne vide si la classe ne
  s'en sert pas. Les libellés ne sont lus que par l'écran d'édition
  (slice 7 et suivantes) ; le moteur et les patchs gardent les noms de
  réglage.
- **Appel par bloc** (sources, résonateur, filtres) : fonction
  virtuelle, une fois par voix et par bloc.
- **Appel par échantillon** (traitements d'opérateur) : pas de fonction
  virtuelle dans la boucle des voix. La classe expose des fonctions
  statiques, la table garde leurs adresses ; si le banc montre un
  surcoût face au branchement actuel, le branchement reste et la classe
  ne porte que nom, libellés et calcul appelé par le branchement.
- **Les énumérations** `src::Model`, `reso::Type`, `proc::Type`,
  `flt::Type` restent pour les essais ; un test vérifie qu'elles
  suivent l'ordre des tables.

**6.F.1, faite le 2026-12-23 (v0.20.0).**

- **`engine/Block.h`** : `BlockInfo` (nom, libellés), `blockLabel`,
  `blockNames` (les valeurs d'un réglage `type` : `OFF` puis les noms
  de la table).
- **`engine/Source`** : interface `SourceModel` (`reset`, `render` par
  tranche de 16 échantillons à 48 kHz, deux sorties), table
  `sourceTable()`, banque `Sources` (ex `PlaitsBank` de
  `engine/Plaits`, fichiers renommés). La banque ne connaît plus
  Plaits : elle crée un modèle par ligne de la table pour chacune des
  16 voix.
- **`engine/blocks/Sources.cpp`** : la table et les 8 modèles. Un
  moteur de Plaits passe derrière l'interface par un gabarit
  (`PlaitsModel`), qui porte aussi le gain de sortie du module et
  l'écrêteur doux ; ajouter un moteur de Plaits = un `#include`, une
  ligne de nom de classe, une ligne de table.
- **`source.model`** tire ses valeurs et sa borne de la table.
- **Libellés posés de mémoire d'après le manuel de Plaits, à
  vérifier** (ordre : `harmonics`, `timbre`, `morph`, `aux`) :

| Modèle | `harmonics` | `timbre` | `morph` | `aux` |
|---|---|---|---|---|
| `KICK` | `ATTACK` | `TONE` | `DECAY` | `VARIANT` |
| `SNARE` | `NOISE` | `MODES` | `DECAY` | `VARIANT` |
| `HAT` | `NOISE` | `HPF` | `DECAY` | `VARIANT` |
| `GRAIN` | `RATIO` | `FORMANT` | `WIDTH` | `FILTERED` |
| `SWARM` | `SPREAD` | `DENSITY` | `LENGTH` | `SINES` |
| `SPEECH` | `VOICE` | `SPECIES` | `PHONEME` | `RAW` |
| `NOISE` | `FILTER` | `CLOCK` | `RES` | `2 BANDS` |
| `PARTICLE` | `SPREAD` | `DENSITY` | `FILTER` | `RAW` |

- **Vérifié** : 139 tests verts ; les 180 rendus de référence sortent
  identiques à l'octet (empreintes MD5 avant / après).
- **Banc** (Mac M4 Pro, 16 voix, x2, moyenne par bloc ; entre
  parenthèses la mesure de la 6.E) : `STACK FB` 53,5 µs (52,2),
  `P. KICK` 89,9 (84,9), `P. GRAIN` 76,9 (73,9), `P. SWARM` 72,4
  (68,9), `P. SPEECH` 63,0 (58,8), `P. PARTICLE` 83,6 (80,4),
  `Resonateur` 151,4 (146,6). Écarts de 1,3 à 5,0 µs, du même ordre
  sur le résonateur, que la 6.F.1 ne touche pas : pas de surcoût
  distinguable du bruit de mesure.

**6.F.2, faite le 2026-12-23 (v0.21.0).**

- **`engine/Resonator`** : interface `ResonatorModel` (`reset`,
  `process` d'un bloc mono vers deux côtés), table
  `resonatorTable()` ; la banque `Resonators` reçoit `resonator.type`
  au lieu d'un « en service » et garde ce qui est commun à tous les
  types : entrée mono, mélange, `wetGain`, queue, garde-fou.
- **`engine/blocks/Resonators.cpp`** : la table et `ModalResonator`,
  qui porte le code de Rings et ses bornes (0,9995).
- **`resonator.type`** tire ses valeurs et sa borne de la table.
- **Libellés** de `MODAL` pour `structure`, `brightness`, `damping`,
  `position` : `STRUCT`, `BRIGHT`, `DAMPING`, `POSITION`.
- **Posé sans arbitrage** : un changement de type en cours de son
  coupe la queue de l'ancien type et fait partir le nouveau du silence
  (sans objet tant que `MODAL` est seul).
- **Vérifié** : 140 tests verts ; 180 rendus identiques à l'octet.
- **Banc** (16 voix, moyenne par bloc ; entre parenthèses la mesure de
  la 6.D) : `Resonateur` 76,0 µs en x1 (74,0), 150,4 en x2 (146,6),
  301,9 en x4 (291,2) ; `STACK FB` 25,6 / 53,3 / 106,9 (25,3 / 51,1 /
  104,0). Écart de 2 à 4 %, du même ordre sur `STACK FB` que la 6.F.2
  ne touche pas.

**6.F.3, faite le 2026-12-23 (v0.22.0).**

- **`engine/Processor.h`** : l'espace `proc` (ex `engine/Wavetable.h`),
  la ligne de table `ProcessorEntry` et `processorTable()`,
  `processorAt(type)`. Une ligne porte le nom, le libellé de `amount` et
  quatre adresses de fonctions statiques, absentes si la classe n'agit
  pas à cet endroit : `spectrum` (sur le spectre du cycle, une fois par
  calcul de cycle), `reach` (rang le plus haut que `spectrum` lit),
  `phase` (par échantillon, avant la lecture de la table), `wave` (par
  échantillon, après la lecture).
- **`engine/blocks/Processors.cpp`** : la table et les 7 classes
  (`Stretch`, `Smear`, `Formant`, `Fold`, `PhaseDistortion`, `Reso`,
  `Drive`), chacune avec ses constantes. Ajouter un traitement = une
  classe et une ligne de table ; `Wavetable` et `Voice` ne citent plus
  aucun traitement par son nom.
- **`opN.proc1.type` et `opN.proc2.type`** tirent leurs valeurs et leur
  borne de la table.
- **Pas de fonction virtuelle, adresses gardées** (proposition du
  cadrage tenue) : la voix relève par bloc les adresses `phase` et
  `wave` de chaque emplacement et les appelle à chaque échantillon. Le
  repli prévu (garder le branchement) n'a pas servi.
- **Libellés de `amount`**, confirmés par l'utilisateur le 2026-12-23 :

| Traitement | `amount` |
|---|---|
| `STRETCH` | `STRETCH` |
| `SMEAR` | `SMEAR` |
| `FORMANT` | `SHIFT` |
| `FOLD` | `FOLD` |
| `PD` | `KNEE` |
| `RESO` | `RATIO` |
| `DRIVE` | `DRIVE` |

- **Écart trouvé en route, corrigé** : après le déplacement du code, 8
  rendus sur 180 (`decalage` et `etirement`, soit `FORMANT` et
  `STRETCH`) sortaient avec 50 à 100 échantillons décalés d'un pas de
  quantification 16 bits. Cause : la somme d'énergie de `keepEnergy`
  (`after += m * m`) est arrondie une fois si le compilateur garde la
  boucle telle quelle, deux fois s'il la vectorise, et ce choix a changé
  avec le fichier. La somme est maintenant écrite avec `std::fma`
  (arrondi unique, celui de la référence) : le résultat ne dépend plus
  du compilateur. À savoir pour le Pi : les rendus à l'octet ne valent
  que pour une même construction.
- **Vérifié** : 143 tests verts (140 + 3 : table, nature spectrale ou
  par échantillon, libellés) ; 180 rendus identiques à l'octet.
- **Banc** (Mac M4 Pro, 16 voix, moyenne par bloc de 3 passes
  alternées, ancienne construction entre parenthèses) : `FOLD + RESO`
  94,4 µs en x1 (93,1), 190,2 en x2 (189,6), 381,3 en x4 (381,8) ;
  `2 trait.` (spectraux) 239,8 en x2 (236,6) ; `STACK FB` 56,0 en x2
  (54,2). Écarts de -0,1 à +1,4 % sur les traitements, +3 % sur
  `STACK FB` qui n'en a pas : pas de surcoût distinguable du bruit de
  mesure.

**6.F.4, faite le 2026-12-23 (v0.23.0).** La slice 6.F est complète.

- **`engine/blocks/FilterModel.h`**, en-tête privé du moteur (il cite
  sst-filters) : interface `FilterModel`. Une classe de filtre n'a pas
  d'état, celui des 4 voix d'un groupe reste dans la banque. Elle donne
  `run()` (le calcul à 4 voies, appelé à chaque échantillon par son
  adresse, comme avant), `make()` (coefficients d'une voix, fonction
  virtuelle appelée une fois par voix et par bloc), `twoStage()` et
  `comb()`.
- **`engine/blocks/Filters.cpp`** : la table des 28 types (29 valeurs
  avec `OFF`) et 9 classes. `SstFilter` sert les 16 types repris tels
  quels de sst-filters (une ligne par type : modèle et variante) ;
  `CombFilter`, `EightPoleFilter`, `MorphFilter`, `OnePoleFilter`,
  `Ladder12Filter`, `SteinerFilter`, `GateFilter`, `VowelFilter` portent
  le reste. Ajouter un modèle de sst-filters = une instance et une
  ligne de table.
- **`engine/Filters`** : `filterTable()`, `filterAt(type)` ; la banque
  `FilterBank` garde ce qui est commun (groupes de 4 voix, drive,
  série / parallèle, lignes à retard prêtées aux peignes) et ne cite
  plus aucun type.
- **`filter1.type` et `filter2.type`** tirent leurs valeurs et leur
  borne de la table.
- **Libellés**, confirmés par l'utilisateur le 2026-12-23 (ordre : `cutoff`, `res`, `morph` ;
  `drive`, `env`, `key` sont communs à tous les types). Par défaut
  `CUTOFF`, `RES`, rien pour `morph`. Exceptions :

| Type | `cutoff` | `res` | `morph` |
|---|---|---|---|
| `SVF LBH` | `CUTOFF` | `RES` | `LP BP HP` |
| `SVF LNH` | `CUTOFF` | `RES` | `LP NT HP` |
| `LP 1 Pole` | `CUTOFF` | (rien) | (rien) |
| `LP Gate` | `OPEN` | `RES` | (rien) |
| `Vowel` | `SHIFT` | `SHARP` | `VOWEL` |
| `Comb +`, `Comb -` | `PITCH` | `FEEDBACK` | `MIX` |
| `S&H` | `RATE` | `RES` | (rien) |

- **Vérifié** : 145 tests verts (143 + 2 : table, libellés) ; 180
  rendus identiques à l'octet. Les 45 patchs ne citent que 10 des 28
  types de filtre ; un rendu de plus couvre les 28 : chaque type en
  filtre 1 (résonance, drive, morph et enveloppe engagés), seul en
  série puis en parallèle avec un `SVF LNH`, en x1 et x2, soit
  28 x 2 x 2 = 112 fichiers, identiques à l'octet entre le code de la
  6.F.3 et celui de la 6.F.4.
- **Banc** (16 voix, 3 passes alternées, construction de la 6.F.3 en
  référence) : sur les 75 mesures de filtre (25 situations en x1, x2,
  x4), écart de -2,8 à +1,9 %, moyenne -0,4 % ; sur les 57 autres, de
  -4,7 à +2,0 %, moyenne -0,8 %. En x2 : `F Ldr24` 223,0 µs (221,8),
  `F SVF LBH` 62,5 (63,2), `F 8 Pole` 68,3 (68,7), `F Vowel` 65,6
  (66,0), `F Comb +` 69,4 (70,0). Pas de surcoût.

#### Slice 6.G : modèles de Plaits restants (codée et écoutée le 2026-12-23)

Exemple : patch `fm6`, `source.model` = `FM6 A`, opérateurs muets ;
chaque note frappe un des 32 patchs DX7 de la première banque du
module, choisi par `source.harmonics`.

**Arbitré par l'utilisateur le 2026-12-23** : les sept modèles cochés
(`CHORD`, `ADDITIVE`, `STRING`, `MODAL`, FM 6 opérateurs, `CHIPTUNE`,
`STRING MACHINE`), sur l'interface de la 6.F.

**Fait.** Neuf classes ajoutées en fin de table des sources
(`engine/blocks/Sources.cpp`), rien d'autre ne bouge dans le moteur :
ni `Synth`, ni `Params`, ni le format de patch. Les valeurs déjà
écrites (par nom dans les patchs, par rang dans les NRPN) ne changent
pas.

| `source.model` | Moteur de Plaits | `harmonics` | `timbre` | `morph` | `aux` | Patch |
|---|---|---|---|---|---|---|
| `CHORD` | `chord_engine` | `CHORD` | `INVERSION` | `WAVE` | `ROOT` | `accord` |
| `ADDITIVE` | `additive_engine` | `BUMPS` | `HARMONIC` | `SHAPE` | `ORGAN` | `orgue` |
| `STRING` | `string_engine` | `MATERIAL` | `BRIGHT` | `DECAY` | `EXCITER` | `pincee` |
| `MODAL` | `modal_engine` | `MATERIAL` | `BRIGHT` | `DECAY` | `EXCITER` | `lame` |
| `FM6 A`, `FM6 B`, `FM6 C` | `six_op_engine` | `PATCH` | `BRIGHT` | `ENV` | (sans effet) | `fm6` |
| `CHIPTUNE` | `chiptune_engine` | `CHORD` | `INVERSION` | `SHAPE` | `BASS` | `puce` |
| `STRING MACHINE` | `string_machine_engine` | `CHORD` | `CHORUS` | `REGISTER` | `RIGHT` | `nappe` |

**Posé en codant, à confirmer ou retirer.**

- **FM 6 opérateurs en trois valeurs**, `FM6 A`, `FM6 B`, `FM6 C` :
  une par banque de 32 patchs DX7 du module (3 x 32 = 96 patchs),
  comme les trois emplacements du module. `source.harmonics` choisit le
  patch dans la banque. Autre choix possible : une seule valeur `FM6`
  et une seule banque.
- **Noms à espace** (`FM6 A`, `STRING MACHINE`), comme ceux des filtres
  (`LP Ldr24`).
- **`CHIPTUNE` tient un accord** (prise TRIG du module débranchée) :
  `source.harmonics` choisit l'accord, `source.timbre` son
  renversement. L'arpège du module, qui avance d'une note à chaque
  frappe, n'est pas repris : chaque voix a son propre modèle, l'arpège
  n'avancerait que voix par voix. Son enveloppe interne n'est pas
  reprise non plus (celle de l'ampli de la voix sert).
- **`STRING` et `MODAL` sont frappés à chaque note** (corde pincée,
  coup de mailloche) ; l'excitation continue du module (prise TRIG
  débranchée) n'est pas reprise. Comme une percussion, ils passent par
  l'ampli de la voix : allonger `amp.release` pour garder la queue.
- **FM 6 opérateurs** : la porte du moteur reste ouverte tant que la
  voix sonne ; au relâchement c'est l'ampli de la voix qui ferme, le
  relâchement du patch DX7 ne s'entend pas. Le moteur calcule ses deux
  voix internes une tranche sur deux et veut des tranches de taille
  fixe : il est rendu par tranches entières de 16 échantillons, lues au
  fil de la demande (retard d'au plus 16 échantillons à 48 kHz, soit
  0,33 ms, quand un bloc n'est pas multiple de 16). `source.aux` est
  sans effet (les deux sorties du moteur sont les mêmes), libellé vide.
- **Niveaux de sortie** : ceux du module ; écrêteur doux sur la sortie
  principale de `STRING` et `MODAL`, là où le module met un limiteur.
- **Libellés** posés d'après le code des moteurs et de mémoire du
  manuel de Plaits, à vérifier dans le manuel comme ceux de la 6.F.1.
- **Noms dans l'énumération des essais** : `src::pluckedString` pour
  `STRING`, `src::stringMachine` pour `STRING MACHINE`.

**Code repris, pas réécrit** : 41 fichiers de plus dans
`third_party/mutable/plaits/` (177 Ko, soit 1 188 Ko avec le reste),
copiés sans modification au même commit que la 6.E. Un avertissement de
compilation dans `chiptune_engine.cc` (comparaison d'un flottant à une
énumération), laissé puisque le fichier n'est pas modifié.

**Mémoire** : 17 modèles x 16 voix x 16 Ko = 4 352 Ko, soit 4,3 Mo de
mémoire de travail créée au lancement (2 Mo avant).

**Coût mesuré** (Mac M4 Pro, `STACK FB` plus la source, 16 voix, x2,
moyenne par bloc de 1 333 µs, 54,9 µs sans source) :

| Modèle | Moyenne | Part du bloc | De plus que sans source |
|---|---|---|---|
| `CHORD` | 75,6 µs | 5,7 % | 75,6 - 54,9 = 20,7 µs |
| `ADDITIVE` | 76,0 µs | 5,7 % | 76,0 - 54,9 = 21,1 µs |
| `STRING` | 82,2 µs | 6,2 % | 82,2 - 54,9 = 27,3 µs |
| `MODAL` | 75,6 µs | 5,7 % | 75,6 - 54,9 = 20,7 µs |
| `FM6 A` | 73,2 µs | 5,5 % | 73,2 - 54,9 = 18,3 µs |
| `CHIPTUNE` | 73,7 µs | 5,5 % | 73,7 - 54,9 = 18,8 µs |
| `STRING MACHINE` | 76,0 µs | 5,7 % | 76,0 - 54,9 = 21,1 µs |

Même ordre de grandeur que les modèles de la 6.E (`KICK` 90,5 µs dans
la même mesure).

**Vérifié** : 147 tests verts ; les 180 rendus de référence (45 patchs
d'avant la slice en x1, x2, x4 et `--acid` en x2) sortent identiques à
l'octet avant et après.

**Écoute du 2026-12-23 (rendus `6G-*.wav`)** : `accord` un peu sale,
`puce` pas très agréable, les `fm6-patch` aimés, le reste (`orgue`,
`pincee`, `lame`, `fm6`, `nappe`) bien. Rien de changé dans le moteur.
Patchs retouchés, rendus `-v2` à réécouter :

- `accord` : accord mineur à trois sons (`harmonics` 0,3, était entre
  mineur et mineur 7), registre plus creux, proche du carré (`morph`
  0,42, était 0,3 : deux scies superposées), LFO sur `morph` retiré.
- `puce` : quinte au lieu d'un accord mineur (`harmonics` 0,1), carré
  franc (`morph` 0,5, était 0,3 : carré synchronisé, nasal), accord non
  renversé (`timbre` 0), basse un peu moins forte (`aux` 0,2).

Réécoute des `-v2` : « très noisy les deux encore ». Cause probable,
mesurée sur les rendus, pas dans le moteur : la phrase de l'outil de
rendu est une ligne de basse (notes 31 à 45, soit 49 à 110 Hz) suivie
d'un accord de 4 notes, et ces deux modèles jouent déjà un accord par
note, avec des voix une octave sous la note. Raies les plus fortes du
rendu de `puce` entre 15 et 31 Hz, de `accord` entre 40 et 66 Hz.
`source.pitch` passé à + 24 dans les deux patchs, rendus `-v3` à
réécouter. Si le bruit reste, chercher dans le moteur.

Réécoute des `-v3` : « c'est mieux ». Les deux patchs restent ainsi.

Niveaux bas comme en 6.E (crêtes de 0,07 à 0,24), sans remarque.

#### Slice 6.H : autres modèles de Rings (cadrée le 2026-12-23)

Exemple : patch `corde` de la 6.D, `resonator.type` passé de `MODAL` à
`STRING` : la même impulsion de scie de 30 ms excite une ligne à retard
au lieu de 64 passe-bandes ; `resonator.structure` désaccorde les
partiels de la corde vers ceux d'une barre.

**Arbitré par l'utilisateur le 2026-12-23** : les quatre modèles
proposés sont retenus, `STRING`, cordes sympathiques, voix FM, corde
plus réverbe. Écarté : l'ensemble de cordes caché de Rings, doublon du
`STRING MACHINE` de la 6.G.

| Sous-slice | `resonator.type` | Modèle de Rings | Ce que c'est |
|---|---|---|---|
| 6.H.1 | `STRING` | `rings::String` | une corde à retard par voix, inharmonicité réglable |
| 6.H.2 | `SYMPA`, `SYMPA Q` | plusieurs `rings::String` | cordes sympathiques accordées autour de la note ; `SYMPA Q` : accordées en accords |
| 6.H.3 | `FM` | `rings::FMVoice` | oscillateur FM à 2 opérateurs dont le niveau suit l'enveloppe du son entrant |
| 6.H.4 | `STRING REV` | `rings::String` + `rings::Reverb` | la corde de `STRING` dans la réverbe de Rings |

Ce qui ne change pas : l'emplacement de la 6.D (après les filtres, par
voix, entrée mono, sortie stéréo, queue après la note, `resonator.mix`)
et l'interface de la 6.F.2 (une classe par type, en fin de table de
`engine/blocks/Resonators.cpp`). Pas de réglage nouveau.

**Proposé, à confirmer ou retirer.**

- **Libellés** (ordre : `structure`, `brightness`, `damping`,
  `position`) :

| Type | `structure` | `brightness` | `damping` | `position` |
|---|---|---|---|---|
| `STRING`, `STRING REV` | `INHARM` | `BRIGHT` | `DAMPING` | `POSITION` |
| `SYMPA` | `INTERVAL` | `BRIGHT` | `DAMPING` | `POSITION` |
| `SYMPA Q` | `CHORD` | `BRIGHT` | `DAMPING` | `POSITION` |
| `FM` | `RATIO` | `BRIGHT` | `DAMPING` | `FEEDBACK` |

- **Excitation par le son de la voix seulement**, comme en 6.D : le
  pinceur interne de Rings (salve de bruit à chaque note) n'est pas
  repris. Dans ce cas Rings fait vibrer toutes les cordes sympathiques
  par le son entrant, sans corde principale.
- **Code repris, pas réécrit, pour les classes** : `rings/dsp/string`,
  `fm_voice`, `follower.h`, `fx/reverb.h`, `fx/fx_engine.h`, copiés
  sans modification au même commit ; les en-têtes de `stmlib` dont ils
  ont besoin sont déjà là.
- **Réglages des cordes réécrits d'après `rings/dsp/part.cc`.** Le
  passage des quatre réglages aux cordes (courbe d'inharmonicité,
  accordage et désaccord des cordes sympathiques, table des 11 accords,
  réglages de la réverbe) vit dans la classe `Part` de Rings, qui porte
  aussi sa polyphonie, son pinceur et son limiteur. `Part` n'est pas
  reprise : ces quelques dizaines de lignes sont recopiées dans les
  classes de `Resonators.cpp`, avec la mention de leur origine.
- **`SYMPA` : 8 cordes par voix**, comme Rings en monophonie. Mémoire :
  une corde = (2 048 + 1 024) échantillons x 4 octets = 12 288 octets ;
  8 cordes x 16 voix x 12 288 = 1 573 Ko. Le coût est celui de
  8 cordes : à mesurer au banc avant de garder 8 ; repli à 4 cordes.
- **`SYMPA Q`** : `structure` choisit un des 11 accords de Rings (dans
  le module c'est une entrée à part, absente de l'emplacement) ;
  l'inharmonicité, que `structure` règle dans les autres types à
  cordes, y reste nulle.
- **`STRING REV` : une réverbe par voix**, puisque le bloc est par voix.
  Mémoire : 32 768 échantillons x 2 octets = 64 Ko par voix, 1 024 Ko
  pour 16 voix. Dans Rings la réverbe est commune aux voix ; une
  réverbe commune ici sortirait du modèle « bloc par voix » et
  reviendrait aux effets de `miss-track` dans le synthé, cadrés à part.
  Coût à mesurer ; si la réverbe par voix coûte trop, `STRING REV` est
  retiré plutôt que bricolé.
- **Cadence : les modèles tournent à 48 kHz** (arbitré par
  l'utilisateur le 2026-12-23, à la place de la correction
  d'amortissement proposée au cadrage). Les durées de Rings sont écrites
  en échantillons à 48 kHz. Corriger `damping` ne tenait pas : dans
  `string.cc` ce réglage pilote aussi le passe-bas de la boucle (à
  `damping` 0,6 en x2 la coupure montait d'environ 14 demi-tons) et la
  durée plafonne à 17,9 s / facteur (palier mort dès 0,64 en x2, dès
  0,50 en x4). Retenu : un pont de cadence dans la classe (`RateBridge`
  de `Resonators.cpp`) ramène l'entrée de la voix à 48 kHz (`Decimator`),
  le modèle y tourne, ses deux sorties remontent à la cadence du bloc
  (`Interpolator`, même passe-bas). Durée et timbre identiques en x1,
  x2, x4 ; le coût du modèle ne suit plus le suréchantillonnage ;
  l'excitation perd ce qui dépasse 21,6 kHz (0,45 x 48 000). Vaut pour
  les quatre sous-slices. Le `MODAL` de la 6.D n'est pas touché.
- **Notes graves.** Une corde tient 2 048 échantillons : sous
  48 000 / 2 048 = 23 Hz en x1 (47 Hz en x2, 94 Hz en x4) le code de
  Rings fait tourner la corde à cadence réduite plutôt que de la
  raccourcir. Rien à écrire, à vérifier à l'écoute sur une note grave
  en x4.
- **Niveaux** : gains de Rings par modèle (1,4 pour `STRING` et
  `STRING REV`, 1,0 pour les cordes sympathiques, 0,7 pour `FM`),
  rapportés au `wetGain` de 1,5 du `MODAL` (1,4 dans Rings), puis
  recalés sur la crête des rendus.
- **Un patch et un rendu par type**, `6H-*.wav` dans
  `~/Desktop/miss-tables-slice6/` ; une situation au banc par type.

**Critère de fin, pour chaque sous-slice** : les rendus de référence
d'avant la slice (52 patchs en x1, x2, x4 et `--acid` en x2, soit
52 x 4 = 208 rendus) sortent identiques à l'octet ; tests verts ; coût
mesuré au banc et noté ici.

**Questions ouvertes de la slice.**

- `FM` : le module sort la porteuse et une seconde sortie ; laquelle va
  à gauche, laquelle à droite, à voir en lisant `fm_voice.cc`. Lu en
  6.H.3 : voir « Sortie stéréo » de cette sous-slice, à confirmer.
- Mémoire totale du bloc si tout est gardé : `STRING` 16 x 12 288 =
  197 Ko, `SYMPA` et `SYMPA Q` 1 573 Ko chacun (une instance par type
  et par voix), `STRING REV` 197 + 1 024 = 1 221 Ko, soit
  197 + 2 x 1 573 + 1 221 = 4 564 Ko créés au lancement. Sans objet sur
  le Mac ; à regarder sur le Pi 5 avec le reste.

##### 6.H.1 : `STRING` (codée le 2026-12-23, v0.25.0)

Exemple : patch `corde-retard`, le patch `corde` avec `resonator.type`
= `STRING`. Rendus `6H-corde-retard*.wav` dans
`~/Desktop/miss-tables-slice6/` : le patch, puis `structure` à 0,7
(`-raide`), à 0,05 (`-sitar`), et deux octaves plus bas en x4
(`-grave-x4`, notes de 9,7 à 22 Hz, sous la limite de la corde). Les
rendus d'écoute du 2026-12-23 sont à `brightness` 0,5.

- **Fait comme cadré** : `rings/dsp/string.cc` et `string.h` copiés
  sans modification ; classe `StringResonator` en fin de table ;
  libellés `INHARM`, `BRIGHT`, `DAMPING`, `POSITION` ; corde à gauche,
  micro placé à `position` à droite (les deux sorties du module) ; pas
  de réglage nouveau.
- **Recopié de `part.cc`** (`Part::Process` et
  `Part::RenderStringVoice`, une corde, sans pinceur) : la courbe de
  `structure` (sous 0,24 chevalet courbe, type sitar ; de 0,24 à 0,26
  corde idéale ; au-dessus partiels écartés, puis bruit au-delà de
  0,75 de dispersion), et l'entrée de la corde.
- **Entrée de la corde, confirmée à l'écoute le 2026-12-24** : elle
  reprend aussi ce que Rings fait d'une entrée externe, que le `MODAL`
  de la 6.D ne fait pas : niveau 1 / racine de 2, passe-bas
  d'excitation réglé par `brightness` (4 kHz à 0,5, 19 kHz à 1),
  coupe-continu à 10 Hz. Attaque jugée un peu sourde à `brightness`
  0,5 ; comparé avec et sans passe-bas, monter `brightness` suffit : le
  passe-bas est gardé, le patch passe à 0,75.
- **Interface** : `ResonatorModel::Setting` reçoit `factor` (le
  suréchantillonnage du bloc), dont le pont de cadence a besoin.
  `Decimator::design` rend le passe-bas, partagé avec la classe
  `Interpolator` ajoutée dans `engine/Decimator` ; `reset()` sur les
  deux.
- **Générateur aléatoire commun.** La corde tire dans
  `stmlib::Random`, que les modèles de bruit de Plaits utilisent aussi.
  Créer les 16 cordes au lancement décalait leur suite (24 rendus de
  référence changeaient) : le tirage de l'initialisation est rendu.
  Reste qu'un patch qui joue à la fois `STRING` et un modèle de bruit
  de Plaits mêle leurs tirages ; sans effet audible attendu.
- **Niveau** : crête du patch `corde-retard` 0,380 (-8,4 dBFS ; 0,361
  à `brightness` 0,5) contre 0,343 pour `corde` en `MODAL` ; `wetGain`
  de 1,5 gardé, rien à recaler.
- **Cadence vérifiée** : niveau efficace de la queue par tranches de
  250 ms identique à 0,001 près en x1, x2 et x4 (crêtes 0,355, 0,361,
  0,361) ; un test le tient à 10 % près.
- **Constat, son tenu** : comme le `MODAL`, la corde n'a pas le
  limiteur de Rings. Une scie tenue 7 s, `mix` 1, sort à 14 dBFS de
  crête à `damping` 0,3, 28 dBFS à 0,6, 42 dBFS à 1 (`MODAL` : 3, 25,
  42 dBFS). Rien de changé ici ; à traiter pour tout le bloc si ça
  gêne (limiteur par voix repris de `rings/dsp/limiter.h`).
- **Écoute du 2026-12-24** : notes justes, extinction en douceur,
  niveau proche du `MODAL`, image stéréo centrée, graves acceptés.
  L'attaque n'est pas plus pincée que celle du `MODAL`, le son est
  « plus chaud ». `structure` 0,7 : partiels désaccordés entendus.
  Chevalet courbe (`structure` bas) : pas flagrant sur l'impulsion de
  30 ms, perceptible avec `amp.decay` à 0,09 (rendus `6H-sitar-fort`
  et `-temoin`) ; l'effet dépend du niveau qui entre dans la corde.
- **Critère de fin** : 208 rendus de référence identiques à l'octet ;
  153 tests verts (147 + 6) ; coût : Mac M4 Pro, `STACK FB`, 16 voix dans la
  corde, moyenne par bloc de 1 333 µs : 50,4 µs en x1 (3,8 %),
  126,2 µs en x2 (9,5 %), 240,0 µs en x4 (18,0 %, pire bloc 269,5 µs),
  contre 77,2, 152,7 et 307,0 µs pour le `MODAL` et 26,6, 54,1 et
  110,1 µs sans résonateur. La corde seule coûte 50,4 - 26,6 =
  23,8 µs ; le pont de cadence coûte plus qu'elle : 126,2 - 54,1 -
  23,8 = 48,3 µs en x2, 240,0 - 110,1 - 23,8 = 106,1 µs en x4 (trois
  passe-bas de 63 ou 127 coefficients par voix). À alléger si besoin
  (filtres demi-bande) avant les 8 cordes de la 6.H.2, qui passeront
  par un seul pont.

##### 6.H.2 : `SYMPA` et `SYMPA Q` (codée le 2026-12-24, v0.26.0)

Exemple : patch `sympathiques`, l'impulsion de scie de `corde-retard`
dans 8 cordes écartées par `structure` à 0,4 ; patch `cordes-accord`,
la même dans 8 cordes accordées en accord mineur (`structure` 0,3).
Les deux jouent une octave plus haut (`voice.pitch` 12) : la corde la
plus grave est une octave sous la note. Rendus `6H-sympathiques*.wav`
(`structure` 0,4, puis 0,0 et 0,8) et `6H-cordes-accord-*.wav`
(`-mineur`, `-octaves`, `-quintes`, `-six-neuf`, `-majeur`).

- **Fait comme cadré** : classe `SympatheticResonator`, deux entrées en
  fin de table ; 8 cordes de `rings::String` par voix, sans dispersion ;
  libellés `INTERVAL` et `CHORD` ; toutes les cordes reçoivent le son
  de la voix (pas de corde principale) ; somme des cordes à gauche, de
  leurs micros à droite.
- **Recopié de `part.cc`** :
  `Part::ComputeSympatheticStringsNotes` (cordes posées le long d'une
  échelle d'octaves et de quintes justes, 3 des 8 doublées à 0,7 à
  1,7 centième de demi-ton), l'amortissement qui monte de corde en
  corde vers 0,95 (la huitième tient toujours longtemps), le niveau
  d'entrée 1 / racine de 16 = 0,25.
- **Table d'accords** : celle de Bryan Noll, que le module compile
  (`BRYAN_CHORDS` dans `rings/dsp/dsp.h`), ligne à 8 cordes. Dans
  l'ordre de `structure` : octaves, quintes, sus4, m, m7, m9, m11, 69,
  M9, M7, M. Rang = arrondi de `structure` x 10 ; dans le module c'est
  bien le bouton `structure` qui choisit l'accord.
- **Posé sans arbitrage, à confirmer** : pas d'hystérésis sur le choix
  de l'accord (le module en a une) : une route qui module `structure`
  près d'une frontière fait alterner deux accords. La « tonique » de
  Rings (première case de l'échelle) vaut la note.
- **Code** : l'entrée des cordes (`Excitation`) et la remise à zéro
  d'une corde (`initString`) sont partagées avec `STRING` ; un seul
  pont de cadence par voix pour les 8 cordes.
- **Niveau** : gain du modèle 1,0 / 1,4 = 0,71, recalé à 0,55 sur la
  crête des rendus. À la même hauteur que `corde-retard` : 0,436
  (`sympathiques`) et 0,330 (`cordes-accord`) contre 0,380. Une octave
  plus haut tous les types sortent plus fort : `corde` 0,777,
  `corde-retard` 0,716, `sympathiques` 0,859, `cordes-accord` 0,464.
- **Cadence vérifiée** : niveau efficace par tranches de 500 ms
  identique à 0,005 près en x1, x2 et x4 ; un test le tient à 15 %.
- **Mémoire** : 8 cordes x 12 288 octets x 16 voix x 2 types =
  3 146 Ko, comme prévu au cadrage.
- **Écoute du 2026-12-24** : `SYMPA` à `structure` 0 fait bien un
  chorus de cordes ; en montant, des notes s'ajoutent dans un halo qui
  reste précis ; queue longue sans gêne. `SYMPA Q` : mineur et majeur
  très différents, les 11 accords valent leurs positions, l'empilement
  d'accords est utilisable ; attaque claire, niveau cohérent avec
  `STRING`. Justesse jugée incertaine à l'oreille : vérifiée par un
  test, chaque corde de l'accord majeur sort 10 à 20 fois plus fort à
  sa fréquence qu'à 30 centièmes de demi-ton de part et d'autre.
- **Critère de fin** : 212 rendus de référence identiques à l'octet
  (53 patchs x 4) ; 158 tests verts (153 + 5) ; coût (Mac M4 Pro,
  `STACK FB`, 16 voix, moyenne par bloc de 1 333 µs) : `SYMPA` 83,0 µs
  en x1 (6,2 %), 164,5 µs en x2 (12,3 %, pire bloc 247,2 µs), 268,1 µs
  en x4 (20,1 %) ; `SYMPA Q` 84,2, 158,2 et 266,8 µs. Au même passage :
  sans résonateur 25,6, 53,1 et 107,0 µs ; `STRING` 49,6, 124,4 et
  229,9 µs ; `MODAL` 74,0, 145,9 et 295,9 µs. Les 8 cordes coûtent
  83,0 - 25,6 = 57,4 µs, soit 7,2 µs par corde (sans dispersion) contre
  49,6 - 25,6 = 24,0 µs pour la corde de `STRING`. **8 cordes gardées**,
  pas de repli à 4 : en x2 et x4 le type coûte autant ou moins que le
  `MODAL`.

##### 6.H.3 : `FM` (codée le 2026-12-24, v0.27.0)

Exemple : patch `voix-fm`, l'impulsion de scie de 30 ms de
`corde-retard` avec `resonator.type` = `FM`, `structure` à 0,475
(modulateur une octave au-dessus de la porteuse). On n'entend pas la
scie : elle déclenche un oscillateur FM qui sonne à la note et
s'éteint en 2 s. Rendus `6H-voix-fm*.wav` dans
`~/Desktop/miss-tables-slice6/` : le patch, puis `-sourd` et
`-brillant` (`brightness` 0,15 et 0,85), `-rapport-1`, `-rapport-3`,
`-rapport-libre` (`structure` 0,235, 0,65, 0,4), `-court` et `-long`
(`damping` 0,3 et 1), `-reinjection-bas` et `-haut` (`position` 0,1 et
0,9), `-tenu` (scie tenue), `-x4`.

- **Ce que fait le modèle.** Le son de la voix ne traverse pas le
  bloc : un suiveur d'enveloppe (`follower.h`) en tire un niveau et une
  brillance (répartition entre trois bandes : sous 160 Hz, de 160 à
  1 600 Hz, au-dessus), qui règlent le niveau de l'oscillateur et sa
  quantité de modulation. Un son entrant aigu donne donc une FM plus
  brillante qu'un son grave.
- **Fait comme cadré** : `rings/dsp/fm_voice.cc`, `fm_voice.h` et
  `follower.h` copiés sans modification ; classe `FmResonator` en fin
  de table ; libellés `RATIO`, `BRIGHT`, `DAMPING`, `FEEDBACK` ; pont
  de cadence (le modèle tourne à 48 kHz) ; pas de réglage nouveau.
- **Recopié de `part.cc`** (`Part::RenderFMVoice`, sans l'enveloppe
  interne du pinceur) : `structure` va au rapport, `position` à la
  réinjection, le son entre tel quel (pas de passe-bas d'excitation ni
  de coupe-continu, que Rings ne met que devant ses cordes).
- **Les quatre réglages.** `structure` : écart du modulateur à la
  porteuse, de -12 à +36 demi-tons, avec des paliers sur les rapports
  simples (0,5 à 0 ; 1 vers 0,235 ; 2 vers 0,475 ; 3 vers 0,65 ; 4 vers
  0,75 ; 8 à 1) et des rapports inharmoniques entre les paliers.
  `brightness` : quantité de modulation. `damping` : durée de
  l'extinction. `position` : réinjection, nulle à 0,5 ; en dessous elle
  module la fréquence du modulateur par la porteuse, au-dessus la phase
  du modulateur.
- **Posé sans arbitrage, à confirmer : pas d'oscillateur tenu.** Dans
  Rings, `damping` au-dessus de 0,9 fait passer le modèle en
  oscillateur permanent, qui sonne sans entrée. Ici une voix libérée
  sonnerait sans fin, jusqu'au changement de patch. La course du
  réglage est ramenée de 0 à 1 vers 0 à 0,9 : durée de
  0,1 x 2^(0,9 x 8 x `damping`) s, soit 0,1 s à 0, 2,0 s à 0,6, 14,7 s
  à 1.
- **Posé sans arbitrage, à confirmer : sortie stéréo** (question
  ouverte de la slice). Rings sort « porteuse + demi-modulateur » d'un
  côté et « demi-modulateur » de l'autre : repris tel quel, la porteuse
  ne serait qu'à gauche. Retenu : porteuse au centre, modulateur en
  opposition de phase sur les côtés (gauche = porteuse +
  demi-modulateur, droite = porteuse - demi-modulateur). En mono il
  reste la porteuse seule. Au rapport 1 les deux côtés n'ont pas le
  même niveau (crêtes 0,382 et 0,485 sur `-rapport-1-v2`), sans que
  l'image penche à l'écoute.
- **`Init` laisse `previous_sample_` sans valeur** (mémoire de la
  réinjection) : la classe met l'objet à zéro avant `Init`.
- **Gain d'entrée du suiveur, ajouté après l'écoute du 2026-12-24.**
  Le suiveur de Rings attend un son proche de la pleine échelle : sa
  mesure de brillance est multipliée par 2 x niveau x (2 - niveau). Une
  voix lui arrivait vers 0,13 et la modulation ne s'ouvrait presque
  pas (`brightness` 0,15 et 0,5 jugés identiques à l'oreille). L'entrée
  est multipliée par 4 puis bornée à 1. Centroïde de la première note
  des rendus `-v2` : 119 Hz à `brightness` 0,15, 284 Hz à 0,5, 812 Hz
  à 0,85 (120, 148 et 512 Hz avant).
- **Niveau** : gain du modèle 0,7 / 1,4 = 0,5, celui de Rings, gardé
  tel quel avec le gain d'entrée : crête de `voix-fm` 0,502 contre
  0,380 pour `corde-retard` (jugé trop faible à 0,376 avant le gain
  d'entrée). Le niveau suit celui du son entrant.
- **Son tenu** : pas d'emballement, à la différence des cordes. Scie
  tenue sur la phrase de l'outil de rendu : crête 1,336 (+2,5 dBFS,
  accord final de plusieurs voix compris), contre +28 dBFS pour
  `STRING` à `damping` 0,6. Le fichier `-tenu` écrête donc : c'est le
  grésillement entendu dans l'accord, à vérifier sur `-tenu-bas-v2`
  (`amp.level` 0,3, crête 0,693).
- **Écoute du 2026-12-24 (première version)** : note juste, image
  centrée, rapports distincts, `-rapport-1` ne penche pas, réinjection
  utilisable des deux côtés. `brightness` sans effet et niveau faible :
  corrigés par le gain d'entrée, à réécouter. Durée : « on peut
  rallonger un peu », à préciser (14,7 s est le plafond du code de
  Rings avant l'oscillateur tenu).
- **Cadence vérifiée** : un test tient le niveau efficace de x1, x2
  et x4 à 10 %.
- **Mémoire** : négligeable (un oscillateur et un suiveur par voix,
  sans ligne à retard).
- **Critère de fin** : 220 rendus de référence identiques à l'octet
  (55 patchs x 4) ; 164 tests verts (158 + 6) ; coût (Mac M4 Pro,
  `STACK FB`, 16 voix, moyenne par bloc de 1 333 µs) : `FM` 44,0 µs en
  x1 (3,3 %), 120,3 µs en x2 (9,0 %, pire bloc 158,8 µs), 229,4 µs en
  x4 (17,2 %). Au même passage : sans résonateur 26,8, 53,7 et
  109,5 µs ; `STRING` 51,0, 128,9 et 235,0 µs ; `MODAL` 77,3, 152,4 et
  299,5 µs. La voix FM seule coûte 44,0 - 26,8 = 17,2 µs ; en x2 et x4
  le pont de cadence fait l'essentiel (120,3 - 53,7 - 17,2 = 49,4 µs
  en x2).
- **Écoute du 2026-12-24 (rendus `-v2`)** : niveau cohérent avec
  `corde-retard`, plus de grésillement sur `-tenu-bas-v2` (c'était
  l'écrêtage du fichier), réinjection haute plus forte et marquée, pas
  désagréable. `brightness` : 0,15 un peu plus sourd, 0,5 et 0,85
  encore très proches.
- **Course de `brightness`, mesurée.** Dans `fm_voice.cc` le réglage
  est mis au carré : sous 0,71 il ne règle que la modulation apportée
  par l'attaque du son entrant, qui retombe en une demi-seconde ;
  au-dessus il ajoute une modulation qui tient. Centroïde de l'accord
  final, à l'attaque puis 0,5 s après (rendus `6H-voix-fm-echelle-*`) :
  270 et 317 Hz à 0 ; 386 et 323 Hz à 0,25 ; 1 054 et 343 Hz à 0,5 ;
  2 220 et 652 Hz à 0,75 ; 4 466 et 2 821 Hz à 1. Le son tenu ne
  s'éclaire donc que dans le dernier quart de course.
- **Écoute de l'échelle, 2026-12-24** : différence entre 0 et 1 jugée
  peu franche au casque, l'utilisateur précisant que son oreille est
  peu fiable dans l'aigu. La mesure tranche : première note à
  `brightness` 0, tout sous 150 Hz (partiels à -68 dB) ; à 1, -4 dB
  entre 1 500 et 5 000 Hz. La course de Rings est gardée telle quelle.
- **Reste** : durée maximale gardée à 14,7 s, à reprendre si elle
  manque à l'usage.

##### 6.H.4 : `STRING REV` (codée le 2026-12-24, v0.28.0)

Exemple : patch `corde-reverbe`, le patch `corde-retard` avec
`resonator.type` = `STRING REV` : la même corde, suivie de la réverbe
de Rings. Rendus `6H-corde-reverbe*.wav` dans
`~/Desktop/miss-tables-slice6/` : le patch, puis `-temoin-string` (la
corde seule, mêmes réglages), `-court` et `-temoin-string-court`
(`damping` 0,3), `-long` (0,85), `-sourd` et `-brillant` (`brightness`
0,4 et 1), `-position-0` et `-position-1`, `-raide` (`structure` 0,7),
`-tenu` (scie tenue, `amp.level` 0,03), `-x4`, `-inverse-rings` (côté
droit inversé, comme le module) : tous de la première version. Version
retenue : `-v3`, `-court-v3`, `-long-v3`.

- **Fait comme cadré** : `rings/dsp/fx/reverb.h` et `fx/fx_engine.h`
  copiés sans modification au même commit ; classe
  `StringReverbResonator` en fin de table ; libellés `INHARM`,
  `BRIGHT`, `DAMPING`, `POSITION` ; une réverbe par voix, derrière le
  pont de cadence (corde et réverbe tournent à 48 kHz) ; pas de réglage
  nouveau.
- **Recopié de `part.cc`** (`Part::RenderStringVoice` et la fin de
  `Part::Process`) : la course de `damping` est courbée pour la corde
  (d x (2 - d)) ; réverbe : durée 0,35 + 0,63 x `damping`,
  passe-bas 0,3 + 0,6 x `brightness`, diffusion 0,625, gain d'entrée
  0,2. Un seul réglage, `damping`, allonge donc à la fois la corde et
  la réverbe et monte la part de réverbe.
- **Écarts avec Rings, arbitrés à l'écoute du 2026-12-24** (trois
  passes de rendus : première version, `-v2`, `-v3`) :
  - **Image stéréo.** Rings croise les deux sorties de la corde selon
    `position` et inverse sa seconde sortie après la réverbe. Repris
    tel quel : corrélation gauche / droite -0,70, somme en mono à
    -8,2 dB (`-inverse-rings`), mais jugé « nettement plus large et
    meilleur » que sans inversion (+0,70, -0,7 dB). Retenu : corde et
    micro à parts égales des deux côtés (son direct au centre), seule
    la réverbe est inversée à droite. Sur le patch : corrélation
    -0,05, mono à -3,2 dB ; jugé « bien large ».
  - **`position`** : le croisement ne changeait pas l'image de façon
    utile ; le réglage ne place plus que le micro de la corde.
  - **Part de réverbe** : 0,3 + 0,3 x `damping` au lieu de
    0,1 + 0,5 x `damping` (réverbe pas entendue à `damping` 0,3 avec
    la course de Rings, entendue ensuite).
  - **Course de la corde plafonnée à 0,9** : min(d x (2 - d), 0,9),
    atteint à `damping` 0,68. Avec la course entière de Rings,
    `damping` 0,85 donnait une bouillie (`-long`) ; sans la courbe
    (`-long-v2a`) la bouillie partait mais le réglage moyen perdait
    des harmoniques (`-v2` contre `-v2-corde-longue`, « plus riche »).
    Le plafond garde la courbe en bas et au milieu ; au-dessus seule
    la réverbe s'allonge. Confirmé à l'écoute : `-long-v3` « plutôt
    moins en bouillie » que `-long-v2a`.
  - **Niveau 1,8**, recalé sur la crête : 0,348 pour le patch (0,380
    pour `corde-retard`), 0,253 à `damping` 0,3, 0,495 à 0,85.
- **La queue s'éteint toujours** : avec le plafond, moins de 30 s à
  `damping` 1 (un test le tient). Avant le plafond la corde entrait
  dans le maintien de Rings et ne s'éteignait pas à 1.
- **Constat sur `STRING`, à trancher** : `STRING` seule ne s'éteint
  pas à `damping` 1 (crête 0,113 à 30 s, 0,086 à 180 s) ; le manuel
  le dit (« Implémentation : résonateur »), la 6.H.1 ne l'avait pas
  mesuré. Une voix laissée ainsi sonne jusqu'au
  changement de patch ou de type. Rien de changé ; borner la course
  comme en `FM` et ici, ou garder le maintien comme effet.
- **Son tenu** : pas de limiteur, comme `STRING`. La mémoire de la
  réverbe est en 16 bits et borne ce qui y tourne, pas le son direct.
- **`Init` de la réverbe laisse les mémoires des deux passe-bas de la
  boucle sans valeur** : la classe met l'objet à zéro avant `Init`.
- **Cadence vérifiée** : un test tient le niveau efficace de x1, x2 et
  x4 à 10 % ; crêtes du patch 0,346 en x2 et en x4.
- **Mémoire** : 16 voix x 32 768 échantillons x 2 octets = 1 024 Ko
  pour les réverbes, plus 16 x 12 288 = 197 Ko de cordes, comme prévu
  au cadrage.
- **Critère de fin** : 224 rendus de référence identiques à l'octet
  (56 patchs x 4) ; 169 tests verts (164 + 5) ; coût (Mac M4 Pro,
  `STACK FB`, 16 voix, moyenne par bloc de 1 333 µs, code final) :
  `STRING REV` 57,7 µs en x1 (4,3 %), 133,7 µs en x2 (10,0 %, pire
  bloc 248,5 µs), 244,9 µs en x4 (18,4 %). Au même passage : sans
  résonateur 25,6, 53,0 et 107,6 µs ; `STRING` 49,3, 125,3 et
  235,8 µs ; `MODAL` 73,7, 147,5 et 299,9 µs. Les 16 réverbes coûtent
  57,7 - 49,3 = 8,4 µs :
  **réverbe par voix gardée**, `STRING REV` n'est pas retiré.
### Banc de charge (arbitré le 2026-12-23)

Le nombre d'opérateurs par voix se décide sur un banc, d'abord sur le
Mac, puis sur le Pi 5 quand il est là.

Le banc de la slice 1 mesure aussi (arbitré le 2026-12-23, d'après
DUAL-VCO.md) :

- **le suréchantillonnage** du bloc opérateurs + matrice en x1, x2 et
  x4 : modulation de phase et anneau créent du repliement. Le facteur
  retenu se décide sur la mesure et à l'écoute ;
- **les LFO calculés à chaque échantillon** plutôt que par bloc (voir
  « Apports de la veille DUAL-VCO »).

### Les effets de `miss-track` dans le synthé (arbitré le 2026-12-23)

- **Inserts par partie** : chaque partie a ses blocs d'insert
  (distorsion, lo-fi, chorus, flanger, filtre...).
- **Bus commun** : delay et reverb sont partagés, avec un niveau d'envoi
  par partie.
- Les effets viennent de `miss-track` par `libs/fx/`.

Constat du 2026-12-23 : `engine/LoopFx` est une seule classe de
839 lignes qui porte tous les effets et ne dépend que de
`engine/Params.h`. Les partager demande de la découper en un effet par
classe, sur l'interface des traitements enfichables. C'est plus qu'un
déplacement de fichiers : à faire sans changer le son de `miss-track`
(tests de non-régression sur le rendu).

**Inserts : le gabarit de 8 cases de `miss-track`, par partie (arbitré
le 2026-12-23).** Chaque partie reprend le gabarit d'effets de la
slice 10 de `miss-track` : 8 cases, une par encodeur. C'est la formule
la plus lourde ; le banc de charge mesure deux gabarits pleins en plus
des voix.

**Cases `DLY` et `REV` : des envois ; pas d'effets de boucle (arbitré le
2026-12-23).** Dans une partie, `DLY` et `REV` sont les niveaux d'envoi
vers le bus commun. Les effets de `miss-track` qui travaillent sur la
boucle enregistrée (`FRZ`, `RTRG`, `SCAT`, `GRAIN`) ne sont pas proposés
dans une partie, qui n'a pas de boucle : le synthé passe de toute façon
par la boucle de `miss-track` via la DT2.

#### Slice 7 : effets (cadrée le 2026-12-24)

Exemple visé, dans un patch : une saturation légère, un chorus lent,
puis deux envois vers le bus.

```json
"fx1.type": "LOFI",  "fx1.value": 0.3,
"fx2.type": "CHOR",  "fx2.value": 0.8,
"fx3.type": "CHOR2", "fx3.value": 0.46,
"fx4.type": "DLY",   "fx4.value": 0.4,
"fx5.type": "REV",   "fx5.value": 0.25
```

Trajet du son :

```
16 voix -> somme -> décimation (48 kHz) -> inserts de la partie,
                                           dans l'ordre des cases
        -> GAIN -> P

P --------------------------------------------> (+) -> limiteur -> sortie
P x envoi DLY -> coupe-bas -> delay -> D -----> (+)
(P + D) x envoi REV -> coupe-bas -> réverbe --> (+)
```

**Relevé du 2026-12-24 dans `miss-track`** (`engine/LoopFx.h` 282 lignes,
`LoopFx.cpp` 839 lignes, `Params.h`) :

- `LoopFx` porte 10 inserts (`LOFI`, `FILT`, `KILL`, `GATE`, `DUCK`,
  `DROP`, `COMB`, `NOISE`, `FLNG`, `CHOR`), puis le delay (avec `FRZ` et
  `RISE`), la réverbe (envoi mono, 8 lignes à retard, durée fixe de
  3 s), `GAIN` et un limiteur. Tout se calcule échantillon par
  échantillon ; les coefficients sont refaits tous les 16 échantillons.
- Il dépend de `Params.h` (liste des paramètres, crans des seconds), de
  la position de la clock en tics (`GATE`, `DROP`, balayage de `FLNG`,
  temps du delay), du direct (`DUCK`) et de 8 réglages du menu FX
  (résonance, temps et retour du delay, coupe-bas, niveau / durée /
  résonance de `NOISE`, réinjection de `FLNG`).
- Hors de `LoopFx` : `RTRG`, `SPD`, `SCAT` (lecture de la boucle),
  `GRAIN` (`GrainCloud`) et la case `LFO` (calculée dans le moteur, elle
  déplace la valeur de la case voisine).
- `LoopFx` et `Svf` sont cités par `Engine.h` et `Mk2Icons.cpp`.
  52 cas de test dans `tests/engine/LoopFxTest.cpp`. `miss-track` n'a
  pas d'outil de rendu hors ligne : la référence de non-régression est
  à écrire.
- `host/Player` de `miss-tables` mesure le tempo sur la clock MIDI mais
  ne tient pas la position (ni tics comptés, ni Start).

**Effets proposés dans une partie.** Une case tient un paramètre, comme
dans `miss-track` : le principal met l'effet en circuit et lui donne sa
place dans la chaîne, le second le règle.

| Paramètre | Rôle dans `miss-track` | Dans une partie |
|---|---|---|
| `FILT` | passe-bas à gauche, passe-haut à droite | repris (7.B) |
| `KILL` | passe-haut 24 dB | repris (7.B) |
| `LOFI` | saturation puis réduction | repris (7.B) |
| `COMB`, `COMB2` | peigne accordé, note | repris (7.B) |
| `CHOR`, `CHOR2` | chorus, vitesse | repris (7.B) |
| `NOISE`, `NOISE2` | souffle ajouté, forme | repris (7.B) |
| `GAIN` | de -12 à +12 dB | repris (7.B), niveau de la partie avant les envois |
| `DLY`, `REV` | retour du delay, envoi à la réverbe | envois au bus (arbitré), 7.C |
| `GATE`, `GATE2` | porte calée sur la clock, division | repris (7.D) |
| `DROP` | trous tirés par double croche | repris (7.D) |
| `FLNG`, `FLNG2` | flanger balayé sur la clock, durée | repris (7.D) |
| `RISE` | second de `DLY` : hauteur de la réinjection | réglage du bus, pas une case (le delay est commun) |
| `DUCK`, `DUCK2` | effacement par le grave du direct | écarté : pas de direct, ducking hors périmètre (arbitré) |
| `LFO`, `LFO2` | module la case voisine | repris (7.E), arbitré le 2026-12-24 |
| `FRZ`, `RTRG`, `SPD`, `SCAT`, `GRAIN` et leurs seconds | effets de boucle | écartés (arbitré) |

Soit 19 valeurs de `fxN.type` après `OFF`.

**Arbitré par l'utilisateur le 2026-12-24** (les 9 propositions du
cadrage, revues une par une) :

1. **Réglages d'une partie** (confirmé) : `fx1.type` à `fx8.type`
   (choix, `OFF` par défaut) et `fx1.value` à `fx8.value`, dans le
   patch. `value` va de 0 à 1, de -1 à 1 pour `FILT`, `GAIN` et `LFO`
   (0 = neutre, sans la zone morte de l'encodeur). Un second à crans
   (`GATE2`, `COMB2`, `FLNG2`, `NOISE2`, `LFO2`) découpe 0 à 1 en crans
   égaux comme dans `miss-track` (`GATE2` à 0,3 = `3/16`) : la case
   reste un paramètre continu, utilisable dans une scène.
2. **Règles du gabarit reprises de `miss-track`** (confirmé) : un effet
   une seule fois par partie ; un second sans son principal est sans
   effet ; l'ordre des inserts est celui des cases ; la place de `GAIN`,
   `DLY` et `REV` dans les cases ne change rien au son.
3. **Réglages hors case** (voulus dès la 7.B), dans le patch, aux
   valeurs par défaut de `miss-track` : `fx.filt.res` (0,2),
   `fx.flng.feedback` (0,6), `fx.noise.level`, `fx.noise.res`. La durée
   minimum de `NOISE` n'est pas reprise (elle retenait un fader poussé
   d'un coup).
4. **Bus** : `bus.delay.time` (crans 1/16, 1/8, 3/16, 1/4 de mesure ;
   3/16 par défaut), `bus.delay.feedback` (0,5), `bus.delay.rise` (-12 à
   +12 demi-tons, 0), `bus.lowcut` (Hz, 0 = hors circuit),
   `bus.reverb.time` (3 s par défaut). L'envoi dose ce qui entre dans le
   delay, pas son retour : baisser `DLY` laisse la queue finir.
   - **La durée de la réverbe glisse en jeu** (choix de l'utilisateur) :
     `fx::Reverb` reçoit un réglage de durée hors de `prepare` (les
     gains des 8 lignes sont recalculés, sans réallocation). `miss-track`
     garde 3 s ; sa référence `miss-track-fxref` doit rester identique.
   - **Les échos du delay passent dans la réverbe, comme dans
     `miss-track`** (choix de l'utilisateur) : le retour du delay est
     envoyé à la réverbe avec la partie, au niveau de l'envoi `REV`.
5. **Limiteur toujours en circuit** (choix de l'utilisateur, contre la
   proposition « seulement si une case l'est ») : un seul, en sortie,
   après la somme de la partie et des retours du bus. Sous le plein
   niveau son gain vaut 1 et la sortie ne change pas d'un bit ; un patch
   qui dépassait le plein niveau sort maintenant aplati. Critère de la
   7.B revu en conséquence (table ci-dessous).
6. **Cadence** (sans objection) : effets à 48 kHz après la décimation,
   quel que soit le suréchantillonnage, coefficients refaits tous les
   16 échantillons (cadence de `LoopFx`, pas le bloc de 64 du synthé).
7. **Modulation des effets voulue** (choix de l'utilisateur, contre la
   proposition « pas de destination de modulation »), par les deux
   moyens, en 7.E :
   - **Routes vers `fxN.value`.** Une des 32 routes peut viser la
     valeur d'une case. Macros, molette, molette de hauteur et pression
     de canal sont lues telles quelles ; LFO, enveloppes, vélocité,
     pression de note et suivi de clavier sont lus sur la dernière note
     jouée. Un LFO libre peut donc sauter de phase d'une note à l'autre.
   - **Case `LFO`** de `miss-track` : elle module la case placée juste
     avant elle, calée sur la clock, indépendante des notes ; `LFO2`
     règle sa période. Son calcul vit dans le moteur de `miss-track`
     (`param::lfoShape`, `Engine`) : à déplacer dans `libs/fx/` sans
     changer le son de `miss-track`.
   Changer `fxN.type` remet l'effet à zéro ; ce n'est pas un geste de
   jeu, ni une destination.
8. **Clock** (7.D, « fais au mieux ») : `host/Player` compte les tics
   depuis le Start (0xFA) et donne la position au moteur à chaque bloc.
   Sans clock, la position court à 120 BPM depuis le lancement. Le
   balayage de `FLNG` part du Start (dans `miss-track` : du départ de la
   butée A).
9. **Famille enfichable** (confirmé) : les effets sont la cinquième
   famille de la 6.F (`engine/blocks/Effects.cpp`, table tenue à la
   main, `OFF` puis les 19 noms). Le texte d'une valeur à crans (`3/16`,
   `F2`) attend la slice 8, qui en a besoin à l'écran.

Restent à préciser en codant, à lister dans « Posé en codant » de
chaque sous-slice : forme du LFO de la case (`miss-track` en a quatre,
choisies au menu), règle quand la dernière note est finie (proposition :
la dernière valeur lue est tenue), plage et pas de `bus.reverb.time`.

**`libs/fx/` (7.A), proposition :**

- Dossier `libs/fx/`, espace de noms `fx`, cible CMake `oalam-fx`. Une
  classe par effet : `Svf`, `Lofi`, `DjFilter` (`FILT`), `Kill`, `Gate`,
  `Duck`, `Drop`, `Comb`, `Noise`, `Flanger`, `Chorus`, `Delay` (avec
  `RISE` et le gel), `Reverb`, `Limiter`. `GrainCloud` reste dans
  `miss-track`.
- Même forme pour toutes : `prepare (sampleRate)` alloue, des réglages
  en valeurs jouées (0 à 1, Hz, tics), `process (left, right)` par
  échantillon. Pas de fonction virtuelle dans la boucle (leçon de la
  6.F.3), pas d'allocation hors de `prepare`, aucune dépendance hors de
  la bibliothèque standard : la question 25 (Daisy) reste ouverte mais
  rien ne s'y oppose ; pas de compilation pour la Daisy dans cette
  slice.
- Les constantes d'un effet (crans de `GATE2`, plage de `COMB2`,
  retards de `FLNG`, vitesses de `CHOR`) partent avec lui dans
  `libs/fx/` ; `misstrack::param` garde la liste des paramètres, les
  gabarits, les neutres et le texte des valeurs, et les cite.
- `LoopFx` reste dans `miss-track`, avec la même interface publique : il
  assemble les classes de `libs/fx/`, garde le lissage des valeurs,
  l'ordre des inserts et la règle du limiteur. `Engine` et les tests ne
  changent pas.
- **Critère de fin** : les tests de `miss-track` passent sans être
  modifiés, et une référence de rendus prise avant le découpage reste
  identique à l'octet. Cette référence est un petit outil à écrire
  (`miss-track-fxref` : un signal calculé passé dans `LoopFx`, chaque
  paramètre seul à trois valeurs, le gabarit d'origine, clock lancée ;
  somme md5 par cas). Piège connu : une somme `x += a * b` déplacée
  d'un fichier à l'autre peut changer un dernier bit (6.F.3).
- Versions : `libs/` v0.2.0, `miss-track` v0.45.0. `miss-track-pi` n'est
  pas reconstruit sur le Pi.

**7.A faite le 2026-12-24** (`libs/` v0.2.0, `miss-track` v0.45.0),
comme cadrée :

- `libs/fx/` : 14 classes en 11 paires de fichiers (`Kill` avec
  `DjFilter`, `Drop` avec `Gate`, `Limiter` avec `Reverb`), cible
  `oalam-fx`. Les crans et plages vivent dans l'en-tête de leur effet
  (`fx::gate::ticks`, `fx::comb::notes`, `fx::noise::Type`...) ;
  `misstrack::param` y renvoie sous ses anciens noms.
- `LoopFx.cpp` passe de 839 à 170 lignes, interface publique inchangée.
- **Critère tenu** : les 273 tests de `miss-track` passent sans
  retouche ; les 106 empreintes de `miss-track-fxref`
  (`miss-track/tools/FxRef.cpp`) sont identiques avant et après. Pas
  d'écart d'un dernier bit à corriger.
- Forme des classes : `prepare`, `update (valeurs jouées)` à la cadence
  de l'appelant, `process` par échantillon. Le lissage des valeurs reste
  à l'appelant : la 7.B l'écrit pour `miss-tables`.
- `Reverb::prepare (sampleRate, seconds)` : la durée est fixée à la
  préparation (elle alloue). `bus.reverb.time` ne pourra donc pas glisser
  en jeu sans retouche de la classe : à voir en 7.C.
- Non fait : `miss-track-pi` non reconstruit sur le Pi, app Mac
  construite mais non écoutée (le critère est l'identité des rendus).

**7.B faite le 2026-12-24** (`miss-tables` v0.29.0, 178 tests verts,
écoutée le même jour) :

- `engine/Effects` (`PartFx`) : 8 cases, lissage des valeurs sur 15 ms,
  ordre des inserts par les cases, `GAIN` après les inserts.
  `engine/blocks/Effects.cpp` : table de la famille (10 valeurs après
  `OFF` : `FILT`, `KILL`, `LOFI`, `COMB`, `COMB2`, `CHOR`, `CHOR2`,
  `NOISE`, `NOISE2`, `GAIN` ; les suivantes s'ajoutent en fin de table
  dans les sous-slices 7.C à 7.E).
- Limiteur dans `Synth`, après la marge de sortie et les effets.
- **Critère tenu** : les 228 rendus de référence (57 patchs en x1, x2,
  x4 et `--acid`) sont identiques à l'octet ; aucun ne dépassait le
  plein niveau, donc aucun ne change.
- **Banc** (Mac, 16 voix, `STACK FB`) : un gabarit plein ajoute 20,7 µs
  en x1, 20,9 µs en x2, 25,4 µs en x4, soit 1,6 % du bloc.
  **Chiffres faux, corrigés en 7.F.2** : le cas du banc ajoutait une
  source Plaits ; un gabarit plein coûte 4,6 µs en x1.
- **Constat sur le limiteur** : 16 voix tenues au niveau par défaut
  dépassent le plein niveau. Le limiteur les baisse d'environ 15 dB
  (mesuré dans le test « réservoir plein » : 0,45 par note avant,
  0,08 après) et ne remonte que de 1 dB en 1,1 s. Le test a été ramené
  au dixième du niveau. À juger à l'écoute : temps de retour de
  `miss-track` (10 s pour toute la course) gardé tel quel.
- **Posé en codant la 7.B**, à confirmer :
  - `fx.flng.feedback` n'est pas déclaré : il viendra avec `FLNG` (7.D) ;
  - `fx.noise.res` est un Q de 0,5 à 16, défaut 4 (`miss-track` n'a
    que deux crans, 4 et 0,707) ; `fx.noise.level` vaut 0,25 par défaut
    (1 d'abord, ramené après l'écoute : le souffle s'ajoute après la
    marge de sortie de 0,25, il sortait 12 dB plus fort par rapport au
    son que dans `miss-track`) ;
  - libellés de la valeur : `LP / HP`, `LOW CUT`, `AMOUNT`, `NOTE`,
    `RATE`, `SWEEP`, `TYPE`, `GAIN` ;
  - un paramètre absent des cases vaut son neutre de `miss-track`
    (`COMB2` fa 2, `CHOR2` 0,6 Hz, `NOISE2` `UP`) ;
  - changer `fxN.type` fait glisser l'ancien effet vers son neutre en
    15 ms plutôt que de le couper net ;
  - recharger un patch remet les effets et le limiteur à zéro ;
  - `fxN.value` est déclaré continu : une route qui le vise est
    acceptée par le lecteur de patch mais reste sans effet avant la 7.E ;
  - note du manuel rangée en `manual/18b-effets.md`, entre « Ampli » et
    « Modulation », sans renommer les notes voisines.
- **Écoute du 2026-12-24** (rendus par paires) : `fx-lofi`,
  `fx-filtre` (résonance 0,8 sans sifflement), `fx-chorus` et
  `fx-peigne` validés. `fx-souffle` trop fort et devant : défaut de
  `fx.noise.level` ramené à 0,25, patch à 0,07 (variante v3 retenue).
  `fx-broyeur` un peu aigre (repliement : à `LOFI` 0,8 la cadence tombe
  à 10,8 kHz, le filtre de l'effet coupe à 7 kHz) : `FILT` -0,35 ajouté
  après le `LOFI` dans le patch (variante v2 retenue) ; `fx::Lofi`,
  partagé avec `miss-track`, n'est pas retouché.
- Patchs `fx-lofi`, `fx-broyeur`, `fx-filtre`, `fx-chorus`,
  `fx-peigne`, `fx-souffle` ; rendus par paires avec et sans effet
  dans `~/Desktop/miss-tables-slice7/` (`7B-*.wav`, `7B-*-sans.wav`).

**7.C faite le 2026-12-24** (`miss-tables` v0.30.0, `libs/` v0.3.0,
191 tests verts, écoutée et validée par l'utilisateur le même jour) :

- `engine/Bus` (`FxBus`) : un `fx::Delay` et un `fx::Reverb`, placés
  dans `Synth` entre `PartFx` et le limiteur. `PartFx` rend la valeur
  lissée des cases `DLY` et `REV` par échantillon. Table de la famille :
  `DLY` et `REV` en fin (12 valeurs après `OFF`).
- `fx::Reverb::setSeconds` dans `libs/fx/` : `prepare` passe par lui.
  Les 106 empreintes de `miss-track-fxref` et les tests de `miss-track`
  sont inchangés.
- Réglages du bus hors de la table des paramètres du patch
  (`busTable()`, `Synth::setBus`), lus dans l'objet `"bus"` du patch.
- **Critère tenu** : dans `miss-tables-render --tail 6`, la queue sonne
  après la dernière note. `fx-reverbe` (notes relâchées à 5 s) : -47 dB
  de 5,5 à 6,5 s, -66 dB de 7 à 8 s, contre le silence sans le bus.
  `fx-delay` (dernier son à 3,1 s) : -44 dB de 3,5 à 4 s, -56 dB de 4 à
  4,5 s. Les 252 rendus de référence (63 patchs en x1, x2, x4 et
  `--acid`) sont identiques à l'octet : bus éteint, rien ne change.
- **Banc** (Mac, 16 voix, 2 s par situation) : `FX + bus` (6 inserts,
  `DLY`, `REV`, `delay.rise` 7, `lowcut` 200) coûte 50,9 - 27,0 =
  23,9 µs de plus que `STACK FB` en x1, 27,4 µs en x2, 33,6 µs en x4.
  **Deux gabarits pleins et le bus ne sont pas mesurables** : la seconde
  partie n'existe pas. Estimation par somme d'un gabarit plein et de
  `FX + bus` : (50,0 - 27,0) + 23,9 = 46,9 µs en x1 (3,5 % du bloc),
  (136,7 - 108,2) + 33,6 = 62,1 µs en x4 (4,7 %). À refaire quand les
  deux parties existent. **Chiffres faux, corrigés en 7.F.2** (même
  erreur du banc) : `FX + bus` coûte 5,8 µs en x1, deux gabarits et le
  bus 10,4 µs estimés.
- **Posé en codant la 7.C**, à confirmer :
  - dans l'objet `"bus"`, les noms s'écrivent sans préfixe
    (`"delay.time"`, `"lowcut"`, `"reverb.time"`) ;
  - un patch sans objet `"bus"` laisse les réglages du bus tels quels ;
    un objet `"bus"` partiel remet les réglages non cités à leur
    défaut ; charger un patch vide toujours les queues ;
  - plages : `bus.delay.feedback` 0 à 0,95, `bus.lowcut` 0 à 1 000 Hz
    continu (`miss-track` : 4 crans), `bus.reverb.time` 0,3 à 12 s
    continu, sans pas ;
  - la durée de la réverbe rejoint son réglage en 50 ms quand la queue
    sonne (le gain d'une ligne agit d'un coup sur le niveau de la
    queue), d'un coup quand elle est éteinte ;
  - le retour du bus sort à plein niveau, sans réglage de retour ;
  - le bus s'éteint (lignes vidées, calcul arrêté) quand l'envoi est à
    0 et que la crête récente passe sous -100 dBFS, comme la réverbe de
    `miss-track` ; le delay de `miss-track`, lui, tourne toujours ;
  - sous 60 BPM le temps `1/4` est borné par la ligne d'une seconde de
    `fx::Delay` (non retouchée) ;
  - le gel du delay (`FRZ`) n'est pas branché ;
  - `--tail` dans l'outil de rendu ; aucune option de tempo (160 BPM) ;
  - note du manuel rangée en `manual/18c-bus.md` ;
  - **avec deux parties**, le niveau auquel les échos entrent dans la
    réverbe n'est pas défini (aujourd'hui l'envoi `REV` de la partie) :
    à trancher avec la slice des deux parties.
- Patchs `fx-delay`, `fx-reverbe`, `fx-echo-montant` ; rendus par
  paires dans `~/Desktop/miss-tables-slice7/` (`7C-*.wav`,
  `7C-*-sans.wav`).

**7.D faite le 2026-12-24** (`miss-tables` v0.34.0, `libs/` inchangée,
206 tests verts dont 9 nouveaux, rendus faits, **écoutée et validée par
l'utilisateur le même jour, pas encore essayée sur une vraie clock
MIDI**). La version est 0.34.0 :
les 0.31.0 à 0.33.0 ont été prises par la 7.F.2 et la slice 8.

- Table de la famille : `GATE`, `GATE2`, `DROP`, `FLNG`, `FLNG2` en fin
  (rangs 15 à 19 de `fxN.type`, 19 valeurs après `OFF` ; la case `LFO`
  de la 7.E viendra après). `PartFx` tient un `fx::Gate`, un `fx::Drop`
  et un `fx::Flanger`, non retouchés. Réglage `fx.flng.feedback` (0 à
  0,9, défaut 0,6) en fin de table des paramètres.
- **Position dans le moteur** : `Synth::setPosition (tics)`. La position
  avance seule à chaque bloc, au tempo du moteur (120 BPM sans clock) :
  tempo x 24 / 60 / 48 000 tics par échantillon, soit 1 tic tous les
  750 échantillons à 160 BPM. `PartFx::process` la reçoit avec son
  avancée par échantillon.
- **Position dans `host/Player`** : `fromMidi` rend un événement `start`
  pour 0xFA. Au Start la position revient à 0 et le top suivant porte
  le rang 0 ; chaque top recale la position du moteur sur son rang, à
  sa place dans le bloc.
- **Critère** : tenu par un test plutôt que par l'outil de rendu.
  `PlayerTest` joue une note tenue sous `GATE` à fond en `1/4`, envoie
  un Start et 8 noires de tops à 160 BPM après 0,3 s de course libre,
  et mesure sur chaque noire le premier quart (ouvert) et le reste
  (fermé à moins de 1 % du niveau ouvert). `EffectsTest` vérifie que
  `DROP` coupe des doubles croches entières, les mêmes d'une mesure à
  l'autre. Les rendus `7D-*.wav` sont calés eux aussi (mesuré sur
  l'accord tenu : niveau intact sur le premier quart de chaque double
  croche, nul ensuite pour `fx-porte` ; doubles croches entières ou
  nulles pour `fx-trous`), mais par la position qui court seule à
  160 BPM, sans top simulé.
- **Rendus de référence** : les 276 rendus (69 patchs en x1, x2, x4 et
  `--acid`) sont identiques à l'octet avant et après.
- **Banc** (Mac, 16 voix, 2 s par situation) : `FX clock` (`GATE`,
  `GATE2`, `DROP`, `FLNG`, `FLNG2`) coûte 30,5 - 27,8 = 2,7 µs de plus
  que `STACK FB` en x1, 59,4 - 56,3 = 3,1 µs en x2, 117,0 - 110,8 =
  6,2 µs en x4.
- **Posé en codant la 7.D**, à confirmer :
  - neutres des seconds repris de `miss-track` : `GATE2` `3/16`,
    `FLNG2` 4 mesures ;
  - libellés de la valeur : `DEPTH`, `DIVISION`, `HOLES`, `AMOUNT`,
    `SWEEP` ;
  - le motif de `DROP` est fixe : le même à chaque lancement et après
    chaque chargement de patch. `miss-track` en tire un nouveau quand on
    retouche `DROP` ; ici rien ne le retire ;
  - clock prise en route, sans Start : le compte des tops part du tic
    entier le plus proche de la position du moteur (pas de saut), le
    début de mesure est donc arbitraire jusqu'au prochain Start ;
  - Stop (0xFC) et Continue (0xFB) sont ignorés ; quand la clock
    s'arrête, la position continue seule, à 120 BPM après 2 s ;
  - la position est celle du moteur : charger un patch ne la remet pas
    à 0 ;
  - le premier top après un Start n'a pas encore de tempo mesuré : la
    position court au tempo précédent pendant un tic, puis est recalée ;
  - l'outil de rendu n'a pas d'option de clock : sa position part de 0
    avec la phrase, à 160 BPM. Le passer par `host/Player` découperait
    les blocs autrement et changerait les rendus de référence ;
  - le temps du delay du bus (7.C) reste calé sur le tempo, pas sur la
    position.
- Patchs `fx-porte`, `fx-trous`, `fx-flanger` ; rendus par paires dans
  `~/Desktop/miss-tables-slice7/` (`7D-*.wav`, `7D-*-sans.wav`).

**7.E codée le 2026-12-24** (`miss-tables` v0.38.0, `libs/` v0.9.0,
`miss-track` v0.45.5, 243 tests verts dont 7 nouveaux, rendus faits,
**écoutée et validée par l'utilisateur le même jour**). La version est 0.38.0 et non 0.32.0 : les
versions suivantes ont été prises par les 7.F.2, 7.D et la slice 8.

- **`libs/fx/Lfo.h`** (en-tête seul, `fx::lfo`) : périodes, formes et
  `shape` venus de `miss-track/engine/Params.h`, qui garde ses noms
  (`param::lfoShape`...) et y renvoie. `miss-track` : 274 tests verts
  sans retouche. `miss-track-fxref` n'a pas été rejoué : il rend
  `LoopFx`, que la retouche ne touche pas (le LFO vit dans `Engine`).
- **Case `LFO`** : `LFO` et `LFO2` en fin de table (rangs 20 et 21 de
  `fxN.type`, 21 valeurs après `OFF`). `PartFx` ajoute à la cible de la
  case d'avant `profondeur x 0,5 x course x forme`, tous les
  16 échantillons, à la position de la clock, avant le lissage de 15 ms
  (ordre de `miss-track`).
- **Routes** : `Synth::modulateFx`, à chaque bloc, donne à `PartFx` ce
  que les routes ajoutent à chaque case. `Voice::sources()` rend les
  sources de la voix au dernier bloc.
- **Critère tenu** : `7E-fx-lfo.wav` (`FILT` promené par un `LFO` en
  triangle, une période par mesure) et `7E-fx-route.wav` (macro 1 vers
  `LOFI`, enveloppe 1 vers `FILT`). Mesuré sur une première version de
  `fx-lfo` (`FILT` -0,1, `LFO` 0,45) : l'écart au rendu sans LFO suit la
  mesure, 0,070 / 0,060 / 0,009 / 0,012 efficace par quart de mesure,
  les mêmes à la mesure suivante. Les 288 rendus de référence (72 patchs
  en x1, x2, x4 et `--acid`) sont identiques à l'octet avant et après.
- **Banc** : non refait, la 7.E n'en demandait pas. La case `LFO` coûte
  un calcul de forme tous les 16 échantillons, les routes une passe sur
  les 32 routes par bloc quand l'une vise une case.
- **Posé en codant la 7.E**, à confirmer :
  - forme du LFO : réglage hors case `fx.lfo.wave` (`TRI` par défaut,
    `SAW`, `SQR`, `RND`), à crans, hors des scènes ;
  - libellés de la valeur : `DEPTH`, `PERIOD` ; neutre de `LFO2` repris
    de `miss-track` (1 mesure) ;
  - la case `LFO` est sans cible en case 1, après une case libre, après
    `LFO2`, et après une case en double (ignorée) ; elle peut viser un
    second, qui saute alors de cran en cran ;
  - l'origine du LFO est le Start de la clock (dans `miss-track` : le
    départ de la butée A) ; sans tempo il est hors circuit, ce qui
    n'arrive pas dans le moteur (120 BPM sans clock) ;
  - dernière note jouée = la dernière voix déclenchée, même si une note
    plus ancienne sonne encore ; quand elle est finie, ses valeurs sont
    tenues (proposition du cadrage) ; charger un patch les remet à 0 ;
  - la pression de canal passe par la source `pressure` de la dernière
    note : il n'y a pas de source de canal à part ;
  - une route vise la case, pas l'effet ; les routes s'ajoutent avant
    la case `LFO`, qui peut elle-même être la destination d'une route
    (sa profondeur) ;
  - une route rapide (LFO en bande audio) vers une case est lue une
    fois par bloc de 64 échantillons, puis lissée sur 15 ms ;
  - pas de vignette propre à `LFO` et `LFO2` sur les écrans : la valeur
    en barre, comme les autres effets sans dessin (à reprendre dans la
    slice 8) ;
  - note du manuel : section « Moduler un effet » de
    `manual/18b-effets.md`.
- Patchs `fx-lfo`, `fx-route` ; rendus par paires dans
  `~/Desktop/miss-tables-slice7/` (`7E-*.wav`, `7E-*-sans.wav`).

**Découpage :**

| Sous-slice | Contenu | Version | Critère |
|---|---|---|---|
| 7.A | `libs/fx/` tiré de `LoopFx`, sans son nouveau | `libs/` 0.2.0, `miss-track` 0.45.0 | tests verts sans retouche, référence identique à l'octet ; faite le 2026-12-24 |
| 7.B | Inserts d'une partie sans clock : `FILT`, `KILL`, `LOFI`, `COMB`, `CHOR`, `NOISE`, `GAIN`, leurs seconds, limiteur toujours en circuit ; `fxN.type`, `fxN.value`, réglages hors case, lissage des valeurs | `miss-tables` 0.29.0 | rendus des patchs existants identiques à l'octet quand ils restent sous le plein niveau, liste de ceux qui changent (limiteur) ; banc avec un gabarit plein ; faite le 2026-12-24 |
| 7.C | Bus : delay et réverbe, envois `DLY` et `REV`, échos envoyés à la réverbe, réglages `bus.*` (objet `"bus"` du patch), durée de la réverbe qui glisse en jeu (`libs/` 0.3.0), temps du delay sur le tempo mesuré | 0.30.0 | la queue du bus sonne après la dernière note dans l'outil de rendu ; banc avec deux gabarits pleins et le bus (mesure arbitrée le 2026-12-23) ; faite le 2026-12-24 (banc : un gabarit et le bus mesurés, deux gabarits estimés) |
| 7.D | Position de la clock dans `host/Player` ; `GATE`, `DROP`, `FLNG` et leurs seconds | 0.34.0 (0.31.0 au cadrage) | porte et trous calés sur le temps dans un rendu à clock simulée ; faite le 2026-12-24, écoutée ; reste l'essai sur une vraie clock MIDI |
| 7.E | Modulation des effets : routes vers `fxN.value` (sources de voix lues sur la dernière note), case `LFO` et `LFO2` tirée du moteur de `miss-track` | 0.38.0 (0.32.0 au cadrage) | un rendu où une macro et un LFO de case déplacent un effet ; référence `miss-track-fxref` et tests de `miss-track` inchangés ; faite le 2026-12-24, écoutée |

Chaque sous-slice livre ses patchs d'essai, ses rendus par paires avec
et sans effet, et sa part du manuel : une note « Effets » et une note
« Bus » avec leur fiche « Réglages », une ligne dans « État
d'avancement ». Leur rang dans `manual/` est à poser (les rangs 10 à 19
sont pris).

**Tranché par l'utilisateur le 2026-12-24 :**

- **Case `LFO` de `miss-track`** : d'abord écartée de la slice 7, puis
  reprise le même jour quand l'utilisateur a demandé la modulation des
  effets (point 7 ci-dessus, sous-slice 7.E).
- **Réglages du bus avant qu'un projet existe** : réglages `bus.*` du
  moteur, lus dans un objet `"bus"` facultatif du patch par l'outil de
  rendu et l'app. Ils passent dans le projet quand il existe (arbitrage
  du 2026-12-23 inchangé).

#### Slice 7.F : saturation à types (cadrée le 2026-12-24)

Exemple visé, dans un patch : une basse repliée en sinus, dont on
retire l'aigu après coup, mêlée à moitié au son direct.

```json
"fx1.type": "DIST",  "fx1.value": 0.6,
"fx2.type": "DIST2", "fx2.value": 0.54,
"fx.dist.filter": "POST", "fx.dist.freq": 3000, "fx.dist.mix": 0.5
```

`DIST2` à 0,54 : cran 6 sur 12 (`SIN FOLD`), (6 + 0,5) / 12 = 0,54.

Demande de l'utilisateur du 2026-12-24 : une saturation « dans le même
registre que celle de Serum 2 ». Aujourd'hui une partie n'a que `LOFI`
(tangente hyperbolique, puis écrêtage, bits et cadence réduits) et le
`drive` des filtres, qui est par voix. Le module de distorsion de
Serum propose une liste de formes, un drive, un mélange et un filtre
placé avant ou après ; Serum 2 y ajoute un mode overdrive et un biais
continu (notes de version de Xfer). La liste exacte des modes de
Serum 2 n'a pas été vérifiée dans son manuel : la liste ci-dessous
est la nôtre, écrite d'après le Serum d'origine.

**Arbitré par l'utilisateur le 2026-12-24 :**

1. **12 types**, proches de ceux de Serum, un cran de `DIST2` par
   type.
2. **Suréchantillonnage x4 dans l'effet, toujours** : la distorsion
   tourne à 192 kHz quel que soit le suréchantillonnage des voix.
3. **`DIST` = drive** (0 : hors circuit), niveau de sortie compensé ;
   le mélange traité / direct est un réglage hors case, `fx.dist.mix`,
   à 1 par défaut.
4. **Filtre avant ou après la distorsion et biais continu** dans la
   slice, en réglages hors case.

**Les 12 types** (rang = cran de `DIST2`, de 0 à 11). `d` est le
signal après le gain de drive. Les formes sont des propositions de
départ, à régler à l'écoute.

| Rang | Nom | Forme proposée | Caractère |
|---|---|---|---|
| 0 | `TUBE` | tangente hyperbolique, alternance négative moins poussée | chaud, harmoniques pairs |
| 1 | `SOFT` | tangente hyperbolique symétrique | écrêtage doux |
| 2 | `HARD` | borne à -1 / +1 | écrêtage dur |
| 3 | `DIODE` | exponentielle d'une diode sur l'alternance positive, négative presque linéaire | mordant, très asymétrique |
| 4 | `OVDR` | coupe-bas vers 700 Hz avant un écrêtage doux, passe-bas après : le grave reste propre | pédale d'overdrive |
| 5 | `LIN FOLD` | repli en triangle : ce qui dépasse 1 est renvoyé vers 0 | repli net, aigu riche |
| 6 | `SIN FOLD` | sinus de (pi / 2 x d) | repli rond |
| 7 | `ASYM` | écrêtage doux en haut, dur en bas | asymétrique |
| 8 | `RECT` | fondu vers la valeur absolue quand le drive monte | octave au-dessus |
| 9 | `ZERO SQ` | fondu vers un carré calé sur les passages à zéro, au niveau suivi du signal | carré creux |
| 10 | `SIN SHP` | d + sinus de (2 pi x d), niveau borné | harmoniques qui tournent avec le drive |
| 11 | `STOMP` | gain fort, écrêtage dur asymétrique, médium creusé | fuzz |

**Réglages :**

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `fxN.type` = `DIST` | drive : gain d'entrée de 0 à +36 dB, en parts égales de dB | 0 à 1 | 0 (hors circuit) |
| `fxN.type` = `DIST2` | type, 12 crans | 0 à 1 | `TUBE` |
| `fx.dist.mix` | part du son traité (0 : direct seul) | 0 à 1 | 1 |
| `fx.dist.filter` | place du filtre | `OFF`, `PRE`, `POST` | `OFF` |
| `fx.dist.freq` | coupure du filtre, en Hz | 20 à 20 000 | 2 000 |
| `fx.dist.res` | résonance du filtre | 0 à 1 | 0.2 |
| `fx.dist.shape` | forme du filtre : passe-bas, passe-bande, passe-haut | `LP`, `BP`, `HP` | `LP` |
| `fx.dist.bias` | continu ajouté avant la forme (asymétrie), retiré en sortie par un coupe-bas à 10 Hz | -1 à 1 | 0 |

`DIST` et `DIST2` s'ajoutent en fin de table des effets : 21 valeurs
de `fxN.type` après `OFF` une fois les 7.D et 7.E faites. `DIST` est
un insert : sa place dans les cases compte, il se combine avec `LOFI`,
`FILT` et les autres.

**Propositions de détail, confirmées par l'utilisateur le 2026-12-24**
(avec une réserve : si le x4 retarde trop, passer au x2 ; la mesure de
la 7.F.1 montre que le x2 ne gagnerait que 6 échantillons) :

1. **Classe `fx::Dist` dans `libs/fx/`**, de la forme des autres
   (`prepare`, `update`, `process` par échantillon), sans toucher
   `fx::Lofi`. `miss-track` ne reçoit pas l'effet dans cette slice :
   ses tests et `miss-track-fxref` restent identiques.
2. **Suréchantillonnage** : deux étages demi-bande à phase linéaire
   en montée et en descente, écrits dans `libs/fx/` (`libs/` ne peut
   pas dépendre du `Decimator` de `miss-tables`). Conséquence : l'effet
   retarde le son de quelques dizaines d'échantillons (moins d'une
   milliseconde). Le son direct du mélange est retardé d'autant, pour
   que `fx.dist.mix` ne creuse pas de peigne. La partie entière est en
   retard d'autant quand `DIST` est en circuit.
3. **Compensation de niveau** : par type, une courbe de gain de sortie
   en fonction du drive, mesurée sur un signal de référence (comme
   `LOFI`), pour tenir le niveau à 2 dB près sur la course.
4. **Le filtre** est un état variable 12 dB (`fx::Svf`), à 48 kHz, hors
   de la partie suréchantillonnée. `fx.dist.freq` est en Hz, modulé en
   octaves.
5. **Un changement de type saute** d'un cran à l'autre sans fondu,
   comme les autres seconds à crans.
6. **Découpage** en deux sous-slices (table ci-dessous).
7. **Critères mesurés** : repliement (un sinus de 5 kHz à plein niveau
   dans `LIN FOLD`, drive à fond : aucune raie hors des harmoniques
   au-dessus de -60 dB sous la fondamentale), niveau tenu à 2 dB près,
   coût au banc.

| Sous-slice | Contenu | Version | Critère |
|---|---|---|---|
| 7.F.1 | `fx::Dist` dans `libs/fx/` : 12 types, x4, biais, mélange, compensation ; tests de forme | `libs/` mineure suivante | repliement et niveau mesurés par les tests ; `miss-track` et `miss-track-fxref` inchangés |
| 7.F.2 | Insert `DIST` / `DIST2` dans une partie, filtre `PRE` / `POST`, réglages `fx.dist.*`, patchs d'essai, rendus par paires, manuel | `miss-tables` mineure suivante (0.33.0 si les 7.D et 7.E sont faites) | rendus de référence identiques à l'octet, banc avec `DIST` en circuit, écoute des 12 types |

**7.F.1 faite le 2026-12-24** (`libs/` v0.4.0, 42 tests verts dont 8
pour `Dist`, jamais écoutée : aucun insert ne la branche encore) :

- `libs/fx/Dist` : `fx::Dist` (12 types, drive, biais, mélange,
  compensation) et `fx::HalfBand` (passe-bas demi-bande à phase
  linéaire, fenêtre de Kaiser, 80 dB). Deux étages : 59 coefficients
  entre 48 et 96 kHz, 23 entre 96 et 192 kHz.
- **Retard mesuré : 35 échantillons, 0,73 ms** (29 pour le premier
  étage, 6 pour le second), entier, vérifié par un test. Le x2 seul
  retarderait de 29 échantillons (0,60 ms) : passer au x2 ne gagnerait
  que 6 échantillons, le retard vient du premier étage. Le x4 est
  gardé.
- **Coût** : 6,1 µs par bloc de 64 sur le Mac (0,5 % du bloc), mesuré
  hors du synthé sur `SIN FOLD`.
- **Niveau** : un sinus de 1 kHz au niveau de référence (0,25) sort à
  moins de 0,1 dB de son niveau d'entrée sur toute la course pour 9
  types ; `OVDR` de -1,1 à -0,4 dB, `STOMP` de -1,9 à -1,5 dB, `ZERO SQ`
  -0,1 dB. Dans le grave (110 Hz) : `OVDR` jusqu'à -4,6 dB, `STOMP`
  +2,0 dB. Test : 2,5 dB près à 1 kHz.
- **Critère de repliement non tenu tel qu'écrit.** Sinus de 5 kHz,
  énergie sous 20 kHz hors des harmoniques, par rapport à la
  fondamentale, x4 contre la même forme sans suréchantillonnage :

  | Type | Niveau | Drive 0,5 | Drive 0,75 | Drive 1 | Sans x4, drive 1 |
  |---|---|---|---|---|---|
  | `LIN FOLD` | 0,25 | -139 dB | -40 dB | -29 dB | -2 dB |
  | `LIN FOLD` | 1 | -28 dB | -13 dB | -12 dB | +7 dB |
  | `SIN FOLD` | 0,25 | -141 dB | -113 dB | -79 dB | -3 dB |
  | `SIN FOLD` | 1 | -79 dB | -68 dB | -53 dB | +8 dB |
  | `HARD` | 0,25 | -55 dB | -49 dB | -35 dB | -14 dB |
  | `HARD` | 1 | -39 dB | -31 dB | -27 dB | -14 dB |
  | `SOFT` | 0,25 | -117 dB | -89 dB | -40 dB | -15 dB |
  | `SOFT` | 1 | -66 dB | -34 dB | -27 dB | -14 dB |

  Le x4 gagne de 13 à 80 dB, mais le cas du critère (`LIN FOLD`,
  5 kHz à plein niveau, drive à fond) sort à -12 dB, loin des -60 dB
  visés : une forme à angles vifs (repli en triangle, écrêtage dur)
  produit des harmoniques qui ne décroissent qu'en 1 / n ou 1 / n², et
  aucun suréchantillonnage raisonnable ne les contient. Après la marge
  de sortie la partie entre vers 0,25, et un son réel a sa fondamentale
  bien sous 5 kHz : le repliement entendu sera plus bas que ces
  chiffres. **À arbitrer** : accepter ces chiffres, ou ajouter aux types
  à angles (`LIN FOLD`, `HARD`, `ASYM`, `STOMP`) un calcul par primitive
  (antidérivée, « ADAA »), qui gagne en général 20 à 30 dB de plus pour
  un demi-échantillon de retard à 192 kHz.
  **Tranché par l'utilisateur le 2026-12-24** : on garde ces chiffres
  pour l'instant et on juge à l'écoute en 7.F.2 ; le calcul par
  primitive ne s'ajoute que si l'écoute le demande.
- **Posé en codant la 7.F.1**, à confirmer :
  - drive maximum par type : +36 dB, +24 dB pour `LIN FOLD` et
    `SIN FOLD` (au-delà, du bruit), +12 dB pour `RECT` (poussé plus
    fort, le signal redressé devient un continu, que la sortie retire) ;
  - `RECT`, `ZERO SQ` et `SIN SHP` lisent aussi le drive comme une
    quantité (part redressée, part carrée, nombre de tours) ;
  - `SIN SHP` : sinus de (pi / 2 x (1 + 2 x drive) x tanh(d)), au lieu
    de « d + sinus de (2 pi d) » du cadrage (qui s'annulait à fond) ;
  - `TUBE` : alternance négative à 70 % du gain ; `DIODE` : négative à
    30 % du niveau ; `STOMP` : gain x 4, écrêtage à -0,6 / +1, creux de
    moitié à 800 Hz ;
  - `OVDR` : le grave (sous 700 Hz) reçoit la moitié des dB du drive
    au lieu d'aucun, sinon la compensation le faisait tomber de 10 dB ;
  - compensation calculée à chaque réglage sur un sinus de référence à
    0,25 (64 points), au lieu d'une courbe mesurée par type ; un son
    plus faible que la référence sort plus fort (+3 à +5 dB à 0,06 pour
    la plupart, +16 dB pour `SIN SHP`), un son plus fort sort plus bas ;
  - entrée et sortie du circuit par un fondu de 5 ms entre le son direct
    et le son retardé (drive à 0 : hors circuit, sans retard, intact au
    bit près) ;
  - coupe-bas de sortie à 10 Hz toujours en service sur le son traité.

**7.F.2 codée le 2026-12-24** (`miss-tables` v0.31.0, `libs/` v0.4.1,
197 tests verts dont 6 pour `DIST`, rendus faits, **écoutée et validée
par l'utilisateur le même jour**). La version est 0.31.0 et non 0.33.0 : les 7.D et 7.E ne
sont pas faites, `DIST` et `DIST2` prennent donc les rangs 13 et 14 de
`fxN.type` (14 valeurs après `OFF`).

- `PartFx` tient un `fx::Dist` et deux `fx::Svf` (un par canal).
  `DIST` est un insert, `DIST2` son second à 12 crans (neutre :
  `TUBE`). Réglages `fx.dist.mix`, `fx.dist.filter`, `fx.dist.freq`
  (Hz, déclaré en octaves), `fx.dist.res`, `fx.dist.shape`,
  `fx.dist.bias`, en fin de table des paramètres.
- **Critère « rendus identiques » tenu** : les 264 rendus de référence
  (66 patchs en x1, x2, x4 et `--acid`) sont identiques à l'octet avant
  et après. Tests de `libs/` (42) et de `miss-track` (273) verts sans
  retouche ; `miss-track-fxref` n'a pas été relancé (seul un accesseur
  s'ajoute à `fx::Dist`, que `miss-track` ne branche pas).
- **Banc** (Mac, 16 voix, 5 s par situation, `SIN FOLD` à 0,6, filtre
  `POST`) : `FX DIST` coûte 35,6 - 26,8 = 8,8 µs de plus que
  `STACK FB` en x1 (0,7 % du bloc de 1 333 µs), 64,8 - 54,7 = 10,1 µs
  en x2, 122,3 - 108,5 = 13,8 µs en x4. `fx::Dist` seul, hors du
  synthé : de 5,5 à 7,3 µs par bloc selon le type, 13,4 µs pour `SOFT`
  (tangente hyperbolique).
- **Erreur du banc trouvée et corrigée** : les cas 600 (`FX plein`) et
  601 (`FX + bus`) passaient dans la branche « 500 + modèle » et
  recevaient une source Plaits. Les coûts des 7.B et 7.C étaient faux.
  Mesure corrigée, même passe : `FX plein` 31,4 - 26,8 = 4,6 µs en x1,
  61,9 - 54,7 = 7,2 µs en x2, 119,4 - 108,5 = 10,9 µs en x4 ;
  `FX + bus` 32,6 - 26,8 = 5,8 µs en x1, 65,0 - 54,7 = 10,3 µs en x2,
  121,0 - 108,5 = 12,5 µs en x4. Deux gabarits pleins et le bus,
  estimés par somme : 4,6 + 5,8 = 10,4 µs en x1 (0,8 % du bloc),
  10,9 + 12,5 = 23,4 µs en x4 (1,8 %).
- **Niveau sur un son réel** (basse du patch `fx-lofi` sans ses
  effets, `--acid`, drive 0,6, niveau efficace du rendu contre
  -24,5 dBFS sans effet) : la tenue à 2 dB près n'est pas atteinte.
  `TUBE` +3,8 dB, `SOFT` +4,5, `HARD` +5,5, `DIODE` +4,1, `OVDR` -2,5,
  `LIN FOLD` +2,3, `SIN FOLD` +3,5, `ASYM` +5,0, `RECT` +1,3,
  `ZERO SQ` +4,7, `SIN SHP` +11,9, `STOMP` +9,5. Cause connue (7.F.1) :
  la compensation est calculée sur un sinus à 0,25, la basse entre plus
  bas. Crête la plus haute : -5,5 dBFS (`SIN SHP`), le limiteur ne
  travaille pas. **À arbitrer après l'écoute** : laisser, ou revoir la
  compensation de `SIN SHP` et `STOMP` dans `libs/fx/`.
- **Posé en codant la 7.F.2**, à confirmer :
  - le filtre n'est en circuit qu'avec la saturation : drive à 0, le
    son sort intact au bit près, filtre compris ; il suit le fondu de
    5 ms de `fx::Dist` (accesseur `presence()` ajouté à la classe) ;
  - résonance : Q = 0,707 x 4^`fx.dist.res`, comme `FILT` ; le
    passe-bande a un gain de 1 à sa coupure ;
  - `fx.dist.freq`, `fx.dist.res`, `fx.dist.mix` et `fx.dist.bias` sont
    lus tous les 16 échantillons sans lissage (comme `fx.filt.res`) ;
    seul le drive est lissé sur 15 ms ;
  - changer `fx.dist.shape`, ou passer le filtre de `OFF` à `PRE` ou
    `POST`, vide l'état du filtre ; passer de `PRE` à `POST` saute sans
    fondu ;
  - `fx::Dist` n'est réglé que quand drive, type, mélange ou biais
    changent (sa compensation recalcule 64 points de la forme) ;
  - libellés : `DRIVE` et `TYPE` ;
  - le filtre agit sur tout ce qui traverse l'insert, son direct
    compris : avec `fx.dist.mix` à 0 et un filtre en circuit, le son
    direct sort filtré ;
  - test de niveau des 12 types à 8 dB près sur deux sinus (110 Hz et
    5 kHz) : `OVDR` y sort à -6,2 dB.
- Patchs `fx-dist` (l'exemple du cadrage), `fx-dist-fuzz` (`STOMP`,
  passe-haut 150 Hz avant la forme), `fx-dist-biais` (`SOFT`, biais
  0,4). Rendus dans `~/Desktop/miss-tables-slice7/`, en x2 :
  `7F-fx-dist*.wav` par paires avec et sans effet (`--acid`) ;
  `7F-type-00-TUBE.wav` à `7F-type-11-STOMP.wav` et `7F-type-sans.wav`,
  la même basse dans les 12 types à drive 0,6 ; `7F-aigu-*.wav`, un
  accord tenu deux octaves plus haut, drive à fond, dans les quatre
  types à angles (`HARD`, `LIN FOLD`, `ASYM`, `STOMP`), pour juger le
  repliement.
- **Première écoute, 2026-12-24** (`7F-type-*`, basse en dents de scie
  filtrée, drive 0,6) : `RECT`, `ZERO SQ`, `SIN SHP` et `STOMP` ont du
  caractère ; `TUBE`, `SOFT` et `HARD` sont à peine perceptibles ;
  `DIODE` à `ASYM` légers et difficiles à distinguer. Mesures faites
  après coup :
  - la basse entre dans l'insert à 0,22 en crête (0,06 efficace). Les
    replis ne poussent que de 24 x 0,6 = 14,4 dB à drive 0,6, soit
    0,22 x 5,25 = 1,17 en crête : `LIN FOLD` ne replie presque rien
    (sur un sinus à 0,18 : 0,95, rien du tout). **Défaut de
    calibrage**, à arbitrer : donner aux replis les +36 dB des autres
    types, ou décaler toute la course du drive ;
  - `TUBE`, `SOFT`, `HARD`, `ASYM` saturent bien (crête à 2,7 avant
    la forme) mais une dent de scie écrêtée reste proche d'une dent de
    scie, et la compensation retire l'indice du volume : part du
    spectre de 1,5 à 6 kHz à -24,1 dB contre -24,3 dB sans effet.
    Drive à fond : -22 dB.
  Rendus ajoutés pour rejuger : `7F-fond-*` (même basse, drive à 1),
  `7F-sinus-*` (basse en sinus, drive 0,6), `7F-accord-*` (accord de
  sinus tenu, drive 0,6, où l'intermodulation s'entend).
- **Seconde écoute, 2026-12-24** (rendus `7F-fond-*`, `7F-sinus-*`,
  `7F-accord-*`) : seuls `OVDR`, `SIN FOLD` et `LIN FOLD` « n'amènent
  rien ». Retouches dans `libs/fx/Dist` (`libs/` v0.4.1), posées sans
  confirmation point par point, **à réécouter** :
  - **replis** : course du drive de +12 à +30 dB (`dist::foldMinDb`,
    `foldMaxDb`) au lieu de 0 à +24 dB. Rien ne se replie sous 1 et
    une note entre vers 0,2 : le bas de l'ancienne course ne faisait
    rien. À drive 0,6 : 12 + 18 x 0,6 = 22,8 dB, crête à 0,22 x 13,8 =
    3,0. Conséquence : dès que le drive quitte 0, le gain vaut déjà
    +12 dB (un accord fort replie tout de suite) ;
  - **`OVDR`** : le grave reçoit les trois quarts des dB du drive (la
    moitié avant) et la séparation descend de 700 à 250 Hz : les
    harmoniques d'une basse reçoivent le plein gain ;
  - mesure sur l'accord de sinus, part du spectre de 300 Hz à 1,5 kHz
    (-32,4 dB sans effet) : `LIN FOLD` de -24,8 à -9,3 dB, `SIN FOLD`
    de -23,1 à -9,5 dB, `OVDR` de -26,4 à -21,3 dB. `OVDR` reste le
    type le plus doux ;
  - **niveau des replis** : ils sortent maintenant 8 dB au-dessus du
    son sans effet sur la basse (-16,7 dBFS efficace contre -24,5),
    comme `STOMP` : la compensation ramène tout son saturé au niveau du
    sinus de référence (0,25), plus fort qu'une note seule. À arbitrer
    avec `SIN SHP` et `STOMP` ;
  - **repliement des replis**, sinus de 5 kHz à 0,25 : `SIN FOLD` à
    fond -69 dB ; `LIN FOLD` -19 dB à drive 0,75 (-40 dB avant) et
    -14 dB à fond (-29 dB avant). Seuils du test de `libs/` recalés.
- **Troisième écoute, 2026-12-24** : « c'est mieux » pour `OVDR` et
  les deux replis ; les retouches sont gardées.
- **Écoute de l'accord aigu, 2026-12-24** : `7F-aigu-05-LIN-FOLD`
  (drive à fond) « très désagréable ». Mesure : le même repli refait
  hors ligne à 64 fois la cadence, pris pour référence, s'écarte du
  calcul à x4 de -54 dB seulement (-61 dB avec l'ancienne course de
  +24 dB, -64 dB à drive 0,6 ; rééchantillonnage de scipy, ordre de
  grandeur). Ce n'est donc pas du repliement : à fond la crête arrive
  à 5,1 fois le seuil, chaque note est repliée plusieurs fois et les
  notes de l'accord se modulent entre elles.
  **Tranché par l'utilisateur** : pas de calcul par primitive ; la
  course de +12 à +30 dB est gardée ; le manuel dit que les replis à
  fond sont faits pour une note, pas pour un accord. Le même accord à
  drive 0,25 et 0,5 lui plaît (`7F-aigu-05-LIN-FOLD-drive025`,
  `-drive050`).
- **Niveaux recalés le 2026-12-24** (`libs/` v0.5.1, `miss-tables`
  v0.31.1, demandé par l'utilisateur). Mesure sur quatre sons (basse
  en dents de scie, basse en sinus, accord de sinus, accord aigu) à
  drive 0,3, 0,6 et 1 : l'excès était le même sur les quatre et
  montait avec le drive (jusqu'à +7 à +9 dB à fond pour presque tous
  les types). Cause : la sortie était ramenée au niveau d'un sinus à
  0,25 (0,18 efficace), alors qu'une note seule entre à 0,06 ou 0,07
  efficace. Correction : `dist::reference` à 0,1 (0,07 efficace),
  `OVDR` x 1,26 (+2 dB), retouche de `STOMP` (x 1,3) retirée.
  Résultat, écart avec le son sans effet sur les 12 mesures de chaque
  type : moyenne de -1,0 à +0,8 dB ; pires cas `STOMP` -3,1 dB (accord
  aigu) et `SIN SHP` +2,4 dB (basse en sinus, drive 0,6) ; tous les
  autres entre -2,4 et +1,9 dB. Le critère « 2 dB près » est tenu sur
  8 types (`TUBE`, `SOFT`, `HARD`, `DIODE`, `OVDR`, `ASYM`, `RECT`,
  `ZERO SQ`) ; les replis vont jusqu'à -2,4 dB ; 3,1 dB près sur les 12.
  **Contrepartie** : un son plus fort que la référence sort plus bas
  (deux sinus à 0,35 efficace perdent 8 à 14 dB à drive 0,6), comme
  toute saturation sans réglage de sortie : `GAIN` après, ou
  `amp.level` plus bas. Tous les rendus `7F-*` ont été refaits.
- **Reste** : réécouter les rendus `7F-*` au nouveau niveau.

Hors périmètre : distorsion par voix (elle existe : `drive` des
filtres, mutants `FOLD` et `DRIVE`), plusieurs `DIST` dans une partie
(un effet une seule fois, règle du gabarit), `DIST` dans `miss-track`.

### Apports de la veille DUAL-VCO (arbitrés le 2026-12-23)

Source : DUAL-VCO.md (machine SY DUAL VCO du Syntakt et usage d'EZBOT).
La voix mono à 2 oscillateurs de cette veille n'est pas un second
moteur : c'est un patch à 2 opérateurs de `miss-tables`. Huit points
retenus par l'utilisateur ; les plages et les noms sont des
propositions.

- **Modes de LFO.** Chaque LFO a un mode : `FRE` libre, `TRG` relancé à
  la note, `HLD` valeur prise à la note et tenue, `ONE` un seul cycle,
  `HLF` un demi-cycle. S'y ajoutent le fondu bipolaire (positif : fondu
  sortant ; négatif : fondu entrant) et la phase de départ. Exemple de
  la veille : LFO en rampe, mode `TRG`, vers le niveau d'un opérateur ;
  seul le début de la rampe s'entend sur chaque note.
- **LFO en bande audio.** Le multiplicateur de vitesse monte jusqu'à
  x2k, calé sur le tempo ou sur une base fixe de 120 BPM. À cette
  vitesse le LFO se calcule à chaque échantillon, pas par bloc ; le coût
  est mesuré au banc.
- **Matrice prise à la note.** Un réglage du module `MATRIX` : `GLIDE`
  (la position glisse en continu, comportement de base) ou `NOTE` (la
  position n'est lue qu'au déclenchement d'une note et tenue jusqu'à la
  suivante). En `NOTE`, le timbre saute d'une note à l'autre : c'est
  l'équivalent du CNFG verrouillé par pas du Syntakt. À préciser : en
  polyphonie, chaque voix garde la position lue à sa propre note
  (proposition).
- **`BEND`.** Une enveloppe de hauteur courte à durée fixe (environ
  30 ms, à régler à l'écoute), un seul paramètre de profondeur
  bipolaire, dans le module `VOICE`. Elle ne prend ni une des
  3 enveloppes libres ni une des 32 routes. À préciser : commune à la
  voix ou réglable par opérateur (proposition : commune).
- **Phase à la note.** Un réglage par opérateur : phase libre ou remise
  à zéro à chaque note. Ce n'est pas un hard sync, qui reste un type de
  case de la matrice. Arbitré le 2026-12-23 : paramètre `opN.phase`,
  `RESET` (défaut) ou `FREE` (l'oscillateur de la voix continue d'où il
  s'était arrêté), sans phase de départ réglable.
- **Tables d'usine `sinesaw` et sinus asymétrique**, selon les
  définitions proposées au §3.1 de DUAL-VCO.md (formes exactes du
  Syntakt non relevées).
- **Patchs d'essai** : les 7 patchs de validation du §11 de DUAL-VCO.md
  (Drone RM, Basse FR, Stab, Rampe BAL, Gate, Large, Duck), écrits en
  patchs à 2 opérateurs dans `miss-tables/patches/` à mesure que les
  modules qu'ils demandent existent. « Duck » demande un ducking, hors
  périmètre (ci-dessous) : il est à écarter ou à réécrire.
- **Notes pour la slice des filtres**, consignées sans rien arbitrer :
  décalage de cutoff gauche / droite (FPAN), types double notch et
  passe-bas + notch, retard de l'enveloppe de filtre, modes d'enveloppe
  AHD / AHD inversé, tenue égale à la durée de la note.

Écartés le 2026-12-23 :

- **Ducking du synthé par le kick** (enveloppe inversée ou compresseur à
  sidechain) : hors périmètre de `miss-tables`. Il reste l'affaire de la
  DT2 et de `miss-track`.
- Cibles plugin, Daisy et web audio, verrous édités pas à pas et
  changement de patch par pas (§10 et §12 de DUAL-VCO.md) : contraires
  aux arbitrages déjà pris (plugin abandonné, Pi 5, LIVE REC du Pi sans
  édition pas à pas, un patch par pattern).

## Conséquences à noter

- **Le séquenceur est celui de `mr-brain`.** Pas d'arpégiateur dans le
  moteur (confirmé le 2026-12-23) : celui de l'Hydrasynth ferait doublon. Le LFO à
  pas reste dans le moteur, il module par voix.
- **`miss-track` dans la boîte passe par `mr-brain`.** Depuis sa slice
  7.C, l'app `miss-track` tient la MK2 directement, avec `mr-brain trackz`
  en repli. Avec un seul maître, c'est le repli qui devient la voie
  normale dans la boîte ; la 13.E de `miss-track` (types de scène côté
  `mr-brain trackz`) reste donc à faire.
- **La bibliothèque `mk2` en C++ ne sert pas à `miss-tables`.** Elle reste
  partagée pour `miss-track` sur le Mac. `miss-tables` a besoin des
  effets, de l'hôte audio et MIDI, et du dessin des écrans.

## Enregistrement des tracks 17 et 18 : le « LIVE REC du Pi » (arbitré le 2026-12-23)

Exemple : banque B, pattern B03 de la DT2, track 17 choisie. Une ligne
est jouée dans la boucle de gestes sur 4 mesures, avec un mouvement du
glissement de matrice à la mesure 3. Un geste la fige : la track 17 a
maintenant un pattern pour B03. La DT2 passe à B04, où rien n'est figé :
la track 17 se tait. Retour à B03 : la ligne et son mouvement de matrice
reprennent. Le lendemain, Pi rallumé, B03 rejoue la même chose.

Le constat : dans `mr-brain` tout est un brouillon en mémoire, parce que
le LIVE REC de la DT2 fige ce qui compte. La DT2 n'enregistre rien pour
le synthé ; le Pi tient donc ce rôle pour les tracks 17 et 18.

Arbitré par l'utilisateur :

- **Patterns figés, suivant la DT2.** La boucle de gestes reste le
  brouillon. Elle se fige en pattern pour la track 17 ou 18. Un pattern
  est rangé par pattern de la DT2, rappelé par son Program Change, et
  sauvé dans le projet.
- **Les mouvements de paramètres sont gardés avec les notes** et la
  pression, comme les p-locks que la DT2 garde en LIVE REC.
- **Pattern vide = silence.** Si rien n'est figé pour le pattern courant
  de la DT2, la track du synthé se tait, comme une track vide.

Confirmé par l'utilisateur le 2026-12-23 :

- Le pattern garde le résultat (notes, pression, valeurs de paramètres
  tels qu'ils ont sonné), pas les gestes : rappelé plus tard, il ne
  dépend plus de l'état de l'arpège.
- Longueur 1, 2, 4 ou 8 mesures, celle de la boucle de gestes.
- Le résultat d'une séquence `ASEQ` se fige de la même manière.
- Pas d'édition pas à pas d'un pattern figé : on rejoue par-dessus ou on
  efface.
- Le pattern note quel patch joue chaque partie, pour que le bon son
  revienne avec la ligne.
- Fichier d'état par projet, à côté de ceux de `mr-brain`
  (`state/...json`), écrit à chaque figement.

Le geste qui fige, celui qui efface et le comportement à l'arrêt du
transport sont arbitrés dans « Gestes sur la MK2 », qui porte aussi les
constats faits dans le code de `mr-brain`.

C'est une slice de `mr-brain`, pas de `miss-tables` : à numéroter et à
résumer dans `mr-brain/SPEC.md` au moment de la cadrer en détail.

## Gestes sur la MK2 (arbitrés le 2026-12-23)

Relevé du 2026-12-23 dans le code de `mr-brain` (`engine.py`,
`hid_mk2.py`) : dix boutons n'ont aucun rôle, ni codé ni cadré :
`CONTROL`, `BROWSE` (le bouton, pas ses flèches), `ALL`, `AUTO_WRITE`,
`VOLUME`, `TEMPO`, `MASTER_LEFT`, `MASTER_RIGHT`, `ENTER`, `RESTART`.
Tous ont une LED. `STEP`, `NAVIGATE`, `DUPLICATE`, `SCENE` et `SAMPLING`
sont libres dans le code mais visés par d'autres slices : à éviter.

| Besoin | Bouton d'origine | Étiquette | Geste |
|---|---|---|---|
| Choisir la track 17 (partie 1) | `ALL` | `SYN 1` | appui |
| Choisir la track 18 (partie 2) | `AUTO_WRITE` | `SYN 2` | appui |
| Revenir à une track de la DT2 | SELECT | | SELECT + pad n, comme aujourd'hui |
| Entrer en édition, en sortir | `CONTROL` | `EDIT` | appui bref ; LED pleine en édition |
| Changer de module depuis `MATRIX` | `CONTROL` | `EDIT` | tenu + pad (marche aussi dans les autres modules) |
| Figer la boucle en pattern | `BROWSE` | `FREEZE` | appui : fige la track du synthé choisie |
| Effacer le pattern figé | ERASE | | ERASE tenu + `SYN 1` ou `SYN 2` |

- **`FREEZE` est un bouton dédié** (choix de l'utilisateur, à la place de
  REC tenu + `SYN n`). Quand la track choisie est une track de la DT2
  (1 à 16), `FREEZE` ne fait rien et sa LED est éteinte : il ne concerne
  que les tracks 17 et 18 (arbitré le 2026-12-23).
- **Arrêt du transport** : les patterns figés se taisent et repartent du
  début au Start, comme les tracks de la DT2.
- **Suivi automatique de la track neutralisé** quand une track du synthé
  est choisie : tourner un bouton sur la DT2 ne fait pas quitter la 17
  ou la 18.
- Il reste six boutons sans rôle : `VOLUME`, `TEMPO`, `MASTER_LEFT`,
  `MASTER_RIGHT`, `ENTER`, `RESTART`.
- **Étiquettes** (2026-12-23) : l'utilisateur peut poser un calque
  d'autocollants sur la MK2 pour renommer les boutons ou leur légende.
  Le choix d'un bouton se fait donc sur sa place et sa LED, pas sur sa
  sérigraphie. Étiquettes arbitrées : `ALL` devient `SYN 1`,
  `AUTO_WRITE` devient `SYN 2`, `CONTROL` devient `EDIT`, `BROWSE`
  devient `FREEZE`. La table des
  étiquettes est tenue à un seul endroit, dans `mr-brain`, puisqu'elle
  vaut pour les trois projets (confirmé le 2026-12-23).
- `ALL` et `AUTO_WRITE` sont voisins sur la MK2 ; leur LED dit quelle
  track du synthé est choisie, et pourrait clignoter quand un pattern
  figé joue (à préciser).
- Effacer sans SHIFT déroge à la règle de `mr-brain` « en live, tout
  geste à risque passe par SHIFT ». Accepté : SHIFT + ERASE tenus 2 s
  éteint déjà le Pi, on n'y ajoute pas de combinaison.

Constats du relevé, à traiter dans la slice de `mr-brain` :

- **La boucle de gestes continue bien sur sa track** quand on en choisit
  une autre : chaque geste garde son canal (`loop.py`, `engine.py`).
- **Une seule boucle, toutes tracks mêlées.** Figer la track 17 demande
  de filtrer par canal.
- **Un seul arpège, partagé.** Un arpège en boucle sur la 17 et un
  arpège joué à la main sur une track de la DT2 se perturbent. Une fois
  figé, le pattern ne contient que des notes : il n'en dépend plus.
  C'est une raison de plus de figer le résultat et non les gestes.
- **Suivi automatique de la track** : tourner un bouton sur la DT2
  change la track choisie dans `mr-brain`, ce qui ferait quitter la 17.
  Neutralisé quand une track du synthé est choisie (arbitré ci-dessus).
- **Un Program Change n'arrête pas la boucle de gestes** aujourd'hui.
- **Menu TRACK** : sa liste va de 1 à 16, à étendre à 18.
- **Piège existant** : SHIFT + SELECT + pad 1 ou 2 annule ou rétablit au
  lieu de sélectionner dès qu'une boucle existe.

## Édition d'un patch sur la MK2 (arbitré le 2026-12-23)

En mode édition de `mr-brain` :

- **Un pad = un module** (opérateurs 1 à 4, matrice, mixeur, filtres,
  enveloppes, LFO, effets). La répartition des 16 pads est à dessiner.
- **Les 8 encodeurs règlent la page** du module ; les flèches changent de
  page.
- **Tenir un pad source et toucher un paramètre crée une modulation**,
  comme sur l'Hydrasynth.
- Dans le module matrice, les 16 pads sont les 16 cases de la matrice
  4 x 4.
- **Écrans : `miss-tables` dessine, `mr-brain` affiche** (arbitré le
  2026-12-23), comme la slice 4.D de `miss-track`. Le moteur fabrique
  l'image (formes d'onde, courbes de filtre, matrice) et l'envoie à
  `mr-brain`. Le dessin passe par `libs/screen/`.

### Répartition des 16 pads en modules (arbitrée le 2026-12-23)

Pad 1 en bas à gauche, comme sur la MK2. Une rangée = un rôle, lue de
haut en bas dans l'ordre du signal.

```
+----------+----------+----------+----------+
| 13       | 14       | 15       | 16       |
| OP 1     | OP 2     | OP 3     | OP 4     |  sources
+----------+----------+----------+----------+
| 9        | 10       | 11       | 12       |
| MATRIX   | MIXER    | FILTER   | AMP      |  chemin du signal
+----------+----------+----------+----------+
| 5        | 6        | 7        | 8        |
| ENV      | LFO      | MOD      | PERF     |  modulation
+----------+----------+----------+----------+
| 1        | 2        | 3        | 4        |
| FX       | BUS      | VOICE    | PART     |  sortie et réglages
+----------+----------+----------+----------+
```

| Pad | Module | Pages (8 encodeurs par page) |
|---|---|---|
| 13 à 16 | `OP 1` à `OP 4` | table et position, liste de formes, accord, phase à la note, traitements, enveloppe de niveau |
| 9 | `MATRIX` | les 16 pads deviennent les 16 cases ; encodeurs : profondeur et type de la case tenue, position dans la liste de matrices, lecture `GLIDE` / `NOTE` |
| 10 | `MIXER` | panoramique de chaque opérateur, niveau général, bruit, part filtre 1 / filtre 2 (les niveaux de sortie des opérateurs sont dans `MATRIX`) |
| 11 | `FILTER` | type, cutoff, résonance, drive, enveloppe, suivi de clavier |
| 12 | `AMP` | niveau, vélocité, enveloppe d'ampli |
| 5 | `ENV` | segments, courbes, boucle, déclenchement |
| 6 | `LFO` | forme, vitesse et multiplicateur, synchro, mode (`FRE` `TRG` `HLD` `ONE` `HLF`), fondu, phase de départ, pas |
| 7 | `MOD` | les 32 routes, 8 par page |
| 8 | `PERF` | les 8 macros (une page), scènes de la partie |
| 1 | `FX` | le gabarit de 8 cases de la partie |
| 2 | `BUS` | delay et reverb communs |
| 3 | `VOICE` | polyphonie, unisson, glide, `BEND`, gamme, dérive |
| 4 | `PART` | patch, niveau et panoramique de la partie, `LINK`, limite du split et octave de chaque zone, envois au bus |

- **Un appui répété sur le pad passe à l'exemplaire suivant** quand un
  module existe en plusieurs exemplaires (`ENV` 1 à 3, `LFO` 1 à 4,
  `FILTER` 1 ou 2, pages de `MOD`). Arbitré le 2026-12-23 : appui répété
  seulement, les boutons GROUP ne sont pas détournés (ils choisissent la
  banque de la DT2 dans `mr-brain`).
- **Créer une modulation** : tenir `ENV` ou `LFO` (l'exemplaire affiché
  est la source) et toucher un paramètre. Les sources sans pad (pression,
  vélocité, suivi de clavier) se choisissent dans la page `MOD`.
- **Sortir du module `MATRIX`** : comme les 16 pads y sont pris par les
  cases, il faut un geste de sortie hors des pads (bouton à choisir).
- **Jouer pendant l'édition** : les pads ne jouent plus de notes en mode
  édition. L'arpège tenu ou la boucle de gestes font entendre le patch ;
  un bouton de bascule rapide édition / jeu est à prévoir.

**Nombre de modules par voix (arbitré le 2026-12-23)** : 2 filtres,
3 enveloppes libres, 4 LFO. Avec les 4 enveloppes de niveau des
opérateurs et l'enveloppe d'ampli, une voix compte 3 + 4 + 1 =
8 enveloppes. Le banc de charge peut faire revoir ces nombres à la
baisse, pas à la hausse.

## Slice 8 : vignettes et interface Mac (cadrée et confirmée le 2026-12-24, 8.A à 8.E codées le 2026-12-24, essayée par l'utilisateur le 2026-12-25 ; 8.F et 8.G cadrées le 2026-12-25 ; 8.G arbitrée et codée le 2026-12-26)

Exemple : module `OP 1` affiché. Sur les deux écrans, 8 cases, une par
encodeur. Dans la case `POS`, un cycle de la forme d'onde lue à cette
position de la table ; encodeur tourné, la forme se déforme. Dans la
case `ATK`, l'enveloppe de niveau de l'opérateur, sa montée en trait
épais. Le manuel montre la même case, au pixel près : l'image de la
note « Opérateurs » est sortie par un outil qui appelle le même dessin.

Origine : slice 8 choisie le 2026-12-24 ; demande de l'utilisateur du
même jour : travailler les vignettes comme dans `miss-track`, et
alimenter le manuel par leur export.

### Arbitré par l'utilisateur le 2026-12-24

- Les vignettes servent à deux endroits : l'interface (fenêtre du Mac,
  puis écrans de la MK2 par `mr-brain`) et le manuel.
- **Le manuel est alimenté par l'export** : une vignette du manuel n'est
  pas redessinée à la main, elle sort du code de dessin.

### Ce qui existe

- `miss-track/engine/Mk2Icons.cpp` : 21 dessins de 58 x 28, un bit par
  pixel, et une boîte à dessin interne (`Pen` : `fill`, `bar`, `frame`,
  `flip`, `curve`). Règles dans `miss-track/SPEC.md`, « Slice 11 ».
- `libs/screen/` : la classe `Screen` et sa police 5 x 7. Les dessins de
  `miss-track` n'y sont pas, ils lisent son `Status`.
- `miss-tables/manual/img/` : 7 schémas SVG écrits à la main, tous dans
  la note 02.
- `miss-tables/app/` : une fenêtre sans façade (boutons, lignes d'état,
  clavier dessiné).

### Règles

Reprises de la slice 11 de `miss-track`, pour que les deux instruments
se lisent pareil :

- **Case** de 64 px par encodeur : vignette de 58 x 28, nom dessous en
  5 x 7, valeur en clair à droite du nom quand elle parle plus que le
  dessin. Une page de module = 8 cases = les deux écrans de 256 x 64.
- **Un bit par pixel** : pointillé ou cadre vide au neutre, colonne
  inversée pour un curseur.
- Pas de barre de valeur : la valeur se lit dans le dessin.
- Un paramètre à choix (`type`, `mode`, `model`, `shape`) : le nom de la
  valeur en gros, sans dessin, sauf quand le choix est une forme (forme
  du LFO, type de case de la matrice).
- Les vignettes ne renvoient rien au moteur.

Propres à `miss-tables` :

- Plusieurs cases d'une page peuvent montrer **le même objet** (les 4
  cases `ATK` `DEC` `SUS` `REL` montrent l'enveloppe entière) ; la part
  que règle la case est en trait épais, le reste en trait fin.
- Les valeurs dessinées sont d'abord **celles du patch** (8.B). Les
  valeurs jouées, après modulation, viennent en 8.D.

### Les dessins, par famille (lot 1)

| Famille | Paramètres | Dessin |
|---|---|---|
| Forme d'onde | `opN.table`, `position`, `morph`, traitements `proc1`, `proc2` | un cycle de la forme réellement lue (tirée de `TableBank`, traitements appliqués) |
| Accord | `opN.ratio`, `detune` | la forme répétée selon le ratio (ratio 2 : deux cycles), valeur en clair |
| Enveloppe | `opN.attack` à `release`, `amp.*`, `envN.*` | tracé ADSR entier, segment de la case en trait épais |
| LFO | `lfoN.shape`, `speed`, `mult`, `fade`, `phase` | la forme sur un cycle ; `fade` : la rampe d'entrée ; `speed` et `mult` : valeur en clair |
| Filtre | `filterN.cutoff`, `res`, `morph`, `env`, `key` | courbe de réponse par famille de type (passe-bas, passe-bande, passe-haut, notch, peigne, voyelle), coupure en abscisse, bosse selon `res` |
| Matrice | les 16 cases, `matrix.position` | grille 4 x 4, un carré par case, taille selon la profondeur, motif selon le type de case |
| Niveau et place | `level`, `pan`, `toFilter2`, envois | barre posée en bas ; trait de position pour un panoramique |

Lots suivants : source Plaits et résonateur Rings (lot 2), effets et bus
(lot 3 ; `DIST` : la courbe de transfert de `fx::Dist` pour le type choisi).

### Export vers le manuel

- Outil `miss-tables-icons` (`tools/Icons.cpp`) : rend une vignette, ou
  une page de 8 cases, pour un patch donné, et l'écrit en SVG.
- Une **liste** versionnée, `manual/img/icones.txt` : une ligne par image
  (fichier de sortie, patch, paramètre ou module, valeurs forcées).
  Un script relit la liste et réécrit toutes les images ; le rejouer ne
  change rien si le code de dessin n'a pas bougé.
- SVG : un rectangle par suite de pixels allumés d'une ligne, pixel
  agrandi 4 fois, aux couleurs du manuel (fond `#fbfaf7`, trait `#222`).
  Image fixe : pas de curseur.
- Dans le manuel : une planche par note de module (la page de 8 cases),
  et une vignette seule là où le texte explique un paramètre. Fichiers
  `NN-icone-<nom>.svg`, selon la règle de `manual/_index.md`.
- Les 7 schémas de la note 02 restent écrits à la main.

### Découpage

| Slice | Contenu | Critère de fin |
|---|---|---|
| 8.A | `Pen` monte de `miss-track/engine/Mk2Icons.cpp` vers `libs/screen/` (taille de zone en argument, sans `Status`) ; `miss-track` s'en sert | **faite le 2026-12-24** (`libs/` v0.5.0, `miss-track` v0.45.1) : `screen::Pen` dans `libs/screen/Pen.h`, 5 tests (47 dans `libs/`) ; 274 tests de `miss-track` verts, dont une empreinte des 30 vignettes relevée avant le déplacement et identique après |
| 8.B | Dessins du lot 1 dans `miss-tables`, outil d'export, liste, premières planches dans le manuel | **faite le 2026-12-24** (v0.32.0) : `engine/Icons`, outil `miss-tables-icons`, liste et `manual/icones.sh`, 9 images dans 5 notes du manuel, 10 tests de dessin ; vue en images par le codeur, pas encore par l'utilisateur |
| 8.C | Fenêtre du Mac : les deux écrans agrandis, page d'un module ; jeu et réglage au clavier de l'ordinateur | **codée le 2026-12-24** (v0.33.0, `libs/` v0.6.0, `miss-track` v0.45.2) : `host/Facade`, `updatePatchJson`, événement `param`, fenêtre à deux écrans ; 4 tests de façade, 2 de sauvegarde (aller-retour sur les 69 patchs), 1 d'hôte, verts ; app lancée 5 s sans plantage, **ni jouée ni réglée à la main** : essai par l'utilisateur à faire |
| 8.D | Valeurs jouées : état sorti du fil audio sans verrou (modèle `StatusCell` de `miss-track`), curseurs d'enveloppe et de LFO, cible de modulation qui bouge | **codée le 2026-12-24** (v0.37.0, `libs/` v0.8.0, `miss-track` v0.45.4) : `host::StatusCell<T>` dans `libs/host/`, `engine/Live.h`, `Synth::watch` et `Synth::live`, événement `watch`, `icon::draw` avec l'état joué ; 9 tests (236 en tout), 3 dans `libs/` (52), 274 tests de `miss-track` verts ; relevé + publication : 13,4 ns par bloc ; images du manuel inchangées ; app lancée 6 s sans plantage, **curseurs et dessins modulés jamais regardés à l'écran** : essai par l'utilisateur à faire |
| 8.E | Lots 2 et 3 | cadrée le 2026-12-24 en 8.E.1 à 8.E.3, propositions 11 à 13 confirmées le 2026-12-24 ; **8.E.1 codée le 2026-12-24** (`libs/` v0.7.0, `miss-track` v0.45.3 : `screen/FxIcons.h`, 2 tests, 274 tests de `miss-track` verts dont l'empreinte des vignettes, identique) ; **8.E.2 codée le 2026-12-24** (v0.35.0 : pages `FX`, `FX2`, `FXDIST`, `BUS`, réglage du bus en jeu, 3 tests, 226 verts ; planches regardées par le codeur, rien d'écouté) ; **8.E.3 codée le 2026-12-24** (v0.36.0 : pages `SRC` et `RESO`, 1 test, 227 verts, planche du résonateur regardée par le codeur) |

**Posé en codant la 8.B, à valider en regardant les images** :

- Enveloppe : la tenue prend un quart de la largeur ; les trois durées
  se partagent le reste au prorata de leur racine carrée, 3 colonnes au
  moins chacune (une attaque de 1 ms reste visible à côté d'une chute
  de 2 s). L'axe du temps n'est donc pas à l'échelle.
- LFO : `SHP`, `PHS` montrent un cycle depuis la phase de départ ; `SPD`
  et `MULT` ce que le LFO parcourt en une mesure (8 cycles au plus) ;
  `FADE` quatre cycles sous une rampe ; `random` : 8 paliers fixes, pour
  que l'image ne change pas d'un rendu à l'autre ; `MODE` sans dessin.
- Filtre : 60 dB sur la hauteur, bosse de 18 dB à `res` = 1 ; `SnH` en
  paliers ; passe-tout et `OFF` en trait plat (pointillé pour `OFF`).
  `drive`, `env` et `key` ne changent pas la courbe : valeur en clair,
  en centièmes.
- Matrice : carré de 3, 5 ou 7 pixels selon la profondeur ; `PHASE`
  plein, `SYNC` en cadre, `RING` en damier ; niveaux de sortie en 4
  barres à droite. Une seule case (`POS`), pas une case par cellule.
- Valeur en clair de 9 signes au plus ; trop longue pour tenir à côté du
  nom (type de filtre `LP LDR24`), elle s'écrit seule.
- Planche du manuel : les deux écrans côte à côte (512 x 64), affichée à
  la moitié de la taille d'une case seule.
- Pages déclarées pour l'export : `OPn`, `OPnENV`, `MATRIX`, `FILTERn`,
  `AMP`, `ENVn`, `LFOn`. Ce ne sont pas encore les pages de la façade
  (8.C) : contenu et noms courts à revoir à ce moment-là.
- Le dessin est dans une cible à part (`miss-tables-icons-draw`) : le
  moteur ne dépend pas de l'écran.

L'affichage sur la MK2 n'est pas dans la slice 8 : il vient avec le mode
d'édition de `mr-brain` (slices 9 et suivantes).

### Confirmé par l'utilisateur le 2026-12-24

Les 11 propositions du cadrage, telles quelles :

1. Taille et règles de case identiques à `miss-track` (58 x 28, nom
   dessous).
2. `Pen` dans `libs/screen/Pen.h` (8.A).
3. Dessins dans `miss-tables/engine/Icons.{h,cpp}`, comme `Mk2Icons`
   dans `miss-track`.
4. Ordre : 8.A, puis 8.B (le manuel reçoit ses images avant que la
   fenêtre existe), puis 8.C.
5. Filtre : courbe dessinée par famille de type, pas la réponse mesurée
   de chacun des 29 types.
6. Forme d'onde : la vraie forme, traitements appliqués.
7. Enveloppe : même tracé dans les 4 cases, segment réglé en trait épais.
8. SVG aux couleurs claires du manuel, pixel agrandi 4 fois.
9. Liste `manual/img/icones.txt` et script qui la rejoue.
10. Dans le manuel : une planche par note de module, vignettes seules au
    fil du texte.
11. Effets communs aux deux instruments (`FILT`, `KILL`, `LOFI`, `COMB`,
    `CHOR`, `NOISE`, `GAIN`, `DLY`, `REV`) : en 8.E, déplacer leurs
    dessins de `miss-track` vers `libs/` plutôt que les redessiner.

### 8.C : fenêtre du Mac et clavier (cadrée et confirmée le 2026-12-24, codée, à essayer)

Exemple : l'app est lancée sur `patches/essais/fx-dist.json`. La fenêtre montre
les deux écrans de la MK2 agrandis 2 fois, sur la page `OP1`. `Tab`
passe le clavier en réglage : la touche `Z` tenue tourne l'encodeur 2,
la case `POS` se redessine et le son change pendant que la barre
d'espace tient une note. Flèche bas : page `OP2`. `Cmd` + `S` écrit le
patch dans son fichier.

**Ce qui manque aujourd'hui** (relevé du 2026-12-24) :

- `host::Event` ne porte que des notes, la pression, les molettes et la
  clock : rien pour changer un réglage en jeu. `Synth::setParam` existe.
- `engine/Patch.h` lit un patch (`parsePatch`, `loadPatchFile`) et ne
  sait pas en écrire un.
- Le clavier du Mac joue déjà les notes par le clavier dessiné de JUCE
  (`A W S E D F T G Y H U J K`) : ce sont les touches que `miss-track`
  donne aux encodeurs (`A Z E R T Y U I` à droite, `Q S D F G H J K` à
  gauche). Les deux usages ne tiennent pas ensemble sans bascule.

**Contenu** :

- **Fenêtre** : les deux écrans (512 x 128 chacun, côte à côte), dessinés
  par `icon::drawPage` ; dessous, les lignes d'état actuelles (patch,
  audio, MIDI, charge), une ligne qui dit le mode du clavier et rappelle
  ses touches, puis le clavier dessiné. Les boutons `Audio / MIDI...`,
  `Patch...`, `Reload` et le choix du suréchantillonnage restent.
- **Deux modes du clavier**, bascule par `Tab` :
  - `PLAY` : les notes, comme aujourd'hui ;
  - `EDIT` : les 16 touches de `miss-track` tournent les 8 encodeurs de
    la page (`libs` reprend la table de `miss-track/host/Keyboard.h`,
    lue par la place des touches). La barre d'espace tient une **note
    d'essai** : la dernière note jouée, do 3 à défaut. Un clavier MIDI
    branché joue dans les deux modes.
- **Changer de page** (dans les deux modes) : flèches haut et bas, d'un
  module au suivant dans l'ordre des pads de la MK2 (`OP 1` à `OP 4`,
  `MATRIX`, `MIXER`, `FILTER`, `AMP`, `ENV`, `LFO`) ; flèches gauche et
  droite, page ou exemplaire suivant du module (`OP1` puis `OP1ENV` ;
  `LFO1` à `LFO4`).
- **Pages de la 8.C** : celles que la 8.B déclare (`OPn`, `OPnENV`,
  `MATRIX`, `FILTERn`, `AMP`, `ENVn`, `LFOn`), plus `MIXER` (niveau de
  la source, panoramiques, part filtre 2 : dessins du lot 1). `FX`,
  `BUS`, source et résonateur viennent en 8.E. `MOD` (les 32 routes),
  `PERF`, `VOICE` et `PART` restent hors de la slice 8 : réglés dans le
  fichier JSON, ils viennent avec le mode d'édition de `mr-brain`.
- **Course d'un encodeur** : touche tenue, la valeur parcourt toute sa
  plage en 4 s environ (comme `miss-track`) ; `Maj` tenue, 8 fois plus
  fin. Un réglage à choix avance d'un cran toutes les 0,27 s.
- **Chemin d'un réglage** : la fenêtre change sa copie du patch (celle
  que lisent les dessins) et empile un événement `param` (rang, valeur)
  dans la file de l'hôte ; le fil audio appelle `Synth::setParam`. Pas
  de verrou, pas de rechargement du patch.
- **Sauver** : `Cmd` + `S` écrit le patch dans son fichier (`writePatch`
  dans `engine/Patch`, réglages par leur nom, relisible par
  `parsePatch` à l'identique) ; `Reload` rend le fichier. Le titre de la
  fenêtre marque un patch modifié non sauvé.
- **Logique hors de JUCE** : la page courante, le passage d'une page à
  l'autre et « encodeur n tourné de k pas » vers (rang, valeur) vivent
  dans une classe sans JUCE (`miss-tables/host/Facade`), testée seule ;
  `mr-brain` et l'hôte du Pi s'en serviront en slice 9.
- **Manuel** : la note `04-app-mac.md` reçoit la fenêtre, les deux modes
  et la table des touches ; README à jour.

**Critère de fin** : tests de la façade (pages, course, bornes, choix),
aller-retour `writePatch` / `parsePatch` sur tous les patchs de
`patches/`, rendus de référence identiques ; puis essai par
l'utilisateur : régler `POS`, `CUT`, `ATK` à l'oreille et sauver.

**Propositions, confirmées par l'utilisateur le 2026-12-24** :

1. Bascule `PLAY` / `EDIT` par `Tab`, plutôt que de déplacer les notes
   ou les encodeurs sur d'autres touches.
2. Note d'essai à la barre d'espace en mode `EDIT`.
3. Flèches haut / bas = module, gauche / droite = page ou exemplaire.
4. `MIXER` ajouté en 8.C ; `MOD`, `PERF`, `VOICE`, `PART` hors slice 8.
5. `Cmd` + `S` écrit dans le fichier du patch, sans « enregistrer
   sous » ; un patch par défaut (sans fichier) demande un nom.
6. Façade sans JUCE dans `miss-tables/host/Facade`.
7. Page `MATRIX` : en 8.C, seule `POS` se règle ; les 16 cases restent
   dans le fichier JSON (sur la MK2, ce sont les 16 pads).

**Posé en codant la 8.C, à confirmer ou retirer** :

- Page `MIXER` : `PAN1` à `PAN4` et la part filtre 2 de chaque opérateur
  (`F2 1` à `F2 4`), soit 8 cases. Le niveau de la source attend la page
  `SRC` (8.E.3) : il n'a pas encore de dessin.
- Course d'un réglage continu : en octaves pour une fréquence (`CUT` :
  la moitié de la course = 632 Hz), **au cube pour une durée
  d'enveloppe** (`ATK`, `DEC`, `REL` : un quart de la course = 156 ms,
  pour que 1 ms et 2 s tiennent sur le même encodeur), linéaire pour le
  reste. `Maj` ne ralentit pas un réglage à choix. Le choix d'une table
  s'arrête à la dernière table de la banque.
- Sauver ne réécrit pas tout le patch : `updatePatchJson` reprend le
  texte du fichier et n'y écrit que les réglages qui ont changé (une
  liste de formes ou un préréglage de matrice ne se reconstituent pas
  depuis le patch en mémoire). La mise en page du fichier est refaite,
  une clé par ligne ; l'ordre des clés est gardé. La profondeur d'une
  route s'écrit dans sa route.
- Un bouton `Save` à côté de `Reload`, en plus de `Cmd` + `S`.
- `Reload`, `Patch...` et la fermeture de l'app jettent les réglages non
  sauvés sans demander.
- Changer de mode du clavier relâche les notes tenues.
- La table des touches des encodeurs monte dans `libs/host/Keys.h`
  (`miss-track/host/Keyboard.h` s'en sert) ; la façade a sa cible CMake
  (`miss-tables-facade`), à part de l'hôte de jeu.

### 8.D : valeurs jouées (cadrée et confirmée le 2026-12-24)

Exemple : page `LFO1`, une note tenue. Dans la case `SHP`, une colonne
inversée parcourt la forme à la vitesse du LFO. Page `FILTER1`, ce LFO
routé sur la coupure : la courbe de la case `CUT` va et vient, la valeur
en clair reste celle du patch.

- **8.D.1** : `StatusCell` monte de `miss-track/host/` vers `libs/host/`,
  en patron sur le type de l'état, sans changement de comportement
  (tests de `miss-track` verts).
- **8.D.2, moteur** : une fois par bloc, le fil audio publie l'état de
  la **dernière voix déclenchée** : pour ses 8 enveloppes (3 + 4 + 1),
  l'étape et le niveau ; pour ses 4 LFO, la phase ; et la valeur après
  modulation des 8 réglages de la page affichée (la fenêtre dit au fil
  audio quelle page elle montre, par un événement). Taille fixe, pas
  d'allocation ; coût relevé au banc.
- **8.D.3, dessins** : `icon::draw` reçoit cet état en option.
  - Enveloppe : colonne inversée à la place courante du tracé ; rien
    quand la voix est au repos.
  - LFO : colonne inversée à la phase courante (`SHP`, `PHS`).
  - Réglage modulé (forme d'onde, courbe de filtre, barre de niveau,
    panoramique) : le dessin suit la valeur jouée ; la valeur en clair
    reste celle du patch.
  - La fenêtre redessine 30 fois par seconde tant qu'une voix sonne.
- L'export du manuel n'envoie pas d'état : images fixes, sans curseur,
  inchangées (empreinte des images de `icones.txt` identique).

**Propositions, confirmées par l'utilisateur le 2026-12-24** :

8. État de la dernière voix déclenchée, pas une moyenne des voix.
9. Réglage modulé : le dessin montre la valeur jouée seule, sans
   repère de la valeur du patch.
10. Curseur d'enveloppe sur les 4 cases `ATK` `DEC` `SUS` `REL`, puisque
    elles montrent le même tracé.

**Mesuré le 2026-12-24** (`miss-tables-bench live`, Mac, 16 voix tenues,
8 réglages suivis) : relevé de la voix et publication dans la case,
13,4 ns par bloc, soit 13,4 / 1 333 300 = 0,0010 % d'un bloc de 1 333 µs.
L'état pèse 148 octets (19 mots de 64 bits).

**Posé en codant la 8.D, à confirmer ou retirer** :

- **`StatusCell` en patron** (`libs/host/StatusCell.h`) : l'état est rangé
  par mots de 64 bits, un atomique par mot, au lieu d'un atomique par
  champ écrit à la main. Même garantie qu'avant (pas de verrou, une
  lecture peut mêler deux blocs voisins, un champ simple se relit
  entier). Le type doit se copier octet par octet.
- **Dans `miss-track`, la classe s'appelle `EngineCell`**
  (`host/EngineCell.h`) : deux fichiers `host/StatusCell.h` sur le même
  chemin d'inclusion se masquaient. Elle garde son interface
  (`publish (engine)`, `status()`, `overview()`).
- **Deux écarts de comportement dans `miss-track`**, tous deux du côté de
  ce que le moteur dit vraiment : `audioSync` (clock tirée de l'audio)
  n'était pas recopié par l'ancienne case, il l'est maintenant, donc le
  repère de la clock audio de l'écran s'allume dans l'app ; avant toute
  publication, la case rend l'état par défaut du moteur (emplacements de
  scène vides, -1) au lieu de zéros.
- **Voix lue** : la dernière déclenchée **parmi celles qui sonnent**.
  Quand la dernière note s'éteint et qu'une plus ancienne est encore
  tenue, l'état revient à celle-ci au lieu de se taire.
- **Événement `watch`** : un par case (rang de la case, rang du réglage),
  8 par changement de page. Un réglage du bus n'a pas de valeur jouée
  (il n'est pas modulé).
- **Sans voix qui sonne**, la fenêtre dessine le patch, sans curseur.
- **Enveloppe** : la place du curseur se déduit du niveau, pas du temps.
  Chute finie, il s'arrête au début de la tenue et n'en bouge plus
  jusqu'au relâchement. Relâchement : part du chemin depuis la tenue
  (une note lâchée pendant la montée part du début du segment).
- **LFO** : le curseur avance aussi en mode `HLD` (la phase tourne, la
  valeur lue est tenue) et sur la forme `random`, dont le dessin reste
  les 8 paliers fixes.
- **Route rapide** (LFO à 20 Hz ou plus vers la hauteur, un niveau ou une
  position de table) : elle n'entre pas dans la valeur publiée, le
  dessin ne la suit pas. Trop rapide pour se lire à 30 images par
  seconde.
- **Le dessin suit les 8 réglages de la page**, pas ceux d'une autre
  page dont il dépend : sur `OP1ENV`, la case `MRPH` montre la forme
  avec la position du patch, même si la position est modulée (elle est
  sur la page `OP1`).
- **`CHOR` ne défile toujours pas** : `fx::Chorus` ne rend pas la phase
  de sa modulation, et le cadrage de la 8.D ne la citait pas. À ajouter
  si on la veut.
- La page se redessine à chaque passage de l'horloge de la fenêtre
  (30 par seconde) tant qu'une voix sonne, sans comparer à l'état
  précédent.

### 8.E : lots 2 et 3 (cadrée et confirmée le 2026-12-24)

Exemple : page `FX` du patch `fx-dist`. Case 1, la courbe de transfert
de `DIST` pour le type choisi, qui se plie quand la valeur monte ;
case 2, `DIST2` ; les cases `OFF` en cadre pointillé.

- **8.E.1** : les dessins des effets communs (`FILT`, `KILL`, `LOFI`,
  `COMB`, `CHOR`, `NOISE`, `GAIN`, `DLY`, `REV`) montent de
  `miss-track/engine/Mk2Icons.cpp` vers `libs/screen/FxIcons`, valeurs
  en arguments au lieu de `Status` (proposition 11, confirmée).
  Empreinte des 30 vignettes de `miss-track` identique.
- **8.E.2, lot 3** : page `FX` (les 8 cases du gabarit : chaque case
  montre l'effet qu'elle porte, son nom dessous ; `DIST` : courbe de
  transfert de `fx::Dist`), page `FX2` (réglages hors case : `fx.filt`,
  `fx.noise`, `fx.dist.*`), page `BUS` (delay et réverbe communs,
  envois `DLY` et `REV`).
- **8.E.3, lot 2** : page `SRC` (source Plaits : nom du modèle en gros,
  `HARM` `TIMB` `MORPH` `AUX` en barres, niveau) et page `RESO`
  (résonateur Rings : nom du modèle en gros ; `DAMP` en courbe
  d'extinction, `BRT` en pente de spectre, `POS` en point sur une corde,
  `STRUCT` et `MIX` en barres).
- Chaque sous-slice ajoute ses pages à la fenêtre (8.C), ses planches au
  manuel (notes 15, 17, 18b, 18c) et ses lignes à `icones.txt`.

**Propositions, confirmées par l'utilisateur le 2026-12-24** :

11. Source Plaits en barres, sans dessin par modèle (17 modèles).
12. Dessins du résonateur tels que ci-dessus.
13. Type d'une case `FX` changé par l'encodeur avec `Ctrl` tenue, pour
    ne pas le changer en réglant la valeur ; sans cette touche
    l'encodeur règle la valeur de la case. Révisé le 2026-12-24 par
    l'utilisateur : `Ctrl` seule au lieu de `Maj` + `Ctrl` (v0.38.1).

**Posé en codant les 8.E.1 et 8.E.2, à confirmer ou retirer** :

- `libs/screen/FxIcons.h` est en en-tête seul et lit les constantes de
  `fx/Noise.h` et `fx/Comb.h` (formes du souffle, nombre de notes).
- Les réglages hors case tiennent sur deux pages : `FX2` (`fx.filt.res`,
  `fx.noise.level`, `fx.noise.res`, `fx.flng.feedback`) et `FXDIST` (les six `fx.dist.*`),
  au lieu d'une seule : ils sont 10.
- **Courbe de `DIST`** : mesurée sur `fx::Dist` lui-même (un sinus de
  100 Hz à 0,2 traverse l'effet, entrée en abscisse, sortie en ordonnée
  ramenée à sa crête), faute d'une fonction de transfert publique. Un
  type à mémoire (`OVDR`, `ZERO SQ`, `STOMP`) trace une boucle fine. La
  case `DIST2` montre la courbe au drive de `DIST`, ou à mi-course s'il
  est à zéro. Le type s'écrit en clair sous les deux cases ; sous
  `DIST2`, il prend la place du nom de l'effet (pas la place pour deux).
- Une case d'effet porte le nom de son effet, pas `FX1` à `FX8`. Un
  second montre le dessin de ce qu'il règle (`COMB2` : la réglette des
  notes, `NOISE2` : celle des formes). `CHOR` ne défile pas avant la
  8.D. Les effets calés sur la clock (`GATE`, `DROP`, `FLNG`, arrivés
  avec la 7.D) n'ont pas de dessin commun : leur valeur en barre.
- **Bus** : ses 5 réglages ne sont pas dans la table des paramètres ; les
  pages les citent par des rangs au-delà (`icon::busFirst`). L'hôte les
  envoie au moteur par un événement `bus`. Sauver n'écrit l'objet
  `"bus"` que si un réglage du bus a été touché depuis la lecture du
  fichier. Un patch sans objet `"bus"` montre le bus qui sonne (celui
  que le patch précédent a laissé), pas les valeurs par défaut.
- Page `BUS` : `TIME` et `FBK` montrent les mêmes échos ; `RISE` et
  `LCUT` en clair ; `REV` la queue, plus haute quand elle dure.
- Modules `FX` et `BUS` ajoutés à la suite de `LFO` dans la fenêtre.

**Retouches demandées par l'utilisateur le 2026-12-24, après essai à l'écran** (v0.38.2) :

- **`LVL` toujours en première case**, comme `LEV` sur la Digitakt II :
  pages `OP1` à `OP4`, `AMP`, `SRC`. Les autres cases se décalent d'un
  cran vers la droite.
- **`PAN` en nœud papillon**, repris de l'écran de la Digitakt II
  (capture fournie) : deux triangles en contour, pointes au centre.
  Posé en codant : le côté vers lequel le son part se remplit depuis le
  centre jusqu'à un trait de position ; la capture ne montrait que le
  centre.
- **Page `OPnMUT`** par opérateur (troisième page du module) : `MUT1`,
  `AMT1`, `MUT2`, `AMT2`. Le type d'un mutant ne se choisissait que dans
  le fichier ; `PR1` et `PR2` quittent la page `OPn`, qui garde 2 cases
  libres.
- **Enveloppes inspirées de la Digitakt II** : poignée carrée de 3 x 3 à
  chaque point de cassure, pointillé qui descend des deux poignées du
  segment que la case règle. Les courbes restent celles du moteur
  (chute et relâchement exponentiels), pas des droites.
- Posé en codant, non demandé : `POS`, `AMT1` et `AMT2` écrivent leur
  valeur en centièmes, pour voir le réglage bouger quand le dessin ne
  change pas (table à une forme, mutant à `OFF`).

**Posé en codant la 8.E.3, à confirmer ou retirer** :

- Dans la fenêtre, `SRC` vient après `OP 4` et `RESO` après `FILTER`
  (ordre du signal). Ces deux modules n'ont pas de pad dans la
  répartition des 16 pads de la MK2 : leur place y reste à choisir.
- `PIT` (source et résonateur) : demi-tons en clair, sans dessin.
- `DAMP` : exponentielle dont la pente va de 14 (s'éteint vite) à 1 ;
  `BRT` : 12 partiels en barres ; `POS` : corde tirée entre deux
  chevalets, un point au sommet.

Ordre confirmé le 2026-12-24 : 8.C, 8.E.1, 8.E.2, 8.E.3, puis 8.D (les valeurs jouées
arrivent sur toutes les pages d'un coup).

### 8.F : vignettes larges, à la manière Elektron (cadrée le 2026-12-25)

Exemple : page `FILTER1`. Les cases `CUT` et `RES` ne montrent plus
deux fois la même courbe : une seule courbe de réponse s'étale sur les
deux cases (122 x 28), les deux noms dessous, chacun sous son encodeur.
Page `AMP` : un seul tracé ADSR sur les 4 cases `ATK` `DEC` `SUS`
`REL`, comme sur l'écran de la Digitakt II (capture fournie par
l'utilisateur le 2026-12-25).

Origine : retour d'essai de l'utilisateur du 2026-12-25, « certaines
icônes sont redondantes (fréquence du filtre et résonance), je voudrais
quelque chose plus à la mode Elektron ».

**Arbitré par l'utilisateur le 2026-12-25** : fusionner **tous les
doublons**, pas seulement le filtre et les enveloppes.

| Page | Cases fusionnées | Dessin large |
|---|---|---|
| `FILTERn` | `CUT` `RES` | courbe de réponse sur 2 cases |
| `OPnENV`, `AMP`, `ENVn` | `ATK` `DEC` `SUS` `REL` | tracé ADSR sur 4 cases |
| `BUS` | `TIME` `FBK` | les échos sur 2 cases |
| `FXDIST` | `FREQ` `RES` | courbe du filtre de la saturation sur 2 cases |
| `LFOn` | `SHP` `PHS` | la forme sur 2 cases (les deux cases doivent devenir voisines) |

Cette règle remplace, pour ces groupes, la règle « plusieurs cases
montrent le même objet, la part réglée en trait épais » de la slice 8.

**Propositions, à confirmer** :

1. Une page déclare ses groupes (première case, nombre de cases) ; les
   cases d'un groupe doivent être voisines et sur le même écran (un
   dessin ne passe pas d'un écran à l'autre).
2. Dessin large de n x 64 - 6 pixels (122 pour 2 cases, 250 pour 4),
   même hauteur de 28 ; les noms restent sous chaque encodeur, la valeur
   en clair à côté de son nom comme aujourd'hui.
3. Enveloppe : poignées carrées aux cassures, comme aujourd'hui, sans
   trait épais ni pointillé par case (le nom sous l'encodeur dit quel
   segment il règle).
4. `LFOn` : ordre des cases `SHP` `PHS` `SPD` `MULT` `MODE` `FADE`, pour
   que `SHP` et `PHS` se touchent.
5. Valeurs jouées (8.D) : le curseur d'enveloppe ou de LFO parcourt le
   dessin large ; un groupe suit la modulation de toutes ses cases.
6. Manuel : planches rejouées par `manual/icones.sh` ; une vignette
   seule d'une case fusionnée sort le dessin large entier.
7. Sur la MK2 (slice 9), mêmes dessins : rien de propre à la fenêtre.

Critère de fin : tests de dessin (un groupe ne déborde pas, noms sous
les encodeurs), planches du manuel rejouées, puis regard de
l'utilisateur à l'écran.

**Posé en codant la 8.F, à confirmer ou retirer** (v0.40.0) :

- **Groupes en plus de ceux du tableau**, trouvés en regardant les
  planches (toujours « tous les doublons ») : `TBL` `POS` et `RAT`
  `DET` sur `OPn`, les 4 cases de `OPnMUT`, `SPD` `MULT` sur `LFOn` ;
  `MRPH` rejoint `CUT` `RES` (groupe de 3).
- **`DRV`, `ENV`, `KEY` du filtre** ne montrent plus la courbe, qu'ils
  ne changent pas : barre pour `DRV`, nœud papillon pour `ENV` et
  `KEY`. `TYP` garde une petite courbe, comme l'icône `TYPE` de la
  Digitakt.
- **Ordre des cases changé** pour qu'un groupe tienne sur un écran :
  `OPn` = `LVL` `TBL` `POS` `PAN` | `RAT` `DET` ; `AMP` = `LVL` seul sur
  l'écran de gauche, `ATK` `DEC` `SUS` `REL` sur celui de droite
  (encodeurs 5 à 8, 3 cases vides à gauche) ; `FILTERn` = `TYP` `CUT`
  `RES` `MRPH` | `DRV` `ENV` `KEY` `ROUT` ; `LFOn` = `SHP` `PHS` `SPD`
  `MULT` | `MODE` `FADE`.
- **Proposition 6 non suivie** : une vignette seule du manuel (une case)
  garde son dessin de 58 pixels et, pour une enveloppe, son segment en
  trait épais. Seules les planches montrent le dessin large.
- La forme d'onde garde ses 58 points ; en large, ils sont reliés.
- `DIST` et `DIST2` de la page `FX` ne sont pas fusionnées : leur place
  dépend du gabarit du patch.

**Pictogrammes des modèles (demande de l'utilisateur du 2026-12-25,
codée le même jour, v0.41.0)** : « trouver ou inventer des icônes
créatives pour les types de résonance, pareil pour la source ». Les
cases `MDL` (`SRC`) et `TYP` (`RESO`) portent un dessin par modèle, le
nom dessous. Révise la proposition 11 de la 8.E. Dessins inventés par le
codeur, à regarder et retoucher par l'utilisateur :

- Source : `KICK` grosse caisse et mailloche, `SNARE` caisse claire et
  baguettes, `HAT` deux cymbales sur leur pied, `GRAIN` trois grains
  sous leur fenêtre, `SWARM` nuée de chevrons, `SPEECH` bulle de parole,
  `NOISE` hauteurs tirées au sort, `PARTICLE` grains épars, `CHORD` trois
  notes sur une portée, `ADDITIVE` harmoniques en barres, `STRING` corde
  tirée par un médiator, `MODAL` cloche, `FM6 A` / `B` / `C` six
  opérateurs en trois piles de deux, deux piles de trois, pyramide (ce
  ne sont pas les algorithmes réels des 3 banques, seulement trois
  dessins distincts), `CHIPTUNE` arpège en marches carrées, `STRING
  MACHINE` clavier et archets.
- Résonateur : `MODAL` plaque et lignes de nœuds, `STRING` corde en deux
  ventres, `SYMPA` une corde jouée et trois qui frémissent, `SYMPA Q`
  cordes et frettes, `FM` onde dont la fréquence respire, `STRING REV`
  corde et traînée.
- `OFF` : pointillé au milieu de la case.

### 8.G : la matrice dans la fenêtre du Mac (cadrée le 2026-12-25)

Exemple : module `MATRIX`, flèche droite : page `MATRIXA`. Les 8 cases
sont les cellules dont la source est `OP 1` (cases 1 à 4, cibles `OP 1`
à `OP 4`) puis `OP 2` (cases 5 à 8). L'encodeur 2 règle la profondeur
de `OP 1` vers `OP 2` ; `Ctrl` + encodeur 2 change son type (`PHASE`,
`SYNC`, `RING`). Page `MATRIXB` : sources `OP 3` et `OP 4`.

Origine : retour d'essai du 2026-12-25, « la matrice, je n'ai pas pu la
tester ». Révise la proposition 7 de la 8.C (« seule `POS` se règle »).

**Arbitré par l'utilisateur le 2026-12-25** : 2 pages de 8 cases, un
encodeur par cellule pour la profondeur, `Ctrl` + encodeur pour le type
(comme pour les effets), sur la matrice de l'emplacement courant.

**Propositions, à confirmer** :

1. « Emplacement courant » : celui que `matrix.position` désigne,
   arrondi à l'entier le plus proche ; la bande du haut l'écrit
   (`MATRIXA 3/8`).
2. Les niveaux de sortie des 4 opérateurs vers le mélange (`out`) : une
   troisième page `MATRIXOUT` de 4 cases.
3. Un emplacement qui cite un préréglage (`"PARA"`, `"HYDRA"`) : dès
   qu'une cellule est touchée, sauver l'écrit en 16 cellules à la place
   du nom du préréglage.
4. Chemin : événement `cell` de l'hôte vers le moteur (emplacement,
   cellule, profondeur, type), appliqué sans verrou comme `param`.
5. Dessin d'une case : le carré de la cellule (taille selon la
   profondeur, motif selon le type, comme dans la grille de `POS`),
   profondeur en centièmes à côté du nom `1>2`.

Critère de fin : tests de façade et d'hôte, aller-retour de sauvegarde,
puis essai à l'oreille par l'utilisateur.

**Arbitré par l'utilisateur le 2026-12-26**, propositions réalignées
sur les slices 14 et 16 :

| Proposition | Retenu |
|---|---|
| 1. emplacement courant | l'emplacement pris le plus proche de `POS`, celui que la frise `A` à `H` du schéma allume ; le bandeau l'écrit (`MATRIXA 3/8`). Pages par flèches haut / bas (inversion de la slice 14) : `MATRIX`, `MATRIXA`, `MATRIXB`, `MATRIXOUT`. Pas de création d'emplacement dans cette slice |
| 2. sorties | page `MATRIXOUT`, 4 cases en fader |
| 3. préréglage touché | sauvé en cellules et sorties à la place du nom du préréglage ; un emplacement non touché garde son écriture |
| 5. écriture | profondeur de 0 à 127 (slice 14.A), et non en centièmes ; case nommée `1>2`, carré de la cellule |

La proposition 4 (chemin) n'a pas été posée à l'utilisateur : choix
technique, pris sur le modèle de la 8.H (« État de la 8.G », point 1).

### État de la 8.G (codée le 2026-12-26, v0.68.0)

Essai dans la fenêtre par l'utilisateur le 2026-12-27 : « essai
fructueux », sans autre détail. Les points posés en codant, plus bas,
n'ont pas été repris un à un.

Fait : `MatrixList::nearest` et rangs `mtx` (`engine/Matrix`) ;
`setMatrix`, `matrixOf` et la sauvegarde d'un emplacement touché
(`engine/Patch`) ; `Synth::setMatrix`, événement `matrix`
(`host/Player`) ; identifiants `icon::matrixFirst` et
`icon::matrixTypeFirst`, pages `MATRIXA`, `MATRIXB`, `MATRIXOUT`,
dessin des cases, bandeau (`engine/Icons`) ; course et gestes
(`host/Facade`) ; `SynthHost::setParam` ; signe `>` dans la police
(`libs` v0.12.0). 375 tests verts (367 + 8 : 1 de matrice, 3 de patch,
4 de façade). Images `14-icone-page-matrixa.svg` et
`14-icone-page-matrixout.svg`.

Vu en capture le 2026-12-26 sur `essais/hydra` : page `MATRIXA`
(bandeau `MATRIXA 1/8`, `1>2` à 127 en cadre, `2>3` à 64 en damier,
les autres en point), page `MATRIXOUT` (`OUT1` à `OUT3` à 127, `OUT4`
à 0), quatre points de page.

Pas vu : un encodeur tourné dans la fenêtre. Les touches tenues
envoyées par AppleScript ne sont pas lues par l'app (elle lit l'état
physique des touches) ; le réglage, le type avec `Ctrl`, le suivi du
schéma et le son ne sont couverts que par les tests de la façade et
du patch. Le chemin de l'hôte (`SynthHost::setParam`, événement
`matrix`) n'a pas de test : l'app n'en a pas.

Posé en codant, à revoir à l'usage :

1. **Chemin** (proposition 4) : comme la source d'une route, pas
   d'événement `cell` à quatre champs. La façade rend un identifiant
   hors table (`matrixFirst` + rang pour profondeur et sortie,
   `matrixTypeFirst` + case pour le type) ; l'hôte l'écrit dans sa
   copie par `setMatrix` et empile un événement `matrix` qui porte
   l'emplacement, pour que le moteur ne le recalcule pas.
2. **Type à l'encodeur** : `PHASE`, `SYNC`, `RING`, bornes aux deux
   bouts, sans boucle (comme la source d'une route). Il se règle même
   sur une case à 0, où il ne se voit pas.
3. **Type d'une case à 0** : ni comparé ni écrit à la sauvegarde ; il
   revient à `PHASE` à la relecture.
4. **Nom long** au bandeau : `OP1>OP2 PHASE=64`, `OP3 OUT=127` ; le
   type n'est écrit que là.
5. **Dessin d'une case** : carré centré, côté de 3 à 25 pixels selon
   la profondeur, plein, cadre ou damier ; un point à 0. Sortie : le
   fader des niveaux.
6. **Défaut** d'une case et d'une sortie : 0. `Retour arrière` +
   encodeur sur `OUT1` coupe la sortie.
7. **Hasard** : il tire les profondeurs des 8 cases de la page,
   épargne les 4 sorties et ne tire pas les types.
8. **État sauvé** (`Ctrl` + `Retour arrière`) : la valeur lue dans
   l'emplacement que la position du patch sauvé désigne ; si `POS` a
   bougé depuis, ce n'est pas le même emplacement.
9. **Entre deux emplacements** : on règle le plus proche, on entend le
   mélange. Le schéma montre le mélange, les pages l'emplacement.
10. **Valeurs jouées** : les pages lisent le patch ; une position
    modulée ne les fait pas bouger.
11. **Patch sans `"matrices"`** : la première retouche sauvée écrit
    une liste d'un emplacement.
12. **Aide de la fenêtre** : `Ctrl: FX / MATRIX type`.
13. **Premier lancement après compilation** : la fenêtre de l'app
    n'est pas apparue en 15 s, deux fois ; le lancement suivant a
    marché. Non expliqué.

Suite : essai à l'oreille par l'utilisateur. Idée 42 de SPEC.md
(matrice à deux niveaux, préréglage par emplacement) : non couverte.

### 8.H : les routes de modulation dans la fenêtre du Mac (cadrée le 2026-12-25)

Exemple : faire ouvrir le filtre 1 par le LFO 2. Module `MOD`, première
page, une case libre (la troisième, route 3). `Ctrl` + encodeur 3 : la
source défile, s'arrêter sur `LFO2`. Geste de destination sur le même
encodeur : passer au module `filter1`, puis au réglage `cutoff`. Sans
touche, l'encodeur 3 monte la profondeur : le filtre bouge sur une note
tenue. `Cmd` + `S` écrit
`{ "source": "lfo2", "dest": "filter1.cutoff", "depth": 0.4 }` en
troisième place de `routes`.

Origine : demande de l'utilisateur du 2026-12-25. Aujourd'hui les
32 routes ne se règlent que dans le fichier JSON ; le moteur les joue
depuis la slice 3.A. Voisine de la 8.G (cellules de la matrice), dont
elle reprend le geste `Ctrl` + encodeur.

**Arbitré par l'utilisateur le 2026-12-25** :

- **Une case par route** : 8 routes par page. Encodeur = profondeur,
  `Ctrl` + encodeur = source.
- **Destination par module puis réglage**, comme `TBL` et ses dossiers :
  un geste fait défiler les réglages du module de la destination
  courante, un autre passe au module voisin. Tout reste sur la page
  `MOD`. 166 réglages continus sont des destinations possibles
  (13 par opérateur x 4 = 52, 6 par filtre x 2 = 12, 6 pour la source,
  6 pour le résonateur, 5 pour l'ampli, 4 par enveloppe x 3 = 12, 3 par
  LFO x 4 = 12, 32 profondeurs de route, 16 pour les effets, 8 macros,
  2 d'accent, 2 de voix, 1 de matrice ; total 166).
- **Les 32 routes, toujours** : 4 pages fixes `MOD1` à `MOD4`
  (4 x 8 = 32). Une route libre est une case vide ; sa place ne bouge
  jamais.

**Propositions 1 à 5 confirmées par l'utilisateur le 2026-12-25** ;
les propositions 6 à 9 restent à confirmer :

1. Gestes de destination : `Alt` + encodeur = réglage voisin dans le
   module de la destination ; `Ctrl` + `Alt` + encodeur = module voisin
   (`Ctrl` change de groupe, comme pour `TBL`). `Alt` tenue coupe
   aujourd'hui l'édition : elle ne la couperait plus que hors du module
   `MOD`. Bornés aux deux bouts, un cran tous les 64 pas.
2. Place du module : `MOD` après `STEPS` et avant `FX` (ordre de la
   table des pads : `ENV`, `LFO`, `MOD`).
3. Retirer une route : ramener sa source à `NONE`, premier cran de la
   liste des sources. La case redevient vide ; sa destination et sa
   profondeur sont oubliées à la sauvegarde.
4. Poser une route : donner une source à une case vide. Elle naît avec
   la destination `op1.level` et une profondeur de 0, donc sans effet
   tant qu'on n'a pas tourné l'encodeur.
5. Destinations proposées au défilement : tous les réglages continus,
   sauf les durées d'enveloppe (une route vers elles est sans effet) et
   la profondeur de la route elle-même. Une route lue du fichier avec
   une telle destination reste affichée et jouée.
6. Dessin d'une case : nom de la source en haut (`LFO2`), destination
   en dessous sur deux lignes courtes (`FILTER1` / `CUT`), barre de
   profondeur partant du milieu, à gauche si négative. La bande du haut
   écrit `MOD1` et les routes montrées (`1-8`).
7. Chemin : événement `route` de l'hôte vers le moteur (rang, source,
   destination), appliqué sans verrou comme `step` ; la profondeur passe
   par `param` (`routeN.depth`), déjà en service.
8. Sauvegarde : dès qu'une source ou une destination a changé, la liste
   `routes` est réécrite en entier, une route libre au milieu en `null`
   (le lecteur l'accepte déjà), les routes libres de fin omises.
9. Profondeur : course continue de -1 à 1, `Maj` pour le réglage fin,
   comme les autres réglages continus.

Hors périmètre : valeurs des macros (`PERF`), courbe ou polarité d'une
route, routes sur la MK2.

Découpe proposée : 8.H.1 moteur et hôte (événement `route`, sauvegarde,
tests) ; 8.H.2 façade (pages `MOD1` à `MOD4`, gestes, tests) ; 8.H.3
dessin des cases et manuel.

Critère de fin : tests de façade et d'hôte, aller-retour de sauvegarde,
puis essai à l'oreille par l'utilisateur.

## Bibliothèque de patchs par instrument (slice 10, cadrée le 2026-12-25)

Exemple : `patches/bass/reese.json`, `patches/acid/diode-303.json`,
`patches/pad/verre.json`. Le bouton `Patch...` de l'app ouvre sur
`patches/`, on y choisit une famille puis un instrument.

Origine : demande de l'utilisateur du 2026-12-25, « un répertoire de
patchs plus riche, classé par instruments thématiques, pas juste des
essais isolés ».

**Arbitré par l'utilisateur le 2026-12-25** : classement **par rôle**,
les essais actuels **à part**.

- Sous-dossiers `bass/`, `acid/`, `lead/`, `pad/`, `keys/` (plucks,
  cloches, orgues), `perc/`, `fx/` (textures, montées).
- Les 74 patchs actuels vont dans `patches/essais/` ; le manuel, les
  tests et la référence de rendus suivent le déplacement.
- Environ 6 patchs neufs par famille. Ils sont écrits sans écoute : la
  slice n'est close qu'après le tri à l'oreille par l'utilisateur.

**Propositions, à confirmer** :

1. Numéro de slice 10 (la 9 reste « deux parties, `mr-brain`, Pi 5 »).
2. Un patch d'instrument cite le terrain du set dans son nom ou dans un
   champ `"tags"` du fichier (`tribe`, `acid`, `dnb`), lu par personne
   pour l'instant.
3. Déplacement des essais et écriture des instruments en deux commits
   distincts ; rendus d'écoute sortis dans `~/Desktop/miss-tables-patchs/`,
   un dossier par famille, la même phrase pour tous à 160 BPM.

**Fait le 2026-12-25 (v0.42.0), posé en codant** :

- 47 instruments : `bass/` 7, `acid/` 6, `lead/` 6, `pad/` 6, `keys/` 7,
  `perc/` 8, `fx/` 7 (liste dans la note 20 du manuel).
- **Tables d'usine seulement** : `tables/tiers/` n'est pas versionné, un
  patch qui cite une banque tierce ne se lirait pas sur une autre
  machine. Les banques tierces restent à exploiter dans des patchs
  personnels.
- **Proposition 2 non suivie** : pas de champ `"tags"` ni de terrain dans
  les noms ; le classement par rôle suffit pour l'instant.
- Niveaux recalés sur la crête mesurée du rendu : `pad/sympathique`
  saturait (résonateur `SYMPA`), ramené à -12,8 dB ; 11 patchs trop
  faibles remontés, 3 trop forts sur un accord baissés. Restent les plus
  faibles : `acid/pli` (-25 dB) et `bass/rolling` (-24 dB).
- Rendus : la phrase de l'outil pour tous, `--acid` pour `acid/`. Les
  basses et les percussions y sont jouées comme des mélodies : à juger
  plutôt dans l'app.
- `loadPatchFile` remonte jusqu'au premier dossier `tables/`.

### Second lot d'instruments (2026-12-25, v0.49.0)

Exemple : `patches/perc/kick-mental.json`, sinus à deux chutes de
hauteur (31 demi-tons en 0,03 s puis 6 en 0,25 s), mutant `DRIVE`,
`DIST` en `HARD` et passe-bas à 4,5 kHz.

Origine : demande de l'utilisateur du 2026-12-25, « rajouter des
patches », avec « creuse bien les kicks genre tribe, mental, hardtek ».

**Arbitré par l'utilisateur le 2026-12-25** : toutes les familles, une
vingtaine de patchs, rangés dans les dossiers de famille existants.

**Fait, posé en codant** :

- 24 patchs, soit 71 instruments : `perc/` 21 (dix kicks, `clap`,
  `rim`, `conga`), `bass/` 10 (`offbeat`, `rumble`, `hardtek`), `acid/`
  8 (`mental`, `tordu`), `lead/` 8 (`stab-rave`, `laser`), `keys/` 8
  (`donk`), `pad/` 7 (`brume`), `fx/` 9 (`alarme`, `vortex`). Compte :
  47 + 24 = 71.
- Les dix kicks sont décrits dans la note 20 du manuel (table : terrain,
  chute, durée, saturation). Tous en sinus + `DIST`, sans le modèle
  `KICK` de Plaits, pour que la chute et la queue se règlent par les
  enveloppes ; `voice.pitch` à -12 et `MONO`, comme `kickbass`.
- Tables d'usine seulement, comme le premier lot.
- Écrits sans écoute. Crêtes mesurées au rendu (x2, phrase de l'outil) :
  de -20,7 à -10,9 dBFS, dans la fourchette du premier lot ;
  `pad/brume` baissé (`amp.level` 0,5 à 0,3 : -8,5 à -12,9 dBFS),
  `fx/vortex` remonté (-34,0 à -20,7 dBFS : source montée de deux
  octaves, passe-bande à 1 500 Hz).
- La réverbe d'une case est un envoi vers le bus, placé après `DIST` :
  pas de rumble « réverbe puis saturation » dans un patch ;
  `bass/rumble` l'approche par une saturation coupée à 160 Hz.

**Reste** : tri à l'oreille par l'utilisateur, dans l'app.

### Lot `exp/` et changement de patch au clavier (2026-12-25)

Exemple : `patches/exp/maree.json`, trois emplacements de matrice (côte
à côte, deux anneaux, chaîne) parcourus par un LFO lent, sur les tables
`ocean-swift-synthesis/crossing-things-3`, `philippe-favre/tones-tones-26`
et `emu/vintage-synths-fm2000-otherworld`.

Origine : demande de l'utilisateur du 2026-12-25, « des instruments à
tonalité chaude, très expérimentaux, en utilisant la matrice et les
tables tierces », et « changer de patch avec les flèches du clavier ».

**Arbitré par l'utilisateur le 2026-12-25** : geste `Ctrl` + flèches ;
changer de patch sans sauver (les retouches sont perdues) ; nouveau
dossier `patches/exp/` ; premier lot de 8.

**Posé en codant, à confirmer** :

- `Ctrl` + haut / bas : patch voisin du dossier, ordre alphabétique, en
  boucle. `Ctrl` + gauche / droite : premier patch du dossier voisin
  (l'utilisateur a choisi le modificateur, pas le rôle des deux axes).
- macOS réserve par défaut `Ctrl` + flèches à Mission Control
  (Réglages Système, Clavier, Raccourcis clavier, Mission Control) :
  tant que ces raccourcis sont cochés, l'app ne reçoit pas les touches.
  Constaté à l'essai du 2026-12-25 (« Ctrl + flèche ne marche pas »,
  raccourcis actifs sur le Mac de l'utilisateur) : `Alt` + flèches fait
  le même geste, `Ctrl` reste accepté. À essayer.
- Choix des tables : mesure de chaque table de `tables/tiers/` hors
  `akwf` (235 tables de 4 à 256 cycles lisibles) : centre de gravité du
  spectre en rang d'harmonique et chemin parcouru d'un cycle à l'autre.
  Retenues, les tables graves qui bougent : `tnmg/spectra-voice`,
  `emu/vintage-synths-fm2000-otherworld` et `-string`, `emu/oneshot-ep`,
  `emu-vsco/string-sus-harp`, `a-liv/droplet-droplet-1`,
  `a-liv/tape-wave-tape-wave-3`, `a-liv/crust-pd-*`,
  `a-liv/crust-wave-crust-wave-9` et `-10`,
  `philippe-favre/resonances-resonance-35` et `tones-tones-26`,
  `ocean-swift-synthesis/crossing-things-3`.
- Les 8 patchs du premier jet : `braise` (nappe-drone), `tourbe`
  (basse liée), `vitrail` (touches), `larsen` (lead en sync), `maree`
  (nappe à trois câblages), `bugle` (cuivre mou), `ronron` (drone en
  anneau lent), `chaman` (voix, filtre `Vowel`, cordes sympathiques). Chacun a une
  liste de 2 ou 3 matrices ; la pression, la molette, la vélocité ou un
  LFO lent promène `matrix.position`.
- Écrits sans écoute. Mesure des rendus (x2, phrase de l'outil) : crête
  0,16 à 0,38 ; part d'énergie au-dessus de 2 kHz : `bugle` -15 dB,
  `vitrail` et `larsen` -25 dB, `tourbe` -34 dB, `maree` -40 dB,
  `braise` et `chaman` -42 dB, `ronron` -49 dB.
- `tables/tiers/` est hors git : ces patchs ne se chargent pas sur une
  machine qui n'a pas les banques.

**Retour d'écoute du 2026-12-25** : « pas mal » ; `ronron` et `tourbe`
« pas terribles », retirés. Inspiration donnée par l'utilisateur : le
tutoriel « ASM Hydrasynth: Experimental Sound Design Tutorial » de Sarah
Belle Reid (https://www.youtube.com/watch?v=Nx9y7bwjhvA), cinq
techniques résumées par lui. Quatre patchs en sont tirés (lot à 10) :

| Technique de la vidéo | Dans miss-tables | Patch |
|---|---|---|
| 1. réinjection dans les mutants, en série et croisée | cases croisées 1 > 2 et 2 > 1, diagonale, mutant `FOLD` dans la boucle, ratios bas, profondeurs faibles | `boucle` |
| 2. hasard tiré une fois par note | 4 LFO `random` en `HLD`, vitesses différentes, vers positions de table, `matrix.position`, cutoff, panoramiques | `loterie` |
| 3. LFO à pas en séquenceur | approché : LFO `square` en `TRG` vers `opN.ratio` (profondeur 0,5 / 31,75 : la note et son octave), deux cadences (4 et 3 par mesure) | `carillon` |
| 4. enveloppe redéclenchée par un LFO | approché : LFO `saw` en `TRG` vers le cutoff d'un `LP Gate` ; la pression accélère le LFO et réduit la route | `rebond` |
| 5. unisson détourné | pas d'unisson dans le moteur ; un accord donne déjà une valeur de hasard par voix | aucun |

**Ce que la vidéo demande et que le moteur n'a pas** (non cadré, à
arbitrer) : forme de LFO à pas avec écarts en demi-tons (technique 3),
déclenchement d'une enveloppe par un LFO (technique 4), unisson
(technique 5, déjà en question ouverte).

## Patchs (arbitré le 2026-12-23)

**Patch et projet (arbitré le 2026-12-23).** Le patch porte le son
d'une partie : opérateurs, matrices, filtres, modulation, macros,
gabarit d'inserts et niveaux d'envoi. Le projet porte ce qui est commun
ou relève du jeu : réglages du delay et de la reverb du bus, `LINK`,
split, choix du patch de chaque partie. `LINK` et le split sont des
comportements de `mr-brain` : ils vivent dans son état de projet, pas
dans le moteur.

Un fichier JSON par patch, dans le dépôt (`miss-tables/patches/`),
versionné par git. Les paramètres y sont écrits par leur nom déclaré
par les blocs, pas par leur position : ajouter un traitement ne casse
pas les patchs existants. Les tables d'onde ne sont pas dans le patch,
qui les cite par leur nom.

## Slice 11 : LFO à pas (cadrée et arbitrée le 2026-12-25, 11.A et 11.B codées le 2026-12-25)

Exemple : `"steps": { "lfo1": [0, 7, 12, 3] }`, `lfo1.shape` à `step`,
route de `lfo1` vers `op1.pitch` à 0,5 : la touche tenue fait jouer à
`OP 1` la note, sa quinte, son octave, sa tierce mineure, en boucle.

Origine : technique 3 du tutoriel Hydrasynth de Sarah Belle Reid (voir
« Lot `exp/` »), demande de l'utilisateur du 2026-12-25 (« on code lfo à
pas »).

**Arbitré par l'utilisateur le 2026-12-25** :

1. Nouveau réglage `opN.pitch` (-24 à 24 demi-tons) : une séquence par
   opérateur, comme dans la vidéo.
2. Un pas s'écrit en demi-tons, -24 à 24 ; le LFO sort pas / 24 ; une
   route de profondeur 0,5 vers une hauteur donne les demi-tons exacts.
3. Un cycle du LFO = toute la liste.
4. Périmètre : fichier du patch, vignette, et édition des pas dans l'app.

**Découpage** : 11.A moteur, patch, vignette (faite) ; 11.B édition des
pas dans l'app (codée, voir « 11.B » plus bas).

**Posé en codant la 11.A, à confirmer** :

- 64 pas au plus ; pas de fondu ni de glissement entre deux pas.
- Un LFO en `step` sans liste rend 0.
- `opN.pitch` en fin des réglages d'opérateur, case `PIT` (7e) de la
  page `OPn`, dans le groupe de `RAT` et `DET`.
- `opN.pitch` suivi à l'échantillon pour un LFO rapide, comme
  `voice.pitch`. Sous 20 Hz, la hauteur change par bloc (1,33 ms).
- `updatePatchJson` garde l'objet `steps` tel qu'il est dans le fichier.
- Vérifié : 7 tests ; 9 rendus de `patches/exp/` identiques à l'octet
  avant et après (aucun patch existant n'emploie ces réglages).
- Non traités : déclenchement d'une enveloppe par un LFO (technique 4),
  unisson (technique 5).

### 11.B : édition des pas dans l'app (arbitrée et codée le 2026-12-25, v0.48.0)

Exemple : `lfo2.shape` à `step`, page `LFO2`, encodeur 7 (`LEN`) monté à
12 ; flèche bas, le module `STEPS` montre `STEP2 1-8` ; l'encodeur 2
monté de 7 crans écrit `+7` au pas 2 ; flèche droite, `STEP2 9-16`, les
pas 13 à 16 sont vides. `Cmd` + `S` écrit `"steps": { "lfo2": [0, 7, ...] }`.

**Arbitré par l'utilisateur le 2026-12-25** :

1. Les pages de pas sont dans un module `STEPS` à part, après `LFO`
   (15 modules), pas dans le cycle des pages `LFO1` à `LFO4`.
2. Le nombre de pas se règle par une case `LEN`, 7e de la page `LFOn`,
   1 à 64, un cran par pas. Un pas ajouté vaut 0 ; raccourcir garde les
   valeurs en mémoire le temps de la session, le fichier n'écrit que les
   pas comptés.
3. Un pas tourne par demi-ton entier ; `Maj` tenue : par centième de
   demi-ton.

**Posé en codant, à confirmer** :

- Le module `STEPS` ne montre que les LFO en forme `step`, et pour
  chacun autant de pages de 8 que sa liste en demande (12 pas : 2
  pages ; pas de liste : 1 page vide de pas). Aucun LFO en `step` : une
  page `STEPS` à 8 cases vides. `Facade::follow(patch)` tient ces pages
  à jour ; la fenêtre l'appelle à chaque passage (30 Hz).
- Une case au-delà du nombre de pas se dessine vide (`--`) et son
  encodeur ne fait rien.
- Case d'un pas : barre depuis la ligne du zéro, pleine hauteur à +/- 24 ;
  valeur en clair (`+7`, `+7.25`) ; nom = rang du pas. En jeu, la
  vignette du pas que le LFO joue est inversée.
- `LEN` s'affiche sur la page de tout LFO, en `step` ou non. Un LFO sans
  liste montre 0 ; l'app ne ramène pas une liste à 0 pas.
- Réglage fin : un centième tous les 8 pas bruts d'encodeur (un
  demi-ton en 800 pas bruts, 3,3 s touche tenue). Un cran entier
  repart du demi-ton le plus proche.
- Rangs : les pas suivent les réglages du bus (`icon::stepFirst`),
  hors de la table des paramètres, comme le bus. `Synth::setStep` et
  l'évènement `step` de l'hôte portent le changement au fil audio, par
  partie ; les voix qui sonnent l'entendent aussitôt.
- Sauvegarde : `updatePatchJson` réécrit la liste d'un LFO quand elle
  diffère de celle du fichier, au centième de demi-ton, un pas entier
  sans virgule ; une liste non touchée reste telle qu'écrite.
- `Ctrl` + encodeur sans effet sur un pas.
- Vérifié : 7 tests, 294 verts ; l'app se construit. Jamais essayé dans
  la fenêtre ni écouté.
- Non traités : pages de pas dans l'outil `miss-tables-icons` et images
  du manuel ; pas copiés, décalés ou tirés au hasard ; édition à la MK2.

## Slice 12 : tables de fichier à l'encodeur TBL (arbitrée et codée le 2026-12-25, v0.50.0)

Demande de l'utilisateur : l'encodeur `TBL` ne parcourait que les tables
déjà en mémoire ; il doit parcourir aussi le dossier `tables/`.

Constat : 4 826 fichiers WAV dans `tables/tiers/`, dont 4 358 à plat
dans `akwf/`. À un cran toutes les 0,27 s, une liste unique se traverse
en 4 826 x 0,27 = 1 303 s, soit 22 minutes. La banque gardait 256 tables
par lancement sans jamais en retirer : 256 - 10 d'usine = 246 tables
parcourues l'auraient remplie.

Arbitré par l'utilisateur le 2026-12-25 :

- **Parcours par dossier** : `TBL` reste dans le dossier de la table
  courante, `Ctrl` + `TBL` change de dossier.
- **Retirer les tables inutilisées** plutôt que d'agrandir la banque.
- **Un fichier illisible est sauté**, sans message.
- **akwf rangé en sous-dossiers et trié** ; le tri est confié à Claude
  (« il y a plein de fichiers inutiles, tu peux faire un tri
  toi-même »).

Posé en codant, sans confirmation :

- **12.A** : `tables/` et `tables/tiers/` forment un seul espace de
  noms ; un dossier dont le nom commence par `_` ou `.` est ignoré ; le
  parcours est borné aux deux bouts (pas de boucle, comme les autres
  réglages à choix) ; `Ctrl` + `TBL` avance d'un dossier par cran et
  pose sa première table ; les noms du dossier ne sont relus que quand le
  dossier `tables/` change (un fichier ajouté en cours de session n'est
  vu qu'au lancement suivant). La case `TBL` écrit le nom de la table
  sans son dossier, ses 9 derniers caractères s'il est long ; le dossier
  n'est écrit nulle part.
- **12.B** : est « inutilisée » une table de fichier que ni le patch de
  la partie 1 ni celui de la partie 2 ne citent dans un `opN.table`. Le
  retrait est fait par l'app, au passage du minuteur de la fenêtre (30
  fois par seconde), sous le verrou qui tient le moteur à l'arrêt, et
  seulement quand le moteur lui-même ne cite plus l'indice (le réglage
  en file a été appliqué). Les voix oublient le cycle calculé depuis la
  table retirée. Une table revisitée est relue du disque. Une table
  citée par une liste de formes est copiée dans le patch : elle ne
  retient pas la banque.
- **12.C** : règle du tri d'akwf (`tools/akwf_tri.py`, numpy) :
  - timbre d'un fichier = niveaux de ses 64 premiers harmoniques,
    phases ignorées ;
  - doublon : cosinus de plus de 0,9995 avec un fichier déjà gardé ;
  - un sous-dossier par famille, d'après le nom du fichier
    (`violin-0014.wav` va dans `akwf/violin/`) ; les formes de base et
    leurs versions réduites en bits dans `akwf/bits/` ;
  - 64 tables au plus par dossier (64 x 0,27 s = 17 s de parcours), les
    plus différentes entre elles (chaque choix est le plus éloigné de
    ceux déjà pris) ;
  - les 2 011 fichiers sans nom de famille : 256 gardés, en quatre
    dossiers `akwf/divers-1` à `divers-4`, du plus sombre au plus
    brillant ;
  - rien n'est supprimé : les écartés vont dans
    `tables/tiers/_akwf-ecartes/`, que le parcours ignore.

Résultat du tri : 4 358 fichiers, 1 710 gardés dans 53 dossiers, 2 648
écartés (695 doublons de timbre, 1 953 en surplus de leur famille ;
695 + 1 953 = 2 648). Aucun patch ne citait de table d'akwf.

État : 298 tests verts. Jamais essayé dans la fenêtre, tri jamais
écouté.

## Slice 13 : machines `FM DRUM` et `SWARMER` (cadrée, revue et arbitrée le 2026-12-25 ; 13.A à 13.E codées, la suite de la 13.B et la 13.E le 2026-12-26)

D'où ça vient : la veille [DIGITONE.md](DIGITONE.md) (manuel du
Digitone II OS 1.12, vidéos d'Elektron, de loopop, de J5 Music) et ses
« Arbitrages du 2026-12-25 ».

### Arbitré par l'utilisateur le 2026-12-25

- De vrais moteurs, pas des façades : `FM DRUM` et `SWARMER`, au plus
  près du Digitone II. `FM TONE` et `WAVETONE` restent aux opérateurs et
  à la matrice.
- Une machine est un modèle de plus de la famille `SRC`, élargie. Les
  4 opérateurs restent à côté.
- Les kicks actuels sont jugés médiocres : le `FM DRUM` doit apporter
  balayage, repli, bruit et transitoire.
- Écrans et gestes repris du Digitone. `LVL` en dernière case. Une page
  du Digitone se pose telle quelle : rangée du haut sur l'écran gauche
  de la MK2, rangée du bas sur l'écran droit.

### Exemple

Patch `kick-fm` : `source.model` = `FM DRUM`, opérateurs à zéro. Le
module `SRC` montre 5 pages : `FM DRUM 1/4` à `4/4`, rangées comme sur
le Digitone, puis la page commune. Page 1, écran gauche : `TUNE`,
`STIM`, `SDEP`, `ALGO` ; écran droit : `OP.C`, `OP.AB`, `FDBK`, `FOLD`.
On tourne `SDEP` : le bandeau écrit `Sweep Depth=41`, la valeur
remplace le nom sous le dessin, le dessin suit. Le patch pose
`amp.sustain` à 1 et un `amp.release` plus long que la chute du corps :
une note de 50 ms déclenche un kick qui sonne jusqu'au bout de sa chute.

### Découpage

| Sous-slice | Contenu | Version |
|---|---|---|
| 13.A | prise à machines dans le moteur : réglages élargis, porte | mineure |
| 13.B | pages par modèle dans `host/Facade`, l'app et les vignettes | mineure |
| 13.C | machine `SWARMER` | mineure |
| 13.D | machine `FM DRUM` | mineure |
| 13.E | lot de patchs (kicks, caisses, charleys, nappes d'essaim), chapitre du manuel | mineure |

`SWARMER` avant `FM DRUM` : 8 réglages sur une page, il éprouve la prise
à moindre coût. L'enveloppe propre, d'abord prévue en 13.A puis en 13.D,
est écartée (arbitrage du 2026-12-25) : les deux machines passent par
l'ampli de la voix, comme sur le Digitone.

### 13.A : prise à machines

1. **32 cases de réglage par source** au lieu de 4 : `source.m1` à
   `source.m32`, de 0 à 1. Les 4 réglages actuels (`harmonics`,
   `timbre`, `morph`, `aux`) deviennent les cases 1 à 4 et gardent leur
   nom dans les patchs. 4 x 8 = 32 : la taille d'une machine du
   Digitone. Le fondu entre les deux sorties du modèle, que règle
   aujourd'hui `source.aux` hors du modèle, ne vaut que pour les
   modèles de Plaits : pour une machine, la case 4 est une case comme
   les autres.
2. **Une machine déclare chaque case dont elle se sert** : nom de patch
   (unique dans la machine, en minuscules), nom court (4 lettres,
   5 avec un point : `M.OCT`, `OP.AB` ; sous le dessin), nom long
   (bandeau), plage affichée,
   valeur par défaut, nombre de crans si c'est un choix, place (page,
   encodeur). `BlockInfo` porte déjà un libellé par réglage : il est
   étendu, pas remplacé.
3. **`TUNE` est `source.pitch`** : pas de case dépensée pour la hauteur.
   `source.level` reste le niveau de la source.
4. **Dans le patch, un réglage de machine s'écrit par son nom de
   patch** : `"source.sdep": 0.32`, résolu par la table de la machine.
   `source.model` est lu avant les autres réglages de la source, quel
   que soit l'ordre des clés. Le nom court ne suffit pas (`FM DRUM` a
   trois `DEC`, deux `RATIO`, deux `END`, deux `MOD`) : la lettre de
   l'opérateur est accolée (`source.deca`, `source.decb`, `source.dec`
   pour le corps). À la lecture, `source.m7` et, pour les cases 1 à 4,
   `source.harmonics` à `source.aux` restent acceptés. À l'écriture,
   une seule forme : le nom de patch pour une machine, les quatre noms
   actuels pour un modèle de Plaits. Une route désigne sa destination
   de la même façon. *(confirmé le 2026-12-25)*
5. **Changer de modèle à l'encodeur `MDL` remet les cases aux défauts
   du nouveau modèle** (une case n'a pas le même sens d'une machine à
   l'autre). C'est un geste de la façade, pas une règle du moteur : la
   lecture d'un patch ne remet rien à zéro ; une case absente du patch
   prend le défaut de la machine. D'un modèle de Plaits à un autre,
   les réglages sont gardés, comme aujourd'hui. *(confirmé le
   2026-12-25)*
6. **Modulation** : les 32 cases sont des destinations comme les autres,
   relues par bloc. Une route garde sa case quand le modèle change,
   comme sur le Digitone (« SYN, encodeur A, page 1 »). Une case à
   crans (`ALGO`, `M.OCT`, `NRST`, `NRM`) est une destination elle
   aussi, comme sur le Digitone ; une scène ne l'interpole pas, elle
   saute. *(confirmé le 2026-12-25)* La slice 8.H compte 166 destinations ; avec
   32 - 4 = 28 cases de plus, 194. Le module `MOD` y affiche le nom
   court de la case pour le modèle en place.
7. **Porte** : la machine reçoit la note tenue et son relâchement, pas
   seulement la frappe.
8. **Pas d'enveloppe propre** (arbitré le 2026-12-25) : toute machine
   passe par l'ampli de la voix, comme les modèles de Plaits et comme
   sur le Digitone. La fin de voix reste celle de l'ampli.
9. **Cadence inchangée** : 48 kHz par tranches de 16, hors
   suréchantillonnage, comme Plaits. Le repliement de la FM et du repli
   est à écouter ; un suréchantillonnage x2 interne à la machine est la
   parade prévue.
10. Les 17 modèles de Plaits ne changent pas : mêmes sons, mêmes patchs,
    rendus de référence identiques (critère de la 13.A). Ces rendus
    n'existent pas encore dans `tests/engine/SourceTest.cpp` : ils sont
    produits avant de toucher au moteur, premier pas de la 13.A.

#### État de la 13.A (codée le 2026-12-25, v0.51.0)

Fait : les 10 points, sauf le geste `MDL` du point 5 (voir plus bas).
307 tests verts (298 + 9). Critère du point 10 tenu : 34 empreintes
(17 modèles en x1 et x2) relevées avant la modification et inchangées
après ; 620 rendus (155 patchs en x1, x2, x4 et `--acid`) identiques à
l'octet avant et après.

Où : `engine/Block.h` (`CaseInfo`, `BlockInfo::cases`, `checkCases`,
`caseStep`), `engine/Source.h` (`Frame::gate`, `Frame::cases`,
`sourceInfo`, espace `srccase`), `engine/Params.h`
(`param::srcCaseFirst`, `ofSourceCase`, `isSourceCase`),
`engine/Patch.cpp` (lecture et écriture des noms de case).

Posé en codant, à confirmer :

1. **La place donne la case** *(arbitré le 2026-12-25 : « coller au
   Digitone » ; v0.51.1, remplace « le rang de la déclaration donne la
   case » de la v0.51.0)*. Page 1 encodeur A = case 1 (`source.m1`),
   page 2 encodeur A = case 9, page 4 encodeur H = case 32. Une route
   vers `source.m2` vise donc « page 1, encodeur B » quel que soit le
   modèle : `SWRM` sur `SWARMER`, `STIM` sur `FM DRUM`. `SWARMER`
   occupera les cases 2 à 8. La place de `TUNE` (page 1, encodeur A),
   réglé par `source.pitch`, reste une case vide pour ces deux
   machines ; sur un modèle de Plaits, les cases 1 à 4 sont les
   encodeurs A à D de sa page.
2. **Valeur d'une case dans le patch : toujours de 0 à 1**, y compris
   pour une case à crans (`"source.moct": 0.5`), et pas la valeur
   affichée (0 à 127, 0 / -1 / -2). Les crans partagent la course en
   parts égales (`caseStep`).
3. **Une place sans déclaration** est une case dont la machine ne se
   sert pas : elle vaut 0 par défaut et s'écrit `source.mN`.
4. **Noms refusés à une machine** : `model`, `pitch`, `level`, les
   quatre noms de Plaits, `m1` à `m32` ; minuscules et chiffres
   seulement (`moct`, pas `m.oct`).
5. **Une case citée deux fois** dans un patch (`source.m1` et
   `source.harmonics`) est une faute (`PatchError`), pas « la dernière
   l'emporte ».
6. **Sauver après un changement de modèle** où une machine est en jeu :
   toutes les clés de case du texte sont retirées, puis chaque case qui
   diffère du défaut du nouveau modèle est écrite sous son nom. D'un
   modèle de Plaits à un autre, rien ne change : seules les cases
   modifiées sont écrites.
7. **Ordre des paramètres** : `source.level` vient après les 32 cases
   dans la table (les indices ne sortent pas du processus).

Reporté :

- **Geste `MDL`** (point 5) : le moteur donne le défaut d'une case par
  modèle (`srccase::def`), la façade ne remet encore rien aux défauts.
  `Facade::turn` rend un seul changement par cran et il en faut 33 ;
  sans machine dans la table le geste ne changerait rien d'observable.
  À faire en 13.B, avec les pages par modèle.
- **Scène qui saute une case à crans** (point 6) : pas de scènes dans le
  moteur ; `CaseInfo::steps` porte l'information.
- **Lecture et écriture d'un patch de machine de bout en bout** : les
  règles sont essayées sur une machine d'essai (noms, défauts, porte,
  case 4), pas par `parsePatch`, qui ne connaît que la table en
  service. À essayer avec `SWARMER` en 13.C.
- Charge non mesurée au banc (32 valeurs copiées par voix et par bloc).
- Les empreintes sont relevées sur Mac (arm64, clang) : à relever de
  nouveau sur le Pi 5, où la bibliothèque mathématique peut différer
  d'un dernier bit.

### 13.B : pages par modèle

1. **Les pages du module `SRC` dépendent du modèle** : 1 à 4 pages de
   machine, puis la page commune `SRC` (`MDL`, puis `LVL` en dernière
   case). Un modèle de Plaits a une page (`HARM`, `TIMB`, `MRPH`, `AUX`,
   sous leurs libellés propres, enfin affichés). Changer `MDL` change
   le nombre de pages : la façade reste sur la page commune, comme le
   module `STEPS` garde sa page quand le patch change.
2. **Titre** `FM DRUM 2/4` et **points de page** au bord droit de
   l'écran droit, le point courant en carré.
3. **Encodeur touché** : nom long et valeur dans le bandeau, valeur à la
   place du nom court sous le dessin, retour au nom au relâchement.
4. **Pictogrammes** livrés avec la machine, dans le vocabulaire relevé
   (DIGITONE.md, « Vocabulaire des pictogrammes ») : fader de niveau,
   pilule d'interrupteur, cadran, valeur encadrée à lettre d'opérateur,
   forme d'onde réelle, mini-schéma d'algorithme. Dessins larges :
   `DEC END` de chaque opérateur, `BASE WDTH`, `DET MIX` (les sept
   barres).
5. **Case sans réglage : vide**, sans cadre. Le cadre en pointillé garde
   son sens actuel (« au neutre »). *(confirmé le 2026-12-25)*
6. Les autres modules ne bougent pas dans cette slice (`LVL` y reste en
   première case jusqu'à la slice 14, qui les réaligne). *(confirmé le
   2026-12-25)*

#### État de la 13.B (socle codé le 2026-12-25, v0.52.0)

Fait : point 1 (pages selon le modèle, façade qui reste sur la page
commune), titre `FM DRUM 2/4` du point 2, point 6, et le geste `MDL`
reporté de la 13.A. 312 tests verts (307 + 5), 620 rendus identiques.
Jamais essayé dans la fenêtre.

Posé en codant, à confirmer :

1. **Page commune** : `MDL` en A, `PIT` en B, `LVL` en H. `PIT`
   disparaît de la page commune quand le modèle porte `TUNE` sur sa
   page (les deux machines).
2. **`TUNE`** se pose en page 1 encodeur A d'une machine dès qu'elle n'y
   déclare pas de case, sans déclaration de sa part.
3. **Titre** : `n/N` compte les pages de la machine sans la page
   commune, y compris pour une seule page (`SWARMER 1/1`). La page d'un
   modèle de Plaits porte son nom seul (`KICK`).
4. **Libellés de Plaits** écrits en entier sous le dessin (`ATTACK`,
   `INVERSION`), pas ramenés à 4 lettres.
5. **Sur quelle page rester** quand les pages changent : la page
   commune si on y était ; sinon la page de même rang, ou la dernière
   avant.
6. **Case à crans** : dans le patch, le cran k de n vaut k / (n - 1)
   (0, 0,5, 1 pour `M.OCT`).
7. **Pictogrammes par libellé** (demande de l'utilisateur le
   2026-12-25 : les barres étaient « trop basiques », prendre chez
   Elektron). Dix dessins du vocabulaire du Digitone (`icon::Sign`),
   choisis par le libellé de la case : `DECAY` est une pente de chute
   sur tous les modèles, la quatrième case d'un modèle de Plaits (fondu
   de ses deux sorties) est le curseur entre deux bornes. Un libellé
   hors vocabulaire (`CHORD`, `INVERSION`, `MATERIAL`...) prend le
   cadran. La table des libellés est dans `engine/Icons.cpp` ; les
   machines y ajouteront les leurs (`DEC`, `NLEV`, `GRAN`, `DET` y sont
   déjà). Regardé en aperçu sur sept modèles, pas dans la fenêtre.
8. **Valeur en clair de 0 à 127** pour les cases d'un modèle de Plaits ;
   celle d'une machine sur sa plage affichée.

Note de l'utilisateur du 2026-12-25, « peut-être structurante » : sur
les Elektron, les plages de réglage sont souvent de 0 à 127 ou de -64
à 63. Appliqué ici à l'affichage des cases de la source seulement (le
patch garde ses valeurs de 0 à 1). À arbitrer pour la slice 14 :
étendre cet affichage aux autres modules (niveaux, profondeurs,
panoramiques en -64 à 63), et décider si le patch reste en unités
propres (0 à 1, secondes, Hz) ou passe lui aussi en pas de 0 à 127.

Reste de la 13.B au 2026-12-25 (fait le 2026-12-26, voir « Suite de la
13.B » plus bas) : points de page (point 2), encodeur touché (point 3),
pictogrammes (point 4, livrés avec chaque machine : ceux de `SWARMER`
faits en 13.C, ceux de `FM DRUM` en 13.D),
case vide sans cadre (point 5 : une case vide écrit encore `--`).
Non essayé faute de machine dans la table : cran d'encodeur sur une
case à crans et retour aux défauts de bout en bout (règles essayées à
part : `caseStep`, `caseValue`, `srccase::resets`).

#### Suite de la 13.B (codée le 2026-12-26, v0.55.0)

Fait : points de page (point 2), encodeur touché (point 3), case sans
réglage vide (point 5). 333 tests verts (330 + 3). Regardé en aperçu
(`miss-tables-icons`, pages 1 et 2 de `FM DRUM` et page commune), jamais
essayé dans la fenêtre. Les 620 rendus de référence n'ont pas été
rejoués : le moteur n'est pas touché.

Où : `engine/Icons` (`icon::Marks`, `longName`, `valueText`, dernier
argument de `drawPage`), `host/Facade` (`marks`, `touch`, `release`),
`app/MainComponent` (touche tenue = encodeur touché), `tools/Icons.cpp`.

Posé en codant, à confirmer :

1. **Points de page** : dans les 3 colonnes libres à droite de la
   dernière vignette, centrés sur la hauteur des vignettes, 5 pixels
   d'un point au suivant ; un point = 1 pixel, le courant = carré de
   3 x 3. Un point par page que `stepPage` parcourt, page commune
   comprise : 5 pour `FM DRUM`, 2 pour `SWARMER` et pour un modèle de
   Plaits, aucun pour `OFF` (une seule page).
2. **Bandeau** : `NOM LONG=valeur` en capitales, à la place du nom du
   patch (écran droit, calé à droite), comme sur le Digitone. La police
   n'a pas de minuscules ; le signe `=` y est ajouté (`libs` 0.11.0).
3. **Noms longs** : le titre déclaré par la machine (`Sweep Depth`) ;
   `TUNE` ; `PITCH`, `MODEL`, `LEVEL` pour la page commune ; pour un
   modèle de Plaits, son libellé, déjà écrit en entier. Les autres
   modules reçoivent les leurs en 14.A.
4. **Valeur sous le dessin** : calée à gauche, à la place du nom ;
   la valeur d'ordinaire écrite à droite du nom s'efface le temps du
   geste (elle serait écrite deux fois).
5. **Dans la fenêtre du Mac**, la règle de la 14.A est prise dès
   maintenant : touché = tourné, retour au nom 1 s après le dernier
   pas (30 passages du timer). Une touche tenue sur une case en butée
   compte comme touchée.
6. **Un seul encodeur touché à la fois** : le dernier tourné. Changer
   de module ou de page relâche.
7. **Cadre réservé au module `SRC`** (`Facade::marks` rend un cadre
   vide ailleurs) : la 14.A l'ouvre aux autres modules.
8. **Case vide sur toutes les pages**, pas seulement celles de `SRC` :
   `--` disparaît partout (le point 6 du cadrage, « les autres modules
   ne bougent pas », visait l'ordre des cases). Un pas de LFO au-delà
   du nombre de pas garde `--` : la case a un réglage, hors de la
   liste. Dix images du manuel réexportées.
9. **`page:SRC`** de `miss-tables-icons` tire la page commune du modèle
   du patch : le constat de la 13.D (`PIT` montré pour une machine) est
   clos.

Essai dans la fenêtre par l'utilisateur le 2026-12-26 : concluant
(points de page, encodeur tourné, case vide). La 13.B est close.

### 13.C : `SWARMER`

Une page, celle du Digitone.

| Enc. | Court | Long | Plage | Défaut |
|---|---|---|---|---|
| A | `TUNE` | Tune | `source.pitch`, demi-tons | 0 |
| B | `SWRM` | Swarm Waveform | 0 à 127 : sinus 0, triangle 40, scie 80, carré 120, fondus entre eux | 80 |
| C | `DET` | Swarm Detune | 0 à 127 | 64 |
| D | `MIX` | Swarm Mix | 0 à 127 ; 0 = principal seul | 100 |
| E | `M.OCT` | Main Octave | 0, -1, -2 | 0 |
| F | `MAIN` | Main Waveform | comme `SWRM` | 80 |
| G | `ANIM` | Swarm Animation | 0 à 127 | 0 |
| H | `N.MOD` | Noise Modulation | 0 à 127 | 0 |

Dans la liste `MDL`, `SWARMER` voisine avec le modèle `SWARM` de Plaits
(essaim de grains, autre principe) : les deux noms sont gardés.

Choix maison, le Digitone ne les documente pas (à régler à l'oreille) :

- Un pas de 40 par forme d'onde (0, 40, 80, 120) : déduction du relevé,
  aucune valeur lue sur le triangle ni sur la scie. De 120 à 127, le
  carré est tenu.
- 1 oscillateur principal + 6 désaccordés en 3 paires symétriques,
  écarts inégaux d'une paire à l'autre ; `DET` à fond = un demi-ton pour
  la paire la plus large ; course douce jusqu'à 64, franche au-delà.
- Phases de départ au hasard pour l'essaim, remise à zéro pour le
  principal.
- `ANIM` : 3 LFO cachés, un par paire, de vitesses différentes et non
  multiples (ordre de grandeur 0,3 à 1 Hz), qui écartent et resserrent
  la paire.
- `N.MOD` : un bruit passe-bas par oscillateur de l'essaim, sur sa
  hauteur.
- Ondes lues dans une table d'usine à 4 cycles par le lecteur de tables
  du moteur (bande limitée déjà faite), pas de nouvel oscillateur.
- Sortie au centre, comme toute source.

#### État de la 13.C (codée le 2026-12-25, v0.53.0)

Fait : la machine (`engine/blocks/Swarmer.cpp`, dernière de la table
des sources, `src::swarmer`), sa page, ses dessins, et les quatre
points sur `TUNE` demandés le 2026-12-25. 321 tests verts (313 + 8) ;
les 34 empreintes des modèles de Plaits sont inchangées. Les 620 rendus
de référence n'ont pas été rejoués. Jamais écoutée, jamais essayée dans
la fenêtre : dessins regardés en aperçu (`miss-tables-icons`), son
rendu en fichier (`patches/essais/swarmer.json`, crête 0,185 sur
l'accord tenu, 0,122 avec `--acid`).

**`TUNE` et `PIT` comme sur le Digitone** *(arbitré le 2026-12-25 : les
quatre points, pour `TUNE` et pour `PIT`)* :

1. **Encodeur** : un demi-ton entier par cran (`Facade::notch`) ; `Maj`
   tenue, un centième tous les `notch / 8` pas. Hors d'un demi-ton
   juste, le premier cran rejoint le voisin dans le sens du geste
   (-1,97 monte à -1, descend à -2). C'est la règle des pas de LFO
   (11.B) ; le relevé ne dit pas ce que fait l'encodeur seul sur le
   Digitone : choix maison, à confronter à la machine.
2. **`Ctrl` + encodeur** (le `FUNC` du Digitone) : d'octave en octave,
   sur les multiples de 12 ; hors d'une octave juste, le premier cran
   rejoint la plus proche dans le sens du geste (+7 descend à 0).
3. **Affichage** : deux décimales (`+12.00`, `-17.25`).
4. **Dessin** : la valeur dans un cadre, une règle graduée par octave
   dessous (9 graduations de -48 à +48, celle du zéro plus haute), un
   repère qui glisse. Le nom reste seul sous le dessin.

Posé en codant, à confirmer :

1. **Le cadre porte la valeur entière** (`+12.00`), pas l'octave en
   gros chiffre comme sur le Digitone : à 58 pixels de large, les six
   signes ne tiennent qu'en petit corps.
2. **`resonator.pitch`** (`PIT` de la page `RESO`) n'est pas touché :
   il reste continu et affiché en entier. À aligner ou non en slice 14.
3. **Pas de table d'usine à 4 cycles** : la machine lit les quatre
   tables d'usine à un cycle (`sine`, `triangle`, `saw`, `square`) et
   fond deux voisines. Le résultat est celui d'une table à 4 cycles lue
   en mélange, sans onzième table dans la banque ni dans la liste
   `TBL`.
4. **Écarts des paires** : 1, 0,62 et 0,27 fois l'écart de la plus
   large. `DET` *(réglé à l'écoute du 2026-12-26)* : 1,2 x d² demi-ton
   jusqu'à 64 (0,3 demi-ton à 64), puis droit jusqu'à 0,8 demi-ton à
   127, et non plus 1 demi-ton comme au cadrage. Sous le la 2 (note 45,
   110 Hz, `TUNE` compris), l'essaim se resserre de moitié par octave,
   jusqu'au quart. Écoute de l'utilisateur sur l'accord du rendu (vers
   55 Hz) : ± 36 centièmes y est du bruit, le bon écart est entre ± 10
   et ± 20 ; une octave plus haut, ± 36 passe. Le réglage donne donc
   ± 15 à 55 Hz et ± 30 à partir de 110 Hz pour `DET` 64.
5. **`ANIM`** : LFO sinus à 0,31, 0,53 et 0,83 Hz, phases de départ au
   hasard ; à fond, l'écart d'une paire bouge de la moitié de sa valeur
   plus 0,08 demi-ton (`ANIM` s'entend donc même à `DET` 0), resserré
   dans le grave comme `DET`.
6. **`N.MOD`** : bruit passe-bas à 30 Hz par oscillateur de l'essaim,
   dose au carré, de l'ordre de 1 demi-ton efficace à fond.
7. **Niveaux** : principal à 0,4 ; essaim à `MIX` fois 0,4 / racine
   de 6, soit la puissance du principal à `MIX` 127. `MIX` glisse sur
   la tranche de 16 échantillons, les autres cases sautent d'une
   tranche à l'autre.
8. **Hauteur relue par tranche** (16 échantillons, 3 kHz), pas par
   échantillon : un glissement de note monte en marches de 0,3 ms.
9. **Tirage au hasard propre à chaque voix**, graine fixe : deux
   rendus du même patch sont identiques.
10. **Dessins** : `SWRM` et `MAIN` montrent un cycle de la forme
    (`icon::Sign::wave`) ; `DET` et `MIX` partagent un dessin large,
    les sept barres (écart = `DET`, hauteur = `MIX`, des points à 0) ;
    `M.OCT` et `ANIM` gardent le cadran, `N.MOD` prend le fader de
    bruit. Pictogramme du modèle dans la case `MDL` : les sept barres.
11. **`miss-tables-icons`** accepte une case par son nom dans une
    valeur forcée (`source.det=0.5`).

Reste : écoute et réglage à l'oreille des choix 4 à 7, essai dans la
fenêtre, charge au banc (7 oscillateurs, jusqu'à 14 lectures de table
par échantillon et par voix), repliement à écouter dans l'aigu (point 9
de la 13.A). Patchs et chapitre du manuel : 13.E.

### 13.D : `FM DRUM`

Quatre pages, celles du Digitone (DIGITONE.md, « `FM DRUM` »), soit
30 réglages : `TUNE` + 29 cases.

- **Corps** : 3 opérateurs en modulation de phase, C porteur. Les
  7 algorithmes du relevé (1, 2 : A et B modulent C ; 3, 4 : cascade ;
  5 à 7 : A module C, B second porteur hors repli). L'algorithme 3 est
  codé comme lu (B module A et C, A module C), lecture moins sûre.
- **Formes** `OP.C`, `OP.AB` : continues, dans une table d'usine des
  séries additives du manuel (sinus, scie, scie réduite, carré, carré
  réduit, cloche).
- **Balayage** `STIM` / `SDEP` : de la hauteur haute vers la note, en
  exponentielle.
- **Enveloppes de modulation** A et B : chute vers un niveau de fin
  (`DEC`, `END`), dose `MOD`. Enveloppe du corps : `HOLD`, `DEC`,
  dernier cran = infini (tenu par la porte), et son niveau `LEV`
  (`source.body` dans le patch, pour ne pas le confondre avec
  `source.level`, niveau de toute la source).
- **Enveloppe** : celle de l'ampli de la voix, comme sur le Digitone
  où la machine passe par l'ampli de la track (arbitré le 2026-12-25 ;
  l'enveloppe propre et ses quatre règles sont écartées). Un patch de
  percussion pose `amp.sustain` à 1 et un `amp.release` plus long que
  la chute du corps, règle déjà en vigueur pour les modèles de Plaits
  (SPEC.md, « Source », « Enveloppe »). Une note plus courte que la
  chute est donc raccourcie par `amp.release` s'il est trop court :
  c'est au patch de le régler. `DEC` infini et `END` > 0 de B porteur
  tiennent tant que la porte tient, puis suivent le relâchement de
  l'ampli.
- **`FOLD`** : le repli du mutant `FOLD`, sur le corps seul.
- **`PH.C`** 0 à 90 degrés, 91 = libre. **`FDBK`** sur les opérateurs
  que l'algorithme marque.
- **Bruit** : `NHLD`, `NDEC`, `GRAN` (du blanc au grain clairsemé),
  `NRST` (même graine à chaque note), `NRM` (anneau par C), `NLEV`.
- **Filtre** `BASE` / `WDTH` sur bruit + transitoire : un passe-haut et
  un passe-bas de `libs/fx` (`Svf`).
- **`TRAN`** : continu, fondu entre transitoires voisins ; `TLEV`.
  Premier lot : 8 transitoires de synthèse calculés au lancement (clic,
  impulsion filtrée, salves de bruit de 2 à 20 ms), sans fichier.
  Seconde étape possible : des extraits du pack de l'utilisateur.
  *(confirmé le 2026-12-25)*

#### État de la 13.D (codée le 2026-12-26, v0.54.0)

Fait : la machine (`engine/blocks/FmDrum.cpp`, dernière de la table des
sources, `src::fmDrum`), ses quatre pages, ses dessins. 330 tests verts
(321 + 9) ; les 34 empreintes des modèles de Plaits sont inchangées. Les
620 rendus de référence n'ont pas été rejoués. Jamais écoutée, jamais
essayée dans la fenêtre : dessins regardés en aperçu, dix rendus dans
`~/Desktop/miss-tables-slice13/` (`13D-*.wav`, crêtes de 0,06 à 0,19).

Le Digitone ne documente ni les courbes ni les plages : tout ce qui
suit est un choix maison, à régler à l'oreille.

1. **Défauts** : seul « chute du corps à l'infini » vient du relevé.
   Le reste est posé pour qu'une note sonne : `STIM` 64, `SDEP` 64
   (40 et 48 avant l'écoute du 2026-12-26),
   `ALGO` 1, formes au sinus, `RATIO` 1.00, `DEC` A et B 48, doses
   `MOD` à 0, `LEV` 100, `NDEC` 56, `WDTH` 127, niveaux du bruit et du
   transitoire à 0.
2. **Balayage** : `SDEP` à fond = 72 demi-tons au-dessus de la note ;
   `STIM` = constante de temps de 1 ms à 500 ms (1 ms x 500^v). Le
   balayage porte les trois opérateurs. La fréquence glisse en ligne
   droite sur chaque tranche de 16 échantillons.
3. **`RATIO`** : continu, de 0.25 à 16.00 en ligne droite, deux
   décimales, compté par rapport à C. Pas une liste de rapports comme
   sur le `FM TONE`. *(confirmé le 2026-12-26)*
4. **Doses** : `MOD` au carré, 1,3 cycle de phase à fond (8,2 rad) ;
   `FDBK` au carré, 0,45 cycle à fond, moyenne des deux dernières
   sorties de l'opérateur réinjecté.
5. **Chutes** (temps à -60 dB) : modulation et bruit, de 5 ms à 5 s ;
   corps, de 10 ms à 10 s, dernier cran (127) infini. `HOLD` et `NHLD` :
   v² x 1 s, dernier cran = tant que la porte tient. Pas d'attaque.
6. **Formes** `OP.C`, `OP.AB` : six séries fondues en mélange, dans une
   table propre à la machine, hors de la banque et de la liste `TBL`
   (comme en 13.C). Scie et carré à 64 harmoniques, scie réduite aux
   8 premiers, carré réduit aux impairs jusqu'à 7, cloche = partiels 1,
   3, 4, 7, 9, 11, 14, 17 d'amplitudes inégales.
7. **Algorithmes 5 à 7** : B sort à côté du corps, hors repli et hors
   enveloppe du corps ; `MOD` B (en ligne droite) est son niveau, `DEC`
   et `END` son enveloppe. Il s'entend donc avec `LEV` à 0.
8. **`PH.C`** : case à 92 crans (0 à 90 degrés, 91 = libre). A et B
   repartent toujours de zéro à la note.
9. **Bruit** : `GRAN` tire un grain avec une chance de 2^(-10 v) par
   échantillon (47 grains par seconde à fond), gain rattrapé en racine,
   plafonné à 8. `NRM` multiplie le bruit par C, avant repli. Sans
   `NRST`, chaque voix a son tirage.
10. **Filtre** : passe-haut au pied (`BASE`, 20 Hz à 18 kHz), passe-bas
    `WDTH` x 10 octaves plus haut (20 kHz au plus), 12 dB par octave
    chacun (`fx::Svf`).
11. **Transitoires** : clic de 0,1 ms, sinus amorti à 800 Hz, à
    3,5 kHz, salves de bruit de 2, 5, 10 et 20 ms, salve de 20 ms
    assombrie à 2 kHz ; 21 ms au plus, tirage fixe. `TRAN` fond deux
    voisins et se lit en cours de note.
12. **Niveaux** : corps 0,5, B porteur 0,5, bruit 0,6 (0,4 avant
    l'écoute du 2026-12-26), transitoire 0,8.
    Les niveaux sautent d'une tranche à l'autre (0,33 ms), sans
    glissement.
13. **Dessins** : `ALGO` en mini-schéma (double bordure = réinjection,
    trait vers le bas = B à la sortie), `OP.C` / `OP.AB` par leur cycle
    réel, `FDBK` en losanges emboîtés, `NRST` / `NRM` en pilule, `MOD`
    en fader, `RATIO` dans un cadre à la lettre de l'opérateur, dessins
    larges `DEC END` (A et B) et `BASE WDTH`. `STIM`, `SDEP`, `FOLD`,
    `HOLD`, `PH.C`, `TRAN`, `NHLD` gardent le cadran. `NRST` et `NRM`
    écrivent 0 ou 1 à côté du nom.
14. **`RATIO`**, nom court de 5 lettres sans point : admis par
    exception dans `checkCases`, écrit ainsi sur le Digitone.

Essais retouchés : un essai qui pose un modèle sans passer par un patch
donne à une machine ses défauts (`sourceOnly`), comme le fait la
lecture d'un patch ; avec toutes ses cases à 0, `FM DRUM` se tait
(`LEV` à 0).

Écoute du 2026-12-26 (rendus `13D-*.wav`) : le kick a plus d'attaque
que les kicks d'avant mais reste « un poil sec » ; la descente de
hauteur est trop rapide et pas assez profonde ; la caisse est au bon
niveau, le charley pourrait monter. Suites : défauts de `STIM` et de
`SDEP` montés à 64 (constante de temps de 7 ms à 23 ms, profondeur de
27 à 36 demi-tons), gain du bruit de 0,4 à 0,6, patch d'essai repris
(descente plus lente et plus profonde, chute plus longue, transitoire
plus bas). Réécoute du 2026-12-26 : `13D-kick-v2a` retenu (« pas besoin
d'aller plus loin », le v2b plus lent et plus profond est écarté),
`13D-charley-v2` et `13D-caisse-v2` validés.

Constat du 2026-12-26 : l'essai « un LFO a pas vers opN.pitch sequence
un operateur sans toucher aux autres » (`tests/engine/ModTest.cpp`) a
échoué une fois sur huit passages de la suite complète, et passe seul
six fois sur six. Il ne touche pas à la source. Cause non cherchée :
essai instable, à reproduire avant de conclure.

Reste : écoute et réglage des points 1 à 12, essai dans la fenêtre,
charge au banc, repliement de la FM et du repli à écouter dans l'aigu
(point 9 de la 13.A ; le x2 interne n'est pas fait). Vu en aperçu : la
page commune `SRC` tirée par `page:SRC` de `miss-tables-icons` montre
`PIT` même pour une machine (l'outil prend la page générique, pas celle
du modèle). Patchs et chapitre du manuel : 13.E.

### 13.E : patchs et chapitre du manuel

#### État de la 13.E (faite le 2026-12-26, v0.56.0)

Fait : quatorze patchs et le chapitre « Machines »
(`manual/15b-machines.md`). 333 tests verts.

Patchs, rangés par rôle dans la bibliothèque (slice 10) :

| Dossier | Patchs | Machine |
|---|---|---|
| `perc/` | `fmd-kick-rond`, `fmd-kick-sec`, `fmd-kick-plie`, `fmd-kick-long`, `fmd-tom`, `fmd-caisse`, `fmd-caisse-grain`, `fmd-charley-ferme`, `fmd-charley-ouvert`, `fmd-cloche` | `FM DRUM` |
| `pad/` | `nuee`, `nuee-sombre` | `SWARMER` |
| `lead/` | `nuee-scie` | `SWARMER` |
| `bass/` | `nuee-basse` | `SWARMER` |

Posé en écrivant, à confirmer :

1. **Noms** : préfixe `fmd-` pour `FM DRUM` (le dossier `perc/` a déjà
   `kick-fm`, `snare`, `hat-ferme` aux opérateurs et en Plaits, non
   touchés ; l'exemple `kick-fm` du cadrage est donc devenu
   `fmd-kick-rond`), `nuee` pour `SWARMER` (`essaim` est un patch
   d'essai du modèle `SWARM` de Plaits).
2. **`fmd-kick-rond` reprend le kick retenu à l'écoute du 2026-12-26**
   (`13D-kick-v2a`, valeurs de `essais/fm-drum`). Les treize autres
   sont écrits sans écoute, à partir des formules de la machine.
3. **Niveaux** recalés sur la crête du rendu (phrase de l'outil, x2) :
   de -13,5 dBFS (`fmd-kick-sec`) à -19,5 dBFS (`nuee-basse`), dans la
   fourchette des rendus de la 13.D. Les six plus faibles ont
   `source.level` à 1.
4. **Charleys et caisses rendus comme des mélodies** : la phrase de
   l'outil joue des notes de 31 à 60, les patchs portent `TUNE` + 12
   (caisses) et + 36 (charleys). À juger plutôt dans l'app, sur une
   seule note.
5. **Chapitre à part** (`15b-machines`), après « Source », plutôt
   qu'une section de la note 15 : la fiche « Réglages » des 36 cases y
   est la seule source de leurs plages et défauts.

Écoute du 2026-12-26 (rendus `13E-*.wav`) : les patchs `FM DRUM` sont
« pas mal », sauf `fmd-charley-ouvert` (bruit trop perceptible) ;
`pad/nuee` et `pad/nuee-sombre` adorés ; `lead/nuee-scie` et
`bass/nuee-basse` jugés basiques et froids, le rendu `--acid` de la
basse « vraiment pas bon ». Repris le même jour, moteur inchangé,
rendus `13E-*-v2.wav` à réécouter :

- `fmd-charley-ouvert` : le métal FM devant (`LEV` 40 à 100, `MOD` et
  `END` montés, `FDBK` 52), le bruit en voile (`NLEV` 120 à 44) dans
  une bande plus haute et plus étroite (`BASE` 112, `WDTH` 40).
- `nuee-scie` : essaim adouci (`SWRM` 68, principal à -1 octave entre
  triangle et scie), `ANIM` 56, filtre `LP Ldr24` ouvert par `env1` et
  la vélocité, vibrato en retard (`lfo1.fade`), jeu lié, chorus, delay,
  réverbe.
- `nuee-basse` : principal presque sinus à -1 octave sous un essaim
  serré (`DET` 40), `LP Ldr24` poussé (`drive` 0,7) qui se referme en
  0,22 s à chaque note, accent sur le filtre.

Réécoute du 2026-12-26 (v2) : `nuee-basse` et `nuee-scie` « mieux » ;
`fmd-charley-ouvert` v2 « pire, très agressif ». Demande de
l'utilisateur : prendre des charleys de 909 pour référence. Fait à la
mesure, sur `HH 909 4 sr2.wav` et `HH 909 5 sr2.wav` de son pack
(`~/Documents/samples/solaris/07 HAT/`) :

| | centre | 2-4 k | 4-6 k | 6-8 k | 8-10 k | 10-13 k | 13-20 k |
|---|---|---|---|---|---|---|---|
| `HH 909 5` | 5,4 kHz | -6,3 dB | -6,4 | -7,3 | -10,5 | -11,9 | -16,7 |
| v2 (rejetée) | 9,7 kHz | -11,2 | -12,5 | -8,8 | -4,5 | -8,1 | -7,4 |
| v3 | 5,8 kHz | -8,5 | -6,5 | -5,6 | -9,0 | -12,8 | -14,5 |

(part de l'énergie par bande, sur les 150 premières millisecondes.) Le
défaut des v1 et v2 était l'aigu : 9 dB de trop au-dessus de 13 kHz.
La v3 vient d'un tirage de 240 jeux de réglages, classés par écart
moyen au spectre des deux références (1,96 dB pour le retenu) ; chutes
posées par formule sur les 0,6 s à -60 dB de `HH 909 5` (`DEC` 75,
`NDEC` 88). Rendus `13E-fmd-charley-ouvert-v3.wav` et
`-v3-sans-bruit.wav` (même patch, `NLEV` 0) à comparer.
`fmd-charley-ferme` n'était pas encore repris (centre à 8,5 kHz, plus
brillant que `HH 909 1` à 5,3 kHz) : voir la suite.

Suite du 2026-12-26 : l'utilisateur garde les 909 pour référence des
deux charleys, ouvert et fermé, et demande de s'en rapprocher encore.
Calage affiné : écart mesuré sur 16 bandes (300 Hz à 20 kHz) et
3 fenêtres de temps (0-40, 40-100, 100-180 ms pour l'ouvert ; 0-12,
12-30, 30-70 ms pour le fermé), 25 réglages libres, tirage de 500 jeux
puis 14 tours de mutations des 6 meilleurs.

| Patch | Référence | Écart moyen avant | après | Centre réf. / patch | Chute à -40 dB réf. / patch |
|---|---|---|---|---|---|
| `fmd-charley-ouvert` (v4) | `HH 909 5 sr2.wav` | 6,85 dB (v3) | 2,19 dB | 5,4 / 5,6 kHz | 400 ms / hors de la fenêtre de mesure |
| `fmd-charley-ferme` (v2) | `HH 909 1 sr2.wav` | 5,70 dB (v1) | 1,92 dB | 5,3 / 5,1 kHz | 45 / 45 ms |

Limites : le calage est fait sur une seule note (la 33 de la phrase,
`TUNE` compris) ; l'ouvert v4 reste plus « bruit » que le sample
(platitude du spectre de 4 à 16 kHz : 0,35 contre 0,20), avec `NLEV` à
127 mais dans une bande de 0,45 à 9 kHz, et non plus dans l'extrême
aigu. Rendus `13E-fmd-charley-ouvert-v4.wav` et
`13E-fmd-charley-ferme-v2.wav` à réécouter. Le script de calage est
rangé dans `tools/cale_fmdrum.py` (demande de l'utilisateur) ; relancé,
il retrouve le patch du charley fermé à l'identique.

Réécoute du 2026-12-26 : les deux charleys calés sur les 909 sont
« ok pour le moment ». La slice 13 est close.

Reste éventuel : tri à l'oreille des quatorze patchs (rendus `13E-*.wav` dans
`~/Desktop/miss-tables-slice13/`, dont `13E-nuee-basse-acid.wav`),
essai dans la fenêtre. La slice 13 est codée en entier ; suite : la 14.

### Hors périmètre

- Gestes de page (tirage au hasard, retour à l'état sauvé, défaut) :
  slice 14.D.
- Réalignement des autres modules sur « un écran = un objet » :
  slice 14.
- Décalage en hertz, opérateur à fréquence fixe, phase au hasard des
  opérateurs.
- Essaim en stéréo ; machines `FM TONE` et `WAVETONE`.

### Arbitrages du 2026-12-25 (propositions closes)

1. 13.D « Enveloppe propre » : **écartée**. `FM DRUM` passe par l'ampli
   de la voix, comme sur le Digitone ; `amp.release` long dans les
   patchs de percussion.
2. 13.A points 4, 5 et 6 : confirmés (nom de patch unique par case et
   forme écrite ; retour aux défauts par le geste `MDL` seulement ;
   case à crans destination de route, sautée par les scènes).
3. 13.B points 5 et 6 : confirmés (case vide sans cadre ; les autres
   modules gardent `LVL` en tête jusqu'à la slice 14).
4. 13.D : transitoires de synthèse d'abord, confirmé.
5. Ordre : 13.A, 13.B, 13.C, 13.D, 13.E, puis la slice 14.

## Slice 14 : réalignement des autres modules sur les règles du Digitone (cadrée et arbitrée le 2026-12-25 ; 14.A à 14.E codées le 2026-12-26 ; 14.C et 14.D à essayer dans la fenêtre)

D'où ça vient : la slice 13 n'applique les règles d'écran du Digitone
qu'au module `SRC`. Demande de l'utilisateur le 2026-12-25 : réaligner
les autres modules. Relevé : [DIGITONE.md](DIGITONE.md), « Ce qui se
reprend pour les écrans et le travail », points 2 à 5, 7 à 9.

### Arbitré par l'utilisateur le 2026-12-25

- `LVL` en dernière case (DIGITONE.md, « Arbitrages du 2026-12-25 »).
- Sur la MK2, « une rangée = un objet » devient « un écran = un objet » :
  cases 1 à 4 à gauche, 5 à 8 à droite.
- Les autres modules sont réalignés dans une slice à part de la 13.

### Exemple

Module `AMP` aujourd'hui : `LVL` seul sur l'écran gauche, l'enveloppe à
droite. Après la 14.B : l'enveloppe `ATK DEC SUS REL` en un dessin large
sur l'écran gauche ; à droite trois cases vides puis `LVL`, en fader, en
dernière case. On tourne `REL` : le bandeau écrit `Amp Release=320 ms`,
la valeur remplace `REL` sous le dessin, le nom revient une seconde
après le dernier cran. Au bord droit de l'écran droit, un point : `AMP`
n'a qu'une page. Sur `OP1`, trois points, le premier en carré.

### Découpage

| Sous-slice | Contenu | Version |
|---|---|---|
| 14.A | cadre commun à toutes les pages : points de page, encodeur tourné (nom long, valeur) | mineure |
| 14.B | ordre des cases : un écran = un objet, niveau en dernière case | mineure |
| 14.C | pictogrammes des réglages à choix : pilule, mot sur pilule ; titre de groupe | mineure |
| 14.D | gestes de page dans l'app : défaut, état sauvé, hasard, valeurs chiffrées | mineure |
| 14.E | manuel : vignettes réexportées, pages des modules réécrites | correctif |

Préalable : la 13.B, qui écrit les points de page, le compteur et
l'encodeur touché pour `SRC`. La 14.A les étend, elle ne les récrit pas.
Ordre arbitré le 2026-12-25 : la slice 13 entière (13.A à 13.E), puis
la 14.

### 14.A : cadre commun

1. **Points de page** au bord droit de l'écran droit sur tous les
   modules, un par page ou par exemplaire que `stepPage` parcourt
   (`OP1`, `OP1ENV`, `OP1MUT` : 3 points ; `LFO1` à `LFO4` : 4 points),
   le courant en carré.
2. **Titres inchangés** (`OP1ENV`, `LFO2`) : le compteur `2/4` reste aux
   modules dont les pages portent le même nom (`SRC` de la 13, `STEPS`).
   *(confirmé le 2026-12-25)*
3. **Encodeur tourné** : nom long et valeur dans le bandeau, valeur à la
   place du nom court sous le dessin, retour au nom 1 s après le dernier
   cran. La fenêtre du Mac n'a pas d'encodeur qui se touche : le geste
   « touché » de la 13.B y est le même « tourné ». Sur la MK2, ce sera
   le toucher de l'encodeur. *(délai de 1 s confirmé le
   2026-12-25)*
4. **Un nom long par réglage**, en anglais comme sur le Digitone (`Amp
   Release`, `Filter Cutoff`), dans un champ de plus de `ParamInfo`.
   Les réglages hors table (pas de LFO, bus) reçoivent le leur dans
   `engine/Icons`.
5. Hors de ce cadre : `MATRIX` (8.G), `MOD` (8.H), qui ont leurs écrans.

### 14.B : ordre des cases

Règles : un écran = un objet ; un niveau est un fader, en dernière case
de l'écran de son objet ; un réglage commun à deux objets va à droite ;
un dessin large ne passe pas d'un écran à l'autre (règle de la 8.F,
gardée). Les patchs ne changent pas : ils citent les réglages par nom.

| Page | Aujourd'hui (gauche / droite) | Proposé (gauche / droite) | Objets |
|---|---|---|---|
| `OPn` | `LVL TBL POS PAN` / `RAT DET PIT` – | `TBL POS MRPH PHS` / `RAT DET PIT LVL` | l'onde / la hauteur et le niveau |
| `OPnENV` | `ATK DEC SUS REL` / `FLT2 PHS MRPH` – | `ATK DEC SUS REL` / – – `PAN FLT2` | l'enveloppe / la sortie |
| `OPnMUT` | `MUT1 AMT1 MUT2 AMT2` / vide | `MUT1 AMT1` – – / `MUT2 AMT2` – – | mutant 1 / mutant 2 |
| `AMP` | `LVL` – – – / `ATK DEC SUS REL` | `ATK DEC SUS REL` / – – – `LVL` | l'enveloppe / le niveau |
| `RESO` | `TYP PIT STRC BRT` / `DAMP POS MIX` – | `TYP PIT STRC BRT` / `DAMP POS` – `MIX` | le modèle / la tenue et le dosage |
| `FX2` | `FRES NLVL NRES FFBK` / vide | `FRES FFBK` – – / `NRES` – – `NLVL` | filtre et flanger / bruit |
| `FXDIST` | `MIX FLT FREQ RES` / `SHP BIAS` – – | `BIAS` – – `MIX` / `FLT SHP FREQ RES` | la distorsion / son filtre |
| `FILTERn` | `TYP CUT RES MRPH` / `DRV ENV KEY ROUT` | inchangé | le filtre / ce qui le pousse ; `ROUT`, commun aux deux, à droite |
| `BUS` | `TIME FBK RISE LCUT` / `REV` – – – | `TIME FBK RISE` – / `REV LCUT` – – | le delay / la réverbe et le coupe-bas commun |
| `ENVn`, `LFOn`, `MIXER`, `FX` | | inchangés | déjà un objet par écran |

- `PAN` et `FLT2` restent aussi dans `MIXER`, comme aujourd'hui.
- `OPnMUT` : deux dessins de 2 cases au lieu d'un de 4.
- `BUS` : `LCUT` coupe l'entrée du delay et l'envoi à la réverbe
  (`engine/Bus.h`). Commun aux deux, il passe à droite, à côté de `REV`.
- La page commune de `SRC` (`MDL` … `LVL`) vient de la 13.B.
- Tableau confirmé page par page le 2026-12-25, les neuf lignes telles
  quelles.

### 14.C : pictogrammes des réglages à choix

1. **Pilule d'interrupteur** pour un choix à deux valeurs : `opN.phase`
   (`RESET` / `FREE`).
2. **Mot sur une pilule** pour un choix court : `opN.morph` (`MIX`,
   `SPEC`), `fx.dist.filter` (`OFF`, `PRE`, `POST`), `fx.dist.shape`,
   `lfoN.mode`, `filter.routing`. Le « nom de la valeur en gros » actuel
   reste pour les listes longues (`TYP`, `MDL`, `MUT1`).
3. **Titre de groupe entre deux traits** sous un dessin large, à la
   place des noms de case, là où le dessin suffit à dire chaque case :
   `—— ENV ——` sous `ATK DEC SUS REL`. Les quatre noms disparaissent du
   repos et ne reviennent qu'à l'encodeur tourné. *(confirmé le
   2026-12-25)*
4. Les dessins viennent de la 13.B (`engine/Icons`) : la 14.C les pose
   sur d'autres réglages, elle n'en invente pas.

### 14.D : gestes de page

Dans la fenêtre du Mac d'abord ; la MK2 les recevra avec le mode
d'édition de `mr-brain`. *(confirmé le 2026-12-25 : réponse à la
question 4 de DIGITONE.md)*

| Geste du Digitone | Effet | Dans l'app |
|---|---|---|
| encodeur + `NO` | le réglage revient à son défaut | touche à choisir |
| groupe + `PLAY` | toute la page aux défauts | touche à choisir |
| groupe + `NO` | la page revient à l'état sauvé du patch | touche à choisir |
| groupe + `YES` | tirage au hasard des réglages de la page, nouveau à chaque appui | touche à choisir |
| groupe tenu | les 8 valeurs chiffrées à la place des dessins | touche tenue à choisir |

- « État sauvé » : le patch tel que lu sur le disque, gardé en mémoire
  par l'hôte à côté du patch joué.
- Le hasard ne touche ni les réglages à choix de modèle ou de type
  (`MDL`, `TYP`, `MUT1`, `MUT2`), ni les niveaux en dernière case.
  *(confirmé le 2026-12-25)*
- Les touches sont à poser d'après ce que la fenêtre prend déjà
  (`Ctrl`, `Alt`, `Ctrl` + `Alt` + encodeur, `Ctrl` + flèches) : à
  proposer au début de la 14.D, pas ici.

### Hors périmètre

- Colonne de contexte fixe (mini-matrice sur les pages d'opérateur) :
  après la 8.G.
- Lettre de variante sur un pictogramme : avec la 8.G (types de case de
  la matrice).
- Macros livrées avec le patch, façades par famille de patchs, menu des
  machines.
- « Control all », saut aux positions utiles, verrous par pas.
- Les gestes de page sur la MK2.

### Arbitrages du 2026-12-25 (propositions closes)

1. 14.B : le tableau des pages, confirmé page par page.
2. 14.A points 2 et 3 : confirmés (titres inchangés hors `SRC` et
   `STEPS` ; retour au nom après 1 s).
3. 14.C point 3 : titre de groupe à la place des noms de case, confirmé.
4. 14.D : gestes dans l'app d'abord, confirmé ; le hasard épargne les
   choix de modèle ou de type et les niveaux en dernière case. Les
   touches restent à proposer au début de la 14.D.
5. Ordre : après la slice 13 entière.

### Arbitrages du 2026-12-26 (avant de coder la 14.A)

Deux points laissés ouverts par la slice 13, tranchés par l'utilisateur :

1. **Plages affichées à la manière Elektron** (note du 2026-12-25,
   « État de la 13.B ») : un réglage sans unité s'écrit de 0 à 127
   (niveau, dose, résonance, sustain) ou de -64 à 63 (panoramique,
   profondeur à signe). Durées, Hz, demi-tons et centièmes de ton
   gardent leur unité. **Les patchs restent en unités propres**, aucun
   fichier ne change. Écartés : l'affichage actuel, et le passage des
   patchs en pas de 0 à 127.
2. **`resonator.pitch`** (« État de la 13.C », point 2) : aligné sur
   `TUNE`.
3. Périmètre de la session : 14.A et 14.B ; 14.C à 14.E en session
   neuve.

### État de la 14.A (codée le 2026-12-26, v0.57.0)

Fait : les quatre points du cadrage. `Facade::marks` ne se limite plus
à `SRC` ; `ParamInfo::title` porte le nom long, calculé dans
`engine/Params.cpp` (`titleOf`) ; `icon::longName` nomme le bus, les
pas et les cases d'effet ; `icon::valueText` et `icon::label` écrivent
les valeurs sans unité à la manière Elektron ; `PIT` du résonateur
suit les règles de `TUNE` dans `Facade::turn` et prend la règle
graduée. 336 tests verts (333 + 3).

Exemple : `amp.level` à 0.8 s'affiche `102` (0,8 x 127 = 101,6) ;
`op1.pan` à -1 `-64`, à 1 `+63` ; `amp.release` à 0.32 `320MS`.

Posé en codant, à confirmer :

1. **Noms longs** : « objet + réglage » (`Op1 Ratio`, `Env2 Attack`,
   `LFO3 Trig Mode`, `Filter1 Env Depth`, `Resonator Brightness`). Les
   mutants s'y appellent `Mutant 1 Type` / `Mutant 1 Amount`, comme
   `MUT1` / `AMT1` à l'écran ; les réglages gardent leur nom
   `opN.procK.*`. `opN.phase` = `Phase Reset`, `lfoN.phase` = `Start
   Phase`, `lfoN.shape` = `Waveform`, `lfoN.mult` = `Multiplier`
   (vocabulaire du Digitone). La liste entière est dans `titleOf`.
2. **Source** : le bandeau garde `MODEL`, `PITCH`, `TUNE`, `LEVEL` de
   la 13.B, sans le mot `SOURCE` devant (les titres `Source Model`…
   existent dans la table mais l'écran ne s'en sert pas).
3. **Case d'effet** : nom long = `FXn` suivi du nom de l'effet porté
   (`FX3 LOFI`, `FX3 OFF`) ; valeur de -64 à 63 pour un effet à deux
   sens (`FILT`, `GAIN`, `LFO`), de 0 à 127 sinon.
4. **Plage qui part de 0 sans finir à 1** (`fx.flng.feedback` 0 à 0,9,
   `delay.feedback` 0 à 0,95) : toute la plage s'écrit de 0 à 127.
5. **Gardent leur écriture** : `filterN.key` en centièmes signés
   (`+100` = un demi-ton par demi-ton, plage -2 à 2), `fx.noise.res`
   (Q de 0,5 à 16), `matrix.position`, `lfoN.speed` (déjà -64 à 63),
   `opN.ratio`, `opN.detune`.
6. **Le signe** : une valeur de -64 à 63 porte toujours son signe
   (`+0`, `+32`).
7. **Au repos aussi** : `POS`, `AMT1`, `AMT2`, `DRV`, `ENV` écrivaient
   des centièmes à côté du nom ; ils écrivent la valeur Elektron, la
   même qu'à l'encodeur tourné.
8. **`MATRIX` et `STEPS`** reçoivent le cadre comme les autres (le
   cadrage met `MATRIX` hors du cadre parce que la 8.G lui donnera ses
   écrans ; en attendant, sa page actuelle a le même comportement que
   les autres).
9. **Outil `miss-tables-icons`** : il ne pose les points de page que
   sur les pages de `SRC`. À étendre en 14.E, avec la réexportation des
   vignettes.

### État de la 14.B (codée le 2026-12-26, v0.58.0)

Fait : les neuf lignes du tableau, telles quelles (`engine/Icons.cpp`,
`pages()`), vérifiées par un essai qui relit le tableau ligne par
ligne. 337 tests verts (336 + 1) ; six essais qui citaient les
anciennes places réalignés. Huit pages rendues et regardées en image
(`OP2`, `OP2ENV`, `OP1MUT`, `AMP`, `RESO`, `FX2`, `FXDIST`, `BUS`) ;
rien n'a été essayé dans la fenêtre.

Posé en codant, à confirmer :

1. **Fader** pour `LVL` d'un opérateur et de l'ampli (le dessin de
   `LVL` de la source, 13.B) ; `NLVL` prend le fader rempli de points,
   celui d'un niveau de bruit dans le vocabulaire du Digitone. `MIX`
   de `RESO` et de `FXDIST` garde sa barre : un dosage, pas un niveau ;
   le curseur entre deux bornes (`Sign::mix`) lui irait, à voir en
   14.C.
2. **`OPnMUT`** : le dessin du mutant 1 montre l'onde après lui seul,
   celui du mutant 2 le résultat des deux. Avant, les quatre cases
   partageaient un seul dessin, les deux mutants appliqués.
3. **`OPn`** : le dessin large de l'onde couvre `TBL` et `POS` comme
   avant ; `MRPH` redessine un cycle dans sa case et `PHS` écrit
   `RESET` en gros, en attendant leur pilule de la 14.C.
4. **Manuel** : les chapitres des modules décrivent encore l'ancien
   ordre et leurs images en sortent (14.E). « L'app Mac » dit le
   nouvel ordre et prévient. `manual/11-operateurs.md` porte une
   modification qui n'est pas de cette session : non touché.

Suite : essai dans la fenêtre, puis 14.C ; les touches de la 14.D sont
à proposer avant de la coder.

### Retours d'essai des 14.A et 14.B (2026-12-26, v0.59.0)

Essai de la fenêtre par l'utilisateur, huit retours.

| Retour | Suite |
|---|---|
| nom long et valeur du côté de l'écran qui porte l'encodeur | fait : bandeau de l'écran gauche pour A à D, du droit pour E à H |
| écran 1 pour `P1: NUEE-BASS`, écran 2 pour `P2:` s'il y en a un, celui sélectionné mis en avant | fait : `P1:NOM` et `P2:NOM` calés à droite de chaque bandeau, la partie visée en vidéo inverse |
| inverser flèches latérales et verticales | fait : gauche / droite = module, haut / bas = page |
| filtres : la forme doit refléter le type de filtre | fait : `TYP` porte un pictogramme du type, fixe |
| meilleures icônes pour drive, env et key des filtres | fait : courbe de transfert, silhouette d'enveloppe à signe, pente sur un clavier |
| pareil pour la structure du résonateur | fait : huit partiels serrés ou étirés |
| les LFO doivent reprendre les visuels d'Elektron | fait le 2026-12-26 (v0.60.0) d'après l'écran « MOD PAGE 1 » du manuel de la Digitakt II, relevé dans DIGITONE.md ; ordre des cases inchangé (arbitré en 14.B), noms `SHP` / `PHS` gardés (`WAVE` / `SPH` chez Elektron, à arbitrer) ; dessins des cinq modes posés sans modèle (la figure du manuel n'a pas été relevée) |
| « un énorme son bruyant au casque », il faudrait une protection | **en partie** : sortie muette sur une valeur non numérique ; cause non trouvée, protection de niveau à cadrer |

Posé en codant, à confirmer :

1. **`Alt` + flèches** : inversées elles aussi, à la demande de
   l'utilisateur le 2026-12-26 (patch voisin gauche / droite, dossier
   voisin haut / bas).
2. **Partie 2 éteinte** : rien au bandeau droit, sauf si elle est
   visée (`P2:OFF`, en vidéo inverse).
3. **Le nom long remplace** `P1:NOM` ou `P2:NOM` de son écran tant que
   l'encodeur tourne ; sur l'écran gauche il efface ce qu'il recouvre,
   nom du module compris s'il est long.
4. **Pictogramme `TYP`** : la courbe de la famille du type à une
   coupure au milieu et une résonance de 0,35. Deux types de même
   famille et de même nombre de pôles (les ladders 24 dB entre eux) ont
   le même pictogramme : le nom en clair les départage.
5. **Images du manuel** : sans partie, le nom du patch reste seul au
   bandeau de l'écran droit.

Protection de niveau, constat : le limiteur du moteur borne déjà la
sortie au plein niveau (`fx::Limiter`, plafond 1,0). Un patch calme
suivi d'un son au plein niveau fait donc un saut de 10 à 20 dB sans
qu'aucune borne soit franchie. Baisser la sortie de l'app d'un nombre
fixe de dB ne change pas ce saut. Pistes, à arbitrer : chercher la
cause (quel patch, quel encodeur) et la borner à la source ; plafond
plus bas dans l'app seule (un limiteur à -12 dBFS, qui écraserait aussi
les patchs forts pendant qu'on les règle) ; garde sur les sauts
brusques. Rien de cela n'est codé.

Cause probable, mesurée le 2026-12-26 (l'utilisateur jouait
`nuee-basse` ou `nuee-scie`) : le résonateur allumé sur un son tenu.
Les deux patchs jouent à -27 dBFS efficace (crête -23). Rendus de
`nuee-basse` avec un seul réglage changé, écart au patch tel quel, sur
la fenêtre de 50 ms la plus forte :

| Réglage changé | Écart |
|---|---|
| `RESO` `TYP` = `MODAL`, `MIX` 0,5, `DAMP` 0,3 (défaut) / 0,5 / 0,7 / 1 | -2,7 / +9,1 / +14,7 / +18,2 dB |
| `STRING`, `DAMP` 0,3 / 0,5 / 0,9 | +11,0 / +16,9 / +23,0 dB |
| `SYMPA`, `DAMP` 0,3 / 0,9 | +18,0 / +22,5 dB |
| `STRING REV`, `DAMP` 0,3 / 0,9 | +15,7 / +21,9 dB |
| `FM`, tout `DAMP` | +6,2 dB |
| `filter1.res` à 1 (`LP Ldr24`) | +13,6 dB (27,3 - 13,7) |
| `LP 8 Pole`, `res` 1 | +17,4 dB (27,3 - 9,9) |
| `DRV`, `ENV`, `KEY` à fond | moins de 2 dB |

Lecture : les niveaux du résonateur ont été réglés sur des excitations
frappées (`corde`, `plaque`, `caisse`). Un son tenu et large comme
l'essaim nourrit les résonances sans arrêt : choisir `STRING` ou
`SYMPA` suffit à monter de 11 à 18 dB d'un cran, et `DAMP` pousse
jusqu'au limiteur (crête 0 dBFS). Borner `DAMP` ne règle donc pas le
cas. Pistes à arbitrer, rien de codé : écrêtage doux de la sortie du
résonateur par voix ; gain du résonateur asservi à son entrée ; ou
plafond dans l'app. Toute retouche du moteur change les rendus des
patchs à résonateur, à réécouter.

### Arbitrages du 2026-12-26 (après les retours d'essai)

Réponse de l'utilisateur : « ok pour tes propositions et je verrai à
l'usage ».

1. **Page LFO** : visuels validés ; la forme entre les accolades suit
   de nouveau `SPD` et `MULT`, comme avant (fait, v0.60.1). Ordre des
   cases et noms `SHP` / `PHS` gardés.
2. **Slice 8.H, propositions 6 à 9** : confirmées (dessin d'une case,
   événement `route`, sauvegarde de la liste entière, course de la
   profondeur). La 8.H n'a plus rien à confirmer ; à coder.
3. **Résonateur sur un son tenu** : écrêtage doux de la sortie du
   résonateur, par voix, retenu. À coder, avec les rendus de référence
   des patchs à résonateur avant et après ; la résonance du filtre à
   fond reste à borner à part.
4. Les points « posés en codant » des 14.A, 14.B et des retours
   d'essai restent en l'état, à revoir à l'usage.

### État de la 14.C (codée le 2026-12-26, v0.62.0)

Fait : les quatre points du cadrage, sauf `lfoN.mode` (point 1
ci-dessous). `icon::Kind::choice` et `drawChoice` (`engine/Icons.cpp`) ;
`Page::Group::title` pour le titre de groupe. 348 tests verts (347 + 1).
Quatre pages rendues et regardées en image (`OP2`, `OP2ENV`, `FXDIST`,
`FILTER1`) ; rien n'a été essayé dans la fenêtre.

Exemple : page `OP2` du patch `essais/stack`, la case `MRPH` porte une
pilule où s'écrit `SPEC`, la case `PHS` une pilule d'interrupteur,
bouton à droite, et `PHS RESET` dessous. Page `OP2ENV` : sous le tracé,
`———— ENV ————` sur toute la largeur de l'écran gauche ; on tourne
`REL`, la ligne redevient `ATK`, `DEC` et leurs durées, `SUS`, puis la
valeur de `REL` à la place de son nom.

Posé en codant, à confirmer :

1. **`lfoN.mode` n'a pas reçu la pilule** : le cadrage du 2026-12-25 la
   lui donnait, mais la page LFO a pris depuis les visuels d'Elektron
   (v0.60.0, validés le 2026-12-26), où `MODE` a son cadre et son
   parcours dessiné. Le dessin validé est gardé.
2. **Sens de l'interrupteur `PHS`** : bouton à droite (oui) sur `RESET`,
   à gauche sur `FREE`, d'après le nom long `Phase Reset`. La pilule ne
   nomme pas l'état : `RESET` ou `FREE` reste écrit à côté du nom.
3. **Mot sur une pilule** : rien à côté du nom au repos, la pilule
   porte la valeur ; à l'encodeur tourné, la valeur remplace le nom
   comme ailleurs. La pilule est large comme son mot (26 pixels au
   moins).
4. **Titre de groupe** : `ENV` pour les trois familles d'enveloppe
   (`OPnENV`, `AMP`, `ENVn`), le bandeau disant déjà laquelle. Les
   durées en clair à côté de `ATK`, `DEC`, `REL` disparaissent du repos avec les noms.
   Tant qu'un encodeur du groupe tourne, la ligne entière revient (les
   quatre noms et leurs durées, la valeur à la place du nom touché).
   Les autres groupes (`TBL POS`, `RAT DET PIT`, `CUT RES MRPH`, `SHP
   PHS`, `FREQ RES`, `TIME FBK`, les mutants) gardent leurs noms : leurs
   valeurs en clair disent ce que le dessin ne dit pas.
5. **`MIX` de `RESO` et de `FXDIST`** (« État de la 14.B », point 1) :
   barre gardée, le curseur entre deux bornes n'a pas été posé, faute
   d'arbitrage.
6. **Manuel** : non touché, images comprises (14.E).

Suite : essai dans la fenêtre ; touches de la 14.D à proposer.

### Arbitrage du 2026-12-26 : touches de la 14.D

Deux jeux proposés, « façon Elektron » retenu par l'utilisateur
(écarté : tout sur la rangée du bas `W X C V B N`, sans parenté avec
les gestes du Digitone). `Retour arrière` vaut `NO`, `Entrée` vaut
`YES`, `Ctrl` vaut la touche de groupe. En mode `EDIT` seulement.

| Geste du Digitone | Dans la fenêtre |
|---|---|
| encodeur + `NO` | `Retour arrière` tenue + touche d'encodeur |
| groupe + `NO` | `Ctrl` + `Retour arrière` |
| groupe + `PLAY` | `Ctrl` + `Maj` + `Retour arrière` |
| groupe + `YES` | `Ctrl` + `Entrée` |
| groupe tenu | `V` tenue |

### État de la 14.D (codée le 2026-12-26, v0.63.0)

Fait : les cinq gestes. Façade : `reset`, `pageDefaults`, `pageSaved`,
`pageRandom` (`host/Facade.h`), qui rendent les réglages à écrire comme
`turn` ; `icon::Marks::values` pour les valeurs chiffrées ;
`SynthHost::savedPatch`, l'état sauvé de chaque partie. 351 tests verts
(348 + 3 : façade 2, dessin 1). L'app compile ; rien n'a été essayé
dans la fenêtre.

Exemple vérifié par test : page `AMP`, `ATK`, `REL` et `LVL` déplacés.
`Retour arrière` + `A` : `ATK` seul revient à son défaut. `Ctrl` +
`Maj` + `Retour arrière` : trois réglages écrits, la page est aux
défauts. `Ctrl` + `Entrée` : `ATK DEC SUS REL` tirés, `LVL` épargné ;
un second appui donne un autre tirage.

Posé en codant, à confirmer à l'usage :

1. **Niveaux épargnés par le hasard** : `LVL` d'un opérateur, de
   l'ampli et de la source, `NLVL`. `MIX` de `RESO` et de `FXDIST`,
   dosages en dernière case, sont tirés. Le hasard sur la page `RESO`
   peut donc tomber sur le son fort du résonateur (écrêtage doux
   arbitré le 2026-12-26, pas encore codé).
2. **`TBL`** : tirée parmi les tables d'usine, pas parmi les fichiers.
3. **Nombre de pas d'un LFO (`LEN`)** : épargné par le hasard, il
   change les pages de `STEPS`. Les pas, eux, sont tirés en demi-tons
   entiers sur toute leur plage ; `TUNE` et `PIT` de même.
4. **Réglage continu** : tiré sur la course de son encodeur (une
   fréquence en octaves, une durée d'enveloppe au cube), pas sur sa
   plage brute.
5. **Hors de tous les gestes** : une case vide, une route libre, un pas
   au-delà du nombre de pas, `LEN` d'un LFO sans liste. Sur le module
   `MOD`, les gestes ne règlent que la profondeur des routes posées.
6. **Modèle de la source changé par un geste** (page commune de `SRC`) :
   ses cases suivent, aux défauts du modèle pour la page aux défauts,
   à leurs valeurs sauvées pour l'état sauvé.
7. **État sauvé sans fichier** : le patch de départ. Après `Cmd` + `S`,
   l'état sauvé est ce qui vient d'être écrit. Le bus, commun aux deux
   parties, revient aux valeurs lues avec le patch de la partie visée.
8. **Pas de retour arrière** : un geste de page ne se défait pas (le
   Digitone non plus) ; `Ctrl` + `Retour arrière` rend la page du
   fichier, pas la page d'avant le geste.
9. **Répétition de touche** : `Ctrl` + `Entrée` tenue tire à la cadence
   de répétition du clavier.
10. **Valeurs chiffrées** : celles du patch, pas les valeurs jouées ;
    l'écriture de l'encodeur tourné (0 à 127, -64 à 63, unités) ; sur
    une route, sa profondeur ; `V` n'a d'effet qu'en `EDIT`, comme les
    quatre autres gestes.
11. **`Retour arrière` avec `Ctrl` ou `Alt` tenue** : pas de retour au
    défaut d'un réglage, l'encodeur garde le rôle que `Ctrl` ou `Alt`
    lui donne.

Suite : essai dans la fenêtre, puis 14.E.

### État de la 14.E (faite le 2026-12-26, v0.63.1)

Fait : `manual/icones.sh` rejoué, 14 images de pages réécrites (les 10
laissées en attente depuis la 14.B, plus celles que touchent la 14.C et
les points de page) ; l'outil `miss-tables-icons` pose les points de
page sur toutes les planches, en passant par la façade (« État de la
14.A », point 9). Textes repris sur le nouvel ordre : « Opérateurs »
(page `OPn`, page d'enveloppe), « Mutants », « Filtres », « Résonateur »,
« Ampli », « Effets » (`FXDIST`), « Bus », « Modulation » (page LFO),
« L'app Mac » (l'avertissement sur les images retiré, les valeurs
jouées de `AMP` à gauche), « État d'avancement ». Quatre planches
regardées en image (`OP2`, `FILTER1`, `LFO1`, `FXDIST`).

À savoir :

1. **Périmètre** : seuls les passages qui décrivent les écrans ont été
   repris. Les fiches « Réglages » (nom, rôle, plage, défaut) citent
   les réglages par leur nom de patch et n'ont pas bougé.
2. **`manual/11-operateurs.md`** : la tabulation devant le titre, en
   ligne 1, n'est pas de ces sessions ; elle est restée hors du commit.
3. **Gestes de page** : décrits dans le tableau des touches de « L'app
   Mac » (14.D), sans exemple pas à pas ni image des valeurs chiffrées.

Slice 14 : tout est codé. Restent l'essai des 14.C et 14.D dans la
fenêtre et les points « posés en codant » à confirmer à l'usage.

### État de l'écrêtage doux du résonateur (codé le 2026-12-26, v0.63.2)

Fait : `Resonators::softClip` (`engine/Resonator.h`), appliqué au son
résonné de chaque voix après `wetGain`, avant le mélange. Tel quel
jusqu'à 1,0 ; au-dessus, 1 + tanh(x - 1), plafond 2,0. 352 tests verts
(351 + 1). Rien n'a été écouté.

Mesure préalable, crête du son résonné par voix : de 0,25 (`bois`) à
3,9 (`caisse`) sur les seize patchs de la bibliothèque ; de 2,2 à 13,0
sur `nuee-basse` avec le résonateur allumé.

Rendus avant / après (`miss-tables-render`, fenêtre de 50 ms la plus
forte, puis crête, en dBFS) :

| Rendu | Avant | Après | Écart |
|---|---|---|---|
| `nuee-basse` tel quel | -27,3 (crête -22,9) | identique | 0 |
| `MODAL`, `MIX` 0,5, `DAMP` 0,3 | -25,8 | -25,8 | 0,0 |
| `MODAL`, `DAMP` 1 | -8,5 (crête 0,0) | -14,1 (crête -10,9) | -5,6 (14,1 - 8,5) |
| `STRING`, `DAMP` 0,3 | -16,1 | -16,8 | -0,7 |
| `STRING`, `DAMP` 0,9 | -4,9 (crête 0,0) | -12,2 (crête -11,2) | -7,3 |
| `SYMPA`, `DAMP` 0,3 | -9,5 | -13,7 | -4,2 |
| `SYMPA`, `DAMP` 0,9 | -4,9 (crête 0,0) | -12,5 (crête -11,2) | -7,6 |
| `STRING REV`, `DAMP` 0,9 | -5,4 (crête 0,0) | -12,6 (crête -11,2) | -7,2 |
| `FM`, `DAMP` 0,9 | -21,1 | -21,1 | 0,0 |

Patchs de la bibliothèque : `bois`, `harpe`, `marimba`, `corde`,
`cordes-accord`, `corde-retard`, `corde-reverbe`, `plaque`, `voix-fm`
rendent le même fichier. `caisse` et `rebond` perdent 0,1 dB,
`chaman`, `fx-echo-montant`, `sympathique`, `sympathiques` moins de
0,05 dB, `vitrail` 1,1 dB (-17,4 à -18,5) : à réécouter.

Lecture : le pire n'atteint plus le limiteur, la crête tient à
-11 dBFS au lieu de 0. Le saut au choix d'un type reste : `nuee-basse`
joue à -27,3 dB, `STRING` à `DAMP` 0,3 donne -16,8, soit +10,5 dB
(27,3 - 16,8), et `DAMP` 0,9 +15,1 dB (27,3 - 12,2), contre +22,4 dB
avant (27,3 - 4,9). L'écrêtage borne, il n'égalise pas.

Posé en codant, à confirmer :

1. **Genou à 1,0, plafond à 2,0** : genou au plein niveau pour ne pas
   toucher les patchs frappés ; un plafond plus bas protégerait mieux
   et changerait `caisse`, `vitrail`, `rebond`.
2. **Par voix** : un accord additionne ses voix, chacune écrêtée à
   part ; le limiteur de sortie reste le dernier rempart.
3. **Valeur non numérique** : elle traverse l'écrêtage, le garde-fou
   du résonateur et celui de la sortie gardent la main.
4. Reste à part, non codé : le saut de niveau lui-même (gain du
   résonateur asservi à son entrée, écarté le 2026-12-26 au profit de
   l'écrêtage). La résonance du filtre à fond est close plus bas.

### Résonance du filtre à fond : mesurée, rien à coder (arbitré le 2026-12-26)

Mesure avant de coder : `nuee-basse` (`filter1.cutoff` 340 Hz, `drive`
0,7), le type et la résonance du filtre 1 seuls changés, les 27 types
à résonance. Fenêtre de 50 ms la plus forte, en dBFS ; le patch tel
quel joue à -27,3.

| Type | `res` 0 | 0,38 | 0,7 | 0,9 | 1 | Crête à 1 |
|---|---|---|---|---|---|---|
| `LP Ldr24` | -18,7 | -27,3 | -30,9 | -14,9 | -12,9 | -8,3 |
| `LP Fat12` | -13,5 | -19,1 | -19,5 | -15,9 | -11,9 | -0,6 |
| `SVF LBH`, `SVF LNH` | -13,5 | -13,5 | -13,5 | -13,5 | -6,9 | -0,6 |
| `LP 8 Pole` | -13,5 | -13,5 | -13,5 | -13,5 | -10,0 | -1,4 |
| `LP 3-Ler` | -13,5 | -19,2 | -19,5 | -18,2 | -14,2 | -3,2 |
| `LP CWarp` | -12,8 | -7,2 | -5,7 | -5,7 | -5,6 | 0,0 |
| `BP Stn12` | -33,7 | -31,7 | -28,8 | -25,4 | -20,2 | -9,5 |
| `HP Stn12` | -33,9 | -31,6 | -28,4 | -25,0 | -20,1 | -7,6 |
| `BP CWarp` | -63,0 | -36,0 | -24,6 | -21,1 | -19,9 | -8,6 |
| `BP RWarp` | -62,8 | -35,4 | -23,5 | -20,9 | -20,6 | -12,2 |

Les 16 autres types restent entre -45,9 et -13,3 à résonance 1, crête
sous -5,7 dBFS.

Lecture : le +13,6 dB relevé sur `LP Ldr24` (27,3 - 13,7 ; ici
27,3 - 12,9 = 14,4) n'est pas un débordement. L'échelle se met à
osciller seule entre `res` 0,7 et 0,9 et sort à -12,9 dB, le niveau
d'un `SVF` à toute résonance (-13,5) ; elle paraît forte parce que le
patch, à `res` 0,38, joue à -27,3. Quatre types seulement dépassent le
plein niveau à résonance 1 et vont au limiteur de sortie : `LP Fat12`,
`SVF LBH` / `LNH`, `LP 8 Pole`, `LP CWarp` (ce dernier dès `res` 0,38).

Proposé : écrêtage doux en sortie de filtre, par voix ; ne rien coder ;
compenser le niveau selon la résonance, type par type. **Retenu par
l'utilisateur : ne rien coder.** L'auto-oscillation à résonance 1 est
le comportement d'un filtre acid, le limiteur de sortie tient les
quatre types qui débordent. Point clos.

### État de la 8.H (codée le 2026-12-26, v0.61.0)

Les trois sous-slices (moteur et hôte, façade, dessin et manuel) sont
codées d'un bloc. 347 tests verts (338 avant ; 9 ajoutés : moteur 3,
hôte 1, façade 4, dessin 1). Jamais essayée dans la fenêtre.

Exemple vérifié par test : `Ctrl` + encodeur 3 jusqu'à `LFO2`,
`Ctrl` + `Alt` + encodeur 3 de six crans (de `OP1` à `FILTER1`, qui
s'ouvre sur `CUT`), encodeur 3 seul pour la profondeur ; sauvé, le
fichier porte `null`, `null`, puis la route en troisième place.

Posé en codant, à confirmer à l'usage :

1. **Ordre des modules de destination** : celui de la fenêtre, `OP1` à
   `OP4`, `SRC`, `MATRIX`, `FILTER1`, `FILTER2`, `RESO`, `AMP`, `ENV1` à
   `ENV3`, `LFO1` à `LFO4`, `ROUTE`, `FX`, `MACRO`, `VOICE`, `ACCENT`
   (22 modules). Les 32 profondeurs de route forment un seul module
   `ROUTE`, les 8 macros un seul module `MACRO`, les effets un seul
   module `FX`.
2. **Module voisin** : `Ctrl` + `Alt` arrive sur le premier réglage du
   module (comme `Ctrl` + `TBL` sur la première table du dossier).
3. **Cases de la source** : seules celles que le modèle du patch nomme
   sont proposées (aucune si la source est `OFF`, `PIT` et `LVL`
   restent). Le compte de 166 destinations du cadrage datait d'avant
   les 32 cases de la slice 13 : il dépend maintenant du modèle.
4. **Nom du réglage dans la case** : celui de sa case sur sa page
   (`CUT`, `RES`, `POS`) ; pour un réglage sans page, la fin de son nom
   (`PITCH`, `GLIDE`, `THRESHOLD`) ; `M5` pour la macro 5, `R3` pour la
   profondeur de la route 3.
5. **Sous le dessin** : le rang de la route à gauche, la profondeur à
   droite, de -64 à 63 comme les autres réglages à signe. Le cadrage ne
   disait rien de cette ligne.
6. **Bandeau à l'encodeur tourné** : la route entière,
   `ROUTE 3=LFO2 FILTER1 CUT +25` ; `ROUTE 3=FREE` sur une case libre
   (la police n'a pas de signe `>`).
7. **Route retirée** : la profondeur est remise à 0 aussitôt, dans la
   copie de la fenêtre comme dans le moteur, et pas seulement oubliée
   à la sauvegarde.
8. **Destination non proposée lue du fichier** (une durée d'enveloppe) :
   le premier cran d'`Alt` rejoint le réglage proposé voisin, dans le
   sens du geste.
9. **Sauver sans avoir touché aux sources ni aux destinations** : la
   liste `routes` garde sa forme, seule la profondeur change en place
   (comportement d'avant la 8.H).
10. **Événement `route`** : un champ entier `extra` ajouté à
    `host::Event` pour la destination (rang dans `note`, source dans
    `velocity`).

Constat : `manual/icones.sh` rejoué réécrit dix images des pages
réordonnées par la slice 14 ; elles ont été laissées telles quelles
(chapitres du manuel à reprendre en 14.E), seule
`19-icone-page-mod.svg` est ajoutée.

## Slice 15 : un patch tiré d'un son de référence (cadrée et arbitrée le 2026-12-26 : propositions 1 à 10 confirmées, veille faite et ses 7 points arbitrés ; 15.A et 15.B codées le 2026-12-26 ; 15.C entamée le 2026-12-26 : socle et modèle de zéro au palier a)

Exemple : on donne à l'outil `HH 909 5 sr2.wav`, ou une basse tirée
d'un morceau ; il écrit `patches/perso/hh-909-5.json`, un patch
complet de miss-tables qui s'en approche, et dit de combien il s'en
écarte. On charge le patch dans l'app et on le retouche.

D'où ça vient : le calage des charleys sur les `HH 909` (« État de la
13.E ») et `tools/cale_fmdrum.py`, qui fait la même chose pour la
seule machine `FM DRUM`, par tirage et mutations, sans rien apprendre.

### Arbitré par l'utilisateur le 2026-12-26

- **Un outil Mac à part**, hors de l'app du synthé et hors du moteur.
- **Un modèle pré-entraîné que l'on affine**, d'emblée, plutôt qu'une
  recherche guidée par l'analyse (ma recommandation de départ, non
  retenue comme point de départ).
- **Un patch complet**, pas seulement `FM DRUM`.
- **Slice 15**, donc après la slice 14.
- Apprentissage automatique et calcul déporté sur ordinateur admis.

### Principe

1. **Fabriquer les exemples** : tirer des patchs au hasard, rendre une
   note de chacun avec le moteur. On obtient des paires (son,
   réglages) dont la réponse est connue, autant qu'on en veut.
2. **Affiner un modèle** : un encodeur audio pré-entraîné lit le son ;
   on lui ajoute des têtes qui prédisent les réglages (une valeur de
   0 à 1 pour un réglage continu, une classe pour un réglage à choix)
   et on l'entraîne sur les paires.
3. **Prédire** : le son de référence passe dans le modèle, qui rend un
   patch.
4. **Retoucher par la mesure** : la prédiction sert de point de départ
   à une recherche courte (le noyau de `cale_fmdrum.py`, étendu), qui
   rend, mesure l'écart au son et corrige. Le modèle donne la bonne
   région, la recherche le dernier ajustement.

### Découpage

| Sous-slice | Contenu |
|---|---|
| 15.A | socle : rendu d'une note seule (`miss-tables-render --note`), table des réglages exportée pour l'outil (nom, plage, choix), mesure d'écart commune tirée de `cale_fmdrum.py`, tirage de patchs jouables |
| 15.B | jeu d'exemples : générateur rejouable, rangé hors du dépôt |
| 15.C | modèle : choix de l'encodeur sur banc, têtes, affinage, évaluation |
| 15.D | outil : son de référence vers patch, retouche par la mesure, rapport d'écart |
| 15.E | manuel : mode d'emploi, limites, ce qu'il faut refaire quand le moteur change |

### Propositions (toutes confirmées le 2026-12-26)

La proposition 7 est révisée par le point V6 de la veille, plus bas.

1. **Où et en quoi** : dossier `miss-tables/match/`, en Python, paquet
   à part (`pyproject.toml`, ruff, mypy strict, pytest, CHANGELOG
   propre), PyTorch pour le modèle. Rien n'entre dans le build C++ ;
   l'outil appelle `miss-tables-render`. Nom de la commande :
   `miss-match`. *(confirmé le 2026-12-26)*
2. **Encodeur pré-entraîné : à choisir sur veille puis sur banc, pas
   de mémoire.** Critères : licence, taille, tenue sur le Mac (M4 Pro),
   et surtout la bande passante. Beaucoup de modèles audio publics
   travaillent à 16 kHz, donc ne voient rien au-dessus de 8 kHz : or
   c'est l'aigu qui a départagé les charleys (énergie de 8 à 20 kHz).
   Si aucun encodeur à large bande ne convient, repli : un encodeur à
   16 kHz complété par l'énergie par bandes à 48 kHz en entrée des
   têtes. La veille va dans VEILLE.md avant de coder la 15.C.
   *(confirmé le 2026-12-26)*
3. **Patch complet par paliers, dans la slice** : le but est le patch
   complet ; le chemin, trois paliers évalués l'un après l'autre.
   (a) percussions sur `FM DRUM`, où `cale_fmdrum.py` donne un repère
   chiffré à battre ; (b) sons tenus : 4 opérateurs, une matrice (un
   seul emplacement), filtre 1, ampli, enveloppes ; (c) source, second
   filtre, résonateur, effets. Le modèle rend aussi la famille du son,
   qui choisit le palier. *(confirmé le 2026-12-26)*
4. **Hors du premier jet** : routes de modulation, LFO, liste de
   matrices, listes de formes, deux parties. Un son de référence est
   une note ; son mouvement lent (vibrato, balayage) n'est pas
   reproduit d'abord. *(confirmé le 2026-12-26)*
5. **Tables d'usine seulement** dans les patchs produits, comme la
   bibliothèque (slice 10) : un patch reste lisible partout. OK
6. **Entrée** : un fichier d'une seule note, 4 s au plus, mono ou
   stéréo. La hauteur est détectée et sert de note jouée ; un accord
   ou une boucle ne sont pas pris. OK
7. **Taille du jeu d'exemples** : à fixer sur banc. Ordre de grandeur :
   le calage a rendu 240 phrases de 7 s en 6,3 s sur 8 fils, soit
   240 / 6,3 = 38 rendus par seconde ; une note de 1,5 s devrait aller
   environ 4 fois plus vite (7 / 1,5 = 4,7), soit quelque 150 notes par
   seconde ; 100 000 exemples = 100 000 / 150 = 11 minutes environ.
   Estimation, à mesurer en 15.B. OK
8. **Entraînement sur le Mac d'abord** ; une machine distante
   seulement si le banc de la 15.C le demande. Poids du modèle et jeu
   d'exemples hors du dépôt (`~/.cache/miss-tables/`). OK
9. **Critère de réussite** : palier (a), faire au moins aussi bien que
   `cale_fmdrum.py` sur les deux `HH 909` (2,19 et 1,92 dB) ; paliers
   (b) et (c), un écart médian sur des exemples tenus à part, chiffré
   après le premier banc, puis l'écoute de l'utilisateur sur des sons
   de son pack. OK
10. **Quand le moteur change** (nouvelle machine, plage modifiée) : le
    jeu d'exemples et l'affinage sont à refaire. L'outil note la
    version de miss-tables qui a rendu ses exemples et refuse d'écrire
    un patch pour une autre version sans le dire. OK

### Limites connues

- Le résultat approche le son, il ne le recopie pas : meilleur sur un
  son de synthèse que sur un enregistrement acoustique.
- Plusieurs patchs très différents peuvent donner le même son
  (rapports d'opérateurs, cases de matrice) : le modèle apprend mal
  une cible ambiguë. C'est la raison d'être de la retouche par la
  mesure (étape 4), qui juge le son et non les réglages.
- Le modèle n'a entendu que des sons de miss-tables : devant un
  enregistrement réel, sa prédiction peut être loin. À mesurer en
  15.C sur des sons du pack avant de conclure.

### Apports de la veille du 2026-12-26 (arbitrés le 2026-12-26)

Le relevé est dans VEILLE.md, section 7. Ce qu'il change ici.

**Arbitré par l'utilisateur le 2026-12-26 :**

- **V1 : oui au modèle entraîné de zéro, s'il est gérable sur le
  Mac.** Il entre au banc de la 15.C avec les pré-entraînés. La
  première mesure de la 15.C est donc le temps d'entraînement sur le
  Mac (M4 Pro) d'un petit transformeur sur mel à 48 kHz ; s'il ne
  tient pas dans une durée acceptable, il sort du banc et l'on reste
  sur un pré-entraîné affiné. Le seuil « gérable » n'est pas chiffré :
  à proposer avec la mesure.
- **V2 à V7 : confirmés.** V6 remplace l'ordre de grandeur de la
  proposition 7 (on part de 100 000 et l'on monte vers le million
  selon la courbe).
- **Licences : aucun usage commercial visé.** Les poids sous licence
  non commerciale ou à accès conditionné (MERT, Stable Audio Open)
  sont admis au banc.

- **Propositions 5 à 10 : confirmées** (« je couvre tout »). Plus
  rien à confirmer avant la 15.A.

- **V1. Mettre un modèle entraîné de zéro au banc de la 15.C, à côté
  des pré-entraînés.** Aucun travail publié n'affine un encodeur
  pré-entraîné : tous entraînent de zéro un transformeur sur
  spectrogramme mel, à la cadence du rendu. Et les seuls modèles
  publics qui voient au-dessus de 16 kHz sont des codecs (DAC, EnCodec
  48 kHz), faits pour reconstruire et non pour ranger des timbres.
  L'arbitrage « pré-entraîné que l'on affine » n'est pas rouvert : la
  proposition 2 dit déjà « sur veille puis sur banc ». Candidats
  proposés au banc : (i) encodeur de DAC 44,1 kHz affiné (MIT) ;
  (ii) LAION-CLAP 48 kHz affiné, après lecture du plafond de son mel ;
  (iii) un encodeur à 16 kHz complété par l'énergie par bandes à
  48 kHz (le repli de la proposition 2) ; (iv) un petit transformeur
  sur mel à 48 kHz, de zéro, comme repère. Le banc tranche, sur le
  palier (a).
- **V2. Forme canonique des patchs tirés (15.A).** Les 4 opérateurs
  sont interchangeables : permuter deux opérateurs et les lignes et
  colonnes de la matrice donne le même son. Une régression répond
  alors par la moyenne des solutions. Proposition : le tirage range
  chaque patch sous une forme unique (ordre des opérateurs fixé par
  une règle, à écrire) avant de le donner au modèle. Remède partiel,
  dit la littérature ; le remède complet (modèle génératif par flow
  matching) est hors du premier jet, à reconsidérer si le palier (b)
  plafonne.
- **V3. Plusieurs candidats avant la retouche (15.D).** Le modèle rend
  k patchs (têtes à choix : les k classes les plus probables ; têtes
  continues : petites variations), on les rend, on garde le meilleur à
  la mesure, puis la recherche courte part de lui. k à fixer au banc.
- **V4. Hauteur et durée tirées dans les exemples (15.A, 15.B).**
  Note tirée sur deux octaves au moins (un jeu rendu sur une seule
  note rate les désaccords), durée de note tirée, vélocité fixe. Les
  percussions gardent leur propre plage.
- **V5. Tirage des réglages calé sur la bibliothèque (15.A).** Chaque
  réglage tiré dans la distribution relevée sur les patchs du dépôt
  (`patches/`, hors `essais/`), élargie, plutôt qu'uniformément ; les
  blocs facultatifs (filtre 2, résonateur, effets, mutants) éteints
  une fois sur deux. À défaut, un tirage uniforme donne surtout du
  bruit et des sons muets.
- **V6. Taille du jeu : viser le million, pas 100 000 (révise la
  proposition 7).** Les travaux lus en prennent 1 à 2 millions. À
  150 notes par seconde (estimation de la proposition 7) :
  1 000 000 / 150 = 6 667 s, soit 1 h 51 min. Place : Bruford tient
  1 000 000 d'exemples de 4 s en 22 Go de mel à 64 bandes ; à 128
  bandes et 1,5 s, 22 x 2 x 1,5 / 4 = 16,5 Go environ. On garde le
  mel, pas le son. Commencer à 100 000 et tracer l'écart en fonction
  de la taille pour savoir où s'arrêter.
- **V7. Mesure d'écart : garder celle de `cale_fmdrum.py` comme juge,
  lui ajouter deux mesures de la littérature.** Écart spectral
  multi-échelle et ressemblance de l'enveloppe RMS, rendus dans le
  rapport à côté de l'écart par bandes (16 bandes x 3 fenêtres). Pas
  de mesure sur les réglages. Aucune mesure n'est bonne partout :
  l'écoute de l'utilisateur reste le dernier juge (proposition 9).

Confirmé par la veille, sans changement : la chute hors domaine
(« Limites connues », troisième point) est forte chez tous, d'un
facteur 2 environ sur l'écart spectral (6,13 → 11,04 et 15,40 chez
Hayes) ; la retouche par la mesure est le seul remède à notre portée,
le synthé n'étant pas dérivable.


### État de la 15.A (codée le 2026-12-26, miss-match v0.2.0, jamais écoutée)

Fait, dans `tools/Render.cpp` et `match/` (47 tests verts, dont 6 avec
le vrai moteur) :

- **Rendu d'une note** : `miss-tables-render <patch> <wav> --note 45
  --dur 0.3 --vel 0.9 --tail 0.5`. La note part au premier
  échantillon, est relâchée après `--dur`, puis `--tail` de queue. La
  phrase d'origine est inchangée.
- **Table des réglages** : `miss-tables-render --params` écrit en JSON
  les 243 réglages (nom, plage, défaut, choix, Hz ou non), les cases
  dont chacun des 19 modèles de source se sert (29 pour `FM DRUM`, 7
  pour `SWARMER`) et les types de case de la matrice. miss-match la
  lit (`miss_match.engine.load_param_table`) : rien n'est recopié en
  Python.
- **Mesure d'écart commune** : `miss_match.bands` porte la mesure de
  `cale_fmdrum.py` (16 bandes x 3 fenêtres), que l'outil de calage lit
  désormais là. Vérifié : même tirage, même graine, mêmes écarts
  avant et après (10,09 puis 8,73 dB), même patch écrit.
  `miss_match.gap` y ajoute les deux mesures du point V7 ;
  `miss-match gap <référence> <rendu> [--court]` rend les trois.
- **Tirage** : `miss-match draw <dossier> --palier a|b|c --nombre 200
  --graine 7 [--rendre]`. Sur 200 patchs rendus par palier : 196
  s'entendent en (a) (98 %), 190 en (b) (95 %), 184 en (c) (92 %).
- **Prémisse du point V2 vérifiée au rendu** : sur 12 patchs du
  palier (b) dont on permute les opérateurs, 11 sont identiques à
  l'échantillon près (écart de 0,00003 au plus), un s'écarte de
  0,13 dB à l'écart par bandes (réinjection, sensible à l'ordre de
  calcul). La permutation est donc bien une ambiguïté du patch.

Posé en codant, à confirmer :

1. **Règle de la forme canonique (V2)**. Un opérateur qui ne compte
   pas dans le son (ni entendu, ni modulateur d'un opérateur qui
   compte) est éteint : niveau 0, autres réglages au défaut, ses cases
   retirées. Les autres sont rangés par rapport croissant, puis rang
   de table, niveau décroissant, désaccord croissant ; les éteints en
   dernier. Les patchs tirés écrivent leur matrice en cases, jamais en
   préréglage.
2. **Tirage d'un réglage (V5)**. Une fois sur 5, dans toute la plage.
   Sinon une valeur relevée dans la bibliothèque (le défaut quand le
   patch ne l'écrit pas), gardée telle quelle une fois sur deux (les
   rapports entiers restent entiers), sinon déplacée d'un écart-type
   de 10 % de la plage. La plage se parcourt en octaves pour les Hz,
   en racine cubique pour les durées d'enveloppe.
3. **Palier (a)** : les mêmes réglages que `cale_fmdrum.py` plus
   `SDEP` et l'enveloppe d'ampli, tirés dans les seuls patchs
   `FM DRUM` du dépôt (10 patchs). Opérateurs à 0, `amp.level` et
   `source.level` à 1.
4. **Palier (b)** : par opérateur ratio, detune, level, table,
   position et son enveloppe ; pas `pan` (la mesure est mono), ni
   `pitch` (double emploi avec `ratio`), ni `phase`, ni `morph`.
   Matrice : chaque case sonne 15 fois sur 100 (2,4 cases sur 16 en
   moyenne), types `phase` 80 %, `ring` 10 %, `sync` 10 % ; chaque
   opérateur sort une fois sur deux, un au moins. `amp.level` reste au
   défaut : les trois mesures ne voient pas le niveau.
5. **Palier (c)** : cinq blocs éteints une fois sur deux chacun :
   mutants, source, filtre 2 (avec `filter.routing` et les envois
   `opN.filter2`), résonateur, effets (1 à 3 cases). Effets `LFO` et
   `LFO2` hors tirage (proposition 4) ; un second (`COMB2`) sans son
   principal juste avant devient le principal. Réglages hors case des
   effets (`fx.dist.*`, `fx.filt.res`...) et bus laissés au défaut.
6. **Note et durée (V4)** : paliers (b) et (c), notes 36 à 72 (trois
   octaves), tenue de 0,1 à 1 s ; palier (a), notes 28 à 40, tenue de
   0,05 à 0,3 s. Queue de 0,5 s, vélocité 0,9. Une attaque plus longue
   que la note est ramenée à la durée de la note.
7. **« S'entend »** : crête du rendu d'au moins -50 dBFS. Les muets
   (2 à 8 % selon le palier) ne sont pas retirés par le tirage : c'est
   au générateur de la 15.B de les rejeter.
8. **Écart multi-échelle (V7)** : six fenêtres de 1,3 à 42,7 ms,
   48 bandes de 50 Hz à 20 kHz, niveaux en dB sous la bande la plus
   forte de chaque son (plancher -60 dB), moyenne des écarts là où un
   des deux sons s'entend. Les fenêtres sont des durées : une
   référence à 44,1 kHz se compare sans rééchantillonnage (moins de
   1 dB d'écart pour un même son aux deux cadences). Il compte aussi
   la durée : charley fermé contre ouvert donne 23,9 dB, contre un
   kick 22,3 dB, quand l'écart par bandes donne 10,9 et 21,7 dB.
9. **Ressemblance d'enveloppe (V7)** : corrélation des enveloppes RMS
   par trames de 10 ms, de -1 à 1.
10. **Suréchantillonnage x2** par défaut au rendu d'une note, comme
    `cale_fmdrum.py`, pour que les repères de 2,19 et 1,92 dB restent
    comparables. À revoir en 15.B si la cadence compte.
11. **Version de miss-tables non montée** : `--note` et `--params` ne
    changent pas le son. Entrée rangée sous « Non publié ».

Cadence relevée, pour la proposition 7 : 200 notes rendues en 16 s par
un seul fil, soit 200 / 16 = 12 notes par seconde, x2 compris. Sur 8
fils on attend de l'ordre de 12 x 8 = 100 notes par seconde, sous les
150 de l'estimation. À mesurer en 15.B.

### État de la 15.B (codée le 2026-12-26, miss-match v0.3.0, trois jeux de 100 000 écrits le 2026-12-26)

Exemple : `uv run miss-match dataset --palier a --nombre 100000
--graine 1` écrit 100 lots de 1 000 exemples dans
`~/.cache/miss-tables/match/jeux/a-g1/`. Relancée, la commande ne
refait que ce qui manque ; avec `--nombre 1000000`, elle agrandit le
jeu sans toucher aux lots déjà écrits.

Fait, dans `tools/Render.cpp` et `match/` (66 tests verts, dont 11
avec le vrai moteur ; ruff et mypy propres) :

- **Rendu par lot** : `miss-tables-render --notes <liste.tsv>`. Relevé
  de départ : un rendu d'une note prend 77 ms, dont 75 pour calculer
  les tables d'usine au lancement et 2 pour la note. Le lot calcule les
  tables une fois, puis rend chaque note dans un processus fils, qui
  part de l'état d'un lancement neuf (graines de bruit comprises).
  Vérifié : 1 200 rendus sur 1 200 identiques à l'octet à ceux de
  `--note` (200 patchs x 3 paliers x 2 suréchantillonnages).
- **Générateur** : `miss_match.dataset`. L'exemple de rang n est tiré
  d'une graine faite de la graine du jeu, du palier, de n et du nombre
  de tirages refusés avant lui. Il ne dépend donc ni du nombre de
  processus, ni de la taille des lots, ni des autres exemples (vérifié
  : mêmes mel pour 3 lots de 20 sur 3 processus et 1 lot de 60 sur 1).
- **Rejet des muets** (« État de la 15.A », point 7) : un rendu sous
  -50 dBFS de crête est retiré et son rang tiré de nouveau. Relevé sur
  4 000 exemples par palier : (a) 71 tirages retirés sur 4 071, soit
  1,7 % ; (b) 232 sur 4 232, soit 5,5 % ; (c) 440 sur 4 440, soit
  9,9 %.
- **Fiche du jeu** (proposition 10) : `jeu.json` note la version de
  miss-tables, le numéro du tirage, l'empreinte de la bibliothèque,
  les réglages du mel. La commande refuse de compléter un jeu fait
  avec autre chose.

Cadence relevée (propositions 7 et V6), Mac M4 Pro, 4 000 exemples,
tirage, rendu, mel et écriture compris :

| Palier | Suréch. | Processus | Exemples par seconde |
|---|---|---|---|
| a | x2 | 8 | 456 |
| b | x2 | 8 | 356 |
| c | x2 | 8 | 272 |
| c | x1 | 8 | 340 |
| c | x2 | 4 | 149 |
| c | x2 | 10 | 280 |
| c | x2 | 14 | 261 |

Ce que ça donne au palier (c), le plus lent : 100 000 exemples en
100 000 / 272 = 368 s, soit 6 min 8 s ; 1 000 000 en 1 000 000 / 272 =
3 676 s, soit 1 h 1 min (l'estimation de V6 donnait 1 h 51 min). Au
palier (a) : 100 000 / 456 = 219 s, soit 3 min 39 s.

Place relevée, lots compressés : (a) 19,8 Mo pour 4 000 exemples, soit
19 800 / 4 000 = 4,95 ko par exemple ; (b) 12,0 Mo, soit 3,0 ko ;
(c) 19,1 Mo, soit 4,8 ko. Un jeu de 100 000 tient donc 300 à 500 Mo,
un jeu de 1 000 000 de 3 à 5 Go (V6 estimait 16,5 Go).

Posé en codant, à confirmer :

1. **Mel** : 128 bandes de 20 Hz à 20 kHz (échelle mel), fenêtre de
   Hann de 2 048 points (42,7 ms) complétée de zéros à 4 096 pour que
   les bandes graves ne soient pas vides, mono (canaux moyennés). Pas
   de 512 points (10,7 ms) aux paliers (b) et (c), soit 141 trames
   pour 1,5 s ; pas de 256 points (5,3 ms) au palier (a), soit 150
   trames pour 0,8 s. Ces réglages sont ceux de l'entrée du modèle
   entraîné de zéro : si le banc de la 15.C en veut d'autres, le jeu se
   refait (quelques minutes à 100 000).
2. **Niveaux sur un octet** : dB par pas de 0,5 dB, de -100 à
   +27,5 dB (0 dB = un sinus à pleine échelle, à quelques dB près).
   L'erreur d'arrondi est de 0,25 dB au plus.
3. **Le son n'est gardé que sur demande** (`--son`, mono 16 bits dans
   le lot). V6 dit « on garde le mel, pas le son », mais les candidats
   pré-entraînés du banc (encodeur de DAC, CLAP) lisent une forme
   d'onde, pas notre mel : le jeu du banc de la 15.C devra être écrit
   avec `--son`, ou les rendus rejoués à la volée.
4. **Suréchantillonnage x2 gardé** (« État de la 15.A », point 10) :
   le x1 ne gagne que 340 / 272 = 1,25 fois, et les exemples restent
   rendus comme les repères de `cale_fmdrum.py`.
5. **8 processus par défaut** (`--fils`) : 10 n'apportent que 3 %, 14
   font moins bien.
6. **Lots de 1 000 exemples** (`--lot`), un `.npz` compressé et un
   `.jsonl.gz` par lot. Le patch est gardé en entier, tel que tiré :
   la mise en forme des cibles (valeurs de 0 à 1, classes) est laissée
   aux têtes de la 15.C.
7. **8 tirages au plus par rang** ; au-delà la commande s'arrête et
   dit le rang (jamais atteint sur les 28 000 exemples du banc).
8. **Empreinte de la bibliothèque dans la fiche** : le tirage est calé
   sur `patches/` (V5), donc ajouter ou retoucher un patch du dépôt
   change les exemples d'une même graine. Un jeu commencé avant ne se
   complète plus : il reste lisible, mais s'agrandit dans un autre
   dossier. Même règle pour le numéro du tirage
   (`miss_match.draw.DRAW_VERSION`), à monter à la main quand une
   règle du tirage change.
9. **Dossier** : `~/.cache/miss-tables/match/jeux/<palier>-g<graine>/`
   (proposition 8), ou `--dossier`.

Jeux écrits le 2026-12-26, graine 1, moteur 0.67.1, x2, sans `--son`,
sur le disque externe (`--dossier`), le disque du Mac n'ayant que
12 Go libres :

| Dossier | Exemples | Durée | Cadence | Tirages muets retirés | Place |
|---|---|---|---|---|---|
| `/Volumes/xtreme/miss-match/jeux/a-g1/` | 100 000 | 211,8 s | 472 par seconde | 1 607 (1,6 %) | 494,0 Mo |
| `/Volumes/xtreme/miss-match/jeux/b-g1/` | 100 000 | 268,2 s | 373 par seconde | 6 349 (6,0 %) | 298,3 Mo |
| `/Volumes/xtreme/miss-match/jeux/c-g1/` | 100 000 | 348,6 s | 287 par seconde | 10 748 (9,7 %) | 475,0 Mo |

Total : 211,8 + 268,2 + 348,6 = 828,6 s, soit 13 min 49 s, et
494,0 + 298,3 + 475,0 = 1 267 Mo. Part des muets : retirés /
(100 000 + retirés). Le dossier par défaut du code reste
`~/.cache/miss-tables/match/jeux/` (proposition 8). Les monter vers le
million se fera sur ce disque, selon la courbe de la 15.C (V6).


### État de la 15.C (entamée le 2026-12-26, miss-match v0.5.0 : socle et modèle de zéro au palier a ; entraînement sur 300 000 puis 1 000 000 lancé le 2026-12-26 au soir, résultats à reporter ; jamais écoutée)

Exemple : `uv run miss-match train /Volumes/xtreme/miss-match/jeux/a-g1
--nom a-zero-100k --epoques 20` entraîne un transformeur sur 98 000
exemples et écrit `~/.cache/miss-tables/match/modeles/a-zero-100k/`
(18 Mo) ; `miss-match evaluate a-zero-100k` dit son écart au son ;
`miss-match predict a-zero-100k "HH 909 5 sr2.wav" hh5.json` en tire un
patch.

La 15.C est découpée en trois parts (découpage posé en codant, à
confirmer) :

| Part | Contenu | État |
|---|---|---|
| 15.C1 | cibles et têtes du palier a, modèle entraîné de zéro (candidat iv de V1), temps d'entraînement sur le Mac, évaluation au son | fait le 2026-12-26 |
| 15.C2 | banc des pré-entraînés sur le palier a : encodeur de DAC, CLAP, 16 kHz + bandes (candidats i à iii) ; le banc tranche | calculs finis le 2026-12-28 : CLAP affiné 6,16 dB en tête ; banc à trancher |
| 15.C3 | cibles des paliers b et c (matrice, blocs éteints, famille du son), entraînement de l'encodeur retenu, courbe de l'écart selon la taille du jeu (V6) | à venir |

Fait, dans `match/` (80 tests verts, dont 12 avec le vrai moteur ; ruff et
mypy propres) :

- **Cibles** (`miss_match.targets`) : au palier a, 31 valeurs de 0 à 1
  (les 4 temps de l'ampli, `source.pitch`, 26 cases de `FM DRUM`) et 3
  classes (`ALGO` parmi 7, `NRST` et `NRM` parmi 2). Aller et retour
  patch, cibles, patch vérifié.
- **Modèle de zéro** (`miss_match.model`) : transformeur de 6 couches
  de 256 valeurs, 4 822 826 poids, sur le mel découpé en 8 x 15 pavés
  de 16 bandes x 10 trames.
- **Entraînement** (`miss_match.train`), **évaluation au son**
  (`miss_match.evaluate`), commandes `train`, `evaluate`, `predict`.

**Première mesure (V1) : temps d'entraînement sur le Mac (M4 Pro,
MPS).** 98 000 exemples, 20 époques : 2 597 s, soit 43 min 17 s
(124,5 s par époque en moyenne hors perturbation ; 98 000 x 20 /
2 597 = 755 exemples par seconde). À cette cadence, un jeu de
1 000 000 : 1 000 000 / 755 = 1 325 s, soit 22 min par époque ; 20
époques = 26 500 s, soit 7 h 22 min. **Seuil « gérable » proposé : une
nuit (8 h) pour un entraînement final, une heure pour un essai de
banc.** Le modèle de zéro tient ces deux seuils ; il reste donc au
banc.

**Écart au son, 500 exemples tenus à part** (médiane, quartiles entre
parenthèses ; fenêtres longues de 0 à 180 ms) :

| | Écart par bandes | Écart multi-échelle | Enveloppe |
|---|---|---|---|
| `a-zero-100k` (98 000 exemples) | 7,24 dB (5,02 à 10,29) | 10,29 dB (8,51 à 12,56) | 0,959 |
| `a-zero-10k` (10 000 exemples, `--lots 10`, 265 s) | 9,20 dB (6,84 à 12,91) | 12,53 dB (10,48 à 16,01) | 0,931 |
| repère « hasard » (patch d'un autre exemple, même note) | 13,21 dB (9,64 à 17,35) | 18,86 dB (15,50 à 22,32) | 0,764 |

Le modèle ramène l'écart par bandes de 13,21 à 7,24 dB, soit 7,24 /
13,21 = 55 % du hasard.

**Sur les `HH 909` du pack, modèle seul, sans retouche** (note 33 ;
`~/Documents/samples/solaris/07 HAT/`) :

| Référence | Tenue, fenêtres | Écart par bandes | Multi-échelle | Enveloppe | Repère de `cale_fmdrum.py` (avant / après calage) |
|---|---|---|---|---|---|
| `HH 909 5 sr2.wav` (ouvert) | 0,3 s, longues | 9,21 dB | 12,01 dB | 0,993 | 6,85 / 2,19 dB |
| `HH 909 4 sr2.wav` (ouvert) | 0,3 s, longues | 9,15 dB | 11,19 dB | 0,972 | non mesuré |
| `HH 909 1 sr2.wav` (fermé) | 0,05 s, courtes | 5,19 dB | 7,59 dB | 0,998 | 5,70 / 1,92 dB |

La tenue donnée change peu : `HH 909 5` à 0,1 et 0,2 s de tenue donne
9,68 et 9,22 dB ; `HH 909 1` à 0,1 s, 5,14 dB. Les repères de
`cale_fmdrum.py` sont mesurés sur la phrase et non sur une note seule :
la comparaison est indicative.

Ce que ces relevés disent :

1. **Le modèle seul n'atteint pas le critère de la proposition 9**
   (2,19 et 1,92 dB), et de loin : 9,21 et 5,19 dB. Sur l'ouvert il
   fait moins bien que le patch écrit à la main avant calage (6,85 dB).
   C'est attendu : le critère vise l'outil entier, retouche par la
   mesure comprise (15.D).
2. **L'erreur sur les réglages ne dit presque rien.** Sur les exemples
   tenus à part, l'erreur moyenne des valeurs est de 0,1494 contre
   0,1678 pour « toujours répondre la médiane », et les classes sont
   justes à 74,4 % contre 74,1 % pour la classe majoritaire ((49,8 +
   90,7 + 81,8) / 3). Pourtant l'écart au son est presque divisé par
   deux. C'est la deuxième limite connue, mesurée : la plupart des 31
   réglages de `FM DRUM` ne se lisent pas dans le son (une régression
   linéaire de contrôle n'en lit que trois : hauteur, `DEC`, `NLEV`),
   et le modèle répond pour eux une valeur moyenne. V7 est confirmé :
   on juge au son.
3. **Le modèle sur-apprend dès l'époque 16** : la perte d'entraînement
   baisse encore (0,8439 à 0,8202) quand l'erreur à part ne bouge plus
   (0,1492 à 0,1494). Plus d'exemples aident (V6) : de 10 000 à 98 000
   exemples, l'écart par bandes passe de 9,20 à 7,24 dB, soit
   9,20 - 7,24 = 1,96 dB de gagné pour dix fois plus d'exemples. Deux
   points seulement ; la courbe est à compléter en 15.C3 avant de
   monter vers le million.
4. **Hors domaine** : de 7,24 dB (médiane du jeu) à 9,2 dB sur les deux
   charleys ouverts, soit 9,2 / 7,24 = 1,27 fois. La chute est plus
   faible que le facteur 2 de la littérature, sur deux sons seulement.

Posé en codant, à confirmer :

1. **Case à crans** : une classe jusqu'à 16 crans ; au-delà (`PHC`, 92
   crans) une valeur continue ramenée au cran le plus proche.
2. **Le niveau est retiré à l'entrée du modèle** : dB sous la bande la
   plus forte du son, sur 80 dB. Les mesures d'écart ne voient pas le
   niveau, et un sample du pack n'arrive pas au niveau des rendus.
3. **La note jouée et la durée tenue entrent dans le modèle**, à côté
   du mel : sans elles, `source.pitch` et la note se confondent.
   Conséquence pour la 15.D : il faut les lui donner. Pour une
   percussion, la hauteur détectée (proposition 6) n'a pas de sens :
   `predict` prend la note 33 (celle de `cale_fmdrum.py`) et 0,2 s de
   tenue par défaut.
4. **Forme du modèle de zéro** : pavés de 16 bandes x 10 trames
   (53 ms), 120 pavés + 1 jeton pour la note et la tenue, moyenne des
   jetons en sortie. Aucun essai d'autre forme n'a été fait.
5. **Perte** : écart absolu moyen sur les valeurs + entropie croisée
   moyenne des classes. AdamW, pas de 3e-4 monté sur 5 % des pas puis
   descendu en cosinus, paquets de 256, 20 époques.
6. **Exemples tenus à part** : les 2 derniers lots du jeu (2 000
   exemples), jamais vus à l'entraînement ; `--lots N` n'entraîne que
   sur les N premiers, pour la courbe de taille.
7. **Repère « hasard »** de l'évaluation : le patch de l'exemple
   suivant, joué à la note et à la tenue de l'exemple jugé.
8. **Dossier des modèles** : `~/.cache/miss-tables/match/modeles/<nom>/`
   (proposition 8), `modele.pt` et `modele.json`.
9. **`predict` ne lit que du 48 kHz** et refuse le reste ; le
   rééchantillonnage est laissé à la 15.D.
10. **Dépendance** : PyTorch 2.16 (760 Mo de `.venv` en tout).
11. **`draw.py`** : `to_unit` et `from_unit` deviennent publics,
    `drum_frame` porte le cadre fixe du palier a (mis en commun avec
    les cibles). Le tirage ne change pas (`DRAW_VERSION` reste à 1).

**Version du moteur dans la fiche d'un jeu (arbitré le 2026-12-26 : vérification par rejeu, issue b).** Les trois
jeux ont été rendus par le moteur 0.67.1 ; le dépôt est passé en 0.68.0
(8.G, des pages de la fenêtre). Vérifié le 2026-12-26 : 100 exemples
de chaque jeu rejoués par le moteur 0.68.0 donnent des mel identiques
à l'octet (300 sur 300), le son n'a donc pas bougé. Mais la règle de la
proposition 10 compare les numéros : `miss-match dataset` refuse
aujourd'hui d'agrandir `a-g1` vers le million, et `predict` prévient
à chaque appel. Deux issues : (a) une « version du son » à part dans le
moteur, montée seulement quand un rendu change ; (b) garder le numéro
du moteur et ajouter à `dataset` une vérification par rejeu (un lot
rejoué identique vaut accord). **L'utilisateur retient (b).** Codé en
v0.5.0 : quand seule la version du moteur diffère, `miss-match
dataset` rejoue les 100 premiers exemples du jeu ; mel identiques à
l'octet, la fiche prend la nouvelle version et garde l'ancienne dans
`replayed` ; sinon refus, comme avant. Fait sur `a-g1` le 2026-12-26 :
fiche passée de 0.67.1 à 0.68.0. `predict` prévient encore quand la
fiche d'un modèle porte un autre moteur que le dépôt (les modèles
`a-zero-10k` et `a-zero-100k` portent 0.67.1).

**Gros entraînement (demandé par l'utilisateur le 2026-12-26 : 300 000
puis 1 000 000, modèle de zéro, palier a).** Chaîne lancée le
2026-12-26 à 21 h 42 en tâche détachée :
`/Volumes/xtreme/miss-match/journal/chaine-a-zero.sh`, relevé dans
`chaine-a-zero.log` à côté. Étapes : `a-g1` porté à 1 000 000
(900 000 / 456 = 33 min attendues) ; `a-zero-10k` et `a-zero-100k`
rejugés sur les nouveaux exemples tenus à part (lots 998 et 999, que
ni l'un ni l'autre n'a vus) ; `a-zero-300k` (`--lots 300`, 300 000 x
20 / 755 = 2 h 12 min attendues) ; `a-zero-1m` (998 000 x 20 / 755 =
7 h 21 min attendues) ; chaque modèle est jugé sur 500 exemples et sur
les trois `HH 909` (patchs et rendus dans
`/Volumes/xtreme/miss-match/essais/`). Fin attendue le 2026-12-27 vers
8 h. Résultats ci-dessous. Trois retouches l'ont précédée
(v0.5.0, 84 tests verts dont 12 avec le vrai moteur) : le rejeu
ci-dessus ; le mel gardé en mémoire centrale (19,2 Go pour un
million, cadence inchangée) ; l'état gardé à chaque époque
(`reprise.pt`), pour qu'une coupure ne coûte qu'une époque : relancer
la même commande `train` reprend où elle s'était arrêtée.

**Résultats du gros entraînement (chaîne finie le 2026-12-27 à 7 h 22,
sans coupure).** Jeu `a-g1` porté à 1 000 000 en 1 738,4 s (900 000 /
1 738,4 = 518 exemples par seconde, 14 430 muets retirés, 4 941,5 Mo).
Les quatre modèles sont jugés sur les mêmes 500 exemples tenus à part
(lots 998 et 999), médiane et quartiles, hasard = 12,55 dB par bandes,
17,98 dB multi-échelle, 0,787 d'enveloppe :

| Modèle | Exemples | Durée | Bandes (quartiles) | Multi-échelle | Enveloppe | Erreur des valeurs, au mieux | Classes, au mieux |
|---|---|---|---|---|---|---|---|
| `a-zero-10k` | 8 000 | 265 s | 8,75 dB (6,26 à 12,18) | 12,17 dB | 0,923 | | |
| `a-zero-100k` | 98 000 | 2 597 s | 7,22 dB (4,76 à 10,29) | 10,52 dB | 0,949 | 0,1493 (époque 15) | 74,8 % |
| `a-zero-300k` | 300 000 | 7 596 s | 6,31 dB (4,16 à 9,75) | 9,32 dB | 0,959 | 0,1374 (époque 16) | 75,3 % |
| `a-zero-1m` | 998 000 | 25 190 s | 5,13 dB (3,19 à 8,19) | 7,73 dB | 0,977 | 0,1261 (époque 16) | 76,1 % |

Lecture. (1) La courbe de taille ne plafonne pas : 8,75 - 7,22 =
1,53 dB gagnés de 10 000 à 100 000, puis 7,22 - 6,31 = 0,91 dB de
100 000 à 300 000 et 6,31 - 5,13 = 1,18 dB de 300 000 à un million,
soit 0,91 + 1,18 = 2,09 dB sur la dernière décade contre 1,53 sur la
précédente. Le million comble (12,55 - 5,13) / 12,55 = 59 % de l'écart
du hasard, contre (12,55 - 7,22) / 12,55 = 42 % pour 100 000.
(2) Durées : 7 596 s = 2 h 07 pour 300 000 (300 000 x 20 / 7 596 = 790
exemples par seconde), 25 190 s = 7 h 00 pour le million (998 000 x 20
/ 25 190 = 792) ; le million tient dans le seuil proposé d'une nuit.
(3) Les deux gros modèles cessent de progresser sur les exemples tenus
à part vers l'époque 16 alors que la perte d'entraînement descend
encore (0,7667 puis 0,7411 pour le million) : léger sur-apprentissage
de fin de course, sans dégât (0,1261 puis 0,1264). (4) Les classes
restent à 76,1 % au mieux contre 74,1 % pour la classe majoritaire :
`ALGO`, `NRST` et `NRM` ne se lisent toujours presque pas dans le mel.

`HH 909` du pack, modèle seul, note 33 (écart par bandes / multi-échelle
/ enveloppe) :

| Son | `a-zero-100k` | `a-zero-300k` | `a-zero-1m` |
|---|---|---|---|
| HH 5 | 9,21 / 12,01 / 0,993 | 5,68 / 10,37 / 0,967 | 3,41 / 7,19 / 0,986 |
| HH 4 | 9,15 / 11,19 / 0,972 | 4,90 / 9,28 / 0,985 | 6,90 / 8,17 / 0,989 |
| HH 1 (`--court`) | 5,19 / 7,59 / 0,998 | 5,76 / 7,34 / 0,983 | 5,41 / 7,26 / 0,925 |

Le million gagne nettement sur HH 5 (9,21 à 3,41 dB), fait moins bien
que 300 000 sur HH 4 (6,90 contre 4,90) et ne bouge pas sur HH 1 : sur
trois sons réels la mesure est bruitée, et le critère de la slice
(2,19 et 1,92 dB) n'est atteint par aucun modèle seul ; il reste dû à
la retouche par la mesure (15.D). Rien n'a été écouté. Patchs et
rendus dans `/Volumes/xtreme/miss-match/essais/`.

Pour la 15.C2 : les candidats pré-entraînés lisent une forme d'onde
(« État de la 15.B », point 3). Il faudra un jeu du palier a écrit avec
`--son` (100 000 x 0,8 s x 48 000 x 2 octets = 7,7 Go avant
compression, sur le disque externe) et les poids téléchargés hors du
disque du Mac (14 Go libres).

#### 15.C2 : banc des pré-entraînés (entamée le 2026-12-27 ; étape 1 « encodeurs gelés » miss-match v0.6.0, étape 2 « affinage » v0.7.0 codée le 2026-12-28, AST affiné 6,91 dB, CLAP affiné sur 8 époques 6,16 dB le 2026-12-28 ; banc à trancher)

Exemple : `miss-match features /Volumes/xtreme/miss-match/jeux/a-son-g1
--encodeur dac` passe le son des 100 000 exemples dans l'encodeur gelé
de DAC et écrit ses jetons dans
`/Volumes/xtreme/miss-match/traits/a-son-g1-dac/` ; `miss-match train
.../a-son-g1 --nom a-gele-dac --traits .../a-son-g1-dac` entraîne le
lecteur sur ces jetons ; `evaluate` et `predict` marchent comme avant.

**Arbitré par l'utilisateur le 2026-12-27 :**

- **Taille du banc : 100 000 exemples**, pour se comparer à
  `a-zero-100k`.
- **Méthode en deux étapes : gelé puis affiné.** Étape 1 : encodeur
  gelé, ses sorties calculées une fois, seul le lecteur s'entraîne.
  Étape 2 : affinage complet du ou des meilleurs, après mesure de la
  cadence, et avec l'accord de l'utilisateur si cela dépasse une nuit.
- **Candidat (iii) : AST** (16 kHz, BSD-3-Clause), complété par
  l'énergie par bandes à 48 kHz.
- **Poids sur le disque externe** (`/Volumes/xtreme/miss-match/poids/`,
  2,1 Go) ; dépendances dans un groupe optionnel `banc` de
  `pyproject.toml` (`transformers`, `torchaudio`), hors de
  l'installation de base.

Fait, dans `match/` (90 tests verts, dont 12 avec le vrai moteur ; ruff
et mypy propres) :

- **Jeu du banc** `a-son-g1` : 100 000 exemples du palier a écrits avec
  le son, même graine que `a-g1`, en 228,2 s (100 000 / 228,2 = 438
  exemples par seconde), 2 795,8 Mo une fois compressé. Contrôle : le
  mel du lot 98 est identique à l'octet à celui de `a-g1`. Les exemples
  tenus à part (lots 98 et 99) sont donc ceux de la première mesure de
  `a-zero-100k` : 7,24 dB d'écart par bandes médian, 13,21 au hasard.
- **`features.py`** : trois encodeurs gelés, lus par `transformers`.
  Le niveau est retiré à l'entrée (crête ramenée à 1), comme pour le
  mel.

  | Nom | Poids publics | Poids | Lit | Jetons par exemple |
  |---|---|---|---|---|
  | `dac` | `descript/dac_44khz`, encodeur avant quantification | 22,3 M | 44,1 kHz, jusqu'à 22 kHz | 68 x 1 024 |
  | `clap` | `laion/larger_clap_general`, encodeur audio | 67,8 M | 48 kHz, mel plafonné à 14 kHz | 64 x 1 024 |
  | `ast-bandes` | `MIT/ast-finetuned-audioset-10-10-0.4593` | 86 M environ | 16 kHz, jusqu'à 8 kHz | 108 x 768, plus 1 jeton de bandes |

- **`TokenTransformer`** (`model.py`) : le tronc du modèle de zéro
  (6 couches de 256, 4 têtes, jeton de note et de tenue, moyenne des
  jetons, mêmes sorties), où une normalisation et une couche linéaire
  remplacent le découpage du mel en pavés. Les quatre candidats ont
  donc le même lecteur : seule l'entrée change.
- **`train --traits`**, `evaluate`, `predict` : les traits prennent la
  place du mel ; la fiche du modèle note leur dossier. Pour un son de
  référence, `predict` recharge l'encodeur.

Posé en codant, à confirmer :

1. **Le plafond du mel de CLAP est 14 kHz** (lu dans son extracteur :
   50 Hz à 14 kHz, 64 bandes, 10 s). La veille l'avait laissé « non
   trouvé ». CLAP ne voit donc pas la bande de 14 à 20 kHz.
2. **Variante de CLAP : `larger_clap_general`** (sons de toute sorte),
   plutôt que la variante musique : les exemples sont des percussions
   isolées.
3. **CLAP reçoit le son répété sur ses 10 s** (réglage par défaut de
   son extracteur), pas complété par du silence.
4. **AST ne lit que la première seconde** (96 trames de 10 ms) : ses
   places sont gardées pour les 12 x 9 pavés de ce début, au lieu des
   12 x 101 de ses 10,24 s. Sans cela, 1 212 jetons par exemple.
5. **Le jeton de bandes** : les 16 bandes x 3 fenêtres de `bands.py`
   (fenêtres longues), ramenées de 0 à 1, en tête d'un vecteur nul de
   la largeur d'AST. Les bandes entrent dans le lecteur, pas « en
   entrée des têtes » au sens strict de la proposition 2.
6. **« Gelé » = même lecteur de 4,8 M de poids pour tous**, et non une
   simple couche linéaire sur l'encodeur : c'est la comparaison la plus
   juste avec le modèle de zéro.
7. **Traits gardés sur 16 bits** sur le disque externe (DAC : 68 x
   1 024 x 2 octets x 100 000 = 13,9 Go ; CLAP : 13,1 Go ; AST :
   109 x 768 x 2 x 100 000 = 16,7 Go) et chargés en mémoire centrale
   pour l'entraînement.

Chaîne de l'étape 1 lancée le 2026-12-27 à 9 h 45
(`/Volumes/xtreme/miss-match/journal/banc-gele.sh`, relevé dans
`banc-gele.log`) : traits des trois encodeurs, puis `a-gele-dac`,
`a-gele-clap`, `a-gele-ast-bandes` (20 époques chacun) et leur
jugement sur 500 exemples. **Résultats du banc gelé à reporter ici.**

Chaîne coupée le 2026-12-27 à 12 h 02 (batterie vide), pendant
`a-gele-clap`, époque 14 sur 20. Reprise le 2026-12-27 à 23 h 38
(`banc-gele-reprise.sh`, relevé dans `banc-gele-reprise.log`) : fin de
`a-gele-clap` depuis `reprise.pt`, `a-gele-ast-bandes`, puis CLAP refait
avec ses poids chargés. La première passe de CLAP avait lu un encodeur
tiré au hasard : `ClapAudioModel` chargé seul ne retrouve pas ses poids
dans le fichier, sans erreur ; `features.py` charge désormais `ClapModel`
et en prend la moitié audio. Le modèle de cette première passe est gardé
sous le nom `a-gele-clap-hasard`.

Banc gelé fini le 2026-12-28 à 1 h 33. Relevé sur les 500 exemples tenus à part
(hasard : 13,21 dB) :

| Modèle | Écart par bandes médian (quartiles) | Multi-échelle | Enveloppe |
|---|---|---|---|
| `a-zero-100k` (repère, mel de zéro) | 7,24 dB | | |
| `a-gele-dac` | 7,47 dB (5,40 à 10,54) | 10,72 dB | 0,946 |
| `a-gele-clap-hasard` (encodeur tiré au hasard) | 8,06 dB (5,27 à 11,10) | 10,78 dB | 0,957 |
| `a-gele-ast-bandes` | 7,01 dB (4,76 à 10,09) | 10,23 dB | 0,954 |
| `a-gele-clap` | 6,81 dB (4,48 à 9,36) | 9,82 dB | 0,956 |

Classement : CLAP, AST + bandes, DAC. CLAP gelé gagne 7,24 - 6,81 =
0,43 dB sur le modèle de zéro à taille égale, AST 0,23 dB, DAC en perd
0,23. Ce que le pré-entraînement de CLAP apporte, contre le même
encodeur tiré au hasard : 8,06 - 6,81 = 1,25 dB. Pour repère, tripler le
jeu du modèle de zéro (`a-zero-300k`) donne 6,31 dB.

##### Étape 2 : affinage (codée le 2026-12-28, miss-match v0.7.0, lancée dans la nuit, résultats à reporter)

Exemple : `miss-match features .../a-son-g1 --encodeur ast-bandes
--entrees` garde ce que lit le réseau d'AST (96 trames de mel et la
ligne de bandes, 97 x 128 valeurs par exemple) dans
`traits/a-son-g1-ast-bandes-entrees/` ; `miss-match train .../a-son-g1
--nom a-affine-ast-bandes --traits .../a-son-g1-ast-bandes-entrees
--depart a-gele-ast-bandes --paquet 32` met AST devant le lecteur et
entraîne les deux.

**Arbitré par l'utilisateur le 2026-12-27 au soir :** affiner **les deux
meilleurs** encodeurs du banc gelé, à la suite, **20 époques, sans
plafond de durée** (accord donné pour dépasser la nuit).

Fait, dans `match/` (91 tests verts, ruff et mypy propres) :

- **Encodeurs en deux temps** (`features.Parts`) : `front`, le calcul
  fixe (rééchantillonnage, mel, ligne de bandes), dont les sorties sont
  gardées une fois sur 16 bits ; `body`, le réseau. L'encodeur gelé
  enchaîne les deux. Contrôle sur le lot 0 : mêmes jetons que les traits
  gelés du disque, à l'arrondi des 16 bits près (AST : écart 0,03 pour
  une échelle de 18 ; DAC : 0,11 pour 15,9).
- **`TunedTransformer`** (`model.py`) : le réseau de l'encodeur devant
  le `TokenTransformer`. La fiche du modèle note le nom de l'encodeur ;
  `evaluate` et `predict` le relisent.
- **`train`** : deux pas d'apprentissage (lecteur 3e-4, encodeur 3e-5),
  départ du lecteur gelé (`--depart`), poids et fiche écrits à chaque
  époque (un entraînement long se juge en cours de route).
- Essai réel de bout en bout sur AST : entrées des 100 000 exemples en
  239 s (2,3 Go), une époque sur un lot, modèle relu et jugé.

Cadence d'un pas d'entraînement du réseau seul, mesurée sur le Mac
pendant que le banc gelé occupait aussi la carte graphique (donc par
excès), et durée attendue des 20 époques sur 98 000 exemples :

| Encodeur | Paquet | Cadence | Mémoire | 20 époques |
|---|---|---|---|---|
| `ast-bandes` | 32 | 80 exemples par seconde | 4,8 Go | 98 000 x 20 / 80 = 24 500 s, soit 6 h 50 |
| `clap` | 32 | 18 exemples par seconde | 10,2 Go | 98 000 x 20 / 18 = 108 900 s, soit 30 h |
| `dac` | 16 | 14 exemples par seconde | 16 Go | 98 000 x 20 / 14 = 140 000 s, soit 39 h |

DAC à 32 par paquet demande 31 Go ; à 64 il a rempli la mémoire et le
swap du Mac (28 Go) et ralenti le banc gelé en cours (époques d'AST à
100 s au lieu de 64). Deux encodeurs affinés à la suite prennent donc
de 37 h (AST et CLAP) à 69 h (CLAP et DAC), et non une nuit.

Chaîne lancée le 2026-12-28 à 0 h 14
(`/Volumes/xtreme/miss-match/journal/banc-affine.sh`, relevé dans
`banc-affine.log`) : elle attend la fin du banc gelé, classe `dac`,
`clap` et `ast-bandes` sur l'écart par bandes médian, puis affine les
deux premiers, le plus rapide d'abord (`a-affine-<encodeur>`), et les
juge sur 500 exemples. Retenus à 1 h 33 : `ast-bandes` puis `clap`,
soit 37 h attendues.

**AST affiné, fini le 2026-12-28 à 9 h 09** (`a-affine-ast-bandes`,
90,3 M de poids, 20 époques en 27 262 s, soit 7 h 34, 1 361 s par
époque : 98 000 / 1 361 = 72 exemples par seconde) : 6,91 dB d'écart par
bandes médian (4,50 à 9,36), multi-échelle 9,69 dB, enveloppe 0,965.
Gain sur AST gelé : 7,01 - 6,91 = 0,10 dB. Il reste derrière CLAP gelé
(6,81 dB) et `a-zero-300k` (6,31 dB en 2 h 07).

Le modèle sur-apprend dès l'époque 8 : la perte d'entraînement tombe de
0,85 à 0,15 quand l'erreur à part ne bouge plus (0,1373 à l'époque 8,
0,1377 à la 20), et les classes justes passent de 75,7 % (époque 4) à
67,7 % (époque 20). Le modèle jugé est celui de l'époque 20, pas le
meilleur de la série. Lecture : 86 M de poids affinés sur 98 000
exemples apprennent le jeu par cœur ; c'est la taille du jeu qui
limite.

**Arbitré par l'utilisateur le 2026-12-28 au matin : CLAP affiné sur
8 époques au lieu de 20.** `banc-affine.sh` arrêté à 9 h 22 pendant le
calcul des entrées de CLAP ; `banc-affine-clap8.sh` relancé aussitôt
(relevé dans `banc-affine-clap8.log`) : fin des entrées, `a-affine-clap-8`
(paquet 32, départ `a-gele-clap`, descente du pas calée sur les
8 époques), jugement sur 500 exemples. Durée attendue : 98 000 x 8 / 18
= 43 600 s, soit 12 h.

**CLAP affiné, fini le 2026-12-28 à 15 h 25** (`a-affine-clap-8`,
72,9 M de poids, 8 époques en 21 089 s, soit 5 h 51, 2 635 s par
époque : 98 000 / 2 635 = 37 exemples par seconde, le double de la
mesure prise pendant le banc gelé) : **6,16 dB d'écart par bandes
médian** (3,91 à 9,15), multi-échelle 9,01 dB, enveloppe 0,968.

Bilan du banc, sur 100 000 exemples du palier a et les mêmes 500
exemples tenus à part (hasard : 13,21 dB) :

| Modèle | Écart par bandes médian | Entraînement |
|---|---|---|
| `a-affine-clap-8` | 6,16 dB | 5 h 51 |
| `a-gele-clap` | 6,81 dB | 20 min, plus 34 min de traits |
| `a-affine-ast-bandes` | 6,91 dB | 7 h 34 |
| `a-gele-ast-bandes` | 7,01 dB | 21 min, plus 15 min de traits |
| `a-zero-100k` | 7,24 dB | 43 min |
| `a-gele-dac` | 7,47 dB | 21 min, plus 36 min de traits |
| `a-gele-clap-hasard` | 8,06 dB | témoin |

CLAP affiné gagne 6,81 - 6,16 = 0,65 dB sur CLAP gelé et 7,24 - 6,16 =
1,08 dB sur le modèle de zéro à taille égale. Il fait un peu mieux que
`a-zero-300k` (6,31 dB en 2 h 07) avec trois fois moins d'exemples, et
reste derrière `a-zero-1m` (5,13 dB en 7 h 00, mesuré contre un hasard
de 12,55 dB sur d'autres exemples). L'erreur à part plafonne aux trois
dernières époques (0,1326, 0,1325, 0,1326) et les classes justes reculent
de 76,1 % (époque 4) à 75,1 % (époque 8) : 8 époques suffisent.

**Le banc est à trancher par l'utilisateur** : CLAP affiné (le meilleur
à taille égale, 73 M de poids, 5 h 51 pour 100 000 exemples, aveugle
au-dessus de 14 kHz) ou le modèle de zéro sur un jeu plus gros (4,8 M
de poids, 7 h pour un million).

Posé en codant, à confirmer :

1. **Départ du lecteur gelé** (`a-gele-<encodeur>`) plutôt que d'un
   lecteur tiré au hasard : l'encodeur ne reçoit pas, aux premiers pas,
   le gradient d'un lecteur qui ne sait rien.
2. **Pas de l'encodeur : 3e-5**, dix fois sous celui du lecteur ; même
   montée (5 % des pas) et même descente en cosinus pour les deux.
3. **Paquets plus petits qu'au banc gelé** (32, 32 et 16 contre 256),
   imposés par la mémoire : les trois affinages ne sont pas à paquet
   égal, ni entre eux ni avec le banc gelé.
4. **Entrées gardées sur 16 bits** (AST 2,3 Go ; CLAP 1 001 x 64 x 2
   x 100 000 = 12,8 Go ; DAC 35 280 x 2 x 100 000 = 7,1 Go), chargées en
   mémoire centrale comme les traits.
5. **Tout le réseau est affiné**, sans couche gelée ; les couches de
   normalisation de CLAP suivent les exemples.
6. **Classement sur l'écart par bandes médian** seul.


## Slice 16 : fenêtre du Mac en panneau, schéma de la voix et détail du module (cadrée et arbitrée le 2026-12-26, réalignée le même jour sur la slice 14 et la 8.H ; 16.A, 16.B et 16.C codées le 2026-12-26 ; 16.D recadrée et codée le même jour ; 16.E faite le même jour, slice close)

Maquette : `maquettes/fenetre-mac.html` (page statique ; quatre zones
s'y cliquent pour simuler un changement de focus : `FX`, le cadre
`MATRIX`, `LFO 2`, le titre `MODULATION`).
Point de départ : `spec-ui.png`, capture de GAF EMX Control, dont on
reprend l'habillage, pas le panneau « tout visible ».

### Arbitré par l'utilisateur le 2026-12-26

- **Un affichage, pas un passage obligé.** Cette fenêtre ne sert que
  s'il y a un écran (plus tard, à la limite, un portable qui l'affiche
  par le web). Sans elle, tout se fait toujours à la MK2 : aucun
  réglage ne doit n'exister que dans la fenêtre.
- **Pas de souris.** La MK2 pilote, ou le clavier de l'ordinateur ; la
  fenêtre prend le focus clavier d'elle-même.
- **Habillage** de la capture : fond bleu nuit, cyan pour l'actif,
  cadres titrés, blocs éteints quand ils ne s'appliquent pas.
- **Les deux écrans de la MK2 restent au centre, tels quels** (512 x 128
  chacun, un bit par pixel). La fenêtre continue de montrer ce que
  montrera la MK2.
- **Un schéma de la voix** qui montre où l'on est : un bloc par module, dans l'ordre du signal, d'après
  `manual/img/02-trajet-voix.svg`. Le groupe des opérateurs se dessine
  d'après la matrice.
- **Le cadre du schéma est coupé en deux** : en haut la voix entière,
  fixe ; en bas une zone dynamique, le détail du bloc qui a le focus.
  Cette zone tient lieu d'éditeur avancé : pas d'onglets à part
  (`Matrice`, `Routes`, `Pas`).
- **Oscilloscope de sortie**, comme sur l'Hydrasynth : la forme d'onde
  de la note jouée.
- **Tout tient sur l'écran du Mac au réglage courant** : 1496 x 967
  points. La maquette fait 1112 x 799 ; sous la barre de menus et la
  barre de titre il reste 967 - 37 - 28 = 902 points de haut.
- **`miss-tables` seulement.** Le même habillage pour la fenêtre `--sim`
  de `mr-brain` a été évoqué, pas arbitré.

### Exemple

Patch `NUEE-03` en partie 1. Flèche droite jusqu'au module `FX` : son
bloc passe en cyan dans le schéma, les deux écrans ouvrent la page `FX`, et la zone du bas
dessine la chaîne des cases dans l'ordre du son : `LOFI` (case 1), `CHOR`
(case 2) avec `CHOR2` accroché dessous (case 3), `GAIN` en pointillé
(pas de case, 0 dB), niveau et panoramique de la partie, puis la somme
et le limiteur ; `DLY` (case 4) et `REV` (case 5) partent en dérivation
vers le bus ; les cases 6 à 8 sont en pointillé. On tourne l'encodeur
`Z` : le bloc `CHOR` du détail s'allume, comme la case 2 de l'écran. On
revient au module `MATRIX` : le détail devient la grille 4 x 4 de
l'emplacement, les quatre niveaux de sortie et la frise des 8
emplacements. Pendant ce temps, à droite du schéma, l'oscilloscope
montre une période de la note tenue.

### Zones de la fenêtre

| Zone | Contenu |
|---|---|
| bandeau | état (audio, MIDI, charge, suréchantillonnage) ; afficheur des deux patchs, `P1` en cyan, `P2` en orange, la partie visée mise en avant comme au bandeau des écrans, `P2` éteinte grisée, avec leur dossier et « modifié » (écart à l'état sauvé de la 14.D) ; boutons actuels |
| colonne des parties | `P1`, `P2`, la partie visée allumée, et sous chacune `LVL` et `PAN` de la partie, en lecture |
| schéma, haut | la voix : `OP 1` à `OP 4` dans le cadre `MATRIX`, `SRC`, `MIXER`, `FILTER 1`, `FILTER 2`, `AMP`, `RESO`, `FX`, `BUS`, sortie avec l'oscilloscope ; dessous, la rangée de modulation (`ENV 1` à `3`, `LFO 1` à `4`, `STEPS`, `MOD`) |
| schéma, bas | détail du bloc qui a le focus, hauteur fixe (166 points dans la maquette) |
| écrans | les deux écrans de la MK2, huit encodeurs dessinés sous leur case avec la touche qui les tourne |
| clavier | mode `EDIT` / `PLAY`, clavier dessiné |

**Groupe des opérateurs.** Porteurs (niveau de sortie non nul) à droite,
contre le `MIXER` ; modulateurs à gauche ; une flèche par case non
nulle, cyan pour `PHASE`, orange pour `RING`, tirets pour `SYNC`,
épaisseur selon la profondeur, nombre écrit à côté ; une boucle pour la
diagonale.

**Autres signes.** Bloc éteint : module coupé (source sans modèle,
enveloppe ou LFO sans route). Liseré orange : module qui en module un
autre, sa route en pointillé. Câblage des deux filtres selon `ROUT`.

**Détail par focus** (seul `FX` est dessiné en entier dans la maquette) :

| Focus | Détail |
|---|---|
| `OP n` | table, mutant 1, mutant 2, enveloppe, puis niveau, panoramique et part vers le filtre 2 ; l'étage de la page courante (`OPn`, `OPnENV`, `OPnMUT`) mis en avant |
| `MATRIX` | grille 4 x 4 de l'emplacement, niveaux de sortie, frise des 8 emplacements et position |
| `SRC`, `RESO` | le modèle et ses réglages |
| `FILTER` | les deux filtres, leur courbe, série ou parallèle, drive |
| `AMP`, `ENV` | le tracé, et pour une enveloppe libre ce qu'elle vise |
| `LFO`, `STEPS` | la forme selon `SPD` x `MULT`, les pas en barres avec la page de 8 pas courante mise en avant, les réglages, ce que le LFO vise |
| `MOD` | les 32 places de route, 8 par page (`MOD1` à `MOD4`), la page courante mise en avant, une place libre vide ; une route s'écrit comme au bandeau, `LFO2 FILTER1 CUT +25` |
| `FX` | la chaîne des 8 cases (exemple ci-dessus) |
| `BUS` | coupe-bas, delay, réverbe, somme, limiteur |

### Réalignement sur la slice 14 et la 8.H (2026-12-26)

Le cadrage a été écrit sur un état de la fenêtre antérieur aux 14.C,
14.D, 14.E, à la 8.H et à l'écrêtage doux du résonateur (v0.61.0 à
v0.63.2). Ce que ces livraisons changent pour la 16 :

| Livré | Conséquence pour la 16 |
|---|---|
| flèches gauche / droite = module, haut / bas = page ou exemplaire (retours d'essai de la 14) | le bloc allumé suit l'ordre de la façade : `OP 1` à `OP 4`, `SRC`, `MATRIX`, `MIXER`, `FILTER`, `RESO`, `AMP`, `ENV`, `LFO`, `STEPS`, `MOD`, `FX`, `BUS`. Haut / bas allume l'exemplaire exact (`ENV 2`, `FILTER 2`) ou, dans le détail, l'étage de la page |
| module `MOD`, 4 pages de 8 routes, 32 places fixes (8.H, v0.61.0) | `MOD` est un bloc de la rangée de modulation, après `STEPS` ; son détail montre les 32 places. Les routes n'ont plus besoin d'un second chemin : la proposition 6 est sans objet pour elles |
| bandeau par écran, `P1:NOM` à gauche, `P2:NOM` à droite, partie visée en vidéo inverse, `P2:OFF` (14.A et retours d'essai) | l'afficheur du bandeau et la colonne des parties disent la même chose avec les mêmes mots ; ils ne remplacent pas le bandeau des écrans |
| valeurs de 0 à 127 et de -64 à 63, unités gardées (14.A) | toute valeur écrite dans le schéma ou le détail prend l'écriture de l'encodeur tourné, jamais la valeur du patch (0 à 1) |
| gestes de page : défaut, page aux défauts, à l'état sauvé, au hasard (14.D, v0.63.0) | un geste change jusqu'à 8 réglages d'un coup, modèle de la source compris : schéma et détail se recalculent en entier depuis la copie du patch à chaque image (30 par seconde), sans mise à jour au réglage près. `SynthHost::savedPatch` donne le « modifié » de l'afficheur |
| `V` tenue : les 8 valeurs chiffrées à la place des dessins (14.D) | le détail écrit les valeurs en permanence ; `V` n'y change rien |
| pilules, titre de groupe, visuels Elektron des LFO, pictogrammes de filtre (14.C, retours d'essai) | le détail reprend ces dessins au lieu d'en inventer (proposition 12) |
| écrêtage doux du son résonné, par voix, plafond 2,0 (v0.63.2) | l'oscilloscope, pris après le résonateur, voit le son écrêté ; son échelle doit tenir jusqu'à 2,0 (proposition 13) |
| sortie muette sur une valeur non numérique (retours d'essai) | l'oscilloscope trace un trait plat, rien de plus |

Propositions nées du réalignement, confirmées par l'utilisateur le
2026-12-26 (« ok pour les propositions 12 à 15 ») :

12. **Dessins du détail** : chaque bloc du détail porte la vignette de
    `engine/Icons` de son réglage ou de son groupe (courbe du filtre,
    tracé d'enveloppe, forme d'onde lue, forme du LFO, pictogramme du
    modèle), agrandie et dans la couleur du cadre. Même code que les
    écrans et le manuel, mêmes repères que le Digitone ; pas de second
    jeu de dessins.
13. **Échelle de l'oscilloscope** : forme ramenée à sa crête, pour
    qu'un patch calme reste lisible, et le niveau de crête écrit à
    côté en dBFS. Le niveau en clair sert aussi de témoin pour les
    sauts de niveau relevés à l'essai de la 14.
14. **Ordre du focus** : celui de la façade, même s'il ne suit pas la
    géométrie du schéma (de `AMP` on passe à la rangée de modulation,
    puis on revient à `FX`). Le changer toucherait la MK2 ; hors de
    cette slice.
15. **`MIXER`** : son détail montre les niveaux des quatre opérateurs
    et de la source, en faders, comme la dernière case des pages.

Sans changement : habillage, écrans au centre, pas de souris,
description du schéma hors de JUCE, découpage 16.A à 16.E.

### Découpage

| Slice | Contenu | Version |
|---|---|---|
| 16.A | habillage : couleurs, bandeau, afficheur des patchs, colonne des parties, encodeurs dessinés, focus clavier pris d'office ; rien ne change dans les gestes | mineure |
| 16.B | schéma de la voix : description des blocs et des liens hors de JUCE, bloc du module courant allumé, groupe des opérateurs d'après la matrice, blocs éteints, liserés | mineure |
| 16.C | oscilloscope de sortie | mineure |
| 16.D | cadre `MATRIX` : frise des emplacements, grille 4 x 4, blocs enrichis (la zone de détail par focus, retirée le 2026-12-26) | mineure |
| 16.E | manuel : note `04-app-mac.md` reprise, captures | correctif |

### Arbitrages du 2026-12-26 (propositions closes)

Onze propositions posées au cadrage, annotées par l'utilisateur dans ce
fichier le même jour.

1. **Souris : écartée.** Proposé : clic pour le focus, puis réglage à
   la souris dans le détail (ancienne 16.E). Retenu : aucune souris, la
   MK2 ou le clavier pilotent, la fenêtre prend le focus clavier
   d'elle-même. Le schéma et le détail ne font que montrer ; les huit
   encodeurs dessinés sont des témoins. `LVL` et `PAN` des parties
   s'affichent, leur réglage reste hors de cette slice (fichier de
   session aujourd'hui).
2. **Matrice entre deux emplacements** (position 1.5), confirmé : le
   schéma dessine le mélange entendu (flèches à demi-profondeur) ; le
   placement des blocs est celui de l'emplacement le plus proche, pour
   qu'ils ne sautent pas pendant un glissement.
3. **Routes de modulation**, confirmé : seules celles du bloc qui a le
   focus sont tracées (ce qu'il vise, ou ce qui le vise) ; les autres
   modules qui modulent gardent le liseré.
4. **Oscilloscope**, confirmé : la partie visée, prise après l'ampli et
   le résonateur, avant les inserts et le bus ; une période, calée sur
   la dernière note déclenchée parmi celles qui sonnent, comme les
   valeurs jouées ; tampon publié sans verrou par le fil audio.
5. **Oscilloscope sur la MK2**, confirmé hors de cette slice : une vue
   de repos d'un des deux écrans, à cadrer avec le mode d'édition de
   `mr-brain`.
6. **8.G et 8.H**, confirmé : inchangées. Les pages `MATRIXA` /
   `MATRIXB` (à coder) et le module `MOD` (codé, v0.61.0) sont le seul
   chemin de réglage ; le détail les montre.
7. **Place du schéma** (« ok, fais au mieux »). Posé : la description du
   schéma (blocs, liens, états, détail du focus) se calcule hors de
   JUCE, dans `host/`, à partir du patch et de la façade ; `app/` ne
   fait que la peindre. Un affichage par le web pourra relire la même
   description. La MK2 ne l'affiche pas ; le focus reste celui de la
   façade (module et page courants).
8. **Schéma du manuel**, confirmé : `02-trajet-voix.svg` reste dessiné à
   part.
9. **Taille**, confirmé : fenêtre fixe, 1112 x 800 points au plus.
10. **Police** (sans réponse, gardé tel quel) : une condensée livrée
    avec macOS (`DIN Condensed` dans la maquette), aucune police
    embarquée.
11. **Dossier `maquettes/`** (sans réponse, gardé tel quel) :
    `spec-ui.png` reste à la racine, non suivi.

### État de la 16.A (codée le 2026-12-26, v0.64.0)

Fait : l'habillage, dans `app/MainComponent.cpp` seul (couleurs, zones
en constantes, `Look` pour les boutons, `paint`). 352 tests verts,
inchangés : la fenêtre n'a pas de tests. Fenêtre regardée en capture
le 2026-12-26 (`vortex` en partie 1, `nuee-scie` en partie 2), puis
par l'utilisateur : « c'est bon ». Après la capture, le clavier
dessiné a été étalé sur toute la largeur (il s'arrêtait à do 6).
L'encodeur qui s'allume et le focus pris d'office n'ont pas été
essayés par l'assistant.

Exemple attendu : `NUEE-03` en partie 1, partie 2 éteinte. L'afficheur
écrit `P1` sur fond cyan, `NUEE-03` en grand, `nuees` à droite ;
dessous `P2` en gris et `OFF`. On tourne `Z` : le deuxième encodeur
dessiné s'allume en cyan, puis s'éteint 1 s après. Touche `2` : `P2`
passe sur fond orange à l'afficheur et au rang `PARTS`.

Posé en codant, à revoir à l'usage :

1. **Rang `PARTS` à l'horizontale**, sous le bandeau, tant que le
   schéma n'existe pas. Il devient la colonne de gauche du schéma en
   16.B.
2. **Hauteur** : 518 points en 16.A ; elle grandira avec le schéma,
   sous le plafond de 800.
3. **Encodeurs sans aiguille** : un cercle par encodeur, sans fin
   comme ceux de la MK2, qui s'allume quand on le tourne ; la valeur
   reste sur l'écran. La maquette leur dessinait une aiguille.
4. **Textes en anglais**, comme le reste de la fenêtre : `PARTS`,
   `LOAD`, `modified`, `default`, `OFF`.
5. **Boutons d'origine gardés**, cliquables (`AUDIO / MIDI`, `PATCH`,
   `RELOAD`, `SAVE`, suréchantillonnage) : ils n'ont pas de touche,
   sauf `Cmd` + `S`. Rien d'autre ne réagit à la souris, hors le
   clavier dessiné.
6. **Ligne de patch retirée** : `Cmd+S to save` et le nom du fichier
   ne sont plus écrits ; l'afficheur donne le dossier et `modified`.
7. **Focus clavier** : repris 30 fois par seconde quand la fenêtre est
   au premier plan sans le tenir, sauf dialogue de JUCE ouvert.
8. **Police** : `DIN Condensed Bold` pour les titres et les boutons,
   la police à chasse fixe du système pour le reste.
9. **Manuel non touché** (16.E) : `manual/04-app-mac.md` écrit encore
   `Audio / MIDI...` et décrit l'ancienne fenêtre.

Suite : 16.B.

### État de la 16.B (codée le 2026-12-26, v0.65.0)

Fait : `host/Schema.h` et `.cpp` (description sans JUCE : bloc du
focus, blocs coupés, liserés, cases de la matrice entendue, rangement
des opérateurs, routes du focus, montage des filtres), dans la
bibliothèque de la façade ; `MainComponent::paintSchema` la peint. 359
tests verts (352 + 7, `tests/host/SchemaTest.cpp`). Fenêtre regardée
en capture sur deux patchs ; rien n'a été essayé au clavier (flèches,
changement de partie).

Vu en capture : `fx/vortex` (aucun opérateur ne sort, les quatre en
colonne, `OP 2` à `OP 4` sombres, `SRC` allumée avec `NOISE` et reliée
au `MIXER`, `LFO 1` en liseré orange, `RESO` sombre) ; `essais/stack`
(`OP 4`, `OP 3`, `OP 2`, `OP 1` en ligne, trois flèches cyan marquées
64, `OP 1` allumé et relié au `MIXER`, modulation toute sombre).

Pas vu en capture, couvert par les tests de la description seulement :
la boucle de réinjection, une case `RING` ou `SYNC`, les routes en
pointillé, les filtres en parallèle, une flèche entre deux opérateurs
de la même colonne ou vers l'arrière.

Posé en codant, à revoir à l'usage :

1. **Rangement** : rang 0 pour les porteurs ; rang n pour un
   opérateur à n cases d'un porteur, jusqu'à 3 (quatre colonnes). Un
   opérateur qui ne sort pas et ne mène à aucun porteur va en colonne
   1, sombre. Aucun porteur : les quatre en colonne 0, sans fil vers le
   `MIXER`.
2. **Opérateur porteur et modulateur à la fois** : il reste en
   colonne 0 ; sa flèche vers un autre porteur va de bloc à bloc dans
   la colonne.
3. **Seuil** : une case ou une sortie sous 0,0001 est tenue pour
   nulle.
4. **Routes tracées** : une par couple de blocs, même si plusieurs
   routes relient les deux ; les sources sans bloc (vélocité,
   pression, clavier, molettes, macros, enveloppes d'opérateur et
   d'ampli) ne sont pas tracées, et les destinations `MACRO`, `VOICE`
   et `ACCENT` non plus.
5. **`FX` et `BUS` jamais sombres** : la description ne lit pas les
   cases d'effet.
6. **Notes sous le nom** : modèle de la source, type du résonateur,
   position de la matrice ; rien pour les autres blocs (la maquette
   écrivait le type des filtres et la table des opérateurs).
7. **Valeurs du patch, pas valeurs jouées** : une position de matrice
   modulée par un LFO ne fait pas bouger le schéma.
8. **Cadre `OUT`** : vide, avec son trait du milieu, en attendant la
   16.C.
9. **Hauteur** : 678 points. Le détail du focus (16.D) ajoutera sa
   zone ; à 166 points comme dans la maquette, on arriverait à 844,
   au-dessus du plafond de 800 : à régler en 16.D.

Suite : essai au clavier, puis 16.C.

### État de la 16.C (codée le 2026-12-26, v0.66.0)

Fait : `engine/Scope.h` et `.cpp` (relevé sans JUCE : tampon tournant
de 16 384 échantillons par partie, ancre de fin de période, période
réduite à 256 colonnes au plus) ; `Synth::scope`, `Voice::hertz` ;
`SynthHost::scope` (publié à chaque bloc par une `StatusCell`) ; le
tracé dans `MainComponent::paintSchema`. 366 tests verts (359 + 7,
`tests/engine/ScopeTest.cpp`).

Vu en capture le 2026-12-26, session courante de l'app (`fx/vortex` en
partie 1), deux notes envoyées par le port MIDI virtuel à vélocité
50 : do 1 (tracé à impulsions, `-26.9 dBFS`), do 4 (oscillation
amortie, `-37.0 dBFS`). Le tracé remplit le cadre dans les deux cas.

Pas vu en capture, couvert par les tests du relevé seulement ou pas du
tout : l'immobilité du tracé d'une image à l'autre (tests), le tracé
orange de la partie 2, la queue du résonateur après la note, le trait
plat sur une valeur non numérique (tests), un patch à hauteur nette
(`vortex` est une source de bruit filtrée, sa période n'est pas celle
de la note). Rien n'a été essayé au clavier.

Posé en codant, à revoir à l'usage :

1. **Référence des dBFS** : le son relevé a déjà la marge de sortie
   (x 0,25, soit -12 dB) : le plafond de l'écrêtage doux du
   résonateur (2,0 par voix, +6 dB) s'y lit vers -6 dBFS pour une
   voix. C'est le niveau qui part vers les effets, pas le niveau par
   voix. Non mesuré sur un patch.
2. **Hauteur de calage** : note, glissement et `voice.pitch` de la
   dernière voix ; ni le rapport ni le désaccord des opérateurs, ni
   une hauteur modulée. Un patch dont le porteur est au rapport 2
   montre deux cycles ; un désaccord fait dériver le tracé.
3. **Mono** : gauche et droite moyennées. Un son en opposition de
   phase entre les deux canaux s'y annule.
4. **Plancher d'agrandissement** à -60 dBFS : en dessous, le tracé
   garde l'échelle de -60 et retombe vers le trait du milieu, pour
   qu'une queue qui s'éteint ne remplisse pas le cadre de bruit.
   Sous -100 dBFS : `-- dBFS`, trait plat.
5. **Crête d'une période**, pas crête tenue : le nombre bouge à
   chaque image sur un son qui évolue.
6. **Colonnes** : 256 au plus ; une période plus longue (sous
   187,5 Hz : 48 000 / 256) se trace du plus bas au plus haut
   échantillon de chaque colonne, sans filtrage.
7. **Sans voix** : la période de la dernière note reste, jusqu'au
   chargement d'un patch, qui efface le relevé.
8. **Les deux parties sont relevées**, la fenêtre lit celle qui est
   visée ; le changement de partie montre aussitôt l'autre tracé.
9. **Lecture mêlée** : la `StatusCell` peut rendre des colonnes de
   deux blocs voisins ; sur un son stable cela ne se voit pas.
10. **Texte** `dBFS` en anglais, comme le reste de la fenêtre.

Essayée par l'utilisateur le 2026-12-26 : visuel « plutôt bien »,
« c'est fonctionnel d'après mes tests » (détail des essais non
précisé).

Suite : 16.D.

### État de la 16.D (zone de détail codée puis retirée, cadre `MATRIX` codé le 2026-12-26, v0.67.0)

Retirée sur décision de l'utilisateur, au vu des captures : « on va
supprimer cette zone détail qui ne sert à rien. Il vaut mieux
valoriser la zone un peu vide de la matrix ». Le cadre du schéma
n'est donc pas coupé en deux ; la fenêtre reste à 1112 x 678 points. L'arbitrage du cadrage « en bas une zone dynamique, le détail
du bloc qui a le focus », la table « Détail par focus » et les
propositions 12 et 15 sont sans objet.

Ce qui a été codé, pour mémoire (jamais commité, code non gardé) :
une zone de 112 points sous la voix, fenêtre à 800 points ;
`Schema::Detail` dans `host/Schema`, calculé sans JUCE ; une rangée
de cases à vignettes de `engine/Icons` par module, la grille 4 x 4
de la matrice avec sorties et frise des emplacements, les 32 routes
de `MOD` sur 4 colonnes, les pas d'un LFO en barres, la chaîne `FX`.

Ce que l'essai a montré :

1. **Double emploi** : pour `RESO`, `AMP`, `BUS`, `ENV`, `LFO`, le
   détail redessinait les cases de la page affichée. Une première
   reprise (ne garder que ce que les écrans ne montrent pas, colonnes
   de routes `TARGETS` / `MODULATED BY`) laissait la zone presque
   vide sur ces modules.
2. **Ce que les écrans ne montrent pas** et que la zone apportait :
   la grille de la matrice, ses niveaux de sortie et la frise des 8
   emplacements ; les niveaux du `MIXER` ; les 32 routes d'un coup ;
   tous les pas d'un LFO ; les trois pages d'un opérateur réunies.
3. **Cadre `MATRIX` souvent vide** : 300 x 156 points ; avec des
   opérateurs en une colonne (`fx/vortex`, `PARA`), les trois quarts
   gauches sont vides ; avec une pile de quatre rangs (`STACK`), les
   quatre colonnes de 70 points le remplissent.

**Cadre `MATRIX`, arbitré par l'utilisateur le 2026-12-26** (trois
choix retenus sur quatre proposés ; le niveau de sortie écrit sur le
fil vers le `MIXER` n'a pas été retenu) : frise des emplacements,
grille 4 x 4 à gauche, blocs d'opérateur enrichis.

Fait : `Schema::slots` et `Schema::slot` dans `host/Schema` ; frise,
grille et blocs enrichis dans `MainComponent::paintSchema`. 367 tests
verts (366 + 1). Vu en capture : `fx/vortex` (une colonne, quatre
blocs enrichis, `OP 2` à `OP 4` sombres, barres de niveau vides,
grille vide, `A` allumé) ; `essais/hydra` (deux colonnes, blocs
simples, grille à trois cases, une blanche, une orange, une cyan).
Pas vu : trois ou quatre colonnes (grille absente), plusieurs
emplacements pris, une position entre deux emplacements, un bloc
enrichi avec niveau non nul. Rien n'a été essayé au clavier.

Posé en codant, à revoir à l'usage :

1. **Blocs enrichis en une colonne seulement** : 108 x 30 points,
   pas de 34. En deux colonnes la grille prend la place ; les blocs
   restent simples.
2. **Grille = matrice entendue**, comme les flèches : à une position
   entre deux emplacements elle montre le mélange, pas un emplacement
   tel qu'écrit. Les types ne sont pas écrits (`PH`, `RI`, `SY`),
   seulement la couleur.
3. **Niveau de sortie** d'un bloc enrichi : une barre de 3 points,
   sans nombre.
4. **Forme d'onde** : la vignette de `TBL` à la taille des écrans
   (58 x 28), valeurs du patch.
5. **Libellés de la grille** : `1` à `4`, et `row: source  col:
   target` dessous, en anglais.

Essayée par l'utilisateur le 2026-12-26 : « essai fructueux » (détail
des essais non précisé).

Suite : 16.E (manuel).

### État de la 16.E (faite le 2026-12-26, v0.67.1)

Fait : `manual/04-app-mac.md` reprise. La section « La fenêtre » décrit
le panneau par zones (cadre d'état, afficheur, boutons, colonne
`PARTS`, schéma, écrans, encodeurs dessinés, témoins, clavier, aide,
ligne d'erreur, titre) ; trois sections nouvelles : « Le schéma de la
voix », « Le cadre `MATRIX` », « L'oscilloscope de sortie », chacune
avec son introduction, un exemple et sa table de règles. Le reste de la
note est réaligné : noms des boutons (`AUDIO / MIDI`, `PATCH`,
`RELOAD`, `SAVE`), module `MOD` dans la liste des flèches, exemple de
« Deux parties » sur l'afficheur et le bandeau `P2:OFF`, ligne
d'erreur. Mêmes noms de boutons corrigés dans `02-vue-ensemble.md`,
`12-tables.md`, `20-patch.md` ; `31-etat.md` et `README.md` mis à jour.
Aucun code touché, tests non relancés (367 verts à la 16.D).

Captures, dans `manual/img/`, prises sur l'app de la v0.67.0 (fenêtre
entière à 2 points par pixel, 2224 x 1420 ; schéma seul, 1988 x 424) :

| Fichier | Patch | État |
|---|---|---|
| `04-fenetre.png` | `bass/wobble` en partie 1, `lead/stab-rave` en partie 2 | mode `EDIT`, page `FILTER1`, une note tenue (note 48, vélocité 60, par le port virtuel) : blocs enrichis, route `LFO 1` vers `FILTER 1` en pointillé, tracé à `-27.3 dBFS` |
| `04-schema-hydra.png` | `essais/hydra` | module `MATRIX` affiché, deux colonnes, grille à trois cases |
| `04-schema-stack.png` | `essais/stack` | page `OP1`, quatre opérateurs en ligne, pas de grille |

Posé en écrivant, à revoir :

1. **Captures à la main** : aucun outil du dépôt ne les refait
   (`icones.sh` ne couvre que les vignettes). Elles ont été prises en
   lançant l'app, flèches envoyées par AppleScript, `screencapture` sur
   la fenêtre ; à reprendre si l'habillage change.
2. **Pas de capture** de la partie 2 visée (tracé orange), d'une
   boucle de réinjection, des filtres en parallèle, d'une position
   entre deux emplacements : la note les décrit d'après le code et les
   tests de `host/Schema`.
3. **Écrit d'après le code, pas vu** : le tracé qui dérive sur un
   désaccord, les deux cycles d'un porteur au rapport 2, l'annulation
   d'un son en opposition de phase (points 2 et 3 de l'« État de la
   16.C »).

Slice 16 close. Reste hors slice : la matrice réglable (8.G), niveau
et panoramique des parties réglables dans la fenêtre.

### Hors périmètre

- La fenêtre `--sim` de `mr-brain`.
- La souris, et tout réglage qui n'existerait que dans la fenêtre.
- L'affichage par le web sur un portable (seule la description hors de
  JUCE le prépare).
- Un panneau où tous les réglages sont visibles à la fois.
- Tout changement des écrans, des vignettes et des gestes de la façade.
- L'hôte du Pi.

### Limites connues de la maquette

- Le contenu des deux écrans est approché, ce ne sont pas les vraies
  vignettes ; ils ne suivent pas le focus.
- Seul l'état de départ (`FX`) a été regardé en image ; les trois
  autres détails n'ont été vérifiés que par le chargement de la page.
- Le fil de `SRC` vers le `MIXER` passe derrière `ENV 1`.
- Le bouton `Session` du bandeau n'est là que pour remplir la place.
- La maquette précède le réalignement : pas de bloc `MOD` (le titre
  `MODULATION` en tient lieu), détail des routes en simple table, pas
  de vignettes dans le détail, oscilloscope sans niveau.

## Slice 17 : morphing entre les deux parties par transport du spectre (cadrée et arbitrée le 2026-12-27 : propositions 1 à 12 confirmées, rien de codé)

Exemple : la partie 1 porte `perc/kick-tribe`, la partie 2
`lead/cri-fm`, les deux jouent les mêmes notes. Un crossfader va de
l'une à l'autre : à mi-course on n'entend pas les deux sons superposés
mais un seul, dont les partiels ont glissé en fréquence de ceux du kick
vers ceux du lead.

D'où ça vient : l'idée d'un crossfader entre les patchs 1 et 2, à la
manière des scènes A et B de `miss-track` (2026-12-27).

### Arbitré par l'utilisateur le 2026-12-27

- **Pas de fondu audio** entre les deux parties (le simple jeu sur
  `part.level`) : écarté.
- **Pas d'interpolation des réglages** d'un patch à l'autre : elle ne
  morphe proprement que deux variantes d'un même patch, les réglages à
  choix (table, modèle de source, type de filtre, type d'insert, routes)
  ne glissant pas.
- **Un morphing du son lui-même**, entre deux sources quelconques.
- **Essai hors ligne écouté : « c'est pas mal, on peut cadrer ».**
- **Propositions 1 à 12 confirmées** d'un bloc (« c'est ok pour la
  17 »). La fenêtre préférée à l'écoute n'a pas été dite : le défaut
  reste 2 048, comme proposé.

### Principe

L'algorithme est le transport optimal du spectre (Henderson et Solomon,
« Audio Transport », DAFx 2019 ; référence citée de mémoire, à vérifier
et à porter dans VEILLE.md avant de coder). Par fenêtre d'analyse :

1. Spectre de chaque source, avec la fréquence exacte de chaque pic
   (réassignation, par une seconde transformée sur la dérivée de la
   fenêtre).
2. Chaque spectre est découpé en masses : un pic et ses bandes voisines,
   jusqu'aux creux de part et d'autre. Le poids d'une masse est sa part
   de l'amplitude totale.
3. Les masses de A sont appariées à celles de B dans l'ordre des
   fréquences, poids contre poids (transport en une dimension : un
   simple parcours des deux listes).
4. Chaque paire est posée à la fréquence interpolée entre son pic de A
   et son pic de B, selon la position du crossfader ; la part de A y
   pèse (1 - position), celle de B (position).
5. La phase de chaque bande d'arrivée avance à la fréquence interpolée,
   d'une fenêtre à la suivante, pour que le son reste continu.
6. Transformée inverse et recouvrement des fenêtres.

Ce n'est pas un type d'opérateur : un opérateur tourne par voix, soit
jusqu'à 16 analyses en parallèle, et la fenêtre impose une latence. Le
bloc travaille sur la sortie des deux parties, une fois les voix mêlées.

### Essai hors ligne du 2026-12-27

Script Python jetable (version simplifiée de l'algorithme : pic par
maximum local, décalage par bandes entières), sur des rendus de
`miss-tables-render --os 2`, phrase habituelle de 7 s, les deux sources
ramenées au même niveau efficace. Fichiers :
`~/Desktop/miss-tables-patchs/morph/` (`balayage` de A à B sur 7 s,
`milieu` à 0,5 ; `fondu` pour comparer, `transport` suivi de la taille
de fenêtre).

| Paire | Fenêtres | Mesuré à mi-course |
|---|---|---|
| `pad/cordes` vers `pad/verre` | 4 096, 2 048 | corrélation des spectres fondu / transport 0,45 ; crête 0,150 contre 0,154 au fondu |
| `bass/rolling` vers `acid/core` | 4 096, 1 024 | corrélation 0,68 (4 096) et 0,66 (1 024) ; en 1 024, 559 pics contre 200 au fondu, crête du balayage 0,46 contre 0,22 |
| `perc/kick-tribe` vers `lead/cri-fm` | 4 096, 2 048, 1 024 | crête 0,29 à 0,32 pour des sources à 0,15 et 0,16 avant mise à niveau |

Latence qu'aurait le bloc en temps réel, à 48 kHz : 4 096 / 48 000 =
85 ms, 2 048 / 48 000 = 43 ms, 1 024 / 48 000 = 21 ms. Largeur d'une
bande : 48 000 / 4 096 = 12 Hz, 48 000 / 2 048 = 23 Hz, 48 000 / 1 024
= 47 Hz.

Retour d'écoute : « c'est pas mal ». La fenêtre préférée et la tenue de
l'attaque du kick n'ont pas été dites.

### Découpage

| Sous-slice | Contenu | Ce qu'on peut vérifier à la fin |
|---|---|---|
| **17.A** | Moteur : classe `engine/Morph` sans JUCE (deux entrées stéréo, une sortie, position, taille de fenêtre), tests, banc ; `miss-tables-render --part2 <patch> --morph <position ou balayage>`, les deux parties sur les mêmes notes | les rendus des trois paires de l'essai, à écouter à côté de ceux du script ; la charge du bloc au banc du Mac |
| **17.B** | Branchement dans `Synth` : mode `MORPH` en ou hors circuit, latence, envois au bus, niveau ; `session.json` ; les notes de la partie 1 jouées par les deux parties quand le mode est en circuit | mode hors circuit : rendus de référence identiques à l'octet ; mode en circuit : les deux patchs joués d'un seul canal, crossfader au clavier ou par CC |
| **17.C** | App : commande de la position, bloc `MORPH` dans le schéma de la voix, repère à l'écran | essai dans la fenêtre |
| **17.D** | Manuel : note dédiée (ce qu'on entend, la latence, les sons qui s'y prêtent) | |

### Propositions (toutes confirmées le 2026-12-27)

1. **Place dans le signal** : un bloc commun, entre les sorties `P` des
   deux parties (après inserts, `GAIN`, niveau et panoramique) et la
   somme avant le limiteur. En circuit, il remplace `P1 + P2` par sa
   sortie. => ok
2. **Un mode, pas un bloc toujours là.** Hors circuit, le moteur est
   celui d'aujourd'hui, à l'octet près, sans latence. En circuit, la
   latence est constante, butées comprises : en butée le son de la
   partie passe seul mais retardé de la fenêtre, pour qu'il n'y ait pas
   de saut dans le temps quand le crossfader quitte la butée.
3. **Taille de fenêtre** : réglage à trois choix, 1 024, 2 048, 4 096 ;
   2 048 par défaut (43 ms). À fixer sur ton écoute de l'essai. =>  2 048 est ok
4. **Stéréo** : chaque côté morphé à part (gauche avec gauche, droite
   avec droite), comme dans l'essai. Soit par pas : 2 sources x 2 côtés
   x 2 transformées (fenêtre et sa dérivée) = 8 transformées directes,
   plus 2 inverses. => ok
5. **Pas d'analyse** : un quart de fenêtre (512 échantillons en 2 048),
   comme dans l'essai. => ok
6. **Transformée** : celle du moteur (`Wavetable.cpp`, 2 048 points),
   généralisée aux trois tailles, plutôt qu'une bibliothèque de plus ;
   une bibliothèque seulement si le banc la réclame. => ok
7. **Mêmes notes pour les deux parties** : en mode `MORPH`, `host::Player`
   envoie aux deux parties les notes du canal de la partie 1 ; le canal
   de la partie 2 est ignoré. C'est un `LINK` réduit à ce mode, dans
   l'hôte, sans attendre celui de `mr-brain`. Coût : 2 voix par note,
   soit 16 / 2 = 8 notes. => ok
8. **Envois au bus** : pris sur chaque partie avant le bloc, comme
   aujourd'hui, mais pesés par la position : (1 - position) pour la
   partie 1, (position) pour la partie 2. En butée on n'entend donc ni
   le delay ni la réverbe de l'autre partie. Les queues ne sont pas
   morphées. => ok
9. **Niveau** : pas de mise à niveau automatique des deux parties (elle
   se fait par `part.level`) ; la sortie du bloc suit l'amplitude
   interpolée, et le limiteur de sortie tient les crêtes. Marge à
   chiffrer en 17.A sur la paire kick / lead. => ok
10. **Où vit le réglage** : dans la session (`session.json`) puis dans
    le projet, pas dans le patch : `morph.on`, `morph.position` (0 à 1),
    `morph.size`. => ok
11. **Commande** : un CC sur le canal de la partie 1 pour la position
    (numéro à choisir), et dans la fenêtre deux touches du clavier pour
    la déplacer. Le contrôle physique sur la MK2 relève de `mr-brain`
    et n'est pas dans cette slice. => ok
12. **Critère de fin** : mode hors circuit, rendus de référence
    identiques à l'octet ; mode en circuit, butée 0 = partie 1 seule et
    butée 1 = partie 2 seule, retardées de la fenêtre ; pas de seuil de
    charge avant la mesure, le banc du Mac donne le chiffre ; puis ton
    écoute sur les trois paires de l'essai. => ok

### Hors périmètre

- Un morphing par voix ou un type d'opérateur.
- La position comme destination de modulation (LFO, enveloppe).
- Le morphing des queues de delay et de réverbe.
- Le crossfader sur la MK2 et l'état de projet de `mr-brain`.
- L'hôte du Pi 5 : la charge y sera mesurée quand il existera.

### Limites connues

- **Latence** de 21 à 85 ms selon la fenêtre : jouable sur une nappe ou
  une transition, gênant sur une ligne serrée à 160 BPM (une double
  croche y dure 60 / 160 / 4 = 94 ms).
- **Attaques adoucies** : une fenêtre étale le transitoire sur sa
  durée ; un kick perd de son claquant dès que le crossfader quitte la
  butée. En butée le son passe retardé mais intact (proposition 2).
- **Grave** : en 1 024 une bande fait 47 Hz, plus que l'écart entre deux
  partiels d'une basse à 45 Hz ; l'essai y montre un spectre plus
  chargé que le fondu.
- **Accords** : l'appariement se fait dans l'ordre des fréquences ; sur
  un accord, un partiel d'une note peut glisser vers celui d'une autre.
  Non essayé.
- L'essai est une version simplifiée ; une part de ses défauts peut
  venir de là et non de la méthode.

## Slice 18 : variante d'un patch capturée dans une macro (cadrée et arbitrée le 2026-12-27 : propositions 1 à 12 confirmées, rien de codé)

Exemple : `bass/wobble` est chargé. On ouvre le filtre, on baisse
`OP 2`, on pousse la position de la matrice, puis on fait le geste de
capture sur la macro 1. Le patch revient à son état de départ et gagne
trois routes : `macro1` vers `filter1.cutoff`, `op2.level` et
`matrix.position`, chacune avec la profondeur qui mène de la valeur de
départ à la valeur réglée. Macro 1 à 0 : le patch d'origine. Macro 1 à
fond : la variante. Entre les deux : tout glisse ensemble.

D'où ça vient : l'interpolation des réglages, écartée comme réponse au
crossfader entre deux patchs (slice 17) parce qu'elle ne morphe que
deux variantes d'un même patch ; proposée ici pour ce qu'elle sait
faire.

### Arbitré par l'utilisateur le 2026-12-27

- **L'interpolation des réglages se propose en macro**, dans un seul
  patch.
- **Slice 18**, à part de la 17.
- **Propositions 1 à 12 confirmées** d'un bloc (« ok pour les
  propositions de la 18 »).

### Principe

Rien de neuf dans le moteur : une macro est déjà une source de route, et
une route déplace un réglage continu de `profondeur x macro x plage`.
La slice ajoute ce qui manque pour s'en servir :

1. **La capture** : comparer l'état sauvé du patch (A) et l'état réglé
   (B), et écrire une route par réglage continu qui a bougé, de
   profondeur (B - A) / plage. Exemple : `filter1.cutoff` de 0,30 à
   0,70 sur une plage de 0 à 1 donne (0,70 - 0,30) / 1 = 0,40.
2. **La commande** : une page où tourner les 8 macros, et une commande
   MIDI pour les jouer de l'extérieur.

Le résultat est un patch ordinaire : les routes se lisent et se
retouchent une à une dans le module `MOD` (8.H).

### Lien avec les scènes

`SPEC.md` prévoit des « scènes » dans le module `PERF` (fondu entre
deux jeux de valeurs, réglages continus seulement, « à cadrer »). La
capture en macro fait la même chose par les routes, sans mécanisme de
plus. Proposition 12 : elle tient lieu de scènes.

### Découpage

| Sous-slice | Contenu | Ce qu'on peut vérifier à la fin |
|---|---|---|
| **18.A** | Capture hors de JUCE (`host/`) : deux états d'un patch et un rang de macro en entrée, les routes en sortie, ou un refus motivé ; tests ; outil en ligne de commande `miss-tables-macro <A.json> <B.json> --macro N <sortie.json>` | un patch écrit par l'outil depuis deux fichiers, rendu macro à 0 (identique à A à l'octet) et macro à 1 (à comparer au rendu de B) |
| **18.B** | Fenêtre : page `PERF` (les 8 macros sur une page), geste de capture, geste d'effacement des routes d'une macro | essai dans la fenêtre sur `bass/wobble` |
| **18.C** | Commande MIDI des 8 macros | une macro tournée depuis `mr-brain` ou un contrôleur |
| **18.D** | Manuel : note des macros (capture, limites, exemples) ; `20-patch.md` mis à jour | |

### Propositions (toutes confirmées le 2026-12-27)

1. **A et B** : A est l'état sauvé du patch (celui que `Ctrl` + `Retour
   arrière` rétablit), B l'état réglé dans la fenêtre. Après la capture,
   les réglages reviennent à A et la macro est à 0 : on entend le son de
   départ, la variante est dans la macro. => ok
2. **Réglages pris** : tout réglage continu qui a bougé et qu'une route
   peut viser. Un réglage en Hz compte en octaves, comme dans les
   routes ; la profondeur est calculée dans cette unité.=> ok
3. **Réglages refusés** : un réglage à choix qui a changé (table, type
   de filtre, modèle de source, type d'insert) et une durée d'enveloppe
   (une route n'y a pas d'effet) font refuser la capture, avec la liste
   des réglages en cause. Pas de capture partielle silencieuse.=> ok
4. **Routes libres** : la capture prend les routes libres dans l'ordre.
   S'il en manque, elle est refusée avec le compte (« 11 réglages, 7
   routes libres »). Plafond inchangé : 32 routes par patch.=> ok, plafond 4 parametres par macro
5. **Réglage déjà routé depuis la même macro** : la profondeur de la
   route existante est remplacée, pas de route en double. => ok
6. **Macro déjà chargée** : une nouvelle capture sur une macro qui a
   des routes les remplace toutes, après confirmation (`YES` / `NO`).=> ok
7. **Effacer** : un geste retire toutes les routes d'une macro.=> ok
8. **Bornes** : une valeur poussée hors de sa plage par plusieurs
   routes est bornée, comme aujourd'hui ; rien de plus.=> ok
9. **Page `PERF`** : une page, 8 cases, une macro par encodeur, valeur
   de 0 à 127 à l'affichage. Sous chaque case, le nombre de routes de
   la macro. Pas de nom de macro dans cette slice.=> ok
10. **Gestes** dans la page `PERF` : capture et effacement sur la macro
    de l'encodeur choisi ; touches à arrêter sur maquette de la page,
    dans la famille de la 14.D (`YES`, `NO`, `Ctrl`).=> ok
11. **Commande MIDI** : 8 CC à la suite sur le canal de la partie, en
    attendant la table NRPN (question ouverte 26) ; numéros à choisir
    avec la table de `mr-brain`.=> ok
12. **Scènes** : la capture en macro tient lieu des « scènes de la
    partie » ; la mention de `SPEC.md` et la question ouverte 4 sont
    réécrites en ce sens quand la slice est codée. Les verrous restent
    une question ouverte.=> ok

### Hors périmètre

- Les réglages à choix : ils ne glissent pas.
- L'interpolation entre deux patchs de structure différente (c'est le
  propos de la slice 17, par le son).
- Les 8 encodeurs de la MK2 en mode jeu et l'état de `mr-brain`.
- Plus de 32 routes par patch.
- Les verrous de paramètres.

### Limites connues

- **Budget** : une variante de 10 réglages prend 10 des 32 routes ;
  trois variantes de cette taille (30 routes) ne laissent que 2 routes
  aux LFO et aux enveloppes.
- **Trajet en ligne droite** : chaque réglage va de A à B à vitesse
  constante ; pas de courbe par réglage.
- **Durées d'enveloppe** : lues à la note, elles ne peuvent pas entrer
  dans une variante.
- **L'outil de la 18.A entre deux fichiers** ne marche qu'entre deux
  patchs de même structure : mêmes tables, mêmes types, mêmes routes.

## Slice 19 : une table d'onde tirée d'un sample (cadrée le 2026-12-27, propositions 1 à 10 à confirmer, rien de codé)

Exemple : on donne à l'outil une note tenue de voix, 3 s. Il écrit
`tables/perso/voix-la.wav`, une table de 256 cycles. Dans un patch,
`op1.table` vaut `perso/voix-la` : `op1.position` à 0 donne le début de
la note, à 1 la fin, et une enveloppe routée vers la position rejoue le
son. L'opérateur passe par la matrice, les mutants et les filtres comme
n'importe quelle table.

D'où ça vient : les modes d'oscillateur de Serum 2 (VEILLE.md,
section 8). Ce que la slice reprend est l'import d'un sample en table,
pas le mode Spectral en direct.

### Arbitré par l'utilisateur le 2026-12-27

- **Spectral à l'import**, pas en direct : un outil, aucune charge en
  jeu.
- Multisample écarté ; le mode Sample n'est pas demandé.

### Principe

Le moteur lit déjà une table WAV dont la taille de cycle est écrite
dans le fichier (bloc `clm `), jusqu'à 256 cycles de 2 048. La slice
est donc un outil hors ligne qui écrit ce fichier ; le moteur ne
change pas.

Deux façons de découper le sample, reprises de Serum :

1. **Par la hauteur** (`pitch`) : la hauteur est suivie le long du
   sample ; à chaque instant retenu, une période est prélevée et
   ramenée à 2 048 points par son spectre. Pour un son à hauteur
   définie : voix tenue, basse, lead, corde.
2. **Par tranches** (`fft`) : à chaque instant retenu, une tranche de
   2 048 échantillons est analysée et son spectre devient un cycle.
   Pour une boucle de batterie, de la parole, du bruit : on garde la
   couleur du son, pas sa forme.

Les instants retenus sont répartis à pas égal sur la durée, 256 au
plus.

### Découpage

| Sous-slice | Contenu | Ce qu'on peut vérifier à la fin |
|---|---|---|
| **19.A** | Outil `tools/sample_table.py` : lecture du sample, suivi de hauteur, les deux découpes, écriture du WAV avec son bloc `clm ` ; tests sur des sons de synthèse dont la réponse est connue | une table écrite depuis un sample, chargée par `miss-tables-render` ; rendu d'un patch d'essai dont une enveloppe parcourt la position, à écouter à côté du sample |
| **19.B** | Quelques tables tirées de ton pack, patchs d'essai, note du manuel (quand prendre `pitch` ou `fft`, ce qui se perd) | écoute dans l'app, à l'encodeur `TBL` |

### Propositions (à confirmer)

1. **Outil en Python**, dans `tools/`, comme `cale_fmdrum.py` :
   `sample_table.py <sample.wav> <sortie.wav> [--mode pitch|fft]
   [--cycles 256] [--debut s] [--fin s]`. Le moteur n'est pas touché.
2. **Mode par défaut** : `pitch` si une hauteur stable est trouvée sur
   la plus grande part du sample, sinon `fft` ; l'outil dit lequel il a
   pris et pourquoi.
3. **Nombre de cycles** : 256 par défaut (le plafond du moteur),
   réglable de 1 à 256. Un sample de 3 s en 256 cycles donne un cycle
   toutes les 3 000 / 256 = 12 ms.
4. **Entrée** : WAV mono ou stéréo (les deux côtés sommés), toute
   cadence ; `--debut` et `--fin` bornent la partie lue.
5. **Phases en mode `pitch`** : chaque cycle est tourné pour que sa
   fondamentale parte de la même phase que le précédent, afin que le
   fondu entre cycles voisins ne creuse pas le son.
6. **Phases en mode `fft`** : seules les amplitudes de la tranche sont
   gardées ; les phases sont posées par l'outil (même jeu pour tous les
   cycles). À régler à l'écoute en 19.A.
7. **Niveau** : la table entière est ramenée à une crête commune, les
   cycles gardent leurs écarts de niveau entre eux (l'attaque reste
   plus forte que la queue).
8. **Où vont les tables** : `tables/perso/` pour celles tirées de tes
   samples, versionnées ; `tables/tiers/` (ignoré par git) pour celles
   tirées de samples sous droit d'auteur.
9. **Rejouer le son** : rien de neuf ; une enveloppe ou un LFO routé
   vers `opN.position` parcourt la table. Un patch d'essai le montre.
10. **Critère de fin** : sur une scie de synthèse à hauteur fixe, la
    table rendue retombe sur la scie à un écart chiffré près ; sur un
    balayage de filtre de synthèse, la position 0 à 1 refait le
    balayage ; puis ton écoute sur trois samples du pack.

### Hors périmètre

- Le mode Spectral en direct de Serum : filtre spectral dessiné,
  `Phase Lock`, `Transients`.
- Le geste d'import dans la fenêtre (glisser un fichier).
- La lecture d'un sample tel quel (mode Sample).
- Plus de 256 cycles par table.

### Limites connues

- **Le bruit et les attaques se perdent** : un cycle ne porte que des
  harmoniques. Un kick ou un charley deviennent une couleur, pas un
  coup.
- **Durée** : 256 cycles au plus ; un sample long est survolé, pas
  rejoué finement.
- **Hauteur** : la table joue à la note demandée, quelle que soit la
  hauteur du sample ; un glissé de hauteur dans le sample disparaît en
  mode `pitch`.
- **Suivi de hauteur** : il se trompe sur un accord, un son très
  bruité, une octave ambiguë ; l'outil le dit plutôt que d'écrire une
  table fausse.

## Slice 20 : machine granulaire dans la source (cadrée le 2026-12-27, propositions 1 à 14 à confirmer, rien de codé)

Exemple : `source.model` = `GRANULAR`, `source.sample` =
`perso/voix-la`. On tient une note : la machine lance des grains de
80 ms pris autour d'une position du sample, 20 par seconde, chacun à la
hauteur de la note. `SCAN` à l'arrêt : le son est gelé sur un instant
de la voix. `SCAN` vers la droite : la tête avance et la voix se
déroule, étirée, sans changer de hauteur.

D'où ça vient : le mode Granular de Serum 2 (VEILLE.md, section 8). Le
modèle `GRAIN` de Plaits porte un nom voisin mais ne lit pas de sample.

### Arbitré par l'utilisateur le 2026-12-27

- **Une machine granulaire**, après la table tirée d'un sample.
- **Dans la source, pas dans les opérateurs.** Faire entrer la source
  dans la matrice (ligne « source vers OP n ») ou créer un type
  d'opérateur granulaire reste une question ouverte (`SPEC.md`,
  question 43), hors de cette slice.

### Principe

1. **Un socle de samples**, neuf dans le moteur : un sample est lu
   dans un fichier, hors du fil audio, et gardé en mémoire, comme une
   table de fichier.
2. **Une machine de plus dans la prise à machines** (slice 13.A) :
   elle déclare ses cases, reçoit la note et la porte, et rend une
   sortie par voix, qui passe par les filtres, l'ampli, le résonateur
   et les inserts comme les autres sources.
3. **Un grain** : un court extrait du sample, lu à la vitesse qui donne
   la note, sous une fenêtre d'amplitude. La machine en fait naître à
   cadence réglée, à partir de la position de la tête de lecture.

### Découpage

| Sous-slice | Contenu | Ce qu'on peut vérifier à la fin |
|---|---|---|
| **20.A** | Socle : banque de samples (lecture WAV, mise à 48 kHz, mono), `source.sample` dans le patch, chargement hors du fil audio, retrait, catalogue par dossier ; tests | un patch qui cite un sample se charge ; un sample introuvable le fait refuser |
| **20.B** | Machine `GRANULAR` : grains, tête de lecture, fenêtres, hasards ; tests, banc (charge par voix selon le nombre de grains) ; rendus par `miss-tables-render` | rendus à écouter : gel, étirement, nuage ; la charge au banc du Mac |
| **20.C** | Fenêtre : pages de la machine, choix du sample à l'encodeur, dessins des cases | essai dans la fenêtre |
| **20.D** | Patchs de la bibliothèque et note du manuel | |

### Propositions (à confirmer)

1. **Nom** : `GRANULAR` pour `source.model` (`GRAIN` est pris par
   Plaits).
2. **Dossier des samples** : `miss-tables/samples/`, cités par leur nom
   sans `.wav`, sous-dossiers compris ; `samples/tiers/` ignoré par git
   pour ce qui est sous droit d'auteur. Même règle que `tables/`. Ton
   pack n'est pas lu en place : on y copie ce qu'on veut jouer.
3. **Format** : WAV PCM 16, 24, 32 bits ou flottant, mono ou stéréo
   (côtés sommés), ramené à 48 kHz à la lecture. Durée plafonnée à
   30 s : en mono flottant, 30 x 48 000 x 4 octets = 5,8 Mo par sample.
4. **Banque** : 16 samples au plus à la fois (16 x 5,8 = 92 Mo au
   pire). Un sample que le patch d'aucune partie ne cite plus quitte la
   banque, comme une table de fichier.
5. **Hauteur** : le sample joue à sa hauteur d'origine sur la note
   écrite dans son fichier (bloc `smpl`), sinon sur la note 60 ; `TUNE`
   (`source.pitch`) la décale, comme pour les autres machines.
6. **Cases, page 1** (noms et plages à l'affichage 0 à 127 ou -64 à
   63, à la manière des autres machines) :

   | Enc. | Case | Rôle |
   |---|---|---|
   | A | `TUNE` | hauteur, comme `SWARMER` |
   | B | `SMP` | choix du sample, comme `TBL` pour une table |
   | C | `POS` | position de départ de la tête dans le sample |
   | D | `SCAN` | vitesse de la tête, de -200 % à +200 % ; au centre, tête arrêtée |
   | E | `DENS` | grains par seconde, de 1 à 200 |
   | F | `LEN` | durée d'un grain, de 5 ms à 1 s |
   | G | `WIN` | forme de la fenêtre : Hann, triangle, trapèze, chute, montée |
   | H | `SKEW` | penche la fenêtre vers l'attaque ou vers la queue |

7. **Cases, page 2**, les hasards par grain :

   | Enc. | Case | Rôle |
   |---|---|---|
   | A | `R.POS` | hasard sur la position |
   | B | `R.PIT` | hasard sur la hauteur |
   | C | `R.LEN` | hasard sur la durée |
   | D | `R.LVL` | hasard sur le niveau |
   | E | `R.DIR` | part des grains lus à l'envers |
   | F | `LOOP` | la tête reboucle en fin de sample, ou s'arrête |

8. **Fenêtres** : cinq formes sur les dix de Serum (Hann, triangle,
   trapèze, chute exponentielle, montée exponentielle) ; les autres se
   distinguent peu à l'oreille.
9. **Grains par voix** : plafond de 16 par voix, à revoir au banc
   (16 voix x 16 grains = 256 grains au pire, le plafond de Serum). Un
   grain en trop est sauté, comme dans Serum.
10. **Départ** : pleine densité dès la frappe (le `Jump Start` de
    Serum), sans réglage.
11. **Tête de lecture** : une par voix, qui repart de `POS` à chaque
    frappe ; une note liée en `LEGATO` ne la remet pas à `POS`.
12. **Tirages** : un générateur par voix, à graine fixée à la frappe,
    pour que deux rendus du même patch soient identiques à l'octet.
13. **Modulation** : toutes les cases continues sont des destinations
    de route, relues par bloc, comme pour les autres machines ; `POS`
    modulée par un LFO ou une enveloppe déplace la tête.
14. **Critère de fin** : source `OFF` ou autre machine, rendus de
    référence identiques à l'octet ; `SCAN` à l'arrêt, `R.*` à 0 : un
    son tenu stable ; `SCAN` à +100 %, grains longs : le sample
    reconnaissable à sa vitesse d'origine ; la charge au banc du Mac,
    sans seuil fixé avant la mesure ; puis ton écoute.

### Hors périmètre

- **Panoramique par grain** : la source entre au centre, en mono ; un
  hasard de panoramique demanderait une source stéréo.
- Densité et durée calées sur le tempo, `SCAN` qui suit la note.
- Les modes de warp, l'unisson, les tranches du sample.
- La source comme modulateur de la matrice et l'opérateur granulaire
  (`SPEC.md`, question ouverte 43).
- Une machine de lecture simple (mode Sample) : elle viendrait à peu
  de frais sur le socle de la 20.A, mais n'est pas demandée.
- L'enregistrement d'un sample depuis l'entrée audio.
- L'hôte du Pi 5 : la charge et la mémoire y seront mesurées quand il
  existera.

### Limites connues

- **Charge** : le guide de Serum prévient que le mode est gourmand ;
  16 grains par voix sur 16 voix est un pire cas à mesurer, pas un
  acquis.
- **Mémoire** : 92 Mo au pire pour la banque, à comparer à ce que le
  Pi 5 laisse.
- **Mono** : un sample stéréo perd sa largeur.
- **Patchs non portables** : un patch qui cite un sample de
  `samples/tiers/` ne se charge pas sur une machine qui n'a pas le
  fichier, comme les patchs `exp/` pour les tables.

## Slice 21 : le synthé séquencé par la DT2 et réglé depuis la MK2 (cadrée le 2026-12-28, arbitrages du jour repris, propositions 1 à 10 à confirmer, 21.A codée)

**Révisé le 2026-12-29** : les propositions 4 à 6 (macros en CC, CC de
base, base et décalage) et la tranche 21.B sont reprises et remplacées
par la slice 29.

Exemple visé : la track 13 de la DT2 est une track MIDI sur le
canal 13. Ses trigs jouent la partie 1, ses verrous de `VAL1` à `VAL8`
bougent les 8 macros. Sur la MK2, track 13 choisie, le bouton d'écran 3
affiche la zone des filtres dans la fenêtre, l'encodeur 2 tourne la
case 2 de la page. La DT2 passe de B03 à B04 : les deux patchs, les
macros et le bus de B04 sont rappelés.

Les arbitrages du 2026-12-28 et les gestes de la MK2 sont dans
`mr-brain/ARBITRAGES.md`, « Slice 34 ». Ils ne sont pas recopiés ici.
Cette slice dit ce que l'app doit recevoir et faire.

**Ce que ces arbitrages changent dans ce projet** :

- Principe 6 de `SPEC.md` : le séquenceur n'est plus celui de `mr-brain`
  seul. La DT2 séquence les deux parties ; `ARPG` et `ASEQ` jouent dans
  ses tracks.
- Section « Jeu et édition depuis `mr-brain` et la MK2 » : tracks 17 et
  18, `FREEZE`, « LIVE REC du Pi » et « un pad = un module » sont
  retirés. `LINK` et le split sont à reprendre ou à retirer
  (proposition 10).
- « Sur le Mac : sortie audio courante, sans passer par la DT2 » devient
  un choix de câblage : la sortie du Mac peut aller à l'entrée de la
  DT2, en stéréo. Rien à coder.
- Le canal 13 ne « sert » plus « qu'à `mr-brain` » : c'est celui de la
  track 13 de la DT2.

**Propositions, à confirmer** :

1. **Un seul port.** Tout arrive par l'entrée virtuelle `miss-tables`,
   relayé par `mr-brain` : notes et CC des canaux 13 et 14, Program
   Change, clock, et les commandes de la MK2. L'app n'ouvre pas la DT2.
2. **Huit zones**, une par bouton d'écran, dans l'ordre du signal :

   | Bouton | Zone | Appui répété |
   |---|---|---|
   | 1 | `OP` | opérateur suivant, 1 à 4 |
   | 2 | `MATRIX` | `MATRIXA`, `MATRIXB`, `MATRIXOUT` |
   | 3 | `SRC` et `MIXER` | de l'un à l'autre |
   | 4 | `FILTER` et `RESO` | filtre 1, filtre 2, résonateur |
   | 5 | `AMP` et `VOICE` | de l'un à l'autre |
   | 6 | `ENV` | enveloppe suivante, 1 à 3 |
   | 7 | `LFO`, `STEPS`, `MOD` | LFO 1 à 4, puis `STEPS`, puis `MOD` |
   | 8 | `FX`, `BUS`, `PERF`, `PART` | de l'un au suivant |

   Le découpage est posé à l'estime ; il se règle dans la fenêtre.
3. **Commandes de la MK2** : des CC sur un canal réservé du port (16
   proposé, hors des canaux des parties). Partie visée, zone 1 à 8,
   page précédente et suivante, tour d'encodeur 1 à 8 en relatif. La
   fenêtre suit comme elle suit le clavier du Mac. Table tenue à la
   main dans `SPEC.md`.
4. **Les macros en CC** : 8 CC fixes par partie, sur le canal de la
   partie, à assigner à `VAL1` à `VAL8` de la track de la DT2. C'est la
   « commande MIDI des macros » de la slice 18 ; elle se code là ou ici,
   une seule fois.
5. **CC de base** : une table courte et fixe sur `VAL9` à `VAL16`
   (cutoff et résonance du filtre 1, niveau de la partie, envois delay
   et réverbe, trois places libres). La table complète des paramètres
   reste en NRPN (principe 5), que la DT2 n'émet pas.
6. **Base et décalage.** Le CC de base pose la valeur du paramètre ; la
   macro s'ajoute par ses routes. Une macro reste une source de
   modulation : rien ne change dans le moteur.
7. **État par pattern.** Un état = patch de chaque partie, valeurs des
   8 macros de chaque partie, réglages du bus, niveau et panoramique des
   parties. Rangé dans le projet, par numéro de Program Change
   (banque x 16 + pattern - 1).
8. **Rappel.** Au Program Change, l'état se prépare ; il s'applique à la
   barre de mesure suivante, relevée sur la clock. Changer un patch
   coupe ses notes : la coupure tombe donc sur la barre. Pattern sans
   état rangé : on garde l'état en cours.

   **Propositions 7 à 9 et tranche 21.C retirées le 2026-12-29** :
   `mr-brain` mémorise les patchs par pattern, le bus reste dans les
   patchs (slice 28, et slice 39 de `mr-brain`).
9. **Écriture d'un état** : un geste explicite, « ranger l'état en
   cours pour le pattern en cours », depuis la fenêtre et depuis la
   MK2. Pas d'écriture automatique.
10. **`LINK` et split** : `STACK` s'obtient en mettant les tracks 13 et
    14 sur le même canal, ou en copiant les trigs. Proposé : retirer
    `LINK` et le split de la cible.

**Découpage proposé** :

| Tranche | Contenu | Dépend de |
|---|---|---|
| 21.A | commandes de la MK2 reçues par le port : partie, zone, page, encodeurs ; la fenêtre suit | |
| 21.B | macros en CC et table courte des CC de base | slice 18 pour la page `PERF` |
| 21.C | état par pattern : écriture, rappel au Program Change, calage sur la barre | sonde B de `mr-brain` |
| 21.D | écrans rendus à `mr-brain` pour la MK2, en SysEx sur un port de sortie virtuel (lien arbitré le 2026-12-28) | |
| 21.E | choix du patch depuis la MK2 : liste par famille, chargement à chaque cran (cadrée et codée le 2026-12-28, v0.72.0) | geste codé dans `mr-brain` (34.E, v0.74.0) |

**21.E, choix du patch depuis la MK2** (demandée et arbitrée le
2026-12-28, codée le même jour, v0.72.0, 388 tests verts, jamais
essayée avec la MK2). Exemple : BROWSE tenu sur la MK2,
l'écran montre les patchs de `bass` ; un cran d'encodeur maître charge
le suivant dans la partie visée ; la flèche droite passe à `exp`.

Arbitré par l'utilisateur le 2026-12-28 : chargement à chaque cran ;
flèches par famille ; dossier `essais` exclu.

Vérifié le 2026-12-28 : l'app parcourt déjà les patchs au clavier du
Mac (Ctrl + flèches, `host/PatchBrowser`, patch ou dossier voisin) ;
elle n'avait ni commande MIDI ni écran de liste. La 21.E réemploie ce
parcours.
`patches/` compte 103 patchs hors `essais` (8 + 11 + 10 + 9 + 9 + 9 +
12 + 35), en 8 dossiers.

Propositions, à confirmer :

1. **Messages** : CC 105, 106 et 107 du canal 16 (`SPEC.md`,
   « Commandes de la MK2 »). `mr-brain` les envoie déjà.
2. **Famille** = un dossier de `patches/`, dans l'ordre alphabétique,
   sans `essais`. Patchs dans l'ordre alphabétique des fichiers.
3. **En boucle** dans la famille comme d'une famille à l'autre.
4. **Changer de famille** charge le premier patch de cette famille,
   comme le parcours au clavier (révisé en codant : le « dernier patch
   choisi » demandait une mémoire de plus, non codée).
5. **Écran** : liste de la famille sur l'écran gauche, patch courant en
   vidéo inverse, nom de la famille en bandeau ; l'écran droit garde la
   page. Affichée tant que le CC 105 est à 127.
6. **À l'ouverture**, la liste se place sur le patch de la partie visée
   s'il vient de `patches/`.
7. **Chargement** par le chemin de `loadPatch` existant, notes tenues
   comprises ; coupure ou non du son à juger à l'écoute.

**État de la 21.E** (codée le 2026-12-28). Propositions 1 à 3 et 5 à 7
codées telles qu'écrites, la 4 révisée. Choix posés en codant, à
confirmer à l'essai :

- **La famille est le dossier du patch chargé**, où qu'il soit : un
  patch pris dans `essais` au clavier se parcourt dans `essais` ; seules
  les flèches de famille le laissent de côté.
- **Le parcours au clavier du Mac garde `essais`.**
- **Plusieurs crans dans un même message** : seul le dernier patch est
  chargé.
- **Liste** : 6 lignes sous le bandeau, patch courant au milieu quand
  la liste dépasse ; noms en capitales, signes absents de la police en
  espace.
- **Partie 2 éteinte** : la liste part du patch de la partie 1 et le
  voisin choisi l'allume, comme au clavier.
- **Retouches non sauvées** du patch quitté : perdues, comme au
  clavier.
- Code : `host/Remote.h` (CC 105 à 107), `host/PatchBrowser`
  (`listPatches`, `drawPatchList`, `siblingFolder` avec dossier
  exclu), `MainComponent::pollRemote` et `stepPatch`.

**Questions** :

- La coupure des notes au changement de patch s'entend-elle sur la
  barre, ou faut-il laisser finir les queues (deux patchs un instant) ?
- Un patch chargé à la volée tient-il dans le temps d'un tour audio, ou
  faut-il le préparer hors du fil audio dès le Program Change ?
- Ducking par le kick : principe 7 maintenu (hors périmètre). Sonde D
  de `mr-brain` passée le 2026-12-28 : le routage du compresseur de la
  DT2 accepte `IN L/R`, le ducking se fait donc dans la DT2.

**État de la 21.A** (codée le 2026-12-28, v0.69.0, 380 tests verts,
jamais essayée avec `mr-brain` ni la MK2). Demandée par l'utilisateur
avant la confirmation des propositions 1 à 3, qu'elle suit. La table des
CC et celle des zones sont dans `SPEC.md`, « Commandes de la MK2 ».
Choix posés en codant, à confirmer à l'essai :

1. **Numéros de CC** : 16 à 23, 24 à 31 et 32 à 39 pour les encodeurs
   (point 2), 102 la partie, 103 la zone, 104 la page. Le CC 120
   (« tout couper ») et le CC 123 restent hors de la table.
2. **Trois échelles pour un tour d'encodeur** (arbitré par
   l'utilisateur le 2026-12-28, en deux temps, avant tout essai) : pas
   bruts sans accélération pour un réglage à choix (CC 16 à 23), pas
   accélérés pour un réglage continu (CC 24 à 31), réglage fin SHIFT
   tenu, sans accélération (CC 32 à 39). Des jeux de CC, pas un état
   « SHIFT tenu » : un message perdu ne laisse pas l'app en réglage fin.
3. **Relatif en complément à deux sur 7 bits**, 63 pas au plus par
   message ; `mr-brain` découpe un geste plus rapide.
4. **Accélération côté `mr-brain`, choix de l'échelle côté app.**
   `mr-brain` mesure la vitesse du geste (celle de ses encodeurs de CC)
   mais ne sait pas ce que règle la case ; l'app le sait
   (`Facade::continuousAt`) mais ne mesure rien. Sans SHIFT, chaque
   geste arrive donc deux fois et l'app en garde un. `TUNE`, `PIT`, les
   pas de `STEPS` et les cases à crans d'une machine comptent comme des
   choix.
5. **Zone à mémoire** : reprendre une zone montre le module qu'elle
   montrait, pas son premier. L'appui répété ne part du début qu'au
   tour suivant.
6. **Appui répété** : il parcourt les pages de `MATRIX`, `FILTER`,
   `ENV` et `LFO` (leurs exemplaires), et saute de module en module
   ailleurs. Les pages `OPnENV`, `OPnMUT`, `MOD2` à `MOD4`, `FX2`,
   `FXDIST` et celles de `STEPS` ne s'atteignent que par le CC 104.
7. **Zones 5 et 8 réduites** : `VOICE`, `PERF` et `PART` n'existent pas
   encore. La zone 5 n'a que `AMP`, la zone 8 que `FX` et `BUS`.
8. **`ALT` et `OPTION` hors de la table** : type d'un effet, source et
   destination d'une route, type d'une case de matrice, table du
   dossier voisin et gestes de page (défaut, état sauvé, hasard) restent
   au clavier du Mac.
9. **Partie 2 éteinte** : le CC 102 à 1 la vise quand même, comme la
   touche 2 ; les encodeurs n'y règlent rien tant qu'elle n'a pas de
   patch.
10. **Le canal 16 n'est pas réservé en entier** : seuls les CC de la
    table sont retirés du jeu. Mettre la partie 2 sur le canal 16 reste
    possible, ses CC 16 à 31 et 102 à 104 seraient alors pris pour des
    commandes.
11. **Rien ne revient vers `mr-brain`** : la MK2 ne sait pas quelle
    page l'app affiche (21.D, codée depuis).

**État de la 21.D** (codée le 2026-12-28, v0.70.0, 382 tests verts,
lien jamais essayé). Deux points arbitrés par l'utilisateur le
2026-12-28 : le lien est du SysEx MIDI, et la MK2 montre les écrans de
l'app en entier. Le format est dans `SPEC.md`, « Écrans rendus à
`mr-brain` ». Choix posés en codant, à confirmer à l'essai :

1. **Port de sortie du même nom que le port d'entrée** (`miss-tables`) :
   un seul nom à configurer dans `mr-brain`. L'app le crée, `mr-brain`
   l'ouvre ; l'app doit donc être lancée la première, comme pour les
   notes.
2. **Format de `miss-track`** (`7D 01`, tranches de 8 lignes) plutôt
   qu'un format neuf : `mr-brain` a déjà le décodage. Le tassage est
   recopié dans `host/ScreenLink.h`, pas mis en commun dans `libs/`.
3. **Tranches changées à 15 Hz, tout chaque seconde.** Pas d'accusé de
   réception : la redite tient lieu de reprise. Débit au repos, 16 x 299
   = 4 784 octets par seconde ; à vérifier à l'essai quand une voix
   sonne et que les valeurs jouées redessinent la page à chaque passage.
   **Essai du 2026-12-28, révisé** : l'écran de la MK2 décrochait en
   réglant les filtres. Mesuré sur le port de l'app, par deux écoutes
   indépendantes de `mr-brain` : 16 tranches par seconde au repos sans
   perte ; 26 à 50 par seconde quand la page bouge, puis aucune tranche
   pendant 12 à 38 s (trois silences en 3 minutes), l'app tournant et
   envoyant toujours. La perte est entre l'envoi et les auditeurs ; sa
   cause n'est pas établie (hypothèse : le débit). Correctif v0.72.2 :
   plafond de 20 tranches par seconde, changées d'abord, les autres
   redites à tour de rôle (`screenlink::Pacer`). À remesurer avec l'app
   relancée ; si les silences restent, le débit n'est pas la cause.
   **Remesuré le 2026-12-28, app relancée** : 18 à 20 tranches par
   seconde, aucun silence en 120 s, l'écran ne décroche plus d'après
   l'utilisateur, mais il traîne. Plafond remonté à 30 (v0.72.3), à
   l'essai. Piste si 30 décroche ou traîne encore : n'envoyer que les
   colonnes changées d'une tranche et plafonner en octets.
   **Suite du 2026-12-28** : à 30, aucun silence en 120 s (27 à 29
   tranches par seconde), mais l'écran traîne encore beaucoup. Bandes
   partielles codées (v0.73.0, message `7D 03`, plafond de 9 000 octets
   par seconde, `mr-brain` v0.83.0 pour les lire) ; à essayer.
4. **L'app envoie toujours**, sans savoir si `mr-brain` écoute ni quelle
   track la MK2 a choisie : c'est `mr-brain` qui décide de montrer.
5. **Rien de propre à la MK2 dans le dessin** : ce sont les écrans de la
   fenêtre, bandeau `P1` / `P2` compris. Les encodeurs dessinés et le
   schéma de la fenêtre ne partent pas.

## Slice 22 : overdrive du bus et niveau du patch (cadrée et arbitrée le 2026-12-28 : propositions 1 à 12 confirmées ; codée, v0.74.0, jamais écoutée)

Exemple visé : sur la page `BUS`, la case 4 `DRV` tournée à 40 réchauffe
tout ce qui sort du synthé, les deux parties, les échos et la réverbe
compris. `bass/sub` sonne plus bas que `lead/stab-rave` : son niveau de
patch monté de 4 dB les met à égalité, sans prendre une case d'effet et
sans toucher à ce qui entre dans sa saturation.

Trois demandes de l'utilisateur du 2026-12-28 : le delay du bus semble
ne pas fonctionner, ajouter un peu d'overdrive dans le bus, un niveau
global du patch ou un gain final. Cette slice reprend les questions 39
et 40 de `SPEC.md` (overdrive sur le mix final, niveau global).

### Diagnostic du delay (2026-12-28, rien de corrigé)

Mesuré avec `miss-tables-render` (binaire du 2026-12-26, `--note`,
160 BPM) :

- `lead/stab-rave` réduit à sa case `DLY`, envoi à 0 puis à 0,8 : avec
  l'envoi, un écho toutes les 0,28 s (18 tics x 60 / (24 x 160) =
  0,281 s, le cran `3/16`) et environ -6 dB par tour (`FBK` à 0,5).
  Envoi à 0 : silence dès 0,3 s.
- Les 18 patchs de `patches/` qui ont une case `DLY`, rendus tels quels
  puis envoi à 0 : le retour existe dans les 18, de 7 dB (`fx/sirene`,
  envoi 0,45) à 21 dB (`lead/stab-rave`, envoi 0,15) sous la crête du
  son sec.

Lu dans le code, sans défaut trouvé : `engine/Bus.cpp`,
`libs/fx/Delay.cpp`, le tempo de `host/Player.cpp`, le rappel audio de
`app/SynthHost.cpp`. Le delay du moteur fonctionne ; le chemin de l'app
n'a pas été mesuré en jeu.

**Réponse de l'utilisateur le 2026-12-28** : il réglait la page `BUS`
seule. C'est l'explication 1 : pas de panne. Le manuel le dit désormais
en tête de la page `BUS` (`18c-bus.md`).

Trois explications possibles de ce que l'utilisateur a entendu,
posées avant sa réponse :

1. **Pas de case `DLY` dans le patch.** La page `BUS` ne règle que le
   temps, la réinjection, `RISE` et le coupe-bas. Rien n'entre dans le
   delay sans une case `DLY` dans une partie : 16 des 103 patchs hors
   `essais/` en ont une (18 - 2 dans `essais/` ; liste par
   `grep -rl '"DLY"' patches`).
2. **Le type d'une case ne se choisit pas depuis la MK2** (slice 21,
   proposition 8 : il reste au clavier du Mac). Depuis la MK2, on ne
   peut donc pas ajouter de delay à un patch qui n'en a pas.
3. **Envois bas** : de 0,15 à 0,45 dans les patchs livrés, soit un
   premier écho de 7 à 21 dB sous le son, masqué sous une ligne dense.

### Ce qui existe déjà

| Réglage | Où | Portée | Limite |
|---|---|---|---|
| `amp.level` | patch, par voix | avant les filtres et les inserts | change ce qui entre dans `DIST` et le drive des filtres |
| case `GAIN` | patch, une des 8 cases | partie, après les inserts, de -12 à +12 dB | prend une case |
| `level`, `pan` de la partie | `session.json` | partie, après `GAIN` | pas dans le patch, pas dans la fenêtre |
| `gain` | `session.json`, racine | sortie de l'app, de 0 à 24 dB (12 par défaut), puis écrêtage doux | pas dans le patch, pas dans la fenêtre, absent des rendus |
| `DIST` type `OVDR` | patch, case d'insert | partie | pas sur le mix, ni sur les échos |

Le « gain » du commit `ebe079d` est donc le gain de sortie de l'hôte :
un gain final existe, réglable dans `session.json` seulement. Il manque
un niveau porté par le patch.

### Découpage

| Sous-slice | Contenu |
|---|---|
| 22.A | overdrive du bus : `bus.drive`, case `DRV` de la page `BUS` |
| 22.B | niveau du patch : clé `level` du patch, en dB |
| 22.C | manuel (`18c-bus.md`, `20-patch.md`) et `SPEC.md` |

### Propositions (toutes confirmées le 2026-12-28)

Overdrive du bus (22.A) :

1. **Place** : après la somme des parties, du delay et de la réverbe,
   avant le limiteur. Les échos et la queue sont réchauffés avec le
   reste.
2. **Circuit** : `fx::Dist` de `libs/fx`, type `OVDR` fixe (grave moins
   poussé sous 250 Hz, aigu adouci), mélange à 1. Pas de code de
   saturation neuf.
3. **Un seul réglage**, `bus.drive`, de 0 à 1, 0 par défaut. À 0 le
   circuit est hors service et la sortie ne change pas d'un bit : les
   rendus existants et les jeux de `miss-match` restent valables.
4. **Case 4 de la page `BUS`**, libellé `DRV`, entre `RISE` et `REV`.
5. **Rangé comme les autres réglages du bus** : objet `"bus"` du patch
   en attendant le projet.
6. **Niveau compensé par `Dist`** sur sa référence actuelle (0,1) ; à
   revoir à l'écoute si le mix entier sort plus fort ou plus bas.
7. **Coût** : la forme tourne à x4 sur deux canaux tant que `DRV`
   n'est pas à 0, et retarde la sortie de 35 échantillons (0,73 ms).
   À mesurer au banc avant de livrer.

Niveau (22.B) :

8. **Niveau du patch plutôt que gain final**, puisque le gain final
   existe (`gain` de `session.json`).
9. **Clé `level` à la racine du patch, en dB**, de -24 à +12, 0 par
   défaut, hors de `params`. Raison : `miss-match` relève la table des
   `params` ; y ajouter une entrée changerait la taille du vecteur des
   modèles entraînés.
10. **Appliqué à la place de `GAIN`** : après les inserts, avant le
    niveau de la partie et les envois. Il ne change ni la saturation ni
    le drive des filtres ; les envois suivent.
11. **Réglage dans la fenêtre** : case libre de la page `BUS` ou de la
    page `AMP`, à choisir. La page `BUS` est commune aux deux parties,
    la page `AMP` est par partie : `AMP` convient mieux.
12. **Pas de route vers ce niveau**, pas de macro : c'est un réglage
    d'équilibre entre patchs, pas de jeu.

### État de la slice 22 (codée le 2026-12-28, v0.74.0, 394 tests verts, jamais écoutée)

Mesures dans `CHANGELOG.md`, 0.74.0. Choix posés en codant, à confirmer
à l'essai :

1. **`VOL`, case 7 de la page `AMP`**, à gauche de `LVL` (le Digitone
   nomme `VOL` le volume de la page `AMP`). Valeur en dB, une décimale.
2. **Le niveau glisse** vers sa cible en une dizaine de millisecondes ;
   à 0 dB, sans glissement en cours, le signal n'est pas touché.
3. **`DRV` et `VOL` épargnés par le hasard** d'une page ; la remise aux
   défauts et le retour à l'état sauvé les reprennent comme les autres
   cases.
4. **`DRV` dessiné en barre de niveau**, sans pictogramme propre.
5. **`DRV` suit les autres réglages du bus** : seul le patch de la
   partie 1 le pose au chargement.
6. **Capture de la page `BUS` du manuel non refaite** (`18c-bus.md`).

### Hors périmètre

- Choix du type de saturation du bus, filtre avant ou après.
- Niveau global par effet d'envoi (question 40 de `SPEC.md`).
- Gain de sortie de l'hôte réglable dans la fenêtre ou depuis la MK2.
- Choix du type d'une case d'effet depuis la MK2 (explication 2 du
  diagnostic), à cadrer dans la slice 21 si elle se confirme.
- Remise à niveau des 103 patchs par la clé `level`.

## Slice 23 : page des macros des deux parties (cadrée et arbitrée le 2026-12-28 : propositions 1 à 9 confirmées ; 23.A et 23.B codées, v0.75.0, jamais essayée)

Exemple visé : la MK2 entre en mode SCENE, ses écrans montrent la page
`PERF`. L'encodeur 1 ouvre le filtre de `acid/core` en partie 1
(macro 1, « ton »), l'encodeur 8 pousse la réverbe de `lead/stab-rave`
en partie 2 (macro 4, « espace »), sans changer de partie.

Demande de l'utilisateur du 2026-12-28 : une page de macros très
accessible, la première du mode SCENE, avec les macros des deux voies.
Les gestes de la MK2 sont dans `mr-brain/ARBITRAGES.md`, « Slice 37 ».

### Ce qui existe

- Les macros sont des paramètres du patch (`macro1` à `macro8`, de 0 à
  1), sources des routes. Les 103 patchs livrés portent les macros 1 à
  4, au même rôle par rang (ton, mordant, mouvement, espace ; `SPEC.md`,
  « Macros des patchs livrés »).
- Aucune page ne les montre, aucune commande MIDI ne les règle.
- Les pages de la façade ne règlent que la partie visée.

### Arbitré par l'utilisateur le 2026-12-28

- **4 + 4** : encodeurs 1 à 4, macros 1 à 4 de la partie 1 ; encodeurs
  5 à 8, macros 1 à 4 de la partie 2. Les macros 5 à 8 ne sont pas sur
  cette page.
- **Page d'arrivée du mode SCENE** : les 8 boutons d'écran gardent
  leurs 8 zones.

### Découpage

| Sous-slice | Contenu |
|---|---|
| 23.A | page `PERF` à deux parties dans la façade et la fenêtre |
| 23.B | commande de la MK2 (CC 108) et écrans rendus à `mr-brain` |
| 23.C | manuel et `SPEC.md` |

### Propositions (toutes confirmées le 2026-12-28)

1. **Une page `PERF`, hors des zones** : elle ne dépend pas de la
   partie visée. Écran gauche, bandeau `P1` et le nom du patch de la
   partie 1, cases `M1` à `M4` ; écran droit, `P2` et son patch, cases
   `M1` à `M4`.
2. **Nom des cases** : `TON`, `BITE`, `MOVE`, `SPACE` sous chaque
   barre, d'après le rôle par rang des patchs livrés. Un patch qui ne
   suit pas la convention (`bass/wobble`, `fx/sirene`) garde ces noms :
   pas de nom de macro dans le patch pour l'instant.
3. **Dessin** : une barre de niveau par macro, valeur de 0 à 127.
4. **Partie 2 éteinte** : écran droit vide, encodeurs 5 à 8 sans effet.
5. **Macro sans route** dans le patch : case dessinée vide, l'encodeur
   ne règle rien (comme une route libre de la page `MOD`).
6. **Commande** : CC 108 du canal 16, valeur 127 = afficher `PERF`.
   Un CC de zone (103) ou de page (104) la quitte. Les CC d'encodeur
   (16 à 39) règlent les macros tant qu'elle est affichée.
7. **Dans la fenêtre du Mac** : touche `P` pour l'afficher, sans module
   au schéma.
8. **La valeur d'une macro reste un paramètre du patch** : elle est
   sauvée avec lui, et un changement de patch la reprend du fichier. Un
   patch livré repart donc à 0.
9. **Gestes de page** (défaut, état sauvé, hasard) : défaut et état
   sauvé agissent sur les 8 cases ; pas de hasard sur `PERF`.

### État de la slice 23 (23.A et 23.B codées le 2026-12-28, v0.75.0, 396 tests verts, jamais essayée)

Demande de l'utilisateur en confirmant : la ligne du haut des écrans a
la place de nommer les boutons d'écran. Fait sur `PERF` : `OP MTRX SRC
FILT` à gauche, `AMP ENV LFO FX` à droite, une zone par bouton. Choix
posés en codant, à confirmer à l'essai :

1. **Les zones ne sont nommées que sur `PERF`.** Les autres pages
   gardent leur bandeau (module à gauche, parties à droite) ; les y
   nommer aussi est à cadrer si l'essai le demande.
2. **Le bandeau `P1` / `P2` descend d'une ligne** sur `PERF`, sous un
   trait : « P1 NOM » à gauche de chaque écran, sans vidéo inverse.
3. **Pas d'un encodeur** : 1 / 127 par pas reçu, accéléré ou fin ; les
   pas bruts (CC 16 à 23) sont ignorés sur `PERF`.
4. **L'état « `PERF` affichée » est tenu par la fenêtre**, pas par la
   façade : pas de module `PERF` au schéma, pas de valeurs jouées sur
   la page.
5. **Gestes de page** (proposition 9) non codés : défaut et état sauvé
   n'agissent pas sur `PERF`.
6. **Liste des patchs (BROWSE tenu)** : elle prend l'écran gauche
   par-dessus `PERF`, comme sur les autres pages.

Reste 23.C : le manuel des macros (`19-modulation.md`, en cours de
modification par une autre session le 2026-12-28) ; `04-app-mac.md` et
la table des CC de `SPEC.md` sont à jour.

### Hors périmètre

- Macros 5 à 8 sur la MK2, nom de macro porté par le patch.
- Macros bougées par les verrous `VAL1` à `VAL8` de la DT2 (21.B).
- Valeur des macros gardée par pattern ou par projet (21.C).

## Slice 24 : filtre pied / largeur en deuxième page du filtre (cadrée le 2026-12-28, propositions confirmées, 24.A à 24.C codées le 2026-12-28 en v0.76.0, 24.D en v0.77.0, jamais écoutée)

Exemple visé : `pad/nuee` joue, page `FILTER1`. La flèche de page mène à
la page 2 ; l'encodeur 1 (`BASE`) monte et retire le grave de la nappe,
l'encodeur 2 (`WDTH`) descend et il ne reste qu'une bande étroite, qui
se déplace quand on tourne `BASE`. Le filtre à types de la page 1 (ici
un passe-bas) continue de travailler derrière.

Demande de l'utilisateur du 2026-12-28, après le réalignement de la
page `FILTERn` sur la rangée des Elektron (`CUT RES TYP ENV`, v0.75.1) :
« dans Elektron il y a une deuxième page de filtre qui fait un filtre de
bande ».

### Ce qui existe

- **Sur le Digitone II** (`DIGITONE.md`) : la chaîne d'une track est
  `machine SYN -> overdrive -> filtre base-width -> machine FLTR ->
  ampli`. Le pied / largeur est commun à toutes les machines et placé
  avant le filtre à types. Son dessin : un trapèze dans un cadre, étalé
  sur les deux cases `BASE WDTH`. Le reste de la page 2 n'est pas
  relevé dans `DIGITONE.md`.
- **Dans la voix de miss-tables** : deux filtres à types (`FILTER1`,
  `FILTER2`, en série ou en parallèle), aucun pied / largeur.
- **Dans la machine `FM DRUM`** (`engine/blocks/FmDrum.cpp`) : un pied /
  largeur sur le bruit et le transitoire, fait d'un passe-haut à `BASE`
  (20 Hz x 1000^base, plafonné à 18 kHz) puis d'un passe-bas `WDTH`
  x 10 octaves plus haut (plafonné à 20 kHz). `WDTH` étroit : un pic ;
  `BASE` à 0 : un passe-bas.
- **Pages** : le bouton d'écran 4 fait défiler `FILTER1`, `FILTER2`, le
  résonateur. Une page de filtre n'a qu'une page.

### Propositions, à confirmer

1. **Un pied / largeur par voix**, en stéréo, placé avant les filtres à
   types, comme sur le Digitone. Autre choix écarté dans cette
   proposition : un par filtre (deux blocs, deux pages 2). OK
2. **En parallèle** (`filter.routing` = `PAR`) : il passe avant le
   partage, donc sur ce qui va au filtre 1 comme sur ce qui va au
   filtre 2. La source (`SRC`) le traverse comme les opérateurs. OK
3. **Deux réglages** : `filter.base` et `filter.width`, de 0 à 1,
   affichés de 0 à 127. Mêmes courbes que dans `FM DRUM` : pied à
   20 Hz x 1000^base, haut de bande `width` x 10 octaves au-dessus.
   Pente : 12 dB par octave de chaque côté, sans résonance. OK
4. **Neutre par défaut** : `base` à 0 et `width` à 1. Dans cet état le
   bloc est sauté (pas de calcul, pas de déphasage) : les patchs
   existants sonnent à l'identique, à l'octet. OK
5. **Code** : la paire passe-haut / passe-bas de `FmDrum.cpp` sort dans
   un bloc partagé, que la voix et `FM DRUM` appellent tous deux. Le
   son de `FM DRUM` ne change pas. OK
6. **Page** : une page 2 de `FILTER1`, atteinte par les flèches de page.
   `BASE` et `WDTH` en cases 1 et 2, sous un seul dessin large (le
   trapèze dans son cadre). La page 2 n'existe que sur `FILTER1` : le
   bloc est unique. OK
7. **`KEY` et `ROUT` migrent en page 2** (cases 7 et 8), si le relevé
   de la page 2 des Elektron le confirme. La page 1 deviendrait
   `CUT RES TYP ENV` / `MRPH DRV` et deux cases libres. À défaut de
   relevé : `KEY` et `ROUT` restent en page 1, la page 2 ne porte que
   `BASE WDTH`. OK 
8. **Modulation** : `filter.base` et `filter.width` sont des
   destinations de route comme les autres réglages continus. Une
   macro peut donc resserrer la bande. OK
9. **Depuis la MK2** : rien à coder dans `mr-brain`, les flèches de
   page et les encodeurs relatifs de la 21.A suffisent. OK
10. **miss-match** : deux réglages de plus dans la table. L'empreinte
    des `params` relevée par `miss-match` ne change pas tant qu'aucun
    patch ne les cite ; la table lue par `--params` change, à signaler
    avant de rebâtir `miss-tables-render` pendant un entraînement. OK

### Relevé du 2026-12-28 (manuel du Digitone II, OS 1.12, section 11.6 « FLTR PAGE 2 »)

- **Cases de la page 2**, lues sur la capture d'écran du manuel :
  `DEL` – – `KEY.T` en haut, `BASE WDTH BW.RT RSET` en bas. `BASE` et
  `WDTH` sont en cases 5 et 6, sous un seul trapèze.
- **`DEL`** : retard avant l'attaque de l'enveloppe du filtre.
  **`KEY.T`** : suivi de clavier de la coupure. **`BW.RT`** : le
  base-width avant (`PRE`) ou après (`POST`) le filtre à types.
  **`RSET`** : l'enveloppe du filtre repart de zéro à chaque note
  (`ON`) ou continue (`OFF`). `DEL`, `KEY.T` et `RSET` ne touchent que
  le filtre de la page 1.
- **Le base-width** : « un passe-haut et un passe-bas en tandem ».
  `BASE` à 0 : passe-bas ; `WDTH` à 127 : passe-haut ; `WDTH` à 0 :
  passe-bande ; `BASE` 0 et `WDTH` 127 : sans effet.
- **Pente** : non publiée dans ce manuel.
- **Pas de routage série / parallèle** sur le Digitone II (un seul
  filtre à types par voix) : `ROUT` n'y a pas d'équivalent exact.

### Arbitré par l'utilisateur le 2026-12-28

- Les propositions 1 à 10 sont confirmées (« OK » posé sur chacune,
  puis « ok pour la slice 24 »).
- **Places de la page 2** : question posée après le relevé, qui
  contredit les cases des propositions 6 (`BASE WDTH` en cases 1 et 2)
  et 7 (`KEY ROUT` en cases 7 et 8). Réponse : « comme elektron sans
  vide si possible ». Codé : – – – `KEY` / `BASE WDTH ROUT` –, chaque
  case à la place de son équivalent du Digitone (`ROUT` à la place de
  `BW.RT`, l'autre routage). La page 1 de `FILTER1` devient
  `CUT RES TYP ENV` / `MRPH DRV` – –.
- **« Sans vide » : pas fait, à cadrer.** Remplir les cases 1 et 8
  comme sur le Digitone demande `DEL` et `RSET`, deux fonctions de
  l'enveloppe 1 que le moteur n'a pas ; `BW.RT` (pied / largeur après
  les filtres) n'existe pas non plus. Aucune des trois n'était dans
  le cadrage : rien de codé, sous-slice 24.D à cadrer si l'utilisateur
  les veut. Les cases 2 et 3 sont vides sur le Digitone aussi.

### État de la slice (2026-12-28, v0.76.0)

- **24.A, moteur.** `engine/BaseWidth.h` porte la paire passe-haut /
  passe-bas sortie de `FmDrum.cpp`. `filter.base` et `filter.width`
  sont ajoutés en fin de table (les indices des autres réglages ne
  bougent pas). `Voice::shapeBand`, appelée par `Synth::renderPart`
  après la source et avant la banque de filtres, travaille sur les
  entrées de filtre de la voix ; en série, l'entrée 2 est versée dans
  l'entrée 1 pour ne filtrer qu'une fois. L'état repart de zéro à une
  note neuve et à la sortie de l'état neutre.
- **Vérifié** : les 200 patchs de `patches/` rendus avant et après par
  `miss-tables-render`, 200 fichiers identiques à l'octet (`cmp`) ;
  les patchs à `FM DRUM` en font partie. Trois tests de moteur (le
  pied retire le grave, la largeur l'aigu, série et parallèle au même
  niveau, une macro resserre la bande par une route).
- **24.B, page.** `FILTER1B` dans le module `FILTER`, entre `FILTER1`
  et `FILTER2`. Le dessin large est le trapèze de `FM DRUM`
  (`drawBand`). Le nom n'a pas d'espace pour rester citable dans
  `manual/img/icones.txt`.
- **Conséquence non cadrée** : le bouton d'écran `FILTER` parcourt les
  pages du module, il passe donc par `FILTER1B` (quatre appuis pour un
  tour au lieu de trois).
- **Conséquence sur un test** : la dernière destination de `FILTER1`
  dans le choix d'une route est `filter.width`, plus `filter1.key`.
- **24.C, documents.** Manuel (`16-filtres.md`, image de la page 2),
  `SPEC.md` (« Filtres », table des pages).
- **Non fait** : aucune écoute, aucun essai dans la fenêtre ni depuis
  la MK2. Les routes vers `base` et `width` avancent par bloc
  (1,3 ms) : un balayage rapide peut faire des marches, à juger à
  l'oreille.
- **miss-match** (proposition 10) : la table lue par `--params` a deux
  lignes de plus, et `miss-tables-render` a été rebâti le 2026-12-28
  (aucun entraînement ne tournait).

### 24.D : `DEL`, `RSET` et `BW.RT`, la page 2 sans case vide (cadrée le 2026-12-28, propositions D1 à D12 confirmées, codée le 2026-12-28, v0.77.0, jamais écoutée)

Exemple visé : `acid/core` joue en `MONO`, page `FILTER1B`. La page
est celle du Digitone II : `DEL` – – `KEY` / `BASE WDTH BWRT RSET`.
L'encodeur 1 (`DEL`) monte : le coup de filtre de chaque note arrive
en retard sur l'attaque du son. `RSET` passe sur `ON` : dans une ligne
liée, l'enveloppe du filtre repart de zéro à chaque note au lieu de
continuer d'où elle était. `BWRT` passe sur `POST` : la bande du pied
/ largeur se taille après le filtre résonant, elle rabote son
sifflement au lieu de le nourrir.

Demande : réponse de l'utilisateur « comme elektron sans vide si
possible » (2026-12-28), puis « oui » à la proposition de cadrer.

#### Ce qui existe

- **L'enveloppe du filtre est l'enveloppe libre 1** (`env1`) : elle
  ouvre les deux coupures par `filterN.env`, sans route, et reste une
  source de route comme les deux autres. `Adsr` (`engine/Envelope.h`)
  n'a pas de retard : attaque, chute, tenue, relâchement.
- **Reprise à la note** (`Voice::start`) : une voix libre part de zéro.
  Une voix qui sonne encore (`MONO` sans silence entre deux notes, voix
  volée) garde ses enveloppes où elles sont et remonte de là, pour ne
  pas cliquer. C'est le `RSET OFF` du Digitone, sans choix aujourd'hui.
  En `LEGATO`, une note liée ne relance aucune enveloppe.
- **Pied / largeur** : avant les filtres à types, sur les entrées de
  filtre de la voix (`Voice::shapeBand`). La banque de filtres sait
  déjà rendre chaque voix à part (`split`, pour le résonateur).
- **Page `FILTER1B`** : – – – `KEY` / `BASE WDTH ROUT` –. `ROUT` occupe
  la place de `BW.RT`.

#### Propositions, confirmées par l'utilisateur le 2026-12-28 (« ok je confirme »)

D1. **`DEL` : `env1.delay`**, en secondes, de 0 à 10 comme les autres
    durées d'enveloppe et avec la même courbe d'encodeur. Défaut 0.
    Pendant le retard l'enveloppe reste où elle est (zéro pour une voix
    libre), puis l'attaque part. Une note relâchée pendant le retard
    passe au relâchement sans avoir attaqué. Autre choix écarté dans
    cette proposition : une plage courte (0 à 2 s), plus fine à
    l'encodeur mais différente des autres durées.
D2. **Le retard vaut pour tout ce que `env1` pilote** : les deux
    coupures, l'accent, et les routes dont `env1` est la source. Sur le
    Digitone il ne touche que le filtre de la page 1 ; ici l'enveloppe
    est partagée, la séparer demanderait une quatrième enveloppe.
D3. **`env1` seule** reçoit un retard. Autre choix écarté dans cette
    proposition : `envN.delay` sur les trois enveloppes libres, avec
    une case sur les pages `ENV1` à `ENV3` (elles ont quatre cases
    vides).
D4. **`RSET` : `env1.reset`**, `OFF` ou `ON`. `OFF` (défaut) : le
    comportement d'aujourd'hui, l'enveloppe remonte d'où elle est quand
    la note reprend une voix qui sonne. `ON` : elle repart de zéro à
    chaque note. Le défaut du Digitone est `ON` ; il est `OFF` ici pour
    que les patchs existants sonnent à l'identique.
D5. **Portée de `RSET`** : il ne change quelque chose que lorsqu'une
    note reprend une voix qui sonne (`MONO`, voix volée). En `POLY`
    avec des voix libres, les deux positions sonnent pareil. En
    `LEGATO`, une note liée ne relance toujours rien, `RSET ON`
    compris. Le saut de coupure que fait `ON` peut cliquer sur un
    filtre résonant : c'est l'effet attendu, celui du Digitone, pas
    lissé.
D6. **`BW.RT` : `filter.bw`**, `PRE` (défaut, l'état d'aujourd'hui) ou
    `POST`. En `POST` le pied / largeur passe après les deux filtres à
    types et l'ampli de la voix, avant le résonateur. En `PAR` il
    travaille alors sur la somme des deux filtres.
D7. **Coût de `POST`** : la banque rend chaque voix à part (le chemin
    `split` du résonateur) au lieu de sommer par groupes de 4. Mesure
    au banc à faire en codant ; `PRE` et l'état neutre ne coûtent rien
    de plus qu'aujourd'hui.
D8. **Table** : les trois réglages en fin de table, les indices des
    autres ne bougent pas. `env1.reset` et `filter.bw` sont à choix,
    donc ni dans les scènes ni destinations de route. `env1.delay` est
    une durée lue à la note : pas une destination, comme `attack`,
    `decay` et `release`.
D9. **Page `FILTER1B`** : `DEL` – – `KEY` / `BASE WDTH BWRT RSET`,
    case pour case la page du Digitone II. `BWRT` sans point : un nom
    de case tient en 4 signes.
D10. **`ROUT` revient en page 1 de `FILTER1`, case 8**, où il était
    avant la 24.B et où `FILTER2` le garde. Page 1 : `CUT RES TYP ENV`
    / `MRPH DRV` – `ROUT`. Autre choix écarté dans cette proposition :
    `ROUT` en case 2 ou 3 de la page 2, vides sur le Digitone.
D11. **Dessins**, ceux de la capture du manuel : `DEL`, un cadre où
    la courbe reste à plat puis monte, le plat s'allonge avec la
    valeur ; `BWRT`, le mot sur deux lignes (`PRE FLTR`, `POST FLTR`) ;
    `RSET`, la pilule d'interrupteur déjà dessinée pour `PHS`.
D12. **Hors `miss-tables`** : rien à coder dans `mr-brain`. La table
    lue par `miss-match` (`--params`) gagne trois lignes, à signaler
    avant de rebâtir `miss-tables-render` pendant un entraînement.

Cases qui restent vides après la 24.D : 2 et 3 de la page 2 (vides
sur le Digitone aussi), 7 de la page 1.

#### Découpage proposé

| Sous-slice | Contenu | Vérification |
|---|---|---|
| 24.D1 | `env1.delay` : étape de retard dans `Adsr`, lue à la note | rendus des patchs existants identiques à l'octet ; test : le pic de coupure recule de la durée réglée ; relâchement pendant le retard |
| 24.D2 | `env1.reset` | rendus identiques ; test en `MONO` : `ON` repart de zéro, `OFF` continue |
| 24.D3 | `filter.bw` : pied / largeur après les filtres en `POST` | rendus identiques ; test : en `POST` le sifflement d'un filtre résonant hors bande est retiré, en `PRE` il reste ; coût au banc |
| 24.D4 | page `FILTER1B` complète, `ROUT` en page 1, trois dessins ; manuel et `SPEC.md` | tests de page ; image du manuel rejouée ; essai dans la fenêtre |

#### État de la 24.D (2026-12-28, v0.77.0)

- **24.D1** : `Adsr::gate` prend un nombre d'échantillons d'attente ;
  `Voice::start` le donne à l'enveloppe 1 seule (`env1.delay` x
  fréquence). Pendant l'attente, l'étape lue par les curseurs
  d'enveloppe est déjà « montée ».
- **24.D2** : `Voice::start` remet l'enveloppe 1 à zéro quand
  `env1.reset` est sur `ON`, même sur une voix qui sonne.
- **24.D3** : en `POST`, `Synth::renderPart` demande à la banque le
  rendu voix par voix (`split`), `Voice::shapeBandOut` filtre la sortie
  de la voix, puis les voix sont mélangées (ou confiées au résonateur).
  Si aucune voix n'a de bande à tailler, le chemin habituel est gardé.
  Passer de `PRE` à `POST` pendant une note garde l'état du filtre :
  un à-coup est possible, non mesuré.
- **Mesure du banc sur le Mac** (D7 ; 16 voix, `STACK FB` dans un
  `LP Fat24`, moyenne par bloc de 1 333 µs, 1 s par situation) : sans
  pied / largeur 33, 63 et 126 µs en x1, x2, x4 ; `PRE` 42, 82 et
  163 µs ; `POST` 41, 79 et 156 µs. Le pied / largeur coûte donc
  42 - 33 = 9 µs, 82 - 63 = 19 µs et 163 - 126 = 37 µs ; `POST` n'est
  pas plus cher que `PRE`. Deux situations ajoutées au banc (`BW PRE`,
  `BW POST`).
- **24.D4** : page `FILTER1B` complète, `ROUT` en case 8 de la page 1,
  trois dessins (`DEL` : plat puis montée ; `BWRT` : `PRE FLTR` /
  `POST FLTR` sur deux lignes ; `RSET` : pilule d'interrupteur).
- **Vérifié** : 405 tests verts ; les patchs de `patches/` rendus
  avant la slice et après la 24.D sont identiques à l'octet (200
  fichiers ; `lead/flute`, modifié entre-temps par une autre session,
  recomparé sur le même fichier). Cinq tests ajoutés : retard dans
  `Adsr`, retard sur l'enveloppe 1 seule, reprise `ON` / `OFF`, `POST`
  retire l'harmonique 3 née du `drive`, dessins des trois cases.
- **Non fait** : aucune écoute, aucun essai dans la fenêtre ni depuis
  la MK2 ; le clic de `RSET ON` et l'à-coup `PRE` / `POST` restent à
  juger à l'oreille.

#### Hors périmètre de la 24.D

- Retard et reprise sur l'enveloppe d'ampli et sur celles des
  opérateurs.
- Une enveloppe réservée au filtre, distincte de `env1`.
- Lissage du saut de `RSET ON`.

### À relever avant de coder (fait, voir le relevé ci-dessus)

- Le contenu exact de la page 2 du filtre sur le Digitone II et la
  Digitakt II (cases autres que `BASE` et `WDTH`), dans le manuel
  Elektron ; il tranche la proposition 7.
- La pente réelle du pied / largeur des Elektron, si elle est publiée.

### Découpage proposé

| Sous-slice | Contenu | Vérification |
|---|---|---|
| 24.A | bloc partagé pied / largeur sorti de `FmDrum.cpp` ; `filter.base` et `filter.width` dans la table ; le bloc dans la voix, sauté à l'état neutre | rendus des patchs existants identiques à l'octet ; un rendu `essais/` où la bande se resserre ; tests de `FM DRUM` inchangés |
| 24.B | page 2 de `FILTER1` : cases, dessin large du trapèze, flèches de page | test de la page ; essai dans la fenêtre |
| 24.C | manuel (`16-filtres.md`, image de la page), `SPEC.md` (« Filtres », table des pages) | |

### Hors périmètre

- Overdrive par voix avant le filtre (le maillon d'avant sur le
  Digitone) : `filterN.drive` et la case `DIST` en tiennent lieu.
- Résonance ou pente au choix sur le pied / largeur.
- Un pied / largeur par filtre.

## Slice 25 : `Ctrl` + encodeur depuis la MK2 (bouton arbitré le 2026-12-28, codée le 2026-12-28, v0.78.0, 405 tests verts, jamais essayée)

Exemple visé : mode SCENE, bouton d'écran 8, la page `FX` et ses
8 cases. CONTROL tenu, encodeur 3 tourné d'un cran : la case 3 passe de
`OFF` à `FILT`, puis `KILL`, `LOFI`… CONTROL relâché, le même encodeur
dose l'effet.

Demande de l'utilisateur du 2026-12-28 : poser un effet depuis la MK2,
ce qui ne se faisait qu'au clavier du Mac (`Ctrl` + encodeur). Le côté
MK2 est dans `mr-brain/ARBITRAGES.md`, « Slice 38 ».

**Arbitré par l'utilisateur le 2026-12-28** : le bouton tenu est
CONTROL (sans rôle jusque-là), choisi sur sa place, à gauche des
écrans, au-dessus de BROWSE.

**Codé, sans proposition à part** (à confirmer à l'essai) :

1. **Une quatrième plage de CC d'encodeur**, 40 à 47 du canal 16,
   relative comme les trois autres, en pas bruts. `host/Remote.h` la
   rend en `Scale::alt` ; la fenêtre appelle `Facade::turn` avec `alt`,
   le drapeau de `Ctrl` au clavier.
2. **Tout ce que `Ctrl` + encodeur fait au clavier vient avec** : effet
   d'une case `FX`, dossier de tables sur `TBL`, octave sur `TUNE` et
   `PIT`, source d'une route de la matrice. Rien d'ajouté à la façade.
3. **Un cran tous les 64 pas** : 1 024 / 64 = 16 effets par tour
   d'encodeur de la MK2, sans accélération.
4. **Page `PERF`** : sans effet, une macro n'a rien d'autre à porter.
5. **Hors périmètre** : `Ctrl` + `Alt` + encodeur (destination et
   module voisin d'une route de la matrice), remise d'une page à l'état
   sauvé, tirage au hasard, sauvegarde du patch (`Cmd` + `S`) : toujours
   au clavier du Mac. Un effet posé depuis la MK2 n'est donc gardé que
   si le patch est sauvé au Mac.

## Slice 26 : une case = un effet, une page par effet (cadrée le 2026-12-28, 7 points arbitrés et 7 propositions confirmées le 2026-12-29 ; les 4 questions tranchées le 2026-12-29 ; propositions 1 à 7 des pages de réglages confirmées le même jour ; 26.A à 26.C codées le 2026-12-29, 26.D : migration et manuel faits ; 26.E codée le 2026-12-29)

Exemple visé : page `FX`, CONTROL tenu, l'encodeur 3 pose `COMB` dans la
case 3. CONTROL relâché, l'encodeur monte de 0 à 60 : le peigne sonne
tout de suite, accordé sur fa 2, sa note par défaut. Flèche bas : page
`FX.COMB`, la case `NOTE` passe à la# 2. Sauver écrit dans le patch
`"fx3.type": "COMB"`, `"fx3.value": 0.6` et `"fx.comb.note": 10` ; un
peigne laissé sur fa 2 n'écrit pas la troisième ligne.

Demande de l'utilisateur du 2026-12-28, pour `miss-tables` et
`miss-track` : faire comme le delay des Elektron, un seul potard qui
donne le niveau de l'effet (0 = pas d'effet) et une autre page qui le
configure, avec des défauts.

D'où on part : une case tient un paramètre. Le principal (`COMB`) met
l'effet en circuit, son second (`COMB2`) occupe une autre case ; les
autres réglages sont hors case (`fx.filt.res`, les six `fx.dist.*`...),
sur les pages `FX2` et `FX.DIST`. Relevé du jour sur les 215 patchs :
40 portent un second dans une case (`DIST2` 30 fois, `NOISE2` 3,
`CHOR2` 2, `FLNG2` 2, `LFO2`, `GATE2`, `COMB2` 1 fois chacun), une seule
route vise un second (`keys/orgue`, `macro3` vers `CHOR2`), aucun patch
n'a ses 8 cases pleines.

**Arbitré par l'utilisateur le 2026-12-28 :**

1. **Les seconds sortent des cases.** Une case = un effet = son niveau,
   0 pour hors circuit. Tous les autres réglages vont sur la page de
   l'effet.
2. **Les réglages de page vivent dans le patch**, et seulement ceux qui
   s'écartent du défaut. Les défauts sont ceux de `libs/fx`.
3. **Même modèle dans `miss-track`** : page par effet aux 8 encodeurs à
   la place du menu `FX`, réglages par projet (son SPEC.md,
   « Slice 15 »).
4. **Ordre** : cadrage commun, code de `miss-tables` d'abord.
5. **Plus de deux réglages par effet, dans un menu à part** (arbitré le
   2026-12-29), comme les pages SEND FX des Elektron (`[FUNC]` +
   `[FX]`, puis haut / bas) : SHIFT + bouton `FX`, une page par effet
   de la chaîne. Les pages de réglages ne sont donc pas dans le module
   `FX`, qui ne garde que les 8 cases.
6. **Delay, réverbe et chorus reprennent tous les réglages des
   Elektron** (arbitré le 2026-12-29).
7. **Tous les réglages de chaque effet sont à écrire** (arbitré le
   2026-12-29) : la table ci-dessous les donne page par page.

Confirmé par l'utilisateur le 2026-12-29 (propositions du premier
cadrage, numéros d'origine) :

- (1) **Le niveau reste le principal d'aujourd'hui**, pas un dosage
  sec / traité ajouté partout : drive pour `DIST`, réinjection pour
  `COMB`, coupure bipolaire pour `FILT`.
- (2) **Écriture des réglages** : un réglage à crans par son nom
  (`"fx.dist.type": "DIODE"`, `"fx.gate.div": "1/8"`), la note du
  peigne en demi-tons au-dessus de do 2 (0 à 36).
- (7) **Écriture au plus court** : Sauver n'écrit un réglage de page
  que s'il diffère du défaut, et retire la ligne quand il y revient.
- (8) **Lecture des anciens patchs** : une case `COMB2`, `DIST2`... est
  encore lue et convertie au chargement vers son réglage de page ; la
  case est libérée.
- (9) **Migration des 40 patchs** par un script rejouable, hors
  entraînement de `miss-match` (elle change leur empreinte `params`).
  Les cases restantes ne sont pas resserrées.
- (10) **Une route peut viser un réglage de page**. La route de
  `keys/orgue` vers `CHOR2` devient une route vers la vitesse du
  chorus. Règle le constat du 2026-12-28 sur `fx.dist.freq` et
  `fx.dist.bias`.
- (11) **Vignettes** des seconds reprises sur leur page.

Les propositions 3, 4, 5 et 12 du premier cadrage tombent avec
l'arbitrage 5 ; la 6 (bus dans le patch) est reprise plus bas.

### Pages de réglages (proposées et confirmées le 2026-12-29)

Une page = 8 cases, 4 par écran. Colonne « État » : *en service* (le
réglage existe), *case* (c'était un second), *constante* (valeur figée
dans `libs/fx`, à ouvrir), *à écrire* (traitement qui n'existe pas).

**Delay, réverbe, chorus : case pour case les pages des Elektron.**
Delay et réverbe relus dans la fiche
`digitakt/kb/fiches/3-sons-transitions/06-send-fx-compresseur.md` ; le
chorus est cité de mémoire d'après le Digitone, à vérifier sur son
manuel avant de coder.

| Page | Écran gauche | Écran droit |
|---|---|---|
| `FX.DLY` | `TIME` `X` `WID` `FDBK` | `HPF` `LPF` `REV` `VOL` |
| `FX.REV` | `PRE` `DEC` `FREQ` `GAIN` | `HPF` `LPF` – `VOL` |
| `FX.CHOR` | `DEP` `SPD` `HPF` `WID` | `DEL` `REV` – `VOL` |

| Case | Rôle | État | Défaut |
|---|---|---|---|
| `FX.DLY` `TIME` | temps en 128es de mesure, de 1 à 128 | en service, 4 valeurs aujourd'hui | 24 (3/16 de mesure : 128 x 3 / 16 = 24) |
| `X` | ping-pong, oui / non | à écrire | non |
| `WID` | largeur stéréo, -64 à 63 | à écrire | 0 |
| `FDBK` | réinjection | en service | 0,5 |
| `HPF`, `LPF` | filtres dans la boucle | à écrire ; `HPF` remplace `lowcut` côté delay | hors circuit |
| `REV` | envoi des échos à la réverbe | à écrire : aujourd'hui les échos suivent l'envoi `REV` de la partie | à arbitrer (question 2) |
| `VOL` | niveau du retour | constante (plein niveau) | plein |
| `FX.REV` `PRE` | pré-délai | à écrire | 0 |
| `DEC` | durée, de 0,3 à 12 s | en service (`reverb.time`) | 3 s |
| `FREQ`, `GAIN` | étagère : amorti des aigus de la queue | à écrire | neutre |
| `HPF`, `LPF` | filtres de l'entrée | à écrire ; `HPF` remplace `lowcut` côté réverbe | hors circuit |
| `VOL` | niveau du retour | constante (0,27) | 0,27 |
| `FX.CHOR` `DEP` | profondeur | constante (4 ms autour de 12 ms), liée au niveau aujourd'hui | 4 ms |
| `SPD` | vitesse, de 0,1 à 5 Hz | case (`CHOR2`) | 0,6 Hz |
| `HPF` | le grave reste sec en dessous | constante (150 Hz) | 150 Hz |
| `WID` | largeur stéréo | constante (droite décalée d'un quart de tour) | celle d'aujourd'hui |
| `DEL`, `REV` | envois du chorus au delay et à la réverbe | à écrire | 0 |
| `VOL` | niveau des voix | constante (moitié sec, moitié voix à fond) | celui d'aujourd'hui |

**Les autres effets** (rien à reprendre des Elektron, cases rangées
par nous) :

| Page | Écran gauche | Écran droit |
|---|---|---|
| `FX.FILT` | `RES` – – – | – – – – |
| `FX.COMB` | `NOTE` `FMAX` – – | – – – – |
| `FX.NOISE` | `TYP` `RES` `LOW` `HIGH` | `RISE` – – `LVL` |
| `FX.DIST` | `TYP` `BIAS` – `MIX` | `FLT` `SHP` `FREQ` `RES` |
| `FX.GATE` | `DIV` `OPEN` `EDGE` – | – – – – |
| `FX.DROP` | `MAX` `EDGE` – – | – – – – |
| `FX.FLNG` | `RATE` `FBK` `LONG` `SHRT` | `FHPF` – – `MIX` |
| `FX.LFO` | `RATE` `WAVE` `RCH` – | – – – – |

| Case | Rôle | État | Défaut |
|---|---|---|---|
| `FX.FILT` `RES` | résonance | en service (`fx.filt.res`) | 0,2 |
| `FX.COMB` `NOTE` | note, de do 2 à do 5 | case (`COMB2`) | fa 2 |
| `FMAX` | réinjection à fond de course | constante | 0,97 |
| `FX.NOISE` `TYP` | forme, 8 crans | case (`NOISE2`) | `UP` |
| `RES` | Q des filtres, de 0,5 à 16 | en service (`fx.noise.res`) | 4 |
| `LOW`, `HIGH` | bornes de la course de la coupure | constantes | 200 Hz, 12 kHz |
| `RISE` | montée du niveau des formes filtrées | constante | 18 dB |
| `LVL` | niveau du souffle | en service (`fx.noise.level`) | 0,25 |
| `FX.DIST` `TYP` | forme, 12 crans | case (`DIST2`) | `TUBE` |
| `BIAS` `MIX` `FLT` `SHP` `FREQ` `RES` | les six `fx.dist.*` | en service | inchangés |
| `FX.GATE` `DIV` | division, 5 crans | case (`GATE2`) | 3/16 |
| `OPEN` | part de la division où la porte est ouverte | constante | 0,25 |
| `EDGE` | lissage des bords | constante, commune à `DROP` | 1,5 ms |
| `FX.DROP` `MAX` | part de trous à fond de course | constante | 90 % |
| `FX.FLNG` `RATE` | durée du balayage, 6 crans | case (`FLNG2`) | 4 mesures |
| `FBK` | réinjection à fond | en service (`fx.flng.feedback`) | 0,6 |
| `LONG`, `SHRT` | retard à l'origine et à mi-balayage | constantes | 6 ms, 0,3 ms |
| `FHPF` | la réinjection ne reprend que ce qui est au-dessus | constante | 150 Hz |
| `MIX` | part du signal retardé à fond | constante | 0,5 |
| `FX.LFO` `RATE` | période, 8 crans | case (`LFO2`) | 1 mesure |
| `WAVE` | forme | en service (`fx.lfo.wave`) | `TRI` |
| `RCH` | portée à fond, en part de la course de la cible | constante | 0,5 |

`KILL`, `LOFI` et `GAIN` n'ont pas de page : `KILL` et `GAIN` n'ont
qu'un niveau, la course de `LOFI` enchaîne saturation puis réduction
par une loi faite d'un bloc (`libs/fx/Lofi.cpp`), sans constante à
ouvrir telle quelle. Soit 11 pages au plus, 8 au pire dans une partie.

Hors page, à garder : `delay.rise` et `bus.drive`, qui n'ont pas de
place sur les pages des Elektron (question 3).

**Propositions, confirmées par l'utilisateur le 2026-12-29 :**

1. **Parcours** : SHIFT + bouton `FX` ouvre la page du premier effet
   réglable de la chaîne ; haut / bas passe au suivant, dans l'ordre
   des cases ; un effet sans page est sauté. Bouton `FX` seul : retour
   aux 8 cases.
2. **Noms des pages** `FX.DLY`, `FX.REV`, `FX.CHOR`... (écriture de
   l'utilisateur), et noms du patch en `fx.<effet>.<réglage>` ; delay
   et réverbe gardent l'objet `"bus"`.
3. **Plages** : celles des Elektron à l'écran (0 à 127, -64 à 63) ;
   dans le patch, l'unité réelle quand elle parle (Hz, s, ms, dB).
4. **Les défauts reproduisent le son d'aujourd'hui** : un patch qui ne
   cite aucun nouveau réglage sort au bit près comme avant (test de
   non-régression sur le rendu).
5. **Le bus reste dans le patch**, objet `"bus"`, écrit au plus court ;
   la cible « le bus passe dans le projet » du SPEC.md est retirée. Bus
   commun aux deux parties : règle actuelle gardée, le dernier patch
   chargé qui porte un objet `"bus"` le règle. **Révisé le 2026-12-29**
   (slice 28) : le code ne règle le bus que depuis la partie 1 ; règle
   nouvelle, un seul porteur fait foi, la partie 1 en cas de conflit.
6. **`mr-brain`** : SHIFT + bouton d'écran 8 est une commande nouvelle,
   à cadrer de son côté (slice à ouvrir dans son journal).
7. **Clavier du Mac** : la touche qui tient lieu de SHIFT + `FX` est à
   choisir en codant 26.B.

**Tranché par l'utilisateur le 2026-12-29** (les quatre questions du
cadrage) :

1. **Le chorus devient un envoi commun**, comme sur les Elektron : un
   seul chorus pour les deux parties, la case `CHOR` est le niveau
   d'envoi, ses cases `DEL`, `REV` et `VOL` dosent son retour.
   Condition posée : que la mise en commun économise du traitement, à
   mesurer au banc en 26.G (un chorus au lieu de deux). Conséquences :
   la place de la case `CHOR` dans la chaîne ne change plus rien au son,
   comme `DLY` et `REV` ; les 24 patchs qui portent `CHOR` sont à
   réécouter, un insert placé avant une saturation ne sonnera plus
   pareil.
2. **`REV` du delay à 0 par défaut** : les échos sortent secs. Les
   patchs qui ont les deux envois changent de son ; la proposition 4
   (rendu au bit près) ne vaut donc pas pour eux, ni pour ceux qui
   portent `CHOR`.
3. **Page `BUS` gardée, réduite à `RISE` et `DRV`**, dernière du
   parcours ; à juger à l'usage.
4. **Toutes les constantes sont ouvertes** : les 12 de la table
   (`FMAX`, `LOW`, `HIGH`, `RISE`, `OPEN`, `EDGE`, `MAX`, `LONG`,
   `SHRT`, `FHPF`, `MIX`, `RCH`).

**Ajouté par l'utilisateur le 2026-12-29** : les vignettes des effets
reprennent les pictogrammes des Elektron (lot 26.B). Révise la
proposition 11 du premier cadrage (« vignettes des seconds reprises
telles quelles ») là où un pictogramme Elektron existe.

### État de la 26.A (2026-12-29, codée, 409 tests verts, jamais écoutée)

- **Fait** : les 7 seconds sont des réglages du patch (`fx.comb.note`,
  `fx.chor.rate`, `fx.noise.type`, `fx.dist.type`, `fx.gate.div`,
  `fx.flng.rate`, `fx.lfo.rate`), `fxN.type` réduit à 14 valeurs,
  anciens patchs convertis au chargement et réécrits à la sauvegarde.
  Code : `engine/Effects`, `engine/blocks/Effects.cpp`, `engine/Params`,
  `engine/Patch.cpp`, `engine/Icons.cpp` ; `libs/fx` (`Chorus::updateHz`,
  `dist::names`).
- **Non-régression** (215 patchs, phrase de `miss-tables-render`,
  queue de 2 s) : 191 identiques à l'octet ; 22 patchs à `CHOR` à un
  pas de quantification près (-90 dBFS), parce que la vitesse du chorus
  est tenue en Hz sur un flottant ; `essais/fx-chorus` (-52 dBFS) et
  `keys/orgue` (-30 dBFS) portaient un `CHOR2` hors neutre. La
  proposition 4 (« au bit près ») n'est donc tenue qu'à -90 dBFS pour
  le chorus.
- **Choix faits en codant** : noms courts des types de `DIST` dans le
  patch, ceux des écrans (`LFOLD`, `SFOLD`, `ZSQ`, `SSHP`), pas les
  noms longs de la table du SPEC.md ; les nouveaux réglages sont en fin
  de table des paramètres ; `fx.comb.note` et `fx.chor.rate` sont
  continus (destinations de route possibles), les cinq autres à crans.
- **Perdu en route, attendu** : la case `LFO` ne module plus un second
  (plus de case à viser) ; dans `keys/orgue`, la route de `macro3` vers
  la vitesse du chorus est lue mais sans effet jusqu'à la 26.C.
- **Constantes ouvertes** (même jour) : `fx.comb.max`, `fx.noise.low`,
  `fx.noise.high`, `fx.noise.rise`, `fx.gate.open`, `fx.gate.edge`,
  `fx.drop.max`, `fx.flng.long`, `fx.flng.short`, `fx.flng.hpf`,
  `fx.flng.mix`, `fx.lfo.reach` ; plages et défauts dans le SPEC.md,
  § Effets. Les 215 patchs sortent identiques à l'octet. Choix faits en
  codant : `EDGE` est un seul réglage (`fx.gate.edge`) pour `GATE` et
  `DROP` ; les réglages en ms sont lus au millième de ms ; le retard
  long du flanger est borné entre le court et 10 ms (longueur de la
  ligne) ; `fx.noise.low` vaut aussi pour `BP`, dont le haut reste à
  8 kHz ; dans `libs/fx`, un réglage revient à son défaut à `prepare`.
- **Non fait** : façade et pages (26.B ; les pages `FX2` et `FXDIST`
  sont inchangées, les 7 réglages n'ont pas encore de case à l'écran),
  `manual/20-patch.md` (26.D), `miss-track` non reconstruit après la
  retouche de `libs/fx`.

### État de la 26.B (2026-12-29, codée, 414 tests verts, jamais essayée dans l'app)

- **Fait** : le module `FX` ne garde que ses 8 cases ; module `FXSET`,
  le menu des réglages, dont les pages suivent la chaîne du patch
  (`icon::effectPages`, `Facade::follow`) : une page par effet posé
  dans une case, dans l'ordre des cases, `KILL` / `LOFI` / `GAIN`
  sautés, un effet posé deux fois compté à sa première case, `BUS` en
  dernier. Onze pages `FX.<effet>` aux places de la table ci-dessus.
  Sauver écrit les réglages de page et le bus au plus court. Code :
  `engine/Icons`, `host/Facade`, `engine/Patch.cpp`
  (`param::isFxSetting`), `app/MainComponent.cpp`.
- **Vignettes** : seconds repris (`NOTE`, `TYP` de `NOISE` et de
  `DIST`, `SPD`) ; ailleurs le vocabulaire relevé sur le Digitone II
  (DIGITONE.md) : `feedback` pour `FDBK` / `FBK` / `FMAX`, `peak` pour
  `LOW` / `HIGH` / `FHPF`, `width` pour `RES` / `OPEN`, `mix` pour
  `MIX`, `fader` pour `RISE` / `RCH`, `decay` pour `EDGE`, `density`
  pour `MAX`, `dial` pour `LONG` / `SHRT`, cadre d'un nombre pour
  `DIV` / `RATE`, pilule pour `WAVE`. Les pages SEND FX des Elektron
  n'ont pas été relevées image par image : `TIME` garde le dessin des
  échos, `DEC` la queue de la réverbe.
- **Posé en codant, sans confirmation** :
  1. Clavier du Mac (proposition 7) : touche `X`, qui ouvre le menu et,
     de nouveau, revient aux 8 cases.
  2. MK2 : `mr-brain` n'envoie pas encore SHIFT + bouton d'écran 8
     (proposition 6). En attendant, l'appui répété du bouton 8 passe
     des 8 cases au menu, puis y revient ; depuis une autre zone, le
     bouton montre toujours les 8 cases. Aucun CC ajouté à
     `host/Remote.h` : la commande reste à cadrer côté `mr-brain`.
  3. `LCUT` reste sur la page `BUS` (`RISE DRV LCUT`) tant que delay et
     réverbe n'ont pas chacun leur `HPF` (26.E, 26.F) : un seul réglage
     ne peut pas tenir honnêtement les deux cases.
  4. `FX.DLY`, `FX.REV`, `FX.CHOR` ne portent que les réglages qui
     existent, à leur place finale (`TIME` – – `FDBK` ; – `DEC` ;
     – `SPD`). `TIME` et `FDBK` ne sont plus voisines : plus de dessin
     large des échos.
  5. `NOTE` du peigne : un demi-ton par cran à l'encodeur (le réglage
     reste continu pour les routes), écrit `F2`, `A#2`.
  6. `EDGE` est la même case sur `FX.GATE` et `FX.DROP` (un seul
     réglage, `fx.gate.edge`).
  7. Hasard de page : `TYP` de `NOISE` et de `DIST` épargnés, comme
     les autres choix de type.
  8. Au plus court : une ligne écrite à son défaut dans le fichier est
     retirée à la sauvegarde, même si le réglage n'a pas été touché ;
     l'objet `"bus"` reste, même vide (c'est lui qui dit que le patch
     règle le bus).
- **Non fait** : `manual/18b-effets.md` et `18c-bus.md` décrivent
  encore `FX2`, `FXDIST` et l'ancienne page `BUS` (26.D) ; leurs images
  ne sont pas refaites (`icones.txt` cite déjà `FX.DIST`) ; version non bumpée, comme la 26.A
  (entrées sous « Non publié »).

### État de la 26.C (2026-12-29, codée, 416 tests verts, jamais écoutée)

- **Fait** : une route vers un réglage de page continu agit
  (`Synth::modulateFx`). Les effets lisent une copie des paramètres de
  la partie où ces réglages sont déplacés ; la copie n'est faite que si
  une telle route existe. Même règle que pour une case : source de voix
  de la dernière note jouée, tenue ensuite ; molettes et macros en
  direct ; une route peut régler la profondeur d'une autre ; un réglage
  en Hz compte en octaves. Règle le constat du 2026-12-28 sur
  `fx.dist.freq` et `fx.dist.bias`.
- **À l'écran** : la façade proposait déjà ces destinations (tout
  `fx.*` continu, module `FX`). Le texte d'une route nomme l'effet à la
  place de `FX` (`NOISE RES`, `DIST FREQ`, `CHOR SPD`), `RES` existant
  sur trois pages.
- **Patchs touchés** : `keys/balafon` (`macro2` vers `fx.dist.mix`,
  profondeur 0,4) et `keys/orgue` (`macro3` vers la vitesse du chorus,
  profondeur 0,15, soit 0,15 x (5 - 0,1) = +0,74 Hz à fond). Mesure par
  rendu, macro à 0 puis à 1, écart de spectre sur 30 bandes : `balafon`
  22,2 dB au plus, 10,6 dB en moyenne (la macro porte d'autres routes,
  la part de `fx.dist.mix` n'est pas isolée) ; `orgue` 1,1 dB au plus,
  0,1 dB en moyenne. Une vitesse de chorus ne change guère un spectre
  moyen : la mesure ne dit pas si elle s'entend, à juger à l'oreille.
- **Limites** : la route est calculée une fois par bloc de rendu et le
  réglage lu sans lissage (comme à l'encodeur) : un LFO rapide vers
  `fx.dist.freq` peut faire des marches. Les réglages à crans et ceux
  du bus (pages `FX.DLY`, `FX.REV`, `BUS`) ne sont pas des
  destinations : le bus vit hors de la table des paramètres. Les
  vignettes ne suivent pas la valeur jouée d'un réglage de page (le
  suivi en direct vient des voix).

### État de la 26.D (2026-12-29, migration et manuel faits)

- **Fait** : `miss-tables-render --migrate <patch.json>...` réécrit
  sur place les patchs qui portent un ancien second, par la conversion
  de la sauvegarde (`updatePatchJson`). Rejouable : un patch sans
  ancien second n'est pas touché ; un fichier n'est écrit que si le
  patch relu a les mêmes réglages, le même bus et les mêmes routes.
  Passé sur les 215 patchs hors entraînement de `miss-match` : 40
  réécrits, 0 au second passage. Rendu des 40 (phrase de
  `miss-tables-render`, queue de 2 s) identique à l'octet avant et
  après. Les cases restantes ne sont pas resserrées (proposition 9).
- **Correctif en passant** : la vitesse d'un `CHOR2` converti s'écrit
  au nombre le plus court (`1.5462474`, pas `1.5462473630905151`) ;
  `keys/orgue` et `essais/fx-chorus` corrigés à la main, rendu
  inchangé.
- **Effet de l'écriture au plus court** (26.B) : dans ces 40 fichiers,
  un réglage de page écrit à son défaut a quitté le fichier.
- **Empreinte `params` de `miss-match`** : changée pour ces 40 patchs
  (un jeu d'exemples tiré avant la migration ne leur correspond plus).
- **Manuel** : `18b-effets.md` repris (« Une case, un effet », section
  nouvelle « Les pages de réglages » avec l'exemple du peigne, la table
  des pages, la lecture des pictogrammes ; effets calés, `DIST`,
  modulation, recettes et table des réglages réécrits sous les
  nouveaux noms, colonne « Route ») ; `18c-bus.md` (« Trois pages sur
  les écrans », écriture au plus court de l'objet `"bus"`) ;
  `20-patch.md` (réglages de page, section « Anciens patchs » avec la
  table de conversion et `--migrate`) ; `49-impl-effets.md` (formules
  sous les nouveaux noms, routes) ; mentions de `21-charge.md` et
  `31-etat.md`. Images : `18b-icone-page-noise`, `18b-icone-page-gate`,
  `18c-icone-page-dly` ajoutées ; `18b-icone-page-fx`,
  `-fx-souffle`, `-dist` et `18c-icone-page-bus` refaites.
- **Laissé tel quel** : la ligne `FX plein` du banc
  (`21-charge.md`) cite `COMB2`, mesure d'avant la slice 26, non
  refaite ; les noms longs des types de `DIST` (`LIN FOLD`,
  `SIN FOLD`...) restent dans la prose, à côté du nom du patch.
- **Commit** : les 40 patchs migrés ont embarqué les retouches de
  macros d'une autre session qui étaient dans les mêmes fichiers
  (accord de l'utilisateur du 2026-12-29).

### État de la 26.E (2026-12-29, codée, 422 tests verts, jamais écoutée)

- **Fait** : la page `FX.DLY` reprend case pour case la page delay des
  Elektron, `TIME` `X` `WID` `FDBK` / `HPF` `LPF` `REV` `VOL`. Six
  réglages de plus dans l'objet `"bus"` : `delay.ping`, `delay.width`,
  `delay.hpf`, `delay.lpf`, `delay.reverb`, `delay.volume` ;
  `delay.time` passe de 4 crans à 128 (128es de mesure, défaut 24).
  Code : `libs/fx/Delay` (ping-pong, filtres de boucle, longueur de
  ligne en argument de `prepare`), `engine/Bus`, `engine/Patch.cpp`
  (anciens noms du temps), `engine/Icons`. Patch d'essai
  `essais/fx-ping-pong`.
- **Mesuré** :
  - Rendu des 215 patchs avant / après (`--tail 3`) : 200 identiques à
    l'octet, 15 différents. Les 15 sont exactement les patchs qui
    ouvrent les deux envois `DLY` et `REV` (question 2, tranchée :
    les échos sortent secs) : `essais/fx-echo-montant`,
    `exp/carillon`, `exp/larsen`, `exp/loterie`, `exp/maree`,
    `exp/rebond`, `fx/alarme`, `fx/grains`, `fx/robot`,
    `keys/pluck-scie`, `lead/nuee-scie`, `lead/sifflet`,
    `lead/stab-dub`, `lead/stab-rave`, `pad/givre`. À réécouter ; pour
    retrouver l'ancien son, `delay.reverb` au niveau de leur envoi
    `REV`. Non retouchés.
  - `miss-track` rebâti sur le delay modifié : 330 tests verts. Ses
    appels ne changent pas (ligne d'une seconde, ping-pong et filtres
    hors circuit).
  - Banc, Mac, x1, ligne `FX + bus` avec le ping-pong, les deux
    filtres, la largeur et l'envoi à la réverbe en circuit : 33,7 µs
    par bloc, contre 32,0 µs pour `FX plein` le même jour, soit
    33,7 - 32,0 = 1,7 µs. Pas mesuré sur le Pi.
  - `fx-ping-pong` rendu : dans la queue, gauche et droite alternent
    par quart de seconde (-48,8 / -40,0 dB, puis -45,3 / -55,8, puis
    -54,5 / -50,3), le bus s'éteint 3,25 s après la dernière note.
- **Posé en codant, sans confirmation** :
  1. `WID` : les côtés du retour x (1 + largeur). -1 mono, 0 tel quel
     (le défaut ne change donc rien au son), +1 côtés doublés. Sur les
     Elektron le signe choisit le côté du premier écho ; ici non.
  2. `X` : l'entrée est sommée en mono dans la ligne gauche, chaque
     ligne réinjecte dans l'autre. Premier écho toujours à gauche.
  3. `HPF` et `LPF` : 12 dB, sur ce qui est écrit dans la ligne (entrée
     et réinjection), donc une fois par tour ; `HPF` de 0 (hors
     circuit) à 2 000 Hz, course linéaire ; `LPF` de 200 à 20 000 Hz
     (hors circuit), course en octaves. La couleur fixe du retour
     (aigu adouci vers 6 kHz, grave allégé vers 120 Hz) reste en plus,
     pour que le défaut sonne comme avant.
  4. `lowcut` n'est pas remplacé côté delay : il reste le coupe-bas des
     deux entrées, et `LCUT` sur la page `BUS`, jusqu'à ce que la
     réverbe ait son `HPF` (26.F). La conversion de `lowcut` se fera
     alors en une fois. D'ici là `HPF` et `lowcut` se cumulent.
  5. `REV` du delay est pris après la largeur et avant `VOL` ; il
     ouvre la réverbe à lui seul.
  6. Ligne du delay de 4 s dans `miss-tables` (une mesure à 60 BPM) ;
     au-delà le temps est borné. `miss-track` garde une seconde.
  7. Dans le patch : `delay.time` en nombre (les quatre anciens noms
     sont encore lus), `delay.ping` par `OFF` / `ON`, largeur de -1 à
     1, filtres en Hz, envoi et niveau de 0 à 1.
  8. Vignettes : `X` la pilule d'interrupteur, `WID` les lignes qui
     s'écartent, `HPF` / `LPF` la bosse qui se déplace, `REV` / `VOL`
     le fader. Les pictogrammes de la page delay des Elektron n'ont
     pas été relevés image par image.
  9. Le hasard de page épargne `VOL`.
- **Non fait** : aucune route vers ces réglages (le bus n'est pas une
  destination) ; les 15 patchs non retouchés ; la table de charge du
  manuel non refaite ; rien dans `miss-track` (sa slice 15).

### État de la 26.F (2026-12-29, codée, 427 tests verts, jamais écoutée)

- **Fait** : la page `FX.REV` reprend case pour case la page réverbe
  des Elektron, `PRE` `DEC` `FREQ` `GAIN` / `HPF` `LPF` – `VOL`. Six
  réglages dans l'objet `"bus"` : `reverb.pre`, `reverb.freq`,
  `reverb.gain`, `reverb.hpf`, `reverb.lpf`, `reverb.volume`. `lowcut`
  disparaît, la page `BUS` est réduite à `RISE` `DRV` (question 3).
  Code : `libs/fx/Reverb` (pré-délai, filtres de l'entrée, étagère,
  niveau du retour), `engine/Bus`, `engine/Patch.cpp` (ancien
  `lowcut`), `engine/Icons`, `tools/Render.cpp` (`--migrate`). Patch
  d'essai `essais/fx-reverbe-claire`.
- **Mesuré** :
  - Rendu des 216 patchs avant / après (`--tail 3`) : 210 identiques à
    l'octet, 6 différents. Les 6 sont exactement les patchs qui
    portent `lowcut` au-dessus de 0 et une case `DLY` : écart de crête
    de -27,4 dBFS (`essais/fx-delay`), -32,6 (`exp/rebond`), -34,4
    (`exp/maree`), -35,7 (`exp/larsen`), -40,7 (`exp/carillon`), -40,8
    (`exp/loterie`). Les 4 patchs à `lowcut` et `REV` seul
    (`essais/fx-reverbe`, `exp/boucle`, `exp/braise`, `exp/chaman`)
    sortent identiques : `reverb.hpf` est le même filtre à la même
    place.
  - Migration : `--migrate` passé sur les 217 patchs hors `match`
    (216 + le patch d'essai) : 11 réécrits, 0 au second passage ;
    rendu identique à l'octet avant et après la migration.
  - `miss-track` rebâti sur la réverbe modifiée : 330 tests verts.
  - Banc, Mac, x1, 2 s par situation, ligne `FX + bus` avec le
    pré-délai, le passe-bas de l'entrée et l'étagère en circuit :
    33,1 µs contre 31,1 µs pour `FX plein`, soit 33,1 - 31,1 = 2,0 µs
    (1,7 µs en 26.E). Pas mesuré sur le Pi.
- **Posé en codant, sans confirmation** :
  1. `FREQ` et `GAIN` : pas une étagère en dB. Chaque ligne de la
     queue avait un passe-bas à 5 kHz ; `FREQ` déplace ce passe-bas
     (500 à 16 000 Hz), `GAIN` rend à chaque tour une part de ce qu'il
     retire (0 : l'amorti d'avant ; 1 : aucun amorti). Le défaut
     « neutre » de la table est donc le son d'aujourd'hui (5 kHz, 0),
     pas une queue sans amorti : la proposition 4 l'emporte. À la
     différence du delay, la couleur d'origine n'est pas gardée en
     plus, elle est le réglage lui-même : la queue peut devenir plus
     claire qu'avant.
  2. `PRE` : de 0 à 250 ms, course linéaire ; ligne sans interpolation
     ni fondu, un clic est possible quand on le tourne queue en cours.
  3. `HPF` et `LPF` : 12 dB, sur l'envoi mono, avant le pré-délai ;
     mêmes plages que ceux du delay (0 à 2 000 Hz, 200 à 20 000 Hz).
  4. `VOL` : de 0 à 1, défaut 0,27 (la constante d'avant) ; à fond, le
     retour monte de 20 x log10(1 / 0,27) = 11,4 dB.
  5. `lowcut` : son rang dans la table du bus (3) est repris par
     `reverb.hpf`, pour que les six premiers rangs ne bougent pas. Un
     ancien patch pose les deux passe-haut ; celui que le patch cite
     l'emporte. Côté delay le son change à partir du deuxième écho
     (filtre dans la boucle), d'où les 6 patchs ; non retouchés.
  6. La case 7 reste vide, comme sur les Elektron.
  7. Vignettes : `PRE` le cadran, `FREQ` / `HPF` / `LPF` la bosse qui
     se déplace, `GAIN` / `VOL` le fader. Les pictogrammes de la page
     réverbe des Elektron n'ont pas été relevés image par image.
  8. Le hasard de page épargne `VOL`.
  9. Version non bumpée, comme les lots précédents de la slice.
- **Constat en passant, non corrigé** : dans `FxBus::update`, la durée
  de la réverbe est donnée à `setSeconds` par le réglage visé, pas par
  la valeur qui glisse (`reverbSeconds_`) ; le glissement de 50 ms
  décrit au manuel ne semble donc pas agir. À vérifier à part.
- **Non fait** : aucune route vers ces réglages (le bus n'est pas une
  destination) ; les 6 patchs non retouchés ; la table de charge du
  manuel non refaite ; rien dans `miss-track` (sa slice 15) ; app Mac
  non reconstruite ni essayée.

### État de la 26.G (2026-12-29, codée, 434 tests verts, jamais écoutée)

- **Dit par l'utilisateur le 2026-12-29**, à la question « où vivent
  les réglages du chorus commun » : « avec la notion de program change
  on va introduire des banks de patterns à la elktron. un pattern étant
  un jeu de patch et un bus global ». Lecture : le bus est global et
  ira au pattern ; les réglages du chorus vont donc dans l'objet
  `"bus"`, avec ceux du delay et de la réverbe, et non dans `"params"`
  (révise la proposition 2 pour le chorus). Révise aussi la
  proposition 5 (« le bus reste dans le patch ») : c'est un état
  d'attente. Les patterns ne sont pas cadrés ni commencés.
- **Fait** : un seul chorus, dans le bus (`engine/Bus`), nourri par
  l'envoi `CHOR` des parties ; `PartFx` n'a plus de chorus. Page
  `FX.CHOR` case pour case celle des Elektron, `DEP` `SPD` `HPF` `WID`
  / `DEL` `REV` – `VOL`, sept réglages `chorus.*` dans l'objet
  `"bus"`. Code : `libs/fx/Chorus` (`setSend`, `processSend`,
  `clear`), `engine/Bus`, `engine/Effects`, `engine/Synth`,
  `engine/Patch.cpp` (`convertLegacyChorus`), `engine/Icons`,
  `tools/Render.cpp`.
- **Mesuré** :
  - Condition posée à la question 1 (« que la mise en commun
    économise du traitement ») : chorus seul, Mac, bloc de 64 : insert
    0,77 µs, envoi 0,56 µs. Deux parties à `CHOR` : 2 x 0,77 = 1,54 µs
    avant, 0,56 µs après, soit 0,98 µs de moins par bloc (0,07 % d'un
    bloc de 1 333 µs). Une partie : 0,77 - 0,56 = 0,21 µs de moins.
    L'économie existe, elle est petite. Banc complet, x1 : `FX plein`
    30,5 µs (31,1 avant), `FX + bus` 32,4 µs (33,1 avant), dans le
    bruit de la mesure. Pas mesuré sur le Pi.
  - Rendu des 216 patchs avant / après (`--tail 3`) : 192 identiques à
    l'octet, 24 différents, exactement les 24 qui portent `CHOR`. Écart
    de crête de -11,6 dBFS (`essais/fx-chorus`) et -17,2 (`keys/orgue`)
    à -37,4 (`bass/neuro`) ; la crête du rendu bouge de -0,5 à +1,9 dB
    (`keys/epiano-fm`, de -11,3 à -9,4 dBFS).
  - Migration : `--migrate` sur les 217 patchs : 2 réécrits
    (`keys/orgue`, `essais/fx-chorus`), 0 au second passage, rendu
    identique avant et après.
  - `miss-track` rebâti : 330 tests verts (son insert est inchangé).
- **Posé en codant, sans confirmation** :
  1. Le chorus **ajoute** ses voix au son entier ; l'insert échangeait
     la part haute du son contre les voix. D'où des patchs un peu plus
     forts.
  2. `DEP` : de 0 à 8 ms autour de 12 ms, défaut 4, indépendant du
     niveau de la case (il le suivait).
  3. `HPF` : de 0 (hors circuit) à 2 000 Hz, défaut 150, 24 dB comme
     avant. Sous lui rien n'entre dans le chorus.
  4. `WID` : les côtés des voix x (1 + largeur), comme `WID` du delay ;
     0 par défaut, le quart de tour d'origine entre gauche et droite.
  5. `VOL` : de 0 à 1, défaut 0,5 (la part des voix à fond d'avant).
  6. `DEL` et `REV` : pris après la largeur, avant `VOL` ; chacun ouvre
     son effet à lui seul. Le chorus passe avant le delay et la
     réverbe.
  7. `fx.chor.rate` garde sa ligne dans la table des réglages, sans
     effet, hors des routes et des scènes : la retirer décalerait le
     rang de tous les réglages suivants (empreinte `params` de
     `miss-match`). Un ancien patch crée un objet `"bus"` s'il n'en a
     pas : il règle alors tout le bus à son chargement.
  8. La route de `keys/orgue` (`macro3` vers la vitesse du chorus,
     26.C) est retirée : `macro3` n'y a plus de route.
  9. Deux parties : les niveaux d'envoi s'ajoutent, comme pour `DLY`
     et `REV`.
  10. Vignettes : `SPD` garde le dessin de l'ancien second, `DEP` /
      `DEL` / `REV` / `VOL` le fader, `HPF` la bosse, `WID` les lignes
      qui s'écartent. Pictogrammes des Elektron non relevés image par
      image ; la page chorus du Digitone n'a pas été revérifiée sur
      son manuel (elle était citée de mémoire au cadrage).
  11. Le hasard de page épargne `VOL`.
- **Non fait** : les 24 patchs non retouchés ; la table de charge du
  manuel non refaite ; rien dans `miss-track` ; app Mac non
  reconstruite ni essayée ; SHIFT + bouton 8 côté `mr-brain`.

**Découpage proposé :**

| Lot | Contenu |
|---|---|
| 26.A | moteur : seconds sortis des cases, type des cases réduit à 14, réglages *case* et *constante* dans le patch, lecture des anciens patchs, non-régression du rendu sur les 215 patchs |
| 26.B | façade : menu des pages de réglages, parcours selon la chaîne, vignettes, écriture au plus court |
| 26.C | routes vers les réglages de page |
| 26.D | migration des 40 patchs, `manual/20-patch.md` et le chapitre des effets |
| 26.E | delay des Elektron : `TIME` en 128es, `X`, `WID`, `HPF`, `LPF`, `REV`, `VOL` |
| 26.F | réverbe des Elektron : `PRE`, `FREQ`, `GAIN`, `HPF`, `LPF`, `VOL` |
| 26.G | chorus des Elektron : `DEP`, `HPF`, `WID`, `DEL`, `REV`, `VOL`, selon la question 1 |

26.E à 26.G touchent `libs/fx`, donc `miss-track` : son rendu ne doit
pas changer aux défauts.

Hors périmètre : un dosage sec / traité par effet, plusieurs exemplaires
d'un même effet, de nouveaux effets, le compresseur des Elektron, les
effets de boucle de `miss-track`.

## Slice 27 : calcul de cycle vectorisé (cadrée le 2026-12-29, questions 1 à 4 arbitrées le même jour, question 5 ouverte ; 27.A codée et mesurée le 2026-12-29 sur le Mac et le Pi 3 ; 27.B, 27.C et 27.D codées et mesurées le 2026-12-29 sur la branche `slice-27b`, 27.D après écoute ; ramenée sur `master` le 2026-12-29)

Exemple visé : le patch du banc `2 trait.` (16 voix, 4 opérateurs sur
`saw`, `STRETCH` puis `SMEAR` modulés par un LFO) en x4. Aujourd'hui
425,1 µs par bloc sur le Mac et 14 485,1 µs sur un coeur du Pi 3, soit
10,9 blocs. Après la slice, le même patch sonne pareil à l'oreille et
coûte environ 2,6 fois moins dans le calcul de cycle (estimation,
détail plus bas).

Demande de l'utilisateur du 2026-12-29, après le banc du Pi 3
(« Matériel », « Banc sur le Pi 3B ») : les traitements de spectre sont
le poste qui passe le plus mal sur ARM (rapport Pi 3 / Mac de 34 à 36
contre 27 en médiane).

### D'où on part

- **Où** : `Wavetable::morph` (`engine/Wavetable.cpp`), appelé par
  `Voice` pour chaque opérateur dont la position, la dose d'un
  traitement de spectre ou le niveau de table a bougé
  (`Voice::morphBlocks` = 1). Trois étapes : fondu des deux cycles
  voisins harmonique par harmonique (amplitude, phase en vecteur
  unité, une racine et un test par harmonique), les traitements
  (`STRETCH`, `SMEAR`, `FORMANT` de `engine/blocks/Processors.cpp`),
  puis une transformée inverse complexe de 64 à 2 048 points, écrite à
  la main, en `std::complex<float>`, un papillon à la fois.
- **Rien n'y est vectorisé**, et une partie l'est exprès : `keepEnergy`
  somme par `std::fma` pour que le résultat ne change pas d'un bit
  selon que le compilateur vectorise ou non, parce que les rendus de
  référence sont comparés à l'octet.
- **La taille suit le suréchantillonnage** : le niveau vient de
  `levelFor(fréquence, cadence)`. En x4 le cycle calculé porte des
  harmoniques jusqu'à 96 kHz : sous 94 Hz il fait 2 048 points et
  1 023 harmoniques, là où le x1 en garde 256 sur 1 024 points.
- **Coût d'un calcul de cycle sur le Mac** (M4 Pro, table `saw`, doses
  à 0,3, 2 000 passes, banc jetable non versé au dépôt) :

  | Niveau | Points | Harmoniques | Sans traitement | `STRETCH` | `SMEAR` | `FORMANT` | `STRETCH` + `SMEAR` |
  |---|---|---|---|---|---|---|---|
  | 0 | 2 048 | 1 023 | 7,90 µs | 12,15 | 9,16 | 9,48 | 13,77 |
  | 1 | 2 048 | 512 | 6,64 µs | 9,00 | 7,58 | 7,71 | 9,87 |
  | 2 | 1 024 | 256 | 3,12 µs | 4,27 | 3,58 | 3,64 | 4,74 |
  | 3 | 512 | 128 | 1,44 µs | 2,03 | 1,68 | 1,75 | 2,24 |
  | 4 | 256 | 64 | 0,66 µs | 0,96 | 0,78 | 0,81 | 1,05 |
  | 5 | 128 | 32 | 0,30 µs | 0,46 | 0,36 | 0,38 | 0,50 |

- **Répartition au niveau 0 avec `STRETCH` + `SMEAR`** (13,77 µs) :
  - fondu des deux cycles : les niveaux 0 et 1 ont la même transformée
    et 511 harmoniques d'écart, 7,90 - 6,64 = 1,26 µs, soit 2,5 ns par
    harmonique et 1 023 x 2,5 ns = 2,5 µs (18 %) ;
  - transformée de 2 048 points : 7,90 - 2,5 = 5,4 µs (39 %) ;
  - `STRETCH` : 12,15 - 7,90 = 4,25 µs (31 %), dont une puissance
    `std::pow` par harmonique ;
  - `SMEAR` : 13,77 - 12,15 = 1,62 µs (12 %).
- **Part du calcul de cycle dans le banc complet, en x4** (64 cycles
  par bloc, écart avec `STACK FB`) :

  | Situation | Mac | Pi 3 | Rapport |
  |---|---|---|---|
  | `SPEC balaye` | 315,1 - 105,2 = 209,9 µs | 11 475,5 - 2 762,6 = 8 712,9 µs | 41,5 |
  | `2 trait.` | 425,1 - 105,2 = 319,9 µs | 14 485,1 - 2 762,6 = 11 722,5 µs | 36,6 |

  Sur le Pi 3 le calcul de cycle fait 11 722,5 / 14 485,1 = 81 % du
  coût de `2 trait.`.
- **Deux points non expliqués** :
  - le banc complet donne 319,9 / 64 = 5,0 µs par opérateur et par
    bloc, alors que la table ci-dessus en prédit 8,9 pour les 16 notes
    du banc (4 voix au niveau 0, 6 au niveau 1, 6 au niveau 2 :
    (4 x 13,77 + 6 x 9,87 + 6 x 4,74) / 16). Même écart de 1,9 en x1.
    Un recalcul un bloc sur deux l'expliquerait ; non vérifié (expliqué
    à la 27.A : les rapports des opérateurs, voir plus bas) ;
  - la répartition sur le Pi 3 n'est pas mesurée : le Pi a quitté le
    réseau pendant la compilation du banc jetable (plus de ping ni de
    SSH, cause inconnue). Hypothèse pour le rapport de 41,5 : la
    transformée de 2 048 points travaille sur 16 Ko, plus 24 Ko de
    plans et 8 Ko de facteurs, pour un cache de premier niveau de
    32 Ko sur le Cortex-A53.

### Propositions, à confirmer

1. **Mesurer avant de toucher** : un mode `morph` dans
   `miss-tables-bench` (la table ci-dessus, par niveau et par
   traitement) et le nombre de cycles recalculés par bloc dans les
   situations `SPEC balaye` et `2 trait.`. Sur le Mac et sur le Pi.
2. **Transformée inverse réelle** : le spectre posé est symétrique, la
   sortie est réelle ; une transformée de n / 2 points suffit. Gain
   attendu sur la transformée : environ 2.
3. **Transformée vectorisée** : parties réelle et imaginaire dans deux
   plans, facteurs rangés à la suite par étage, 4 flottants par
   instruction. Gain attendu en plus : 2 à 3 (NEON et SSE).
4. **Par une bibliothèque plutôt qu'à la main** : pffft (transformée
   réelle, SSE et NEON, un fichier C, licence de type BSD de mémoire, à
   vérifier), copiée dans `third_party/` comme le code de Mutable. Elle
   donne les points 2 et 3 d'un coup. À défaut : écrite ici avec les
   intrinsèques SSE que simde traduit déjà pour sst-filters.
5. **Fondu des deux cycles vectorisé** : `unit_` rangé en deux plans de
   flottants au lieu de `std::complex`, le test « phases opposées »
   remplacé par une sélection, 4 harmoniques par instruction.
6. **`STRETCH` sans `std::pow` par harmonique** : table de log2(j)
   calculée une fois (1 024 valeurs), puis une exponentielle vectorisée
   par harmonique. `FORMANT` : même boucle, sans puissance. `SMEAR`
   (12 %) : laissé tel quel dans un premier temps, sa récurrence ne se
   vectorise pas directement.
7. **Les rendus de référence changent du dernier bit** et la slice
   l'assume : chaque sous-slice qui touche le son compare l'ancien
   rendu au nouveau à un seuil (proposé : écart sous -100 dB), puis
   refait les références, qui redeviennent comparées à l'octet.
8. **Borne de bande du cycle calculé en x2 et x4** (hors vectorisation,
   mais plus gros levier que tout le reste) : garder dans le cycle les
   harmoniques sous 24 kHz au lieu de la moitié de la cadence
   suréchantillonnée. En x4, le niveau 0 devient le niveau 2 : 13,77 µs
   passe à 4,74 (2,9 fois moins), le niveau 1 devient le 3 : 9,87 à
   2,24 (4,4 fois moins), et le calcul tient mieux dans le cache du Pi.
   Contrepartie : en x2 et x4 la source perd ses harmoniques de 24 à
   96 kHz avant la modulation entre opérateurs, le sync, `FOLD`,
   `RESO` et le drive des filtres ; le son des patchs à traitement de
   spectre change en x2 et x4 (pas en x1), et la lecture sans
   traitement, elle, garde sa bande entière. À décider à l'oreille et
   à la mesure, pas sur le papier.

**Gain attendu, estimé avant mesure.** Au niveau 0 avec `STRETCH` +
`SMEAR`, en parts du coût actuel : transformée 39 / 4 = 10, fondu
18 / 3 = 6, `STRETCH` 31 / 3 = 10, `SMEAR` 12 inchangé, total 38, soit
2,6 fois moins. Report sur `2 trait.` en x4 :

- Pi 3 : 11 722,5 / 2,6 = 4 509 µs de calcul de cycle, plus 2 762,6,
  soit 7 271 µs (545 % d'un coeur, contre 1 086 %) ;
- Pi 5 supposé 4,5 fois plus rapide (hypothèse) : 7 271 / 4,5 =
  1 616 µs, 121 % d'un coeur. La vectorisation seule ne fait pas tenir
  le cas le plus lourd sur un coeur ;
- avec la proposition 8 en plus (environ 3 fois moins) : 4 509 / 3 =
  1 503 µs, plus 2 762,6, soit 4 266 µs sur le Pi 3 et 4 266 / 4,5 =
  948 µs sur le Pi 5, 71 % d'un coeur.

### Arbitré par l'utilisateur le 2026-12-29

1. **pffft** pour la transformée (question 1, proposition 4), copiée
   dans `third_party/`. Sa licence reste à vérifier avant la copie.
2. **Les références sont refaites** (question 2, proposition 7) :
   l'écart au dernier bit est accepté, avec la comparaison de l'ancien
   rendu au nouveau au seuil de -100 dB avant de les refaire.
3. **Borne de bande en x2 et x4 : après écoute** (question 3,
   proposition 8). La 27.D commence par des rendus avec et sans la
   borne, sur des patchs à traitement de spectre, que l'utilisateur
   écoute ; rien n'entre dans le moteur avant sa réponse.

4. **`miss-match`** (question 4, réponse du 2026-12-29) : aucun
   entraînement en cours ; d'autres sont prévus, pas tout de suite.
   Les références peuvent être refaites quand la 27.B est prête. Le
   suréchantillonnage des jeux de `miss-match` reste à relever, pour
   la 27.D seulement (la borne de bande ne touche pas le x1).

La question 5 (machine de mesure sur ARM) reste ouverte.

### Questions (1 à 4 tranchées ci-dessus, 5 ouverte)

1. **pffft ou transformée maison** (proposition 4) ?
2. **Accepter que les références bougent du dernier bit**
   (proposition 7), et le seuil de -100 dB ?
3. **Borne de bande en x2 et x4** (proposition 8) : oui, non, ou après
   écoute d'un rendu avec et sans ?
4. **`miss-match`** : ses jeux relèvent des rendus de `patches/`. À
   quel moment refaire les références sans gêner un entraînement en
   cours, et à quel suréchantillonnage sont rendus ses jeux ?
5. **Machine de mesure sur ARM** : le Pi 3 en attendant le Pi 5 (il est
   tombé pendant ce cadrage), ou attendre le Pi 5 ?

### Découpage proposé

| Sous-slice | Contenu | Son | Critère de fin |
|---|---|---|---|
| 27.A | mode `morph` du banc, compte des cycles recalculés par bloc | inchangé, références à l'octet | table mesurée sur le Mac et sur ARM, écart de 1,9 expliqué |
| 27.B | transformée inverse réelle et vectorisée (propositions 2 à 4) | dernier bit | transformée de 2 048 points au moins 3 fois plus rapide sur le Mac ; écart des rendus sous le seuil ; références refaites |
| 27.C | fondu vectorisé, `STRETCH` et `FORMANT` sans puissance (propositions 5 et 6) | dernier bit | cycle de niveau 0 avec `STRETCH` + `SMEAR` sous 13,77 / 2,6 = 5,3 µs sur le Mac ; mêmes vérifications |
| 27.D | borne de bande en x2 et x4 (proposition 8), seulement si arbitrée | change en x2 et x4 | rendus avec et sans écoutés par l'utilisateur ; `2 trait.` en x4 remesuré |

### État de la 27.A (codée le 2026-12-29, 406 tests verts, non commitée, mesurée sur le Mac et le Pi 3)

- **Fait** : `miss-tables-bench morph [secondes]` ; `Synth::morphCount`
  et `Voice::morphCount` (un compteur, sans effet sur le son) ; un test
  dans `tests/engine/VoiceTest.cpp` (aucun calcul de plus à position
  tenue, un par bloc en balayage). Pas de version : l'entrée est dans
  le bloc « Non publié » du CHANGELOG, tenu par une autre session.
- **Cycles calculés par bloc** (Mac M4 Pro, 16 voix, 2 s) : 0,0 pour
  `64 c. SPEC` (position fixe), 63,1 pour `SPEC balaye`, 62,8 pour
  `2 trait.`, aux trois suréchantillonnages. Le recalcul a bien lieu à
  chaque bloc : l'hypothèse « un bloc sur deux » du cadrage est fausse.
- **Coût d'un cycle dans le banc** (écart avec `STACK FB`, divisé par
  le nombre de cycles) :

  | | x1 | x2 | x4 |
  |---|---|---|---|
  | `SPEC balaye` | 0,87 µs | 1,84 µs | 3,46 µs |
  | `2 trait.` | 1,28 µs | 2,67 µs | 5,20 µs |
  | prévu par la table, sans traitement | 0,77 µs | 1,66 µs | 3,14 µs |
  | prévu par la table, `STRETCH` + `SMEAR` | 1,20 µs | 2,53 µs | 4,89 µs |

- **L'écart de 1,9 est expliqué : erreur du cadrage.** Les 4
  opérateurs du banc ont les rapports 1, 2, 3 et 4, donc des niveaux
  plus hauts que celui de la note. En x4 les 64 cycles se répartissent
  en 4 au niveau 0, 10 au niveau 1, 22 au niveau 2, 18 au niveau 3 et
  10 au niveau 4 (chacun deux niveaux plus haut en x1). La table
  prédit alors 4,89 µs pour 5,20 mesurés.
- **Conséquence pour la proposition 8** : avec la borne de bande, le
  coût du x4 rejoint celui du x1, 5,20 / 1,28 = 4,1 fois moins sur ce
  patch (le cadrage disait « environ 3 »). Les estimations pour le
  Pi 5 du cadrage sont à refaire sur cette base une fois la table
  mesurée sur ARM.
- **Mesure sur le Pi 3** (2026-12-29, après son redémarrage, arbre
  recopié dans `~/bench/mt`, `morph 1`, 44,5 °C, `throttled=0x0`) :

  | Niveau | Points | Sans traitement | `STRETCH` | `STRETCH` + `SMEAR` | Rapport Pi 3 / Mac |
  |---|---|---|---|---|---|
  | 0 | 2 048 | 285,85 µs | 415,54 | 452,93 | 32 à 38 |
  | 1 | 2 048 | 250,61 µs | 316,26 | 335,83 | 34 à 38 |
  | 2 | 1 024 | 115,44 µs | 148,62 | 158,03 | 33 à 36 |
  | 3 | 512 | 53,32 µs | 70,23 | 75,05 | 33 à 36 |
  | 4 | 256 | 24,53 µs | 33,46 | 35,95 | 33 à 37 |
  | 5 | 128 | 11,32 µs | 16,09 | 17,40 | 34 à 37 |

  Dans le banc : 63,1 et 62,8 cycles par bloc comme sur le Mac ; par
  cycle, `SPEC balaye` 32,43 µs en x1, 70,85 en x2, 137,41 en x4 ;
  `2 trait.` 45,67, 95,55 et 185,59 µs.
- **Le cache n'est pas en cause** : le rapport Pi 3 / Mac est le même
  à 128 points (34 à 37) qu'à 2 048 (32 à 38). L'hypothèse du cadrage
  est fausse ; c'est le code scalaire lui-même qui passe mal sur le
  Cortex-A53.
- **Répartition sur le Pi 3**, niveau 0 avec `STRETCH` + `SMEAR`
  (452,93 µs) : fondu (285,85 - 250,61) x 1 023 / 511 = 70,5 µs
  (16 %) ; transformée 285,85 - 70,5 = 215,3 µs (48 %) ; `STRETCH`
  415,54 - 285,85 = 129,7 µs (29 %) ; `SMEAR` 452,93 - 415,54 =
  37,4 µs (8 %). La transformée pèse plus que sur le Mac (39 %) : la
  27.B est la sous-slice qui rapporte le plus.
- **Borne de bande sur le Pi 3** : 185,59 / 45,67 = 4,1 fois moins sur
  `2 trait.` en x4, comme sur le Mac.
- **La 27.A est close.** Question 5 : le Pi 3 a tenu cette mesure,
  après une chute de cause inconnue pendant le cadrage.

### État de la 27.B (codée le 2026-12-29 sur la branche `slice-27b`, 398 tests verts)

- **Où** : faite dans une copie de travail à part
  (`~/.cache/miss-tables/worktrees/slice-27b`, branche `slice-27b`,
  construction dans `~/.cache/miss-tables/build-27b`), à la demande de
  l'utilisateur, parce qu'une autre session modifie l'arbre principal.
  Pas encore ramenée sur `master`.
- **Fait** : pffft copiée telle quelle dans `third_party/pffft/`
  (commit 67a4a6a du dépôt d'origine, licence FFTPACK de l'UCAR, de
  type BSD, lue dans l'en-tête : redistribution libre, mentions à
  garder) ; cible `miss-tables-pffft` ; dans `Wavetable::morph`, la
  transformée complexe écrite à la main laisse la place à une
  transformée inverse réelle de pffft, une préparée par taille (64 à
  2 048 points) ; `MorphWork` tient trois tranches alignées à 64
  octets (spectre, cycle, travail) ; exception `TransformError`.
- **Tests** : le test du cycle rendu passe par les 11 niveaux, donc par
  les 6 tailles de transformée (4 niveaux avant) ; un test de
  l'alignement de `MorphWork`, copie comprise.
- **Coût d'un calcul de cycle sur le Mac**, avant puis après :

  | Niveau | Points | Sans traitement | `STRETCH` | `SMEAR` | `FORMANT` | `STRETCH` + `SMEAR` |
  |---|---|---|---|---|---|---|
  | 0 | 2 048 | 7,55 puis 2,16 µs | 12,23 puis 6,78 | 9,35 puis 3,81 | 9,49 puis 4,29 | 14,22 puis 8,65 |
  | 1 | 2 048 | 6,64 puis 1,56 µs | 9,06 puis 3,73 | 7,69 puis 2,45 | 7,91 puis 2,64 | 9,99 puis 4,74 |
  | 2 | 1 024 | 3,23 puis 0,75 µs | 4,34 puis 1,91 | 3,59 puis 1,20 | 3,72 puis 1,30 | 4,75 puis 2,35 |
  | 3 | 512 | 1,47 puis 0,38 µs | 2,07 puis 0,98 | 1,70 puis 0,60 | 1,75 puis 0,71 | 2,28 puis 1,16 |
  | 4 | 256 | 0,67 puis 0,19 µs | 0,97 puis 0,49 | 0,79 puis 0,31 | 0,80 puis 0,33 | 1,08 puis 0,58 |
  | 5 | 128 | 0,31 puis 0,12 µs | 0,47 puis 0,29 | 0,36 puis 0,18 | 0,40 puis 0,20 | 0,50 puis 0,33 |

- **Critère de vitesse tenu** : le fondu coûte (2,16 - 1,56) / 511 =
  1,2 ns par harmonique, soit 0,6 µs au niveau 1 ; la transformée de
  2 048 points fait donc 1,56 - 0,6 = 1,0 µs. Avant : (7,55 - 6,64) /
  511 = 1,8 ns par harmonique, 0,9 µs de fondu, 6,64 - 0,9 = 5,7 µs de
  transformée. 5,7 / 1,0 = 5,7 fois plus rapide (critère : 3).
- **Dans le banc, sur le Mac, en x4** : `SPEC balaye` 322,9 puis
  175,8 µs (3,46 puis 1,05 µs par cycle) ; `2 trait.` 430,8 puis
  287,7 µs (5,20 puis 2,84 µs par cycle).
- **Ce qui pèse maintenant**, niveau 0 avec `STRETCH` + `SMEAR`
  (8,65 µs) : `STRETCH` 6,78 - 2,16 = 4,62 µs (53 %), fondu et
  transformée 2,16 µs (25 %), `SMEAR` 8,65 - 6,78 = 1,87 µs (22 %). La
  27.C (`STRETCH` sans puissance par harmonique) devient le premier
  poste.
- **Écart des cycles, mesuré directement** : 1 650 cycles (les 10
  tables d'usine, 11 niveaux, 5 positions, sans traitement, avec
  `STRETCH`, avec `STRETCH` + `SMEAR`) calculés par l'ancien et le
  nouveau code : écart maximal 5,96e-7, soit au pire 125,4 dB sous la
  crête du cycle. Le seuil de -100 dB est tenu à cet endroit.
- **Écart des rendus** (179 patchs en x1, x2, x4 et `--acid`, 716
  fichiers, avant et après depuis la même copie) :
  - 580 identiques à l'octet (patchs sans cycle calculé) ;
  - 130 à 1 ou 2 pas de quantification près (129 à 1 pas, 1 à 2 pas) ;
  - 6 au-delà : `exp/boucle` aux quatre rendus (jusqu'à 12 325 pas)
    et `exp/bugle` en x4 et `--acid` (42 et 19 pas).
- **Le seuil de -100 dB ne se mesure pas sur les rendus** : ils sont en
  16 bits, où un pas vaut -90,3 dBFS. Critère réécrit : écart des
  cycles sous -100 dB (tenu), rendus à 2 pas près sauf patchs qui
  amplifient un écart infime, à montrer un par un.
- **`exp/boucle` amplifie tout écart, avant comme après** : ses
  opérateurs 1, 2 et 3 se modulent en boucle. Avec l'ancien binaire
  seul, multiplier `op3.level` par 1 + 1e-6 déplace le rendu en x2 de
  8 724 pas (crête 8 308), autant que le changement de transformée
  (10 523 pas). Même essai sur `exp/bugle` : 11 pas ; sur
  `exp/maree` : 1 pas. Ce n'est pas un défaut de la 27.B, mais ces
  deux patchs ne peuvent pas servir de référence à l'octet d'une
  machine à l'autre.
- **Références** : il n'y a pas de fichiers de référence dans le
  dépôt ; les 716 rendus d'après la 27.B sont ceux à comparer à la
  27.C. Ils sont dans un dossier temporaire, à refaire au besoin
  (`miss-tables-render` sur chaque patch, `--os 1`, `2`, `4`, et
  `--os 2 --acid`).
- **Mesure sur le Pi 3** (2026-12-29, branche recopiée dans
  `~/bench/mt27b`, `morph 1`, 54,2 °C, `throttled=0x0`), avant puis
  après :
  - cycle de niveau 0 sans traitement : 285,85 puis 87,82 µs ; avec
    `STRETCH` + `SMEAR` : 452,93 puis 254,77 µs ;
  - transformée de 2 048 points : fondu (87,82 - 58,74) / 511 = 57 ns
    par harmonique, soit 29,1 µs au niveau 1, donc 58,74 - 29,1 =
    29,6 µs de transformée, contre 215,3 avant : 7,3 fois plus
    rapide ;
  - dans le banc en x4 : `SPEC balaye` 11 508,5 puis 6 083,4 µs par
    bloc (137,41 puis 52,15 µs par cycle) ; `2 trait.` 14 487,8 puis
    9 126,4 µs (185,59 puis 100,88 µs par cycle), soit 684 % d'un
    coeur contre 1 087 % ;
  - ce qui pèse maintenant, niveau 0 avec `STRETCH` + `SMEAR`
    (254,77 µs) : `STRETCH` 218,48 - 87,82 = 130,7 µs (51 %), fondu
    57 ns x 1 023 = 58,2 µs (23 %), `SMEAR` 254,77 - 218,48 = 36,3 µs
    (14 %), transformée 29,6 µs (12 %). La 27.C vise bien les deux
    premiers postes.
- **Non écouté.**

### État de la 27.C (codée le 2026-12-29 sur la branche `slice-27b`, 399 tests verts, non commitée)

- **Fondu des deux cycles** (`Wavetable::morph`) : phases rangées en
  deux plans de flottants (`unitRe_`, `unitIm_`) au lieu de
  `std::complex`, deux boucles sans test ni appel (mélange simple,
  morphing), le cas « phases opposées » par une sélection. Les mêmes
  opérations qu'avant, harmonique par harmonique.
- **`STRETCH`** : les positions j^(1 / e) ne passent plus par
  `std::pow`. `proc::powers` calcule 2^(exposant x log2 j) : log2 des
  rangs en table, partie entière par un décalage, partie fractionnaire
  par un polynôme de degré 7. Une valeur à 2e-6 près d'un entier est
  cet entier : aux butées (`amount` à -1 ou 1) la cible tombe pile sur
  un harmonique, comme avec `std::pow`, sinon la phase viendrait de
  l'harmonique voisin.
- **`keepEnergy`** (`STRETCH` et `FORMANT`) : quatre sommes partielles
  écrites telles quelles, toujours par `std::fma` ; l'ordre des
  additions reste fixé par le code.
- **`SMEAR`** : laissé tel quel (proposition 6).
- **Construction** : `-fno-math-errno` sur `engine/Wavetable.cpp` et
  `engine/blocks/Processors.cpp` seulement, pour que GCC vectorise la
  racine du fondu ; les valeurs calculées ne changent pas.
- **Test ajouté** (`tests/engine/ProcessorTest.cpp`) : `proc::powers`
  suit `std::pow` à 3e-6 près en relatif sur 6 exposants et les 1 023
  rangs, et rend des entiers exacts aux butées.
- **Coût d'un calcul de cycle sur le Mac**, 27.B puis 27.C :

  | Niveau | Points | Sans traitement | `STRETCH` | `SMEAR` | `FORMANT` | `STRETCH` + `SMEAR` |
  |---|---|---|---|---|---|---|
  | 0 | 2 048 | 2,16 puis 1,99 µs | 6,78 puis 3,61 | 3,81 puis 3,71 | 4,29 puis 3,48 | 8,65 puis 5,41 |
  | 1 | 2 048 | 1,56 puis 1,46 µs | 3,73 puis 2,33 | 2,45 puis 2,34 | 2,64 puis 2,27 | 4,74 puis 3,22 |
  | 2 | 1 024 | 0,75 puis 0,70 µs | 1,91 puis 1,15 | 1,20 puis 1,14 | 1,30 puis 1,10 | 2,35 puis 1,60 |
  | 3 | 512 | 0,38 puis 0,35 µs | 0,98 puis 0,60 | 0,60 puis 0,58 | 0,71 puis 0,57 | 1,16 puis 0,82 |
  | 4 | 256 | 0,19 puis 0,17 µs | 0,49 puis 0,31 | 0,31 puis 0,31 | 0,33 puis 0,30 | 0,58 puis 0,42 |
  | 5 | 128 | 0,12 puis 0,11 µs | 0,29 puis 0,20 | 0,18 puis 0,18 | 0,20 puis 0,17 | 0,33 puis 0,25 |

- **Critère de vitesse manqué de peu sur le Mac** : cycle de niveau 0
  avec `STRETCH` + `SMEAR` à 5,41 µs pour une cible de 5,3 (14,22 µs
  avant la slice, soit 2,6 fois moins). `STRETCH` seul passe de 6,78 -
  2,16 = 4,62 µs à 3,61 - 1,99 = 1,62 µs. Le fondu gagne peu sur le
  Mac (2,16 puis 1,99 µs). `SMEAR`, non touché, est devenu le premier
  poste : 5,41 - 3,61 = 1,80 µs (33 %).
- **Dans le banc, sur le Mac** : `2 trait.` en x4 à 236,1 µs par bloc
  (287,7 après la 27.B, 430,8 avant la slice), 2,01 µs par cycle ;
  `SPEC balaye`, sans traitement, ne bouge pas (178,1 µs).
- **Écart des cycles** (1 650 cycles, contre ceux de la 27.B) : les 550
  sans traitement sont identiques au bit près, le fondu vectorisé ne
  change donc rien ; avec `STRETCH`, 144 identiques sur 550 et au pire
  106,1 dB sous la crête ; avec `STRETCH` + `SMEAR`, 103,1 dB. Seuil
  de -100 dB tenu.
- **Écart des rendus** (716 fichiers, contre ceux de la 27.B) : 704
  identiques à l'octet, 12 à 1 pas de 16 bits, aucun au-delà. Trois
  patchs touchés, ceux qui utilisent `STRETCH` ou `FORMANT`.
- **Mesure sur le Pi 3** (2026-12-29, `morph 1`, 58 °C,
  `throttled=0x0`), 27.B puis 27.C :
  - cycle de niveau 0 sans traitement : 87,82 puis 87,68 µs ; le fondu
    reste à (87,68 - 58,55) / 511 = 57 ns par harmonique. **Le fondu
    vectorisé ne gagne rien sur le Pi 3** ;
  - `STRETCH` : 218,48 - 87,82 = 130,7 µs puis 159,12 - 87,68 =
    71,4 µs, 1,8 fois moins (2,9 fois sur le Mac) ;
  - cycle de niveau 0 avec `STRETCH` + `SMEAR` : 254,77 puis
    195,91 µs (452,93 avant la slice, 2,3 fois moins) ;
  - dans le banc : `2 trait.` en x4 à 8 114,9 µs par bloc (9 126,4
    après la 27.B, 14 487,8 avant la slice, soit 609 % d'un coeur
    contre 1 087 %), 84,89 µs par cycle ; en x1, 2 145,0 µs par bloc.
- **Essai écarté** : remplacer la racine et la division du fondu par
  une racine inverse à trois pas de Newton (hypothèse : ces deux
  opérations dominent sur le Cortex-A53). Mesuré plus lent sur les
  deux machines (cycle de niveau 0 sans traitement : 87,68 puis
  115,08 µs sur le Pi 3, 1,99 puis 2,54 µs sur le Mac) ; retiré, les
  716 rendus revérifiés identiques à ceux d'avant l'essai.
- **Point ouvert** : ce qui coûte 57 ns par harmonique dans le fondu
  sur le Pi 3 n'est pas identifié. Deux hypothèses sont tombées (le
  cache à la 27.A, la racine et la division ici). La suite demande un
  profil sur le Pi (`perf`), pas une troisième supposition. Même
  remarque pour `STRETCH` (70 ns par harmonique) et `SMEAR` (36 ns).
- **Compilation sur GCC** : le Pi a signalé une inclusion `<array>`
  manquante dans `Processors.cpp`, que Clang laissait passer ;
  corrigée.
- **Non écouté.**

### État de la 27.D (écoutée et arbitrée le 2026-12-29, codée le même jour sur `slice-27b`, 400 tests verts)

- **Essai, hors du moteur livré** : branche `slice-27d-essai` (un
  commit au-dessus de `slice-27b`). Avec la variable d'environnement
  `MISSTABLES_MORPH_BAND=1`, la voix calcule le cycle un niveau plus
  haut en x2 et deux en x4 : il garde les harmoniques sous 24 kHz,
  comme en x1. Sans la variable, le rendu est identique à celui de la
  27.C (vérifié). Rien de cela n'est sur `slice-27b` ni sur `master`.
- **Gain mesuré au banc** (Mac, `2 trait.`, par bloc) : 148,0 µs en x4
  avec la borne contre 236,1 sans, soit 0,64 µs par cycle contre
  2,01 (3,1 fois moins) ; en x2, 89,8 µs contre 120,1. Le coût d'un
  cycle en x4 rejoint celui du x1 (0,53 µs). Pas mesuré sur le Pi 3.
- **Écart de son mesuré** : les 34 patchs à cycle calculé rendus en x2
  et x4, avec et sans la borne (68 paires). Aucune paire identique.
  Écart efficace sous le niveau du rendu : 33 paires sous -60 dB, 19
  entre -40 et -60, 14 entre -20 et -40, 2 au-dessus de -20
  (`exp/boucle`, qui amplifie tout écart, à ne pas juger). Les plus
  touchés en x4 : `essais/etirement` -23,8 dB, `essais/decalage`
  -25,7, `keys/clav` -25,8, `essais/brouillage` -29,6,
  `essais/largeur` -30,6, `essais/formes` -32,2, `essais/formant`
  -36,2, `bass/wobble` -40,6, `bass/pulse` -41,9, `lead/pwm` -44,9,
  `pad/choeur` -50,5, `lead/hoover` -50,7. Un écart mesuré n'est pas
  un écart entendu : c'est l'écoute qui tranche.
- **À écouter** : `~/.cache/miss-tables/ecoute-27d/`, 12 patchs en x4,
  deux fichiers par patch (`<rôle>__<patch>-x4-sans.wav` et
  `-avec.wav`).
- **Arbitré par l'utilisateur le 2026-12-29, après écoute** : « la
  diff n'est pas flagrante et je pense que ça vaut l'optimisation ».
  La borne entre dans le moteur, pour tous les patchs, sans réglage.
- **Codé** : `Voice::morphLevel(mip, rate)`, un niveau de plus par
  doublement de la cadence, borné au dernier niveau ; la voix calcule
  le cycle à ce niveau. La lecture sans cycle calculé ne change pas.
  Un test (`tests/engine/VoiceTest.cpp`).
- **Vérifié sur les rendus** : les 179 rendus en x1 sont identiques à
  l'octet à ceux de la 27.C ; les 68 rendus en x2 et x4 des 34 patchs
  concernés sont identiques à l'octet à ceux de l'essai, donc à ce qui
  a été écouté ; 102 rendus sur 716 changent (34 patchs en x2, x4 et
  `--acid`).
- **Banc sur le Mac** (par bloc, 27.C puis 27.D) : `2 trait.` 120,1
  puis 91,8 µs en x2, 236,1 puis 152,4 µs en x4 ; `SPEC balaye` 90,7
  puis 77,0 µs en x2, 178,1 puis 135,8 µs en x4. Par cycle en x4 :
  0,67 µs pour `2 trait.` (0,55 en x1), 0,41 pour `SPEC balaye` (0,30
  en x1). Sur toute la slice, `2 trait.` en x4 : 430,8 puis 152,4 µs,
  dont 152,4 - 110,1 = 42,3 µs de calcul de cycle contre 430,8 -
  104,4 = 326,4 avant, 7,7 fois moins.
- **Banc sur le Pi 3** (`morph 1`, par bloc) : `2 trait.` 2 138,1 µs
  en x1, 3 028,4 en x2, 4 762,0 en x4 ; `SPEC balaye` 1 543,8, 2 455,4
  et 4 165,6 µs. `2 trait.` en x4 : 14 487,8 µs avant la slice,
  8 114,9 à la 27.C, 4 762,0 à la 27.D, soit 4 762,0 / 1 333,3 = 357 %
  d'un coeur contre 1 087 % (3,0 fois moins). Part du calcul de cycle
  en x4 : 4 762,0 - 2 784,0 = 1 978,0 µs, soit 31,49 µs par cycle
  contre 21,86 en x1 : sur le Pi 3 le cycle en x4 reste 1,4 fois plus
  cher qu'en x1 (cause non cherchée). Le reste du bloc (`STACK FB`,
  2 784,0 µs en x4, 209 % d'un coeur) n'est pas touché par la slice et
  domine maintenant.
  Cycle de niveau 0 seul, même passe : 86,57 µs sans traitement,
  157,78 avec `STRETCH`, 123,68 avec `SMEAR`, 140,99 avec `FORMANT`,
  194,98 avec `STRETCH` + `SMEAR` (87,68, 159,12 et 195,91 µs à la
  27.C pour les trois relevés d'alors) : inchangé, comme attendu, la
  borne ne touche pas le coût d'un cycle à niveau donné. La table est
  sortie entière, puis la liaison SSH est tombée (« Operation timed
  out ») : cause non cherchée, état du Pi non vérifié après coup.
- **Effet attendu sur le repliement, par le calcul, pas mesuré** :
  l'image du cycle calculé (4 points par période du dernier
  harmonique) tombait dans la bande audible en x2 (la 4 : 11 520 Hz) ;
  avec la borne elle reste entre 24 kHz et la moitié de la cadence, où
  la décimation la retire. Une part de la différence entendue peut
  venir de là. Détail dans `manual/48-impl-cadences.md`.
- **`miss-match`** (question 4, relevé) : ses jeux sont rendus en x2
  par défaut (`oversampling: int = 2` dans `dataset.py`). Les jeux
  faits avant la 27.D ne correspondent plus au moteur pour les tirages
  à cycle calculé ; à refaire ou à assumer avant le prochain
  entraînement. Non tranché.

### Retour sur `master` (2026-12-29)

- La branche `slice-27b` est ramenée sur `master` par un commit de
  fusion (`33d0f68`), repéré par le tag annoté
  `miss-tables-slice-27-fusion`. Un seul conflit, la table des slices
  de `SPEC.md`. 442 tests verts après fusion.
- **Pour annuler les 27.B à 27.D d'un coup** (gros changement de
  moteur) : `git revert -m 1 miss-tables-slice-27-fusion`. La 27.A,
  déjà sur `master`, n'est pas annulée par ce revert.
- Version : la slice 27 est la 0.80.0 (commit `da15926`, qui numérote
  aussi la slice 26 en 0.79.0 et la slice 28 en 0.81.0) ; les entrées
  `[27.A]` à `[27.D]` sont dans le bloc `[0.80.0]` du CHANGELOG.

Hors périmètre : `Voice::morphBlocks` à 2 ou 4 (repli déjà noté avec le
morphing spectral, il allonge le fondu), les routes à l'échantillon et les
résonateurs (autres postes lourds du banc du Pi 3), le calcul des voix
sur plusieurs coeurs, le plafond de voix par patch, l'hôte du Pi 5.

## Slice 28 : bus choisi entre les deux parties, patch chargé par son nom (cadrée et arbitrée le 2026-12-29 : propositions 1 à 9 confirmées ; rien de codé)

Exemple visé : la partie 1 joue `bass/sub`, sans objet `"bus"` ; la
partie 2 reçoit `lead/corne`, qui porte un delay au 1/8 pointé : le bus
prend les réglages de `lead/corne`. La partie 1 reçoit ensuite
`pad/brume`, qui porte une réverbe longue : conflit, le bus prend ceux
de `pad/brume`. Les deux parties repassent à des patchs sans bus : le
bus revient aux défauts.

Le pendant côté `mr-brain` est sa slice 39 (`mr-brain/ARBITRAGES.md`) :
il mémorise quel patch joue sur les tracks 13 et 14 pour chaque pattern
de la DT2 et le demande à l'app à la barre du changement.

**Arbitré par l'utilisateur le 2026-12-29** :

- **Le bus reste dans les patchs** ; pas de bus par pattern. Un seul des
  deux patchs porte un bus qui s'écarte des défauts : on prend le sien.
  Les deux : celui de la partie 1.
- **Aucun des deux n'en porte** : le bus revient aux défauts.
- **Un objet `"bus"` vide ou entièrement aux défauts** compte comme
  « sans bus ».
- **L'état par pattern n'est pas rangé dans `miss-tables`** : c'est
  `mr-brain` qui le tient, réduit aux deux patchs.

**Ce qui existe** (vérifié dans le code le 2026-12-29) :

- `Synth::loadPatch` ne règle le bus que si le patch est chargé dans la
  partie 1 et porte un objet `"bus"` (`engine/Synth.cpp`). Un patch
  chargé dans la partie 2 ne le règle jamais ; un patch sans bus le
  laisse tel quel. `SPEC.md` (« Parties ») dit la même chose.
- **Écart à corriger** : la slice 26, point 5, écrit « le dernier patch
  chargé qui porte un objet `"bus"` le règle ». Le code ne fait pas
  cela pour la partie 2.
- `SynthHost` garde déjà le bus lu dans le fichier de chaque partie
  (`fileBus`).
- Le patch se choisit depuis la MK2 par pas relatifs (CC 105 à 107,
  21.E). Aucun message ne demande un patch par son nom, et l'app ne dit
  pas à `mr-brain` quel patch est en place.
- SysEx pris sur le port de sortie : `7D 01` (tranche d'écran), `7D 03`
  (bande partielle).

**Propositions, confirmées par l'utilisateur le 2026-12-29** (« le
reste comme proposé ») :

1. **Règle rejouée à chaque chargement**, dans l'une ou l'autre partie :
   elle part des bus lus dans les fichiers des deux parties. Elle
   remplace « partie 1 seule » du code et « le dernier chargé » de la
   slice 26.
2. **Partie 2 éteinte** : elle compte pour « sans bus ».
3. **Conséquence** : un patch sans bus chargé dans la partie 1 remet le
   bus aux défauts si la partie 2 n'en porte pas. Aujourd'hui il le
   laisse tel quel. Le rendu d'un patch seul (`miss-tables-render`) ne
   change pas : son bus part des défauts.
4. **Retouches des pages `FX.DLY`, `FX.REV`, `FX.CHOR` et `BUS`** :
   elles vont au patch qui fait foi. Si aucun ne porte de bus, au patch
   de la partie visée, qui devient porteur. Sauver l'autre patch n'écrit
   pas de bus.
5. **Charger par le nom, en deux temps** (port d'entrée, SysEx) :
   `7D 04 <partie 0 ou 1> <nom en ASCII>` prépare (lecture et contrôle
   du fichier, hors du son) ; `7D 05 <partie>` applique le patch
   préparé. Le nom est le chemin sous `patches/`, sans `.json`
   (`pad/brume`). Un `7D 04` remplace le patch préparé d'avant ; un
   `7D 05` sans patch préparé ne fait rien.
6. **Patch refusé ou introuvable** : la partie garde le sien, le motif
   s'affiche comme pour un chargement au clavier.
7. **Retour du patch en place** (port de sortie, SysEx) :
   `7D 06 <partie> <modifié 0 ou 1> <nom en ASCII>`, à chaque
   chargement et redit chaque seconde, comme les écrans. Nom vide : le
   patch ne vient pas de `patches/`.
8. **Program Change** : toujours reçu, toujours sans effet.
9. **Slice 21 reprise** : les propositions 7 à 9 (état par pattern
   rangé ici, rappel, écriture) et la tranche 21.C sont retirées. Les
   valeurs des macros restent dans le pattern de la DT2 (21.B) ; niveau
   et panoramique des parties restent des réglages de l'app.

**Questions, tranchées le 2026-12-29** : 1, les retouches vont au
patch qui fait foi ; 3, on laisse faire, à réentendre à l'essai. La 2
reste une mesure à faire en 28.B.

1. **Retouches du bus** (proposition 4) : la règle « au patch qui fait
   foi » convient-elle, ou les retouches du bus vont-elles toujours au
   patch de la partie 1 ?
2. **Durée d'un chargement** : jamais mesurée. Si l'échange tient dans
   quelques millisecondes sans préparation, les deux temps de la
   proposition 5 se réduisent à un seul message à la barre. À mesurer
   en 28.B avant de figer le format.
3. **Queues des effets au changement de bus** : question 3 de la
   slice 39 de `mr-brain`.

**Découpage proposé** :

| Tranche | Contenu | Dépend de |
|---|---|---|
| 28.A | règle du bus entre les deux parties (moteur, hôte, retouches), tests, `SPEC.md` et `manual/20-patch.md` | |
| 28.B | chargement par le nom, « prépare » puis « applique », mesure de la durée d'un chargement | |
| 28.C | retour du nom du patch de chaque partie | |

**État de la 28.A** (codée le 2026-12-29, 427 tests verts, jamais
écoutée ni essayée dans la fenêtre). Propositions 1 à 4 codées telles
qu'écrites. Choix posés en codant, à confirmer à l'essai :

- **La règle est au moteur** (`busOwner` de `engine/Bus.h`,
  `Synth::busOwner`), rejouée par `loadPatch` et par `clearPart`.
  L'hôte de l'app applique la même fonction à ses copies.
- **Une retouche reste dans le patch qui fait foi tant qu'il est
  chargé** : recharger l'autre partie ne la perd pas. Elle est perdue,
  comme toute retouche non sauvée, quand ce patch est remplacé.
- **La marque « modifié »** va au patch qui fait foi, pas à celui de la
  partie visée.
- **Une retouche qui ramène le bus aux défauts** : le patch ne porte
  plus de bus, l'autre partie peut reprendre la main au chargement
  suivant.
- **`miss-tables-render` à deux patchs** suit la règle : un rendu où
  seul le second patch porte un bus change de son. Un patch seul sort
  comme avant.
- **Test repris** : « un patch sans objet bus garde les réglages du
  moteur » devient « retour aux défauts » (proposition 3).

**État de la 28.B** (codée le 2026-12-29, 429 tests verts ; seule la
lecture des SysEx est testée, le chargement dans l'app n'a jamais été
essayé). Propositions 5 et 6 codées. Format dans `SPEC.md`, « Patch
demandé par son nom ».

**Question 2, mesurée le 2026-12-29** (Mac, programme jetable, les
186 patchs du dépôt, trois passes, 558 chargements) :

| | médiane | 95 % | maximum |
|---|---|---|---|
| lecture du fichier | 0,02 ms | 0,05 ms | 255 ms |
| échange dans le moteur | 0,06 ms | 0,09 ms | 0,15 ms |

Les lectures longues sont les premières d'un patch à table de fichier :
`fx/boucle` 255 ms, `exp/maree` 196 ms, `exp/bugle` 127 ms,
`braise` 43 ms, `exp/vitrail` 41 ms. La table est gardée ensuite. Les
deux temps restent : 255 ms dépassent l'avance de 11 tops (0,16 s à
170 BPM). Pas mesuré sur le Pi 5.

Choix posés en codant, à confirmer à l'essai :

- **Trois fils** : lecture sur un fil à part (elle ne retient ni le fil
  MIDI ni le son), échange dans le moteur sur le fil MIDI à la
  réception de « applique », fenêtre mise à jour à son minuteur. Entre
  l'échange et le minuteur (33 ms au plus), la fenêtre montre encore
  l'ancien patch.
- **« Applique » reçu pendant la lecture** : appliqué à la fin de la
  lecture, donc en retard sur la barre. Pour l'éviter à coup sûr,
  `mr-brain` prépare une fois chaque patch de sa table au chargement
  du projet (39.A) : une demande remplacée est lue quand même, pour
  que sa table de fichier reste en mémoire (corrigé le 2026-12-29 ; le
  premier jet ne lisait que le dernier nom demandé).
- **Racine des noms** : le dossier `patches` au-dessus du patch de la
  partie 1 ; sans lui, refus avec un message.
- **Nom irrecevable** (point, `/` de tête, plus de 96 caractères) : le
  message est ignoré sans motif affiché.
- **Retouches non sauvées du patch quitté** : perdues, comme au
  parcours de la 21.E.

**État de la 28.C** (codée le 2026-12-29, 430 tests verts ; la
composition du message et le nom tiré du chemin sont testés, l'envoi
par le port n'a jamais été essayé). Format dans `SPEC.md`, « Patch en
place rendu à `mr-brain` ». Écarts à la proposition 7, à confirmer :

- **Un état à trois valeurs** à la place de « modifié 0 ou 1 » :
  0 partie éteinte, 1 en place, 2 retouché. Sans le 0, `mr-brain` ne
  distinguait pas une partie 2 éteinte d'un patch hors de `patches/` :
  la première se range sans la track 14, le second se refuse.
- **Envoi au minuteur de la fenêtre**, pas à l'instant de l'échange :
  33 ms au plus après un chargement.
- **« Retouché » compte les retouches du bus** quand ce patch fait foi
  (28.A).
- `mr-brain` ignore déjà ce message tant que sa 39.B n'est pas codée
  (`synth_screens.feed` le rejette comme « pas une tranche »).

## Idées consignées le 2026-12-29 (essai avec la MK2 et la DT2, à cadrer)

Notes de l'utilisateur, telles quelles ; la lecture qui suit est à
confirmer. Aucun numéro de slice n'est attribué.

- « il faut un gain dans chaque fx (tout à droite tout le temps pour la
  mémoire) » : une case de gain dans chaque page `FX.<effet>`, toujours
  à la dernière place à droite, pour la retrouver sans regarder.
- « dble click sur SCENE peut amener aux FX » : geste de la MK2, noté
  dans `mr-brain/ARBITRAGES.md` (essai du 2026-12-29).

Fait le même jour côté `mr-brain` (v0.89.1), sans changement de l'app :
sur la page PERF, `mr-brain` incruste le pattern de la DT2, `SAVED` ou
`UNSAVED`, la partie visée et un témoin de notes.

## Slice 29 : les CC de la DT2 règlent les macros, les effets, puis tout paramètre du patch (cadrée le 2026-12-29, arbitrée le 2026-12-30 ; 29.A à 29.D codées le 2026-12-30, v0.83.0, jamais essayées)

Exemple visé : track 13 de la DT2 en machine MIDI, `VAL3` assigné au
CC 72. Trig du pas 5 tenu, encodeur de `VAL3` tourné à 110 : ce pas
seul joue avec la macro 3 de la partie 1 ouverte, les autres pas
gardent la valeur de la track. Même geste avec `VAL9` sur le CC 81 :
le niveau de l'effet de la case 2 est verrouillé sur ce pas.

Demandé par l'utilisateur le 2026-12-29, dans cet ordre : macros et
effets d'abord, tous les paramètres du patch ensuite.

**Ce qui existe déjà** :

- La DT2 émet la valeur verrouillée avec la note du pas, puis la valeur
  de la track au trig suivant ; un CC n'est émis que s'il change, et il
  est réémis une fois au premier trig après un changement de pattern
  (sonde C, `mr-brain/ARBITRAGES.md`, « Constats track MIDI de la
  DT2 »).
- `mr-brain` recopie à l'app tous les CC des canaux 13 et 14 (34.A).
  Rien à coder de ce côté pour cette slice.
- L'app ne lit que le CC 1 (molette), les CC 120 et 123, la pression et
  le pitch bend (`host/Player.cpp`, `fromMidi`). Tout autre CC est
  ignoré.
- Les propositions 4 à 6 de la slice 21 (macros en CC, table courte de
  CC de base, base et décalage) et sa tranche 21.B n'ont jamais été
  confirmées ni codées. **Cette slice les remplace.**

**Les deux plafonds, à connaître avant d'arbitrer** :

- **16 `VAL` par track de la DT2** (`VAL1` à `VAL8` sur `[FLTR]`,
  `VAL9` à `VAL16` sur `[AMP]`). Quoi que l'app sache lire, un pattern
  ne verrouille que 16 réglages par partie.
- **Un patch compte 267 paramètres** (`param::count`), plus ceux du
  bus. Un canal MIDI n'offre que 128 numéros de CC, dont une partie est
  prise (0, 1, 32, 120 à 127). Une table fixe « un CC par paramètre »
  ne tient donc pas ; la table NRPN du principe 5 ne sert pas ici, la
  DT2 n'émet pas de NRPN.

**Propositions, à confirmer** :

1. **Canal de la partie.** Les CC sont lus sur le canal de chaque
   partie (13 et 14), comme les notes. Rien sur le canal 16, qui reste
   celui des commandes de la MK2. ok
2. **Valeur absolue.** Le CC pose la valeur : 0 à 127 sur toute la
   plage du réglage, comme une case de page (0 à 127, ou -64 à 63 pour
   un réglage bipolaire). Un réglage à crans prend le cran le plus
   proche. C'est ce que la DT2 envoie : une valeur, pas un écart. OK
3. **Valeur de jeu, pas retouche du patch.** Un CC reçu ne marque pas
   le patch comme retouché et n'est pas écrit par `Cmd` + `S` : la
   valeur vit dans le pattern de la DT2. Sans cela, chaque verrou
   ferait écrire `PATCH NOT SAVED` au rangement (slice 39 de
   `mr-brain`). La page affiche la valeur reçue. OK
4. **Retour à la valeur du patch** au chargement d'un patch : les
   valeurs reçues en CC sont oubliées, celles du nouveau patch valent
   jusqu'au prochain CC. La DT2 réémet les siennes au premier trig du
   pattern. ok
5. **Macros : CC 70 à 77**, macros 1 à 8 de la partie. À assigner à
   `VAL1` à `VAL8`. Une macro reste une source de modulation : elle
   agit par ses routes, rien ne change dans le moteur. OK
6. **Effets, niveau des 8 cases : CC 80 à 87**, cases `FX1` à `FX8` de
   la page `FX` (une case = un effet = son niveau, slice 26). OK
7. **Effets, envois de la partie vers le bus : CC 88 à 90** (delay,
   réverbe, chorus), si la partie les porte comme réglages distincts
   des cases ; sinon ces numéros restent libres. À vérifier en codant. OK
8. **Réglages des pages d'effets** (`FX.FILT`, `FX.COMB`, `FX.NOISE`,
   `FX.DIST`, `FX.GATE`, `FX.DROP`, `FX.FLNG`, `FX.LFO`, et les pages
   du bus `FX.DLY`, `FX.REV`, `FX.CHOR`) : pas de numéro fixe. Ils
   passent par la table du patch (proposition 10), comme tout autre
   paramètre. OK
9. **Bus.** Un CC qui vise un réglage du bus est accepté sur le canal
   de l'une ou l'autre partie et règle le bus qui joue (celui du
   porteur, slice 28). Il n'est pas écrit dans le patch porteur. OK
10. **Tout paramètre : une table de CC dans le patch.** Le patch porte
    un objet `"cc"` : numéro de CC vers nom de paramètre, 16 entrées au
    plus (le plafond de la DT2). Exemple :
    `"cc": {"20": "cutoff", "21": "res", "22": "fx.dist.mix"}` (noms
    des paramètres de `engine/Params.cpp`).
    Numéros permis : 20 à 31 et 102 à 119, hors des blocs fixes des
    propositions 5 à 7. Un patch sans table n'a que les blocs fixes. OK
11. **Table par défaut**, pour un patch sans objet `"cc"` : CC 20
    fréquence du filtre 1, CC 21 sa résonance, CC 22 niveau du patch
    (`level`), CC 23 à 27 libres. Reprend l'idée de la proposition 5 de
    la slice 21. Liste à arrêter en codant. OK
12. **Assigner depuis la page** (tranche à part) : un geste sur la
    case d'une page pose ce paramètre dans la première entrée libre de
    la table du patch, et l'écran dit son numéro de CC. Geste à
    arbitrer (au clavier du Mac d'abord). Sans ce geste, la table se
    remplit à la main dans le fichier du patch. OK
13. **Lissage.** Une valeur de CC saute par marches de 1 / 127 ; un
    verrou la fait sauter d'un coup. Le réglage rejoint sa cible par la
    rampe qui sert déjà aux encodeurs, s'il y en a une ; sinon une
    rampe courte, de l'ordre d'un bloc. À mesurer à l'écoute sur la
    fréquence d'un filtre. OK
14. **Affichage.** La page `PERF` montre déjà la valeur des macros :
    elle montrera la valeur reçue. Rien d'autre à dessiner dans cette
    slice. OK

**Découpage proposé** :

| Tranche | Contenu | Dépend de |
|---|---|---|
| 29.A | CC lus sur le canal de la partie ; macros (CC 70 à 77) ; valeur de jeu, oubliée au chargement d'un patch (propositions 1 à 5, 14) | |
| 29.B | niveau des 8 cases d'effets (CC 80 à 87), envois (CC 88 à 90), réglages du bus par CC (propositions 6, 7, 9) | 29.A |
| 29.C | table `"cc"` du patch et table par défaut : tout paramètre, 16 entrées au plus (propositions 8, 10, 11, 13) | 29.A |
| 29.D | assigner un paramètre à la table depuis une page (proposition 12) | 29.C |
| 29.E | manuel de `miss-tables` et de `mr-brain` (« Le synthé », « Les réglages du son »), table des CC dans `SPEC.md` | |

**Questions** :

- **Absolu ou décalage ?** La proposition 2 pose la valeur. L'autre
  lecture : le CC déplace le réglage autour de la valeur du patch (64 =
  rien). Elle garde le patch comme repère, mais un `VAL` de la DT2 n'a
  pas de position « rien » visible. plutot absolu
- **Une valeur reçue en CC survit-elle à un changement de pattern sans
  changement de patch ?** Proposé : oui, elle reste jusqu'au prochain
  CC ou au prochain chargement de patch. ok
- **Les encodeurs de la MK2 et le CC se disputent le même réglage** :
  proposé, le dernier venu l'emporte, sans prise en charge de la
  valeur. ok
- **Paramètres sans sens en cours de note** (type de machine, table
  d'onde, nombre de voix) : acceptés dans la table, ou refusés ? Un
  verrou sur la table d'onde est un cas voulu ; un changement de
  machine en cours de note peut claquer. refusé
- **Canal 16** : la partie 2 mise sur le canal 16 mêlerait ces CC aux
  commandes de la MK2 (point 10 de l'état de la 21.A). Les numéros
  proposés ici (20 à 31, 70 à 90, 102 à 119) croisent les commandes 16
  à 47 et 102 à 108 : sur le canal 16, les commandes l'emportent. ok

**Sondes à faire sur la DT2, avant 29.A** :

- Un CC envoyé à la DT2 sur un `VAL` assigné, en LIVE REC, est-il
  enregistré en verrous par pas, ou devient-il seulement la valeur de
  la track ? De la réponse dépend qu'on puisse verrouiller depuis la
  MK2, et la piste de la pression en CC (`mr-brain/ARBITRAGES.md`,
  essai du 2026-12-29).
- Les réglages `PB`, `AT` et `MW` de la page `[SRC]` d'une track MIDI
  existent-ils sur la DT2, et se verrouillent-ils par pas ? Si oui, la
  pression verrouillée marche déjà, sans code.

### État de la 29.A et de la 29.B (codées le 2026-12-30, v0.82.0, 446 tests verts, jamais essayées)

« 29 est arbitrée, tu peux coder » (utilisateur, 2026-12-30). Lu
ainsi : les propositions de la slice sont confirmées, et la question 8
de la slice 33 est tranchée comme proposé, 29.A et 29.B gardées, 29.C
et 29.D suspendues. **À confirmer si la lecture est fausse.**

- **Fait** : `host/Player.h` (`cc::firstMacro` 70, `cc::firstCase`
  80, événement `cc`), `host/Player.cpp` (`applyCc`). CC 70 à 77 :
  macros 1 à 8. CC 80 à 87 : `fxN.value` des cases 1 à 8.
- **Canal** (proposition 1) : la règle des notes, sans rien de plus
  strict. Le canal de la partie 2 règle la partie 2 si elle est
  allumée, tout autre canal la partie 1.
- **Valeur absolue** (proposition 2) : valeur / 127. Case bipolaire
  (`FILT`, `GAIN`, `LFO`) : (valeur - 64) / 63, bornée à -1 ; soit
  64 = 0, 127 = +1, 0 et 1 = -1. Case à `OFF` : CC ignoré.
- **Valeur de jeu** (propositions 3 et 4) : sans code de plus. Le CC
  règle le moteur ; la copie du patch que tient la fenêtre, qui porte
  le témoin de retouche et ce qu'écrit `Cmd` + `S`, n'est pas touchée.
  Charger un patch remet les valeurs du patch.
- **Affichage** (proposition 14) : le fil audio publie la valeur des
  macros des deux parties à chaque bloc ; la page `PERF` les dessine et
  se redessine quand elles bougent.
- **Envois** (proposition 7) : `DLY`, `REV` et `CHOR` sont des cases,
  pas des réglages à part. Les CC 88 à 90 ne sont pas lus.
- **Bus par CC** (proposition 9) : rien de codé. Aucun réglage du bus
  n'a de numéro fixe ; il attend la table de la 29.C.
- **`mr-brain`** : rien à coder (34.A recopie les CC des canaux 13 et
  14).

**Limites connues** :

- Pas de lissage (proposition 13, rangée dans la 29.C) : un verrou fait
  sauter la valeur d'un coup. À écouter sur une macro qui ouvre un
  filtre.
- Un encodeur de `PERF` tourné après un CC repart de la valeur du
  patch, pas de la valeur reçue.
- Hors `PERF`, une page au repos montre la valeur du patch ; la valeur
  reçue ne s'y lit que lorsqu'une voix sonne (8.D).
- Une macro agit par ses routes : sur un patch sans route de macro, les
  CC 70 à 77 ne s'entendent pas.
- Les deux sondes sur la DT2 ne sont pas faites.

**Plan d'essai** : track 13 en machine MIDI, `VAL1` à `VAL4` sur les CC
70 à 73, `VAL9` sur le CC 80. Patch à quatre macros (`bass/neuro`),
case 1 `DIST`. 1. `VAL1` tourné : la barre de la macro 1 bouge sur
`PERF`, le son suit. 2. Verrou de `VAL1` sur un pas : ce pas seul
change. 3. `VAL9` verrouillé à 127 sur un pas : ce pas seul sature.
4. Changer de patch : les valeurs reviennent à celles du patch, la DT2
les repose au premier trig. 5. `PATCH NOT SAVED` ne doit pas
apparaître.

### État de la 29.C et de la 29.D (codées le 2026-12-30, v0.83.0, 449 tests verts, jamais essayées)

« oui toute la slice » (utilisateur, 2026-12-30) : la lecture de l'état
précédent était trop courte, 29.C et 29.D ne sont pas suspendues.

- **Table du patch** (proposition 10) : objet `"cc"`, lu et écrit par
  `engine/Patch.cpp` ; 16 entrées, numéros 20 à 31 et 102 à 119. Cible :
  un paramètre par son nom de `engine/Params.cpp` (`filter1.cutoff`, et
  non `cutoff` comme dans l'exemple de la proposition), un réglage du
  bus par `bus.<nom>`, le niveau du patch par `level`. Un objet `"cc"`
  remplace la table par défaut en entier.
- **Table par défaut** (proposition 11), arrêtée : CC 20
  `filter1.cutoff`, CC 21 `filter1.res`, CC 22 `level`. CC 23 à 27 sans
  cible.
- **Course** (proposition 2) : celle de la case de page, par les mêmes
  fonctions que les encodeurs (`courseOf`, `atCourse`, montées de
  `host/Facade.cpp` dans `engine/Params.h`) : octaves pour un réglage en
  Hz, racine cubique pour une durée. Réglage à crans : le plus proche.
- **Bus** (proposition 9) : le CC écrit le bus qui joue
  (`busParams_`), pas l'objet `"bus"` d'un patch du moteur. Le prochain
  patch chargé rechoisit le bus.
- **Rampe** (proposition 13) : aucune rampe n'existait pour les
  encodeurs. Rampe propre aux CC : linéaire, 256 échantillons
  (256 / 48 000 = 5,3 ms), avancée à chaque bloc ; 32 rampes par
  partie, au-delà la valeur est posée d'un coup. Elle vaut aussi pour
  les macros et les niveaux de cases de la 29.A et de la 29.B. Un
  réglage posé depuis la fenêtre arrête la rampe.
- **Assigner depuis une page** (proposition 12) : geste choisi sans
  arbitrage, `C` tenue + touche d'encodeur, sur le modèle de `Retour
  arrière` tenue + touche d'encodeur ; `Maj` en plus retire. Le bandeau
  écrit `CC 23`, `CC OFF 23`, `CC FULL` ou `NO CC`. **Geste à
  confirmer** ; rien depuis la MK2.

**Questions du cadrage, tranchées par défaut sur le « proposé »** :
valeur absolue ; une valeur reçue survit à un changement de pattern
sans changement de patch ; le dernier venu l'emporte entre encodeur et
CC ; canal 16 : les commandes de la MK2 l'emportent (elles sont lues
avant). **Paramètres sans sens en cours de note** : acceptés dans la
table, sans garde.

**Limites connues** :

- Une case de machine de la source se cite par son nom de table
  (`findParam`), pas par le nom que lui donne son modèle.
- Un CC vers une durée d'enveloppe ne vaut qu'à la note suivante (la
  durée est lue à la note).
- La rampe retarde de 5 ms un verrou posé avec sa note : l'attaque
  part de l'ancienne valeur. À écouter sur un filtre ; `glideSamples`
  se règle dans `engine/Patch.h`.
- La page d'un réglage ne dit pas qu'il est dans la table, hors du
  geste `C`.

**Plan d'essai**, à la suite de celui de la 29.A : 6. `VAL5` sur le
CC 20 : le filtre 1 suit, de fermé à ouvert. 7. `C` + touche de la case
`MIX` de `FX.DIST` : le bandeau écrit `CC 23` ; `VAL6` sur le CC 23,
verrou sur un pas. 8. `Cmd` + `S`, patch rechargé : le CC 23 vaut
toujours. 9. CC vers `bus.delay.feedback` : la queue s'allonge, le
témoin de retouche ne s'allume pas.

## Notes du 2026-12-30 : chaîne d'effets par défaut, effets nouveaux, cible des LFO, séquenceur `SEQ` (cadrées le 2026-12-30 en slices 30 à 33 ; slices 30 à 33 arbitrées le même jour ; slice 30 codée, slice 31 codée de 31.A à 31.D, slice 32 codée, slice 33 codée en 33.A et 33.B)

Notes de l'utilisateur, telles quelles :

- « je veux reprendre le menu FX, avec une chaine d'effets par defauts,
  surchargée eventullement par patch, et les autres à défaut et pas à
  none »
- « je veux supprimer le mode mpc dont je ne me sert pas, il prends le
  comporteement du mode KEYS actuel »
- « le mode KEYS = TRACK lui ne joue pas un pad mais est un séquenceur à
  la Elektron (16 pas par page = 1mesure / 8 pages possibles), il
  devient l'equivalent d'une track DT2 »
- « dans ce nouveau mode SEQ, on active un trig au pad (en stockant
  VEL/KEY/AFtertouch/LENGTH), on a accès au menu TRIG Elektron (avec
  retrig, prob, conditionnals, ...) => reprendre la mise en page et les
  icones »
- « on peut p-lock des parametres »
- « un menu LFO plus accéssible qui permet de choisir (à la Elektron)
  la cible du param (plus facilement qu'actuellement) »
- « un nouvel FX (clipper si pas dispo en DIST actuellement) et un FX
  equalizer, et un auto-gain qui limite à -6DBFS »
- « la sequence de ce mode peur etre copy/paste/clear et elle est
  sauvée avec les patch en cours dans le projet, au program change on
  la charge automatiquement »
- « on peut copier un ARP ou un ASEQ dans cette SEQ »

**Arbitré le 2026-12-30** (réponses de l'utilisateur) :

- **Le séquenceur vit dans `miss-tables`** : l'app tient la séquence et
  la joue sur sa clock. `mr-brain` n'en est que la façade (pads, LED,
  écrans de la MK2).
- **`SEQ` séquence toute track sélectionnée** : les 16 tracks de la DT2
  et les deux parties du synthé. Il remplace la grille `STEP` de la
  slice 27 de `mr-brain`, jamais codée.
- **La chaîne d'effets par défaut est fixe, dans le code** : la même
  pour tous les projets, le patch la surcharge case par case.
- **Le plafond à -6 dBFS est en sortie, à la place du limiteur** : une
  seule correction sur la somme des parties, des échos et de la
  réverbe.

**Découpage en slices** (numéros à confirmer) :

| Slice | Contenu | Dépend de |
|---|---|---|
| 30 | chaîne d'effets par défaut, plus de case à `OFF` | |
| 31 | effets `CLIP` et `EQ`, plafond de sortie à -6 dBFS | 30 pour la place dans la chaîne |
| 32 | cible et profondeur sur la page `LFOn` | |
| 33 | séquenceur `SEQ` dans l'app | |
| `mr-brain` 40 | mode `MPC` retiré, mode `SEQ`, façade du séquenceur | 33.A, 33.B |

## Slice 30 : chaîne d'effets par défaut (cadrée et arbitrée le 2026-12-30 : propositions 1 à 9 confirmées ; codée le 2026-12-30, v0.84.0, jamais essayée)

Exemple visé : `bass/sub` ne cite aucune case. Chargé, sa page `FX`
montre `DIST` `CHOR` `DLY` `REV` `FILT` `EQ` `CLIP` `GAIN`, toutes à 0 :
il sonne comme avant, et monter la case 1 sature sans avoir à choisir
un effet. `acid/tordu` cite `"fx1.type": "LOFI"` : sa case 1 porte
`LOFI`, les sept autres celles de la chaîne par défaut.

**Ce qui existe** : 8 cases par partie, `OFF` par défaut ; une case =
un effet = son niveau, 0 pour hors circuit (26.A) ; un effet une seule
fois par partie. Relevé du 2026-12-30 dans `patches/` hors `essais/` :
157 cases citées (59 `REV` + 42 `DIST` + 23 `CHOR` + 22 `DLY` +
5 `LOFI` + 4 `FLNG` + 2 `NOISE`), toutes dans les cases 1 à 3 ; `DIST`
est en case 1 dans 41 patchs.

**Propositions, à confirmer** :

1. **Chaîne d'usine** : `DIST`, `CHOR`, `DLY`, `REV`, `FILT`, `EQ`,
   `CLIP`, `GAIN`, cases 1 à 8. Les quatre premiers sont les quatre
   effets les plus cités (59 + 42 + 23 + 22 = 146 cases sur 157) ;
   `EQ` et `CLIP` viennent de la slice 31 ; `GAIN` est en dernière
   case, à droite (idée du 2026-12-29). Avant la slice 31, les cases 6
   et 7 portent `LOFI` et `COMB`. => ok
2. **Surcharge par le patch** : une case citée (`fxN.type`) prend
   l'effet du patch ; une case non citée prend celui de la chaîne, à 0. => CHOR peut aussi être un FLANG, le type de disto, les param de dly ou rev peuvent varier d'un patch à l'autre 
3. **Doublon** : un effet ne se pose qu'une fois. Si le patch cite en
   case 1 un effet que la chaîne porte ailleurs (`REV` en case 1 dans
   19 patchs, alors que la chaîne le porte en case 4), la case de la
   chaîne prend le premier effet de la chaîne encore absent, sinon le
   premier type absent dans l'ordre des rangs. ok
4. **Plus d'`OFF`** : la valeur sort du choix d'une case (`Ctrl` +
   encodeur). Un ancien patch qui écrit `"fxN.type": "OFF"` est lu
   comme une case non citée. ok
5. **Son inchangé** : une case à 0 est hors circuit. Les 128 patchs de
   la bibliothèque et les rendus de référence d'`essais/` doivent
   sortir à l'octet près ; à vérifier par les tests de rendu, effet
   par effet (`GAIN`, `FILT` et `LFO` sont bipolaires : leur neutre
   est 0). ok
6. **Écriture** : sauver n'écrit que les cases qui s'écartent de la
   chaîne (type différent, ou valeur non nulle). Un patch sans effet
   reste sans clé `fx`. ok
7. **Menu `FXSET`** : il parcourt les 8 effets de la chaîne dans
   l'ordre des cases, puis `BUS`, que l'effet soit à 0 ou non. ok
8. **Routes et CC** : `fxN.value` reste la destination. Les CC 80 à 87
   de la slice 29 (niveau des 8 cases) ont toujours un effet sous la
   main. ok
9. **Coût** : une case à 0 ne doit rien coûter. À mesurer sur le banc
   avant et après (8 effets posés au lieu de 0 à 3). ok

**Questions** :

- « Reprendre le menu FX » : la demande s'arrête-t-elle à la chaîne par
  défaut, ou vise-t-elle aussi la mise en page du menu (l'idée du
  2026-12-29, un gain en dernière case de chaque page `FX.<effet>`,
  n'a pas de slice) ?
- `LOFI`, `COMB`, `NOISE`, `KILL`, `GATE`, `DROP`, `FLNG` et `LFO`
  restent hors de la chaîne d'usine : accessibles en changeant le type
  d'une case, comme aujourd'hui. Suffisant ? => ou en page 2 ?
- La case `LFO` module « la case placée juste avant elle » : dans une
  chaîne toujours pleine, sa place compte toujours. Rien à changer, à
  dire dans le manuel.

**Arbitré le 2026-12-30** : « tout est ok pour la 30 ». Les
propositions 1 à 9 sont confirmées. Les trois questions sont lues sur
leur version proposée : la demande s'arrête à la chaîne par défaut (le
gain en dernière case de chaque page reste une idée sans slice), les
effets hors chaîne se posent en changeant le type d'une case, la case
`LFO` ne change pas.

**Découpage proposé** : 30.A chaîne d'usine et lecture des patchs
(propositions 1 à 5, 9) ; 30.B écriture, menu `FXSET`, manuel
(propositions 6 à 8).

### État de la slice 30 (codée le 2026-12-30, v0.84.0, 452 tests verts, jamais essayée dans l'app)

- **Chaîne d'usine** (proposition 1) : `efx::chain` dans
  `engine/Params.h`, `DIST` `CHOR` `DLY` `REV` `FILT` `LOFI` `COMB`
  `GAIN`. C'est le défaut de `fxN.type` dans la table des paramètres :
  `defaultPatch()` la porte.
- **Lecture** (propositions 2 à 4) : `applyChain` dans
  `engine/Patch.cpp`, `efx::fillChain` pour la règle des doublons. Une
  case citée à `OFF` vaut « non citée ». Ajout : une valeur écrite sans
  type (sans effet jusqu'ici) est remise à 0, sinon elle ferait jouer
  l'effet de la chaîne.
- **Son inchangé** (proposition 5), vérifié : les 217 patchs de
  `patches/` (bibliothèque et `essais/`) rendus par
  `miss-tables-render` avant et après, empreintes MD5 comparées :
  0 différence sur 217.
- **Écriture** (proposition 6), avec un écart : une case qui joue écrit
  toujours son type, même si c'est celui de la chaîne. Sans cela, un
  patch sauvé avec `LOFI` en case 6 deviendrait un `EQ` le jour où la
  slice 31 change la chaîne. Si le texte ne rend pas les 8 cases (deux
  effets échangés à 0), les 8 types sont écrits.
- **Choix d'un effet** (proposition 4) : `Facade::turn` saute `OFF` et
  les effets posés dans une autre case, butée aux deux bouts.
- **Menu `FXSET`** (proposition 7) : rien à coder, il suit déjà les
  cases ; il montre désormais 6 pages d'effets puis `BUS` sur un patch
  sans case citée (`LOFI` et `GAIN` n'ont pas de page).
- **Coût** (proposition 9), mesuré sur le Mac par `miss-tables-bench`,
  186 situations : moyenne 97,5 µs avant, 101,8 µs après, soit
  + 4,3 µs par bloc de 1 333 µs (0,3 %), dans toutes les situations.
  La proposition disait « ne doit rien coûter » : ce n'est pas tout à
  fait le cas, les inserts à 0 sont encore parcourus à chaque
  échantillon. **Non optimisé** : sauter un insert au repos demande de
  vérifier qu'il se rallume sans clic. À décider après mesure sur le
  Pi 5.

**Limites connues** :

- `OFF` reste une valeur du moteur (`Synth::setParam`, anciens
  essais) : une case mise à `OFF` par ce chemin est une case vide. La
  fenêtre n'y mène plus.
- Le moteur ne joue que la première case d'un effet posé deux fois.
  La fenêtre n'en pose plus ; un fichier écrit à la main avec deux fois
  le même effet garde la règle d'avant.
- Les essais qui posaient un effet dans une case libre partent
  maintenant d'un patch aux 8 cases à `OFF` (`testing::bare`).
- Slice 29.B : le CC d'une case règle l'effet de la chaîne dès le
  chargement ; les CC 80 à 87 ont toujours une cible.

**Plan d'essai** : 1. Charger `bass/sub` : 8 effets à 0 sur la page
`FX`, son inchangé. 2. Monter la case 1 : saturation. 3. `Ctrl` +
encodeur de la case 1 : les effets des autres cases sont sautés, pas
d'`OFF`. 4. `X` : 6 pages d'effets puis `BUS`. 5. `Cmd` + `S` puis
relire le fichier : seule la case montée y est. 6. Charger un patch à
`REV` en case 1 (`perc/shaker`) : `DIST` est passé en case 4.

## Slice 31 : effets `CLIP` et `EQ`, plafond de sortie à -6 dBFS (cadrée et arbitrée le 2026-12-30 : propositions 1 à 9 confirmées, questions tranchées ; 31.A à 31.D codées le 2026-12-30, v0.85.0, jamais écoutées ; 31.E à cadrer)

**Ce qui existe** : `DIST` a un type `HARD` (borne à -1 / +1), mais
c'est une saturation : drive de 0 à +36 dB, niveau de sortie compensé
sur un sinus de référence. Elle n'a pas de seuil réglable et ne garantit
pas une crête. Aucun égaliseur. Un limiteur unique en sortie, au plein
niveau, après `bus.drive`.

**Arbitré le 2026-12-30** : le plafond à -6 dBFS est en sortie, à la
place du limiteur.

**Propositions, à confirmer** :

1. **`CLIP`, un type de case nouveau**, distinct de `DIST`. La case
   règle le seuil : 0 = hors circuit, 1 = seuil à -24 dBFS, en parts
   égales de dB. Rien n'est compensé : ce qui dépasse est coupé.
2. **Page `FX.CLIP`** : `KNEE` (de l'écrêtage dur à l'arrondi), `GAIN`
   de rattrapage en dernière case (de 0 à +24 dB). Suréchantillonnage
   x4, par le même étage que `DIST`.
3. **`EQ`, un type de case nouveau**, trois bandes : étagère basse,
   cloche médium, étagère haute. La case dose la courbe : 0 = hors
   circuit, 1 = les gains de la page en entier.
4. **Page `FX.EQ`**, 8 cases : `LO.F` `LO.G` `MID.F` `MID.G` `MID.Q`
   `HI.F` `HI.G` `GAIN`. Gains de -12 à +12 dB, comme `GAIN`.
5. **Types** : 14 valeurs aujourd'hui, 16 avec `CLIP` et `EQ` (15 si
   `OFF` sort, slice 30) ; les deux entrent dans la chaîne d'usine en
   cases 6 et 7.
6. **Plafond de sortie** : le limiteur de sortie garde sa place, son
   plafond passe du plein niveau à -6 dBFS (par défaut : réglable,
   voir les arbitrages). Sous -6 dBFS, gain 1 et
   sortie inchangée au bit près.
7. **Lecture d'« auto-gain »** : il ne fait que baisser. Un son faible
   n'est pas remonté.
8. **Rendus qui changent** : tout rendu dont la crête dépasse
   -6 dBFS. Les rendus de référence et les jeux de `miss-match` sont à
   refaire après, pas pendant un entraînement.

**Arbitré le 2026-12-30** (annotations de l'utilisateur dans ce
fichier, citées telles quelles) :

- **Propositions 1 à 8 : « ok ».**
- **`CLIP` à part** : « je pense qu'on va implémenter un clipper avec
  plusieur paremetres des clipping donc c'est spécifique ». Le type
  `HARD` de `DIST` ne suffit pas.
- **Plafond réglable** : « réglage ». Une case de la page `BUS`,
  -6 dBFS par défaut.
- **Crête vraie** (entre échantillons), pas crête d'échantillon.
- **Le rendu hors ligne ne passe pas par le plafond** : « non ».
  `miss-tables-render` garde sa sortie d'aujourd'hui ; les relevés de
  niveau de ce journal, les rendus de référence et les jeux de
  `miss-match` ne bougent pas. La proposition 8 n'a donc plus d'objet
  pour les rendus : seule la sortie de l'app change.
- **Remonter les sons faibles** : « ça harmoniserait la banque de
  presets ? si oui ok ». Réponse ci-dessous : non, pas proprement. La
  proposition 7 (plafonner seulement), elle-même marquée « ok », reste.

**Réponse à la question de l'utilisateur** (un gain suivi en sortie
harmoniserait-il la banque ?) : non, pour trois raisons.

- Il agit sur la somme des deux parties, des échos et de la réverbe,
  pas sur un patch : un patch faible joué avec un patch fort n'est pas
  remonté.
- Il suit le jeu : une note seule, un accord, une queue de réverbe ne
  reçoivent pas le même gain. Le niveau pompe, et les queues remontent.
- Il écrase la dynamique de jeu (vélocité, accent).

Le moyen propre existe déjà : la clé `level` du patch (slice 22.B,
case `VOL` de la page `AMP`), faite pour mettre deux patchs à égalité.

**Proposition 9, confirmée le 2026-12-30** (« harmoniser la banque par
level, oui ») :

9. **Harmoniser la banque hors ligne** : un passage de
   `miss-tables-render` mesure chaque patch de la bibliothèque sur une
   note de référence et écrit dans sa clé `level` l'écart à un niveau
   visé. À faire hors d'un entraînement de `miss-match`. Note, niveau
   visé et mesure (crête ou sonie) à arrêter en cadrant la tranche
   31.E.

**Trois questions tranchées le 2026-12-30** (« ok » aux trois) :

- **Page `FX.CLIP`** : `THR` (le seuil, doublé par la case), `KNEE`,
  `SHAPE` (forme : dur, doux, tangente), `ASYM` (seuil différent en
  haut et en bas), `MIX`, `GAIN`.
- **Crête vraie** : détecteur suréchantillonné x4 et courte
  anticipation ; le retard de sortie de l'ordre de la milliseconde est
  accepté.
- **Case du plafond** sur la page `BUS`, de -12 à 0 dBFS, -6 par
  défaut ; sa place sur la page à choisir en codant.

**Découpage proposé** : 31.A `CLIP` ; 31.B `EQ` ; 31.C plafond de
sortie réglable, en crête vraie ; 31.D manuel ; 31.E niveaux de la
banque (proposition 9).

### État de la slice 31 (31.A à 31.D codées le 2026-12-30, v0.85.0, 458 tests verts, jamais écoutées ni essayées dans l'app ; 31.E non cadrée)

- **`CLIP`** (31.A, propositions 1, 2, 5) : `fx::Clip` dans `libs/fx`,
  type `CLIP` en fin de table (rang 15). La case règle le seuil :
  -24 dB x valeur. Page `FX.CLIP` : `THR` `KNEE` `SHP` `ASYM` – –
  `MIX` `GAIN`. `THR` est la valeur de la case elle-même : la page est
  hors de `icon::pages()`, une par case (`icon::clipPage`), et le menu
  `FXSET` prend celle de la case qui porte `CLIP`. Formes : `HARD`
  (cubique), `SOFT` (parabole), `TANH` ; à `KNEE` 0 les trois sont le
  même écrêtage dur. `ASYM` abaisse un seuil de 12 dB au plus.
  Suréchantillonnage x4 par les demi-bandes de `DIST`, retard de 35
  échantillons en circuit.
- **`EQ`** (31.B, propositions 3 à 5) : `fx::Eq`, type `EQ` (rang 16),
  étagère basse, cloche, étagère haute, gain de sortie ; la case
  multiplie tous les dB. Page `FX.EQ`.
- **Chaîne d'usine**, arbitrée le 2026-12-30 après le code (« le
  rangement : DIST FILT EQ CLIP CHOR DLY REV GAIN », puis « on met
  LOFI » à la place de `FILT`, jugé redondant avec la page `FILTER`) :
  `DIST` `LOFI` `EQ` `CLIP` `CHOR` `DLY` `REV` `GAIN`, les inserts à
  gauche, les envois au bus à droite, `GAIN` en dernier. `FILT` reste
  un type, posé à la main. Elle remplace
  l'ordre de la proposition 1 de la slice 30 (`DIST` `CHOR` `DLY` `REV`
  `FILT` `EQ` `CLIP` `GAIN`). C'est un rangement d'écran : les envois
  sont pris après les inserts et `GAIN` quelle que soit leur case, le
  son ne change pas. Les CC 80 à 87 suivent les cases (CC 81 : `LOFI`,
  CC 84 à 86 : `CHOR`, `DLY`, `REV`). Un patch qui cite `REV` en case 1
  voit `DIST` passer en case 7.
- **Plafond** (31.C, propositions 6 et 7) : `fx::Ceiling`, réglage
  `bus.ceiling` (-12 à 0 dBFS, -6 par défaut), case `CEIL` en dernière
  place de la page `BUS`. Crête vraie par interpolation x4 (12
  coefficients par phase), anticipation de 48 échantillons, sortie
  retardée de 54 échantillons (1,1 ms), remontée de 10 s comme le
  limiteur. `Synth::setOutputCeiling` : fermé par défaut (limiteur
  d'avant, rendu hors ligne), ouvert par l'app.
- **Son inchangé**, vérifié : les 217 patchs de `patches/` rendus par
  `miss-tables-render` construit avant et après, fichiers comparés à
  l'octet : 0 différence sur 217.
- **Coût**, mesuré sur le Mac par bloc de 64 échantillons (1 333 µs) :
  plafond 1,1 µs sous le seuil et 2,3 µs au travail ; `CLIP` 5,8 µs en
  circuit ; `EQ` 0,35 µs en circuit. À 0, `CLIP` et `EQ` ne calculent
  rien. Le banc `miss-tables-bench` n'a pas été relancé.
- **Manuel** (31.D) : « Effets » (sections `CLIP`, `EQ`, plafond de
  sortie, tables), « Bus », « Implémentation : effets », « Écrire un
  patch », « État ». Les images des deux pages ne sont pas générées.

**Écarts au cadrage, à confirmer** :

- **Noms des cases de `FX.EQ`** : `MD.F` `MD.G` `MD.Q` au lieu de
  `MID.F` `MID.G` `MID.Q`. Un nom de case tient en 24 pixels, `MID.F`
  en demande 29.
- **Courbe d'`EQ` plate par défaut** (gains à 0) : monter la case seule
  ne s'entend pas, il faut régler la page. Autre choix possible : une
  courbe d'usine non plate.
- **`CLIP` n'a pas de retrait du continu** : `ASYM` décentre le son.
- **Le seuil de `CLIP` n'est pas une crête garantie** : la descente x4
  laisse jusqu'à 1 dB de dépassement sur un sommet plat. La crête est
  tenue par le plafond de sortie.
- **Formes `HARD` et `SOFT` proches** à l'oreille probable (cubique
  contre parabole) ; `TANH` s'en distingue. À juger à l'écoute.

**Limites connues** :

- Le plafond retarde la sortie de l'app de 1,1 ms, en plus de la
  carte son.
- `mr-brain` n'est pas touché : la page `BUS` et les deux pages
  nouvelles arrivent par les écrans de l'app.
- Un patch qui porte un bus pour sa réverbe porte aussi `ceiling` :
  la sauvegarde ne l'écrit que s'il s'écarte de -6.

**Plan d'essai** : 1. Charger `bass/sub`, page `FX` : `DIST` `LOFI` `EQ` `CLIP` `CHOR` `DLY` `REV` `GAIN`,
à 0, son inchangé. 2. Monter la case 4 : la valeur
s'écrit en dB, le son s'écrête passé le niveau du patch. 3. `X` jusqu'à
`FX.CLIP` : `THR` bouge avec la case ; `KNEE`, `SHP`, `ASYM`, `GAIN`
s'entendent. 4. Case 3 à fond, page `FX.EQ` : `LO.G` et `HI.G`
changent le son, baisser la case ramène la courbe à plat. 5. Page
`BUS`, `CEIL` : jouer un accord fort, la sortie ne passe pas la valeur
lue sur un crête-mètre externe ; à 0 dB, le niveau d'avant. 6. Juger
le retard de 1,1 ms au jeu sur les pads.

## Slice 32 : cible et profondeur sur la page `LFOn` (cadrée et arbitrée le 2026-12-30 : propositions 1 à 7 confirmées, trois questions tranchées ; 32.A et 32.C codées le 2026-12-30, v0.86.0, 32.B codée le 2026-12-30, v0.87.0, jamais essayées)

Exemple visé : page `LFO1`, case `DEST` tournée : la liste des cibles
défile à l'écran, rangée par module ; arrêtée sur `FILTER1 FREQ`, puis
`DEP` montée à 40 : le LFO 1 balaie le filtre. Aujourd'hui il faut
ouvrir la zone `MOD`, trouver une route libre parmi 32 et y régler
source, cible et profondeur.

**Ce qui existe** : 4 LFO par voix ; leur cible passe par les 32 routes
(pages `MOD1` à `MOD4`). La page `LFOn` reprend déjà les cases des
Elektron (`SPD`, `MULT`, `FADE`, `MODE`, forme, phase), sans `DEST` ni
`DEP`.

**Propositions, à confirmer** :

1. **Page `LFOn` case pour case celle du Digitone II** : `SPD` `MULT`
   `FADE` `DEST` en haut, `WAVE` `SPH` `MODE` `DEP` en bas. À relever
   dans le manuel du Digitone II avant de coder, comme pour la 24.D.
2. **`DEST` et `DEP` règlent la route principale du LFO** : la première
   route dont la source est `lfoN`. S'il n'y en a pas, `DEST` en ouvre
   une dans la première route libre. Aucun réglage nouveau dans le
   patch : ce sont deux vues sur une route.
3. **Liste des cibles par module**, dans l'ordre des zones de l'app
   (`SRC`, `OP`, `MIXER`, `FILTER`, `RESO`, `AMP`, `FX`...), sur
   l'écran gauche pendant que la case tourne. Les destinations sans
   effet (durées d'enveloppe, réglages à crans, bus) n'y figurent pas.
4. **`DEST` à `---`** : la route principale est vidée.
5. **Les autres routes du même LFO** restent dans `MOD`. La page le
   dit : `+2` à côté de `DEST` quand deux autres routes partent de ce
   LFO.
6. **Pas d'un LFO** : la case `LEN` quitte la page si les 8 places
   sont prises ; place à trouver en codant (seconde page `LFOn`).
7. **Viser en tournant** (tranche à part) : `DEST` tenue, le premier
   encodeur tourné sur n'importe quelle page devient la cible.

**Arbitré le 2026-12-30** (annotations de l'utilisateur dans ce
fichier) :

- **Propositions 1 à 7 : « ok ».**
- **La cible est appliquée à chaque cran**, sans validation : on
  entend en cherchant.
- **LFO seuls** « pour le moment » : les enveloppes libres gardent
  leurs routes dans `MOD`.
- **Une seule cible par LFO** sur la page ; pas de `DEST2`.

**Découpage proposé** : 32.A `DEST` et `DEP` sur la page, liste par
module (propositions 1 à 6) ; 32.B viser en tournant ; 32.C manuel.

### État de la slice 32 (32.A et 32.C codées le 2026-12-30, v0.86.0 ; 32.B codée le 2026-12-30, v0.87.0, 462 tests verts ; jamais essayées dans l'app)

- **Page `LFOn`** (proposition 1) : `SPD` `MULT` `FADE` `DEST` /
  `WAVE` `SPH` `MODE` `DEP`, d'après le relevé de `DIGITONE.md`
  (« Page LFO : relevé de l'écran », 2026-12-26) ; rien de plus n'a été
  relevé. `SHP` et `PHS` s'appellent `WAVE` et `SPH`.
- **Deux vues sur une route** (proposition 2) : rangs de page
  `icon::lfoDestFirst + lfo` et `icon::lfoDepthFirst + lfo`, hors de la
  table des paramètres ; `icon::mainRoute` donne la première route dont
  le LFO est la source. Aucun réglage nouveau dans le patch, aucun
  changement du moteur ni de l'app : `Facade::turn` rend ses
  changements sur la route (`routeSourceFirst`, `routeDestFirst`,
  `param::ofRoute`), que l'hôte savait déjà appliquer.
- **Liste** (proposition 3) : `icon::offeredDests`, les modules de
  `destGroups()` mis bout à bout ; à l'encodeur touché, 5 lignes sur
  l'écran gauche à la place des cases 1 à 3, la cible en service au
  milieu en vidéo inverse. Cible appliquée à chaque cran.
- **`---`** (proposition 4) : un cran sous la première cible libère la
  route (`setRoute`, profondeur à 0).
- **Autres routes** (proposition 5) : `+N` sous le cadre de `DEST`.
- **`LEN`** (proposition 6) : page `LFOnB`, que le module `LFO` ne
  montre que pour un LFO en forme `step` (`Facade::follow`).
- **Manuel** (32.C) : « Modulation », section « Viser une cible depuis
  la page du LFO » ; images du manuel refaites par `manual/icones.sh`
  (10 fichiers changés : la page LFO, et les pages d'effets et du bus
  qui suivent la chaîne et la case `CEIL` de la slice 31).

**Écarts au cadrage, à confirmer** :

- **Ordre des modules de la liste** : celui des routes (`OP1` à `OP4`,
  `SRC`, `MATRIX`, `FILTER1`, `FILTER2`, `RESO`, `AMP`, `ENV`, `LFO`,
  `ROUTE`, `FX`, `MACRO`, `VOICE`, `ACCENT`), pas « l'ordre des zones
  de l'app » de la proposition 3. Une seule liste pour `MOD` et pour
  `DEST`.
- **Ouverture d'une route** : le premier cran de `DEST` ouvre la route
  sur la cible d'une route neuve (`op1.level`, profondeur 0), le cran
  suivant commence à défiler. Un changement ne porte qu'un réglage :
  ouvrir sur une autre cible demanderait deux changements d'un coup.
- **`Ctrl` ou `Alt` + `DEST`** : saut de module en module, ajouté.
- **`LEN` sur une page à part, conditionnelle** : un LFO qui n'est pas
  en forme `step` n'a plus de case `LEN`.
- **Route principale vidée** : s'il reste une autre route de ce LFO,
  elle devient la principale et la case la montre.

**Limites connues** :

- `mr-brain` n'est pas touché : la page et la liste arrivent par les
  écrans de l'app ; l'encodeur touché de la MK2 doit faire apparaître
  la liste, à vérifier sur la machine.
- La table de CC du patch (`C` tenue + touche d'encodeur) ne prend ni
  `DEST` ni `DEP`.
- Un patch dont le LFO vise une cible hors liste (lue du fichier) :
  le premier cran repart du début de la liste.

### 32.B : viser en tournant (arbitrée et codée le 2026-12-30, v0.87.0, jamais essayée)

Exemple : page `LFO1`, `L` tenue ; flèche vers `FILTER`, touche de
l'encodeur `FREQ` : la page `LFO1` revient, `DEST` écrit `FILTER1`
`FREQ`, il reste à monter `DEP`.

**Arbitré le 2026-12-30** (trois questions posées avant de coder, plus
une quatrième après constat) :

- **Fenêtre du Mac : `L` tenue.** Aucun encodeur ne s'y « tient » ;
  même modèle que `C` tenue (29.D) et `Retour arrière` tenue.
- **Après la visée : retour à la page `LFOn`**, `DEST` montre la cible,
  `DEP` est sous la main.
- **MK2 comprise dans la tranche.** Constat fait en codant : la MK2 n'a
  pas d'encodeurs sensibles au toucher (son rapport HID ne porte que
  leur position), « `DEST` tenue » ne peut pas y être un encodeur
  touché. Arbitré ensuite : **AUTO WRITE tenu**, bouton libre jusque-là
  (`mr-brain`, slice 41), relayé par le CC 109 du canal 16 (127 à
  l'appui, 0 au relâché).

**Ce qui est codé** :

- `Facade::aim` arme le LFO dont la page affichée porte la case `DEST`
  (rien ailleurs) ; changer de module, de zone ou de page ne désarme
  pas ; `Facade::aimAt(encodeur)` rend les réglages à écrire : la
  source si le LFO n'a pas de route (première route libre), puis la
  cible ; `Facade::endAim` au relâché.
- Fenêtre : `L` (code de touche 0x25), en `EDIT`, hors page `PERF` ;
  `remote::ccAim` = 109, `Command::Kind::aim`.
- Bandeau de l'écran droit : `LFO1 DEST ?` en vidéo inverse tant que la
  visée attend sa cible (`icon::Marks::aim`).

**Choix faits en codant, à confirmer** :

- **Une case refusée laisse la visée armée** : case vide, réglage hors
  de la liste de `DEST` (durée d'enveloppe, réglage à crans, bus, case
  de la matrice, `DEST` et `DEP` eux-mêmes), ou 32 routes prises sans
  route pour ce LFO. Rien ne l'écrit à l'écran, la mention `DEST ?`
  reste.
- **Après la cible, plus rien ne tourne jusqu'au relâché** : la MK2
  envoie chaque tour en deux échelles, la seconde aurait tourné une
  case de la page du LFO revenue.
- **La profondeur d'une route déjà ouverte est gardée** : viser avec
  `DEP` montée s'entend aussitôt. Une route neuve s'ouvre à 0.
- **Relâcher sans viser** laisse la page où elle est.
- **Les enveloppes libres** n'ont pas la visée (LFO seuls, arbitrage de
  la slice).

**Plan d'essai de la 32.B** : 1. Page `LFO1`, `L` tenue : `LFO1 DEST ?`
au bandeau. 2. Flèches jusqu'à `FILTER`, touche de `FREQ` : retour à
`LFO1`, `DEST` = `FILTER1` `FREQ`. 3. `L` relâchée, `DEP` montée : le
filtre bouge. 4. `L` tenue, page `AMP`, une case : la cible change, la
profondeur reste. 5. `L` tenue, page `MATRIX`, une case : rien, la
mention reste. 6. MK2 : les mêmes gestes avec AUTO WRITE, LED pleine
tant qu'il est tenu.

**Plan d'essai** : 1. Page `LFO1` d'un patch sans route : `DEST` à
`---`, cadran `DEP` vide. 2. Un cran sur `DEST` : `OP1` `LVL`.
3. Tourner : la liste défile sur l'écran gauche, s'arrêter sur
`FILTER1` `FREQ`. 4. Monter `DEP` : le filtre bouge. 5. Module `MOD` :
la route est là, mêmes valeurs. 6. `DEST` tout en bas : `---`, la route
a disparu de `MOD`. 7. `WAVE` sur `step` : la page `LFO1B` apparaît
avec `LEN`.

## Slice 33 : séquenceur `SEQ`, une séquence par track (cadrée et arbitrée le 2026-12-30 : propositions 1 à 24 confirmées, questions 1 à 4 et 6 à 9 répondues, question 5 ouverte ; 33.A et 33.B codées le 2026-12-30, v0.88.0 et v0.89.0, jamais essayées)

Exemple visé : partie 1 du synthé choisie, mode `SEQ`. Les 16 pads
montrent la page 1, une mesure. Un appui sur les pads des pas 1, 4, 7
et 11 pose quatre trigs, à la vélocité de la frappe et sur la dernière
note jouée. Pad du pas 7 tenu : la page `TRIG` s'affiche, `PROB` passe
à 50, puis l'encodeur de la fréquence du filtre est tourné sur la page
`FILTER1` : ce pas seul joue filtre ouvert, une fois sur deux.
Bouton GROUP B : page 2, copie de la page 1, dont le dernier temps est
retouché. La DT2 passe du pattern A01 au A02 : le patch et la séquence
rangés sous A02 se chargent ensemble.

**Arbitré le 2026-12-30** : le moteur est dans `miss-tables` ; `SEQ`
vaut pour toute track sélectionnée (16 tracks de la DT2, 2 parties).

**Repris des arbitrages du 2026-12-26** (`mr-brain/ARBITRAGES.md`,
« p-locks vers miss-tables, 8 pages et multiplicateur ») : les pages
jouent à la suite comme sur la DT2 ; une page ajoutée est la copie
d'une page existante ; les boutons GROUP A à H montrent la page ;
longueur et multiplicateur par track.

**Ce que cette slice remplace** : la grille `STEP` de la slice 27 de
`mr-brain` (cadrée, jamais codée) et les idées du 2026-12-26. Les
gestes de la slice 27 qui tenaient sont repris tels quels (pads = pas
par rangées, pad tenu + encodeur = verrou, copie par DUPLICATE).

**Propositions, confirmées le 2026-12-30** (réponses de l'utilisateur en fin de ligne, gardées telles quelles) :

*La séquence*

1. **18 séquences** : une par track de la DT2 (1 à 16) et une par
   partie. Toutes jouent ensemble ; les pads montrent celle de la
   track sélectionnée. OK
2. **8 pages de 16 pas**, en doubles croches : une page = une mesure,
   8 pages = 8 mesures, soit 8 x 16 = 128 pas, la taille d'un pattern
   de la DT2. Une page au départ. OK
3. **Longueur par track**, de 1 à 128 pas. Le multiplicateur de
   vitesse (`SCALE` de la DT2 : 1/8 à 2) est remis à une tranche à
   part. OK
4. **Clock** : celle de l'app, calée sur le Start du transport. Start
   repart du pas 1, Stop coupe les notes. Les séquences s'éditent
   transport arrêté. OK

*Un pas*

5. **Un pas porte** : trig posé ou non, `NOTE`, `VEL`, `LEN`, pression
   (`AT`), micro-décalage, probabilité, condition, retrig, verrous. OK
6. **Poser un trig** : appui sur un pas vide. `VEL` = la force de la
   frappe ; `NOTE` = la dernière note jouée au clavier sur cette
   track ; `LEN` = la valeur de la page `TRIG` ; `AT` = 0. Appui bref
   sur un pas posé : il est retiré. Tenu, ou suivi d'un réglage : il
   reste. OK
7. **Pression** : pad d'un pas tenu, appuyé plus fort : la pression
   maximale est gardée dans `AT`. Au passage du pas, elle est rendue à
   la partie comme pression de la note (source `pressure` des routes). OK
8. **Note d'un pas** : pad tenu + case `NOTE`, ou NAVIGATE tenu = les
   pads redeviennent un clavier (geste d'`ASEQ`, 30.C) et la note
   frappée va au pas tenu. OK
9. **Une note par pas** au départ. Les accords (4 notes par trig sur
   le Digitone) sont une question ci-dessous.  OK ou sinon on peut faire comme au point 8 et poser un accord

*Menu `TRIG`*

10. **Mise en page et pictogrammes du Digitone II**, case pour case, à
    relever dans son manuel avant de coder (la page des trigs n'est
    pas dans `DIGITONE.md`). De mémoire, à vérifier : `NOTE`, `VEL`,
    `LEN`, `PROB`, condition, puis le retrig (`RTRG`, `RTIM`, `RLEN`,
    `RVEL`).  OK
11. **Conditions** : celles de la DT2 (`A:B`, `FILL`, `PRE`, `NEI`,
    `1ST` et leurs contraires). `FILL` demande un bouton de la MK2 : à
    choisir dans la slice 40 de `mr-brain`.   OK (y a bien un boutton libre sur mk2)
12. **Sans pad tenu**, la page `TRIG` règle les valeurs des prochains
    trigs posés sur la track.  OK

*Verrous*

13. **Pad tenu + encodeur d'une page** : la valeur est verrouillée sur
    ce pas. Elle vaut à partir du pas et jusqu'au trig suivant, qui
    rend la valeur du patch s'il ne verrouille pas le même réglage
    (règle Elektron).  OK
14. **Parties du synthé** : tout paramètre du patch, à sa pleine
    résolution, posé à l'échantillon du pas. Pas de table de CC : le
    verrou ne passe pas par le MIDI.  OK
15. **Valeur de jeu** : un verrou ne retouche pas le patch et ne
    l'écrit pas, comme un CC de la slice 29 (sa proposition 3).  OK
16. **Tracks de la DT2** : un verrou est un CC de la page d'encodeurs
    de `mr-brain` (p1, p2), comme dans sa slice 27 ; la note et le CC
    partent de l'app vers la DT2 (question 1).  OK
17. **Plafond** : 32 réglages distincts verrouillés par séquence, à
    mesurer. Au-delà, le geste est refusé avec un message. OK
18. **Retirer** : ERASE tenu + pad retire les verrous du pas ; une
    case ramenée à la valeur du patch avec le pad tenu ne retire rien. OK

*Copier, coller, vider*

19. **Trois étages** : le pas, la page, la séquence entière. Copier
    puis coller, d'une track à l'autre et d'un pattern à l'autre ;
    vider en deux temps (comme ERASE depuis la v0.89.1 de `mr-brain`).
    Gestes de la MK2 : slice 40 de `mr-brain`.  OK
20. **Copier un `ARPG` ou une `ASEQ`** : `mr-brain` fige ce que joue
    l'arpège ou la séquence sur la longueur de la `SEQ` (1 à 8
    mesures) et l'envoie à l'app en pas : notes, vélocités, durées.
    Les tirages (chance, `RND`) sont figés à ce tour-là ; conditions
    et accumulation sont déroulées, pas recopiées. La `SEQ` de la
    track que jouait l'`ASEQ` est remplacée ; l'`ASEQ` s'arrête. OK

*Sauvegarde*

21. **Par pattern de la DT2, avec les patchs** (slice 39 de
    `mr-brain`) : un pattern garde le patch de chaque partie et les
    18 séquences. Fichier à part du `patterns.yaml`, tenu par l'app :
    `<projet>.seq.json`, une entrée par pattern (`A01` à `H16`).  OK
22. **Chargement au changement de pattern** : `mr-brain` reçoit le
    Program Change de la DT2 (l'app les ignore) et annonce le pattern
    à l'app, qui charge ses séquences au même instant que les patchs,
    « comme la DT2 » (question 4 de la slice 39). Pattern sans
    entrée : on garde les séquences en place, comme pour les patchs.  OK
23. **Enregistrer** : le geste et le témoin `SAVED` / `UNSAVED` de la
    slice 39 valent pour les deux ; une séquence retouchée marque le
    pattern `UNSAVED`.  OK

*Lien avec `mr-brain`*

24. **Messages nouveaux** entre `mr-brain` et l'app, dans `Remote.h`
    et `remote.py` : pad de pas frappé, tenu, relâché, avec sa
    pression ; page affichée ; pattern annoncé ; pas reçus d'une copie
    d'`ARPG` ou d'`ASEQ` ; en retour, l'état des 16 pas de la page et
    la tête de lecture pour les LED. Les écrans de la page `TRIG` sont
    rendus par l'app (21.D).  OK

**Questions** :

1. **Chemin vers la DT2.** Le moteur est dans l'app, mais c'est
   `mr-brain` qui tient le port de la DT2 et connaît la valeur de
   track de chaque CC. Proposé : l'app émet notes et CC des tracks 1 à
   16 sur son port de sortie, au canal de la track, et `mr-brain` les
   relaie. Le calage à l'échantillon ne vaut alors que pour les deux
   parties ; les tracks de la DT2 gardent la gigue du MIDI.  OK
2. **Tracks 13 et 14 de la DT2** : elles séquencent déjà le synthé
   (slice 34). Une `SEQ` sur la track 13 et une sur la partie 1
   joueraient la même partie deux fois. Proposé : en `SEQ`, les tracks
   13 et 14 montrent la séquence de la partie 1 et de la partie 2.   OK
3. **« VEL / KEY / Aftertouch / LENGTH »** : lu comme quatre valeurs
   portées par le pas, posées à la frappe et retouchées pad tenu
   (propositions 5 à 8). L'autre lecture : un enregistrement en jouant
   (clavier joué pendant que la séquence tourne, durée = temps tenu).
   Lequel, ou les deux ?  posées à la frappe et retouchées pad tenu
4. **Accords** : une note par pas, ou quatre comme le Digitone
   (`NOT2` à `NOT4`) ? on doit pouvoir trouver une façon d'enregistrer plusieur pads sur un TRIG 
5. **Verrous de réglages à crans** (table d'onde, type de machine) :
   même question que dans la slice 29.
6. **Fichier des séquences** : tenu par l'app (proposition 21), ou
   rangé dans `mr-brain/projects/` à côté de `patterns.yaml` ? à côté 
7. **Sans MK2** : l'app seule, au clavier du Mac, doit-elle éditer les
   pas, ou seulement jouer une séquence lue du fichier ? pas d'edition sans mk2
8. **Slice 29** : les CC de la DT2 restent-ils utiles pour les
   parties, une fois les verrous faits par `SEQ` ? Proposé : 29.A et
   29.B gardées (macros et niveaux d'effets depuis la DT2), 29.C et
   29.D suspendues. pas sûr que ce soit utile mais gardons le pour plus tard au cas où
9. **Boucle de gestes** (REC de la MK2) et `SEQ` : les deux jouent
   ensemble, les gestes faits en `SEQ` ne sont pas enregistrés, comme
   en `ASEQ` ? on peut supprimer la boucle de geste, ça fait doublon

**Découpage proposé** :

| Tranche | Contenu | Dépend de |
|---|---|---|
| 33.A (codée le 2026-12-30) | séquence d'une partie dans l'app : pages, longueur, pas (`NOTE`, `VEL`, `LEN`, `AT`), lecture sur la clock, fichier lu et écrit ; tests sans MK2 | |
| 33.B (codée le 2026-12-30, côté app et table de `remote.py`) | messages avec `mr-brain` : pads, LED, page affichée (proposition 24) | 33.A |
| 33.C (33.C.1 codée le 2026-12-30, v0.96.0 : modèle, lecture, fichier ; 33.C.2 codée le 2026-12-31, v0.97.0 : pages `TRIG1`, `TRIG2`, `SETUP`, accords) | page `TRIG` : probabilité, conditions, micro-décalage, retrig, pictogrammes du Digitone | 33.A |
| 33.D | verrous des parties (propositions 13 à 15, 17, 18) | 33.B |
| 33.E (codée le 2026-12-30, v0.90.0, sauf le collage d'un pattern à l'autre) | copier, coller, vider ; copie d'un `ARPG` ou d'une `ASEQ` | 33.B |
| 33.F (codée le 2026-12-30, v0.94.0) | sauvegarde par pattern et chargement au Program Change | 33.A, slice 39 de `mr-brain` |
| 33.G (codée le 2026-12-30, v0.93.0) | tracks de la DT2 : notes et verrous en CC (question 1) | 33.D |
| 33.H (codée le 2026-12-30, v0.95.0, sans la page `SETUP`) | multiplicateur de vitesse par track | 33.A |
| 33.I (faite le 2026-12-31, v0.97.1 ; côté `mr-brain` : sa 40.E, v0.98.0) | manuel de `miss-tables` (`manual/05-sequenceur.md`) et de `mr-brain` (`manual/19b-seq.md`, avec le plan d'essai) | |

**Arbitré le 2026-12-30** (réponses de l'utilisateur, écrites en fin
de ligne ci-dessus) :

- **Propositions 1 à 24 : confirmées.**
- **Accords** (proposition 9, question 4) : un trig peut porter
  plusieurs notes. Le geste reste à cadrer avec la 33.B ; piste de
  l'utilisateur : comme au point 8, pad du pas tenu, clavier sous
  NAVIGATE, chaque note frappée s'ajoute au pas.
- **Question 1** : confirmée, l'app émet et `mr-brain` relaie.
- **Question 2** : confirmée, en `SEQ` les tracks 13 et 14 montrent la
  séquence des parties 1 et 2.
- **Question 3** : valeurs posées à la frappe et retouchées pad tenu.
  Pas d'enregistrement en jouant.
- **Question 6** : le fichier est rangé dans `mr-brain/projects/`, à
  côté de `patterns.yaml`.
- **Question 7** : pas d'édition sans MK2. L'app seule joue ce que le
  fichier contient.
- **Question 8** : la slice 29 est gardée telle quelle, « pour plus
  tard au cas où ». Rien n'est retiré.
- **Question 9** : la boucle de gestes de `mr-brain` (REC de la MK2)
  est supprimée, elle fait doublon. À cadrer dans `mr-brain` (sa
  slice 40).

**Encore ouvert** :

1. **Question 5** (verrous de réglages à crans) : répondue le
   2026-12-30, voir « 33.D », proposition 13.
2. **Nombre de notes d'un pas** : 4 dans le code de la 33.A, comme le
   Digitone (`NOT2` à `NOT4`). À confirmer.
3. **Chemin du fichier** : l'app tient et écrit le fichier (proposition
   21), mais il est rangé chez `mr-brain` (question 6) : l'app doit
   apprendre son chemin. Proposé pour la 33.F : `mr-brain` l'annonce à
   l'app par un SysEx, avec le pattern. Rien n'est codé de ce côté.

**État de la 33.A (codée le 2026-12-30, v0.88.0, jamais essayée)** :

- `host/Sequence.h` : le pas (`notes`, `velocity`, `length`,
  `pressure`), la séquence (longueur de 1 à 128, 8 pages de 16), le jeu
  de 18 séquences, et le lecteur `Sequencer`. Seules les séquences des
  deux parties sont jouées (rangs 16 et 17) ; celles des tracks de la
  DT2 sont gardées et écrites, jouées à partir de la 33.G.
- `host/Player` : le lecteur tourne dans le rendu. Un pas vaut 6 tics
  (24 tops par noire / 4) ; la tranche de rendu est coupée à
  l'échantillon du pas ou du relâchement. Stop (0xFC) et Continue
  (0xFB) sont lus du port.
- `host/SequenceFile` : `<projet>.seq.json`, lu et écrit (à côté, puis
  renommé). Lecture stricte : une clé inconnue ou une valeur hors plage
  refuse le fichier entier, la banque en place reste.
- **Ce que la tranche ne fait pas** : l'app ne lit encore aucun
  fichier (point ouvert 3). Les pas se posent par les messages de la
  33.B, que `mr-brain` n'émet pas encore.
- 477 tests verts (462 + 15), app reconstruite.

**État de la 33.B (codée le 2026-12-30, v0.89.0, jamais essayée)** :

Exemple : `mr-brain` envoie `F0 7D 0A 0C 00 F7` (track 13, page 1),
puis `F0 7D 07 0C 06 64 30 F7` (pad du pas 7 frappé à 100, note 48).
La séquence de la partie 1 porte un trig au pas 7 ; l'app rend
`F0 7D 0B 0C 00 0F 00 00` suivi de 16 états, le septième à 2.

| SysEx | Sens | Contenu |
|---|---|---|
| `7D 07 <track> <pas> <vélocité> <note>` | vers l'app | pad de pas frappé ; vélocité de 1 à 127 |
| `7D 08 <track> <pas> <pression>` | vers l'app | pad tenu, appuyé plus fort |
| `7D 09 <track> <pas>` | vers l'app | pad relâché |
| `7D 0A <track> <page>` | vers l'app | page affichée, de 0 à 7 |
| `7D 0C <track> <pages>` | vers l'app | longueur en pages, de 1 à 8 (ajouté le 2026-12-30, v0.89.1, pour la 40.B de `mr-brain`) |
| `7D 0B <track> <page> <longueur - 1> <lecture> <pas en cours> <16 états>` | vers `mr-brain` | état de la page ; état d'un pas : 0 au-delà de la longueur, 1 vide, 2 trig |

- Track de 0 à 15 pour la DT2, 16 et 17 pour les parties ; pas de 0 à
  127 dans la séquence (page x 16 + rang du pad).
- Les gestes sont joués par le fil audio, à leur place dans la file des
  évènements (`Sequencer::press`, `pressure`, `release`, `view`).
- L'état est publié à chaque bloc et envoyé par le minuteur de la
  fenêtre quand il change, redit chaque seconde.
- Côté `mr-brain` : la table est recopiée dans `remote.py`, avec ses
  tests. Aucun geste de la MK2 ne l'émet : c'est sa 40.B, dont les
  propositions ne sont pas confirmées.
- 485 tests verts (477 + 8), app reconstruite.

**État de la 33.E (codée le 2026-12-30, v0.90.0, 487 tests verts,
jamais essayée)** : SysEx `7D 0D` à `7D 11` (`host/Remote.h`),
`Sequencer::copyStep`, `copyPage`, `copyTrack`, `clear`, `write`. Les
gestes sont dans `mr-brain` (sa 40.C, `mr-brain/ARBITRAGES.md`). Choix
à confirmer : `clear` de toute la séquence garde la longueur et vide
aussi les pages masquées ; `copyPage` vers une page au-delà de la
longueur allonge la séquence ; `copyTrack` recopie aussi la longueur ;
`write` écrit au-delà de la longueur (pages masquées) et ignore une
cinquième note ; durée d'une note écrite en quarts de pas. Le collage
d'un pattern à l'autre n'est pas codé (33.F).

**Écarts et choix de la 33.B, à confirmer** :

1. **La note du trig vient de `mr-brain`**, jointe au message du pad :
   l'app ne voit pas les notes jouées sur les tracks de la DT2.
2. **Appui bref** : moins de 250 ms. Un pas posé par l'appui lui-même
   reste, même bref.
3. **Pression** : ignorée pendant les 250 premières millisecondes (la
   frappe), puis la plus forte est gardée ; elle ne redescend pas. La
   remettre à 0 passera par la page `TRIG` (33.C).
4. **« Suivi d'un réglage, il reste »** (proposition 6) : non codé, il
   n'y a pas encore de réglage par pas (33.C, 33.D).
5. **Tracks 13 et 14** : l'app les fait suivre aux séquences des
   parties, quels que soient les canaux réglés des parties.
6. **Pads au-delà de la longueur** : sans effet.
7. **LED** : l'app rend des états, pas des couleurs ; le pas en cours
   est relu au rythme du minuteur de la fenêtre, pas à l'échantillon.
8. **Accords** : un appui pose une note. Le geste des accords reste à
   cadrer.
9. **Séquences perdues à la fermeture** : rien n'est écrit avant la
   33.F.
10. **Longueur en pages** (v0.89.1, arbitrée le 2026-12-30 avec la 40.B
    de `mr-brain`) : `Sequencer::setPages` pose la longueur à pages x 16
    pas. Une page gagnée est la copie de la précédente ; si elle porte
    déjà un trig (pas gardés d'un raccourcissement), elle est gardée
    telle quelle : ce second point est un choix du code, à confirmer.
    Pas de longueur au pas près depuis la MK2.

**Écarts et choix de la 33.A, à confirmer** :

1. **Start** : le pas 1 part au premier top qui suit le Start, pas au
   Start lui-même (règle de la clock MIDI, celle de la position du
   moteur depuis la 7.D).
2. **Sans Start, rien ne joue** : une app lancée transport en marche
   attend le Start suivant.
3. **Continue** reprend au pas de l'arrêt (la proposition 4 ne parle
   que de Start et de Stop).
4. **Stop** relâche les notes des séquences, pas celles tenues au
   clavier.
5. **`LEN` dans le fichier** : en pas, de 0.0625 à 128 (1 = une double
   croche). Les crans du Digitone et `INF` viennent avec la page `TRIG`
   (33.C).
6. **`VEL` et `AT` dans le fichier** : de 1 à 127 et de 0 à 127.
7. **Une note encore tenue** par la séquence est relâchée avant d'être
   rejouée ; au-delà de 32 notes tenues, celle qui finit le plus tôt
   cède.
8. **Position qui saute** (recalage, reprise) : seul le dernier pas dû
   est joué, les pas sautés ne sont pas rattrapés.
9. **Noms des tracks dans le fichier** : `"1"` à `"16"`, `"part1"`,
   `"part2"`. Une séquence de départ (16 pas, aucun trig) n'est pas
   écrite.

**Hors périmètre** : lire ou effacer les trigs de la DT2, graver une
`SEQ` dans la DT2 autrement que par son LIVE REC, verrou de patch ou
de sample par pas, annuler / rétablir, euclidien et hasard (ils restent
dans `ASEQ`, qu'on copie).

### 33.D : verrous des parties (cadrée le 2026-12-30 ; propositions 8, 13, 15 et 16 arbitrées, les autres à confirmer ; 33.D.1, 33.D.2 et 33.G codées le 2026-12-30, v0.91.0 à v0.93.0, jamais essayées)

Exemple visé : track 13 choisie, mode `SEQ`, page `FILTER1` affichée
par l'app. Pad du pas 7 tenu, l'encodeur de `FREQ` est tourné : la case
passe en vidéo inverse et montre la valeur du pas. Pad relâché : la case
revient à la valeur du patch. À la lecture, le pas 7 joue filtre ouvert,
le trig suivant (pas 11) referme le filtre à la valeur du patch. Le pad
du pas 7 est plus clair que les autres trigs : il porte un verrou.

Les propositions 13 à 15, 17 et 18 de la slice 33 sont confirmées ; ce
cadrage dit comment elles se font. **Propositions, à confirmer** :

*Geste*

1. **Aucun message nouveau pour poser un verrou.** `mr-brain` envoie
   déjà le pad tenu (`7D 07`, `7D 09`) et les encodeurs (CC du canal
   16). L'app sait qu'un pad de pas est tenu : un tour d'encodeur reçu
   pendant ce temps va au pas, pas au patch.
2. **Plusieurs pads tenus** : le verrou est posé sur chacun.
3. **Valeur de départ du tour** : le verrou du pas s'il existe, sinon
   la valeur de jeu du réglage. Mêmes crans et mêmes échelles (fin,
   accéléré) que la case hors pad tenu.
4. **Pad tenu sur un pas vide** : l'appui pose le trig (33.B), le tour
   le verrouille. Un appui suivi d'un tour ne retire pas le trig au
   relâché, même bref (fin de la proposition 6, non codée en 33.B).
5. **Page changée pad tenu** : permise, pour verrouiller des réglages
   de plusieurs pages sur le même pas.

*Affichage*

6. **Pad tenu** : les cases de la page montrent les valeurs du pas ; une
   case verrouillée est en vidéo inverse (convention Elektron). Rendu
   par l'app (écrans de la 21.D).
7. **LED** : l'état `7D 0B` gagne la valeur 3, trig portant au moins un
   verrou. Côté `mr-brain` (complément de sa 40.B) : pad à la couleur
   de la track, éclairci vers le blanc.

*Lecture*

8. **À l'échantillon du pas, avant la note** : les verrous du pas sont
   posés, puis la note part. Sans rampe (la rampe de 5,3 ms de la slice
   29 n'est pas reprise ; arbitré le 2026-12-30), à écouter : une note
   longue du pas précédent peut claquer.
9. **Jusqu'au trig suivant** (proposition 13) : un trig qui ne
   verrouille pas un réglage verrouillé par le précédent rend sa valeur
   de jeu. Stop rend toutes les valeurs de jeu.
10. **Valeur de jeu** : celle qu'on entend hors verrou, retouches
    d'encodeur et CC de la slice 29 comprises. Un encodeur tourné sans
    pad tenu pendant qu'un verrou court change la valeur de jeu,
    entendue au trig suivant.
11. **Les deux parties** : chacune ses verrous, sur ses propres
    réglages. Le bus (commun aux deux parties) n'est pas verrouillable
    dans cette tranche.

*Ce qui se verrouille*

12. **Tout réglage continu du patch**, macros et profondeurs de route
    comprises, à sa pleine résolution (proposition 14).
13. **Réglages à crans** (question 5) : verrouillables, cran exact,
    sauf ceux qui changent la structure : effet d'une case `FX`, source
    et cible d'une route, canal, pas d'un LFO. Arbitré le 2026-12-30.
14. **Plafond** (proposition 17) : 32 réglages distincts par séquence.
    Au-delà, le tour est refusé, bandeau `LOCKS FULL`.

*Retirer*

15. **ERASE tenu + pad** : un pas qui porte des verrous les perd et
    garde son trig ; un pas sans verrou est vidé (ce que fait la 40.C).
    Nouvelle étendue du message `7D 10`. Arbitré le 2026-12-30.
16. **Un seul verrou** : pas de geste (arbitré le 2026-12-30). On retire
    tous les verrous du pas par ERASE + pad ; à revoir à l'usage.

*Copier, fichier*

17. **Copies** (33.E) : pas, page et séquence emportent leurs verrous.
    `7D 11` (figer un arpège) n'en écrit pas.
18. **Fichier** : clé `locks` du pas dans `<projet>.seq.json`, par nom
    de réglage et en unités du patch, par exemple
    `{"filter1.cutoff": 2400.0}`. Nom inconnu ou valeur hors plage : le
    fichier est refusé (lecture stricte de la 33.A).

**État de la 33.D.1 (codée le 2026-12-30, v0.91.0, 492 tests verts,
jamais essayée)** : modèle (`Step::locked` / `locks`,
`Sequence::lockParams`, `seq::setLock`), lecture
(`Sequencer::applyLocks`, `retouch`, `forget`), `lockable`
(`engine/Params.h`), clé `locks` du fichier, `Sequencer::clearLocks`.
Rien à entendre : aucun geste ne pose de verrou avant la 33.D.2, l'app
ne lit aucun fichier avant la 33.F.

**Écarts et choix de la 33.D.1, à confirmer** :

1. **Propositions 9, 10, 12, 14, 17 et 18** codées telles qu'écrites,
   sans attendre leur confirmation.
2. **Hors de la table des paramètres, donc non verrouillables** : le
   niveau du patch (`level`, case `VOL`), le bus, les routes (source,
   cible), les pas d'un LFO, le canal, la table de CC. La profondeur
   d'une route et les macros sont des paramètres : verrouillables.
3. **Structure** (proposition 13) : seul `fxN.type` est exclu ; les
   autres exclusions de la proposition ne sont pas des paramètres.
   Type de machine, table, type de filtre, mode de voix restent
   verrouillables.
4. **Réglage à crans dans le fichier** : valeur entière exigée.
5. **CC de la slice 29 pendant un verrou** : il s'entend tout de suite
   et le trig suivant rend la valeur de jeu d'avant le CC (seuls les
   tours d'encodeur passent par `retouch`).
6. **Start** rend aussi les valeurs de jeu (il relâche les notes).
7. **Patch chargé verrou en cours** : les valeurs gardées de l'ancien
   patch sont oubliées ; le trig suivant garde celles du nouveau.
8. **Place d'un réglage** : rendue quand plus aucun pas de la séquence
   ne le verrouille ; `copyTrack` emporte la table.
9. **Taille** : un pas passe de 12 à 144 octets, un jeu de 18
   séquences de 27 Kio à 324 Kio (18 x 128 x 144 = 331 776 octets,
   plus 18 x 68 d'en-têtes), une banque de 128 patterns à 41 Mio
   (128 x 324 Kio). À resserrer si la 33.F charge toute la banque.
10. **`7D 10` étendue 3** (ERASE + pad) : refusée par l'app tant que
    la 33.D.2 n'ouvre pas le message.

**État de la 33.D.2 (codée le 2026-12-30, v0.92.0, 493 tests verts,
jamais essayée)**, propositions 1 à 7 codées sans confirmation :
`Sequencer::lockHeld` / `locks`, `seq::LockView`, `stepLocked`,
`icon::Marks::locked`, `MainComponent::stepPatch`. Côté `mr-brain`
(v0.93.0) : état 3 éclairci vers le blanc, ERASE + pad en étendue 3.

**Écarts et choix de la 33.D.2, à confirmer** :

1. **Partie visée seulement** : le tour verrouille si le pad tenu est
   sur la partie dont la page est affichée ; sinon il règle le patch.
2. **Pad tenu, sans effet** : Ctrl et Alt, les cases hors de la table
   des paramètres (bus, route, pas de LFO, `VOL`), l'effet d'une case.
3. **Vidéo inverse** : la ligne du nom de la case seulement.
4. **Plusieurs pads tenus** : les cases montrent le premier.
5. **Changer de modèle sur un pas** (`source.model`) : les cases ne
   sont pas remises aux défauts de la machine, comme le fait le geste
   hors pad tenu.
6. **Table d'onde verrouillée** : lue par l'app au moment du geste ;
   relue d'un fichier après relance, une table jamais chargée dans la
   session n'est pas garantie (33.F).
7. **`LOCKS FULL`** : au bandeau, à la place de la valeur de l'encodeur
   touché, jusqu'au relâché.

**État de la 33.G (codée le 2026-12-30, v0.93.0, 494 tests verts,
jamais essayée)**, avec la 40.D de `mr-brain` (v0.94.0).

**Écarts et choix de la 33.G, à confirmer** :

1. **La track 16 n'est pas jouée par l'app** (`seq::relayed`) ; sa
   séquence s'édite et s'écrit quand même.
2. **Fin d'un verrou** : l'app ne connaît pas la valeur de la track ;
   elle envoie `7D 13` et `mr-brain` rend la valeur de ses faders.
3. **Heure d'envoi** : celle où l'échantillon du pas s'entend (un bloc
   après le calcul), à 1 ms près (fil qui dort 1 ms). Le retard de la
   sortie audio n'est pas compensé : à régler à l'écoute.
4. **Pression** (`AT`) : pas émise vers la DT2.
5. **File de 256 messages** : pleine, les suivants sont perdus.
6. **Stop** : notes relâchées, verrous rendus (`7D 13`).
7. **Verrou d'un CC, valeur de départ du tour** : voir la 40.D ;
   l'app ne rend pas à `mr-brain` les verrous du pas tenu d'une track
   de la DT2.
8. **Mute d'une track** : l'app joue toujours ; la DT2 décide de ce
   qu'une track mutée fait d'une note reçue.

### 33.F et 33.H : sauvegarde par pattern, vitesse par track (codées le 2026-12-30, v0.94.0 et v0.95.0, jamais essayées)

Exemple : `mr-brain` lancé sur le projet `solaris` annonce
`.../mr-brain/projects/solaris.seq.json`. La DT2 passe de A01 à A02 :
à la barre, `mr-brain` envoie `F0 7D 15 01 F7`, l'app charge les 18
séquences rangées sous A02. Quatre trigs sont posés : l'app dit
`F0 7D 17 02 01 F7` (`UNSAVED`). BROWSE tenu + encodeur maître : les
séquences sont rangées sous A02, le fichier est écrit, l'app dit
`SAVED`.

**Arbitré le 2026-12-30** (réponses de l'utilisateur) : ordre de la
session 33.F, 33.H, 33.C ; micro-décalage sur une case libre de la
TRIG PAGE 2 ; `FILL` sur le bouton STEP de la MK2, tenu ; vitesse et
longueur au pas près sur une page `SETUP` rendue par l'app.

**Écarts et choix de la 33.F, à confirmer** :

1. **Chemin du fichier** (point ouvert 3) : annoncé par `mr-brain`
   (`7D 14`), absolu, en ASCII imprimable, 512 caractères au plus. Un
   chemin avec accent n'est pas annoncé : pas de sauvegarde, une ligne
   au journal de `mr-brain`.
2. **Un seul message de pattern**, daté par `mr-brain` à la barre : pas
   de « prépare » puis « applique » comme pour les patchs, la banque
   est en mémoire.
3. **Pattern quitté retouché** : gardé en mémoire sous son nom, écrit
   au prochain enregistrement (de n'importe quel pattern), perdu si
   l'app ferme avant. Les propositions 21 à 23 ne le disaient pas ;
   l'autre lecture (retouches perdues au changement de pattern) a été
   écartée.
4. **Pattern sans entrée** : les séquences en place restent et le
   témoin dit `UNSAVED`, sauf si elles sont le jeu de départ (aucun
   trig, 16 pas, `1X`).
5. **Retirer l'entrée** : le geste d'effacement de la slice 39 (BROWSE
   tenu + ERASE) retire aussi l'entrée des séquences ; celles en place
   restent jouées.
6. **Fichier refusé** (lecture stricte) : état 3, rien ne peut être
   rangé tant que le fichier n'est pas corrigé ; il n'est pas écrasé.
7. **Témoin** : `mr-brain` dit `SAVED` si le patch et les séquences le
   sont. Le témoin reste par partie, sur la page PERF.
8. **Sans `mr-brain`** : l'app ne connaît pas le fichier, elle ne lit
   rien (la question 7 voulait qu'elle joue le fichier seule : pas
   codé, il manque une option de lancement).
9. **Collage d'un pattern à l'autre** (proposition 19) : pas de geste.
   Un pattern sans entrée garde les séquences du précédent, qu'on
   enregistre : c'est le seul chemin.
10. **Chargement en lecture** : les notes en cours finissent à leur
    durée, les verrous en cours sont rendus au trig suivant.

**Écarts et choix de la 33.H, à confirmer** :

1. **Durée d'une note** : en pas de la track (un `LEN` de 1 à `1/2X`
   vaut une croche).
2. **Changement de vitesse en lecture** : la track reste calée sur le
   Start, son pas en cours saute à celui que la nouvelle vitesse aurait
   atteint.
3. **Pas de longueur de pattern** (`CHANGE`, `RESET` du Digitone) : les
   tracks bouclent chacune sur sa longueur, sans remise commune.
4. **Page `SETUP`** : pas encore dessinée ; les messages `7D 18` et
   `7D 19` existent, `mr-brain` ne les émet pas (33.C).

### 33.C : page `TRIG` (33.C.1 codée le 2026-12-30, v0.96.0 ; 33.C.2 codée le 2026-12-31, v0.97.0 ; jamais essayées)

Relevé du manuel : `DIGITONE.md`, « Pages TRIG, retrig, micro timing,
PAGE SETUP ». Exemple de ce que la 33.C.1 joue, écrit à la main dans
`<projet>.seq.json` : `"7": { "notes": [48], "prob": 50, "cond": "1:2",
"retrig": { "rate": "1/32", "len": 1, "vfad": -32 } }` : le pas 7 joue
un tour sur deux, une fois sur deux, en deux coups dont le second à
mi-vélocité.

**33.C.1, ce qui est codé** : `Step::prob`, `cond`, `fill`, `micro`,
`retrig`, `retrigRate`, `retrigFade`, `retrigLength`
(`host/Sequence.h`) ; `Sequencer::passes` ; clés du fichier ; SysEx
`7D 1A` (`FILL`), émis par `mr-brain` bouton STEP tenu (sa v0.96.0).

**Écarts et choix de la 33.C.1, à confirmer** :

1. **`LST`** n'est jamais vrai (`/LST` toujours) : l'app ne sait pas
   qu'un pattern va changer. `mr-brain` le sait dès le Program Change ;
   un message serait à ajouter.
2. **`NEI`** : la track d'avant ; pour la partie 2, la partie 1 ; pour
   la partie 1, la track 16 de la DT2, que l'app ne joue pas : `NEI` y
   est toujours faux.
3. **`PROB` et `FILL` comptent comme des conditions** pour `PRE` et
   `NEI` (exemple du manuel pour `PROB`).
4. **Un trig dont la condition est fausse** ne pose pas ses verrous.
5. **Tours** (`1ST`, `A:B`) : comptés par track, sur sa longueur, depuis
   le Start ; Continue ne les remet pas à zéro.
6. **Micro-décalage** : de -23 à 23 24es de pas (plage de mémoire, à
   vérifier sur la machine).
7. **Retrig** : chaque coup rejoue les notes du pas pour sa durée
   `LEN` ; le trig suivant de la track l'arrête ; `len` 128 = `INF` ;
   en fondu entrant, le premier coup part déjà atténué. Autorisé sur
   les tracks de la DT2 (le Digitone le refuse aux tracks MIDI).
8. **`LFO.T`, `FLT.T`, `PTIM`, `PORT`** : pas dans le modèle (le moteur
   n'a pas de relance du LFO ni de portamento par trig). Tranché le
   2026-12-31 : places laissées vides sur les pages (33.C.2).
9. **`FILL`** : tenu seulement, pas de verrouillage ni de fill d'un
   cycle.
10. **Tirage de `PROB`** : un générateur par séquenceur, graine fixe au
    lancement.

**33.C.2 (codée le 2026-12-31, v0.97.0, 520 tests verts, jamais
essayée).** Exemple : track 5, mode `SEQ`, bouton d'écran 1. Les écrans
montrent `T05 TRIG 1/2`, bandeau `NEXT TRIGS` ; l'encodeur D ramène
`PROB` à 75 % : les trigs posés ensuite sur la track 5 naissent à
75 %. Pad du pas 7 tenu : bandeau `STEP 7`, les cases montrent ce pas ;
l'encodeur H pose `1:2` dans `COND`, sur ce pas seulement.

**Arbitré le 2026-12-31** (réponses de l'utilisateur) :

- **Accès** : en mode `SEQ`, les boutons d'écran de la MK2 prennent
  l'ordre des touches du Digitone : 1 `TRIG` (appuis répétés : `TRIG1`,
  `TRIG2`, `SETUP`), puis sur les tracks 13 et 14 : 2 `SRC`, 3 `FLTR`,
  4 `AMP`, 5 `FX`, 6 `MOD`, 7 `OP`, 8 `MATRIX`. `ENV` passe sous `MOD` :
  la zone MOD élargie (`CC 103` valeur 8) enchaîne `LFO 1` à `4`,
  `STEPS`, `MOD`, puis `ENV 1` à `3`. Tracks de la DT2 : boutons 2 à 8
  sans effet dans un premier temps. Gestes : slice 40.H de `mr-brain`.
- **Accords** : pad de pas tenu + NAVIGATE, la première note frappée
  remplace celles du pas, les suivantes s'ajoutent, 4 au plus.
- **`LFO.T`, `FLT.T`, `PTIM`, `PORT`** : places laissées vides (écart 8
  de la 33.C.1 clos) ; le micro-décalage sur l'encodeur E de `TRIG2`.

**Ce qui est codé** : `host/TrigPages` (cases, valeurs en clair,
dessin, `Turner`) ; `Sequencer::turnTrig`, `trig`, `setNote` ;
`seq::Next`, `seq::lengthAt` ; clé `next` du fichier ; `CC 110` (page
du séquenceur), SysEx `7D 1B` (note d'un pas tenu) ; `Facade::modZone`.

**Écarts et choix de la 33.C.2, à confirmer** :

1. **Crans de `LEN`** : le manuel du Digitone ne donne pas sa table
   (« 0,125 à INF »). Posés ici : 8 crans de 1/8 à 1 pas, 12 jusqu'à 4
   (par quarts), 12 jusqu'à 16 (par pas), 14 jusqu'à 128 (par
   demi-mesures), soit 8 + 12 + 12 + 14 = 46 crans. Une durée d'un
   fichier hors des crans va au cran le plus proche au premier tour.
2. **Sans pad tenu** : `NOTE` et `VEL` ne se règlent pas (la note vient
   du clavier, la vélocité de la frappe : proposition 6), elles
   s'écrivent `KB` et `PAD`. `FILL`, `COND` et `MICR` ne se posent que
   sur un trig tenu, cadenas du Digitone ; `PROB`, `LEN` et le retrig
   sont des valeurs des prochains trigs, pas une valeur de track lue à
   chaque passage comme sur le Digitone : changer `PROB` sans pad tenu
   ne touche pas les trigs déjà posés.
3. **Valeurs des prochains trigs** : par track, rangées avec le pattern
   (clé `next` du fichier, écrite seulement quand elle s'écarte du
   départ) ; les retoucher marque le pattern `UNSAVED`.
4. **Plusieurs pads tenus** : tous sont réglés, le premier est montré.
   `NOTE` transpose l'accord entier, borné pour qu'il reste entier.
5. **Courses des encodeurs** (pas bruts par cran) : `NOTE`, `FILL`,
   `RTRG`, `RATE`, `SPEED` 64 ; `LEN` 24 ; `COND`, `MICR` 16 ; `PROB`
   10 ; `VEL`, `VFAD`, `LENGTH` 8. SHIFT : sans effet de finesse.
6. **`SETUP`** : mode PER TRACK seul (pas de longueur de pattern,
   écart 3 de la 33.H) ; les encodeurs sont relayés à l'app, qui règle
   elle-même : `mr-brain` n'émet toujours pas `7D 18` ni `7D 19`.
7. **Dessin** : les places vides ne sont pas dessinées (pas de carré
   pointillé) ; la police de l'écran n'a ni parenthèse ni virgule
   (`E`, `F` sous les valeurs de `SETUP`) ; pas de fenêtre surgissante
   du micro timing, une case `MICR` en 24es de pas (de -23 à 23).
8. **Pad de pas tenu sur une page du patch** : le tour reste un verrou
   (33.D.2) ; sur une page `TRIG`, il règle le trig.
9. **Sans MK2** : les pages ne s'ouvrent pas (pas d'édition sans MK2,
   question 7).

**Hors périmètre de la 33.D** : verrou sans trig, verrou du patch entier
par pas, verrous des tracks de la DT2 (33.G), page `TRIG` (33.C).

**Découpage proposé** : 33.D.1 modèle, lecture, copies et fichier
(tests sans MK2) ; 33.D.2 geste, affichage, état 3, retrait ; puis 33.G
et la 40.D de `mr-brain` en entier (notes et CC).

**Arbitré le 2026-12-30 pour la suite** (réponses de l'utilisateur) :
la 33.G et la 40.D ne sont pas codées avant la 33.D, pas de tranche
réduite aux notes ; le relais sert les tracks 1 à 12 et 15 de la DT2,
pas la 16 (kick fantôme), pas les 13 et 14 (parties).

## Slice 34 : enregistrement en direct dans `SEQ`, durée tenue et courbe de pression (cadrée le 2026-12-31 : geste, calage et pression arbitrés ; lecture du swing et propositions 1 à 14 confirmées le même jour ; 34.B codée, v0.99.0, essayée le 2026-12-31 avec la 43.A de `mr-brain` : « le mode REC est ok »)

Exemple : mode `SEQ`, track 13, séquence d'une mesure qui tourne à
143 BPM. REC : les pads deviennent le clavier de la track. Un pad
frappé un peu avant le pas 5, tenu 0,3 s en appuyant de plus en plus
fort, puis relâché. Au tour suivant la séquence rejoue la note au
pas 5, tenue 3 pas (0,3 / 0,105 = 2,9), avec la même montée de
pression. REC encore : les pads redeviennent les pas, le pas 5 porte
un trig.

**Constat du 2026-12-31** (question de l'utilisateur) : en `SEQ` la
durée de l'appui n'est pas gardée (la note dure `LEN`), et un trig ne
porte qu'une pression, la crête (`Step::pressure`, `Sequence.h`). Le
séquenceur ne s'écrit qu'au pas.

**Arbitré le 2026-12-31** (trois réponses de l'utilisateur) :

- **Geste** : REC en mode `SEQ` arme l'enregistrement ; les pads
  deviennent le clavier de la track, ce qui est joué s'écrit dans sa
  séquence au pas en lecture ; REC à nouveau rend les pas. La boucle
  de gestes reste sur REC hors du mode `SEQ`.
- **Calage** : « au pas le plus proche, et si [il] y [a] décalage on
  utilise le swing ». Lu ainsi (lecture à confirmer, proposition 5) :
  le trig va au pas le plus proche, `MICR` reste à 0, et c'est un
  swing du séquenceur qui rend le balancement, pas un micro-décalage
  par trig.
- **Pression** : courbe fine dans le trig.

**Propositions, confirmées le 2026-12-31 :**

1. **Durée** : au relâché, `LEN` du trig prend le cran le plus proche
   de la durée tenue, parmi ses 46 crans (1/8 de pas à 128 pas),
   comptée en pas de la track (sa vitesse `SPEED` comprise).
2. **Note tenue à cheval sur la fin de la séquence** : la durée
   continue de compter ; elle est plafonnée à la longueur de la
   séquence.
3. **Note du trig** : celle du pad joué, vélocité de la frappe. Les
   pads frappés sur le même pas dans le même tour forment un accord,
   4 notes au plus (la 5e est jouée, pas écrite).
4. **Overdub** : un trig déjà posé sur le pas visé est remplacé
   (notes, vélocité, durée, pression) ; ses verrous, sa condition, sa
   probabilité et son `FILL` restent. Les pas que rien ne touche ne
   bougent pas.
5. **Swing du séquenceur** : nouveau réglage, 50 à 75 %, commun aux
   16 séquences. À la lecture il retarde les pas pairs : à 60 %, un
   pas pair tombe à 60 % de la paire de pas au lieu de 50 %, soit
   (0,60 - 0,50) x 2 x 105 = 21 ms de retard à 143 BPM. Sa valeur est
   celle du swing de la MK2 (SWING + encodeur maître), envoyée par
   `mr-brain` ; elle n'est pas dans le fichier des séquences.
6. **Pas le plus proche, swing compris** : la note jouée va au pas
   dont l'instant de lecture (swing appliqué) est le plus proche.
7. **Pas de double frappe** : la note jouée sonne par le chemin du
   clavier, comme en `KEYS` ; le trig écrit ne joue qu'à partir du
   tour suivant.
8. **Courbe de pression** : 4 points par pas, soit un tous les
   6 vingt-quatrièmes de pas (26 ms à 143 BPM : 105 / 4), valeurs de
   0 à 127, sur toute la durée de la note. Entre deux points la
   pression glisse en ligne droite. Le point gardé est la plus forte
   pression reçue dans son quart de pas. (La question posée disait
   « un tous les 6 tics » : c'était une erreur de ma part, un pas ne
   fait que 6 tics.)
9. **Plafond** : 128 pas x 4 = 512 points par trig.
10. **`AT` et la courbe** : un trig qui porte une courbe la rejoue et
    ignore `AT` ; sans courbe, `AT` comme aujourd'hui. Un pad de pas
    tenu plus de 250 ms n'écrit toujours que `AT` et efface la courbe.
    La courbe ne s'édite pas : on rejoue la note.
11. **Fichier** : clé `atc` du trig dans `<set>.seq.json`, liste
    d'entiers ; absente sans courbe. Un ancien fichier se charge tel
    quel.
12. **Tracks** : la durée et l'accord s'écrivent sur toutes les
    tracks de `SEQ`. La courbe n'est rejouée que sur les tracks 13 et
    14 (le synthé) dans un premier temps ; vers la DT2, question 1.
13. **Transport arrêté** : REC arme le clavier, rien ne s'écrit
    (pas de pas en lecture).
14. **Messages** (de `mr-brain`, façon `7D 07` à `7D 09`) :
    `F0 7D 1D <track> <note> <vélocité> F7` note jouée en
    enregistrement, `F0 7D 1E <track> <note> <pression> F7`,
    `F0 7D 1F <track> <note> F7` relâché ; le swing par un quatrième
    message, numéro à prendre à la suite. L'app date chaque message à
    sa réception sur sa position de lecture.

**Questions ouvertes :**

1. **Pression vers la DT2** (tracks 1 à 12 et 15) : la courbe
   part-elle en pression de canal ? La DT2 n'a pas enregistré la
   pression à l'essai du 2026-12-29 (à sonder en CC / `VAL`).
2. **Retard du relais** : l'app date la note à la réception du
   SysEx. Le retard MK2, Pi, USB, app n'est pas mesuré ; s'il dépasse
   un demi-pas (52 ms à 143 BPM) les notes tombent un pas trop tard.
   À mesurer en 34.B avant de trancher une compensation.
3. **Effacer en jouant** (ERASE tenu pendant l'enregistrement vide
   les pas parcourus) : hors de cette slice, sauf demande.

**Tranches :**

| Tranche | Contenu | État |
|---|---|---|
| 34.A | courbe dans le modèle (`atc`), lecture avec glissement, fichier ; message `7D 1E` | codée le 2026-12-31, v0.101.0, jamais essayée |
| 34.B | écriture en direct : messages `7D 1D` et `7D 1F`, pas le plus proche, `LEN` au relâché, accord, overdub | codée le 2026-12-31, v0.99.0, jamais essayée ; retard du relais non mesuré |
| 34.C | swing du séquenceur, calage swing compris ; message `7D 21` | codée le 2026-12-31, v0.101.0, jamais essayée |
| 34.D | manuel `05-sequenceur` | complété le 2026-12-31 (courbe, swing, décalage, métronome) |

Le pendant côté MK2 est la slice 43 de `mr-brain`
(`mr-brain/ARBITRAGES.md`).

**34.B, codée le 2026-12-31** (`Sequencer::recOn` / `recOff`,
`host/Sequence.h`). Écarts et précisions, à confirmer :

- **Accord** : `LEN` du pas prend la plus longue des durées tenues de
  ses notes (un pas n'a qu'une durée).
- **Pas neuf** : probabilité et retrig viennent des valeurs des
  prochains trigs de la track (`NEXT TRIGS`), comme pour un pad de
  pas ; `LEN` vaut la leur jusqu'au relâché.
- **Trig remplacé** : son retrig reste aussi (non listé à la
  proposition 4).
- **Pas de double frappe** : tenu par le rang du pas compté depuis le
  Start ; une note jouée dans la seconde moitié d'un pas est écrite
  sur le suivant, qui ne la rejoue pas à ce tour.
- **Tracks 13 et 14 de la DT2** : elles écrivent dans la séquence de
  la partie 1 et de la partie 2, comme les pads de pas.
- **Retard** : la note est datée sur la position du moteur quand le
  fil audio la lit, sans compensation (question 2).

**34.A et 34.C, codées le 2026-12-31 (v0.101.0).** Écarts et
précisions, à confirmer :

- **Rangement** : les points ne sont pas dans le pas mais dans une
  réserve de 2048 points par séquence (4 fois une séquence de 128 pas
  tenue de bout en bout), tassée quand elle est pleine ; au-delà, la
  courbe posée est coupée à la place qui reste. 512 points dans
  chacun des 2304 pas auraient porté un jeu de séquences de 324 Kio à
  1,5 Mio (2304 x 512 = 1,18 Mio de plus).
- **Durée de la courbe** : celle du trig au relâché, `LEN` x 4 points ;
  la dernière pression reçue tient jusqu'au bout.
- **Accord** : une courbe par pas, comptée depuis la première note
  jouée du groupe ; chaque note du groupe y écrit, la plus forte reste.
- **Pas de courbe** si aucune pression n'est reçue ou si elle reste à
  zéro : `AT` vaut comme avant (0 pour un trig enregistré).
- **Lecture** : une valeur tous les seizièmes de pas (6,6 ms à
  143 BPM : 105 / 16), pour chaque note du trig ; le premier point part
  avec la note. Un retrig ne relance pas la courbe.
- **Swing** : appliqué au rang du pas compté depuis le Start (les pas
  2, 4, 6 d'une séquence de longueur paire), à la vitesse de la track.
  Le micro-décalage s'y ajoute. 75 % = un demi-pas de retard.
- **Message du swing** : `F0 7D 21 <track, ignorée> <50 à 75> F7`.
- Question 1 (pression vers la DT2) : toujours ouverte, la courbe
  n'est rejouée que sur les parties.

## Slices 35 et 36 : décalage d'une page, métronome (cadrées le 2026-12-31 ; codées le même jour sur demande, v0.100.0 et v0.102.0 ; propositions et écarts à confirmer ; jamais essayées)

Les gestes de la MK2 sont dans `mr-brain/ARBITRAGES.md`, « Slices 44 à
47 », qui fait foi pour eux.

**Slice 35, décalage.** Exemple : page A de la track 5, trigs aux pas
1, 5, 9 et 13 ; un décalage à droite les met aux pas 2, 6, 10 et 14.

1. Message `F0 7D 20 <track> <page 0 à 7> <0 gauche, 1 droite> F7`.
2. Les pas de la page qui sont dans la longueur tournent d'un cran, en
   boucle ; chaque pas garde tout ce qu'il porte.
3. Une note en cours finit à sa durée ; le pas en lecture n'est pas
   rejoué.

**Slice 36, métronome.** Exemple : `mr-brain` tient l'horloge, TEMPO
verrouillé : un clic à chaque temps.

1. Message `F0 7D 22 <0 ou 1> F7` : métronome coupé ou en service.
   (`7D 1E` est gardé pour la pression de la 34.A, `7D 21` pour le
   swing de la 34.C.)
2. Le clic est produit par l'app, hors des deux parties et de leurs
   effets : un sinus bref (20 ms), à 2 kHz sur le premier temps de la
   mesure, 1 kHz sur les autres, à -18 dBFS en crête.
3. Il suit la position de la clock, comme les séquences ; lecture
   arrêtée, il se tait. Il n'est pas dans le rendu hors ligne.

**Codées le 2026-12-31.** Écarts et précisions, à confirmer :

- Décalage : une page dont un seul pas est dans la longueur ne bouge
  pas. Les courbes de pression suivent leur pas.
- Métronome : le clic décroît en ligne droite sur ses 20 ms. Le
  premier temps de la mesure est compté depuis le Start (un temps sur
  quatre) ; après un Continue il reprend la position du moteur.
- Le clic sort avec le reste, par la sortie de l'app : il s'entend
  dans la sono, pas seulement au casque.

**Deux demandes du 2026-12-31, traitées le même jour (v0.102.1) :**

- « Le TRIG setup a un bug quand on change le speed, quand on repasse
  par 1 il n'y a plus de son. » Cause : `setSpeed` gardait le rang du
  prochain pas compté à l'ancienne vitesse. De 2X à 1X après 96 tics,
  ce rang valait 33 (96 / 3 + 1) alors que la lecture en était au pas
  17 (96 / 6 + 1) : la track attendait le tic 198 (33 x 6). Corrigé :
  le rang repart du pas qui suit la position. Un retrig en cours
  s'arrête au changement de vitesse.
- « SHIFT + potard LENGTH soit un multiple de 16 comme dans Elektron. »
  SHIFT tenu, chaque cran de `LENGTH` mène au multiple de 16 suivant
  ou précédent (20 pas : 32 en montant, 16 en descendant), de 16 à
  128. Sans SHIFT : au pas près, comme avant. Rien à changer dans
  `mr-brain` (SHIFT + encoder part déjà en pas fins).

Le tempo lui-même ne demande rien à l'app : elle suit la clock que
`mr-brain` émet. L'accord par NAVIGATE (slice 46) et BROWSE partout
(slice 47) ne demandent rien non plus, sauf constat à l'essai.

## Bibliothèque partagée (slice 0, faite le 2026-12-23)

```
music/
  libs/
    mk2/      HID, LED, écrans de la MK2          (miss-track/mk2/)
    host/     files, hôtes audio et MIDI           (parties génériques de
              (JUCE, JACK), clock                   miss-track/host/, pi/, app/)
    fx/       effets, une classe par effet         (extraits de engine/LoopFx,
                                                    slice 7.A, 2026-12-24)
    screen/   dessin d'un écran en mémoire         (engine/Screen)
  miss-track/   moteur, façade, app, pi
  miss-tables/  moteur, app, pi
  mr-brain/     Python
```

**Fait le 2026-12-23** (`libs/` v0.1.0, `miss-track` v0.44.0). Le tri
fichier par fichier donne moins de générique que le schéma ci-dessus :

| Dans `libs/` | Contenu | Resté dans `miss-track` |
|---|---|---|
| `mk2/` | tout `miss-track/mk2/` (entrées, LED, écrans, `Device`, `Hidapi`, `mk2-probe`) et ses tests | rien |
| `host/` | `Queue.h` seul (file sans verrou, espace de noms `host`) | `Events`, `StatusCell`, `Mk2Facade`, `Mk2Thread`, `Mk2Hidapi` : tous incluent le moteur de `miss-track` (`Engine`, `Status`, table des commandes) ; `app/` (JUCE) et `pi/` (JACK, ALSA) aussi |
| `screen/` | classe `Screen` et sa police 5 x 7 (espace de noms `screen`) ; `Pen`, boîte à dessin des vignettes, depuis la slice 8.A | le dessin de l'état (`drawStatus`, `drawMenuLines`...), `Mk2Screens`, `Mk2Icons` |

Conséquence pour la 1.B : `libs/host/` n'apporte que la file ; l'hôte
audio et MIDI de `miss-tables` (JUCE) est écrit dans `miss-tables/app/`.
Un hôte audio commun aux deux apps ne se justifie pas avant qu'un
second code en ait besoin à l'identique.

Cibles CMake : `oalam-mk2`, `oalam-mk2-hid`, `oalam-host`,
`oalam-screen`, `oalam-libs-tests` (noms posés sans arbitrage).
`miss-track` prend `libs/` par `add_subdirectory(../libs)`.

Non vérifié : `miss-track-pi` n'a pas été reconstruit sur le Pi ; le Pi
doit recevoir `libs/` à côté de `miss-track/` (README de `miss-track`).

Constats faits avant la slice, en lisant `miss-track/CMakeLists.txt` :

- `miss-track-host` lie aujourd'hui `miss-track-engine` : `host/` mêle du
  générique (`Queue`, `Mk2Thread`, `Mk2Hidapi`) et du propre à
  `miss-track` (`Events`, `Mk2Facade`). Le tri se fait fichier par
  fichier ; je ne l'ai pas encore fait.
- `LoopFx` : son degré de liaison à la boucle n'est pas vérifié.
- Le build du Pi et le README de `miss-track` citent des chemins
  (`rsync` du dossier `miss-track/` seul) qui ne suffiront plus.

Critère de fin de la slice 0 : aucun changement de comportement ; les
tests de `miss-track` passent tous ; l'app Mac et `miss-track-pi` se
construisent ; README, CHANGELOG et SPEC de `miss-track` à jour.

Préalable : les modifications en cours de `miss-track` (14.B, 14.C, non
commitées) sont commitées avant le déplacement, pour ne pas mêler deux
opérations dans un commit.

## Matériel

- **Pi 5**, 4 ou 8 Go, alimentation officielle, refroidisseur. Prix non
  vérifiés (de mémoire : 90 à 115 € hors carte SD).
- **Audio (arbitré le 2026-12-23)** : le DAC Sabre I2S de l'utilisateur
  est la sortie du synthé, câblée aux entrées de la DT2. `miss-tables`
  n'a pas d'entrée audio. Aucun DAC à ajouter.
- **Daisy** : elle porte `miss-track` dans la boîte (décision 6), pas
  `miss-tables`. Elle dépend de la slice 9 de `miss-track`, pas encore
  codée.
- **Sur le Mac (arbitré le 2026-12-23)** : pour la slice 1.B, le synthé
  sort sur la sortie audio courante du Mac, sans passer par la DT2. Le
  câblage vers les entrées de la DT2 se règle plus tard.

### Banc sur le Pi 3B et architecture de la boîte (mesuré le 2026-12-29)

Question de l'utilisateur : des Daisy synchronisées en parallèle
porteraient-elles les patchs en x4 qui ne passent pas ? Le banc a
tourné sur le Pi 3B pour répondre par une mesure. Rien n'est arbitré
ici : la décision 3 (Pi 5, pas de Daisy pour `miss-tables`) tient.

- **Conditions** : `miss-tables-bench 1` et `miss-tables-bench parts 1`
  (1 s par situation, bloc de 64 à 48 kHz, 1 333,3 µs), un seul fil.
  Pi 3 Model B Rev 1.2 (`mk-brain`), noyau 6.18.60 en 64 bits,
  g++ 14.2, `Release` sans option propre au Cortex-A53, arbre de la
  v0.78.0 copié dans `~/bench/mt` (hors de `~/musiclib`). 53 °C,
  `throttled=0x0`. Service `mk-brain` en état `activating` pendant le
  banc, laissé tel quel. Référence : le même banc sur le Mac M4 Pro le
  même jour, binaire du 2026-12-28 à 23 h 28 (écart de version
  possible avec l'arbre copié).
- **Rapport Pi 3 / Mac, un coeur** : médiane 28,7 en x1, 27,5 en x2,
  26,7 en x4 ; de 14,0 à 36,4 selon le code. Les filtres de
  sst-filters passent le mieux (`F Ldr24` 14,0, `F 3-Ler BP` 16,5,
  `FOLD + RESO` 16,6), les traitements de spectre et les routes à
  l'échantillon le moins bien (`SPEC balaye` 36,4, `2 trait.` 34,1,
  `8 r. ech.` 33,2, `3 LFO audio` 33,1, `Resonateur` 33,1).
- **Mesures, 16 voix, moyenne par bloc** :

  | Situation | Mac | Pi 3 | Part du bloc sur le Pi 3 | Rapport |
  |---|---|---|---|---|
  | `STACK FB` x1 | 26,7 µs | 773,7 µs | 58,0 % | 29 |
  | `STACK FB` x2 | 53,8 µs | 1 444,3 µs | 108,3 % | 27 |
  | `STACK FB` x4 | 105,2 µs | 2 762,6 µs | 207,2 % | 26 |
  | `F Ldr24` x4 | 434,6 µs | 6 083,2 µs | 456,3 % | 14 |
  | `Ldr24 + SVF` x4 | 441,1 µs | 6 225,2 µs | 466,9 % | 14 |
  | `R. SYMPA` x4 | 271,1 µs | 7 225,5 µs | 541,9 % | 27 |
  | `Resonateur` x4 | 285,7 µs | 9 449,5 µs | 708,7 % | 33 |
  | `SPEC balaye` x4 | 315,1 µs | 11 475,5 µs | 860,7 % | 36 |
  | `2 trait.` x1 | 106,4 µs | 3 630,1 µs | 272,3 % | 34 |
  | `2 trait.` x2 | 219,7 µs | 7 463,5 µs | 559,8 % | 34 |
  | `2 trait.` x4 (le plus lourd) | 425,1 µs | 14 485,1 µs | 1 086,4 % | 34 |
  | `STACK FB` x4, 1 voix | 10,2 µs | 272,3 µs | 20,4 % | 27 |

- **Situations au-dessus de 100 % d'un coeur du Pi 3** : 19 sur 63 en
  x1, 61 sur 63 en x2, 62 sur 63 en x4 (seule la voix unique passe).
- **Le coût suit le suréchantillonnage** (`parts`, 16 + 0) : 773,7 µs
  en x1, 1 448,9 en x2, 2 784,8 en x4. Deux parties, 8 + 8 avec
  `Ldr24 + SVF` : 1 221,1 µs en x1 (91,6 %), 2 383,9 en x2, 4 623,0 en
  x4.
- **Pic des situations `FX`** : pire bloc de 10,6 à 10,8 ms sur le Pi
  pour une moyenne de 2,8 à 3,0 ms en x4 (`FX plein`, `FX + bus`,
  `FX DIST`, `FX clock`, et `64 c. SPEC`) ; le Mac le montre aussi en
  x2 (167 à 175 µs contre 55 à 64). Cause non cherchée. Si le pic
  tombe au chargement d'un patch, il ferait un trou : à regarder avant
  l'hôte du Pi 5.

**Ce que la mesure dit.**

- **Daisy en parallèle : écartée par la mesure.** Une voix du cas le
  plus lourd en x4 coûte 14 485,1 / 16 = 905 µs sur un coeur du Pi 3,
  soit 68 % du bloc. Un Cortex-M7 à 480 MHz sans NEON est plus lent
  qu'un coeur de Pi 3 (estimation, non mesurée) : une seule voix
  lourde en x4 ne tiendrait pas sur une carte. S'y ajoutent le noeud
  de mixage (effets de partie et bus ont besoin de la somme), une
  horloge audio partagée entre les cartes, l'état commun à diffuser
  (LFO de partie, macros, scènes, allocation des voix) et une
  troisième cible à porter.
- **Pi 3 comme boîte : non.** Sur 3 coeurs, le x4 simple ferait
  207,2 / 3 = 69 % par coeur, et rien de lourd ne passe.
- **Pi 5 : estimé, pas mesuré.** En le supposant 4,5 fois plus rapide
  que le Pi 3 par coeur (hypothèse de mémoire) :
  - `STACK FB` x4 : 2 762,6 / 4,5 = 614 µs, soit 46 % d'un coeur ;
  - `2 trait.` x4 : 14 485,1 / 4,5 = 3 219 µs, soit 241 % d'un coeur
    et 241 / 3 = 80 % par coeur sur 3 coeurs, trop juste ;
  - `2 trait.` x2 : 7 463,5 / 4,5 = 1 658 µs, soit 124 % d'un coeur et
    41 % par coeur sur 3 coeurs.
- **Piste, non cadrée, non arbitrée** : calculer les voix sur 3 coeurs
  du Pi 5 (fils par partie ou par groupes de voix, le quatrième coeur
  à `mr-brain` et au système), avec un plafond pour le cas le plus
  lourd (moins de voix, ou repli en x2). Le moteur n'est pas découpé
  par voix dans un bloc aujourd'hui. À refaire sur le Pi 5 dès qu'il
  est là, avant de fixer un seuil de charge.

## Phases

Découpage des slices 0 et 1 arbitré le 2026-12-23.

**Manuel utilisateur (demande du 2026-12-23).** Chaque slice livre, en
même temps que son code, la partie correspondante de
[manual/](manual/_index.md) (une note par thème, `manual/assemble.sh` fabrique le fichier final). Le manuel décrit ce qui marche, pas la cible.

| Slice | Contenu | Dépend de | Statut |
|---|---|---|---|
| 1.A | Moteur seul : une partie, réservoir de 16 voix, 4 opérateurs à table avec spectre gardé, matrice 4 x 4 en modulation de phase calculée par échantillon, enveloppe d'ampli ; paramètres déclarés par nom ; lecture d'un patch JSON ; tests ; banc de charge hors ligne (suréchantillonnage x1 / x2 / x4). Sans filtres ni effets. | rien | fait le 2026-12-23 (v0.1.0, 35 tests verts), non écouté |
| 0 | `music/libs/` : déplacement de `mk2`, `host` et `screen` depuis `miss-track`, sans changement de comportement. Le découpage de `LoopFx` en `libs/fx/` n'en fait plus partie : il est reporté à la slice des effets. | commit des 14.B / 14.C de `miss-track` | fait le 2026-12-23 (`libs/` v0.1.0, 301 tests verts côté `miss-track`), hôte du Pi non reconstruit |
| 1.B | App Mac jouée en MIDI, sur `libs/host/`. Le patch se règle par le fichier JSON lu au lancement, faute de page d'édition. | 0, 1.A | faite le 2026-12-23 (v0.2.0, 41 tests verts) ; app lancée, aucune note jouée ni écoutée |
| 2 | Opérateurs complets : cases anneau et sync calculées, préréglages `RING` et `HYDRA`, phase à la note (`opN.phase`). Les tables `sinesaw` et `skewsine` existaient depuis la 1.A. | 1.A | faite le 2026-12-23 (v0.3.0, 48 tests verts) ; écoutée par l'utilisateur (dit le 2026-12-25) |
| 3.A | Modulation : 32 routes, 3 enveloppes libres, 4 LFO (`FRE`, `TRG`), vélocité, pression, suivi de clavier, molettes, 8 macros, `voice.pitch` ; calcul par voix, une fois par bloc. | 2 | faite le 2026-12-23 (v0.4.0, 58 tests verts), non écoutée |
| 3.B | LFO : vitesse en SPD x MULT, modes `HLD`, `ONE`, `HLF`, fondu bipolaire, phase de départ, tempo par la clock MIDI | 3.A | faite le 2026-12-23 (v0.5.0, 65 tests verts) ; rendus écoutés (`gate` sans clic, `rampe` conforme, `breathe` difficile à juger) ; clock jamais essayée avec un émetteur |
| 3.C | LFO en bande audio : routes d'un LFO vers hauteur, niveaux et position de table calculées par échantillon à partir de 20 Hz ; coût au banc | 3.B | faite le 2026-12-23 (v0.6.0, 71 tests verts) ; rendus écoutés (`cloche` et `montee` bons, sans accroc au passage des 20 Hz ; `grogne` réglé à l'écoute) |
| 4.A | Filtres, socle : `sst-filters`, 2 filtres par voix, série / parallèle, enveloppe et clavier câblés, types fournis par `sst-filters` | 3.C | faite le 2026-12-23 (v0.7.0, 85 tests verts) ; rendus `filtre` et `deux-filtres` écoutés et validés ; `LP 3-Ler` et `LP Ldr12` renvoyés à la 4.B |
| 4.B | Filtres : types à écrire (Steiner, LP Gate, 1 pôle, 8 pôles, Vowel, plus `LP 3-Ler` et `LP Ldr12`), en 4.B1 à 4.B3 | 4.A | faite le 2026-12-23 : 4.B1 (v0.8.0), 4.B2 Steiner (v0.9.0), 4.B3 `LP Gate` et `Vowel` (v0.10.0, 90 tests verts) ; écoutée par l'utilisateur (dit le 2026-12-25) ; Steiner par un état variable écrêté, pas par un Sallen-Key |
| 4.C | Filtres : types hors Hydrasynth (diode ladder, peignes, échantillonneur-bloqueur, warps) | 4.A | faite le 2026-12-23 (v0.11.0, 94 tests verts) ; écoutée par l'utilisateur (dit le 2026-12-25) |
| 5.A | Tables à plusieurs cycles : fichiers WAV 2048 x N de `tables/`, 4 tables d'usine à 64 cycles, table citée par son nom | 3.C | faite le 2026-12-23 (v0.12.0, 101 tests verts) ; écoutée par l'utilisateur (dit le 2026-12-25) ; propositions de détail à confirmer |
| 5.B | Morphing spectral en direct par voix (`opN.morph`), mesure au banc | 5.A | faite le 2026-12-23 (v0.13.0, 107 tests verts) ; `largeur` écouté : `SPEC` plus riche que `MIX`, sans zézaiement, préféré ; `SPEC` par défaut confirmé |
| 5.C | Liste de 8 formes par opérateur | 5.A | faite le 2026-12-23 (v0.14.0, 110 tests verts) ; `formes` écouté : formes reconnaissables, `MIX` se creuse peut-être légèrement et baisse un peu de niveau entre deux formes |
| 5.D | Lecture des vraies tables WAV (Serum, Surge, AKWF) : taille de cycle du fichier, cycle ramené à 2 048 par son spectre | 5.A | faite le 2026-12-24 (v0.39.0, 247 tests verts, 468 tables de Surge XT lues sur 490) ; les huit rendus écoutés et validés par l'utilisateur le 2026-12-25 |
| 6.A | Traitements d'opérateur : 2 emplacements par opérateur, famille spectrale (`STRETCH`, `SMEAR`, `FORMANT`) | 5.B | faite le 2026-12-23 (v0.15.0, 116 tests verts) ; écoutée : mouvement pas trop granuleux (sauf peut-être `brouillage`), note juste sous `STRETCH` ; niveau de `FORMANT` et utilité de `SMEAR` à juger sur des rendus de comparaison |
| 6.B | Famille acide : `voice.mode` (`POLY`, `MONO`, `LEGATO`), `voice.glide`, accent par seuil de vélocité | 6.A, 4.C | faite le 2026-12-23 (v0.16.0, 123 tests verts) ; écoutée : glissement bon, accent ramené de 6 à 2 dB |
| 6.C | Traitements par échantillon : `FOLD`, `PD`, `RESO`, `DRIVE` | 6.A | faite le 2026-12-23 (v0.17.0, 127 tests verts) ; écoutée : `FOLD` et `RESO` validés, `PD` et `DRIVE` à juger sur des rendus à dose fixe |
| 6.D | Famille Mutable : résonateur modal de Rings par voix, après les filtres (`resonator.*`), code repris dans `third_party/mutable/` | 4.A | faite le 2026-12-23 (v0.18.0, 132 tests verts) ; écoutée : `corde` presque une corde, `plaque` métallique, `caisse` gagne un corps |
| 6.E | Famille Mutable : source Plaits par voix, 8 modèles (`source.*`) | 6.D | faite le 2026-12-23 (v0.19.0, 137 tests verts) ; écoutée : 5 patchs sur 8 bien reçus, `charley` à affiner, `essaim` et `poussiere` retouchés puis jugés dans le bon sens |
| 6.F | Interface enfichable par classe, sans son nouveau : 6.F.1 socle et sources, 6.F.2 résonateur, 6.F.3 traitements d'opérateur, 6.F.4 filtres | 6.E | cadrée le 2026-12-23 ; faite le 2026-12-23 : 6.F.1 à 6.F.4 (v0.23.0, 145 tests verts, 180 rendus identiques à l'octet) |
| 6.G | Modèles de Plaits restants (`CHORD`, `ADDITIVE`, `STRING`, `MODAL`, FM 6 opérateurs, `CHIPTUNE`, `STRING MACHINE`) | 6.F | faite |
| 6.H | Autres modèles de Rings (`STRING`, `SYMPA`, `SYMPA Q`, `FM`, `STRING REV`), en 6.H.1 à 6.H.4 | 6.F | 6.H.1 faite le 2026-12-23 (v0.25.0), 6.H.2 faite le 2026-12-24 (v0.26.0), 6.H.3 faite le 2026-12-24 (v0.27.0), 6.H.4 faite le 2026-12-24 (v0.28.0) |
| 7 | Effets : inserts par partie (gabarit de 8 cases de `miss-track`), delay et réverbe sur bus commun, découpage de `LoopFx` en `libs/fx/` | 6 | cadrée le 2026-12-24 en 7.A à 7.E (« Slice 7 : effets »), les 9 propositions arbitrées le 2026-12-24 (limiteur toujours en circuit, modulation des effets en 7.E, durée de la réverbe qui glisse) ; 7.A faite le 2026-12-24 (`libs/` v0.2.0, `miss-track` v0.45.0, référence de rendus identique) ; 7.B faite le 2026-12-24 (v0.29.0, 178 tests verts, 228 rendus identiques, écoutée : 4 patchs validés, `fx-souffle` et `fx-broyeur` retouchés) ; 7.C faite le 2026-12-24 (v0.30.0, `libs/` v0.3.0, 191 tests verts, 252 rendus identiques, écoutée et validée) ; 7.D faite le 2026-12-24 (v0.34.0, 206 tests verts, 276 rendus identiques, écoutée et validée, reste l'essai sur une clock MIDI)  ; 7.E faite le 2026-12-24 (v0.38.0, `libs/` v0.9.0, 243 tests verts, 288 rendus identiques, écoutée et validée) ; 7.F saturation à types cadrée le 2026-12-24 (12 types, x4, filtre et biais arbitrés) ; 7.F.1 faite le 2026-12-24 (`libs/` v0.4.0, `fx::Dist`, retard 35 échantillons, repliement à juger à l'écoute en 7.F.2) ; 7.F.2 faite le 2026-12-24 (v0.31.0, `libs/` v0.4.1, 197 tests verts, 264 rendus identiques, 8,8 µs par bloc, écoutée et validée) ; **slice 7 close le 2026-12-24** : tout est écouté et validé par l'utilisateur, restent les vignettes de `LFO` / `LFO2` (slice 8) ; **clock essayée par simulation le 2026-12-25** (v0.39.2, `libs/` v0.10.0 : gigue de ± 1,5 ms, saut de tempo, arrêt et nouveau Start ; le tempo oscillait de ± 2,4 BPM, `host/Player` suit maintenant le suiveur de clock de `miss-track` monté dans `libs/host/` : ± 0,05 BPM, position à 0,4 ms), l'essai sur la DT2 elle-même reste à faire à l'occasion |
| 8 | Interface Mac sur le modèle de l'app `miss-track` : icônes animées, jeu et réglage au clavier de l'ordinateur (la MK2 n'est pas sous la main) | 7 | cadrée le 2026-12-24 en 8.A à 8.E (« Slice 8 : vignettes et interface Mac ») : vignettes en pixels, manuel alimenté par leur export ; les 11 propositions confirmées le 2026-12-24 ; 8.A faite le 2026-12-24 (`libs/` v0.5.0, `miss-track` v0.45.1, écrans identiques au pixel) ; 8.B faite le 2026-12-24 (v0.32.0, 10 tests de dessin, 9 images dans le manuel, à regarder par l'utilisateur) ; 8.C à 8.E cadrées le 2026-12-24, les 13 propositions et l'ordre confirmés le 2026-12-24 ; 8.C codée le 2026-12-24 (v0.33.0, fenêtre à deux écrans, réglage au clavier, `Cmd` + `S` ; premier essai de l'utilisateur : « ça fonctionne pas mal », essai complet à la fin de la slice) ; 8.E.1 à 8.E.3 codées le 2026-12-24 (v0.36.0, pages `FX`, `BUS`, `SRC`, `RESO`), non essayées par l'utilisateur ; 8.D codée le 2026-12-24 (v0.37.0, valeurs jouées : curseurs d'enveloppe et de LFO, dessins qui suivent la modulation), non essayée par l'utilisateur ; **essai complet fait par l'utilisateur le 2026-12-25** : « à affiner, mais pour le moment ça me convient » ; trois retours : page `SRC` sans effet à l'oreille (le nom du modèle change, pas le son ; non reproduit dans le moteur ni dans l'hôte, 2 tests ajoutés, à reprendre dans l'app), matrice impossible à essayer (8.G), vignettes redondantes (8.F) ; 8.F et 8.G cadrées le 2026-12-25 |
| 8.F | Vignettes larges à la manière Elektron : un dessin pour plusieurs cases (filtre, enveloppes, échos du bus, filtre de la saturation, forme du LFO) | 8 | cadrée le 2026-12-25, groupes arbitrés (« tous les doublons ») ; **codée le 2026-12-25** (v0.40.0, puis v0.41.0 : un pictogramme par modèle de source et de résonateur, 254 tests verts, planches du manuel rejouées, regardées par le codeur), à regarder à l'écran par l'utilisateur ; ordre des cases changé sur 4 pages, à confirmer |
| 8.G | Matrice dans la fenêtre du Mac : 2 pages de 8 cellules, profondeur à l'encodeur, type avec `Ctrl` | 8 | cadrée le 2026-12-25, propositions arbitrées et codée le 2026-12-26 (v0.68.0, « État de la 8.G ») ; essayée par l'utilisateur le 2026-12-27 (« essai fructueux ») |
| 9 | Deux parties : un patch et un canal MIDI chacune, réservoir de 16 voix partagé ; 9.A moteur, 9.B hôte et app | 8 | cadrée le 2026-12-25 (« Slice 9 : deux parties »), canal réglable par partie arbitré, propositions principales confirmées le 2026-12-25 ; **9.A faite le 2026-12-25** (v0.46.0, 276 tests verts, 381 rendus identiques, rendu à deux patchs à écouter) ; **9.B codée le 2026-12-25** (v0.47.0, 287 tests verts, fenêtre à essayer), avant la 30.G de `mr-brain` |
| suivantes | `LINK` / split, mode d'édition dans `mr-brain`, hôte Pi 5 | | à cadrer |
| 10 | Bibliothèque de patchs par instrument : `bass/`, `acid/`, `lead/`, `pad/`, `keys/`, `perc/`, `fx/`, essais actuels dans `essais/` | 8 | cadrée le 2026-12-25, classement arbitré ; **faite le 2026-12-25** (v0.42.0, 254 tests verts) : 74 essais déplacés, 47 instruments écrits sans écoute, niveaux recalés sur mesure, rendus dans `~/Desktop/miss-tables-patchs/` ; lot `exp/` le 2026-12-25 (v0.43.0, 10 instruments sur tables tierces, écouté : « pas mal ») ; **second lot le 2026-12-25** (v0.49.0, 294 tests verts) : 24 instruments dont dix kicks tribe / mental / hardtek, 71 en tout, écrits sans écoute ; reste le tri à l'oreille par l'utilisateur |
| 11 | LFO à pas : forme `step`, objet `steps` du patch, `opN.pitch` ; 11.A moteur et vignette, 11.B édition des pas dans l'app | 3.B | 11.A faite le 2026-12-25 (v0.45.0), jamais écoutée ; **11.B codée le 2026-12-25** (v0.48.0, 294 tests verts, module `STEPS` et case `LEN` à essayer dans la fenêtre) |

**Pas de seuil de charge avant le Pi 5 (arbitré le 2026-12-23).** Sur
le Mac, le banc compare les variantes entre elles (coût par voix,
x1 / x2 / x4) ; le seuil se fixe quand le Pi 5 est mesuré.

Critère de fin de la 1.A (proposition) : tests verts ; le banc sort la
charge par voix pour x1, x2 et x4 ; un rendu hors ligne en fichier WAV
permet d'écouter les préréglages `PARA` et `STACK` avant que l'app
existe.

Fait en 1.A, à savoir pour la suite :

- **Mesure du banc sur le Mac** (16 voix, moyenne par bloc de 1 333 µs) :
  x1 de 20 à 26 µs, x2 de 18 à 50 µs, x4 de 36 à 101 µs selon la
  matrice ; pire bloc 183 µs (13,8 %) en x4 avec 16 cases actives. Le
  détail est dans README.md.
- **Cases sync et anneau** : muettes en 1.A, calculées depuis la
  slice 2.
- **Posé sans écoute** : profondeurs d'usine 0,5 (réinjection 0,4),
  indice maximal de 2 cycles à profondeur 1, réinjection lissée sur deux
  échantillons, marge de sortie de 0,25, glissement de la matrice étalé
  sur un bloc.
- **Dépendance ajoutée** : nlohmann/json (licence MIT), pour lire les
  patchs.
- **Phase des opérateurs** remise à zéro à chaque note en 1.A ; réglage
  `opN.phase` depuis la slice 2.

Fait en 1.B, à savoir pour la suite :

- **`host/Player`** (sans JUCE) porte la traduction du MIDI et le rendu
  par tranches ; l'hôte du Pi 5 le reprendra tel quel. `app/` ne contient
  que JUCE.
- **Retard constant d'un bloc de la carte** : une note est jouée à sa
  place dans le bloc suivant celui où elle arrive. Il s'ajoute à la
  latence de la question 22.
- **Tous les canaux MIDI** jouent la partie unique ; le canal par partie
  vient avec la seconde partie.
- **Posé sans arbitrage**, à confirmer ou retirer : x2 au lancement,
  clavier dessiné dans la fenêtre, bouton `Reload`, aucune entrée MIDI
  matérielle cochée au départ, port virtuel nommé `miss-tables`.
- **Changement de patch** : sous un verrou que le fil audio essaie sans
  attendre ; un bloc de silence au plus, notes coupées.

Fait en 2, à savoir pour la suite :

- **Sync sans limitation de bande.** Le retour de phase est placé à la
  fraction d'échantillon près, mais la cassure n'est pas adoucie : le
  repliement est laissé au suréchantillonnage. À juger à l'écoute en x1
  et x2 ; une correction (polyBLEP ou fenêtre, comme le `Window` de
  l'Hydrasynth) reste possible.
- **Le sync suit le cycle nu de la source**, pas sa phase modulée ; un
  retour de phase imposé par un sync ne compte pas comme un cycle pour
  une autre case sync.
- **Anneau sur la diagonale** : carré de l'échantillon courant (et non
  produit avec l'échantillon précédent, comme les autres cases),
  passe-haut à 20 Hz, un par opérateur.
- **Écoute du 2026-12-23 (rendus hors ligne)** : `RING` à profondeur 1
  jugé utilisable ; glissement du sync sans marche ; x1 grésille
  légèrement plus que x2 sur le sync ; le patch `hydra` saturait un peu
  sur l'accord, son `amp.level` est passé de 0,8 à 0,5 (à réécouter).
- **Encore posé sans écoute** : coupure du passe-haut, anneau sur la
  diagonale, `opN.phase` en `FREE`.
- **Coût** : nul à l'échelle du banc (`HYDRA`, une case de chaque type,
  16 voix : 22 µs par bloc en x2, contre 40 µs pour `STACK FB`).
- **Patch d'essai « Drone RM »** de DUAL-VCO.md non écrit : il demande
  l'équivalent du `BAL` du Syntakt, à faire correspondre.

Fait en 3.A, à savoir pour la suite :

- **Charge de base en hausse d'environ un quart** : `STACK FB`, 16 voix,
  40 µs avant et 51 µs après en x2 (77 et 105 µs en x4, soit 7,8 % du
  bloc). Cause : glissements par échantillon des niveaux, panoramiques
  et gain, et matrice calculée par voix. 8 routes actives n'ajoutent
  rien de mesurable (52 µs en x2).
- **Écoute du 2026-12-23 (rendus hors ligne)** : `breathe` respire sans
  grésillement ; chute de hauteur de `pluck` plutôt lisse, sans
  certitude. Sans route, le rendu de `stack` est identique à celui
  d'avant la 3.A, échantillon par échantillon (écart maximal 0 sur
  672 000 valeurs). Molette et pression jamais essayées au contrôleur.
- **`Voice::process`** fait un bloc complet ; `Voice::render` reste pour
  les tests. Le synthé ne tient plus de matrice commune.
- **Paramètres à choix** : leurs valeurs sont nommées dans la table des
  paramètres (`values`), le patch les cite par leur nom.

Fait en 3.C, à savoir pour la suite :

- **Mesure du banc sur le Mac** (`STACK FB`, 16 voix, moyenne par bloc
  de 1 333 µs) : sans route 49 µs en x2 et 103 µs en x4, inchangé ; un
  LFO audio vers la hauteur 63 et 128 µs ; trois LFO audio (hauteur,
  niveau, table) 87 et 173 µs (12,9 %) ; les mêmes par bloc 49 et
  100 µs. Un LFO rapide ajoute donc de 13 à 25 µs en x2 pour 16 voix.
- **Sous 20 Hz rien ne change** : les patchs d'avant rendent pareil.
- **`opN.position` sans effet audible** : les 6 tables d'usine n'ont
  qu'un cycle (vrai depuis la 1.A). Le calcul par échantillon est en
  place, il s'entendra avec la première table à plusieurs cycles.
- **Non optimisé** : le sinus du LFO et le 2^x de la hauteur sont ceux
  de la bibliothèque standard, par échantillon. À reprendre si le Pi 5
  le demande.

Slice 4 = filtres, slice 5 = tables à plusieurs cycles, slice 6 = traitements d'opérateur (choix utilisateur du 2026-12-23). L'ordre des slices 7 et suivantes n'est pas arbitré.

## Questions ouvertes

Tranchées le 2026-12-23 et reportées dans les sections concernées :
réglage du split dans `PART`, `FREEZE` sur une track de la DT2, table
des étiquettes, préréglages de la matrice, cases `DLY` / `REV` et effets
de boucle, nombre de filtres / enveloppes / LFO, macros, ordre des
familles, format des patchs.

1. **Sortie** : une paire suffit-elle, ou deux paires un jour ? Une
   seule pour l'instant ; ne bloque rien.
2. **Licence** : tranché le 2026-12-23 pour `sst-filters` (retenu,
   `miss-tables` devient GPL-3.0 s'il est diffusé). Reste ouvert pour
   Vital.
3. **Préréglage `HYDRA`** : tranché le 2026-12-23 (table des
   préréglages).
4. **Scènes et verrous** sur les paramètres d'une partie : à cadrer
   avec le module `PERF`, hors des premières slices.
5. **Ordre des slices** : tranché le 2026-12-24 pour les deux
   suivantes, 7 = effets, 8 = interface Mac au clavier (table des
   phases). Reste ouvert : l'ordre des slices 9 et suivantes, et le
   numéro de la slice « LIVE REC du Pi » dans `mr-brain`.
6. **Apports DUAL-VCO** : position de matrice par voix en lecture
   `NOTE` ; `BEND` commun ou par opérateur ; sort du patch d'essai
   « Duck ».

### Points soulevés par la revue du 2026-12-23 (non arbitrés)

Tranchés le 2026-12-23 et reportés plus haut : calcul de la matrice
par échantillon (7), format audio et absence de seuil avant le Pi 5
(8), identité des paramètres (9), découpage des slices 0 et 1 (10),
patch JSON dès la slice 1 (11), architecture en blocs et absence
d'arpégiateur (12), câblage audio de la boîte (13), clock et commandes
en MIDI (14, 15), encodeurs en mode jeu (16), sync progressif (17),
16 voix partagées et vol de voix (18), patch et projet (19),
2 traitements par opérateur (20), paramètres non continus hors des
scènes (21), sortie du Mac pour la 1.B (24).

Restent ouverts, aucun ne bloque la slice 1.A :

18. **Coût de l'unisson** dans le réservoir de 16 voix.
22. **Latence du synthé** par rapport aux tracks de la DT2 (tampon du
    synthé, conversion, entrée de la DT2) : à mesurer à l'essai.
23. **Couleur des pads par zone de split**, clignotement des LED
    `SYN 1` / `SYN 2`.
25. **Effets partagés avec une Daisy** : `miss-track` sur la Daisy et
    `miss-tables` sur le Pi compilent les mêmes effets de `libs/fx/`
    pour deux cibles.
26. **Table des SysEx** et **table des numéros NRPN** : à écrire à la
    slice d'édition.
27. **Câblage du Mac vers les entrées de la DT2**, après la 1.B.
28. **Saturation à types** : cadrée le 2026-12-24 en slice 7.F
    (« Slice 7.F : saturation à types »), propositions confirmées,
    7.F.1 faite, 7.F.2 codée et écoutée. Calcul par primitive écarté
    le 2026-12-24 (le repliement mesuré sur un accord aigu est à
    -54 dB). Niveaux recalés le même jour (`libs/` v0.5.1) : les 12
    types sortent à 3 dB près du son sans effet. Close, sauf retour
    d'écoute.
