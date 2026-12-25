# Implémentation : filtres

Un filtre analogique est un circuit : condensateurs, transistors, une
boucle qui réinjecte la sortie dans l'entrée pour créer la résonance.
Le recréer en numérique, c'est résoudre les équations de ce circuit à
chaque point du son, et le caractère vient des détails : où la boucle
sature, comment le grave réagit à la résonance. Certains types sont
repris d'une bibliothèque libre éprouvée, d'autres écrits ici ; tous
partagent la même mécanique autour (cutoff, drive, calcul par
paquets de voix).

D'où vient chaque type, ce qu'il calcule, et les repères chiffrés utiles
pour régler finement. L'usage est dans « Filtres ».

## Où dans le code

| Fichier | Rôle |
|---|---|
| `engine/Filters.h`, `.cpp` | la banque : groupes de 4 voix, drive, série ou parallèle, ampli |
| `engine/blocks/Filters.cpp` | la table des 28 types : 16 repris de `sst-filters`, 12 écrits ici ou réglés ici |
| `engine/blocks/FilterModel.h` | l'interface d'un type |
| `engine/Voice.cpp` (`update`) | le cutoff entendu par voix |

## Le cutoff entendu

Le cutoff est converti en demi-tons autour de 440 Hz, puis reçoit :

```
  cutoff du patch (après les routes)
  + filterN.env x enveloppe 1 x 119,6 demi-tons      (10 octaves)
  + accent x enveloppe 1 x 24 demi-tons              (si la note est accentuée)
  + filterN.key x (note - 60 + glissement)
```

Le total est borné entre 20 Hz et le plus petit de 20 kHz et 0,45 x la
cadence (21,6 kHz en x1). Exemple : cutoff à 200 Hz, `env` à 0,3,
enveloppe 1 à son sommet : 0,3 x 119,6 = 35,9 demi-tons, soit
200 x 2^(35,9 / 12) = 1 590 Hz.

Les coefficients sont refaits une fois par bloc et par voix, puis
glissent en ligne droite à chaque échantillon. Au début d'une note sur
une voix au repos, l'état du filtre repart de zéro ; une voix reprise
encore sonnante garde le sien.

## Le drive

Avant chaque filtre : gain de 16^drive, puis écrêteur doux (tanh),
fondu avec le signal direct sur le premier huitième de la course.

| `drive` | Gain | Part de l'écrêteur |
|---|---|---|
| 0,05 | 16^0,05 = 1,15 (1,2 dB) | 8 x 0,05 = 40 % |
| 0,125 | 1,41 (3 dB) | 100 % |
| 0,5 | 4 (12 dB) | 100 % |
| 1 | 16 (24 dB) | 100 % |

Pas de rattrapage de niveau : à fond, le signal est ramené dans ±1
quel que soit son niveau d'entrée. Le drive voit la somme des
opérateurs de la voix : un accord joue chaque note dans son propre
écrêteur, sans intermodulation entre notes.

## Les types, un par un

`g` désigne tan(pi x cutoff / cadence), la correction qui garde le
cutoff juste jusqu'en haut de la bande.

**Repris tels quels de `sst-filters`** (code de Surge) :

| Type | Modèle de `sst-filters` | Repère |
|---|---|---|
| `LP Ldr24` | Vintage Ladder, type 1 | le modèle le plus coûteux de la liste |
| `LP Fat12`, `LP Fat24`, `LP 3-Ler` | Legacy Ladder 12, 24 et 18 dB | grave compensé ; cutoff plafonné |
| `LP MS20`, `HP MS20` | K35, saturation « mild » | Korg 35, venu d'Odin 2 |
| `BP 3-Ler`, `HP 3-Ler` | Tri-Pole, variantes choisies sur mesure | |
| `LP Diode24`, `LP Diode12` | Diode Ladder | venu d'Odin 2 |
| `Comb +`, `Comb -` | peigne à retard continu | `morph` règle le mélange : 0,5 + 0,5 x morph de retardé |
| `S&H`, `AP` | Sample & Hold, passe-tout | |
| `LP CWarp`, `BP CWarp`, `LP RWarp`, `BP RWarp` | Cutoff Warp et Resonance Warp, tanh, 2 étages | |
| `LP 8 Pole` | deux passe-bas 24 dB « clean » de Cytomic à la suite | résonance sur le second seulement |

**Écrits ici**, tous à réinjection sans retard :

**`SVF LBH`, `SVF LNH`.** Le cœur est l'état variable de Cytomic
(Andrew Simper). Amortissement k = 2 - 2 x res, res borné à 0,99. La
sortie est un mélange de trois signaux (entrée, bande, bas) dont les
parts glissent avec `morph`.

| `res` | k | Gain à la coupure (1 / k) |
|---|---|---|
| 0 | 2 | 0,5 (-6 dB) : très amorti |
| 0,29 | 1,41 | 0,71 (-3 dB) : réponse plate (Butterworth) |
| 0,9 | 0,2 | 5 (+14 dB) |
| 0,99 | 0,02 | 50 (+34 dB) |

Le passe-bande n'est pas ramené à 1 : son sommet vaut aussi 1 / k. À
`res` 0, il est 6 dB sous le signal. Entre deux positions de `morph`,
c'est un mélange des sorties : à 0,25, moitié passe-bas, moitié
passe-bande.

**`LP 1 Pole`.** Un seul pôle : sortie = état + G x (entrée - état),
G = g / (1 + g). 6 dB par octave, `res` ignoré.

**`LP Ldr12`.** Ladder de 4 pôles résolu sans retard, sortie prise au
2e pôle. Réinjection k = 3,9 x res (4 = oscillation, jamais atteinte).
L'entrée de l'échelle passe par un écrêteur doux. Le grave baisse avec
la résonance : gain en continu = 1 / (1 + k), soit à `res` 1 :
1 / 4,9 = 0,2 (-13,8 dB).

**`LP Stn12`, `BP Stn12`, `HP Stn12`.** Même cœur à deux pôles que le
SVF, les trois sorties prises dessus. La boucle de résonance est
écrêtée à ±2 par un tanh. Amortissement k = 2 x (1 - 1,03 x res) : à
`res` 1, k = -0,06, négatif, le filtre oscille seul et l'écrêteur borne
son niveau. Ce n'est pas le circuit Sallen-Key du Steiner-Parker : c'en
est le caractère (résonance qui sature), pas le schéma.

**`LP Gate`.** Passe-bas à 2 pôles peu résonant (k = 2 - 1,6 x res, Q
de 2,5 au plus) dont le niveau suit le cutoff : gain = (position du
cutoff dans ses 10 octaves)².

| Cutoff | Position | Gain |
|---|---|---|
| 20 Hz | 0 | 0 |
| 632 Hz (milieu) | 0,5 | 0,25 (-12 dB) |
| 3 560 Hz | 0,75 | 0,56 (-5 dB) |
| 20 kHz | 1 | 1 |

La réponse est immédiate : il n'y a pas l'inertie du vactrol d'une
vraie porte Buchla, celle qui allonge la chute d'un coup bref. Ici la
forme de la frappe est exactement celle de l'enveloppe 1.

**`Vowel`.** Trois passe-bandes en parallèle, de sommet 1, pesés 1,
0,5 et 0,25. Largeur commune : k = 0,3 x 10^(-res), soit un Q de 3,3 à
`res` 0 et de 33 à `res` 1. Formants en Hz :

| Position | F1 | F2 | F3 |
|---|---|---|---|
| A (0) | 730 | 1 090 | 2 440 |
| E (0,25) | 530 | 1 840 | 2 480 |
| I (0,5) | 270 | 2 290 | 3 010 |
| O (0,75) | 570 | 840 | 2 410 |
| U (1) | 300 | 870 | 2 240 |

Ce sont les moyennes de voix d'homme de Peterson et Barney (1952),
mesurées sur des voyelles anglaises : le « E » est celui de « bet », le
« O » celui de « bought ». Entre deux voyelles, chaque formant glisse
en rapport de fréquence. Le cutoff les descend tous ensemble : 2
octaves à 20 Hz.

## La banque : 4 voix à la fois

- Un calcul traite 4 voix d'un coup ; chaque voix garde ses
  coefficients et son état. Une voix au repos calcule sur du silence,
  coefficients figés.
- En série : les deux entrées d'une voix sont additionnées, filtre 1
  puis filtre 2. En parallèle : chacune dans son filtre, sorties
  additionnées.
- L'ampli (enveloppe x vélocité x niveau) vient après les filtres : le
  drive et la résonance ne dépendent pas de l'enveloppe d'ampli.
- Changer de type ou de cadence remet tous les états à zéro.

## Pour le sound design

- **Résonance et niveau du grave** : `LP Ldr24`, `LP Ldr12` perdent du
  grave quand `res` monte (jusqu'à -14 dB), les `Fat` non. Pour une
  basse acide qui garde son poids, `Fat` ou `Diode` ; pour un cri qui
  s'affine, `Ldr`.
- **`SVF` à `res` 0 est plus mou qu'un filtre « plat »** : 0,29 est le
  réglage neutre.
- **`LP Gate` pour un niveau qui suit le timbre** : une seule
  enveloppe ferme ensemble le son et l'aigu. Pour la queue molle d'un
  vactrol, allonger la chute de l'enveloppe 1 ou router une enveloppe
  libre plus lente sur le cutoff.
- **`Vowel` : `res` haut = voyelle nette mais niveau bas**, les trois
  bandes étant étroites. Le pousser par `drive` ou `amp.level`.
- **Drive avant, pas après** : pour salir la résonance elle-même, il
  faut un type qui sature dans sa boucle (`MS20`, `Stn12`, `Ldr12`,
  `Diode`, les `Warp`).
- **Auto-oscillation** : les `Stn12` à `res` 1 chantent seuls, avec
  `key` à 1 ils jouent la note.

## Limites et pistes

- `LP Gate` sans mémoire : un modèle de vactrol existe (VEILLE.md,
  « Filtres »).
- Steiner : état variable écrêté, pas le circuit.
- `LP Ldr24` : le plus cher ; `LP Ldr12` est une écriture différente
  (sans retard) et non la sortie 12 dB du même modèle.
- Sur ARM, le calcul à 4 voix passe par `simde`.
