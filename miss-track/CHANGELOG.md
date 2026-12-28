# Changelog — miss-track

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). Chaque slice
de `SPEC.md` § Phases = une entrée balisée `[N]` et une version mineure. La version
est aussi celle de `CMakeLists.txt`.

## [0.46.0] - 2026-12-28

### Ajouté

- Message « retour en A » : CC 31 du canal 1, à l'appui (127). Le fondu
  revient en butée A d'un coup et la boucle est relâchée, par le chemin
  du fader (niveaux lissés). Envoyé par `mr-brain play` au relâché de
  SHIFT (slice 35 de `mr-brain`). `engine/Messages.h` (`cc::home`),
  `Engine::control`. 269 tests verts, jamais écouté.

## [0.45.6] - 2026-12-25

### Modifié

- **Suiveur de clock déplacé dans `../libs/host/ClockFollower.h`**
  (slice 7.D de `miss-tables`, qui s'en sert). `engine/ClockFollower.h`
  ne garde qu'un alias `misstrack::ClockFollower` ; `ClockFollower.cpp`
  disparaît (en-tête seul), son test passe dans `../libs/tests/host/`.
  Aucun changement de comportement, 329 tests verts.

## [0.45.5] - 2026-12-24

### Modifié

- **Forme du LFO de case déplacée dans `../libs/fx/Lfo.h`** (slice 7.E
  de `miss-tables`). `param::lfoShape`, `lfoTicks`, `lfoNames`,
  `lfoRates`, `LfoWave` et `lfoSawReturn` gardent leur nom et renvoient
  à `fx::lfo`. Aucun son ne change : 274 tests verts sans retouche,
  `LoopFx` et `miss-track-fxref` ne sont pas touchés.

## [0.45.4] - 2026-12-24

### Modifié

- **Case d'état déplacée dans `../libs/host/StatusCell.h`** (slice 8.D.1
  de `miss-tables`), en patron sur le type de l'état. Ici, la classe
  devient `host::EngineCell` (`host/EngineCell.h`, test
  `tests/host/EngineCellTest.cpp`) : elle garde `publish (engine)`,
  `status()` et `overview()`, et range l'état du moteur et l'aperçu de
  la boucle dans deux cases de `libs/`. 274 tests verts, empreinte des
  vignettes comprise.

### Corrigé

- `Status::audioSync` (clock tirée de l'audio, slice 12) n'était pas
  recopié par la case : le repère de la clock audio ne s'allumait pas
  sur les écrans de l'app ni du Pi. La case recopie maintenant tout
  l'état. Non vérifié à l'écran.
- Avant toute publication, la case rend l'état par défaut du moteur
  (emplacements de scène vides) au lieu de scènes 01 en A et en B.

## [0.45.3] - 2026-12-24

### Modifié

- **Dessins des effets communs déplacés dans `../libs/screen/FxIcons.h`**
  (slice 8.E.1 de `miss-tables`) : `FILT`, `KILL`, `LOFI`, `COMB`,
  `COMB2`, `DLY`, `FRZ`, `REV`, `GAIN`, `NOISE`, `NOISE2`, `CHOR`,
  `CHOR2`. `engine/Mk2Icons.cpp` leur passe ses valeurs. Écrans
  inchangés : l'empreinte des vignettes est identique, 274 tests verts.

## [0.45.2] - 2026-12-24

### Modifié

- **Table des touches des encodeurs déplacée dans `../libs/host/Keys.h`**
  (slice 8.C de `miss-tables`) : `host/Keyboard.h` la reprend par des
  `using`, sans changement de touche ni de comportement. 274 tests
  verts.

## [0.45.1] - 2026-12-24

### Modifié

- **Boîte à dessin des vignettes déplacée dans `../libs/screen/Pen.h`**
  (slice 8.A de `miss-tables`, cf. `../miss-tables/SPEC.md`, « Slice 8 »),
  sans changement d'affichage. Le `Pen` de `engine/Mk2Icons.cpp` en
  dérive et ne garde que ce qui est propre à `miss-track` : valeurs,
  clock, curseur calé sur le tempo. Les 30 dessins ne changent pas.

### Ajouté

- Test d'empreinte des vignettes (`tests/engine/Mk2ScreensTest.cpp`) :
  les 30 dessins, à 7 valeurs, 3 instants, avec et sans tempo, résumés
  en une empreinte relevée avant le déplacement et identique après.
  274 tests verts.

## [0.45.0] - 2026-12-24

### Modifié

- **Effets déplacés dans `../libs/fx/`** (slice 7.A de `miss-tables`, cf.
  `../miss-tables/SPEC.md`, « Slice 7 : effets »), sans changement de
  son : une classe par effet, partagée avec le synthé. `LoopFx` garde
  son interface et devient l'assembleur : lissage des valeurs, ordre des
  inserts, réglages du menu FX, règle du limiteur. `misstrack::Svf` est
  l'alias de `fx::Svf` ; les crans et plages de `engine/Params.h`
  renvoient à ceux de `libs/fx`. Vérifié : les 273 tests passent sans
  retouche, et les 106 empreintes de `miss-track-fxref` sont identiques
  avant et après.

### Ajouté

- `miss-track-fxref` (`tools/FxRef.cpp`) : référence de rendus de
  `LoopFx`. Un signal calculé passe dans `LoopFx` pour 106 cas (chaque
  paramètre seul à trois valeurs, les 8 formes de `NOISE`, le gabarit
  plein, les réglages du menu, avec et sans tempo) ; une empreinte par
  cas, à comparer avant et après une retouche qui ne doit pas changer
  le son.

## [0.44.0] - 2026-12-23

### Modifié

- **Bibliothèques partagées déplacées dans `../libs/`** (slice 0 de
  `miss-tables`, cf. `../miss-tables/SPEC.md`), sans changement de
  comportement : `mk2/` et ses tests, `host/Queue.h` (espace de noms
  `host`) et son test, la classe `Screen` et sa police (`screen/Screen`,
  espace de noms `screen`, `misstrack::Screen` en reste l'alias). Restent
  dans `miss-track` : le dessin de l'état (`engine/Screen`), `Events`,
  `StatusCell`, `Mk2Facade`, `Mk2Thread`, qui dépendent du moteur.
  Cibles CMake `oalam-mk2`, `oalam-mk2-hid`, `oalam-host`, `oalam-screen`
  à la place de `miss-track-mk2` et `miss-track-mk2-hid`. 301 tests verts
  (273 dans `miss-track-tests` + 28 dans `oalam-libs-tests`). L'app, `mk2-probe` et le banc se
  construisent sur le Mac ; **`miss-track-pi` non reconstruit sur le Pi**
  (le Pi doit recevoir `libs/` à côté de `miss-track/`, cf. README).

## [0.43.0] - 2026-12-21

### Modifié

- **`LFO WAVE` `SAW` : retour adouci** (SPEC.md, question ouverte 31,
  demande de l'utilisateur). La rampe ne retombe plus d'un coup à la fin
  de sa période : après la première période, elle revient à son départ
  sur le premier huitième de la période suivante (1 mesure pour `8B`),
  puis repart ; son bout tombe toujours sur la fin de la période.
  `SQR` et `RND` inchangés. 301 tests verts. Jamais écouté.

## [0.42.0] - 2026-12-21

### Ajouté

- **[14.B] Départs des verrous dans les projets** : liste `starts` de
  `project-N.json`, à côté de `scenes` (une valeur en pas bruts par
  paramètre, `null` sans départ). Projet d'avant : relu sans départ.
  Un départ sans verrou est ignoré à la lecture. Format inchangé (1).
  L'app compile ; `SAVE` puis `LOAD` non essayés (`ProjectStore` sans
  test). 301 tests verts côté moteur, inchangés.
- **[13.F] `project-5.json` rangé par type et par banque** (donnée de
  l'utilisateur, hors dépôt) : 64 - 8 doublons exacts - 4 scènes trop
  proches = 52 scènes, table dans SPEC.md, « Slice 13 ». Sauvegarde
  `project-5.avant-13F.json`. À écouter.
- **[14.C] README** : geste du départ (bouton de scène tenu + encodeur,
  fader dans la moitié A), retrait par ERASE selon le côté, clavier.

## [0.41.1] - 2026-12-19

### Corrigé

- **[14.C] Bouton de scène tenu, fader côté A : la case montre le départ**,
  plus l'arrivée (`Status::heldStart`). Avant, l'écran ne bougeait pas
  pendant qu'on réglait le départ. 301 tests verts.

## [0.41.0] - 2026-12-19

### Ajouté

- **[14.A] Valeur de départ d'un verrou, dans le moteur** (SPEC.md,
  « Slice 14 »). Bouton de scène tenu + encodeur écrit l'arrivée quand le
  fader est dans la moitié B de sa course (crans 8 à 16), le départ dans la
  moitié A (crans 0 à 7) ; le fondu mène le paramètre de l'un à l'autre.
  Un départ écrit sur un paramètre sans verrou crée l'arrivée à la valeur
  courante. ERASE : le départ seul côté A, tout le verrou côté B.
  L'encodeur seul déplace les deux bouts, en retouche locale.
- 6 tests ajoutés, 294 + 6 = 300 verts. Non essayé. Les départs ne sont pas
  encore écrits dans les projets (14.B).

## [0.40.0] - 2026-12-19

### Modifié

- **[13.D] Clavier du Mac** : la touche `W` (bouton A) est retirée ; `X` tenu
  + flèches garde le parcours des 64 scènes.
- README : commandes de la MK2, scènes, écrans et clavier réécrits pour la
  slice 13 (boutons de scène, banques, reclic, repère `RISER C`, réglage
  local à la scène). 294 tests verts.

## [0.39.0] - 2026-12-19

### Modifié

- **[13] Un réglage bougé sans être sauvé reste local à la scène** (SPEC.md,
  « Slice 13 », § « Réglage local à la scène »). Dès qu'un emplacement
  change de scène ou se vide, les valeurs courantes reviennent au neutre ;
  avant, un paramètre sans verrou gardait sa valeur d'une scène à l'autre.
  Sauver reste bouton de scène tenu + encodeur. 2 tests ajoutés, 294 verts.
  Non essayé.

## [0.38.0] - 2026-12-19

### Modifié

- **[13.C] Écran droit de la MK2 : repère de la scène et fondu élargi**
  (SPEC.md, « Slice 13 »). `A:--` et `B:19` laissent la place à un seul
  repère, calé à droite : nom du type et lettre de la banque (`RISER C`),
  `--` sans scène, en vidéo inverse tant que le bouton est tenu. Le fondu
  part du bord gauche : 256 - 3 - 3 - 94 - 8 = 148 pixels, contre 142.
- Menu `SCENE` : `CLR B:19` devient `CLR RISER C`.
- 1 test ajouté, 292 verts. Non essayé sur la MK2.

## [0.37.1] - 2026-12-19

### Modifié

- **[13.A] Changer de banque pose la scène du même bouton** dans la banque
  choisie, vierge ou non (demande après la 13.B ; avant, la scène en place
  restait). Sans scène en place, rien n'est posé. 291 tests verts.

## [0.37.0] - 2026-12-19

### Modifié

- **[13.B] Façade de la MK2** (SPEC.md, « Slice 13 »). GROUP A à H
  choisissent la banque (CC 48 à 55, à l'appui) ; les 8 boutons au-dessus
  des écrans sont les boutons de scène (CC 56 à 63, appui et relâchement,
  relâchés d'office si la MK2 est débranchée). LED : GROUP de la banque
  courante en blanc, les autres éteints ; bouton de scène plein pour la
  scène en place en B si elle est de la banque courante, faible pour une
  scène utilisée, éteint pour une vierge.
- Tests de la façade réécrits ; 290 verts. Non essayé sur la MK2.

### Retiré

- Sur la MK2 : les pads (ni message, ni LED), GROUP A et B comme boutons A
  et B (CC 27 et 28 plus émis), et avec eux le parcours des 64 scènes à
  l'encodeur maître. Le clavier du Mac garde `X` + flèches.

## [0.36.0] - 2026-12-19

### Ajouté

- **[13.A] Moteur : banque de 8 et boutons de scène** (SPEC.md,
  « Slice 13 »). Banques A à H en CC 48 à 55 (`Status::bank`, qui remplace
  `Status::page`), boutons de scène en CC 56 à 63 : le bouton du type t pose
  en B la scène de rang banque x 8 + t et tient B (verrous, ERASE, choix
  d'une case comme B tenu). Reclic sur la scène déjà en place : au
  relâchement, si rien d'autre n'est arrivé pendant l'appui, banque suivante
  qui porte une variation utilisée de ce type, avec retour à la première.
- 11 tests ajoutés, 2 retirés : 281 - 2 + 11 = 290 verts. Non essayé.

### Modifié

- **L'emplacement A est vidé au chargement d'un projet.** Le bouton A
  (CC 27) reste compris par le moteur.
- **Bouton de scène tenu + encodeur maître** : le fondu. Le parcours des
  64 scènes reste au bouton B lui-même (CC 28).
- Les CC 32 à 47 des pads ne sont plus lus par le moteur.
- Transitoire jusqu'à la 13.B : la façade émet les banques E à H sur
  GROUP E à H ; LED des pads et message d'état vers mr-brain sur les
  16 scènes des deux banques autour de la courante. Entre-temps, sur la
  MK2, une scène ne se pose que par B tenu + encodeur maître.

### Retiré

- `CLR A` de la rubrique `SCENE` du menu.

## [0.35.0] - 2026-12-19

### Ajouté

- **[12] Clock tirée de l'audio quand aucune clock MIDI n'arrive**
  (SPEC.md, « Slice 12 »). Pour capturer une source sans clock, par exemple
  un lecteur du Mac routé dans BlackHole : morceaux finis à tempo fixe, de
  100 à 200 BPM. Après 2 s sans message de clock MIDI, le moteur écoute
  l'entrée, trouve le tempo et la place des temps, devine le premier temps
  de la mesure et donne ses tics au suiveur de clock ; l'accroche vaut un
  Start et ses tics sont datés dans le passé, la capture est possible
  aussitôt. La grille continue seule dans un passage sans kick et repart sur
  un autre morceau. La clock MIDI garde la priorité et reprend la main au
  premier message. Nouveau fichier `engine/AudioClock`.
- **`AUDIO` sur la ligne d'état** des écrans quand la clock vient de l'audio.
- 13 tests ajoutés, 281 verts, sur des signaux de synthèse ; coût non mesuré
  au banc. Réglé ensuite sur un vrai morceau rejoué hors ligne (seuil de
  contraste de 3 à 1,4, accroche après 6 mesures qui s'accordent, reprise
  après 10 s, place des temps lue sur le grave seul) : accroche à 5 s, mais
  la grille repart encore 8 fois en 9 minutes. Non validé dans l'app.

### Modifié

- README : boutons de page `GROUP E` à `H` et pose d'une scène au pad ajoutés
  au tableau des commandes ; la banque y passe de 16 à 64 scènes.

## [0.34.0] - 2026-12-13

### Ajouté

- **[10.F] `GRAIN` et `GRAIN2` : la boucle se dissout en une nappe figée**
  (SPEC.md, § « Lot 3 »). Étage de lecture. Le point de la boucle se fige à
  l'instant où `GRAIN` quitte 0 ; sa valeur dose le fondu, à puissance
  constante, entre la boucle qui joue et la nappe (à fond : la nappe seule).
  Revenu à 0, le point est relâché. La nappe : 4 grains qui se recouvrent,
  fenêtre en cloche, un départ tous les quarts de grain, chacun tiré à moins
  d'un grain du point, à la hauteur d'origine. `GRAIN2` règle la taille des
  grains, de 20 à 250 ms, 80 ms par défaut. Nouveau fichier
  `engine/GrainCloud`. La liste de choix passe de 28 à 30 paramètres.
- **Deux vignettes** : `GRAIN`, le point figé et son nuage ; `GRAIN2`, la
  cloche d'un grain ; la taille en clair (`80MS`) à côté du nom.
- 8 tests ajoutés, 268 verts. Jamais écouté ; coût non mesuré au banc.

## [0.33.0] - 2026-12-13

### Ajouté

- **[10.F] `RISE` : la hauteur monte ou descend à chaque écho du delay**
  (SPEC.md, § « Lot 3 »). Second de `DLY`, bipolaire, un cran par demi-ton
  de `-12` à `+12` ; au centre, hors circuit. Il agit dans la réinjection :
  le premier écho sort à la hauteur de la boucle, chaque tour suivant un cran
  plus loin ; sous `FRZ`, le fragment gelé monte ou descend sans fin.
  Décaleur à deux têtes sur une fenêtre de 40 ms, dont le retard moyen est
  rattrapé par une prise plus tôt dans la ligne : les échos restent sur leur
  temps. Passe-bas avant le décalage vers le haut, passe-haut à 40 Hz vers
  le bas. La liste de choix passe de 27 à 28 paramètres.
- **Vignette** : 5 traits en escalier, un par écho ; les demi-tons en clair
  (`+7`) dans la case de `RISE` et dans celle de `DLY`. Le signe `+` entre
  dans la police des écrans.
- 6 tests ajoutés, 260 verts. Jamais écouté.

## [0.32.0] - 2026-12-13

### Ajouté

- **[10.C] `miss-track-bench` mesure chaque effet seul** (SPEC.md, § « Poids
  mesurés »). Après les quatre situations, une ligne par paramètre principal :
  boucle en B, une scène qui ne porte que lui, verrouillé à fond, bloc de 64 ;
  son coût est l'écart avec la même boucle sans effet, en part du bloc et en
  ns par échantillon. Mesuré sur le Mac seulement. Table des poids et refus
  d'un gabarit trop lourd : non codés, la 10.C est close sur la mesure
  (aucune cible ne les justifie à ce jour).

### Corrigé

- **`miss-track-bench`, situation « mi-fondu, tous les effets »** : depuis la
  slice 10 (gabarit `FILT` seul par défaut), elle ne mettait plus en circuit
  que `FILT` et tournait des contrôleurs hors des 8 encodeurs. Elle charge
  maintenant deux scènes à gabarit plein, 16 paramètres verrouillés : l'union
  de deux gabarits, le pire cas du fondu.

## [0.31.0] - 2026-12-13

### Ajouté

- **[10.L] `CHOR` et `CHOR2` : un chorus sur la boucle** (SPEC.md,
  § « `NOISE`, `FLNG`, `CHOR` », points 14 et 15). Insert ordinaire, à la
  place de sa case. `CHOR` dose la part des voix (de 0 à 50 %) et la
  profondeur (de 0 à ± 4 ms) ; à 0, hors circuit. Deux voix par canal autour
  de 12 ms, modulées en quadrature ; le canal droit est décalé d'un quart de
  tour. Seul ce qui passe 150 Hz (passe-haut 24 dB par octave) entre dans les
  voix : le grave reste sec. `CHOR2` règle la vitesse, de 0,1 à 5 Hz, 0,6 Hz
  par défaut, libre : le chorus joue aussi sans tempo. Pas de réinjection, pas
  de réglage au menu. La liste de choix passe de 25 à 27 paramètres, les
  inserts de 9 à 10 (`param::legacyOrder` finit par `CHOR`).
- **Deux vignettes** : `CHOR`, les deux voix, deux ondes en quadrature dont
  l'ampleur suit la quantité et qui défilent au pas de la modulation
  (`Status::chorPhase`) ; `CHOR2`, une onde d'autant plus serrée que la
  modulation est rapide ; la vitesse en clair à côté du nom (`0.6HZ`).
- 5 tests ajoutés, 254 verts. Jamais écouté.

## [0.30.0] - 2026-12-13

### Ajouté

- **[10.K] `FLNG` et `FLNG2` : un flanger sur la boucle** (SPEC.md,
  § « `NOISE`, `FLNG`, `CHOR` », points 12 et 13). Insert ordinaire, à la
  place de sa case. `FLNG` dose la part du signal retardé (de 0 à 50 %) et la
  réinjection (de 0 à `FLNG FBK`) ; à 0, hors circuit. Le retard balaie en
  triangle : 6 ms à l'origine des rampes (la barre qui précède le départ de
  la butée A), 0,3 ms à la moitié de la durée réglée, 6 ms à la fin, en parts
  égales d'octave. `FLNG2` règle cette durée, 6 crans : `8B`, `4B` (par
  défaut), `2B`, `1B`, `1/2`, `1/4`. Même retard à gauche et à droite : la
  somme mono est le flanger de la somme. Sans tempo connu, hors circuit. La
  liste de choix passe de 23 à 25 paramètres, les inserts de 8 à 9
  (`param::legacyOrder` finit par `FLNG`).
- **Menu `FX` : `FLNG FBK`**, réinjection quand `FLNG` est à fond, de 0 à
  90 % par 5, 60 % par défaut. Le menu compte 11 réglages. La réinjection
  ne reprend que ce qui passe 150 Hz : le grave sous la première dent du
  peigne ne monte pas (sans cela, + 15 dB à 90 %).
- **Deux vignettes** : `FLNG`, les dents du peigne, hautes comme la quantité,
  qui s'écartent quand le retard raccourcit ; `FLNG2`, une réglette de 6
  crans et le triangle d'un aller-retour avec le curseur de la clock ; la
  durée en clair à côté du nom.
- 6 tests ajoutés, 249 verts. Jamais écouté : parts égales d'octave, passe-haut
  de la réinjection et niveau (pas de compensation) posés sans écoute.

## [0.29.0] - 2026-12-13

### Ajouté

- **[10.J] `NOISE` et `NOISE2` : un souffle ajouté à la boucle** (SPEC.md,
  § « `NOISE`, `FLNG`, `CHOR` », révision du 2026-12-13 au soir). `NOISE` est
  la position de la variation : à 0 le souffle est hors circuit, en montant il
  s'ouvre et se renforce. Le mouvement vient du fader (0 côté A, le verrou de
  la scène côté B), de la main ou d'un `LFO` placé après ; rien ne
  reboucle, il joue aussi sans tempo. La position du souffle ne monte pas
  plus vite que toute la course en `NOISE TIME` : un fader poussé d'un coup
  lance une montée qui tient ensuite, au lieu de poser le souffle déjà
  ouvert ; elle redescend aussitôt et repart du bas à chaque départ de la
  butée A. `NOISE2` choisit la forme, 8 crans : `WHT`,
  `PNK` (niveau seul), `UP` (par défaut : passe-bas résonant de 200 Hz à
  12 kHz, niveau de - 18 dB à 0 dB), `DOWN` (passe-bas qui se ferme), `HP`
  (passe-haut qui descend), `BP` (bande étroite qui monte de 200 Hz à 8 kHz),
  `CRSH` (paliers tenus de plus en plus courts), `DUST` (claquements de plus
  en plus serrés). Deux bruits sans lien, gauche et droite ; tirage remis à
  sa graine à chaque départ de la butée A. Insert ordinaire : les inserts
  placés après sa case le traitent avec la boucle, ceux placés avant non. La
  liste de choix passe de 21 à 23 paramètres, les inserts de 7 à 8
  (`param::legacyOrder` finit par `NOISE`).
- **Menu `FX` : `NOISE LVL`** (niveau du souffle, de 0 à 100 % par 5, 65 %
  par défaut ; 100 % = - 6 dBFS en crête) **et `NOISE RES`** (`HI` par défaut,
  `LO` ; pour `UP`, `DOWN`, `HP`, `BP`) **et `NOISE TIME`** (durée minimum
  de la montée sur toute la course : `OFF`, `1B`, `2B`, `4B` par défaut,
  `8B`). Le menu passe de 7 à 10 réglages. Un
  projet d'avant se relit tel quel (listes plus courtes).
- Deux vignettes : `NOISE` (le nuage de sa forme, dessiné jusqu'à la
  position réelle du souffle, `Status::noisePos`), `NOISE2` (réglette de 8 crans et nuage entier) ; la forme
  s'écrit en clair à côté du nom.
- 12 tests ajoutés, 243 verts.

## [0.28.0] - 2026-12-13

### Modifié

- **[10.H][10.E] Le `LFO` et le cycle `ROLL` repartent au départ de la butée
  A** (demande de l'utilisateur à l'essai de la page d'EZBOT) : leur origine
  est la barre de mesure qui précède le geste, et non plus le Start du
  pattern. Une montée de 8 mesures dure 8 mesures à partir du fader poussé.
  Avant le premier départ, et après un nouveau Start, l'origine reste le
  Start. `GATE`, `DROP` et `SCAT` ne changent pas. `Engine::setMotionOrigin`,
  `SlicePlayer::setRollOrigin`. Les vignettes de `LFO` et de `RTRG` en `ROLL`
  suivent la même origine (`Status::motionTick`) : le point qui avance repart
  avec la rampe. 4 tests ajoutés, 231 verts.

## [0.27.2] - 2026-12-13

### Ajouté

- Clavier du Mac : **double appui sur une flèche**, le fader part en butée de
  ce côté (deux appuis du même sens à moins de 300 ms, touche relâchée entre
  les deux ; ni A, ni B, ni Maj tenu). `host/Keyboard.h` (`DoubleTap`), 1 test
  ajouté, 227 verts.

### Corrigé

- Écrans : les lettres `H` et `J` n'avaient pas de dessin et s'affichaient en
  pavé plein (`PROJ`, `PROJECT`). Le test des signes couvre maintenant tout
  l'alphabet.

## [0.27.1] - 2026-12-10

### Modifié

- Projet renommé **miss-track** (ex mr-trackz) : dossier `miss-track/`,
  app `miss-track.app` (identifiant `org.oalam.misstrack`), espace de noms
  C++ `misstrack`, cibles CMake `MissTrack` et `miss-track-*`, options
  `MISSTRACK_BUILD_*`. Le nouveau nom est écrit partout, y compris dans
  les entrées passées de ce fichier et dans `SPEC.md`. Le projet voisin
  mk-brain devient **mr-brain** ; le port MIDI du repli s'appelle
  `mr-brain trackz`.
- Gardent leur ancien nom, parce qu'ils vivent hors du dépôt (choix du
  2026-12-10) : le dossier des projets et du réglage audio
  `~/Library/Application Support/mr-trackz/`, le dossier de build
  `~/.cache/mr-trackz/`, l'hôte du Pi `mk-brain.local` et son service
  `mk-brain`.

## [0.27.0] - 2026-12-10

### Ajouté

- [11] Vignettes d'effet en pixels sur les écrans de la MK2 : dans chaque
  case, un dessin de 58 x 28 animé par les valeurs jouées et la clock, les
  repères des verrous dessous, puis le nom en petite police, comme sur la
  DT2. 21 dessins dans `engine/Mk2Icons`, un par paramètre : les 15
  principaux (`FILT`, `DLY`, `FRZ`, `RTRG`, `SPD`, `KILL`, `LOFI`, `REV`,
  `GATE`, `DUCK`, `DROP`, `COMB`, `LFO`, `SCAT`, `GAIN`) et les 6 seconds,
  dont la valeur change aussi le dessin de leur principal. `Status` porte en plus la position de la clock, les trous de
  `DROP`, le gain de `DUCK` et le motif de `SCAT`. Rien ne change au son.
  Validé dans la fenêtre du Mac ; à essayer sur la MK2 : fluidité des
  écrans non mesurée.

### Modifié

- [11] La fenêtre de l'app montre les deux écrans de la MK2 agrandis deux
  fois, côte à côte, à la place de l'écran de la boîte (128 x 64) : un seul
  affichage, le même sur le Mac et sur la machine. La fenêtre passe à
  1072 px de large.
- [4.D] Cases des écrans de la MK2 : la barre de valeur et le nom en gros
  laissent la place à la vignette ; les repères A et B passent sous la
  vignette.

## [0.26.0] - 2026-12-10

### Ajouté

- [4.F] Banque de 64 scènes par projet, en 4 pages de 16 pads. GROUP E, F,
  G et H de la MK2 choisissent la page 1 à 4 ; la page reste jusqu'au
  prochain appui, le bouton de la page courante est allumé. A ou B tenu +
  pad pose la scène de la page ; A ou B tenu + encodeur maître parcourt les
  64 scènes d'une traite. Les pads montrent les scènes de la page courante.
  Nouveaux messages : CC 48 à 51 (pages).

### Modifié

- [4.C] Un fichier de projet à 16 scènes se relit, les 48 autres scènes
  restent vierges ; les fichiers écrits portent 64 scènes.

## [0.25.3] - 2026-12-10

### Corrigé

- [4.C] Les projets se lisaient et s'écrivaient dans `~/Library/mr-trackz/`
  et non dans `~/Library/Application Support/mr-trackz/`, le dossier annoncé
  par la spec : sur le Mac, JUCE rend `~/Library`. Trouvé au premier
  chargement d'un projet (`PROJ 8`, scènes d'essai). Le réglage audio
  (`audio.xml`) suit dans le même dossier, déplacé une fois au lancement.

## [0.25.2] - 2026-12-10

### Modifié

- [10.B] Pas de trou dans un gabarit : au rangement d'un choix, les cases
  remplies se tassent vers la gauche, dans leur ordre. Vider une case décale
  donc celles qui la suivent ; un paramètre choisi sur une case vide éloignée
  rejoint la première case libre. Les gabarits des projets relus ne sont pas
  retouchés.

## [0.25.1] - 2026-12-10

### Modifié

- [10.B] Choix d'une case vide : le premier cran vers la droite donne le
  paramètre qui suit, dans la liste, celui de la case remplie la plus proche
  avant elle, au lieu du début de la liste. Rien avant elle : début de la
  liste, comme avant.

## [0.25.0] - 2026-12-10

### Ajouté

- [10.I] `GAIN` : paramètre de case, de - 12 à + 12 dB, 0 dB au centre, placé
  en fin de chaîne de la boucle, avant le limiteur. Il se verrouille dans une
  scène comme les autres. La liste de choix passe à 21 paramètres.
- [10.I] Vu-mètres dans la fenêtre de l'app, sous le bouton `Audio...` :
  `LOOP` (la boucle après ses effets, avant le fader) et `OUT` (la sortie),
  de - 48 à 0 dB ; un témoin rouge reste allumé 2 s quand la sortie dépasse
  le plein niveau.

### Modifié

- [10.D] `GATE`, après l'essai du 2026-12-10 (« à peine senti ») : la porte
  n'est plus ouverte que sur le premier quart de la division (la moitié
  avant) ; `GATE2` gagne le cran `3/16`, qui croise la mesure, et passe à
  5 crans : `1/4`, `3/16`, `1/8`, `1/8T`, `1/16`. Neutre de `GATE2` : `3/16`.
- [10.B] Liste de choix d'une case : un second paramètre (`GATE2`, `DUCK2`,
  `COMB2`, `LFO2`, `RTRG2`, `SCAT2`) n'est proposé que si son principal
  tient une autre case du gabarit ; sortir le principal du gabarit vide
  aussi la case de son second. Les verrous restent dans la banque.

## [0.24.2] - 2026-12-10

### Modifié

- [10.G] La scène 01 porte au lancement les 8 paramètres d'origine (`FILT`,
  `DLY`, `FRZ`, `RTRG`, `SPD`, `KILL`, `LOFI`, `REV`) ; les 15 autres scènes
  gardent `FILT` seul. Vider la scène 01 lui rend ces 8 cases.

## [0.24.1] - 2026-12-10

### Modifié

- [10.G] Au lancement, la scène 01 est en B et A est vide : le gabarit
  qu'on règle d'entrée est celui de la scène 01, sauvé avec le projet. Le
  reset général (ERASE + appui de l'encodeur maître) revient à cet état.

## [0.24.0] - 2026-12-10

### Ajouté

- [clavier] Clavier du Mac à la place de la MK2, pour essayer l'app sans
  elle : `AZERTYUI` et `QSDFGHJK` tournent les encodeurs 1 à 8, `W` et `X`
  tenus valent A et B, Maj vaut SHIFT, les flèches et Entrée l'encodeur
  maître, Espace la capture, Retour arrière ERASE. Actif seulement quand ni
  la MK2 ni le port `mr-brain trackz` ne sont là. Deux lignes de la fenêtre
  rappellent les touches.
- [10.B] Gabarit courant : quand les deux emplacements sont vides, A ou B
  tenu + SHIFT + encodeur change quand même le paramètre d'une case, dans un
  gabarit hors scène. Une scène posée le masque ; le reset général et le
  chargement d'un projet le remettent par défaut.

### Modifié

- [10.G] Gabarit par défaut : `FILT` en case 1, les 7 autres cases vides, au
  lieu des 8 paramètres d'origine. Un projet écrit avant la slice 10 garde
  ses 8 cases à la relecture.
- [10.B] La liste de choix d'une case saute les paramètres déjà tenus par
  une autre case : plus de doublon à l'écran, plus d'échange de deux cases.
  Pour déplacer un effet, vider sa case puis le reprendre ailleurs.
- [10.B] SHIFT tenu + encodeur change le paramètre d'une case sans tenir A
  ni B : le choix va au gabarit montré (scène en B, sinon scène en A, sinon
  gabarit courant). A ou B tenu, il va à la scène de cet emplacement.

## [0.23.0] - 2026-12-10

### Ajouté

- [10.E] Lot 2 d'effets, 3 paramètres de plus dans la liste de choix d'une
  case (20 en tout), tous à l'étage de lecture de la boucle :
  - `RTRG2` : dans une division du retrig, chaque répétition est lue plus bas
    que la précédente, jusqu'à 2 octaves pour la dernière ;
  - `SCAT` : part des doubles croches prises ailleurs dans leur mesure de la
    boucle, jusqu'à 100 %. Le motif dure une mesure et se répète ; il est
    retiré à chaque scène chargée dans un emplacement et à chaque retouche de
    `SCAT` ;
  - `SCAT2` : part des doubles croches déplacées lues à l'envers.
- [10.E] Menu `FX`, réglage `RTRG MODE` : `STEP` (par défaut, le retrig
  d'avant) ou `ROLL`. En `ROLL`, l'encodeur de `RTRG` règle la durée d'un
  cycle calé sur la clock (4, 2 ou 1 mesures) où chaque noire est répétée 1,
  2, 4 puis 8 fois.
- [10.E] Écrans : en mode `ROLL`, la case `RTRG` montre la durée du cycle
  (`4B`, `2B`, `1B`).

### Modifié

- [10.E] Projets : 20 verrous par scène et 7 réglages `FX` ; un fichier
  d'avant se relit, version du format inchangée.

## [0.22.0] - 2026-12-10

### Ajouté

- [10.H] `LFO` et `LFO2`, 2 paramètres de plus dans la liste de choix d'une
  case (17 en tout). `LFO` module le paramètre de la case placée juste avant
  la sienne ; il est hors circuit en case 1, derrière une case vide ou
  derrière `LFO2`, et sans tempo connu.
  - `LFO` : profondeur bipolaire, hors circuit au centre, forme inversée à
    gauche ; à fond, la cible bouge de la moitié de sa course de chaque côté,
    bornée à la course.
  - `LFO2` : période calée sur la clock de la DT2, 8 crans (8, 4, 2, 1 mesures,
    1/2, 1/4, 1/8, 1/16 de mesure), 1 mesure hors gabarit.
- [10.H] Chaque côté du fader a son LFO (cible, profondeur et vitesse lues
  dans sa scène), appliqué avant l'interpolation : un `LFO` dans la seule
  scène en B entre avec le fader.
- [10.H] Menu `FX`, réglage `LFO WAVE` : `TRI` (par défaut), `SAW`, `SQR`,
  `RND` (une valeur par période).
- [10.H] Écrans : la case `LFO2` montre sa période en texte (`2B`, `1/4`).
  Glyphes `N`, `Q` et `W` ajoutés.

### Modifié

- [10.H] Un premier verrou posé sur un paramètre modulé part de sa valeur
  sans la modulation.
- [10.H] Projets : 17 verrous par scène et 6 réglages `FX` ; un fichier
  d'avant se relit, version du format inchangée.

## [0.21.0] - 2026-12-10

### Ajouté

- [10.D] Lot 1 d'effets, 7 paramètres de plus dans la liste de choix d'une
  case (15 en tout), tous des inserts de la chaîne :
  - `GATE` et `GATE2` : hachoir calé sur la clock de la DT2, profondeur et
    division (1/4, 1/8, 1/8 ternaire, 1/16) ;
  - `DUCK` et `DUCK2` : la boucle s'efface sous le grave du direct (jusqu'à
    - 24 dB), temps de retour de 60 à 600 ms ;
  - `DROP` : trous sur les doubles croches, jusqu'à 90 %. Le motif dure une
    mesure et se répète ; il est retiré à chaque scène chargée dans un
    emplacement et à chaque retouche de `DROP` ;
  - `COMB` et `COMB2` : comb accordé, réinjection et note par demi-tons de
    do 2 à do 5.
- [10.D] Second paramètre d'un effet (`GATE2`, `DUCK2`, `COMB2`) : il règle
  l'effet sans le mettre en circuit ni lui donner sa place dans la chaîne.
  Hors gabarit il vaut son neutre : la croche, 150 ms, fa 2.
- [10.D] Menu `FX`, réglage `FX LOCUT` : coupe-bas à l'entrée du delay et
  de la reverb (`OFF`, 100, 200, 400 Hz), `OFF` par défaut.
- [10.D] Écrans : les cases `GATE2` et `COMB2` montrent leur valeur en texte
  (`1/8T`, `A#2`) à la place de la barre. Glyphes `U` et `#` ajoutés.

### Modifié

- [10.D] Projets : un fichier `project-N.json` d'avant (8 verrous par scène,
  8 valeurs courantes, 4 réglages `FX`) se relit, ce qui manque prend son
  neutre ou sa valeur par défaut. Version du format inchangée.
- [10.D] `LoopFx::process` reçoit le direct (pour `DUCK`), `LoopFx::setTick`
  la position de la clock (pour `GATE` et `DROP`).

## [0.20.0] - 2026-12-09

### Ajouté

- [10.B] Changer le paramètre d'une case depuis la MK2 : A ou B tenu + SHIFT
  tenu + encodeur 1 à 8. La liste défile par crans (`--`, puis les paramètres
  dans leur ordre, 16 crans par tour, butées aux deux bouts) ; le candidat
  est rangé dans la scène au relâchement de SHIFT, ou de A ou B. Tourner un
  autre encodeur abandonne le premier candidat. Sans effet sur un
  emplacement vide.
- [10.B] Écrans de la MK2 et de la boîte : chaque case montre le paramètre
  de son gabarit (scène tenue, sinon côté B), `--` sans barre pour une case
  vide, le candidat en vidéo inverse pendant un choix. `host/StatusCell`
  transporte le gabarit et le candidat.

### Modifié

- [10.B] `CLEAR` d'une scène au menu `SCENE` : remet aussi son gabarit par
  défaut.
- [10.B] Une scène compte comme utilisée (diodes des pads, menu) si elle
  porte un verrou ou un gabarit autre que le gabarit par défaut.

## [0.19.0] - 2026-12-09

### Ajouté

- [10.A] Gabarit d'effets par scène, côté moteur (`engine/Scenes`,
  `engine/Params.h`) : chaque scène porte ses 8 cases, le paramètre tenu par
  chaque encodeur. Un paramètre sorti du gabarit garde son verrou dans la
  banque, qui ne joue plus et revient si le paramètre revient. Un paramètre
  présent d'un seul côté du fondu part de son neutre de l'autre côté. Un
  emplacement vide prend le gabarit de l'autre côté. Ranger un paramètre dans
  une case qu'il n'occupait pas échange les deux cases. Aucun geste de la
  MK2 ne change encore un gabarit (10.B), aucun nouvel effet.
- [10.A] `LoopFx::setOrder` : les inserts `LOFI`, `FILT` et `KILL` passent
  dans l'ordre des cases du gabarit montré (celui du côté B), puis ceux du
  seul côté A.
- [10.A] Projets : les gabarits s'écrivent dans `project-N.json` (clé
  `cases`, par nom de paramètre, `--` pour une case vide). Un projet sans
  cette clé se relit avec le gabarit par défaut. Lecture et écriture non
  exécutées, à essayer dans l'app.

### Modifié

- [10.A] Avec le gabarit par défaut, l'ordre des inserts suit les cases :
  `FILT`, `KILL`, `LOFI`. Jusqu'à la v0.18.0 le moteur faisait passer `LOFI`
  en premier. Décision du 2026-12-09 : le gabarit par défaut est provisoire
  jusqu'à la 10.G. Rangé `LOFI`, `FILT`, `KILL`, le moteur rend la sortie de
  la v0.18.0 à l'échantillon près (empreinte comparée avant et après).

## [0.18.0] - 2026-12-09

### Ajouté

- [8.A] `miss-track-pi` (`pi/`, option `MISSTRACK_BUILD_PI`, préréglage CMake
  `pi`) : hôte du moteur sur le Pi, sans fenêtre. Client JACK à 2 entrées et
  2 sorties (`JackHost`), clock, transport et Program Change de la DT2 par
  le séquenceur ALSA (`AlsaClock`), MK2 en HID (commandes, écrans, LED),
  ligne d'état au terminal toutes les 10 secondes (tempo, charge vue par
  JACK, décrochages, liaisons). Construit et lancé sur le Pi 3B ; essai au
  casque à faire.
- [8.A] `host/` : code commun aux deux hôtes, sans JUCE (cible
  `miss-track-host`). `Queue` (file sans verrou, un écrivain, un lecteur),
  `Events` (évènement daté, dépilement vers le moteur), `StatusCell` (case
  d'état entre le fil audio et les autres), `Mk2Thread` (le fil qui tient la
  MK2, derrière une source remplaçable dans les tests).
- Limiteur en bout de la chaîne d'effets de la boucle (`engine/LoopFx`) : la
  boucle et ses queues de delay et de reverb restent sous le plein niveau.
  Constat du 2026-12-09 sur le Pi : la DT2 arrive à 0 dBFS, `DLY` et `REV`
  s'y ajoutaient et la sortie écrêtait (426 passages au plein niveau en
  4 minutes d'enregistrement). Attaque immédiate, canaux liés, retour lent
  du gain (1 dB en 1,1 s). En circuit seulement si un effet l'est : tout au
  neutre, la boucle sort intacte. Le direct n'y passe pas. Validé à
  l'essai sur le Mac le 2026-12-09.
- Tests : 168 (`tests/host/` : file, évènements, case d'état, fil de la MK2
  sur une fausse poignée HID ; `[limiter]` dans LoopFxTest).

### Modifié

- [8.A] L'app Mac est rebranchée sur `host/` : `AudioHost` garde l'audio, le
  MIDI et les projets, le reste vient de `host/`. `app/Mk2Facade` devient
  `host/Mk2Facade` (cible `miss-track-facade` remplacée par `miss-track-host`),
  ses tests passent de `tests/app/` à `tests/host/`. Comportement inchangé.
- [8.A] Les messages de la DT2 et de la MK2 sont datés par l'horloge
  monotone de `host/Events` au lieu de celle de JUCE.

### Supprimé

- [8.A] `app/Mk2Direct`, remplacé par `host/Mk2Thread`.

## [0.17.0] - 2026-12-09

### Ajouté

- [4.A] GROUP A ou B tenu + ERASE appuyé puis relâché, sans encodeur tourné :
  l'emplacement est libéré (`A:--` ou `B:--`), la scène garde ses verrous
  dans la banque. Le geste part au relâchement d'ERASE ; un encodeur tourné
  entre-temps ne retire que son verrou, comme avant.
- Outil `miss-track-bench` (`engine/bench/`) : temps de calcul du moteur par
  bloc, sans matériel audio, pour juger une machine cible. Premières mesures
  sur le Pi 3B dans SPEC.md, « Constats du banc sur le Pi ».
- Tests : 149.

## [0.16.0] - 2026-12-09

### Ajouté

- [7.C] L'app lit la MK2 en direct, en HID, sans `mr-brain trackz` : un fil
  (`app/Mk2Direct`) cherche la MK2 une fois par seconde, lit ses rapports,
  pousse les commandes dans une file sans verrou vers le fil audio, et écrit
  30 fois par seconde les tranches d'écran et les LED qui ont changé. LED et
  écrans éteints à la fermeture.
- [7.C] `app/Mk2Facade` (cible `miss-track-facade`, sans JUCE) : évènements de
  la MK2 vers les commandes de la table (CC 16 à 30, pads en CC 32 à 47,
  déplacements de plus de 63 pas en plusieurs messages) et LED des scènes,
  portage de `mr-brain/trackz.py` avec ses couleurs.
- [7.C] MK2 débranchée : relâchement envoyé au moteur pour tout ce qui était
  tenu, reprise à son retour.
- Tests : 146 (`tests/app/Mk2FacadeTest.cpp`, sur les cas de
  `mr-brain/tests/test_trackz.py`).

### Modifié

- [7.C] Tant que l'app tient la MK2, les CC du port `mr-brain trackz` sont
  ignorés et le SysEx de retour (écrans, scènes) n'est plus envoyé ; sans MK2
  en HID, le repli sur `mr-brain trackz` reste tel quel.
- [7.C] Ligne d'état de la fenêtre : `MK2: direct (HID)`, `MK2: mr-brain
  trackz` ou `MK2: missing`.
- CMake : l'app demande `MISSTRACK_BUILD_MK2_HID`.

## [0.15.0] - 2026-12-09

### Ajouté

- [7.B] `mk2::Device` : lecture, écriture, envoi des LED et d'une image
  entière, derrière une poignée HID abstraite (testée avec un faux) ;
  interrogation de l'état des boutons par GET_REPORT sur Linux, comme
  mr-brain.
- [7.B] Poignée par hidapi 0.15.0, tirée par CMake (cible
  `miss-track-mk2-hid`, option `MISSTRACK_BUILD_MK2_HID`) : `mk2::openDevice`,
  erreurs `NotFoundError` et `OpenError`.
- [7.B] Outil `mk2-probe` : affiche les évènements de la MK2, allume le pad
  frappé selon sa pression et le bouton tenu, pose une mire sur les deux
  écrans, éteint tout en sortant.
- Tests : 135.

## [0.14.0] - 2026-12-09

### Ajouté

- [7.A] Bibliothèque `mk2` (`mk2/`, cible `miss-track-mk2`), C++ sans JUCE ni
  moteur, étage pur de la Maschine MK2 en HID : décodage des rapports
  d'entrée (0x01 boutons, encodeur maître, 8 encodeurs ; 0x20 pads et
  pression), rapports de LED (0x80, 0x81, 0x82), rapports d'écran par
  tranches de 8 lignes. Aucun accès au périphérique, l'app ne s'en sert pas
  encore.
- [7.A] Tests en miroir dans `tests/mk2/`, sur les rapports d'exemple des
  tests Python de mr-brain.
- Tests : 128.

## [0.13.0] - 2026-12-08

### Ajouté

- [4.C] Projets : rubrique `PROJECT` du menu (`PROJ` de 1 à 8, `LOAD`, `SAVE`,
  avec confirmation). Un projet porte les 16 scènes, les scènes en place en
  A et en B, les réglages `FX` et les valeurs courantes.
- [4.C] Fichiers `project-1.json` à `project-8.json` dans
  `~/Library/Application Support/mr-trackz/` ; le dernier projet chargé ou
  sauvé est repris au lancement.
- Tests : 112.

## [0.12.0] - 2026-12-08

### Ajouté

- [4.E] Scènes aux pads de la MK2 : A ou B tenu + pad pose la scène du pad
  dans cet emplacement (pads 1 à 16 en CC 32 à 47). Un pad frappé seul ne
  fait rien.
- [4.E] État des scènes renvoyé à mr-brain pour les LED, en SysEx
  (`7D 02 <A> <B> <tenu> <m0> <m1> <m2>`) : scènes en place, emplacement
  tenu, scènes qui portent un verrou.
- Tests : 108.

## [0.11.0] - 2026-12-08

### Ajouté

- [4.A] Emplacement vide : A ou B tenu + encodeur maître un cran sous la
  scène 01 donne `A:--` ou `B:--`. Le côté vaut alors la valeur courante, et
  aucune scène de la banque n'est touchée.

- [4.A] Retouche passagère : l'encodeur seul déplace aussi, d'autant, les
  verrous du paramètre dans les scènes en place, sans rien écrire dans la
  banque. La retouche s'oublie quand l'emplacement change de scène ou se
  vide, ou avec ERASE tenu + encodeur pour un seul paramètre.

### Modifié

- [4.A] Reset général (ERASE tenu + appui de l'encodeur maître) : il vide les
  deux emplacements au lieu d'effacer les verrous des deux scènes en place.
  Les 16 scènes de la banque gardent leurs verrous.
- [4.A] Au lancement, les deux emplacements sont vides (avant : scène 01 en
  A, 02 en B).
- [4.B] Les lignes `CLR A` et `CLR B` du menu nomment la scène qu'elles
  vident : `CLR A:01`, `CLR B:07`.
- Tests : 106.

## [0.10.1] - 2026-12-08

### Modifié

- [4.A] [4.D] Scènes en place écrites `A:01` et `B:02` au lieu de `A01` et
  `B02`, sur l'écran de la boîte et sur l'écran droit de la MK2 : la lettre
  est l'emplacement, le numéro la scène de la banque commune. Le fondu
  raccourcit pour leur faire la place (boîte : de 84 à 72 pixels ; MK2 : de
  168 à 142 pixels).

## [0.10.0] - 2026-12-08

### Ajouté

- [4.D] Écrans de la MK2 : l'app dessine deux images de 256 × 64 et les
  envoie à `mr-brain trackz` (v0.55.0), qui les affiche. Écran gauche :
  tempo, état de la boucle, longueur, et les cases `FILT`, `DLY`, `FRZ`,
  `RTRG` au-dessus des encodeurs 1 à 4, ou le menu quand il est ouvert.
  Écran droit : fondu, scènes en place, et les cases `SPD`, `KILL`, `LOFI`,
  `REV` au-dessus des encodeurs 5 à 8. Police de la boîte doublée.
- [4.D] Retour vers mr-brain en SysEx sur le port `mr-brain trackz`, par
  tranches de 8 lignes ; seules les tranches qui changent partent, tout est
  renvoyé à la connexion puis toutes les 2 secondes. Écrans éteints à la
  fermeture de l'app.
- [4.D] Tests des écrans de la MK2 et des paquets (102 tests).

### Modifié

- [4.D] `engine/Screen` accepte une largeur de 256 pixels ; l'écran de la
  boîte reste en 128 × 64, son rendu ne change pas.

## [0.9.0] - 2026-12-08

### Ajouté

- [4.B] Menu, rubrique `SCENE` à la racine (`BACK`, `FX`, `SCENE`) : lignes
  `CLR A` et `CLR B`. Un premier appui affiche `OK ?` à droite de la ligne,
  le second retire tous les verrous de la scène en place dans cet
  emplacement. La molette, `BACK`, l'appui long et GROUP A ou B annulent la
  demande. Les valeurs courantes et les 15 autres scènes ne sont pas touchées.
- [4.B] Tests de la rubrique `SCENE` et de l'appui au relâchement (98 tests).

### Modifié

- [4.B] L'appui du menu agit au relâchement du poussoir, et plus à
  l'enfoncement : un appui long referme tout sans rien valider en passant, et
  n'ouvre plus le menu quand il est fermé. SHIFT est lu à l'enfoncement, il
  peut être lâché avant le poussoir.

## [0.8.0] - 2026-12-08

### Ajouté

- [4.A] Scènes : 16 scènes en mémoire, deux emplacements A et B (01 et 02 au
  lancement). GROUP A ou B tenu + encodeur : verrou dans la scène de cet
  emplacement, parti de la valeur jouée ; avec ERASE tenu : CLEAR ; avec
  l'encodeur maître : choix de la scène, de 01 à 16.
- [4.A] Interpolation des 8 paramètres au fader, entre le côté A et le côté B ;
  un côté sans verrou vaut la valeur courante (règle de l'Octatrack). La
  position glisse d'un cran au suivant en 50 ms environ.
- [4.A] Écran : `A01` et `B02` autour du fondu, repère A au-dessus et repère B
  sous chaque barre ; A ou B tenu, les cases montrent la scène tenue.
- [4.A] ERASE tenu + appui de l'encodeur maître : tout au neutre d'un coup,
  les 8 valeurs courantes et les verrous des deux scènes en place (revu à
  l'essai : la première version gardait les verrous).
- [4.A] Tests des scènes (91 tests).

### Modifié

- [4.A] Le fondu à l'écran passe de 104 à 84 pixels, pour loger les numéros
  de scène.

## [0.7.0] - 2026-12-08

### Ajouté

- [3.D] Menu : SHIFT + appui de l'encodeur maître l'ouvre, SHIFT + encodeur
  maître parcourt les lignes, un appui valide, un appui long (0,6 s) ou le
  bouton A ou B referme tout. Racine `BACK` / `FX`.
- [3.D] Rubrique `FX` : temps du delay (`1/16`, `1/8`, `3/16`, `1/4`),
  feedback du delay et résonance du filtre (0 à 100 %, par 5), division du
  retrig (`1/4`, `1/8`, `1/16`, `1/32`). Un réglage en édition s'applique à
  chaque cran. Valeurs par défaut inchangées, non sauvées d'un lancement à
  l'autre.
- [3.D] Écran : les lignes du menu à la place des 8 cases, ligne choisie en
  vidéo inverse ; signes `X`, `/` et `%`.
- [3.D] Garde-fou du feedback du delay : le retour réinjecté est borné en
  douceur au-delà de la pleine échelle.
- [3.D] Tests du menu, de ses réglages et de son écran (79 tests).

## [0.6.0] - 2026-12-08

### Ajouté

- [3.C] `SPD` : vitesse de lecture de la boucle, hauteur comprise, dans le
  lecteur par tranches. À droite de 1 à 2 fois la vitesse ; à gauche de 1 à 0
  à mi-chemin, puis à l'envers jusqu'à − 1. Hors du centre la boucle défile en
  bande libre, sans repartir aux tranches (revu à l'essai : la première
  version était trop hachée) ; elle se recale au retour au centre. Vitesse
  lissée sur 15 ms, niveau qui descend vers 0 autour de l'arrêt de la bande.
- [3.C] `RTRG` : à chaque croche, le début de la croche est répété bout à
  bout 2, 3, 4, 8 ou 16 fois (crans musicaux, resserrés à l'essai : 6 et 12
  retirés), chaque grain sur son instant de la clock, à tous les tempos.
- [3.C] Prises entre deux échantillons (`Tap::frac`), interpolées par le
  moteur ; à vitesse d'origine la boucle sort toujours au bit près.
- [3.C] Tests de la vitesse et du retrig (66 tests).

## [0.5.0] - 2026-12-08

### Ajouté

- [3.B] `DLY` : delay stéréo calé sur la clock (3/16 de mesure, feedback
  50 %), dont le temps suit les changements de tempo.
- [3.B] `FRZ` : gel du delay ; l'entrée se ferme et la boucle sèche se fond
  dans le fragment gelé, qui tourne seul à fond (revu à l'essai). `DLY` règle
  le niveau du retour, le delay enregistrant toujours la boucle.
- [3.B] `REV` : reverb à 8 lignes à retard bouclées, durée de 3 s ; retour
  baissé de 5,3 dB après mesure, au niveau de la boucle envoi à fond.
- [3.B] Delay pris après `KILL`, reverb après le delay ; queues vidées quand la boucle est relâchée.
- [3.B] Tests du delay, du gel et de la reverb (53 tests).

### Modifié

- [3.A] `LOFI` : compensation de niveau recalée sur une mesure (le niveau
  montait de 3,3 dB vers 30 % de la course, il tient maintenant à 0,5 dB près).

## [0.4.0] - 2026-12-08

### Ajouté

- [3.A] Paramètres d'effet aux 8 encodeurs de la MK2 (`engine/Params.h`) :
  un tour pour la course, butées, zone neutre de 4 % au centre des
  bipolaires, remise au neutre par ERASE tenu + encodeur.
- [3.A] Effets sur la boucle (`engine/LoopFx`), écrits dans le moteur sans
  DaisySP : `LOFI` (saturation chaude puis écrêtage, bits et fréquence
  réduits en fin de course, filtrés contre le repliement ; revu à l'essai), `FILT` (passe-bas à gauche,
  passe-haut à droite, 12 dB), `KILL` (passe-haut 24 dB de 20 à 250 Hz).
  Valeurs lissées ; au neutre la boucle sort intacte ; le direct n'y passe pas.
- [3.A] Tests : `tests/engine/LoopFxTest.cpp`, tests des encodeurs (46 tests).

### Modifié

- [3.A] Écran : ligne d'état resserrée (tempo sans `BPM`, `LOOP` au centre),
  deux rangées de 4 cases (nom du paramètre et barre de valeur), fondu en bas.

## [0.3.0] - 2026-12-08

### Ajouté

- [2] Étirement au tempo par tranches (`engine/SlicePlayer`) : la boucle est
  découpée en doubles croches, chaque tranche part sur son tic à vitesse
  d'origine. Tempo plus rapide : fondu d'entrée de 2 ms avant le tic. Tempo
  plus lent : trou comblé par la fin de la tranche relue à l'envers, en fondu
  (choisi à l'oreille contre une queue en fondu). Tempo de la capture : lecture continue, identique à la v0.2.
- [2] Stop de la DT2 : la boucle continue au dernier tempo connu ; au Start
  elle repart de son début.
- [2] Écran : `LOOP 160` quand la clock s'écarte du tempo de la capture.
- [2] Fenêtre du prototype Mac : forme d'onde de la boucle figée avec la tête
  de lecture et un trait par temps, allumée en vert 1 s à chaque nouvelle
  capture, avec numéro, longueur et tempo de la capture.
- [2] Fenêtre : pattern en cours de la DT2 (Program Change) et nombre de
  mesures depuis le dernier mouvement du fondu.
- [3] Slice 3 cadrée (`SPEC.md` § Slice 3) : effets découpés en 3.A à 3.D,
  courses des 8 paramètres proposées, 7 points à confirmer. Rien de codé.
- [2] Tests : `tests/engine/SlicePlayerTest.cpp` et tests d'étirement du
  moteur (38 tests).

## [0.2.2] - 2026-12-08

### Ajouté

- [2] Slice 2 cadrée (`SPEC.md` § Slice 2) : étirement au tempo par tranches
  d'une double croche tenues par la clock, deux comblements à comparer,
  4 points à confirmer avant de coder. Rien de codé.

### Modifié

- [1] Interface en anglais : écran de la boîte (`BAR` au lieu de `MES`, `LOOP`
  au lieu de `BOUCLE`) et lignes d'état de la fenêtre. Code, tests et docs
  restent en français.

## [0.2.1] - 2026-12-08

### Modifié

- [1] Course du fondu ramenée de 32 à 16 crans de l'encodeur maître (1 tour
  au lieu de 2) : jugée trop longue à l'essai.

## [0.2.0] - 2026-12-08

### Ajouté

- [1] Moteur C++ sans JUCE ni libDaisy (`engine/`) : suivi de la clock MIDI
  (tempo par régression sur les tics, barres de mesure depuis le Start),
  mémoire tournante, capture rétroactive de 1, 2 ou 4 mesures calée sur la
  dernière barre (au bouton, à la sortie de la butée A, recapture à la barre
  suivante), relâchement au retour en A, boucle au tempo de sa capture, fondu
  à puissance constante lissé, interprétation des commandes de la MK2 (SHIFT,
  crans, butées), rendu de l'écran 128 × 64.
- [1] App JUCE autonome du prototype Mac (`app/`) : entrée et sortie audio
  sur deux périphériques, clock de la DT2 et commandes de `mr-brain trackz`
  par files sans verrou, fenêtre avec l'écran de la boîte agrandi et l'état
  des liaisons, réglages audio gardés.
- [1] Tests du moteur sur signaux et clock simulés (Catch2), build CMake hors
  du vault, `README.md`.

### Modifié

- [1] Mémoire tournante portée de 4 à 5 mesures (`SPEC.md` § Capture et
  boucle) : la boucle de 4 mesures s'arrête à la dernière barre passée.

## [0.1.0] - 2026-12-08

### Ajouté

- [0] Cadrage du projet et vérifications sur fiches : carte Seed3 retenue,
  sorties de la DT2 (+18 dBu en crête, symétrie d'impédance, 440 Ω),
  atténuateur PGA2320 en ±15 V, réglages MIDI de la DT2, schéma de principe
  de la voie sèche. Constats dans `SPEC.md` § Constats slice 0. Restent deux
  essais sur la machine (questions 4 et 13).

### Modifié

- [0] Façade : 8 encodeurs sans fin à poussoir et un écran OLED à la place
  des 8 potards (question 14 tranchée). Liste d'achat du prototype revue,
  écran sorti du hors-périmètre.
- [0] Scènes et projets cadrés (`SPEC.md` § Scènes et projets) : banque de
  16 scènes par projet affectées aux emplacements A et B, scènes à verrous,
  CLEAR au poussoir des encodeurs, encodeur SELECT gros et cranté à poussoir,
  8 projets sauvés en flash par un geste explicite. Les presets sortent du
  hors-périmètre.
- [0] Menu (`SPEC.md` § Menu) : toute la configuration passe par la molette
  et le poussoir de SELECT, arborescence proposée (projet, scène, réglages).
- [0] Capture (`SPEC.md` § Capture et boucle) : capture automatique quand le
  fader quitte la butée A, boucle relâchée au retour en A, recapture à la
  barre de mesure suivante si CAPTURE est pressé pendant qu'une boucle joue.
- [0] Budget de broches : brochage de la Seed3 lu (31 broches, D0 à D30),
  poussoirs de CLEAR sur une échelle de résistances (1 broche au lieu de 8),
  prototype à 30 broches sans circuit d'extension, boîte finale à 32
  (question 16).
- [0] Plan : prototype sur le Mac avant la plaque d'essai (`SPEC.md`
  § Prototype sur le Mac). Slices 1 à 4 en C++ sur le Mac avec la DT2 par
  Overbridge et la MK2 par mr-brain et un port MIDI virtuel ; nouvelle
  slice 4.P de portage sur Seed3, achat reporté ; crossfader du prototype à
  l'encodeur maître de la MK2, SELECT sous SHIFT (question 18) ; question
  19 (MK2 sur le Mac) ouverte.
- [1] Slice 1 cadrée (`SPEC.md` § Slice 1) : capture et boucle sur le Mac,
  table des messages MIDI de la MK2 (CC 16 à 30, port `mr-brain trackz`),
  GROUP A / GROUP B / REC pour A / B / CAPTURE, lecture HID de la MK2 sur
  le Mac confirmée par essai. Rien de codé.
- [0] Longueur de la boucle à SELECT tourné seul, sélecteur à 3 positions
  abandonné (questions 6 et 17 closes) : prototype à 29 broches, boîte
  finale à 31 sur 31.
- [0] Effets (`SPEC.md` § Effets sur la boucle) : liste des 8 paramètres
  arrêtée (filtre, delay, gel, retrig, vitesse, kill du grave, lo-fi, reverb
  avec comb en repli), pas de seconde page, réglages secondaires dans une
  rubrique `EFFETS` du menu, sauvés par projet. Question 10 close, question 5
  réduite aux courses exactes ; `RTRG` balaie la taille de la tranche, division
  au menu.
