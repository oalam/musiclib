---
tags: [projet, spec, maschine, digitakt, sequenceur]
statut: draft
cree: 2026-12-15
---

# Séquenceur de mr-brain : le mode ASEQ

Note extraite de [SPEC.md](SPEC.md) (slice 30) et reprise en entier le
2026-12-15. Elle fait foi pour le mode `ASEQ` ; SPEC.md n'en garde qu'un
résumé et le statut. Les motifs, les accords et les progressions de
l'arpège restent décrits dans SPEC.md (slices 11 à 21).

**Rien n'est codé.** Chaque règle est soit **arbitrée** (deux listes ci-dessous),
soit **proposée** (tout le reste), à confirmer avant ou pendant le code.

## Exemple

DT2 lancée à 160 BPM, banque B (fa mineur harmonique), track 10 (basse).

1. **Poser.** En `ARPG`, maintien allumé, le pad fa est frappé : fa joue à
   chaque double croche. NAVIGATE allume `ASEQ` : les 16 pads montrent les
   16 pas, tous allumés, et la basse continue.
2. **Creuser.** Encodeur 2 `PLS` descendu à 5 : il reste cinq coups
   répartis, aux pas 1, 5, 8, 11 et 14. Un appui bref sur le pad du
   pas 4 en ajoute un.
3. **Dessiner la mélodie.** Pad du pas 5 tenu, encodeur 1 `OFS` monté de
   deux crans : ce pas joue lab, deux degrés au-dessus de fa.
4. **Décaler les boucles.** Encodeur 4 `OLN` à 5 : le rythme tourne
   toujours sur 16 pas, la mélodie sur 5. L'ensemble ne se répète qu'après
   80 pas, soit 80 / 16 = 5 mesures.
5. **Casser, puis revenir.** DUPLICATE garde l'état. `RND` monte, des pas
   sautent, `LEN` tombe à 3 : c'est le break. DUPLICATE encore : à la
   mesure suivante, la basse du point 4 est de retour, intacte.

La DT2 reçoit des notes ordinaires et les garde en LIVE REC.

## Le modèle : une source, deux boucles

```
 SOURCE (arpège)           RYTHME, boucle de LEN pas
 notes tenues,             quels pas jouent, et comment
 ordre, octaves,     -->   x . . X . r . x            --+
 accord, progression                                    |--> note vers la DT2
                           MÉLODIE, boucle de OLN pas   |
                           décalage en degrés         --+
                           0 0 +2 0 -1
```

| Couche | Ce qu'elle décide | Où elle se règle |
|---|---|---|
| **Source** | la note de départ de chaque pas qui joue | l'arpège tel quel : pads tenus, `ORD`, `OCT`, `CHD`, `INV`, `PRG`, `BAR` |
| **Rythme** | si le pas joue, son type, sa durée | pads, `TYP`, `LEN`, `PLS`, `ROT` |
| **Mélodie** | de combien de degrés la note est déplacée | `OFS`, `OLN`, puis `ACC` |

Avec un seul pad tenu, la source est une note fixe et toute la ligne vient
de la mélodie : c'est la basse de la vidéo EZBOT. Avec un accord tenu, la
mélodie ornemente l'arpège.

### Ce que porte un pas

- **Allumé ou éteint.** Éteint, le pas est un silence, mais son type et
  ses décalages sont gardés dessous : rallumé, il revient à l'identique.
- **Un type**, pris dans le vocabulaire des motifs (slices 12 à 20) :
  `x` note, `X` accent, `r` / `R` ratchet double, `t` / `T`
  ratchet triple. `~` (glissé) s'ajoutera avec la
  slice 23.
- **Une durée `DUR`** : `=` (le `GATE` général), une part de pas, ou
  plusieurs pas.
- **Une chance `PRB` et une condition `CND`** : le pas peut ne jouer que
  parfois, ou un tour sur n.
- **Un décalage `OFS`**, de -14 à +14 degrés de la gamme de la banque.
- **Une accumulation `ACC`** (tranche 30.F), nulle au départ.

### Comment une note est calculée

À chaque pas de la division, `n` est le nombre de pas écoulés depuis le
départ du transport (le compte que l'arpège utilise déjà) :

1. pas de rythme = `n modulo LEN` ; éteint, rien ne joue et la source
   n'avance pas (règle des motifs, slice 12) ;
2. sinon, la source donne sa note suivante ;
3. décalage = `OFS[n modulo OLN]` multiplié par `AMP`, plus la
   transposition `TRS`, plus l'accumulation du pas, plus le
   hasard éventuel ;
4. la note est déplacée d'autant de degrés dans la gamme (fonction `shift`
   de `arp.py`, déjà utilisée par les progressions), bornée à 0-127.

**La mélodie avance à chaque pas, même sur un silence.** Éteindre un pas
en jouant ne déplace donc pas la suite de la ligne, et un pad garde
toujours le même décalage. L'autre choix, avancer à chaque note jouée (le
mode Domino de l'OXI One), donne des lignes plus changeantes, mais un
pad n'y correspond plus à un décalage fixe.

Tout se déduit de `n` : aucun compteur à tenir, et un Start rejoue la même
chose depuis le début, hasard mis à part.

## Arbitré le 2026-12-10 (réponses de l'utilisateur)

- **Un mode à part, `ASEQ`, sur NAVIGATE.** Il s'ajoute à `MPC`, `KEYS`,
  `SOLO` et `ARPG` ; LED NAVIGATE allumée quand il est actif. PATTERN
  garde son comportement.
- **Les notes sont celles que tient l'`ARPG`.** On les pose en `ARPG` avec
  le maintien, puis NAVIGATE : les pads deviennent les pas et l'arpège
  continue. Pour changer de notes sans sortir : NAVIGATE tenu + pads =
  clavier.
- **`OFS` en degrés de la gamme de la banque**, pas en demi-tons.
- **Un pas porte tout le vocabulaire des motifs** : silence, note, accent,
  liée, ratchet double ou triple, pas probabiliste. *Révisé le
  2026-12-15 : la liée est remplacée par la durée `DUR`, le pas
  probabiliste par `PRB`.*

## Arbitré le 2026-12-15 (réponses de l'utilisateur)

- **La mélodie avance à chaque pas**, même sur un silence.
- **DUPLICATE bref capture puis rend** la séquence, les notes tenues, la
  division et les réglages de l'arpège, sans les CC.
- **`RND` ne touche jamais le pas 1.**
- **Chaque pas a sa durée, `DUR`**, à l'encodeur 3, pad tenu. Le type `-`
  (liée) quitte `TYP`.
- **Six réglages de plus** : `GATE`, `TRS`, `AMP`, `PRB`, `CND` et `NIV`.
  Le type `?` quitte `TYP`, remplacé par `PRB`.
- **Écrans** : contexte à gauche et séquence à droite au repos, dessins
  pendant 2 secondes quand un encodeur tourne (cf. Écrans).
- **Une banque de 16 séquences par projet**, rappelées et sauvées par
  PATTERN tenu + pad, sans les notes tenues (cf. Banque de séquences).

## Jouer

### Une seule règle pour les encodeurs

**Pad tenu : on règle ce pas. Aucun pad tenu : on règle la séquence.**

La page `SEQ` passe en tête des pages d'encodeurs tant que `ASEQ` est
actif ; BROWSE ◀ ▶ passe ensuite à p1 et p2, qui gardent leur rôle.

| Encodeur | Aucun pad tenu | Effet | Pad tenu | Effet |
|---|---|---|---|---|
| 1 | `LEN` | longueur du rythme, 1 à 16 | `OFS` | décalage, -14 à +14 degrés |
| 2 | `PLS` | nombre de coups, 0 à `LEN` | `TYP` | type du pas |
| 3 | `ROT` | rotation du rythme | `DUR` | durée : `=`, 10 à 100 %, 2 à 16 pas |
| 4 | `OLN` | longueur de la mélodie, `=` ou 1 à 16 | `ACC` | degrés ajoutés à chaque tour |
| 5 | `RND` | hasard, 0 à 100 % | `MAX` | borne de l'accumulation |
| 6 | `GATE` | durée des pas réglés sur `=` | `MOD` | à la borne : `WRAP` ou `PEND` |
| 7 | `TRS` | transposition, -7 à +7 degrés | `PRB` | chance de jouer, 0 à 100 % |
| 8 | `AMP` | ampleur de la mélodie, 0 à 200 % | `CND` | un tour sur n, de `1:1` à `4:4` |

`GATE` est celui de l'arpège, le même que sous PATTERN tenu.

Plusieurs pads tenus : la même valeur sur chacun. Course de
`arp.raw_per_choice` (24 unités brutes par valeur), bornée, sauf `ROT` qui
tourne sans fin.

### Pads

Pas 1 en haut à gauche, une rangée par temps, comme la grille `STEP` :

| Rangée | Pads MK2 | Pas |
|---|---|---|
| haut | 13 14 15 16 | 1 2 3 4 |
| | 9 10 11 12 | 5 6 7 8 |
| | 5 6 7 8 | 9 10 11 12 |
| bas | 1 2 3 4 | 13 14 15 16 |

- **Appui bref** (moins de 300 ms, sans encodeur tourné) : allume ou
  éteint le pas, au relâché.
- **Pad tenu, ou encodeur tourné pendant l'appui** : le pas est réglé, son
  état ne change pas.
- **ERASE tenu + pad** : le pas revient à `x`, allumé, sans décalage ni
  accumulation.
- **DUPLICATE tenu + pads** : copie un pas (cf. Copier un pas).

| Pas | LED |
|---|---|
| allumé | couleur de la track, pleine |
| accentué (`X`, `R`, `T`) | blanc |
| éteint | couleur de la track, faible |
| au-delà de `LEN` | éteinte |
| en cours de lecture | surbrillance |

### Boutons

| Geste | Effet |
|---|---|
| NAVIGATE, depuis `ARPG`, `KEYS` ou `MPC` | entre en `ASEQ` |
| NAVIGATE bref, en `ASEQ` | sort vers `ARPG` ; les notes restent tenues, la séquence est gardée |
| SHIFT + NAVIGATE | échange les deux voix (tranche 30.G) |
| NAVIGATE tenu + pads | clavier : le premier pad remplace les notes, les suivants s'ajoutent tant qu'un pad est tenu |
| PAD MODE | sort vers `MPC` et coupe l'arpège |
| PATTERN tenu | config de l'arpège, comme en `ARPG` |
| PATTERN tenu + pad n | rappelle la séquence n (en `ARPG` : le preset d'arpège n) |
| PATTERN tenu, SHIFT + pad n | sauve la séquence en cours dans l'emplacement n |
| 8 boutons d'écran | division, comme en `ARPG` |
| ERASE bref | remet la séquence à plat : 16 pas `x`, aucun décalage, `OLN` à `=`, `RND` et `TRS` à 0, `AMP` à 100 % |
| DUPLICATE bref | capture, puis retour (cf. Capturer et revenir) |
| DUPLICATE tenu + pads | copie un pas sur d'autres (cf. Copier un pas) |
| SHIFT + DUPLICATE | oublie la capture, garde l'état présent |
| SELECT + pad, MUTE + pad | inchangés : track n |

- Les notes sont toujours maintenues en `ASEQ` (LED NOTE REPEAT allumée,
  bouton sans effet). Entré sans note tenue, le mode ne joue rien et
  l'écran droit affiche `NOTES ?`.
- **Transport arrêté**, rien ne joue (slice 11), mais la séquence s'édite.
- **`MOT`** (PATTERN tenu, encodeur 4) copie le motif choisi dans le
  rythme : allumés, types, durées et longueur. Les `OFS` restent. Une liée
  du motif devient de la durée : `X---` donne un `X` de `DUR` 4 suivi de
  trois pas éteints ; un `?` devient un `x` de `PRB` 50 %.
- **Les presets d'arpège** (slice 14) ne se rappellent que depuis `ARPG` ;
  en `ASEQ`, leurs gestes servent à la banque de séquences.
- **ERASE** ne vide la boucle de gestes (slice 22) que hors `ASEQ`.

### Copier un pas

Exemple : DUPLICATE tenu, pads des pas 1, 5, 9 puis 13 : le pas 1 est
copié sur les trois autres temps.

- **Le premier pad frappé est la source**, chaque pad suivant reçoit la
  copie, tant que DUPLICATE est tenu. Relâcher termine la copie.
- **Tout le pas est copié** : allumé ou éteint, type, `DUR`, `OFS`, `ACC`,
  `MAX`, `MOD`, `PRB` et `CND`.
- **`OLN` différent de `=`** : le décalage `OFS` n'est pas copié, car il
  est partagé. Avec `OLN` à 5, coller sur le pas 8 changerait aussi les
  pas 3 et 13.
- **Les pads frappés pendant l'appui ne changent rien d'autre** : ni
  l'état du pas source, ni les notes.

## Régler le rythme

- **`LEN`.** Raccourcir cache les pas en trop, rallonger les fait revenir
  tels quels. À 10, la ligne tourne contre la mesure.
- **`PLS`** affiche le nombre de pas allumés dans `LEN`. Le tourner répartit
  ce nombre de coups au plus égal (rythme euclidien) : le pas `i`, compté
  depuis 0, joue si `(i × PLS) modulo LEN < PLS`. Avec 5 coups sur 16 :
  pas 1, 5, 8, 11 et 14 (écarts 4, 3, 3, 3, 3). Seul l'état allumé ou
  éteint change ; types et décalages restent en place.
- **`ROT`** fait tourner les pas allumés d'un cran par valeur, dans `LEN`.
  Il agit aussi sur un rythme posé à la main. Types et décalages ne
  bougent pas : les accents restent calés sur le temps.

Un rythme posé à la main puis repris par `PLS` est donc perdu dans son
dessin, pas dans ses réglages. DUPLICATE avant de chercher le protège.

### Chance et condition d'un pas

- **`PRB`** : tirage à chaque passage, 100 % au départ, par pas de 5.
- **`CND`** `a:b` : le pas joue au tour `a` de chaque groupe de `b` tours,
  de `1:1` (toujours) à `4:4`. Les tours se comptent depuis le départ du
  transport, en longueurs de `LEN`. Avec des conditions sur 4, 16 pas
  écrivent une phrase de 4 mesures.
- Les deux se cumulent. Les conditions de la DT2 ne les remplacent pas :
  elles ne s'appliquent pas aux notes que le Pi lui envoie en direct.

### Durée d'un pas

Exemple : pas 7 tenu, `DUR` monté à 4. Les pas 8, 9 et 10 sont éteints, le
pas 11 joue : la note tient 4 pas, jusqu'à l'attaque du 11. Le pas 9
rallumé la coupe à 2 pas ; éteint à nouveau, elle retrouve ses 4 pas.

- **Valeurs, dans l'ordre** : `=` (départ), 10 à 100 % par pas de 10, puis
  2 à 16 pas. `=` suit le `GATE` de l'arpège (PATTERN tenu).
- **La note suivante coupe la précédente**, juste avant son attaque. La
  durée réglée n'est pas modifiée. Est « suivante » le prochain pas allumé,
  même si `PRB`, `CND` ou `RND` le rend muet à ce passage : la durée ne dépend pas
  d'un tirage.
- **Ratchet** : en %, la durée s'applique à chaque coup ; en pas, seul le
  dernier coup est tenu.
- **Écart avec l'`ARPG`** : une liée y dure ses pas entiers plus un
  `GATE` ; ici, `DUR` 4 dure 4 pas pleins. Un motif copié par `MOT` peut
  donc sonner un peu plus lié que dans l'arpège.

## Régler la mélodie

- **`OLN`** vaut `=` au départ : la mélodie suit `LEN`, chaque pad a son
  décalage. De 1 à 16, elle boucle à part.
- **Quel décalage règle un pad ?** Celui que le premier tour joue à ce
  pas : avec `OLN` à 5, le pad du pas 8 règle le décalage
  `(8 - 1) modulo 5 + 1 = 3`, partagé avec les pas 3 et 13. L'écran le dit
  (`PAS 8  OFS3 +2`).
- **Retour au point de départ** après `ppcm(LEN, OLN)` pas. Une mesure
  faisant 16 pas en 1/16 :

  | `LEN` | `OLN` | Pas | Mesures |
  |---|---|---|---|
  | 16 | 5 | 80 | 80 / 16 = 5 |
  | 16 | 3 | 48 | 48 / 16 = 3 |
  | 16 | 12 | 48 | 48 / 16 = 3 |
  | 12 | 8 | 24 | 24 / 16 = 1,5 |

  Avec plusieurs notes tenues ou une progression, le cycle complet est
  plus long : la source a son propre tour.

### Transposer, ouvrir, refermer

- **`TRS`** déplace toute la ligne dans la gamme, les deux voix ensemble.
- **`AMP`** multiplie les `OFS` (pas l'accumulation ni `TRS`), arrondis au
  degré. À 0 %, la ligne tient sur une note ; à 100 %, elle est telle
  qu'écrite ; à 200 %, les écarts doublent. Partir de 0 et ouvrir est un
  geste de montée, comme un filtre.

### Progression d'accords

Exemple : banque D (la# phrygien), la# tenu. PATTERN tenu, encodeur 7 `PRG`
sur `1637`, encodeur 8 `BAR` sur 2 mesures : la même ligne passe sur la#,
fa#, do# puis sol#, soit 4 × 2 = 8 mesures sans répétition.

- **C'est celle de l'arpège** (slice 16), dans la source : rien à ajouter
  au moteur. La note de départ change d'accord, la ligne suit en degrés.
- **La gamme ne change pas**, seul le point d'appui bouge. Aucune fausse
  note dans la ligne ; mais un stab ou une nappe joués par la DT2 ne
  suivent pas, et peuvent frotter.
- **Avec `OLN`** : 1637 sur 8 mesures et `OLN` à 5 (5 mesures) donnent un
  cycle de ppcm(8, 5) = 40 mesures, soit 40 × 1,5 = 60 s à 160 BPM.
- **Seconde voix** : en canon, B garde l'accord de la note qu'elle répète ;
  elle change donc d'accord `DEC` pas après A. En `TROU`, elle suit
  l'accord en cours.
- **Écran gauche** : les degrés, celui en cours en vidéo inverse (slice 17).

### Accumulation (tranche 30.F)

Exemple : pas 13, `ACC` +1, `MAX` 7, `LEN` 16. Ce pas monte d'un degré à
chaque tour, de 0 à +7, soit 8 valeurs, donc 8 mesures ; le reste de la
basse ne bouge pas. La montée remplit une phrase de 8 mesures.

- **`ACC`** : de -7 à +7 degrés par tour, 0 = sans effet.
- **`MAX`** : écart le plus grand, de 1 à 14 degrés, 7 au départ. Le
  signe de `ACC` donne le sens.
- **`MOD`** : `WRAP` repart de 0, `PEND` fait demi-tour.
- **Elle appartient au pas de rythme**, pas au décalage partagé d'`OLN`.
- **Le tour** se compte depuis le départ du transport (`n divisé par LEN`,
  partie entière). Start remet donc à 0 ; changer `LEN` en jouant fait
  sauter la valeur, limite acceptée.

## Varier sans rien perdre

### Hasard `RND`

À 0, la séquence écrite joue telle quelle. Plus haut, chaque pas allumé
peut être modifié, avec un nouveau tirage à chaque passage :

- sa note bouge de 1 ou 2 degrés, en haut ou en bas, avec une chance de
  `RND` % ;
- il se tait, avec une chance de `RND / 4` % : à 40, 40 % de notes
  déplacées et 40 / 4 = 10 % de silences.

Le **pas 1 n'est jamais touché** : il garde l'ancrage contre le kick. Rien
n'est écrit dans la séquence. La DT2 en LIVE REC garde le tirage entendu.
Ces proportions sont posées sans écoute et se règlent dans la config.

### Capturer et revenir

- **DUPLICATE bref** (moins de 300 ms, sans pad frappé pendant l'appui)
  garde l'état, au relâché ; sa LED s'allume.
- **DUPLICATE bref à nouveau** rend cet état **au début de la mesure
  suivante**, tout de suite si le transport est arrêté. La LED clignote en
  attendant, puis s'éteint : la capture est consommée.
- **SHIFT + DUPLICATE** oublie la capture : ce qu'on a trouvé devient la
  séquence.
- **Contenu** : la séquence entière, les notes tenues, la division et les
  réglages de l'arpège. Pas les CC des encodeurs (p1, p2), que la DT2 a
  déjà reçus.
- Un seul niveau, en mémoire seulement.

## Banque de séquences

Exemple : sur la banque B (fa mineur harmonique), la basse est au point.
PATTERN tenu, SHIFT + pad 3 la sauve. Plus tard, sur la banque D (la#
phrygien), la# est tenu ; PATTERN tenu, pad 3 : à la mesure suivante la
même ligne joue en la# phrygien.

- **16 emplacements, un par pad, propres au projet.** Les presets
  d'arpège, eux, restent communs à tous les projets.
- **Ce qu'un emplacement contient** :

  | Élément | Gardé | Pourquoi |
  |---|---|---|
  | pas et tous leurs réglages, `LEN`, `OLN`, `TRS`, `AMP` | oui | c'est la séquence |
  | division et réglages de l'arpège, progression comprise | oui | sans eux, la ligne ne sonne pas pareil |
  | notes tenues | non | les décalages sont en degrés : la ligne suit la note et la gamme du moment |
  | track | non | la séquence joue sur la track sélectionnée |
  | `RND` | non | remis à 0 au rappel, pour la ligne exacte |

- **Le rappel prend effet au début de la mesure suivante**, pad clignotant
  en attendant ; tout de suite, transport arrêté. Un autre pad frappé
  entre-temps remplace le rappel en attente.
- **Capture automatique** : juste avant de prendre effet, le rappel capture
  ce qui jouait, sauf si une capture existe déjà. DUPLICATE y ramène : une
  séquence non sauvée n'est donc pas perdue.
- **Sauver** écrase l'emplacement sans confirmation, comme la slice 14.
  Pad d'un emplacement vide : rien ne change.
- **LED, PATTERN tenu** : occupé faible, emplacement en cours (séquence
  intacte) plein, vide éteint, comme les presets.
- **PATTERN tenu, les pads n'éditent plus les pas.**
- **Fichier** `state/aseq-<projet>.json`, écrit à chaque sauvegarde, à
  ajouter aux fichiers échangés entre le Mac et le Pi (`state_sync.py`).

## Seconde voix (tranche 30.G)

Demandée le 2026-12-15 d'après la fiche KT25 (contrepoint). **Arbitré** :
la voix B est **déduite de la voix A**, ce n'est pas une seconde séquence à
écrire. Si A change, B change avec elle. Le reste est proposé.

Exemple : banque D (la# phrygien), la séquence joue sur la track 13, coups
aux pas 1, 4, 7, 11 et 13. Page `VOX`, `TRK` à 14, `DEC` à 2, `INT` à +7 :
la même ligne revient sur la 14, deux pas plus tard et une octave plus
haut, aux pas 3, 6, 9, 13 et 15. Les deux voix ne se rencontrent que sur
le 13. `RYT` passe à `TROU`, `NBR` à 5 : B quitte le canon et joue dans les
silences de A, aux pas 2, 6, 9, 12 et 15. SHIFT + NAVIGATE : à la mesure
suivante, la ligne passe sur la 14 et la réponse sur la 13.

### Réglages : la page `VOX`

Juste après `SEQ`, par BROWSE. Pad tenu ou non, elle règle la voix B.

| Encodeur | Valeurs | Départ | Effet |
|---|---|---|---|
| 1 `TRK` | `OFF`, 1 à 15 | `OFF` | track de B ; `OFF` = une seule voix |
| 2 `RYT` | `SUIT`, `TROU` | `SUIT` | B reprend les coups de A, ou joue là où A se tait ou tient |
| 3 `DEC` | 0 à 15 pas | 0 | retard de B sur A ; sans effet en `TROU` |
| 4 `MEL` | `SUIT`, `MIR` | `SUIT` | même ligne, ou miroir : un décalage de +2 devient -2 |
| 5 `INT` | -14 à +14 degrés | +7 | écart de registre ; +7 = une octave |
| 6 `NBR` | `TOUT`, 1 à 16 | `TOUT` | nombre de coups de B au plus |
| 7 `COR` | `OFF`, `ON` | `ON` | corrige les rencontres (cf. ci-dessous) |
| 8 `NIV` | 10 à 100 % | 70 % | vélocité de B par rapport à A |

La track 16 est exclue : son canal est celui de l'AUTO CHANNEL. B ne peut
pas prendre la track de A.

### Ce que joue B

- **`SUIT`** : B rejoue ce que A a joué `DEC` pas plus tôt : type, durée,
  vélocité, note de la source et décalage, accumulation et hasard compris.
  Le canon répète donc ce qu'on a entendu. Les `DEC` premiers pas sont
  muets : B entre d'elle-même après A.
- **`TROU`** : B joue sur les pas éteints de A, en notes `x` de durée
  `=`, y compris pendant que A tient une note longue. Sa
  hauteur part de la dernière note de la source, avec le décalage `OFS`
  **gardé sous le pas éteint**. Éteindre un pas le fait donc passer à
  l'autre voix. Un silence dû à `RND`, `PRB` ou `CND` n'est pas
  rempli.
- **`NBR`** répartit les coups de B au plus égal, avec la règle de `PLS`
  appliquée à ses coups possibles. Avec 11 silences et `NBR` à 5, le
  silence `j` (compté depuis 0) joue si `(j × 5) modulo 11 < 5`. Sans
  cette limite, B remplit tout et il n'y a plus de trous à entendre.
- **Hauteur** : source déplacée de `INT + décalage`, ou `INT - décalage`
  en `MIR`. Le miroir tourne autour de la note de la source ; le mouvement
  propre de l'arpège, lui, n'est pas retourné.

### Correction des rencontres

`COR` n'agit que si les deux voix attaquent au même pas. Elle déplace B au
degré le plus proche, vers le haut à égalité :

- **premier temps de la mesure** : vers l'octave ou la quinte ;
- **ailleurs** : une seconde ou une septième devient une tierce ou une
  sixte ; la quarte reste.

En phrygien, la seconde mineure est la couleur du mode : `COR` à `OFF`
pour la garder. Les autres règles de KT25 (trois tierces de suite au plus,
pas de quintes parallèles) ne sont pas garanties ; l'oreille tranche.

### Jouer à deux voix

- **Échanger les rôles : SHIFT + NAVIGATE.** À la mesure suivante, la ligne
  de A passe sur la track de B et inversement. **Chaque track garde son
  registre** : `INT` reste attaché à la track choisie par `TRK`, sinon la
  voix haute tomberait dans la bande de l'autre.
- **Faire entrer ou taire une voix** : MUTE + pad, comme d'habitude. C'est
  aussi le test de KT25 : une voix coupée, l'autre doit tenir seule.
- **Tracks fixées** : tant que B est active, les deux voix restent sur leur
  track. SELECT + pad ne change que la track réglée par les encodeurs p1 et
  p2 ; sans cela, choisir la 14 pour son filtre y enverrait aussi A.
- **Pads** : ils éditent toujours A. Un pas éteint où B joue prend la
  couleur de la track de B ; là où les deux jouent, A l'emporte.
- **Écran droit** : une seconde rangée, plus fine, montre les coups de B.
- **Sauvegarde** : les réglages de `VOX` suivent la session, la capture et
  la banque. Les tracks suivent la session et la capture, pas la banque.
  ERASE bref ne les touche pas.

**Préalable** : jouer les quatre premiers exercices de KT25 sur la DT2,
comme la fiche le demande. Ils diront quelles relations méritent leur
encodeur, avant de coder.

## Écrans

Maquette jouable, avec le son : [docs/maquette-aseq.html](docs/maquette-aseq.html),
à ouvrir dans un navigateur. **Elle fait foi pour les dessins** ; la
méthode est celle des vignettes de miss-track (`miss-track/SPEC.md`,
slice 11).

- **Au repos**, l'écran gauche montre le contexte (pattern, mutes, phrase,
  progression) et le droit la séquence sur toute sa largeur : 16 px par
  pas, hauteur selon le décalage, largeur selon la durée, part coupée en
  pointillé, limite de `LEN`, règle d'`OLN` en bas, voix B en traits fins.
- **Encodeur tourné** : les quatre dessins de son écran s'affichent
  pendant 2 secondes. L'autre écran ne change pas : régler `LEN` à gauche
  se voit sur la séquence à droite.
- **Pad ou PATTERN tenu** : les dessins restent affichés.
- **Case** : 64 px par encodeur, un dessin de 58 x 28, le nom et la valeur
  dessous. Bandeau du haut : durée du cycle complet et position dedans ;
  `CAPT` si une capture existe.

Quatre sortes de mouvement, chacune avec un sens :

| Mouvement | Sens | Exemple |
|---|---|---|
| curseur | la clock | une tête par boucle, `LEN` et `OLN` séparées |
| glissement, 150 ms environ | la main | `ROT` fait défiler les coups, `MIR` retourne la courbe |
| bloc qui grossit | la note jouée | attaque du pas en cours |
| barre qui se remplit | l'attente | retour de capture, rappel, échange des voix |

**Dépend de la slice 29.** Dessiner prend environ 10 ms sur le Pi et bloque
la lecture des pads ; une animation à 20 images par seconde rendrait cette
attente permanente. D'ici là, les écrans ne se redessinent qu'à un
réglage, et la lecture se suit aux pads.

## Place parmi les autres modes

| | `ARPG` + motif | `ASEQ` | `STEP` (slice 27) |
|---|---|---|---|
| Pour | jouer des notes sur un rythme tout prêt | fabriquer une ligne et la faire évoluer | poser des coups précis et leurs réglages |
| Pads | clavier | pas | pas |
| Hauteur | notes tenues | notes tenues + décalage en degrés | écrite dans chaque pas |
| Longueur | 1 à 16 pas, en YAML | 1 à 16 pas, deux boucles | 1, 2 ou 4 mesures |
| Tracks | une | une, ou deux avec la seconde voix | une grille par track |
| CC par pas | non | non | oui |

`ASEQ` et `STEP` partagent la disposition des pads, l'appui bref, le pad
tenu + encodeur, ERASE tenu + pad et DUPLICATE tenu + pads. Ce code est à écrire une fois, en
30.A et 30.B, pour servir aux deux.

**Deux écarts à régler dans la slice 27 avant de la coder** : `LEN` y
désigne la durée d'une note (proposé : `DUR`), et le blanc y signale un pas
verrouillé alors qu'ici il signale un accent.

**Boucle de gestes (slice 22)** : les gestes faits en `ASEQ` ne sont pas
enregistrés par REC ; une boucle déjà enregistrée continue de jouer.

## Réglages et sauvegarde

- **Session du projet** : pas, `LEN`, `OLN`, `TRS` et `AMP` sont gardés
  avec les réglages de l'arpège. `RND` repart à 0 et la capture est perdue.
- **Banque du projet** : `state/aseq-<projet>.json`.
- **`config/default.yaml`**, bloc `arp.seq` : bornes d'`OFS`, écart et part
  de silences de `RND`.

## Découpage

| Tranche | Contenu | Ce qu'on peut jouer à la fin |
|---|---|---|
| **30.A** | séquence pure et tests ; `ASEQ` sur NAVIGATE ; pads, LED ; `OFS`, `LEN`, `OLN`, `GATE`, `TRS`, `AMP` | la basse de la vidéo, et les deux boucles |
| **30.B** | `TYP`, `DUR`, `PRB`, `CND`, ERASE, copie d'un pas (DUPLICATE tenu), écran droit | accents, notes longues, ratchets |
| **30.C** | NAVIGATE tenu = clavier, copie par `MOT`, session | changer d'harmonie sans sortir, retrouver sa ligne |
| **30.D** | capture et retour (DUPLICATE bref), banque de 16 séquences | une ligne par morceau, casser et revenir |
| **30.E** | `PLS`, `ROT`, `RND` | chercher et varier |
| **30.F** | `ACC`, `MAX`, `MOD` | les montées ; après essai des précédentes |
| **30.G** | seconde voix : page `VOX`, échange des rôles | canon, hoquet, miroir ; après les exercices de KT25 |
| **30.H** | dessins animés de la maquette ; possible dès que la slice 29 est faite | lire la ligne et les réglages d'un coup d'oeil |

La 30.A prépare la 30.G : elle garde les 16 derniers pas joués par A
(type, durée, note de la source, décalage, vélocité), dont le canon a besoin.

### Critères de fin

DT2 lancée à 160 BPM, un pad tenu en `ARPG`, puis NAVIGATE :

- **30.A** : la note tourne en 1/16 ; deux pas éteints se taisent au tour
  suivant et reviennent à l'identique ; un pas à +2 joue deux degrés plus
  haut dans la gamme ; `LEN` à 10 tourne contre le kick sans dérive sur 16
  mesures ; `LEN` 16 et `OLN` 5 se répètent après 5 mesures, pas avant ;
  aucune note bloquée.
- **30.A**, suite : `AMP` à 0 tient une seule note, à 100 rend la ligne ;
  une progression choisie en `ARPG` déplace la ligne à chaque accord.
- **30.B** : `CND` à `2:4` joue un tour sur quatre ; un `X` et un `r` s'entendent ; `DUR` à 4 tient 4 pas, et
  rallumer un pas au milieu la coupe ; ERASE remet à plat ;
  DUPLICATE tenu, pas 1 puis 5, 9 et 13 : les quatre pas jouent pareil.
- **30.C** : NAVIGATE tenu + deux pads change les notes sans toucher à la
  séquence ; sortie, retour et redémarrage la rendent intacte.
- **30.D** : DUPLICATE ramène l'état capturé sur un premier temps ; une
  séquence sauvée, rappelée avec une autre note tenue, joue la même ligne
  transposée dans la gamme ; DUPLICATE après un rappel rend la séquence
  d'avant ; la banque survit à un redémarrage du Pi.
- **30.E** : `PLS` à 5 allume les pas 1, 5, 8, 11 et 14 ; `RND` monté puis
  remis à 0 rend la ligne exacte.
- **30.F** : un pas à `ACC` +1, `MAX` 7 monte sur 8 tours puis repart ;
  Start le remet à 0.
- **30.G** : l'exemple de la seconde voix donne les pas annoncés ; en
  `TROU`, aucune attaque commune ; chaque voix coupée laisse l'autre
  intacte ; l'échange tombe sur un premier temps, sans note bloquée ; les
  deux tracks s'enregistrent ensemble en LIVE REC.
- **Partout** : un tour capté en LIVE REC relit la même ligne.

## Questions ouvertes

1. **Flow** : des pas qui ne jouent que bouton tenu, et d'autres qui se
   taisent pendant ce temps. Un fill écrit d'avance, joué d'un geste.
   Retenu comme idée, sans tranche : il faut choisir un bouton, et décider
   comment marquer ces pas.
2. **Accent à la frappe** : poser un pas en frappant fort donnerait `X`.
   Plus rapide que `TYP`, mais un accent posé par erreur s'entend. Non
   retenu au départ.
3. **Changer de gamme en route**, et pas seulement d'accord : non prévu.
   La gamme vient de la banque ; le menu GAMME la change à la main.
4. **Silence et ordre des notes** : ici un silence ne consomme pas de
   note. Le comportement du Digitone n'est pas lisible dans la vidéo ; avec
   plusieurs notes tenues, la mélodie peut différer de la sienne.

## Hors périmètre

Plus de deux voix ; une voix B écrite à part, ou figée en séquence libre (à
revoir après essai de la 30.G) ; séquences nommées ou écrites dans la
config ; rappel automatique au changement de pattern de la DT2 (il
remplacerait la ligne en pleine transition, à revoir à l'usage) ; effacer
un emplacement depuis la MK2 ; plus de 16 pas ; `OFS` en demi-tons ; CC
verrouillés par pas (c'est `STEP`) ; copier une rangée ou toute la
séquence ; annuler / rétablir
(DUPLICATE en tient lieu) ; micro-timing ; changement de gamme dans une
progression ; glissé avant la slice 23.

## D'où viennent les idées

**EZBOT, « This Arpeggiator Technique Is YOUR Sequencer »** (Digitone,
2022), <https://www.youtube.com/watch?v=26xQvmHsAbg>. Un seul trig de 16
pas tient les notes, l'arpégiateur fait toute la ligne. Lu sur les images
de la page `ARPEGGIATOR` (2:12, 3:12, 3:20, 3:52, 4:16, 4:56) : une rangée
de 16 pas, chacun plus ou moins haut selon son décalage ; des pas qu'on
retire et qu'on remet ; une longueur de 1 à 16 réglée en jouant ; une note
ajoutée au trig enrichit la ligne sans toucher à la séquence. Le Digitone
décale en demi-tons, mr-brain en degrés.

**Manuel de l'OXI One MKII** (firmware 2.2.10, lu le 2026-12-15),
<https://docs.oxiinstruments.com/oxi-one-mkii-manual/> :

| Fonction de l'OXI | Ici | Différence |
|---|---|---|
| Domino (6.10), Matriceal (6.9) : couches de longueurs différentes | `LEN` et `OLN` | la mélodie avance à chaque pas, pas à chaque déclenchement |
| Euclidien (6.6) | `PLS`, `ROT` | n'allume ou n'éteint que des pas, garde types, durées et décalages |
| Random Perform (5.6) | `RND` | un seul réglage, pas 1 protégé |
| Snapshots (5.8) | DUPLICATE | un niveau, retour calé sur la mesure |
| Accumulator (6.13) | `ACC`, `MAX`, `MOD` | une borne au lieu de deux, sans `Clip` ni `Hold` |
| Flow (5.4) | question ouverte 1 | |

**Fiche KT25, contrepoint**
(`digitakt/kb/theorie/2-socle-harmonique-forme/07-kt-contrepoint.md`) :
seconde voix, avec son ordre de priorité : rythme complémentaire, puis
mouvement contraire, puis intervalles.

Écartés de l'OXI : Arranger, Multitrack et modulation (la DT2 les couvre),
Harmonizer (il fait suivre plusieurs séquenceurs ; ici les accords et les
progressions suffisent), Saga, Channel Multiplex.
