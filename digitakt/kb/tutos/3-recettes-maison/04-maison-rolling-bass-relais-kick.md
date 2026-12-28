---
tags: [digitakt, kb, tutos]
theme: Rolling bass à l'unisson du kick à 164 BPM (kick sur G1, basse tenue puis trois petits coups sur un cycle de deux temps) et le relais kick → basse sur la même note, refait avec Kick 3, SideKick et ShaperBox
lot: 3
ordre: 4
source: "échange du 2026-12-04, analyse d'un sample de 6 mesures tiré de ChôKô, Captain Pastek - Kivaat"
auteur: Tom (sample, analyse), rédaction à vérifier dans Live, rien d'essayé
modele: DT2
os: "1.17"
stack: [Kick 3, Vital, SideKick, ShaperBox (DriveShaper), Sonic LINK]
statut: draft
updated: 2026-12-04
---

# Maison 4 — Rolling bass à l'unisson du kick : le relais sur la même note

**En une phrase** : dans un sample de *Kivaat* (ChôKô, Captain Pastek) à
164 BPM, la basse ne joue pas une autre note que le kick : elle reprend
**la même** (≈ 49-50 Hz, G1) au contretemps, en fondu enchaîné avec la
queue du kick, puis donne trois petits coups de ~40 ms avant le kick
suivant ; le niveau de sub reste presque plat et c'est le découpage de la
basse qui fait rouler.

À l'inverse de [[03-maison-groove-tribe-battement]] (tierce mineure
entre kick et stab, battement recherché), ici l'écart est nul : rien ne
bat, tout se joue sur **l'instant du relais** et sur **la phase**.
Théorie : [[../../theorie/2-socle-harmonique-forme/06-kt-kickbass-contre-kick-basse]]
(KT23), [[../../theorie/1-socle-rythmique/06-kt-basses]] (KT21). Sound
design sur le Mac : [[04-maison-grave-kick]], [[07-maison-grave-basse]],
couche C6 « basse qui rebondit » de [[01-maison-prepa-kick]].

## Le sample

164 BPM, 4/4, 6 mesures. Lu en half time à 82 BPM (la lecture de Tom), ce
sont 3 mesures et les doubles croches à 164 deviennent des 1/32.

| À 164 BPM | À 82 BPM | Durée |
|---|---|---|
| temps (noire) | croche | 60 / 164 = 366 ms |
| contretemps (croche) | double croche | 366 / 2 = 183 ms |
| double croche | 1/32 | 366 / 4 = 91 ms |
| cycle de la basse, 2 temps | 1 temps | 2 × 366 = 732 ms |
| mesures 1-2, 3-4, 5-6 | mesures 1, 2, 3 | 4 × 366 = 1,46 s la mesure à 164 |

- **Kick** sur tous les temps, queue posée vers 49 Hz (≈ G1, 49,0 Hz dans
  la table de [[../../../doctrine]] §11). Un seul roulement, au début de
  la mesure 4.
- **Rolling bass** à l'unisson du kick (≈ 50 Hz), sur un cycle de deux
  temps (`X` fort, `x` faible, `~` note tenue, `.` rien) :

```text
                 1 e & a 2 e & a
KICK             X . . . X . . .
BASSE            . . X ~ . x X x
```

- Après le premier kick : **une note tenue** à partir du contretemps.
- Après le second : **trois petits coups** de ~40 ms (bouffées
  d'harmoniques entre 150 et 250 Hz), le sub continuant dessous.
- Le reste arrive à partir de la mesure 4 : charley de contretemps,
  accents aigus couchés sur le kick, ghosts en doubles croches, lead tenu
  (≈ E6) à la mesure 5. Ni snare ni clap.

La grille complète des 6 mesures est dans le doc du projet d'analyse, pas
dans le vault.

## Sur notre grille

| Élément du sample | Track | Rôle doctrine §1 | Remarque |
|---|---|---|---|
| Kick, queue sur G1, tenu ~150 ms | 1 | kick | il tient le sub sur le temps, puis le rend |
| Basse G1 : tenue, puis trois coups | 9 | basse en contretemps (§9) | même note que le kick, pas la quinte ni la tierce |
| Charley de contretemps, dès la mesure 4 | 6 | hat fermé | |
| Rien sur 2 et 4 | 3 vide | clap / snare | comme dans la recette maison 3 |

Le tempo (164) est dans notre terrain (160-170 BPM). La recette ci-dessous
est du **sound design sur le Mac** : les trois plug-ins travaillent sur le
kick et la basse ensemble, la DT2 ne reçoit que le rendu. La répartition
du rendu entre les tracks 1, 2 et 9 reste à arbitrer (voir « Ce qui reste
incertain »).

## Le piège physique, avant de câbler

Le relais est un **fondu enchaîné sur la même note** : le kick tient
jusqu'à ~150 ms, la basse entre sur le contretemps (183 ms), le niveau de
sub reste presque plat. Deux sinus à la même fréquence s'additionnent
selon leur phase : en phase au moment du recouvrement, le sub passe sans
trou ; en opposition, il se creuse exactement là où il devrait rester
plat.

Dans le sample, **la phase n'est pas calée** : le sub se creuse au relais
sur certains temps. La version refaite peut donc faire mieux que
l'original, à deux conditions :

1. **La phase de l'oscillateur de la basse redémarre à chaque note.** En
   oscillateur libre, la phase au relais change d'un coup à l'autre et le
   creux revient au hasard.
2. **L'instant du relais est fixe** : même longueur de kick et même
   ouverture de la basse à chaque temps, sinon le calage ne tient que
   pour un coup.

## Recettes

Tempo 164 (ou 82 en half time). Les valeurs sont des points de départ
tirés de l'analyse et de la documentation des plug-ins, pas d'un essai.

### 1. Le kick qui pose la note et la rend (Kick 3)

- **Source** : analyse du sample (queue vers 49 Hz, tenue jusqu'à
  ~150 ms).
- **Résultat** : un kick dont le pitch atterrit sur G1 et qui libère le
  sub juste avant le contretemps.
- **Pas à pas** :
  1. Kick 3, courbe de pitch : atterrissage sur **G1** (49,0 Hz) vers
     **60-80 ms**.
  2. Courbe d'ampli : niveau **tenu jusqu'à ~150 ms**, **éteint vers
     200 ms**.
  3. Vérifier la note sur la queue, pas sur l'attaque (doctrine §11).
- **Attention** : le kick doit être fini à 200 ms, alors que le temps en
  fait 366. C'est l'inverse du kick-sub de la recette maison 3, où la
  queue court jusqu'au kick suivant.
- **Chez nous** : couches et chaîne de sortie dans
  [[04-maison-grave-kick]].

### 2. La basse à l'unisson (G1)

- **Source** : analyse du sample (≈ 50 Hz, à l'unisson du kick).
- **Résultat** : un sub sur G1 qui joue le motif `. . X ~ . x X x` et dont
  chaque note part de la même phase.
- **Pas à pas** :
  1. Son simple, **filtré bas**, accordé sur **G1**.
  2. **Phase d'oscillateur qui redémarre à chaque note** (retrigger).
  3. Notes sur le cycle de deux temps : une tenue à partir du
     contretemps du temps 1 ; le sub continue sous les trois coups du
     temps 2 (recette 5).
- **Attention** : la durée de la note tenue n'est pas tranchée, une
  croche ou deux doubles liées (voir « Ce qui reste incertain »).
- **Chez nous** : basse en contretemps de [[07-maison-grave-basse]]
  §6.1, accordée ici à l'unisson du kick. Version Vital en recette 3.

### 3. La basse dans Vital

- **Source** : proposition de rédaction du 2026-12-04, bâtie sur la basse
  Vital de [[07-maison-grave-basse]] §6.1 et le kickbass Vital de
  [[06-maison-grave-kickbass]] §5.1. **Rien d'essayé** ; les noms de
  paramètres sont à vérifier dans Vital.
- **Résultat** : la basse de la recette 2 dans Vital, un sinus sur G1 à
  phase fixe, et en variante les trois petits coups faits dans le même
  synthé, sur la basse seule.
- **Pas à pas** :
  1. Piste BASS, Vital, preset initialisé, **voices 1**, portamento 0,
     unisson 1.
  2. OSC 1 : sinus (première forme de la table Basic Shapes), niveau
     plein. **Phase fixe** : randomisation de phase à 0 %, pour que
     chaque note parte du même point de l'onde
     ([[04-maison-grave-kick]] §3.3). La phase de départ d'OSC 1 est le
     réglage qui sert au calage de la recette 4.
  3. ENV 1 (ampli) : attaque 2-5 ms (franche, sans clic), sustain plein,
     release 5-10 ms. La longueur des notes est celle des notes MIDI,
     pas celle de l'enveloppe.
  4. Notes MIDI sur G1, cycle de deux temps découpé en 8 doubles croches
     de 91 ms : une note en cases 3-4 (2 × 91 = 183 ms, la note tenue),
     une note en cases 6-8 (3 × 91 = 274 ms, le sub sous les trois
     coups). Rien en cases 1-2 ni en case 5, où le kick tient la note.
  5. Pas de saturation ni de filtre sur OSC 1 : le sub reste un sinus,
     ce qui garde lisible la superposition des ondes dans Sonic LINK.
- **Variante, les trois coups dans Vital** (à la place de la recette 5) :
  1. OSC 2 : dent de scie, transposée de +24 demi-tons (G3 :
     49 × 4 = 196 Hz, au milieu de la bande 150-250 Hz relevée), phase
     fixe, envoyée seule dans le filtre 1.
  2. Filtre 1 : passe-bas vers 300 Hz, pour ne garder que la bouffée.
  3. LFO 1 synchronisé sur le transport de Live (mode Sync, pas
     Trigger), durée d'un cycle = deux temps à 164 (1/2 à 164, 1/4 si le
     projet est à 82), grille de 8 dans l'éditeur. Dessiner trois pics
     étroits (~40 ms, moins de la moitié d'une case de 91 ms) en cases
     6, 7 et 8, celui du milieu plus haut ; zéro partout ailleurs.
  4. Niveau d'OSC 2 à zéro, LFO 1 assigné au niveau d'OSC 2 : OSC 2 ne
     sonne que pendant les pics.
- **Attention** : la note des cases 6-8 commence 91 ms après le second
  kick, alors que celui-ci tient jusqu'à ~150 ms ; c'est le SideKick de
  la recette 4 qui la garde fermée jusque-là. Sans SideKick, la faire
  commencer plus tard ou accepter le recouvrement. En mode Sync, le LFO
  suit la position de lecture de Live : le cycle de deux temps part du
  début de la mesure, donc le motif doit y commencer aussi.
- **Chez nous** : la variante laisse les trois coups sur la piste de
  basse, sans passer par le groupe kick + basse ; kick (track 1) et
  basse (track 9) peuvent alors être rendus séparément.

### 4. Le relais : SideKick sur la basse, phase calée dans Sonic LINK

- **Source** : documentation de SideKick pour les réglages, **pas un
  essai**.
- **Résultat** : la basse est fermée tant que le kick tient et s'ouvre
  pendant qu'il s'éteint ; le sub reste plat au passage.
- **Pas à pas** :
  1. SideKick sur la piste de basse, **déclenché par le kick**.
  2. Basse **fermée jusqu'à ~140 ms**.
  3. **Rampe d'ouverture de 30-40 ms** : la basse est pleine vers
     140 + 30 à 40 = 170-180 ms, juste avant le contretemps (183 ms),
     pendant que le kick descend entre 150 et 200 ms.
  4. Sonic LINK : afficher les deux ondes l'une sur l'autre et **aligner
     la phase au relais** (décaler la phase de départ de la basse jusqu'à
     ce que les deux ondes se superposent dans la zone 140-200 ms).
- **Attention** : régler la phase après avoir figé la longueur du kick et
  la rampe ; tout changement de l'un des deux déplace le relais.
- **Chez nous** : même critère qu'en [[06-maison-grave-kickbass]] §5.4
  (tenue du sub sans trou entre deux kicks, SPAN sur 30-100 Hz), appliqué
  ici au relais.

### 5. Les trois petits coups (ShaperBox, DriveShaper)

- **Source** : analyse du sample (trois coups de ~40 ms, bouffées entre
  150 et 250 Hz, le sub continue dessous).
- **Résultat** : sur le second temps du cycle, trois pointes de
  saturation sur les cases `e & a`, celle du milieu plus forte, sans
  toucher à la note de sub.
- **Pas à pas** :
  1. DriveShaper sur le **groupe kick + basse**, **bande grave**,
     saturation **symétrique douce**.
  2. LFO sur **1/4 à 82 BPM** (60 / 82 = 732 ms, soit le cycle de deux
     temps à 164), **grille de 8** (732 / 8 = 91 ms la case, une double
     croche à 164).
  3. Trois **pics courts** en cases **6, 7 et 8** (le `e`, le `&` et le
     `a` du second temps), celui du **milieu plus haut** (`x X x`).
  4. **Passe-bas derrière** si le résultat monte au-dessus de 300 Hz.
- **Attention** : le DriveShaper est sur le groupe, donc le rendu des
  trois coups contient aussi le kick ; à trancher avant le rendu pour la
  DT2.
- **Chez nous** : parent de la couche C6 de [[01-maison-prepa-kick]]
  (basse qui rebondit), avec un découpage par la saturation plutôt que
  par le volume.

## Ce qui reste incertain

- **Note tenue** : une croche, ou deux doubles croches liées.
- **Origine des trois coups** dans le sample : même synthé, son séparé ou
  second sample de kick. La recette 5 et la variante de la recette 3
  sont deux façons de les refaire, pas une lecture de l'original.
- **Réglages SideKick** : tirés de sa documentation, pas d'un essai.
- **Stack** : SideKick, ShaperBox et Sonic LINK ne figurent pas dans la
  stack du lot 4 ([[01-maison-sounddesign-grave-live]]) ; à y inscrire
  s'ils sont retenus.
- **Pose sur la DT2** : kick en track 1 et basse en track 9 rendus
  séparément (les trois coups sont alors à faire sur la basse seule,
  variante de la recette 3), ou boucle kick + basse rendue d'un bloc.
  Non arbitré.
- **Recette 3 (Vital)** : écrite sans essai ; la bande et la forme des
  trois coups de la variante sont à comparer au sample à l'oreille et
  sur SPAN.

## À essayer (5 min)

Recettes 1 à 4 seulement, sans les trois coups : kick et basse sur G1,
SideKick en place, écoute du sub seul. Couper puis remettre le
redémarrage de phase de la basse et repérer le creux au relais ; puis
caler la phase dans Sonic LINK jusqu'à ce que le sub reste plat sur
quatre temps de suite.

## Liens

[[03-maison-groove-tribe-battement]] · [[04-maison-grave-kick]] ·
[[06-maison-grave-kickbass]] · [[07-maison-grave-basse]] ·
[[01-maison-prepa-kick]] · [[01-maison-sounddesign-grave-live]] ·
[[12-maison-veille-kicks-recettes]] ·
[[../../theorie/2-socle-harmonique-forme/06-kt-kickbass-contre-kick-basse]] ·
[[../../theorie/1-socle-rythmique/06-kt-basses]] ·
[[../../../doctrine]] §1, §9, §11

#digitakt #kb #tutos
