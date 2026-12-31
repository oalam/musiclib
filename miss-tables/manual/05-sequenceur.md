# Le séquenceur

Un synthétiseur ne joue que les notes qu'on lui envoie. Jusqu'ici elles
venaient de deux endroits : les trigs des tracks MIDI 13 et 14 de la
DT2, et les pads de la MK2. Le séquenceur de l'app en ajoute un
troisième, qui vit dans l'app elle-même : une grille de pas par track,
à la manière d'un Digitone, avec une note, une vélocité et une durée
par pas, des conditions de jeu, un retrig, et des verrous qui changent
un réglage du patch le temps d'un pas.

Il se place tout en amont du trajet du son, avant les voix : il fabrique
des notes et des changements de réglage, que les deux parties reçoivent
comme si elles venaient du MIDI. Rien de ce qui suit dans le trajet
(opérateurs, filtres, effets, bus) ne sait qu'une note vient de lui.

Il a deux particularités. D'abord il ne s'édite pas au clavier du Mac :
les pas se posent aux pads de la MK2, en mode `SEQ` de `mr-brain`, qui
transmet chaque geste à l'app. Les gestes sont décrits dans le manuel
de `mr-brain`, « Le séquenceur SEQ » ; cette note décrit ce que l'app
en fait : ce que porte un pas, comment il est joué, ce qui est gardé.
Ensuite il ne sert pas qu'au synthé : il tient aussi une séquence pour
chaque track de la DT2, dont il envoie les notes en MIDI.

Exemple : DT2 lancée à 143 BPM, track 13 sélectionnée sur la MK2 en
mode `SEQ`. Quatre pads frappés sur les pas 1, 5, 9 et 13 après un do 2
joué au clavier : la partie 1 joue quatre noires de do. Pad du pas 9
tenu, page `FILTER1`, encodeur de la coupure ouvert à 2 400 Hz : la
troisième noire sonne plus claire que les autres, à chaque mesure. Le
fichier garde `"9": { "notes": [48], "vel": 100, "len": 1,
"locks": { "filter1.cutoff": 2400 } }`.

## Ce qu'il y a dans l'app

| Quoi | Combien | Détail |
|---|---|---|
| séquences | 18 | une par track de la DT2 (1 à 16), une par partie (`part1`, `part2`) |
| pas par séquence | 1 à 128 | 8 pages de 16 ; 16 au départ |
| notes par pas | 1 à 4 | un accord |
| verrous par séquence | 32 réglages distincts | parties seulement ; `LOCKS FULL` au-delà |
| jeux de séquences | un par pattern de la DT2 | `A01` à `H16`, 8 x 16 = 128 |

Les tracks 13 et 14 de la DT2 n'ont pas de séquence à elles : vues de
la MK2, elles montrent celles des parties 1 et 2.

| Séquence | Jouée par | Sortie |
|---|---|---|
| `part1`, `part2` | l'app | les voix de la partie, à l'échantillon du pas |
| tracks 1 à 12, 15 | l'app | notes et CC sur son port MIDI, canal = track ; `mr-brain` les relaie à la DT2 |
| track 16 | personne | elle s'édite et se garde, mais ne sort pas |

## Le temps

Le séquenceur ne bat pas la mesure lui-même : il suit la clock de la
DT2, relayée par `mr-brain`.

- **Un pas est une double croche.** La clock donne 24 tops par noire,
  donc 24 / 4 = 6 tops par pas. À 143 BPM, un pas dure 60 / 143 / 4 =
  0,105 s, soit 0,105 x 48 000 = 5 035 échantillons.
- **Au pas près, à l'échantillon près.** Le rendu du son est coupé à
  l'échantillon où tombe le pas : la note part là, pas au début du bloc
  suivant.
- **Start** (touche `[PLAY]` de la DT2) arme la lecture, le top qui
  suit porte le pas 1. **Stop** relâche les notes et garde la place.
  **Continue** reprend au pas de l'arrêt. Sans Start, rien ne joue :
  une clock prise en route ne suffit pas.
- **Chaque track a sa longueur.** Une séquence de 12 pas contre une de
  16 se retrouvent toutes les 48 pas (le plus petit multiple commun de
  12 et 16), soit 3 mesures.
- **Chaque track a sa vitesse** (case `SPEED` de la page `SETUP`) :

  | `SPEED` | Tops par pas | Une page de 16 pas dure |
  |---|---|---|
  | `1/8X` | 48 | 16 x 48 / 96 = 8 mesures |
  | `1/4X` | 24 | 4 mesures |
  | `1/2X` | 12 | 2 mesures |
  | `3/4X` | 8 | 16 x 8 / 96 = 1,33 mesure |
  | `1X` | 6 | 1 mesure |
  | `3/2X` | 4 | 16 x 4 / 96 = 0,67 mesure |
  | `2X` | 3 | 0,5 mesure |

  Une mesure fait 4 x 24 = 96 tops. La durée d'une note (`LEN`) est
  comptée en pas de sa track : `LEN` 1 à `1/2X` tient une croche.

## Ce que porte un pas

Un pas est vide, ou porte un trig. Un trig a des valeurs de note, des
valeurs de jeu, et peut-être des verrous.

| Valeur | Case | Ce qu'on entend |
|---|---|---|
| notes | `NOTE` | de 1 à 4 notes jouées ensemble ; la case transpose l'accord en bloc |
| vélocité | `VEL` | la force de la frappe du pad, puis ce que règle la case |
| durée | `LEN` | de 1/8 de pas à 128 pas ; au-delà d'un pas, la note déborde sur les suivants |
| pression | (pad tenu) | la pression la plus forte du pad, rendue à la note comme aftertouch |
| probabilité | `PROB` | la chance que le trig joue, tirée à chaque passage |
| condition | `COND` | une règle qui dit à quels tours le trig joue |
| fill | `FILL` | `ON` : seulement bouton STEP de la MK2 tenu ; `OFF` : seulement relâché |
| micro-décalage | `MICR` | le trig avance ou recule, en 24es de pas |
| retrig | `RTRG`, `RATE`, `LEN`, `VFAD` | le trig est rejoué en rafale |

### La durée

La case `LEN` a 46 crans : 8 de 1/8 de pas à 1 pas (par huitièmes), 12
jusqu'à 4 pas (par quarts), 12 jusqu'à 16 pas (par pas), 14 jusqu'à
128 pas (par demi-mesures de 8 pas) : 8 + 12 + 12 + 14 = 46. Le fichier
accepte toute durée de 0.0625 à 128 ; une durée hors des crans va au
cran le plus proche au premier tour de la case.

Une note longue de 2,5 pas à 143 BPM tient 2,5 x 0,105 = 0,26 s. En
jeu à une voix avec glissement (« Voix et jeu »), une note qui déborde
sur le trig suivant le lie : c'est la façon d'écrire un slide.

### Les conditions

Une condition est jugée à chaque passage du pas. Si elle est fausse,
le trig ne joue pas et ne pose pas ses verrous.

| `COND` | Le trig joue si | Usage |
|---|---|---|
| `--` | toujours | |
| `1ST` | c'est le premier tour depuis le Start | une note d'entrée |
| `/1ST` | ce n'est pas le premier tour | tout sauf l'entrée |
| `A:B` (`1:2` à `8:8`) | le tour est le A-ième d'un cycle de B tours | `1:4` : une fois toutes les 4 boucles ; `4:4` : la dernière des 4 |
| `/A:B` | le contraire | |
| `PRE` | le dernier trig à condition de la track a joué | suivre un trig tiré au sort |
| `/PRE` | il n'a pas joué | l'alternative |
| `NEI` | le dernier trig à condition de la track d'avant a joué | question et réponse entre deux tracks |
| `/NEI` | il n'a pas joué | |
| `LST`, `/LST` | dernier tour avant un changement de pattern | `LST` n'est jamais vrai aujourd'hui |

- **Un tour** est une boucle de la séquence, sur sa longueur à elle. Une
  séquence de 16 pas avec `1:4` joue ce trig aux mesures 1, 5, 9 ; la
  même sur 32 pas, aux mesures 1, 9, 17.
- **`PROB` et `FILL` comptent comme des conditions** pour `PRE` et
  `NEI`. Un trig à 50 % suivi d'un trig `PRE` : les deux jouent
  ensemble ou se taisent ensemble. Suivi d'un trig `/PRE` : l'un ou
  l'autre.
- **Plusieurs règles sur un trig** s'additionnent : `COND` `1:2` et
  `PROB` 50 donnent un tour sur deux, une fois sur deux, soit
  0,5 x 0,5 = une fois sur quatre.
- **`NEI`** regarde la track d'avant : la 4 pour la 5, la partie 1 pour
  la partie 2. Pour la partie 1, c'est la track 16, qui n'est pas
  jouée : `NEI` y est toujours faux.
- **Continue ne remet pas les tours à zéro** ; Start, oui.
- **Le tirage de `PROB`** part de la même graine à chaque lancement de
  l'app : deux lancements donnent la même suite de tirages.

### Le micro-décalage

`MICR` va de -23 à 23, en 24es de pas. À 143 BPM, un cran vaut
0,105 / 24 = 4,4 ms. Quelques crans de retard sur les contretemps font
un swing ; -23 place le coup 23 x 4,4 = 101 ms avant son pas, presque
sur le pas d'avant.

### Le retrig

`RTRG` sur `ON` : au lieu d'une note, le trig lance une rafale.

- **`RATE`** est la cadence, en fraction de mesure : 1/16 est un coup
  par pas, 1/32 deux coups par pas, 1/8 un coup tous les deux pas. 16
  valeurs : 1/1, 1/2, 1/3, 1/4, 1/5, 1/6, 1/8, 1/12, 1/16, 1/20, 1/24,
  1/32 (départ), 1/40, 1/48, 1/64, 1/80.
- **`LEN`** de la page `TRIG2` est la durée de la rafale, en pas ;
  `INF` : jusqu'au trig suivant de la track.
- Nombre de coups : durée x cadence / 16. Une rafale d'un pas à 1/32 :
  1 x 32 / 16 = 2 coups. De 4 pas à 1/48 : 4 x 48 / 16 = 12 coups.
- **`VFAD`** est le fondu de vélocité sur la durée de la rafale. À -64,
  elle descend jusqu'à zéro ; à 64, elle monte depuis zéro. Entre les
  deux, la part du fondu est `VFAD` / 64 : à -32, le dernier coup
  arrive vers la moitié de la vélocité du trig.
- Chaque coup rejoue les notes du pas pour leur durée `LEN` : une
  durée plus courte que l'écart entre deux coups détache la rafale.
- **Le trig suivant de la track arrête la rafale.**

## Enregistrer en jouant

Poser des trigs au pad convient à une grille ; une ligne se trouve
plus vite en la jouant. REC en mode `SEQ` sur la MK2 change les pads
en clavier, et l'app écrit dans la séquence ce qui est joué pendant
qu'elle tourne. Exemple, à 143 BPM, un pas = 0,105 s : une note
frappée 20 ms avant le pas 5, tenue 0,3 s. Au tour suivant la séquence
la rejoue au pas 5, pendant 3 pas (0,3 / 0,105 = 2,9).

| Ce qui est joué | Ce qui est écrit |
|---|---|
| une note | un trig au pas le plus proche, à la force de la frappe |
| la durée tenue | `LEN`, au cran le plus proche parmi ses 46 |
| plusieurs notes sur le même pas, dans le même tour | un accord, 4 notes au plus |
| une note sur un pas déjà posé | elle remplace ses notes, sa vélocité, sa durée et sa pression |

- **Le pas le plus proche** : la frappe est comparée au début des pas.
  Dans la première moitié d'un pas elle va à ce pas, dans la seconde
  au suivant. Le micro-décalage du trig est mis à 0 : la note rejouée
  tombe sur la grille, pas là où le doigt est tombé.
- **La note ne sonne pas deux fois.** Elle sonne quand on la joue ; le
  trig écrit ne joue qu'à partir du tour suivant.
- **Ce qu'un trig remplacé garde** : ses verrous, sa condition, sa
  probabilité, son `FILL`, son retrig.
- **Durée d'un accord** : celle de la note tenue le plus longtemps.
- **Une note tenue plus longtemps que la séquence** : `LEN` s'arrête à
  la longueur de la séquence.
- **Lecture arrêtée** : rien n'est écrit, les notes sonnent seulement.
- **Les tracks 13 et 14 de la DT2** écrivent dans la séquence de la
  partie 1 et de la partie 2.

**La pression devient une courbe.** Tant que la note est tenue, la
pression reçue est gardée à raison de 4 points par pas : chaque point
est la plus forte pression de son quart de pas (26 ms à 143 BPM :
105 / 4). Au relâché la courbe est posée sur le trig, sur toute sa
durée, 512 points au plus. À la lecture le synthé la rejoue en ligne
droite d'un point au suivant, et la case `AT` du trig ne compte plus.
Un pad de pas tenu sur ce trig n'écrit que `AT` et efface la courbe ;
elle ne s'édite pas, on rejoue la note. Dans le fichier : la clé
`atc` du trig. Elle n'est rejouée que sur les deux parties.

**Le swing.** Le swing de la MK2 (SWING + encodeur maître, de 50 à
75 %) vaut pour toutes les séquences : les pas pairs sont retardés. À
60 %, un pas pair tombe à 60 % de la paire de pas au lieu de 50 %,
soit (60 - 50) / 50 = 0,2 pas, 21 ms à 143 BPM. La note jouée en
enregistrement va au pas dont l'instant, swing compris, est le plus
proche. Le swing n'est pas dans le fichier des séquences.

**Décaler une page** (SHIFT + flèche du transport sur la MK2) : les
pas de la page qui sont dans la longueur tournent d'un cran, en
boucle, avec tout ce qu'ils portent.

**Le métronome** (TEMPO verrouillé sur la MK2, quand `mr-brain` tient
l'horloge) : un clic de 20 ms à chaque temps, 2 kHz sur le premier
temps de la mesure, 1 kHz sur les autres, à -18 dBFS, ajouté à la
sortie de l'app après les parties et leurs effets. Il sort donc aussi
dans la sono. Lecture arrêtée, il se tait.

**SHIFT + `LENGTH`** (page `SETUP`) : la longueur va de 16 en 16, au
multiple suivant ou précédent, comme `FUNC` sur le Digitone.

Le temps que met la note à venir de la MK2 jusqu'à l'app n'est ni
mesuré ni rattrapé : si les notes tombent un pas trop tard, c'est lui.

## Le mute

MUTE + pad sur la MK2 mute la séquence de la track. Elle continue
d'avancer en silence, conditions et tours comptés, et reprend à sa
place quand on la rouvre : pas de retour au pas 1. Ses trigs ne posent
ni notes ni verrous ; une note en cours finit à sa durée, un retrig en
cours s'arrête. Le mute n'est pas rangé dans le fichier : `mr-brain`
le garde et le redit à l'app.

Sur les tracks 13 et 14, ce mute ne coupe que la séquence de la
partie : les trigs MIDI de la DT2 et le clavier de la MK2 la jouent
encore.

## Les verrous

Un verrou change un réglage du patch le temps d'un pas : c'est le
p-lock d'Elektron. Il n'existe que sur un trig.

- **Ce qui se verrouille** : tout réglage de la table des paramètres,
  réglages à crans compris (type de filtre, forme d'onde), sauf le type
  d'un effet (`fxN.type`).
- **Quand** : à l'échantillon du pas, juste avant la note, sans rampe.
  Sur une coupure de filtre, le saut s'entend comme une attaque ; c'est
  voulu, mais sur un niveau il peut claquer.
- **Jusqu'à quand** : le trig suivant de la séquence rend la valeur de
  jeu d'un réglage qu'il ne verrouille pas lui-même. Stop et Start les
  rendent toutes. Une note longue qui déborde garde donc son verrou
  jusqu'au trig d'après.
- **La valeur de jeu** est celle du patch, retouches en cours
  comprises : tourner un encodeur sans pad tenu change la valeur de
  jeu, les verrous restent.
- **Unités** : celles du patch. Un verrou de coupure s'écrit en Hz,
  `{ "filter1.cutoff": 2400 }`.
- **À l'écran**, pad de pas tenu : les cases montrent les valeurs du
  pas, une case verrouillée a son nom en vidéo inverse.

Sur une track de la DT2, un verrou porte sur un CC, pas sur un réglage
du patch : `{ "cc74": 100 }`. L'app envoie le CC juste avant la note ;
quand le verrou cesse, elle le dit à `mr-brain`, qui rend à la DT2 la
valeur de la track.

## Les pages `TRIG1`, `TRIG2` et `SETUP`

Elles s'ouvrent depuis la MK2 (bouton d'écran 1 en mode `SEQ`) et
prennent les deux écrans de la fenêtre et les 8 encodeurs. Une case est
à la place de son encodeur, comme sur le Digitone II.

| Page | A | B | C | D | E | F | G | H |
|---|---|---|---|---|---|---|---|---|
| `TRIG1` | `NOTE` | `VEL` | `LEN` | `PROB` | | | `FILL` | `COND` |
| `TRIG2` | `RTRG` | `VFAD` | `LEN` | `RATE` | `MICR` | | | |
| `SETUP` | | | | | `LENGTH` | `SPEED` | | |

Le bandeau dit ce que règlent les cases :

| Bandeau | Quand | Ce que règlent les cases |
|---|---|---|
| `STEP 7` | pad du pas 7 tenu sur la MK2 | ce trig ; plusieurs pads tenus : tous, le premier est montré |
| `NEXT TRIGS` | aucun pad tenu | les valeurs que prendront les prochains trigs posés sur la track |

Sans pad tenu, `NOTE` et `VEL` s'écrivent `KB` et `PAD` (elles
viennent du clavier et de la frappe), `FILL`, `COND` et `MICR` montrent
un cadenas : elles ne se posent que sur un trig tenu. `LEN`, `PROB` et
les quatre cases du retrig, elles, se règlent d'avance.

Différence avec le Digitone : sur la machine d'Elektron, `PROB` sans
trig tenu est une valeur de track, relue à chaque passage. Ici c'est
une valeur de naissance : la changer ne touche pas les trigs déjà
posés.

Les places vides sont celles de `LFO.T`, `FLT.T`, `PTIM` et `PORT` :
le moteur n'a ni relance du LFO par trig, ni portamento par trig.

## Garder les séquences

Les séquences sont rangées par pattern de la DT2 dans un fichier
`<set>.seq.json`, à côté du projet de `mr-brain`
(`mr-brain/projects/`). `mr-brain` en dit le chemin à l'app au
chargement du projet, puis lui dit le pattern à chaque Program Change.

| Moment | Ce que fait l'app |
|---|---|
| le chemin arrive | elle lit le fichier ; refusé à la lecture, il n'est jamais écrasé |
| un pattern arrive, il a une entrée | elle charge ses séquences, à la barre du changement |
| un pattern arrive, sans entrée | les séquences en place restent |
| geste de rangement de `mr-brain` (BROWSE tenu + appui sur l'encodeur maître) | elle range les séquences en place sous le pattern en cours et écrit le fichier |
| BROWSE tenu + ERASE | elle retire l'entrée du pattern |

Le témoin `SAVED` / `UNSAVED` des écrans dit si les séquences en place
sont celles du fichier. Un pas, un verrou ou une valeur des prochains
trigs retouché le fait passer à `UNSAVED`.

Un pattern quitté sans rangement garde ses retouches en mémoire
jusqu'au rangement suivant ; elles sont perdues si l'app ferme avant.

### Le fichier

```json
{ "version": 1,
  "patterns": {
    "A01": { "tracks": {
      "part1": { "length": 32, "speed": "1/2X",
                 "next": { "prob": 75 },
                 "steps": {
                   "1":  { "notes": [48], "vel": 100, "len": 1, "at": 0 },
                   "7":  { "notes": [48], "vel": 100, "len": 1, "at": 0,
                           "prob": 50, "cond": "1:2",
                           "retrig": { "rate": "1/32", "len": 1, "vfad": -32 } },
                   "20": { "notes": [48, 51, 55], "vel": 90, "len": 2.5, "at": 64,
                           "locks": { "filter1.cutoff": 2400 } } } },
      "5": { "length": 16,
             "steps": { "3": { "notes": [60], "vel": 110, "len": 1, "at": 0,
                               "micro": 6, "locks": { "cc85": 90 } } } } } } } }
```

| Clé | Où | Valeurs | Absente |
|---|---|---|---|
| `patterns` | racine | `A01` à `H16` | |
| `tracks` | pattern | `"1"` à `"16"`, `"part1"`, `"part2"` | track absente : séquence de départ, 16 pas vides |
| `length` | track | 1 à 128 | |
| `speed` | track | `"1/8X"` à `"2X"` | `1X` |
| `next` | track | valeurs des prochains trigs | celles de départ |
| `steps` | track | `"1"` à la longueur | pas absent : pas de trig |
| `notes` | pas | 1 à 4 numéros MIDI | |
| `vel` | pas | 1 à 127 | |
| `len` | pas | 0.0625 à 128, en pas | |
| `at` | pas | 0 à 127 | |
| `prob` | pas | 0 à 99 | 100 % |
| `cond` | pas | `"PRE"`, `"/PRE"`, `"NEI"`, `"/NEI"`, `"1ST"`, `"/1ST"`, `"LST"`, `"/LST"`, `"1:2"` à `"8:8"`, `"/1:2"` à `"/8:8"` | aucune |
| `fill` | pas | `"ON"`, `"OFF"` | ignoré |
| `micro` | pas | -23 à 23 | 0 |
| `retrig` | pas | `rate` `"1/1"` à `"1/80"`, `len` en pas (128 = `INF`), `vfad` -64 à 64 | pas de retrig |
| `locks` | pas | nom de réglage du patch et valeur (parties) ; `"cc<n>"` et valeur 0 à 127 (tracks de la DT2) | aucun verrou |

La lecture est stricte : une clé inconnue ou une valeur hors plage fait
refuser le fichier entier, pour ne pas écraser ensuite ce qu'on n'a
pas su lire. Le fichier s'édite à la main, app fermée. Un jeu complet
de séquences pèse environ 324 Kio en mémoire.

## Ce qui passe entre l'app et `mr-brain`

Tout passe par le port MIDI de l'app, en SysEx d'identifiant `7D`,
plus deux CC sur le canal 16. La table complète, octet par octet, est
dans SPEC.md, « Séquenceur `SEQ` » ; elle est recopiée dans
`mr-brain/src/mr_brain/remote.py`. En résumé :

| Sens | Messages | Contenu |
|---|---|---|
| vers l'app | `7D 07` à `7D 09` | pad frappé (avec la note), pression, relâché |
| vers l'app | `7D 0A`, `7D 0C`, `7D 19` | page affichée, longueur en pages, longueur au pas |
| vers l'app | `7D 0D` à `7D 11` | copier un pas, une page, une séquence ; vider ; écrire une note |
| vers l'app | `7D 12`, `7D 1B` | verrou d'un CC, note d'un pas tenu (accord) |
| vers l'app | `7D 14` à `7D 16` | fichier, pattern, ranger ou retirer |
| vers l'app | `7D 18`, `7D 1A`, `7D 1C` | vitesse, `FILL`, mute d'une séquence |
| vers l'app | `7D 1D`, `7D 1F` | note jouée en enregistrement, la même relâchée |
| vers l'app | `7D 1E` | pression d'une note tenue en enregistrement |
| vers l'app | `7D 20` | page décalée d'un pas, à gauche ou à droite |
| vers l'app | `7D 21` | swing des séquences, de 50 à 75 |
| vers l'app | `7D 22` | métronome coupé ou en service |
| vers l'app | CC 110 | page ouverte : 0 aucune, 1 `TRIG1`, 2 `TRIG2`, 3 `SETUP` |
| vers `mr-brain` | `7D 0B` | état de la page affichée : longueur, pas en cours, 16 états (hors longueur, vide, trig, trig verrouillé) |
| vers `mr-brain` | `7D 13`, `7D 17` | fin d'un verrou de CC ; état du fichier (`SAVED`, `UNSAVED`, refusé) |
| vers `mr-brain` | notes et CC de canal | les séquences des tracks 1 à 12 et 15, à relayer à la DT2 |

L'état de la page est renvoyé quand il change et une fois par seconde :
une MK2 branchée après coup se met à jour toute seule.

## Recettes

| But | Comment |
|---|---|
| basse acid avec slides | partie en jeu à une voix avec glissement ; `LEN` à 1,5 pas sur les notes à lier, 1/2 pas sur les autres |
| accent de filtre sur un pas | verrou de `filter1.cutoff` ou de `filter1.env` sur ce pas |
| ligne qui change tous les 4 tours | deux trigs sur des pas voisins, l'un `/4:4`, l'autre `4:4` |
| ghost notes aléatoires | trigs à vélocité basse, `PROB` 30 à 50 |
| question et réponse | track 9 : trigs à `PROB` 50 ; track 10 : mêmes pas en `/NEI` |
| roulement de fin de phrase | trigs `FILL` `ON` avec retrig à 1/32, `VFAD` positif, joués STEP tenu |
| polyrythmie | `LENGTH` 12 sur une track, 16 sur l'autre : retour tous les 48 pas |
| nappe lente sous un rythme | `SPEED` `1/4X` : une page dure 4 mesures, `LEN` jusqu'à 16 pas |
| changer de timbre sur un pas | verrou d'un réglage à crans : type du filtre, forme de la table |

## Pièges

- **Rien ne joue.** La DT2 n'a pas envoyé de Start : arrêter et
  relancer. Ou `mr-brain` ne tourne pas : c'est lui qui relaie la
  clock.
- **Pas d'édition sans MK2.** Les pages `TRIG` ne s'ouvrent pas au
  clavier du Mac ; l'app seule peut jouer un fichier écrit à la main.
- **Un verrou qui claque.** Il est posé sans rampe : préférer la
  coupure ou l'enveloppe du filtre à un niveau, ou verrouiller une
  valeur proche de la valeur de jeu.
- **Un verrou qui reste.** Il tient jusqu'au trig suivant de la
  séquence. Sur une séquence à un seul trig, il tient toujours.
- **Un trig à condition fausse ne pose pas ses verrous** : la valeur
  d'avant reste.
- **`PROB` tourné sans effet.** Sans pad tenu, c'est la valeur des
  prochains trigs.
- **La track 16 ne sonne pas** : elle n'est pas relayée.
- **Fichier refusé.** Le témoin le dit ; l'app joue sans rien garder
  tant que le fichier n'est pas corrigé à la main.
- **Double jeu sur les tracks 13 et 14.** Les trigs MIDI de la DT2 et
  la séquence de la partie s'additionnent : vider l'un des deux.

## Quoi écouter

- quatre trigs sur les temps d'une partie, contre le kick de la DT2 :
  les attaques doivent tomber ensemble, sans flottement d'un tour à
  l'autre ;
- un verrou de coupure sur un pas : le saut s'entend sur ce pas seul,
  et la valeur de jeu revient au trig suivant ;
- `COND` `1:2` : un tour sur deux, régulier ; `PROB` 50 : irrégulier ;
- un retrig d'un pas à 1/32 : deux coups nets, le second plus faible
  avec `VFAD` négatif ;
- `SPEED` `2X` puis `1/2X` : la ligne double puis se dédouble, sans
  perdre la barre ;
- Stop puis Continue sur la DT2 : reprise au pas de l'arrêt ; Stop
  puis Start : reprise au pas 1.

À essayer : tout ce chapitre. Le plan d'essai est dans le manuel de
`mr-brain`, « Le séquenceur SEQ », « Plan d'essai ».

## Valeurs d'un pas

Ces valeurs appartiennent à la séquence, pas au patch : elles ne sont
pas dans la table des paramètres.

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `notes` | notes du pas | 1 à 4 notes, 0 à 127 | la note jouée avant la pose |
| `vel` | vélocité | 1 à 127 | la frappe du pad |
| `len` | durée, en pas | 0.0625 à 128 | 1 |
| `at` | pression | 0 à 127 | 0 |
| `prob` | probabilité, en % | 0 à 100 | 100 |
| `cond` | condition | aucune, `PRE`, `NEI`, `1ST`, `LST`, `A:B`, et leurs contraires | aucune |
| `fill` | fill | ignoré, `ON`, `OFF` | ignoré |
| `micro` | micro-décalage, en 24es de pas | -23 à 23 | 0 |
| `retrig.rate` | cadence du retrig | 1/1 à 1/80, 16 valeurs | 1/32 |
| `retrig.len` | durée du retrig, en pas | 0.0625 à 128 (`INF`) | 1 |
| `retrig.vfad` | fondu de vélocité | -64 à 64 | 0 |
| `length` | longueur de la séquence, en pas | 1 à 128 | 16 |
| `speed` | vitesse de la track | `1/8X` à `2X`, 7 valeurs | `1X` |
