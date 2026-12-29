# Mesurer la charge

Un synthé numérique calcule le son par petits paquets, les blocs, et
doit finir chaque paquet avant que la carte son ne le réclame : s'il
est en retard, on entend un craquement. La charge est la part de ce
délai qu'il consomme. La mesurer dit combien de voix, de filtres et de
suréchantillonnage une machine peut tenir, ce qui comptera surtout sur
le Pi.

```bash
~/.cache/miss-tables/build/miss-tables-bench 5
```

Le banc tient 16 notes et mesure chaque bloc, pour x1, x2 et x4, sur
33 situations : matrices (`PARA`, `STACK FB`, `HYDRA`, 16 cases
actives), modulation (routes, LFO en bande audio) et filtres (« F type »
= `STACK FB` dans ce filtre, cutoff 1,2 kHz, résonance 0,5). Une ligne donne la
moyenne, le pire bloc et la charge : temps de calcul rapporté aux
1 333 µs d'un bloc. C'est le pire bloc qui compte.

## Deux parties

```bash
~/.cache/miss-tables/build/miss-tables-bench parts 5
```

16 voix tenues, d'abord dans un seul patch, puis 8 et 8 dans deux
parties. Mesure du 2026-12-25 sur le Mac, moyenne par bloc :

| | x1 | x2 | x4 |
|---|---|---|---|
| 16 voix, une partie (`STACK FB`) | 27,8 µs | 54,6 µs | 108,7 µs |
| 8 + 8, même patch | 27,8 µs | 57,0 µs | 112,5 µs |
| 8 + 8, partie 2 en `Ldr24 + SVF` | 71,7 µs | 139,2 µs | 277,2 µs |

La seconde partie elle-même ne coûte presque rien : 57,0 - 54,6 =
2,4 µs en x2. La troisième ligne coûte plus parce que ses 8 voix
passent dans deux filtres chers, pas parce qu'elles sont dans une autre
partie. Pire bloc relevé : 384,6 µs en x4 (28,8 % d'un bloc).

## Effets de la partie

La ligne `FX plein` du banc joue `STACK FB` avec les 8 cases prises
(`LOFI`, `FILT`, `KILL`, `COMB`, `COMB2`, `CHOR`, `NOISE`, `GAIN` ;
mesure d'avant la slice 26, quand `COMB2` tenait une case).
La ligne `FX + bus` joue le même gabarit où `NOISE` et `GAIN` cèdent
leur case à `DLY` et `REV` (envois à 0.5), avec le bus au plus cher :
`delay.rise` à 7 et les passe-haut à 200. Depuis la slice 26.F, elle
met en circuit le pré-délai, le passe-bas de l'entrée et l'étagère de
la réverbe : mesure du 2026-12-29 sur le Mac, x1, 2 s par situation,
33,1 µs contre 31,1 µs pour `FX plein` le même jour, soit 33,1 - 31,1 =
2,0 µs d'écart (1,7 µs avant la 26.F, à 0,3 µs près le bruit de la
mesure). Depuis la slice 26.E, cette ligne
met aussi en circuit le ping-pong, les deux filtres de boucle, la
largeur et l'envoi des échos à la réverbe : mesure du 2026-12-29 sur
le Mac, x1, 33,7 µs contre 32,0 µs pour `FX plein` le même jour, soit
33,7 - 32,0 = 1,7 µs d'écart (5,8 µs dans la table ci-dessous, qui
date d'avant et n'a pas été refaite). La ligne `FX DIST` joue `STACK FB`
avec `DIST` seul (`SIN FOLD` à 0.6, filtre `POST`).

Mesure du 2026-12-24 sur le Mac, 16 voix, 5 s par situation, moyenne
par bloc de 1 333 µs, écart avec `STACK FB` entre parenthèses :

| | `STACK FB` | `FX plein` | `FX + bus` | `FX DIST` |
|---|---|---|---|---|
| x1 | 26,8 µs | 31,4 µs (4,6) | 32,6 µs (5,8) | 35,6 µs (8,8) |
| x2 | 54,7 µs | 61,9 µs (7,2) | 65,0 µs (10,3) | 64,8 µs (10,1) |
| x4 | 108,5 µs | 119,4 µs (10,9) | 121,0 µs (12,5) | 122,3 µs (13,8) |

Un gabarit plein coûte donc 5 à 11 µs par bloc (0,3 à 0,8 %), six
inserts et le bus 6 à 13 µs. `DIST` seul coûte plus qu'un gabarit
plein, 9 à 14 µs (0,7 à 1 %) : sa forme est calculée à 192 kHz. Les
effets tournent à 48 kHz, une fois pour toutes les voix ; l'écart qui
monte avec le suréchantillonnage n'est pas expliqué (le calcul des
effets est le même dans les trois cas).

Deux gabarits pleins et le bus, la formule la plus lourde prévue :
l'estimation, faite avant que la seconde partie existe, est la somme d'un
gabarit plein et de `FX + bus`, soit 4,6 + 5,8 = 10,4 µs en x1 (0,8 %
du bloc) et 10,9 + 12,5 = 23,4 µs en x4 (1,8 %). Bus éteint (envois à
0, queues finies), il ne coûte rien. Depuis que le moteur a deux
parties, `miss-tables-bench parts` mesure la situation réelle (16 voix
dans un patch, puis 8 et 8 dans deux) : ses chiffres sont dans « Deux
parties », plus haut. Il ne mesure pas encore deux gabarits pleins.

Les chiffres publiés avant le 2026-12-24 au soir (21 µs pour un
gabarit plein, 24 à 34 µs avec le bus) étaient faux : le banc ajoutait
par erreur une source Plaits à ces deux situations.

