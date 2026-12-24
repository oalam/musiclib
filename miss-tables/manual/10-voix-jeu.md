# Voix et jeu

16 voix au plus sonnent en même temps. Quand elles sont toutes prises, une
nouvelle note prend la voix relâchée la plus ancienne, sinon la plus
ancienne encore tenue.

## Jeu à une voix, glissement et accent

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

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `voice.pitch` | hauteur des 4 opérateurs, en demi-tons | -24 à 24 | 0 |
| `voice.mode` | `POLY` : 16 voix. `MONO` : une voix, chaque note relance les enveloppes. `LEGATO` : une voix, une note liée glisse sans relancer les enveloppes | `POLY`, `MONO`, `LEGATO` | `POLY` |
| `voice.glide` | temps du glissement d'une note liée, en secondes (`LEGATO`) | 0 à 2 | 0 |
| `accent.threshold` | vélocité à partir de laquelle une note est accentuée | 0 à 1 | 0.787 |
| `accent.amount` | dose de l'accent : niveau, ouverture des filtres, chute de l'enveloppe 1 raccourcie | 0 à 1 | 0 |
