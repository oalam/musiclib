# Vue d'ensemble : architecture, inspirations, possibilités

## En deux phrases

`miss-tables` est un synthé polyphonique à 4 opérateurs par voix : chaque
opérateur lit une table d'onde, et une matrice 4 x 4 dit qui module qui.
Le son passe ensuite dans deux filtres puis un ampli, et presque tout se
module.

Exemple : le patch `filtre` joue deux scies légèrement désaccordées
(`OP 1` et `OP 2`), les envoie dans un filtre `LP MS20`, et laisse une
enveloppe ouvrir ce filtre à chaque note.

## Le trajet du son dans une voix

```
          matrice 4 x 4 (phase, anneau, sync, réinjection)
              |  ^
              v  |
  OP 1 ..... table d'onde, hauteur, enveloppe de niveau --+
  OP 2 ..... idem ----------------------------------------+   niveau de sortie,
  OP 3 ..... idem ----------------------------------------+-> panoramique,
  OP 4 ..... idem ----------------------------------------+   part filtre 1 / filtre 2
                                                                    |
                                    +-------------------------------+
                                    v
                    FILTRE 1 et FILTRE 2 (série ou parallèle, stéréo)
                                    |
                                    v
                    ampli (enveloppe, vélocité) --> mélange des 16 voix --> sortie

  modulation, par voix : 3 enveloppes libres, 4 LFO, vélocité, pression,
  clavier, molettes, 8 macros --> 32 routes --> presque tous les réglages
```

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
  que plusieurs voix à plein niveau n'écrêtent pas d'office. Il n'y a ni
  limiteur ni compresseur : un patch poussé (résonance forte, drive,
  16 voix) peut dépasser 0 dBFS, et c'est alors la carte son qui écrête.
  `miss-tables-render` affiche la crête d'un rendu.
- **Dans l'app Mac** : la paire sort sur les deux premiers canaux de la
  carte choisie dans `Audio / MIDI...` ; les autres canaux de la carte
  restent muets. La carte doit tourner à 48 kHz (« Jouer le synthé sur le Mac »).
- **Dans le montage visé** (pas encore en place) : la paire entre dans
  les entrées audio de la DT2, qui la traite comme une source externe.
  Une seule paire est prévue même quand le synthé aura deux parties ;
  elles y seront mêlées.

## Comment le programme est découpé

| Couche | Rôle |
|---|---|
| moteur (`engine/`) | tout le son, en C++, sans interface ni accès au matériel : le même code pour le Mac et, plus tard, le Pi 5 |
| hôte (`host/`) | reçoit le MIDI, pose chaque note à sa place dans le bloc, appelle le moteur |
| app (`app/`) | sur le Mac : sortie audio, entrées MIDI, fenêtre |
| outils | `miss-tables-render` (un patch vers un fichier son), `miss-tables-bench` (charge de calcul) |

Le synthé est un instrument MIDI : il ne lit ni clavier ni contrôleur
lui-même. À terme c'est `mr-brain` qui le joue et l'édite depuis la MK2,
comme il joue la DT2 ; aujourd'hui tout port MIDI fait l'affaire
(« Jouer le synthé sur le Mac »). Chaque réglage a un nom stable (`op2.ratio`,
`filter1.cutoff`) : c'est ce nom qu'un patch écrit.

## De quoi il s'inspire

| Source | Ce qui en vient |
|---|---|
| Hydrasynth (ASM) | la machine de départ : deux filtres en série ou en parallèle avec une part par source, l'enveloppe 1 et le clavier câblés sur les filtres, 32 routes de modulation, 8 macros, et la liste des types de filtre (ladders, MS20, 3-Ler, Steiner, LP Gate, Vowel, 1 et 8 pôles) |
| Leviasynth (ASM) | l'idée « en plus évolué » : des opérateurs reliés par un algorithme au lieu d'une chaîne figée, un algorithme libre gardé dans le patch, et le fondu entre 8 algorithmes, devenu ici la liste de 8 matrices et sa position |
| synthés FM à opérateurs | la modulation de phase d'un opérateur par un autre, les piles et la réinjection ; ici sans liste fermée d'algorithmes, puisque la matrice est libre |
| Elektron (Syntakt, Digitakt) | les LFO réglés en vitesse x multiplicateur, calés sur le tempo, avec les modes `FRE`, `TRG`, `HLD`, `ONE`, `HLF` et le fondu ; les tables `sinesaw` et `skewsine` ; les LFO poussés jusqu'en bande audio |
| Surge (logiciel libre) | le calcul des filtres : la bibliothèque `sst-filters`, d'où viennent aussi les types hors Hydrasynth (diode ladder, peignes, warps, échantillonneur-bloqueur) |
| `miss-track` (même atelier) | la découpe moteur / hôte / app, et la file qui porte le MIDI jusqu'au fil audio |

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
  de cordes** : 7 autres modèles de Plaits à la même place. Patchs
  `accord`, `orgue`, `pincee`, `lame`, `fm6`, `puce`, `nappe`.
- **Cordes, barres et plaques** : une impulsion courte dans le
  résonateur de Rings, qui sonne à la hauteur de la note. Patchs
  `corde`, `plaque`, `caisse`.
- **Lignes acides** : une seule voix, notes liées qui glissent, accent
  sur les notes jouées fort, dans un diode ladder. Patch `slide`.
- **Jeu expressif** : vélocité, pression par note, molettes et 8 macros
  sont des sources de modulation comme les autres.

## Ce qu'il n'a pas encore

Pas d'effets (delay, reverb, chorus), une seule partie, pas de page d'édition sur la MK2, pas de version Pi 5. Un son se règle
dans son fichier de patch (« Écrire un patch »). La cible est décrite dans SPEC.md.
