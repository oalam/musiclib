---
tags: [digitakt, kb, tutos]
theme: Grave sur Mac, hub, arbitrages, stack Live 12 Intro, pont Overbridge avec la DT2, pièges et exercices du tuto en six chapitres
lot: 4
ordre: 0
source: "échange de travail du 2026-10-29 (stack retenue) et du 2026-11-04 (passage à Live 12 Intro, pont Overbridge) ; page Ableton compare-editions et manuel Live 12 (export, Compressor) lus le 2026-11-04"
auteur: Tom (stack, arbitrages), rédaction à vérifier dans Live
modele: DT2
os: "1.17"
stack: [Ableton Live 12 Intro, Overbridge, Vital, Maschine Drumsynth Kick, Kick 3, iZotope Trash Lite, SPAN, Acid V]
statut: draft
updated: 2026-11-04
---

# Grave sur Mac — hub : arbitrages, stack Live, pont Overbridge, pièges, exercices

**En une phrase** : un seul projet Live au tempo du set fait deux choses à
la fois, **écouter la DT2** (ses 16 tracks arrivent séparées par
Overbridge, on mesure, on enregistre, on compare) et **fabriquer les
samples du grave** (kick, rumble, kickbass, basse, chacun sur sa piste avec
sa chaîne) ; un sample validé part vers la machine soit en direct
(`[SAMPLING]` `SRC` = USB), soit en fichier WAV mono 48 kHz nommé avec sa
note, déposé dans la banque et envoyé par Transfer, pour devenir le kick de
la track 1, le rumble de la 2 et la basse de la 9.

Cette fiche est la version « stack concrète » de deux fiches KB qui restent
la référence des gestes machine : [[../../fiches/3-sons-transitions/11-kick-mental-vst]] (kick fabriqué en
VST, joué sur la 1) et [[../../fiches/3-sons-transitions/09-rumble-grave]] (gestes DT2 du §9, repères
chiffrés des sources, dépannage). Les décisions sur le grave sont prises
dans la [[../../../doctrine]] et dans les KT, elles ne sont pas rediscutées
ici. Format : lot 4 « Sound design préparatoire » de [[../_index]], un hub
(cette fiche) et six chapitres.

**Historique.** Le lot a été écrit pour Reaper (recette maison 3, découpée
le 2026-10-31). Le 2026-11-04 le DAW retenu devient **Ableton Live 12
Intro** et le projet modèle gagne un second rôle, le pont Overbridge
avec la DT2. Intro plafonne à 16 pistes et 2 retours, sans EQ Eight ni
Spectrum : le projet modèle est dimensionné pour ça (§1.3). Le hub est réécrit ; le chapitre 3 (kick) est transposé ; les cinq
autres chapitres sont **encore rédigés pour Reaper** et seront transposés
un par un (le chapitre 2 change de nom à cette occasion). Tant qu'un chapitre n'est pas transposé, lire ses
gestes avec le glossaire du §1.2 et le tableau d'équivalence du §1.

## Les chapitres

| Ch. | Fiche | Contenu | État |
|---|---|---|---|
| 2 | [[02-maison-grave-projet-live]] (Live, en cours) · [[03-maison-grave-projet-reaper]] (Reaper) | le projet modèle : construction clic par clic, pistes, durées au tempo, sidechain, saturation par bandes, mesure SPAN | **§2.4 transposé** (rack « Trash 3 bandes », 2026-11-06) ; le reste encore dans la version Reaper |
| 3 | [[04-maison-grave-kick]] | tuto kick dans Live : Drumsynth, Kick 3 par couches, **Vital multi-couche** (un oscillateur par couche, filtre et saturation par couche, macros et rack), chaîne de sortie en devices natifs, validation | **Live** (transposé le 2026-11-04) |
| 4 | [[05-maison-grave-rumble]] | tuto rumble : chaîne plug-in par plug-in sur la piste RUMBLE, deux départs de passe-haut, variante sample, couche sinus, rendu boucle ou un coup | Reaper, à transposer (entrée de piste et Compressor à la place des sends) |
| 5 | [[06-maison-grave-kickbass]] | tuto kickbass : Vital saturé ou sinus, Kick 3, limite de tempo vers le kick-sub, validation | Reaper, à transposer (peu de changements) |
| 6 | [[07-maison-grave-basse]] | tuto basse : Vital en contretemps (one-shot par note), trois couches Attack Magazine, ligne Acid V, validation | Reaper, à transposer (peu de changements) |
| 7 | [[08-maison-grave-rendu-dt2]] | rendu 48 kHz mono champ par champ, du rendu à la machine, chaîne de 16 kicks choisis à la vélocité (Grid 16) | Reaper, à transposer (fenêtre Export de Live, et ajout de la voie directe `SRC` = USB) |

Les sections 0 et 1 ci-dessous, puis 8 et 9, restent dans le hub ; les
renvois « §n » des chapitres suivent cette numérotation.

## 0. Ce qui est arbitré avant d'ouvrir Live

| Décision | Où | Conséquence dans le projet |
|---|---|---|
| Une seule architecture du grave à la fois : kickbass, kick + rumble, ou kick + basse | KT23 [[../../theorie/2-socle-harmonique-forme/06-kt-kickbass-contre-kick-basse]] | choisir l'architecture **avant** de dessiner le kick : elle fixe sa longueur et ce qu'on exporte (rumble ou basse, jamais les deux sous un kickbass) |
| Une seule note sous 120 Hz, mesurée sur la queue du kick ; rumble et basse sur la tonique ou la quinte | KT5 [[../../theorie/2-socle-harmonique-forme/01-kt-tonalite-du-grave]], doctrine §11 | le projet Live a une tonique ; tout s'accorde dessus ; la note va dans le nom du fichier et du preset |
| Le kick possède le sub (20-60 Hz), le rumble vit en 60-150 Hz, la basse au-dessus ou duckée ; mono sous 120 Hz | doctrine §9, [[../../fiches/3-sons-transitions/09-rumble-grave]] | passe-haut sur le rumble et la basse, pas sur le kick ; Utility en Mono sur la piste Main pour juger |
| Le grave d'abord, fini et validé seul, une passe puis on fige | doctrine §7 | une séance = une tonique, une architecture, un tempo ; réécoute à froid le lendemain, une correction, export |
| Un kick par bank, invariant dans la bank | doctrine §3 | une famille de kicks par tonalité (F#, G, A) plutôt qu'un kick repitché |
| Kick de 150-300 ms pour un rumble, kickbass qui tient jusqu'au kick suivant | [[../../fiches/3-sons-transitions/09-rumble-grave]], KT23 | la longueur se règle en ms au tempo du set, pas à l'oreille sur le clavier |
| Un seul projet Live modèle, deux rôles : pont Overbridge avec la DT2 et atelier de samples ; 16 pistes au plus (Intro) | cette fiche §1.3 (arbitré le 2026-11-04) | deux groupes de pistes, OB réduit au grave (main, 1, 2, 9) et SD, toujours présents ; le set de la machine s'écoute dans le même projet que les samples qu'on lui fabrique, au même tempo ; l'enregistrement multipiste du set a son propre template |
| Deux voies vers la machine : directe (`SRC` = USB) pour essayer, fichier + Transfer pour figer | [[../../fiches/3-sons-transitions/01-sampling-resampling]], [[08-maison-grave-rendu-dt2]] §7 | on n'exporte un fichier que pour un sample validé à l'oreille dans le pattern ; le +Drive ne reçoit pas de brouillons |

Les trois couches du kick (sub 30-60 Hz, thump 100-200 Hz, click au-dessus
de 2 kHz) sont décrites dans [[../../../../technique/anatomie-kick]] ; c'est
le vocabulaire utilisé ci-dessous.

## 1. La stack et le rôle de chacun

| Outil | Rôle ici | À savoir |
|---|---|---|
| **Ableton Live 12 Intro** | hôte, routing, sidechain, mesure, rendu, et pont avec la DT2 | **16 pistes audio + MIDI, 16 scènes, 2 retours**, AU / VST3 ; devices natifs utilisés ici : Compressor (sidechain intégré), EQ Three (deux coupures, pentes 24 ou 48 dB/oct, kill par bande), Auto Filter, Saturator, Reverb, Utility, Tuner, Limiter, Audio Effect Rack. **Pas dans Intro** : EQ Eight, Spectrum, Multiband Dynamics, Glue Compressor, Drum Buss, Overdrive, Operator, Max for Live. Conséquences : SPAN est le seul analyseur, EQ Three et Auto Filter font tous les filtres, Saturator fait tous les drives natifs, et le projet modèle tient en 16 pistes (§1.3). Drift (inclus) donne un sinus propre si on ne veut pas ouvrir Vital pour une couche sub |
| **Overbridge** (Elektron) | le plug-in « Digitakt II » dans Live : les 16 tracks et le main de la DT2 arrivent séparés sur des pistes audio ; l'audio de Live repart vers la DT2 pour `[SAMPLING]` `SRC` = USB | USB CONFIG = `OVERBRIDGE` sur la machine, Overbridge Engine lancé ; les sorties de track sont **sans les FX internes** ; détail dans [[../../fiches/5-midi/04-overbridge-live-vst]] et [[../../fiches/5-midi/03-audio-routing-overbridge]] |
| **Vital** | kickbass, basse sub et mid, kick synthétisé de A à Z, lignes | gratuit ; 3 oscillateurs, 2 filtres (dont ladder et diode), 6 enveloppes, distorsion intégrée ; monophonique à régler |
| **Maschine Drumsynth Kick** | kicks rapides, surtout tribe (moteurs Sub, Tronic, Dusty…) | pas un VST à part : se charge dans le plug-in **Maschine 2** inséré dans Live, sur un pad d'un groupe (voir [[../../fiches/5-midi/06-controleur-maschine]]) |
| **Kick 3** (Sonic Academy, démo puis achat) | le kick de référence par bank : enveloppes de pitch et de volume dessinées, click, note lue | cinq couches, chacune sub synthétisé ou sample, avec sa propre enveloppe de pitch et de volume ; 500 clicks ; EQ avec analyseur ; import d'un kick depuis un morceau entier (à vérifier sur la démo : limites d'export) |
| **Trash Lite** (iZotope) | distorsion lourde : kick saturé, rumble, basse | gratuit : module Trash (plus de 60 styles, pad XY entre quatre algorithmes), Randomize, Autogain / limiteur ; **monobande, sans Convolve**. Le multibande se fait dans Live avec un Audio Effect Rack à trois chaînes (§8) |
| **SPAN** (Voxengo) | analyseur : note de la queue, tenue du sub, bandes, corrélation | sur la piste Main et sur chaque piste pendant la mesure ; indispensable dans Intro, qui n'a pas Spectrum ; Tuner (natif) lit une note isolée |
| **Acid V** (Arturia) | ligne acid (track 10 sur la DT2) et basse acid en contretemps | filtre diode, accent et slide ; passe-haut au-dessus du sub quand un kickbass tient le grave |

Équivalences avec la stack Reaper des chapitres non transposés :

| Reaper (chapitres) | Live 12 Intro | Note |
|---|---|---|
| ReaComp, « Detector input » sur l'entrée auxiliaire | **Compressor**, bouton Sidechain, « Audio From » = piste KICK | plus de canaux 3/4 ni de second send : le sidechain est intégré au device |
| send de KICK vers RUMBLE (canaux 1/2) | **entrée de la piste RUMBLE** : « Audio From » = KICK, Monitor = In | une piste audio de Live peut écouter une autre piste directement |
| ReaEQ passe-haut / passe-bas | **Auto Filter** (LP / HP, 12 ou 24 dB/oct) pour une coupure précise ; **EQ Three** (deux coupures réglables, 24 ou 48 dB/oct, kill par bande) pour isoler une bande | pas d'EQ Eight dans Intro |
| ReaVerbate | **Reverb** | |
| JS Saturation, JS Soft Clipper | **Saturator** (courbes, Soft Clip) ; **Limiter** en fin de chaîne de sortie | pas de Drum Buss ni d'Overdrive dans Intro |
| JS 3-Band Splitter + pin connector + Joiner | **Audio Effect Rack** à trois chaînes, un EQ Three par chaîne (deux bandes tuées, pente 48), Trash dans la chaîne du corps | §8 |
| ReaTune | **Tuner** | |
| bouton Mono du master | **Utility** sur la piste Main, Mono (ou Bass Mono avec sa fréquence) | |
| Render (Cmd+Opt+R) | **Export Audio/Video** (Cmd+Shift+R) | §1.1 et [[08-maison-grave-rendu-dt2]] §7 |
| track template, project template | **Save Live Set as Template**, **Save as Default MIDI / Audio Track**, piste glissée dans la User Library | |
| dossier (folder) | **groupe de pistes** (Cmd+G) | |

### 1.1 Live, les notions dont ce projet a besoin

Live a deux vues de la même musique et un vocabulaire à lui. Les notions
ci-dessous couvrent tout ce que le lot demande ; chacune est reprise au
moment où on s'en sert. Raccourcis macOS, à vérifier dans Live à la
première séance (statut draft).

| Notion | Ce que c'est | Où / comment |
|---|---|---|
| **Session** et **Arrangement** | deux vues du même set : la Session est une grille de clips lancés à la main (pratique pour comparer trois kicks), l'Arrangement une timeline. Le projet modèle vit en **Arrangement** : c'est là que la sélection temporelle, le rendu et les pistes Overbridge ont un sens | Tab bascule ; une boucle d'une mesure en Arrangement = le pattern de la DT2 |
| **Piste** audio, MIDI, retour, Main | une piste MIDI porte un instrument (Vital, Kick 3, Maschine 2) et devient audio après lui ; une piste audio porte un fichier ou **l'entrée d'une autre piste** ; les retours sont partagés (comme les FX de la DT2) ; Main est la sortie | Cmd+T piste MIDI, Cmd+Shift+T piste audio, Cmd+Opt+T retour ; nom par double-clic |
| **Clip** | un bloc posé sur une piste : audio (WAV glissé depuis le navigateur ou le Finder) ou MIDI (des notes). C'est le pattern de la DT2 pour une seule track | en Arrangement : sélection temporelle puis Cmd+Shift+M insère un clip MIDI vide ; double-clic ouvre l'éditeur |
| **Éditeur de notes** | la grille où l'on dessine : grille 1/16 = les 16 pas d'une mesure DT2 ; double-clic pose une note, la bande du bas règle la vélocité ; **Fold** replie le clavier sur les notes utilisées | F#1 est la note 30, A1 la note 33 ; la note de la ligne du piano est celle jouée |
| **Chaîne de devices** (Device View) | les devices de la piste de gauche à droite = ordre du signal ; l'instrument en premier, filtres et compresseurs après. Même logique que SRC → FLTR → AMP → FX sur la DT2, mais l'ordre est libre et un device peut apparaître deux fois | Shift+Tab montre la vue ; glisser un device depuis le navigateur (Cmd+Opt+B) ; l'interrupteur en haut à gauche de chaque device le bypass |
| **Rack** | un conteneur de devices avec des **chaînes** parallèles et huit **macros** ; un Audio Effect Rack à trois chaînes, chacune réduite à une bande par un EQ Three, est le multibande de ce lot ; un Instrument Rack sauvegarde un son avec sa chaîne | sélectionner des devices, Cmd+G ; bouton Show/Hide Chains ; le rack se sauvegarde en preset `.adg` dans la User Library |
| **Entrée de piste et Monitor** | la section In/Out de chaque piste choisit sa source : une entrée de l'interface, **ou une autre piste** (Pre FX, Post FX, Post Mixer) ; Monitor = In fait écouter cette source en permanence. C'est ainsi que RUMBLE écoute KICK, et que les pistes OB écoutent la DT2 | Cmd+Opt+I montre la section In/Out |
| **Sidechain** | le Compressor (et le Gate) ont un bouton Sidechain : « Audio From » désigne la piste qui déclenche, avec le même choix Pre FX / Post FX / Post Mixer ; un EQ de sidechain et un bouton casque pour écouter le déclencheur | **Pre FX** pour que le kick muté ou baissé au fader déclenche encore (le kick fantôme de la doctrine §10) ; Lookahead à **0** |
| **Sends et retours** | un send dose ce qu'une piste envoie à un retour ; à réserver à ce qui se partage (une reverb d'ambiance) ; Intro n'en donne que **deux** ; le rumble **n'est pas** sur un retour, il a sa piste | Cmd+Opt+S montre les sends, Cmd+Opt+R les retours |
| **Sélection temporelle et boucle** | glisser dans la piste ou dans la règle ; Cmd+L fait de la sélection la boucle ; le bouton Loop de la barre de transport la joue en boucle ; Export rend par défaut la sélection | Espace lecture / stop ; Cmd+4 bascule l'aimantation à la grille |
| **Freeze et Flatten** | Freeze rend la piste en audio en gardant les devices modifiables ; Flatten remplace le tout par le clip audio rendu. C'est le « figer un kick traité » du lot, sans passer par Export | clic droit sur le nom de la piste |
| **Export Audio/Video** | écrire un WAV : « Rendered Track » = Main ou une piste précise, Render Start / Length = la sélection, **Convert to Mono**, Sample Rate 48000, PCM WAV 24 bits, Render as Loop pour une boucle de rumble, Normalize **off** pour le kick | Cmd+Shift+R ; champ par champ dans [[08-maison-grave-rendu-dt2]] §7 (à transposer) |
| **Modèles** | **Save Live Set as Template** range le projet dans Templates du navigateur ; **Save as Default MIDI / Audio Track** (clic droit sur le nom) fixe la piste qu'on obtient au Cmd+T ; une ou plusieurs pistes glissées dans la User Library deviennent un `.als` réutilisable (preset de piste). C'est le preset et le kit de la DT2 (doctrine §8) | menu File ; navigateur > Places > User Library |
| **Plug-in Overbridge** | le device « Digitakt II » (AU / VST3) posé sur une piste MIDI : il ouvre les sorties de la machine comme sources de pistes audio, synchronise le transport, et offre le retour audio vers la DT2 | §1.3 ; [[../../fiches/5-midi/04-overbridge-live-vst]] |

Deux réflexes à prendre tout de suite : **Cmd+Z annule tout, y compris un
réglage de device**, donc essayer sans peur ; et le **Utility en Mono** sur
la piste Main est le juge de paix du grave, à activer à chaque écoute
(Live n'a pas de bouton mono sur le Main).

### 1.2 Glossaire Live → Digitakt

| Live | Digitakt II | Différence utile |
|---|---|---|
| piste | track | une piste Live est polyphonique, mais Intro en donne **16** en tout ; on en met une par **rôle** (KICK, RUMBLE, BASS), pas par son, et dans le groupe OB seulement le main et le grave de la DT2 (1, 2, 9) |
| clip MIDI d'une mesure, grille 1/16 | pattern, 16 pas | pas de conditions ni de p-locks : les variations se font en dupliquant le clip (Cmd+D) |
| chaîne de devices | pages FLTR, AMP, FX + machine SRC | l'ordre est libre et un device peut apparaître deux fois (deux Auto Filter autour d'une distorsion) |
| piste RUMBLE qui écoute KICK (Audio From) | envoi reverb (FX send) | la reverb n'est plus partagée : le rumble a sa piste, sa reverb, sa saturation, son compresseur |
| Compressor, Sidechain « Audio From » = KICK | COMPRESSOR ROUTING + `SCS` = TRK1 | sur la DT2 un seul compresseur pour tout ; dans Live, un Compressor par piste duckée, chacun avec ses réglages |
| Audio Effect Rack à trois chaînes | (aucun équivalent, une track = une voix, un overdrive large bande) | c'est précisément ce que la DT2 ne sait pas faire et qui justifie de fabriquer le kick sur le Mac |
| Export de la sélection, ou Flatten | `[SAMPLING]` `SRC` = MAIN, `R.LEN` = 16 | le rendu est reproductible ; on peut refaire le même sample après avoir changé un réglage |
| sortie de Live vers la DT2 par Overbridge | `[SAMPLING]` `SRC` = USB | la DT2 échantillonne ce que Live lui envoie : la voie directe du §1.3 |
| pistes OB (Audio From = sorties du plug-in Digitakt II) | `USB OUT`, tracks séparées | les tracks sans leurs FX internes ; le rumble fait sur la machine n'arrive avec sa reverb que resamplé ; 15 sorties au plus dans un projet Intro |
| template, preset de piste, rack | preset, kit, pattern modèle | mêmes rôles |
| Utility en Mono sur Main | (écoute sur un sub mono) | la DT2 n'a pas de bouton mono : le contrôle se fait ici |

### 1.3 Le projet modèle, pont avec la DT2

Le projet modèle (chapitre 2, à transposer) a deux groupes de pistes qui
ne se mélangent pas, au tempo du set, en 48 kHz :

| Groupe | Pistes | Rôle |
|---|---|---|
| **OB** (5 pistes) | une piste MIDI « DT2 » qui porte le plug-in Digitakt II ; quatre pistes audio « OB MAIN », « OB 1 KICK », « OB 2 RUMBLE », « OB 9 BASS », Audio From = la sortie correspondante du plug-in, Monitor = In | écouter la DT2 et mesurer son grave (l'étalonnage de la doctrine §9 ne demande que la 1 et la 9) ; comparer un sample fabriqué avec le grave du set, au même tempo, sur SPAN |
| **SD** (5 pistes) | KICK, RUMBLE, KICKBASS, BASS, ACID, chacune avec sa chaîne (chapitres 3 à 6) | fabriquer les samples du grave |

Dix pistes sur les seize d'Intro ; les six restantes servent aux essais
(un deuxième kick en A/B, une piste OB de plus pour une track précise, un
groupe). **L'enregistrement multipiste du set** ([[../../fiches/5-midi/04-overbridge-live-vst]])
ne tient pas dans ce projet : il a son propre template « OB
enregistrement », la piste du plug-in plus quinze pistes audio, soit les
tracks 1 à 15 de la grille, la 16 (réserve / MIDI, doctrine §1) étant
sacrifiée et le main stéréo pris en secours sur la sortie physique de la
DT2. *À vérifier dans Live* : si la piste du plug-in et les groupes
comptent dans les seize, et si Overbridge sait n'exposer que les sorties
choisies.

Trois circuits entre les deux boîtes :

1. **DT2 → Live** (groupe OB). USB CONFIG = `OVERBRIDGE`, Overbridge
   Engine lancé, Live maître du transport. Sert à l'étalonnage demandé par
   la doctrine §9 (la track 1 sur SPAN, la 9 à côté), à l'enregistrement
   multipiste du set ([[../../fiches/5-midi/04-overbridge-live-vst]]), et à l'**A/B** : le kick
   fabriqué sur KICK contre le kick en place sur la track 1, solo de l'une
   puis de l'autre, Utility en Mono. La façade reste sur la sortie main de
   la DT2 ; les pistes OB n'ont rien à faire dans le Main de Live pendant
   un set (mute du groupe).
2. **Live → DT2 en direct** (essai). La piste SD en solo est envoyée vers la
   DT2 par le retour audio du plug-in Overbridge ; sur la machine,
   `[SAMPLING]` avec `SRC` = USB, `R.LEN` sur la longueur voulue (un temps
   pour un kick, 16 pas pour une boucle de rumble), `[REC]` au lancement de
   la boucle de Live ([[../../fiches/3-sons-transitions/01-sampling-resampling]]). Le sample est en RAM,
   posé sur la track 1 ou 2 **dans le pattern du set**, à l'oreille, en
   deux minutes, sans fichier ni Transfer. Niveau du retour USB et chemin
   exact dans le plug-in (vidéo Synthackers 34:32 citée dans
   [[../../fiches/5-midi/03-audio-routing-overbridge]]) : *à vérifier à la première séance*.
3. **Live → fichier → +Drive** (figer). Quand le sample tient dans le
   pattern : Export de la piste en WAV mono 48 kHz 24 bits, nommé avec le
   style, la note et le tempo, rangé dans la banque (`SoundDesign/`,
   [[../../../kt-banque-samples]]), réanalysé, exporté par Transfer : le
   circuit du [[08-maison-grave-rendu-dt2]] §7. Le projet Live et les presets
   restent la source ; le fichier est la version figée.

La boucle de travail d'une séance : fabriquer sur SD (chapitres 3 à 6) →
essayer par le circuit 2 dans le pattern, depuis la machine → écouter le
résultat qui revient par le circuit 1, contre le reste du set → corriger
sur SD → une fois validé, figer par le circuit 3. Un sample pris par le
circuit 2 et gardé en RAM sans passer par le circuit 3 est perdu au
prochain chargement de projet : la règle est « essai en RAM, validé en
fichier ».

Latence : elle ne compte que pour le circuit 1 en jeu (monitoring des
pistes OB) ; pour fabriquer et échantillonner, elle est sans effet, la DT2
coupe au seuil ou au `[REC]`. Les trois modes USB s'excluent : en
`OVERBRIDGE`, `USB IN` / `USB OUT` du mode class compliant n'existent pas,
tout passe par le plug-in.

## 8. Pièges propres à la stack

- **Trash Lite est monobande** : saturer un kick entier mange le sub.
  Toujours dans un **Audio Effect Rack à trois chaînes**, avec le même
  **EQ Three** dans chacune (FreqLow 90-100 Hz, FreqHi 2-3 kHz, pente 48)
  et deux bandes tuées par chaîne : SUB garde Low seul, BODY garde Mid seul
  puis Trash, CLICK garde High seul ; les trois chaînes se somment dans le
  rack. Le même device aux mêmes coupures dans les trois chaînes est ce qui
  donne la meilleure chance d'une somme plate au croisement ; le
  contrôler sur SPAN avec Trash bypassé (pas de Multiband Dynamics dans
  Intro pour faire mieux). Convolve et le multibande sont dans la version
  payante de Trash, non nécessaire ici. Construction clic par clic, macros
  de coupure et réglage de Trash : [[02-maison-grave-projet-live]] §2.4.
- **Chaîne SUB oubliée ou Trash sur la mauvaise chaîne** : au solo de la
  chaîne SUB (bouton S dans la liste des chaînes) on ne doit entendre qu'un
  sinus propre ; Trash ne se pose jamais sur SUB.
- **Compressor** : « Audio From » laissé sur Post Mixer suit le fader et le
  mute de KICK : un kick fantôme baissé au fader cesse de ducker. Mettre
  **Pre FX**. Lookahead à **0 ms** (1 ou 10 ms avancent le creux avant
  l'attaque et le kick perd son punch). Mode Peak, pas RMS, pour suivre
  l'attaque. Makeup inaccessible en sidechain externe : régler Output à la
  main.
- **RUMBLE sans son** : Audio From de la piste RUMBLE pas réglé sur KICK, ou
  Monitor laissé sur Auto / Off au lieu de **In**.
- **Vital** : randomisation de phase à 0 sur chaque oscillateur, voices 1,
  unisson 1 sur tout ce qui descend sous 120 Hz ; une basse en unisson
  stéréo disparaît en mono.
- **Export** : Normalize off pour le kick et le kickbass (garder la marge,
  la DT2 sature encore à l'overdrive) ; Render as Loop **off** pour un
  one-shot (sinon la queue est repliée au début du fichier) et **on** pour
  une boucle de rumble ; « Include Return and Main Effects » off (SPAN et
  Utility du Main n'ont rien à faire dans le sample) ; Sample Rate 48000
  et projet en 48 kHz dans les préférences audio, sinon Live rééchantillonne.
- **Overbridge** : sorties de track **sans les FX internes** (reverb,
  delay, compresseur) : un rumble fait sur la machine ne s'entend dans OB
  que resamplé ; USB CONFIG = `OVERBRIDGE` exclut le mode class compliant ;
  Overbridge Engine à lancer avant Live ; plug-in AU / VST3 à activer dans
  les préférences Plug-Ins de Live ; latence à régler sur le buffer de
  l'interface du Mac, uniquement si on joue à travers Live.
- **Sample pris en `SRC` = USB** : il n'est qu'en RAM ; figer par fichier
  (circuit 3) dès qu'il est validé, ne pas compter sur un enregistrement
  du projet DT2 pour le retrouver dans la banque.
- **Intro, pas Standard ni Suite** : 16 pistes et 2 retours, d'où le
  groupe OB réduit et le template d'enregistrement à part (§1.3) ; pas
  d'EQ Eight (Auto Filter et EQ Three font tout), pas de Spectrum (SPAN),
  pas de Multiband Dynamics, Glue, Drum Buss ni Overdrive (Saturator) ;
  pas de Max for Live, donc pas de device LFO ni d'Envelope Follower : le
  ducking et les mouvements se font au Compressor et aux enveloppes des
  instruments. Pas d'Operator : Drift ou Vital pour un sinus. Si un jour
  une limite gêne vraiment, c'est le nombre de pistes, et la réponse est
  Standard (pistes illimitées, EQ Eight, Spectrum), pas Suite.
- **Drumsynth** : les paramètres changent de nom d'un moteur à l'autre ;
  rendre et mesurer plutôt que de se fier aux noms. Le plug-in Maschine 2
  demande le logiciel Maschine installé, pas seulement le contrôleur.
- **Kick 3 en démo** : vérifier ce que la démo autorise (export, sauvegarde
  de presets) avant de construire la famille de kicks ; sinon construire
  dans Vital ([[04-maison-grave-kick]] §3.3) et transposer plus tard.
- **Repitch** : plus de deux ou trois demi-tons dénature un kick ; une
  famille par tonalité, exportée depuis le projet.
- **Deux architectures à la fois** dans le projet : KICKBASS démuté avec
  BASS sur la même tonique bat et masque (KT23, exercice 3). Le projet
  modèle n'a jamais plus d'une des trois combinaisons audible.
- **Enceintes de bureau** : tout ce qui est écrit ici se juge au casque
  fermé, sur un sub, puis en mono et au téléphone.

## 9. Exercices

0. **Échauffement Live (20 min).** Construire le projet modèle : groupe OB
   (plug-in Digitakt II, OB MAIN, OB 1, OB 2, OB 9 en Audio From) et
   groupe SD avec un seul kick (Vital, sinus, recette C) et une seule piste
   RUMBLE (Audio From = KICK, Monitor In, Auto Filter passe-haut, Reverb,
   Trash, Compressor en sidechain Pre FX depuis KICK). Vérifier que la
   jauge de réduction du Compressor plonge à chaque kick ; puis sur KICK,
   le rack à trois chaînes, et au solo de SUB un sinus propre. Rendre une
   mesure en mono 48 kHz et la rouvrir dans le navigateur. Enfin
   l'envoyer par `SRC` = USB sur la track 1 d'un pattern vide. Tant que la
   jauge ne bouge pas, que le fichier n'a pas la bonne longueur ou que la
   DT2 n'échantillonne rien, le reste du lot attendra. Sauvegarder en
   template.
1. **Trois longueurs, un kick (10 min).** Recette B ou C, tonique F#,
   165 BPM : queue 70, 180 et 300 ms. Avec la basse Vital en contretemps
   démutée : garder celle qui la laisse respirer ; noter la tenue du sub
   des trois sur SPAN.
2. **Deux départs de rumble (10 min).** Même kick, passe-haut avant Reverb
   à 30 Hz puis à 120 Hz, tout le reste identique ; rendre les deux
   boucles (Render as Loop), comparer au même niveau sous le kick, au
   casque puis en mono. Garder celle qui laisse le sub au kick.
3. **Kickbass saturé contre kick-sub (10 min).** Vital, F#, à 160 puis à
   170 BPM : à 160 le kickbass saturé tient ; à 170 raccourcir la note et
   le decay jusqu'à ce que le kick suivant sorte propre, puis essayer le
   kick-sub. Mesurer la tenue du sub des deux à chaque tempo.
4. **Tonique, quinte, tierce (5 min).** Basse Vital en contretemps sur F#,
   C# puis A sous le kick F# : entendre le battement sur la tierce, la
   remonter d'une octave, conclure (KT5).
5. **A/B avec la chaîne Python (5 min).** Même kick dans `sounddesign.py`
   preset `gritty` et dans Live avec les valeurs du [[05-maison-grave-rumble]]
   §4.1 ; au même niveau, écouter ce que Trash et Reverb font de différent
   du tanh et de Freeverb, et noter dans [[../../../../sounddesign/rumble]] ce
   qui vaut d'être porté dans un preset.
6. **Aller-retour par les deux voies (10 min).** Le même kick envoyé à la
   DT2 par `SRC` = USB puis par fichier et Transfer, posés sur les tracks 1
   et 3 du même pattern ; écouter les deux dans Live par le groupe OB, à
   niveau égal, sur SPAN : s'il y a un écart (niveau, durée, bruit), noter
   lequel et régler le retour USB avant de s'en servir pour les essais.

## Ressources

- Recettes et repères chiffrés des sources (Myloops, Futureproof, Attack
  Magazine, Gearnews, Bonedo, Elektronauts) : rassemblés dans
  [[../../fiches/3-sons-transitions/09-rumble-grave]] et [[../../../veille-theorie]] §F ; valeurs données pour
  125-140 BPM, recalées ici avec la table du
  [[03-maison-grave-projet-reaper]] §2.2.
- Ableton, *Compare editions* (Live 12) :
  <https://www.ableton.com/en/live/compare-editions/> `[V]` 2026-11-04 :
  devices par édition (Intro : Compressor, EQ Three, Auto Filter,
  Saturator, Reverb, Utility, Tuner, Limiter, Erosion, Redux, Audio Effect
  Rack, Drift, Simpler, Drum Rack, Impulse ; 16 pistes, 16 scènes, 2
  retours ; Standard ajoute EQ Eight, Spectrum, Multiband Dynamics, Glue,
  Drum Buss, Overdrive et les pistes illimitées ; Suite seulement :
  Operator, Roar, Pedal, Hybrid Reverb, Echo, Max for Live).
- Ableton, manuel Live 12, *Managing Files and Sets* (Export Audio/Video,
  templates, pistes glissées dans la User Library) :
  <https://www.ableton.com/en/live-manual/12/managing-files-and-sets/>
  `[V]` ; *Live Audio Effect Reference*, section Compressor (sidechain,
  Lookahead 0 / 1 / 10 ms, Peak / RMS) :
  <https://www.ableton.com/en/live-manual/12/live-audio-effect-reference/>
  `[V]` (Compressor seulement ; Utility, Saturator, Spectrum non relus).
- Ableton, *Make custom multi-band effects racks in Live* :
  <https://www.ableton.com/en/blog/make-custom-multi-band-effects-racks-live>
  `[V]` (principe seulement : rack, une bande filtrée par chaîne).
- Overbridge et DT2 : [[../../fiches/5-midi/04-overbridge-live-vst]], [[../../fiches/5-midi/03-audio-routing-overbridge]],
  [[../../fiches/3-sons-transitions/01-sampling-resampling]] ; vidéo Synthackers *Digitakt II now has
  Overbridge* <https://youtu.be/ghWoEDlLwKA?t=2072> « Routing audio from
  DAW into Digitakt II » (34:32) `[R]` et <https://youtu.be/ghWoEDlLwKA?t=1441>
  « Multitracking separate tracks » (24:01) `[R]` ; Zonal Audio, *The big
  Elektron Overbridge tutorial* <https://youtu.be/NYLRBTIsoDo> `[R]`.
- MusicTech, *Sonic Academy Kick 3 review* :
  <https://musictech.com/reviews/plug-ins/sonic-academy-kick-3-review/>
  (cinq couches sub ou sample, enveloppes par couche, pitch tracking des
  queues, EQ avec analyseur, import depuis un morceau).
- Sound On Sound, *iZotope Trash (2024)* :
  <https://www.soundonsound.com/reviews/izotope-trash-2024> (modules Trash
  et Convolve, bandes, et ce que **Trash Lite** gratuit contient : Trash,
  Randomize, Autogain / limiteur).
- Elephorm, *Guide complet sur le Drumsynth Kick* (FR, moteurs Sub, Tronic,
  Dusty, Rasper) :
  <https://www.elephorm.com/formation/apprendre-maschine-2x-tutoriel-video-en-ligne/guide-complet-sur-le-drumsynth-kick>
  ; manuel Maschine, section Drum Synths > Kick, pour les paramètres exacts.
- Tutos vidéo DAW non visionnés (kick mental en Serum 2 / Ableton, acid
  line en devices natifs) listés dans [[../../fiches/3-sons-transitions/11-kick-mental-vst]] et
  [[../../fiches/5-midi/05-midi-vst]].

## Liens

[[../../../../technique/anatomie-kick]] · [[../../../../technique/sound-system-free-party]] ·
[[../../../../sounddesign/rumble]] · [[../../fiches/3-sons-transitions/11-kick-mental-vst]] ·
[[../../fiches/3-sons-transitions/09-rumble-grave]] · [[01-maison-rumble-dans-le-kick]] ·
[[../../fiches/5-midi/04-overbridge-live-vst]] · [[../../fiches/5-midi/03-audio-routing-overbridge]] ·
[[../../fiches/3-sons-transitions/01-sampling-resampling]] · [[../../fiches/5-midi/05-midi-vst]] · [[../../fiches/5-midi/06-controleur-maschine]] ·
KT5 [[../../theorie/2-socle-harmonique-forme/01-kt-tonalite-du-grave]] · KT21
[[../../theorie/1-socle-rythmique/06-kt-basses]] · KT23
[[../../theorie/2-socle-harmonique-forme/06-kt-kickbass-contre-kick-basse]] ·
[[../../../doctrine]] §1, §3, §7, §9, §10, §11

#digitakt #kb #tutos #sounddesign #kick #rumble #kickbass #basse #overbridge
