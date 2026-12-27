---
tags: [projet, spec, maschine, digitakt, sequenceur]
statut: draft
cree: 2026-12-15
---

# Séquenceur de mr-brain : le mode ASEQ

Note extraite de [SPEC.md](SPEC.md) (slice 30) et reprise en entier le
2026-12-15. Elle fait foi pour le mode `ASEQ` ; SPEC.md n'en garde qu'un
résumé et le statut. Les motifs, les accords et les progressions de
l'arpège sont décrits dans SPEC.md (« Arpégiateur : mode `ARPG` ») ; leurs
cadrages, slices 11 à 21, et ceux des slices citées plus bas (22, 27, 29,
32) sont dans [ARBITRAGES.md](ARBITRAGES.md).

**Les tranches 30.A à 30.E sont codées** (2026-12-24 et 2026-12-25,
v0.62.0, à essayer ; cf. « Découpage »). La 30.E est passée avant la 30.C
et la 30.D à la demande de l'utilisateur. Le préalable de la 30.G (jouer
les exercices de KT25 avant de coder) est levé par l'utilisateur le
2026-12-25 : tout se code dans l'ordre et s'ajuste à l'usage. La 30.G est
recadrée le 2026-12-25 : d'un bloc, avec les tracks 17 et 18 de
`miss-tables`, après la slice 33. Chaque règle est soit **arbitrée** (deux listes
ci-dessous), soit **proposée** (tout le reste), à confirmer avant ou
pendant le code. Les six propositions de la 30.A (pads, LED, page `SEQ`,
sorties, notes maintenues, silence qui ne consomme pas de note) ont été
présentées à l'utilisateur le 2026-12-24, qui a demandé de coder sans les
reprendre une à une : à valider à l'essai.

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
4. **Décaler les boucles.** Encodeur 4 `OLEN` à 5 : le rythme tourne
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
                           MÉLODIE, boucle de OLEN pas  |
                           décalage en degrés         --+
                           0 0 +2 0 -1
```

| Couche | Ce qu'elle décide | Où elle se règle |
|---|---|---|
| **Source** | la note de départ de chaque pas qui joue | l'arpège tel quel : pads tenus, `ORD`, `OCT`, `CHD`, `INV`, `PRG`, `BAR` |
| **Rythme** | si le pas joue, son type, sa durée | pads, `TYP`, `LEN`, `PLS`, `ROT` |
| **Mélodie** | de combien de degrés la note est déplacée | `OFS`, `OLEN`, puis `ACC` |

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
3. décalage = `OFS[n modulo OLEN]` multiplié par `AMP`, plus la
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
- **Six réglages de plus** : `GATE`, `TRS`, `AMP`, `PRB`, `CND` et `VEL`.
  Le type `?` quitte `TYP`, remplacé par `PRB`.
- **Écrans** : contexte à gauche et séquence à droite au repos, dessins
  pendant 2 secondes quand un encodeur tourne (cf. Écrans).
- **Une banque de 16 séquences par projet**, rappelées et sauvées par
  PATTERN tenu + pad, sans les notes tenues (cf. Banque de séquences).

## Noms à l'écran

**Arbitré le 2026-12-15 : des abréviations anglaises, 4 caractères au
plus**, pour les réglages, les valeurs et les messages. Les notes suivent
la notation anglaise en bémols (`Bb`, `F`), comme les écrans actuels. La note garde les noms français dans le
texte (la#, fa).

| Page | Noms |
|---|---|
| `SEQ` | `LEN` length, `PLS` pulses, `ROT` rotation, `OLEN` offset length, `RND` random (variation), `GATE`, `TRS` transpose, `AMP` amplitude |
| Pad tenu | `OFS` offset, `TYP` type, `DUR` duration, `ACC` accumulate, `MAX`, `MOD` mode, `PRB` probability, `CND` condition |
| PATTERN tenu | `ORD` order, `OCT` octaves, `KEY`, `SCAL` scale, `INV` inversion, `CHD` chord, `PRG` progression, `BAR` bars |
| `VOX` | `TRK` track, `RHY` rhythm, `DLY` delay, `MEL` melody, `INT` interval, `HITS`, `COR` correction, `VEL` velocity |
| Messages | `STEP`, `BAR`, `CYCLE`, `SNAP` snapshot, `RECALL`, `SWAP`, `RAND` random sequence, `PREV` previous, `SAVED`, `EMPTY` |

Durées : `4S` = 4 steps, `8B` = 8 bars.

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
| 4 | `OLEN` | longueur de la mélodie, `=` ou 1 à 16 | `ACC` | degrés ajoutés à chaque tour |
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
| PATTERN tenu | harmonie et config de l'arpège (cf. Tonalité et gamme) |
| PATTERN tenu + ERASE | tonalité et gamme reviennent à celles de la bank |
| PATTERN tenu + pad n | rappelle la séquence n (en `ARPG` : le preset d'arpège n) |
| PATTERN tenu, SHIFT + pad n | sauve la séquence en cours dans l'emplacement n |
| PATTERN tenu + NOTE REPEAT | `RAND` : fabrique une séquence (cf. Fabriquer une séquence) |
| PATTERN + SHIFT tenus + NOTE REPEAT | `PREV` : ligne précédente |
| PATTERN tenu + encodeur maître, ou entrée `DIV` du menu | division de 1/4 à 1/64, triolets compris, comme en `ARPG` : effet immédiat, la mesure ne bouge pas (aux boutons d'écran jusqu'à la v0.67.0) |
| ERASE bref | remet la séquence à plat : 16 pas `x`, aucun décalage, `OLEN` à `=`, `RND` et `TRS` à 0, `AMP` à 100 % |
| DUPLICATE bref | capture, puis retour (cf. Capturer et revenir) |
| DUPLICATE tenu + pads | copie un pas sur d'autres (cf. Copier un pas) |
| SHIFT + DUPLICATE | oublie la capture, garde l'état présent |
| SELECT + pad, MUTE + pad | inchangés : track n |

- Les notes sont toujours maintenues en `ASEQ` (LED NOTE REPEAT allumée,
  bouton sans effet seul). Entré sans note tenue, le mode ne joue rien et
  l'écran droit affiche `NOTES ?`.
- **Transport arrêté**, rien ne joue (slice 11), mais la séquence s'édite.
- **`MOT`** (PATTERN et SHIFT tenus, encodeur 4) copie le motif choisi dans le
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
- **`OLEN` différent de `=`** : le décalage `OFS` n'est pas copié, car il
  est partagé. Avec `OLEN` à 5, coller sur le pas 8 changerait aussi les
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

### Faire bouger le rythme : la page `TIME` (tranche 30.I)

Demandé le 2026-12-15 : du groove, et de temps en temps un changement de
signature rythmique. Geste proposé, à confirmer : appui bref sur SWING ;
SWING tenu + encodeur maître garde son rôle actuel. Codée le 2026-12-25,
cf. « État de la 30.I ».

| Encodeur | Valeurs | Départ | Effet |
|---|---|---|---|
| 1 `SWNG` | 50 à 75 % | 50 | swing du Pi, le même réglage que SWING + encodeur maître ; sans effet en triolets |
| 2 `GRV` groove | `OFF`, `TRIB`, `GALO`, `PUSH`, `DRAG`, `HUMN` | `OFF` | décalage et vélocité de chaque quart de temps ; `HUMN` tire au hasard |
| 3 `AMT` amount | 0 à 100 % | 60 | dose du groove |
| 4 `SRC` source | `OFF`, `RAND`, `SINE`, `RAMP` | `OFF` | ce qui pilote l'accident : hasard, LFO sinus (cycle de 8), montée en 4 marches |
| 5 `HOLD` | 1/2, 1, 2, 4 mesures | 1 | durée de l'accident |
| 6 `EVRY` every | 2, 4, 8, 16 mesures | 4 | il occupe la fin de chaque groupe de `EVRY` mesures |
| 7 `DEST` destination | `LEN`, `ROT`, `DIV`, `PLS`, `ANY` | `LEN` | ce qui change ; `ANY` : un des quatre à chaque fois |
| 8 `DPTH` depth | 5 à 100 % | 60 | de combien |

- **`LEN`** : la boucle est raccourcie à 14, 12, 10, 7, 6, 5 ou 3 pas, d'où
  `SIG 7/16` à l'écran. Plus `DPTH` est haut, plus elle est courte.
- **`ROT`** décale les coups, **`PLS`** en ajoute ou en retire (répartis
  régulièrement), **`DIV`** change de division (1/16T, 1/32, 1/8T...).
  Avec `SRC` à `RAND`, une accélération vers 1/32 ou plus rapide n'est
  gardée qu'une fois sur quatre ; sinon `DIV` prend 1/16T, ou une division
  plus lente si la ligne y est déjà. `SINE` et `RAMP` ne sont pas freinés.
- **Toujours rattrapé** : l'accident commence sur un pas 1 et finit sur une
  barre de mesure, où la ligne repart de son pas 1. Le temps, la progression
  d'accords et les pas écrits ne bougent pas. `SRC` à `OFF` rend la ligne.
- **Les deux voix** suivent l'accident ensemble.
- **Rejouable** : `RAND` dépend du numéro de mesure, pas d'un tirage à la
  volée ; les mêmes mesures redonnent les mêmes accidents.
- **À l'écran** : bandeau droit inversé avec `SIG 7/16`, `ROT +3`,
  `DIV 1/32` ou `PLS 9` tant que l'accident dure.
- **Sauvé** avec la capture et la banque ; gardé par `RAND` (la séquence).

Au codage : `GALO` et `PUSH` avancent des notes, ce que le Pi ne peut faire
qu'en calculant le pas à l'avance. Les valeurs des grooves sont posées sans
écoute sur la DT2.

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

- **`OLEN`** vaut `=` au départ : la mélodie suit `LEN`, chaque pad a son
  décalage. De 1 à 16, elle boucle à part.
- **Quel décalage règle un pad ?** Celui que le premier tour joue à ce
  pas : avec `OLEN` à 5, le pad du pas 8 règle le décalage
  `(8 - 1) modulo 5 + 1 = 3`, partagé avec les pas 3 et 13. L'écran le dit
  (`STEP 8  OFS3 +2`).
- **Retour au point de départ** après `ppcm(LEN, OLEN)` pas. Une mesure
  faisant 16 pas en 1/16 :

  | `LEN` | `OLEN` | Pas | Mesures |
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

### Tonalité et gamme

Demandé le 2026-12-15. Exemple : bank D en la# phrygien. PATTERN tenu,
encodeur 3 `KEY` sur `F`, encodeur 4 `SCAL` sur `HARM` : à la mesure
suivante, la même ligne joue en fa mineur harmonique. PATTERN tenu +
ERASE : retour au la# phrygien de la bank.

PATTERN tenu, en `ASEQ` :

| Encodeur | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| | `ORD` | `OCT` | **`KEY`** | **`SCAL`** | `INV` | `CHD` | `PRG` | `BAR` |

Seuls les encodeurs 3 et 4 diffèrent de l'`ARPG` : `GATE` est déjà sur la
page `SEQ`, et `MOT` passe sous SHIFT.

- **Celle de la bank reste toujours visible** :
  - bandeau droit : `BANK Bb PHRG` ;
  - `KEY` : un clavier, la tonalité choisie pleine, un repère sous celle de
    la bank ; `SCAL` : les 12 demi-tons, ceux de la gamme choisie en
    barres, ceux de la bank en repères dessous, ce qui montre les notes qui
    changent ;
  - **valeur en vidéo inverse quand c'est celle de la bank** ;
  - au repos, l'écran gauche affiche la tonalité et la gamme jouées, et
    ajoute `BANK Bb PHRG` en vidéo inverse dès qu'on s'en écarte.
- **Effet au début de la mesure suivante**, la valeur clignote en
  attendant : tourner l'encodeur ne fait pas entendre les gammes
  traversées. Tout de suite, transport arrêté.
- **`KEY`** : les 12 tonalités, au plus près de celle de la bank (de -5 à
  +6 demi-tons). Les notes tenues gardent leur degré et suivent.
- **`SCAL`** : les 14 gammes de `config/default.yaml`, en 4 lettres :
  `AEOL`, `PHRG`, `DORI`, `HARM`, `PHDM`, `PENT`, `LOCR`, `HUNG`, `DBLH`,
  `BLUE`, `HIRA`, `INSN`, `PELO`, `WHOL`. C'est le même réglage que le menu
  GAMME : le changer ici le change là, clavier compris. La tonalité, elle,
  est nouvelle dans mr-brain.
- **Changer de bank** (Program Change ou GROUP) rend la tonalité et la
  gamme de la nouvelle bank, comme le menu GAMME aujourd'hui.
- **Gammes de 5 ou 6 notes** (`PENT`, `HIRA`, `INSN`, `PELO`, `BLUE`,
  `WHOL`) : les décalages restent en degrés, donc la ligne s'étire, et
  `INT` à +7 dépasse l'octave.
- **Les autres tracks de la DT2 ne changent pas** : un stab ou une nappe en
  la# phrygien frottera contre une ligne en fa.
- **Sauvegarde** : session et capture. Pas la banque de séquences, dont les
  lignes suivent la gamme du moment.

### Progression d'accords

Exemple : banque D (la# phrygien), la# tenu. PATTERN tenu, encodeur 7 `PRG`
sur `1637`, encodeur 8 `BAR` sur 2 mesures : la même ligne passe sur la#,
fa#, do# puis sol#, soit 4 × 2 = 8 mesures sans répétition.

- **C'est celle de l'arpège** (slice 16), dans la source : rien à ajouter
  au moteur. La note de départ change d'accord, la ligne suit en degrés.
- **`BAR` va jusqu'à 8 mesures par accord** (demandé le 2026-12-15 ; 4 au
  plus dans le code actuel, à étendre en 30.A, pour l'`ARPG` aussi). Avec
  `1637` : 4 × 8 = 32 mesures, soit 32 × 1,5 = 48 s à 160 BPM.
- **La gamme ne change pas**, seul le point d'appui bouge. Aucune fausse
  note dans la ligne ; mais un stab ou une nappe joués par la DT2 ne
  suivent pas, et peuvent frotter.
- **Avec `OLEN`** : 1637 sur 8 mesures et `OLEN` à 5 (5 mesures) donnent un
  cycle de ppcm(8, 5) = 40 mesures, soit 40 × 1,5 = 60 s à 160 BPM.
- **Seconde voix** : en canon, B garde l'accord de la note qu'elle répète ;
  elle change donc d'accord `DLY` pas après A. En `GAPS`, elle suit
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
- **Elle appartient au pas de rythme**, pas au décalage partagé d'`OLEN`.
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

### Fabriquer une séquence : `RAND`

Demandé le 2026-12-15. Exemple : PATTERN tenu, NOTE REPEAT : à la mesure
suivante, une nouvelle ligne joue. NOTE REPEAT encore : une autre.
PATTERN et SHIFT tenus, NOTE REPEAT : retour à la précédente.

À ne pas confondre avec `RND`, qui fait varier la séquence sans l'écrire.
`RAND` **écrit** une séquence, qui s'édite ensuite comme les autres.

- **Tiré au hasard** : pas allumés, types, `OFS`, `DUR`, et parfois un
  `PRB`, un `CND` ou un ratchet ; `OLEN`.
- **Gardé** : toute la page `VOX` (tracks, rythme, coupures), les notes
  tenues, `KEY`, `SCAL`, la progression, `LEN`, `GATE`, `TRS`, `AMP`, `RND`
  et la division. La seconde voix suit donc la nouvelle ligne avec la même
  relation. `ACC` est remis à 0.
- **Un motif, pas 16 tirages** : une cellule de 4 ou 8 pas, son rythme
  réparti comme `PLS`, répétée avec quelques variations ; hauteurs surtout
  proches de la note tenue. C'est la répétition qui fait entendre une ligne.
- **Le pas 1** est toujours allumé, accentué et sur la note tenue.
- **Effet à la mesure suivante** ; un second appui avant la mesure remplace
  le tirage en attente. Transport arrêté, c'est immédiat.
- **`PREV` : PATTERN et SHIFT tenus + NOTE REPEAT** ramène la ligne
  précédente, retouches comprises, à la mesure suivante. Les 16 dernières
  sont gardées, en mémoire seulement.
- **La capture reste à la main** : `RAND` et `PREV` n'y touchent pas. Une
  ligne plaît : DUPLICATE la capture, on continue de tirer, DUPLICATE y
  revient. (Corrigé à l'essai du 2026-12-15 : `RAND` posait d'abord une
  capture, et DUPLICATE ramenait toujours la ligne de départ.)
- Les proportions sont posées sans écoute, à régler dans `arp.seq`.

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
  | pas et tous leurs réglages, `LEN`, `OLEN`, `TRS`, `AMP` | oui | c'est la séquence |
  | division et réglages de l'arpège, progression comprise | oui | sans eux, la ligne ne sonne pas pareil |
  | notes tenues | non | les décalages sont en degrés : la ligne suit la note et la gamme du moment |
  | track | non | la séquence joue sur la track sélectionnée |
  | réglages et coupures de `VOX`, sans les tracks | oui | la seconde voix fait partie de la ligne |
  | tonalité et gamme | non | celles du moment, comme les notes tenues |
  | `RND` | non | remis à 0 au rappel, pour la ligne exacte |

- **Le rappel prend effet au début de la mesure suivante**, pad clignotant
  en attendant ; tout de suite, transport arrêté. Un autre pad frappé
  entre-temps remplace le rappel en attente.
- **Pas de capture automatique** : la ligne remplacée par un rappel rejoint
  celles de `PREV`, avec ses réglages d'arpège. Une séquence non sauvée
  n'est donc pas perdue, et DUPLICATE reste libre.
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

**Arbitré le 2026-12-25 (réponses de l'utilisateur)** :

- **La tranche se code d'un bloc** : les 8 encodeurs de `VOX`, les 6
  rythmes, les 6 mélodies, `COR`, l'échange et les pads de la page `VOX`.
- **Les deux voix peuvent jouer dans deux patchs de `miss-tables`** : les
  tracks 17 et 18 s'ajoutent au choix de `TRK` (slice 33 de
  [SPEC.md](SPEC.md)).
- **Ordre** : slice 9 de `miss-tables` (deux parties, un canal chacune),
  puis slice 33 (tracks 17 et 18), puis la 30.G.

Exemple : banque D (la# phrygien), la séquence joue sur la track 13, coups
aux pas 1, 4, 7, 11 et 13. Page `VOX`, `TRK` à 14, `DLY` à 2, `INT` à +7 :
la même ligne revient sur la 14, deux pas plus tard et une octave plus
haut, aux pas 3, 6, 9, 13 et 15. Les deux voix ne se rencontrent que sur
le 13. `RHY` passe à `GAPS`, `HITS` à 5 : B quitte le canon et joue dans les
silences de A, aux pas 2, 6, 9, 12 et 15. SHIFT + NAVIGATE : à la mesure
suivante, la ligne passe sur la 14 et la réponse sur la 13.

### Réglages : la page `VOX`

Juste après `SEQ`, par BROWSE. Pad tenu ou non, elle règle la voix B.

| Encodeur | Valeurs | Départ | Effet |
|---|---|---|---|
| 1 `TRK` | `OFF`, 1 à 15 | `OFF` | track de B ; `OFF` = une seule voix. **SHIFT tenu : track de A**, 1 à 15 |
| 2 `RHY` | `FOLW`, `GAPS`, `HALF`, `EUCL`, `ACNT`, `CALL` | `FOLW` | rythme de B (table ci-dessous) |
| 3 `DLY` | 0 à 15 pas | 0 | retard de B sur A ; sans effet en `GAPS` et `CALL` |
| 4 `MEL` | `FOLW`, `MIRR`, `REVR`, `PEDL`, `CHRD`, `LAST` | `FOLW` | mélodie de B (table plus bas) |
| 5 `INT` | -14 à +14 degrés | +7 | écart de registre ; +7 = une octave |
| 6 `HITS` | `ALL`, 1 à 16 | `ALL` | nombre de coups de B au plus |
| 7 `COR` | `OFF`, `ON` | `ON` | corrige les rencontres (cf. ci-dessous) |
| 8 `VEL` | 10 à 100 % | 70 % | vélocité de B par rapport à A |

**Les deux tracks se choisissent librement**, de 1 à 15 (demandé le
2026-12-15) ; 13 et 14 ne sont qu'un exemple, celui de la doctrine. Une
track ne peut pas porter les deux voix : l'encodeur saute celle de l'autre.
La 16 est exclue : son canal est celui de l'AUTO CHANNEL. Changer de track
pendant qu'une note sonne la coupe sur l'ancienne track.

**Le synthé se joue par les tracks 13 et 14** de la DT2, passées en
machine MIDI (slice 34 de `mr-brain`, arbitrage du 2026-12-28) : A sur
la 13 et B sur la 14 pour deux patchs de `miss-tables`. `S1` et `S2`
(tracks 17 et 18, arbitrées le 2026-12-25) sont retirées depuis la
v0.70.0 ; les mentions qui en restent plus bas dans ce fichier sont
celles du jour où elles ont été écrites.

### Ce que joue B

**Le rythme de B, `RHY`.** Avec la ligne de l'exemple (A aux pas 1, 4, 7, 11
et 13, `LEN` 16) :

| `RHY` | B joue | Exemple |
|---|---|---|
| `FOLW` (follow) | les coups de A, `DLY` pas plus tard | `DLY` 2 : 3, 6, 9, 13, 15 |
| `GAPS` | dans les silences de A | `HITS` 5 : 2, 6, 9, 12, 15 |
| `HALF` (half speed) | la ligne de A deux fois plus lentement | 1, 7, 13, 21, 25 sur 32 pas |
| `EUCL` (euclidean) | `HITS` coups répartis dans `LEN`, sans regarder A | `HITS` 3, `DLY` 2 : 3, 9, 14 |
| `ACNT` (accents) | seulement les accents de A (`X`, `R`, `T`) | un accent au pas 1 : 1 |
| `CALL` (call and response) | un tour sur deux, à la place de A | A au tour 1, B au tour 2 |

- **`FOLW`** : B rejoue ce que A a joué `DLY` pas plus tôt : type, durée,
  vélocité, note de la source et décalage, accumulation et hasard compris.
  Le canon répète donc ce qu'on a entendu. Les `DLY` premiers pas sont
  muets : B entre d'elle-même après A.
- **`GAPS`** : B joue sur les pas éteints de A, en notes `x` de durée
  `=`, y compris pendant que A tient une note longue. Sa
  hauteur part de la dernière note de la source, avec le décalage `OFS`
  **gardé sous le pas éteint**. Éteindre un pas le fait donc passer à
  l'autre voix. Un silence dû à `RND`, `PRB` ou `CND` n'est pas
  rempli.
- **`HALF`** : augmentation de KT25. B relit la ligne écrite, donc sans
  `RND`, `PRB`, `CND` ni accumulation ; les durées en pas doublent aussi.
- **`EUCL`** : notes `x` de durée `=`, hauteur prise dans la mélodie au pas
  où B joue. Avec `HITS` à `ALL`, B joue tous les pas.
- **`ACNT`** : B double ou ponctue ; mêmes règles que `FOLW`.
- **`CALL`** : le seul rythme qui agit sur A. A se tait au second tour et B
  joue à sa place ce que A aurait joué : le motif change de voix. Un pas de
  A en `CND` `1:2` ne s'entend alors jamais chez B.

- **`HITS`** répartit les coups de B au plus égal, avec la règle de `PLS`
  appliquée à ses coups possibles. Avec 11 silences et `HITS` à 5, le
  silence `j` (compté depuis 0) joue si `(j × 5) modulo 11 < 5`. Sans
  cette limite, B remplit tout et il n'y a plus de trous à entendre.
**La mélodie de B, `MEL`.** Indépendante de `RHY` : 6 rythmes × 6 mélodies
= 36 relations. Avec une ligne de A en décalages 0, 0, +1, +4, +1 :

| `MEL` | Hauteur de B (avant `INT`) | Exemple |
|---|---|---|
| `FOLW` (follow) | celle de A | 0, 0, +1, +4, +1 |
| `MIRR` (mirror) | le miroir : A monte, B descend | 0, 0, -1, -4, -1 |
| `REVR` (reverse) | la mélodie de A lue à l'envers, de la fin d'`OLEN` au début | selon les `OFS` écrits |
| `PEDL` (pedal) | une seule note, celle de la source : B tient, A bouge | 0, 0, 0, 0, 0 |
| `CHRD` (chord) | la note de l'accord (degrés 1, 3, 5) la plus proche de A | 0, 0, 0, +4, 0 |
| `LAST` | la dernière note entendue de A, avant ce pas | la note d'avant |

- **Hauteur finale** : source + mélodie de B + `INT`. Le miroir tourne
  autour de la note de la source ; le mouvement propre de l'arpège n'est
  pas retourné.
- **`PEDL`** : mouvement oblique de KT25, le plus sûr à ce tempo. Il suit la
  progression d'accords.
- **`CHRD`** : à égalité de distance, la note du bas. Les degrés sont ceux
  de l'accord en cours de la progression.
- **`LAST`** : avec `GAPS`, B répète la note que A vient de jouer, un écho
  qui se loge dans les trous. Si les deux voix attaquent ensemble, c'est un
  retard (la note d'avant tenue contre la nouvelle) : `COR` à `OFF` pour
  l'entendre.

### Correction des rencontres

`COR` n'agit que si les deux voix attaquent au même pas. Elle déplace B au
degré le plus proche, vers le haut à égalité :

L'écart se mesure en demi-tons, il vaut donc dans toutes les gammes.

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
- **Faire entrer ou taire une voix** : MUTE + pad, comme d'habitude ; MUTE
  + `SYN 1` ou `SYN 2` pour une voix du synthé (slice 33). C'est
  aussi le test de KT25 : une voix coupée, l'autre doit tenir seule.
- **Tracks fixées** : avec une seule voix, A joue sur la track choisie par
  SELECT + pad, comme en `ARPG`. Dès que B est active, les deux voix restent
  sur leur track, réglée par `TRK` et SHIFT + `TRK`. SELECT + pad ne change que la track réglée par les encodeurs p1 et
  p2 ; sans cela, choisir la 14 pour son filtre y enverrait aussi A.
- **Pads : la page choisit la voix** (demandé le 2026-12-15). Page `SEQ`,
  ils éditent A ; un pas éteint où B joue prend la couleur de la track de B.
  Page `VOX`, ils montrent B, les pas de A restant faibles.
  - **Appui bref en `VOX`** : coupe ou rend ce coup de B. La coupure tient à
    la position du pad et reste quand A change ; en `HALF` et `CALL`, elle
    vaut pour les deux tours. Un pad sans coup de B est sans effet.
  - **Pad tenu en `VOX`** : les encodeurs règlent le pas de A d'où vient ce
    coup. En `GAPS` et `EUCL`, c'est le pas de même position.
  - **Lien montré** : pad tenu, les coups de B qui viennent de ce pas de A
    sont en surbrillance.
  - **ERASE bref en `VOX`** rend tous les coups coupés, sans toucher à A.
- **Écran droit** : une seconde rangée, plus fine, montre les coups de B.
- **Sauvegarde** : les réglages de `VOX` suivent la session, la capture et
  la banque. Les tracks suivent la session et la capture, pas la banque.
  Les coupures de B suivent ces réglages. ERASE bref en `SEQ` ne les
  touche pas.

**Préalable levé le 2026-12-25** : les quatre premiers exercices de KT25
ne sont plus demandés avant le code. Les relations se trient à l'usage.

**À construire en 30.G** (reporté de la 30.A) : la mémoire des 16
derniers pas joués par A (type, durée, note de la source, décalage,
vélocité), dont `FOLW`, `ACNT` et `LAST` ont besoin.

## Écrans

Maquette jouable, avec le son : [docs/maquette-aseq.html](docs/maquette-aseq.html),
à ouvrir dans un navigateur. **Elle fait foi pour les dessins** ; la
méthode est celle des vignettes de miss-track (`miss-track/SPEC.md`,
slice 11).

- **Au repos**, l'écran gauche montre le contexte (pattern, mutes, phrase,
  progression) et le droit la séquence sur toute sa largeur : 16 px par
  pas, hauteur selon le décalage, largeur selon la durée, part coupée en
  pointillé, limite de `LEN`, règle d'`OLEN` en bas, voix B en traits fins.
- **Encodeur tourné** : les quatre dessins de son écran s'affichent
  pendant 2 secondes. L'autre écran ne change pas : régler `LEN` à gauche
  se voit sur la séquence à droite.
- **Pad ou PATTERN tenu** : les dessins restent affichés.
- **Case** : 64 px par encodeur, un dessin de 58 x 28, le nom et la valeur
  dessous. Bandeau du haut : durée du cycle complet et position dedans ;
  `SNAP` si une capture existe.

Quatre sortes de mouvement, chacune avec un sens :

| Mouvement | Sens | Exemple |
|---|---|---|
| curseur | la clock | une tête par boucle, `LEN` et `OLEN` séparées |
| glissement, 150 ms environ | la main | `ROT` fait défiler les coups, `MIRR` retourne la courbe |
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

- **Session du projet** : pas, `LEN`, `OLEN`, `TRS`, `AMP`, `KEY` et `SCAL` sont gardés
  avec les réglages de l'arpège. `RND` repart à 0 et la capture est perdue.
- **Banque du projet** : `state/aseq-<projet>.json`.
- **`config/default.yaml`**, bloc `arp.seq` : bornes d'`OFS`, écart et part
  de silences de `RND`.

## Découpage

| Tranche | Contenu | Ce qu'on peut jouer à la fin |
|---|---|---|
| **30.A** | séquence pure et tests ; `ASEQ` sur NAVIGATE ; pads, LED ; `OFS`, `LEN`, `OLEN`, `GATE`, `TRS`, `AMP` ; `BAR` jusqu'à 8 mesures | la basse de la vidéo, et les deux boucles |
| **30.B** | `TYP`, `DUR`, `PRB`, `CND`, ERASE, copie d'un pas (DUPLICATE tenu), écran droit | accents, notes longues, ratchets |
| **30.C** | NAVIGATE tenu = clavier, `KEY` et `SCAL`, copie par `MOT`, session | changer d'harmonie sans sortir, retrouver sa ligne |
| **30.D** | capture et retour (DUPLICATE bref), banque de 16 séquences, `PREV` | une ligne par morceau, casser et revenir |
| **30.E** | `PLS`, `ROT`, `RND`, `RAND` | chercher et varier |
| **30.F** | `ACC`, `MAX`, `MOD` | les montées ; après essai des précédentes |
| **30.G** (codée le 2026-12-25) | seconde voix : page `VOX`, échange des rôles, d'un bloc | canon, hoquet, miroir, sur deux tracks de la DT2 ou deux patchs de `miss-tables` ; après la slice 33 |
| **30.I** (codée le 2026-12-25) | page `TIME` : groove et accidents de rythme ; après la 30.E | casser la boucle toutes les 4 ou 8 mesures |
| **30.H** | dessins animés de la maquette ; possible dès que la slice 29 est faite | lire la ligne et les réglages d'un coup d'oeil |

La 30.A prépare la 30.G : elle garde les 16 derniers pas joués par A
(type, durée, note de la source, décalage, vélocité), dont le canon a besoin.
*Non fait en 30.A (2026-12-24) : reporté à la 30.G, pour ne rien
construire d'avance.*

### État de la 30.A (codée le 2026-12-24, v0.58.0, à essayer)

`aseq.py` (séquence pure), mode dans `engine.py`, page `SEQ` dans
`render.py`. 20 tests, 378 verts. Jamais jouée à la main ni écoutée ;
s'essaie sans MK2 par `play --sim --synth` (slice 32 de SPEC.md).

Posé en codant, à confirmer ou retirer :

- **Écran** : la page `SEQ` s'écrit dans les cases de la config de
  l'arpège (nom et valeur), cases 2, 3 et 5 vides. Un pad tenu, la case
  1 montre son décalage (`OFS5 +2`). Les écrans de la maquette viennent
  en 30.B (écran droit) et 30.H.
- **`AMP`** par pas de 5 %. Un décalage qui tombe sur un demi-degré
  s'arrondit en s'éloignant de zéro (1,5 donne 2, -1,5 donne -2).
- **Note hors de 0-127** après décalage : ramenée par octaves, pas
  supprimée.
- **Pad encore tenu à l'entrée** (la note posée en `ARPG`) : son relâché
  ne bascule pas de pas. PATTERN tenu, les pads ne font rien (la banque
  de séquences vient en 30.D).
- **BROWSE** : de `SEQ` on arrive sur la page de track courante ; le
  tour des pages fini, on revient à `SEQ`, dans les deux sens.
- **Pas lu** : blanc, seulement transport lancé.
- **Entrée depuis `MPC` ou `KEYS`** : passe par `ARPG` (clavier), sans
  note : `NOTES ?` s'écrit dans le bandeau des messages, pas en grand à
  l'écran droit.
- **Rien n'est sauvé** : la séquence repart à plat à chaque lancement
  (session en 30.C). ERASE ne remet pas encore la séquence à plat (30.B).
- **Le motif de l'arpège (`MOT`) est ignoré en `ASEQ`** : le rythme de
  la séquence le remplace.

### État de la 30.B (codée le 2026-12-25, v0.59.0, à essayer)

`TYP`, `DUR`, `PRB`, `CND`, ERASE, copie d'un pas et écran droit, tels que
décrits plus haut. 14 tests, 392 verts. Jamais jouée à la main ni écoutée.

Posé en codant, à confirmer ou retirer :

- **Vélocité** : un pas `x` part à `arp.unaccented` % (70) de celle du
  pad, `X` à 100 %, comme dans les motifs. La ligne de la 30.A sonne donc
  un peu moins fort tant qu'aucun pas n'est accentué.
- **`PRB` ou `CND` perdu** : compté comme un silence, la source n'avance
  pas.
- **ERASE bref** remet aussi `LEN` à 16, et les `DUR`, `PRB`, `CND`. ERASE
  tenu + pad remet le décalage du pas à 0 même si `OLEN` le partage.
- **LED d'un accent** : blanc à mi-force, pour que le pas lu (blanc plein)
  reste visible dessus.
- **Écran droit** : la séquence occupe le bandeau (40 px), les cases des
  encodeurs restent dessous ; l'étiquette du mode, le tempo et la barre de
  phrase n'y sont plus en `ASEQ`, sauf compte à rebours ou annonce de
  banque. Pas soumis à `PRB` ou `CND` : dessiné en creux. Pas de tête de
  lecture (slice 29). La maquette donne tout l'écran à la séquence : ce
  sera la 30.H.
- **Pad tenu hors de la page `SEQ`** (v0.59.1) : les encodeurs règlent
  quand même son pas, et ses cases s'affichent ; relâché, la page de la
  track revient.
- **DUPLICATE bref** : sans effet d'ici la 30.D.
- **Note longue qui dépasse la boucle** : à l'écran, coupée à `LEN`.

### État de la 30.E (codée le 2026-12-25, v0.60.0, à essayer)

`PLS`, `ROT`, `RND`, `RAND` et `PREV`, tels que décrits plus haut. 7 tests,
399 verts. Jamais jouée à la main ni écoutée.

Posé en codant, à confirmer ou retirer :

- **`RND`** : un silence tiré par `RND` compte comme un silence écrit, la
  source n'avance pas. Tirage à la volée, non rejouable à l'identique.
- **`ROT`** affiche la rotation depuis le dernier `PLS`, de 0 à `LEN` - 1 ;
  `PLS` la remet à 0.
- **`RAND`** reprend les proportions de la maquette, en constantes dans
  `aseq.py` (pas encore dans `arp.seq`). `KEY`, `SCAL` et la page `VOX`
  n'existent pas encore : rien à garder de ce côté.
- **`PREV` sans ligne gardée** : `PREV EMPTY`. `PREV` ne garde pas la ligne
  qu'il remplace : pas de « rétablir ».
- **`PREV` après un rappel de banque** : viendra avec la 30.D.
- **Sans note tenue ou transport arrêté** : `RAND` et `PREV` agissent tout
  de suite.

### État de la 30.C (codée le 2026-12-25, v0.61.0, à essayer)

NAVIGATE tenu = clavier, `KEY` et `SCAL`, `MOT`, session, tels que décrits
plus haut. 11 tests. Jamais jouée à la main ni écoutée.

Posé en codant, à confirmer ou retirer :

- **NAVIGATE** : la sortie vers `ARPG` se fait au relâché, si l'appui a
  duré moins de 300 ms et qu'aucun pad n'a été frappé. L'appui qui entre
  dans le mode n'en sort pas. Transport arrêté, NAVIGATE tenu + pad joue
  la note sans la poser, comme en `ARPG`.
- **`KEY`** est gardé en demi-tons depuis la tonalité de la bank. Il vaut
  aussi pour le clavier (`KEYS`, NAVIGATE tenu). Sans projet, la tonalité
  de départ est do.
- **Notes tenues qui suivent** : même octave, même degré. Vers une gamme
  de 5 ou 6 notes, un degré au-delà du dernier est ramené au dernier.
- **`SCAL`** : la disposition chromatique n'est pas dans le choix. Le menu
  GAMME, lui, change tout de suite, ne déplace pas les notes tenues et
  annule un `SCAL` en attente.
- **PATTERN tenu + ERASE** : à la mesure suivante aussi, message
  `KEY SCAL BANK`. Sans projet : la tonalité seule.
- **La ligne se tait avant la mesure** (Stop, notes vidées) : ce qui
  attendait prend effet tout de suite.
- **Écrans** : clignotement à 2 Hz. Le bandeau gauche `F HARM` /
  `BANK Bb PHRG` ne s'affiche qu'en `ASEQ`. Les dessins de `KEY` et de
  `SCAL` et le `BANK` du bandeau droit viennent en 30.H.
- **`MOT`** : la copie est immédiate ; le motif choisi devient aussi celui
  de l'`ARPG` ; `OFF` ne copie rien. Les pas joués reprennent `PRB` 100 %
  (50 % pour un `?`), `CND` ne bouge pas.
- **Session** : ni le mode `ASEQ` ni les notes tenues ne sont repris. Un
  projet chargé sans session part d'une séquence à plat.
- **Abrégés des gammes** : champ `short` de `layouts` (`config/default.yaml`).

### État de la 30.D (codée le 2026-12-25, v0.62.0, à essayer)

Capture et retour, banque de 16 séquences, `PREV` après un rappel, tels
que décrits plus haut. 5 tests, 415 verts. Jamais jouée à la main ni
écoutée ; l'écriture de `state/aseq-<projet>.json` par `play` et son
échange avec le Pi n'ont pas été exécutés (fonctions testées à part).

Posé en codant, à confirmer ou retirer :

- **Messages** : `SNAP` (capture), `RECALL` (retour demandé), `SNAP OFF`
  (oubliée), `SEQ 03`, `SEQ 03 SAVED`, `SEQ 03 EMPTY`.
- **Capture** : elle garde aussi `RND`, `KEY` et `SCAL`. La ligne que le
  retour remplace n'est pas gardée pour `PREV`. Transport arrêté, les notes
  tenues ne sont pas rendues (l'arpège n'en tient aucune à l'arrêt).
  DUPLICATE est sans effet hors `ASEQ` ; la capture survit à une sortie du
  mode, pas à un changement de projet. `SNAP` ne s'écrit pas à l'écran
  (30.H) : la LED DUPLICATE le dit.
- **Clignotements** (pad d'un rappel, LED DUPLICATE) : au demi-temps.
- **Banque** : LED à la couleur des presets d'arpège (`leds.preset`). Sans
  projet, elle reste en mémoire. Un emplacement dont le motif ou la
  progression a quitté la config est écarté à la lecture.
- **`PREV`** rend les réglages d'arpège d'une ligne remplacée par un
  rappel, pas ceux d'une ligne remplacée par `RAND`.
- **Page `VOX`** : elle n'existe pas encore, rien à garder de ce côté.

### État de la 30.G (codée le 2026-12-25, v0.66.0, à essayer)

Toute la section « Seconde voix » est codée : page `VOX`, 6 rythmes, 6
mélodies, `COR`, `HITS`, `VEL`, échange par SHIFT + NAVIGATE, pads de la
page `VOX`, rangée de B sur l'écran droit, session, capture et banque.
Les règles sont dans `voice.py` (pur), la lecture dans `engine.py`
(`_vox_step`, après le pas de A). 30 tests, 469 verts. Rien n'a été joué
sur la MK2, sur la DT2 ni dans `miss-tables`.

Vérifié par les tests, sur la ligne de l'exemple (coups aux pas 1, 4, 7,
11 et 13) : canon `DLY` 2 aux pas 3, 6, 9, 13 et 15, une octave plus haut
sur la track de B ; `GAPS` à `HITS` 5 aux pas 2, 6, 9, 12 et 15, sans
attaque commune ; `HALF` aux pas 1, 7, 13, 21 et 25 sur 32 ; `EUCL` à
`HITS` 3, `DLY` 2 aux pas 3, 9 et 14 ; `CALL` un tour sur deux ; l'échange
au premier temps, chaque track dans son registre ; A sur `S1` et B sur
`S2`.

**Posé sans arbitrage, à valider à l'essai** :

- **`S1` et `S2` sautés sans le port `miss-tables`** : la proposition de
  la section est appliquée.
- **Entrée de B** : quand `TRK` quitte `OFF`, A reste sur la track choisie
  à ce moment (la 13 si c'est la 16). SHIFT + `TRK` avec B à `OFF` : sans
  effet, message `TRKA: TRK first`.
- **`HITS`** se compte sur la ligne écrite de A, pas sur ce qu'elle joue
  ce tour-là : un pas tu par `PRB` ne décale pas les autres coups de B.
- **`HALF`** : `DLY` s'y applique ; un ratchet de A y dure deux pas.
- **`EUCL`, `GAPS`, `HALF`** prennent la vélocité de la dernière note
  jouée par la source, atténuée comme un pas `x`.
- **`REVR`** lit le décalage, la transposition et l'accumulation du pas
  miroir dans `OLEN`.
- **`CHRD`** prend les degrés 1, 3 et 5 de la gamme comptés depuis la
  note de la source, pas ceux de l'accord de la progression.
- **`LAST`** reprend la note de A sans le registre de sa track, puis
  ajoute celui de la track de B. Avant la première note de A : B se tait.
- **`COR`** : sur le premier temps, B va au degré le plus proche qui
  donne une octave ou une quinte ; ailleurs, une seconde ou une septième
  va à la tierce ou la sixte la plus proche ; jusqu'à 7 degrés d'écart.
- **`DLY`** s'affiche `--` en `GAPS` et `CALL`, comme dans la maquette.
- **Coupures** : une par position de pad, 16 en tout ; elles restent
  quand `RHY` change.
- **Couleurs des pads** : coup coupé à la couleur de B affaiblie ; page
  `SEQ`, le pas éteint où B joue est à la couleur de B à mi-force.
- **Écran droit** : la rangée de B est en haut du bandeau (2 px, un point
  pour un coup coupé). Posée sans relire le dessin de la maquette : à
  comparer avec `docs/maquette-aseq.html`.
- **Échange annulé** : un second SHIFT + NAVIGATE avant la mesure retire
  l'échange en attente (`SWAP OFF`).
- **`RAND` en page `VOX`** (ajouté le 2026-12-25, v0.67.0, demande de
  l'utilisateur d'avoir du hasard sur les deux voix) : PATTERN tenu + NOTE
  REPEAT y tire la seconde voix (`RHY`, `DLY`, `MEL`, `INT`, `HITS`, `VEL`)
  au lieu de la ligne, tout de suite, coupures rendues. La ligne et `PREV`
  ne bougent pas ; pas de retour en arrière pour B.

**Non fait** : la boucle de gestes n'enregistre pas les encodeurs de
`VOX` ; le journal de session note les coups de B (`src` `vox`) mais pas
ses réglages.

### État de la 30.I (codée le 2026-12-25, v0.67.0, à essayer)

Toute la section « Faire bouger le rythme » est codée, sauf le bandeau
inversé (voir plus bas). Les règles sont dans `timing.py` (pur : réglages
`Time`, `feel` pour le groove, `accident` pour ce qui change), la lecture
dans `engine._arp_tick`. Le calcul est repris de la maquette, chiffre pour
chiffre. 22 tests, 491 verts. Rien n'a été joué sur la MK2, sur la DT2 ni
dans `miss-tables`.

Vérifié par les tests : `RAMP`, `LEN`, `DPTH` 100 % donne 12, 7, 5 puis 3
pas aux mesures 4, 8, 12 et 16 ; sur la ligne de l'exemple, la mesure 4
joue les pas 1, 4, 7, 11, 13 et 16, la mesure 5 repart du pas 1 ; `DIV`
passe une mesure de 16 à 24 coups puis revient ; `DRAG` à 100 % retarde le
deuxième quart de temps de 0,6 tick et le joue à 70 % ; `PUSH` l'avance de
0,48 tick ; la seconde voix suit l'accident.

**Posé sans arbitrage, à valider à l'essai** :

- **Ouverture** : appui bref sur SWING (question 5, codée comme proposée) ;
  un second appui bref revient à la page `SEQ`. SWING tenu + encodeur
  maître garde son rôle et n'ouvre pas la page. BROWSE depuis `TIME` se
  comporte comme depuis `SEQ`. La LED SWING est pleine tant que la page est
  ouverte. Hors `ASEQ`, l'appui bref ne fait rien.
- **Pads de la page `TIME`** : les 16 pas, comme en page `SEQ`.
- **Rangés dans la séquence** : les sept réglages (`GRV` à `DPTH`) sont un
  champ de la séquence. Ils suivent donc la session, la capture, la banque
  et `PREV`. `RAND` les garde. ERASE bref remet les pas à plat mais garde
  la page `TIME`. `SWNG` reste le swing du Pi, hors de la séquence.
- **Groove en `ASEQ` seulement** : l'`ARPG`, le note repeat et les pads
  joués à la main ne le reçoivent pas.
- **Avance de `GALO` et `PUSH`** : le pas est demandé à l'ordonnanceur à sa
  date avancée. L'avance la plus forte fait 0,72 tick, soit 11 ms à
  160 BPM (0,72 x 60 000 / (160 x 24)), sous les 20 ms de `play.horizon_ms`.
- **Vélocité du groove** : appliquée à la voix A. B la reçoit par ce
  qu'elle relit de A (`FOLW`, `ACNT`, `CALL`) ; en `EUCL`, `GAPS` et `HALF`
  elle garde sa vélocité propre. Le retard, lui, touche les deux voix.
- **`HUMN`** : tiré par rang de pas, donc rejouable comme `RAND`.
- **Compte des pas pendant l'accident** : depuis son pas 1, pour le
  rythme, la mélodie, `CND` et l'accumulation `ACC`. Après la barre de
  mesure, le compte reprend depuis le Start : avec `LEN` à 16 en 1/16 la
  ligne repart du pas 1, avec un `LEN` qui tourne contre la mesure elle
  reprend où elle en serait sans l'accident.
- **Seconde voix** : au début et à la fin d'un accident, B oublie les pas
  de A qu'elle gardait ; un canon se tait donc pendant ses `DLY` premiers
  pas de chaque côté.
- **Réglage changé pendant un accident** : la lecture reprend au premier
  pas de la grille du moment, sans note en double.
- **À l'écran** : une étiquette en vidéo inverse en haut à droite du
  bandeau droit (`SIG 7/16`, `ROT +3`, `DIV 1/32`, `PLS 9`). Le bandeau
  entier inversé et les dessins des encodeurs viennent en 30.H. Les pads
  montrent toujours les pas écrits, pas ceux que l'accident joue.

**Non fait** : la boucle de gestes n'enregistre pas les encodeurs de
`TIME` ; le journal de session ne note pas les accidents.

### État de la 30.F (codée le 2026-12-25, v0.63.0, à essayer)

`ACC`, `MAX` et `MOD` au pad tenu (encodeurs 4, 5 et 6), tels que décrits
plus haut. 5 tests, 420 verts. Jamais jouée à la main ni écoutée.

Posé en codant, à confirmer ou retirer :

- **Nombre de valeurs** : `MAX` divisé par `ACC`, partie entière, plus
  une (le 0). `ACC` -2, `MAX` 5 : 0, -2, -4, soit 5 / 2 = 2, plus 1 = 3
  valeurs ; la borne n'est atteinte que si `ACC` la divise. `MAX` plus
  petit que `ACC` : le pas ne bouge pas. C'est le calcul de la maquette.
- **`PEND`** : aller puis retour sans redoubler les bouts. `ACC` +1,
  `MAX` 2 : 0, 1, 2, 1, 0, 1, soit une période de 4 tours.
- **Ce qui la garde ou l'efface** : la copie d'un pas la copie ; ERASE
  tenu + pad et ERASE bref l'effacent (`MAX` revient à 7, `MOD` à
  `WRAP`) ; `RAND` rend une ligne sans accumulation ; `PLS`, `ROT` et
  `MOT` la laissent sur son pas ; `RND` s'y ajoute. Un pas éteint la
  garde, et le tour continue de compter sous lui.
- **Écran** : valeurs `+1`, `7`, `WRAP` dans les cases 4 à 6 du pad tenu.
  Au repos, l'écran droit dessine la ligne du premier tour : rien n'y
  signale un pas qui accumule (30.H).
- **Sortie de 0-127** : la note est ramenée par octaves, comme pour
  `OFS`.

### Critères de fin

DT2 lancée à 160 BPM, un pad tenu en `ARPG`, puis NAVIGATE :

- **30.A** : la note tourne en 1/16 ; deux pas éteints se taisent au tour
  suivant et reviennent à l'identique ; un pas à +2 joue deux degrés plus
  haut dans la gamme ; `LEN` à 10 tourne contre le kick sans dérive sur 16
  mesures ; `LEN` 16 et `OLEN` 5 se répètent après 5 mesures, pas avant ;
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
  transposée dans la gamme ; `PREV` après un rappel rend la séquence
  d'avant ; la banque survit à un redémarrage du Pi.
- **30.E** : `PLS` à 5 allume les pas 1, 5, 8, 11 et 14 ; `RND` monté puis
  remis à 0 rend la ligne exacte.
- **30.I** : `SRC` à `RAMP`, `DEST` à `LEN`, `DPTH` 100 % joue 12, 7, 5 puis
  3 pas sur les mesures 4, 8, 12 et 16, et le pas 1 retombe sur la mesure
  suivante ;
- **30.F** : un pas à `ACC` +1, `MAX` 7 monte sur 8 tours puis repart ;
  Start le remet à 0.
- **30.G** : l'exemple de la seconde voix donne les pas annoncés ; en
  `GAPS`, aucune attaque commune ; chaque voix coupée laisse l'autre
  intacte ; l'échange tombe sur un premier temps, sans note bloquée ; sur
  deux tracks de la DT2, elles s'enregistrent ensemble en LIVE REC ; A sur
  `S1` et B sur `S2`, chaque voix sonne dans son patch de `miss-tables`
  (rien ne les enregistre pour l'instant, cf. slice 33).
- **Partout** : un tour capté en LIVE REC relit la même ligne.

## Questions ouvertes

1. **Flow** : des pas qui ne jouent que bouton tenu, et d'autres qui se
   taisent pendant ce temps. Un fill écrit d'avance, joué d'un geste.
   Retenu comme idée, sans tranche : il faut choisir un bouton, et décider
   comment marquer ces pas.
2. **Accent à la frappe** : poser un pas en frappant fort donnerait `X`.
   Plus rapide que `TYP`, mais un accent posé par erreur s'entend. Non
   retenu au départ.
3. **Changer de gamme tout seul dans une progression** : non prévu ; `KEY`
   et `SCAL` le font à la main.
4. **Silence et ordre des notes** : ici un silence ne consomme pas de
   note. Le comportement du Digitone n'est pas lisible dans la vidéo ; avec
   plusieurs notes tenues, la mélodie peut différer de la sienne.
5. **Page `TIME`** : appui bref sur SWING pour l'ouvrir ? Codé ainsi en
   30.I, à confirmer à l'essai.

## Hors périmètre

Plus de deux voix ; une voix B écrite à part, ou figée en séquence libre (à
revoir après essai de la 30.G) ; séquences nommées ou écrites dans la
config ; rappel automatique au changement de pattern de la DT2 (il
remplacerait la ligne en pleine transition, à revoir à l'usage) ; effacer
un emplacement depuis la MK2 ; plus de 16 pas (levé le 2026-12-26 :
jusqu'à 8 pages de 16 pas et un multiplicateur de résolution, par track,
à cadrer, cf. ARBITRAGES.md, « Idées consignées le 2026-12-26 ») ; `OFS`
en demi-tons ; CC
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
| Domino (6.10), Matriceal (6.9) : couches de longueurs différentes | `LEN` et `OLEN` | la mélodie avance à chaque pas, pas à chaque déclenchement |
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
