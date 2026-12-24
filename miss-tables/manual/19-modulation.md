# Modulation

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
  (descend), `square`, `random` (une valeur par cycle).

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
  `opN.detune`, `opN.level`, `amp.level`, `opN.position`. Les autres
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

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `envN.attack`, `.decay`, `.sustain`, `.release` (N de 1 à 3) | enveloppes libres | comme ci-dessus | 0.001, 0.2, 0, 0.05 |
| `lfoN.speed` (N de 1 à 4) | vitesse du LFO, multipliée par `mult` | -64 à 63 | 32 |
| `lfoN.mult` | multiplicateur, calé (`BPM`) ou fixe (`FIX`) | `BPM1` à `BPM2K`, `FIX1` à `FIX2K` | `BPM16` |
| `lfoN.shape` | forme | `sine`, `triangle`, `ramp`, `saw`, `square`, `random` | `sine` |
| `lfoN.mode` | comportement à la note | `FRE`, `TRG`, `HLD`, `ONE`, `HLF` | `FRE` |
| `lfoN.fade` | fondu, entrant si négatif | -1 à 1 | 0 |
| `lfoN.phase` | phase de départ | 0 à 1 | 0 |
| `macro1` à `macro8` | valeur d'une macro | 0 à 1 | 0 |
| `routeN.depth` (N de 1 à 32) | profondeur d'une route | -1 à 1 | 0 |
