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

## Effets de la partie

La ligne `FX plein` du banc joue `STACK FB` avec les 8 cases prises
(`LOFI`, `FILT`, `KILL`, `COMB`, `COMB2`, `CHOR`, `NOISE`, `GAIN`).
Mesure du 2026-12-24 sur le Mac, 16 voix, moyenne par bloc de
1 333 µs :

| | `STACK FB` | `FX plein` | Écart |
|---|---|---|---|
| x1 | 26,1 µs | 46,8 µs | 20,7 µs |
| x2 | 55,1 µs | 76,0 µs | 20,9 µs |
| x4 | 105,9 µs | 131,3 µs | 25,4 µs |

Un gabarit plein coûte donc environ 21 µs par bloc (1,6 %), quel que
soit le suréchantillonnage : les effets tournent à 48 kHz, une fois
pour toutes les voix.
