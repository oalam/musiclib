# Quantize, swing, note repeat

Un doigt n'est jamais exactement sur le temps : il arrive quelques
dizaines de millisecondes avant ou après. Joué par-dessus une machine
parfaitement régulière, cet écart s'entend comme un flam, deux coups au
lieu d'un. La quantize le corrige : elle déplace chaque frappe sur la
grille de la DT2. Le swing décale cette grille pour qu'elle balance
comme celle de la DT2. Le note repeat, lui, tient la grille à la place
du doigt : pad tenu, la note se répète toute seule à la division
choisie, et le doigt ne règle plus que la force.

Tout cela repose sur l'horloge de la DT2. mr-brain reçoit 24 tops par
noire, soit 6 par double croche, et en déduit non seulement le tempo
mais l'instant exact de chaque pas à venir. Une note quantizée part à
cet instant calculé, pas à l'arrivée d'un top : le tremblement de la
liaison USB (environ 1 ms) n'est pas recopié dans le son.

Exemple : DT2 à 143 BPM, quantize en 1/16. Une double croche dure
60 / 143 / 4 = 105 ms. Un pad frappé 30 ms avant le pas attend 30 ms et
tombe dessus. Frappé 30 ms après, il part tout de suite. NOTE REPEAT
tenu et pad 4 tenu : le charley joue toutes les doubles croches ; deux
crans de l'encodeur maître vers la droite le passent en 1/32.

## La quantize

**GRID** fait défiler `off` → `1/16` → `1/8`. Sa LED est allumée quand
la quantize est active. Le menu QUANT fait la même chose.

La règle est celle du pas le plus proche :

| La frappe tombe | Ce qui se passe | En 1/16 à 143 BPM |
|---|---|---|
| dans la première moitié du pas | la note part tout de suite | jusqu'à 52 ms après le pas |
| dans la seconde moitié | la note attend le pas suivant | jusqu'à 52 ms d'attente |

- **Une frappe en avance est corrigée, une frappe en retard ne l'est
  pas** : on ne peut pas rattraper le passé. Elle part aussitôt, avec
  son retard. Pour être toujours sur la grille, viser un peu avant le
  temps.
- **En 1/8**, la fenêtre double : une frappe jusqu'à 105 ms avant la
  croche l'attend.
- **Sur `off`**, tout part à l'instant de la frappe.
- **Transport arrêté**, il n'y a pas de grille : tout part tout de
  suite.
- La quantize vaut pour toutes les notes jouées aux pads. Les pas du
  mode `SEQ` n'en dépendent pas : l'app les joue sur sa propre grille.

**Avant un LIVE REC, mettre GRID sur `off`.** La DT2 quantize
elle-même ce qu'elle enregistre, y compris les frappes en retard, que
la MK2 ne peut pas corriger. Laisser les deux quantizer donne des notes
déplacées deux fois.

## Le swing

**SWING tenu + encodeur maître** : de 50 à 75 %. La LED SWING est
allumée au-dessus de 50.

Le swing retarde une double croche sur deux, celles qui tombent entre
les croches. Le pourcentage dit où tombe cette double croche dans la
croche :

| Swing | Place de la double croche | Retard à 143 BPM |
|---|---|---|
| 50 % | au milieu : pas de swing | 0 |
| 54 % | | 0,04 × 210 = 8 ms |
| 60 % | | 0,10 × 210 = 21 ms |
| 66 % | aux deux tiers : triolet | 0,16 × 210 = 34 ms |
| 75 % | aux trois quarts | 0,25 × 210 = 52 ms |

Le calcul : une croche dure 2 × 105 = 210 ms à 143 BPM ; le retard vaut
(swing − 50) / 100 × 210 ms.

La DT2 n'annonce pas son swing. **Il faut régler celui de la MK2 à la
même valeur que celui du pattern**, à la main. Si les deux diffèrent,
les notes de la MK2 flamment contre les contretemps de la DT2.

Le swing s'applique aux notes quantizées, au repeat, à l'arpège et au
séquenceur.

## Le note repeat

| Geste | Effet |
|---|---|
| NOTE REPEAT tenu + pad tenu | le pad se répète à la division choisie |
| NOTE REPEAT tenu + encodeur maître | la division, bornée de 1/4 à 1/64 |
| bouton d'écran 5 puis encodeur maître | la division, sans tenir NOTE REPEAT (entrée `DIV` du menu) |
| SHIFT + NOTE REPEAT | verrouille le repeat : il reste actif sans tenir le bouton ; même geste pour le libérer |

![NOTE REPEAT tenu, 1/16 sur le charley](img/17-repeat.png)

Les 8 divisions s'affichent sous leurs boutons, la choisie en inverse :

| Bouton | Division | Coups par mesure | Durée à 143 BPM |
|---|---|---|---|
| 1 | 1/4 | 4 | 420 ms |
| 2 | 1/8 | 8 | 210 ms |
| 3 | 1/8T | 12 | 140 ms |
| 4 | 1/16 | 16 | 105 ms |
| 5 | 1/16T | 24 | 70 ms |
| 6 | 1/32 | 32 | 52 ms |
| 7 | 1/32T | 48 | 35 ms |
| 8 | 1/64 | 64 | 26 ms |

- **Le premier coup** tombe sur la division la plus proche, puis un
  coup par division, calé sur la mesure de la DT2 : un roulement en
  1/16 tombe sur les doubles croches du pattern, où qu'on l'ait
  commencé.
- **Chaque coup dure la moitié de la division.**
- **La force se règle en tenant** : la vélocité de chaque coup est la
  pression du pad à cet instant. Appuyer de plus en plus fort fait un
  crescendo.
- **Plusieurs pads tenus** se répètent ensemble, chacun sur sa track.
- **Changer de division en cours** prend effet au coup suivant.
- **Transport arrêté**, pas de repeat : le pad joue une fois.

La division est partagée avec l'arpégiateur et le séquenceur : la
changer ici la change là-bas.

En `ARPG`, NOTE REPEAT a un autre rôle : il maintient l'arpège
(« L'arpégiateur »).

## Recettes

| But | Geste |
|---|---|
| roulement de snare sur la dernière mesure | NOTE REPEAT tenu, pad 3 tenu, 1/16 puis 1/32 sur les deux derniers temps, en appuyant de plus en plus fort |
| charleys en triolets par-dessus un pattern droit | NOTE REPEAT, pad 4, 1/16T |
| kick doublé pour une relance | repeat verrouillé en 1/8, pad 1 tenu une mesure |
| ligne de basse à une note | clavier, repeat en 1/16, changer de pad en gardant le doigt appuyé |

## Régler à l'oreille

Pour juger du calage, mettre un son sec sur une track (un rim), le
frapper au repeat en 1/4 par-dessus le kick de la DT2 : les deux doivent
se confondre en un seul coup. Un flam constant vient presque toujours
d'un swing différent entre les deux machines, ou d'Elektron Transfer
resté ouvert.

`mr-brain clock` affiche dans le terminal le tempo lu et la régularité
des tops reçus ; `mr-brain clock --bench-note 3` envoie en plus une note
à chaque noire pour mesurer l'écart entre l'instant visé et l'instant
d'envoi. Mesure de référence sur le Mac : 0,17 ms d'écart type.

Quoi vérifier : à 143 BPM, des frappes volontairement en avance tombent
sur la grille ; le repeat en 1/16 sur le charley ne flamme pas contre
celui de la DT2 ; à swing égal sur les deux machines, les contretemps
coïncident.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `play.quantize` | quantize au lancement | `off`, `1/16`, `1/8` | `1/16` |
| `play.swing` | swing au lancement | 50 à 75 | 50 |
| `play.repeat` | division au lancement | les 8 divisions | `1/16` |
| `play.horizon_ms` | avance avec laquelle une note calée est confiée à l'envoi | millisecondes | 20 |
