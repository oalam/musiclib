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
