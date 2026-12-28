# Effets

Un effet transforme un son déjà fabriqué : il le salit, le filtre,
l'épaissit, lui ajoute un souffle. Sur une table de mixage, c'est la
pédale ou le rack branché après l'instrument. Ici les effets viennent
après les voix : toutes les notes jouées sont d'abord additionnées,
puis cette somme passe dans une chaîne d'effets, la même pour toutes
les notes. Un filtre de voix suit chaque note ; un effet traite
l'accord entier.

Les effets sont ceux de `miss-track` (la boîte de transition), rangés
de la même manière : **8 cases, une case tient un paramètre d'effet et
sa valeur**. Exemple, une basse salie dont on retire l'extrême grave :

```json
"fx1.type": "LOFI", "fx1.value": 0.35,
"fx2.type": "KILL", "fx2.value": 0.3
```

Trajet : somme des voix, puis les cases dans l'ordre, puis `GAIN`, puis
les envois au bus delay / réverbe (voir « Bus : delay et réverbe »),
puis le limiteur de sortie. Tout cela tourne à 48 kHz, après le retour du
suréchantillonnage.

## Une case, un paramètre

- `fxN.type` choisit le paramètre que tient la case `N` (1 à 8), `OFF`
  par défaut. `fxN.value` est sa valeur : de 0 à 1, et de -1 à 1 pour
  `FILT`, `GAIN` et `LFO`, dont le neutre est au centre.
- **Principal et second.** `COMB` met le peigne en circuit et dose sa
  résonance ; `COMB2` règle sa note. Le principal donne à l'effet sa
  place dans la chaîne ; le second ne fait que le régler. Un second sans
  son principal ne fait rien. Un principal sans son second marche, avec
  le réglage par défaut du second.
- **L'ordre des cases est l'ordre de la chaîne.** `LOFI` en case 1 et
  `FILT` en case 2 : la saturation est filtrée. L'inverse : le filtre
  est saturé, l'aigu revient.
- **Un effet une seule fois.** Le même paramètre dans deux cases : la
  première compte, l'autre est ignorée.
- Une valeur à 0 met l'effet hors circuit : le son le traverse intact,
  échantillon par échantillon.
- Une valeur qui change glisse en 15 ms environ, sans clic. Les seconds
  à crans (`COMB2`, `NOISE2`, `DIST2`, `GATE2`, `FLNG2`, `LFO2`) sautent d'un
  cran à l'autre.

Sur les écrans, la page `FX` montre les 8 cases, chacune avec le dessin
de l'effet qu'elle porte et son nom ; une case libre est un cadre
pointillé. Ici le patch `fx-souffle`, puis le patch `fx-dist` :

![Page FX du patch fx-souffle](img/18b-icone-page-fx-souffle.svg)

![Page FX du patch fx-dist](img/18b-icone-page-fx.svg)

## Poser un effet dans la fenêtre

Un patch neuf a ses 8 cases sur `OFF`. Pour en remplir une au clavier
du Mac, en mode `EDIT` (`Tab` bascule entre `PLAY` et `EDIT`) :

1. Flèche droite jusqu'au module `FX`. Les écrans montrent 8 cases,
   `FX1` à `FX8`, chacune sur un encodeur : `A Z E R` pour les cases 1
   à 4, `T Y U I` pour les cases 5 à 8.
2. **Choisir l'effet** : tenir `Ctrl` et tourner l'encodeur de la case.
   `Ctrl` + `A` fait défiler les effets de la case 1 vers l'avant
   (`FILT`, `KILL`, `LOFI`, `COMB`…), `Ctrl` + `Q` vers l'arrière, un
   effet par cran. Le nom de l'effet s'écrit sous la case, et au
   bandeau pendant qu'on tourne (`FX1 LOFI`).
3. **Doser** : relâcher `Ctrl`, tourner le même encodeur. `A` monte la
   valeur, `Q` la baisse, `Maj` tenue pour le réglage fin.
4. **Retirer l'effet** : `Ctrl` + `Q` jusqu'à `OFF`.
5. Flèche bas : les pages `FX2` et `FXDIST` portent les réglages hors
   case (résonance de `FILT`, bruit, réinjection du flanger, filtre et
   biais de `DIST`).
6. `Cmd` + `S` garde les cases dans le patch.

L'ordre des cases est l'ordre du traitement : la case 1 passe avant la
case 2. Pour un delay ou une réverbe, poser `DLY` ou `REV` dans une
case : sa valeur est l'envoi au bus, réglé dans le module `BUS`.

## Poser un effet depuis la MK2

Le geste est le même, le bouton CONTROL tenu à la place de `Ctrl`
(`mr-brain` v0.87.0 ou plus, codé le 2026-12-28, pas encore essayé sur
la machine) :

1. SCENE, puis le bouton d'écran 8 : la page `FX`, ses 8 cases sur les
   8 encodeurs.
2. **Choisir l'effet** : tenir CONTROL et tourner l'encodeur de la
   case, un effet par cran, 16 crans par tour. Vers la droite : `FILT`,
   `KILL`, `LOFI`, `COMB`… Le nom s'écrit sous la case, sur l'écran de
   la MK2 comme dans la fenêtre.
3. **Doser** : relâcher CONTROL, tourner le même encodeur ; SHIFT tenu
   pour le réglage fin.
4. **Retirer l'effet** : CONTROL tenu, vers la gauche jusqu'à `OFF`.
5. BROWSE ◀ ▶ : les pages `FX2` et `FXDIST`.

L'effet posé vit dans le patch en cours ; pour le garder, `Cmd` + `S`
au clavier du Mac. Changer de patch sans sauver le perd.

## Les effets

| `fxN.type` | Ce qu'il fait | Valeur |
|---|---|---|
| `FILT` | filtre 12 dB sur toute la partie | négatif : passe-bas de 20 kHz à 80 Hz ; positif : passe-haut de 20 Hz à 8 kHz |
| `KILL` | coupe-bas 24 dB, pour laisser la place au kick | de 20 à 250 Hz |
| `LOFI` | saturation, puis destruction | jusqu'à 0.5 : saturation chaude ; au-delà : écrêtage, bits de 12 à 4, cadence jusqu'à 4 kHz |
| `COMB` | peigne accordé : une note métallique sonne dans le son | résonance du peigne |
| `COMB2` | note du peigne | 37 crans, du do 2 au do 5 par demi-tons |
| `CHOR` | chorus : deux voix retardées par canal, le grave reste sec | part des voix et profondeur |
| `CHOR2` | vitesse du chorus | de 0.1 à 5 Hz |
| `NOISE` | souffle ajouté au son | position de la variation (niveau, ou balayage du filtre) |
| `NOISE2` | forme du souffle | 8 crans : `WHT`, `PNK`, `UP`, `DOWN`, `HP`, `BP`, `CRSH`, `DUST` |
| `DIST` | saturation à 12 types (voir « La saturation `DIST` ») | drive : gain d'entrée de 0 à +36 dB |
| `DIST2` | type de la saturation | 12 crans, de `TUBE` à `STOMP` |
| `GATE` | porte calée sur la clock : le son est haché en rythme | profondeur de la fermeture (1 : silence entre deux ouvertures) |
| `GATE2` | division de la porte | 5 crans : `1/4`, `3/16`, `1/8`, `1/8T`, `1/16` de mesure |
| `DROP` | trous : des doubles croches entières sont coupées | part de trous, jusqu'à 90 % |
| `FLNG` | flanger dont le balayage suit la clock | part du son retardé (jusqu'à 50 %) et réinjection |
| `FLNG2` | durée d'un aller-retour du balayage | 6 crans : 8, 4, 2, 1 mesures, 1/2, 1/4 de mesure |
| `LFO` | fait aller et venir la valeur de la case placée juste avant lui, sur la clock | profondeur, de -1 à 1 : à fond, la moitié de la course de la cible de chaque côté |
| `LFO2` | période du LFO | 8 crans : 8, 4, 2, 1 mesures, 1/2, 1/4, 1/8, 1/16 de mesure |
| `GAIN` | niveau de la partie, après les effets | de -12 à +12 dB |
| `DLY` | envoi au delay du bus | niveau de l'envoi |
| `REV` | envoi à la réverbe du bus | niveau de l'envoi |

`DLY` et `REV` ne sont pas des inserts : leur case ne compte pas dans
l'ordre de la chaîne, l'envoi est pris après `GAIN`. Le delay et la
réverbe eux-mêmes se règlent dans le bus.

Valeur d'un cran : (rang + 0,5) / nombre de crans. `COMB2` au la 2 (9
demi-tons au-dessus du do 2) : 9,5 / 37 = 0.257. `NOISE2` sur `PNK`
(rang 1) : 1,5 / 8 = 0.19.

Les formes de `NOISE` :

| Forme | Ce qu'on entend quand `NOISE` monte |
|---|---|
| `WHT`, `PNK` | bruit blanc ou rose, de plus en plus fort |
| `UP` | passe-bas qui s'ouvre de 200 Hz à 12 kHz : une montée |
| `DOWN` | passe-bas qui se referme : une descente |
| `HP` | passe-haut qui descend de 12 kHz à 200 Hz |
| `BP` | bande étroite qui monte de 200 Hz à 8 kHz : un sifflement |
| `CRSH` | bruit en paliers de plus en plus courts |
| `DUST` | claquements de plus en plus serrés |

Pour une montée, il faut faire bouger `NOISE` : à valeur fixe, le
souffle est immobile.

## Les effets calés sur la clock

`GATE`, `DROP` et `FLNG` suivent la position de la clock : un compte de
tics (24 par noire) qui part de 0 au Start de la machine maître. Exemple,
un accord haché à la double croche :

```json
"fx1.type": "GATE",  "fx1.value": 1.0,
"fx2.type": "GATE2", "fx2.value": 0.9
```

`GATE2` à 0.9 : cran 4 sur 5 (`1/16`), (4 + 0,5) / 5 = 0,9.

- **`GATE`** ouvre sur le premier quart de chaque division et ferme sur
  le reste. En `1/4` à 160 BPM : 94 ms de son au début de chaque noire,
  281 ms de creux. Sa valeur règle la profondeur du creux : à 0.5 le son
  baisse de moitié, à 1 il se tait. Les bords sont adoucis (5 ms).
- **`DROP`** tire un motif de 16 doubles croches et coupe celles dont le
  tirage tombe sous sa valeur. Monter la valeur ajoute des trous sans
  déplacer ceux qui y sont déjà. Le motif se répète à chaque mesure ; il
  est le même à chaque lancement.
- **`FLNG`** retarde le son de 6 ms à 0,3 ms et le mêle au direct : un
  peigne qui monte puis redescend. Le balayage part du retard long au
  Start et fait un aller-retour dans la durée choisie par `FLNG2`.
  `fx.flng.feedback` règle la réinjection quand l'effet est à fond : plus
  elle est forte, plus le peigne siffle.

D'où vient la position :

- **Avec une clock MIDI** (DT2 choisie comme entrée) : le Start remet la
  position à 0, chaque top la recale. La porte tombe donc sur les temps
  de la machine.
- **Clock prise en route**, sans Start : les effets suivent le tempo
  mais le début de mesure est arbitraire jusqu'au prochain Start.
- **Sans clock** : la position court à 120 BPM depuis le lancement de
  l'app. Les effets marchent, sans lien avec quoi que ce soit.
- **Dans l'outil de rendu** : la position part de 0 avec la phrase, à
  160 BPM.

## La saturation `DIST`

`LOFI` salit d'une seule manière. `DIST` est une vraie boîte à
saturations : 12 formes, un drive, un filtre placé avant ou après, un
biais et un mélange avec le son direct. Exemple, une basse repliée en
sinus, dont on retire l'aigu après coup, mêlée à moitié au son direct :

```json
"fx1.type": "DIST",  "fx1.value": 0.6,
"fx2.type": "DIST2", "fx2.value": 0.54,
"fx.dist.filter": "POST", "fx.dist.freq": 3000, "fx.dist.mix": 0.5
```

`DIST2` à 0.54 : cran 6 sur 12 (`SIN FOLD`), (6 + 0,5) / 12 = 0,54.

Trajet dans l'insert : filtre s'il est `PRE`, drive et biais, forme du
type, niveau compensé, mélange avec le son direct, filtre s'il est
`POST`.

| Cran | `DIST2` | Type | Ce qu'on entend |
|---|---|---|---|
| 0 | 0.04 | `TUBE` | chaud, harmoniques pairs : l'alternance négative est moins poussée |
| 1 | 0.13 | `SOFT` | écrêtage doux, symétrique |
| 2 | 0.21 | `HARD` | écrêtage dur, plus aigre |
| 3 | 0.29 | `DIODE` | mordant, très asymétrique |
| 4 | 0.38 | `OVDR` | pédale d'overdrive : le grave reste propre, l'aigu est adouci |
| 5 | 0.46 | `LIN FOLD` | repli en triangle : ce qui dépasse est renvoyé vers 0, aigu riche |
| 6 | 0.54 | `SIN FOLD` | repli en sinus, plus rond |
| 7 | 0.63 | `ASYM` | doux en haut, dur en bas |
| 8 | 0.71 | `RECT` | le drive fond vers le signal redressé : l'octave au-dessus apparaît |
| 9 | 0.79 | `ZERO SQ` | le drive fond vers un carré au niveau du son : creux, nasal |
| 10 | 0.88 | `SIN SHP` | les harmoniques tournent quand le drive monte |
| 11 | 0.96 | `STOMP` | fuzz : gain fort, écrêtage asymétrique, médium creusé |

- **Le drive** va de 0 à +36 dB en parts égales de dB (de +12 à +30 dB
  pour les deux replis, qui ne font rien tant que le son ne dépasse
  pas 1 ; jusqu'à +12 dB pour `RECT`). À 0, l'effet est hors circuit. Le
  niveau de sortie est compensé : monter le drive change le timbre
  plus que le volume.
- **Le filtre** (`fx.dist.filter`) est un 12 dB, passe-bas, passe-bande
  ou passe-haut (`fx.dist.shape`). `PRE` choisit ce qui est saturé : un
  passe-haut à 150 Hz avant la forme garde un fuzz lisible, le grave ne
  module plus le reste. `POST` retire ce que la saturation a créé : un
  passe-bas à 3 kHz ôte l'aigreur. Le filtre n'est en circuit qu'avec
  la saturation.
- **Le biais** (`fx.dist.bias`) décale le signal avant la forme : les
  deux alternances ne sont plus écrêtées de la même façon, des
  harmoniques pairs apparaissent. Le continu ajouté est retiré en
  sortie.
- **Le mélange** (`fx.dist.mix`) rend une part du son direct. Les deux
  sons sont alignés : pas de peigne à mi-course.

Les réglages de `DIST` hors case ont leur page, `FXDIST` :

![Page FXDIST du patch fx-dist](img/18b-icone-page-dist.svg)

Dans la case `DIST`, la courbe dit ce que la saturation fait au son :
l'entrée de gauche à droite, la sortie de bas en haut. Une diagonale
pointillée : hors circuit. Le type choisi par `DIST2` s'écrit dessous.

Sur la page `FXDIST`, la distorsion est à gauche : `BIAS` en première
case, `MIX` en dernière. Son filtre est à droite : `FLT` et `SHP`
écrivent leur valeur sur une pilule (`OFF`, `PRE` ou `POST` ; `LP`,
`BP` ou `HP`), puis `FREQ` et `RES` partagent la courbe du filtre
(passe-bas, passe-bande ou passe-haut selon `SHP`), en pointillé quand
`FLT` est sur `OFF`.

## Le limiteur de sortie

Après les effets, un limiteur tient la sortie sous le plein niveau. Il
est toujours en circuit. Tant que le son reste dessous, il ne fait
rien : la sortie est la même au bit près. Quand une crête dépasse, il
baisse le gain d'un coup, puis le laisse remonter lentement (1 dB en
1,1 s) : la première crête sort aplatie, les suivantes passent entières
mais plus bas.

Conséquence : 16 voix tenues au niveau par défaut dépassent le plein
niveau et font baisser tout le son de plusieurs dB, pendant plusieurs
secondes. Ce n'est plus un écrêtage, c'est un volume qui plonge. Le
remède est dans le patch : `amp.level` plus bas, ou `GAIN` négatif.

## Pièges

- **`LOFI` dépend du niveau qui entre.** Une note seule sature peu, un
  accord sature beaucoup. Placer `GAIN` ne change rien à cela : il agit
  toujours après les effets. Baisser `amp.level` adoucit la saturation.
- **`COMB` à fond siffle longtemps** : sa résonance monte à 97 %. La
  note du peigne ne suit pas les notes jouées.
- **`FILT` s'ajoute aux filtres de voix**, il ne les remplace pas : il
  n'a ni enveloppe ni suivi de clavier.
- **`DIST` retarde la partie** de 35 échantillons (0,73 ms) quand il
  est en circuit : c'est le prix du calcul à 192 kHz. Inaudible seul ;
  à savoir si on aligne la partie sur une autre source.
- **`DIST` dépend du niveau qui entre**, comme `LOFI`. La compensation
  de niveau est réglée sur une note seule : à ce niveau, les 12 types
  sortent à 3 dB près du son sans effet, sur toute la course du drive.
  Un accord plein entre plus fort et sort plus bas (jusqu'à 10 dB de
  moins) : `GAIN` positif après, si besoin.
- **Un repli à fond est fait pour une note, pas pour un accord.**
  `LIN FOLD` ou `SIN FOLD` poussés à 1 replient chaque note plusieurs
  fois, et les notes d'un accord se modulent entre elles : le résultat
  est dense, aigre, sans rapport avec l'accord. Sur un accord, rester
  entre 0.25 et 0.5 ; à fond, garder le repli pour une basse ou une
  ligne à une voix. `SIN FOLD` est plus rond, un passe-bas `POST`
  adoucit.
- **Les types à angles replient au sens du signal** (`HARD`,
  `LIN FOLD`, `ASYM`, `STOMP`) : sur une note très aiguë (plusieurs
  kHz) drive à fond, des fréquences sans rapport avec la note
  apparaissent. Sur un jeu courant, ce repliement reste inaudible
  (mesuré à -54 dB sur un accord aigu).
- **Une route vers un effet suit la dernière note jouée**, pas chaque
  note : les effets traitent toute la partie. Un LFO libre peut sauter
  de phase d'une note à l'autre (voir « Moduler un effet »).
- **`GATE` et `DROP` coupent le son, pas les notes** : une note jouée
  dans un creux ne s'entend qu'à l'ouverture suivante, son attaque est
  perdue. Avec un son percussif, caler le jeu sur la division.
- **La porte laisse passer un quart de la division**, pas la moitié :
  en `1/16` il reste 23 ms de son par double croche à 160 BPM. Baisser
  `GATE` pour garder du son dans les creux.
- **Arrêter la machine maître n'arrête pas les effets** : la position
  continue seule, au tempo mesuré puis à 120 BPM après 2 s sans top.
- **La case `LFO` en case 1 ne fait rien** : il lui faut une case
  occupée juste avant elle. Après `LFO2` ou une case libre, rien non
  plus.

## Moduler un effet

Deux moyens, qui s'ajoutent.

**La case `LFO`.** Elle module la case placée juste avant elle, calée
sur la clock, sans lien avec les notes :

```json
"fx1.type": "FILT", "fx1.value": 0.0,
"fx2.type": "LFO",  "fx2.value": 0.7,
"fx3.type": "LFO2", "fx3.value": 0.44,
"fx.lfo.wave": "TRI"
```

`FILT` va de -1 à 1 : le LFO à 0.7 le promène de -0.7 à 0.7 (0.7 x la
moitié de la course, 2 / 2 = 1), un aller-retour par mesure (`LFO2` à
0.44 : cran 3 sur 8, `1B`). Sur une cible de 0 à 1, la même profondeur
donne 0.35 de chaque côté. La valeur modulée reste dans sa plage.

- `fx.lfo.wave` choisit la forme : `TRI` part du centre et monte ; `SAW`
  descend de haut en bas ; `SQR` tient le haut puis le bas ; `RND` tire
  une valeur par période.
- Une profondeur négative retourne la forme.
- La période part du Start de la clock. Sans clock, elle court à
  120 BPM.
- Un second visé (`COMB2`, `GATE2`) saute de cran en cran.

**Une route vers `fxN.value`.** Comme vers tout réglage continu (voir
« Modulation ») :

```json
"params": { "macro1": 0.7, "fx1.type": "LOFI", "fx2.type": "FILT", "fx2.value": -0.6 },
"routes": [
  { "source": "macro1", "dest": "fx1.value", "depth": 0.3 },
  { "source": "env1",   "dest": "fx2.value", "depth": 0.3 }
]
```

La plage de `fxN.value` vaut 2 : la macro à 0.7 ajoute 0.3 x 0.7 x 2 =
0.42 à `LOFI` ; l'enveloppe 1 ouvre `FILT` de -0.6 à 0 à chaque note.

- Molettes et macros sont lues en direct, même sans note.
- Enveloppes, LFO, vélocité, pression et suivi de clavier sont lus sur
  la dernière note jouée. Quand elle est finie, leur dernière valeur
  est tenue jusqu'à la note suivante.
- La route vise une case, pas un effet : changer `fxN.type` change ce
  qu'elle module.

## Recettes

| But | Réglages |
|---|---|
| basse qui mord sans boue | `LOFI` 0.3 à 0.4, puis `KILL` 0.3 |
| son 8 bits | `LOFI` 0.8, puis `FILT` -0.35 (passe-bas à 2,9 kHz) pour ôter l'aigreur du repliement, `GAIN` -0.3 |
| nappe large | `CHOR` 0.9, `CHOR2` 0.45 |
| accord métallique | `COMB` 0.5, `COMB2` sur la tonique du morceau |
| accord froissé | `DIST` 0.25 à 0.5, `DIST2` 0.46 (`LIN FOLD`) |
| basse repliée, grave gardé | `DIST` 0.6, `DIST2` 0.54 (`SIN FOLD`), `fx.dist.filter` `POST`, `fx.dist.freq` 3000, `fx.dist.mix` 0.5 |
| fuzz lisible | `DIST` 0.5, `DIST2` 0.96 (`STOMP`), `fx.dist.filter` `PRE`, `fx.dist.shape` `HP`, `fx.dist.freq` 150, `GAIN` -0.2 |
| chaleur à harmoniques pairs | `DIST` 0.5, `DIST2` 0.13 (`SOFT`), `fx.dist.bias` 0.4 |
| accord haché à la double croche | `GATE` 1, `GATE2` 0.9 (`1/16`) |
| pompe à la noire, creux à moitié | `GATE` 0.5, `GATE2` 0.1 (`1/4`) |
| nappe trouée | `DROP` 0.4 à 0.6 |
| avion lent sur 2 mesures | `FLNG` 0.9, `FLNG2` 0.42 (`2B`), `fx.flng.feedback` 0.75 |
| téléphone | `FILT` 0.5 (passe-haut), `fx.filt.res` 0.8, `LOFI` 0.3 avant |
| vinyle | `NOISE` 0.4, `NOISE2` sur `DUST`, `fx.noise.level` 0.1 |
| souffle derrière une nappe | `NOISE` 0.7, `NOISE2` sur `UP`, `fx.noise.level` 0.07 |

Quoi écouter (patchs `fx-lofi`, `fx-broyeur`, `fx-filtre`, `fx-chorus`,
`fx-peigne`, `fx-souffle`, chacun rendu avec et sans ses effets) : la
basse garde-t-elle sa note sous `LOFI` ; le chorus élargit-il sans
faire flotter la hauteur ; le peigne sonne-t-il à sa note ; le souffle
couvre-t-il le son ou reste-t-il derrière.

Pour `DIST` (patchs `fx-dist`, `fx-dist-fuzz`, `fx-dist-biais`, et la
même basse rendue dans les 12 types) : chaque type a-t-il un caractère
qu'on reconnaît ; le niveau tient-il d'un type à l'autre ; sur un son
aigu poussé à fond, les types à angles sifflent-ils.

Pour les effets calés (patchs `fx-porte`, `fx-trous`, `fx-flanger`) :
la porte tombe-t-elle sur les doubles croches de la phrase ; les trous
laissent-ils un motif qu'on reconnaît d'une mesure à l'autre ; le
flanger balaie-t-il sans clic et sans gonfler le grave.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `fxN.type` | paramètre d'effet tenu par la case `N` (1 à 8) | `OFF`, `FILT`, `KILL`, `LOFI`, `COMB`, `COMB2`, `CHOR`, `CHOR2`, `NOISE`, `NOISE2`, `GAIN`, `DLY`, `REV`, `DIST`, `DIST2`, `GATE`, `GATE2`, `DROP`, `FLNG`, `FLNG2`, `LFO`, `LFO2` | `OFF` |
| `fxN.value` | valeur de la case `N` ; destination de route | 0 à 1 ; -1 à 1 pour `FILT`, `GAIN` et `LFO` | 0 |
| `fx.filt.res` | résonance de `FILT` | 0 à 1 | 0.2 |
| `fx.noise.level` | niveau du souffle de `NOISE` (1 : -6 dBFS en crête) | 0 à 1 | 0.25 |
| `fx.noise.res` | résonance des filtres de `NOISE` (Q) | 0.5 à 16 | 4 |
| `fx.dist.mix` | part du son saturé (0 : direct seul) | 0 à 1 | 1 |
| `fx.dist.filter` | place du filtre de `DIST` | `OFF`, `PRE`, `POST` | `OFF` |
| `fx.dist.freq` | coupure du filtre, en Hz | 20 à 20 000 | 2 000 |
| `fx.dist.res` | résonance du filtre | 0 à 1 | 0.2 |
| `fx.dist.shape` | forme du filtre | `LP`, `BP`, `HP` | `LP` |
| `fx.dist.bias` | continu ajouté avant la forme | -1 à 1 | 0 |
| `fx.flng.feedback` | réinjection de `FLNG` à fond | 0 à 0.9 | 0.6 |
| `fx.lfo.wave` | forme du LFO de case | `TRI`, `SAW`, `SQR`, `RND` | `TRI` |
