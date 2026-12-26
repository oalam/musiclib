# Tracks et encodeurs

Régler un son sur la DT2 demande trois gestes : choisir la track,
trouver la page du paramètre, tourner le bouton. Pendant un set, c'est
trop long pour les réglages qu'on touche sans cesse : le niveau, le
filtre, les envois d'effets. Les 8 encodeurs de la MK2 gardent ces
réglages sous les doigts en permanence, pour la track qu'on a
sélectionnée, sur deux pages qui sont les mêmes pour toutes les tracks.
Chaque rotation part vers la DT2 comme si on tournait son bouton, et
s'enregistre de la même façon.

Exemple : SELECT + pad 9, la basse. BROWSE ▶ pour la page 2. L'encodeur
2 (`CUT`) descend : le filtre de la basse se ferme sur la DT2. SHIFT
tenu, l'encodeur 3 (`RES`) monte pour un effet ; SHIFT relâché, la
résonance revient d'elle-même à sa valeur d'avant.

![SELECT + pad 9, puis deux encodeurs tournés](img/13-encodeur.png)

## La track sélectionnée

C'est la track que règlent les encodeurs et que joue le clavier. Elle
s'affiche à gauche, sous le pattern (`TR 9`).

| Geste | Effet |
|---|---|
| SELECT + pad n | sélectionne la track n |
| SELECT + pad 16 | sélectionne l'AUTO CHANNEL : les encodeurs règlent la track active de la DT2 |
| tourner un bouton sur la DT2 | sélectionne la track de ce bouton sur la MK2 (`T04 selected (DT2)`) |
| `SYN 1`, `SYN 2` | sélectionne la track 17 ou 18 du synthé |
| menu TRACK | la même chose, à l'encodeur maître |

Tant que SELECT est tenu, les pads montrent les tracks (pad n =
track n) : seul le pad de la track sélectionnée est allumé.

**La MK2 suit la DT2, mais seulement quand un bouton y tourne.** Changer
de track avec `[TRK]` n'envoie rien : la MK2 ne le voit pas. Dès qu'on
tourne un bouton de cette track, elle suit.

Piège : la track sélectionnée n'est pas forcément la track affichée sur
la DT2. Avant de tourner un encodeur, regarder `TR` à l'écran gauche,
pas la DT2.

## Les deux pages

**BROWSE ◀ ▶** change de page, en boucle. `page 2/2` passe à l'écran.

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 1 | `LVL` | `BR` | `OVER` | `SRR` | `DEL` | `REV` | `CHO` | `TUNE` |
| 2 | `LVL` | `CUT` | `RES` | `ENV` | `MW` | `BC` | `PB` | `FBK` |

| Nom | Ce qu'il règle sur la DT2 | Remarque |
|---|---|---|
| `LVL` | niveau de la track | sur les deux pages : toujours sous l'encodeur 1 |
| `BR` | réduction de bits | grain |
| `OVER` | overdrive de la track | |
| `SRR` | réduction de fréquence d'échantillonnage | grain |
| `DEL`, `REV`, `CHO` | envois vers le delay, la réverbe, le chorus | |
| `TUNE` | hauteur du sample | jauge depuis le centre |
| `CUT` | fréquence du filtre | |
| `RES` | résonance | |
| `ENV` | profondeur de l'enveloppe du filtre | jauge depuis le centre |
| `MW` | molette de modulation | n'agit que si le preset lui assigne des paramètres |
| `BC` | breath | n'agit que si le preset lui assigne des paramètres |
| `PB` | pitch bend | seulement SHIFT tenu (ci-dessous) |
| `FBK` | feedback du delay | global : le même pour toutes les tracks (ci-dessous) |

La page 1 porte le grain et les envois, la page 2 le filtre et les
modulations. Les pages sont dans la config : on peut en changer le
contenu ou en ajouter (« Configuration »).

## Valeurs connues, valeurs hors prise

Les encodeurs de la MK2 tournent sans butée : ils n'ont pas de
position, ils disent seulement « un peu plus », « un peu moins ».
mr-brain doit donc savoir d'où partir. Il retient, pour chaque track et
chaque paramètre, la dernière valeur connue : celle qu'il a envoyée, ou
celle qu'il a vue passer quand le bouton a été tourné sur la DT2.

| Jauge | Ce que ça veut dire | Première rotation |
|---|---|---|
| pleine | la valeur affichée est celle de la DT2 | part de là, sans saut |
| en pointillé | valeur hors prise : la DT2 a peut-être autre chose | part de la dernière valeur connue : saut possible |

Une valeur passe hors prise dans deux cas : la DT2 **change de
pattern** (elle recharge un kit, et n'en dit rien), ou une **session
est reprise** au chargement du projet. Une valeur jamais vue vaut 64.

Astuce : pour remettre une valeur en prise sans saut, tourner d'un cran
le bouton correspondant sur la DT2. La MK2 apprend la vraie valeur, la
jauge redevient pleine.

Piège : sur un paramètre sensible (le niveau, la hauteur), le saut de la
première rotation après un changement de pattern s'entend. Le toucher
d'abord sur la DT2, ou le régler avant le changement.

## Réglage temporaire : SHIFT + encodeur

Tout ce qui est tourné SHIFT tenu revient à sa valeur d'avant au
relâché de SHIFT. C'est un geste de jeu : fermer un filtre pour un
break, pousser un delay sur une fin de phrase, et tout retrouver d'un
doigt.

- Plusieurs encodeurs peuvent être tournés pendant le même appui : tous
  reviennent ensemble.
- En SOLO, le retour vaut pour toutes les tracks du groupe.
- Sans SHIFT, un réglage reste où on l'a mis.

## Le pitch bend

`PB` ne joue que SHIFT tenu ; sans SHIFT l'écran répond
`PB: hold SHIFT`. Au relâché de SHIFT il revient au centre, comme une
molette à ressort.

Il change toujours la hauteur, sans rien assigner : son étendue est
PITCH BEND DEPTH, dans SOUND SETUP > TRACK sur la DT2. Le menu PITCH
BEND du preset n'ajoute que des paramètres modulés en plus de la
hauteur. Avec PITCH BEND DEPTH à 0, `PB` ne pilote que ces paramètres.

## Le feedback du delay

`FBK` n'est pas un réglage de track : c'est le feedback du delay de la
DT2, commun à tout le pattern. Il garde une seule valeur, quelle que
soit la track sélectionnée, et part sur le canal de contrôle des effets
(`FX CONTROL CH` de la DT2, à régler sur 9). L'écran affiche
`FX FBK 90`.

Il est plafonné à 125 : au-delà, le delay s'emballe.

## La course des encodeurs

Un geste lent est fin, un geste vif est rapide :

| Geste | Course de 0 à 127 | Calcul |
|---|---|---|
| lent | 1,86 tour | 127 crans × 15 unités / 1024 unités par tour |
| vif | 0,50 tour | 127 × 4 / 1024 |

La course lente est calée sur celle d'un bouton de la DT2 (environ
17 crans par quart de tour). Entre les deux, la course varie avec la
vitesse du geste, mesurée sur 40 ms. Une rotation isolée compte
toujours comme lente : un petit coup ne fait jamais un grand saut.

Pour régler ces seuils : `play --show-speed` affiche la vitesse de
chaque geste dans le terminal ; `play --raw-per-step 8` essaie une
course fixe sans accélération.

## Ce que la DT2 reçoit, et ce qu'elle en garde

Chaque cran envoie un message de contrôle (CC) sur le canal de la
track. La DT2 le traite comme son propre bouton. En LIVE REC, elle
l'enregistre en p-lock, un par pas, **que la track soit active ou
non** : on peut enregistrer le filtre de la basse en regardant le kick
(« Garder dans la DT2 »).

Les tracks 17 et 18 du synthé n'ont pas ces réglages : leurs cases
restent vides.

Quoi vérifier : tourner `CUT` sur la MK2 fait bouger le bouton du
filtre à l'écran de la DT2 ; tourner un bouton sur la DT2 fait bouger
la jauge de la MK2 et sélectionne la track ; SHIFT relâché, le son
revient exactement à ce qu'il était.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `encoders.pages` | les pages de 8 encodeurs : `name`, `cc`, et au besoin `bipolar`, `pitchbend`, `fx`, `max` | une liste de 8 par page | 2 pages |
| `encoders.raw_per_step` | geste lent : unités brutes de la MK2 par cran | 4 et plus | 15 |
| `encoders.accel.raw_per_step` | geste vif : unités brutes par cran | 4 et plus | 4 |
| `encoders.accel.slow` | vitesse sous laquelle le geste est lent, en unités par seconde (1024 = un tour par seconde) | | 300 |
| `encoders.accel.fast` | vitesse au-dessus de laquelle le geste est vif | | 1500 |
| `encoders.accel.window_ms` | fenêtre de mesure de la vitesse | millisecondes | 40 |
| `midi.fx_channel` | canal des encodeurs globaux (`FBK`) | 1 à 16 | 9 |
| `midi.knobs_on_track_channel` | la MK2 suit la track dont un bouton tourne sur la DT2 (`OUTPUT CH` = TRACK CH) | oui, non | oui |
