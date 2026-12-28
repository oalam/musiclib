---
tags: [digitakt, kb, theorie, kt]
theme: Contrepoint
lot: 2
ordre: 25
styles: [tribe, acidcore, techno]
statut: draft
updated: 2026-12-14
---

# KT25 — Contrepoint : deux lignes qui tiennent chacune seule

**En une phrase** : l'appel et réponse alterne (une voix parle, l'autre
répond dans le trou), le contrepoint superpose : deux lignes jouent en même
temps et restent chacune une phrase lisible ; à 160 BPM, on y arrive par le
rythme complémentaire d'abord, par le mouvement contraire ensuite, et par
le choix des intervalles en dernier.

## Signature

Pas de mesure `rhythm_signature` : la passe ne voit ni les hauteurs ni les
voix. Colonne « Mesuré » à remplir à l'écoute des références.

| Élément | Théorique | Mesuré | Lecture |
|---|---|---|---|
| Voix | 2 voix mobiles (10 contre 14, ou 13 contre 14) + le grave fixe (1, 2, 9) | à écouter | au-delà de deux voix mobiles, l'oreille ne suit plus à ce tempo |
| Écart de registre | une octave au moins entre les deux voix | bandes de la doctrine §1 : 13 = 100-800 Hz, 14 = 800 Hz-8 kHz | plus près, les deux lignes fusionnent en une seule |
| Rythme | `x..x..x...x.x...` contre `..x..x..x.x...x.` | à écouter | quand une voix bouge, l'autre tient ou se tait |
| Canon | même ligne décalée de 2 à 4 pas | à écouter | la réponse est entendue comme une seconde voix, pas comme un delay, si elle est transposée |
| Polymétrie | 16 pas contre 12 : ppcm(16, 12) = 48 pas = 3 mesures | fiche polymétrie | les voix se retrouvent toutes les 3 mesures, soit 3 × 4 × 60 / 160 = 4,5 s à 160 BPM |

## Vocabulaire

- **Contrepoint** : plusieurs voix en même temps, d'égale importance ;
  l'oreille suit la musique à l'horizontale (Zygel).
- **Contre-voix** : l'entre-deux, une voix principale et une seconde ligne
  moins importante mais audible ; c'est la cible réaliste en live.
- **Canon** : la même ligne reprise par une autre voix, en décalé.
- **Mouvement contraire / parallèle / oblique** : les voix vont en sens
  opposé, dans le même sens, ou l'une tient pendant que l'autre bouge.
- **Consonance parfaite** : unisson, quinte, octave ; stable, sert aux
  appuis.
- **Consonance imparfaite** : tierce, sixte ; sert au trajet entre deux
  appuis.
- **Dissonance** : seconde, septième (et le triton comme saut mélodique).
- **Augmentation / diminution** : la même ligne deux fois plus lente ou
  deux fois plus rapide.
- **Miroir** (inversion) : la ligne retournée autour d'une note pivot, ce
  qui monte descend.
- **Première espèce** : note contre note, les deux voix avancent au même
  rythme (Fux) ; les espèces suivantes libèrent le rythme.

## Pourquoi ça marche

**Concret d'abord : huit notes en la# phrygien** (banque D-AVIRUS ; gamme
la#, si, do#, ré#, fa, fa#, sol#). Ligne donnée sur la 10, contre-voix sur
la 14, une octave au-dessus au départ.

| Pas | Ligne (10) | Contre-voix (14) | Demi-tons | Intervalle | Mouvement |
|---|---|---|---|---|---|
| 1 | la#3 | la#4 | 12 | octave | départ |
| 2 | do#4 | sol#4 | 7 | quinte | contraire |
| 3 | ré#4 | fa#4 | 3 | tierce | contraire |
| 4 | fa4 | sol#4 | 3 | tierce | parallèle |
| 5 | ré#4 | fa#4 | 3 | tierce | parallèle |
| 6 | do#4 | la#4 | 9 | sixte | contraire |
| 7 | si3 | sol#4 | 9 | sixte | parallèle |
| 8 | la#3 | la#4 | 12 | octave | contraire |

Ce que l'exemple respecte : octave au départ et à l'arrivée, quinte et
octave atteintes par mouvement contraire, trois tierces de suite et pas
quatre, tierces et sixtes pour le trajet, contre-voix par degrés voisins
avec un seul saut (fa#4 vers la#4).

**Les règles à garder** (Fabre, d'après Fux) :

1. **Mouvement contraire d'abord.** Quand la ligne monte, la contre-voix
   descend. Le parallèle est permis, pas par défaut.
2. **Pas plus de trois tierces ou trois sixtes de suite.** À la quatrième,
   la seconde voix n'est plus qu'une réplique de la première.
3. **Pas de quintes ni d'octaves consécutives**, ni atteintes par
   mouvement parallèle. Deux voix à la quinte qui bougent ensemble
   fusionnent en un seul timbre : c'est un stab épais, pas deux lignes.
4. **Parfaites aux appuis, imparfaites en chemin.** Unisson, quinte ou
   octave sur le 1 et en fin de phrase ; tierces et sixtes entre les deux.
5. **Ligne par degrés voisins.** Sauts de tierce, quarte, quinte, sixte
   mineure, octave ; après un grand saut, repartir dans l'autre sens.
6. **Penser en intervalles au-dessus de l'autre voix**, pas en accords :
   « tierce ou sixte au-dessus de la note de la ligne ».

**Les règles à laisser** dans ce terrain :

- *Pas de note répétée* : une ligne acide vit de notes répétées, avec
  accent et slide (KT11). Fux lui-même en écrit.
- *Seconde et triton interdits* : en phrygien, la seconde mineure (si sur
  la#) est la couleur du mode, le triton aussi (KT7). À garder comme
  tension voulue, hors des temps forts.
- *Quarte exclue contre la basse* : la kickbass tient la fondamentale,
  la finesse ne s'entend pas.

**Le rythme, que la première espèce ne traite pas.** Note contre note, les
deux voix avancent ensemble ; à 160 BPM c'est pourtant le rythme
complémentaire qui fait entendre deux voix. Trois moyens (Zygel) : la même
chose en décalé (canon), une voix rapide contre une voix lente, deux
mélodies différentes. Et un quatrième, le pont avec l'appel et réponse de
KT9 : **le motif qui change de voix**, pendant que l'autre tient une figure
plus lente, puis les rôles s'échangent (inventions à deux voix de Bach).

**Le test.** Muter une voix : l'autre doit rester une phrase qui tient
seule. Sinon c'est un accompagnement.

## Sur la DT2

Grille de la [[../../../doctrine]] §1 : la 10 (séquence / lead) porte la
ligne, la 13 (Id2) et la 14 (Id3, « en dialogue avec Id2 ») les
contre-voix ; 7 et 8 font la même chose côté rythmique. `NEI` regarde la
track précédente : la 14 regarde la 13, la 8 regarde la 7. Gestes :
[[../../fiches/2-patterns/01-enregistrement-quantize]] (décaler une track),
[[../../fiches/1-cadre/03-copier-coller]],
[[../../fiches/2-patterns/07-polymetrie]],
[[../../fiches/3-sons-transitions/08-fill-conditions]],
[[../../fiches/2-patterns/06-keyboard-gammes]].

1. **Canon décalé (10 min).** Écrire une ligne de 16 pas sur la 13. La
   copier sur la 14, la décaler de 3 pas (`[FUNC] + [RIGHT]` trois fois en
   GRID), monter ses notes d'une octave. Écouter, puis remplacer l'octave
   par la sixte dans la gamme sur trois notes de suite au plus. Muter la
   13 : la 14 doit tenir seule.
2. **Polymétrie 16 contre 12 (5 min).** Même ligne sur la 13 et la 14,
   la 14 en 12 pas. Laisser tourner 3 mesures (48 pas) et repérer le
   retour à l'unisson. Variante : 16 contre 14, ppcm = 112 pas = 7 mesures
   (table de la fiche polymétrie).
3. **Motif échangé (10 min).** Motif rapide (doubles croches, 4 à 6 notes)
   et figure lente (2 notes tenues). Tour impair : motif sur la 13 en
   `1:2`, figure lente sur la 14 en `1:2`. Tour pair : l'inverse, en
   `2:2`. Les deux tracks portent donc chacune deux jeux de trigs.
4. **Contre-voix à la main (10 min).** Reprendre l'exemple en la#
   phrygien : la ligne sur la 10, écrire la contre-voix sur la 14 en
   suivant les six règles, puis en casser une exprès (quatre tierces de
   suite, deux quintes parallèles) et écouter ce qui se perd.

Exercices suivants, une fois les quatre premiers joués. Du plus simple au
plus libre.

5. **Complément rythmique (5 min).** Ligne de 16 pas sur la 13, avec des
   trous. Sur la 14, ne poser des trigs que sur les pas **vides** de la
   13, à la tierce ou à la sixte de la dernière note entendue. Aucune note
   ne tombe en même temps : il ne reste que le rythme pour séparer les
   voix. Puis autoriser deux rencontres, sur le 1 et le 9, en octave ou en
   quinte.
6. **Hoquet par `NEI` (10 min).** Sur la 13, six trigs en `1:2`. Sur la
   14, les mêmes pas en `NOT NEI`, notes différentes : à chaque pas, une
   seule des deux voix joue, et la mélodie d'ensemble saute d'un registre
   à l'autre. Varier les conditions de la 13 (`1:2`, `2:3`, `1:4`) pour
   que le partage ne se répète qu'au bout de 12 tours (ppcm de 2, 3 et
   4). Variante à vérifier sur la machine : `PROB` 50 % sur la 13 à la
   place des conditions, si `NEI` suit bien la probabilité.
7. **Miroir à la main (10 min).** Ligne sur la 10, pivot la tonique.
   Compter en degrés de la gamme, le miroir d'un degré d vaut -d. En la#
   phrygien (la# = 0, si = 1, do# = 2, ré# = 3, fa = 4, fa# = 5,
   sol# = 6) : la ligne la#, do#, ré#, fa (0, 2, 3, 4) donne 0, -2, -3,
   -4, soit la#, fa#, fa, ré# en descendant. Écrire le miroir sur la 13
   (sous la ligne) : le mouvement contraire est garanti, restent à
   corriger les rencontres en seconde ou en septième.
8. **Rapide contre lent (10 min).** Huit notes sur la 14, une tous les
   2 pas (16 pas). Les mêmes huit notes sur la 13, une tous les 4 pas, la
   13 en 32 pas : 8 × 4 = 32 pas = 2 mesures. La voix grave joue la ligne
   à moitié vitesse sous l'originale (augmentation), sans réglage de
   vitesse de track.
9. **Pédale et relais (5 min).** La 13 répète la tonique en rythme
   (`x..x..x.x..x..x.`), la 14 bouge au-dessus : mouvement oblique, le
   plus sûr à ce tempo. Au tour suivant, inverser : la 14 tient la quinte,
   la 13 bouge. `1:2` et `2:2` pour alterner sans y toucher.
10. **Hauteur contre filtre (10 min).** Une seule voix, la 10. Verrous de
    hauteur qui montent sur 16 pas, verrous de `FREQ` qui descendent sur
    les mêmes pas, puis l'inverse. Ce n'est plus du contrepoint de notes
    mais le même principe de mouvement contraire, entre deux paramètres ;
    c'est la narration au filtre de KT11 écrite au lieu d'être jouée.
11. **Contrepoint de toms (10 min).** Tracks 7 et 8, un tom accordé par
    track (tonique sur la 7, quinte ou octave sur la 8, KT24). Cellule de
    8 pas sur la 7, la même décalée de 3 pas sur la 8 en 12 pas. Deux
    voix percussives qui se croisent, à écouter second rang muté.
12. **Entrées échelonnées (10 min).** Canon de l'exercice 1 sur 10, 13 et
    14 (décalages de 0, 3 et 6 pas, registres séparés). Tout muter sauf
    la 10. Au 1 d'une phrase de 8, ouvrir la 13 ; à la phrase suivante, la
    14 ; puis retirer la 10. La salle entend la même idée entrer voix
    après voix : c'est l'exposition d'une fugue, faite aux mutes.
13. **Contre-voix improvisée (10 min).** La ligne de la 10 tourne.
    `[KEYBOARD]` en gamme sur la 14, enregistrement live. Une seule
    consigne : ne jouer que quand la ligne tient ou se tait, et partir
    dans le sens opposé à son dernier mouvement. Garder la prise, effacer
    une note sur deux, réécouter.

À vérifier sur la machine avant de s'y fier : la transposition d'une track
entière en un geste, et la même ligne en vitesse 1/2x sur une seule track
(augmentation) ; ni l'une ni l'autre n'est documentée dans les fiches.

## Pièges

- Un canon à l'unisson et sans transposition s'entend comme un delay, pas
  comme une seconde voix.
- Deux voix dans la même bande : tenir le passe-haut de la 13 et la
  séparation 800 Hz de la doctrine §1, sinon tout fusionne.
- `A:B` compte les tours de la **track** : en polymétrie, `1:2` ne vaut
  plus « une mesure sur deux » (KT9, KT2).
- Trois voix mobiles plus le kick à 160 BPM : illisible. Une contre-voix,
  pas deux, tant que la première ne tient pas seule.
- La contre-voix ne descend jamais dans le grave de la 9 ni du kick
  (doctrine §9, §12).
- Suivre les règles note à note sur 8 mesures donne un exercice d'école.
  Les appliquer aux temps forts et aux fins de phrase suffit.

## Ressources

- Fux, *Gradus ad Parnassum* (1725), partie contrepoint, première espèce ;
  livre.
- Bach, *Inventions à deux voix* BWV 772-786, à écouter une main après
  l'autre.
- Hors format (le gabarit exclut les vidéos), gardées comme point de
  départ de la note, vues le 2026-12-14 sur transcription automatique :
  Jean-Louis Fabre, *Le contrepoint, les règles mélodiques et les règles
  harmoniques* (chaîne Gradus ad Parnassum, 25 min) :
  <https://www.youtube.com/watch?v=O5gbaT8sv-U> ; Jean-François Zygel,
  *« C » comme contrepoint* (4 min 43) :
  <https://www.youtube.com/watch?v=5tVqxFGW6RQ>
- Manuel DT2 OS 1.17, §11.2 (conditions).

## Liens

[[../_index]] · [[../../fiches/3-sons-transitions/08-fill-conditions]] ·
[[../../fiches/2-patterns/07-polymetrie]] ·
[[../../fiches/2-patterns/06-keyboard-gammes]] ·
[[../../fiches/2-patterns/01-enregistrement-quantize]] ·
[[../../../doctrine]] §1, §9, §12 · KT2
[[../1-socle-rythmique/02-kt-polymetrie-polyrythmie]] · KT6
[[02-kt-modes-techno]] · KT7 [[03-kt-tensions-lignes]] · KT8
[[04-kt-accords-voicings]] · KT9 [[05-kt-phrasage-tension]] · KT11
[[../3-styles-coeur/02-kt-style-acidcore]]

Piste cadrée le 2026-12-15 : une contre-voix générée par mr-brain (canon,
miroir dans la gamme, complément rythmique), cf.
[[mr-brain/SEQUENCEUR]] « Seconde voix » ; à ne coder qu'après les quatre premiers exercices.
