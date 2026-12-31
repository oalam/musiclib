# État d'avancement

Chaque slice de SPEC.md (table « Phases ») livre sa partie du manuel.
Versions dans CHANGELOG.md, cadrages et arbitrages dans ARBITRAGES.md.

| Slice | Ce qu'elle a livré | Note du manuel |
|---|---|---|
| 1.A | moteur, patchs, rendu en fichier, banc de charge | « Prise en main », « Écrire un patch », « Mesurer la charge » |
| 1.B | app Mac jouée en MIDI | « Jouer le synthé sur le Mac » |
| 2 | types de case (phase, sync, anneau), phase à la note | « La matrice », « Opérateurs » |
| 3.A à 3.C | routes, enveloppes libres, LFO, LFO en bande audio | « Modulation » |
| 4 | deux filtres par voix, 28 types | « Filtres » |
| 5.A à 5.C | tables à plusieurs cycles, morphing spectral, liste de formes | « Tables d'onde » |
| 5.D | tables lues dans des fichiers WAV de `tables/` | « Tables d'onde », « Tes propres tables » |
| 6.A, 6.C | mutants | « Mutants » |
| 6.B | jeu à une voix, glissement, accent | « Voix et jeu » |
| 6.D, 6.H.1 à 6.H.4 | résonateur : `MODAL`, `STRING`, `SYMPA`, `SYMPA Q`, `FM`, `STRING REV` | « Résonateur » |
| 6.E, 6.G | source Plaits, 17 modèles | « Source Plaits » |
| 7.B | effets de la partie sans clock (`FILT`, `KILL`, `LOFI`, `COMB`, `CHOR`, `NOISE`, `GAIN`), limiteur de sortie | « Effets » |
| 7.C | bus commun : delay et réverbe, envois `DLY` et `REV`, réglages `bus.*` | « Bus : delay et réverbe » |
| 7.D | effets calés sur la clock (`GATE`, `DROP`, `FLNG`), position comptée depuis le Start MIDI | « Effets », « Les effets calés sur la clock » |
| 7.E | modulation des effets : case `LFO` calée sur la clock, routes vers `fxN.value` | « Effets », « Moduler un effet » |
| 7.F | saturation à 12 types : `DIST`, son type (`fx.dist.type`, l'ancienne case `DIST2`), filtre avant ou après, biais, mélange | « Effets », « La saturation `DIST` » |
| 8.C | fenêtre à deux écrans, réglage des pages au clavier du Mac, sauvegarde du patch | « Jouer le synthé sur le Mac » |
| 8.D | valeurs jouées sur les écrans : curseurs d'enveloppe et de LFO, dessins qui suivent la modulation | « Jouer le synthé sur le Mac », « Les valeurs jouées » |
| 8.E.3 | pages de la source et du résonateur sur les écrans | « Source Plaits », « Résonateur » |
| 8.E.2 | pages des effets et du bus sur les écrans, effet d'une case changé au clavier | « Effets », « Bus : delay et réverbe », « Jouer le synthé sur le Mac » |
| 8.C (suite) | patch et dossier voisins par `Alt` + flèches | « Jouer le synthé sur le Mac » |
| 8.F | vignettes larges à la manière Elektron : un dessin pour plusieurs cases, un pictogramme par modèle de source et de résonateur | « Jouer le synthé sur le Mac » |
| 10 (lot 1) | bibliothèque rangée par rôle : 47 instruments dans `bass/`, `acid/`, `lead/`, `pad/`, `keys/`, `perc/`, `fx/` ; les 74 patchs d'essai dans `essais/` | « Écrire un patch », « La bibliothèque de patchs » |
| 10 (lot `exp/`) | 10 instruments chauds et expérimentaux sur les tables tierces et les listes de matrices | « Écrire un patch » |
| 9.A | moteur à deux parties : un patch chacune, réservoir de 16 voix partagé, plancher de 4 voix, niveau et panoramique par partie ; rendu à deux patchs | « Comprendre le moteur », « Deux parties » |
| 9.B | deux parties dans l'app : canal MIDI par partie, touches `1` / `2`, repère `P1` / `P2`, `session.json` | « Jouer le synthé sur le Mac », « Deux parties » |
| 11.A | LFO à pas (`step`, objet `steps` du patch), hauteur par opérateur `opN.pitch` | « Modulation », « Le LFO à pas » |
| 11.B | édition des pas d'un LFO dans la fenêtre : module `STEPS`, case `LEN` | « Modulation », « Le LFO à pas » |
| 10 (lot 2) | 24 instruments de plus, 71 en tout, dont dix kicks du tribe au hardtek | « Écrire un patch », « La bibliothèque de patchs » |
| 12.A à 12.C | tables de fichier à l'encodeur `TBL`, par dossier ; `Ctrl` + `TBL` change de dossier ; tables inutilisées retirées de la mémoire ; banque akwf triée en sous-dossiers | « Tables d'onde », « Parcourir les tables dans l'app » |
| 8.H | routes de modulation dans la fenêtre : module `MOD`, pages `MOD1` à `MOD4`, une case par route ; `Ctrl` + encodeur pour la source, `Alt` pour la destination | « Modulation », « Régler les routes dans l'app » |
| 8.G | cases de la matrice dans la fenêtre : pages `MATRIXA`, `MATRIXB` (profondeur à l'encodeur, type avec `Ctrl`) et `MATRIXOUT` (niveaux de sortie), sur l'emplacement le plus proche de `POS` ; un emplacement touché est sauvé en cases | « Matrice », « Régler la matrice dans l'app » |
| 16.A | fenêtre en panneau : bandeau (état, afficheur des deux patchs, boutons), colonne `PARTS`, encodeurs dessinés, focus clavier pris d'office | « Jouer le synthé sur le Mac », « La fenêtre » |
| 16.B | schéma de la voix : un bloc par module dans l'ordre du son, module affiché allumé, opérateurs rangés d'après la matrice, routes du module affiché | « Jouer le synthé sur le Mac », « Le schéma de la voix » |
| 16.C | oscilloscope de sortie : une période de la note jouée, crête en dBFS | « Jouer le synthé sur le Mac », « L'oscilloscope de sortie » |
| 16.D | cadre `MATRIX` : frise des emplacements, grille 4 x 4, blocs d'opérateur enrichis | « Jouer le synthé sur le Mac », « Le cadre `MATRIX` » |
| 21.A | commandes de la MK2 reçues par le port MIDI (partie, zone, page, encodeurs), huit zones ; à essayer avec `mr-brain` | « Jouer le synthé sur le Mac », « Régler un son depuis la MK2 » |
| 21.E | choix du patch depuis la MK2 (BROWSE tenu, encodeur maître, flèches de famille) ; à essayer avec `mr-brain` | « Régler un son depuis l'app du Mac » |
| 21.D | écrans de la fenêtre envoyés à `mr-brain` pour la MK2 ; à essayer avec `mr-brain` | « Régler un son depuis la MK2 » |
| 16.E | note « Jouer le synthé sur le Mac » reprise sur la fenêtre en panneau, trois captures | « Jouer le synthé sur le Mac » |
| 14.E | images des pages réexportées avec leurs points de page, textes « Les réglages à l'écran » des modules repris sur l'ordre des cases de la 14.B | les chapitres des modules |
| 14.D | gestes de page dans la fenêtre : `Retour arrière` + encodeur (défaut d'un réglage), `Ctrl` + `Retour arrière` (page à l'état sauvé, aux défauts avec `Maj`), `Ctrl` + `Entrée` (hasard), `V` tenue (valeurs chiffrées) | « L'app Mac » |
| 14.C | réglages à choix : pilule d'interrupteur (`PHS`), mot sur une pilule (`MRPH`, `FLT`, `SHP`, `ROUT`) ; `ENV` entre deux traits sous les enveloppes | « L'app Mac », chapitres des modules |
| 14 (page LFO) | page `LFOn` aux visuels des Elektron : cadran `SPD`, cadres `MULT`, `FADE`, `MODE`, forme entre accolades ; `Alt` + flèches inversées | « Modulation » |
| 14 (retours d'essai) | bandeau par écran (`P1:` / `P2:`, nom long du côté de l'encodeur), flèches latérales = module et verticales = page, pictogramme du type de filtre, dessins de `DRV`, `ENV`, `KEY` et `STRC`, sortie muette sur une valeur non numérique | « L'app Mac » |
| 14.B | ordre des cases : un écran = un objet, niveau en fader en dernière case ; un dessin par mutant sur `OPnMUT` | « L'app Mac », chapitres des modules |
| 14.A | points de page et encodeur tourné sur tous les modules, nom long par réglage ; valeurs de 0 à 127 et de -64 à 63 ; `PIT` du résonateur comme `TUNE` | « L'app Mac » |
| 13.E | outil `tools/cale_fmdrum.py` (calage d'un patch `FM DRUM` sur un sample) ; quatorze instruments des machines (`perc/fmd-*`, `pad/nuee`, `pad/nuee-sombre`, `lead/nuee-scie`, `bass/nuee-basse`), chapitre « Machines » | « Machines » |
| 13.D | machine `FM DRUM` : corps FM à trois opérateurs, bruit, transitoire, quatre pages | « Machines », « `FM DRUM` » |
| 13.C | machine `SWARMER` : un principal et six oscillateurs désaccordés ; `TUNE` et `PIT` à la manière du Digitone | « Machines », « `SWARMER` » |
| 13.B (cadre) | points de page, encodeur tourné (nom long et valeur au bandeau, valeur sous le dessin), case sans réglage vide ; module `SRC` | « Machines », « Les pages dans la fenêtre » |
| 13.B (socle) | pages du module `SRC` selon le modèle : page du modèle sous ses libellés, puis page commune (`MDL`, `PIT`, `LVL` en dernière case) | « Source » |
| 13.A | prise à machines : 32 cases de réglage par source (`source.m5` à `source.m32`), porte donnée au modèle | « Source », « Les 32 cases » |
| 26.A à 26.D | une case = un effet = son niveau ; une page de réglages par effet (`FX.DIST`, `FX.DLY`...), menu qui suit la chaîne ; routes vers les réglages de page ; anciens patchs convertis | « Effets », « Les pages de réglages » ; « Écrire un patch », « Anciens patchs » |
| 30 | chaîne d'effets par défaut, plus de case vide | « Effets », « La chaîne par défaut » |
| 31.A à 31.D | écrêteur `CLIP` et égaliseur `EQ` (cases 4 et 3 de la chaîne, rangée `DIST` `LOFI` `EQ` `CLIP` `CHOR` `DLY` `REV` `GAIN`), plafond de sortie de l'app en crête vraie, -6 dBFS par défaut, réglable par `CEIL` sur la page `BUS` ; jamais écoutés | « Effets », « L'écrêteur `CLIP` », « L'égaliseur `EQ` », « Le plafond de sortie » |
| 32.A, 32.C | page `LFOn` case pour case celle du Digitone II : `DEST` et `DEP` règlent la route principale du LFO, liste des cibles à l'écran ; `LEN` sur la page `LFOnB` ; jamais essayé | « Modulation », « Viser une cible depuis la page du LFO » |
| 32.B | viser en tournant : `L` tenue (Mac) ou AUTO WRITE tenu (MK2) sur une page `LFOn`, la première touche d'encodeur d'une autre page devient la cible du LFO ; jamais essayé | « Modulation », « Viser en tournant » |
| 33.A à 33.H | séquenceur de l'app : 18 séquences de 1 à 128 pas, notes et accords, verrous des parties et CC des tracks de la DT2, conditions, `FILL`, micro-décalage, retrig, vitesse par track, pages `TRIG1`, `TRIG2`, `SETUP`, fichier par pattern ; jamais essayé | « Le séquenceur » |
| 33.J | mute d'une séquence, par MUTE + pad de `mr-brain` ; jamais essayé | « Le séquenceur », « Le mute » |
| 33.I | manuel du séquenceur ; gestes et plan d'essai dans le manuel de `mr-brain`, « Le séquenceur SEQ » | « Le séquenceur » |

À écouter ou à essayer (codé, pas encore jugé par l'oreille ou à l'écran) : tout le séquenceur (33) ; les 71 instruments de la bibliothèque, le rendu à deux patchs (9.A), les deux parties dans la fenêtre (9.B), le LFO à pas et l'édition de ses pas (11.A, 11.B), les vignettes larges (8.F), le parcours des tables à l'encodeur `TBL` et le tri d'akwf (12), la clock MIDI sur la DT2 elle-même.

Pas encore là : prendre ou libérer un emplacement de la liste de matrices dans la fenêtre, la page de la source qui reste sans effet à l'oreille dans l'app (à reprendre), niveau et panoramique d'une partie réglables dans la fenêtre, `LINK` et split, page d'édition à la MK2, version Pi 5. Voir
« Vue d'ensemble », « Ce qu'il n'a pas encore ».
