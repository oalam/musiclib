# Implémentation : cadences et suréchantillonnage

Le son numérique est une suite de points, 48 000 par seconde ici : la
cadence. Elle fixe un plafond, la moitié de la cadence, au-dessus
duquel rien ne peut exister ; ce qui le dépasse se replie en notes
fausses. Calculer à une cadence double ou quadruple puis revenir à
48 000, le suréchantillonnage, repousse ce plafond pendant le calcul.
C'est le remède général au repliement, et il a un prix et des effets
de bord.

Ce qui tourne à quelle cadence, ce que x2 et x4 corrigent, ce qu'ils
changent sans le vouloir. L'usage est dans « Vue d'ensemble » et
« Mesurer la charge ».

## Où dans le code

| Fichier | Rôle |
|---|---|
| `engine/Config.h` | 48 kHz, blocs de 64, suréchantillonnage 4 au plus |
| `engine/Decimator.h`, `.cpp` | le filtre de retour à 48 kHz, et son inverse pour le pont de cadence |
| `engine/Synth.cpp` | l'enchaînement d'un bloc |

## Qui tourne à quelle cadence

En x2, un bloc reste de 1,33 ms mais compte 128 échantillons à 96 kHz.

| Étage | Cadence | Remarque |
|---|---|---|
| opérateurs, matrice, mutants par échantillon | moteur (48, 96 ou 192 kHz) | |
| enveloppes d'opérateur et d'ampli | moteur | durées en secondes, inchangées |
| modulation (routes, LFO, enveloppes libres) | une fois par bloc, 750 Hz | LFO rapide : à l'échantillon |
| source Plaits | 48 kHz, puis droite entre deux échantillons | « Implémentation : source Plaits » |
| filtres | moteur | coefficients recalculés pour la cadence |
| résonateur `MODAL` | moteur | durée liée à la cadence, à confirmer |
| résonateur `STRING`, `SYMPA`, `SYMPA Q`, `FM`, `STRING REV` | 48 kHz, derrière le pont | |
| somme des voix, retour à 48 kHz, x 0,25 | sortie | |

## Le retour à 48 kHz

Un passe-bas à réponse finie, puis un échantillon gardé sur 2 ou 4.

| | x2 | x4 |
|---|---|---|
| Coefficients | 32 x 2 - 1 = 63 | 32 x 4 - 1 = 127 |
| Fenêtre | Blackman | Blackman |
| Coupure (-6 dB) | 0,45 x 48 000 = 21,6 kHz | 21,6 kHz |
| Retard | 31 échantillons de 96 kHz = 0,32 ms | 63 de 192 kHz = 0,33 ms |

Ordre de grandeur de la pente (valeurs d'école pour cette fenêtre, non
mesurées ici) : la bande de transition fait environ 5,5 / 63 de la
cadence, soit 8,4 kHz en x2, centrée sur 21,6 kHz. Le filtre commence
donc à baisser vers 17,4 kHz et n'atteint son plein rejet (de l'ordre
de -74 dB) que vers 25,8 kHz. Ce qui se trouve entre 24 et 25,8 kHz se
replie entre 22,2 et 24 kHz, déjà affaibli : sans conséquence à
l'oreille. Le léger recul au-dessus de 17 kHz est la seule trace
audible possible, et seulement pour une oreille jeune.

En x1, rien de tout cela : aucun filtre, aucun retard.

## Ce que le suréchantillonnage corrige

Tout ce qui crée de l'aigu après la lecture de la table, et que la
copie par octave ne peut pas prévoir :

| Source de repliement | Pourquoi |
|---|---|
| cases de phase et réinjection | bandes latérales sans limite haute |
| cases de sync | saut de phase non adouci |
| cases d'anneau | sommes de fréquences |
| `FOLD`, `DRIVE`, `PD`, `RESO` | non-linéarités et cassures par échantillon |
| `drive` des filtres, filtres qui saturent | écrêteurs |
| LFO rapide à arêtes (`square`, `saw`, `random`) | sauts de niveau ou de hauteur |

En x2, un partiel doit dépasser 48 kHz pour se replier, et il retombe
d'abord entre 24 et 48 kHz, zone que le retour à 48 kHz retire. Pour
revenir dans l'audible (sous 20 kHz), il doit dépasser
96 000 - 20 000 = 76 kHz. En x4 : 192 000 - 20 000 = 172 kHz.

## Ce qu'il ne corrige pas, ou change

- **La table seule est déjà propre en x1.** Un patch `PARA` de tables
  sans mutant ni drive ne gagne en x2 que le remplissage de
  l'octave 12 à 24 kHz (« Implémentation : tables d'onde »).
- **Le cycle calculé** a toujours 4 points par période de son dernier
  harmonique, donc une image à -21 dB sous celui-ci. Depuis la slice
  27.D il garde en x2 et x4 la bande du x1 (harmoniques sous 24 kHz),
  ce qui déplace cette image. Sur un la 4 : 32 harmoniques dans 128
  points, image à (128 - 32) x 440 = 42 240 Hz. En x1 elle se replie à
  48 000 - 42 240 = 5 760 Hz ; en x2 et x4 elle reste sous la moitié
  de la cadence, au-dessus de 24 kHz, et la décimation la retire. Par
  le calcul, pas mesuré. Avant la 27.D le cycle du x2 avait 64
  harmoniques dans 256 points : image à (256 - 64) x 440 = 84 480 Hz,
  repliée à 96 000 - 84 480 = 11 520 Hz.
- **Contrepartie de la 27.D** : en x2 et x4, un opérateur qui passe par
  le cycle calculé (morphing spectral, `STRETCH`, `SMEAR`, `FORMANT`)
  n'envoie plus d'harmoniques de 24 à 96 kHz dans la matrice, le sync,
  `FOLD`, `RESO` et le drive des filtres. La lecture sans cycle
  calculé garde sa bande entière.
- **Le retard d'un échantillon de la matrice** est deux fois plus court
  en x2 : un son FM très aigu ou à réinjection forte n'est pas
  identique.
- **La moyenne de la réinjection** coupe moitié moins dans l'audible
  en x2.
- **La source Plaits** perd 1 à 3 dB d'aigu en x2 et x4.
- **Le `MODAL`** résonne sans doute moins longtemps en x2 (à
  confirmer).
- **Le pont de cadence** retarde le son résonné de 0,65 ms.
- **La modulation** n'est pas plus fine : toujours 750 valeurs par
  seconde.

## Niveau de sortie

Les voix sont additionnées puis multipliées par 0,25 (-12 dB) : 4 voix
à pleine crête en phase atteignent 1. Au-delà (16 voix fortes, un
résonateur tenu, une résonance de filtre), c'est le limiteur de sortie
qui retient le son, après les effets et le bus (« Implémentation :
effets »).

## Pour le sound design

- **Choisir la cadence avant de régler** : réinjection, source et
  `MODAL` changent un peu de couleur d'une cadence à l'autre. Régler
  dans la cadence du live.
- **x1 suffit** pour : tables seules, FM douce (profondeur sous 0,3
  dans le médium), filtres sans drive, cordes de Rings.
- **x2 se justifie** pour : sync, `FOLD`, `DRIVE` négatif, FM dure ou
  aiguë, LFO audio à arêtes, drive de filtre poussé.
- **x4** : sync ou repli sur des notes aiguës, quand x2 laisse encore
  un grésillement.
- **Reconnaître le repliement à l'oreille** : des partiels qui
  descendent quand la note monte, ou un grésillement fixe qui ne suit
  pas le clavier.

## Limites et pistes

- Un seul facteur pour tout le moteur : pas de suréchantillonnage
  réservé aux étages qui en ont besoin.
- Filtre de retour à pente douce : 127 coefficients en x2 la
  resserreraient, pour le double de calcul sur cet étage.
- Passage à 96 kHz en sortie : orientation notée dans SPEC.md, non
  cadrée.
