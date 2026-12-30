# Modulation

Un son dont rien ne bouge est vite mort. Moduler, c'est confier un
réglage à quelque chose qui le fait bouger à votre place pendant la
note : une enveloppe (un geste qui part à chaque note), un LFO (un
va-et-vient régulier), la force ou la pression du doigt, une molette.
Sur un synthé modulaire, cela se fait avec des câbles ; ici, avec des
routes, 32 par patch, qui relient une source à n'importe quel réglage
continu des autres notes de ce manuel.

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

## Régler un LFO

La vitesse se règle comme sur la DT2 : `lfoN.speed` multiplié par
`lfoN.mult`. **Quand le produit vaut 128, le LFO fait un cycle par
mesure.**

![Page du LFO 1 du patch formes](img/19-icone-page-lfo.svg)

La page reprend case pour case celle des LFO du Digitone II :

| Écran gauche | Écran droit |
|---|---|
| `SPD` `MULT` `FADE` `DEST` | `WAVE` `SPH` `MODE` `DEP` |

`SPD` est un cadran à deux sens, l'aiguille en haut à zéro ; `MULT` un
cadre qui écrit la base (`BPM` ou `FIX`) et le facteur ; `FADE` dessine
sa rampe de fondu. `DEST` écrit dans un cadre la cible du LFO, le
module puis le réglage. Sur l'écran de droite, `WAVE` et `SPH` (la
forme et la phase de départ, `lfoN.shape` et `lfoN.phase`) partagent un
dessin large, la forme entre deux accolades, à partir de la phase de
départ : sa largeur vaut une mesure, la forme s'y répète selon `SPD` x
`MULT` (8 x 4 = 32 : un quart de cycle, la première montée du
triangle). `MODE` dessine le parcours du LFO après une note, `DEP` est
un cadran à deux sens comme `SPD` : la profondeur de la modulation.

## Viser une cible depuis la page du LFO

Un LFO ne s'entend que s'il bouge quelque chose : il lui faut une
cible (le réglage qu'il fait aller et venir) et une profondeur (de
combien). Sur une machine Elektron, ces deux réglages sont sur la page
du LFO lui-même : on choisit la cible, on monte la profondeur, c'est
fait. Ici la modulation passe par des routes (une source, une cible,
une profondeur, 32 par patch), réglées dans le module `MOD` ; `DEST`
et `DEP` sont un raccourci vers la route de ce LFO, sans quitter sa
page.

Exemple : faire balayer le filtre 1 par le LFO 1.

1. Page `LFO1`. La case `DEST` montre `---` : ce LFO ne vise rien.
2. Tourner l'encodeur 4 (`DEST`) d'un cran vers la droite : une route
   s'ouvre, la case écrit une première cible, `OP1` `LVL`. Rien ne
   s'entend encore, la profondeur est à 0.
3. Continuer à tourner : la liste des cibles s'affiche sur l'écran de
   gauche, à la place des trois premières cases, la cible en service
   sur la ligne du milieu, en vidéo inverse. Elle défile module après
   module : les quatre opérateurs, la source, la matrice, les filtres,
   le résonateur, l'ampli, les enveloppes, les LFO, les routes, les
   effets, les macros. S'arrêter sur `FILTER1` `FREQ`.
4. Monter l'encodeur 8 (`DEP`) vers 40 : le filtre se met à bouger.
   Chaque cran de `DEST` s'entend tout de suite, sans valider : on
   peut chercher la cible à l'oreille, profondeur déjà montée.
5. `Cmd` + `S` : le patch écrit une route de plus,
   `{"source": "lfo1", "dest": "filter1.cutoff", "depth": 0.31}`.

Ce que font les deux cases :

- **`DEST` et `DEP` règlent la route principale du LFO** : la première
  des 32 routes dont il est la source. Ce n'est pas un réglage de plus
  dans le patch : la même route se voit et se règle dans `MOD`.
- **Sans route, `DEST` en ouvre une** dans la première route libre, au
  premier cran vers la droite. Les 32 routes prises, la case ne bouge
  plus.
- **Tout en bas de la liste, `---`** : la route est libérée, sa
  profondeur remise à 0.
- **`Ctrl` ou `Alt` tenue, `DEST` saute de module en module** : du
  premier réglage d'`OP1` à celui d'`OP2`, puis `SRC`... Pour traverser
  la liste vite.
- **`DEP` va de -64 à 63.** Négative, la modulation part dans l'autre
  sens. Sans cible, l'encodeur ne fait rien et le cadran est vide.
- **`+2` sous le cadre de `DEST`** : deux autres routes partent du même
  LFO. Elles restent dans `MOD` ; la page n'en montre qu'une.
- **La liste ne propose que ce qu'une route peut bouger** : les
  réglages continus. Les durées d'enveloppe, les réglages à crans
  (formes, types, modes) et les réglages du bus n'y sont pas.

Pièges :

- **Vider la route principale fait monter la suivante.** Si le LFO a
  deux routes, `DEST` ramenée à `---` libère la première ; la seconde
  devient la principale et la case la montre aussitôt.
- **La première cible proposée est le niveau de l'opérateur 1**, celle
  d'une route neuve. Elle ne s'entend pas tant que `DEP` est à 0.
- **Les enveloppes libres n'ont pas ces deux cases** : leurs routes se
  règlent dans `MOD`.
- **Les gestes de page** (hasard, retour aux valeurs sauvées) laissent
  `DEST` et `DEP` en place.

## Viser en tournant

Chercher une cible dans une liste de plus de cent réglages est long
quand on sait déjà laquelle on veut : elle est là, sur une autre page,
sous un encodeur. Viser en tournant consiste à la montrer du doigt : on
tient une touche sur la page du LFO, on va sur la page du réglage, on
touche son encodeur. Le réglage devient la cible du LFO, sans passer
par la liste de `DEST` ni par le module `MOD`.

Exemple : faire battre la résonance du filtre 1 par le LFO 2.

1. Page `LFO2` (zone `LFO`, flèche bas jusqu'au deuxième point).
2. Tenir `L`. Le bandeau de l'écran droit écrit `LFO2 DEST ?`, en
   vidéo inverse : la visée est armée.
3. Sans lâcher `L`, aller sur la page `FILTER1` avec les flèches. La
   mention reste au bandeau, sur toutes les pages.
4. Presser la touche de l'encodeur `RES`. La page `LFO2` revient
   d'elle-même : `DEST` écrit `FILTER1` `RES`.
5. Lâcher `L`, monter `DEP` (encodeur 8) : la résonance bat.

Sur la MK2, le bouton AUTO WRITE tient lieu de `L` : sa LED est faible
en mode synthé, pleine tant qu'il est tenu. Les boutons d'écran et
BROWSE ◀ ▶ changent de page, le premier encodeur tourné désigne la
cible.

Ce qui se passe :

- **La visée ne s'arme que sur une page `LFOn`**, celle qui porte la
  case `DEST` ; elle vise le LFO de cette page. `L` pressée ailleurs
  ne fait rien.
- **C'est la route principale du LFO qui est réglée**, la même que
  celle de `DEST` et `DEP`. Sans route, la première route libre
  s'ouvre, profondeur à 0. Avec une route, seule sa cible change : la
  profondeur est gardée, la nouvelle cible s'entend tout de suite.
- **Une seule cible par appui.** Après elle, les encodeurs ne font
  plus rien tant que `L` (ou AUTO WRITE) est tenue ; il faut lâcher
  pour doser `DEP`.
- **L'encodeur désigne, il ne règle pas** : la valeur de la case visée
  ne bouge pas.
- **Lâcher sans avoir visé** ne change rien ; la page reste celle où
  l'on est arrivé.

Pièges :

- **Une case qui n'est pas une cible ne répond pas.** Ce sont celles
  que la liste de `DEST` ne propose pas : durées d'enveloppe, réglages
  à crans (formes, types, modes), réglages du bus, cases de la matrice,
  case vide. La mention `DEST ?` reste : la visée attend toujours, on
  peut en essayer une autre.
- **Les 32 routes prises**, un LFO sans route ne peut plus viser : en
  libérer une dans `MOD`.
- **En mode `PLAY` ou sur la page `PERF`**, `L` ne vise pas.
- **La MK2 n'a pas d'encodeurs sensibles au toucher** : y tenir
  l'encodeur `DEST` ne fait rien, c'est AUTO WRITE qu'il faut tenir.

![Vignette de lfo1.fade à -0,6](img/19-icone-lfo-fondu.svg)

Un fondu entrant : le LFO part de rien et atteint sa pleine course.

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
  (descend), `square`, `random` (une valeur par cycle), `step` (la
  liste de pas du patch, voir « Le LFO à pas »).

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

## LFO en bande audio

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
  `opN.detune`, `opN.pitch`, `opN.level`, `amp.level`, `opN.position`. Les autres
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

## Repères de profondeur

La profondeur est une fraction de la plage : il faut donc connaître la
plage de la destination.

| Destination | Plage | Pour obtenir | Profondeur |
|---|---|---|---|
| `voice.pitch` | 48 demi-tons | 1 demi-ton ; une octave | 1 / 48 = 0.021 ; 0.25 |
| `opN.detune` | 200 centièmes | 10 centièmes | 0.05 |
| `opN.ratio` | 31,75 | +1 de ratio | 1 / 31,75 = 0.031 |
| `opN.level`, `opN.position`, `amp.level` | 1 | toute la course | 1 |
| `opN.pan` | 2 | d'un bord à l'autre avec un LFO | 0.5 |
| `opN.procK.amount` | 2 | toute la course d'un côté | 0.5 |
| `matrix.position` | 7 | un emplacement | 1 / 7 = 0.143 |
| `filterN.cutoff` | 10 octaves | une octave | 0.1 |
| `source.pitch` | 96 demi-tons | une octave | 0.125 |
| `routeN.depth` | 2 | ouvrir une route jusqu'à 0.2 | 0.1 |

- **Un LFO va de -1 à 1** : il déplace la valeur de la profondeur dans
  les deux sens autour de la valeur du patch. **Une enveloppe, la
  vélocité, la pression vont de 0 à 1** : elles ne poussent que d'un
  côté. Poser la valeur du patch au point de repos, la route fait le
  reste.
- **Profondeur négative** : la source agit à l'envers (une enveloppe
  qui ferme, une vélocité qui assombrit).
- **Les routes vers une même destination s'additionnent**, et le total
  est borné à la plage : une valeur déjà au maximum ne monte plus.

## Quelle source pour quel geste

| Source | Ce qu'elle porte | Destinations typiques |
|---|---|---|
| `env1` | le geste de l'attaque ; déjà câblée aux cutoffs par `filterN.env`, raccourcie par l'accent | cutoffs, `voice.pitch`, niveau d'un modulateur |
| `env2`, `env3` | des formes indépendantes de l'ampli et des filtres | position de table, dose d'un mutant, position de matrice |
| `opN.env`, `amp.env` | une enveloppe déjà réglée, réutilisée | lier la brillance au volume |
| `lfoN` | le mouvement périodique ou, en `ONE` et `HLF`, une forme d'enveloppe | tout |
| `velocity` | la force de la note, figée à l'attaque | niveau des modulateurs, cutoff, position de table |
| `pressure` | la pression pendant la tenue, par note | vibrato par `routeN.depth`, cutoff, position de matrice |
| `key` | la place sur le clavier | calmer la FM dans l'aigu, ouvrir un filtre, écarter le panoramique |
| `wheel`, `bend` | les molettes, communes à toutes les voix | profondeur d'un vibrato, `voice.pitch` |
| `macroN` | une valeur du patch, commune à toutes les voix | regrouper plusieurs routes sous un seul réglage |

## Ce qui glisse, ce qui saute

La modulation est calculée 750 fois par seconde. Entre deux valeurs :

| Destination | Comportement |
|---|---|
| niveaux, panoramiques, `amp.level`, matrice, cutoffs, doses de `FOLD` / `PD` / `RESO` / `DRIVE` | glissent : aucune marche |
| position en `SPEC`, doses de `STRETCH` / `SMEAR` / `FORMANT` | fondu d'un bloc entre deux timbres |
| hauteur (`voice.pitch`, `opN.ratio`, `opN.detune`, `opN.pitch`) | saute par marches de 1,33 ms, sauf LFO à 20 Hz ou plus |
| temps d'enveloppe (`*.attack`, `.decay`, `.sustain`, `.release`) | lus à la note dans le patch : une route vers eux est sans effet |
| vitesse, fondu et phase d'un LFO | modulables, avec un bloc de retard |
| case d'effet (`fxN.value`) et réglage de page d'un effet (`fx.dist.freq`, `fx.noise.level`...) | une valeur pour toute la partie : une source de voix est lue sur la dernière note jouée, molettes et macros en direct ; la case glisse, le réglage de page est lu sans lissage |

## Recettes de routes

Vibrato ouvert à la molette (une route sur une route) :

```json
"params": { "lfo1.speed": 44, "lfo1.mult": "FIX32" },
"routes": [
  { "source": "lfo1", "dest": "voice.pitch", "depth": 0.0 },
  { "source": "wheel", "dest": "route1.depth", "depth": 0.01 }
]
```

La molette à fond pose la profondeur à 0,01 x 2 = 0,02, soit
0,02 x 48 = 1 demi-ton de chaque côté.

Une macro pour assombrir tout le son (cutoff et FM ensemble) :

```json
"params": { "macro1": 0.0 },
"routes": [
  { "source": "macro1", "dest": "filter1.cutoff", "depth": -0.3 },
  { "source": "macro1", "dest": "op2.level", "depth": -0.6 }
]
```

### Les quatre macros des patchs livrés

Chaque patch de `patches/` (hors `essais/`) arrive avec quatre macros
déjà câblées, pour avoir sous la main les gestes qui servent en live
sans ouvrir une page d'édition. Le principe : **la macro à 0 laisse le
patch tel qu'il est écrit**, et la tourner déplace le son d'une
distance qui s'entend (chaque macro a été mesurée par rendu, macro à 0
puis à 1). Le rôle d'un rang est le même partout, le réglage visé
change avec le patch. La macro 1 va du côté où il reste de la place :
elle ouvre un son sombre, elle referme un son déjà ouvert comme
`lead/supersaw`.

| Macro | Geste | Exemple dans `acid/core` | Exemple dans `pad/brume` | Exemple dans `perc/kick-tribe-rond` |
|---|---|---|---|---|
| 1 | ton | coupure +2,5 octaves | coupure +2,5 octaves | un partiel à l'octave, avant la saturation |
| 2 | mordant | résonance et drive du filtre | résonance | drive de `DIST` |
| 3 | mouvement | enveloppe du filtre plus creusée | les deux routes du LFO vers les positions de table plus profondes | chute de hauteur plus ample |
| 4 | espace ou geste de famille | saturation | réverbe et chorus | montée de +12 demi-tons |

- Tant que les macros n'ont ni page ni commande MIDI, on les essaie en
  écrivant leur valeur dans le patch (`"macro3": 1.0`) ou depuis le
  module `MOD` de la fenêtre.
- `bass/wobble` et `fx/sirene` gardent leur macro 1 d'origine, à 0,5.
- La convention entière et le tableau par famille : SPEC.md,
  « Macros des patchs livrés ».

| But | Routes |
|---|---|
| brillance à la force | `velocity` vers `op2.level` (0.5 à 0.8), niveau à 0 dans le patch |
| chute de hauteur d'attaque | `env2` vers `voice.pitch` (0.25), chute de 0,03 à 0,08 s |
| vibrato retardé | LFO en `FIX32`, `lfoN.fade` à -0.3, vers `voice.pitch` (0.005 à 0.01) |
| panoramique par note | LFO `random` en `HLD` vers `opN.pan` (0.3) |
| FM propre dans l'aigu | `key` vers le niveau des modulateurs (-0.2) |
| timbre différent à chaque note | LFO `random` en `HLD` vers `matrix.position` ou `opN.position` |
| auto-panoramique calé | LFO `triangle`, speed x mult = 128, vers `opN.pan` (0.5) |

Pièges :

- **Un LFO en `FRE` n'est pas commun aux voix** : chaque voix a le
  sien, qui continue d'où il était. Pour un mouvement identique sur
  tout un accord, `TRG` et des notes plaquées ensemble.
- **Une route dont la source vaut 0 au repos ne se voit pas** dans le
  patch : `wheel`, `pressure`, `bend`, une macro à 0. Vérifier la
  source avant de chercher ailleurs.
- **32 routes pour tout le patch**, routes sur route comprises.

## Régler les routes dans l'app

Exemple : faire ouvrir le filtre 1 par le LFO 2, sur la route 3.

1. Flèches jusqu'au module `MOD` (après `STEPS`) : la page `MOD1 1-8`
   montre les routes 1 à 8, une par encodeur. Une route libre laisse sa
   case vide.
2. `Tab` pour passer en `EDIT`, puis `Ctrl` + `E` (encodeur 3 vers le
   haut) : la source défile, s'arrêter sur `LFO2`. La route naît vers
   `op1.level`, à une profondeur de 0 : elle ne fait encore rien.
3. `Ctrl` + `Alt` + `E` : le module de la destination défile (`OP1`,
   `OP2`... `FILTER1`), chaque module s'ouvre sur son premier réglage,
   ici `CUT`. `Alt` + `E` seul passe au réglage voisin du même module
   (`RES`, `MRPH`...).
4. `E` sans touche, note tenue à la barre d'espace : la profondeur
   monte, la barre sort du milieu vers la droite, le filtre bouge.
5. `Cmd` + `S` : la route est écrite en troisième place de `routes`.

![Page MOD1 du patch larsen](img/19-icone-page-mod.svg)

Une case se lit de haut en bas : la source, le module puis le réglage
de la destination, la barre de profondeur (à droite du milieu si elle
est positive, à gauche si elle est négative), et dessous le rang de la
route et la profondeur de -64 à 63.

| Geste | Effet |
|---|---|
| encodeur | profondeur, de -1 à 1 ; `Maj` : 8 fois plus fin |
| `Ctrl` + encodeur | source : `NONE`, `ENV1` à `ENV3`, `LFO1` à `LFO4`, `OP1.ENV` à `OP4.ENV`, `AMP.ENV`, `VELOCITY`, `PRESSURE`, `KEY`, `WHEEL`, `BEND`, `MACRO1` à `MACRO8` |
| `Alt` + encodeur | réglage voisin dans le module de la destination |
| `Ctrl` + `Alt` + encodeur | premier réglage du module voisin |

- **Les 32 routes ont une place fixe** : quatre pages, `MOD1` à `MOD4`,
  flèches haut et bas. Retirer une route ne décale pas les suivantes ;
  le fichier écrit `null` à sa place.
- **Retirer une route** : ramener sa source à `NONE`, tout en bas de la
  liste. Sa destination et sa profondeur sont oubliées.
- **Modules de destination**, dans l'ordre : `OP1` à `OP4`, `SRC`,
  `MATRIX`, `FILTER1`, `FILTER2`, `RESO`, `AMP`, `ENV1` à `ENV3`, `LFO1`
  à `LFO4`, `ROUTE` (la profondeur d'une autre route), `FX`, `MACRO`,
  `VOICE`, `ACCENT`. Les deux bouts sont des butées.
- **Ce qui n'est pas proposé** : les réglages à choix, les durées
  d'enveloppe (une route vers elles est sans effet), la profondeur de
  la route elle-même, et les cases que le modèle de la source ne nomme
  pas. Une route écrite à la main vers une durée reste affichée et
  jouée.
- **Un cran tous les 64 pas** pour la source et la destination, comme
  pour un réglage à choix ; la profondeur suit la course d'un réglage
  continu.
- **Sur le module `MOD`, `Alt` tenue ne coupe pas l'édition** ; partout
  ailleurs elle la coupe, et `Alt` + flèches change toujours de patch.

## Le LFO à pas

Exemple, patch `exp/carillon` : `"steps": { "lfo1": [0, 7, 12, 3, 10, 7, 15, 12] }`,
`lfo1.shape` à `step`, `lfo1.speed` 8 x `BPM16`, une route de `lfo1`
vers `op1.pitch` à 0,5. Une touche tenue joue huit croches par mesure :
la note, sa quinte, son octave, sa tierce mineure...

En forme `step`, le LFO ne dessine pas une courbe : il lit une liste de
valeurs écrite dans le patch et tient chacune le même temps. C'est un
petit séquenceur par voix, qui tourne tant que la note est tenue.

- **La liste** : objet `"steps"` du patch, une liste par LFO (`lfo1` à
  `lfo4`), 1 à 64 pas. Un LFO en `step` sans liste rend 0.
- **Un pas s'écrit en demi-tons**, de -24 à 24. Le LFO sort pas / 24.
- **Hauteurs justes** : une route de profondeur 0,5 vers `voice.pitch`
  ou `opN.pitch` (plage 48) rend exactement le pas en demi-tons :
  pas / 24 x 0,5 x 48. C'est le SemiLock de l'Hydrasynth.
- **Vers une autre destination**, 24 vaut la pleine course du LFO :
  un pas de 12 vers `opN.pan` à 0,5 place le son à mi-chemin à droite.
- **Un cycle = toute la liste.** `speed` x `mult` = 128 joue la liste en
  une mesure : 16 pas donnent des doubles-croches, 8 pas des croches.
  Changer le nombre de pas change la durée d'un pas, pas celle du cycle.
- **Pas de fondu entre deux pas** : la valeur saute. Vers une hauteur,
  le saut est net ; vers un niveau ou un panoramique, il glisse sur un
  bloc comme toute modulation.
- **Les modes** s'appliquent tels quels : `TRG` repart du premier pas à
  chaque note, `FRE` laisse chaque voix où elle en était, `ONE` joue la
  liste une fois et tient le dernier pas, `HLD` tire un pas à la note.
- **Plusieurs séquences sur une touche** : un LFO à pas par opérateur,
  chacun vers son `opN.pitch`, avec des longueurs et des vitesses
  différentes.

### Régler les pas dans l'app

Exemple : donner 12 pas au LFO 2 et monter le deuxième d'une quinte.

1. Page `LFO2` : mettre `WAVE` sur `step`. Une page de plus apparaît
   derrière elle, `LFO2B` : flèche bas, puis monter `LEN` (encodeur 1)
   à 12. De retour sur `LFO2`, la vignette `WAVE` dessine les 12
   paliers, tous à zéro.
2. Flèche droite : le module `STEPS` montre la page `STEP2 1-8`, un pas
   par encodeur.
3. Monter l'encodeur 2 de sept crans : la case écrit `+7`, la barre
   monte au-dessus de la ligne du zéro.
4. Flèche bas : `STEP2 9-16`. Les cases 13 à 16 sont vides (`--`),
   la liste s'arrête à 12.
5. `Cmd` + `S` : la liste est écrite dans l'objet `"steps"` du patch.

- **`LEN`** : sur la page `LFOnB`, qui n'existe que pour un LFO en
  forme `step` (les 8 cases de la page `LFOn` sont prises). Nombre de
  pas, 1 à 64, un cran par pas. Un pas ajouté
  vaut 0. Raccourcir la liste ne jette pas les valeurs : la rallonger
  dans la même session les retrouve. Le fichier n'écrit que les pas
  comptés.
- **Le module `STEPS`** ne montre que les LFO en forme `step`, 8 pas
  par page, dans l'ordre des LFO. Sans LFO en `step`, sa page est vide.
- **Un cran = un demi-ton.** `Maj` tenue : un centième de demi-ton, pour
  un désaccord voulu ou une destination qui n'est pas une hauteur. Un
  cran sans `Maj` repart du demi-ton entier le plus proche.
- **En jeu**, note tenue, la vignette du pas que le LFO joue est
  inversée, et un pas réglé s'entend aussitôt.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `envN.attack`, `.decay`, `.sustain`, `.release` (N de 1 à 3) | enveloppes libres | comme ci-dessus | 0.001, 0.2, 0, 0.05 |
| `env1.delay` | retard de l'enveloppe 1 avant son attaque, en secondes (case `DEL` de la page 2 du filtre 1, note « Filtres ») | 0 à 10 | 0 |
| `env1.reset` | reprise de l'enveloppe 1 sur une voix qui sonne (case `RSET`, note « Filtres ») | `OFF`, `ON` | `OFF` |
| `lfoN.speed` (N de 1 à 4) | vitesse du LFO, multipliée par `mult` | -64 à 63 | 32 |
| `lfoN.mult` | multiplicateur, calé (`BPM`) ou fixe (`FIX`) | `BPM1` à `BPM2K`, `FIX1` à `FIX2K` | `BPM16` |
| `lfoN.shape` | forme | `sine`, `triangle`, `ramp`, `saw`, `square`, `random`, `step` | `sine` |
| `lfoN.mode` | comportement à la note | `FRE`, `TRG`, `HLD`, `ONE`, `HLF` | `FRE` |
| `lfoN.fade` | fondu, entrant si négatif | -1 à 1 | 0 |
| `lfoN.phase` | phase de départ | 0 à 1 | 0 |
| `macro1` à `macro8` | valeur d'une macro | 0 à 1 | 0 |
| `routeN.depth` (N de 1 à 32) | profondeur d'une route | -1 à 1 | 0 |
