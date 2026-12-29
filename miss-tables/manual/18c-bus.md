# Bus : delay et réverbe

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
"bus": { "delay.feedback": 0.55, "lowcut": 200 }
```

Le temps du delay n'est pas écrit : 24, son défaut, soit 24 / 128 de
mesure, la croche pointée.

Trajet :

```
partie (après ses effets et GAIN) = P

P ------------------------------------------------> (+) -> overdrive -> limiteur -> sortie
P x DLY -> coupe-bas -> delay -> échos D -> largeur, VOL -> (+)
P x REV + D x delay.reverb -> coupe-bas -> réverbe ------> (+)
```

## Trois pages sur les écrans

Les réglages du bus sont rangés comme ceux des autres effets, dans le
menu des réglages (touche `X` du Mac, voir « Effets », « Les pages de
réglages ») : la page du delay et celle de la réverbe apparaissent
quand leur case est posée, la page `BUS` est toujours la dernière.

| Page | Quand elle apparaît | Cases |
|---|---|---|
| `FX.DLY` | une case `DLY` est posée | `TIME` `X` `WID` `FDBK` à gauche, `HPF` `LPF` `REV` `VOL` à droite : case pour case la page delay des machines Elektron (voir « Le delay ») |
| `FX.REV` | une case `REV` est posée | `DEC` (case 2) : la durée de la queue |
| `BUS` | toujours, en dernier | `RISE` : la montée des échos ; `DRV` : l'overdrive ; `LCUT` : le coupe-bas, commun au delay et à la réverbe |

Exemple : allonger les échos du patch `fx-delay`. Touche `X` : la page
`FX.DLY` s'affiche, le patch portant une case `DLY`. Encodeur 4
(`FDBK`) vers la droite : les losanges se multiplient, les échos durent.
Flèche bas jusqu'à `BUS`, encodeur 3 (`LCUT`) : le grave quitte les
échos.

La page `FX.DLY` du patch `fx-ping-pong`, qui règle ses huit cases :

![Page FX.DLY du patch fx-ping-pong](img/18c-icone-page-dly.svg)

![Page BUS du patch fx-delay](img/18c-icone-page-bus.svg)

La page `FX.DLY` est complète. La page `FX.REV` a encore des cases
vides : `DEC` est à la place qu'il occupe sur la page réverbe des
machines Elektron ; le pré-délai, l'amorti des aigus, les filtres et le
niveau du retour viendront aux places voisines. `LCUT` quittera alors
la page `BUS`.

Ces pages ne font rien entendre à elles seules : elles règlent un delay
et une réverbe dans lesquels rien n'entre tant qu'aucune case d'une
partie n'envoie (voir « Les deux envois »). C'est pourquoi `FX.DLY` et
`FX.REV` n'apparaissent qu'avec leur case. Seul `DRV` agit sans envoi.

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

Une seule salle, sans réglage de taille. `reverb.time` est le temps que
met la queue à perdre 60 dB : 0.3 s (une pièce) à 12 s (une nappe qui
ne finit pas), 3 s par défaut. Le réglage peut bouger pendant que la
queue sonne : elle prend la nouvelle pente en 50 ms environ.

## Le coupe-bas

`lowcut` retire le grave de ce qui entre dans le delay et dans la
réverbe, en Hz (0 : hors circuit). À 200, une basse garde son grave net
dans le son direct et seul son haut résonne. Le son direct n'est pas
touché.

`lowcut` agit une fois, à l'entrée ; `HPF` du delay agit à chaque
tour. Les deux se cumulent. `lowcut` restera le coupe-bas des deux
entrées tant que la réverbe n'a pas son propre `HPF`.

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
  niveau et faire plonger le limiteur de sortie. `DLY` 0.4 à 0.5 et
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
| écho de dub | `DLY` 0.45, `delay.time` 24, `delay.feedback` 0.55, `lowcut` 200 |
| écho de dub qui s'assombrit | le même, `delay.lpf` 2500, `delay.feedback` 0.7 |
| doublage serré | `DLY` 0.3, `delay.time` 8, `delay.feedback` 0.2 |
| ping-pong en croches | `DLY` 0.6, `delay.time` 16, `delay.ping` `ON`, `delay.feedback` 0.6 |
| échos lointains, sans le son direct des échos | `DLY` 0.5, `delay.reverb` 0.8, `delay.volume` 0.2, `reverb.time` 4 |
| salle discrète | `REV` 0.2, `reverb.time` 1.5 |
| nappe noyée | `REV` 0.5, `reverb.time` 6, `lowcut` 100 |
| échos qui s'envolent | `DLY` 0.5, `delay.time` 32, `delay.feedback` 0.7, `delay.rise` 7, `REV` 0.25 |

Quoi écouter (patchs `fx-delay`, `fx-ping-pong`, `fx-reverbe`, `fx-echo-montant`,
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
| `bus.lowcut` | coupe-bas à l'entrée du delay et de la réverbe, en Hz (0 : hors circuit ; page `BUS`, `LCUT`) | 0 à 1000 | 0 |
| `bus.reverb.time` | durée de la queue de la réverbe (-60 dB), en secondes (page `FX.REV`, `DEC`) | 0.3 à 12 | 3 |
| `bus.drive` | overdrive de toute la sortie, avant le limiteur (0 : hors circuit ; page `BUS`, `DRV`) | 0 à 1 | 0 |
