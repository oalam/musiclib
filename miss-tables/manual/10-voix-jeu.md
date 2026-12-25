# Voix et jeu

Une voix est une note en train de sonner, avec tout ce qu'il lui faut :
ses oscillateurs, ses filtres, ses enveloppes. Un piano a une corde par
touche ; un synthé a un nombre fixe de voix qu'il prête aux notes à
mesure qu'elles arrivent, et qu'il reprend quand elles se taisent.
Cette note décrit ce prêt (qui joue quoi, qui cède quand tout est
pris) et les façons de jouer une ligne à une seule voix : notes
détachées, notes liées qui glissent, notes accentuées, à la manière
d'une basse acide.

16 voix au plus sonnent en même temps. Quand elles sont toutes prises, une
nouvelle note prend la voix relâchée la plus ancienne, sinon la plus
ancienne encore tenue.

## Jeu à une voix, glissement et accent

Exemple, patch `slide` : une scie dans `LP Diode24`, `voice.mode` =
`LEGATO`, `voice.glide` = 0.06, `accent.amount` = 0.8.

```bash
~/.cache/miss-tables/build/miss-tables-render patches/essais/slide.json ~/Desktop/slide.wav --os 2 --acid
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

## Qui cède quand les 16 voix sont prises

1. Une note prend une voix libre.
2. Sinon, la voix relâchée la plus ancienne cède : sa queue est coupée.
3. Sinon, la voix tenue la plus ancienne cède.

- **Une voix reste prise après le relâchement** tant que son enveloppe
  d'ampli n'est pas retombée : environ 2 x `amp.release`. À 1 s de
  relâchement et 8 notes par seconde, 2 x 1 x 8 = 16 voix sont déjà
  occupées par des queues.
- **Une voix libre ne coûte rien** : un accord de 3 notes calcule
  3 voix.
- **La queue du résonateur survit à la voix** : pour de longues
  résonances sans manger les voix, `amp.release` court et
  `resonator.damping` haut.
- **Une voix reprise n'est pas remise à zéro** : ses enveloppes
  repartent de leur niveau du moment, ses oscillateurs et ses filtres
  gardent leur état (voir « Pièges » plus bas). La note qui cède, elle,
  est coupée : sur un son encore fort, cela peut s'entendre. La parade
  est la même : des relâchements d'ampli courts.
- **Avec deux parties**, le réservoir est commun : une partie qui joue
  beaucoup prend des voix à l'autre, mais lui en laisse toujours 4
  (« Comprendre le moteur », « Deux parties »). En `MONO` ou `LEGATO`,
  une partie ne prend qu'une voix.
- **Pile de notes** en `MONO` et `LEGATO` : 16 notes tenues au plus sont
  gardées en mémoire pour rendre la main à la précédente.

## La hauteur de la voix

`voice.pitch` transpose les 4 opérateurs ensemble, et avec eux la
source et le résonateur, qui ont en plus leur propre décalage. C'est la
destination du vibrato et des chutes de hauteur.

| But | Route vers `voice.pitch` | Calcul |
|---|---|---|
| vibrato d'un quart de ton | LFO, profondeur 0.01 | 0,01 x 48 = 0,5 demi-ton de chaque côté |
| pitch bend de 2 demi-tons | `bend`, profondeur 0.042 | 2 / 48 |
| chute d'une octave à l'attaque | enveloppe libre, profondeur 0.25 | 0,25 x 48 = 12 |
| kick : chute de deux octaves | enveloppe libre, profondeur 0.5 | 24 |

Le glissement (`voice.glide`) suit une courbe qui ralentit : la moitié
de l'intervalle est faite à 0,15 x le temps réglé, 90 % à la moitié,
99 % au bout. À 0,06 s, une note liée est à 90 % de sa cible en 30 ms.
Le temps est le même pour un demi-ton ou pour deux octaves.

## L'accent en chiffres

| `accent.amount` | Niveau | Ouverture des filtres par l'enveloppe 1 | Chute de l'enveloppe 1 |
|---|---|---|---|
| 0.25 | +0,5 dB | +6 demi-tons | x 0,81 |
| 0.5 | +1 dB | +12 | x 0,63 |
| 0.8 (patch `slide`) | +1,6 dB | +19 | x 0,40 |
| 1 | +2 dB | +24 | x 0,25 |

La chute vaut 1 - 0,75 x `amount`. L'ouverture s'ajoute à celle de
`filterN.env`, sur les deux filtres. Le seuil se compare à la
vélocité : 0.787 = 100 sur 127.

## Recettes

| But | Réglages |
|---|---|
| ligne acide | `LEGATO`, `voice.glide` 0.04 à 0.08, `accent.amount` 0.6 à 1, filtre `LP Diode24`, `filterN.env` 0.2 à 0.4, enveloppe 1 courte |
| basse mono qui retape | `MONO`, toutes les phases en `RESET`, relâchement court |
| lead lié | `LEGATO`, `voice.glide` 0.1 à 0.3, vibrato en fondu entrant (`lfoN.fade` négatif) |
| accords larges | `POLY`, `amp.release` sous 0,5 s si le jeu est dense |

Pièges :

- **Une note qui tombe sur une voix encore sonnante ne repart pas de
  zéro** (note suivante en `MONO` sans silence entre les deux, ou voix
  reprise en `POLY` quand les 16 sont prises) : les enveloppes remontent
  de là où elles sont, les oscillateurs gardent leur phase même en
  `RESET`, les filtres leur état. Sans cela, la reprise claque. Une
  phase en `RESET` ne repart donc de zéro que sur une voix au repos :
  pour une basse qui retape toujours pareil, garder un relâchement plus
  court que l'écart entre deux notes.
- **En `MONO` et `LEGATO`, relâcher la note entendue fait rejouer la
  précédente** si elle est encore tenue. Un jeu lié « sale » au clavier
  fait donc revenir des notes.
- **L'accent se joue à la vélocité** : une séquence dont toutes les
  notes dépassent le seuil est accentuée partout, donc nulle part.
- **`voice.glide` ne fait rien en `POLY` ni en `MONO`**.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `voice.pitch` | hauteur des 4 opérateurs, en demi-tons | -24 à 24 | 0 |
| `voice.mode` | `POLY` : 16 voix. `MONO` : une voix, chaque note relance les enveloppes. `LEGATO` : une voix, une note liée glisse sans relancer les enveloppes | `POLY`, `MONO`, `LEGATO` | `POLY` |
| `voice.glide` | temps du glissement d'une note liée, en secondes (`LEGATO`) | 0 à 2 | 0 |
| `accent.threshold` | vélocité à partir de laquelle une note est accentuée | 0 à 1 | 0.787 |
| `accent.amount` | dose de l'accent : niveau, ouverture des filtres, chute de l'enveloppe 1 raccourcie | 0 à 1 | 0 |
