# Jeu à une voix, glissement et accent (slice 6.B)

Exemple, patch `slide` : une scie dans `LP Diode24`, `voice.mode` =
`LEGATO`, `voice.glide` = 0.06, `accent.amount` = 0.8.

```bash
~/.cache/miss-tables/build/miss-tables-render patches/slide.json ~/Desktop/slide.wav --os 2 --acid
```

| `voice.mode` | Ce que fait une note |
|---|---|
| `POLY` | prend une des 16 voix |
| `MONO` | la seule voix repart sur chaque note, enveloppes relancées, sans glissement |
| `LEGATO` | note détachée : comme `MONO`. Note liée (jouée avant de relâcher la précédente) : la hauteur glisse en `voice.glide` secondes, les enveloppes continuent |

- **Lier une note** : la jouer pendant que la précédente est encore
  tenue. Depuis un séquenceur, c'est une note plus longue que son pas.
- **Relâcher la note entendue** rend la main à la précédente encore
  tenue.
- **Accent** : une note dont la vélocité atteint `accent.threshold`
  (100 sur 127 par défaut) est accentuée. `accent.amount` règle les
  trois effets ensemble ; à 1 : 2 dB de plus, les filtres ouverts de
  2 octaves de plus par l'enveloppe 1, et la chute de cette enveloppe
  ramenée au quart. À 0, pas d'accent.
- **Une note liée n'accentue pas** : elle garde la vélocité et l'accent
  de la note qui a ouvert la phrase.
- **L'accent demande un filtre** pour son effet de timbre ; sans filtre
  il ne reste que le niveau.

Quoi écouter (rendus `6B-*.wav` : `slide`, `slide-sans-accent`,
`slide-sans-glide`, `slide-nu`) : le glissement est-il assez rapide à
0,06 s ; l'accent claque-t-il sans écraser les autres notes ; la chute
raccourcie donne-t-elle le « wow » attendu.
