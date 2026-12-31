# Le séquenceur

L'arpégiateur joue les notes tenues sur un rythme tout prêt, choisi
dans une liste. Le séquenceur part des mêmes notes et laisse fabriquer
la ligne à la main : les 16 pads deviennent 16 pas qu'on allume, qu'on
éteint et qu'on règle un par un, pendant que ça joue. Le mode s'appelle
`ASEQ` et s'ouvre par SHIFT + PATTERN, depuis l'arpège. À ne pas
confondre avec le mode `SEQ` (« Le séquenceur SEQ »), où chaque pas
porte sa propre note, écrite à la main.

Son idée tient en deux boucles qui tournent ensemble. La première est
un **rythme** : quels pas jouent, avec quel accent, quelle durée. La
seconde est une **mélodie** : de combien de degrés de la gamme chaque
pas est déplacé par rapport à la note tenue. Chacune a sa longueur.
Tant que les deux longueurs sont égales, c'est une séquence ordinaire
de 16 pas ; dès qu'elles diffèrent, la mélodie glisse contre le rythme
et la ligne met plusieurs mesures à se répéter, sans qu'on ait écrit
plus de 16 pas. Par-dessus viennent de quoi varier sans rien perdre
(hasard, capture, banque de séquences) et une seconde voix déduite de
la première.

Cette note fait prendre le mode en main. Chaque règle, ses cas limites
et son statut sont dans `SEQUENCEUR.md`, qui fait foi.

À essayer : tout le mode est codé et couvert par des tests, mais n'a
pas encore été joué sur la machine. Plusieurs valeurs (hasard, grooves)
sont posées sans écoute.

Exemple : DT2 à 160 BPM, banque B en fa mineur harmonique, track 10.

1. **Poser.** En `ARPG`, maintien allumé, le pad fa est frappé : fa
   joue à chaque double croche. SHIFT + PATTERN : l'étiquette passe à
   `ASEQ`,
   les 16 pads montrent 16 pas allumés, la basse continue.
2. **Creuser.** Encodeur 2 `PLS` descendu à 5 : il reste cinq coups,
   aux pas 1, 5, 8, 11 et 14. Un appui bref sur le pad du pas 4 en
   ajoute un.
3. **Dessiner.** Pad du pas 5 tenu, encodeur 1 `OFS` monté de deux
   crans : ce pas joue lab, deux degrés au-dessus de fa.
4. **Décaler.** Encodeur 4 `OLEN` à 5 : le rythme tourne sur 16 pas, la
   mélodie sur 5. L'ensemble ne se répète qu'après 16 × 5 = 80 pas,
   soit 80 / 16 = 5 mesures, 5 × 1,5 = 7,5 s à 160 BPM.
5. **Casser, revenir.** DUPLICATE garde l'état. `RND` monte, des pas
   sautent, `LEN` tombe à 3 : c'est le break. DUPLICATE encore : à la
   mesure suivante la basse du point 4 est de retour, intacte.

![Pas 5 tenu, OFS monté à +2 : les 8 réglages du pas en bas, les cinq coups aux pads](img/19-pas.png)

## Le modèle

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
| source | la note de départ de chaque pas qui joue | l'arpège : pads tenus, `ORD`, `OCT`, `CHD`, `INV`, `PRG`, `BAR` |
| rythme | si le pas joue, son type, sa durée | pads, `TYP`, `DUR`, `LEN`, `PLS`, `ROT` |
| mélodie | de combien de degrés la note est déplacée | `OFS`, `OLEN`, `TRS`, `AMP`, `ACC` |

Avec un seul pad tenu, la source est une note fixe et toute la ligne
vient de la mélodie : c'est le cas de la basse. Avec un accord tenu, la
mélodie ornemente l'arpège.

Deux règles à garder en tête :

- **Un pas éteint ne consomme pas de note de la source**, comme un
  silence de motif.
- **La mélodie avance à chaque pas, même éteint.** Un pad garde donc
  toujours le même décalage, et éteindre un pas en jouant ne déplace
  pas la suite de la ligne.

## Entrer, sortir

| Geste | Effet |
|---|---|
| SHIFT + PATTERN, depuis tout mode | entre en `ASEQ` ; LED PATTERN pleine |
| PATTERN bref | sort vers `ARPG` ; les notes restent tenues, la séquence est gardée |
| PATTERN tenu | la config (`KEY`, `SCAL`, banque de séquences) |
| PAD MODE, SHIFT + PAD MODE, SCENE | sort vers `KEYS`, `SEQ`, le synthé ; la séquence continue en fond |
| DUPLICATE + PAD MODE, transport lancé | fige 8 mesures dans la `SEQ` de la track (« Le séquenceur SEQ ») |
| NAVIGATE tenu + pads | les pads redeviennent clavier : le premier remplace les notes, les suivants s'ajoutent |

- **Les notes sont toujours maintenues** en `ASEQ` : LED NOTE REPEAT
  allumée, le bouton seul est sans effet.
- **Entré sans note tenue**, le mode ne joue rien et l'écran droit
  affiche `NOTES ?`. NAVIGATE tenu + un pad règle le problème.
- **Transport arrêté**, rien ne joue, mais la séquence s'édite.

## Les pads

Pas 1 en haut à gauche, une rangée par temps :

| Rangée | Pads de la MK2 | Pas |
|---|---|---|
| haut | 13 14 15 16 | 1 2 3 4 |
| | 9 10 11 12 | 5 6 7 8 |
| | 5 6 7 8 | 9 10 11 12 |
| bas | 1 2 3 4 | 13 14 15 16 |

| Geste | Effet |
|---|---|
| appui bref (moins de 300 ms, sans encodeur) | allume ou éteint le pas, au relâché |
| pad tenu + encodeur | règle ce pas, son état ne change pas |
| ERASE tenu + pad | le pas revient à `x`, allumé, sans décalage |
| DUPLICATE tenu + pads | le premier pad frappé est copié sur les suivants |

| LED du pad | Pas |
|---|---|
| couleur de la track, pleine | allumé |
| blanc | accentué (`X`, `R`, `T`) |
| couleur de la track, faible | éteint |
| éteinte | au-delà de `LEN` |
| surbrillance | en cours de lecture |

Un pas éteint garde son type et ses décalages : rallumé, il revient à
l'identique.

## Les encodeurs : une seule règle

**Pad tenu : on règle ce pas. Aucun pad tenu : on règle la séquence.**

La page `SEQ` passe en tête des pages d'encodeurs tant que le mode est
actif ; BROWSE passe ensuite à `VOX`, puis aux pages de la track, qui
gardent leur rôle.

| Encodeur | Aucun pad tenu | Effet | Pad tenu | Effet |
|---|---|---|---|---|
| 1 | `LEN` | longueur du rythme, 1 à 16 | `OFS` | décalage, -14 à +14 degrés |
| 2 | `PLS` | nombre de coups, 0 à `LEN` | `TYP` | type : `x`, `X`, `r`, `R`, `t`, `T` |
| 3 | `ROT` | rotation du rythme | `DUR` | durée : `=`, 10 à 100 %, 2 à 16 pas |
| 4 | `OLEN` | longueur de la mélodie, `=` ou 1 à 16 | `ACC` | degrés ajoutés à chaque tour, -7 à +7 |
| 5 | `RND` | hasard, 0 à 100 % | `MAX` | borne de l'accumulation, 1 à 14 |
| 6 | `GATE` | durée des pas réglés sur `=` | `MOD` | à la borne : `WRAP` repart, `PEND` fait demi-tour |
| 7 | `TRS` | transposition, -7 à +7 degrés | `PRB` | chance de jouer, 0 à 100 % |
| 8 | `AMP` | ampleur de la mélodie, 0 à 200 % | `CND` | un tour sur n, de `1:1` à `4:4` |

Plusieurs pads tenus reçoivent la même valeur. `GATE` est celui de
l'arpège.

![Au repos : page SEQ en bas, la séquence sur l'écran droit, la règle d'OLEN à 5 sous les pas](img/19-sequence.png)

## Le rythme

- **`LEN`** : raccourcir cache les pas en trop, rallonger les fait
  revenir tels quels. À 10, la ligne tourne contre la mesure.
- **`PLS`** répartit ses coups au plus égal dans `LEN` (rythme
  euclidien). 5 coups sur 16 : pas 1, 5, 8, 11, 14, soit des écarts de
  4, 3, 3, 3, 3 = 16 pas. Seul l'état allumé ou éteint change.
- **`ROT`** fait tourner les pas allumés d'un cran par valeur. Types et
  décalages ne bougent pas : les accents restent calés sur le temps.
- **`DUR`** d'un pas : `=` suit le `GATE` général ; en %, une part du
  pas ; en pas, une note longue. Pas 7 à `DUR` 4 : la note tient
  jusqu'à l'attaque du pas 11. La note suivante coupe toujours la
  précédente.
- **`PRB`** tire au sort à chaque passage. **`CND`** `a:b` fait jouer
  le pas au tour `a` de chaque groupe de `b` tours : avec des
  conditions sur 4, 16 pas écrivent une phrase de 4 mesures.

Piège : tourner `PLS` redessine le rythme. Un rythme posé à la main est
perdu dans son dessin (pas dans ses types ni ses décalages). DUPLICATE
avant de chercher le protège.

## La mélodie

- **`OFS`** déplace le pas en degrés de la gamme de la banque, pas en
  demi-tons : aucune fausse note.
- **`OLEN`** vaut `=` au départ : la mélodie suit `LEN`, chaque pad a
  son décalage. De 1 à 16, elle boucle à part, et la ligne revient à
  son point de départ après le plus petit multiple commun des deux
  longueurs :

  | `LEN` | `OLEN` | Pas | Mesures en 1/16 |
  |---|---|---|---|
  | 16 | 5 | 80 | 80 / 16 = 5 |
  | 16 | 3 | 48 | 48 / 16 = 3 |
  | 16 | 12 | 48 | 48 / 16 = 3 |
  | 12 | 8 | 24 | 24 / 16 = 1,5 |

- **Avec `OLEN` différent de `=`, plusieurs pads partagent un
  décalage.** `OLEN` à 5 : le pad du pas 8 règle le décalage
  (8 - 1) modulo 5 + 1 = 3, celui des pas 3 et 13 aussi. L'écran le
  dit : `STEP 8  OFS3 +2`.
- **`TRS`** déplace toute la ligne dans la gamme.
- **`AMP`** multiplie les décalages : à 0 % la ligne tient sur une
  note, à 100 % elle est telle qu'écrite, à 200 % les écarts doublent.
  Partir de 0 et ouvrir est un geste de montée, comme un filtre.
- **`ACC`** fait monter ou descendre un pas d'autant de degrés à chaque
  tour, jusqu'à `MAX`. Pas 13, `ACC` +1, `MAX` 7, `LEN` 16 : ce pas
  prend 8 valeurs, de 0 à +7, donc une montée de 8 mesures pendant que
  le reste de la basse ne bouge pas.

## Harmonie : PATTERN tenu

PATTERN tenu, les encodeurs règlent la source, comme en `ARPG`, à deux
cases près :

| Encodeur | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| | `ORD` | `OCT` | `KEY` | `SCAL` | `INV` | `CHD` | `PRG` | `BAR` |

- **`KEY`** change la tonalité (les 12, au plus près de celle de la
  banque), **`SCAL`** la gamme (les 14 de la config, les mêmes que le
  menu GAMME). L'effet vient au début de la mesure suivante ; la valeur
  clignote en attendant.
- **Celle de la banque reste visible** : valeur en vidéo inverse quand
  c'est elle, `BANK Bb PHRG` à l'écran dès qu'on s'en écarte.
- **PATTERN tenu + ERASE** : retour à la tonalité et à la gamme de la
  banque. Un changement de banque les rend aussi.
- **`MOT`** passe sous SHIFT (PATTERN et SHIFT tenus, encodeur 4) et
  copie le motif choisi dans le rythme : allumés, types, durées,
  longueur. Les décalages restent.
- **`PRG` et `BAR`** sont ceux de l'arpège : la ligne entière suit la
  progression. `1637` avec `BAR` à 2 : 4 × 2 = 8 mesures sans
  répétition (« L'arpégiateur »).

Piège : les autres tracks de la DT2 ne changent pas de tonalité. Un
stab en la# phrygien frottera contre une ligne passée en fa.

## Varier sans rien perdre

| Geste | Nom | Effet |
|---|---|---|
| encodeur 5 | `RND` | hasard à chaque passage, rien n'est écrit dans la séquence |
| PATTERN tenu + NOTE REPEAT | `RAND` | écrit une nouvelle séquence au hasard, à la mesure suivante |
| PATTERN + SHIFT tenus + NOTE REPEAT | `PREV` | ramène la ligne précédente ; les 16 dernières sont gardées |
| DUPLICATE bref | `SNAP` | garde l'état ; LED allumée |
| DUPLICATE bref, de nouveau | `RECALL` | rend cet état au début de la mesure suivante |
| SHIFT + DUPLICATE | | oublie la capture, garde ce qu'on a trouvé |
| ERASE bref | | des notes dans l'arpège : les vide (`ARP CLEAR`), la séquence reste ; sinon remet la séquence à plat : 16 pas `x`, aucun décalage |

- **`RND`** à 40 : 40 % des notes sont déplacées de 1 ou 2 degrés, et
  40 × 25 / 100 = 10 % des pas se taisent. **Le pas 1 n'est jamais
  touché** : il garde l'ancrage contre le kick.
- **`RAND`** ne tire pas 16 pas indépendants : une cellule de 4 ou
  8 pas, répétée avec quelques variations, le pas 1 toujours allumé,
  accentué et sur la note tenue. Ne pas confondre avec `RND`, qui ne
  change rien à ce qui est écrit.
- **La capture** contient la séquence, les notes tenues, la division et
  les réglages de l'arpège ; pas les réglages de la track, que la DT2 a
  déjà reçus. Un seul niveau, perdu à l'extinction.

## La banque de séquences

PATTERN tenu, les 16 pads sont une banque, comme les presets de
l'arpège, mais **propre au projet**.

| Geste, PATTERN tenu | Effet |
|---|---|
| pad n | rappelle la séquence n au début de la mesure suivante |
| SHIFT + pad n | sauve la séquence en cours dans l'emplacement n, sans confirmation |

- **Une séquence ne contient ni les notes tenues, ni la tonalité, ni
  la track** : les décalages étant en degrés, la ligne suit la note et
  la gamme du moment. Sauvée en fa mineur harmonique, elle se rejoue
  telle quelle en la# phrygien.
- La ligne remplacée par un rappel rejoint celles de `PREV` : une
  séquence non sauvée n'est pas perdue.
- PATTERN tenu, les pads n'éditent plus les pas.

## La seconde voix : page `VOX`

Une seconde voix, B, peut répondre à la ligne sur une autre track. Elle
n'est pas écrite : elle est **déduite de la première**, A. Si A change,
B change avec elle.

| Encodeur | Valeurs | Départ | Effet |
|---|---|---|---|
| 1 `TRK` | `OFF`, 1 à 15 | `OFF` | track de B ; SHIFT tenu : track de A |
| 2 `RHY` | `FOLW`, `GAPS`, `HALF`, `EUCL`, `ACNT`, `CALL` | `FOLW` | rythme de B |
| 3 `DLY` | 0 à 15 pas | 0 | retard de B sur A |
| 4 `MEL` | `FOLW`, `MIRR`, `REVR`, `PEDL`, `CHRD`, `LAST` | `FOLW` | mélodie de B |
| 5 `INT` | -14 à +14 degrés | +7 | écart de registre ; +7 = une octave |
| 6 `HITS` | `ALL`, 1 à 16 | `ALL` | nombre de coups de B au plus |
| 7 `COR` | `OFF`, `ON` | `ON` | corrige les rencontres dissonantes |
| 8 `VEL` | 10 à 100 % | 70 % | vélocité de B par rapport à A |

| `RHY` | B joue |
|---|---|
| `FOLW` | les coups de A, `DLY` pas plus tard : un canon |
| `GAPS` | dans les silences de A |
| `HALF` | la ligne de A deux fois plus lentement |
| `EUCL` | `HITS` coups répartis, sans regarder A |
| `ACNT` | seulement les accents de A |
| `CALL` | un tour sur deux, à la place de A |

| `MEL` | Hauteur de B, avant `INT` |
|---|---|
| `FOLW` | celle de A |
| `MIRR` | le miroir : A monte, B descend |
| `REVR` | la mélodie de A lue à l'envers |
| `PEDL` | une seule note, celle de la source |
| `CHRD` | la note de l'accord la plus proche de A |
| `LAST` | la dernière note entendue de A |

Les 6 rythmes et les 6 mélodies se combinent : 6 × 6 = 36 relations.

- **SHIFT + NAVIGATE** échange les deux voix à la mesure suivante.
- **Page `VOX`, les pads montrent B** : un appui bref coupe ou rend un
  coup de B ; ERASE bref rend tous les coups coupés.
- **Dès que B est active, les deux voix restent sur leur track.**
  SELECT + pad ne change plus que la track réglée par les encodeurs.
- La track 16 est exclue. Les tracks 13 et 14 jouent les deux parties
  du synthé quand elles sont en machine MIDI (« Le synthé »).
- MUTE + pad fait entrer ou taire une voix.

## Le temps : page `TIME`

Un appui bref sur SWING ouvre la page `TIME` ; SWING tenu + encodeur
maître garde son rôle.

| Encodeur | Valeurs | Départ | Effet |
|---|---|---|---|
| 1 `SWNG` | 50 à 75 % | 50 | le swing de la MK2 |
| 2 `GRV` | `OFF`, `TRIB`, `GALO`, `PUSH`, `DRAG`, `HUMN` | `OFF` | groove : décalage et vélocité de chaque quart de temps |
| 3 `AMT` | 0 à 100 % | 60 | dose du groove |
| 4 `SRC` | `OFF`, `RAND`, `SINE`, `RAMP` | `OFF` | ce qui déclenche un accident de rythme |
| 5 `HOLD` | 1/2, 1, 2, 4 mesures | 1 | durée de l'accident |
| 6 `EVRY` | 2, 4, 8, 16 mesures | 4 | il occupe la fin de chaque groupe de `EVRY` mesures |
| 7 `DEST` | `LEN`, `ROT`, `DIV`, `PLS`, `ANY` | `LEN` | ce qui change |
| 8 `DPTH` | 5 à 100 % | 60 | de combien |

Un accident est un changement passager : pendant `HOLD`, la boucle est
raccourcie (`SIG 7/16` à l'écran), décalée, densifiée ou jouée à une
autre division, puis la ligne repart de son pas 1 sur une barre de
mesure. Rien n'est écrit dans la séquence, et les mêmes mesures
redonnent les mêmes accidents.

## Ce qui est gardé

| Quoi | Où | Jusqu'à quand |
|---|---|---|
| pas, `LEN`, `OLEN`, `TRS`, `AMP`, `KEY`, `SCAL`, réglages de `VOX` | session du projet | d'un lancement à l'autre |
| les 16 séquences sauvées | `state/aseq-<projet>.json` | tant que le fichier existe |
| capture, lignes de `PREV` | mémoire | l'extinction |
| `RND` | nulle part | repart à 0 |

La DT2 reçoit des notes ordinaires : en LIVE REC, elle garde la ligne
entendue, tirages de `RND` compris (« Garder dans la DT2 »). Les gestes
faits en `ASEQ` ne sont pas enregistrés par la boucle de gestes ; une
boucle déjà enregistrée continue de jouer.

## Recettes

| But | Gestes |
|---|---|
| basse qui ne se répète pas avant 5 mesures | un pad tenu, `PLS` 5 ou 6, deux ou trois `OFS`, `OLEN` à 5 |
| break puis retour | DUPLICATE, `LEN` à 3 et `RND` haut, DUPLICATE |
| montée de 8 mesures | `ACC` +1 et `MAX` 7 sur un pas de fin de mesure |
| ouvrir la ligne comme un filtre | `AMP` de 0 à 100 % sur 16 mesures |
| question et réponse sur deux tracks | `VOX`, `TRK` sur une autre track, `RHY` `GAPS`, `HITS` 5 |
| chercher une ligne | `RAND` jusqu'à ce qu'une plaise, DUPLICATE, retouches aux pads |

Quoi vérifier : un pad posé en `ARPG` avec le maintien, SHIFT +
PATTERN : la
note continue et les 16 pads s'allument ; `PLS` à 5 allume les pas 1,
5, 8, 11 et 14 ; pad tenu + `OFS` change la hauteur de ce seul pas ;
`OLEN` à 5 fait entendre une ligne qui met 5 mesures à revenir ;
DUPLICATE, dégâts, DUPLICATE : la ligne revient à la barre de mesure ;
PATTERN bref rend l'arpège, notes toujours tenues.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `arp.seq.rnd_shift` | écart le plus grand d'une note déplacée par `RND`, en degrés | 1 à 7 | 2 |
| `arp.seq.rnd_rests` | part de silences de `RND`, en % de sa valeur | 0 à 100 | 25 |
