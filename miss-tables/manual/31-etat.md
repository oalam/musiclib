# État d'avancement

Chaque slice de SPEC.md livre sa partie du manuel. Détail et versions dans
CHANGELOG.md.

| Slice | Ce qu'elle a livré | Note du manuel |
|---|---|---|
| 1.A | moteur, patchs, rendu en fichier, banc de charge | « Prise en main », « Écrire un patch », « Mesurer la charge » |
| 1.B | app Mac jouée en MIDI | « Jouer le synthé sur le Mac » |
| 2 | types de case (phase, sync, anneau), phase à la note | « La matrice », « Opérateurs » |
| 3.A à 3.C | routes, enveloppes libres, LFO, LFO en bande audio | « Modulation » |
| 4 | deux filtres par voix, 29 types | « Filtres » |
| 5.A à 5.C | tables à plusieurs cycles, morphing spectral, liste de formes | « Tables d'onde » |
| 6.A, 6.C | mutants | « Mutants » |
| 6.B | jeu à une voix, glissement, accent | « Voix et jeu » |
| 6.D, 6.H.1 à 6.H.4 | résonateur : `MODAL`, `STRING`, `SYMPA`, `SYMPA Q`, `FM`, `STRING REV` | « Résonateur » |
| 6.E, 6.G | source Plaits, 17 modèles | « Source Plaits » |
| 7.B | effets de la partie sans clock (`FILT`, `KILL`, `LOFI`, `COMB`, `CHOR`, `NOISE`, `GAIN`), limiteur de sortie | « Effets » |
| 7.C | bus commun : delay et réverbe, envois `DLY` et `REV`, réglages `bus.*` | « Bus : delay et réverbe » |
| 7.D | effets calés sur la clock (`GATE`, `DROP`, `FLNG`), position comptée depuis le Start MIDI | « Effets », « Les effets calés sur la clock » |
| 7.F | saturation à 12 types : `DIST`, `DIST2`, filtre avant ou après, biais, mélange | « Effets », « La saturation `DIST` » |
| 8.C | fenêtre à deux écrans, réglage des pages au clavier du Mac, sauvegarde du patch | « Jouer le synthé sur le Mac » |
| 8.D | valeurs jouées sur les écrans : curseurs d'enveloppe et de LFO, dessins qui suivent la modulation | « Jouer le synthé sur le Mac », « Les valeurs jouées » |
| 8.E.3 | pages de la source et du résonateur sur les écrans | « Source Plaits », « Résonateur » |
| 8.E.2 | pages des effets et du bus sur les écrans, effet d'une case changé au clavier | « Effets », « Bus : delay et réverbe », « Jouer le synthé sur le Mac » |
| 8.C (suite) | patch et dossier voisins par `Alt` + flèches | « Jouer le synthé sur le Mac » |
| 10 (lot `exp/`) | 10 instruments chauds et expérimentaux sur les tables tierces et les listes de matrices | « Écrire un patch » |
| 9.A | moteur à deux parties : un patch chacune, réservoir de 16 voix partagé, plancher de 4 voix, niveau et panoramique par partie ; rendu à deux patchs | « Comprendre le moteur », « Deux parties » |
| 9.B | deux parties dans l'app : canal MIDI par partie, touches `1` / `2`, repère `P1` / `P2`, `session.json` | « Jouer le synthé sur le Mac », « Deux parties » |
| 11.A | LFO à pas (`step`, objet `steps` du patch), hauteur par opérateur `opN.pitch` | « Modulation », « Le LFO à pas » |

Pas encore là : page d'édition à la MK2, niveau et panoramique d'une partie réglables dans la fenêtre. Voir
« Vue d'ensemble », « Ce qu'il n'a pas encore ».
