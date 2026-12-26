---
tags: [mr-brain, guide, maschine, digitakt]
version: 0.49.0
maj: 2026-11-12
---

# Guide utilisateur — mr-brain

> Remplacé par le manuel, [manual/](../manual/_index.md), en cours
> d'écriture depuis le 2026-12-26. Ce guide décrit la v0.49.0 et sera
> retiré quand la dernière note du manuel sera écrite.

La Maschine MK2 joue la Digitakt II sans Mac ni logiciel Native Instruments :
pads, encodeurs et écrans pilotés par mr-brain, la DT2 garde l'horloge et le
transport. Ce guide décrit la v0.49.0 (mode unique, pads MPC). La spec fait
foi pour le détail : [SPEC.md](../SPEC.md) ; les cadrages et les décisions
datées sont dans [ARBITRAGES.md](../ARBITRAGES.md).

Les captures sont rendues par le code de l'appareil (`docs/screens.py`),
écrans en haut, LED GROUP A-H et pads en dessous. Les LED au repos y sont
éclaircies pour rester lisibles.

## 1. Avant de jouer

**Branchements** : MK2 en USB directement sur le Mac (pas sur un hub non
alimenté, elle n'y apparaît pas), DT2 en USB. Elektron Transfer fermé.

**Réglages DT2** (une fois) :

| Menu | Réglage |
|---|---|
| USB CONFIG | USB MIDI |
| PORT CONFIG | INPUT FROM et OUTPUT TO = USB ; OUTPUT CH = TRACK CH ; ENCODER DEST et MUTE DEST = INT + EXT |
| SYNC | CLOCK SEND, TRANSPORT SEND, PRG CH SEND, PRG CH RECEIVE = on |
| CHANNELS | TRACK n CHANNEL = n ; AUTO CHANNEL = 16 ; PROGRAM CHG IN CH et OUT CH = 10 |

**Lancer** :

```bash
cd mr-brain && .venv/bin/mr-brain play
```

Les deux écrans montrent d'abord l'accueil `MK BRAIN` et la version,
2,5 s ou jusqu'au premier appui ; la MK2 joue déjà.

**Mac et Pi** : sur le Mac, `play` échange avec le Pi, au lancement et à
l'arrêt, les sessions par projet (valeurs des faders apprises de la DT2
comprises) et les presets d'arpège sauvés. Le côté modifié depuis la
dernière synchro est copié vers l'autre, fichier entier ; modifié des deux
côtés, le plus récent gagne. La console le dit (`synchro Pi (lancement) :
session-solaris.json : Mac -> Pi`). Pi éteint ou hors réseau : `play`
démarre sans lui après 3 s.

![Sélection de projet](../manual/img/03-selection.png)

L'encodeur maître fait défiler les projets, son appui charge. Le dernier
joué est présélectionné : un appui suffit. SHIFT + BROWSE (◀ ou ▶) revient
à cette liste, transport arrêté seulement.

**REC** à cet écran arme l'enregistrement de la session du projet choisi :
la LED REC s'allume, l'écran droit affiche `REC SESSION ON` et l'espace
libre. Le choix est retenu d'un démarrage à l'autre. Une fois le projet
chargé, un point à gauche de l'étiquette de mode rappelle que la session
s'enregistre ; le journal (`state/sessions/<date>-<heure>-<set>/journal.jsonl`)
garde patterns, mutes, CC, notes et réglages, et se ferme au changement de
projet ou à l'arrêt. En jeu, REC reste la boucle de gestes.

## 2. Lire les écrans

![Pads en MPC, transport arrêté](../manual/img/04-ecrans-arret.png)

- **Écran gauche, coin gauche** : comme sur la DT2, le pattern en cours en
  noir sur blanc (`D03`, `---` tant que la DT2 n'a rien dit) et, dessous,
  la track sélectionnée (`TR 1`).
- **Écran gauche, en haut** : la banque et sa tonalité (`D-TRIBE  Bb
  Phrygian`), remplacées un instant par une alerte, le dernier geste ou la
  frappe d'un pad.
- **Bande des mutes** : une case par track, pleine = ouverte, vide =
  mutée, tramée = inconnue (aucun mute vu depuis le changement de
  pattern) ; la track sélectionnée est soulignée ; la 16 n'a qu'un point
  (AUTO CHANNEL, pas de mute). Transport lancé, un petit carré parcourt
  les 16 cases : c'est la double croche en cours dans la mesure. Un
  fin pointillé vertical sépare les temps, entre les cases 4/5, 8/9 et
  12/13.
- **Écran droit, en haut** : la phrase en noir sur blanc (`PHR 01`), la
  mesure dans la phrase (`10 / 32`), les mesures avant le prochain cap
  (`-7 to 16`) et, dessous, le pattern suivant quand il est annoncé
  (`> D04`) ; à droite le mode des pads (`MPC`, `KEYS`, `SOLO`) et, dessous,
  le tempo de la clock, lissé sur une mesure. À gauche du tempo, le temps
  de jeu en minutes, en noir sur blanc (`42'`) : il part du premier Start après le chargement
  du projet et continue pendant les arrêts.
- **Barre de la phrase** : une case par mesure, un trait tous les 8
  mesures, un pointillé à chaque tour de pattern (4 mesures).
- **En bas des deux écrans** : les 8 paramètres des encodeurs de la track
  sélectionnée, une jauge par encodeur. Jauge en pointillé = valeur pas
  encore confirmée par la DT2 (après un changement de pattern).

![Pads en MPC, transport lancé](../manual/img/04-ecrans-jeu.png)

## 3. Jouer le kit : les pads MPC

Au chargement, les 16 pads sont les 16 tracks, un pad par track, lus comme sur
une MPC (pad 1 en bas à gauche) :

```
 BL   ML   FX   AUTO     T13, T14, T15, T16
 BS   ST   PD   VX       T9, T10, T11, T12
 DL   PC   BR   CY       T8, T4, T7, T6
 BD   RM   SD   HH       T1, T2, T3, T5
```

Les deux rangées du bas sont rangées pour le finger drumming : kick et
rumble à gauche, snare et hat à droite, la perc au-dessus du rumble, la
cymbale au-dessus du hat.

- Chaque pad envoie la **note 60** sur le **canal de sa track** : la
  tranche 1 d'un sample découpé (machine SLICE), le sample à sa hauteur
  sinon.
- **Pad 16 (`AUTO`)** : il joue la track active de la DT2.
- **Couleurs** : les pads apparentés ont la même : pads 1, 2 et 9 rouges (`BD`, `RM`, `BS`) ; 3 et 6 orange (`SD`, `PC`) ; 4, 7 et 8
  jaunes (`HH`, `BR`, `CY`) ; 10 bleu (`ST`) ; 11 à 14 cyan (`PD`, `VX`,
  `BL`, `ML`) ; `DL` vert, `FX` blanc, `AUTO` magenta. Pad plein à la frappe.
- Les autres tranches d'une track se jouent au clavier (PAD MODE).
- **Aftertouch** : tenir un pad et appuyer plus fort module sa track
  (aftertouch de canal), si le preset de la DT2 lui assigne un paramètre.
  La frappe seule n'en envoie pas ; au clavier, le pad le plus appuyé
  l'emporte.
- Vélocité = force de frappe. À la frappe, l'écran gauche affiche le pad,
  la track, la tranche et la vélocité :

![Frappe de l'open hat](../manual/img/10-frappe.png)

La table est dans `config/default.yaml` (`mpc:`) : track, note, label et
couleur de chaque pad. **À vérifier** : la note qui joue la tranche 1 (60
supposée). Si la DT2 joue autre chose, on corrige les notes de la table.

## 4. Banques et patterns

- **La DT2 mène** : quand elle change de pattern, mr-brain suit. Un
  changement de banque règle la tonique, le mode, la phrase et la
  disposition du clavier, et annonce la banque 2 s :

![Annonce de la banque E](../manual/img/16-annonce-banque.png)

- **GROUP A-H seul** choisit la banque courante sur la MK2, sans rien
  envoyer à la DT2 (couleurs du clavier, phrase).
  Si la DT2 reste dans sa banque, ce choix tient ; s'il change de banque,
  elle reprend la main.
- **Les patterns se changent sur la DT2 seulement** : PATTERN n'a pas de
  rôle sur la MK2.
- **LED GROUP** : transport lancé, le compteur de phrases ; arrêté, la
  banque courante seule, en blanc.

## 5. Compteur de phrases

![Dernières mesures avant le cap](../manual/img/16-compte-a-rebours.png)

- Mesure 1 au Start de la DT2 et à chaque changement de pattern (à la barre
  suivante). Une LED GROUP de plus toutes les 8 mesures : celle du bloc en cours
  clignote au temps, en vert, puis en orange la dernière mesure avant un cap.
  PLAY clignote au tempo.
- Les 4 dernières mesures d'une phrase s'inversent ; `-2`, `-1` en grand
  avant le cap.
- **SHIFT + PLAY** : mesure 1 à la barre suivante. **SHIFT + GROUP n** :
  recale au début du bloc n (n × 8 − 7).
- Longueur 32 ou 64 : celle de la banque, ou le menu PHRASE.

## 6. Encodeurs et tracks

![SELECT + pad 9, puis BR et OVER tournés](../manual/img/13-encodeur.png)

- **SELECT + pad n** : track n pour les 8 encodeurs (et pour le clavier).
  **SELECT + pad 16** : la track active de la DT2. Tourner un bouton sur la
  DT2 sélectionne aussi sa track sur la MK2.
- Pendant SELECT ou MUTE tenus, les pads montrent la grille des 16 tracks
  (pad n = track n), pas le kit ; sous SELECT, seul le pad de la track
  sélectionnée est allumé. L'étiquette de mode affiche `MUTE` ou `SELECT`.
- **SHIFT + encodeur** : réglage temporaire. Tout ce qui est tourné SHIFT
  tenu revient à sa valeur d'avant au relâché, sur plusieurs encodeurs à la
  fois et, en SOLO, sur toutes les tracks du groupe.
- **Flèches BROWSE ◀ ▶** : page 1 (LVL BR OVER SRR / DEL REV CHO TUNE) ou
  page 2 (LVL CUT RES ENV / MW BC PB FBK), en boucle.
- **FBK** : feedback du délai de la DT2, le même pour toutes les tracks
  (canal `FX CONTROL CH` de la DT2 = 9), plafonné à 125.
- **PB** (pitch bend) seulement SHIFT tenu ; il revient au centre au
  relâché de SHIFT. Marche aussi en SOLO, sur toutes les tracks du groupe.
  Il change la hauteur sans rien assigner sur la DT2 : l'étendue se règle
  par PITCH BEND DEPTH (SOUND SETUP > TRACK) ; le menu PITCH BEND du preset
  n'ajoute que des paramètres modulés en plus.

### Perform : SOLO

![SOLO, pads 3 et 7 dans le groupe, CUT ouvert](../manual/img/15-perform.png)

- **SOLO** (LED pleine) : les pads ne jouent plus, pad n = track n, que
  les pads soient en MPC ou en clavier. Pads en bleu très faible, ceux du
  groupe en vert vif.
- Un tap sur un pad ajoute sa track au groupe, un second tap la retire.
  Les encodeurs règlent toutes les tracks du groupe, sans rien tenir ; les
  valeurs restent. Groupe vide : la track sélectionnée.
- L'écran montre la première track du groupe et ses faders (`x2 3` s'il y en
  a deux, la première étant la 3).
- **SOLO** à nouveau ou **PAD MODE** : sortie, groupe vidé, les pads
  rejouent (PAD MODE ne change pas la disposition en sortant de SOLO).

## 7. Mutes

![MUTE tenu : seconde rangée coupée](../manual/img/14-mute.png)

**MUTE + pad n** mute ou rouvre la track n. MUTE tenu, les pads montrent
les tracks ouvertes en couleur, les mutées éteintes. Les mutes joués sur la
DT2 s'affichent aussi.

C'est le mute de pattern de la DT2 (CC 110), pas le mute global. La DT2
n'envoie pas les mutes enregistrés dans un pattern : à chaque changement
de pattern, la MK2 réaffiche les mutes qu'elle a vus la dernière fois sur
ce pattern. Pour un pattern pas encore joué, ou une track jamais touchée,
l'état est inconnu : pads en blanc faible (MUTE tenu) et cases tramées à
l'écran, jusqu'au premier mute joué ou reçu sur la track. Une track inconnue est traitée comme ouverte : le premier
MUTE + pad la mute.

## 8. Quantize, swing, note repeat

- **GRID** : quantize off → 1/16 → 1/8 (LED allumée si active). Une frappe
  juste après un pas part tout de suite, une frappe en avance attend le pas.
- **SWING + encodeur maître** : 50 à 75 %, à caler à la main sur la DT2.
- **NOTE REPEAT tenu + pad** : répétition calée sur l'horloge, vélocité =
  pression du doigt. Les 8 boutons au-dessus des écrans choisissent la
  division. **SHIFT + NOTE REPEAT** verrouille le repeat.

![NOTE REPEAT tenu, 1/16 sur le hat](../manual/img/17-repeat.png)

## 9. Le clavier (PAD MODE)

**PAD MODE** bascule les pads entre le kit MPC et un clavier joué sur la
**track sélectionnée** (LED PAD MODE pleine en clavier). Les écrans
restent ceux du MPC, encadrés ; une frappe montre sa note et son degré
à la place de la banque, l'octave décalée s'affiche à droite (`oct +1`).

![Clavier chromatique en la# phrygien, track 13](../manual/img/11-clavier-chromatique.png)

- La disposition suit le mode de la banque (éolien → Aeolian, phrygien →
  Phrygian…) et part de sa tonique.
- **Chroma** : 16 demi-tons, tonique rouge, notes de la gamme allumées,
  hors gamme éteintes mais jouables. À la frappe : la note et son degré.
- **Gammes** : seules les notes du mode, tonique rouge, tierce jaune,
  quinte verte.

![Clavier en fa éolien](../manual/img/11-clavier-gamme.png)

- **Flèches de transport ◀ ▶** : octave −1 / +1, ±4 au plus.
- **Menu**, boutons d'écran 1-4 : GAMME (disposition), TRACK, QUANT,
  PHRASE. Une entrée a toujours le focus (GAMME au départ) : l'encodeur
  maître règle sa valeur tout de suite, en boucle ; son appui passe le
  focus à l'entrée suivante, un bouton d'écran le donne à la sienne. GAMME
  propose aussi, après les sept dispositions, des gammes exotiques
  (Locrian, Hung. min, Dbl harm., Blues, Hirajoshi, In-sen, Pelog, Whole
  tone) ; son choix tient jusqu'au prochain changement de banque. Le menu
  n'a plus de bandeau : l'entrée choisie et sa valeur passent 1,5 s dans
  le bandeau gauche.

## 10. L'arpégiateur (PATTERN)

**PATTERN** ouvre le mode `ARPG` : le clavier de la track sélectionnée,
mais les pads tenus ne sonnent plus en accord, ils sont joués un par un,
une note par division, calés sur l'horloge de la DT2. Transport arrêté, il
n'y a pas d'arpège : les pads jouent comme au clavier.

![Mode ARPG, PATTERN tenu : divisions en haut, ORD, OCT, GATE, MOT puis INV, CHD, PRG, BAR ; le motif LONG à droite de l'étiquette ARPG ; les pads montrent la banque de presets](../manual/img/18-arpege.png)

- **PATTERN tenu** : la config de l'arpège, ci-dessus. Les encodeurs 1-3
  règlent `ORD` (UP montant, DOWN descendant, UPDN aller-retour, PLAY
  ordre d'appui, RAND aléatoire), `OCT` (1 à 3 octaves) et `GATE` (durée
  de chaque note, 10 à 100 % de la division). Relâché, les écrans
  principaux reviennent (pattern, mutes, compteur) et les encodeurs
  règlent de nouveau la track, pendant que l'arpège joue.
- **Encodeur 4, PATTERN tenu** : `MOT`, le motif rythmique. `OFF` joue une
  note par division ; les autres (`GALO`, `OFFB`, `TRES`, `A332`, `SYNC`,
  `ROLL`, `LONG`, `ACID`, `RATC`, `HASA`, `CINQ`, `DOUZ`) posent l'arpège sur 1 à 16 pas, dessinés sur l'écran
  droit : colonne pleine = note accentuée, demi-colonne = note plus
  douce, point = silence, trait = la note précédente dure un pas de plus,
  colonne fendue en 2 ou 3 = ratchet (la note rejouée dans le pas),
  demi-colonne vide = note jouée une fois sur deux.
  Sur un silence la note attend : toutes les notes tenues sonnent. En
  1/16 un motif de 16 pas fait une mesure, calé sur celle de la DT2 ; un
  motif plus court (`CINQ`, 5 pas ; `DOUZ`, 12 pas) tourne contre la
  mesure, depuis le départ du transport. Les motifs
  s'écrivent dans `arp.motifs` de `config/default.yaml`.
- **Encodeur 5, PATTERN tenu** : `INV`, le renversement des accords.
  `OFF` : l'accord part de sa fondamentale. `1` et `2` : sa ou ses deux
  notes les plus basses montent d'une octave. `FIX` : toutes les notes
  restent dans l'octave au-dessus du pad tenu ; sous une progression les
  accords s'enchaînent sans sauter de registre, et avec `CHD OFF` la
  ligne de basse reste elle aussi dans cette octave. Les presets se
  rappellent aux pads (plus bas).
- **Encodeur 6, PATTERN tenu** : `CHD`, les accords. `OFF` : chaque pad
  tenu apporte sa note. Sinon un pad = un accord, pris dans la gamme de
  la banque, et l'arpège en joue les notes : `TRI` (1-3-5), `7TH`
  (1-3-5-7), `SUS2` (1-2-5), `SUS4` (1-4-5), `PWR` (1-5-8). En la# éolien,
  `TRI` sur le pad la# joue la# réb fa, sur le pad réb : réb fa lab. Un
  doigt suffit ; plusieurs pads tenus ajoutent leurs accords. Se combine
  avec le motif, et se garde dans les presets.
- **Encodeurs 7 et 8, PATTERN tenu** : `PRG`, la progression d'accords,
  et `BAR`, la durée de chaque accord (`1/2`, `1`, `2` ou `4` mesures).
  `PRG OFF` : rien ne bouge. Sinon le pad tenu suit une suite de degrés
  dans la gamme de la banque, tout seul, calé sur le transport : `1637`
  sur le pad de la tonique en éolien joue i, VI, III, VII, un accord par
  durée `BAR`, en boucle. Le degré 1 est la note du pad : un autre pad
  décale toute la suite. Les degrés 5 à 7 passent sous le pad. Avec `CHD
  OFF` c'est la note seule qui se déplace (ligne de basse). Les
  progressions s'écrivent dans `arp.progressions` de
  `config/default.yaml` (`1637`, `1765`, `1645`, `1474`, `1516`, `1716`).
- **Accord en cours** : tant qu'une progression joue, l'écran gauche
  montre ses degrés à la place de la banque, celui de l'accord en cours en
  vidéo inverse, puis le nom de l'accord (`Gb`, `Bbm`, `Cm7b5`… ; la note
  seule avec `CHD OFF`). Plusieurs pads tenus : l'accord du premier.

![Mode ARPG, progression 1637 sur le pad de la tonique en Bb phrygien : deuxième accord, le 6 en inverse, Gb](../manual/img/18-progression.png)
- **Pads, PATTERN tenu** : la banque des 16 presets, un par pad. Un pad
  rappelle son preset ; **SHIFT + pad** y écrit les réglages courants
  (ordre, octaves, gate, division, motif, renversement, accord,
  progression et sa durée), sans confirmation, sous le nom
  `U` + numéro du pad (`U03`). Pad faiblement allumé : emplacement
  occupé ; plein : le preset courant ; éteint : vide. Pendant l'appui les
  pads ne jouent pas : pour changer de preset en jouant, garder l'arpège
  avec le maintien (NOTE REPEAT). Les presets sauvés sont gardés sur la
  machine (`state/arp-presets.json`), communs à tous les projets ; ceux de
  `arp.presets` de `config/default.yaml` remplissent les pads 1 à 8 tant
  qu'on n'a rien sauvé dessus.
- **Boutons d'écran 1-8** : la division (1/4 à 1/64), comme le note
  repeat, PATTERN tenu ou non.
- **Pression** : appuyer plus fort sur un pad accentue sa note.
- **NOTE REPEAT** : maintien (LED allumée). L'arpège continue pads
  relâchés ; frapper un pad alors qu'aucun n'est tenu remplace les notes,
  en frapper un pendant qu'un autre est tenu l'ajoute. Pour un nouvel
  accord, poser les pads et les tenir un instant avant de relâcher.
- **Sortir** : un appui bref sur PATTERN revient au clavier, PAD MODE au
  kit MPC ; l'arpège et son maintien s'arrêtent.

La DT2 reçoit des notes ordinaires : en LIVE REC, l'arpège s'enregistre
dans le pattern de la track.

## 11. Enregistrer sur la DT2

1. **GRID → off** : la DT2 quantize l'enregistrement elle-même.
2. Sur la DT2 : `[RECORD] + [PLAY]` (LIVE REC).
3. Jouer : clavier sur la track sélectionnée, encodeurs en p-locks.

**À vérifier** (sonde `scripts/dt2_mpc_probe.py`, SPEC questions 16-17) :
les notes envoyées sur le canal d'une track qui n'est pas la track active
s'enregistrent-elles ? Et la tranche jouée en MPC ? En attendant, le plus
sûr est d'enregistrer sur la track active de la DT2 (SELECT + pad 16).

## 12. La boucle de gestes (REC)

Le Pi garde ce que les mains font et le rejoue en boucle : frappes de
pads avec leur pression, encodeurs, réglages de l'arpège, division,
maintien, rappel de preset. Brouillon en mémoire, perdu à l'extinction et
au changement de projet : pour garder, passer la DT2 en LIVE REC pendant
un tour.

1. DT2 lancée. **REC tenu + bouton d'écran 1 à 4** : 1, 2, 4 ou 8 mesures
   (8 au départ, boucle vide seulement).
2. **REC** : `ARM` à l'écran droit, LED clignotante ; la boucle part au
   premier temps de la mesure suivante (`REC`, LED pleine). Jouer.
3. Au bouclage, ce qui vient d'être joué se rejoue ; tant que REC est
   allumé, les nouveaux gestes s'ajoutent (overdub).
4. **REC** : lecture seule (`LOOP`, LED faible), les mains jouent
   par-dessus sans rien enregistrer. **REC** encore : overdub.
5. **SHIFT + pad 1** : annule le dernier geste enregistré (`UNDO CUT T10`),
   un de plus à chaque appui. **SHIFT + pad 2** : le rétablit.
6. **SHIFT + REC** : coupe la boucle sans la vider (`OFF`, LED éteinte),
   pour un break. **SHIFT + REC** ou **REC** : elle repart de son début à
   la mesure suivante, en lecture.
7. **ERASE** : vide la boucle.

`LOOP` et `ARM` clignotent au temps à l'écran droit ; `REC` et `OFF`
restent fixes.

L'écran droit montre la mesure de la boucle (`L 5 / 8`). Un encodeur
tourné à la main fait taire la boucle sur ce paramètre jusqu'à la fin du
tour. Stop de la DT2 : la boucle se tait ; Start : elle repart de son
début.

## 13. Aide-mémoire

| Geste | Effet |
|---|---|
| Pad | kit MPC, ou clavier sur la track sélectionnée |
| PAD MODE | MPC ↔ clavier ; sous SOLO : sortie de SOLO |
| GROUP A-H | banque courante (sans envoi) |
| SELECT + pad | track des encodeurs et du clavier (16 = track active DT2) |
| MUTE + pad | mute / ouvre la track |
| SOLO | perform verrouillé : tap sur pad n = ajoute / retire la track n |
| SHIFT + encodeur | réglage temporaire, rendu au relâché de SHIFT (PB : au centre) |
| BROWSE ◀ ▶ | page d'encodeurs |
| SHIFT + BROWSE | sélection de projet (transport arrêté) |
| Flèches de transport | octave du clavier |
| GRID | quantize off / 1/16 / 1/8 |
| SWING + maître | swing |
| NOTE REPEAT (+ SHIFT) | repeat tenu (verrouillé) ; boutons d'écran = division |
| PATTERN | appui bref : mode ARPG ↔ clavier (pads tenus arpégés) ; tenu en ARPG : config, encodeurs 1-8 = ORD, OCT, GATE, MOT (motif), INV (renversement), CHD (accord), PRG (progression), BAR (durée d'un accord), pad n = preset n, SHIFT + pad n = sauver dans n ; boutons d'écran = division, NOTE REPEAT = maintien |
| Boutons d'écran 1-4 | focus du menu GAMME, TRACK, QUANT, PHRASE |
| Encodeur maître | valeur de l'entrée au focus ; appui = entrée suivante |
| SHIFT + PLAY | phrase à 1 à la barre suivante |
| SHIFT + GROUP n | recalage au bloc n |
| REC | boucle de gestes : armer, puis lecture seule, puis overdub ; tenu + bouton d'écran 1-4 = 1, 2, 4, 8 mesures |
| SHIFT + pad 1 / pad 2 | boucle : annuler / rétablir le dernier geste |
| SHIFT + REC | boucle : couper sans vider, puis relancer à la mesure suivante |
| ERASE | vide la boucle |
| SHIFT + ERASE tenus 2 s | extinction propre du Pi (sur le Pi seulement) ; relâcher avant annule |

PLAY et REC de la MK2 n'envoient ni Start ni Stop : la DT2 reste maître du
transport. Les boutons sans rôle ont leur LED éteinte.
