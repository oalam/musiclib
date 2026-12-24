# Manuel de miss-tables

Chaque slice livrée ajoute ici la partie qui la concerne. Ce manuel décrit
ce qui marche aujourd'hui, pas ce qui est prévu (voir SPEC.md pour la
cible).

## 1. Où on en est (slices 1.A, 1.B, 2, 3.A, 3.B, 3.C, 4, 5 et 6)

Le synthé se joue sur le Mac, dans une app, par des notes MIDI (partie 5).
Il a deux filtres par voix et 29 types de filtre (slice 4), mais ni effets ni page d'édition : un son se règle dans son
fichier de patch (partie 3). On peut aussi lui faire rendre un fichier son
sans l'app, ce qui sert à comparer deux réglages à l'identique et à
mesurer la charge.

Exemple : écouter le patch `stack` (une pile FM, OP 4 module OP 3 qui
module OP 2 qui module OP 1).

```bash
cd miss-tables
cmake --preset default && cmake --build --preset default
~/.cache/miss-tables/build/miss-tables-render patches/stack.json ~/Desktop/stack.wav --os 2
```

Le fichier contient 16 croches graves à 160 BPM puis un accord tenu 2 s,
soit 7 s. L'outil affiche la crête du rendu.

| Option | Effet |
|---|---|
| `--os 1`, `--os 2`, `--os 4` | suréchantillonnage du calcul ; x1 par défaut. Plus haut = moins de repliement dans l'aigu, plus de calcul |
| `--sweep` | la position de matrice glisse du premier au dernier emplacement utilisé sur la durée du rendu |
| `--acid` | à la place de la phrase, 4 mesures de doubles-croches avec notes accentuées et notes liées (patch `slide`) |

## Vue d'ensemble : architecture, inspirations, possibilités

### En deux phrases

`miss-tables` est un synthé polyphonique à 4 opérateurs par voix : chaque
opérateur lit une table d'onde, et une matrice 4 x 4 dit qui module qui.
Le son passe ensuite dans deux filtres puis un ampli, et presque tout se
module.

Exemple : le patch `filtre` joue deux scies légèrement désaccordées
(`OP 1` et `OP 2`), les envoie dans un filtre `LP MS20`, et laisse une
enveloppe ouvrir ce filtre à chaque note.

### Le trajet du son dans une voix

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

### La sortie audio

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
  restent muets. La carte doit tourner à 48 kHz (partie 5).
- **Dans le montage visé** (pas encore en place) : la paire entre dans
  les entrées audio de la DT2, qui la traite comme une source externe.
  Une seule paire est prévue même quand le synthé aura deux parties ;
  elles y seront mêlées.

### Comment le programme est découpé

| Couche | Rôle |
|---|---|
| moteur (`engine/`) | tout le son, en C++, sans interface ni accès au matériel : le même code pour le Mac et, plus tard, le Pi 5 |
| hôte (`host/`) | reçoit le MIDI, pose chaque note à sa place dans le bloc, appelle le moteur |
| app (`app/`) | sur le Mac : sortie audio, entrées MIDI, fenêtre |
| outils | `miss-tables-render` (un patch vers un fichier son), `miss-tables-bench` (charge de calcul) |

Le synthé est un instrument MIDI : il ne lit ni clavier ni contrôleur
lui-même. À terme c'est `mr-brain` qui le joue et l'édite depuis la MK2,
comme il joue la DT2 ; aujourd'hui tout port MIDI fait l'affaire
(partie 5). Chaque réglage a un nom stable (`op2.ratio`,
`filter1.cutoff`) : c'est ce nom qu'un patch écrit.

### De quoi il s'inspire

| Source | Ce qui en vient |
|---|---|
| Hydrasynth (ASM) | la machine de départ : deux filtres en série ou en parallèle avec une part par source, l'enveloppe 1 et le clavier câblés sur les filtres, 32 routes de modulation, 8 macros, et la liste des types de filtre (ladders, MS20, 3-Ler, Steiner, LP Gate, Vowel, 1 et 8 pôles) |
| Leviasynth (ASM) | l'idée « en plus évolué » : des opérateurs reliés par un algorithme au lieu d'une chaîne figée, un algorithme libre gardé dans le patch, et le fondu entre 8 algorithmes, devenu ici la liste de 8 matrices et sa position |
| synthés FM à opérateurs | la modulation de phase d'un opérateur par un autre, les piles et la réinjection ; ici sans liste fermée d'algorithmes, puisque la matrice est libre |
| Elektron (Syntakt, Digitakt) | les LFO réglés en vitesse x multiplicateur, calés sur le tempo, avec les modes `FRE`, `TRG`, `HLD`, `ONE`, `HLF` et le fondu ; les tables `sinesaw` et `skewsine` ; les LFO poussés jusqu'en bande audio |
| Surge (logiciel libre) | le calcul des filtres : la bibliothèque `sst-filters`, d'où viennent aussi les types hors Hydrasynth (diode ladder, peignes, warps, échantillonneur-bloqueur) |
| `miss-track` (même atelier) | la découpe moteur / hôte / app, et la file qui porte le MIDI jusqu'au fil audio |

Les notes de lecture sont dans HYDRASYNTH.md, DUAL-VCO.md et VEILLE.md.

### Ce qu'on peut en faire aujourd'hui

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

### Ce qu'il n'a pas encore

Pas d'effets (delay, reverb, chorus), une seule partie, pas de page d'édition sur la MK2, pas de version Pi 5. Un son se règle
dans son fichier de patch (partie 3). La cible est décrite dans SPEC.md.

## Comprendre le moteur : de la table d'onde aux 16 voix

Cette partie explique comment le son est fabriqué, étage par étage. Les
réglages eux-mêmes sont en partie 2, leurs noms et leurs plages en
partie 3.

Fil conducteur : on joue un la 4 (note 69, 440 Hz) avec le patch
`stack`, en x1 (48 kHz).

### 1. Lire une table d'onde

Une table d'onde est le dessin d'un seul cycle de son, rangé dans
2 048 cases. L'oscillateur ne calcule pas la forme : il la relit en
boucle, plus ou moins vite selon la note.

- **La phase.** Chaque opérateur tient un compteur qui va de 0 à 1 :
  0 = début du cycle, 1 = fin, puis retour à 0. À chaque échantillon il
  avance d'un pas égal à fréquence / 48 000.
  Pour 440 Hz : 440 / 48 000 = 0,00917. Un cycle prend donc
  1 / 0,00917 = 109 échantillons, et la lecture saute de
  2 048 x 0,00917 = 18,8 cases à chaque fois.
- **Entre deux cases.** La phase tombe rarement pile sur une case : la
  valeur lue est prise sur la droite qui relie les deux cases voisines.
- **Changer la note ne change que le pas.** Une octave plus haut, le pas
  double (37,5 cases par échantillon) ; le dessin reste le même.

**Pourquoi 11 copies de chaque cycle.** Une scie contient tous les
harmoniques : 440, 880, 1 320 Hz, et ainsi de suite. À 48 kHz, rien ne
peut dépasser 24 kHz : un harmonique plus haut ne disparaît pas, il se
replie et revient en bas du spectre comme un son faux (le repliement).
Le moteur garde donc chaque cycle en 11 versions de moins en moins
riches, et choisit à chaque note la plus riche qui tient sous 24 kHz.

| Copie | Harmoniques gardés |
|---|---|
| 0 | 1 023 |
| 1 | 512 |
| 2 | 256 |
| 3 à 10 | 128, 64, 32, 16, 8, 4, 2, 1 |

| Note | Harmoniques possibles sous 24 kHz | Copie lue | Dernier harmonique |
|---|---|---|---|
| la 1 (55 Hz) | 24 000 / 55 = 436 | 256 harmoniques | 256 x 55 = 14 080 Hz |
| la 4 (440 Hz) | 24 000 / 440 = 54 | 32 harmoniques | 32 x 440 = 14 080 Hz |
| la 6 (1 760 Hz) | 24 000 / 1 760 = 13 | 8 harmoniques | 8 x 1 760 = 14 080 Hz |

Une copie par octave : selon la note, le dernier harmonique tombe entre
12 et 24 kHz. En x2, le calcul se fait à 96 kHz, la limite monte à
48 kHz et le la 4 lit la copie à 64 harmoniques.

Ces copies sont fabriquées au chargement, pas pendant le jeu : le cycle
est décomposé en harmoniques (transformée de Fourier), et chaque copie
est reconstruite en n'en gardant que les premiers. Une table d'un cycle
occupe 11 copies x 2 049 valeurs x 4 octets = 90 ko.

**Tables à plusieurs cycles.** Une table de 64 cycles est une pile de
64 dessins. `opN.position` dit où lire dans la pile : à 0,5 sur
64 cycles, la position tombe à 0,5 x 63 = 31,5, soit moitié cycle 32,
moitié cycle 33 (en comptant à partir de 1). Le moteur lit les deux et
les mêle. C'est ce qui distingue une table d'onde d'un oscillateur
classique : le timbre devient un réglage continu, qu'une enveloppe ou
un LFO peut promener.

Ce que la copie par octave ne protège pas : la modulation de phase,
l'anneau et le sync ajoutent des partiels après la lecture, donc
au-delà de ce que la copie contenait. C'est pour eux que le
suréchantillonnage x2 ou x4 existe.

### 2. L'opérateur

Un opérateur est un lecteur de table complet, avec sa hauteur et son
volume propres. Il y en a 4 par voix, tous identiques : rien ne
distingue d'avance un « porteur » d'un « modulateur », c'est la matrice
qui donne les rôles.

```
  note jouée --> x ratio, + detune --> pas de phase --+
                                                      v
  cases de la matrice (phase, sync) ------------> PHASE --> lecture de la table (position)
                                                                    |
                                    enveloppe de niveau (ADSR) --> x
                                                 opN.level -----> x
                                                                    |
                              +-------------------------------------+
                              v                                     v
              vers les cases de la matrice             x niveau de sortie de la matrice
              (il module les autres)                   --> panoramique --> filtres (on l'entend)
```

- **Hauteur** : fréquence de la note x `opN.ratio`, décalée de
  `opN.detune` cents. Avec `op2.ratio` à 2 sur un la 4, `OP 2` tourne à
  440 x 2 = 880 Hz. Un ratio entier donne un harmonique de la note ; un
  ratio comme 3,5 ou 1,41 donne un son de cloche ou de métal.
- **Niveau** : la valeur lue est multipliée par l'enveloppe de
  l'opérateur puis par `opN.level`.
- **Deux usages du même signal.** Ce signal part d'un côté vers les
  cases de la matrice, de l'autre vers la sortie. L'enveloppe et le
  niveau d'un opérateur comptent donc dans les deux cas : sur un
  opérateur entendu ils règlent son volume, sur un opérateur qui en
  module un autre ils règlent la force de la modulation, donc la
  brillance. C'est la base du son FM : une enveloppe courte sur le
  modulateur donne une attaque brillante qui s'éteint en son pur.
- **Sortie** : le niveau de sortie de la matrice (`out`) dit si on
  entend l'opérateur. Dans `STACK`, seul `OP 1` sort ; les trois autres
  ne servent qu'à le moduler.

### 3. La matrice

La matrice est un tableau à 4 lignes et 4 colonnes : la ligne est
l'opérateur qui agit (la source), la colonne celui qui subit (la
cible). Une case vide ne fait rien. Voici `STACK`, avec ses profondeurs
d'usine :

```
                 cible
              OP 1   OP 2   OP 3   OP 4
  source OP 1   .      .      .      .
         OP 2  0,5     .      .      .       2 > 1
         OP 3   .     0,5     .      .       3 > 2
         OP 4   .      .     0,5     .       4 > 3

  sortie        1      0      0      0       on n'entend que OP 1
```

La diagonale (1 > 1, 2 > 2...) est la réinjection d'un opérateur sur
lui-même. `STACK FB` ajoute 4 > 4 à 0,4.

**Ce que fait une case de phase.** À chaque échantillon, la phase de la
cible est décalée de : profondeur x 2 cycles x signal de la source. Le
signal de la source va de -1 à 1 ; à la profondeur d'usine 0,5, la
lecture de `OP 1` est donc poussée jusqu'à 0,5 x 2 = 1 cycle en avant
et en arrière, à la cadence de `OP 2`. La forme lue est tordue, et de
nouveaux partiels apparaissent, placés à :

  fréquence de la cible, plus ou moins 1, 2, 3... fois la fréquence de
  la source

| Cible | Source | Partiels | Ce qu'on entend |
|---|---|---|---|
| 440 Hz (ratio 1) | 440 Hz (ratio 1) | 440, 880, 1 320... | tous les harmoniques : vers la scie |
| 440 Hz (ratio 1) | 880 Hz (ratio 2) | 440, 1 320, 2 200... | harmoniques impairs : vers le carré |
| 440 Hz (ratio 1) | 1 540 Hz (ratio 3,5) | 440, 1 100, 1 980, 2 640... | partiels sans rapport simple : cloche |

Plus la profondeur monte, plus les partiels lointains prennent de
niveau. La force réelle est profondeur x enveloppe x niveau de la
source : une case à 0,5 lue par une source dont l'enveloppe est
retombée à 0,2 agit comme une case à 0,1.

**Les deux autres types** (table complète en partie 2) :

- `ring` : la cible est multipliée par la source. Deux sinus à 440 et
  660 Hz donnent 660 - 440 = 220 Hz et 660 + 440 = 1 100 Hz, et les
  deux notes de départ disparaissent. La profondeur dose le mélange
  entre le son direct et ce produit.
- `sync` : chaque fois que la source finit un cycle, la cible est
  renvoyée au début du sien. La cible prend la hauteur de la source, et
  sa propre hauteur ne règle plus que le timbre.

**Tout est calculé en même temps, avec un échantillon de retard.** À
chaque échantillon, une case lit la sortie de sa source à l'échantillon
précédent, soit 1 / 48 000 s = 0,02 ms plus tôt. Conséquences :

- l'ordre des opérateurs ne compte pas : aucun n'est calculé « avant »
  un autre ;
- les boucles sont permises (1 module 2 qui module 1), ce qu'une liste
  fermée d'algorithmes interdit ;
- la réinjection lit la moyenne des deux dernières sorties de
  l'opérateur, sans quoi elle tourne au bruit dès les profondeurs
  moyennes.

**Glisser d'une matrice à l'autre.** Un patch range jusqu'à 8 matrices,
et `matrix.position` se promène entre elles. Entre deux emplacements,
chaque case et chaque niveau de sortie est à mi-chemin en proportion :

| `matrix.position` | Case 2 > 1 | Sortie de `OP 2` |
|---|---|---|
| 1,0 (`PARA`) | 0 | 1 |
| 1,5 | 0,25 | 0,5 |
| 2,0 (`STACK`) | 0,5 | 0 |

Si une même case change de type entre deux emplacements (phase d'un
côté, anneau de l'autre), sa profondeur descend à zéro à mi-course,
change de type, puis remonte : on ne passe jamais d'un type à l'autre à
pleine profondeur. Dans un bloc, la matrice glisse en ligne droite de
la position du bloc précédent à la nouvelle, sans marche.

### 4. La modulation

Moduler, c'est laisser une source bouger un réglage pendant la note. Le
patch écrit la valeur de repos ; les routes y ajoutent leur part.

```
  valeur entendue = valeur du patch + profondeur x source x plage du réglage
```

Exemple : `op1.pan` va de -1 à 1, soit une plage de 2. Une route de
`lfo1` vers `op1.pan` à 0,25 déplace le panoramique de
0,25 x 1 x 2 = 0,5 quand le LFO est à 1, et de -0,5 quand il est à -1.
Plusieurs routes vers le même réglage s'additionnent ; le total est
borné à la plage du réglage.

Les réglages en Hz (les cutoffs) comptent en octaves, parce que
l'oreille entend des rapports : la plage 20 à 20 000 Hz fait 10 octaves
(rapport 1 000), une profondeur de 0,1 vaut une octave. Un cutoff à
180 Hz avec une route de `velocity` à 0,1 et une note jouée à fond
passe à 180 x 2 = 360 Hz.

**Ce qui se passe à chaque bloc, pour chaque voix** (un bloc = 64
échantillons = 1,33 ms) :

1. Les sources de la voix avancent de 64 échantillons : ses 3 enveloppes
   libres, ses 4 LFO. Vélocité, pression, note, molettes et macros sont
   relues.
2. Les valeurs du patch sont recopiées, puis les routes appliquées, en
   deux tours : d'abord les routes qui règlent la profondeur d'une autre
   route, ensuite toutes les autres. D'où la limite à un seul niveau de
   « route sur une route ».
3. Deux liaisons sont câblées sans route : l'enveloppe 1 et le suivi de
   clavier vers les cutoffs (`filterN.env`, `filterN.key`).
4. Les valeurs obtenues deviennent les cibles du bloc : pas de phase de
   chaque opérateur, copie de table à lire, niveaux, panoramiques,
   matrice à la position modulée, réglages des filtres.
5. Pendant les 64 échantillons, niveaux, panoramiques, parts de filtre,
   gain et matrice glissent en ligne droite de leur ancienne valeur vers
   la cible. C'est ce qui évite les marches et les clics.

**Deux vitesses de calcul.** Une valeur par bloc, soit 750 valeurs par
seconde, suffit pour un mouvement lent mais ferait un escalier audible
sous un LFO à 300 Hz. Pour un LFO au-dessus de 20 Hz routé vers la
hauteur, un niveau ou une position de table, le moteur garde donc la
trace du LFO échantillon par échantillon et applique la route à chaque
échantillon (partie 2, « LFO en bande audio »).

**Par voix, pas par patch.** Chaque note calcule sa propre modulation :
ses enveloppes partent à son attaque, sa vélocité et sa pression sont
les siennes, ses LFO ont leur propre phase. Dans un accord, un filtre
ouvert par la vélocité s'ouvre donc différemment pour chaque note.
Seules les molettes, les macros et le tempo sont communs.

### 5. De 4 opérateurs à 16 voix

Les 4 opérateurs, la matrice, les filtres et la modulation décrits plus
haut forment **une voix** : de quoi jouer une note. Pour jouer un
accord, le moteur tient 16 voix, toutes construites pareil, qui lisent
le même patch.

```
  patch (un seul, lu par toutes les voix)
     |
     +--> voix 1  : 4 opérateurs, matrice, 3 enveloppes, 4 LFO --+
     +--> voix 2  : idem ----------------------------------------+  groupe 1 --> 2 filtres
     +--> voix 3  : idem ----------------------------------------+               stéréo, ampli --+
     +--> voix 4  : idem ----------------------------------------+                               |
     +--> voix 5 à 8 ............................................. groupe 2 --> idem ------------+
     +--> voix 9 à 12 ............................................ groupe 3 --> idem ------------+--> somme
     +--> voix 13 à 16 ........................................... groupe 4 --> idem ------------+     |
                                                                                                       v
                                               retour à 48 kHz (si x2 ou x4) --> x 0,25 --> gauche, droite
```

**Ce qu'une voix possède en propre** : les phases et les enveloppes de
ses 4 opérateurs, ses 3 enveloppes libres, ses 4 LFO, son enveloppe
d'ampli, sa note, sa vélocité, sa pression, sa matrice entendue (la
position se module par note) et l'état de ses filtres. **Ce qui est
commun** : le patch, les tables, les molettes, les macros, le tempo.

À 16 voix tenues, le moteur calcule donc :

| Quoi | Compte |
|---|---|
| opérateurs | 16 voix x 4 = 64 |
| lectures de table par seconde, en x1 | 64 x 48 000 = 3 072 000 |
| enveloppes | 16 x (4 d'opérateur + 3 libres + 1 d'ampli) = 128 |
| LFO | 16 x 4 = 64 |
| cases de matrice au plus | 16 x 16 = 256 |
| routes évaluées par bloc au plus | 16 x 32 = 512 |
| filtres mono | 16 x 2 filtres x 2 côtés = 64 |

En x2, tout ce qui se calcule par échantillon double (6 144 000
lectures par seconde) ; le bloc reste de 1,33 ms.

**Qui joue quelle note.**

1. Une note arrive : elle prend une voix libre.
2. S'il n'y en a pas : la voix relâchée la plus ancienne cède (sa queue
   de son est coupée).
3. Si les 16 sont encore tenues : la plus ancienne tenue cède.
4. Une voix redevient libre quand son enveloppe d'ampli est retombée à
   zéro. Une voix libre n'est pas calculée du tout : un accord de
   3 notes coûte 3 voix, pas 16.

**Pourquoi les filtres vont par groupes de 4.** Les opérateurs sont
calculés voix par voix, échantillon par échantillon. Les filtres, eux,
sont calculés par paquets : le processeur sait faire la même opération
sur 4 nombres à la fois, et la bibliothèque `sst-filters` s'en sert.
Les 16 voix sont rangées en 4 groupes de 4 ; dans un groupe, un seul
calcul filtre le côté gauche des 4 voix, un autre leur côté droit.

- Par groupe : 2 filtres x 2 côtés = 4 calculs, au lieu de
  4 voix x 2 filtres x 2 côtés = 16.
- Pour les 16 voix : 4 groupes x 4 = 16 calculs au lieu de 64. Un
  groupe sans voix qui sonne n'est pas calculé.
- Chaque voix garde pourtant son propre cutoff, sa résonance et son
  état : dans le paquet de 4, chaque place a ses réglages.
- Le type de filtre et le choix série / parallèle sont ceux du patch,
  donc les mêmes pour toutes les voix.

**Après les filtres.** Chaque voix est multipliée par son ampli
(enveloppe x vélocité x `amp.level`), puis les 16 sont additionnées
dans une paire stéréo. En x2 ou x4, un filtre passe-bas ramène le
signal à 48 kHz. Le tout est multiplié par 0,25 (voir « La sortie
audio »).

**Trois mots à ne pas confondre.**

| Mot | Sens ici |
|---|---|
| voix | une note qui sonne ; 16 au plus |
| voie | dans le code des filtres, une des 4 places d'un groupe (« calcul à 4 voies ») |
| partie | un instrument complet avec son patch ; une seule aujourd'hui, deux prévues, qui se partageront les 16 voix (SPEC.md, « Deux voies ») |

Il n'y a ni unisson ni empilement de voix pour l'instant : une note =
une voix.

## 2. Ce qu'est un son

Une voix compte 4 opérateurs, `OP 1` à `OP 4`. Un opérateur lit une table
d'onde à une hauteur donnée et suit sa propre enveloppe de niveau. La
matrice dit qui module qui, et quels opérateurs s'entendent.

16 voix au plus sonnent en même temps. Quand elles sont toutes prises, une
nouvelle note prend la voix relâchée la plus ancienne, sinon la plus
ancienne encore tenue.

### Tables d'onde

| Nom | Forme |
|---|---|
| `sine` | sinus |
| `triangle` | triangle |
| `saw` | dent de scie |
| `square` | carré |
| `sinesaw` | moitié sinus, moitié scie |
| `skewsine` | sinus asymétrique |

Ces six tables n'ont qu'un cycle : `opN.position` n'y change rien.

**Tables à balayer (slice 5.A).** Une table peut contenir plusieurs
cycles, jusqu'à 256. `opN.position` choisit alors où lire, de 0 (premier
cycle) à 1 (dernier) ; entre deux cycles, le son est un fondu des deux
(voir « Entre deux cycles » plus bas).
La position est une destination de modulation comme une autre : une
enveloppe ou un LFO dessus fait bouger le timbre pendant la note.

Quatre tables d'usine de 64 cycles, chaque cycle ramené à une crête
de 1 :

| Nom | De la position 0 à la position 1 | Patch d'écoute |
|---|---|---|
| `harmo` | du sinus vers la scie : les harmoniques entrent un à un, de 1 à 64. Ressemble à un filtre qui s'ouvre | `balayage` (ouvert par l'enveloppe 1) |
| `pwm` | impulsion dont la largeur va de 50 % (carré) à 3 % (son mince et nasal) | `largeur` (deux opérateurs, deux LFO) |
| `fold` | sinus replié de plus en plus fort : le timbre se charge d'harmoniques qui vont et viennent | `repli` (frappé par l'enveloppe 1, plus fort avec la vélocité) |
| `formant` | une bosse d'harmoniques qui monte dans le spectre, de l'harmonique 1 à l'harmonique 40 | `formant` (promené par un LFO) |

```bash
~/.cache/miss-tables/build/miss-tables-render patches/balayage.json ~/Desktop/balayage.wav --os 2
```

**Liste de formes (slice 5.C).** Un opérateur peut lire, au lieu d'une
table, une liste de 1 à 8 formes choisies une à une, à la manière de la
Wavelist de l'Hydrasynth. Chaque emplacement cite une table et un de ses
cycles ; `opN.position` parcourt la liste de la première forme (0) à la
dernière (1).

```json
"wavelists": {
  "op1": [
    { "table": "sine" },
    { "table": "fold", "cycle": 40 },
    null,
    { "table": "saw" }
  ]
}
```

- **`cycle`** : le numéro du cycle dans la table, à partir de 1 ; sans
  lui, le premier. Une table d'un seul cycle (`saw`, `square`...) n'a
  que le cycle 1.
- **`null`** laisse un emplacement vide : il est sauté, les formes
  suivantes remontent. Ici la liste a 3 formes, aux positions 0, 0,5
  et 1.
- **Avec 8 formes**, chacune est à 1 / 7 = 0,143 de la suivante.
- **Une liste l'emporte sur `opN.table`** ; un opérateur sans liste lit
  sa table comme avant.
- **Toutes les sources se mêlent** : tables d'usine et fichiers de
  `tables/` dans la même liste.
- **C'est ici que `opN.morph` compte le plus** : deux formes voisines
  d'une liste sont très différentes, là où deux cycles voisins d'une
  table de 64 se ressemblent.
- **Limite** : la liste est lue au chargement du patch, elle ne se
  change pas en jeu.

Patch d'écoute : `formes` (8 formes sur `OP 1`, parcourues en aller et
retour par un LFO). Rendus `5C-formes-SPEC.wav` et `5C-formes-MIX.wav`.
Quoi écouter : chaque forme se reconnaît-elle au passage ; entre deux
formes, le son se creuse-t-il en `MIX` et pas en `SPEC` ; le niveau
saute-t-il d'une forme à l'autre.

**Tes propres tables.** Un fichier WAV posé dans `miss-tables/tables/`
devient une table, citée par le nom du fichier sans `.wav` :
`tables/basse01.wav` se lit par `"op1.table": "basse01"`.

- **Format** : des cycles de 2 048 échantillons mis bout à bout, de 1
  à 256 cycles. C'est le format des tables de Serum et de Vital : une
  table exportée de l'un ou de l'autre se lit telle quelle. PCM 16, 24
  ou 32 bits, ou flottant 32 bits ; d'un fichier stéréo, seul le canal
  gauche est lu.
- **Refusé, avec le motif** : une longueur qui n'est pas un multiple de
  2 048 échantillons (cycles d'une autre taille), plus de 256 cycles,
  un fichier qui n'est pas un WAV. Le patch n'est alors pas chargé.
- **Tables d'autrui** (banques Serum, packs) : les poser dans
  `tables/tiers/`, que git ignore. Le synthé y cherche après `tables/`.
- **Où est `tables/`** : à côté du dossier du patch. Un patch de
  `patches/` lit `miss-tables/tables/`.
- **Niveau** : le fichier est lu tel quel, sans mise à niveau.
- **Limites** : une table lue reste en mémoire jusqu'à la fermeture du
  programme. Un fichier modifié n'est donc relu qu'au lancement suivant
  (`Reload` ne suffit pas). 256 tables au plus par lancement. Une table
  de 256 cycles occupe 23 Mo (256 cycles x 11 copies par octave x
  2 049 valeurs x 4 octets).

**Entre deux cycles : `opN.morph` (slice 5.B).** Deux façons de passer
d'un cycle au suivant, au choix par opérateur :

| Valeur | Ce qui se passe | À savoir |
|---|---|---|
| `SPEC` (par défaut) | morphing spectral : chaque harmonique glisse de son niveau de départ à son niveau d'arrivée, et sa phase tourne par le plus court chemin | le niveau ne se creuse jamais en chemin ; la position est relue une fois par bloc (750 fois par seconde) |
| `MIX` | mélange simple des deux formes, comme Serum et l'Hydrasynth | deux harmoniques de phases opposées s'annulent à mi-chemin : le son peut se creuser entre deux cycles ; la position suit un LFO en bande audio à l'échantillon |

Exemple : dans `largeur`, ajouter `"op1.morph": "MIX", "op2.morph": "MIX"`
aux `params` rend l'ancien fondu, pour comparer.

- **Sur `harmo` et `formant`, les deux valeurs donnent le même son** :
  leurs harmoniques gardent la même phase d'un cycle à l'autre. L'écart
  s'entend sur `pwm`, `fold` et sur les tables de fichier.
- **Sur une table d'un seul cycle**, le réglage ne fait rien.
- **Coût** : nul tant que la position ne bouge pas. Promenée par un LFO
  ou une enveloppe, chaque opérateur recalcule son cycle à chaque bloc :
  16 voix x 4 opérateurs balayés prennent 12 % du temps d'un bloc en
  `--os 2` sur le Mac (contre 4 % en `MIX`).
- **LFO très rapide sur la position** (au-dessus de 20 Hz) : préférer
  `MIX`, qui le suit à l'échantillon.

Quoi écouter, `SPEC` contre `MIX` (rendus `5B-largeur-SPEC.wav` et
`5B-largeur-MIX.wav`, de même pour `repli`) : le timbre entre deux
cycles est-il plus plein en `SPEC` ; entend-on un zézaiement ou un
grain pendant le balayage en `SPEC` ; lequel préfères-tu.

Quoi écouter sur les 4 patchs : le balayage est-il lisse ou entend-on
des marches d'un cycle au suivant ; le niveau reste-t-il stable le long
de la table ; les positions hautes de `pwm` et de `fold` grésillent-elles
dans l'aigu en `--os 1` par rapport à `--os 2`.

### Traitements d'opérateur (slices 6.A et 6.C)

Chaque opérateur a deux emplacements de traitement, `proc1` puis
`proc2`, qui retravaillent sa forme d'onde avant qu'elle ne sorte ou ne
module un autre opérateur. Exemple : une scie dont les formants montent
d'une demi-octave.

```json
"params": { "op1.table": "saw", "op1.proc1.type": "FORMANT", "op1.proc1.amount": 0.5 }
```

| Type | Ce qu'on entend | `amount` | Patch d'écoute |
|---|---|---|---|
| `STRETCH` | le spectre s'étire (son plus creux et métallique, harmoniques écartés) ou se resserre (son plus dense dans le bas) ; la note ne bouge pas | de -1 (resserré) à 1 (étiré) | `etirement` |
| `SMEAR` | les phases des harmoniques tournent, de plus en plus vers l'aigu : même timbre à l'arrêt, mouvement de balayage quand `amount` bouge | de -1 à 1 | `brouillage` |
| `FORMANT` | la couleur du son monte ou descend comme une voyelle qui change, sans changer la note | de -1 (une octave plus bas) à 1 (une octave plus haut) | `decalage` |
| `FOLD` | l'onde est amplifiée puis repliée sur elle-même : des harmoniques apparaissent et se déplacent quand `amount` bouge | positif : repli en triangle, mordant ; négatif : repli en sinus, plus rond | `pli` |
| `PD` | la phase est tordue autour d'une cassure : un sinus penche vers la scie, toute table se déforme | de -1 à 1, sens de la pente | `cassure` |
| `RESO` | la table est relue plusieurs fois par cycle sous une fenêtre : son de filtre résonant sans filtre, dont la hauteur suit `amount` | jusqu'à 16 relectures ; positif : fenêtre en dent de scie, négatif : en triangle | `resonance` |
| `DRIVE` | saturation de l'opérateur seul : épaissit un son, durcit un modulateur | positif : douce (tanh) ; négatif : écrêtage dur | `grain` |

Les trois premiers travaillent sur le spectre du cycle ; les quatre
derniers se calculent à chaque échantillon. Dans un opérateur, les
spectraux passent d'abord, puis `PD` et `RESO`, puis `FOLD` et `DRIVE` :
l'ordre `proc1` / `proc2` ne compte qu'entre deux traitements de la même
sorte. `FOLD` et `DRIVE` agissent avant l'enveloppe et le niveau de
l'opérateur, leur dose ne dépend donc que d'`amount`. Ces quatre types
créent des aigus : préférer `--os 2`.
| `OFF` | rien | | |

- **`amount` à 0 ne fait rien**, quel que soit le type.
- **`amount` se module** comme un autre réglage : c'est le geste
  principal (enveloppe, LFO, pression, macro).
- **Les trois agissent aussi sur une table d'un seul cycle** (`saw`,
  `square`...), et après le fondu entre deux cycles sur une table à
  balayer ou une liste de formes.
- **Le son reste une note** : `STRETCH` déplace les niveaux d'un
  harmonique vers un autre, il ne désaccorde pas les partiels.
- **`SMEAR` seul et immobile s'entend peu** sur un opérateur écouté
  directement. Il compte davantage sur un opérateur qui en module un
  autre, ou devant un filtre poussé (`drive`).
- **Niveau** : `STRETCH` et `FORMANT` gardent l'énergie du son, pour
  qu'un spectre déplacé ne sonne pas plus fort. La crête, elle, peut
  monter ou descendre : `FORMANT` vers le haut vide le grave. Comme un
  son plus aigu paraît plus fort à énergie égale, `FORMANT` baisse en
  plus le niveau quand `amount` est positif, de 3 dB à 1.
- **Coût** : nul tant qu'`amount` ne bouge pas. Modulé, l'opérateur
  recalcule son cycle à chaque bloc : 16 voix x 4 opérateurs avec deux
  traitements modulés prennent 16 % d'un bloc en `--os 2` sur le Mac,
  34 % en `--os 4`.

Quoi écouter des quatre types par échantillon (rendus `6C-*.wav`) : le
repli de `pli` chante-t-il ou grésille-t-il ; la cassure de `cassure`
va-t-elle assez loin ; la résonance de `resonance` rappelle-t-elle un
filtre ; `grain` épaissit-il sans durcir.

Quoi écouter (rendus `6A-*.wav`) : le mouvement est-il lisse ou
granuleux ; la note reste-t-elle juste pendant `STRETCH` ; le niveau
chute-t-il trop aux extrêmes de `FORMANT` ; `SMEAR` s'entend-il assez
pour mériter sa place.

### Source Plaits (slices 6.E et 6.G)

À côté de ses 4 opérateurs, chaque voix peut jouer un modèle du module
Plaits de Mutable Instruments. Il entre dans le filtre 1 avec les
opérateurs. Exemple, patch `grosse-caisse` : opérateurs muets, modèle
`KICK`.

```json
"params": { "source.model": "KICK", "source.harmonics": 0.4 },
"matrices": [ { "out": [0.0, 0.0, 0.0, 0.0] } ]
```

| `source.model` | Ce que c'est | Patch |
|---|---|---|
| `KICK`, `SNARE`, `HAT` | grosse caisse, caisse claire, charleston analogiques modélisés ; frappés à chaque note | `grosse-caisse`, `caisse-claire`, `charley` |
| `GRAIN` | grains de formants accordés | `grains` |
| `SWARM` | essaim de 8 scies désaccordées, en nuage de grains | `essaim` |
| `SPEECH` | voyelles et mots de synthèse | `parole` |
| `NOISE` | bruit filtré accordé sur la note | `souffle` |
| `PARTICLE` | poussière d'impulsions filtrées | `poussiere` |
| `CHORD` | accord, orgue ou tables d'onde ; `source.harmonics` choisit l'accord | `accord` |
| `ADDITIVE` | harmoniques dosés par bosses ; en `source.aux`, les tirettes d'un orgue | `orgue` |
| `STRING` | corde pincée à chaque note | `pincee` |
| `MODAL` | lame ou cloche frappée à chaque note | `lame` |
| `FM6 A`, `FM6 B`, `FM6 C` | FM à 6 opérateurs, 3 banques de 32 patchs DX7 ; `source.harmonics` choisit le patch | `fm6` |
| `CHIPTUNE` | accord d'ondes carrées de console, basse en triangle en `source.aux` | `puce` |
| `STRING MACHINE` | accord d'ensemble de cordes avec chorus | `nappe` |

- **`source.harmonics`, `source.timbre`, `source.morph`** sont les trois
  boutons de Plaits ; leur sens change avec le modèle (pour `KICK` :
  attaque, brillance, durée). Le manuel de Plaits les détaille.
- **`source.aux`** glisse vers la seconde sortie du modèle, une variante
  du même son.
- **`source.pitch`** décale la source par rapport à la note.
- **Une percussion passe par l'ampli de la voix** : garder
  `amp.sustain` à 1 et tenir la note, ou allonger `amp.release`. Même
  chose pour `STRING`, `MODAL` et les patchs percussifs de `FM6`.
- **`CHORD`, `CHIPTUNE` et `STRING MACHINE` jouent un accord par
  note** : une seule touche suffit, la note donne la fondamentale.
- **La source ne fait pas de FM** avec les opérateurs : elle est
  calculée à part, par bloc.
- **Coût** : de 0,5 à 2,5 % d'un bloc de plus pour 16 voix en `--os 2`
  sur le Mac. `OFF` ne coûte rien.

Quoi écouter (rendus `6E-*.wav`) : chaque modèle sonne-t-il comme
attendu ; les niveaux sont-ils cohérents entre eux et avec les autres
patchs (ils sortent plus bas, crêtes de 0,09 à 0,20) ; `parole` et
`grains` bougent-ils sous leur LFO.

### Résonateur (slice 6.D)

Après ses filtres, chaque voix peut passer dans un résonateur : celui
du module Rings de Mutable Instruments, 64 passe-bandes accordés sur la
note. Il transforme ce qu'on lui envoie en corde, barre ou plaque.
Exemple, patch `corde` : une impulsion de scie de 30 ms, résonateur
seul.

```json
"params": { "resonator.type": "MODAL", "resonator.damping": 0.6, "resonator.mix": 1.0 }
```

| Réglage | Ce qu'on entend |
|---|---|
| `resonator.structure` | 0,25 : corde (partiels harmoniques). Plus haut : barre, plaque, cloche (partiels écartés). Plus bas : partiels resserrés |
| `resonator.brightness` | plus ou moins de partiels aigus |
| `resonator.damping` | durée de la résonance, de la percussion sèche à la corde qui tient |
| `resonator.position` | point où l'on frappe : creuse certains partiels, comme pincer une corde près du chevalet ou au milieu |
| `resonator.pitch` | désaccorde le résonateur par rapport à la note, en demi-tons |
| `resonator.mix` | du son direct (0) au son résonné seul (1) |

- **Ce qu'on lui envoie compte** : une impulsion courte et riche (scie,
  bruit de FM, enveloppe d'ampli de 20 à 50 ms) donne un son frappé ou
  pincé ; un son tenu le fait chanter en continu, et fort.
- **La résonance continue après la note** : la voix est libérée, sa
  queue sonne jusqu'à s'éteindre. Changer de patch la coupe.
- **Sortie stéréo** : partiels impairs à gauche, pairs à droite.
- **Coût** : 16 voix résonnées prennent 11 % d'un bloc en `--os 2` sur
  le Mac, 22 % en `--os 4`. `OFF` ne coûte rien.

Quoi écouter (rendus `6D-*.wav`) : `corde` sonne-t-elle comme une corde
pincée, juste ; `plaque` a-t-elle le timbre métallique attendu ;
`caisse` (pile FM tenue, résonateur à l'octave, mélange 0,4) gagne-t-elle
un corps ou devient-elle confuse ; le niveau est-il cohérent avec les
autres patchs.

#### `STRING` : corde à retard (slice 6.H.1)

Deuxième type du résonateur : une corde de Rings à la place des 64
passe-bandes. Le son de la voix tourne dans une ligne à retard de la
longueur de la note, amorti à chaque tour. Exemple, patch
`corde-retard` : le patch `corde`, `resonator.type` passé à `STRING`.

| Réglage | Ce qu'on entend en `STRING` |
|---|---|
| `resonator.structure` (`INHARM`) | 0,25 : corde idéale. Au-dessus : partiels de plus en plus écartés (corde raide, piano grave, puis barre), avec du bruit en fin de course. En dessous : chevalet courbe, le grésillement d'un sitar, qui ne sort que si l'excitation est forte (`amp.decay` de 0,09 plutôt que 0,03) |
| `resonator.brightness` | éclat : ouvre le passe-bas de la boucle et celui de l'excitation |
| `resonator.damping` | durée, de 70 ms à 18 s ; au-dessus de 0,95 la corde ne s'éteint plus |
| `resonator.position` | place du micro le long de la corde, entendu à droite ; la corde elle-même est à gauche |

- **Même son en `--os 1`, `2` et `4`** : la corde tourne à 48 kHz quel
  que soit le suréchantillonnage, sa durée et son timbre n'en dépendent
  pas. Le `MODAL`, lui, s'éteint plus vite quand le suréchantillonnage
  monte.
- **Notes très graves** : sous 23 Hz la corde est trop courte pour la
  note ; elle tourne au ralenti et le son se dégrade.
- **Coût** : 16 cordes prennent 9,5 % d'un bloc en `--os 2` sur le
  Mac, 18 % en `--os 4`, un peu moins que le `MODAL`.
- **Son tenu** : comme en `MODAL`, une note tenue fait monter la corde
  très fort, surtout `damping` haut. Garder une excitation courte, ou
  baisser `resonator.mix`.

Écoute du 2026-12-24 : plus chaud que le `MODAL` plutôt que plus
pincé ; à `brightness` 0,5 l'attaque est un peu sourde, d'où le 0,75
du patch.

### Jeu à une voix, glissement et accent (slice 6.B)

Exemple, patch `slide` : une scie dans `LP Diode24`, `voice.mode` =
`LEGATO`, `voice.glide` = 0.06, `accent.amount` = 0.8.

```bash
~/.cache/miss-tables/build/miss-tables-render patches/slide.json ~/Desktop/slide.wav --os 2 --acid
```

| `voice.mode` | Ce que fait une note |
|---|---|
| `POLY` | prend une des 16 voix |
| `MONO` | la seule voix repart sur chaque note, enveloppes relancées, sans glissement |
| `LEGATO` | note détachée : comme `MONO`. Note liée (jouée avant de relâcher la précédente) : la hauteur glisse en `voice.glide` secondes, les enveloppes continuent |

- **Lier une note** : la jouer pendant que la précédente est encore
  tenue. Depuis un séquenceur, c'est une note plus longue que son pas.
- **Relâcher la note entendue** rend la main à la précédente encore
  tenue.
- **Accent** : une note dont la vélocité atteint `accent.threshold`
  (100 sur 127 par défaut) est accentuée. `accent.amount` règle les
  trois effets ensemble ; à 1 : 2 dB de plus, les filtres ouverts de
  2 octaves de plus par l'enveloppe 1, et la chute de cette enveloppe
  ramenée au quart. À 0, pas d'accent.
- **Une note liée n'accentue pas** : elle garde la vélocité et l'accent
  de la note qui a ouvert la phrase.
- **L'accent demande un filtre** pour son effet de timbre ; sans filtre
  il ne reste que le niveau.

Quoi écouter (rendus `6B-*.wav` : `slide`, `slide-sans-accent`,
`slide-sans-glide`, `slide-nu`) : le glissement est-il assez rapide à
0,06 s ; l'accent claque-t-il sans écraser les autres notes ; la chute
raccourcie donne-t-elle le « wow » attendu.

### La matrice

Une matrice a 16 cases, une par couple « opérateur source vers opérateur
cible », et 4 niveaux de sortie. Une case a une profondeur de 0 à 1 :
à 0 elle ne fait rien, à 1 la source déplace la phase de la cible de
2 cycles au plus. La case d'un opérateur vers lui-même est sa
réinjection.

Une case a aussi un type (slice 2). Exemples avec la case 2 > 1 :

| Type | Ce que fait la profondeur | Sur la diagonale |
|---|---|---|
| `phase` | `OP 2` déplace la phase de `OP 1` : timbre FM, de plus en plus brillant | réinjection |
| `ring` | fondu du son direct de `OP 1` vers `OP 1 x OP 2`. À 0,5 : moitié direct, moitié anneau. À 1 : anneau pur, la note de `OP 1` disparaît au profit de la somme et de la différence des deux hauteurs | `OP 1 x OP 1` : l'octave au-dessus |
| `sync` | à chaque cycle de `OP 2`, la phase de `OP 1` est ramenée vers zéro. À 1 : hard sync, `OP 1` prend la hauteur de `OP 2` et son propre `ratio` ne règle plus que le timbre. Entre les deux : la hauteur de `OP 1` s'accroche de plus en plus à celle de `OP 2` | sans effet |

Le sync replie dans l'aigu en x1 : l'écouter en x2 ou x4.

Préréglages (« 2 > 1 » se lit « OP 2 module OP 1 ») :

| Nom | Cases actives | Opérateurs entendus |
|---|---|---|
| `PARA` | aucune | 1, 2, 3, 4 |
| `STACK` | 4 > 3, 3 > 2, 2 > 1 | 1 |
| `STACK FB` | comme `STACK`, plus 4 > 4 | 1 |
| `2 X 2` | 2 > 1, 4 > 3 | 1, 3 |
| `3 > 1` | 2 > 1, 3 > 1, 4 > 1 | 1 |
| `2 > 1 + 1` | 2 > 1, 3 > 1 | 1, 4 |
| `RING` | 2 > 1, 4 > 3 en anneau, à fond | 1, 3 |
| `HYDRA` | 4 > 1 en phase, 1 > 2 en sync à fond, 2 > 3 en anneau à 0,5 | 1, 2, 3 |

`HYDRA` reprend le schéma de l'Hydrasynth : trois oscillateurs entendus,
`OP 4` en modulateur FM du premier, le deuxième synchronisé sur le
premier, le troisième passé à moitié en anneau avec le deuxième. Le sync
ne s'entend que si `op2.ratio` diffère de `op1.ratio`.

### La liste de matrices et la position

Un patch porte jusqu'à 8 matrices. Le paramètre `matrix.position` choisit
ce qu'on entend : 1.0 est la première matrice utilisée, 2.0 la deuxième,
1.5 le milieu entre les deux (profondeurs et niveaux de sortie à
mi-chemin). Un emplacement vide est sauté.

Exemple, patch `glide` : emplacement 1 `PARA`, emplacement 2 `STACK`,
emplacement 3 vide, emplacement 4 `STACK FB` avec une réinjection plus
forte. La position va donc de 1.0 à 3.0. Avec `--sweep`, le rendu passe
de quatre opérateurs en parallèle à un timbre FM de plus en plus dur.

Autre exemple, patch `sync` : emplacement 1 `OP 1` seul (une scie à
2,7 fois la note), emplacement 2 le même avec la case 2 > 1 en sync à
fond. Avec `--sweep`, la scie part de sa propre hauteur et se cale peu à
peu sur la note jouée.

### Quoi écouter

Pour juger un rendu ou l'app, cinq questions, de la plus grave à la plus
fine :

1. **Clics.** Un « toc » au début ou à la fin d'une note, ou pendant un
   glissement de position : défaut à signaler, avec le patch et la note.
2. **Repliement.** Dans l'aigu, des sons parasites qui descendent quand
   la note monte, ou un grésillement métallique sans rapport avec la
   note. Comparer le même patch en x1 et en x2 : si x2 nettoie, c'est du
   repliement, et il faudra jouer en x2.
3. **Niveau.** Un patch nettement plus fort ou plus faible que les
   autres, un accord de 4 notes qui sature : les marges d'usine sont à
   revoir.
4. **Glissement.** Avec `--sweep` (patchs `glide` et `sync`), le timbre
   doit changer sans marche ni trou de volume.
5. **Plage utile.** La profondeur d'usine (0,5) sonne-t-elle trop sage ou
   trop dure ? Monter une case à 1 dans le patch : si c'est du bruit, la
   plage est trop large ; si ça reste timide, trop étroite.

Depuis la slice 4, le goût se juge aussi : filtres et modulation sont
là. Pour les filtres, une sixième question : la résonance et le drive
sont-ils utilisables sur toute leur course, ou seulement sur un bout ?

### Modulation (slices 3.A, 3.B et 3.C)

Une route relie une source à un paramètre. Un patch en porte 32 au plus.

Exemple, patch `breathe` : la position de matrice est posée à 1,5, à
mi-chemin entre `PARA` et `STACK`, et un LFO lent la fait aller et
venir.

```json
"params": { "matrix.position": 1.5, "lfo1.speed": 16, "lfo1.mult": "BPM4" },
"routes": [ { "source": "lfo1", "dest": "matrix.position", "depth": 0.07 } ]
```

**La profondeur se compte en fraction de la plage du paramètre.**
`matrix.position` va de 1 à 8, soit une plage de 7 : une profondeur de
0,07 déplace la position de 0,07 x 7 = 0,5 quand la source vaut 1. Le
LFO va de -1 à 1 : la position oscille donc entre 1,0 et 2,0. Autre
repère : `voice.pitch` a une plage de 48 demi-tons, une profondeur de
0,25 donne 12 demi-tons.

| Source | Valeur | Remarque |
|---|---|---|
| `env1`, `env2`, `env3` | 0 à 1 | enveloppes libres, réglées par `envN.attack`, `.decay`, `.sustain`, `.release` (niveau tenu à 0 par défaut : une simple chute) |
| `lfo1` à `lfo4` | -1 à 1 | voir « Régler un LFO » ci-dessous |
| `op1.env` à `op4.env`, `amp.env` | 0 à 1 | les enveloppes déjà là |
| `velocity` | 0 à 1 | force de la note |
| `pressure` | 0 à 1 | pression sur la note tenue |
| `key` | -1 à 1 | suivi de clavier : 0 au do central (note 60), 1 quatre octaves plus haut |
| `wheel` | 0 à 1 | molette de modulation (CC 1) |
| `bend` | -1 à 1 | molette de hauteur ; sans route, elle ne fait rien |
| `macro1` à `macro8` | 0 à 1 | valeur écrite dans le patch (`"macro1": 0.5`) ; pas encore de commande MIDI |

- **Chaque note a ses propres enveloppes et LFO.** Dans un accord, les
  LFO ne bougent pas forcément ensemble.
- **Destinations** : tout paramètre continu, donc pas les tables, ni
  les formes et modes. La position de matrice se module par note.
- **Une route sur une route.** La profondeur d'une route s'appelle
  `routeN.depth` (N = son rang dans la liste, à partir de 1) et sa plage
  est de 2. Dans `breathe`, la route 2 est un vibrato de profondeur
  nulle, et la route 3 (`wheel` vers `route2.depth`) l'ouvre avec la
  molette. Un seul niveau : une route réglée par une autre ne peut pas
  en régler une troisième avec sa valeur modulée.
- La modulation est calculée une fois par bloc (1,33 ms) ; niveaux et
  panoramiques glissent entre deux blocs. Exception : un LFO rapide vers
  la hauteur ou un niveau (voir « LFO en bande audio »).

#### Régler un LFO

La vitesse se règle comme sur la DT2 : `lfoN.speed` multiplié par
`lfoN.mult`. **Quand le produit vaut 128, le LFO fait un cycle par
mesure.**

| speed x mult | Un cycle dure |
|---|---|
| 16 x `BPM4` = 64 | 2 mesures |
| 32 x `BPM4` = 128 | 1 mesure |
| 32 x `BPM16` = 512 | 1 temps (une noire) |
| 32 x `BPM64` = 2 048 | 1 double croche |

- **`BPM1` à `BPM2K`** (x1, x2, x4 ... x2 048) suivent le tempo : celui
  de la clock MIDI reçue, sinon 120 BPM. **`FIX1` à `FIX2K`** restent sur
  120 BPM quoi qu'il arrive ; la vitesse vaut alors
  speed x mult / 256 Hz (44 x `FIX32` = 5,5 Hz, un vibrato).
- **`lfoN.speed` négatif** : le LFO tourne à l'envers.
- **`lfoN.shape`** : `sine`, `triangle`, `ramp` (monte), `saw`
  (descend), `square`, `random` (une valeur par cycle).

| `lfoN.mode` | À chaque note |
|---|---|
| `FRE` (défaut) | rien : le LFO de la voix continue d'où il était |
| `TRG` | le LFO repart de sa phase de départ |
| `HLD` | la valeur du LFO est prise et tenue jusqu'à la note suivante : un timbre différent par note |
| `ONE` | repart, fait un cycle, s'arrête : une enveloppe de la forme qu'on veut |
| `HLF` | repart, fait un demi-cycle, s'arrête |

- **`lfoN.phase`** (0 à 1) : phase de départ des modes `TRG`, `ONE` et
  `HLF`. 0,25 = un quart de cycle.
- **`lfoN.fade`** (-1 à 1) : négatif, le LFO arrive peu à peu après la
  note (vibrato retardé) ; positif, il s'éteint. La durée vaut
  fade x fade x 10 s : -0,3 donne 0,9 s, 1 donne 10 s.

Patch `gate` : un carré calé à la double croche hache le niveau, en
place sur le tempo. Patch `rampe` : une rampe en `ONE` d'un temps fait
glisser le timbre de la FM vers l'orgue à chaque note, et un vibrato
arrive en 0,9 s sur les notes tenues.

#### LFO en bande audio (slice 3.C)

Avec les multiplicateurs les plus hauts, un LFO tourne assez vite pour
devenir un son : il ne fait plus bouger le timbre, il le fabrique.

Exemple, patch `cloche` : un sinus à 37 x `FIX2K` / 256 = 296 Hz module
le niveau de OP 1. La note perd son caractère de sinus et prend deux
partiels de plus, à la note plus et moins 296 Hz ; comme 296 Hz ne suit
pas la note, l'accord de ces partiels change d'une note à l'autre.

```json
"params": { "op1.level": 0.5, "lfo1.mode": "TRG", "lfo1.speed": 37, "lfo1.mult": "FIX2K" },
"routes": [ { "source": "lfo1", "dest": "op1.level", "depth": 0.5 } ]
```

| Vitesse | Repère |
|---|---|
| `FIX2K` | speed x 8 Hz : de 8 à 504 Hz |
| `FIX1K` | speed x 4 Hz |
| `BPM2K` à 160 BPM | speed x 10,7 Hz : la vitesse suit le tempo |

- **Destinations suivies à l'échantillon** : `voice.pitch`, `opN.ratio`,
  `opN.detune`, `opN.level`, `amp.level`, `opN.position`. Les autres
  (position de matrice, panoramique) restent calculées par bloc et
  sonnent en escalier sous un LFO rapide.
- **À partir de 20 Hz.** Plus lent, le LFO garde le calcul par bloc,
  moins cher ; rien à régler, le passage se fait tout seul.
- **Vers la hauteur**, la note monte un peu quand la profondeur
  augmente (2,4 demi-tons de part et d'autre : 440 Hz devient 442 Hz).
  Pour une modulation de fréquence qui tient la note, passer par une
  case de phase de la matrice.
- **`square`, `ramp`, `saw`, `random`** à ces vitesses ont des arêtes
  vives : préférer `--os 2` ou `--os 4`.
- **`opN.position`** s'entend sur une table à plusieurs cycles (`harmo`,
  `pwm`, `fold`, `formant` ou un fichier de `tables/`).
- Le LFO n'est pas accordé sur la note : pas de suivi de clavier de sa
  vitesse.

Patch `grogne` : un LFO à 40 Hz secoue la hauteur d'une octave environ
sur l'attaque, puis une enveloppe referme la route en 0,6 s. Hacher en
plus le niveau à ces vitesses tourne vite au bruit. Patch `montee` : sur une note
tenue, le LFO accélère de 4 à 62 Hz en 1,5 s ; le trémolo devient un
timbre.

À écouter : dans `montee`, entend-on un accroc au moment où le trémolo
cesse d'être un battement (vers 20 Hz, à peu près au tiers de la
montée) ? `cloche` sonne-t-elle propre ou avec un grésillement dans
l'aigu ? Dans `grogne`, l'attaque est-elle un grognement net ou un
bruit ?

Patch `pluck` : une enveloppe courte fait tomber la hauteur d'une octave
sur l'attaque, une autre ferme le modulateur FM, la vélocité règle la
brillance.

À écouter en plus des cinq questions ci-dessus : un LFO sur un niveau
ou la position grésille-t-il (bruit de fond qui suit le LFO) ? La chute
de hauteur de `pluck` est-elle lisse ou en escalier ?

### Filtres (slice 4)

Exemple : `patches/filtre.json` passe deux scies dans un `LP MS20` fermé
à 180 Hz. `filter1.env` à 0.45 laisse l'enveloppe 1 l'ouvrir de
4,5 octaves à chaque note, et la vélocité l'ouvre d'une octave de plus
par une route.

```bash
~/.cache/miss-tables/build/miss-tables-render patches/filtre.json ~/Desktop/filtre.wav --os 2
```

#### Chemin du signal

```
OP 1 à 4 --> niveau, panoramique --+--> FILTRE 1 --+--> ampli --> sortie
                                   +--> FILTRE 2 --+
```

- Les filtres sont en stéréo : le panoramique de chaque opérateur est
  avant eux. L'ampli (`amp.*`) est après.
- **`filter.routing` sur `SER`** (défaut) : tout passe dans le filtre 1,
  puis dans le filtre 2. `opN.filter2` est sans effet.
- **Sur `PAR`** : chaque opérateur se partage entre les deux filtres par
  `opN.filter2` (0 = tout au filtre 1, 1 = tout au filtre 2), et les deux
  sorties s'additionnent. Exemple : `patches/deux-filtres.json`.
- Un filtre sur `OFF` (défaut) laisse passer le signal tel quel : un
  patch qui ne cite aucun filtre sonne comme avant la slice 4.

#### Réglages communs

| Réglage | Effet |
|---|---|
| `filterN.cutoff` | fréquence de coupure, en Hz |
| `filterN.res` | résonance : bosse au cutoff |
| `filterN.drive` | avant le filtre : gain jusqu'à 24 dB puis écrêtage doux. À 0, rien |
| `filterN.env` | l'enveloppe 1 (`env1`) ouvre le cutoff, sans route. 1 = 10 octaves ; négatif = elle le ferme |
| `filterN.key` | le cutoff suit la note, sans route. 1 = un demi-ton par demi-ton, autour du do 4 |
| `filterN.morph` | propre à quelques types, voir plus bas |

Tout le reste passe par les routes (LFO, vélocité, pression, macros).
**Une route vers un cutoff compte en octaves** : profondeur 0.1 = une
octave, soit un dixième des 10 octaves de la plage. Enveloppe 1 et
clavier sont lus une fois par bloc ; une route d'un LFO vers un cutoff
reste calculée par bloc, même en bande audio.

#### Les types

Les deux filtres choisissent dans la même liste.

| Type | Ce que c'est | À savoir |
|---|---|---|
| `LP Ldr24` | ladder 24 dB | le grave baisse quand la résonance monte ; le plus cher à calculer |
| `LP Ldr12` | ladder 12 dB | idem, plus ouvert |
| `LP Fat12`, `LP Fat24` | ladder 12 et 24 dB, grave compensé | cutoff plafonné à 9 kHz en x1, 18 kHz en x2 |
| `LP MS20`, `HP MS20` | passe-bas et passe-haut 12 dB | une saturation légère est dans le filtre, en plus du `drive` |
| `LP 3-Ler` | passe-bas 18 dB | un ladder à 3 pôles, pas le circuit Threeler |
| `BP 3-Ler`, `HP 3-Ler` | passe-bande et passe-haut du Tri-Pole | la résonance déplace la bosse du passe-bande vers l'aigu |
| `LP Stn12`, `BP Stn12`, `HP Stn12` | Steiner 12 dB | résonance écrêtée ; à 1, le filtre chante seul |
| `LP 1 Pole` | passe-bas 6 dB | `res` sans effet |
| `LP 8 Pole` | passe-bas 48 dB | coupe très raide |
| `LP Gate` | passe-bas dont le cutoff ouvre aussi le niveau | 20 Hz = silence, 20 kHz = direct ; avec `env` haut et une enveloppe 1 courte, chaque note est frappée (`patches/porte.json`) |
| `Vowel` | 3 formants | `morph` : voyelle, de A (0) à U (1) par E, I, O. Cutoff au maximum : formants à leur place ; plus bas, ils descendent (2 octaves à 20 Hz). `res` les resserre. Niveau de sortie bas |
| `SVF LBH` | état variable 12 dB | `morph` : 0 passe-bas, 0.5 passe-bande, 1 passe-haut |
| `SVF LNH` | état variable 12 dB | `morph` : 0 passe-bas, 0.5 notch, 1 passe-haut |
| `LP Diode24`, `LP Diode12` | diode ladder (famille acide) | coupe plus bas que le cutoff affiché : le régler plus haut qu'ailleurs |
| `Comb +`, `Comb -` | peigne | cutoff = hauteur du peigne, `res` = réinjection, `morph` : 0 direct et retardé à parts égales, 1 retardé seul. `key` à 1 : il suit la note. Note la plus grave : 23 Hz en x1, 47 Hz en x2, 94 Hz en x4 |
| `S&H` | échantillonneur-bloqueur | cutoff = cadence ; bas, le son s'écrase en marches |
| `LP CWarp`, `BP CWarp` | cutoff warp, saturation dans le filtre | niveau très variable avec la résonance |
| `LP RWarp`, `BP RWarp` | resonance warp | idem |
| `AP` | passe-tout | ne change que la phase : s'entend en parallèle avec l'autre filtre |

Changer `filterN.type` pendant une note remet les filtres à zéro : un
clic est possible.

#### Patchs d'écoute

| Patch | Ce qu'il montre |
|---|---|
| `filtre` | `LP MS20` ouvert par l'enveloppe 1 et la vélocité |
| `deux-filtres` | `LP Fat24` et `SVF LBH` en parallèle, un opérateur chacun |
| `poles` | `LP Ldr12` à gauche, `LP 8 Pole` à droite |
| `steiner` | `LP Stn12`, résonance forte |
| `porte` | `LP Gate` frappé par l'enveloppe 1 |
| `voyelles` | `Vowel`, voyelle promenée par un LFO |
| `acide` | `LP Diode24` |
| `peigne` | `Comb +` qui suit la note |

Écoutés et jugés bons : `filtre` et `deux-filtres`. Les six autres n'ont
pas encore été écoutés. Sans patch d'écoute : les 3-Ler, `LP Ldr24`,
`HP MS20`, `SVF LNH`, `LP 1 Pole`, les warps, `S&H`, `AP`.

## 3. Écrire un patch

Un patch est un fichier JSON dans `patches/`. Tout ce qui n'est pas écrit
garde sa valeur par défaut.

```json
{
  "name": "stack",
  "params": {
    "op2.ratio": 2.0, "op2.env.decay": 0.4, "op2.env.sustain": 0.3,
    "op1.table": "saw",
    "amp.release": 0.3
  },
  "matrices": [
    { "preset": "STACK" },
    null,
    { "cells": [ { "from": 2, "to": 1, "depth": 0.3, "type": "phase" } ],
      "out": [1, 0, 0.5, 0] }
  ]
}
```

- `matrices` : au plus 8 entrées. `null` laisse l'emplacement vide.
  `preset` part d'un préréglage ; `cells` ajoute ou remplace des cases
  (`type` : `phase` par défaut, `ring` ou `sync`) ;
  `out` donne les 4 niveaux de sortie, de `OP 1` à `OP 4`.
- `routes` : au plus 32 entrées, `null` laisse une route libre.
- `wavelists` : une liste de 1 à 8 formes par opérateur (`op1` à `op4`),
  voir « Liste de formes » dans la partie 2.
- Une erreur (nom de paramètre inconnu, valeur hors plage, table ou
  préréglage inconnu) arrête le rendu avec un message qui la nomme.

### Paramètres

`N` vaut 1, 2, 3 ou 4.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.ratio` | hauteur de l'opérateur, en multiple de la note | 0.25 à 32 | 1 |
| `opN.detune` | désaccord, en cents | -100 à 100 | 0 |
| `opN.level` | niveau de l'opérateur (entendu et envoyé aux cases) | 0 à 1 | 1 |
| `opN.pan` | panoramique, gauche à droite | -1 à 1 | 0 |
| `opN.table` | table d'onde, par son nom : table d'usine ou fichier de `tables/` | voir plus haut | `sine` |
| `opN.morph` | fondu entre deux cycles d'une table : morphing spectral ou mélange simple | `SPEC`, `MIX` | `SPEC` |
| `opN.proc1.type`, `opN.proc2.type` | traitement de l'opérateur, deux en série | `OFF`, `STRETCH`, `SMEAR`, `FORMANT`, `FOLD`, `PD`, `RESO`, `DRIVE` | `OFF` |
| `opN.proc1.amount`, `opN.proc2.amount` | dose du traitement, 0 = sans effet | -1 à 1 | 0 |
| `opN.position` | position dans une table à plusieurs cycles, du premier au dernier (sans effet sur une table d'un seul cycle) | 0 à 1 | 0 |
| `opN.phase` | phase à la note. `RESET` : chaque note repart du début du cycle, attaque identique. `FREE` : l'oscillateur de la voix continue d'où il s'était arrêté, l'attaque varie d'une note à l'autre | `RESET`, `FREE` | `RESET` |
| `opN.env.attack` | attaque de l'enveloppe de niveau, en secondes | 0 à 10 | 0.001 |
| `opN.env.decay` | chute, en secondes | 0 à 10 | 0.2 |
| `opN.env.sustain` | niveau tenu | 0 à 1 | 1 |
| `opN.env.release` | relâchement, en secondes | 0 à 10 | 0.05 |
| `amp.attack`, `amp.decay`, `amp.sustain`, `amp.release` | enveloppe d'ampli de la voix | comme ci-dessus | 0.002, 0.2, 1, 0.05 |
| `amp.level` | niveau de la voix | 0 à 1 | 0.8 |
| `matrix.position` | position dans la liste de matrices | 1 à 8 | 1 |
| `voice.pitch` | hauteur des 4 opérateurs, en demi-tons | -24 à 24 | 0 |
| `envN.attack`, `.decay`, `.sustain`, `.release` (N de 1 à 3) | enveloppes libres | comme ci-dessus | 0.001, 0.2, 0, 0.05 |
| `lfoN.speed` (N de 1 à 4) | vitesse du LFO, multipliée par `mult` | -64 à 63 | 32 |
| `lfoN.mult` | multiplicateur, calé (`BPM`) ou fixe (`FIX`) | `BPM1` à `BPM2K`, `FIX1` à `FIX2K` | `BPM16` |
| `lfoN.shape` | forme | `sine`, `triangle`, `ramp`, `saw`, `square`, `random` | `sine` |
| `lfoN.mode` | comportement à la note | `FRE`, `TRG`, `HLD`, `ONE`, `HLF` | `FRE` |
| `lfoN.fade` | fondu, entrant si négatif | -1 à 1 | 0 |
| `lfoN.phase` | phase de départ | 0 à 1 | 0 |
| `macro1` à `macro8` | valeur d'une macro | 0 à 1 | 0 |
| `routeN.depth` (N de 1 à 32) | profondeur d'une route | -1 à 1 | 0 |
| `opN.filter2` | part de l'opérateur envoyée au filtre 2, quand les filtres sont en parallèle | 0 à 1 | 0 |
| `filterN.type` (N = 1 ou 2) | type du filtre | `OFF`, `LP Ldr24`, `LP Fat12`, `LP Fat24`, `LP MS20`, `HP MS20`, `BP 3-Ler`, `HP 3-Ler`, `SVF LBH`, `SVF LNH`, `LP 1 Pole`, `LP 8 Pole`, `LP 3-Ler`, `LP Ldr12`, `LP Stn12`, `BP Stn12`, `HP Stn12`, `LP Gate`, `Vowel`, `LP Diode24`, `LP Diode12`, `Comb +`, `Comb -`, `S&H`, `LP CWarp`, `BP CWarp`, `LP RWarp`, `BP RWarp`, `AP` | `OFF` |
| `filterN.cutoff` | fréquence de coupure, en Hz | 20 à 20000 | 20000 |
| `filterN.res` | résonance | 0 à 1 | 0 |
| `filterN.drive` | saturation à l'entrée du filtre | 0 à 1 | 0 |
| `filterN.morph` | types `SVF` : 0 passe-bas, 0.5 passe-bande (`LBH`) ou notch (`LNH`), 1 passe-haut. Type `Vowel` : voyelle, de A (0) à U (1) en passant par E, I, O | 0 à 1 | 0 |
| `filterN.env` | ouverture par l'enveloppe 1 (`env1`), sans route ; 1 = toute la plage, négatif = ferme | -1 à 1 | 0 |
| `filterN.key` | suivi de clavier, sans route ; 1 = le cutoff monte d'un demi-ton par demi-ton, autour du do 4 | -2 à 2 | 0 |
| `filter.routing` | `SER` : tout passe dans le filtre 1 puis le filtre 2. `PAR` : chaque opérateur se partage entre les deux par `opN.filter2` | `SER`, `PAR` | `SER` |
| `source.model` | modèle Plaits joué à côté des opérateurs | `OFF`, `KICK`, `SNARE`, `HAT`, `GRAIN`, `SWARM`, `SPEECH`, `NOISE`, `PARTICLE`, `CHORD`, `ADDITIVE`, `STRING`, `MODAL`, `FM6 A`, `FM6 B`, `FM6 C`, `CHIPTUNE`, `STRING MACHINE` | `OFF` |
| `source.pitch` | hauteur de la source par rapport à la note, en demi-tons | -48 à 48 | 0 |
| `source.harmonics`, `source.timbre`, `source.morph` | les trois réglages du modèle | 0 à 1 | 0.5 |
| `source.aux` | de la sortie principale du modèle (0) à sa sortie auxiliaire (1) | 0 à 1 | 0 |
| `source.level` | niveau de la source | 0 à 1 | 0.8 |
| `resonator.type` | résonateur par voix, après les filtres | `OFF`, `MODAL`, `STRING` | `OFF` |
| `resonator.pitch` | hauteur du résonateur par rapport à la note, en demi-tons | -24 à 24 | 0 |
| `resonator.structure` | `MODAL` : rapport entre les partiels (corde, barre, plaque). `STRING` : inharmonicité de la corde | 0 à 1 | 0.25 |
| `resonator.brightness` | part des partiels aigus | 0 à 1 | 0.5 |
| `resonator.damping` | durée de la résonance | 0 à 1 | 0.3 |
| `resonator.position` | point d'excitation | 0 à 1 | 0.25 |
| `resonator.mix` | son direct (0) ou résonné (1) | 0 à 1 | 0.5 |
| `voice.mode` | `POLY` : 16 voix. `MONO` : une voix, chaque note relance les enveloppes. `LEGATO` : une voix, une note liée glisse sans relancer les enveloppes | `POLY`, `MONO`, `LEGATO` | `POLY` |
| `voice.glide` | temps du glissement d'une note liée, en secondes (`LEGATO`) | 0 à 2 | 0 |
| `accent.threshold` | vélocité à partir de laquelle une note est accentuée | 0 à 1 | 0.787 |
| `accent.amount` | dose de l'accent : niveau, ouverture des filtres, chute de l'enveloppe 1 raccourcie | 0 à 1 | 0 |

Le détail des filtres, type par type, est en partie 2, « Filtres ».

Astuce : l'enveloppe d'un opérateur modulateur règle la durée de la
brillance. Une chute courte sur `OP 2` dans `STACK` donne une attaque
métallique et une queue propre.

## 4. Mesurer la charge

```bash
~/.cache/miss-tables/build/miss-tables-bench 5
```

Le banc tient 16 notes et mesure chaque bloc, pour x1, x2 et x4, sur
33 situations : matrices (`PARA`, `STACK FB`, `HYDRA`, 16 cases
actives), modulation (routes, LFO en bande audio) et filtres (« F type »
= `STACK FB` dans ce filtre, cutoff 1,2 kHz, résonance 0,5). Une ligne donne la
moyenne, le pire bloc et la charge : temps de calcul rapporté aux
1 333 µs d'un bloc. C'est le pire bloc qui compte.

## 5. Jouer le synthé sur le Mac (slice 1.B)

```bash
cd miss-tables
cmake --preset default && cmake --build --preset default
open ~/.cache/miss-tables/build/MissTables_artefacts/Release/miss-tables.app --args "$PWD/patches/stack.json"
```

L'app sort sur la sortie audio courante du Mac. Sans chemin en argument,
elle reprend le dernier patch chargé ; au tout premier lancement, le patch
par défaut du moteur (`PARA`).

### D'où viennent les notes

| Source | Comment |
|---|---|
| Port MIDI virtuel `miss-tables` | créé par l'app tant qu'elle tourne ; un séquenceur, un DAW ou `mr-brain` y envoient leurs notes |
| Un clavier ou une interface MIDI | à cocher une fois dans `Audio / MIDI...`, liste « Active MIDI inputs » ; le choix est gardé |
| Le clavier dessiné dans la fenêtre | clic sur une touche, ou les touches du Mac (`A W S E D F T G Y H U J K`, rangée de do 2 à do 3) quand la fenêtre a le focus |

Aucune entrée matérielle n'est cochée au départ : la DT2 ou la MK2
branchées ne font donc rien sonner tant qu'on ne les a pas choisies.

Ce que le synthé entend : note on (avec sa vélocité), note off, et « tout
relâcher » (CC 120 ou 123), la pression (par note et de canal), la
molette de modulation, le pitch bend et la clock MIDI, dont il tire le
tempo des LFO calés. Tous les canaux MIDI sont écoutés.

### La fenêtre

| Élément | Rôle |
|---|---|
| `Audio / MIDI...` | carte de sortie, taille de bloc, entrées MIDI |
| `Patch...` | choisir un fichier de patch |
| `Reload` | relire le fichier du patch en place |
| `x1` / `x2` / `x4` | suréchantillonnage du calcul (x2 au lancement) ; en changer coupe les notes |
| `patch` | nom du patch et de son fichier |
| `audio` | carte, fréquence, taille de bloc ; en rouge si la carte n'est pas à 48 kHz |
| `midi in` | les entrées écoutées |
| `voices` / `load` / `worst` | voix qui sonnent sur 16, charge moyenne, pire bloc des 2 dernières secondes |

Le synthé calcule à 48 kHz. Si la carte tourne à une autre fréquence, la
ligne `audio` passe en rouge et tout sonne trop haut ou trop bas : régler
48000 Hz dans `Audio / MIDI...`.

### Régler un son

Exemple : raccourcir la brillance du patch `stack`.

1. Ouvrir `patches/stack.json` dans un éditeur de texte, à côté de l'app.
2. Baisser `op2.decay`, enregistrer.
3. Cliquer `Reload`, jouer.

Si le fichier a une erreur (paramètre inconnu, valeur hors plage, JSON
mal formé), elle s'affiche en rouge sous la ligne `voices` et le son
d'avant reste en place. `Reload` coupe les notes en cours.

### Retard

Une note sonne un bloc de la carte après son arrivée (512 échantillons =
10,7 ms, 128 = 2,7 ms), le même retard pour toutes : c'est ce qui garde
un rythme régulier quand plusieurs notes arrivent dans un même bloc. Pour
jouer au clavier, baisser la taille de bloc dans `Audio / MIDI...`.
