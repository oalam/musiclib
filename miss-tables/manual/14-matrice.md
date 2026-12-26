# La matrice

Quand un oscillateur en fait vibrer un autre très vite, on n'entend pas
un vibrato mais un nouveau timbre, plus riche : c'est la synthèse FM.
Tout dépend alors de qui agit sur qui. Les synthés FM classiques
proposent une liste fermée de câblages, les « algorithmes » ; ici le
câblage est un tableau libre de 4 x 4 cases où chaque opérateur peut
agir sur chaque autre, de trois façons. La matrice vient juste après
les opérateurs : elle décide lesquels s'entendent et lesquels ne
servent qu'à colorer les autres.

Une matrice a 16 cases, une par couple « opérateur source vers opérateur
cible », et 4 niveaux de sortie. Une case a une profondeur de 0 à 1 :
à 0 elle ne fait rien, à 1 la source déplace la phase de la cible de
2 cycles au plus. La case d'un opérateur vers lui-même est sa
réinjection.

Une case a aussi un type. Exemples avec la case 2 > 1 :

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

## Lire et écrire une matrice

![Vignette de la matrice du patch stack](img/14-icone-matrice.svg)

La vignette de la matrice reprend ce tableau en petit. À gauche, la
grille : un point pour une case vide, un carré d'autant plus grand que
la profondeur est forte, plein pour `PHASE`, en cadre pour `SYNC`, en
damier pour `RING`. À droite, les quatre niveaux de sortie en barres.
Ci-dessus `STACK` : 2 module 1, 3 module 2, 4 module 3, seul
l'opérateur 1 sort.

Une matrice se lit comme un tableau : la ligne est l'opérateur qui
agit, la colonne celui qui subit. Voici `2 X 2`, deux paires
indépendantes :

```
                 cible
              OP 1   OP 2   OP 3   OP 4
  source OP 1   .      .      .      .
         OP 2  0,5     .      .      .       2 > 1
         OP 3   .      .      .      .
         OP 4   .      .     0,5     .       4 > 3

  sortie        1      0      1      0       on entend OP 1 et OP 3
```

Dans un patch, un emplacement part d'un préréglage, d'une liste de
cases, ou des deux ; `out` donne les 4 niveaux de sortie.

```json
"matrices": [
  { "preset": "STACK", "cells": [ { "from": 4, "to": 4, "depth": 0.3 } ] },
  { "cells": [ { "from": 2, "to": 1, "depth": 0.8, "type": "ring" } ], "out": [1, 0, 0, 0] }
]
```

## Régler la matrice dans l'app

Dans la fenêtre du Mac, le module `MATRIX` a quatre pages. La première,
`MATRIX`, choisit la position dans la liste. Les trois autres ouvrent
la matrice de l'emplacement qu'on entend et donnent un encodeur à
chacune de ses cases : on construit un câblage à l'oreille, une note
tenue, sans ouvrir le fichier.

![Page MATRIXA du patch hydra](img/14-icone-page-matrixa.svg)

Exemple : faire moduler `OP 1` par `OP 2` dans le patch par défaut
(`PARA`, quatre opérateurs en parallèle).

1. Flèche droite jusqu'au module `MATRIX`, flèche bas : page `MATRIXA`.
   Le bandeau écrit `MATRIXA 1/8` : on règle l'emplacement `A`.
2. `Tab` (mode `EDIT`), barre d'espace tenue pour entendre.
3. La case 5 s'appelle `2>1` (source `OP 2`, cible `OP 1`). Tenir `T` :
   la profondeur monte, le carré de la case grandit, le timbre
   s'éclaircit. Dans le schéma, `OP 2` reçoit une flèche vers `OP 1`.
4. `Ctrl` + `T` : le type de la case passe de `PHASE` à `SYNC`, puis à
   `RING` ; le carré devient un cadre, puis un damier.
5. Flèche bas deux fois : page `MATRIXOUT`. Tenir `S` : `OUT2` descend
   à 0, `OP 2` ne sort plus, il ne fait plus que moduler. Dans le
   schéma, il quitte la colonne des porteurs.
6. `Cmd` + `S` : l'emplacement est écrit dans le fichier.

| Page | Cases | Ce qu'elles règlent |
|---|---|---|
| `MATRIX` | `POS` | la position dans la liste de matrices |
| `MATRIXA` | `1>1` `1>2` `1>3` `1>4`, puis `2>1` `2>2` `2>3` `2>4` | les cases dont la source est `OP 1` (écran gauche) et `OP 2` (écran droit) |
| `MATRIXB` | `3>1` à `3>4`, puis `4>1` à `4>4` | les cases dont la source est `OP 3` et `OP 4` |
| `MATRIXOUT` | `OUT1` à `OUT4` | le niveau de sortie de chaque opérateur vers le `MIXER`, en fader |

![Page MATRIXOUT du patch hydra](img/14-icone-page-matrixout.svg)

| Geste | Effet |
|---|---|
| encodeur | profondeur de la case, ou niveau de sortie ; écrit de 0 à 127 (le fichier garde 0 à 1 : 0,5 s'affiche 64) |
| `Ctrl` + encodeur | type de la case : `PHASE`, `SYNC`, `RING`, un cran tous les quarts de seconde, sans boucle. Rien sur `MATRIXOUT` |
| `Retour arrière` + touche d'encodeur | la case ou la sortie revient à 0 |
| `Ctrl` + `Retour arrière`, `Ctrl` + `Entrée` | les 8 cases de la page à l'état sauvé, ou au hasard ; le hasard épargne les quatre sorties et ne tire pas les types |

Une case se lit `source>cible` : `2>1`, c'est `OP 2` qui module
`OP 1`. `1>1`, `2>2`, `3>3` et `4>4` sont les réinjections. Quand un
encodeur tourne, le bandeau écrit le nom long et le type : `OP2>OP1
PHASE=64`.

À savoir :

- **L'emplacement réglé est celui que la frise du schéma allume** : le
  plus proche de `POS`. À `POS` 1.4 on règle le premier emplacement
  pris, à 1.6 le deuxième ; le bandeau donne son rang (`MATRIXA 3/8`
  pour `C`). Entre deux emplacements, le son est un mélange des deux :
  on entend le réglage à moitié seulement.
- **Un préréglage touché devient une liste de cases.** Un emplacement
  écrit `{ "preset": "HYDRA" }` est sauvé en `"cells"` et `"out"` dès
  qu'une de ses cases ou de ses sorties a changé. Les emplacements non
  touchés gardent leur écriture.
- **Un patch sans `"matrices"`** joue `PARA` : la première retouche
  sauvée lui écrit une liste d'un emplacement.
- **Le type d'une case à 0 ne se voit pas** et n'est pas sauvé : régler
  la profondeur d'abord, le type ensuite.
- **Pas de création d'emplacement** : prendre ou libérer un emplacement
  de la liste se fait encore dans le fichier.

## Repères de profondeur

Pour une case de phase lue par un opérateur à plein niveau :

| Profondeur | Ce qu'on entend, source sinus de même ratio |
|---|---|
| 0.05 à 0.1 | le sinus se colore : deux ou trois harmoniques |
| 0.2 à 0.3 | timbre de piano électrique, cuivre doux |
| 0.5 (préréglages) | scie pleine, sept harmoniques francs |
| 0.7 à 1 | très dur, quatorze harmoniques et plus, vers le bruit dans l'aigu |

- **La profondeur est un plafond** : la force réelle est profondeur x
  enveloppe x `opN.level` de la source. Poser la case haut et doser par
  le niveau de la source donne plus de course au jeu.
- **Réinjection** (case d'un opérateur vers lui-même) : 0.1 à 0.25
  penche un sinus vers la scie ; 0.4 (`STACK FB`) est une scie dure ;
  au-delà, bruit.
- **Deux cases vers la même cible s'additionnent** : dans `3 > 1`,
  trois sources à 0.5 font à elles trois plus qu'une case à 1.

## Choisir un préréglage

| Préréglage | Caractère | Pour quoi |
|---|---|---|
| `PARA` | quatre oscillateurs côte à côte, pas de FM | épaisseur, orgue, tables à balayer, sons soustractifs |
| `STACK` | une chaîne 4 > 3 > 2 > 1 : chaque étage complique le suivant | basses et leads FM, timbres qui évoluent beaucoup avec peu de gestes |
| `STACK FB` | la même, tête de chaîne réinjectée | plus de grain et de bruit dans l'attaque |
| `2 X 2` | deux paires modulateur / porteur | deux timbres superposés : corps et attaque, deux notes d'un intervalle |
| `3 > 1` | trois modulateurs sur un porteur | timbres riches et stables, cloches à plusieurs partiels |
| `2 > 1 + 1` | deux modulateurs sur un porteur, et un oscillateur libre | son FM avec sous-basse ou couche propre |
| `RING` | deux anneaux | métal, cloches, sons désaccordés |
| `HYDRA` | FM, sync et anneau ensemble | le schéma de l'Hydrasynth, point de départ à sculpter |

## Recettes

| But | Matrice |
|---|---|
| du doux au dur d'un seul geste | emplacement 1 `PARA`, emplacement 2 `STACK`, macro ou pression vers `matrix.position` (profondeur 0.14 = un emplacement) |
| attaque FM, tenue propre | `STACK`, enveloppes des modulateurs frappées |
| sync qui chante | `OP 1` seul entendu, case 2 > 1 en `sync` à 1, `op1.ratio` promené de 1 à 4 par un LFO ou une enveloppe |
| trémolo par voix | case 2 > 1 en `ring` à 0.5, `op2.ratio` à 0.25 sur une note grave |
| octave ajoutée | case 1 > 1 en `ring` : `OP 1` multiplié par lui-même |
| cloche | `2 X 2` ou `3 > 1`, ratios non entiers, tout frappé |

Pièges :

- **Le niveau change avec le nombre de sorties** : `PARA` en sort
  quatre, `STACK` une. En glissant de l'un à l'autre, le volume baisse
  avec la position. Compenser par les `out` des emplacements ou par une
  seconde route de la même source vers `amp.level`.
- **Un opérateur sans sortie ni case qui le lit** ne s'entend pas mais
  est calculé.
- **La même matrice ne sonne pas pareil sur toute l'étendue** : la FM
  remplit vite l'aigu. Un suivi de clavier négatif sur le niveau des
  modulateurs (`key` vers `opN.level`, profondeur -0.2) garde les notes
  hautes propres.

## La liste de matrices et la position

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

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `matrix.position` | position dans la liste de matrices | 1 à 8 | 1 |
