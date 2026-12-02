---
tags: [digitakt, kb, tutos, samples, sounddesign, kick, automation]
theme: Préparation kick - un kick de base fixe (track 1) et une couche d'automation de 4 mesures (track 2), quatre kicks de base et huit couches pas à pas dans Live 12 Intro, exemple à 160 BPM
lot: 5
ordre: 0
source: "échange du 2026-12-01 ; recettes tirées de la veille maison-veille-kicks-recettes (R = articles, V = vidéos)"
auteur: "Tom (forme : base en track 1, couche de 4 mesures en track 2, 160 BPM en exemple), rédaction depuis la veille, rien d'essayé"
modele: DT2
stack: [Ableton Live 12 Intro, Kick 3, Vital, Serum 2 (démo), OTT, spiff, Pro-Q 4, Trash Lite, Saturator, Simpler, SPAN]
parent: 01-maison-sounddesign-grave-live
statut: draft
updated: 2026-12-01
---

# Préparation kick : un kick de base et sa couche vivante

**En une phrase** : le kick de base est un one-shot fixe sur la track 1 ;
tout ce qui bouge (distorsion qui monte, sifflement, ghosts, kick
inversé, basse qui rebondit) est joué et automatisé dans Live sur
**4 mesures**, rendu en une boucle, et posé sur la track 2 par-dessus.

Hub du lot 5. Les gestes d'automation sont dans [[02-maison-automation-live]]
(à faire d'abord, une heure). Les recettes viennent de
[[12-maison-veille-kicks-recettes]], citées R1 à R7 et V1 à V11. Rien n'est
essayé : valeurs de départ, à l'oreille et à SPAN ensuite.

## 0. Cadre

| Point | Choix | Source |
|---|---|---|
| Forme | base en track 1, couche de 4 mesures en track 2 | Tom, 2026-12-01 |
| Tempo d'exemple | 160 BPM ; le fichier se refait à chaque tempo de banque | Tom |
| Niveaux | crête à -6 dBFS au plus, sans normalisation ni limiteur | [[../../../doctrine-samples]] |
| Format | 48 kHz, 24 bits, mono | [[08-maison-grave-rendu-dt2]] §7 |
| Fabrication du kick lui-même | recettes A, B, C et chaîne de sortie | [[04-maison-grave-kick]] |

Durées à 160 BPM : temps = 60 000 / 160 = 375 ms ; double croche =
375 / 4 = 93,75 ms ; mesure = 4 x 375 = 1 500 ms ; 4 mesures = 6 000 ms ;
fichier de 6 x 48 000 = 288 000 échantillons.

**Point à arbitrer** : dans la grille, la track 2 est le rumble
([[../../../doctrine]] §1). Une couche de 4 mesures y prend sa place. Deux
lectures possibles, non tranchées ici : la couche **remplace** le rumble
dans les patterns qui l'utilisent, ou le rumble est **rendu dans la
couche** (couche C8, plus bas).

**Règle de coexistence avec la track 1** : une couche ne porte **pas de
sub**. Passe-haut à 150 Hz en fin de chaîne (Auto Filter, 24 dB/oct),
sauf C6 et C8 qui sont du grave et se creusent sous chaque kick. Deux
subs sur deux tracks s'annulent ou s'additionnent selon la phase, et la
DT2 ne permet pas de la régler.

## 1. Le set « prepa-kick »

Douze pistes sur les seize d'Intro :

| Piste | Contenu | Rôle |
|---|---|---|
| **KICK** | l'instrument du kick de base, quatre noires par mesure, 4 mesures | la référence ; rendue en one-shot |
| **SRC** | un **Simpler** chargé avec le one-shot rendu de KICK | source des couches qui retraitent le kick |
| **C1** à **C8** | une piste par couche | chacune rendue seule |
| **REF** | un morceau de référence, niveau baissé | comparaison |
| Main | Utility en Mono, SPAN | écoute et mesure |

Mise en place :

1. Tempo 160, Arrangement, boucle de 4 mesures (Cmd+L).
2. Fabriquer le kick de base sur KICK (§2), le rendre en one-shot.
3. Glisser ce WAV dans un Simpler, mode **One-Shot** (Classic avec la
   boucle coupée convient aussi), sur une piste MIDI, puis glisser la
   piste dans la User Library sous le nom `SRC kick`.
4. Chaque couche qui retraite le kick part d'une **copie de la piste SRC**
   (Cmd+D) : même sample, son propre motif MIDI, sa propre chaîne.
5. Écoute de travail : KICK + la couche, en mono. Rendu : la couche
   **seule**.

Pourquoi un Simpler plutôt que l'instrument : le sample est figé (pas de
traînée de distorsion d'un coup sur le suivant, V2), il se joue à
n'importe quelle hauteur, et il s'inverse.

## 2. Quatre kicks de base

Les mécaniques (enveloppe de pitch, couches, accord, chaîne de sortie,
validation) sont dans [[04-maison-grave-kick]] ; ici seulement ce qui change.
Tonique d'exemple : fa1 = 43,65 Hz (note MIDI 29). Chaque kick finit par
la chaîne de sortie commune, est rendu sur **un temps** (375 ms), fondu
de sortie de 5 ms.

### K1. Tribe rond (V1, V3)

Le punch seul ; sa basse est la couche C6.

1. Kick 3, une couche sub : pitch de +24 demi-tons, chute en 15-25 ms,
   avec **un troisième point** à mi-chute (+7 demi-tons vers 8 ms) pour
   le « laser » ; arrivée sur fa1.
2. Volume : 60-80 ms à -24 dB (table des longueurs, kick + basse).
3. Un click court, enveloppe rognée.
4. Saturation légère seulement : Saturator, Analog Clip, Drive 3-6 dB.
   Pas de Trash. S'il sonne gabber, baisser le Drive.
5. Crête à -6 dBFS au fader.

### K2. Hard techno, quatre couches (R2)

1. Kick 3, couche 1 **sub** : sinus, pitch +24 à +36, chute 20-40 ms,
   volume 250-300 ms (à 160 BPM, au-delà de 300 ms le sub mord sur le
   kick suivant : 375 ms moins 75 ms de marge).
2. Couche 2 **punch** : un sample de 909, rogné à 150-250 ms.
3. Couche 3 **clic** : un click de 5-15 ms, 12 dB sous le punch.
4. Dans l'EQ de Kick 3 : passe-haut 30 Hz ; -3 dB à 500 Hz.
5. Le **médium distordu** n'est pas dans le kick de base : c'est la
   couche C1, pour pouvoir l'automatiser.
6. Si un battement s'entend entre sub et punch : chute de pitch du sub
   raccourcie à 10-15 ms.

### K3. Hardtek, deux bus (V7, R7)

Dans Vital, sur le principe de la recette C (un oscillateur par couche) :

1. OSC 1 **corps** : sinus, -1 octave, ENV 2 sur le Transpose (+24,
   decay 40-80 ms), niveau par ENV 1 (200 ms). Routage filtre 2.
2. OSC 2 **punch** : sinus, ENV 4 sur le Transpose (+36, 10-20 ms), ENV 3
   sur le Level (40-60 ms). Routage filtre 1.
3. Filtre 1 en passe-haut 12 dB vers 150 Hz, Drive monté ; filtre 2 en
   passe-bas vers 2 kHz, Drive à fond.
4. Sorti de Vital, sur la piste : **Pro-Q 4**, une cloche étroite de
   +18 à +24 dB vers **780 Hz**, puis **Saturator** (Hard Curve, Drive
   18 dB), puis Pro-Q 4 pour ramener ce qui dépasse. La fréquence de la
   cloche est le bouton de caractère : plus grave, plus sec, plus
   métallique.
5. spiff après le rendu si l'attaque manque, en écoutant le delta.

Écart avec la vidéo : elle sépare punch et corps sur deux bus de
Serum 2 ; ici la cloche et la distorsion touchent les deux. Pour une
séparation réelle, rendre punch et corps sur deux pistes (OSC 1 coupé,
puis OSC 2 coupé).

### K4. Mental sombre (V4, V5)

1. Vital, OSC 1 sinus retouché, **-3 octaves** par rapport au do central,
   phase fixe, ENV 2 courte sur le Transpose en unipolaire.
2. Distorsion de Vital en Tube, Drive à fond, **Mix sous 50 %**.
3. Sample de bruit d'attaque sur la section SAMPLE, enveloppe de 5 ms.
4. Compresseur de Vital en multibande, puis OTT léger (Depth 20-30 %)
   si le haut manque.
5. Note : ré1 = 36,7 Hz pour le caractère Teksa, hors de la fenêtre
   45-55 Hz de KT5 ([[../../theorie/2-socle-harmonique-forme/01-kt-tonalite-du-grave]]) : à juger sur
   le système avant de l'adopter pour une banque.

## 3. Les couches de 4 mesures

Chaque couche : une piste, un motif MIDI ou audio sur 4 mesures, une
chaîne, **une ou deux automations**, un passe-haut à 150 Hz en fin de
chaîne (sauf C6, C8), un Utility en dernier pour le niveau. Notation des
motifs : 16 pas par mesure, pas 1 = temps 1, pas 5 = temps 2, pas 9 =
temps 3, pas 13 = temps 4.

### C1. Médium distordu qui monte (R2, R5)

Le grain du kick, absent au début de la phrase, plein à la fin.

1. Copie de SRC, quatre noires par mesure, comme KICK.
2. Chaîne : Auto Filter passe-haut 150 Hz ; **Pro-Q 4**, +4 dB large à
   1 kHz (l'EQ avant la distorsion choisit ce qui sature) ; **Saturator**
   Hard Curve ; **Trash Lite** ; Auto Filter passe-bas 3,5 kHz ; Utility.
3. Rack sur Saturator : macro **DRIVE** = Drive de 6 à 24 dB et Output de
   0 à -12 dB en sens inverse, pour un niveau à peu près constant.
4. **Automation** : macro DRIVE en rampe de 0 à 100 % sur les mesures 1
   à 4, courbée (Alt) pour que l'essentiel monte en mesure 4 ; retombée
   sur le temps 1.
5. Niveau : 6 à 10 dB sous le kick de base à l'écoute, crête de la
   couche seule mesurée **en mesure 4**.

Variante : le seuil d'un écrêteur (Saturator, Soft Clip) automatisé de
2 dB, plus discret.

### C2. Le « larsen » (V4)

Le kick siffle par moments.

1. Copie de SRC, quatre noires par mesure.
2. Chaîne : **Pro-Q 4** avec trois cloches étroites (Q 8 à 12) de
   +15 dB, par exemple à 620 Hz, 1,4 kHz et 2,9 kHz, à déplacer à
   l'oreille ; **Saturator** Drive 20 dB ; passe-haut 150 Hz ; Utility.
3. Rack, macro **LARSEN** = Gain Scale du Pro-Q (0 à 100 %) et Dry/Wet
   du Saturator (0 à 100 %).
4. Un Utility juste après le rack, Gain automatisé à -inf quand LARSEN
   est à 0 : sinon la couche double le kick à sec.
5. **Automation** en marches (touche B, grille 1/4) : LARSEN à 0 partout,
   100 % sur le temps 4 des mesures 2 et 4, 60 % sur le « et » du temps 3
   de la mesure 4. Même dessin sur le Gain du Utility.
6. Deuxième automation, à la main (enregistrement d'un geste) : la
   fréquence d'une des cloches, balayée pendant les passages ouverts.

### C3. Contre-rythme sans grave (V11, Ratus)

Un second kick maigre qui joue entre les temps.

1. Copie de SRC, Transpose du Simpler à +7 ou +12.
2. Motif sur 4 mesures : pas 4, 7, 11, 15 en mesures 1 et 3 ; pas 3, 7,
   10, 15, 16 en mesures 2 et 4 (jamais sur 1, 5, 9, 13, laissés au kick).
3. Chaîne : passe-haut à **300 Hz** ; Saturator Drive 12 dB ; un
   flanger (**Phaser-Flanger** de Live, *présence dans Intro à
   vérifier* ; à défaut un Delay à 2-5 ms avec feedback 60 %) ; Utility.
4. **Automation** : Feedback du flanger en triangle sur 4 mesures ;
   vélocités dessinées dans le clip, fortes sur les pas pairs.
5. Niveau : 10 à 12 dB sous le kick.

### C4. Ghosts et roulements (Attack Magazine, NI, MusicRadar)

Les coups faibles qui préparent les coups forts.

1. Copie de SRC. Dans Simpler, **Vel > Vol** vers 60 % pour que la
   vélocité fasse le niveau ; filtre passe-bas du Simpler ouvert par la
   vélocité si disponible.
2. Motif : pas **4 et 12** (la double croche avant les temps 2 et 4),
   vélocité 45-60, sur les quatre mesures ; mesure 2, triolet de croches
   sur le temps 4 ; mesure 4, quatre doubles croches sur le temps 4,
   vélocités 50, 70, 90, 110.
3. Chaîne : passe-haut 150 Hz ; Pro-Q 4, -4 dB à 3 kHz (un ghost est plus
   mat que le coup plein) ; Utility.
4. Décaler les ghosts **hors grille** de 5 à 10 ms en retard (Cmd pendant
   le glissement de la note).
5. **Automation** : Transpose du Simpler, -2 demi-tons sur le roulement de
   la mesure 4, en rampe ; Gain du Utility en légère montée sur la
   mesure 4.

### C5. Kick inversé (V3)

L'aspiration avant un coup.

1. Piste **audio**. Glisser le one-shot du kick ; dans la vue Clip,
   bouton **Rev**.
2. Placer le clip pour que sa **fin** tombe sur le temps 1 de la mesure 1
   (donc à la fin de la mesure 4) et sur le temps 1 de la mesure 3.
   Longueur : un temps (375 ms) ou deux (étirer le clip avec Warp en mode
   Complex, ou transposer le sample d'une octave vers le bas pour qu'il
   dure 750 ms).
3. Chaîne : passe-haut 150 Hz ; Reverb courte, Dry/Wet 15 % ; Utility.
4. **Automation** : fréquence du passe-haut de 2 kHz vers 150 Hz sur la
   durée du clip ; Gain du Utility en montée.
5. Fondu de sortie très court à la fin du clip : le coup inversé doit
   s'arrêter net, le kick de la track 1 prend le relais.

### C6. Basse qui rebondit (V1, V11)

La moitié « basse » du kickbass tribe, avec K1. Seule couche qui porte
du grave avec C8.

1. Vital, OSC 1 : une forme carrée ou pulse, **-2 octaves**, une noire
   par temps sur fa1 (ou un motif de basse simple sur la tonique).
2. **LFO 1** de Vital en mode Envelope, forme en **rampe montante**, sur
   le Level de l'OSC 1 : le niveau part de zéro à chaque note et gonfle.
   Durée de la rampe : un temps (1/4). C'est le creux qui laisse passer
   le kick de la track 1, sans compresseur.
3. Filtre 1 passe-bas 24 dB, cutoff modulé par le même LFO.
4. Macro 1 de Vital = Drive du filtre ; Macro 2 = cutoff de base ;
   Macro 3 = durée de la rampe.
5. Sortie : Pro-Q 4, cloche étroite de -4 dB sur la 3e harmonique
   (3 x 43,65 = 131 Hz) si le bas-médium gonfle après saturation ; pas de
   passe-haut à 150 Hz ici, passe-haut à 28 Hz.
6. **Automation** (Configure, puis les macros) : Macro 2 en dent de scie
   par mesure ; Macro 1 enregistrée à la main sur les 4 mesures ; Macro 3
   en marches, plus courte en mesure 4 pour resserrer le rebond.
7. Vérifier à SPAN que le sub de la couche est au plus bas sur chaque
   temps, là où le kick frappe.

### C7. Timbre qui tourne (V2, V7)

Le même kick, dont la couleur change d'un coup à l'autre.

1. Copie de **KICK** (l'instrument, pas le sample), quatre noires.
2. Deux leviers, au choix :
   - **table d'ondes** : dans Vital, Macro 1 sur la position de table de
     l'oscillateur du corps (V2) ;
   - **cloche avant distorsion** : la fréquence de la cloche du Pro-Q
     de K3, entre 400 Hz et 1,6 kHz (V7).
3. Passe-haut 150 Hz, Utility.
4. **Automation** en marches à la grille 1/4 : une valeur différente par
   kick, sur un cycle de **3 valeurs** pour que le motif de timbre ne
   retombe pas sur la mesure (16 coups, cycle de 3 : 16 = 5 x 3 + 1, le
   cycle se décale d'un coup à chaque reprise).
5. Écoute : la track 1 donne le poids, la couche donne la variation. Si
   les deux transitoires font double frappe, rogner l'attaque de la
   couche (attaque de 3 ms sur l'ampli).

### C8. Rumble dans la couche (R, [[05-maison-grave-rumble]])

Seulement si la couche doit aussi tenir le rôle de la track 2 d'origine.

1. Piste audio, Audio From = KICK (hub §1.1), Monitor In.
2. La chaîne du rumble de [[05-maison-grave-rumble]], telle quelle.
3. **Automation** : le Dry/Wet ou le niveau du rumble en montée sur
   4 mesures ; la fréquence du passe-bas entre 100 et 200 Hz en triangle.
4. Rendu : Render as Loop, la queue de la mesure 4 dans la mesure 1.

### Combiner

Deux ou trois couches peuvent être rendues **ensemble** dans le même
fichier (groupe de pistes, rendu du groupe) : par exemple C1 + C4 + C5.
Garder les rendus séparés aussi : une combinaison se refait, un mélange
figé ne se démêle pas.

## 4. Rendre, nommer, poser sur la DT2

1. Solo de la couche (ou du groupe), sélection des 4 mesures, export
   comme au §10 de [[02-maison-automation-live]]. Durée lue : 6,000 s.
2. Crête à -6 dBFS au plus, au Utility de fin de chaîne.
3. Nom, format `<CODE> [BPM] <desc> <pack>` en 18 caractères : par
   exemple `RM 160 Larsen slr`. **Le code est à valider par Tom** : RM si
   la couche tient la track 2, mais une couche sans grave n'est pas un
   rumble au sens de l'analyseur.
4. Sur la DT2, track 2 : pattern de **64 pas** (4 pages), **un seul trig
   au pas 1**, lecture en one-shot assez longue pour 6 s, ou boucle du
   sample calée sur le pattern. *Longueur de lecture et réglages de la
   page SRC à vérifier à la machine.*
5. Autre tempo de banque : changer le tempo du set, relancer l'export
   (table des durées dans [[02-maison-automation-live]] §10).

## 5. Ordre de travail proposé

| Séance | Contenu |
|---|---|
| 1 | [[02-maison-automation-live]], les huit exercices |
| 2 | K1 puis C6 : le kickbass tribe complet |
| 3 | C1 et C2 sur K2 : les deux couches de distorsion |
| 4 | C4 et C5 : ghosts et inversé, les plus rapides |
| 5 | C3, C7, puis les combinaisons |

## 6. À vérifier

- Phaser-Flanger et Delay dans Intro ; bouton Rev ; Vel > Vol du Simpler.
- Gain Scale de Pro-Q 4 comme « mix » automatisable.
- Serum 2 en démo : rendu et rappel des réglages.
- Lecture d'un sample de 6 s sur la track 2 et place du rumble.
- Toutes les valeurs : aucune n'a été entendue.

## Liens

- Automation : [[02-maison-automation-live]] ; veille :
  [[12-maison-veille-kicks-recettes]].
- Kick : [[04-maison-grave-kick]], [[06-maison-grave-kickbass]],
  [[05-maison-grave-rumble]], [[01-maison-rumble-dans-le-kick]].
- Hub Live : [[01-maison-sounddesign-grave-live]] ; rendu :
  [[08-maison-grave-rendu-dt2]] ; niveaux et noms : [[../../../doctrine-samples]] ;
  grille : [[../../../doctrine]] §1 ; accord : [[../../theorie/2-socle-harmonique-forme/01-kt-tonalite-du-grave]].

#digitakt #kb #tutos #sounddesign #kick #automation
