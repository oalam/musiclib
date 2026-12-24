# Implémentation : matrice

Faire agir un oscillateur sur un autre, c'est toucher à la façon dont
le second parcourt sa forme d'onde : le pousser en avant et en arrière
(modulation de phase, le principe de la FM), le multiplier (anneau), ou
le forcer à recommencer son cycle (sync). Les trois se calculent point
par point, des dizaines de milliers de fois par seconde, et les quatre
opérateurs dépendent les uns des autres : il faut bien décider qui est
calculé d'abord. La réponse retenue, tous en même temps avec un point
de retard, a des conséquences audibles.

Ce que calcule une case selon son type, dans quel ordre, et ce que cela
implique pour un son FM, d'anneau ou de sync. L'usage est dans « La
matrice », le principe dans « Comprendre le moteur ».

## Où dans le code

| Fichier | Rôle |
|---|---|
| `engine/Matrix.h`, `.cpp` | emplacements, préréglages, glissement entre deux emplacements |
| `engine/Voice.cpp` (`renderInto`) | le calcul, échantillon par échantillon |

## Ordre du calcul, à chaque échantillon

1. Cases de phase : chaque cible additionne profondeur x 2 x dernière
   sortie de sa source.
2. Les 4 opérateurs sont lus (phase propre + ce total), passent leurs
   traitements, leur enveloppe et leur niveau.
3. Cases d'anneau : appliquées sur ces sorties toutes fraîches.
4. Cases de sync : corrigent la phase des cibles pour l'échantillon
   suivant.
5. Les sorties partent vers les filtres et deviennent la « dernière
   sortie » de l'échantillon suivant.

Seules les cases non nulles sont parcourues : une matrice vide ne coûte
rien.

## Case de phase

L'unité est le cycle. À la profondeur `d`, une source de crête 1
déplace la phase de la cible de `d x 2` cycles, soit un indice de
modulation de d x 2 x 2 pi radians :

| Profondeur | Indice | Paires de bandes latérales audibles (indice + 1) |
|---|---|---|
| 0,1 | 0,2 x 6,28 = 1,3 | 2 |
| 0,5 (usine) | 6,3 | 7 |
| 1 | 12,6 | 14 |

Sur un la 4 modulé par un opérateur de même ratio, la profondeur 0,5
remplit donc le spectre jusqu'à 440 + 7 x 440 = 3 520 Hz, la
profondeur 1 jusqu'à 440 + 14 x 440 = 6 600 Hz. La source compte avec
son enveloppe et son `opN.level` : niveau 0,5 = indice divisé par 2.

**Un échantillon de retard.** Une case lit la sortie précédente de sa
source : 20,8 µs en x1, 10,4 µs en x2. Pour un modulateur à 1 kHz, cela
fait 360 x 1 000 / 48 000 = 7,5 degrés de retard en x1, 3,75 en x2. Un
son FM très aigu ou une boucle entre deux opérateurs peut donc changer
légèrement de couleur entre x1 et x2.

**Réinjection** (diagonale). Elle lit la moyenne des deux dernières
sorties. C'est un passe-bas très simple, de gain cos(pi f / cadence) :

| Fréquence | Gain en x1 | Gain en x2 |
|---|---|---|
| 1 kHz | cos(3,75 degrés) = 0,998 | 0,999 |
| 12 kHz | cos(45 degrés) = 0,71 (-3 dB) | 0,92 |
| 24 kHz | 0 | 0,71 |

Il casse l'oscillation à la demi-cadence qui transformerait la
réinjection en bruit. `STACK FB` pose 4 > 4 à 0,4, soit un indice de
0,4 x 12,6 = 5 : déjà une scie dure, proche du bruit sur une table
riche.

**Repliement.** La copie de table protège l'opérateur seul, pas les
bandes latérales : elles n'ont pas de limite haute. Elles se replient
dès que note + (indice + 1) x fréquence de la source dépasse la moitié
de la cadence.

## Case d'anneau

Hors diagonale : cible x (1 - d + d x source). À d = 1, produit pur.

- La source est lue après son enveloppe et son niveau : un `opN.level`
  de 0,5 sur la source divise par 2 la part d'anneau, pas la part
  directe.
- L'anneau agit sur la sortie de la cible, donc aussi sur ce qu'elle
  envoie aux autres cases à l'échantillon suivant.

Sur la diagonale : cible x (1 - d) + d x cible², puis un passe-haut à
20 Hz sur la part au carré. Un sinus au carré vaut
0,5 - 0,5 x cos(2 x phase) : l'octave à demi-niveau, et un continu de
0,5 que le passe-haut retire. Sur une table riche, le carré donne
toutes les sommes et différences d'harmoniques, donc des harmoniques
pairs en plus.

## Case de sync

Quand la source finit un cycle, la voix connaît l'instant exact entre
deux échantillons. La phase qu'avait la cible à cet instant est
multipliée par (1 - d), puis la cible avance du temps écoulé depuis.

| Profondeur | Phase de la cible après le passage, si elle était à 0,8 |
|---|---|
| 1 | 0 : hard sync |
| 0,5 | 0,4 |
| 0,1 | 0,72 |

- **Sync progressif** : à chaque cycle de la source, l'écart restant
  est multiplié par (1 - d). La cible se cale d'autant plus vite que
  `d` est haut ; entre les deux, elle bat contre la source.
- **Le passage compté est celui de la phase propre de la source**, pas
  de sa phase modulée : moduler la source en phase ne déplace pas les
  instants de sync.
- **Le saut n'est pas adouci.** L'instant est exact, mais la
  discontinuité est rendue telle quelle : elle se replie. C'est la
  raison du conseil « x2 ou x4 » pour le sync.
- Le sync d'un opérateur sur lui-même est ignoré.

## Glisser entre deux matrices

- Profondeurs et niveaux de sortie vont en ligne droite d'un
  emplacement à l'autre, puis en ligne droite d'un bloc au suivant.
- Une case de types différents des deux côtés passe par zéro à
  mi-course : sa profondeur vaut départ x (1 - 2 t) avant le milieu,
  arrivée x (2 t - 1) après.
- Une case à zéro n'a pas de type : elle prend celui du voisin, sans
  passage par zéro.
- La position est lue par voix et par bloc : une route vers
  `matrix.position` donne 750 valeurs par seconde, lissées.

## Pour le sound design

- **Doser la brillance FM par le niveau de la source, pas par la
  case** : l'enveloppe du modulateur est le geste le plus musical, la
  case fixe le plafond.
- **Ratios et bandes latérales** : les partiels sont à cible ± n x
  source. Source à ratio 2 : impairs seulement. Source à ratio non
  entier : partiels fixes par rapport à la note, donc timbre de cloche
  qui suit le clavier.
- **Réinjection plus douce en x2** : le passe-bas de la moyenne coupe
  moitié moins dans la bande audible. Une réinjection réglée en x1
  sonne un peu plus brillante en x2.
- **Anneau à 0,5** : trémolo à la fréquence de la source autour du son
  direct ; avec une source lente (ratio 0,01), c'est un trémolo par
  voix.
- **Sync entre 0,3 et 0,7** : la zone où la cible accroche et décroche,
  la plus vivante quand `matrix.position` ou le ratio bouge.

## Limites et pistes

- Sync sans limitation de bande. Les méthodes connues corrigent le saut
  par un résidu calculé (BLEP) ou filtrent le signal synchronisé
  (VEILLE.md, « Repli, saturation, sync : repliement »).
- Le retard d'un échantillon dépend de la cadence : un patch FM n'est
  pas identique au bit près entre x1, x2 et x4.
- Aucune compensation de niveau quand la matrice ajoute des sorties :
  `PARA` sort 4 opérateurs, `STACK` un seul.
