# Le séquenceur SEQ

Sur la DT2, écrire un pas demande de passer en GRID RECORDING, de
choisir la track, puis de poser le trig sur une des 16 touches : on
écrit une track à la fois, les yeux sur la machine. Le mode `SEQ` met
la même grille sous les pads de la MK2, pour la track sélectionnée :
16 pads, 16 pas, jusqu'à 8 pages. Un pad frappé pose une note sur un
pas, avec la force de la frappe ; un pad tenu pendant qu'on tourne un
encodeur verrouille un réglage sur ce pas, comme un p-lock.

Ce séquenceur n'est ni celui de la DT2, ni `ASEQ` (« Le séquenceur »),
qui fabrique une ligne à partir des notes tenues de l'arpège. Une
séquence `SEQ` est une suite de pas écrits un par un, qui tourne toute
seule, mode `SEQ` ouvert ou non. Elle est tenue par l'app `miss-tables`
sur le Mac : c'est l'app qui compte les pas et qui joue. La MK2 n'en
est que la façade, elle transmet les pads et montre l'état que l'app
lui rend. Sans l'app, le mode ne fait rien.

Il y a 18 séquences : une par track de la DT2 et une par partie du
synthé. Les tracks 13 et 14 montrent les séquences des parties 1 et 2,
que l'app joue elle-même. Les séquences des tracks 1 à 12 et 15 sont
jouées par l'app, qui envoie leurs notes à la DT2 à travers `mr-brain`.
La track 16 n'est pas jouée.

Exemple : app `miss-tables` ouverte, `mr-brain play`, DT2 lancée sur
E03 à 143 BPM. SELECT + pad 5, puis SHIFT + PAD MODE : l'étiquette
passe à `SEQ`, les 16 pads s'allument faiblement en jaune, la couleur
de la track 5, et un pad blanc court de gauche à droite, rangée après
rangée. Pads 13, 15, 9 et 11 frappés (les pas 1, 3, 5 et 7) : quatre
charleys en croches sur le premier demi-temps de la mesure, les pads
restent pleins. Pad 11 tenu, encodeur 6 `REV` monté : le pas 7 seul
part dans la réverbe, son pad s'éclaircit. PAD MODE : retour au
clavier, les charleys continuent.

![SEQ : track 5, page A, tête de lecture au pas 10](img/19b-seq-page.png)

## Ce qu'il faut

| Quoi | Pourquoi |
|---|---|
| l'app `miss-tables` lancée avant `mr-brain play` | elle tient les séquences ; `mr-brain` ouvre son port au lancement |
| la DT2 lancée (`[PLAY]`) | la lecture part au Start de la DT2 ; sans Start, rien ne joue |
| un projet chargé | le fichier des séquences porte le nom du set |

Sans l'app, ou tant qu'elle n'a pas rendu la page demandée, les pads
restent éteints et un appui écrit `SEQ: NO SYNTH`. `mr-brain` redemande
la page toutes les 3 s : lancer l'app après coup suffit.

## Entrer, sortir

| Geste | Effet |
|---|---|
| SHIFT + PAD MODE | entre en `SEQ` ; LED PAD MODE pleine |
| PAD MODE | sort vers le clavier `KEYS` |
| PATTERN, SHIFT + PATTERN, SCENE | sort vers `ARPG`, `ASEQ`, le synthé |
| SELECT + pad n | change de track sans sortir ; la page de la track n est demandée à l'app |
| SHIFT + SCENE, sur la track 13 ou 14 | passe à l'autre partie du synthé (track 14 ou 13), sans sortir |

- **Les séquences jouent en fond.** Sortir de `SEQ` n'arrête rien : une
  séquence se comporte comme une track de la DT2 qui tourne. Pour en
  faire taire une : MUTE + pad de sa track (elle avance en silence et
  reprend à sa place, « Mutes »), ou la vider.
- **GROUP change de sens.** En `SEQ`, GROUP A à H choisit la page de la
  séquence. La banque courante et le recalage du compteur de phrases
  (« Banques et phrases ») ne sont pas accessibles tant qu'on est en
  `SEQ`.
- **Le menu n'a plus ses boutons.** Les boutons d'écran servent aux
  pages du séquenceur (plus bas). L'appui sur l'encodeur maître
  parcourt encore GAMME, TRACK, QUANT, PHRASE et `DIV`.

## Les pads sont les pas

Le pas 1 est en haut à gauche, une rangée par temps. Les numéros
imprimés sur les pads de la MK2 ne sont donc pas ceux des pas :

```
 pas 1  (pad 13)   pas 2  (pad 14)   pas 3  (pad 15)   pas 4  (pad 16)    temps 1
 pas 5  (pad 9)    pas 6  (pad 10)   pas 7  (pad 11)   pas 8  (pad 12)    temps 2
 pas 9  (pad 5)    pas 10 (pad 6)    pas 11 (pad 7)    pas 12 (pad 8)     temps 3
 pas 13 (pad 1)    pas 14 (pad 2)    pas 15 (pad 3)    pas 16 (pad 4)     temps 4
```

Un pas dure une double croche. À 143 BPM : 60 / 143 / 4 = 0,105 s. Une
page fait une mesure : 16 x 0,105 = 1,68 s.

| LED d'un pad | Ce qu'elle dit |
|---|---|
| couleur de la track, faible | pas vide |
| couleur de la track, pleine | un trig |
| couleur éclaircie vers le blanc | un trig qui porte au moins un verrou |
| blanc | le pas en lecture |
| éteint | au-delà de la longueur de la séquence |

## Poser et retirer un trig

| Geste | Effet |
|---|---|
| pad frappé sur un pas vide | pose un trig, à la force de la frappe |
| pad frappé moins de 250 ms sur un trig | le retire |
| pad tenu plus de 250 ms sur un trig | le garde ; la pression la plus forte est écrite dans `AT` |
| pad tenu + encodeur | règle ce pas (pages `TRIG`) ou y pose un verrou |

- **La note du trig** est la dernière note jouée aux pads de la MK2 sur
  cette track : au clavier `KEYS`, au synthé, ou NAVIGATE tenu en
  `SEQ`. Rien de joué : la tonique de la banque à l'octave du clavier,
  celle du pad 1 de `KEYS`. Une track de batterie de la DT2 joue son
  sample quelle que soit la note ; elle ne compte que pour les tracks
  mélodiques et le synthé.
- **NAVIGATE tenu** : les pads redeviennent le clavier de la track, le
  temps de choisir une note. Elle sonne, et devient la note des
  prochains trigs.
- **La frappe part à la fin de la fenêtre de vélocité**
  (`velocity.window_ms`, « Vélocité et pression ») : le trig apparaît
  quelques millisecondes après le contact, pas avant.
- **La pression** des 250 premières millisecondes est ignorée par
  l'app, puis la plus forte est gardée. Elle est rendue à la note comme
  aftertouch à chaque passage.

## Enregistrer en jouant

Les pads de pas posent un trig à la fois. Pour une ligne, il est plus
simple de la jouer : REC change les pads en clavier, et ce qui est
joué pendant que la DT2 tourne s'écrit dans la séquence de la track.
Exemple : track 13, une mesure qui tourne. REC, quatre notes jouées
dont une tenue une noire, REC : les quatre trigs sont sur les pads, la
note tenue dure 4 pas.

| Geste | Effet |
|---|---|
| REC tenu | clavier d'essai : les pads sont le clavier de la track, les notes sonnent, rien ne s'écrit (`REC SEQ try`) |
| REC relâché | arme : LED REC pleine, `REC SEQ` à l'écran droit, ce qui est joué s'écrit |
| pad frappé | la note sonne, et s'écrit au pas le plus proche de la lecture |
| pad tenu | sa durée devient le `LEN` du trig, au relâché |
| plusieurs pads sur le même pas | un accord, 4 notes au plus |
| pad pressé plus fort, tenu | la pression s'écrit en courbe dans le trig (tracks 13 et 14 : rejouée par le synthé) |
| REC | désarme : l'écriture cesse dès l'appui, les pads redeviennent les pas au relâché |

- **Le clavier** est celui de NAVIGATE tenu : gamme et octave de
  `KEYS`.
- **La note va au pas le plus proche**, sans micro-décalage : rejouée,
  elle tombe sur la grille. GRID (la quantize de la MK2) ne change que
  la note entendue en jouant, pas le pas écrit.
- **Rejouer par-dessus** : une note jouée sur un pas déjà posé le
  remplace ; les autres pas ne bougent pas. Les verrous du pas, sa
  condition et sa probabilité restent.
- **La note écrite ne rejoue qu'au tour suivant** : en jouant, on
  n'entend que sa propre frappe.
- **DT2 arrêtée** : REC s'arme, les notes sonnent, rien ne s'écrit.
- **Sortir du mode `SEQ` désarme REC.** Les notes encore tenues
  prennent leur durée à ce moment.
- **En `SEQ`, REC n'arme plus la boucle de gestes** (« Boucle de
  gestes ») : elle reste sur REC dans les autres modes.
- **S'entraîner avant d'écrire** : tant que REC reste tenu, on cherche
  sa ligne sans rien écrire ; on le relâche quand elle est prête.
- **La pression** part vers l'app tant que la note est tenue ; l'app
  en garde 4 points par pas et la rejoue sur les tracks 13 et 14.
  Vers la DT2 (tracks 1 à 12 et 15) elle n'est pas rejouée.
- **Le swing** (SWING tenu + encodeur maître) vaut aussi pour les
  séquences : l'app retarde leurs pas pairs, et la note jouée va au
  pas le plus proche, swing compris.

## Décaler une page

SHIFT + flèche `<` ou `>` du transport : les pas de la page affichée
tournent d'un cran, en boucle. Exemple : trigs aux pas 1, 5, 9 et 13,
SHIFT + `>` : ils passent aux pas 2, 6, 10 et 14 ; le pas 16 revient au
pas 1. Chaque pas emporte tout ce qu'il porte (notes, durée, verrous,
condition). Sur une dernière page incomplète, seuls les pas dans la
longueur tournent. Sans SHIFT, les flèches restent l'octave du
clavier. Écran : `SHIFT A >`.

## Tempo et métronome

Quand `mr-brain` tient l'horloge (lancé sans DT2), TEMPO verrouille le
réglage du tempo : LED pleine, l'encodeur maître change le tempo de
1 BPM par cran (0,1 avec SHIFT), de 60 à 200, et l'app fait entendre
un clic à chaque temps, plus aigu sur le premier temps de la mesure.
TEMPO à nouveau : le clic se tait, l'encodeur maître retrouve son
rôle. Le tempo réglé vaut pour la session. DT2 maître : `TEMPO: DT2
clock`, c'est elle qui règle le tempo.

## Pages et longueur

Une séquence fait de 1 à 8 pages de 16 pas, 16 pas au départ. Les
boutons GROUP A à H sont les 8 pages.

| Geste | Effet |
|---|---|
| GROUP n | affiche la page n |
| SHIFT + GROUP n | la séquence s'arrête à la fin de la page n |

| LED GROUP | Ce qu'elle dit |
|---|---|
| pleine | page affichée |
| faible | page de la séquence |
| éteinte | au-delà de la longueur |
| clignote en blanc, au temps | page en lecture |

- **Allonger copie.** Une page gagnée est la copie de la précédente, si
  elle ne portait aucun trig. SHIFT + GROUP C sur une séquence d'une
  page : 3 x 16 = 48 pas, la mesure écrite jouée trois fois, qu'on
  retouche ensuite page par page.
- **Raccourcir n'efface rien.** Les pas des pages masquées sont gardés
  par l'app ; rallonger les retrouve.
- **La longueur au pas près** (une séquence de 12 ou de 20 pas) se
  règle sur la page `SETUP`, plus bas.
- **Chaque track a sa longueur** : une séquence de 3 pages sur la
  track 9 contre une d'une page sur la track 5 se retrouvent toutes les
  3 mesures.

## Les boutons d'écran

En `SEQ`, les 8 boutons au-dessus des écrans prennent l'ordre des
touches du Digitone : `TRIG` d'abord, puis les pages du son.

| Bouton | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Tracks 13 et 14 (synthé) | `TRIG` | `SRC` | `FLTR` | `AMP` | `FX` | `MOD` | `OP` | `MTRX` |
| Tracks de la DT2 | `TRIG` | | | | | | page 1 | page 2 |

- **Bouton 1**, appuis répétés : `TRIG1`, `TRIG2`, `SETUP`, puis retour
  aux pages de la track. BROWSE ◀ ▶ passe aussi de `TRIG1` à `TRIG2`
  et retour. Les deux écrans et les 8 encodeurs sont alors
  à l'app.
- **Sur les tracks 13 et 14, `TRIG1` s'ouvre toute seule** : une partie
  du synthé n'a pas de pages de CC. Le bouton 1 y tourne sur `TRIG1`,
  `TRIG2`, `SETUP`. Pad de pas tenu + encodeur règle donc le trig dès
  l'entrée en `SEQ` ; pour un verrou de son, ouvrir d'abord une zone
  (boutons 2 à 8). En passant à une track de la DT2, la page ouverte
  d'office se referme.
- **Boutons 2 à 8 sur une track du synthé** : une zone de l'app, sur la
  partie de la track, sans quitter `SEQ`. Un appui répété passe à
  l'exemplaire ou au module suivant de la zone ; `MOD` enchaîne `LFO 1`
  à `4`, `STEPS`, `MOD`, puis `ENV 1` à `3`. BROWSE ◀ ▶ change la page
  de la zone. Les zones sont celles de « Le synthé ».
- **Boutons 7 et 8 sur une track de la DT2** : les deux pages de CC de
  la track (« Tracks et encodeurs »), `LVL BR OVER SRR DEL REV CHO
  TUNE` et `LVL CUT RES ENV MW BC PB FBK`. Depuis une page `TRIG`, ils
  rendent les écrans à la track. BROWSE ◀ ▶ fait la même chose, en
  boucle.
- **Boutons 2 à 6 sur une track de la DT2** : sans effet pour
  l'instant, LED éteintes. Des pages calquées sur celles de la DT2
  (`SRC`, `FLTR`, `AMP`, `FX`, `MOD`) sont reportées.
- **LED** : la page ou la zone ouverte est pleine, les autres faibles.
- **SCENE** referme la page `TRIG` et la zone ; au retour en `SEQ`, les
  pages de la track.

## Les pages `TRIG1`, `TRIG2` et `SETUP`

Une case est à la place de son encodeur, comme sur le Digitone II.

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| `TRIG1` | `NOTE` | `VEL` | `LEN` | `PROB` | | | `FILL` | `COND` |
| `TRIG2` | `RTRG` | `VFAD` | `LEN` | `RATE` | `MICR` | | | |
| `SETUP` | | | | | `LENGTH` | `SPEED` | | |

Ces pages se lisent de deux façons, que dit le bandeau de l'écran :

- **Pad de pas tenu** (bandeau `STEP 7`) : les cases montrent ce pas,
  les encodeurs le règlent. Plusieurs pads tenus : tous sont réglés, le
  premier est montré.
- **Aucun pad tenu** (bandeau `NEXT TRIGS`) : `LEN`, `PROB` et les
  quatre cases du retrig règlent les valeurs que prendront les
  prochains trigs posés sur la track. Les trigs déjà posés ne changent
  pas. `NOTE` et `VEL` s'écrivent `KB` et `PAD` : elles viennent du
  clavier et de la frappe. `FILL`, `COND` et `MICR` montrent un
  cadenas : elles ne se posent que sur un trig tenu.

| Case | Ce qu'elle règle | Plage |
|---|---|---|
| `NOTE` | la note du pas ; sur un accord, transpose toutes ses notes | 0 à 127 |
| `VEL` | la vélocité | 1 à 127 |
| `LEN` | la durée de la note, en pas | 46 crans, de 1/8 de pas à 128 pas |
| `PROB` | la chance que le trig joue | 0 à 100 % |
| `FILL` | `ON` : le trig ne joue que STEP tenu ; `OFF` : seulement STEP relâché ; `--` : toujours | `--`, `ON`, `OFF` |
| `COND` | condition du trig : `PRE`, `NEI`, `1ST`, `LST`, `A:B` et leurs contraires (`/PRE`…) | `--`, puis la liste du Digitone, `1:2` à `8:8` |
| `RTRG` | retrig : le trig est rejoué en rafale | `OFF`, `ON` |
| `RATE` | cadence de la rafale | 16 valeurs, de 1/1 à 1/80 ; 1/32 au départ |
| `LEN` (`TRIG2`) | durée de la rafale, en pas | les 46 crans, `INF` au bout |
| `VFAD` | fondu de vélocité de la rafale : sortant en négatif, entrant en positif | -64 à 64 |
| `MICR` | micro-décalage du trig, en 24es de pas | -23 à 23 |
| `LENGTH` | longueur de la séquence, au pas près | 1 à 128 |
| `SPEED` | vitesse de la track | `1/8X`, `1/4X`, `1/2X`, `3/4X`, `1X`, `3/2X`, `2X` |

Repères chiffrés :

- **`SPEED`**. La DT2 envoie 24 tops par noire, donc 24 / 4 = 6 tops
  par pas à `1X`. `2X` : 3 tops par pas, la mesure passe deux fois par
  mesure de la DT2. `1/2X` : 12 tops, une page dure 2 mesures. `3/4X` :
  8 tops, soit 16 x 8 / 96 = 1,33 mesure par page ; elle retombe sur la
  barre toutes les 4 mesures (3 pages).
- **`MICR`**. Un cran vaut 1/24 de pas. À 143 BPM : 0,105 / 24 =
  4,4 ms. La butée de 23 crans décale de 23 x 4,4 = 101 ms, presque un
  pas.
- **`COND` `1:2`** : le trig joue au premier tour de la séquence, se
  tait au second, et ainsi de suite. Les tours sont comptés par track,
  sur sa longueur, depuis le Start de la DT2.
- **`PROB` 50 et `COND` `1:2` ensemble** : un tour sur deux, une fois
  sur deux, soit une fois sur quatre en moyenne.

Les encodeurs d'une page `TRIG` tournent sans accélération ; SHIFT et
CONTROL n'y changent rien. Les places vides sont celles de `LFO.T`,
`FLT.T`, `PTIM` et `PORT` du Digitone, que le moteur ne joue pas.

## `FILL`

Le bouton STEP tenu est le `FILL`. Un trig dont la case `FILL` est sur
`ON` ne joue que pendant que STEP est tenu ; sur `OFF`, il se tait
pendant ce temps. LED STEP : faible au repos, pleine tenu. Il n'y a
pas de verrouillage du `FILL` : il vaut le temps de l'appui, pour
toutes les tracks à la fois.

Exemple : sur la track 3, quatre trigs de snare en fin de page, case
`FILL` sur `ON`. Ils ne jouent pas. STEP tenu pendant la dernière
mesure de la phrase : le roulement sort, puis se tait au relâché.

## Les verrous

Un verrou attache la valeur d'un réglage à un pas. Quand le pas joue,
le réglage prend cette valeur ; au trig suivant qui ne le verrouille
pas, il revient à sa valeur de jeu.

| Track | Geste | Ce qui est verrouillé |
|---|---|---|
| 13 et 14 (synthé) | une zone ouverte par les boutons 2 à 8, pad de pas tenu + encodeur | la case de la page de l'app, en unités du patch |
| DT2 (1 à 12, 15) | pages de la track, pad de pas tenu + encodeur | le CC de la case |

- **Sur le synthé**, pad tenu, les cases montrent les valeurs du pas ;
  une case verrouillée a son nom en vidéo inverse. 32 réglages
  distincts au plus par séquence (`LOCKS FULL` au-delà). Tout réglage
  du patch se verrouille, sauf le type d'un effet.
- **Sur une track de la DT2**, rien ne part vers la DT2 pendant le
  geste et la valeur de la track ne bouge pas : le tour s'écrit sur la
  ligne de contrôle (`T05 LOCK REV 66`) et ne s'entend qu'au passage du
  pas. Quand le verrou cesse, `mr-brain` rend à la DT2 la valeur de la
  track. `PB` et `FBK` (réglage global) ne se verrouillent pas : `SEQ
  LOCK: no PB`.
- **Le verrou est posé sans rampe**, à l'instant du pas, avant la note.
- **Retirer** : ERASE tenu + pad retire tous les verrous du pas ; s'il
  n'en porte pas, il vide le pas. Il n'y a pas de geste pour retirer un
  seul verrou.

Piège : sur une track de la DT2, `mr-brain` ne connaît pas la valeur
d'un verrou déjà posé. Reprendre le même pas repart de la valeur de la
track, pas de celle du verrou.

## Accords

Pad de pas tenu + NAVIGATE tenu + pads du clavier. La première note
frappée remplace celles du pas, les suivantes s'ajoutent, 4 au plus.
Les notes sonnent sur la track, comme au clavier. L'écran écrit
`SEQ NOTE 60`.

Exemple : track 13, pad du pas 1 tenu, NAVIGATE tenu, pads de la
tonique, de la tierce et de la quinte : le pas 1 joue l'accord de
trois notes. La case `NOTE` de `TRIG1` le transpose ensuite en bloc.

**Un accord pour les prochains trigs.** NAVIGATE tenu sans pad de pas
tenu, plusieurs pads du clavier tenus ensemble (4 au plus) : l'écran
dit `SEQ CHORD 3`, et chaque trig posé ensuite sur la track porte ces
notes. Une note jouée seule remplace l'accord.

## Copier

DUPLICATE tenu ; sa LED passe de faible à pleine dès qu'une source est
choisie.

| Geste, DUPLICATE tenu | Effet | Écran |
|---|---|---|
| pad source, puis pads cibles | copie le pas, verrous compris | `COPY STEP 1` |
| GROUP, après un pad source | change de page, pour coller ailleurs | |
| GROUP source, puis GROUP cibles (aucun pad choisi) | copie la page ; une cible au-delà de la longueur allonge la séquence | `COPY PAGE A > D` |
| SELECT + pad n | la séquence entière de la track sélectionnée vers la track n | `COPY SEQ T05 > T09` |

La copie d'un pas reste dans la séquence d'une track. Coller d'un
pattern à l'autre n'est pas codé.

## Vider

| Geste | Effet |
|---|---|
| ERASE tenu + pad | les verrous du pas ; s'il n'en a pas, le pas |
| ERASE tenu + GROUP n | la page n |
| ERASE bref, deux fois en moins de 3 s | tous les pas de la séquence ; le premier appui écrit `SEQ CLEAR ? ERASE` |

La longueur reste. Les pas des pages masquées sont vidés aussi.

## Figer un arpège ou une séquence `ASEQ`

Depuis `ARPG` ou `ASEQ`, transport lancé : DUPLICATE + PAD MODE. Les
8 mesures qui suivent la prochaine barre sont déroulées et écrites
dans la `SEQ` de la track jouée, l'arpège s'arrête, on entre en `SEQ`.
Transport arrêté : `SEQ COPY: PLAY FIRST`.

- 8 mesures = 8 x 16 = 128 pas, la séquence entière. La longueur de la
  `SEQ` n'est pas touchée : une séquence d'une page joue la mesure
  tombée sur sa page, les 7 autres attendent sur les pages masquées.
  SHIFT + GROUP H les fait toutes entendre.
- Chaque note va à la double croche la plus proche : le swing, le
  groove de la page `TIME` et les ratchets plus fins qu'un pas sont
  perdus. Plusieurs notes sur un pas font un accord, 4 notes au plus.
- Les tirages au hasard sont ceux qui auraient joué : la ligne figée
  est celle qu'on aurait entendue.
- Si la seconde voix d'`ASEQ` joue sur une autre track, sa ligne est
  écrite dans la `SEQ` de cette track.

## Garder les séquences

Les séquences sont rangées par pattern de la DT2, dans le fichier
`<set>.seq.json`, à côté du projet (`mr-brain/projects/`). C'est l'app
qui lit et écrit ce fichier ; `mr-brain` lui en dit le chemin au
chargement du projet, puis le pattern à chaque Program Change de la
DT2.

| Geste | Effet |
|---|---|
| changement de pattern sur la DT2 | à la barre du changement, l'app charge les séquences rangées pour ce pattern ; sans entrée, celles en place restent |
| synthé (SCENE), BROWSE tenu + appui sur l'encodeur maître | range les séquences en place pour le pattern en cours, avec les patchs, et écrit le fichier |
| synthé (SCENE), BROWSE tenu + ERASE | retire l'entrée du pattern |

Le témoin `SAVED` / `UNSAVED` des écrans du synthé (« Le synthé », « Un
patch par pattern ») vaut aussi pour les séquences : `UNSAVED` dès
qu'un pas, un verrou ou une valeur des prochains trigs a bougé depuis
le dernier rangement.

Piège : un pattern quitté sans rangement garde ses retouches dans la
mémoire de l'app jusqu'au rangement suivant ; elles sont perdues si
l'app ferme avant. Ranger avant de changer de pattern.

## Ce que reçoit la DT2

| Track | Qui joue la séquence | Ce qui arrive à la DT2 |
|---|---|---|
| 1 à 12, 15 | l'app, relayée par `mr-brain` | des notes sur le canal de la track, les CC verrouillés juste avant |
| 13, 14 | l'app, dans le synthé | rien |
| 16 | personne | rien |

- Une note relayée vers une track mutée part quand même : c'est la DT2
  qui décide de la jouer ou non.
- En LIVE REC, la DT2 enregistre ces notes comme celles du clavier
  (« Garder dans la DT2 »).
- Le mute de pattern (`encoders.mute_cc`) n'est jamais relayé.
- Notes et CC relayés sont notés au journal de session avec l'origine
  `seq`.

## Pièges

- **Pads éteints, `SEQ: NO SYNTH`** : l'app n'est pas lancée, ou a été
  lancée après `mr-brain` sans que son port soit retrouvé. Relancer
  `mr-brain play`.
- **Des trigs, pas de son.** La DT2 est à l'arrêt : la lecture attend
  son Start. Ou la track est la 16, qui n'est pas jouée.
- **Un encodeur tourné trop tôt.** Pad frappé et encodeur tourné dans
  la fenêtre de vélocité, sur une page de CC d'une track de la DT2 : la
  frappe n'est pas encore partie, le verrou est perdu. Poser le doigt,
  puis tourner.
- **GROUP ne change plus la banque.** C'est la page. Sortir de `SEQ`
  pour retrouver la banque.
- **La zone du synthé a disparu.** Une zone ouverte sur la track 13
  n'est pas montrée sur une track de la DT2 ; elle revient en
  resélectionnant la track 13 ou 14.
- **`PROB` tourné, rien ne change.** Sans pad tenu, la case règle les
  prochains trigs. Tenir le pad du pas à régler.
- **`LST` ne joue jamais.** L'app ne sait pas qu'un pattern va changer.
- **`NEI` sur la track 13** regarde la track 16, que l'app ne joue
  pas : il est toujours faux.

## Plan d'essai

Rien de ce mode n'a encore été joué sur la machine. Ce plan essaie les
morceaux dans l'ordre où chacun suppose le précédent. Une fois passé,
les résultats vont dans `ARBITRAGES.md` (slice 40, et slice 33 de
`miss-tables`) et cette section peut être retirée. Noter surtout ce
qui s'écarte de la colonne « Attendu ».

Versions : `miss-tables` v0.98.0, `mr-brain` v0.99.0. Lancer l'app,
puis `mr-brain play`, charger le projet, lancer la DT2 sur un pattern
simple (un kick), à 143 BPM.

**1. Entrer, voir la grille.**

| Geste | Attendu |
|---|---|
| SELECT + pad 5, SHIFT + PAD MODE | étiquette `SEQ`, 16 pads jaunes faibles, GROUP A plein, les autres éteints |
| attendre une mesure | un pad blanc court du pad 13 au pad 4, une rangée par temps ; GROUP A clignote au temps |
| arrêter la DT2 | plus de pad blanc ; les pads restent |
| fermer l'app, frapper un pad | `SEQ: NO SYNTH`, pads éteints sous 3 s environ |
| rouvrir l'app | les pads reviennent sans rien toucher |

**2. Poser, retirer, entendre (track de la DT2).**

| Geste | Attendu |
|---|---|
| pads 13, 9, 5, 1 frappés | quatre trigs pleins ; le charley joue sur les quatre temps, calé sur le kick |
| frapper fort, puis doucement | la vélocité s'entend |
| pad 9, appui bref | le trig du temps 2 disparaît |
| pad 5 tenu une seconde, relâché | le trig reste |
| PAD MODE | `KEYS` ; le charley continue |
| MUTE + pad 5 | il se tait ; MUTE + pad 5 de nouveau : il reprend à sa place dans la mesure |

À noter : le retard entre la frappe et l'apparition du trig ; le
calage des notes relayées sur le kick de la DT2 (en avance, en retard,
flottant).

**3. Pages et longueur.**

| Geste | Attendu |
|---|---|
| SHIFT + GROUP B | GROUP B faible ; la page B joue la copie de la page A |
| GROUP B, retirer deux trigs | la mesure 2 diffère de la mesure 1 |
| SHIFT + GROUP A, puis SHIFT + GROUP B | la page B revient avec ses retouches |
| bouton d'écran 1 trois fois (`SETUP`), encodeur 5 à 12 | les pads 1 à 4 s'éteignent ; la séquence tourne sur 12 pas et se décale contre le kick |
| encodeur 6 : `2X`, puis `1/2X` | deux fois plus vite, deux fois plus lent |

**4. Pages `TRIG`.**

| Geste | Attendu |
|---|---|
| bouton d'écran 1 | écrans de l'app : `T05 TRIG 1/2`, bandeau `NEXT TRIGS` ; LED du bouton 1 pleine, 7 et 8 faibles |
| pad d'un trig tenu | bandeau `STEP n`, les cases montrent le pas |
| pad tenu, encodeur 4 à 50 | ce pas joue une fois sur deux environ |
| pad tenu, encodeur 8 sur `1:2` | il joue un tour sur deux |
| bouton 1 (`TRIG2`), pad tenu, encodeur 1 puis 4 | retrig : une rafale à la cadence choisie |
| pad tenu, encodeur 5 | `MICR` : le coup avance ou recule |
| `TRIG1`, pad tenu, encodeur 7 sur `ON` ; STEP tenu | le trig ne joue que STEP tenu |
| bouton 7, puis bouton 8 | pages de CC 1 et 2 de la track, LED 7 puis 8 pleine |

À noter : la course des encodeurs case par case (trop longue, trop
courte) ; la lisibilité des écrans de l'app sur la MK2.

**5. Verrous sur une track de la DT2.**

| Geste | Attendu |
|---|---|
| bouton 7, pad d'un trig tenu, encodeur 6 `REV` | `T05 LOCK REV nn` ; le pad s'éclaircit ; la réverbe ne bouge qu'au passage du pas |
| laisser tourner | après le pas verrouillé, la réverbe revient à la valeur de la track |
| ERASE tenu + ce pad | le pad redevient plein, plus de réverbe ; un second ERASE + pad vide le pas |
| pad tenu, encodeur 7 de la page 2 (`PB`) | `SEQ LOCK: no PB` |

**6. Synthé (track 13).** DT2 : track 13 en machine MIDI, sans trigs.

| Geste | Attendu |
|---|---|
| SELECT + pad 13 | pads bleus ; écrans de l'app sur `TRIG 1/2`, bouton d'écran 1 plein, 2 à 8 faibles |
| NAVIGATE tenu + un pad, relâcher, puis quatre pads de pas | la partie 1 joue la note sur les quatre pas |
| bouton 3 (`FLTR`) | écrans de l'app sur `FILTER1` de la partie 1 |
| pad de pas tenu, encodeur 1 | la coupure change sur ce pas seul ; nom de la case en vidéo inverse, pad éclairci |
| bouton 6 (`MOD`) plusieurs fois | `LFO 1` à `4`, `STEPS`, `MOD`, `ENV 1` à `3` |
| pad de pas tenu + NAVIGATE tenu + trois pads | un accord sur ce pas |
| SELECT + pad 5, puis SELECT + pad 13 | pages de la track 5, puis la zone retrouvée |

**7. Copier, vider, figer.**

| Geste | Attendu |
|---|---|
| DUPLICATE tenu, pad 13 puis pad 15 | `COPY STEP 1` ; le pas 3 copie le pas 1 |
| DUPLICATE tenu, GROUP A puis GROUP C | `COPY PAGE A > C` ; la séquence passe à 3 pages |
| DUPLICATE tenu, SELECT + pad 9 | `COPY SEQ T13 > T09` ; la track 9 joue la même ligne sur la DT2 |
| ERASE tenu + GROUP C | page C vide |
| ERASE bref deux fois | `SEQ CLEAR ? ERASE`, puis tout est vide |
| PATTERN, trois pads tenus, NOTE REPEAT ; DUPLICATE + PAD MODE | à la barre, `SEQ` ; la ligne de l'arpège est écrite, l'arpège se tait |

**8. Garder par pattern.**

| Geste | Attendu |
|---|---|
| retoucher un pas, SCENE | témoin `UNSAVED` |
| BROWSE tenu + appui sur l'encodeur maître | `SAVED` ; `<set>.seq.json` écrit à côté du projet |
| changer de pattern sur la DT2, puis revenir | à la barre, les séquences du pattern reviennent |
| quitter l'app et `mr-brain`, relancer, revenir sur le pattern | les séquences sont relues du fichier |

Quoi vérifier, en une phrase : track 5, SHIFT + PAD MODE, quatre pads
de la colonne de gauche : quatre charleys sur les temps, calés sur le
kick de la DT2, qui continuent après PAD MODE et reviennent après un
aller-retour de pattern une fois rangés.

À essayer : tout ce chapitre.

**Enregistrer en jouant** (slice 43.A, jamais essayé).

| Geste | Attendu |
|---|---|
| DT2 lancée, mode `SEQ`, track 13, REC | LED REC pleine, `REC SEQ`, les pads montrent le clavier |
| un pad frappé sur un temps | la note sonne une fois ; au tour suivant la séquence la rejoue |
| REC | les pads montrent les pas : un trig sur le pas joué |
| REC, un pad tenu un temps entier, REC, pad du trig tenu | page `TRIG1` : `LEN` à 4 |
| REC, trois pads frappés ensemble, REC, pad du trig tenu | `NOTE` montre un accord de 3 notes |
| les notes tombent-elles un pas trop tard ? | à noter : le retard du relais n'est pas rattrapé |
| REC armé, PAD MODE | retour à `KEYS`, LED REC éteinte ; REC arme la boucle de gestes |

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `synth.channels` | tracks dont la séquence est celle d'une partie du synthé | deux canaux, 1 à 16 | 13, 14 |
| `velocity.window_ms` | fenêtre de mesure de la frappe, avant l'envoi du trig | voir « Vélocité et pression » | voir « Vélocité et pression » |
| `encoders.pages` | les deux pages de CC ouvertes par les boutons 7 et 8 | voir « Tracks et encodeurs » | voir « Tracks et encodeurs » |
