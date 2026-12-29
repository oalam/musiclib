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
"bus": { "delay.time": "3/16", "delay.feedback": 0.55, "lowcut": 200 }
```

Trajet :

```
partie (après ses effets et GAIN) = P

P ------------------------------------------------> (+) -> overdrive -> limiteur -> sortie
P x DLY -> coupe-bas -> delay -> échos D ---------> (+)
(P + D) x REV -> coupe-bas -> réverbe ------------> (+)
```

## Trois pages sur les écrans

Les réglages du bus sont rangés comme ceux des autres effets, dans le
menu des réglages (touche `X` du Mac, voir « Effets », « Les pages de
réglages ») : la page du delay et celle de la réverbe apparaissent
quand leur case est posée, la page `BUS` est toujours la dernière.

| Page | Quand elle apparaît | Cases |
|---|---|---|
| `FX.DLY` | une case `DLY` est posée | `TIME` (case 1) : le temps, dessiné par l'écart des échos ; `FDBK` (case 4) : la réinjection, des losanges emboîtés |
| `FX.REV` | une case `REV` est posée | `DEC` (case 2) : la durée de la queue |
| `BUS` | toujours, en dernier | `RISE` : la montée des échos ; `DRV` : l'overdrive ; `LCUT` : le coupe-bas, commun au delay et à la réverbe |

Exemple : allonger les échos du patch `fx-delay`. Touche `X` : la page
`FX.DLY` s'affiche, le patch portant une case `DLY`. Encodeur 4
(`FDBK`) vers la droite : les losanges se multiplient, les échos durent.
Flèche bas jusqu'à `BUS`, encodeur 3 (`LCUT`) : le grave quitte les
échos.

![Page FX.DLY du patch fx-delay](img/18c-icone-page-dly.svg)

![Page BUS du patch fx-delay](img/18c-icone-page-bus.svg)

Les pages `FX.DLY` et `FX.REV` ont des cases vides : `TIME`, `FDBK` et
`DEC` sont aux places qu'ils occupent sur les pages delay et réverbe
des machines Elektron ; le ping-pong, la largeur, les filtres dans la
boucle, le pré-délai et les niveaux de retour viendront aux places
voisines. `LCUT` quittera alors la page `BUS` pour un coupe-bas par
effet.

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
- **Les échos passent dans la réverbe**, au niveau de l'envoi `REV`.
  Avec `REV` à 0, les échos restent secs.
- À 0 partout et queues finies, le bus est éteint : le son sort intact,
  échantillon par échantillon, et le bus ne coûte rien.

## Le delay

- **Temps** (`delay.time`) : `1/16`, `1/8`, `3/16` ou `1/4` de mesure,
  calé sur le tempo. Avec une clock MIDI, c'est le tempo mesuré ; sans
  clock, 120 BPM ; dans l'outil de rendu, 160 BPM. Quand le tempo
  change, le temps glisse (la hauteur des échos bouge un instant, comme
  sur un delay à bande).
- **Réinjection** (`delay.feedback`) : part de chaque écho renvoyée dans
  la ligne. 0 : un seul écho. 0.5 : chaque écho à moitié du précédent.
  0.95 : les échos durent très longtemps. Le retour perd un peu d'aigu
  et de grave à chaque tour.
- **`delay.rise`** : chaque tour de la réinjection monte (ou descend) du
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
- **Sous 60 BPM, le temps `1/4` est raccourci** : la ligne du delay
  dure une seconde.
- **`delay.rise` vers le haut s'éteint vite** : chaque tour perd son
  aigu, les échos montent puis disparaissent.
- **Pas de gel du delay** (`FRZ` de `miss-track`) : c'est un effet de
  boucle, il n'est pas repris.

## Recettes

| But | Réglages |
|---|---|
| écho de dub | `DLY` 0.45, `delay.time` `3/16`, `delay.feedback` 0.55, `lowcut` 200 |
| doublage serré | `DLY` 0.3, `delay.time` `1/16`, `delay.feedback` 0.2 |
| salle discrète | `REV` 0.2, `reverb.time` 1.5 |
| nappe noyée | `REV` 0.5, `reverb.time` 6, `lowcut` 100 |
| échos qui s'envolent | `DLY` 0.5, `delay.time` `1/4`, `delay.feedback` 0.7, `delay.rise` 7, `REV` 0.25 |

Quoi écouter (patchs `fx-delay`, `fx-reverbe`, `fx-echo-montant`,
rendus avec et sans le bus, option `--tail 6` pour laisser finir la
queue) : les échos tombent-ils sur le temps ; la queue de la réverbe
finit-elle sans grain ni battement ; les échos montants restent-ils
musicaux ou deviennent-ils aigres.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `bus.delay.time` | temps du delay, en part de mesure, sur le tempo (page `FX.DLY`, `TIME`) | `1/16`, `1/8`, `3/16`, `1/4` | `3/16` |
| `bus.delay.feedback` | réinjection du delay (page `FX.DLY`, `FDBK`) | 0 à 0.95 | 0.5 |
| `bus.delay.rise` | demi-tons ajoutés à chaque tour de la réinjection (page `BUS`, `RISE`) | -12 à 12 | 0 |
| `bus.lowcut` | coupe-bas à l'entrée du delay et de la réverbe, en Hz (0 : hors circuit ; page `BUS`, `LCUT`) | 0 à 1000 | 0 |
| `bus.reverb.time` | durée de la queue de la réverbe (-60 dB), en secondes (page `FX.REV`, `DEC`) | 0.3 à 12 | 3 |
| `bus.drive` | overdrive de toute la sortie, avant le limiteur (0 : hors circuit ; page `BUS`, `DRV`) | 0 à 1 | 0 |
