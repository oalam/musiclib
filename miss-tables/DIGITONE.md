---
tags: [projet, reference, synthese, elektron, miss-tables]
statut: note de lecture
cree: 2026-12-25
---

# Veille — les quatre machines de synthèse du Digitone II, écrans et gestes

Note de lecture pour `miss-tables` : ce que font les quatre machines SYN
du Digitone II (`FM TONE`, `FM DRUM`, `WAVETONE`, `SWARMER`), comment
leurs écrans sont rangés, quels pictogrammes ils emploient, et ce que
`miss-tables` peut en reprendre. Ce fichier ne cadre rien : les pistes de
la fin sont des propositions à arbitrer, aucune n'est dans SPEC.md.

Légende de provenance :

- **[M]** : écrit dans le manuel d'Elektron.
- **[E]** : lu par moi sur les captures d'écran du manuel (128 x 64,
  un bit par pixel). Le manuel ne commente pas ses pictogrammes : leur
  sens est mon interprétation.
- **[V]** : dit ou montré dans une vidéo d'Elektron, de loopop ou de
  Cuckoo (section « Relevé des vidéos », l'auteur est cité).
- **[P]** : proposition de ma part pour `miss-tables`.

## Sources lues

| Document | Lu | Adresse |
|---|---|---|
| Manuel Digitone II, OS 1.12, daté du 8 octobre 2026, 122 pages | annexes A (machines), B (synthèse FM), D (destinations de modulation) en entier, avec leurs 12 captures d'écran ; chapitres 5.3, 6.1, 6.2, 11.1, 11.4 ; le reste non lu | https://www.elektron.se/media/2026/10/Digitone-2-User-Manual_ENG_OS1.12_261008.pdf |
| Tests de presse (Sound On Sound, Perfect Circuit, MusicRadar, Bonedo) | résumés de recherche seulement, pages non ouvertes | voir « Sources » |
| Vidéo d'Elektron « Exploring FM Drum - Digitone II », 7 min 43 | transcription automatique en entier ; écran relevé image par image sur les pages 1 et 4 | https://www.youtube.com/watch?v=Tpt5ucR32-w |
| Vidéo d'Elektron « Exploring Swarmer - Digitone II », 3 min 12 | transcription en entier ; écran relevé image par image sur toute la vidéo | https://www.youtube.com/watch?v=HwSKTWmw32o |
| loopop, « Review: DIGITONE II vs OG Digitone », 57 min | transcription de 1:08 à 16:35 (les quatre machines) ; écran relevé image par image de 9:20 à 12:40 (`FM DRUM`) | https://www.youtube.com/watch?v=ZahfQFia6Ig |
| True Cuckoo, « Digitone 2 Mega Tutorial - for beginners », 78 min | transcription de 11:32 à 21:16 (kick et caisse claire au `FM DRUM`), sans les images | https://www.youtube.com/watch?v=zTk0aI2eEZM |
| EZBOT, « The Infinite Drums Generator For The Digitone II », 7 min | transcription survolée (tirage au hasard page par page sur toutes les tracks) : rien sur les algorithmes | https://www.youtube.com/watch?v=yPeRAul9gTA |
| J5 Music, « Digitone II FM vs Wavetone vs Swarmer Breakdown », 30 min | transcription des passages `FM TONE` et `FM DRUM` ; écran relevé de 11:48 à 12:20 (page 1 du `FM DRUM`) | https://www.youtube.com/watch?v=yvrCqd5LOO4 |
| Jesse Thamer, « Exploring Digitone 2 Machines: Swarmer », 14 min | transcription seule (les images n'ont pas pu être téléchargées) | https://www.youtube.com/watch?v=kQiFFOdlPCg |
| SKLTN JCKT, deux vidéos (`FM DRUM`, `SWARMER`) | transcriptions survolées : démonstrations sans explication, rien de neuf | YouTube |
| Notice du Syntakt, machine `SY SWARM`, sur knobwerk.com ; annonce d'Elektron sur Elektronauts | lues par un sous-agent, entrées `SY SWARM` citées mot pour mot | https://www.knobwerk.com/en/syntakt/parameters ; https://www.elektronauts.com/t/new-machines-for-your-machine/183726 |
| Vidéos d'Elektron sur `FM TONE` et `WAVETONE`, autres vidéos de tiers | non | YouTube |
| Fil « Digitone II Tips & Tricks » d'Elektronauts | non | elektronauts.com |

Le manuel n'est pas copié dans le dépôt, ses captures non plus (droit
d'auteur) : les écrans sont décrits en mots et en tableaux. L'ancienne
adresse du manuel OS 1.00A refuse les téléchargements automatisés ;
l'adresse ci-dessus répond.

Non documenté dans le manuel : la liste des formes d'onde du `SWARMER`,
celle des transitoires du `FM DRUM`, le nombre de formes de la table
`HARM` du `WAVETONE`, le dessin des algorithmes du `FM DRUM`, la plage
de la plupart des paramètres. Les deux vidéos d'Elektron en donnent une
partie : voir « Relevé des vidéos » plus bas, et ce qui reste inconnu.

## Les machines en une phrase

Une machine SYN n'est que le générateur de timbre d'une track. Tout le
reste est commun aux quatre : saturation, filtre base / largeur, machine
de filtre, ampli, effets, 3 LFO [M].

```
machine SYN -> overdrive -> filtre base-width -> machine FLTR -> ampli
(1 à 4 pages)                                    (6 au choix)
```

Chaque machine tient en 4 pages de 8 encodeurs au plus : 4 x 8 = 32
réglages pour `FM TONE` et `FM DRUM` (30 servis chacun : 8 + 8 + 7 + 7
et 8 + 8 + 6 + 8), 3 x 8 = 24
pour `WAVETONE` (23 servis : 8 + 7 + 8), 1 x 8 = 8 pour `SWARMER` [M].

| Machine | Principe | Pages |
|---|---|---|
| `FM TONE` | 4 opérateurs en 3 groupes (C, A, B = B1 + B2), 8 algorithmes, 2 sorties X et Y que `MIX` fond | 4 |
| `FM DRUM` | 3 opérateurs (C, A, B) + balayage de hauteur + repli d'onde pour le corps, plus une couche de bruit et une couche de transitoire | 4 |
| `WAVETONE` | 2 oscillateurs à table avec distorsion de phase, anneau ou hard sync entre eux, plus un bruit dessiné | 3 |
| `SWARMER` | 1 oscillateur principal + 6 oscillateurs désaccordés, animés par des LFO cachés | 1 |

## L'écran : ce qui ne bouge jamais

Relevé sur les 12 captures [E]. Les mesures en pixels sont prises sur
les images, à 1 ou 2 pixels près.

```
+-----+----------------------------------------------+
| A01 | FM Tone (1/4)                                | bandeau inversé
+-----+----------------------------------------------+
| SYN |  [A]      [B]      [C]      [D]            . |
|  1  |  nom      nom      nom      nom            # | # = page courante
|-----|                                            . |
| LEV |  [E]      [F]      [G]      [H]            . |
| ||  |  nom      nom      nom      nom              |
+-----+----------------------------------------------+
```

- **Bandeau** : emplacement du preset (`A01`) dans un cartouche, puis
  nom de la machine et page courante sur le total, `(2/4)`. Le
  `SWARMER`, qui n'a qu'une page, n'affiche pas de compteur.
- **Colonne de gauche**, large d'environ 15 pixels, identique sur toutes
  les pages : un cartouche avec le nom du groupe de pages (`SYN`) et un
  chiffre (la track, à ce que je comprends), et dessous le niveau de la
  track en fader vertical, `LEV`. Ce niveau a son propre bouton
  (LEVEL/DATA) : il ne prend aucune des 8 cases.
- **Bord droit** : une colonne de points, un par page, le point de la
  page courante en carré plein.
- **Grille 4 x 2** : une case par encodeur, à la place de l'encodeur sur
  la façade [M]. Une case fait environ 26 pixels de large : un
  pictogramme d'environ 20 x 16, et dessous le nom en capitales de
  5 pixels de haut, 4 lettres le plus souvent (`STIM`, `SDEP`, `NHLD`).
- **Pas de valeur chiffrée** par défaut, sauf quand le chiffre est le
  dessin (ratios, décalages). Tenir la touche du groupe (`SYN`) affiche
  les 8 valeurs à la place des dessins [M].
- **Case sans paramètre** : un cadre en pointillé, sans nom (5 cases sur
  les 12 écrans).

Comparaison de place : une case de `miss-tables` fait 64 pixels pour une
vignette de 58 x 28, soit 64 / 26 = 2,5 fois la largeur d'une case du
Digitone. Tout ce que le Digitone dessine tient donc dans une vignette
de `miss-tables`, avec la valeur en clair en plus.

## Vocabulaire des pictogrammes

Le même dessin veut dire la même chose dans les quatre machines [E].

| Dessin | Sens | Où |
|---|---|---|
| Fader vertical dans un cadre, rempli jusqu'à la valeur | un niveau | `LEV`, `LEV1`, `LEV2`, `TLEV` |
| Le même fader rempli de points | niveau d'un bruit | `NLEV` |
| Forme d'onde sur un cycle, réellement celle qui est choisie | choix d'une onde | `WAV1`, `WAV2`, `SWRM`, `MAIN`, `OP.C`, `OP.AB`, `HARM` |
| Cadre avec une règle graduée et un repère au centre | un accord bipolaire, 0 au milieu | `TUNE`, `TUN1`, `TUN2` |
| Valeur chiffrée dans un cadre ouvert, la lettre de l'opérateur posée sur le bord du haut | un ratio ou un décalage, et à qui il appartient | `RATIO`, `RATIO OFFSET` |
| Cadre plein avec lettre et valeur dedans | un suivi de clavier par opérateur | `KEY TRACK` |
| Gros chiffre | un numéro dans une liste courte | `ALGO` du `FM TONE` |
| Mini-schéma de boîtes reliées | l'algorithme lui-même | `ALGO` du `FM DRUM`, colonne fixe du `FM TONE` |
| Tracé d'enveloppe à poignées carrées, pointillés verticaux aux cassures, étalé sur 2 ou 3 cases | les temps d'une enveloppe | `ATK DEC END`, `DEC END`, `ATK HOLD DEC` |
| Trapèze dans un cadre, étalé sur 2 cases | une bande passante : pied et largeur | `BASE WDTH` |
| Cadran d'horloge avec une aiguille | un retard, ou un sélecteur à crans | `ADEL`, `BDEL`, `TRAN` |
| Pilule avec un point à gauche (éteint) ou deux points (allumé) | un interrupteur | `ATRG`, `ARST`, `NRST`, `NRM` |
| Pilule surmontée d'un mot | un choix court | `PHRT` (`ALL`), `RSET` (`ON`) |
| Mot seul, sur deux lignes | un choix dont le nom parle | `TYPE` (`GRAIN NOISE`), `TBL1` (`PRIM`, `HARM`, avec un curseur à deux crans dessous) |
| Losanges emboîtés | réinjection | `FDBK` |
| Lignes horizontales qui s'écartent | désaccord | `DTUN` |
| Deux lignes parallèles dont l'une porte un cran décalé | décalage en hertz | `OFS1`, `OFS2` |
| Carré dont un pointillé déplace le milieu | distorsion de phase | `PD1`, `PD2` |
| Barre « H » entre deux pointillés | un temps de maintien | `HOLD`, `NHLD` |
| Pente de chute, signe infini quand la valeur est au bout | une chute, infinie à fond | `DEC`, `NDEC` |
| Nuage de points en boule | densité du grain | `GRAN` |
| Sept barres verticales, celle du centre plus haute, étalées sur 2 cases | l'essaim : écart = désaccord, hauteur = mélange | `DET MIX` |
| Liste `0 / -1 / -2` avec une flèche | une octave parmi trois | `M.OCT` |
| `X` et `Y` reliés par un curseur | fondu entre les deux sorties | `MIX` |

Trois règles s'en dégagent [E] :

1. **Un niveau est toujours un fader, toujours à droite** de la rangée
   de l'objet qu'il règle (case D ou H).
2. **Une rangée = un objet.** `WAVETONE` page 1 : oscillateur 1 en haut,
   oscillateur 2 en bas, mêmes quatre réglages dans le même ordre.
   `FM TONE` pages 2 et 3 : groupe A en haut, groupe B en bas. `FM DRUM`
   page 2 : opérateur A en haut, B en bas. Quand un réglage commun aux
   deux rangées existe (`MOD`, `RSET`, `DRIF`), il prend les cases de
   droite.
3. **Un titre de groupe** écrit entre deux traits sous plusieurs cases
   (`—— RATIO ——`, `—— KEY TRACK ——`) remplace le nom de chaque case
   quand la lettre de l'opérateur suffit.

## `FM TONE`

Quatre opérateurs rangés en trois groupes pour réduire le nombre de
réglages : C (toujours porteur), A, et B qui commande deux opérateurs
(B1, B2) par un seul encodeur à chaque fois [M].

| Page | A | B | C | D | E | F | G | H |
|---|---|---|---|---|---|---|---|---|
| 1 | `ALGO` | `RATIO C` | `RATIO A` | `RATIO B` | `HARM` | `DTUN` | `FDBK` | `MIX` |
| 2 | `ATK` (A) | `DEC` (A) | `END` (A) | `LEV` (A) | `ATK` (B) | `DEC` (B) | `END` (B) | `LEV` (B) |
| 3 | `ADEL` | `ATRG` | `ARST` | `PHRT` | `BDEL` | `BTRG` | `BRST` | (vide) |
| 4 | décalage de ratio C | A | B1 | B2 | (vide) | suivi de clavier A | B1 | B2 |

Ce que les réglages font [M] :

- **`ALGO`** : 8 algorithmes. Chacun a deux sorties, X et Y, prises sur
  deux opérateurs différents ; `MIX` (-64 à 63) fond de l'une à l'autre,
  donc entre deux timbres.
- **`RATIO B`** : un encodeur pour deux ratios. B2 monte de 0,25 à 16,
  repart de 0,25, et B1 avance alors d'un cran, « comme les aiguilles
  d'une montre ». C est limité à des entiers ou presque ; A a plus de
  valeurs inharmoniques.
- **`HARM`** (-26 à 26), bipolaire à deux cibles : négatif, il change la
  forme de C ; positif, celle de A et B1. Les formes sont des séries
  additives (scie, scie réduite, carré, carré réduit, cloche) entre
  lesquelles la valeur interpole, comme une table d'onde.
- **`DTUN`** à deux régimes : jusqu'à 64, un désaccord très léger de A
  et B2 ; au-delà, un désaccord franc.
- **`FDBK`** : réinjection de l'opérateur qui porte la boucle dans
  l'algorithme.
- **Enveloppes d'opérateur** (une pour A, une pour B) : attaque, chute,
  puis un **niveau de fin** réglable (`END`) au lieu d'un retour à zéro.
  `ATRG` les rend déclenchées (attaque, chute, fin) ou tenues (attaque,
  tenue au niveau `LEV` tant que la note dure, chute, fin). `ADEL`
  retarde le départ. `ARST` : l'enveloppe repart de zéro ou de son
  niveau courant quand elle est redéclenchée.
- **`LEV`** est la dose de modulation, pas un volume. `LEV B` est un
  fondu : il monte B2 d'abord, puis B1 (cassures aux valeurs 43, 64
  et 85 du schéma du manuel).
- **`PHRT`** : quels opérateurs repartent de la phase zéro à la note
  (`OFF`, `ALL`, `C`, `A+B`, `A+B2`).
- **Suivi de clavier** par opérateur modulateur : plus la note est
  haute, moins il module.

À l'écran [E] :

- **Le schéma de l'algorithme reste affiché sur les 4 pages**, dans une
  colonne à lui entre la colonne de gauche et les 8 cases, qui passent
  alors à environ 20 pixels de large. Boîtes marquées C, A, B ; une
  double bordure en coin marque l'opérateur à réinjection ; deux
  descentes marquées X et Y.
- Le manuel précise le code des traits [M] : **trait plein** vers X ou
  Y, la sortie passe par l'enveloppe de l'opérateur ; **pointillé**,
  elle n'y passe pas.
- Page 2 : les deux enveloppes sont deux dessins larges de 3 cases
  (`A: ATK DEC END`), le fader `LEV` à droite. La poignée de `END`
  flotte à mi-hauteur, ce qui montre d'un coup d'œil qu'il reste de la
  modulation après la chute.
- Page 1 : `HARM` montre la forme d'onde et, en petit, les lettres du
  groupe touché (`AB` ou `C`) : un seul dessin dit le sens de la valeur
  bipolaire.

## `FM DRUM`

Trois couches mêlées avant le filtre [M] : un **corps** en FM à
3 opérateurs, replié par un wavefolder et tenu par sa propre enveloppe ;
un **bruit** ; un **transitoire** choisi dans une liste. Bruit et
transitoire passent ensemble par un filtre base / largeur, et le bruit a
son enveloppe. Le schéma du manuel cite des algorithmes 5 à 7 : il y en
a donc au moins 7.

| Page | A | B | C | D | E | F | G | H |
|---|---|---|---|---|---|---|---|---|
| 1 | `TUNE` | `STIM` | `SDEP` | `ALGO` | `OP.C` | `OP.AB` | `FDBK` | `FOLD` |
| 2 | `RATIO` (A) | `DEC` (A) | `END` (A) | `MOD` (A) | `RATIO` (B) | `DEC` (B) | `END` (B) | `MOD` (B) |
| 3 | `HOLD` | `DEC` | `PH.C` | `LEV` | (vide) | (vide) | `NRST` | `NRM` |
| 4 | `NHLD` | `NDEC` | `TRAN` | `TLEV` | `BASE` | `WDTH` | `GRAN` | `NLEV` |

- **Page 1, le timbre du corps** : hauteur, balayage de hauteur (temps
  `STIM`, profondeur `SDEP`), algorithme, forme d'onde de C et forme
  commune à A et B, réinjection, repli (le repli ne touche que le
  corps).
- **Page 2, la modulation** : par opérateur modulateur, ratio, chute,
  niveau de fin, dose. Pas d'attaque : c'est une percussion.
- **Page 3, l'enveloppe du corps** : maintien puis chute, la dernière
  valeur de `DEC` étant l'infini. `PH.C` : phase de départ de C en
  degrés, 0 à 90 (90 = départ au sommet de l'onde, donc un clic),
  91 = pas de remise à zéro. `NRST` relance le bruit sur la même graine
  à chaque note, « comme un sample ». `NRM` : C module le bruit en
  anneau.
- **Page 4, bruit et transitoire** : maintien et chute du bruit, choix
  et niveau du transitoire, filtre (pied `BASE`, largeur `WDTH`), grain
  du bruit de dense (blanc) à clairsemé.

À l'écran [E] : la page 1 met l'algorithme dans une case ordinaire (le
mini-schéma est le pictogramme de `ALGO`), sans colonne fixe. Les pages
suivent l'ordre « timbre, modulation, enveloppe, couches annexes » ; les
deux cases vides de la page 3 séparent les réglages du corps de ceux du
bruit.

## `WAVETONE`

Deux oscillateurs à table, distorsion de phase sur chacun, une
interaction au choix entre les deux, un bruit à part [M].

| Page | A | B | C | D | E | F | G | H |
|---|---|---|---|---|---|---|---|---|
| 1 | `TUN1` | `WAV1` | `PD1` | `LEV1` | `TUN2` | `WAV2` | `PD2` | `LEV2` |
| 2 | `OFS1` | `TBL1` | `MOD` | `RSET` | `OFS2` | `TBL2` | (vide) | `DRIF` |
| 3 | `ATK` | `HOLD` | `DEC` | `NLEV` | `BASE` | `WDTH` | `TYPE` | `CHAR` |

- **`WAV`** : position dans la table, en fondu entre les formes.
  **`TBL`** choisit la table : `PRIM` (sinus, triangle, scie, carré) ou
  `HARM` (une longue suite de combinaisons d'harmoniques).
- **`PD`** : la distorsion de phase fait parcourir les deux moitiés du
  cycle à des vitesses différentes ; sur un carré, c'est la largeur
  d'impulsion, et le manuel la présente ainsi : « la largeur d'impulsion,
  mais sur n'importe quelle onde ».
- **`OFS`** : décalage de fréquence **en hertz**, pas en centièmes. Le
  battement entre les deux oscillateurs garde la même vitesse sur tout
  le clavier, et le désaccord s'entend plus dans le grave.
- **`MOD`** : `OFF`, `RING MOD` (l'oscillateur 2 module le 1 ; on baisse
  `LEV2`, `TUN1` accorde, `TUN2` colore), `RING MOD FIXED`
  (l'oscillateur 2 ne suit plus la note), `HARD SYNC` (le 2 remet le 1 à
  zéro ; `TUN2` accorde, `TUN1` balaie le timbre « comme un filtre
  résonant »).
- **`RSET`** : phase à la note, `OFF`, `ON` ou `RAND` (départ au
  hasard).
- **`DRIF`** : dérive aléatoire de la hauteur des deux oscillateurs.
- **Bruit** (page 3) : enveloppe attaque, maintien, chute ; `HOLD` à sa
  dernière valeur, `NOTE`, suit la durée de la note. Filtre base /
  largeur. `TYPE` : `GRAIN`, `TUNED` (échantillonneur-bloqueur qui suit
  la note) ou `S&H` (à fréquence fixe) ; `CHAR` change de sens selon le
  type (densité, accord de base, fréquence fixe).

À l'écran [E] : la page 1 est le modèle de la règle « une rangée = un
objet ». `WAV1` et `WAV2` dessinent la forme lue, `PD` un carré dont le
milieu se déplace. Le pictogramme de `MOD` porte une petite lettre (`F`
pour la variante fixe) : une variante se dit par une lettre ajoutée au
dessin, pas par un autre dessin. Le pictogramme de `CHAR` change avec
`TYPE`.

## `SWARMER`

Une seule page [M].

| A | B | C | D | E | F | G | H |
|---|---|---|---|---|---|---|---|
| `TUNE` | `SWRM` | `DET` | `MIX` | `M.OCT` | `MAIN` | `ANIM` | `N.MOD` |

- `SWRM` : forme d'onde des 6 oscillateurs de l'essaim ; `MAIN` : celle
  de l'oscillateur principal.
- `DET` : désaccord de l'essaim autour du principal. `MIX` : niveau de
  l'essaim par rapport au principal.
- `M.OCT` : le principal descend d'une ou deux octaves, l'essaim reste
  en place : le principal sert de sub.
- `ANIM` : les oscillateurs de l'essaim sont modulés **par paires**, par
  des LFO cachés qui tournent à des vitesses différentes. `N.MOD` :
  modulation de l'essaim par du bruit.

À l'écran [E] : `DET` et `MIX` partagent un dessin large de 2 cases,
sept barres verticales. Le dessin est le modèle du son (7 oscillateurs),
pas deux barres de valeur.

## Gestes communs aux quatre machines

Tout est dans le manuel [M].

| Geste | Effet |
|---|---|
| `FUNC` + `SYN` | menu des machines : liste à droite, la machine en place marquée d'un point plein ; gauche / droite change de catégorie (`SYN`, `FLTR`), haut / bas choisit, `YES` pose la machine sur la track |
| Touche du groupe (`SYN`), appuis répétés | page suivante du groupe |
| Haut / bas | page précédente, suivante |
| Touche du groupe tenue | les 8 valeurs chiffrées à la place des dessins |
| Encodeur enfoncé et tourné | grands pas |
| Encodeur + `NO` | valeur par défaut du paramètre |
| Touche du groupe + `PLAY` | toute la page aux valeurs par défaut |
| Touche du groupe + `YES` | **tirage au hasard** des paramètres de la page, nouveau à chaque appui |
| Touche du groupe + `NO` | la page revient à son dernier état sauvé |
| `TRK` + touche de la track + `NO` | tout le preset revient à son état sauvé |
| `FUNC` en tournant | la valeur saute aux positions utiles (octaves pour une note, divisions du tempo pour un delay) |
| `TRK` tenu + encodeur | « control all » : même réglage sur toutes les tracks |
| Pas tenu + encodeur | verrou du paramètre sur ce pas |

Deux partis pris de fond [M] :

- **Une modulation vise une case, pas un paramètre.** Les destinations
  des LFO s'appellent « SYN, encodeur A, page 1 à 4 » jusqu'à « encodeur
  H » : 8 x 4 = 32 destinations, dont le sens dépend de la machine.
- **Le dernier cran d'une course est un mode.** `DEC` à fond = infini,
  `HOLD` à fond = `NOTE`, `PH.C` à 91 = pas de remise à zéro : pas de
  case dépensée pour un interrupteur.

## Relevé des vidéos (`FM DRUM`, `SWARMER`)

Ajout du 2026-12-25. **[V]** : dit dans la vidéo ou lu sur l'écran du
Digitone filmé ; les valeurs sont celles que le présentateur a
affichées, pas des plages garanties.

**Ce que l'écran fait quand on touche un encodeur** [V], et que les
captures du manuel ne montrent pas :

- le bandeau remplace le nom du preset par le nom complet du réglage et
  sa valeur : `Swarm Detune=61`, `Main Octave=-1`, `Drum Transient=124.00` ;
- sous le pictogramme, le nom court (`DET`) laisse place à la valeur
  (`61`) ; il revient quand on lâche ;
- le pictogramme suit la valeur en direct.

Les abréviations de 4 lettres ne sont donc jamais seules : le nom long
apparaît au moment où l'on en a besoin.

**`SWARMER`** [V]

| Réglage | Nom long | Valeurs vues | Dessin |
|---|---|---|---|
| `TUNE` | Tune | -24.00 à au moins +3.49, en demi-tons avec deux décimales ; le gros chiffre du cadre est l'octave | repère qui glisse sur la règle |
| `SWRM` | Swarm Waveform | **valeur continue**, 0 à 127 : scie par défaut, carré à 120 | la forme, qui se déforme d'une onde à l'autre |
| `DET` | Swarm Detune | 0 à 127 | les 6 barres s'écartent de la barre centrale |
| `MIX` | Swarm Mix | 0 à 127 ; à 0 on n'entend que le principal | la hauteur des 6 barres ; à 0, il n'en reste que des points |
| `M.OCT` | Main Octave | 0, -1, -2 | la flèche descend dans la liste |
| `MAIN` | Main Waveform | **valeur continue**, 0 à 127 : sinus à 0, encore proche du sinus à 47, carré à 120 ; scie par défaut, un triangle vu sur une autre track | la forme |
| `ANIM` | Swarm Animation | 0 à 127 | une diagonale droite à 0, de plus en plus brisée |
| `N.MOD` | Noise Modulation | 0 à 127 | un trait ondulé qui devient un nuage de points |

- Les deux formes d'onde ne sont pas des listes : ce sont des positions
  dans une suite d'ondes fondues, à la manière de `WAV` du `WAVETONE`.
  Ordre relevé chez J5 Music sur `SWRM` : sinus à 0, puis triangle,
  puis scie, une forme entre scie et carré à 100, carré à 119-120. C'est
  la table `PRIM` du manuel (sinus, triangle, scie, carré). Un pas de 40
  par forme (0, 40, 80, 120) colle avec ces valeurs ; ce pas est ma
  déduction, aucune valeur n'a été lue sur le triangle ni sur la scie.
- `ANIM` et `N.MOD` modulent la **hauteur** des oscillateurs de
  l'essaim : des LFO cachés par paires pour l'un, du bruit pour l'autre.
- Usage cité : `MIX` à 0 pour un synthé simple à un oscillateur.
- **Origine** : la machine `SY SWARM` du Syntakt (OS 1.20, novembre
  2022), un « supersaw » de sept scies. Le Digitone II y ajoute le choix
  des deux formes d'onde (Jesse Thamer). La notice du Syntakt précise ce
  que celle du Digitone tait : les oscillateurs désaccordés sont modulés
  par paires par **trois LFO cachés** de vitesses différentes, soit
  6 / 2 = 3 paires, un LFO chacune. Sur le Syntakt la machine portait en
  plus une chute d'ampli (`DEC`) et une saturation (`OVER`), que le
  Digitone II renvoie aux pages communes.
- **Les sept oscillateurs ne prennent qu'une voix** de polyphonie
  (Jesse Thamer). `ANIM` s'entend comme un désaccord qui bouge (« des
  abeilles plus ou moins en colère »).
- `FUNC` + `TUNE` saute d'octave en octave.

**`FM DRUM`** [V]

- **Les sept algorithmes**, relevés un par un sur l'écran filmé par
  loopop (case `ALGO` agrandie, numéro affiché sous le dessin). Dans le
  dessin, A est en haut à gauche, B en haut à droite, C en bas ; la
  double bordure marque la réinjection.

  | N° | Chemin | Réinjection | Ce qui s'entend |
  |---|---|---|---|
  | 1 | A module C, B module C | B | C |
  | 2 | A module C, B module C | A et B | C |
  | 3 | B module A et C, A module C (lecture du dessin moins sûre : deux traits partent de B) | B | C |
  | 4 | B module A, A module C (chaîne) | B | C |
  | 5 | A module C ; B à part | B | C et B |
  | 6 | A module C ; B à part | A | C et B |
  | 7 | A module C ; B à part | A et B | C et B |

  Trois familles donc : deux modulateurs en parallèle (1, 2), en cascade
  (3, 4), ou un modulateur plus un second porteur (5 à 7), ce qui
  rejoint le schéma du manuel où B gagne la sortie sans passer par le
  repli. Dans ces trois derniers, B ne s'entend qu'une fois sa dose
  `MOD` montée : `MOD` B devient son niveau, `DEC` et `END` son
  enveloppe de volume (loopop).
- **`OP.C` est une valeur continue**, de 0 à 127.00 avec deux
  décimales : sinus à 0, puis une suite de formes de plus en plus
  chargées qui se fondent l'une dans l'autre (vues à 4.73, 33.92, 58.24,
  66.23, 107, 113.88, 127.00). Elles ressemblent aux séries additives de
  `HARM` du `FM TONE` (scie, carré, cloche) ; c'est mon rapprochement.
  Second relevé chez J5 Music : nom long « Operator C Wave », scie vers
  7 à 17, forme chargée vers 49, forme en cloche vers 114. `OP.AB`
  (« Operator AB Wave ») est continu lui aussi, avec deux décimales ; il
  n'a été tourné que de 0.00 à 0.59, ses formes restent à voir.
- **`FDBK`** va de 0 à 127 ; son losange gagne des losanges emboîtés à
  mesure que la valeur monte (J5 Music).
- **`FDBK`** : la réinjection mène un sinus vers la scie, puis vers le
  bruit (loopop). `FOLD` va jusqu'à 122.69 au moins, avec décimales.
- **`TRAN`** : de courts extraits de samples, « très familiers »
  (Cuckoo), qu'on fait défiler au cadran.
- **Filtre du bruit** : `BASE` et `WDTH` de 0 à 127 ; avec `WDTH` à 3 le
  trapèze devient un pic (passe-bande étroit), avec `BASE` à 0 un
  passe-bas (loopop).
- **C est le porteur**, A et B les modulateurs ; `RATIO` de A et de B se
  compte par rapport à C. `FDBK` agit sur tout opérateur qui porte la
  boucle dans le dessin.
- **Valeurs vues** : `TUNE` de -28 à +31, avec décimales ; `SDEP` 0 à
  127 ; `STIM`, `NHLD`, `NDEC` avec deux décimales, `NHLD` jusqu'à
  127.00 (son pictogramme change à fond) ; niveaux 0 à 127.
- **`TRAN` est une valeur continue**, de 0 à au moins 124.00 avec deux
  décimales, sur un cadran : pas une liste nommée. Combien de
  transitoires s'y succèdent, et s'ils se fondent l'un dans l'autre,
  n'est ni dit ni lisible.
- **Patch par défaut** : chute du corps à l'infini, si bien que `HOLD`
  ne s'entend pas tant qu'on n'a pas baissé `DEC` ; `HOLD` à fond se
  comporte comme une porte.
- **Ordre de travail montré** : page 1 sans toucher aux formes de A / B
  ni à `FDBK` (« la modulation n'est pas encore réglée »), puis page 2
  (ratios, doses, enveloppes), retour page 1, puis corps, puis bruit et
  transitoire. Les doses `MOD` de la page 2 commandent tout le reste.
- **Usages cités** : `LEV` du corps à zéro pour un son fait seulement de
  transitoire et de bruit ; `NRST` avec `PH.C` pour une frappe identique
  à chaque note ; le présentateur dit aussi en tirer des nappes.

**Vu en passant**, la page `FX` d'une track [V] : `BR`, `OVER`, `SRR`,
`SR.RT`, `DEL`, `REV`, `CHR`, `OD.RT` ; les deux réglages de routage
s'affichent en mots sur trois lignes (`PRE FLTR`), les envois en
pictogrammes (cercle, cube, cône).

**Ce qui reste inconnu après les vidéos** : le détail de l'algorithme 3
du `FM DRUM` ; les formes exactes de `OP.C` et `OP.AB` ; le nombre et la
nature des extraits de `TRAN` ; la vitesse et la
profondeur des trois LFO cachés de `ANIM` ; la courbe de `DET`. Pour ces
points, coder demandera des choix maison, à signaler comme tels.

## Ce que `miss-tables` fait déjà, et les écarts

Comparaison avec SPEC.md (état « en service » au 2026-12-25).

| Digitone II | `miss-tables` aujourd'hui | Écart |
|---|---|---|
| `FM TONE` : 4 opérateurs, 8 algorithmes | 4 opérateurs, matrice 4 x 4, 8 emplacements dont on glisse de l'un à l'autre | `miss-tables` est plus large ; le Digitone est plus rapide à régler (B1 et B2 sur un encodeur) |
| Sorties X / Y et `MIX` | niveaux de sortie par emplacement de matrice, `matrix.position` | même idée (fondu entre deux timbres), par un autre moyen |
| `HARM`, séries additives interpolées | `opN.table` + `opN.position` | couvert ; pas de table d'usine nommée d'après ces séries |
| Enveloppe d'opérateur attaque, chute, niveau de fin, retard, déclenchée ou tenue | ADSR par opérateur | pas de retard ; le niveau de fin se fait par `sustain` ; pas de choix « déclenchée » |
| Suivi de clavier de la modulation | route `key` vers une profondeur | couvert par la matrice de modulation |
| `PHRT` par groupe | `opN.phase` : `RESET`, `FREE` | couvert, par opérateur |
| `FM DRUM` : balayage de hauteur intégré | route d'enveloppe vers `opN.pitch` | couvert, mais 3 réglages sur 2 pages au lieu de 2 cases voisines |
| `FM DRUM` : repli | mutant `FOLD` | couvert |
| `FM DRUM` : bruit (graine fixe, grain, anneau par C), transitoire, filtre base / largeur | `SRC` : modèles `KICK`, `SNARE`, `HAT`, `NOISE`, `PARTICLE` | la source ne module pas les opérateurs et n'est pas modulée par eux ; pas de couche de transitoire ; pas de graine fixe |
| `WAVETONE` : `WAV`, `TBL` | `opN.position`, `opN.table` | couvert |
| `WAVETONE` : `PD` | mutant `PD` (`KNEE`) | couvert |
| `WAVETONE` : `OFS` en hertz | `opN.detune` en centièmes | **absent** |
| `WAVETONE` : anneau, hard sync | cases `RING` et `SYNC` de la matrice | couvert, et progressif |
| `WAVETONE` : anneau « fixe » (l'oscillateur 2 ne suit pas la note) | tous les opérateurs suivent la note | **absent** (pas d'opérateur à fréquence fixe) |
| `WAVETONE` : `RSET` `RAND` | `RESET`, `FREE` | **absent** (départ au hasard) |
| `WAVETONE` : `DRIF` | dérive prévue dans `VOICE` (cible) | à venir |
| `SWARMER` : 1 + 6 oscillateurs, LFO cachés par paires | unisson en question 18 ; modèle `SWARM` de `SRC` (essaim de grains, autre principe) | **absent** sous cette forme |

## Ce qui se reprend pour les écrans et le travail

Du plus sûr au plus engageant. Tout est [P].

1. **Colonne de contexte fixe sur les pages d'un opérateur.** Le
   `FM TONE` garde son algorithme sous les yeux sur ses 4 pages.
   Équivalent : sur `OPn`, `OPnENV` et `OPnMUT`, une mini-grille 4 x 4 de
   la matrice à la position courante, l'opérateur édité mis en avant
   (qui il module, qui le module, s'il sort). Aujourd'hui il faut passer
   sur `MATRIX` pour le savoir. Coût : une case de 64 pixels à trouver,
   ou une vignette rétrécie.
2. **Points de page au bord droit et compteur dans le titre** (`OP1 2/3`).
   Une colonne de 2 ou 3 pixels suffit.
3. **Une rangée = un objet.** À vérifier page par page : `FILTER`
   (filtre 1 en haut, 2 en bas sur une page d'ensemble), `ENV`, `LFO`,
   et une page d'ensemble des opérateurs (4 opérateurs x 2 réglages).
4. **Interrupteur en pilule, choix court en mot sur une pilule, retard
   en cadran** : trois pictogrammes à ajouter à `engine/Icons.cpp` pour
   les réglages à choix (`opN.phase`, `opN.morph`, modes de LFO), en
   plus du « nom de la valeur en gros » actuel.
5. **Titre de groupe entre deux traits** sous des cases voisines, en
   complément des dessins larges (qui existent déjà).
6. **Lettre ajoutée au pictogramme pour une variante** (le `F` de
   `RING MOD FIXED`) : utile pour les types de case de la matrice et les
   familles de filtres.
7. **Gestes de page** : tirage au hasard d'une page, retour d'une page à
   l'état sauvé, page aux valeurs par défaut, encodeur au défaut. Rien
   de cela n'existe dans l'app (`Reload` recharge tout le patch).
8. **Valeurs à la demande** : `miss-tables` montre déjà la valeur en
   clair « quand elle parle plus que le dessin ». La touche tenue du
   Digitone (les 8 valeurs d'un coup) est une alternative à garder en
   tête pour la MK2 (`EDIT` tenu).
9. **Dernier cran = mode**, pour économiser des cases : chute infinie,
   maintien `NOTE`.
10. **Réglages groupés à la manière de B1 / B2.** Un encodeur qui en
    conduit deux selon une courbe (`LEV B` : B2 puis B1) ou en cascade
    (`RATIO B`). Dans `miss-tables` c'est le rôle des 8 macros de
    `PERF` ; la leçon du Digitone est de les livrer **avec le patch**,
    nommées et dessinées, plutôt que de laisser 8 macros vides.
11. **« Machines » comme façades d'un même moteur.** Le Digitone montre
    8 à 32 réglages choisis par machine ; `miss-tables` montre tout
    (15 modules dans l'app, plusieurs pages pour la plupart). Une façade serait un jeu de
    1 à 4 pages de 8 cases déclaré avec le patch (ou par famille de
    patchs : `FM`, `DRUM`, `WAVE`, `SWARM`), chaque case visant un
    paramètre ou une macro du moteur, affichée avant les modules
    complets. Le moteur ne change pas. C'est la piste la plus proche de
    « intégrer les quatre machines », et elle se rapproche du module
    `PERF` et de la question 4 (scènes).

Trois ajouts de moteur que la comparaison fait ressortir, petits et
indépendants des écrans [P] : décalage d'opérateur en hertz (`OFS`),
opérateur à fréquence fixe, phase de départ au hasard.

Deux points où `miss-tables` s'écarte déjà du Digitone, à garder en
tête avant de copier :

- `LVL` est la première case d'une page dans `miss-tables` ; le Digitone
  met les niveaux en dernière case de la rangée, et le niveau général
  hors des 8 cases.
- Le cadre en pointillé veut dire « au neutre » dans `miss-tables` et
  « pas de paramètre ici » sur le Digitone.

## Arbitrages du 2026-12-25

Réponses de l'utilisateur aux questions ci-dessous (ses notes y sont
gardées telles quelles), complétées dans l'échange qui a suivi.

- **Niveau (c)** : de vrais moteurs, avec les gestes et les règles
  d'écran du Digitone.
- **Deux machines à coder : `FM DRUM` et `SWARMER`.** `FM TONE` et
  `WAVETONE` restent couverts par les opérateurs et la matrice.
- **Une machine vit dans `SRC` élargi**, à côté des 4 opérateurs. À
  cadrer dans SPEC.md : plus de 4 réglages par modèle (jusqu'à 32 cases
  nommées par la machine), des pages qui dépendent du modèle, leurs
  pictogrammes livrés avec la machine. La sortie indépendante de
  l'ampli de la voix, d'abord envisagée pour une machine à enveloppes
  propres, est écartée le 2026-12-25 : la machine passe par l'ampli de
  la voix, comme sur le Digitone (ARBITRAGES.md, « Slice 13 »).
- **`SWARMER` au plus près du Digitone** (1 + 6 oscillateurs, LFO
  cachés), pas par l'unisson.
- **`FM DRUM`** : les kicks actuels sont jugés médiocres ; il faut les
  fonctions du moteur (transitoire, bruit, balayage, repli).
- **`LVL` en dernière case.** Sur la MK2, les 8 encodeurs sont sur une
  seule ligne sous deux écrans : la rangée du haut d'une page du
  Digitone devient l'écran gauche, celle du bas l'écran droit, et « une
  rangée = un objet » devient « un écran = un objet ».
- Question 4 (gestes de page), répondue le 2026-12-25 : dans la fenêtre
  du Mac d'abord, la MK2 plus tard (ARBITRAGES.md, « Slice 14 », 14.D).

## Questions pour le cadrage

1. **Intégrer ou s'inspirer ?** Trois niveaux possibles : (a) reprendre
   seulement les règles d'écran et les gestes (points 1 à 9) ; (b) y
   ajouter des façades par famille de patchs (point 11), sans toucher au
   moteur ; (c) coder de vrais moteurs `FM DRUM` et `SWARMER` à côté des
   opérateurs. => on va rajouter ces moteurs en reprennant les gestes et les règles d'écran. La question que ça soulève malgré tout c'est "est-ce que l'archi actuelle permettrait de packager quelques Machines "
2. **Le `SWARMER`** : par l'unisson (question 18), par un modèle de
   plus dans `SRC`, ou par 4 opérateurs désaccordés et une façade ? => le plus proche de DIGITONE
3. **Le `FM DRUM`** : les dix kicks du second lot de patchs
   suffisent-ils comme base d'une façade `DRUM`, ou faut-il la couche de
   transitoire et le bruit à graine fixe dans le moteur ? => non les kicks sont médiocres dans l'outil actuel, il faudrait rajouter des fonctionnalités pour arriver à ce moteur de synthèse
4. **Gestes de page** (hasard, retour à l'état sauvé, défaut) : dans
   l'app d'abord, ou cadrés directement pour la MK2 ?
5. **`LVL` en première ou en dernière case**, si les pages sont
   réalignées sur « une rangée = un objet ». allez en dernière case. la différence étant aussi que sur mk2 on a 2 ecrans et les potards sont sir 1 seulle ligne
6. **Voir les vidéos d'Elektron** pour les listes absentes du manuel
   (formes du `SWARMER`, transitoires, algorithmes du `FM DRUM`) : utile
   seulement si le niveau (c) est retenu.

## Sources

- Manuel Digitone II, OS 1.12 (8 octobre 2026) :
  https://www.elektron.se/media/2026/10/Digitone-2-User-Manual_ENG_OS1.12_261008.pdf
- Sound On Sound, test du Digitone II :
  https://www.soundonsound.com/reviews/elektron-digitone-ii
- Perfect Circuit, présentation du Digitone II :
  https://perfectcircuit.com/signal/elektron-digitone-ii-review
- MusicRadar, test du Digitone II :
  https://www.musicradar.com/music-tech/synths/elektron-digitone-ii-review
- Bonedo, test du Digitone II :
  https://www.bonedo.de/artikel/elektron-digitone-ii-test-digitaler-groovebox-fm-synthesizer/
- Sweetwater, guide de démarrage :
  https://www.sweetwater.com/sweetcare/articles/elektron-digitone-ii-quickstart-guide/

Désaccord relevé entre les tests : Perfect Circuit donne 3 opérateurs au
`FM DRUM`, MusicRadar 4. Le manuel dit 3 (« the three operators »).

## Page LFO : relevé de l'écran (2026-12-26)

Source : manuel de la Digitakt II (OS 1.01), « 11.9 MOD PAGE 1 »,
page 58, copie d'écran ; le site d'Elektron refuse le téléchargement
automatique, la copie lue vient d'un revendeur
(analoguehaven.com/elektron/digitakt-ii/manual.pdf). La page LFO de la
Digitone II porte les mêmes huit réglages.

| Encodeur | Nom | Ce que l'écran montre |
|---|---|---|
| A | `SPD` | cadran rond à aiguille, `-` en bas à gauche, `+` en bas à droite (réglage à deux sens) |
| B | `MULT` | cadre à bord haut épais, deux lignes : `BPM` puis le facteur |
| C | `FADE` | cadre ; sans fondu, une croix au-dessus d'un pointillé |
| D | `DEST` | cadre, deux lignes : le module puis le réglage (`LP4` / `FREQ`) |
| E | `WAVE` | la forme entre deux accolades, dessin large partagé avec `SPH` |
| F | `SPH` | même dessin ; un petit carré au début de la forme quand le cycle part d'un passage par zéro |
| G | `MODE` | cadre : une forme et un petit triangle dessous |
| H | `DEP` | cadran à deux sens, comme `SPD` |

Texte du manuel : `SPD` à deux sens (négatif : cycle à l'envers),
`FADE` de -64 à 63 (positif : fondu sortant), sept formes (`TRI`,
`SIN`, `SQR`, `SAW`, `EXP`, `RMP`, `RND`), `SPH` devient `SLEW` en
`RND`, modes `FRE`, `TRG`, `HLD`, `ONE`, `HLF`. La figure « LFO
waveforms and trig modes » (page 59) n'a pas été relevée.

### Pages TRIG, retrig, micro timing, PAGE SETUP : relevé du texte (2026-12-30)

Source : manuel du Digitone II, OS 1.12 (PDF cité en tête), chapitres
10.8 à 10.12 et 11.2 à 11.3, pages 48 à 58. Le texte seul a été relevé
(extraction du PDF) : les figures des écrans, donc la place exacte des
cases et leurs pictogrammes, restent à relever avant de dessiner.

| Page | Cases, dans l'ordre du texte | Ce que le manuel dit |
|---|---|---|
| TRIG PAGE 1 | `NOTE`, `VEL`, `LEN`, `PROB`, `LFO.T`, `FLT.T`, `FILL`, `COND` | `PROB` : 100 % par défaut, tiré à chaque passage ; `LFO.T` / `FLT.T` : le trig relance ou non le LFO, l'enveloppe du filtre ; `FILL` : `ON` joue en mode FILL, `OFF` hors du mode ; `COND` : encodeur H |
| TRIG PAGE 2 | `RTRG`, `VFAD`, `LEN`, `RATE`, `PTIM`, `PORT` | `RTRG` : encodeur A, retrig en service ou non ; `VFAD` de -64 (fondu sortant complet) à 64 (fondu entrant complet) ; `LEN` de 0,125 à `INF`, en pas ; `RATE` : 1/16 = un coup par pas, 1/32 = deux ; `PTIM` / `PORT` : portamento |

- **Cadences du retrig** (mode de trig RETRIGS, touches 1 à 16) : 1/1,
  1/2, 1/3, 1/4, 1/5, 1/6, 1/8, 1/12, 1/16, 1/20, 1/24, 1/32, 1/40,
  1/48, 1/64, 1/80. Pas de retrig sur les tracks MIDI.
- **Conditions** (`COND`) : `PRE`, `/PRE`, `NEI`, `/NEI`, `1ST`, `/1ST`,
  `LST`, `/LST`, `A:B`, `/A:B`. `PRE` lit le dernier résultat évalué de
  la track (les `PRE` ne comptent pas) ; `NEI` celui de la track
  d'avant, faux si elle n'a pas de trig conditionnel ; `A:B` : joue au
  tour A d'un cycle de B tours (track ou pattern). `FILL` n'est pas dans
  `COND` : c'est une case à part.
- **Mode FILL** : `[YES] + [PAGE]` pour un cycle, `[PAGE]` tenu hors de
  GRID RECORDING, verrouillable.
- **Micro timing** : touche de trig tenue + flèches gauche / droite,
  fenêtre surgissante ; pas de case. La plage n'est pas dans le texte
  (± 23/384 de mémoire, à vérifier).
- **PAGE SETUP** (`[FUNC] + [PAGE]`) : `LENGTH`, `SPEED` (`1/8X`,
  `1/4X`, `1/2X`, `3/4X`, `1X`, `3/2X`, `2X`), par pattern ou par track ;
  en mode par track, `CHANGE` et `RESET` pour le pattern. Longueur de
  track de 2/16 à 128/128.

### Pages TRIG, micro timing, PAGE SETUP : relevé des figures (2026-12-31)

Figures des pages 48, 49, 57 et 58 du même manuel, lues sur les
captures (128 x 64) [E]. Chaque page : bandeau, case de la track
(`SYN 1`) et fader `LEV` à gauche, puis deux rangées de quatre cases,
encodeurs A à D en haut, E à H en bas.

| Page | A | B | C | D | E | F | G | H |
|---|---|---|---|---|---|---|---|---|
| « Trig Parameters (1/2) » | `NOTE` : cadre, `C 5` et `(60)` | `VEL` : fader | `LEN` : cadran | `PROB` : `100%` en clair | `LFO.T` : pilule | `FLT.T` : pilule | `FILL` : cadenas | `COND` : cadenas |
| « Retrig Parameters (2/2) » | `RTRG` : pilule | `VFAD` : cadran, aiguille en haut à 0 | `LEN` : `1/16` dans un cadre | `RATE` : `1/32` dans un cadre | carré pointillé (libre) | carré pointillé (libre) | `PTIM` : cadran | `PORT` : pilule |

- **Cadenas** : `FILL` et `COND` ne se règlent que trig tenu ; trig
  tenu sans valeur, la case écrit `---`.
- **Points de page** : deux points au bord droit, le courant en carré.
- **MICRO TIMING** : fenêtre surgissante, règle graduée de 49 traits
  (un grand au centre et tous les 6), curseur dessous, valeur
  `+1/384` : l'unité est le 384e de ronde, soit un 24e de pas.
- **SEQUENCER PAGE SETUP**, mode PER PATTERN : `LENGTH` (`16/16`,
  encodeur E) et `SPEED` (`1x`, encodeur F) sous un crochet
  `PATTERN` ; mode PER TRACK : `LENGTH` et `SPEED` sous un crochet
  `TRK.1`, `CHANGE` (`OFF`, G) et `RESET` (`16`, H) sous `PATTERN`. La
  lettre de l'encodeur entre parenthèses sous chaque valeur ; en bas,
  `Fn+Y: PER TRACK`.

Repris dans `miss-tables` le 2026-12-31 (v0.97.0, `host/TrigPages`) :
la place des cases, le cadre de `NOTE`, `LEN` et `RATE` du retrig, le
fader, le cadran, la pilule, le cadenas, `PROB` en clair, `LENGTH` et
`SPEED` sur E et F. Écarts : `ARBITRAGES.md`, « 33.C ».

Repris dans `miss-tables` le 2026-12-26 (v0.60.0) : `SPD`, `MULT`,
`FADE`, `MODE`, `WAVE` / `SPH`. `DEST` et `DEP` n'existent pas sur la
page `LFOn` (les routes sont à part, slice 8.H) ; le dessin de `DEST`
servira aux cases du module `MOD`.
