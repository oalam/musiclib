# Filtres

Un filtre retire une partie du son : le passe-bas laisse le grave et
coupe l'aigu, comme une porte qu'on ferme sur une pièce où l'on joue de
la musique. Le cutoff est la fréquence où la coupe commence ; la
résonance ajoute une bosse juste à cet endroit, jusqu'à siffler. Faire
bouger le cutoff pendant la note est le geste le plus connu de la
synthèse. Chaque circuit célèbre a son caractère, d'où la longue liste
de types. Les deux filtres viennent après les opérateurs et la source,
avant l'ampli.

Exemple : `patches/essais/filtre.json` passe deux scies dans un `LP MS20` fermé
à 180 Hz. `filter1.env` à 0.45 laisse l'enveloppe 1 l'ouvrir de
4,5 octaves à chaque note, et la vélocité l'ouvre d'une octave de plus
par une route.

```bash
~/.cache/miss-tables/build/miss-tables-render patches/essais/filtre.json ~/Desktop/filtre.wav --os 2
```

## Chemin du signal

```
OP 1 à 4 --> niveau, panoramique --> pied / largeur --+--> FILTRE 1 --+--> ampli --> sortie
source ----------------------------^                  +--> FILTRE 2 --+
```

- Les filtres sont en stéréo : le panoramique de chaque opérateur est
  avant eux. L'ampli (`amp.*`) est après.
- **`filter.routing` sur `SER`** (défaut) : tout passe dans le filtre 1,
  puis dans le filtre 2. `opN.filter2` est sans effet.
- **Sur `PAR`** : chaque opérateur se partage entre les deux filtres par
  `opN.filter2` (0 = tout au filtre 1, 1 = tout au filtre 2), et les deux
  sorties s'additionnent. Exemple : `patches/essais/deux-filtres.json`.
- **Le pied / largeur** (`filter.base`, `filter.width`) passe avant les
  deux filtres, en `SER` comme en `PAR` : voir « Pied / largeur » plus
  bas. Neutre par défaut, il n'est alors pas calculé. `filter.bw` sur
  `POST` le déplace après les deux filtres et l'ampli de la voix.
- Un filtre sur `OFF` (défaut) laisse passer le signal tel quel : un
  patch qui ne cite aucun filtre sonne comme s'il n'y avait pas de filtre.

## Les réglages à l'écran

![Page du filtre 1 du patch filtre](img/16-icone-page-filtre.svg)

L'écran de gauche reprend la rangée des Elektron : coupure, résonance,
type, enveloppe. `CUT` et `RES` partagent une seule courbe de réponse,
dessinée sur leurs deux cases : les graves à gauche, les aigus à
droite, de 20 Hz à 20 kHz. `TYP`, à leur droite, en garde une petite,
la forme du type choisi, qui ne bouge pas avec les réglages ; `ENV`
ferme la rangée. `MRPH` a sa case à elle, en tête de l'écran de
droite, suivie de `DRV`, qui dessine la courbe de transfert de la
saturation, de plus en plus coudée. `ENV` montre une silhouette
d'enveloppe, vers le haut ou vers le bas selon le signe. `ROUT`,
commun aux deux filtres, écrit `SER` ou `PAR` sur une pilule, en
dernière case. Sur la page 1 du filtre 1 la case 7 est vide : `KEY`
(une pente posée sur un clavier) est sur sa page 2, décrite plus bas.
Le filtre 2 n'a qu'une page et garde `KEY` en case 7. La coupure
déplace la courbe, le type en change la forme et la pente. C'est une
courbe **dessinée par famille de type** (passe-bas, passe-bande,
passe-haut, notch, peigne, voyelle), pas la réponse mesurée de chaque
type : deux passe-bas de même pente ont la même vignette.

![Vignette de filter1.res à 0,9](img/16-icone-resonance.svg)

La résonance lève une bosse à la coupure.

## Pied / largeur : la page 2 du filtre 1

Le pied / largeur est un second filtre, plus simple, placé devant les
deux autres. Il ne garde qu'une bande du son : `BASE` dit où la bande
commence (le pied), `WDTH` dit jusqu'où elle monte (la largeur). On
peut le voir comme une fenêtre qu'on déplace sur le spectre : monter
`BASE` retire le grave, descendre `WDTH` retire l'aigu, et les deux
ensemble ne laissent qu'une tranche, que `BASE` promène alors du grave
à l'aigu. Il n'a ni résonance ni caractère : il sert à dégager de la
place (retirer le grave d'une nappe sous une basse, l'aigu d'une basse
sous un charley) pendant que le filtre à types fait le son. C'est le
filtre base-width des Elektron, à la même place dans la chaîne.

Exemple : `patches/essais/pied-largeur.json` joue deux scies sans
filtre à types, dans une bande de 2,5 octaves (`filter.width` à 0.25)
dont le pied part de 80 Hz (`filter.base` à 0.2). Le LFO 1 promène le
pied par une route : la tranche monte et descend.

```bash
~/.cache/miss-tables/build/miss-tables-render patches/essais/pied-largeur.json ~/Desktop/pied-largeur.wav --os 2
```

![Page 2 du filtre 1 du patch pied-largeur](img/16-icone-page-filtre-2.svg)

On y arrive par les flèches de page depuis `FILTER1`, ou par un second
appui sur le bouton d'écran `FILTER` (qui parcourt `FILTER1`, sa
page 2, `FILTER2`, puis le résonateur). C'est, case pour case, la
page 2 du filtre du Digitone II :

| Case | Nom | Réglage | Sur le Digitone II |
|---|---|---|---|
| 1 | `DEL` | `env1.delay`, retard de l'enveloppe du filtre | `DEL` |
| 4 | `KEY` | `filter1.key`, suivi de clavier du filtre 1 | `KEY.T` |
| 5 | `BASE` | `filter.base`, pied de la bande | `BASE` |
| 6 | `WDTH` | `filter.width`, largeur de la bande | `WDTH` |
| 7 | `BWRT` | `filter.bw`, pied / largeur avant (`PRE`) ou après (`POST`) les filtres | `BW.RT` |
| 8 | `RSET` | `env1.reset`, reprise de l'enveloppe du filtre | `RSET` |

Les cases 2 et 3 sont vides, comme sur le Digitone II.

**`DEL`, le retard.** L'enveloppe du filtre est l'enveloppe libre 1
(`env1`), celle que `filterN.env` branche sur les coupures. `DEL` la
fait attendre avant son attaque : la note sonne tout de suite, le
coup de filtre arrive après. De 0 à 10 secondes, avec la course des
autres durées (fine en bas, large en haut). Le dessin montre une
courbe à plat qui finit par monter ; le plat s'allonge avec la valeur.

- Le retard vaut pour tout ce que `env1` pilote : les deux coupures,
  l'accent, et les routes dont `env1` est la source. Les enveloppes 2
  et 3, celle de l'ampli et celles des opérateurs n'attendent pas.
- Une note relâchée pendant le retard passe au relâchement sans avoir
  attaqué : le coup de filtre n'a pas lieu.
- Le retard est lu au début de la note ; ce n'est pas une destination
  de route, comme les autres durées.

**`RSET`, la reprise.** Il décide de ce que fait l'enveloppe du filtre
quand une note reprend une voix qui sonne encore.

| `RSET` | À la note |
|---|---|
| `OFF` (défaut) | l'enveloppe remonte d'où elle était : pas de saut, les notes liées s'enchaînent |
| `ON` | elle repart de zéro : chaque note a son coup de filtre entier |

- **Il ne s'entend qu'en `MONO` ou sur une voix volée.** En `POLY`
  avec des voix libres, une note neuve part toujours de zéro : les
  deux positions sonnent pareil. En `LEGATO`, une note liée ne relance
  aucune enveloppe, `RSET ON` compris.
- Le défaut est `OFF`, à l'inverse du Digitone II (`ON`) : c'est le
  comportement qu'avaient les patchs avant ce réglage.
- Sur `ON`, la coupure saute d'un coup à la note : sur un filtre très
  résonant, on peut entendre un clic. Il n'est pas lissé.

**`BWRT`, la place du pied / largeur.** Sur `PRE` (défaut) la bande
est taillée avant les filtres à types : la résonance et le `drive` du
filtre travaillent sur ce qui reste, et peuvent rajouter du son hors
de la bande. Sur `POST` elle est taillée après les deux filtres et
l'ampli de la voix, avant le résonateur : elle rabote aussi ce que le
filtre a ajouté (un sifflement de résonance, les harmoniques du
`drive`). En `PAR`, `POST` travaille sur la somme des deux filtres.
La case écrit `PRE FLTR` ou `POST FLTR`.

`BASE` et `WDTH` partagent un seul dessin, un trapèze : son bord gauche
est le pied, son bord droit le haut de la bande. Il se resserre en pic
quand `WDTH` tombe.

| `BASE` | `WDTH` | Ce qu'on entend |
|---|---|---|
| 0 | 127 | rien : état neutre, le bloc est sauté |
| 0 | moins de 127 | un passe-bas, que `WDTH` ferme |
| plus de 0 | 127 | un passe-haut, que `BASE` monte |
| au choix | 0 | un passe-bande étroit, que `BASE` déplace |

Repères chiffrés :

- **Pied** : 20 Hz x 1000^`base`. `base` 0 = 20 Hz, 0.25 = 112 Hz,
  0.5 = 632 Hz, 0.75 = 3,6 kHz, 1 = 18 kHz (plafond).
- **Haut de bande** : `width` x 10 octaves au-dessus du pied, plafonné
  à 20 kHz. `width` 0.1 = une octave, 0.3 = trois octaves.
- **Pente** : 12 dB par octave de chaque côté, sans résonance. La pente
  du base-width des Elektron n'est pas publiée dans le manuel du
  Digitone II ; celle-ci est celle de la machine `FM DRUM`, dont le
  filtre du bruit utilise le même bloc.
- **En stéréo, un par voix.** En `PAR`, il passe avant le partage : la
  bande vaut pour ce qui va au filtre 1 comme pour ce qui va au
  filtre 2. La source le traverse comme les opérateurs.
- **Modulation** : `filter.base` et `filter.width` sont des
  destinations de route, rangées avec celles de `FILTER1`. Une route
  de profondeur 0.1 déplace le pied d'un dixième de sa course, soit
  une octave. Les routes sont lues une fois par bloc.
- **Coût**, mesuré au banc sur le Mac (16 voix, `LP Fat24`, bloc de
  1 333 µs) : 8 µs de plus par bloc en x1, 19 µs en x2, 37 µs en x4
  (de 33 à 42, de 63 à 82, de 126 à 163 µs). `POST` ne coûte pas plus
  que `PRE` (41, 79 et 156 µs).
- **À l'état neutre** (`base` 0, `width` 1) rien n'est calculé : un
  patch qui ne cite pas ces deux réglages sonne exactement comme avant.
  Dès qu'on s'en écarte, un passe-haut à 20 Hz et un passe-bas à
  20 kHz entrent en circuit, inaudibles.

Jamais écouté : écrit et vérifié par la mesure seulement.

## Réglages communs

| Réglage | Effet |
|---|---|
| `filterN.cutoff` | fréquence de coupure, en Hz |
| `filterN.res` | résonance : bosse au cutoff |
| `filterN.drive` | avant le filtre : gain jusqu'à 24 dB puis écrêtage doux. À 0, rien |
| `filterN.env` | l'enveloppe 1 (`env1`) ouvre le cutoff, sans route. 1 = 10 octaves ; négatif = elle le ferme |
| `filterN.key` | le cutoff suit la note, sans route. 1 = un demi-ton par demi-ton, autour du do 4 |
| `filterN.morph` | propre à quelques types, voir plus bas |

Tout le reste passe par les routes (LFO, vélocité, pression, macros).
**Une route vers un cutoff compte en octaves** : profondeur 0.1 = une
octave, soit un dixième des 10 octaves de la plage. Enveloppe 1 et
clavier sont lus une fois par bloc ; une route d'un LFO vers un cutoff
reste calculée par bloc, même en bande audio.

## Les types

Les deux filtres choisissent dans la même liste.

| Type | Ce que c'est | À savoir |
|---|---|---|
| `LP Ldr24` | ladder 24 dB | le grave baisse quand la résonance monte ; le plus cher à calculer |
| `LP Ldr12` | ladder 12 dB | idem, plus ouvert |
| `LP Fat12`, `LP Fat24` | ladder 12 et 24 dB, grave compensé | cutoff plafonné à 9 kHz en x1, 18 kHz en x2 |
| `LP MS20`, `HP MS20` | passe-bas et passe-haut 12 dB | une saturation légère est dans le filtre, en plus du `drive` |
| `LP 3-Ler` | passe-bas 18 dB | un ladder à 3 pôles, pas le circuit Threeler |
| `BP 3-Ler`, `HP 3-Ler` | passe-bande et passe-haut du Tri-Pole | la résonance déplace la bosse du passe-bande vers l'aigu |
| `LP Stn12`, `BP Stn12`, `HP Stn12` | Steiner 12 dB | résonance écrêtée ; à 1, le filtre chante seul |
| `LP 1 Pole` | passe-bas 6 dB | `res` sans effet |
| `LP 8 Pole` | passe-bas 48 dB | coupe très raide |
| `LP Gate` | passe-bas dont le cutoff ouvre aussi le niveau | 20 Hz = silence, 20 kHz = direct ; avec `env` haut et une enveloppe 1 courte, chaque note est frappée (`patches/essais/porte.json`) |
| `Vowel` | 3 formants | `morph` : voyelle, de A (0) à U (1) par E, I, O. Cutoff au maximum : formants à leur place ; plus bas, ils descendent (2 octaves à 20 Hz). `res` les resserre. Niveau de sortie bas |
| `SVF LBH` | état variable 12 dB | `morph` : 0 passe-bas, 0.5 passe-bande, 1 passe-haut |
| `SVF LNH` | état variable 12 dB | `morph` : 0 passe-bas, 0.5 notch, 1 passe-haut |
| `LP Diode24`, `LP Diode12` | diode ladder (famille acide) | coupe plus bas que le cutoff affiché : le régler plus haut qu'ailleurs |
| `Comb +`, `Comb -` | peigne | cutoff = hauteur du peigne, `res` = réinjection, `morph` : 0 direct et retardé à parts égales, 1 retardé seul. `key` à 1 : il suit la note. Note la plus grave : 23 Hz en x1, 47 Hz en x2, 94 Hz en x4 |
| `S&H` | échantillonneur-bloqueur | cutoff = cadence ; bas, le son s'écrase en marches |
| `LP CWarp`, `BP CWarp` | cutoff warp, saturation dans le filtre | niveau très variable avec la résonance |
| `LP RWarp`, `BP RWarp` | resonance warp | idem |
| `AP` | passe-tout | ne change que la phase : s'entend en parallèle avec l'autre filtre |

Changer `filterN.type` pendant une note remet les filtres à zéro : un
clic est possible.

## Choisir un type

| But | Types | Pourquoi |
|---|---|---|
| basse qui garde son poids | `LP Fat24`, `LP Fat12` | le grave ne baisse pas quand la résonance monte |
| ligne acide | `LP Diode24`, `LP Diode12` | la résonance des diodes ; cutoff à poser plus haut qu'ailleurs |
| ladder qui s'affine | `LP Ldr24`, `LP Ldr12` | le grave recule avec la résonance (jusqu'à 14 dB sur `Ldr12`) : le son devient un sifflement |
| agressif, qui crie | `LP MS20`, `HP MS20`, les `Stn12` | saturation dans le filtre ; les `Stn12` chantent seuls à `res` 1 |
| neutre, transparent | `SVF LBH`, `SVF LNH`, `LP 1 Pole` | pas de couleur propre ; le `1 Pole` adoucit sans creuser |
| coupe nette | `LP 8 Pole` | 48 dB par octave : isoler un sous-grave, retirer un aigu sans queue |
| frappé, pincé | `LP Gate` | une seule enveloppe ferme le niveau et l'aigu |
| vocal | `Vowel` | trois formants, voyelle au `morph` |
| métallique, accordé | `Comb +`, `Comb -` | un peigne qui suit la note avec `key` à 1 |
| sale, cassé | `S&H`, les `CWarp` et `RWarp` | écrasement en marches, résonance qui se tord |
| phase | `AP` | à mettre en parallèle d'un autre filtre ou du direct |

## Repères chiffrés

| Réglage | Valeur | Effet |
|---|---|---|
| `filterN.env` | 0.1 | l'enveloppe 1 ouvre d'une octave |
| | 0.25 | de 2,5 octaves : de 200 Hz à 200 x 2^2,5 = 1 130 Hz |
| | 0.45 | de 4,5 octaves : de 180 Hz à 4 070 Hz (patch `filtre`) |
| `filterN.key` | 1 | le cutoff écrit est celui du do 4 ; un la 4 (9 demi-tons plus haut) le monte de 9 demi-tons |
| | 0.5 | il suit la note à moitié : une octave de clavier = une demi-octave de cutoff |
| `filterN.drive` | 0.125 | gain de 3 dB, écrêteur doux pleinement en service |
| | 0.5 | 12 dB |
| | 1 | 24 dB : le signal est plaqué au plafond |
| `filterN.res` sur les `SVF` | 0 | très amorti, 6 dB sous le signal à la coupure |
| | 0.29 | réponse plate : le réglage « sans résonance » |
| | 0.9 | bosse de 14 dB |
| route vers un cutoff | 0.1 | une octave |

- **Le cutoff d'un patch est celui du repos** : l'enveloppe 1, le
  clavier, l'accent et les routes s'y ajoutent, et le total est borné
  entre 20 Hz et 20 kHz.
- **`drive` n'est pas compensé** : il monte le niveau avant de le
  plafonner. Baisser `amp.level` quand on le pousse.
- **Le drive est par voix** : un accord ne s'intermodule pas, chaque
  note sature seule.

## Deux filtres

| Montage | Réglages | Résultat |
|---|---|---|
| passe-bande à bords réglables | `SER`, filtre 1 `HP MS20`, filtre 2 passe-bas | deux cutoffs, deux résonances |
| pente plus raide | `SER`, deux passe-bas au même cutoff | les pentes s'ajoutent ; résonance sur un seul des deux |
| drive puis nettoyage | `SER`, filtre 1 ouvert avec `drive`, filtre 2 passe-bas | la saturation est filtrée après coup |
| un filtre par couche | `PAR`, porteurs graves au filtre 1, aigus au filtre 2 (`opN.filter2` à 1) | basse ronde et aigu résonant dans la même voix |
| formant mobile sur un son plein | `PAR`, filtre 1 passe-bas, filtre 2 `Vowel` ou passe-bande, un opérateur partagé à 0.5 | couleur ajoutée sans perdre le corps |
| phaser | `PAR`, filtre 2 `AP`, cutoff promené par un LFO | creux qui se déplacent |

- **En `PAR`, la source Plaits va au filtre 1.**
- **Une route par cutoff** : pour que les deux filtres bougent
  ensemble, deux routes de la même source, ou `filterN.env` sur les
  deux.

## Recettes

| But | Réglages |
|---|---|
| pluck | passe-bas, cutoff 150 à 300 Hz, `env` 0.3 à 0.5, enveloppe 1 frappée de 0,1 à 0,3 s, vélocité vers le cutoff à 0.1 |
| basse acide | `LP Diode24`, cutoff 300 à 600 Hz, `res` 0.6 à 0.85, `env` 0.2 à 0.35, accent |
| nappe qui s'ouvre | `LP Fat24`, enveloppe 1 à attaque lente, `env` 0.3, LFO lent à 0.03 sur le cutoff |
| sifflement accordé | `BP Stn12` ou `LP Stn12`, `res` 1, `key` 1, cutoff posé sur la note voulue au do 4 |
| percussion frappée | `LP Gate`, cutoff 20 Hz, `env` 0.8 à 1, enveloppe 1 courte |

## Patchs d'écoute

| Patch | Ce qu'il montre |
|---|---|
| `filtre` | `LP MS20` ouvert par l'enveloppe 1 et la vélocité |
| `deux-filtres` | `LP Fat24` et `SVF LBH` en parallèle, un opérateur chacun |
| `poles` | `LP Ldr12` à gauche, `LP 8 Pole` à droite |
| `steiner` | `LP Stn12`, résonance forte |
| `porte` | `LP Gate` frappé par l'enveloppe 1 |
| `voyelles` | `Vowel`, voyelle promenée par un LFO |
| `acide` | `LP Diode24` |
| `peigne` | `Comb +` qui suit la note |
| `pied-largeur` | bande de 2,5 octaves dont le LFO 1 promène le pied, sans filtre à types |

Jamais écouté : `pied-largeur`. Écoutés et jugés bons : `filtre` et `deux-filtres`. Les six autres ont
été écoutés par l'utilisateur (dit le 2026-12-25), sans retour détaillé. Sans patch d'écoute : les 3-Ler, `LP Ldr24`,
`HP MS20`, `SVF LNH`, `LP 1 Pole`, les warps, `S&H`, `AP`.

## Réglages

`N` vaut 1 ou 2 pour un filtre, 1 à 4 pour un opérateur.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.filter2` | part de l'opérateur envoyée au filtre 2, quand les filtres sont en parallèle | 0 à 1 | 0 |
| `filterN.type` (N = 1 ou 2) | type du filtre | `OFF`, `LP Ldr24`, `LP Fat12`, `LP Fat24`, `LP MS20`, `HP MS20`, `BP 3-Ler`, `HP 3-Ler`, `SVF LBH`, `SVF LNH`, `LP 1 Pole`, `LP 8 Pole`, `LP 3-Ler`, `LP Ldr12`, `LP Stn12`, `BP Stn12`, `HP Stn12`, `LP Gate`, `Vowel`, `LP Diode24`, `LP Diode12`, `Comb +`, `Comb -`, `S&H`, `LP CWarp`, `BP CWarp`, `LP RWarp`, `BP RWarp`, `AP` | `OFF` |
| `filterN.cutoff` | fréquence de coupure, en Hz | 20 à 20000 | 20000 |
| `filterN.res` | résonance | 0 à 1 | 0 |
| `filterN.drive` | saturation à l'entrée du filtre | 0 à 1 | 0 |
| `filterN.morph` | types `SVF` : 0 passe-bas, 0.5 passe-bande (`LBH`) ou notch (`LNH`), 1 passe-haut. Type `Vowel` : voyelle, de A (0) à U (1) en passant par E, I, O | 0 à 1 | 0 |
| `filterN.env` | ouverture par l'enveloppe 1 (`env1`), sans route ; 1 = toute la plage, négatif = ferme | -1 à 1 | 0 |
| `filterN.key` | suivi de clavier, sans route ; 1 = le cutoff monte d'un demi-ton par demi-ton, autour du do 4 | -2 à 2 | 0 |
| `filter.base` | pied du filtre pied / largeur, avant les deux filtres : 20 Hz x 1000^base | 0 à 1 | 0 |
| `filter.width` | largeur du pied / largeur : haut de bande `width` x 10 octaves au-dessus du pied | 0 à 1 | 1 |
| `filter.bw` | place du pied / largeur : `PRE` avant les deux filtres, `POST` après eux et l'ampli de la voix | `PRE`, `POST` | `PRE` |
| `env1.delay` | retard de l'enveloppe 1 (celle des filtres) avant son attaque, en secondes, lu à la note | 0 à 10 | 0 |
| `env1.reset` | `ON` : l'enveloppe 1 repart de zéro quand une note reprend une voix qui sonne ; `OFF` : elle remonte d'où elle est | `OFF`, `ON` | `OFF` |
| `filter.routing` | `SER` : tout passe dans le filtre 1 puis le filtre 2. `PAR` : chaque opérateur se partage entre les deux par `opN.filter2` | `SER`, `PAR` | `SER` |
