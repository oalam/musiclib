# Bus : delay, réverbe et chorus

Le delay répète le son, la réverbe le prolonge dans une salle. Sur une
table de mixage, ce sont les deux effets branchés sur les départs
auxiliaires : chaque tranche y envoie une part de son signal, et le
retour des effets revient dans le mélange. Ici c'est pareil : le synthé
a **un** delay et **une** réverbe, communs, et la partie y envoie plus
ou moins de son par deux cases de son gabarit d'effets, `DLY` et `REV`.

Exemple, des notes courtes répétées en croches pointées, un peu de
salle derrière :

```json
"params": {
  "fx1.type": "DLY", "fx1.value": 0.45,
  "fx2.type": "REV", "fx2.value": 0.25
},
"bus": { "delay.feedback": 0.55, "delay.hpf": 200, "reverb.hpf": 200 }
```

Le temps du delay n'est pas écrit : 24, son défaut, soit 24 / 128 de
mesure, la croche pointée.

Trajet :

```
partie (après ses effets et GAIN) = P

P ------------------------------------------------> (+) -> overdrive -> plafond -> sortie
P x CHOR -> HPF -> chorus -> voix C -> largeur, VOL -> (+)
P x DLY + C x chorus.delay -> delay (HPF, LPF dans la boucle) -> échos D -> largeur, VOL -> (+)
P x REV + D x delay.reverb + C x chorus.reverb -> HPF, LPF -> pré-délai -> réverbe -> VOL -> (+)
```

## Quatre pages sur les écrans

Les réglages du bus sont rangés comme ceux des autres effets, dans le
menu des réglages (touche `X` du Mac, voir « Effets », « Les pages de
réglages ») : la page du delay, celle de la réverbe et celle du chorus
apparaissent quand leur case est posée, la page `BUS` est toujours la
dernière.

| Page | Quand elle apparaît | Cases |
|---|---|---|
| `FX.DLY` | une case `DLY` est posée | `TIME` `X` `WID` `FDBK` à gauche, `HPF` `LPF` `REV` `VOL` à droite : case pour case la page delay des machines Elektron (voir « Le delay ») |
| `FX.REV` | une case `REV` est posée | `PRE` `DEC` `FREQ` `GAIN` à gauche, `HPF` `LPF` – `VOL` à droite : case pour case la page réverbe des machines Elektron (voir « La réverbe ») |
| `FX.CHOR` | une case `CHOR` est posée | `DEP` `SPD` `HPF` `WID` à gauche, `DEL` `REV` – `VOL` à droite : case pour case la page chorus des machines Elektron (voir « Le chorus ») |
| `BUS` | toujours, en dernier | `RISE` : la montée des échos ; `DRV` : l'overdrive ; `CEIL` : le plafond de sortie |

Exemple : allonger les échos du patch `fx-delay`. Touche `X` : la page
`FX.DLY` s'affiche, le patch portant une case `DLY`. Encodeur 4
(`FDBK`) vers la droite : les losanges se multiplient, les échos durent.
Encodeur 5 (`HPF`) : le grave quitte les échos, un peu plus à chaque
tour.

La page `FX.DLY` du patch `fx-ping-pong`, qui règle ses huit cases :

![Page FX.DLY du patch fx-ping-pong](img/18c-icone-page-dly.svg)

La page `FX.REV` du patch `fx-reverbe-claire`, qui règle ses sept
cases :

![Page FX.REV du patch fx-reverbe-claire](img/18c-icone-page-rev.svg)

![Page BUS du patch fx-delay](img/18c-icone-page-bus.svg)

Les pages `FX.DLY` et `FX.REV` sont complètes. La case 7 de `FX.REV`
est vide, comme sur les machines Elektron. La page `BUS` ne garde que
ce qui n'a pas de place sur leurs pages : `RISE`, `DRV`, et en
dernière case `CEIL`, le plafond de sortie (« Effets », « Le plafond
de sortie »).

Ces pages ne font rien entendre à elles seules : elles règlent un delay
et une réverbe dans lesquels rien n'entre tant qu'aucune case d'une
partie n'envoie (voir « Les deux envois »). C'est pourquoi `FX.DLY` et
`FX.REV` n'apparaissent qu'avec leur case. Seuls `DRV` et `CEIL`
agissent sans envoi.

Ces réglages sont communs aux deux parties : la page `FX.DLY` montre
le même delay, qu'on regarde la partie 1 ou la partie 2. Ils ne sont
pas des destinations de route.

**Overdrive du bus (`DRV`).** Une saturation douce posée sur tout ce
qui sort : les deux parties, les échos et la queue de la réverbe. À 0
elle est hors circuit et la sortie ne change pas. En montant, le son
s'épaissit et se tasse ; le grave sous 250 Hz est moins poussé que le
reste, pour rester net.

## Les deux envois

- `DLY` et `REV` sont des cases comme les autres (`fxN.type`,
  `fxN.value` de 0 à 1), mais ce ne sont pas des inserts : leur place
  dans les 8 cases ne change rien au son. L'envoi est pris après tous
  les effets de la partie et après `GAIN`.
- **L'envoi dose ce qui entre, pas ce qui sort.** Baisser `DLY` à 0
  ferme l'entrée du delay ; les échos déjà partis finissent seuls. Même
  chose pour la réverbe : sa queue s'éteint à son rythme.
- **Les échos sortent secs.** Ils n'entrent dans la réverbe que par la
  case `REV` de la page `FX.DLY` (`delay.reverb`), à 0 par défaut.
  L'envoi `REV` de la partie ne réverbère plus que la partie.
  Jusqu'à la version 0.78, il réverbérait aussi les échos : un patch
  qui a ses deux envois ouverts a changé de son, ses échos ne traînent
  plus de queue. Pour la retrouver, monter `REV` du delay au niveau de
  l'envoi `REV` de la partie.
- À 0 partout et queues finies, le bus est éteint : le son sort intact,
  échantillon par échantillon, et le bus ne coûte rien.

## Le delay

Les huit cases de la page `FX.DLY`, dans l'ordre des encodeurs.
Exemple, un ping-pong en croches qui s'éclaircit et se perd dans la
salle (patch `fx-ping-pong`) :

```json
"bus": {
  "delay.time": 16, "delay.ping": "ON", "delay.width": 0.5, "delay.feedback": 0.6,
  "delay.hpf": 300, "delay.lpf": 5000, "delay.reverb": 0.3, "reverb.time": 2
}
```

- **`TIME`** (`delay.time`) : le temps, en 128es de mesure, de 1 à 128,
  calé sur le tempo. Une mesure à 4 temps dure 240 / tempo secondes ;
  le temps vaut TIME / 128 de cette durée. À 160 BPM, la mesure dure
  240 / 160 = 1,5 s : `TIME` 24 donne 24 / 128 x 1,5 = 0,281 s.

  | `TIME` | Part de mesure | Durée de note | À 160 BPM |
  |---|---|---|---|
  | 8 | 1/16 | double croche | 94 ms |
  | 12 | 3/32 | double croche pointée | 141 ms |
  | 16 | 1/8 | croche | 188 ms |
  | 24 | 3/16 | croche pointée (défaut) | 281 ms |
  | 32 | 1/4 | noire | 375 ms |
  | 48 | 3/8 | noire pointée | 563 ms |
  | 64 | 1/2 | blanche | 750 ms |
  | 128 | 1 | une mesure | 1,5 s |

  Les valeurs entre deux lignes décalent les échos hors de la grille :
  23 ou 25 font boiter la croche pointée, 1 à 4 donnent un retard si
  court qu'il colore le son comme un peigne. Avec une clock MIDI, le
  tempo est celui qu'elle donne ; sans clock, 120 BPM ; dans l'outil de
  rendu, 160 BPM. Quand le temps ou le tempo change, la ligne glisse :
  la hauteur des échos bouge un instant, comme sur un delay à bande.
- **`X`** (`delay.ping`) : ping-pong. Le son entre au centre, le
  premier écho sort à gauche, le deuxième à droite, et ainsi de suite.
  Sur `OFF`, chaque côté garde ses échos : un son au centre a ses
  échos au centre.
- **`WID`** (`delay.width`) : largeur du retour, de -1 à 1, de -64 à
  63 à l'écran. À 0, le retour sort tel quel. Vers la gauche il se
  resserre, jusqu'au mono à -1 : un ping-pong à -1 n'alterne plus. Vers
  la droite il s'écarte : ce qui distingue la gauche de la droite est
  amplifié, jusqu'à doublé à 1. Sans ping-pong et sur un son centré,
  `WID` ne change rien : il n'y a rien à écarter.
- **`FDBK`** (`delay.feedback`) : part de chaque écho renvoyée dans
  la ligne. 0 : un seul écho. 0.5 : chaque écho à moitié du précédent.
  0.95 : les échos durent très longtemps. Le retour perd un peu d'aigu
  et de grave à chaque tour, même filtres ouverts.
- **`HPF`** (`delay.hpf`) et **`LPF`** (`delay.lpf`) : un passe-haut et
  un passe-bas 12 dB **dans la boucle**. Le premier écho les traverse
  une fois, le deuxième deux fois : les échos s'amincissent (`HPF`) ou
  s'assombrissent (`LPF`) de tour en tour, et s'éteignent plus vite
  que la réinjection seule ne le ferait. `HPF` à 0 et `LPF` à 20 000 :
  hors circuit, l'écran écrit `OFF`.
- **`REV`** (`delay.reverb`) : envoi des échos à la réverbe, pris avant
  `VOL`. À 0, les échos sortent secs. Il ouvre la réverbe à lui seul,
  même sans case `REV` dans la partie.
- **`VOL`** (`delay.volume`) : niveau du retour, plein par défaut. À 0
  avec `REV` monté, on n'entend plus les échos, seulement leur salle.

Hors de la page, sur la page `BUS` :

- **`RISE`** (`delay.rise`) : chaque tour de la réinjection monte (ou descend) du
  nombre de demi-tons choisi, de -12 à +12. À 7, le premier écho est à
  la note, le deuxième une quinte au-dessus, le troisième une neuvième.
  À 0, hors circuit.

## La réverbe

Une réverbe imite une salle : le son part, touche les murs, revient
par mille chemins de longueurs différentes, et ces retours se fondent
en une queue qui s'éteint. Trois choses font le caractère d'une salle,
et la page `FX.REV` les règle toutes les trois : le temps que met le
premier retour à arriver (`PRE`), le temps que met la queue à
s'éteindre (`DEC`), et la vitesse à laquelle les aigus s'y perdent
(`FREQ`, `GAIN`) ; une salle aux murs nus garde ses aigus, une salle
tendue de rideaux les étouffe. Les trois dernières cases ne décrivent
pas la salle mais ce qu'on y envoie (`HPF`, `LPF`) et combien on en
entend (`VOL`).

Il n'y a qu'une salle, sans réglage de taille, et la page reprend case
pour case celle des machines Elektron :

```
PRE  DEC  FREQ  GAIN  |  HPF  LPF  –  VOL
```

Exemple, le patch `essais/fx-reverbe-claire` : des notes courtes, une
salle de 4 s qui part 80 ms après la note, claire dans l'aigu et
allégée dans le grave.

```json
"params": { "fx1.type": "REV", "fx1.value": 0.6 },
"bus": {
  "reverb.pre": 80, "reverb.time": 4, "reverb.freq": 9000, "reverb.gain": 0.6,
  "reverb.hpf": 250, "reverb.lpf": 9000, "reverb.volume": 0.3
}
```

- **`PRE`** (`reverb.pre`) : pré-délai, en ms, de 0 à 250. La salle
  ne répond qu'après ce temps : la note reste nette devant, la queue
  arrive derrière. À 160 BPM, une double croche dure 94 ms (240 / 160
  / 16 = 0,094 s) : `PRE` 80 décolle la salle de presque une double
  croche. À 0, hors circuit. Tourné pendant que la salle sonne, il peut
  faire un clic : la lecture saute, sans fondu.
- **`DEC`** (`reverb.time`) : le temps que met la queue à perdre
  60 dB, de 0.3 s (une pièce) à 12 s (une nappe qui ne finit pas), 3 s
  par défaut. Le réglage peut bouger pendant que la queue sonne.
- **`FREQ`** (`reverb.freq`) et **`GAIN`** (`reverb.gain`) : l'amorti
  des aigus de la queue. Le son tourne dans la salle, un tour toutes
  les 30 à 62 ms ; à chaque tour, ce qui est au-dessus de `FREQ` est
  rabattu, sauf la part `GAIN`. `GAIN` à 0 (défaut) : les aigus
  s'éteignent bien avant le reste, la queue s'assombrit en durant, à
  partir de 5 kHz par défaut. `GAIN` à 1 : rien n'est rabattu, les
  aigus durent autant que le grave, la queue est brillante, presque
  métallique, et `FREQ` ne compte plus. Entre les deux, `FREQ` choisit
  d'où part l'amorti, de 500 Hz (salle feutrée) à 16 kHz (presque rien
  d'amorti), et `GAIN` sa force.
- **`HPF`** (`reverb.hpf`) et **`LPF`** (`reverb.lpf`) : un passe-haut
  et un passe-bas 12 dB sur **ce qui entre** dans la réverbe, une seule
  fois (ceux du delay sont dans sa boucle et agissent à chaque tour).
  `HPF` à 200 : une basse garde son grave net dans le son direct, seul
  son haut résonne. `LPF` vers 3 000 : la salle ne reçoit pas les
  attaques, elle reste derrière. `HPF` à 0 et `LPF` à 20 000 : hors
  circuit, l'écran écrit `OFF`. Le son direct n'est pas touché.
- **`VOL`** (`reverb.volume`) : niveau du retour, de 0 à 1. Le défaut,
  0.27, est le niveau où un envoi `REV` à fond donne une queue aussi
  forte que le son. Au-dessus, la salle passe devant : 0.54 la double
  (+6 dB). À 0, on ne l'entend plus, mais elle tourne encore.

`FREQ` et `GAIN` ne se règlent pas en dB comme une étagère de table de
mixage : ils agissent à chaque tour de la queue, donc sur sa durée dans
l'aigu, pas sur son timbre d'un coup. `LPF`, lui, agit une fois, avant
la salle.

## Le chorus

Un chorus double le son : il en fait des copies très légèrement en
retard, dont le retard bouge lentement. L'oreille n'entend pas un écho
(12 ms, c'est trop court) mais plusieurs instruments qui jouent la même
chose sans être tout à fait ensemble, comme un pupitre de violons au
lieu d'un seul. Comme les copies de gauche et de droite ne bougent pas
en même temps, le son s'élargit.

Depuis la version 0.79, le chorus n'est plus un effet de la partie mais
un **envoi commun**, comme le delay et la réverbe et comme sur les
machines Elektron : il n'y en a qu'un pour les deux parties, la case
`CHOR` dit combien la partie lui envoie, et il **ajoute** ses voix au
son, qui reste entier. La place de la case dans la chaîne ne change
donc plus rien. La page :

```
DEP  SPD  HPF  WID  |  DEL  REV  –  VOL
```

Exemple, le patch `essais/fx-chorus` : une nappe élargie, chorus lent.

```json
"params": { "fx1.type": "CHOR", "fx1.value": 0.9 },
"bus": { "chorus.speed": 0.5814823 }
```

![Page FX.CHOR du patch fx-chorus](img/18c-icone-page-chor.svg)

- **`DEP`** (`chorus.depth`) : de combien le retard des voix bouge
  autour de 12 ms, en ms, de 0 à 8, 4 par défaut. À 0, les voix ne
  bougent plus : il reste un doublage fixe, qui creuse le son sans
  l'animer. Vers 8, le désaccord s'entend, surtout à vitesse élevée.
- **`SPD`** (`chorus.speed`) : la vitesse du mouvement, de 0.1 à 5 Hz,
  0.6 par défaut. Lente, la nappe respire ; au-delà de 3 Hz, c'est un
  vibrato d'orgue.
- **`HPF`** (`chorus.hpf`) : rien n'entre dans le chorus en dessous,
  en Hz, 150 par défaut (pente de 24 dB). Le grave reste au centre et
  ne flotte pas. À 0, hors circuit, l'écran écrit `OFF`.
- **`WID`** (`chorus.width`) : largeur des voix, de -1 à 1. À 0,
  telles quelles ; à -1, mono : le chorus épaissit sans élargir ; vers
  1, ce qui distingue la gauche de la droite est amplifié.
- **`DEL`** (`chorus.delay`) et **`REV`** (`chorus.reverb`) : envois
  des voix au delay et à la réverbe, à 0 par défaut. Chacun ouvre son
  effet à lui seul, même sans case `DLY` ou `REV` dans la partie.
- **`VOL`** (`chorus.volume`) : niveau des voix, 0.5 par défaut. Avec
  la case `CHOR` à fond, les voix sortent à moitié du niveau du son.

Ce qui a changé de son : avant, le chorus remplaçait une part de l'aigu
du son par ses voix, et sa profondeur suivait le niveau de la case ;
il ajoute maintenant ses voix au son entier, à profondeur fixe. Les 24
patchs de la bibliothèque qui portent `CHOR` sont un peu plus forts et
plus larges, et sont à réécouter. Un chorus placé avant une saturation
ne passe plus dedans.

## L'ancien coupe-bas

Jusqu'à la version 0.78, un seul réglage, `lowcut`, retirait le grave
de ce qui entrait dans le delay et dans la réverbe. Il a laissé la
place aux deux `HPF`. Un ancien patch se charge toujours : sa valeur va
à `delay.hpf` et à `reverb.hpf` (celui des deux que le patch cite
lui-même l'emporte), la sauvegarde écrit les deux noms.

Côté réverbe le son est le même. Côté delay non : `lowcut` agissait une
fois, à l'entrée ; `delay.hpf` agit à chaque tour. Le premier écho est
identique, les suivants perdent un peu plus de grave à chaque fois.

## Où vivent ces réglages

Les réglages du bus appartiennent au moteur, pas à la partie : les deux
parties partagent le même delay et la même salle, et chacune y envoie
par ses propres cases `DLY` et `REV`. En attendant le projet, un patch
peut poser ces réglages par un objet `"bus"`, à côté de `"params"`. Les
noms s'y écrivent sans le préfixe `bus.`. Seul le patch de la partie 1
est écouté : un patch chargé dans la partie 2 ne change jamais le bus,
même s'il porte un objet `"bus"`.

- Un patch **avec** objet `"bus"` : les réglages cités prennent leur
  valeur, les autres leur valeur par défaut.
- Un patch **sans** objet `"bus"` : le bus garde ses réglages du
  moment.
- **La sauvegarde écrit au plus court** : un réglage du bus revenu à
  son défaut quitte l'objet `"bus"`. L'objet reste, même vide : c'est
  lui qui dit que le patch règle le bus. `"bus": {}` veut donc dire
  « ce patch remet le bus à ses défauts ».
- Charger un patch vide le delay et la réverbe quand l'autre partie
  est éteinte. Si elle est allumée, les queues continuent : sa queue
  n'est pas coupée.

## Pièges

- **Un envoi fort dans une réinjection forte sature.** Le retour du
  delay est borné, mais la somme des échos peut dépasser le plein
  niveau et faire plonger le plafond de sortie. `DLY` 0.4 à 0.5 et
  `delay.feedback` 0.5 à 0.6 sont un point de départ.
- **La réverbe est mono à l'entrée** : la position stéréo d'un son n'y
  survit pas, la queue est large mais centrée.
- **La ligne du delay dure 4 secondes** : une mesure entière à 60 BPM.
  En dessous de 60 BPM, les temps les plus longs sont raccourcis à 4 s.
- **Le ping-pong met l'entrée en mono** : la position stéréo du son
  envoyé ne survit pas dans les échos.
- **`WID` à droite sur un ping-pong** fait sortir chaque écho d'un côté
  et, plus faible et en opposition de phase, de l'autre : large au
  casque, mais une partie des échos disparaît en mono. À vérifier sur
  la sono avant de s'y fier.
- **Des filtres serrés tuent les échos** : `HPF` au-dessus de `LPF`, il
  ne reste presque rien dès le deuxième tour.
- **Un ancien patch écrit le temps par son nom** (`"3/16"`) : il est
  encore lu ; la sauvegarde écrit le nombre.
- **`delay.rise` vers le haut s'éteint vite** : chaque tour perd son
  aigu, les échos montent puis disparaissent.
- **Pas de gel du delay** (`FRZ` de `miss-track`) : c'est un effet de
  boucle, il n'est pas repris.

## Recettes

| But | Réglages |
|---|---|
| écho de dub | `DLY` 0.45, `delay.time` 24, `delay.feedback` 0.55, `delay.hpf` 200 |
| écho de dub qui s'assombrit | le même, `delay.lpf` 2500, `delay.feedback` 0.7 |
| doublage serré | `DLY` 0.3, `delay.time` 8, `delay.feedback` 0.2 |
| ping-pong en croches | `DLY` 0.6, `delay.time` 16, `delay.ping` `ON`, `delay.feedback` 0.6 |
| échos lointains, sans le son direct des échos | `DLY` 0.5, `delay.reverb` 0.8, `delay.volume` 0.2, `reverb.time` 4 |
| nappe large | `CHOR` 0.9, `chorus.speed` 0.6 |
| doublage fixe, sans mouvement | `CHOR` 0.6, `chorus.depth` 0, `chorus.width` 1 |
| chorus noyé dans la salle | `CHOR` 0.7, `chorus.reverb` 0.6, `chorus.volume` 0.3 |
| salle discrète | `REV` 0.2, `reverb.time` 1.5 |
| nappe noyée | `REV` 0.5, `reverb.time` 6, `reverb.hpf` 100 |
| salle qui laisse la note devant | `REV` 0.4, `reverb.pre` 80, `reverb.time` 2.5 |
| salle claire | `REV` 0.4, `reverb.freq` 9000, `reverb.gain` 0.6, `reverb.hpf` 250 |
| salle sourde, loin derrière | `REV` 0.5, `reverb.freq` 1500, `reverb.lpf` 3000, `reverb.time` 5 |
| échos qui s'envolent | `DLY` 0.5, `delay.time` 32, `delay.feedback` 0.7, `delay.rise` 7, `REV` 0.25 |

Quoi écouter (patchs `fx-delay`, `fx-ping-pong`, `fx-reverbe`, `fx-reverbe-claire`, `fx-echo-montant`,
rendus avec et sans le bus, option `--tail 6` pour laisser finir la
queue) : les échos tombent-ils sur le temps ; la queue de la réverbe
finit-elle sans grain ni battement ; les échos montants restent-ils
musicaux ou deviennent-ils aigres.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `bus.delay.time` | temps du delay, en 128es de mesure, sur le tempo (page `FX.DLY`, `TIME`) | 1 à 128 | 24 (3/16 de mesure) |
| `bus.delay.ping` | ping-pong : les échos alternent gauche, droite (`X`) | `OFF`, `ON` | `OFF` |
| `bus.delay.width` | largeur du retour : -1 mono, 0 tel quel, 1 côtés doublés (`WID`) | -1 à 1 | 0 |
| `bus.delay.feedback` | réinjection du delay (page `FX.DLY`, `FDBK`) | 0 à 0.95 | 0.5 |
| `bus.delay.hpf` | passe-haut dans la boucle, en Hz (0 : hors circuit ; `HPF`) | 0 à 2000 | 0 |
| `bus.delay.lpf` | passe-bas dans la boucle, en Hz (20 000 : hors circuit ; `LPF`) | 200 à 20000 | 20000 |
| `bus.delay.reverb` | envoi des échos à la réverbe, pris avant le niveau du retour (`REV`) | 0 à 1 | 0 |
| `bus.delay.volume` | niveau du retour du delay (`VOL`) | 0 à 1 | 1 |
| `bus.delay.rise` | demi-tons ajoutés à chaque tour de la réinjection (page `BUS`, `RISE`) | -12 à 12 | 0 |
| `bus.reverb.pre` | pré-délai de la réverbe, en ms (0 : hors circuit ; page `FX.REV`, `PRE`) | 0 à 250 | 0 |
| `bus.reverb.time` | durée de la queue de la réverbe (-60 dB), en secondes (`DEC`) | 0.3 à 12 | 3 |
| `bus.reverb.freq` | pied de l'amorti des aigus de la queue, en Hz (`FREQ`) | 500 à 16000 | 5000 |
| `bus.reverb.gain` | part des aigus gardée à chaque tour de la queue : 0 amorti entier, 1 aucun (`GAIN`) | 0 à 1 | 0 |
| `bus.reverb.hpf` | passe-haut à l'entrée de la réverbe, en Hz (0 : hors circuit ; `HPF`) | 0 à 2000 | 0 |
| `bus.reverb.lpf` | passe-bas à l'entrée de la réverbe, en Hz (20 000 : hors circuit ; `LPF`) | 200 à 20000 | 20000 |
| `bus.reverb.volume` | niveau du retour de la réverbe (`VOL`) | 0 à 1 | 0.27 |
| `bus.chorus.depth` | écart du retard des voix du chorus autour de 12 ms, en ms (page `FX.CHOR`, `DEP`) | 0 à 8 | 4 |
| `bus.chorus.speed` | vitesse du chorus, en Hz (`SPD`) | 0.1 à 5 | 0.6 |
| `bus.chorus.hpf` | rien n'entre dans le chorus en dessous, en Hz (0 : hors circuit ; `HPF`) | 0 à 2000 | 150 |
| `bus.chorus.width` | largeur des voix : -1 mono, 0 telles quelles, 1 côtés doublés (`WID`) | -1 à 1 | 0 |
| `bus.chorus.delay` | envoi des voix au delay (`DEL`) | 0 à 1 | 0 |
| `bus.chorus.reverb` | envoi des voix à la réverbe (`REV`) | 0 à 1 | 0 |
| `bus.chorus.volume` | niveau des voix (`VOL`) | 0 à 1 | 0.5 |
| `bus.drive` | overdrive de toute la sortie, avant le plafond (0 : hors circuit ; page `BUS`, `DRV`) | 0 à 1 | 0 |
| `bus.ceiling` | plafond de sortie de l'app, en dBFS, en crête vraie (page `BUS`, `CEIL`) ; sans effet sur le rendu hors ligne | -12 à 0 | -6 |
