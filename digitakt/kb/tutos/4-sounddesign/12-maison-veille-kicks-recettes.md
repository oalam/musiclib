---
tags: [digitakt, kb, tutos, samples, sounddesign, veille, kick]
theme: Veille recettes de kicks (techno, hard techno, hardtek / tribe, frenchcore, hardstyle) - couches, transitoires, distorsion par étages, mouvement et ghost notes
lot: 4
ordre: 11
source: "demande du 2026-12-01, tutoriels web lus le même jour ; second passage le même jour sur 13 transcriptions automatiques de vidéos YouTube (tribe, mental, acidcore, hardtek)"
auteur: Tom (question, décision sur la forme du mouvement), veille rédigée depuis des tutoriels de blogs, de forums et des transcriptions de vidéos, rien d'essayé
modele: DT2
stack: [Ableton Live 12 Intro, Kick 3, Serum 2 (démo), Vital, OTT, spiff]
parent: 01-maison-sounddesign-grave-live
statut: draft
updated: 2026-12-01
---

# Veille : recettes de kicks

**En une phrase** : toutes les sources convergent sur le même squelette
(un sinus qui chute en pitch, une à trois couches par zone de fréquence,
une distorsion en plusieurs étages séparés par de l'EQ, un clipper à la
fin) ; ce qui distingue les styles, c'est la durée de la chute de pitch,
la longueur de la queue et la couche qu'on distord.

Rien de cette liste n'a été essayé. Les valeurs sont celles des sources,
souvent écrites pour 125-160 BPM et pour un morceau entier, pas pour un
sample destiné à la DT2. Les recettes validées de la maison restent dans
[[04-maison-grave-kick]] ; cette fiche est un réservoir, pas une doctrine.

## Ce que la veille n'a pas trouvé

- **Tribe / mental à proprement parler** : aucun tutoriel écrit sérieux.
  Le savoir circule en vidéo : voir la section « Tribe, mental, acidcore :
  ce que disent les vidéos », tirée de transcriptions automatiques (texte
  bruité, aucune image, les valeurs montrées à l'écran sans être dites
  sont perdues). Pack payant non lu : Septum, 5 EUR, projet FL avec
  couches « Punch bass », « Tok 1 / 2 », « Resonance », « Tail ».
- **Variation coup par coup du kick** (decay, drive par pas) : presque
  rien d'écrit ; les sources parlent de variantes par section du morceau.
- **Kick 3** : page éditeur et test MusicTech refusés à la lecture (403).
  Ce qui suit sur Kick 3 vient d'extraits de recherche, *à vérifier dans
  le plug-in*.
- **spiff** : pas de réglage « kick techno » publié, seulement le manuel
  et des tests généralistes.

## Repères chiffrés, par style

| Style | Chute de pitch | Queue (ampli) | Zone d'énergie | Source |
|---|---|---|---|---|
| Techno (peak time) | +24 à +48 demi-tons, 20-30 ms (serré) à 50-60 ms (type 909) | 200-400 ms percutant, 400-600 ms roulant | fondamentale 45-55 Hz | Track Sensei |
| Hard techno | 1 à 2 octaves, 10-20 ms ; ou 2 à 3 octaves en 20-40 ms | sub 300-700 ms | corps 45-60 Hz, clic 2-6 kHz dans les 2-10 premières ms | Maxim Schunk, Myloops |
| Hardtek | depuis « quelques centaines de Hz », 40-80 ms | environ 200 ms sur un temps de 375 ms à 160 BPM, queue coupée avant le kick suivant | 80-150 Hz, pas de ligne de basse séparée | Maxim Schunk |
| Hardtek (Mandidextrous) | kick de type DnB, plus haut et moins de sub qu'un kick techno à 40-50 Hz | court | le sub est laissé à la basse | MusicRadar |
| Frenchcore / uptempo | sinus pitché 2 à 3 octaves plus bas, note entre mi et si | queue longue distordue | sub résonant + médiums, creux de 6 dB à 300 Hz | IDM Forums |
| Hardstyle (Serum) | ENV 3 sur l'accord global | 600-700 ms | passe-bande résonant drivé | ADSR |

Rapport au tempo de la maison : à 160 BPM un temps dure
60 000 / 160 = 375 ms ; les queues de 400-600 ms des sources techno
débordent donc sur le kick suivant et ne valent que pour un kickbass
(table des longueurs de [[04-maison-grave-kick]] §3).

## Recettes de couches

### R1. Deux couches, la plus simple (Audiotent)

1. Couche basse : mono, passe-bas à **225 Hz**.
2. Couche haute, choisie pour son médium et son transitoire : passe-haut
   à **170 Hz**, passe-bas à **9,9 kHz** pour arrondir le clic.
3. Doser jusqu'à n'entendre qu'un kick, puis **figer en audio**.
4. Reverb traitée à part (passe-bande, largeur réduite, ducking), figée
   avec le kick ; chaîne finale EQ, saturation à bande, compresseur,
   limiteur léger.

### R2. Quatre couches hard techno (Myloops, la plus chiffrée)

| Couche | Source | Traitement |
|---|---|---|
| **Sub** | sinus, La1 = 55 Hz, decay 300-700 ms, pitch 2-3 octaves en 20-40 ms | saturation douce environ 3 dB (Saturator Analog Clip), passe-bas vers 150 Hz |
| **Punch médium** | 909, rogné à 150-250 ms, fondu d'entrée 1 ms | passe-haut 60-80 Hz, -2 à -4 dB à 400-600 Hz, passe-bas vers 1 kHz, puis saturation |
| **Médium distordu** | copie du punch | passe-haut 150 Hz, drive 1, +3 à +6 dB large à 800 Hz-1,5 kHz, drive 2 d'un autre caractère, passe-bas 3-4 kHz ; mixé 6 à 10 dB sous le punch propre |
| **Clic** | bruit 2-8 kHz, decay 5-15 ms ; ou les 20 premières ms d'un 909 passé au passe-haut 2 kHz ; ou un rimshot grave | attaque +3 à +6 dB au transient shaper, sustain baissé ; environ 12 dB sous le punch |

- **Piège du battement** : si la glissade de pitch du sub traverse la
  fondamentale du punch, on entend un « warble » de phase ; raccourcir
  l'enveloppe de pitch du sub à **10-15 ms** ou la faire partir près de la
  note du punch.
- **Sidechain interne** : compresseur rapide sur le sub, déclenché par le
  clic (attaque 0,01-0,1 ms, relâchement 30-50 ms, 4:1, 3-5 dB de
  réduction) : le clic passe devant sans monter son niveau.
- Bus : passe-haut 30 Hz, compresseur de colle (attaque 30 ms ou plus,
  2:1, 1-2 dB), saturation, clipper dur (2-4 dB de crêtes), EQ final.
- Réaccorder à l'oreille **après** la distorsion.

### R3. Trois couches par la distorsion (The Producer School)

1. Base : un kick accordé (fa# courant), distorsion poussée fort, **mix à
   50 %** pour garder le punch d'origine.
2. Haut : un kick court et brillant, distordu, puis une reverb de pièce
   courte.
3. Médium : un autre kick, passe-haut raide, distorsion lourde, decay
   raccourci pour n'en garder que le transitoire.

### R4. Tick / tok / corps / queue (Screech House, école hardstyle et hardcore)

C'est la recette qui se rapproche le plus du « tok » tribe.

1. Fabriquer une **queue** : un kick distordu (distorsion, EQ, reverb),
   échantillonné sur 2 à 4 temps.
2. **Tok** = les 100-200 premières ms de cette queue. **Tick** = les
   10-40 premières ms. **Corps** = un 909 propre d'environ 200 ms.
3. Empiler dans cet ordre : tick, tok, 909, queue, basse ; léger retard
   entre tick et tok, 909 un peu retardé, la basse ne recouvre pas le
   grave du 909.
4. EQ croisé queue / basse vers **180 Hz** ; tick sans grave et aigus
   montés ; automation de volume par échantillon, décalages de quelques
   échantillons à l'oreille.
5. Bus, EQ, limite, puis ré-enregistrer le tout en un sample.

### R5. Distordre puis rendre le punch (Native Instruments, hardstyle à 160 BPM)

1. Un 909, puis la chaîne **EQ, distorsion, EQ, bitcrusher**, l'EQ
   **avant** chaque distorsion décidant de ce qui sature : par exemple
   -13,3 dB à 50 Hz, -11,5 dB à 170 Hz, +11,8 dB à 383 Hz avant le premier
   étage ; +10,5 dB à 1,86 kHz avant le suivant.
2. Figer, recharger dans **Simpler** ; enveloppe : decay 76 ms, sustain
   -14 dB, relâchement 173 ms.
3. Deuxième passe : réduction à 6 bits et 9,86 kHz, mix 66 % ; transient
   shaper en 3 bandes (200 Hz, 6 kHz), sustain du médium baissé, sustain
   de l'aigu monté.
4. La distorsion a mangé le punch : un **second 909 propre**, 14,6 dB plus
   bas (-15,8 contre -1,2 dB), accordé sur le premier, qui duck le kick
   distordu par sidechain (seuil -24 dB).

### R6. Frenchcore / uptempo, la queue comme matière (IDM Forums)

1. Sinus pitché bas, mono ; EQ qui monte les médiums ; **distorsion à
   fond** ; EQ qui monte un sub résonant et les bas-médiums ; **seconde
   distorsion** ; EQ principal (sub, un peu d'aigu, -6 dB à 300 Hz) ;
   soft clip ; mise en mono du sub ; soft clip.
2. Variante Serum : sinus, reverb à 0 % de mix en première position
   (automatisable), EQ, distorsion, EQ, distorsion, EQ, soft clip, **OTT
   avec depth et compression descendante à 0 et les graves à fond**,
   mono, soft clip.
3. Mouvement : automatiser le gain de la bande de sub résonante, le mix
   de la reverb et celui d'OTT ; dans la seconde moitié du kick, bande de
   sub à environ 50 % avec une légère glissade vers le bas.

### R7. Hardtek (Maxim Schunk, Mandidextrous)

- Kick court, énergie à 80-150 Hz, chute de pitch en 40-80 ms, **deux ou
  trois étages de distorsion** de courbes différentes (soft clipper,
  waveshaper asymétrique, second saturateur), un petit geste d'EQ entre
  chaque, queue coupée avant le coup suivant.
- Chaque étage ajoute de l'énergie à **200-400 Hz** : coupe corrective
  après la chaîne.
- Mandidextrous : kick DnB haut et sec, basse Serum en pluck (LFO en dent
  de scie synchronisé sur le filtre, résonance pour le clic, sub du synthé
  envoyé direct en sortie), ducking de la basse, puis un **ampli de
  guitare en dernier** sur l'ensemble.

## Tribe, mental, acidcore : ce que disent les vidéos

Treize transcriptions lues. Les noms de presets et les pourcentages sont
ceux entendus ; *tout chiffre de cette section est à recouper à l'image
avant de s'y fier*.

### Ce qui fait le kick tribe, d'après ceux qui en font

- **Deux objets, pas un** : un **punch** (un sample de kick court et rond)
  et une **basse** de synthé qui entre juste après, sur un bus commun
  (Sköne, Ratus, Chnateklaire, Phazor, Gayo). Le « rebond » vient du
  décalage entre les deux, pas d'un kick unique.
- **Rond, peu saturé** : « un peu de distorsion pour faire ressortir des
  harmoniques, jamais très saturé, sinon ça sonne gabber » (Fuzzey).
  L'acidcore et le mental poussent la distorsion, la tribe non.
- **Le « laser »** : la courbe de pitch dessinée avec plusieurs points
  (et pas une simple rampe) donne le petit « tiou » du kick tribe (Fuzzey).
- **Kick inversé** : rendre le kick en audio, l'inverser, le poser avant
  un coup ; « ça se fait beaucoup en tek et en tribe » (Fuzzey).
- Tempos cités : 160, 161, 165 BPM. Notes citées : la (Sköne), fa
  (Fuzzey), sol (acidcore, Gayo), **ré** pour la basse du mental façon
  Teksa avec une attaque en sol2 (Gayo). Ré1 = 36,7 Hz, sous la fenêtre
  45-55 Hz des sources techno : c'est ce qui donne le caractère sombre,
  et c'est un écart avec KT5 à juger sur le système.

### V1. Kickbass tribe rebondissant (Sköne, FL Studio et Serum)

1. **Punch** : un sample, distorsion très légère, puis un maximiseur
   (Sausage Fattener) monté en regardant un oscilloscope, jusqu'à ce que
   les premiers cycles touchent le plafond.
2. **Basse** dans Serum, sans aucun effet du synthé : une forme d'onde
   « analogique » (une pulse) plutôt que sinus ou triangle, note la,
   **-2 octaves**.
3. Un **LFO en rampe montante sur le niveau**, redéclenché à chaque note :
   le niveau part de zéro et monte, la basse laisse donc la place au punch
   puis gonfle. C'est toute la recette du rebond.
4. Passe-bas 18 ou 24 dB, **cutoff modulé par le même LFO**, un peu de
   résonance.
5. Warp **Mirror** à fond : la forme d'onde remplit tout le cycle au lieu
   de rester plate sur sa seconde moitié, donc plus de déplacement de
   membrane à niveau égal.
6. **Bus commun** punch + basse : une distorsion en premier (Trash 2) ;
   elle fait monter la 3e harmonique dans le bas-médium, coupée d'une
   cloche étroite ; petite cloche à la fondamentale (la1) ; limiteur.
   Spectre visé : pente descendante régulière.

### V2. Kick acidcore dans Serum (Sköne)

1. Table `Analog_BD_Sin`, **phase à 0 et random à 0**, -2 octaves.
2. LFO 1 en rampe descendante, mode Envelope, désynchronisé du tempo,
   routé par la matrice sur **Global > Master Tune**, en **unipolaire** :
   la note d'arrivée reste la note jouée quelle que soit la profondeur.
   Le Rate règle la durée de la chute.
3. Distorsion **Diode 1**, Drive poussé ; jouer du filtre intégré à la
   distorsion.
4. LFO 2 (Envelope) sur le niveau, forme arrondie en fin.
5. **LFO 3 sur la position de table d'ondes** : le timbre bouge pendant
   le coup.
6. Oscillateur de bruit avec sa propre enveloppe : du bruit dans une
   distorsion à fond salit le kick. Sub en plus au besoin.
7. Compresseur en multibande pour rendre de l'aigu, EQ avec coupe-bas
   léger.
8. **Rendre en audio, toujours** : la distorsion laisse 2 à 4 cycles de
   traînée après la fin de la note, qui se superposent au coup suivant et
   lui enlèvent de l'impact. Rendre, couper ce qui dépasse, fondu de
   sortie très court pour repartir de zéro.

### V3. Kick tribe dans Serum (Fuzzey, Logic)

Même base que V2 (fa, `Analog_BD_Sin`, LFO sur Master Tune, -2 octaves),
avec : courbe de pitch à plusieurs points (le « laser »), distorsion
retenue, coupe-bas d'EQ dont la **résonance est posée sur la
fondamentale**, compresseur multibande **après** l'EQ, un second LFO sur
le niveau pour un léger effet de ressort, un clic pris dans les bruits
« Attack kick » de Serum avec sa propre enveloppe, un passe-bande 12 dB
avec drive. Motif : croches, triolets et petits roulements pour que la
boucle ne se répète pas, kick inversé avant certains coups.

### V4. Kick mental dans Serum (Chnateklaire)

1. **-3 octaves**, forme ronde retouchée, unisson avec detune et blend
   très bas, random à 0.
2. LFO court en unipolaire sur le **Coarse** : le punch.
3. Distorsion **Tube, Drive à fond, mix sous la moitié**.
4. Compresseur ; LFO de niveau « tout droit ». Il n'est pas obligé d'être
   en mode Envelope : laissé libre, il fait jouer le kick ; un **trou au
   milieu de la courbe** donne un kick qui rebondit.
5. Hyper / Dimension, EQ qui monte les basses, filtre réjecteur de bande
   à faible mix, bruit « Attack kick » en one-shot.
6. **Le « larsen », automation à retenir** : après le synthé, un EQ avec
   des **pics étroits**, puis une distorsion, **les deux à 0 % de mix** ;
   une seule automation lie les deux mix, ouverte de temps en temps sur
   le motif. Le kick se met à siffler par moments.

Variante kickbass du même auteur, 160 BPM (valeurs entendues, à
recouper) : un sample de kick pour le punch, Serum à -3 octaves, bruit
« Kick attack 49 » ; LFO 1 sur le niveau de l'oscillateur (100 %), du
bruit (72 %) et le mix d'un phaser (34 %) ; LFO 2 sur le niveau du bruit
(48 %) et le Coarse (24 %, unipolaire) ; LFO 3 sur le cutoff (24 %).
Effets : EQ, Hyper (rate 0, detune 55 %), distorsion 29 %, compresseur
multibande, phaser (rate 0, depth 20, feedback 23). Ensuite un
disperseur, OTT, limiteur.

### V5. Kick mentalcore façon Teksa (Gayo Angelik Bastard, 160 BPM)

Une **attaque courte** (trois samples d'attaque superposés, plus un kick
Serum sinus peu distordu, écrêté, compressé, raccourci par un ducking),
note autour de sol2, et **deux basses longues en ré** : une basse grave
qui descend des aigus vers le grave, une seconde qui apporte les aigus.
Un saturateur à la fin, rien d'autre.

### V6. Kick acidcore dans Serum 2 (même auteur)

Un sample de 909 chargé deux fois (un pour le kick, un pour le grave)
plus du bruit ; +4 demi-tons sur le sample pour retomber sur sol ;
distorsion Tube dont le **Drive suit un LFO** : forte au début, creux au
milieu, un peu à la fin. Chaîne : EQ (boue), Tube, compression, EQ (aigus
au début puis à la queue), compression.

### V7. Hardtekk dans Serum 2, deux bus (Krosper, la plus précise)

1. Trois sources, chacune avec **sa propre enveloppe de pitch et de
   niveau** : sub (corps distordu), oscillateur A (punch court, sinus,
   -1 octave), oscillateur B (sinus, warp de distorsion Tube à 60-70 %).
   Une enveloppe de plus sur l'accord global, profondeur 20-30 %, pour
   durcir le transitoire.
2. **Bus 1, le punch** : passe-haut 12 dB, puis EQ avec une cloche très
   étroite de **+24 dB vers 780 Hz** (Q environ 53 %), Tube à 100 %, hard
   clip à 100 %, EQ vers 30 Hz, et un gain piloté par la même enveloppe
   que le niveau de l'oscillateur pour que la chaîne reste courte.
3. **Bus 2, le corps** : Tube à 100 %, puis coupe des aigus.
4. Compresseur multibande sur la sortie pour souder les deux ; après
   rendu, un transient shaper seulement.
5. Deux réglages changent tout le caractère : le cutoff du filtre du
   punch et la **fréquence de la cloche** avant distorsion (plus grave,
   plus sec, plus métallique). C'est le principe « l'EQ avant la
   distorsion choisit ce qui sature » de R5.

### V8. Tekno « pumping » en cinq couches (Phazor Audio, 165 BPM)

Une seule source (un sinus d'Electribe, modulation de pitch marquée,
graves et distorsion à fond), rendue puis **dupliquée trois fois** :

| Couche | Traitement |
|---|---|
| Punch | enveloppe de volume qui ne garde que le début, transient shaper, EQ (bas-médiums nettoyés, fondamentale montée), soft clipper |
| Sub | ducking, coupe au-dessus de 400 Hz, saturation très légère |
| Médium-basse | saturation et distorsion, reverb, un peu de largeur stéréo : la couleur du kick |
| Top kick | un autre sample, passe-haut, léger boost d'aigus |
| Couche libre | second top, percussion ou texture, pour accentuer le pompage |

Bus : EQ avec passe-haut sur les côtés, transient shaper, soft clipper.
Les variantes se font en changeant un paramètre par couche.

### V9. Séparation en bandes dans Live (Projektor)

Trois chaînes dans un Audio Effect Rack, une bande par chaîne : au-dessus
de 1 kHz très distordu, médium moins, sub presque propre. La vidéo
sépare avec Multiband Dynamics neutralisé (*présence dans Intro à
vérifier*) ; le rack « Trash 3 bandes » de la maison fait la même chose
avec EQ Three ([[02-maison-grave-projet-live]] §2.4).

### V10. L'école machines (Lunatic Asylum, Headshot Records)

- **Kick par résonance** : cutoff à zéro, résonance à fond, attaque
  d'enveloppe de filtre très courte qui « claque » dans le pic ; le decay
  de l'enveloppe de filtre fait le corps. L'oscillateur n'a aucune
  importance.
- **Source faible, distorsion forte** : entrer dans la distorsion avec un
  niveau très bas et un gain de distorsion très haut donne des impacts
  secs, des « kicks en bois », au lieu d'une distorsion qui gratte sur
  tout le coup.
- 909 (Drumazon) : **decay long avant la distorsion**, c'est la queue qui
  la nourrit ; tune haut = coup de pied en bois, tune et pitch bas pour
  la techno.
- Un même kick dans dix presets de distorsion = dix kicks ; feedback de
  la distorsion tenu par un noise gate.
- « Je n'ai jamais un seul kick dans un morceau, depuis 1995 j'en mets
  trois ou quatre ensemble : un pour l'attaque, un pour le corps, un pour
  le long. » Kick strictement mono, bosse de sub vers 50 Hz.

### V11. En bref

- Ratus, tribe à 161 BPM : attaque ronde en sample, basse Sytrus ronde ;
  et un **kick privé de son grave, passé dans une distorsion et un
  flanger**, qui joue de petites rythmiques secondaires.
- Phazor, façon FKY : kick en sample, basse sinus distordue, **automation
  du drive, du cutoff et de la durée des notes de la basse**, un élément
  qui entre ou change toutes les 8 mesures.

## Décision de forme (2026-12-01)

Arbitrage de Tom : le mouvement s'enregistre comme **quelques mesures
d'automation sur une couche à part, piste 2, superposée au kick de base,
piste 1**. Le kick de base reste un one-shot fixe ; la vie est portée par
la couche. Candidates relevées pour cette couche, de la plus simple à la
plus marquée :

| Idée | D'où |
|---|---|
| médium distordu seul, drive ou seuil de clip automatisé | R2, Myloops |
| « larsen » : EQ à pics + distorsion, mix automatisé par moments | V4 |
| kick sans grave dans distorsion et flanger, en contre-rythme | V11 |
| ghost avant les temps 2 et 4, roulements en fin de phrase | Attack, NI |
| kick inversé avant un coup | V3 |
| basse rebondissante dont le drive et le cutoff bougent | V1, V11 |
| position de table d'ondes ou fréquence de la cloche avant distorsion | V2, V7 |

## Transitoires

- **Scinder au lieu d'empiler** (forum Image-Line, MusicRadar) : couper
  le kick au premier passage par zéro après le transitoire (MusicRadar :
  la première triple croche de la grille 1/128), mettre transitoire et
  corps sur deux pistes, passe-haut sur l'un, passe-bas sur l'autre aux
  mêmes fréquences liées, et balayer. Saturer **le corps seul** garde le
  transitoire propre (pratique gabber et hardstyle). Clic à la jointure :
  micro-decay sur le transitoire ou micro-attaque sur le corps.
- **Alignement** : écart de transitoires sous 1 ms, essai d'inversion de
  polarité sur chaque couche (Track Sensei) ; quelques échantillons de
  décalage changent le caractère (Gearnews). Empiler des samples annule
  facilement la zone 40-90 Hz : une couche par zone (sub sous 100 Hz,
  corps 100-300 Hz, clic au-dessus de 2 kHz).
- **Dynamique à la main** : baisser le niveau du transitoire par rapport
  au corps par automation de gain plutôt qu'au compresseur (Image-Line).
- **Rotation de phase** : un filtre passe-tout dans le grave peut rendre
  l'impact perdu après un EQ à phase minimale (Image-Line).
- **Harmoniques seules** : en parallèle, inverser le signal d'entrée du
  saturateur et l'ajouter à sa sortie, il ne reste que ce que la
  saturation a créé, à doser sous le kick propre (Image-Line).
- **spiff** : n'agit que là où il y a du transitoire ; écoute du delta
  pour entendre ce qui est ajouté ou retiré ; fenêtre courte pour une
  coupe transparente ; ciblage par bande pour renforcer l'attaque d'un
  kick sans EQ qui le rendrait métallique. Usage relevé dans un test :
  rendre l'attaque perdue après un écrêtage.
- **OTT** : à pleine profondeur sur un son déjà traité, il mange le
  punch ; le garder en profondeur réduite ou en automation de mix (R6).

## Mouvement, variantes et ghost notes

- **Ghost kick** : un coup faible juste **avant les temps 2 et 4**, même
  sample, effet de pendule (Attack Magazine, rolling techno). Un ghost de
  kick prépare presque toujours un coup plein, il ne vit pas seul
  (MusicRadar). Sur forum : vélocité basse, EQ différent (moins de médium
  et d'aigu) et hors grille.
- **Roulements** (NI) : triolets de croches sur le temps 4 de la mesure 2,
  croches en fin de mesure 4, sur un clip de 4 mesures.
- **Variantes par section** (Myloops) : principal ; intro et outro sans
  médium distordu ni clic ; break avec le sub seul ; pic avec le départ
  de distorsion parallèle monté pendant 32 mesures ; seuil du clipper
  automatisé d'environ 2 dB.
- **Paramètres à automatiser** relevés : drive du filtre par enveloppe à
  chaque coup (ADSR), gain d'une bande d'EQ résonante (IDM Forums),
  intensité du préampli de groupe (MusicRadar), niveau du retour de
  rumble (Track Sensei), mix de reverb et d'OTT (R6).
- **Rumble comme source de mouvement** : la nappe qui roule entre les
  coups n'est pas la queue du kick, c'est une couche à part ; chiffres
  concordants : reverb 100 % wet (1-2 s à 3-5 s selon la source),
  distorsion sur le retour, passe-bas 100-200 Hz, ducking de 4 à 8 dB.
  Déjà traité dans [[05-maison-grave-rumble]] et [[01-maison-rumble-dans-le-kick]].
- **Résonance accordée** : pour faire entendre une note dans la queue,
  cloche étroite à la fréquence de la tonique (Attack Magazine).

## Outils de Tom : ce que les sources en disent

| Outil | Relevé | Statut |
|---|---|---|
| **Kick 3** | 5 couches (sub synthétisé ou samples), harmoniques du sub avec Gain / Ratio / Decay, courbes de Bézier pour pitch et ampli, **enveloppes sur le Drive et sur les Harmoniques** (ajout d'une bêta), 2 inserts d'effets et un étage master, 4 macros, EQ 4 bandes, analyse d'un sample ou d'un morceau entier, déclenchement par sidechain ; MIDI : vélocité, keytrack, portamento, molette de pitch ; modulation jugée limitée par MusicTech | extraits de recherche, *à vérifier* |
| **Serum 2 (démo)** | recette hardstyle : passe-bande résonant drivé, enveloppe sur le drive, sinus distordu en sub, distorsion Diode ; packs gratuits de presets uptempo (Audiartist) | *la démo permet-elle d'enregistrer et de rendre ? à vérifier* |
| **Vital** | rien de spécifique trouvé ; R2 et R6 se transposent sur la recette C de [[04-maison-grave-kick]] §3.3 | |
| **OTT** | R6 ; mise en garde sur le punch | |
| **spiff** | voir Transitoires | |

## Écarts avec les règles de la maison

- Les sources finissent presque toutes par **compresseur de colle et
  limiteur** : exclus du rendu des samples ([[04-maison-grave-kick]] §3.4,
  [[11-maison-veille-clippers-limiters]]). Le clipper, lui, concorde.
- Crêtes citées à -8 / -6 dBFS (Maxim Schunk) : cohérent avec le plafond
  de -6 dBFS.
- Passe-haut à 25-30 Hz et mono sous 100 Hz environ : concordant.
- Accord : fa#1, sol1, la1 partout, quinte si la tonique tombe hors de
  45-55 Hz ; concordant avec KT5 [[../../theorie/2-socle-harmonique-forme/01-kt-tonalite-du-grave]].

## Questions pour la suite

1. Tranché : couche d'automation de 4 mesures en track 2, exemple à
   160 BPM, refaite par tempo de banque. Mise en oeuvre dans
   [[01-maison-prepa-kick]] et [[02-maison-automation-live]].
2. Quelles recettes essayer d'abord ? Candidates pour le terrain tribe :
   V1 (punch + basse rebondissante), V7 (deux bus), V8 (cinq couches
   d'une même source), R4 (tick / tok).
3. Fait : transcriptions lues. Reste possible : regarder à l'image les
   deux ou trois vidéos retenues pour recouper les valeurs.

## Liens

- Hub : [[01-maison-sounddesign-grave-live]] ; recettes maison :
  [[04-maison-grave-kick]], [[06-maison-grave-kickbass]], [[05-maison-grave-rumble]],
  [[01-maison-rumble-dans-le-kick]] ; [[../../fiches/3-sons-transitions/11-kick-mental-vst]] ;
  [[../../../../technique/anatomie-kick]] ; clippers :
  [[11-maison-veille-clippers-limiters]].

Sources (lues le 2026-12-01, sauf mention) :

- Myloops, hard techno kick en couches : <https://www.myloops.net/creating-hard-techno-kicks>
- Maxim Schunk, hardtekk : <https://maximschunk.com/news/how-to-make-hardtekk-guide>
- Maxim Schunk, kick et rumble hard techno : <https://maximschunk.com/news/hard-techno-kick-rumble-guide>
- Track Sensei, techno kick : <https://tracksensei.com/blog/how-to-make-a-techno-kick>
- Futureproof Music School, hard techno : <https://futureproofmusicschool.com/blog/making-hard-techno-a-path-to-unique-sound-design>
- The Producer School, hard techno : <https://theproducerschool.com/blogs/featured-blogs/how-to-create-hard-techno-a-step-by-step-guide>
- Screech House, raw kick (tick, tok, queue) : <https://screechhouse.com/raw-kick-tutorial-how-to-make-hardstyle-rawstyle-hardcore-kicks-in-fl-studio-kick-layering/>
- IDM Forums, kicks uptempo et frenchcore : <https://idmforums.com/t/tutorial-for-creating-uptempo-and-frenchcore-type-kicks/7795>
- MusicRadar, Mandidextrous, hardtek : <https://musicradar.com/news/the-breakdown-mandidextrous-2>
- Native Instruments, hardstyle : <https://www.native-instruments.com/blogs/blog/hardstyle-music>
- ADSR, kick hardstyle dans Serum (lu en partie) : <https://www.adsrsounds.com/serum-tutorials/hardstyle-kick-sound-design-with-serum/>
- Audiotent, deux couches : <https://audiotent.com/blogs/production-tips/layering-processing-techno-kick>
- Gearnews, kick techno en trois étapes (lu en partie) : <https://www.gearnews.com/?p=246014>
- Forum Image-Line, kick processing : <https://forum.image-line.com/viewtopic.php?p=1980072>
- MusicRadar, chirurgie du transitoire : <https://www.musicradar.com/how-to/how-to-achieve-precise-punch-with-extreme-transient-surgery>
- MusicRadar, rumble par reverb : <https://musicradar.com/how-to/how-to-create-rumbling-techno-kick-drums-with-reverb>
- MusicRadar, ghost notes : <https://musicradar.com/tuition/tech/how-to-add-groove-and-pace-to-a-beat-using-ghost-notes-625526>
- Gearspace, ghost notes (extrait de recherche) : <https://gearspace.com/threads/enhance-groove-ghost-notes.946045/>
- Attack Magazine, rolling techno : <https://www.attackmagazine.com/technique/beat-dissected/rolling-techno/>
- Ableton, Drop It, le kick : <https://www.ableton.com/en/blog/drop-it-kick-electronic-music/>
- oeksound, manuel de spiff (extrait de recherche) : <https://oeksound.com/manuals/spiff>
- KVR, sortie de Kick 3 (extrait de recherche) : <https://www.kvraudio.com/news/sonic-academy-releases-kick-3-62006>
- Vidéos, transcriptions automatiques lues le 2026-12-01 :
  Sköne, kick tribecore rebondissant <https://www.youtube.com/watch?v=6dIChqYavYw> ;
  Sköne, kick acidcore Serum <https://www.youtube.com/watch?v=2_ORrDLFaXQ> ;
  Fuzzey, tribe épisode 1 <https://www.youtube.com/watch?v=DLEr9sX-Cz4> ;
  Chnateklaire, kick mental Serum <https://www.youtube.com/watch?v=n2GchVoXPxI> et kickbass mental <https://www.youtube.com/watch?v=US4RDDYT6a8> ;
  Gayo Angelik Bastard, mentalcore façon Teksa <https://www.youtube.com/watch?v=8QSzn8qP-to> et acidcore Serum 2 <https://www.youtube.com/watch?v=C79Vux5iSIQ> ;
  Krosper, hardtekk Serum 2 <https://www.youtube.com/watch?v=EI6GqWOUa-g> ;
  Phazor Audio, pumping tekno <https://www.youtube.com/watch?v=wsitCNMKkR4> et façon FKY <https://www.youtube.com/watch?v=eJ1n5-ZKF28> ;
  Projektor, séparation en bandes <https://www.youtube.com/watch?v=rK_RAHDIqNc> ;
  Headshot Records (Lunatic Asylum), comment faire des kicks <https://www.youtube.com/watch?v=_KAZ_Q5t10k> ;
  Ratus, tribe <https://www.youtube.com/watch?v=7G0E5vYMDVo>, gros kick <https://www.youtube.com/watch?v=aLV5Ko-y5_k>, acidcore <https://www.youtube.com/watch?v=iC4MHpxKxLA>
- Vidéos repérées sans sous-titres exploitables : Neuroleptika, kickbass hardtek / tribe <https://www.youtube.com/watch?v=1Epj9j8LYdc> ; FReKence²³, kickbass acidcore <https://www.youtube.com/watch?v=H5GSTi9U8ck> ; vremir, kick tribe <https://www.youtube.com/watch?v=HNJx9YAn4YU>
- Septum, tutoriel payant non lu : <https://septum.gumroad.com/l/septumtutorial>
- Audiartist, presets Serum 2 uptempo (extrait de recherche) : <https://www.audiartist.com/free-serum-2-uptempo-kick-presets/>

#digitakt #kb #tutos #sounddesign #kick #veille
