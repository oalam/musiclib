# Mutes

Faire entrer et sortir les tracks est le geste de base d'un set : c'est
lui qui construit et défait le morceau. Sur la DT2, il demande de passer
en mode mute et occupe les touches. Sur la MK2, MUTE tenu fait des 16
pads les 16 tracks : un doigt tient MUTE, l'autre main coupe et rouvre,
puis les pads redeviennent des instruments dès que MUTE est relâché.
L'état des 16 tracks reste affiché en permanence sur l'écran gauche.

Exemple : le pattern tourne. MUTE tenu, les pads s'allument dans la
couleur de leur track. Pads 5, 6, 7 et 8 frappés : les quatre tracks se
taisent, leurs pads s'éteignent, leurs cases se vident à l'écran. MUTE
relâché : on rejoue le kit. Huit mesures plus tard, MUTE + pad 5 : le
charley revient.

![MUTE tenu : la seconde rangée est coupée](img/14-mute.png)

## Le geste

| Geste | Effet |
|---|---|
| MUTE + pad n | coupe ou rouvre la track n |
| MUTE tenu | les pads montrent l'état des tracks ; l'étiquette affiche `MUTE` |
| MUTE + pad 16 | refusé : la track 16 n'a pas de canal à elle |
| MUTE + `SYN 1`, `SYN 2` | coupe une partie du synthé (« Le synthé ») |

Sous MUTE, **pad n = track n**, pas la disposition du kit : le pad 5
coupe la track 5, même si en kit il joue la track 8.

Un pad relâché depuis moins de 150 ms ne rebascule pas : un doigt qui
rebondit ne fait pas un mute suivi d'un démute.

## Ce qu'on voit

| Track | Pad, MUTE tenu | Case à l'écran |
|---|---|---|
| ouverte | sa couleur | pleine |
| mutée | éteint | vide |
| état inconnu | blanc faible | tramée |

## C'est le mute de pattern

La DT2 a deux mutes : le mute global, qui vaut pour tout le projet, et
le mute de pattern, enregistré avec chaque pattern. La MK2 joue le
**mute de pattern**. Un mute posé depuis la MK2 fait donc partie du
pattern en cours : il sera sauvé avec lui si on sauve le projet sur la
DT2, et ne suit pas dans le pattern suivant.

Les mutes joués sur la DT2 elle-même s'affichent aussi sur la MK2.

## L'état inconnu

Quand la DT2 charge un pattern, elle applique les mutes enregistrés
avec lui, mais **ne les annonce pas**. La MK2 ne peut pas les deviner.
Elle fait au mieux :

- pour un pattern déjà joué depuis le lancement, elle réaffiche les
  mutes qu'elle y a vus la dernière fois ;
- pour un pattern jamais joué, ou une track jamais touchée dans ce
  pattern, l'état est **inconnu** : case tramée, pad en blanc faible ;
- une track inconnue est traitée comme ouverte : le premier MUTE + pad
  la coupe.

Piège : sur une track inconnue qui était en fait déjà coupée dans le
pattern, le premier MUTE + pad envoie « coupe » : rien ne change à
l'oreille, et il faut un second appui pour l'ouvrir. Quand une track ne
répond pas au premier appui, c'est ça.

Astuce : pour connaître l'état réel, le plus simple est de composer les
patterns avec toutes les tracks ouvertes et de faire les entrées à la
main ; ou de jouer une fois chaque mute au début du set.

## Mutes et boucle de gestes

Les mutes ne sont pas enregistrés par la boucle de gestes : ce sont des
gestes de structure, on les fait à la main.

Quoi vérifier : MUTE + pad 3 fait taire la snare sur le temps suivant et
allume le mute de la track 3 sur la DT2 ; un mute joué sur la DT2 vide
la case sur la MK2 ; revenir sur un pattern déjà joué réaffiche ses
mutes.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `encoders.mute_cc` | message de mute envoyé : 110 = mute de pattern, 94 = mute global | 94, 110 | 110 |
| `play.tap_debounce_ms` | délai sous lequel un pad relâché ne rebascule pas (MUTE, SELECT, SOLO) | millisecondes | 150 |
