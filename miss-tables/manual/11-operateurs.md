# Opérateurs

L'opérateur est la brique de base du son : un oscillateur, c'est-à-dire
quelque chose qui répète une forme d'onde assez vite pour qu'on entende
une note, avec son propre volume qui évolue dans le temps. Le mot vient
de la synthèse FM, où les oscillateurs ne font pas que sonner : ils
peuvent aussi en faire vibrer d'autres pour en changer le timbre. Dans
le trajet du son, les opérateurs sont tout au début : c'est eux qui
fabriquent ce que le reste sculpte.

Une voix compte 4 opérateurs, `OP 1` à `OP 4`, tous identiques. Un
opérateur est un oscillateur complet : il lit une table d'onde à sa
propre hauteur, passe par ses deux mutants, puis par sa propre
enveloppe et son niveau. Rien ne le destine d'avance à être entendu ou
à moduler : c'est la matrice qui donne les rôles.

Exemple, patch `stack` : `OP 1` est entendu à la note, `OP 2` le module
à l'octave avec une enveloppe qui retombe, `OP 3` module `OP 2` à
l'octave et la quinte avec une enveloppe plus courte encore.

```json
"params": {
  "op2.ratio": 2.0, "op2.env.decay": 0.4, "op2.env.sustain": 0.3,
  "op3.ratio": 3.0, "op3.env.decay": 0.2, "op3.env.sustain": 0.1
},
"matrices": [ { "preset": "STACK" } ]
```

## Les réglages à l'écran

![Première page de l'opérateur 2 du patch stack](img/11-icone-page-op.svg)

Une page de 8 cases, une par encodeur : la vignette, le nom dessous, la
valeur à droite quand elle en dit plus que le dessin. Chaque écran
règle un objet. À gauche, l'onde : `TBL` et `POS` partagent un seul
dessin large, un cycle de la forme lue, mutants compris ; `MRPH` écrit
son mode sur une pilule (`MIX` ou `SPEC`) ; `PHS` est un interrupteur,
bouton à droite quand la phase repart à chaque note (`RESET`), à gauche
quand elle court (`FREE`). À droite, la hauteur et le niveau : `RAT`,
`DET` et `PIT` partagent la forme répétée selon le `ratio` ; `LVL`,
toujours en dernière case, est un fader dans son cadre. Quand plusieurs
cases règlent le même objet, il est dessiné une fois sur toute leur
largeur, à la manière des écrans Elektron ; chaque encodeur garde son
nom et sa valeur dessous. `POS` écrit sa valeur de 0 à 127 : sur une
table à une seule forme, le dessin ne bouge pas. Au bord droit, trois
points, un par page du module (`OP2`, `OP2ENV`, `OP2MUT`) ; le carré
marque la page affichée.

`PAN` reprend le nœud papillon de la Digitakt II : le côté vers lequel
le son part se remplit depuis le centre, jusqu'au trait de position.

![Vignette de op2.pan à mi-course à gauche](img/11-icone-pan.svg)

Les deux mutants de l'opérateur ont leur page, `OP1MUT` à `OP4MUT`
(voir « Mutants »). Ces vignettes sont celles des écrans, tels que la
fenêtre du Mac les montre : le manuel les tire du même code de dessin.

## Trajet du signal

```
  note --> x ratio, + detune --> lecture de la table (position, morph)
       --> mutants (proc1, proc2) --> x enveloppe --> x level
                                                            |
                +-------------------------------------------+
                v                                           v
      cases de la matrice                      x sortie de la matrice --> pan
      (il module les autres)                   --> filtre 1 / filtre 2 (on l'entend)
```

Ce que la note règle ici : hauteur, niveau, panoramique, phase à la
note, enveloppe. Le reste de l'opérateur est dans les notes voisines :

| Réglage | Note |
|---|---|
| `opN.table`, `opN.position`, `opN.morph` | « Tables d'onde » |
| `opN.proc1.*`, `opN.proc2.*` | « Mutants » |
| cases et niveaux de sortie | « La matrice » |
| `opN.filter2` | « Filtres » |

## Deux rôles, un seul réglage de niveau

L'enveloppe et `opN.level` agissent sur le signal avant qu'il ne parte
des deux côtés. Ils ne veulent donc pas dire la même chose selon le
rôle :

| Rôle | Qui | `opN.level` et l'enveloppe règlent |
|---|---|---|
| porteur | un opérateur dont la sortie de matrice n'est pas nulle | son volume |
| modulateur | un opérateur lu par une case | la force de la modulation, donc la brillance de la cible |
| les deux | sortie non nulle et lu par une case | les deux à la fois, indissociables |

Dans `stack`, baisser `op1.level` baisse le volume ; baisser
`op2.level` assombrit le son sans toucher au volume. À `op2.level` =
0,5, la case 2 > 1 d'usine (0,5) agit comme une case à
0,5 x 0,5 = 0,25.

## La hauteur : `ratio` et `detune`

La fréquence de l'opérateur est celle de la note x `ratio`, décalée de
`detune` centièmes de demi-ton.

![Vignette de op2.ratio à 3 : trois cycles dans la case](img/11-icone-ratio.svg)

La vignette du `ratio` répète la forme de l'opérateur : à 3, trois
cycles tiennent dans la case, là où la note seule en montre un.

| `ratio` | Intervalle au-dessus de la note | Sur un la 4 (440 Hz) |
|---|---|---|
| 0.25 | deux octaves en dessous | 110 Hz |
| 0.5 | une octave en dessous | 220 Hz |
| 1 | la note | 440 Hz |
| 1.5 | une quinte | 660 Hz |
| 2 | une octave | 880 Hz |
| 3 | une octave et une quinte | 1 320 Hz |
| 4 | deux octaves | 1 760 Hz |
| 5 | deux octaves et une tierce majeure | 2 200 Hz |
| 3.5, 1.41, 7.1 | aucun intervalle simple | partiels de cloche ou de métal |

- **Sur un porteur**, le ratio transpose : un opérateur à 2 dans `PARA`
  ajoute l'octave, comme une tirette d'orgue.
- **Sur un modulateur**, le ratio choisit les partiels ajoutés à la
  cible : entier = harmoniques de la note (1 : tous, 2 : les impairs) ;
  non entier = partiels hors gamme, son de cloche. Voir « Comprendre le
  moteur », « La matrice ».
- **Sous 1 sur un modulateur** (0.5, 0.25) : la modulation est plus
  lente que la note, le son descend d'une ou deux octaves et grossit.
- **Limite haute** : à `ratio` 32, un la 4 donne 14 080 Hz. Dans
  l'aigu, un ratio élevé dépasse vite la bande ; l'opérateur ne lit
  alors plus que le fondamental de sa table.

`detune` fait battre deux opérateurs de même ratio. Le battement vaut
fréquence x (2^(detune / 1 200) - 1) :

| `detune` | Sur un la 2 (110 Hz) | Sur un la 4 (440 Hz) |
|---|---|---|
| 5 | 0,3 Hz : un tour en 3 s | 1,3 Hz |
| 10 | 0,6 Hz | 2,5 Hz |
| 25 | 1,6 Hz | 6,4 Hz |

- **Le battement double à chaque octave** : un désaccord réglé dans le
  grave devient nerveux dans l'aigu.
- **Entre deux porteurs** : chorus, épaisseur. Les écarter en plus par
  `opN.pan` élargit le son.
- **Sur un modulateur** (`op4.detune` = 5 dans `stack`) : le timbre
  tourne lentement au lieu de battre en volume. C'est le mouvement
  typique d'un son FM vivant.

## Le niveau et le panoramique

- **`opN.level`** est une destination de modulation de premier rang :
  une enveloppe libre ou la vélocité dessus, sur un modulateur, règle
  la brillance note par note (patch `pluck` : `op2.level` et
  `op3.level` à 0 dans le patch, ouverts par une enveloppe et par la
  vélocité).
- **Quatre porteurs à 1** (`PARA`) font une voix jusqu'à quatre fois
  plus forte qu'un seul : baisser `amp.level`, ou les niveaux des
  opérateurs.
- **`opN.pan`** garde la puissance constante : au centre, chaque côté
  reçoit 0,71 (-3 dB) ; à fond d'un côté, 1 et 0.
- **Le panoramique d'un modulateur pur est sans effet** : il n'est pas
  entendu.
- Niveau et panoramique glissent sans marche d'un bloc au suivant ; un
  LFO au-dessus de 20 Hz sur `opN.level` est suivi à l'échantillon
  (« Modulation », « LFO en bande audio »).

## La phase à la note

| `opN.phase` | Ce qui se passe | Pour quoi |
|---|---|---|
| `RESET` | chaque note repart du début du cycle | attaque identique d'une note à l'autre : basses, kicks, percussions FM |
| `FREE` | l'oscillateur de la voix continue d'où il s'était arrêté | attaque qui varie : nappes, sons désaccordés, jeu plus « analogique » |

- **Avec des opérateurs désaccordés en `RESET`**, tous partent en
  phase : chaque note commence au plus fort du battement puis se
  creuse, toujours de la même façon. En `FREE`, le battement est pris
  en route.
- **En FM, la phase de départ change l'attaque** : en `RESET` le
  transitoire est le même à chaque note, ce qui tient une ligne de
  basse en place dans le mix.
- **`FREE` est par voix** : la phase reprise est celle de la dernière
  note jouée par cette voix, pas celle d'un oscillateur commun.
- Il n'y a pas de réglage de phase de départ : `RESET` part toujours
  de zéro.

## L'enveloppe de niveau

Une enveloppe par opérateur : attaque en ligne droite, chute et
relâchement en courbe qui ralentit. Une chute réglée à `T` secondes a
fait la moitié du chemin à 0,15 x T et 90 % à 0,5 x T (voir
« Implémentation : enveloppes, LFO et routes »).

![Page d'enveloppe de l'opérateur 2 du patch stack](img/11-icone-page-op-env.svg)

Les quatre cases `ATK`, `DEC`, `SUS`, `REL` partagent un seul tracé,
sur toute la largeur de l'écran de gauche. Dessous, un titre de groupe,
`ENV` entre deux traits : le tracé suffit à dire quel encodeur règle
quel segment. Dès qu'un des quatre encodeurs tourne, les noms et les
durées reviennent sous le tracé, la valeur réglée à la place du nom de
son encodeur ; le titre revient une seconde après le dernier cran. Sur
l'écran de droite, la sortie de l'opérateur : `PAN` et `FLT2`, les
mêmes réglages que sur la page `MIXER`. Une poignée carrée marque
chaque point de cassure, à la manière de la Digitakt II. La tenue occupe
toujours un quart de la largeur ; les trois durées se partagent le
reste, une durée très courte gardant 3 colonnes pour rester visible.

| Forme voulue | Réglage |
|---|---|
| tenue (orgue) | `sustain` 1 : la chute ne joue pas. C'est le défaut |
| frappée (cloche, pincé) | `sustain` 0, `decay` 0,2 à 2 s |
| attaque brillante puis son pur, sur un modulateur | `sustain` 0 à 0,3, `decay` 0,05 à 0,5 s |
| montée lente de la brillance, sur un modulateur | `attack` 0,5 à 3 s |
| clic d'attaque | opérateur à ratio haut (8 et plus), `decay` 0,01 à 0,03 s, `sustain` 0 |

- **Ce n'est pas elle qui ferme la voix** : c'est l'enveloppe d'ampli
  (« Ampli »). Un porteur dont le relâchement dépasse `amp.release` est
  coupé par l'ampli ; l'inverse laisse la voix occupée sans son.
- **Deux enveloppes en série sur un porteur** : la sienne, puis celle
  de l'ampli. Pour qu'une seule compte, laisser celle de l'opérateur
  tenue (défaut) et régler l'ampli, ou l'inverse dans un patch à
  plusieurs porteurs qui ne s'éteignent pas ensemble.
- **Les temps sont lus au début de la note**, dans le patch : une route
  de modulation vers `opN.env.*` est sans effet.
- **L'enveloppe est aussi une source** de modulation, `op1.env` à
  `op4.env` : celle d'un modulateur peut ouvrir un filtre en même
  temps que la brillance.
- **Sur une voix reprise encore sonnante**, l'enveloppe repart de son
  niveau du moment, pas de zéro (« Voix et jeu », « Pièges »).

## Recettes

| But | Opérateurs |
|---|---|
| épaisseur | `PARA`, quatre porteurs à `ratio` 1, `detune` -8, -3, 3, 8, `pan` écartés, `phase` `FREE` |
| orgue | `PARA`, ratios 1, 2, 3, 4, les niveaux servent de tirettes |
| sous-basse sous un son FM | `2 > 1 + 1` : `OP 4` en sinus à `ratio` 0.5, seul |
| cloche | `2 X 2`, modulateurs à 3.5 et 7.1, toutes les enveloppes frappées |
| basse FM qui claque | `STACK`, `phase` `RESET` partout, modulateurs à chute courte, vélocité vers `op2.level` |
| timbre qui tourne | n'importe quelle pile, 3 à 7 centièmes de `detune` sur le dernier modulateur |

- **Coût** : les 4 opérateurs d'une voix sont toujours calculés, même
  à niveau nul ou sans sortie. Un opérateur inutilisé ne s'économise
  pas.

Quoi écouter (patchs `para`, `stack`, `pluck`) : dans `stack`,
l'attaque est-elle plus brillante que la tenue ; le timbre tourne-t-il
lentement sous l'effet de `op4.detune` ; dans `pluck`, une note jouée
fort est-elle plus brillante qu'une note jouée doucement ; en passant
`op1.phase` à `FREE`, l'attaque change-t-elle d'une note à l'autre.

## Réglages

`N` vaut 1, 2, 3 ou 4.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.ratio` | hauteur de l'opérateur, en multiple de la note | 0.25 à 32 | 1 |
| `opN.detune` | désaccord, en cents | -100 à 100 | 0 |
| `opN.pitch` | hauteur de l'opérateur seul, en demi-tons, en plus de `ratio` et `detune` ; destination des séquences d'un LFO à pas | -24 à 24 | 0 |
| `opN.level` | niveau de l'opérateur (entendu et envoyé aux cases) | 0 à 1 | 1 |
| `opN.pan` | panoramique, gauche à droite | -1 à 1 | 0 |
| `opN.phase` | phase à la note. `RESET` : chaque note repart du début du cycle, attaque identique. `FREE` : l'oscillateur de la voix continue d'où il s'était arrêté, l'attaque varie d'une note à l'autre | `RESET`, `FREE` | `RESET` |
| `opN.env.attack` | attaque de l'enveloppe de niveau, en secondes | 0 à 10 | 0.001 |
| `opN.env.decay` | chute, en secondes | 0 à 10 | 0.2 |
| `opN.env.sustain` | niveau tenu | 0 à 1 | 1 |
| `opN.env.release` | relâchement, en secondes | 0 à 10 | 0.05 |
