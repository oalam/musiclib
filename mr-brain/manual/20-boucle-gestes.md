# La boucle de gestes

Un looper audio enregistre du son et le rejoue. La boucle de gestes
enregistre ce que font les mains et le refait : les frappes de pads
avec leur pression, les encodeurs tournés, les réglages de l'arpège. À
chaque tour, ces gestes repassent par mr-brain comme s'ils venaient
d'être faits, et la DT2 reçoit les mêmes notes et les mêmes réglages.
On pose ainsi une ligne et un mouvement de filtre sur 8 mesures, puis
on a les deux mains libres pour autre chose.

La boucle de gestes fait doublon avec le mode `SEQ` (« Le séquenceur
SEQ ») : son retrait est arbitré, pas encore fait. Elle marche encore
comme décrit ici ; les gestes faits en `SEQ` n'y sont pas enregistrés.

C'est un brouillon. La boucle vit dans la mémoire du Pi : elle est
perdue à l'extinction et au changement de projet. Pour garder ce
qu'elle joue, on passe la DT2 en LIVE REC pendant un tour (« Garder
dans la DT2 »).

À essayer : la boucle est codée et couverte par des tests, mais n'a pas
encore été validée sur la machine.

Exemple : DT2 lancée à 160 BPM, mode `ARPG`, track 10. REC : la LED
clignote, l'écran droit affiche `ARM`. Au premier temps de la mesure
suivante, `REC`. Trois pads tenus dès la mesure 1, le motif changé à la
mesure 5, `CUT` ouvert sur les mesures 7 et 8. À la neuvième mesure, la
boucle reprend seule : les mêmes notes, le même changement de motif, le
même filtre. 8 mesures à 160 BPM durent 8 × 1,5 = 12 s.

![Enregistrement en cours : REC à la place de l'étiquette du mode, cinquième mesure d'une boucle de 8](img/20-boucle.png)

## Les gestes

| Geste | Effet | Écran droit | LED REC |
|---|---|---|---|
| REC tenu + bouton d'écran 1 à 4 | longueur : 1, 2, 4 ou 8 mesures, boucle vide seulement | | |
| REC | arme la boucle ; elle part au premier temps de la mesure suivante | `ARM`, puis `REC` | clignote, puis pleine |
| REC, en enregistrement | lecture seule : les mains jouent par-dessus sans rien enregistrer | `LOOP` | faible |
| REC, en lecture | reprend l'enregistrement par-dessus (overdub) | `REC` | pleine |
| SHIFT + pad 1 | annule le dernier geste enregistré ; un de plus à chaque appui | `UNDO CUT T10` | |
| SHIFT + pad 2 | rétablit le geste annulé | | |
| SHIFT + REC | coupe la boucle sans la vider | `OFF` | éteinte |
| SHIFT + REC ou REC, boucle coupée | elle repart de son début à la mesure suivante, en lecture | `LOOP` | faible |
| ERASE bref | vide la boucle et l'historique des annulations | | |

- **Au bouclage, ce qui vient d'être joué se rejoue**, et tant que la
  boucle est en `REC`, les nouveaux gestes s'ajoutent.
- **La longueur ne se change que boucle vide** : ERASE d'abord.
- **Transport arrêté, REC est refusé.** Stop de la DT2 : la boucle se
  tait. Start : elle repart de son début.
- `ARM` et `LOOP` clignotent au temps ; `REC` et `OFF` restent fixes.
- L'écran droit montre la mesure de la boucle : `L 5 / 8`.
- En `ARPG`, ERASE bref vide d'abord les notes de l'arpège s'il y en
  a (`ARP CLEAR`) ; la boucle n'est vidée qu'à l'ERASE suivant.
- En `ASEQ`, ERASE bref remet la séquence à plat et ne touche pas à la
  boucle.

## Ce qui est gardé, ce qui ne l'est pas

| Gardé | Pas gardé |
|---|---|
| frappes et relâchés de pads, avec leur pression | mutes |
| encodeurs : réglages de la track, pitch bend | SELECT + pad |
| réglages de l'arpège (PATTERN tenu) | changements de page d'encodeurs |
| division | tout ce qui est fait en `ASEQ` |
| maintien de l'arpège | |
| rappel d'un preset d'arpège | |

**Le Pi garde les gestes, pas leur résultat.** Une frappe enregistrée
en `ARPG` redevient à chaque tour une note tenue confiée à l'arpège :
si le motif a changé entre-temps, la boucle joue le nouveau motif. Un
pad répété au note repeat est rejoué de la même façon, par le repeat.

**La note et la track d'une frappe sont gardées telles quelles.** Une
ligne enregistrée sur la track 10 continue de jouer la track 10 quand
on en sélectionne une autre : on peut donc régler ou jouer une autre
track par-dessus. En contrepartie, la boucle ne suit ni un changement
de gamme ni un changement de banque : ses notes restent celles du
moment de l'enregistrement.

## Jouer par-dessus

- **La main l'emporte.** Un encodeur tourné pendant que la boucle le
  rejoue fait taire la boucle sur ce paramètre jusqu'à la fin du tour.
  En lecture seule, c'est une correction passagère : au tour suivant,
  le mouvement enregistré revient. En overdub, le nouveau geste
  remplace les anciens sur la portion parcourue.
- **Les pads s'ajoutent toujours** : une frappe en overdub ne retire
  rien.
- **Chaque tour repart des mêmes réglages d'arpège** : ceux
  photographiés juste avant le premier geste enregistré qui les
  change. Sans cela, un changement de motif à la mesure 5 resterait en
  place au tour suivant, et la boucle ne sonnerait qu'une fois comme
  enregistrée.
- **Un pad tenu à cheval sur la fin de la boucle** est relâché au
  bouclage.

## Annuler

SHIFT + pad 1 retire le dernier geste enregistré, puis celui d'avant, et
ainsi de suite ; SHIFT + pad 2 les remet dans l'ordre.

- **Un geste d'encodeur** va du premier cran au moment où l'encodeur
  s'arrête 300 ms : tout le mouvement de filtre s'annule d'un appui,
  pas cran par cran.
- **Une frappe** s'annule avec son relâché et sa pression. Des pads
  frappés sur le même pas de quantize, un accord, forment un seul
  geste et s'annulent ensemble.
- Une note tenue par un geste annulé est coupée aussitôt.
- L'écran dit ce qui a été retiré : `UNDO CUT T10` pour un encodeur,
  `UNDO pad T10` pour une frappe.

Piège : annuler un mouvement d'encodeur ne ramène pas le paramètre à sa
valeur d'avant. La DT2 reste sur la dernière valeur reçue ; le remettre
en place se fait à la main.

## Ce que reçoit la DT2

Les mêmes messages qu'à la main : notes, réglages, pitch bend. Les
encodeurs rejoués sont allégés : au plus un message par paramètre et
par top d'horloge, soit 24 par noire. À 160 BPM, un top dure
60 / 160 / 24 = 15,6 ms : un mouvement de filtre reste lisse à
l'oreille et la liaison n'est pas noyée.

La DT2 en LIVE REC enregistre ce que la boucle joue comme ce que jouent
les mains. Un tour suffit : laisser passer la boucle une fois, sortir
du LIVE REC, vider la boucle.

## Recettes

| But | Gestes |
|---|---|
| basse arpégée et filtre qui s'ouvre | `ARPG`, REC, pads tenus, `CUT` sur les deux dernières mesures, REC |
| percussions en couches | boucle de 2 mesures, REC, une track par tour (SELECT + pad entre deux), annuler la couche de trop |
| break | SHIFT + REC sur le dernier temps, SHIFT + REC pour la relance |
| essayer un mouvement sans le garder | boucle en `LOOP`, tourner l'encodeur : au tour suivant, l'ancien revient |
| graver dans le pattern | boucle en `LOOP`, GRID sur `off`, LIVE REC sur la DT2 pendant un tour |

Quoi vérifier : REC transport lancé affiche `ARM` puis `REC` à la barre
de mesure ; quatre frappes sur une boucle de 1 mesure se rejouent au
même endroit au tour suivant ; SHIFT + pad 1 retire la dernière, SHIFT
+ pad 2 la remet ; un encodeur enregistré bouge seul à l'écran au tour
suivant ; SHIFT + REC fait taire la boucle sans la perdre ; ERASE la
vide.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `play.loop_bars` | longueur de la boucle au lancement, en mesures | 1, 2, 4, 8 | 8 |
| `play.loop_gap_ms` | immobilité d'un encodeur qui clôt son geste (unité d'annulation) | millisecondes | 300 |
