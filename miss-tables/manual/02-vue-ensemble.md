# Vue d'ensemble : architecture, inspirations, possibilités

Avant d'entrer dans le détail de chaque module, cette note donne la
carte : de quoi une voix est faite, dans quel ordre le son la traverse,
et ce que cela permet. Un synthé se lit comme une chaîne : quelque
chose fabrique un son brut, quelque chose le sculpte, quelque chose lui
donne sa forme dans le temps. Ici la chaîne a une particularité : les
quatre générateurs de son peuvent agir les uns sur les autres avant
d'être sculptés.

## En deux phrases

`miss-tables` est un synthé polyphonique à 4 opérateurs par voix : chaque
opérateur lit une table d'onde, et une matrice 4 x 4 dit qui module qui.
Le son passe ensuite dans deux filtres, un ampli et un résonateur, puis
dans des effets, et presque tout se module. Deux parties, chacune avec
son patch, se partagent les 16 voix.

## Le trajet du son dans une voix

![Le trajet du son dans une voix](img/02-trajet-voix.svg)

Le schéma se lit de gauche à droite :

| Étape | Ce qui s'y passe | Note |
|---|---|---|
| 1. Opérateurs | 4 oscillateurs lisent chacun une table d'onde, la déforment par deux mutants, lui donnent un niveau qui évolue | « Opérateurs », « Tables d'onde », « Mutants » |
| 2. Matrice | le câblage, libre : décide qui s'entend et qui ne sert qu'à changer le timbre d'un autre | « La matrice » |
| 3. Source | un modèle tout fait (percussion, corde, voix) s'ajoute aux opérateurs | « Source Plaits » |
| 4. Filtres | deux filtres retirent ou soulignent une partie du son | « Filtres » |
| 5. Ampli | donne à la note sa forme dans le temps et sa force | « Ampli » |
| 6. Résonateur | fait sonner le tout comme une corde ou une plaque | « Résonateur » |
| 7. Mélange | les voix d'une partie sont additionnées dans une paire stéréo | « La sortie audio », plus bas |
| 8. Effets et bus | la somme passe dans les 8 cases d'effets de la partie, puis envoie au delay et à la réverbe communs ; un plafond tient la sortie | « Effets », « Bus : delay et réverbe » |

En pointillé, la modulation : elle ne porte pas de son, elle fait bouger
les réglages des blocs pendant la note (« Modulation »).

## La matrice : un câblage libre, gardé dans le patch

C'est l'idée centrale du synthé, et ce qui le distingue de ses modèles.

| Machine | Comment les oscillateurs sont reliés |
|---|---|
| synthé classique, Hydrasynth | une chaîne figée : les oscillateurs vont au mélangeur, puis au filtre ; l'un peut moduler l'autre par quelques prises prévues d'avance |
| synthé FM classique | un algorithme choisi dans une liste fermée (32 sur un DX7) : on prend le câblage le plus proche de ce qu'on veut |
| `miss-tables` | pas de liste : une grille de 16 cases où l'on écrit soi-même qui agit sur qui, comment et combien. Le câblage fait partie du son, il est gardé dans le patch |

Les 8 préréglages (`PARA`, `STACK`, `RING`...) ne sont donc que des
points de départ, pas le catalogue. Un préréglage comme `STACK` se lit
de deux façons : en grille, comme il est écrit dans un patch, ou en
chaîne, comme on l'entend.

![Le préréglage STACK en grille et en chaîne](img/02-matrice-stack.svg)

Une case ne dit pas seulement « combien », elle dit aussi « comment ».
Il y a trois façons pour un opérateur d'agir sur un autre :

![Les trois types de case](img/02-cases.svg)

| Type | En une phrase | Ce qu'on en tire |
|---|---|---|
| phase | la source tord la forme de la cible | la FM : pianos électriques, cuivres, basses, cloches |
| anneau | la cible est multipliée par la source | métal, cloches, trémolo quand la source est lente |
| sync | la cible repart de zéro au rythme de la source | leads criards, balayages de timbre sans filtre |

Les 8 préréglages combinent ces liens. Les voir dessinés aide à
choisir un point de départ :

![Les 8 préréglages de matrice](img/02-prereglages.svg)

Exemple d'un câblage qui n'existe dans aucune liste : `OP 3` module à
la fois `OP 1` et `OP 2`, `OP 4` multiplie `OP 2` en anneau, `OP 1` se
réinjecte un peu, et l'on entend `OP 1` et `OP 2`.

```json
"matrices": [ {
  "cells": [
    { "from": 3, "to": 1, "depth": 0.4 },
    { "from": 3, "to": 2, "depth": 0.25 },
    { "from": 4, "to": 2, "depth": 0.6, "type": "ring" },
    { "from": 1, "to": 1, "depth": 0.15 }
  ],
  "out": [1, 1, 0, 0]
} ]
```

Trois conséquences :

- **Changer une case, c'est changer d'algorithme** : pas besoin d'en
  chercher un autre dans une liste, on ajoute ou on retire un lien.
- **Les profondeurs sont continues** : entre « 3 module 1 » et « 3 ne
  module pas 1 », il y a tous les dosages.
- **Un patch garde 8 câblages et glisse de l'un à l'autre** par un seul
  réglage, la position, qui se module : le câblage lui-même devient un
  geste de jeu, du son doux (4 opérateurs côte à côte) au son dur (une
  pile FM).

## Deux filtres, deux montages

Après la matrice, le son est sculpté par deux filtres. Un seul réglage,
`filter.routing`, décide s'ils travaillent l'un après l'autre ou côte à
côte.

![Les deux montages des filtres](img/02-deux-filtres.svg)

- **En série**, le second filtre reçoit ce que le premier a laissé
  passer : c'est le montage par défaut, celui d'un synthé à un filtre
  quand le second est ouvert.
- **En parallèle**, la voix se sépare en deux chemins : chaque
  opérateur dit quelle part de lui va à chaque filtre. C'est le moyen
  d'avoir deux couleurs dans une même note.
- **Chaque filtre a 28 types**, du passe-bas classique au peigne et à
  la voyelle, et son propre drive (« Filtres »).

## La modulation : ce qui fait bouger le son

Tout ce qui précède décrit un son immobile. La modulation le met en
mouvement : une source fournit une valeur qui change, une route la
porte vers un réglage, avec une profondeur.

![Sources, routes et destinations](img/02-modulation.svg)

- **Deux familles de sources.** Celles qui viennent du son lui-même
  (une enveloppe part à chaque note, un LFO va et vient) et celles qui
  viennent du jeu (force de la note, pression du doigt, place sur le
  clavier, molettes, macros).
- **Tout est par voix.** Chaque note a ses enveloppes et ses LFO : dans
  un accord, chaque note ouvre son propre filtre à son propre moment.
- **Deux liens sont déjà câblés**, sans route : l'enveloppe 1 et le
  clavier vers les deux filtres (`filterN.env`, `filterN.key`).
- **Une route peut viser une autre route** : la molette qui règle la
  profondeur d'un vibrato, par exemple.

Exemple, dans le patch `filtre` : jouer plus fort ouvre le filtre d'une
octave de plus.

```json
"routes": [ { "source": "velocity", "dest": "filter1.cutoff", "depth": 0.1 } ]
```

## Trois sons, trois trajets

Aucun son n'utilise tous les blocs à la fois. Trois patchs livrés
montrent trois façons de traverser la voix.

| Patch | Opérateurs et matrice | Filtres | Ampli | Résonateur |
|---|---|---|---|---|
| `filtre` | 2 scies côte à côte | font le son | tenu | éteint |
| `stack` | pile FM : font le son | ouverts | tenu | éteint |
| `corde` | 1 scie, simple impulsion | ouverts | 30 ms | fait le son |

**`filtre` : le son se fait au filtre (soustractif).** Deux scies
désaccordées de 9 centièmes donnent une matière riche ; un filtre fermé
à 180 Hz n'en laisse passer que le grave, et l'enveloppe 1 l'ouvre à
chaque note de 4,5 octaves, soit jusqu'à 180 x 2^4,5 = 4 070 Hz.

```json
"op1.table": "saw", "op2.table": "saw", "op2.detune": 9.0,
"filter1.type": "LP MS20", "filter1.cutoff": 180, "filter1.res": 0.6, "filter1.env": 0.45
```

**`stack` : le son se fait dans la matrice (FM).** Quatre sinus en
pile. `OP 2` et `OP 3`, deux et trois fois plus aigus que la note,
ont des enveloppes qui retombent vite : l'attaque est brillante, la
tenue plus ronde, sans aucun filtre.

```json
"op2.ratio": 2.0, "op2.env.decay": 0.4, "op2.env.sustain": 0.3,
"op3.ratio": 3.0, "op3.env.decay": 0.2, "op3.env.sustain": 0.1
```

**`corde` : le son se fait au résonateur.** L'ampli ne laisse passer
qu'un coup de scie de 30 ms ; c'est le résonateur, frappé par ce coup,
qui sonne à la hauteur de la note pendant plusieurs secondes.

```json
"amp.decay": 0.03, "amp.sustain": 0.0,
"resonator.type": "MODAL", "resonator.damping": 0.6, "resonator.mix": 1.0
```

Pour les entendre l'un après l'autre :

```bash
for p in filtre stack corde; do
  ~/.cache/miss-tables/build/miss-tables-render patches/essais/$p.json ~/Desktop/$p.wav --os 2
done
```

## Ce qu'il faut retenir du moteur

- **16 voix** de polyphonie (16 notes à la fois), chacune avec ses
  propres opérateurs, filtres, enveloppes et LFO. Deux notes d'un accord
  ne partagent rien. Ce ne sont pas 16 sorties : tout se mêle dans une
  paire stéréo (voir « La sortie audio »).
- **La matrice est calculée à chaque échantillon**, les 4 opérateurs
  ensemble : elle admet donc les boucles (1 module 2 qui module 1) et la
  réinjection d'un opérateur sur lui-même.
- **Un patch garde 8 matrices**, et un réglage, la position, glisse de
  l'une à l'autre. Ce réglage se module comme les autres.
- **Les filtres sont calculés par groupes de 4 voix**, avec des
  coefficients refaits toutes les 1,33 ms (un bloc de 64 échantillons à
  48 kHz) et glissés entre deux blocs.
- **Suréchantillonnage x1, x2 ou x4** de tout le calcul, pour repousser
  le repliement que créent la modulation de phase et l'anneau.

## La sortie audio

Le synthé a **une seule sortie : une paire stéréo**, gauche et droite.
Les 16 voix y sont mêlées ; il n'y a pas de sortie séparée par voix, par
opérateur ou par filtre.

- **Stéréo dès l'opérateur** : chaque opérateur a son panoramique
  (`opN.pan`), les filtres traitent gauche et droite séparément. Un patch
  sans panoramique sort le même signal des deux côtés.
- **48 kHz**, par blocs de 64 échantillons. Le suréchantillonnage x2 ou
  x4 ne change que le calcul interne : la sortie reste à 48 kHz.
- **Marge de sortie** : le mélange est multiplié par 0,25 (-12 dB), pour
  que plusieurs voix à plein niveau n'écrêtent pas d'office. Un
  plafond tient ensuite la sortie de l'app sous -6 dBFS (réglable) :
  un patch poussé (résonance forte, drive, 16 voix) ne fait plus
  écrêter la carte son, mais son volume plonge (« Effets », « Le
  plafond de sortie »). Le rendu hors ligne garde un limiteur à
  0 dBFS.
  `miss-tables-render` affiche la crête d'un rendu.
- **Dans l'app Mac** : la paire sort sur les deux premiers canaux de la
  carte choisie dans `AUDIO / MIDI` ; les autres canaux de la carte
  restent muets. La carte doit tourner à 48 kHz (« Jouer le synthé sur le Mac »).
- **Dans le montage visé** (pas encore en place) : la paire entre dans
  les entrées audio de la DT2, qui la traite comme une source externe.
  Il n'y a qu'une paire pour les deux parties : elles y sont mêlées.

## Comment le programme est découpé

| Couche | Rôle |
|---|---|
| moteur (`engine/`) | tout le son, en C++, sans interface ni accès au matériel : le même code pour le Mac et, plus tard, le Pi 5 |
| hôte (`host/`) | reçoit le MIDI, pose chaque note à sa place dans le bloc, appelle le moteur |
| app (`app/`) | sur le Mac : sortie audio, entrées MIDI, fenêtre |
| outils | `miss-tables-render` (un patch vers un fichier son), `miss-tables-bench` (charge de calcul) |

![Qui joue le synthé, où va le son](img/02-montage.svg)

Le synthé est un instrument MIDI : il ne lit ni clavier ni contrôleur
lui-même. À terme c'est `mr-brain` qui le joue et l'édite depuis la MK2,
comme il joue la DT2 ; aujourd'hui tout port MIDI fait l'affaire
(« Jouer le synthé sur le Mac »). Chaque réglage a un nom stable (`op2.ratio`,
`filter1.cutoff`) : c'est ce nom qu'un patch écrit.

## De quoi il s'inspire

| Source                       | Ce qui en vient                                                                                                                                                                                                                                                             |
| ---------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Hydrasynth (ASM)             | la machine de départ : deux filtres en série ou en parallèle avec une part par source, l'enveloppe 1 et le clavier câblés sur les filtres, 32 routes de modulation, 8 macros, et la liste des types de filtre (ladders, MS20, 3-Ler, Steiner, LP Gate, Vowel, 1 et 8 pôles) |
| Leviasynth (ASM)             | l'idée « en plus évolué » : des opérateurs reliés par un algorithme au lieu d'une chaîne figée, un algorithme libre gardé dans le patch, et le fondu entre 8 algorithmes, devenu ici la liste de 8 matrices et sa position                                                  |
| synthés FM à opérateurs      | la modulation de phase d'un opérateur par un autre, les piles et la réinjection ; ici sans liste fermée d'algorithmes, puisque la matrice est libre                                                                                                                         |
| Elektron (Syntakt, Digitakt) | les LFO réglés en vitesse x multiplicateur, calés sur le tempo, avec les modes `FRE`, `TRG`, `HLD`, `ONE`, `HLF` et le fondu ; les tables `sinesaw` et `skewsine` ; les LFO poussés jusqu'en bande audio                                                                    |
| Surge (logiciel libre)       | le calcul des filtres : la bibliothèque `sst-filters`, d'où viennent aussi les types hors Hydrasynth (diode ladder, peignes, warps, échantillonneur-bloqueur)                                                                                                               |
| `miss-track` (même atelier)  | la découpe moteur / hôte / app, et la file qui porte le MIDI jusqu'au fil audio                                                                                                                                                                                             |

Les notes de lecture sont dans HYDRASYNTH.md, DUAL-VCO.md et VEILLE.md.

## Ce qu'on peut en faire aujourd'hui

- **Sons additifs et d'orgue** : 4 opérateurs en parallèle à des
  hauteurs multiples (préréglage de matrice `PARA`).
- **FM** : cloches, basses métalliques, pianos électriques, par piles
  d'opérateurs (`STACK`), avec réinjection pour aller vers la scie ou le
  bruit (`STACK FB`). Patchs `stack`, `pluck`.
- **Anneau et sync** entre opérateurs, case par case, et mêlés à la FM
  dans la même matrice (`RING`, `HYDRA`). Patchs `ring`, `sync`, `hydra`.
- **Timbres qui évoluent** : la position de matrice glisse d'un
  algorithme à l'autre sous une enveloppe, un LFO, la pression ou une
  macro. Patch `glide`.
- **Modulation en bande audio** : un LFO à plusieurs centaines de Hz
  vers une hauteur ou un niveau fait une source FM ou AM de plus. Patchs
  `cloche`, `grogne`, `montee`.
- **Rythme dans le son** : LFO calés sur le tempo reçu par la clock
  MIDI. Patch `gate`.
- **Soustractif classique** : scies ou carrés dans un ladder, un MS20,
  un Steiner ou un diode ladder, ouverts par l'enveloppe 1. Patchs
  `filtre`, `steiner`, `acide`.
- **Deux chemins dans une voix** : en parallèle, chaque opérateur choisit
  son filtre, par exemple une basse filtrée bas et une harmonique en
  passe-bande. Patchs `deux-filtres`, `poles`.
- **Filtres à caractère** : voyelles promenées par un LFO (`voyelles`),
  porte frappée à la manière d'un LP Gate (`porte`), peigne accordé qui
  suit la note (`peigne`), Steiner qui chante seul à résonance pleine.
- **Percussions, grains, parole, bruit** : 8 modèles du module Plaits
  comme source de plus dans la voix. Patchs `grosse-caisse`,
  `caisse-claire`, `charley`, `grains`, `essaim`, `parole`, `souffle`,
  `poussiere`.
- **Accords, additif, corde, lame, FM à 6 opérateurs, console, ensemble
  de cordes** : 9 autres modèles de Plaits à la même place (la FM à
  6 opérateurs en compte 3, un par banque), 17 en tout. Patchs
  `accord`, `orgue`, `pincee`, `lame`, `fm6`, `puce`, `nappe`.
- **Cordes, barres et plaques** : une impulsion courte dans le
  résonateur de Rings, qui sonne à la hauteur de la note. Patchs
  `corde`, `plaque`, `caisse`.
- **Lignes acides** : une seule voix, notes liées qui glissent, accent
  sur les notes jouées fort, dans un diode ladder. Patch `slide`.
- **Jeu expressif** : vélocité, pression par note, molettes et 8 macros
  sont des sources de modulation comme les autres.
- **Séquences dans une note** : un LFO à pas joue une liste de hauteurs
  tant que la touche est tenue (« Modulation », « Le LFO à pas »).
- **Effets et espace** : 8 cases d'effets par partie (saturations,
  filtre, peigne, chorus, porte et flanger calés sur la clock), un delay
  et une réverbe communs, un plafond en sortie (« Effets », « Bus :
  delay et réverbe »).
- **Deux instruments à la fois** : deux parties, un patch et un canal
  MIDI chacune, dans le même réservoir de 16 voix (« Jouer le synthé sur
  le Mac », « Deux parties »).

## Ce qu'il n'a pas encore

Pas de réglage de la matrice dans la fenêtre du Mac (elle s'écrit dans le
fichier de patch), pas de `LINK` ni de split entre les deux parties, pas
de page d'édition sur la MK2, pas de version Pi 5. Le reste d'un son se
règle dans la fenêtre (« Jouer le synthé sur le Mac ») ou dans son
fichier de patch (« Écrire un patch »). Le détail de ce qui est livré et
de ce qui reste à écouter est dans « État d'avancement » ; la cible est
décrite dans SPEC.md.
