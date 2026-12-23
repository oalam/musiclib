# Manuel de miss-tables

Chaque slice livrée ajoute ici la partie qui la concerne. Ce manuel décrit
ce qui marche aujourd'hui, pas ce qui est prévu (voir SPEC.md pour la
cible).

## 1. Où on en est (slices 1.A, 1.B, 2, 3.A, 3.B, 3.C et 4)

Le synthé se joue sur le Mac, dans une app, par des notes MIDI (partie 5).
Il a deux filtres par voix (slice 4.A), mais ni effets ni page d'édition : un son se règle dans son
fichier de patch (partie 3). On peut aussi lui faire rendre un fichier son
sans l'app, ce qui sert à comparer deux réglages à l'identique et à
mesurer la charge.

Exemple : écouter le patch `stack` (une pile FM, OP 4 module OP 3 qui
module OP 2 qui module OP 1).

```bash
cd miss-tables
cmake --preset default && cmake --build --preset default
~/.cache/miss-tables/build/miss-tables-render patches/stack.json ~/Desktop/stack.wav --os 2
```

Le fichier contient 16 croches graves à 160 BPM puis un accord tenu 2 s,
soit 7 s. L'outil affiche la crête du rendu.

| Option | Effet |
|---|---|
| `--os 1`, `--os 2`, `--os 4` | suréchantillonnage du calcul ; x1 par défaut. Plus haut = moins de repliement dans l'aigu, plus de calcul |
| `--sweep` | la position de matrice glisse du premier au dernier emplacement utilisé sur la durée du rendu |

## 2. Ce qu'est un son

Une voix compte 4 opérateurs, `OP 1` à `OP 4`. Un opérateur lit une table
d'onde à une hauteur donnée et suit sa propre enveloppe de niveau. La
matrice dit qui module qui, et quels opérateurs s'entendent.

16 voix au plus sonnent en même temps. Quand elles sont toutes prises, une
nouvelle note prend la voix relâchée la plus ancienne, sinon la plus
ancienne encore tenue.

### Tables d'onde

| Nom | Forme |
|---|---|
| `sine` | sinus |
| `triangle` | triangle |
| `saw` | dent de scie |
| `square` | carré |
| `sinesaw` | moitié sinus, moitié scie |
| `skewsine` | sinus asymétrique |

### La matrice

Une matrice a 16 cases, une par couple « opérateur source vers opérateur
cible », et 4 niveaux de sortie. Une case a une profondeur de 0 à 1 :
à 0 elle ne fait rien, à 1 la source déplace la phase de la cible de
2 cycles au plus. La case d'un opérateur vers lui-même est sa
réinjection.

Une case a aussi un type (slice 2). Exemples avec la case 2 > 1 :

| Type | Ce que fait la profondeur | Sur la diagonale |
|---|---|---|
| `phase` | `OP 2` déplace la phase de `OP 1` : timbre FM, de plus en plus brillant | réinjection |
| `ring` | fondu du son direct de `OP 1` vers `OP 1 x OP 2`. À 0,5 : moitié direct, moitié anneau. À 1 : anneau pur, la note de `OP 1` disparaît au profit de la somme et de la différence des deux hauteurs | `OP 1 x OP 1` : l'octave au-dessus |
| `sync` | à chaque cycle de `OP 2`, la phase de `OP 1` est ramenée vers zéro. À 1 : hard sync, `OP 1` prend la hauteur de `OP 2` et son propre `ratio` ne règle plus que le timbre. Entre les deux : la hauteur de `OP 1` s'accroche de plus en plus à celle de `OP 2` | sans effet |

Le sync replie dans l'aigu en x1 : l'écouter en x2 ou x4.

Préréglages (« 2 > 1 » se lit « OP 2 module OP 1 ») :

| Nom | Cases actives | Opérateurs entendus |
|---|---|---|
| `PARA` | aucune | 1, 2, 3, 4 |
| `STACK` | 4 > 3, 3 > 2, 2 > 1 | 1 |
| `STACK FB` | comme `STACK`, plus 4 > 4 | 1 |
| `2 X 2` | 2 > 1, 4 > 3 | 1, 3 |
| `3 > 1` | 2 > 1, 3 > 1, 4 > 1 | 1 |
| `2 > 1 + 1` | 2 > 1, 3 > 1 | 1, 4 |
| `RING` | 2 > 1, 4 > 3 en anneau, à fond | 1, 3 |
| `HYDRA` | 4 > 1 en phase, 1 > 2 en sync à fond, 2 > 3 en anneau à 0,5 | 1, 2, 3 |

`HYDRA` reprend le schéma de l'Hydrasynth : trois oscillateurs entendus,
`OP 4` en modulateur FM du premier, le deuxième synchronisé sur le
premier, le troisième passé à moitié en anneau avec le deuxième. Le sync
ne s'entend que si `op2.ratio` diffère de `op1.ratio`.

### La liste de matrices et la position

Un patch porte jusqu'à 8 matrices. Le paramètre `matrix.position` choisit
ce qu'on entend : 1.0 est la première matrice utilisée, 2.0 la deuxième,
1.5 le milieu entre les deux (profondeurs et niveaux de sortie à
mi-chemin). Un emplacement vide est sauté.

Exemple, patch `glide` : emplacement 1 `PARA`, emplacement 2 `STACK`,
emplacement 3 vide, emplacement 4 `STACK FB` avec une réinjection plus
forte. La position va donc de 1.0 à 3.0. Avec `--sweep`, le rendu passe
de quatre opérateurs en parallèle à un timbre FM de plus en plus dur.

Autre exemple, patch `sync` : emplacement 1 `OP 1` seul (une scie à
2,7 fois la note), emplacement 2 le même avec la case 2 > 1 en sync à
fond. Avec `--sweep`, la scie part de sa propre hauteur et se cale peu à
peu sur la note jouée.

### Quoi écouter

Pour juger un rendu ou l'app, cinq questions, de la plus grave à la plus
fine :

1. **Clics.** Un « toc » au début ou à la fin d'une note, ou pendant un
   glissement de position : défaut à signaler, avec le patch et la note.
2. **Repliement.** Dans l'aigu, des sons parasites qui descendent quand
   la note monte, ou un grésillement métallique sans rapport avec la
   note. Comparer le même patch en x1 et en x2 : si x2 nettoie, c'est du
   repliement, et il faudra jouer en x2.
3. **Niveau.** Un patch nettement plus fort ou plus faible que les
   autres, un accord de 4 notes qui sature : les marges d'usine sont à
   revoir.
4. **Glissement.** Avec `--sweep` (patchs `glide` et `sync`), le timbre
   doit changer sans marche ni trou de volume.
5. **Plage utile.** La profondeur d'usine (0,5) sonne-t-elle trop sage ou
   trop dure ? Monter une case à 1 dans le patch : si c'est du bruit, la
   plage est trop large ; si ça reste timide, trop étroite.

Le goût (« ce son me plaît ») ne se juge pas encore : sans filtres ni
modulation, tout sonne brut.

### Modulation (slices 3.A, 3.B et 3.C)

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

#### Régler un LFO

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

#### LFO en bande audio (slice 3.C)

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
- **`opN.position`** ne s'entend pas encore : les tables d'usine n'ont
  qu'un cycle.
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

## 3. Écrire un patch

Un patch est un fichier JSON dans `patches/`. Tout ce qui n'est pas écrit
garde sa valeur par défaut.

```json
{
  "name": "stack",
  "params": {
    "op2.ratio": 2.0, "op2.env.decay": 0.4, "op2.env.sustain": 0.3,
    "op1.table": "saw",
    "amp.release": 0.3
  },
  "matrices": [
    { "preset": "STACK" },
    null,
    { "cells": [ { "from": 2, "to": 1, "depth": 0.3, "type": "phase" } ],
      "out": [1, 0, 0.5, 0] }
  ]
}
```

- `matrices` : au plus 8 entrées. `null` laisse l'emplacement vide.
  `preset` part d'un préréglage ; `cells` ajoute ou remplace des cases
  (`type` : `phase` par défaut, `ring` ou `sync`) ;
  `out` donne les 4 niveaux de sortie, de `OP 1` à `OP 4`.
- `routes` : au plus 32 entrées, `null` laisse une route libre.
- Une erreur (nom de paramètre inconnu, valeur hors plage, table ou
  préréglage inconnu) arrête le rendu avec un message qui la nomme.

### Paramètres

`N` vaut 1, 2, 3 ou 4.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.ratio` | hauteur de l'opérateur, en multiple de la note | 0.25 à 32 | 1 |
| `opN.detune` | désaccord, en cents | -100 à 100 | 0 |
| `opN.level` | niveau de l'opérateur (entendu et envoyé aux cases) | 0 à 1 | 1 |
| `opN.pan` | panoramique, gauche à droite | -1 à 1 | 0 |
| `opN.table` | table d'onde, par son nom | voir plus haut | `sine` |
| `opN.position` | position dans une table à plusieurs cycles (sans effet sur les tables d'usine, qui n'ont qu'un cycle) | 0 à 1 | 0 |
| `opN.phase` | phase à la note. `RESET` : chaque note repart du début du cycle, attaque identique. `FREE` : l'oscillateur de la voix continue d'où il s'était arrêté, l'attaque varie d'une note à l'autre | `RESET`, `FREE` | `RESET` |
| `opN.env.attack` | attaque de l'enveloppe de niveau, en secondes | 0 à 10 | 0.001 |
| `opN.env.decay` | chute, en secondes | 0 à 10 | 0.2 |
| `opN.env.sustain` | niveau tenu | 0 à 1 | 1 |
| `opN.env.release` | relâchement, en secondes | 0 à 10 | 0.05 |
| `amp.attack`, `amp.decay`, `amp.sustain`, `amp.release` | enveloppe d'ampli de la voix | comme ci-dessus | 0.002, 0.2, 1, 0.05 |
| `amp.level` | niveau de la voix | 0 à 1 | 0.8 |
| `matrix.position` | position dans la liste de matrices | 1 à 8 | 1 |
| `voice.pitch` | hauteur des 4 opérateurs, en demi-tons | -24 à 24 | 0 |
| `envN.attack`, `.decay`, `.sustain`, `.release` (N de 1 à 3) | enveloppes libres | comme ci-dessus | 0.001, 0.2, 0, 0.05 |
| `lfoN.speed` (N de 1 à 4) | vitesse du LFO, multipliée par `mult` | -64 à 63 | 32 |
| `lfoN.mult` | multiplicateur, calé (`BPM`) ou fixe (`FIX`) | `BPM1` à `BPM2K`, `FIX1` à `FIX2K` | `BPM16` |
| `lfoN.shape` | forme | `sine`, `triangle`, `ramp`, `saw`, `square`, `random` | `sine` |
| `lfoN.mode` | comportement à la note | `FRE`, `TRG`, `HLD`, `ONE`, `HLF` | `FRE` |
| `lfoN.fade` | fondu, entrant si négatif | -1 à 1 | 0 |
| `lfoN.phase` | phase de départ | 0 à 1 | 0 |
| `macro1` à `macro8` | valeur d'une macro | 0 à 1 | 0 |
| `routeN.depth` (N de 1 à 32) | profondeur d'une route | -1 à 1 | 0 |
| `opN.filter2` | part de l'opérateur envoyée au filtre 2, quand les filtres sont en parallèle | 0 à 1 | 0 |
| `filterN.type` (N = 1 ou 2) | type du filtre | `OFF`, `LP Ldr24`, `LP Fat12`, `LP Fat24`, `LP MS20`, `HP MS20`, `BP 3-Ler`, `HP 3-Ler`, `SVF LBH`, `SVF LNH`, `LP 1 Pole`, `LP 8 Pole`, `LP 3-Ler`, `LP Ldr12`, `LP Stn12`, `BP Stn12`, `HP Stn12`, `LP Gate`, `Vowel`, `LP Diode24`, `LP Diode12`, `Comb +`, `Comb -`, `S&H`, `LP CWarp`, `BP CWarp`, `LP RWarp`, `BP RWarp`, `AP` | `OFF` |
| `filterN.cutoff` | fréquence de coupure, en Hz | 20 à 20000 | 20000 |
| `filterN.res` | résonance | 0 à 1 | 0 |
| `filterN.drive` | saturation à l'entrée du filtre | 0 à 1 | 0 |
| `filterN.morph` | types `SVF` : 0 passe-bas, 0.5 passe-bande (`LBH`) ou notch (`LNH`), 1 passe-haut. Type `Vowel` : voyelle, de A (0) à U (1) en passant par E, I, O | 0 à 1 | 0 |
| `filterN.env` | ouverture par l'enveloppe 1 (`env1`), sans route ; 1 = toute la plage, négatif = ferme | -1 à 1 | 0 |
| `filterN.key` | suivi de clavier, sans route ; 1 = le cutoff monte d'un demi-ton par demi-ton, autour du do 4 | -2 à 2 | 0 |
| `filter.routing` | `SER` : tout passe dans le filtre 1 puis le filtre 2. `PAR` : chaque opérateur se partage entre les deux par `opN.filter2` | `SER`, `PAR` | `SER` |

Filtres, exemple : `patches/filtre.json` passe deux scies dans un
`LP MS20` fermé à 180 Hz ; `filter1.env` à 0.45 laisse l'enveloppe 1
l'ouvrir de 4,5 octaves à chaque note, et la vélocité l'ouvre d'une
octave de plus par une route. Une route vers un cutoff compte en
octaves : profondeur 0.1 = une octave (un dixième des 10 octaves de la
plage). Un filtre sur `OFF` laisse passer le signal tel quel.

Deux types lisent le cutoff autrement. `LP Gate` : le cutoff ouvre
aussi le niveau, 20 Hz donne le silence ; avec `filter1.env` haut et une
enveloppe 1 courte, chaque note est frappée (`patches/porte.json`).
`Vowel` : au cutoff maximal les formants sont à leur place, plus bas ils
descendent (`patches/voyelles.json`, un LFO y promène la voyelle).
`LP Stn12`, `BP Stn12` et `HP Stn12` chantent seuls à résonance 1.

Peignes (`Comb +`, `Comb -`) : le cutoff est la hauteur du peigne, la
résonance sa réinjection, `filterN.morph` va du mélange à parts égales
(0) au signal retardé seul (1). Avec `filterN.key` à 1, le peigne suit
la note (`patches/peigne.json`). `S&H` : le cutoff est la cadence de
l'échantillonnage. `AP` ne change que la phase : il s'entend en
parallèle avec l'autre filtre.

Astuce : l'enveloppe d'un opérateur modulateur règle la durée de la
brillance. Une chute courte sur `OP 2` dans `STACK` donne une attaque
métallique et une queue propre.

## 4. Mesurer la charge

```bash
~/.cache/miss-tables/build/miss-tables-bench 5
```

Le banc tient 16 notes et mesure chaque bloc, pour x1, x2 et x4 et trois
matrices (`PARA`, `STACK FB`, 16 cases actives). Une ligne donne la
moyenne, le pire bloc et la charge : temps de calcul rapporté aux
1 333 µs d'un bloc. C'est le pire bloc qui compte.

## 5. Jouer le synthé sur le Mac (slice 1.B)

```bash
cd miss-tables
cmake --preset default && cmake --build --preset default
open ~/.cache/miss-tables/build/MissTables_artefacts/Release/miss-tables.app --args "$PWD/patches/stack.json"
```

L'app sort sur la sortie audio courante du Mac. Sans chemin en argument,
elle reprend le dernier patch chargé ; au tout premier lancement, le patch
par défaut du moteur (`PARA`).

### D'où viennent les notes

| Source | Comment |
|---|---|
| Port MIDI virtuel `miss-tables` | créé par l'app tant qu'elle tourne ; un séquenceur, un DAW ou `mr-brain` y envoient leurs notes |
| Un clavier ou une interface MIDI | à cocher une fois dans `Audio / MIDI...`, liste « Active MIDI inputs » ; le choix est gardé |
| Le clavier dessiné dans la fenêtre | clic sur une touche, ou les touches du Mac (`A W S E D F T G Y H U J K`, rangée de do 2 à do 3) quand la fenêtre a le focus |

Aucune entrée matérielle n'est cochée au départ : la DT2 ou la MK2
branchées ne font donc rien sonner tant qu'on ne les a pas choisies.

Ce que le synthé entend : note on (avec sa vélocité), note off, et « tout
relâcher » (CC 120 ou 123). Tous les canaux MIDI sont écoutés. Le reste
est ignoré pour l'instant : pitch bend, molette, pression, clock.

### La fenêtre

| Élément | Rôle |
|---|---|
| `Audio / MIDI...` | carte de sortie, taille de bloc, entrées MIDI |
| `Patch...` | choisir un fichier de patch |
| `Reload` | relire le fichier du patch en place |
| `x1` / `x2` / `x4` | suréchantillonnage du calcul (x2 au lancement) ; en changer coupe les notes |
| `patch` | nom du patch et de son fichier |
| `audio` | carte, fréquence, taille de bloc ; en rouge si la carte n'est pas à 48 kHz |
| `midi in` | les entrées écoutées |
| `voices` / `load` / `worst` | voix qui sonnent sur 16, charge moyenne, pire bloc des 2 dernières secondes |

Le synthé calcule à 48 kHz. Si la carte tourne à une autre fréquence, la
ligne `audio` passe en rouge et tout sonne trop haut ou trop bas : régler
48000 Hz dans `Audio / MIDI...`.

### Régler un son

Exemple : raccourcir la brillance du patch `stack`.

1. Ouvrir `patches/stack.json` dans un éditeur de texte, à côté de l'app.
2. Baisser `op2.decay`, enregistrer.
3. Cliquer `Reload`, jouer.

Si le fichier a une erreur (paramètre inconnu, valeur hors plage, JSON
mal formé), elle s'affiche en rouge sous la ligne `voices` et le son
d'avant reste en place. `Reload` coupe les notes en cours.

### Retard

Une note sonne un bloc de la carte après son arrivée (512 échantillons =
10,7 ms, 128 = 2,7 ms), le même retard pour toutes : c'est ce qui garde
un rythme régulier quand plusieurs notes arrivent dans un même bloc. Pour
jouer au clavier, baisser la taille de bloc dans `Audio / MIDI...`.
