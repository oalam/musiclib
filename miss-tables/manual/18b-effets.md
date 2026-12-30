# Effets

Un effet transforme un son déjà fabriqué : il le salit, le filtre,
l'épaissit, lui ajoute un souffle. Sur une table de mixage, c'est la
pédale ou le rack branché après l'instrument. Ici les effets viennent
après les voix : toutes les notes jouées sont d'abord additionnées,
puis cette somme passe dans une chaîne d'effets, la même pour toutes
les notes. Un filtre de voix suit chaque note ; un effet traite
l'accord entier.

Les effets sont ceux de `miss-track` (la boîte de transition), rangés
de la même manière : **8 cases, une case tient un effet et son
niveau**. C'est le modèle du delay des machines Elektron : un seul
potard dit combien d'effet on met, 0 pour aucun, et les réglages plus
fins vivent sur une page à part, avec des défauts qui sonnent déjà.
Exemple, une basse salie dont on retire l'extrême grave :

```json
"fx1.type": "LOFI", "fx1.value": 0.35,
"fx2.type": "KILL", "fx2.value": 0.3
```

Trajet : somme des voix, puis les cases dans l'ordre, puis `GAIN`, puis
les envois au bus delay / réverbe (voir « Bus : delay et réverbe »),
puis le plafond de sortie. Tout cela tourne à 48 kHz, après le retour du
suréchantillonnage.

## Une case, un effet

- `fxN.type` choisit l'effet que porte la case `N` (1 à 8). Sans lui,
  la case porte l'effet de la chaîne par défaut (ci-dessous), à 0. `fxN.value` est son niveau : de 0 à 1, et de -1 à 1 pour
  `FILT`, `GAIN` et `LFO`, dont le neutre est au centre.
- **Le niveau est le réglage qu'on joue.** Ce n'est pas partout un
  dosage entre son direct et son traité : c'est le geste principal de
  l'effet. Le drive pour `DIST`, la résonance pour `COMB`, la coupure
  pour `FILT`, la profondeur du creux pour `GATE`.
- **Les autres réglages sont sur la page de l'effet** (voir « Les pages
  de réglages ») : la note du peigne, le type de la saturation, la
  division de la porte. Ils ont tous un défaut : un effet posé dans une
  case sonne tout de suite, sans qu'on ouvre sa page.
- **L'ordre des cases est l'ordre de la chaîne.** `LOFI` en case 1 et
  `FILT` en case 2 : la saturation est filtrée. L'inverse : le filtre
  est saturé, l'aigu revient.
- **Un effet une seule fois.** Le même effet dans deux cases : la
  première compte, l'autre est ignorée.
- Un niveau à 0 met l'effet hors circuit : le son le traverse intact,
  échantillon par échantillon.
- Un niveau qui change glisse en 15 ms environ, sans clic. Un réglage
  de page est lu tel quel : un réglage à crans (type, division) saute
  d'un cran à l'autre.

Avant la version 0.79, les réglages les plus courants occupaient
eux-mêmes une case : `COMB2` pour la note du peigne, `DIST2` pour le
type de la saturation, et de même `CHOR2`, `NOISE2`, `GATE2`, `FLNG2`,
`LFO2`. Ces « seconds » n'existent plus. Un ancien patch qui en porte
est encore lu : le second est converti vers son réglage de page, sa
case est libérée, et la sauvegarde réécrit le fichier sous les
nouveaux noms (voir « Écrire un patch », « Anciens patchs »).

Sur les écrans, la page `FX` montre les 8 cases, chacune avec le dessin
de l'effet qu'elle porte et son nom ; une case libre est un cadre
pointillé. Ici le patch `fx-souffle`, puis le patch `fx-dist` :

![Page FX du patch fx-souffle](img/18b-icone-page-fx-souffle.svg)

![Page FX du patch fx-dist](img/18b-icone-page-fx.svg)

## La chaîne par défaut

Exemple : `bass/sub` ne cite aucune case. Sa page `FX` montre `DIST`
`LOFI` `EQ` `CLIP` `CHOR` `DLY` `REV` `GAIN`, toutes à 0 : il sonne
comme sans effet, et tourner l'encodeur de la case 1 le sature
aussitôt, sans avoir à choisir un effet.

| Case | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Effet | `DIST` | `LOFI` | `EQ` | `CLIP` | `CHOR` | `DLY` | `REV` | `GAIN` |

- **Une case à 0 est hors circuit** : le son du patch est le même, à
  l'échantillon près, qu'avec une case vide.
- **Le patch surcharge case par case.** Une case qu'il cite
  (`fxN.type`) porte son effet ; les autres gardent ceux de la chaîne.
- **Un effet ne se pose qu'une fois.** Si le patch met `REV` en case
  1, la case 7 de la chaîne, qui portait `REV`, prend le premier effet
  de la chaîne resté sans case : `DIST`.
- **Il n'y a plus de case vide.** `OFF` n'est plus un choix ; un ancien
  patch qui l'écrit est lu comme s'il ne citait pas la case.
- **Le fichier reste court** : `Cmd` + `S` n'écrit que les cases qui
  jouent (valeur non nulle, avec leur type) ou dont l'effet n'est pas
  celui de la chaîne.

La chaîne se lit dans l'ordre du signal : les inserts d'abord
(`DIST`, `LOFI`, `EQ`, `CLIP`), puis les trois envois au bus (`CHOR`,
`DLY`, `REV`), puis `GAIN`. Pour les envois c'est un rangement, pas un
câblage : ils sont pris après les inserts et après `GAIN`, quelle que
soit leur case, et `CLIP` n'écrête donc jamais les échos ni la
réverbe. Avant l'arrivée d'`EQ` et de `CLIP`, la chaîne était `DIST`
`CHOR` `DLY` `REV` `FILT` `LOFI` `COMB` `GAIN` ; un patch sauvé
entre-temps garde ses cases : une case qui joue écrit toujours son
type. `FILT` n'est plus dans la chaîne : le filtre de chaque note est
sur la page `FILTER`, celui de la saturation sur la page `FX.DIST`, et
`EQ` corrige le timbre de la partie. Il reste utile pour balayer toute
la partie d'un seul potard, passe-bas d'un côté, passe-haut de
l'autre : on le pose alors en changeant le type d'une case. `LOFI`, `COMB` et les autres effets hors
chaîne se posent en changeant le type d'une case.

## Poser un effet dans la fenêtre

Un patch neuf porte la chaîne par défaut. Pour changer l'effet d'une
case au clavier du Mac, en mode `EDIT` (`Tab` bascule entre `PLAY` et
`EDIT`) :

1. Flèche droite jusqu'au module `FX`. Les écrans montrent 8 cases,
   `FX1` à `FX8`, chacune sur un encodeur : `A Z E R` pour les cases 1
   à 4, `T Y U I` pour les cases 5 à 8.
2. **Choisir l'effet** : tenir `Ctrl` et tourner l'encodeur de la case.
   `Ctrl` + `A` fait défiler les effets de la case 1 vers l'avant,
   `Ctrl` + `Q` vers l'arrière, un effet par cran, dans l'ordre `FILT`,
   `KILL`, `LOFI`, `COMB`, `CHOR`, `NOISE`, `GAIN`, `DLY`, `REV`,
   `DIST`, `GATE`, `DROP`, `FLNG`, `LFO`. Les effets déjà posés dans
   une autre case sont sautés. Le nom de l'effet s'écrit sous la case,
   et au bandeau pendant qu'on tourne (`FX1 KILL`).
3. **Doser** : relâcher `Ctrl`, tourner le même encodeur. `A` monte la
   valeur, `Q` la baisse, `Maj` tenue pour le réglage fin.
4. **Mettre l'effet hors circuit** : ramener son niveau à 0. Une case
   ne se vide plus.
5. **Régler l'effet** : touche `X`. La page de réglages du premier
   effet de la chaîne s'affiche ; flèches haut et bas pour passer à
   l'effet suivant (voir « Les pages de réglages »). `X` de nouveau
   revient aux 8 cases.
6. `Cmd` + `S` garde les cases et les réglages dans le patch.

L'ordre des cases est l'ordre du traitement : la case 1 passe avant la
case 2. Pour un delay ou une réverbe, poser `DLY` ou `REV` dans une
case : son niveau est l'envoi au bus ; le delay et la réverbe
eux-mêmes se règlent sur leurs pages `FX.DLY` et `FX.REV`.

## Poser un effet depuis la MK2

Le geste est le même, le bouton CONTROL tenu à la place de `Ctrl`
(`mr-brain` v0.87.0 ou plus, codé le 2026-12-28, pas encore essayé sur
la machine) :

1. SCENE, puis le bouton d'écran 8 : la page `FX`, ses 8 cases sur les
   8 encodeurs.
2. **Choisir l'effet** : tenir CONTROL et tourner l'encodeur de la
   case, un effet par cran, 16 crans par tour ; les effets déjà posés
   ailleurs sont sautés. Le nom s'écrit sous la case, sur l'écran de
   la MK2 comme dans la fenêtre.
3. **Doser** : relâcher CONTROL, tourner le même encodeur ; SHIFT tenu
   pour le réglage fin.
4. **Mettre l'effet hors circuit** : ramener son niveau à 0.
5. **Régler l'effet** : le bouton d'écran 8 une seconde fois ouvre le
   menu des réglages ; BROWSE ◀ ▶ passe d'un effet au suivant ; le
   bouton 8 revient aux 8 cases. Ce second appui tient lieu de
   SHIFT + bouton 8, que `mr-brain` n'envoie pas encore.

L'effet posé vit dans le patch en cours ; pour le garder, `Cmd` + `S`
au clavier du Mac. Changer de patch sans sauver le perd.

## Les pages de réglages

Chaque effet a sa page, 8 cases au plus, où se trouve tout ce que la
case ne règle pas. Ces pages forment un menu à part, qui suit la chaîne
du patch : on n'y voit que les effets qu'on a posés.

Exemple : poser un peigne et l'accorder sur la tonique.

1. Page `FX`, `Ctrl` tenu, l'encodeur 3 jusqu'à `COMB`.
2. `Ctrl` relâché, monter l'encodeur 3 vers 60 : le peigne sonne tout
   de suite, accordé sur fa 2, sa note par défaut.
3. `X` : la page `FX.COMB` s'affiche. Encodeur 1 (`NOTE`) : un cran par
   demi-ton, jusqu'à `A#2`.
4. `Cmd` + `S` écrit dans le patch `"fx3.type": "COMB"`,
   `"fx3.value": 0.47` et `"fx.comb.note": 10`. Un peigne laissé sur
   fa 2 n'écrit pas la troisième ligne.

Ce que le menu montre :

- **Une page par effet posé dans une case**, dans l'ordre des cases.
  `DIST` en case 1, `COMB` en case 3, `DLY` en case 8 : le menu donne
  `FX.DIST`, `FX.COMB`, `FX.DLY`.
- **`KILL`, `LOFI` et `GAIN` n'ont pas de page** : ils n'ont qu'un
  niveau. Le menu les saute.
- **Un effet posé deux fois** n'a qu'une page, à la place de sa
  première case.
- **La page `BUS` vient toujours en dernier** (voir « Bus : delay et
  réverbe »). Une chaîne vide ne montre qu'elle.
- Retirer un effet de la chaîne retire sa page du menu ; ses réglages
  restent dans le patch et reviennent avec lui.

| Page | Écran gauche | Écran droit |
|---|---|---|
| `FX.FILT` | `RES` | |
| `FX.COMB` | `NOTE` `FMAX` | |
| `FX.NOISE` | `TYP` `RES` `LOW` `HIGH` | `RISE` – – `LVL` |
| `FX.DIST` | `TYP` `BIAS` – `MIX` | `FLT` `SHP` `FREQ` `RES` |
| `FX.GATE` | `DIV` `OPEN` `EDGE` | |
| `FX.DROP` | `MAX` `EDGE` | |
| `FX.FLNG` | `RATE` `FBK` `LONG` `SHRT` | `FHPF` – – `MIX` |
| `FX.LFO` | `RATE` `WAVE` `RCH` | |
| `FX.DLY` | `TIME` `X` `WID` `FDBK` | `HPF` `LPF` `REV` `VOL` |
| `FX.REV` | `PRE` `DEC` `FREQ` `GAIN` | `HPF` `LPF` – `VOL` |
| `FX.CHOR` | `DEP` `SPD` `HPF` `WID` | `DEL` `REV` – `VOL` |
| `FX.EQ` | `LO.F` `LO.G` `MD.F` `MD.G` | `MD.Q` `HI.F` `HI.G` `GAIN` |
| `FX.CLIP` | `THR` `KNEE` `SHP` `ASYM` | – – `MIX` `GAIN` |
| `BUS` | `RISE` `DRV` | – – – `CEIL` |

Les pages du delay, de la réverbe et du chorus reprennent case pour
case celles des machines Elektron. Ces trois effets sont des envois
communs aux deux parties : leurs réglages sont ceux du bus (voir
« Bus »).

La page du souffle, patch `fx-souffle`, et celle de la porte, patch
`fx-porte` :

![Page FX.NOISE du patch fx-souffle](img/18b-icone-page-noise.svg)

![Page FX.GATE du patch fx-porte](img/18b-icone-page-gate.svg)

**Lire les dessins.** Les réglages repris d'une ancienne case gardent
leur vignette : la réglette de `NOTE`, le nuage de `TYP` du souffle, la
courbe de `TYP` de la saturation, l'onde de `SPD`. Les autres portent
un pictogramme du vocabulaire du Digitone, le même dessin pour la même
idée d'une page à l'autre :

| Dessin | Ce qu'il dit | Cases |
|---|---|---|
| losanges emboîtés | une réinjection, de plus en plus nombreux | `FDBK`, `FBK`, `FMAX` |
| bosse qui se déplace | une fréquence, du grave à gauche à l'aigu à droite | `LOW`, `HIGH`, `FHPF`, `LO.F`, `MD.F`, `HI.F` |
| bosse qui s'élargit | une résonance ou une ouverture | `RES`, `OPEN`, `KNEE`, `MD.Q` |
| curseur entre deux bornes | un dosage entre deux sons | `MIX` |
| fader dans son cadre | une quantité | `RISE`, `RCH`, `GAIN` de `CLIP`, `CEIL` ; rempli de points pour `LVL` du souffle |
| curseur autour du milieu | un réglage à deux sens, neutre au centre | `BIAS`, `ASYM`, `LO.G`, `MD.G`, `HI.G`, `GAIN` d'`EQ` |
| pente qui s'allonge | une durée de bord | `EDGE` |
| nuage de points | une densité | `MAX` |
| cadran à aiguille | un réglage sans image propre | `LONG`, `SHRT` |
| nombre dans un cadre ouvert | un cran calé sur la clock | `DIV`, `RATE` |
| mot sur une pilule | un choix court | `WAVE`, `FLT`, `SHP` |

`THR`, sur la page `FX.CLIP`, reprend le dessin de la case `CLIP` : le
sinus écrêté.

**Lire les valeurs.** Sous le dessin, le nom de la case ; la valeur
s'écrit à côté quand elle a une unité : la note du peigne à l'anglaise
(`F2`, `A#2`), les fréquences en Hz, les durées en ms, la montée, les
gains et le seuil de `CLIP` en dB. Les réglages sans unité s'écrivent de 0 à 127 quand on tourne
l'encodeur, comme sur les machines Elektron.

## Les effets

| `fxN.type` | Ce qu'il fait | Niveau de la case | Page |
|---|---|---|---|
| `FILT` | filtre 12 dB sur toute la partie | négatif : passe-bas de 20 kHz à 80 Hz ; positif : passe-haut de 20 Hz à 8 kHz | `FX.FILT` : résonance |
| `KILL` | coupe-bas 24 dB, pour laisser la place au kick | de 20 à 250 Hz | aucune |
| `LOFI` | saturation, puis destruction | jusqu'à 0.5 : saturation chaude ; au-delà : écrêtage, bits de 12 à 4, cadence jusqu'à 4 kHz | aucune |
| `COMB` | peigne accordé : une note métallique sonne dans le son | résonance du peigne | `FX.COMB` : note, du do 2 au do 5, et résonance à fond de course |
| `CHOR` | envoi au chorus du bus, commun aux deux parties : deux voix retardées par canal, ajoutées au son | niveau de l'envoi | `FX.CHOR` : profondeur, vitesse, passe-haut, largeur, envois au delay et à la réverbe, niveau des voix |
| `NOISE` | souffle ajouté au son | position de la variation (niveau, ou balayage du filtre) | `FX.NOISE` : forme, résonance, bornes du balayage, montée, niveau |
| `DIST` | saturation à 12 types (voir « La saturation `DIST` ») | drive : gain d'entrée de 0 à +36 dB | `FX.DIST` : type, biais, mélange, filtre |
| `GATE` | porte calée sur la clock : le son est haché en rythme | profondeur de la fermeture (1 : silence entre deux ouvertures) | `FX.GATE` : division, part ouverte, bords |
| `DROP` | trous : des doubles croches entières sont coupées | part de trous | `FX.DROP` : part de trous à fond de course, bords |
| `FLNG` | flanger dont le balayage suit la clock | part du son retardé et réinjection | `FX.FLNG` : durée du balayage, réinjection, retards, mélange |
| `LFO` | fait aller et venir le niveau de la case placée juste avant lui, sur la clock | profondeur, de -1 à 1 | `FX.LFO` : période, forme, portée |
| `CLIP` | écrêteur : coupe ce qui dépasse un seuil (voir « L'écrêteur `CLIP` ») | le seuil, de 0 dBFS (hors circuit) à -24 dBFS | `FX.CLIP` : coude, forme, asymétrie, mélange, rattrapage |
| `EQ` | égaliseur à trois bandes (voir « L'égaliseur `EQ` ») | dosage de la courbe de la page | `FX.EQ` : fréquence et gain du grave, du médium, de l'aigu, finesse du médium, niveau de sortie |
| `GAIN` | niveau de la partie, après les effets | de -12 à +12 dB | aucune |
| `DLY` | envoi au delay du bus | niveau de l'envoi | `FX.DLY` : temps, ping-pong, largeur, réinjection, filtres, envoi à la réverbe, niveau |
| `REV` | envoi à la réverbe du bus | niveau de l'envoi | `FX.REV` : pré-délai, durée, amorti des aigus, filtres de l'entrée, niveau du retour |

`DLY` et `REV` ne sont pas des inserts : leur case ne compte pas dans
l'ordre de la chaîne, l'envoi est pris après `GAIN`. Leurs pages
règlent le delay et la réverbe du bus, communs aux deux parties.

Un réglage à crans s'écrit par son nom dans le patch :
`"fx.noise.type": "PNK"`, `"fx.gate.div": "1/16"`,
`"fx.dist.type": "SFOLD"`. La note du peigne s'écrit en demi-tons
au-dessus du do 2 : 9 pour le la 2, 12 pour le do 3.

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
"fx1.type": "GATE", "fx1.value": 1.0,
"fx.gate.div": "1/16"
```

- **`GATE`** ouvre au début de chaque division et ferme sur le reste.
  Par défaut la division est `3/16` de mesure (`DIV`) et la porte reste
  ouverte un quart de la division (`OPEN`, 0,25). En `1/4` à 160 BPM,
  une noire dure 60 / 160 = 375 ms : 375 x 0,25 = 94 ms de son, 281 ms
  de creux. Le niveau de la case règle la profondeur du creux : à 0.5
  le son baisse de moitié, à 1 il se tait. `EDGE` lisse les bords : à
  1,5 ms, son défaut, la porte ferme en 5 ms environ, sans clic ; plus
  long, elle respire au lieu de hacher.
- **`DROP`** tire un motif de 16 doubles croches et coupe celles dont le
  tirage tombe sous son niveau. Monter le niveau ajoute des trous sans
  déplacer ceux qui y sont déjà. Le motif se répète à chaque mesure ; il
  est le même à chaque lancement. `MAX` est la part de trous quand la
  case est à fond : 90 % par défaut, il reste toujours un peu de son.
  `EDGE` est le même réglage que celui de la porte : le changer sur une
  page le change sur l'autre.
- **`FLNG`** retarde le son et le mêle au direct : un peigne qui monte
  puis redescend. Le balayage part du retard long au Start (`LONG`,
  6 ms), descend au retard court (`SHRT`, 0,3 ms) et revient, dans la
  durée choisie par `RATE` (4 mesures par défaut). `FBK` règle la
  réinjection quand la case est à fond : plus elle est forte, plus le
  peigne siffle. `FHPF` garde le grave hors de la réinjection (150 Hz) :
  le flanger ne gonfle pas la basse. `MIX` est la part du son retardé à
  fond, la moitié par défaut ; au-delà le direct s'efface et le peigne
  se creuse moins.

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
"fx1.type": "DIST", "fx1.value": 0.6,
"fx.dist.type": "SFOLD",
"fx.dist.filter": "POST", "fx.dist.freq": 3000, "fx.dist.mix": 0.5
```

Trajet dans l'insert : filtre s'il est `PRE`, drive et biais, forme du
type, niveau compensé, mélange avec le son direct, filtre s'il est
`POST`.

| Cran | `fx.dist.type` | Type | Ce qu'on entend |
|---|---|---|---|
| 0 | `TUBE` | `TUBE` | chaud, harmoniques pairs : l'alternance négative est moins poussée |
| 1 | `SOFT` | `SOFT` | écrêtage doux, symétrique |
| 2 | `HARD` | `HARD` | écrêtage dur, plus aigre |
| 3 | `DIODE` | `DIODE` | mordant, très asymétrique |
| 4 | `OVDR` | `OVDR` | pédale d'overdrive : le grave reste propre, l'aigu est adouci |
| 5 | `LFOLD` | `LIN FOLD` | repli en triangle : ce qui dépasse est renvoyé vers 0, aigu riche |
| 6 | `SFOLD` | `SIN FOLD` | repli en sinus, plus rond |
| 7 | `ASYM` | `ASYM` | doux en haut, dur en bas |
| 8 | `RECT` | `RECT` | le drive fond vers le signal redressé : l'octave au-dessus apparaît |
| 9 | `ZSQ` | `ZERO SQ` | le drive fond vers un carré au niveau du son : creux, nasal |
| 10 | `SSHP` | `SIN SHP` | les harmoniques tournent quand le drive monte |
| 11 | `STOMP` | `STOMP` | fuzz : gain fort, écrêtage asymétrique, médium creusé |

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

La deuxième colonne est le nom à écrire dans le patch, celui que
l'écran montre ; la troisième, le nom long du type.

Les réglages de `DIST` ont leur page, `FX.DIST` :

![Page FX.DIST du patch fx-dist](img/18b-icone-page-dist.svg)

Dans la case `DIST`, la courbe dit ce que la saturation fait au son :
l'entrée de gauche à droite, la sortie de bas en haut. Une diagonale
pointillée : hors circuit. Le type s'écrit dessous.

Sur la page `FX.DIST`, la distorsion est à gauche : `TYP` en première
case, avec la même courbe, tracée au drive de la case ; puis `BIAS`,
et `MIX` en dernière. Son filtre est à droite : `FLT` et `SHP`
écrivent leur valeur sur une pilule (`OFF`, `PRE` ou `POST` ; `LP`,
`BP` ou `HP`), puis `FREQ` et `RES` partagent la courbe du filtre
(passe-bas, passe-bande ou passe-haut selon `SHP`), en pointillé quand
`FLT` est sur `OFF`.

## L'écrêteur `CLIP`

Écrêter, c'est couper ce qui dépasse : on fixe une hauteur, et toute
crête plus haute est rabotée à cette hauteur. Le son devient plus
dense (les crêtes ne prennent plus de place) et plus dur (un sommet
plat ajoute des harmoniques). C'est le geste du kick de techno qu'on
« tape dans le clipper » pour le rendre plus fort sans que sa crête
monte.

La différence avec `DIST` : la saturation pousse le son dans une forme
et rattrape le niveau, on règle un caractère. L'écrêteur ne touche
pas ce qui passe sous le seuil et ne rattrape rien : on règle une
hauteur, en dB.

Exemple : un kick dont la crête sort à -3 dBFS, à tenir à -9 dBFS.

1. Page `FX`, monter la case 4 (`CLIP` dans la chaîne par défaut)
   jusqu'à lire `-9.0DB` : c'est le seuil. Le dessin de la case montre
   un sinus dont les sommets s'aplatissent.
2. `X` jusqu'à la page `FX.CLIP`. `THR` est le même réglage que la
   case : les deux bougent ensemble.
3. `KNEE` vers 40 : le sommet s'arrondit, le son est moins dur.
4. `GAIN` vers 32 (+6 dB) : le kick écrêté remonte à -3 dBFS, plus
   dense qu'au départ.

| Case de la page | Ce qu'elle règle | Écriture |
|---|---|---|
| `THR` | le seuil : la valeur de la case d'effet, de 0 (hors circuit) à -24 dBFS, en parts égales de dB (mi-course : -12 dBFS) | en dBFS |
| `KNEE` | le coude : à 0 l'écrêtage est dur, un angle vif ; plus haut, l'arrondi commence sous le seuil (à 64, à la moitié du seuil) | 0 à 127 |
| `SHP` | la forme de l'arrondi : `HARD` rejoint le seuil le plus tôt, `SOFT` plus tard, `TANH` s'en approche sans jamais le toucher | pilule |
| `ASYM` | l'asymétrie : à droite le seuil du bas descend (jusqu'à 12 dB sous celui du haut), à gauche celui du haut ; au milieu les deux sont égaux | -64 à 63 |
| `MIX` | part du son écrêté ; à 0 le son direct seul | 0 à 127 |
| `GAIN` | rattrapage après l'écrêtage, de 0 à +24 dB | en dB |

- **Coude à 0, les trois formes donnent le même son** : `SHP` ne
  s'entend que si `KNEE` est ouvert.
- **Le seuil est une hauteur absolue**, pas une dose : un son faible
  passe sous le seuil sans être touché. Sur un patch qui sort bas,
  il faut descendre la case loin avant d'entendre quoi que ce soit.
- **`ASYM` ajoute du continu** : un son raboté d'un seul côté n'est
  plus centré. Rien ne le retire après `CLIP` ; à doser à l'oreille.
- **Le calcul se fait à 4 fois la cadence**, comme `DIST`, pour que
  les harmoniques de l'angle ne se replient pas dans le grave. En
  circuit, l'effet retarde la partie de 35 échantillons (0,7 ms).
- **Ce n'est pas le plafond de sortie.** Le retour à 48 kHz laisse de
  petits dépassements au-dessus du seuil (jusqu'à 1 dB sur un sommet
  plat). La crête de la sortie est tenue plus loin, par le plafond.

## L'égaliseur `EQ`

Un égaliseur monte ou baisse des zones du spectre : plus de grave,
moins de médium, plus d'air. C'est la tranche de console, avec ses
trois boutons grave, médium, aigu. Ici il agit sur la partie entière,
après les voix, et sert à faire tenir un patch à côté des autres : un
pad dont on retire le bas pour laisser la basse, une basse dont on
creuse le médium.

Trois bandes : une **étagère basse** (tout ce qui est sous `LO.F`
monte ou baisse du même nombre de dB), une **cloche** médium (une
bosse ou un creux autour de `MD.F`, plus ou moins large selon `MD.Q`),
une **étagère haute** (tout ce qui est au-dessus de `HI.F`).

Exemple : retirer le bas d'un pad et lui donner de l'air.

1. Page `FX`, monter la case 3 (`EQ`) à fond : rien ne change encore,
   la courbe de la page est plate par défaut. Le dessin de la case
   montre une ligne droite.
2. `X` jusqu'à la page `FX.EQ`. `LO.F` vers 250 Hz, `LO.G` à -9 dB :
   le bas s'efface, la ligne du dessin plonge à gauche.
3. `HI.F` vers 8 kHz, `HI.G` à +4 dB : la ligne remonte à droite.
4. Revenir à la case 3 et la baisser à mi-course : la courbe est
   jouée à moitié (-4,5 dB en bas, +2 dB en haut). La case est le
   dosage de toute la courbe, c'est elle qu'on tourne en jouant.

| Case de la page | Ce qu'elle règle | Plage | Défaut |
|---|---|---|---|
| `LO.F` | pied de l'étagère basse | 40 à 800 Hz | 120 Hz |
| `LO.G` | gain du grave | -12 à +12 dB | 0 |
| `MD.F` | centre de la cloche | 200 Hz à 8 kHz | 1 kHz |
| `MD.G` | gain de la cloche | -12 à +12 dB | 0 |
| `MD.Q` | finesse de la cloche : 0,3 très large, 8 très étroite | 0,3 à 8 | 0,7 |
| `HI.F` | pied de l'étagère haute | 1,5 à 16 kHz | 6 kHz |
| `HI.G` | gain de l'aigu | -12 à +12 dB | 0 |
| `GAIN` | niveau de sortie de l'effet, pour rattraper ce que la courbe ajoute ou retire | -12 à +12 dB | 0 |

- **La case dose tout** : les quatre gains en dB sont multipliés par
  la valeur de la case. À 0 l'effet est hors circuit, à fond la page
  est jouée entière. Une route ou un CC vers la case fait donc
  apparaître et disparaître la correction.
- **Monter la case ne suffit pas** : tant que les gains de la page
  sont à 0, la courbe est plate. C'est le même piège que la page
  `BUS` sans envoi.
- **Sa place dans la chaîne compte.** Avant `DIST`, l'égaliseur
  choisit ce qui sature ; après, il corrige le résultat. Dans la
  chaîne par défaut il est en case 3, après `DIST` et `LOFI`, avant
  `CLIP`.

## Le plafond de sortie

Tout à la fin, après les deux parties, les échos, la réverbe et
l'overdrive du bus, un plafond tient la crête de la sortie sous une
hauteur réglée : **-6 dBFS par défaut**. C'est un garde-fou pour la
sono : quoi qu'on joue, quel que soit le patch, la sortie de l'app ne
passe pas cette hauteur. Il remplace le limiteur au plein niveau des
versions d'avant.

Exemple : un accord de 16 voix sur `pad/nappe` dépasse -6 dBFS. Le
plafond baisse tout le son juste avant la crête, de ce qu'il faut pour
qu'elle sorte à -6 dBFS, puis laisse le volume remonter lentement
(1 dB en 1,1 s environ). Une note seule, loin sous le plafond, sort
telle quelle.

- **Il ne fait que baisser.** Un son faible n'est pas remonté : ce
  n'est pas un volume automatique. Pour mettre deux patchs à égalité,
  il y a la case `VOL` de la page `AMP` (clé `level` du patch).
- **Il mesure la crête vraie**, celle de l'onde entre deux
  échantillons, pas seulement celle des échantillons : c'est elle que
  le convertisseur de la carte son rend.
- **Il regarde 1 ms en avance** : le gain descend en ligne droite
  avant la crête, il ne claque pas et n'aplatit pas le sommet. Le
  prix : la sortie de l'app est retardée de 54 échantillons (1,1 ms).
- **Sous le plafond, rien ne change** : le gain vaut exactement 1, le
  son sort au bit près, seulement retardé.
- **Il se règle** : case `CEIL` de la page `BUS`, de -12 à 0 dBFS
  (`bus.ceiling`). C'est un réglage du bus : il voyage avec le patch
  qui porte le bus (« Bus », « Où vivent ces réglages »).
- **Le rendu hors ligne ne passe pas par lui.** `miss-tables-render`
  garde le limiteur au plein niveau : les fichiers rendus et les
  niveaux relevés dans ce manuel ne bougent pas.

Conséquence, comme avant mais 6 dB plus tôt : un patch qui tape
souvent le plafond voit son volume plonger pendant plusieurs
secondes. Ce n'est pas un écrêtage, c'est un volume qui baisse. Le
remède est dans le patch : `VOL` ou `amp.level` plus bas, `GAIN`
négatif, ou `CLIP` sur les crêtes.

## Pièges

- **`EQ` monté sans courbe ne fait rien.** Ses gains sont à 0 par
  défaut : la case dose une courbe plate. Régler d'abord la page
  `FX.EQ`.
- **`CLIP` ne s'entend pas sur un son faible.** Son seuil est une
  hauteur en dBFS, pas une dose : sous le seuil, le son passe intact.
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
  occupée juste avant elle. Après une case libre, rien non plus.
- **La case `LFO` ne module que le niveau de sa voisine**, pas ses
  réglages de page. Pour faire bouger la note du peigne ou la coupure
  du filtre de `DIST`, passer par une route (voir « Moduler un
  effet »).
- **`EDGE` est commun à `GATE` et à `DROP`** : un seul réglage, montré
  sur les deux pages.
- **Une page de réglages n'apparaît que si l'effet est dans la
  chaîne.** Pour régler un effet avant de l'entendre, le poser d'abord
  dans une case, niveau à 0.

## Moduler un effet

Deux moyens, qui s'ajoutent.

**La case `LFO`.** Elle module le niveau de la case placée juste avant
elle, calée sur la clock, sans lien avec les notes :

```json
"fx1.type": "FILT", "fx1.value": 0.0,
"fx2.type": "LFO",  "fx2.value": 0.7,
"fx.lfo.rate": "1B", "fx.lfo.wave": "TRI"
```

`FILT` va de -1 à 1, une course de 2. À fond, la case `LFO` déplace sa
cible de la moitié de cette course de chaque côté (`RCH`, 0,5 par
défaut) : 0.7 x 0,5 x 2 = 0,7, le filtre se promène de -0.7 à 0.7, un
aller-retour par mesure (`RATE` sur `1B`). Sur une cible de 0 à 1, la
même profondeur donne 0.7 x 0,5 x 1 = 0,35 de chaque côté. La valeur
modulée reste dans sa plage.

- `RATE` (`fx.lfo.rate`) : la période, 8 crans, de 8 mesures (`8B`) à
  une double croche (`1/16`) ; une mesure par défaut.
- `WAVE` (`fx.lfo.wave`) : `TRI` part du centre et monte ; `SAW`
  descend de haut en bas ; `SQR` tient le haut puis le bas ; `RND` tire
  une valeur par période.
- `RCH` (`fx.lfo.reach`) : la portée à fond, en part de la course de la
  cible. À 1, la case à fond balaie toute la course.
- Une profondeur négative retourne la forme.
- La période part du Start de la clock. Sans clock, elle court à
  120 BPM.

**Une route.** Comme vers tout réglage continu (voir « Modulation »),
vers le niveau d'une case ou vers un réglage de page :

```json
"params": { "macro1": 0.7, "fx1.type": "LOFI", "fx2.type": "FILT", "fx2.value": -0.6,
            "fx3.type": "DIST", "fx3.value": 0.5, "fx.dist.filter": "POST" },
"routes": [
  { "source": "macro1", "dest": "fx1.value", "depth": 0.3 },
  { "source": "env1",   "dest": "fx2.value", "depth": 0.3 },
  { "source": "macro2", "dest": "fx.dist.freq", "depth": 0.5 }
]
```

La plage de `fxN.value` vaut 2 : la macro 1 à 0.7 ajoute 0.3 x 0.7 x 2 =
0.42 à `LOFI` ; l'enveloppe 1 ouvre `FILT` de -0.6 à 0 à chaque note.
La troisième route vise la coupure du filtre de `DIST`, un réglage en
Hz : elle compte en octaves. De 20 Hz à 20 kHz il y a 10 octaves
environ ; la macro 2 à fond monte donc la coupure de 0.5 x 10 = 5
octaves, de 2 kHz jusqu'à la butée de 20 kHz.

- Molettes et macros sont lues en direct, même sans note.
- Enveloppes, LFO, vélocité, pression et suivi de clavier sont lus sur
  la dernière note jouée. Quand elle est finie, leur dernière valeur
  est tenue jusqu'à la note suivante.
- Une route vers une case vise la case, pas l'effet : changer
  `fxN.type` change ce qu'elle module. Une route vers un réglage de
  page vise l'effet, où qu'il soit dans la chaîne.
- **Ce qui se route** : tout réglage de page continu (`fx.comb.note`,
  `fx.dist.freq`, `fx.dist.mix`, `fx.noise.level`,
  `fx.flng.feedback`...). **Ce qui ne se route pas** : les réglages à
  crans (type, division, forme) et ceux du bus (`FX.DLY`, `FX.REV`,
  `FX.CHOR`, `BUS`). La vitesse du chorus se routait jusqu'à la version
  0.78 ; elle ne se route plus, le chorus étant commun.
- Le niveau d'une case glisse sous une route ; un réglage de page est
  lu sans lissage, 750 fois par seconde. Un LFO rapide vers
  `fx.dist.freq` peut faire entendre des marches.
- Sur l'écran d'une route, la destination porte le nom de l'effet :
  `DIST FREQ`, `NOISE RES`, `COMB NOTE`.

## Recettes

| But | Réglages |
|---|---|
| basse qui mord sans boue | `LOFI` 0.3 à 0.4, puis `KILL` 0.3 |
| son 8 bits | `LOFI` 0.8, puis `FILT` -0.35 (passe-bas à 2,9 kHz) pour ôter l'aigreur du repliement, `GAIN` -0.3 |
| nappe large | `CHOR` 0.9, `chorus.speed` 0.6 dans l'objet `"bus"` (page `FX.CHOR`, `SPD`) |
| accord métallique | `COMB` 0.5, `fx.comb.note` sur la tonique du morceau (page `FX.COMB`, `NOTE`) |
| accord froissé | `DIST` 0.25 à 0.5, `fx.dist.type` `LFOLD` |
| basse repliée, grave gardé | `DIST` 0.6, `fx.dist.type` `SFOLD`, `fx.dist.filter` `POST`, `fx.dist.freq` 3000, `fx.dist.mix` 0.5 |
| fuzz lisible | `DIST` 0.5, `fx.dist.type` `STOMP`, `fx.dist.filter` `PRE`, `fx.dist.shape` `HP`, `fx.dist.freq` 150, `GAIN` -0.2 |
| chaleur à harmoniques pairs | `DIST` 0.5, `fx.dist.type` `SOFT`, `fx.dist.bias` 0.4 |
| accord haché à la double croche | `GATE` 1, `fx.gate.div` `1/16` |
| pompe à la noire, creux à moitié | `GATE` 0.5, `fx.gate.div` `1/4` |
| porte qui respire | `GATE` 0.8, `fx.gate.div` `1/8`, `fx.gate.open` 0.5, `fx.gate.edge` 12 |
| nappe trouée | `DROP` 0.4 à 0.6 |
| avion lent sur 2 mesures | `FLNG` 0.9, `fx.flng.rate` `2B`, `fx.flng.feedback` 0.75 |
| téléphone | `FILT` 0.5 (passe-haut), `fx.filt.res` 0.8, `LOFI` 0.3 avant |
| vinyle | `NOISE` 0.4, `fx.noise.type` `DUST`, `fx.noise.level` 0.1 |
| souffle derrière une nappe | `NOISE` 0.7, `fx.noise.type` `UP`, `fx.noise.level` 0.07 |
| montée de souffle qui part plus bas | `NOISE` joué de 0 à 1, `fx.noise.type` `UP`, `fx.noise.low` 80, `fx.noise.high` 16000 |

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
| `fxN.type` | effet porté par la case `N` (1 à 8) | `OFF`, `FILT`, `KILL`, `LOFI`, `COMB`, `CHOR`, `NOISE`, `GAIN`, `DLY`, `REV`, `DIST`, `GATE`, `DROP`, `FLNG`, `LFO`, `CLIP`, `EQ` (`OFF` : ancien patch seulement, lu comme une case non citée) | l'effet de la chaîne par défaut pour cette case |
| `fxN.value` | niveau de la case `N` ; destination de route | 0 à 1 ; -1 à 1 pour `FILT`, `GAIN` et `LFO` | 0 |

Réglages de page. Ils ne s'écrivent dans le patch que s'ils s'écartent
de leur défaut. « Route » : le réglage peut être la destination d'une
route.

| Nom | Page, case | Rôle | Plage | Défaut | Route |
|---|---|---|---|---|---|
| `fx.filt.res` | `FX.FILT` `RES` | résonance de `FILT` | 0 à 1 | 0.2 | oui |
| `fx.comb.note` | `FX.COMB` `NOTE` | note du peigne, en demi-tons au-dessus du do 2 | 0 à 36 | 5 (fa 2) | oui |
| `fx.comb.max` | `FX.COMB` `FMAX` | résonance du peigne quand la case est à fond | 0 à 0.99 | 0.97 | oui |
| `fx.noise.type` | `FX.NOISE` `TYP` | forme du souffle | `WHT`, `PNK`, `UP`, `DOWN`, `HP`, `BP`, `CRSH`, `DUST` | `UP` | non |
| `fx.noise.res` | `FX.NOISE` `RES` | résonance des filtres du souffle (Q) | 0.5 à 16 | 4 | oui |
| `fx.noise.low` | `FX.NOISE` `LOW` | bas de la course de la coupure, en Hz (`UP`, `DOWN`, `HP`, `BP`) | 20 à 2 000 | 200 | oui, en octaves |
| `fx.noise.high` | `FX.NOISE` `HIGH` | haut de la course, en Hz (`UP`, `DOWN`, `HP` ; `BP` s'arrête à 8 kHz) | 1 000 à 20 000 | 12 000 | oui, en octaves |
| `fx.noise.rise` | `FX.NOISE` `RISE` | montée du niveau des formes filtrées le long de la course, en dB | 0 à 36 | 18 | oui |
| `fx.noise.level` | `FX.NOISE` `LVL` | niveau du souffle (1 : -6 dBFS en crête) | 0 à 1 | 0.25 | oui |
| `fx.dist.type` | `FX.DIST` `TYP` | type de la saturation | `TUBE`, `SOFT`, `HARD`, `DIODE`, `OVDR`, `LFOLD`, `SFOLD`, `ASYM`, `RECT`, `ZSQ`, `SSHP`, `STOMP` | `TUBE` | non |
| `fx.dist.bias` | `FX.DIST` `BIAS` | continu ajouté avant la forme | -1 à 1 | 0 | oui |
| `fx.dist.mix` | `FX.DIST` `MIX` | part du son saturé (0 : direct seul) | 0 à 1 | 1 | oui |
| `fx.dist.filter` | `FX.DIST` `FLT` | place du filtre de `DIST` | `OFF`, `PRE`, `POST` | `OFF` | non |
| `fx.dist.shape` | `FX.DIST` `SHP` | forme du filtre | `LP`, `BP`, `HP` | `LP` | non |
| `fx.dist.freq` | `FX.DIST` `FREQ` | coupure du filtre, en Hz | 20 à 20 000 | 2 000 | oui, en octaves |
| `fx.dist.res` | `FX.DIST` `RES` | résonance du filtre | 0 à 1 | 0.2 | oui |
| `fx.gate.div` | `FX.GATE` `DIV` | division de la porte, en part de mesure | `1/4`, `3/16`, `1/8`, `1/8T`, `1/16` | `3/16` | non |
| `fx.gate.open` | `FX.GATE` `OPEN` | part de la division où la porte est ouverte | 0.05 à 0.95 | 0.25 | oui |
| `fx.gate.edge` | `FX.GATE` et `FX.DROP` `EDGE` | lissage des bords, en ms | 0.5 à 20 | 1.5 | oui |
| `fx.drop.max` | `FX.DROP` `MAX` | part de trous quand la case est à fond | 0 à 1 | 0.9 | oui |
| `fx.flng.rate` | `FX.FLNG` `RATE` | durée d'un aller-retour du balayage : 8, 4, 2, 1 mesures, 1/2, 1/4 de mesure | `8B`, `4B`, `2B`, `1B`, `1/2`, `1/4` | `4B` | non |
| `fx.flng.feedback` | `FX.FLNG` `FBK` | réinjection quand la case est à fond | 0 à 0.9 | 0.6 | oui |
| `fx.flng.long` | `FX.FLNG` `LONG` | retard au départ du balayage, en ms ; jamais sous le retard court | 1 à 10 | 6 | oui |
| `fx.flng.short` | `FX.FLNG` `SHRT` | retard à mi-balayage, en ms | 0.1 à 5 | 0.3 | oui |
| `fx.flng.hpf` | `FX.FLNG` `FHPF` | la réinjection ne reprend que ce qui est au-dessus, en Hz | 20 à 2 000 | 150 | oui, en octaves |
| `fx.flng.mix` | `FX.FLNG` `MIX` | part du son retardé quand la case est à fond | 0 à 1 | 0.5 | oui |
| `fx.lfo.rate` | `FX.LFO` `RATE` | période de la case `LFO` : 8, 4, 2, 1 mesures, 1/2 à 1/16 de mesure | `8B`, `4B`, `2B`, `1B`, `1/2`, `1/4`, `1/8`, `1/16` | `1B` | non |
| `fx.lfo.wave` | `FX.LFO` `WAVE` | forme de la case `LFO` | `TRI`, `SAW`, `SQR`, `RND` | `TRI` | non |
| `fx.lfo.reach` | `FX.LFO` `RCH` | portée de la case `LFO` à fond, en part de la course de sa cible | 0 à 1 | 0.5 | oui |
| `fx.clip.knee` | `FX.CLIP` `KNEE` | coude : 0 écrêtage dur, 1 arrondi dès le zéro | 0 à 1 | 0 | oui |
| `fx.clip.shape` | `FX.CLIP` `SHP` | forme de l'arrondi | `HARD`, `SOFT`, `TANH` | `HARD` | non |
| `fx.clip.asym` | `FX.CLIP` `ASYM` | asymétrie : positif, le seuil du bas descend, jusqu'à 12 dB ; négatif, celui du haut | -1 à 1 | 0 | oui |
| `fx.clip.mix` | `FX.CLIP` `MIX` | part du son écrêté (0 : direct seul) | 0 à 1 | 1 | oui |
| `fx.clip.gain` | `FX.CLIP` `GAIN` | rattrapage après l'écrêtage : 0 à 1 pour 0 à +24 dB | 0 à 1 | 0 | oui |
| `fx.eq.low.freq` | `FX.EQ` `LO.F` | pied de l'étagère basse, en Hz | 40 à 800 | 120 | oui, en octaves |
| `fx.eq.low.gain` | `FX.EQ` `LO.G` | gain du grave, en dB | -12 à 12 | 0 | oui |
| `fx.eq.mid.freq` | `FX.EQ` `MD.F` | centre de la cloche, en Hz | 200 à 8 000 | 1 000 | oui, en octaves |
| `fx.eq.mid.gain` | `FX.EQ` `MD.G` | gain de la cloche, en dB | -12 à 12 | 0 | oui |
| `fx.eq.mid.q` | `FX.EQ` `MD.Q` | finesse de la cloche (Q) | 0.3 à 8 | 0.7 | oui, en octaves |
| `fx.eq.high.freq` | `FX.EQ` `HI.F` | pied de l'étagère haute, en Hz | 1 500 à 16 000 | 6 000 | oui, en octaves |
| `fx.eq.high.gain` | `FX.EQ` `HI.G` | gain de l'aigu, en dB | -12 à 12 | 0 | oui |
| `fx.eq.gain` | `FX.EQ` `GAIN` | niveau de sortie de l'effet, en dB | -12 à 12 | 0 | oui |

Le seuil de `CLIP` (`THR`) n'a pas de nom propre : c'est le
`fxN.value` de la case qui porte `CLIP`.

Les réglages du delay et de la réverbe (pages `FX.DLY`, `FX.REV` et
`BUS`) sont dans la note « Bus : delay et réverbe ».
