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
  `FILT` et `GAIN`, dont le neutre est au centre.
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
  à crans (`COMB2`, `NOISE2`) sautent d'un cran à l'autre.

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
- **Rien ne module un effet pour l'instant** : une route ne peut pas
  viser `fxN.value`, les valeurs sont fixes dans le patch.
- **Pas encore là** : porte, trous, flanger, `LFO` de case (voir
  « État d'avancement »).

## Recettes

| But | Réglages |
|---|---|
| basse qui mord sans boue | `LOFI` 0.3 à 0.4, puis `KILL` 0.3 |
| son 8 bits | `LOFI` 0.8, puis `FILT` -0.35 (passe-bas à 2,9 kHz) pour ôter l'aigreur du repliement, `GAIN` -0.3 |
| nappe large | `CHOR` 0.9, `CHOR2` 0.45 |
| accord métallique | `COMB` 0.5, `COMB2` sur la tonique du morceau |
| téléphone | `FILT` 0.5 (passe-haut), `fx.filt.res` 0.8, `LOFI` 0.3 avant |
| vinyle | `NOISE` 0.4, `NOISE2` sur `DUST`, `fx.noise.level` 0.1 |
| souffle derrière une nappe | `NOISE` 0.7, `NOISE2` sur `UP`, `fx.noise.level` 0.07 |

Quoi écouter (patchs `fx-lofi`, `fx-broyeur`, `fx-filtre`, `fx-chorus`,
`fx-peigne`, `fx-souffle`, chacun rendu avec et sans ses effets) : la
basse garde-t-elle sa note sous `LOFI` ; le chorus élargit-il sans
faire flotter la hauteur ; le peigne sonne-t-il à sa note ; le souffle
couvre-t-il le son ou reste-t-il derrière.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `fxN.type` | paramètre d'effet tenu par la case `N` (1 à 8) | `OFF`, `FILT`, `KILL`, `LOFI`, `COMB`, `COMB2`, `CHOR`, `CHOR2`, `NOISE`, `NOISE2`, `GAIN`, `DLY`, `REV` | `OFF` |
| `fxN.value` | valeur de la case `N` | 0 à 1 ; -1 à 1 pour `FILT` et `GAIN` | 0 |
| `fx.filt.res` | résonance de `FILT` | 0 à 1 | 0.2 |
| `fx.noise.level` | niveau du souffle de `NOISE` (1 : -6 dBFS en crête) | 0 à 1 | 0.25 |
| `fx.noise.res` | résonance des filtres de `NOISE` (Q) | 0.5 à 16 | 4 |
