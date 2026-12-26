# Banques et phrases

Un set de musique de danse se construit par blocs de mesures : 8, 16,
32, 64. Une entrée, un break, un changement de pattern tombent bien
quand ils arrivent sur le premier temps d'un de ces blocs, et mal quand
ils arrivent une mesure trop tôt. La DT2 n'aide pas à compter : elle
montre le pas en cours dans le pattern, pas la mesure dans la phrase. La
MK2 tient ce compte. Elle sait aussi, par le projet du set, à quel
morceau appartient chaque banque de patterns : sa tonalité, son tempo
prévu, sa longueur de phrase. Ces deux choses vont ensemble : changer de
banque, c'est changer de morceau, donc de tonalité et de compte.

Exemple : banque D, phrase de 32 mesures. À la mesure 27, l'écran droit
affiche `27 / 32` et `-6 to 32`. À la mesure 29 la barre passe en
inverse ; à la mesure 31, `-2` s'affiche en très gros, puis `-1`. On
change de pattern sur la DT2 pendant la mesure 32 : au premier temps
suivant, la MK2 affiche le nouveau pattern et repart à `1 / 32`.

## La banque courante

Les 8 banques de la DT2 (A à H) contiennent chacune 16 patterns. Dans un
projet mr-brain, une banque est un morceau du set, avec sa fiche :

| Dans la fiche | Ce que la MK2 en fait |
|---|---|
| clé et titre (`D-TRIBE`, `Tribe`) | affichés en haut à gauche, et en grand au changement de banque |
| tonique et mode | disposition et couleurs du clavier, accords de l'arpège |
| longueur de phrase | compteur |
| tempo | affiché dans l'annonce ; la MK2 ne règle pas le tempo de la DT2 |
| description | affichée dans l'annonce |

**La banque suit la DT2.** Quand la DT2 passe à un pattern d'une autre
banque, la MK2 change de banque courante et l'annonce 2 s sur l'écran
droit : clé et titre en gras, description sur deux lignes.

![Annonce d'une banque](img/16-annonce-banque.png)

**GROUP A à H choisit la banque à la main**, sans rien envoyer à la
DT2. C'est utile pour préparer le clavier dans la tonalité du morceau
suivant pendant que le précédent tourne encore.

| Situation | Banque courante |
|---|---|
| la DT2 change de pattern dans la même banque | inchangée, y compris un choix fait par GROUP |
| la DT2 passe à une autre banque | celle de la DT2 |
| la DT2 passe à la banque déjà choisie par GROUP | inchangée |
| GROUP d'une banque absente du projet | refusé |
| pattern d'une banque absente du projet | pas de tonalité ; phrase de la config |

Les patterns se changent sur la DT2. La MK2 n'en change pas.

Quand la DT2 annonce le pattern suivant, il s'affiche sous le compteur :
`> D04`.

## Le compteur

- **Mesure 1 au Start** de la DT2. À l'arrêt, le compteur est figé et la
  phrase affiche `PHR --`.
- **Un changement de pattern remet à 1**, à la barre de mesure
  suivante : la DT2 annonce le changement une dizaine de tops avant le
  premier temps du nouveau pattern, et la MK2 bascule sur ce premier
  temps.
- **Longueur de phrase** : 32 ou 64 mesures. Celle de la banque, sinon
  celle de la config ; le menu PHRASE la change à la main.
- **Caps** : les mesures 16, 32 et 64. L'écran donne les mesures qui
  restent avant le prochain, celle en cours comprise : à la mesure 27,
  32 − 27 + 1 = 6, donc `-6 to 32`.
- **Minutes jouées** : `42'` à droite, depuis le premier Start après le
  chargement du projet.

![Dernières mesures avant le cap](img/16-compte-a-rebours.png)

Les alertes montent en force à l'approche d'un cap :

| Quand | Où | Quoi |
|---|---|---|
| 4 dernières mesures de la phrase | barre de la phrase | vidéo inverse |
| dernière mesure avant un cap | LED GROUP du bloc en cours | orange au lieu de vert |
| 2 dernières mesures avant un cap | écran droit | `-2`, puis `-1`, en très gros |

## Les LED GROUP

Transport lancé, les 8 boutons GROUP comptent 8 × 8 = 64 mesures : un
bouton de plus toutes les 8 mesures.

| Bloc | LED |
|---|---|
| passé | vert fixe |
| en cours | clignote au temps |
| dernière mesure avant un cap | clignote en orange |
| à venir | éteinte |

Transport arrêté, une seule LED est allumée, en blanc : la banque
courante.

## Recaler

Le compteur se décale quand on relance un pattern au milieu d'une
phrase, ou quand un pattern n'a pas une longueur en puissance de 2. Deux
gestes le remettent en place, tous deux **appliqués à la barre
suivante** :

| Geste | Effet |
|---|---|
| SHIFT + PLAY | la mesure suivante devient la mesure 1 |
| SHIFT + GROUP n | la mesure suivante devient le début du bloc n : mesure (n − 1) × 8 + 1 |

Exemple : SHIFT + GROUP C pendant la mesure 14 : la mesure suivante
prend le numéro (3 − 1) × 8 + 1 = 17.

- Ces gestes ne touchent que la MK2 : la DT2 ne reçoit rien.
- SHIFT + GROUP n au-delà de la longueur de phrase est ignoré.

Piège : le recalage vaut pour la barre **suivante**. Appuyé juste après
le premier temps, il s'applique une mesure entière plus tard. Appuyer
pendant la mesure qui précède celle qu'on veut numéroter.

## Ce que le compteur ne sait pas

- **La longueur des patterns.** Le pointillé toutes les 4 mesures sur
  la barre suppose des patterns de 64 pas. Un pattern de 48 pas fait
  dériver le compte ; SHIFT + PLAY corrige.
- **Les changements de tempo prévus** dans un morceau (paliers) : ils
  ne sont pas rappelés à l'écran.
- **Un Program Change reçu à l'arrêt** est ignoré : le Start remet de
  toute façon à 1.

Quoi vérifier : sur 64 mesures avec deux changements de pattern, la
mesure 1 tombe à chaque fois sur le premier temps du nouveau pattern ;
la LED GROUP passe à l'orange pendant les mesures 16 et 32 ; changer de
banque sur la DT2 change le nom, la tonalité et les couleurs du clavier.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `play.phrase` | longueur de phrase sans banque du projet | 32, 64 | 32 |
| `midi.program_channel` | canal des changements de pattern, le même que sur la DT2 | 1 à 16 | 10 |
| `leds.phrase` | couleur des LED GROUP du compteur | rouge, vert, bleu | 0, 255, 0 |
| `leds.phrase_warn` | couleur du bloc en cours avant un cap | rouge, vert, bleu | 255, 110, 0 |
| `leds.bank` | couleur de la banque courante, transport arrêté | rouge, vert, bleu | 255, 255, 255 |
