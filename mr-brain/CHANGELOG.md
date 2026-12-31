# Changelog — mr-brain

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). Chaque slice
de `SPEC.md` § Phases = une entrée balisée `[N]` et une version mineure.

## [Non publié]

## [0.104.0] - 2026-12-31

### Ajouté

- [45] TEMPO quand `mr-brain` tient l'horloge (lancé seul) : un appui
  verrouille, l'encodeur maître règle le tempo (1 BPM par cran, 0,1
  sous SHIFT, de 60 à 200), `InternalClock.set_bpm` l'applique dès le
  top suivant ; le métronome de l'app sonne tant que TEMPO est
  verrouillé (`remote.metronome`, SysEx `7D 22`, slice 36 de
  `miss-tables`). DT2 maître : `TEMPO: DT2 clock`. LED TEMPO pleine
  verrouillé, faible disponible. Le tempo n'est pas écrit dans le
  projet.
- [43.B] Le swing de la MK2 part vers l'app à chaque changement et à
  l'entrée en `SEQ` (`remote.seq_swing`, `7D 21`, 34.C de
  `miss-tables`).
- [43.A] Pression des notes tenues en enregistrement
  (`remote.seq_rec_pressure`, `7D 1E`, 34.A de `miss-tables`) : à
  l'échelle de l'aftertouch, quand elle change, au plus une fois par
  tic d'horloge et par pad (20 ms sans clock).
- [43.D] REC tenu en `SEQ` : clavier d'essai, les notes sonnent et rien
  ne s'écrit (`REC SEQ try`) ; l'enregistrement ne s'arme qu'au
  relâché. REC appuyé armé : l'écriture cesse dès l'appui.

### Modifié

- [43.D] `_grid_rec_toggle` devient `_grid_rec_press` /
  `_grid_rec_release` ; propriété `Engine.grid_keys`. 593 tests verts.
  Jamais essayé.

## [0.103.0] - 2026-12-31

### Ajouté

- [47] BROWSE dans tous les modes : hors d'une track du synthé il vise
  la dernière partie visée (mode synthé, track 13 ou 14 en `SEQ`,
  BROWSE ; la partie 1 au départ) et rend les écrans à l'app le temps
  de l'appui (`Engine.app_screens`). `BROWSE: no synth` ne reste que si
  l'app ne dit plus ses patchs depuis 3 s, à la sélection de projet ou
  groupe SOLO tenu. LED BROWSE faible partout.

## [0.102.0] - 2026-12-31

### Ajouté

- [46] En `SEQ`, les notes tenues ensemble au clavier sous NAVIGATE
  deviennent l'accord des prochains trigs de la track (4 notes au
  plus, `SEQ CHORD 3` à l'écran) : le trig est posé avec la première
  (`7D 07`), les autres suivent par `7D 1B`. Une note seule remplace
  l'accord. Un accord par track, gardé pour la session.

## [0.101.0] - 2026-12-31

### Ajouté

- [44] En `SEQ`, SHIFT + flèche `<` ou `>` du transport décale d'un pas
  la page affichée de la track, en boucle (`remote.seq_shift`, SysEx
  `7D 20`, slice 35 de `miss-tables`) ; `SHIFT A >` à l'écran. Sans
  SHIFT, les flèches restent l'octave du clavier.

## [0.100.0] - 2026-12-31

### Ajouté

- [43.A] REC en mode `SEQ` arme l'enregistrement en direct dans la
  séquence de la track (34.B de `miss-tables`, v0.99.0) : les pads
  deviennent le clavier de la track, celui de NAVIGATE tenu ; chaque
  note sonne comme d'habitude et part en plus vers l'app
  (`remote.seq_rec_on`, SysEx `7D 1D`, puis `remote.seq_rec_off`,
  `7D 1F`, au relâché), qui l'écrit au pas le plus proche avec sa
  durée. REC à nouveau, ou la sortie du mode `SEQ`, rend les pas ; les
  notes encore tenues sont dites relâchées. LED REC pleine armée,
  faible en `SEQ` ; `REC SEQ` à l'écran droit.

### Modifié

- [43.A] En mode `SEQ`, REC n'arme plus la boucle de gestes ; SHIFT +
  REC et REC + bouton d'écran la règlent encore. Hors `SEQ`, rien ne
  change. 584 tests verts (4 nouveaux). Jamais essayé.

## [0.99.0] - 2026-12-31

### Modifié

- [40.K] MUTE + pad n s'adresse au séquenceur `SEQ` de l'app
  `miss-tables` (sa 33.J, v0.98.0), plus à la DT2 (arbitré le
  2026-12-31, à l'essai) : il mute ou rouvre la séquence de la track n
  (`remote.seq_mute`, SysEx `7D 1C`). Plus aucun CC de mute n'est
  envoyé à la DT2 ; ses mutes, faits sur la machine, sont toujours lus
  et affichés sur l'écran gauche. MUTE tenu : pads des séquences
  ouvertes à la couleur de la track, mutées éteints. Les mutes sont
  redits à l'app avec le chemin du fichier (chargement du projet, app
  relancée). Journal : mute d'origine `mk2`, portée `seq`.
- [42] Mode synthé (SCENE) : les boutons d'écran prennent l'ordre du
  mode `SEQ` (arbitré le 2026-12-31, constat d'essai : « la page fx
  n'est pas à la même place ») : bouton 1 = page `PERF` des macros,
  boutons 2 à 8 = `SRC FLTR AMP FX MOD OP MTRX` ; `MOD` parcourt
  `ENV` puis `LFO` (`remote.SYNTH_SCREENS`, `SYNTH_ZONES`).
- 579 tests verts (4 adaptés). Jamais essayé.

### Corrigé

- Mode `SEQ`, page `TRIG` ouverte (constat de l'essai du 2026-12-31 :
  « pas de page 2 de TRIG ») : l'écran dit `TRIG 1/2` mais BROWSE ◀ ▶
  ne faisait rien, seul le bouton d'écran 1 passait à `TRIG2`. Les
  flèches passent maintenant de `TRIG1` à `TRIG2` et retour ; `SETUP`
  reste au bouton 1.
- Mode `SEQ`, SHIFT + SCENE (constat de l'essai du 2026-12-31 : sans
  effet) : sur la track 13 ou 14, il passe à l'autre partie du synthé,
  comme en mode synthé (la track sélectionnée devient l'autre, la page
  est redemandée). Sur une track de la DT2 : `SEQ: select a synth
  track first`. 580 tests verts.

## [0.98.0] - 2026-12-31

### Ajouté

- [40.I] Mode `SEQ`, track de la DT2 : les boutons d'écran 7 et 8
  ouvrent les deux pages de CC de la track (`GRID_TRACK_PAGES`), LED
  pleine sur la page affichée ; depuis une page `TRIG`, ils rendent les
  écrans à la track (`remote.seq_show(0)`). Boutons 2 à 6 toujours sans
  effet (pages calquées sur la DT2 reportées, arbitré le 2026-12-31).
- [40.E] Manuel : note « Le séquenceur SEQ » (`manual/19b-seq.md`),
  avec son plan d'essai ; capture `19b-seq-page` dans
  `docs/screens.py`.
- [40.J] Mode `SEQ`, tracks 13 et 14 (constat de l'essai du
  2026-12-31 : pad tenu + encodeur sans effet) : une partie du synthé
  n'a pas de pages de CC, et le geste y posait un verrou de CC que
  l'app ignore. La page `TRIG1` s'ouvre d'office quand aucune page ni
  zone n'est ouverte ; le bouton 1 y tourne sur `TRIG1`, `TRIG2`,
  `SETUP` ; elle se referme en passant à une track de la DT2, sauf si
  elle a été choisie à la main.
- 579 tests verts (2 nouveaux).

### Modifié

- [40.E] Manuel remis à jour des modes (36.A, 36.B, 40.A) : `KEYS` au
  lancement, `SEQ` sous SHIFT + PAD MODE, `ASEQ` sous SHIFT + PATTERN,
  synthé au bouton SCENE, fond qui continue, SOLO tenu seulement.
  Notes touchées : 01 à 04, 11, 12, 14, 15, 17 à 22, 30, 31, 40, 41,
  index. Captures refaites.

### Retiré

- [40.E] Note « Le kit » (`manual/10-pads-mpc.md`), capture
  `10-frappe`, section `mpc` de « Configuration » : le mode `MPC` est
  retiré depuis la 40.A.

## [0.97.0] - 2026-12-31

### Ajouté

- [40.H] Mode `SEQ` : les boutons d'écran prennent l'ordre des touches
  du Digitone (33.C.2 de `miss-tables`, sa v0.97.0). Bouton 1 `TRIG` :
  `TRIG1`, `TRIG2`, `SETUP`, puis retour aux pages de la track
  (`remote.seq_show`, CC 110). Tracks 13 et 14 : boutons 2 à 8 = `SRC`,
  `FLTR`, `AMP`, `FX`, `MOD` (zone élargie `ENV` puis `LFO`, CC 103
  valeur 8), `OP`, `MTRX`, zones de l'app ouvertes sans quitter `SEQ` ;
  BROWSE ◀ ▶ en change la page. Tracks de la DT2 : boutons 2 à 8 sans
  effet.
- Page de l'app ouverte depuis `SEQ` : écrans de l'app, encodeurs
  relayés à l'app (`Engine.grid_app`) ; rien ne part vers la DT2.
- Accords : pad de pas tenu + NAVIGATE + clavier, la première note
  remplace celles du pas, les suivantes s'ajoutent (`remote.seq_note`,
  SysEx `7D 1B`).
- 577 tests verts (5 nouveaux). Jamais essayé.

### Modifié

- Mode `SEQ` : le menu GAMME / TRACK / QUANT / PHRASE / `DIV` des
  boutons d'écran 1 à 5 n'y est plus accessible (l'appui sur l'encodeur
  maître parcourt toujours ses entrées).

## [0.96.0] - 2026-12-30

### Ajouté

- [40.G] Bouton STEP tenu = `FILL` des séquences `SEQ` de l'app
  (`remote.seq_fill`, SysEx `7D 1A`, 33.C.1 de `miss-tables`), dans tous
  les modes ; LED faible, pleine tant qu'il est tenu.
- 572 tests verts (1 nouveau). Jamais essayé.

## [0.95.0] - 2026-12-30

### Ajouté

- [40.F] Séquences `SEQ` par pattern (33.F de `miss-tables`) : le
  fichier `<set>.seq.json`, à côté de `<set>.patterns.yaml`, est annoncé
  à l'app (`remote.seq_file`), redit quand elle se dit sans fichier
  (`Engine.on_seq_state`). Au Program Change, le pattern lui est annoncé
  à la barre du changement, au même instant que les patchs
  (`Engine._seq_recall`, `remote.seq_pattern`).
- [40.F] BROWSE tenu + encodeur maître range aussi les séquences
  (`remote.seq_store`) ; BROWSE tenu + ERASE retire aussi leur entrée.
  Sans partie allumée, le message devient `A12: SEQ ONLY, NO PATCH`.
  Le témoin de la page PERF ne dit `SAVED` que si les séquences le
  sont aussi.
- `remote.seq_speed`, `remote.seq_steps` : messages de la 33.H, sans
  geste pour l'instant.
- 571 tests verts (7 nouveaux). Jamais essayé.

## [0.94.0] - 2026-12-30

### Ajouté

- [40.D] Relais des séquences `SEQ` des tracks de la DT2 : les notes et
  les CC que l'app `miss-tables` émet sur son port (canal = track, sa
  33.G) partent vers la DT2, pour les tracks 1 à 12 et 15
  (`remote.RELAY_TRACKS`, `Engine.on_seq_relay`). `SysexIn` lit aussi
  les notes et les CC de canal.
- [40.D] Verrou d'un CC : en `SEQ` sur une track de la DT2, pad de pas
  tenu + encodeur envoie `7D 12` à l'app (`remote.seq_lock_cc`,
  `Engine._grid_lock`) ; rien ne part vers la DT2, la valeur de la
  track ne change pas. Fin d'un verrou (`7D 13` de l'app) : la valeur
  de la track est rendue à la DT2 (`Engine.on_seq_free`).
- 564 tests verts (3 nouveaux). Jamais essayé.

## [0.93.0] - 2026-12-30

### Modifié

- [40] Compléments de la 40.B et de la 40.C pour les verrous de
  `miss-tables` (sa 33.D.2) : état 3 d'un pas (trig verrouillé), pad à
  la couleur de la track éclaircie vers le blanc ; ERASE tenu + pad
  envoie l'étendue 3 de `7D 10` (verrous du pas, sinon le pas).

## [0.92.0] - 2026-12-30

### Ajouté

- [40.C] Copier en `SEQ`, DUPLICATE tenu : pad source puis pads cibles
  (un pas), GROUP source puis GROUP cibles (une page), SELECT + pad (la
  séquence entière vers une autre track). `remote.seq_copy_step`,
  `seq_copy_page`, `seq_copy_track` (SysEx `7D 0D` à `7D 0F`).
- [40.C] Vider en `SEQ` : ERASE tenu + pad (le pas), ERASE tenu + GROUP
  (la page), ERASE bref deux fois en moins de 3 s (la séquence).
  `remote.seq_clear` (`7D 10`).
- [40.C] Figer un `ARPG` ou une `ASEQ` dans `SEQ` : DUPLICATE + PAD
  MODE, transport lancé. 8 mesures déroulées sur une copie du moteur,
  écrites note par note dans l'app (`remote.seq_write`, `7D 11`),
  l'arpège s'arrête, on entre en `SEQ`.
- 561 tests verts (4 nouveaux). Jamais essayé sur la MK2 ni avec l'app.

## [0.91.0] - 2026-12-30

### Ajouté

- [40.B] Mode `SEQ`, sous SHIFT + PAD MODE : les pads sont les 16 pas
  d'une page de la séquence de la track sélectionnée, tenue par l'app
  `miss-tables` (sa slice 33). Pad frappé, pression et relâché partent
  en SysEx (`7D 07` à `7D 09`), avec la dernière note jouée sur la track
  (à défaut, la tonique de la banque) ; l'état `7D 0B` rendu par l'app
  allume les pads (trig plein, pas vide faible, pas en lecture blanc).
  GROUP A à H = la page, SHIFT + GROUP n = longueur de n pages
  (`remote.seq_length`, SysEx `7D 0C`) ; NAVIGATE tenu = le clavier.
  Jamais essayé sur la MK2 ni avec l'app.

### Retiré

- [40.A] Mode `MPC` : la table `mpc` de `config/default.yaml`,
  `MpcPad`, `Config.mpc_pad`, la ligne « label, track, tranche » de
  l'écran gauche. `play.mode` n'accepte plus que `KEYS`. PAD MODE reste
  `KEYS` ; les flèches d'octave valent dans tous les modes.
- 557 tests verts. Manuel non repris (40.E).

### Ajouté (avant arbitrage)

- [40] Table des messages du séquenceur `SEQ` de l'app (33.B de
  `miss-tables`) recopiée dans `remote.py`, sans geste de la MK2 :
  `seq_press`, `seq_pressure`, `seq_release`, `seq_view` (SysEx `7D 07`
  à `7D 0A`), lecture de l'état de la page `seq_page` (`7D 0B`),
  `SeqRangeError`. 554 tests verts.

### Modifié

- Documentation : 40.A et 40.B arbitrées le 2026-12-30 (`ARBITRAGES.md`,
  « Slice 40 »), `SPEC.md` repris (modes, section « Mode `SEQ` »).

- Documentation : slice 40 cadrée le 2026-12-30 dans `ARBITRAGES.md`,
  sans code : mode `MPC` retiré, mode `SEQ` (façade du séquenceur de
  `miss-tables`, sa slice 33), qui remplace la grille `STEP` de la
  slice 27. Quatre points arbitrés, douze propositions à confirmer.
- Documentation : slice 36 cadrée le 2026-12-28 dans `ARBITRAGES.md`,
  sans code : modes exclusifs (`MPC`, `KEYS`, `ARPG`, `ASEQ`, synthé),
  SELECT, SOLO et MUTE temporaires, NAVIGATE sorti des modes, pads au
  clavier en mode synthé et SHIFT + pad pour la matrice. Sept points arbitrés, cinq propositions à
  confirmer. `SPEC.md` (cibles, phases) y renvoie.

- Documentation : slice 35 cadrée le 2026-12-28 dans `ARBITRAGES.md`,
  sans code. SCENE ouvre un calque du synthé (verrouillé à l'appui bref,
  momentané bouton tenu) ; SHIFT + bouton d'écran puis encodeur maître
  joue une transition `miss-track`, rendue aussitôt au relâché de SHIFT,
  avec un verrou. Trois points arbitrés, propositions 1 à 16 à
  confirmer. `SPEC.md` (cibles, phases, boutons promis) y renvoie.

- Documentation : deux idées consignées le 2026-12-26 dans
  `ARBITRAGES.md` (« Idées consignées le 2026-12-26 »), sans numéro de
  slice ni code : verrous par pas vers `miss-tables` (tracks 17 et 18),
  et jusqu'à 8 pages de 16 pas avec un multiplicateur de résolution pour
  `STEP` et `ASEQ`. Six points arbitrés, dix à trancher au cadrage.
  `SPEC.md` (cible `STEP`) et `SEQUENCEUR.md` (hors périmètre, « plus de
  16 pas » levé) y renvoient.

- Documentation : `SPEC.md` réduite à la description de l'outil (en
  service, à essayer, cible), 3 664 lignes ramenées à 1 048. Les
  cadrages, les décisions datées, les mesures et les retours d'essai
  passent dans `ARBITRAGES.md`, qui reprend l'ancien texte en entier,
  titres inchangés : les renvois « SPEC.md § Slice N » et « SPEC,
  question N » du code et de ce fichier s'y lisent. `README.md`,
  `SEQUENCEUR.md` et `docs/GUIDE.md` renvoient aux deux fichiers.
- Documentation : manuel par notes dans `manual/`, sur le modèle de
  celui de miss-tables (index et règles d'écriture, `assemble.sh`, table
  des réglages fabriquée). Premier lot : « Introduction », « Vue
  d'ensemble », « Prise en main », « Lire les écrans et les LED », « État
  d'avancement ». Second lot, le bloc « Jouer » : « Le kit », « Le
  clavier », « Vélocité et pression », « Tracks et encodeurs », « Mutes »,
  « Perform », « Banques et phrases », « Quantize, swing, note repeat ».
  Troisième lot, la fin du bloc « Jouer » : « L'arpégiateur », « Le
  séquenceur », « La boucle de gestes », « Le synthé », « Garder dans la
  DT2 », avec quatre captures de plus (`19-pas`, `19-sequence`,
  `20-boucle`, `21-synthe`) et leurs scènes dans `docs/screens.py`.
  Quatrième lot, « Fichiers et outils » et l'annexe : « Projets »,
  « Configuration », « Le Pi », « Sans matériel », « Journal de
  session », « Façade de miss-track », « Aide-mémoire ». Le manuel est
  complet. Les captures passent de `docs/img/` à `manual/img/`,
  préfixées du numéro de leur note ; `docs/screens.py` y écrit.
  `docs/GUIDE.md`, arrêté à la v0.49.0, est retiré : `README.md` et
  `SPEC.md` ne renvoient plus qu'au manuel.

### Corrigé

- `config/default.yaml` : le commentaire de `sim.pressure` annonçait la
  vélocité 100 ; avec la courbe actuelle (`full_scale` 3000, `gamma`
  0,4), 2080 donne 108. Valeur inchangée.

## [0.90.0] - 2026-12-30

### Ajouté

- [41] AUTO WRITE tenu en mode synthé : viser la cible d'un LFO de
  l'app `miss-tables` (sa slice 32.B, v0.87.0 ou plus). Le bouton
  envoie le CC 109 du canal 16, 127 à l'appui et 0 au relâché, après
  le CC 102 de la partie visée ; l'app arme la visée si elle montre une
  page `LFOn`, le premier encodeur tourné sur n'importe quelle page
  désigne la cible. LED faible en mode synthé, pleine tant que le
  bouton est tenu, éteinte ailleurs. `remote.aim`, `Engine.aiming`.
  552 tests verts, jamais essayé sur la machine.

## [0.89.2] - 2026-12-29

### Corrigé

- Arpège (`ARPG`, `ASEQ`) : tant qu'un pad est tenu, la vélocité de sa
  note ne descend plus sous celle de la frappe. Elle suivait la
  pression seule : un doigt qui se détendait après l'attaque faisait
  tomber les notes (jusqu'à 20 sur 127 relevés le 2026-12-29), et
  l'arpège sonnait plus faible que le clavier. Appuyer plus fort que la
  frappe accentue toujours.

- Page des macros : la vidéo inverse de la partie visée est sur le nom
  de son patch, plus sur l'étiquette `G16 SAVED`, qui se lisait comme
  si elle avait pris le focus à la place du patch.

## [0.89.1] - 2026-12-29

### Corrigé

- [39.B] Les messages du rangement des patchs (`A12 SAVED`, `A12 ERASED`,
  `NO SYNTH`, `NO PATTERN`, `SYN2: NOT IN PATCHES`) ne sortaient que
  dans la console : en mode synthé la MK2 montre les écrans de l'app,
  pas le bandeau de `mr-brain`. Ils sont incrustés 1,5 s en haut de
  l'écran gauche de l'app.

### Ajouté

- [39.B] Page des macros (SCENE) : à droite du nom de chaque patch, le
  pattern de la DT2 et `SAVED` ou `UNSAVED` (patch en place rangé ou non
  pour ce pattern), en vidéo inverse sur l'écran de la partie visée.
  Un carré en haut à droite de l'écran d'une partie s'allume 0,2 s
  quand une note d'une track MIDI de la DT2 lui est relayée (pas en
  `play --synth` sans DT2). Incrusté par `mr-brain` sur les écrans de
  l'app, sans changement de `miss-tables`.

### Modifié

- `ARPG`, et clavier d'`ASEQ` : le pad de la note que l'arpège joue
  s'allume à sa couleur pleine le temps du pas (note entendue : accord,
  progression et mélodie d'`ASEQ` compris ; hors des 16 pads, le pad de
  la même note à une autre octave). Les pads tenus dans l'arpège sont
  éteints tant que leur note ne joue pas. Avant, ils restaient pleins,
  sans dire ce qui jouait. Un niveau intermédiaire (0,45) essayé sur la
  MK2 ne se lisait pas.

- ERASE bref en `ARPG` et en `ASEQ`, en deux temps (arbitré le
  2026-12-29) : des notes dans l'arpège, il les vide (`ARP CLEAR`),
  maintien et config gardés ; sans note, il fait comme avant (boucle de
  gestes vidée en `ARPG`, séquence à plat en `ASEQ`). Page `VOX`
  inchangée.

- Documentation : essai du 2026-12-29 dans `ARBITRAGES.md` (trois
  arbitrages, idées consignées, constat sur la pression non enregistrée
  par la DT2).

## [0.89.0] - 2026-12-29

### Ajouté

- [39.B] Ranger les patchs du synthé depuis la MK2 : en mode synthé,
  BROWSE tenu + appui sur l'encodeur maître écrit les patchs en place
  des deux parties pour le pattern en cours (`A12 SAVED`) ; BROWSE tenu
  + ERASE retire l'entrée. Rien n'est écrit sans ce geste.
- [39.B] `mr-brain` lit le patch en place dit par l'app `miss-tables`
  (SysEx `7D 06`) : un patch déjà en place n'est pas redemandé, un
  patch changé au clavier du Mac est vu.
- [39.C] Manuel : « Le synthé », « Un patch par pattern » ;
  aide-mémoire, état et hub des projets à jour.

## [0.88.0] - 2026-12-29

### Ajouté

- [39.A] Patchs du synthé par pattern de la DT2 : table
  `projects/<set>.patterns.yaml` (`A12: {13: pad/brume, 14: lead/corne}`),
  lue au chargement du projet. Au Program Change, `mr-brain` fait
  préparer les patchs par l'app `miss-tables` (SysEx `7D 04`), puis les
  fait jouer à la barre où la DT2 change (SysEx `7D 05`, daté par
  l'ordonnanceur) ; transport arrêté, tout de suite. Entrée partielle
  et pattern sans entrée : les patchs en place sont gardés.
- [39.A] `patterns.py` : modèle, lecture et écriture rejouable de la
  table ; la sélection de projet saute `*.patterns.yaml`.

## [0.87.0] - 2026-12-28

### Ajouté

- [38] CONTROL tenu + encodeur 1 à 8, en mode synthé : le tour part sur
  les CC 40 à 47 du canal 16, que miss-tables prend pour son `Ctrl` +
  encodeur. Sur la page `FX`, il choisit l'effet de la case (un par
  cran, 16 par tour) ; relâché, l'encodeur dose. CONTROL passe devant
  SHIFT ; sa LED est faible en mode synthé, pleine tenu. Demande
  miss-tables v0.78.0.

## [0.86.0] - 2026-12-28

### Ajouté

- [37] SCENE affiche la page `PERF` de miss-tables (CC 108 du canal 16) :
  encodeurs 1 à 4, macros 1 à 4 de la partie 1 ; 5 à 8, celles de la
  partie 2. À l'entrée en mode SCENE comme en y étant déjà (retour aux
  macros). Un bouton d'écran ou une flèche de page la quitte ; aucun
  bouton d'écran n'est allumé plein tant qu'elle est affichée. Demande
  miss-tables v0.75.0.

## [0.85.0] - 2026-12-28

### Modifié

- [36.A] Les pads sont en `KEYS` au lancement, à la demande de
  l'utilisateur. Nouveau réglage `play.mode` (`KEYS` ou `MPC`) dans
  `config/default.yaml`.

## [0.84.0] - 2026-12-28

### Modifié

- [36.A] PAD MODE et SHIFT + PAD MODE inversés à la demande de
  l'utilisateur : PAD MODE = `KEYS`, SHIFT + PAD MODE = `MPC`. `MPC`
  reste le mode du lancement.

## [0.83.0] - 2026-12-28

### Ajouté

- [34.D] Écrans de `miss-tables` : décodage des bandes partielles
  (`7D 03 <écran> <tranche> <col> <count>`, `miss-tables` v0.73.0).
  L'app n'envoie plus que les colonnes changées d'une tranche, à débit
  plafonné : avant, une page qui bougeait saturait le port, les écrans
  cessaient d'arriver 12 à 38 s et la MK2 revenait à l'écran de
  `mr-brain`. Il faut `miss-tables` v0.73.0 ou plus avec cette version,
  et l'inverse.

## [0.82.1] - 2026-12-28

### Corrigé

- Plantage (`KeyError` dans `_fire`) quand deux pads frappés ensemble en
  `ARPG`, en `ASEQ` ou sous NOTE REPEAT voyaient leur fenêtre de vélocité
  s'écouler au même tick : la première frappe faisait déjà partir la
  seconde. Vu sur la MK2 le 2026-12-28.

## [0.82.0] - 2026-12-28

### Ajouté

- `play --synth --port <nom>` : la DT2 reste branchée sur ce port (sa
  clock, le kit, les CC) et les notes des parties du synthé (canaux 13
  et 14) partent droit vers `miss-tables`, sans le détour par les tracks
  MIDI de la DT2. Pour la DT2 reliée par les prises DIN de la MK2, où ce
  retour n'arrive pas. Sans `--port`, `--synth` reste « sans DT2 » ;
  sans `--synth`, le chemin par la DT2 (USB) est inchangé.

## [0.81.0] - 2026-12-28

### Ajouté

- `play --port <nom>` : port MIDI de la DT2 à la place de
  `midi.port_hint`, sans toucher à la config. Sert à la DT2 branchée aux
  prises DIN de la MK2 (`--port "Maschine Controller MK2"`, sur le Mac :
  les prises passent par le pilote Native Instruments). Clock reçue par
  ce port vérifiée hors `mr-brain` ; le jeu avec la MK2 tenue en HID
  reste à essayer.

## [0.80.0] - 2026-12-28

### Ajouté

- [36.C] En mode synthé, les pads sont le clavier de la partie visée de
  `miss-tables` : gamme et octave du clavier de `KEYS`, canal de la
  partie (13 ou 14), quelle que soit la track sélectionnée. Une note
  jouée SCENE tenu compte pour un geste : le mode d'avant revient au
  relâché, la note tenue garde sa cible.

## [0.79.0] - 2026-12-28

### Modifié

- [36.B] SOLO ne vaut que tenu, comme SELECT et MUTE. SOLO tenu + pads
  forme le groupe, les encodeurs le règlent ; au relâché le groupe se
  vide et chaque paramètre tourné revient à sa valeur d'avant.

### Retiré

- [36.B] Perform verrouillé de la slice 9 (SOLO en bascule, sortie par
  PAD MODE).

## [0.78.0] - 2026-12-28

### Modifié

- [36.A] Un seul mode à la fois, on en sort en entrant dans un autre :
  PAD MODE = `MPC`, SHIFT + PAD MODE = `KEYS`, PATTERN = `ARPG`,
  SHIFT + PATTERN = `ASEQ`, SCENE = synthé (le calque de la 35.A devient
  un mode, étiquette `SYN1` ou `SYN2`). SCENE tenu + geste reste
  momentané.
- [36.A] Un arpège maintenu ou la séquence d'`ASEQ` continue de jouer en
  fond hors de son mode ; PATTERN clignote au temps tant qu'il joue.
- [36.A] Échange des deux voix d'`ASEQ` à SHIFT + flèche sous BROWSE.
- [36.A] En `ASEQ`, PATTERN bref passe en `ARPG` ; tenu, il garde la
  config.

### Retiré

- [36.A] Entrée en `ASEQ` par NAVIGATE (il garde « tenu + pads = changer
  les notes »), bascules `MPC` ↔ clavier par PAD MODE et `ARPG` ↔
  clavier par appui bref sur PATTERN, calque du synthé posé par-dessus
  un mode.

### Documentation

- Slice 36 : proposition 4 arbitrée (fond), découpage 36.A à 36.E et
  choix posés en codant dans `ARBITRAGES.md` (« État des 36.A, 36.B et
  36.C ») ; `SPEC.md` décrit les modes, le SOLO tenu et le mode synthé.
  Le manuel (`manual/`) n'est pas encore repris : 36.E.

## [0.77.2] - 2026-12-28

### Corrigé

- Calque du synthé [35.A] : il fallait plusieurs appuis sur SCENE pour
  l'ouvrir. La limite de 300 ms de l'appui bref est retirée : SCENE
  relâché sans geste du calque bascule toujours, quelle que soit la
  durée de l'appui. Cause probable, non mesurée : le calque s'affiche
  dès l'appui, et le dessin des deux écrans de l'app retarde la lecture
  du relâché au-delà de 300 ms.

## [0.77.1] - 2026-12-28

### Corrigé

- NAVIGATE plantait (`KeyError: 17` au calcul des LED) quand la session
  gardée portait une seconde voix sur la track 17 ou 18, retirées par la
  34.A [34.A]. À la relecture de la session, la voix A revient sur la
  track 13 et la voix B s'éteint. Le fichier `session-solaris.json` du
  dépôt était dans ce cas.

## [0.77.0] - 2026-12-28

### Retiré

- Choisir la track 13 ou 14 n'ouvre plus le synthé [34.C], à la demande
  de l'utilisateur : zones aux boutons d'écran, encodeurs vers l'app,
  BROWSE et écrans ne viennent plus que du calque du bouton SCENE
  [35.A]. Ces deux tracks se règlent comme les autres (CC de la DT2,
  menu aux boutons d'écran), banque déclarée `synth` ou non, `play
  --synth` compris. La clé `synth` des banques reste lue : les CC que
  la DT2 émet sur ces tracks MIDI ne sont pas appris. L'arrêt « page du
  synthé » du tour de BROWSE en `ASEQ` disparaît avec. 510 tests verts.

## [0.76.0] - 2026-12-28

### Ajouté

- Verrou de la transition `miss-track` [35.C] : transition armée, un
  appui sur l'encodeur maître la verrouille. SHIFT relâché ne sort
  plus ; l'encodeur maître reste le fondu, les encodeurs les effets,
  les boutons d'écran posent les scènes sans SHIFT. Un SHIFT bref
  (moins de 300 ms, sans autre geste) envoie le retour en A et sort.
  512 tests verts, jamais essayé.

## [0.75.0] - 2026-12-28

### Ajouté

- Transition `miss-track` depuis `play` [35.B]. `play` crée le port
  virtuel `mr-brain trackz` (sortie pour les gestes, entrée pour les
  écrans), sauf en `--dry-run`. SHIFT tenu + bouton d'écran n : la
  scène du type n est posée dans l'app (CC 56 à 63, appui et relâché
  relayés) et la transition est armée. Tant que SHIFT reste tenu :
  encodeur maître = fondu (CC 24), encodeurs 1 à 8 = effets (CC 16 à
  23), écrans de l'app `miss-track` sur la MK2, LED du bouton de la
  scène pleine. SHIFT relâché : retour en A (CC 31) et sortie. Sans
  bouton d'écran, SHIFT garde ses rôles ; REC + bouton d'écran garde
  la longueur de la boucle. Table dans `transit.py`, que `trackz.py`
  reprend. Côté app : `miss-track` v0.46.0.

## [0.74.0] - 2026-12-28

### Ajouté

- Choix du patch du synthé depuis la MK2 [34.E] ; côté app, la 21.E de
  `miss-tables` (v0.72.0). BROWSE tenu, sur une track au synthé ou sous
  le calque : CC 105 à 127 (liste ouverte), à 0 au relâché. BROWSE tenu
  + encodeur maître : CC 106 relatif, un patch par cran. BROWSE tenu +
  flèche sous l'encodeur maître : CC 107 relatif, famille précédente ou
  suivante. Canal 16 du port `miss-tables`. Hors du synthé, BROWSE
  écrit `BROWSE: no synth`. LED de BROWSE faible sur le synthé, pleine
  tenu ; flèches allumées tant que BROWSE est tenu. 505 tests verts,
  jamais essayé.

## [0.73.0] - 2026-12-28

### Ajouté

- Calque du synthé au bouton SCENE [35.A]. Un appui bref (moins de
  300 ms, sans autre geste) verrouille ou éteint le calque : boutons
  d'écran (zones), encodeurs, SHIFT + encodeur, BROWSE et écrans vont à
  l'app `miss-tables`, quelles que soient la track sélectionnée et la
  clé `synth` de la banque ; pads, track, mode et mutes ne bougent pas.
  SCENE tenu + un geste du calque : le calque vaut le temps de l'appui,
  puis revient à son état d'avant. SHIFT + SCENE, calque verrouillé :
  l'autre partie. LED de SCENE pleine calque allumé. En `ASEQ`, le
  calque prend les encodeurs et BROWSE aux pages `SEQ`, `VOX` et `TIME`
  sans les quitter ; un pad de pas tenu garde ses encodeurs. La
  sélection de projet, SOLO verrouillé et PATTERN tenu en `ARPG` gardent
  la main. 502 tests verts, jamais essayé avec l'app.

## [0.72.1] - 2026-12-28

### Modifié

- Seuil de l'aftertouch (`aftertouch.threshold`) baissé de 2350 à 1800
  sur 4095, sur retour d'essai avec `miss-tables` : il fallait trop
  appuyer. 1800 est le milieu de la plage d'un pad tenu sans forcer
  (1340 à 2263, mesure du 2026-11-11) ; la course utile passe de 650 à
  3000 - 1800 = 1 200 unités. Un pad tenu fermement module donc déjà.
  `arp.pressure.from` reste à 2350.

## [0.72.0] - 2026-12-28

### Ajouté

- [34.D] Écrans du synthé sur la MK2. Track au synthé choisie, les deux
  écrans de la MK2 montrent ceux de l'app `miss-tables`, en entier : la
  page, ses valeurs, le bandeau des parties. `mr-brain` les lit en SysEx
  sur le port de sortie `miss-tables` de l'app (`synth_screens.py`,
  `midi_io.SysexIn` ; format de `miss-tables/SPEC.md`, « Écrans rendus
  à `mr-brain` »). Sans ce port, ou si l'app se tait plus de 3 s, la
  MK2 revient aux 8 noms de zone.

## [0.71.0] - 2026-12-28

### Ajouté

- [34.C] Zones du synthé aux boutons d'écran. Track 13 ou 14 choisie
  dans une banque qui la déclare au synthé, les 8 boutons d'écran
  choisissent une zone de `miss-tables` (`OP`, `MATRIX`, `SRC`,
  `FILTER`, `AMP`, `ENV`, `LFO`, `FX`), les 8 encodeurs règlent la page
  que l'app affiche (réglage continu : course et accélération des CC de
  la DT2 ; réglage à choix : sans accélération ; SHIFT tenu : réglage
  fin, sans accélération), BROWSE change de page
  dans la zone. Les commandes partent en CC sur le canal 16 du port
  `miss-tables`, jamais vers la DT2 (`remote.py`, table de
  `miss-tables/SPEC.md`). La fenêtre de l'app sert d'écran ; la MK2
  écrit les 8 zones à la place des faders.
- [34.C] Projet : `synth: [13, 14]` dans la fiche d'une banque dit
  quelles tracks y jouent `miss-tables`. Sans cette clé, les tracks 13
  et 14 restent des tracks audio et rien ne change. `play --synth` les
  met toujours au synthé.

### Modifié

- [34.C] Un CC reçu de la DT2 sur le canal d'une track au synthé (les
  verrous de sa track MIDI) ne déplace plus la sélection de la MK2 et
  n'est plus appris comme valeur d'encodeur.

## [0.70.0] - 2026-12-28

### Retiré

- [34.A] Tracks 17 et 18 de la slice 33 : boutons `SYN 1` et `SYN 2`
  (`ALL` et `AUTO WRITE` redeviennent libres), coupure d'une partie par
  MUTE + `SYN n`, `S1` / `S2` à l'écran, dans le menu TRACK et dans
  `TRK` de la page `VOX`, routage des canaux 16 et 17 du moteur. Le
  synthé se joue par les tracks MIDI 13 et 14 de la DT2 (v0.69.0).
- Couleurs 17 et 18 de `track_colors` dans `config/default.yaml`.

### Modifié

- `play --random` pose la voix A sur la track 13 et B sur la 14.
- Une session enregistrée sur la track 17 ou 18 se relit sur la
  track 1 ; ses parties coupées sont ignorées.
- Manuel : note « Le synthé » réécrite ; capture `21-synthe.png` plus
  fabriquée par `docs/screens.py`.

## [0.69.0] - 2026-12-28

### Ajouté

- [34.A] Relais de la DT2 vers le port `miss-tables` : ce que les tracks
  MIDI 13 et 14 émettent sur les canaux des parties (`synth.channels`,
  13 et 14) est recopié tel quel, notes, CC, pitch bend et pression,
  ainsi que tout Program Change, en plus de la clock. La DT2 séquence
  donc les deux parties du synthé, et une note jouée sur la MK2 vers la
  track 13 ou 14 fait sonner le synthé par le renvoi de la DT2.
- [34.A] Pitch bend et pression joués sur une track 13 ou 14 partent
  aussi au port du synthé : la DT2 ne les renvoie pas (sonde A,
  `ARBITRAGES.md`, « Constats track MIDI de la DT2 »).

## [0.68.0] - 2026-12-28

### Modifié

- [34.B] La division quitte les 8 boutons d'écran. Elle devient la
  cinquième entrée du menu, `DIV` (bouton d'écran 5, puis encodeur
  maître), bornée de 1/4 à 1/64. Raccourci de jeu : NOTE REPEAT ou
  PATTERN tenu, l'encodeur maître règle la division quel que soit le
  focus. Les LED des boutons d'écran montrent toujours le focus du
  menu ; les boutons 6 à 8 sont libres. Le changement reste un geste de
  la boucle (`DIV 1/8`). Cadrage : `ARBITRAGES.md`, « Slice 34 ».

## [0.67.0] - 2026-12-25

### Ajouté

- **[30.I] Page `TIME` d'`ASEQ` : groove et accidents de rythme**
  (SEQUENCEUR.md § Faire bouger le rythme).
  - Module pur `timing.py` : réglages `Time`, groove par quart de temps
    (`feel` : `TRIB`, `GALO`, `PUSH`, `DRAG`, `HUMN`, dosés par `AMT`),
    accident de fin de groupe de mesures (`accident` : `SRC` `RAND`,
    `SINE`, `RAMP` ; `DEST` `LEN`, `ROT`, `DIV`, `PLS`, `ANY`). Calcul de
    la maquette, hasard rejouable par numéro de mesure.
  - Appui bref sur SWING en `ASEQ` : la page `TIME` sous les 8 encodeurs
    (`SWNG`, `GRV`, `AMT`, `SRC`, `HOLD`, `EVRY`, `DEST`, `DPTH`) ; second
    appui : retour à `SEQ`. SWING tenu + encodeur maître inchangé.
  - Pendant un accident la ligne se compte depuis son pas 1, sur sa
    longueur, sa rotation, sa division ou son nombre de coups du moment ;
    à la barre de mesure elle reprend. Les pas écrits ne bougent pas
    (`Sequence.during` rend une vue). La seconde voix suit.
  - Le groove déplace le pas entier (avance comprise, dans l'horizon de
    l'ordonnanceur) et règle la vélocité de la voix A.
  - Écran droit : l'accident en cours en vidéo inverse (`SIG 7/16`,
    `ROT +3`, `DIV 1/32`, `PLS 9`).
  - Les réglages sont un champ de la séquence : session, capture, banque
    et `PREV` les gardent, `RAND` et ERASE bref aussi.
  - 22 tests (491 en tout). Jamais essayé sur la MK2 ni à l'oreille.
- **`play --random`** : `ASEQ` à deux voix dès le lancement, sans geste.
  Une ligne de `RAND`, une seconde voix tirée au hasard
  (`voice.generate` : `RHY`, `DLY`, `MEL`, `INT`, `HITS`, `VEL`), la
  tonique de la gamme tenue dès que le transport tourne. A sur `S1` et B
  sur `S2` avec le port `miss-tables` ; sinon A sur la track choisie (la
  13 si c'est la 16) et B sur la suivante. Le tirage est écrit dans la
  console. La session reprise est remplacée sur ces points. 2 tests (493
  en tout).

### Modifié

- **Fenêtre `--sim` plus lisible** : boutons rangés comme sur la MK2
  (blocs CONTROL, MASTER, TRANSPORT, colonne des modes le long des pads),
  touches du clavier en pastilles claires sur chaque commande, noms
  courts (`PAGE <`, `OCT +`), ligne d'aide jaune selon le mode
  (`sim.hint`). Trois touches de plus : `@` et `<` pour les pages
  d'encodeurs, Échap pour SWING.
- **Raccourcis de hasard dans la fenêtre `--sim`** : Ctrl gauche (ou clic
  sur `RAND`) joue d'un coup PATTERN tenu + NOTE REPEAT ; avec Maj (ou
  clic sur `PREV`), la ligne d'avant.
- **`RAND` en page `VOX`** tire la seconde voix (`voice.generate`) au
  lieu de la ligne, tout de suite ; la ligne et `PREV` ne bougent pas.

## [0.66.0] - 2026-12-25

### Ajouté

- **[30.G] Seconde voix d'`ASEQ`** (SEQUENCEUR.md § Seconde voix), d'un bloc.
  - Module pur `voice.py` : réglages `Vox`, pas où B joue (`source`),
    mélodie (`degrees`), correction des rencontres (`correct`).
  - Page `VOX` après `SEQ` par BROWSE : `TRK` (`OFF`, 1 à 15, `S1`, `S2`
    si le port du synthé est ouvert ; SHIFT tenu : track de A), `RHY`
    (`FOLW`, `GAPS`, `HALF`, `EUCL`, `ACNT`, `CALL`), `DLY`, `MEL` (`FOLW`,
    `MIRR`, `REVR`, `PEDL`, `CHRD`, `LAST`), `INT`, `HITS`, `COR`, `VEL`.
  - Le moteur garde les 16 derniers pas joués par A (source, décalage,
    type, durée, vélocité) : `FOLW`, `ACNT`, `CALL` et `LAST` les relisent.
  - SHIFT + NAVIGATE échange les deux voix au premier temps de la mesure
    suivante ; chaque track garde son registre (`INT` reste sur la track
    de `TRK`).
  - Pads en page `VOX` : coups de B à la couleur de sa track, appui bref
    = coup coupé ou rendu, pad tenu = réglage du pas de A d'où il vient
    (coups liés en blanc), ERASE bref = coupures rendues. Page `SEQ` : un
    pas éteint où B joue prend la couleur de la track de B.
  - Écran droit : une rangée fine en haut du bandeau montre les coups de B.
  - Session et capture gardent réglages, coupures et tracks ; la banque
    de séquences garde réglages et coupures, pas les tracks.
  - Le corps d'un pas de l'arpège est sorti de `_arp_tick` dans
    `_arp_play`, sans changement de comportement pour `ARPG` et `ASEQ` à
    une voix (les 439 tests d'avant passent, deux adaptés : BROWSE passe
    par `VOX`, un emplacement de banque porte la voix).
  - 30 tests (469 en tout). Jamais essayé sur la MK2 ni à l'oreille.

## [0.65.0] - 2026-12-25

### Ajouté

- **[33.B] `SYN 1` et `SYN 2` : les tracks 17 et 18 à la MK2** (SPEC.md
  § Slice 33).
  - `ALL` (étiquette `SYN 1`) choisit la track 17, `AUTO_WRITE`
    (`SYN 2`) la 18. Les pads passent en clavier et y restent (PAD MODE
    sans effet : `S1: keyboard only`) ; `ARPG`, `ASEQ`, note repeat et
    pression jouent la partie. Une note, un arpège ou une boucle de gestes
    gardent la track où ils sont nés. SELECT + pad revient à la DT2.
  - **MUTE + `SYN n`** coupe ou rend la partie : la coupure est tenue par
    `mr-brain`, les notes ne partent plus et celles qui sonnent sont
    relâchées. LED du bouton : pleine quand sa track est choisie, faible
    quand la partie est coupée, éteinte sinon.
  - Encodeurs de page : sans effet sur la 17 et la 18, cases vides à
    l'écran. Un bouton tourné sur la DT2 ne fait pas quitter la 17 ou la
    18 ; sa valeur est apprise sur la track de la DT2.
  - Écrans et console : `S1`, `S2` à la place de `T17`, `T18`. Menu
    TRACK jusqu'à 18. `track_colors` : deux couleurs de plus (17, 18).
  - Session : track 17 ou 18 et coupures gardées (`synth_muted`).
  - Sans le port `miss-tables` : boutons éteints et sans effet, menu
    TRACK à 16, une session reprise sur la 17 ou la 18 revient à la
    track 1.
  - Fenêtre `--sim` : boutons `ALL` et `AUTO WRITE` sous-titrés `SYN 1`
    et `SYN 2`.
  - 10 tests (439 en tout).

## [0.64.0] - 2026-12-25

### Ajouté

- **[33.A] Deux destinations : DT2 et `miss-tables`** (SPEC.md § Slice 33).
  - Le canal d'un message du moteur vaut track - 1 : de 0 à 15 il part
    vers la DT2 sur ce canal ; 16 et 17 (tracks 17 et 18) partent vers le
    port `miss-tables`, sur les canaux `synth.channels` de la config
    (13 et 14 au départ, ceux des deux parties de l'app). `midi_io.Router`
    fait le tri, seul à écrire sur les deux ports depuis l'ordonnanceur.
  - `play` ouvre le port `miss-tables` en plus de la DT2 s'il existe ;
    sinon il démarre comme avant et le dit (`port 'miss-tables' absent :
    tracks 17 et 18 muettes`). `play --synth` : les 16 tracks et les
    deux parties vont au synthé. `play --dry-run` : rien.
  - **Clock relayée** : en `play`, les tops, Start, Continue et Stop de la
    DT2 sont recopiés vers le synthé. Un Stop part au synthé à la sortie.
  - Aucun geste ne choisit encore la track 17 ou 18 : `SYN 1`, `SYN 2`,
    écrans et session viennent avec la 33.B.
  - 9 tests (429 en tout).

## [0.63.0] - 2026-12-25

### Ajouté

- **[30.F] ASEQ, accumulation d'un pas** (SEQUENCEUR.md § Accumulation).
  - Pad tenu, encodeurs 4, 5 et 6 : **`ACC`** (-7 à +7 degrés ajoutés à
    chaque tour du rythme, 0 = sans effet), **`MAX`** (écart le plus
    grand, 1 à 14 degrés, 7 au départ), **`MOD`** (`WRAP` repart de 0,
    `PEND` fait demi-tour). Pas 13 à `ACC` +1, `MAX` 7 : 0 à +7, soit
    8 tours, puis il repart.
  - Le tour se compte depuis le départ du transport (`n // LEN`) : Start
    remet à 0. L'accumulation appartient au pas de rythme, s'ajoute après
    `AMP`, suit la copie d'un pas (DUPLICATE tenu) et s'efface avec ERASE
    tenu + pad.
  - Gardée dans la session et la banque de séquences ; un fichier écrit
    avant cette version se relit, sans accumulation.
  - 5 tests (420 en tout).

## [0.62.0] - 2026-12-25

### Ajouté

- **[30.D] ASEQ, capturer, sauver, revenir** (SEQUENCEUR.md).
  - **Capture** : DUPLICATE bref (moins de 300 ms, sans pad frappé) garde
    la séquence, les notes tenues, la division, les réglages de l'arpège,
    la tonalité et la gamme ; LED DUPLICATE allumée. DUPLICATE bref à
    nouveau les rend au début de la mesure suivante (LED clignotante en
    attendant, puis éteinte : capture consommée) ; tout de suite si rien
    ne joue. SHIFT + DUPLICATE oublie la capture.
  - **Banque de 16 séquences par projet** : PATTERN tenu, SHIFT + pad n
    sauve (séquence avec `RND` à 0, division et réglages de l'arpège) ;
    PATTERN tenu + pad n rappelle à la mesure suivante, pad clignotant en
    attendant. Notes tenues, track, tonalité et gamme restent celles du
    moment. LED : occupé faible, en cours et intact plein, vide éteint.
    PATTERN tenu, les pads n'éditent plus les pas.
  - Fichier `state/aseq-<projet>.json`, écrit à chaque sauvegarde, échangé
    entre le Mac et le Pi (`state_sync.py`).
  - `PREV` après un rappel rend la ligne d'avant avec ses réglages
    d'arpège.
  - 5 tests (415 en tout avec ceux de la 30.C).

## [0.61.0] - 2026-12-25

### Ajouté

- **[30.C] ASEQ, harmonie et session** (SEQUENCEUR.md).
  - **NAVIGATE tenu + pads = clavier** : le premier pad remplace les notes
    tenues, les suivants s'ajoutent ; la séquence ne bouge pas.
  - **`KEY` et `SCAL`**, PATTERN tenu, encodeurs 3 et 4 : tonalité (12
    choix, de -5 à +6 demi-tons de celle de la bank) et gamme (les 14 du
    menu GAMME, même réglage). Effet au début de la mesure suivante, la
    valeur clignote en attendant ; les notes tenues gardent leur degré.
    Valeur en vidéo inverse quand c'est celle de la bank ; écran gauche :
    `F HARM` et `BANK Bb PHRG` dès qu'on s'en écarte. PATTERN tenu +
    ERASE, ou un changement de banque : retour à la bank.
  - **`MOT`**, PATTERN et SHIFT tenus, encodeur 4 : le motif choisi est
    copié dans le rythme (allumés, types, longueur ; une liée devient de
    la durée, un `?` un `x` de `PRB` 50 %). Les `OFS` restent.
  - **Session** : la séquence (`RND` à 0) et `KEY` sont gardés dans
    `state/session-<projet>.json` ; `SCAL` l'était déjà (disposition).
  - `layouts` : champ `short`, l'abrégé en 4 lettres de chaque gamme.
  - 11 tests.

### Modifié

- **NAVIGATE en `ASEQ`** : la sortie vers `ARPG` se fait au relâché d'un
  appui bref (moins de 300 ms, sans pad frappé), plus à l'appui.

## [0.60.0] - 2026-12-25

### Ajouté

- **[30.E] ASEQ, chercher et varier** (SEQUENCEUR.md), codée avant la
  30.C et la 30.D à la demande de l'utilisateur.
  - Page `SEQ`, sans pad tenu : encodeur 2 `PLS` (coups répartis au plus
    égal, 0 à `LEN` ; 5 sur 16 : pas 1, 5, 8, 11, 14), 3 `ROT` (rotation
    des pas allumés, sans fin), 5 `RND` (0 à 100 %, par 5).
  - `RND` : à chaque passage, un pas allumé peut bouger de 1 ou 2 degrés
    (chance de `RND` %) ou se taire (chance de `RND / 4` %). Le pas 1
    n'est jamais touché, rien n'est écrit dans la séquence. Proportions
    dans `arp.seq` (`rnd_shift`, `rnd_rests`).
  - `RAND` : PATTERN tenu + NOTE REPEAT écrit une ligne tirée au hasard
    (cellule de 4 ou 8 pas répétée avec variations, pas 1 allumé, accentué,
    sur la note tenue), à la mesure suivante ; tout de suite si rien ne
    joue. `LEN`, `TRS`, `AMP` et `RND` sont gardés.
  - `PREV` : PATTERN et SHIFT tenus + NOTE REPEAT rend la ligne d'avant ;
    les 16 dernières sont gardées, en mémoire seulement.
  - 7 tests (399 en tout).

## [0.59.1] - 2026-12-25

### Corrigé

- **[30.B]** En `ASEQ`, un pad de pas tenu règle son pas depuis toutes les
  pages d'encodeurs. Après un BROWSE, pad tenu + encodeur 2 envoyait le CC
  de la page de la track (`BR`) au lieu de régler `TYP`.

## [0.59.0] - 2026-12-25

### Ajouté

- **[30.B] ASEQ, réglages par pas** (SEQUENCEUR.md).
  - Pad tenu : encodeur 2 `TYP` (`x X r R t T`), 3 `DUR` (`=`, 10 à
    100 %, `2S` à `16S`), 7 `PRB` (0 à 100 %, par 5), 8 `CND` (`1:1` à
    `4:4`, tours comptés en longueurs de `LEN`). Plusieurs pads tenus :
    le même nombre de crans sur chacun.
  - Durée en pas : la note tient jusqu'à son terme ou jusqu'au prochain
    pas allumé, même muet à ce passage ; un pas rallumé au milieu la
    coupe. Ratchet : en %, la durée vaut pour chaque coup ; en pas, seul
    le dernier coup est tenu. Sortie du mode ou Stop : la note s'arrête.
  - ERASE tenu + pad : le pas revient à `x`, allumé, sans réglage.
    ERASE bref : la séquence à plat (`LEN` 16 compris). En `ASEQ`, ERASE
    ne vide plus la boucle de gestes.
  - DUPLICATE tenu + pads : le premier est la source, les suivants
    reçoivent la copie (sans `OFS` si `OLEN` n'est pas `=`).
  - LED : pas accentué (`X`, `R`, `T`) en blanc à mi-force.
  - Écran droit : la séquence dans le bandeau, 16 px par pas (hauteur =
    décalage, largeur = durée, part coupée en pointillé, limite de `LEN`,
    règle d'`OLEN`), sans tête de lecture. Le compte à rebours de la
    phrase et l'annonce d'une banque gardent le bandeau.
  - 14 tests (392 en tout).

### Modifié

- **[30.B]** En `ASEQ`, un pas `x` part à `arp.unaccented` % de la
  vélocité du pad, comme dans un motif (pleine vélocité en 30.A) ; `X`
  la rend.

## [0.58.0] - 2026-12-24

### Ajouté

- **[30.A] Mode ASEQ**, première tranche (SEQUENCEUR.md). NAVIGATE (`N`
  dans la fenêtre) : les notes tenues de l'`ARPG` sont jouées par une
  séquence de 16 pas posée aux pads.
  - Pads = pas (pas 1 en haut à gauche). Appui bref : allumé ou éteint.
    Pad tenu + encodeur 1 : `OFS`, décalage en degrés de la gamme
    (-14 à +14). Un pas éteint est un silence, la source n'avance pas.
  - Page `SEQ` sous les encodeurs : 1 `LEN`, 4 `OLEN` (`=` ou 1 à 16),
    6 `GATE`, 7 `TRS` (-7 à +7), 8 `AMP` (0 à 200 %). BROWSE passe aux
    pages de la track, puis revient à `SEQ`.
  - LED : pas allumé à la couleur de la track, éteint en faible,
    au-delà de `LEN` éteint, pas lu en blanc ; NAVIGATE allumé.
  - NAVIGATE revient en `ARPG`, notes et séquence gardées ; PAD MODE sort
    vers `MPC`. PATTERN tenu reste la config de l'arpège.
  - `BAR` de l'arpège jusqu'à 8 mesures par accord (4 avant), en `ARPG`
    aussi.
  - `aseq.py` (séquence pure). 20 tests (378 en tout).
- Fenêtre `--sim` : flèches bas et haut = octave du clavier (flèches de
  transport de la MK2).

## [0.57.0] - 2026-12-24

### Ajouté

- **[32] MK2 simulée, clock interne et sortie vers miss-tables.** Pour
  essayer `mr-brain` sans MK2 ni DT2, et jouer le synthé `miss-tables`.
  - `play --sim` : une fenêtre (les deux écrans agrandis 2 fois, 16 pads,
    boutons, GROUP, LED) et le clavier du Mac à la place de la MK2. Pads
    sur le bloc de gauche (`& é " '` / `A Z E R` / `Q S D F` / `W X C V`),
    encodeurs à droite (`T Y U I O P ^ $` vers la droite, la rangée du
    dessous vers la gauche), boutons d'écran sur les chiffres au-dessus,
    Maj = SHIFT, Alt = frappe forte, clic droit = tenu. Demande l'extra
    `sim` (`pygame-ce`), que le Pi n'installe pas.
  - `play --synth [--bpm 160]` : sans DT2, clock interne à tempo fixe,
    notes, pression, clock, Start et Stop envoyés sur le port
    `miss-tables`. Espace arrête et relance le transport (fenêtre).
  - Bloc `sim` de la config : `pressure`, `synth_port`, `bpm`.
- `surface.py` : la boucle de `play` parle à une interface `Surface`
  (MK2 réelle `Mk2Surface`, fenêtre `sim.SimSurface`). `internal_clock.py`.
  23 tests (358 en tout).

### Modifié

- Avec la MK2 et la DT2, `play` se comporte comme avant : mêmes rapports
  HID, même boucle. Non réessayé sur le matériel.

## [0.56.1] - 2026-12-10

### Modifié

- Projet renommé **mr-brain** (ex mk-brain) : dossier `mr-brain/`, paquet
  Python `mr_brain`, commande `mr-brain`, port MIDI virtuel
  `mr-brain trackz`, clé de front matter `mrbrain:` dans la doctrine du
  set, variable `MRBRAIN_COMMIT`. Le nouveau nom est écrit partout, y
  compris dans les entrées passées de ce fichier et dans `SPEC.md`.
  Le projet voisin mr-trackz devient **miss-track**.
- Gardent leur ancien nom, parce qu'ils vivent hors du dépôt (choix du
  2026-12-10) : l'hôte du Pi `mk-brain.local`, les unités systemd
  `mk-brain.service` et `mk-brain-pull.service`, la règle udev
  `99-mk-brain.rules`, le dossier `/run/mk-brain`, la clé
  `~/.ssh/mkbrain_deploy`. Les fichiers de `deploy/` gardent donc ces noms.
- **Le Pi est à migrer avant de recevoir ce commit** (README, « Migration
  du Pi après le renommage ») : son clone ne suit que le dossier
  `mk-brain/`, qui n'existe plus.

## [0.56.0] - 2026-12-08

### Ajouté

- [28] `mr-brain trackz` : les pads partent en CC 32 à 47 (pad 1 en bas à
  gauche), une fois à la frappe et une fois au relâchement. L'app miss-track
  s'en sert pour poser une scène en A ou en B.
- [28] LED des scènes, d'après l'état que l'app renvoie en SysEx
  (`7D 02 ...`) : pad éteint pour une scène vide, couleur faible du groupe
  pour une scène verrouillée (rouge, jaune, vert, bleu par rangée), blanc
  pour la scène en A, magenta pour celle en B ; GROUP A et GROUP B à la
  teinte de leur emplacement, éteints s'il est vide.

## [0.55.0] - 2026-12-08

### Ajouté

- [28] `mr-brain trackz` affiche les écrans que l'app miss-track dessine :
  le port virtuel `mr-brain trackz` existe aussi en entrée, l'app y envoie
  chaque écran par tranches de 8 lignes en SysEx (`7D 01 <écran> <tranche>`
  puis 293 octets de 7 bits, table dans `miss-track/SPEC.md`, 4.D), et
  mr-brain pousse chaque tranche telle quelle à la MK2. Un SysEx qui n'est
  pas une tranche valide est ignoré.
- [28] `display.chunk_report` : rapport HID d'une tranche d'écran, dont
  `frame_reports` se sert désormais.

## [0.54.0] - 2026-12-08

### Ajouté

- [28] Sous-commande `mr-brain trackz` : façade MK2 du prototype Mac de
  miss-track. Elle ouvre la MK2, crée le port MIDI virtuel
  `mr-brain trackz` et traduit selon la table de `miss-track/SPEC.md`
  (encodeurs 1 à 8 en CC 16 à 23 relatifs, maître en CC 24, appui maître,
  SHIFT, GROUP A, GROUP B, REC, ERASE en CC 25 à 30), sans DT2 ni moteur.
  GROUP A, GROUP B et REC faibles au repos, pleins tenus ; `--show` affiche
  chaque message.

## [0.53.2] - 2026-11-26

### Corrigé

- [5.A] Mute inconnu en blanc faible sur le pad (`leds.mute_unknown`) : la
  demi-teinte de la couleur de la track ne se distinguait pas à l'essai.

## [0.53.1] - 2026-11-26

### Modifié

- [5.A] Les mutes vus sur un pattern sont gardés par pattern : quitté puis
  retrouvé, il réaffiche ses mutes au lieu de repartir d'inconnu. Un
  pattern jamais joué depuis le chargement du projet reste inconnu.
- [5.C] Temps de jeu en noir sur blanc, en gras, comme la phrase.

## [0.53.0] - 2026-11-26

### Ajouté

- [5.A] Mute inconnu : une track dont aucun mute n'a été vu depuis le
  changement de pattern (ou le démarrage) s'affiche en demi-teinte sur son
  pad, MUTE tenu, et en case tramée dans la bande des mutes. Elle reste
  traitée comme ouverte : le premier MUTE + pad la mute.
- [5.C] Temps de jeu en minutes sur l'écran droit, à gauche du tempo
  (`42'`) : part du premier Start après le chargement du projet, continue
  pendant les arrêts, repart au changement de projet.

## [0.52.0] - 2026-11-26

### Modifié

- [5.A] MUTE + pad joue le mute de pattern de la DT2 (CC 110) et non plus
  le mute global (CC 94), comme la doctrine du 2026-11-24 ; réception du
  CC 110 vérifiée sur la machine. Les LEDs de mute suivent les mutes de
  pattern joués sur la DT2. `encoders.mute_cc: 94` rend l'ancien réglage.
- [5.A] Au changement de pattern, les mutes connus sont oubliés (LEDs
  rouvertes) : la DT2 n'envoie pas ceux du pattern chargé.
- [25] Journal : `scope` d'un mute lu sur son CC (94 `global`, 110
  `pattern`) ; un mute global joué sur la DT2 est noté sans toucher aux
  LEDs.

## [0.51.1] - 2026-11-26

### Corrigé

- [25] Journal : un mute de pattern joué sur la DT2 (CC 110, 1 = muté,
  constaté à l'essai) est noté `mute` avec `scope: pattern` et non plus
  `cc` ; il ne déplace plus la track sélectionnée sur la MK2. Les mutes
  globaux (CC 94) portent `scope: global`.
- [25] Journal : un `geste` dû à la DT2 (track ou banque suivie) est noté
  tout de suite avec `src: dt2`, et non au geste suivant de la MK2 avec
  `src: mk2`.

## [0.51.0] - 2026-11-26

### Ajouté

- [25] Journal de session, partie 25.A. REC à l'écran de sélection arme
  l'enregistrement de la session du projet choisi (LED REC, ligne
  `REC SESSION ON` avec l'espace libre) ; le choix est retenu par projet
  dans `state/rec-sessions.json`. Au chargement d'un projet armé,
  `journal.py` ouvre `state/sessions/<date>-<heure>-<set>/journal.jsonl` :
  une ligne JSON par événement (`session`, `transport`, `bar`, `pattern`,
  `mute`, `cc`, `note`, `geste`), avec l'instant, la mesure et le tick.
  Origine notée : `mk2`, `dt2`, `loop`, `arp` ou `repeat`. Écriture par un
  fil dédié derrière une file, vidée sur la carte toutes les 2 s ; un
  disque en panne n'arrête pas le jeu. En jeu, un point dans le bandeau de
  l'écran droit rappelle que la session s'enregistre. Le journal se ferme
  au changement de projet et à l'arrêt.
- `Continue` de la DT2 transmis au moteur (`on_continue`), pour le journal.

## [0.50.1] - 2026-11-26

### Modifié

- Projet solaris régénéré sur le plan du 2026-11-26 : cinq banques nommées,
  jouées de B à F, la banque A vide (`B-FLATIRON` 160 fa mineur harmonique,
  `C-DAVYL` 142 la# éolien, `D-AVIRUS` 154 la# phrygien, `E-NEPTUNE` 160
  fa mineur harmonique, `F-OMINOUS` 170 fa phrygien) ; plus de banque G.
  Tests recalés sur ces banques, la banque chromatique des tests est
  ajoutée par `with_joker`.

### Corrigé

- `convert` lit l'abréviation `harm` (mineur harmonique) dans les `keys`
  du lives JSON ; elle levait `ProjectError`.

## [0.50.0] - 2026-11-13

### Modifié

- Mode MPC : un pad par track, note 60 pour tous (table `mpc` de la
  config), à la place du kit par tranches de la slice 8. Rangées du bas
  pour le finger drumming (`BD RM SD HH`, puis `DL PC BR CY`), tracks 9 à
  16 dans l'ordre au-dessus. Pad 16 (`AUTO`) :
  track de l'AUTO CHANNEL, il joue la track active de la DT2 ; la
  validation ne refuse plus cette track. Couleurs par parenté, propres au
  mode MPC (rouge, orange, jaune, bleu, cyan). Les tranches 2 et plus ne se jouent
  plus aux pads du mode MPC (clavier).

## [0.49.0] - 2026-11-12

### Ajouté

- [22] SHIFT + REC : coupe la boucle de gestes sans la vider, dès l'appui
  (`OFF` à l'écran, LED REC éteinte, `LOOP off`). SHIFT + REC ou REC seul
  la relance en lecture, de son début, au premier temps de la mesure
  suivante (`LOOP on`). Un Stop de la DT2 la laisse coupée.

### Modifié

- [22] Écran droit : `LOOP` et `ARM` clignotent au temps (plein, puis
  contour seul) ; `REC` et `OFF` restent fixes.

## [0.48.0] - 2026-11-12

### Ajouté

- Synchro des réglages appris entre le Mac et le Pi (`state_sync.py`) :
  `play` lancé sur le Mac échange avec le Pi, par SSH, au lancement et à
  l'arrêt, les sessions par projet (`state/session-<projet>.json`, valeurs
  des faders apprises de la DT2 comprises) et la banque de presets
  d'arpège (`state/arp-presets.json`). Fichier entier, sans fusion. Le
  côté qui a changé depuis la dernière synchro est copié vers l'autre
  (empreintes dans `state/sync-base.json`, pas les dates : le Pi n'a pas
  d'horloge sauvegardée) ; modifié des deux côtés, le plus récent gagne
  et le compte rendu le dit. Le service du Pi est arrêté le temps de
  l'échange puis relancé. Pi absent : `play` démarre sans lui après 3 s.
  Réglages : section `pi` de la config (`host` vide : pas de synchro).

## [0.47.0] - 2026-11-12

### Ajouté

- Écran d'accueil au lancement de `play` : `MK BRAIN` en capitales
  espacées à cheval sur les deux écrans, révélé par un balayage de 0,6 s,
  avec `MASCHINE MK2`, `DIGITAKT II` et la version dessous. Il reste
  2,5 s (`play.splash_ms`, 0 : aucun) et se ferme au premier appui d'un
  pad ou d'un bouton ; le jeu tourne déjà dessous, le démarrage n'est pas
  retardé.

## [0.46.0] - 2026-11-12

### Ajouté

- [22] Boucle de gestes (`loop.py`), en mémoire seulement. REC arme la
  boucle, qui part au premier temps de la mesure suivante (LED clignotante
  puis pleine) ; nouvel appui : lecture seule (LED faible) ; encore un :
  overdub. REC tenu + bouton d'écran 1 à 4 : 1, 2, 4, 8 mesures, boucle
  vide seulement (`play.loop_bars`, 8 au départ). ERASE seul : boucle
  vidée. Stop de la DT2 : notes coupées, la boucle reste ; Start : elle
  repart de son début.
- Gestes gardés et rejoués par le moteur : frappes et relâchés de pads
  avec leur pression (note directe, entrée dans l'arpège, note repeat),
  encodeurs (CC, pitch bend, groupe SOLO compris), réglages de l'arpège,
  division, maintien, rappel de preset. Chaque geste garde sa track. Les
  réglages touchés par la boucle repartent de leur valeur d'avant à chaque
  tour.
- Annuler / rétablir geste par geste : SHIFT + pad 1 / pad 2, dans l'ordre
  de l'enregistrement, note tenue coupée tout de suite, retour à l'écran
  (`UNDO CUT T10`, `REDO pad T01`, `nothing to undo`). Sans boucle, SHIFT +
  pad joue la note comme avant.
- Écran droit : `ARM`, `REC` ou `LOOP` à la place du mode, mesure de la
  boucle (`L 5 / 8`).
- Points durs tranchés en codant : la main qui bouge un paramètre
  l'emporte sur la boucle jusqu'à la fin du tour ; en overdub, le nouveau
  geste remplace les anciens sur la portion de boucle qu'il couvre (rendue
  s'il est annulé) ; pad tenu à cheval sur le bouclage relâché dans la
  boucle ; une valeur par tick et par paramètre ; notes directes confiées à
  l'ordonnanceur en avance, à leur instant exact.

### Modifié

- ERASE seul agit au relâché ; SHIFT + ERASE tenus 2 s reste l'extinction.

## [0.45.0] - 2026-11-11

### Ajouté

- Encodeur `FBK` (page 2, encodeur 8) : feedback du délai de la DT2, CC 24
  sur `midi.fx_channel` (9, `FX CONTROL CH`), global à toutes les tracks,
  plafonné à 125. Champs `fx` et `max` des encodeurs.

### Retiré

- Encodeur `PAN` (CC 90), inutilisé, remplacé par `FBK`.

## [0.44.0] - 2026-11-11

### Ajouté

- Accélération des encodeurs de CC (`encoders.accel`) : geste lent, course
  fine (15 unités brutes par cran, 0 à 127 en 1,86 tour) ; geste rapide,
  course courte (4 par cran, 0,50 tour) ; interpolation entre les seuils
  `slow` et `fast` (unités brutes par seconde), vitesse mesurée sur
  `window_ms`. Groupe SOLO compris ; réglages de l'arpège inchangés. Seuils
  de départ à régler à l'essai.
- `mr-brain play --show-speed` : vitesse de l'encodeur tourné dans la
  console, pour régler les seuils. `mr-brain play --raw-per-step N` : essai
  d'une course fixe, sans accélération ni modification de la config.

## [0.43.0] - 2026-11-11

### Ajouté

- [21] Renversements des accords de l'arpège : encodeur 5 `INV`, PATTERN
  tenu (`OFF`, `1`, `2`, `FIX`). `1` / `2` : les notes basses de l'accord
  montent d'une octave. `FIX` : toutes les notes restent dans l'octave
  au-dessus du pad tenu, les accords d'une progression ne sautent plus de
  registre. `arp.inversion` (départ), gardé dans la session et dans les
  presets (champ `inversion`, facultatif).

### Modifié

- [21] L'encodeur 5 ne fait plus défiler les presets (`PRE` et `----`
  quittent l'écran) : ils se rappellent aux pads, PATTERN tenu. Le pad du
  preset courant retombe en faible dès qu'un réglage s'en écarte.
- Guide : encodeur `INV`, capture `13-arpege.png` refaite.

## [0.42.0] - 2026-11-11

### Ajouté

- [20] Pas probabilistes dans les motifs de l'arpège : `?`, une note
  ordinaire jouée une fois sur deux, tirée à chaque passage ; un silence
  sinon (la note attend). Demi-colonne vide à l'écran. Motif `HASA`
  ajouté à `arp.motifs`.

## [0.41.0] - 2026-11-11

### Ajouté

- [19] Motifs de longueur libre : 1 à 16 pas au lieu de 16. Le motif
  boucle depuis le départ du transport ; plus court que 16, il tourne
  contre la mesure. Motifs `CINQ` (5 pas) et `DOUZ` (12 pas) ajoutés à
  `arp.motifs`.

## [0.40.0] - 2026-11-11

### Ajouté

- [18] Ratchets dans les motifs de l'arpège : pas `r` / `R` (la note jouée
  2 fois dans le pas, `R` accentué) et `t` / `T` (3 fois). Une seule note
  de l'arpège par ratchet, gate appliqué à chaque coup, colonne fendue à
  l'écran. Motif `RATC` ajouté à `arp.motifs`.

## [0.39.0] - 2026-11-11

### Ajouté

- [17] Accord en cours à l'écran : tant qu'une progression joue, le
  bandeau gauche affiche ses degrés à la place de la banque, celui de
  l'accord en cours en vidéo inverse, puis le nom de l'accord lu sur les
  notes jouées (`1 6 3 7  Gb`, `Bbm`, `Cm7b5`, `Bb5` ; la note seule avec
  `CHD OFF`). Plusieurs pads tenus : l'accord du premier.
- Guide : paragraphe « Accord en cours », capture `14-progression.png`.

### Modifié

- Spec : slice 11 (arpégiateur) notée validée à l'essai.

## [0.38.0] - 2026-11-11

### Ajouté

- [16] Progressions d'accords de l'arpège : `arp.progressions` dans
  `config/default.yaml`, des suites de degrés 1 à 7 (`1637`, `1765`,
  `1645`, `1474`, `1516`, `1716`). Encodeur 7 `PRG` (progression, `OFF`
  en premier) et encodeur 8 `BAR` (durée d'un accord : 1/2, 1, 2 ou 4
  mesures), PATTERN tenu. Le pad tenu est le degré 1 ; les autres degrés
  le déplacent dans la gamme de la banque (2 à 4 vers le haut, 5 à 7 vers
  le bas), calés sur le transport ; l'arpège repart de sa première note à
  chaque accord. Avec `CHD OFF`, la note seule se déplace.
- [16] `arp.progression` et `arp.bars` (départ), gardés dans la session et
  dans les presets (champs `progression` et `bars`, facultatifs).

### Modifié

- [16] Écran droit, PATTERN tenu : `PRE`, `CHD`, `PRG`, `BAR` au-dessus des
  encodeurs 5 à 8 ; le motif remonte à droite de l'étiquette `ARPG`, sous
  les divisions (12 px par pas).
- Guide : encodeurs `PRG` et `BAR`, capture `13-arpege.png` refaite.

## [0.37.0] - 2026-11-11

### Ajouté

- [15] Accords de l'arpège : encodeur 6 `CHD`, PATTERN tenu (`OFF`, `TRI`,
  `7TH`, `SUS2`, `SUS4`, `PWR`). Un pad tenu devient la fondamentale d'un
  accord pris dans la gamme de la banque (la première candidate dans la
  gamme pour chaque note : tierce 3 ou 4 demi-tons, quinte 7, 6 ou 8…),
  et l'arpège en joue les notes ; plusieurs pads ajoutent leurs accords.
  Se combine avec le motif. `arp.chord` (départ), gardé dans la session
  et dans les presets (champ `chord`, `off` s'il manque).

### Modifié

- [15] Écran droit, PATTERN tenu : `CHD` au-dessus de l'encodeur 6, le
  motif resserré sur les deux dernières colonnes (8 px par pas).
- Guide : encodeur `CHD`, capture `13-arpege.png` refaite (banque de
  presets sur les pads).

## [0.36.0] - 2026-11-11

### Ajouté

- [14] Banque de 16 presets d'arpège, un par pad, PATTERN tenu : un pad
  rappelle son preset, SHIFT + pad y écrit les réglages courants (ordre,
  octaves, gate, division, motif) sous le nom `U01` à `U16`. LED : occupé
  faible, courant plein, vide éteint (`leds.preset`). Les presets sauvés
  vivent dans `state/arp-presets.json` (`presets.py`), communs à tous les
  projets, écrits à chaque sauvegarde ; ceux de `arp.presets` remplissent
  les emplacements non sauvés, dans l'ordre du fichier.

### Modifié

- [14] PATTERN tenu en `ARPG`, les pads n'ajoutent plus de note à
  l'arpège (ils rappellent ou sauvent un preset). L'encodeur `PRE` fait
  défiler les emplacements occupés de la banque.
- [14] `arp.presets` : 16 presets au plus, noms `U01` à `U16` réservés ;
  le gate d'un preset n'est plus tenu d'être un multiple de 5.

## [0.35.1] - 2026-11-11

### Modifié

- Encodeurs de son : course calée sur celle d'un potard de la DT2, environ
  17 crans par quart de tour. `encoders.raw_per_step` passe de 4 à 15
  (256 unités brutes par quart de tour / 17 = 15,06) ; 0 à 127 en 1,86
  tour au lieu d'un demi. La config de l'arpège garde sa course propre.

## [0.35.0] - 2026-11-11

### Ajouté

- [13] Presets de l'arpège : `arp.presets` dans `config/default.yaml`,
  un nom pour cinq réglages (ordre, octaves, gate, division, motif), 8 au
  départ (`ACD1`, `GAL2`, `TRIB`, `CTPS`, `RUSH`, `NAPP`, `HASD`, `TRIO`).
  Rappel par l'encodeur 5 `PRE`, PATTERN tenu : le preset s'applique dès
  qu'il est affiché. Un réglage retouché ensuite affiche `----` ;
  l'encodeur repart du dernier preset rappelé, gardé dans la session.
  Un preset mal écrit est refusé au chargement de la config.

### Modifié

- [13] Écran droit, PATTERN tenu : `PRE` au-dessus de l'encodeur 5, le
  motif resserré sur les trois colonnes suivantes (12 px par pas).
- Guide : encodeur `PRE`, capture `13-arpege.png` refaite.

## [0.34.0] - 2026-11-11

### Ajouté

- [12] Motifs de l'arpège : 16 pas par motif (`x` note, `X` note
  accentuée, `.` silence, `-` liée), bibliothèque de 8 motifs dans
  `arp.motifs` de `config/default.yaml` (`GALO`, `OFFB`, `TRES`, `A332`,
  `SYNC`, `ROLL`, `LONG`, `ACID`). Choix par l'encodeur 4 `MOT`, PATTERN
  tenu, `OFF` en premier ; le motif s'affiche en 16 cases sur l'écran
  droit. Le motif est calé sur la mesure (position sur la grille de la
  division, modulo 16) ; sur un silence la note attend ; un pas `x` part
  à `arp.unaccented` % (70) de la vélocité du pad, un pas `X` à la
  pression ; une note suivie de liées dure ces pas en plus de son gate.
- [12] `arp.motif` (motif de départ) et `arp.unaccented` dans la config ;
  motif gardé dans la session par son nom. Un motif mal écrit est refusé
  au chargement (`MotifError`).
- Guide : encodeur `MOT` et lecture du motif à l'écran, capture
  `13-arpege.png` refaite.

## [0.33.0] - 2026-11-11

### Modifié

- [11] Config de l'arpège sur **PATTERN tenu** : divisions, `ORD`, `OCT`
  et `GATE` ne s'affichent, et les encodeurs 1-3 ne les règlent, que
  pendant l'appui ; relâché, les écrans principaux et les encodeurs de la
  track reviennent. Un appui bref (moins de 300 ms, sans réglage) sort du
  mode. La page `ARP` en tête des pages de son disparaît, BROWSE ne change
  que les pages de son. Les boutons d'écran restent les divisions tant
  que le mode est actif.

## [0.32.1] - 2026-11-11

### Corrigé

- [11] Page ARP : course des encodeurs allongée, il était très difficile
  de viser une valeur. 24 unités brutes par valeur de `ORD` et `OCT`, 12
  par pas de 5 % de `GATE` (un CC : 4 par cran), réglables dans `arp:`
  (`raw_per_choice`, `raw_per_gate_step`).

## [0.32.0] - 2026-11-11

### Ajouté

- [11] Arpégiateur : mode `ARPG` sur le bouton PATTERN. Les pads tenus du
  clavier sont joués un par un, une note par division, sur l'horloge de
  la DT2 ; vélocité par la pression de chaque pad. Boutons d'écran =
  division ; page `ARP` des encodeurs en tête des pages de son (`ORD`
  up, down, updown, played, random ; `OCT` 1 à 3 ; `GATE` 10 à 100 %) ;
  NOTE REPEAT = maintien ; PATTERN sort vers le clavier, PAD MODE vers le
  MPC. Transport arrêté : pas d'arpège.
- [11] `arp:` dans `config/default.yaml` (valeurs de départ) ; ordre,
  octaves, gate et division gardés dans la session.
- Guide : section « L'arpégiateur », capture `13-arpege.png`.

### Modifié

- [9] LED PATTERN : atténuée hors `ARPG`, pleine en `ARPG` (elle était
  éteinte, le bouton n'avait pas de rôle).

## [0.31.0] - 2026-11-11

### Modifié

- [9] Bande des mutes : un fin pointillé vertical sépare les temps, entre
  les cases 4/5, 8/9 et 12/13 ; les 4 groupes de cases s'écartent de 1 px
  pour lui faire place. Les cases plus grosses sur les temps (v0.30.5,
  v0.30.6) sont retirées : elles ne se voyaient pas sur l'écran de la MK2.
- Captures du guide (`docs/img/`) régénérées.

## [0.30.6] - 2026-11-11

### Corrigé

- [7] Session perdue à l'arrêt du service : le signal d'arrêt levait une
  exception qui pouvait tomber pendant la sauvegarde (vu sur le Pi à la
  relance de 12:34). Ctrl-C et `SIGTERM` lèvent maintenant un drapeau lu
  par la boucle de jeu ; une lecture HID coupée par le signal sort de la
  boucle au lieu de planter.

### Modifié

- [9] Bande des mutes : les cases des temps (1, 5, 9, 13) sont plus
  grosses en permanence (13 × 12 px au lieu de 11 × 10), pour se repérer
  dans la rangée ; en v0.30.5 seule la case en train de jouer grossissait.
- Captures du guide (`docs/img/`) régénérées.

## [0.30.5] - 2026-11-11

### Corrigé

- [9] Bande des mutes : le temps ne se voyait pas. Le carré de 9 × 8 px
  ne laissait qu'un liseré de 1 px autour de lui, et la case ouverte
  ressemblait à une case mutée. Sur les temps (cases 1, 5, 9, 13) c'est
  maintenant la case qui grossit (11 × 10 → 13 × 12 px) ; le carré
  intérieur reste à 7 × 6 px partout.

## [0.30.4] - 2026-11-11

### Modifié

- [9] Bande des mutes : le carré de la double croche en cours est plus
  gros sur les temps (9 × 8 px en cases 1, 5, 9, 13 ; 7 × 6 ailleurs).
- [1] Vélocité : `velocity.full_scale` 2000 → 3000. Les frappes d'un jeu
  normal mesurées sur la MK2 vont de 2553 à 3203 et donnaient toutes 127.
- Captures du guide (`docs/img/`) régénérées.

## [0.30.3] - 2026-11-11

### Modifié

- [10] Aftertouch réglé sur une mesure de la MK2 (capture guidée sur le
  Pi) : `delay_ms` 80 → 120 (frappes de 54 à 80 ms), `threshold`
  900 → 2350 (pad tenu sans forcer : 1340 à 2263, pointe 2334),
  `full_scale` 3600 → 3000 (pad enfoncé : 2882 à 3171, pointe 3213).
- [9] Bande des mutes : carré de la double croche en cours agrandi
  (5 × 4 px → 7 × 6 px).

## [0.30.2] - 2026-11-11

### Corrigé

- [7] Pads en retard sur le Pi : le rendu des deux écrans prenait environ
  80 ms (35,8 + 43,5, mesuré sur le Pi 3B) et repassait toutes les 50 ms
  dans la boucle qui lit les pads. Les polices et leurs tracés de texte
  sont gardés en cache (`render._CachedFont`) : 4 ms par paire d'écrans
  (1,8 + 2,2), pixels identiques.

## [0.30.1] - 2026-11-11

### Corrigé

- [7] Retour arrière : MK2 ou DT2 absente au lancement ne compte plus
  comme un échec du code tiré. `mr-brain` sort avec le code 3
  (`boot.EXIT_NO_HARDWARE`, `Mk2NotFoundError` ou `MidiPortNotFoundError`),
  ignoré par `deploy/stopped.sh` ; le service relance et attend le
  branchement sans revenir à `state/last_good`.

## [0.30.0] - 2026-11-11

### Ajouté

- [10] Aftertouch : la pression d'un pad tenu part en aftertouch de canal
  sur sa track, en MPC et au clavier (le pad le plus appuyé), toujours
  actif ; pas à la frappe (`aftertouch.delay_ms`, `threshold`), un message
  par canal toutes les `interval_ms` au plus, 0 au relâché. Seuils à
  régler à l'essai.

## [0.29.0] - 2026-11-11

### Ajouté

- [9] Bande des mutes : un carré intérieur marque la double croche en
  cours dans la mesure (rien à l'arrêt).
- [9] Tempo de la clock sur l'écran droit, sous le mode, lissé sur une
  mesure (`ClockTracker.bpm_smooth`, régression sur 96 ticks).
- [9] Barre de la phrase : pointillé à chaque tour de pattern (4 mesures).

### Modifié

- [9] Écran gauche : colonne « écran de la DT2 » (pattern en noir sur
  blanc, `TR 12` dessous), puis la banque et sa tonalité ; alertes,
  dernier geste et frappe remplacent cette ligne, les mutes restent
  visibles.
- [9] Écran droit : phrase en noir sur blanc dans le coin gauche
  (`PHR 01`), mesure / longueur, mesures avant le cap, pattern suivant ;
  étiquette du mode en haut à droite (avant : en bas à gauche de l'écran
  gauche).

### Retiré

- [9] Code de la grille à côté de la track (`BD T01`) ; `track_names`
  reste dans la config pour le menu.

## [0.28.0] - 2026-11-11

### Ajouté

- [9] SHIFT + encodeur : réglage temporaire sur tous les paramètres,
  rendu à sa valeur d'avant au relâché de SHIFT (cumulable, aussi sur le
  groupe SOLO) ; le PB garde son retour au centre.
- [9] Étiquette de mode : `MUTE` ou `SELECT` tant que le bouton est tenu.

### Modifié

- [9] LED GROUP transport lancé : le bloc en cours clignote au temps, en
  vert puis en orange (`leds.phrase_warn`) la dernière mesure avant un
  cap ; les blocs passés restent fixes.
- [9] LED PLAY : clignote au tempo (avant : pulse sur le 1 de la mesure).
- [9] SELECT tenu : seul le pad de la track sélectionnée reste allumé.

### Retiré

- [9] Messages `MPC`, `SOLO`, `SOLO off` qui doublaient l'étiquette de
  mode ; le passage en clavier n'affiche plus que la gamme.

## [0.27.0] - 2026-11-11

### Ajouté

- [7] Extinction propre du Pi depuis la MK2 : SHIFT + ERASE tenus 2 s
  (sous le service seulement, relâcher avant annule). Session sauvée, LED
  éteintes, `POWER OFF` / `unplug in 15 s` laissé à l'écran, puis
  `systemctl poweroff`.
- [7] `deploy/mk-brain-pull.service` et `deploy/pull.sh` : `git pull` à
  l'arrivée du réseau, relance du service si `mr-brain/` a changé.

### Modifié

- [7] Le service ne dépend plus du réseau : le jeu démarre avec la copie
  locale sans attendre (boot mesuré à 65,6 s avec l'attente). `sync.sh`
  ne fait plus que le retour arrière, décidé sur le contenu de
  `mr-brain/` et plus sur le commit du dépôt.

## [0.26.2] - 2026-11-11

### Corrigé

- [7] Boutons et encodeurs muets sur le Pi : la MK2 n'y émet jamais le
  rapport 0x01 par interruption (pads et écrans seuls fonctionnaient).
  L'état est demandé par GET_REPORT après chaque lecture et rendu comme
  un rapport 0x01 quand il change ; sous Linux, hidapi passe par le
  backend hidraw (module `hidraw`), plus par libusb. Rien ne change sur
  le Mac.

## [0.26.1] - 2026-11-10

### Corrigé

- [9] Anti-rebond aussi sur MUTE + pad et SELECT + pad (un mute
  rebondissait en démute au relâché du doigt).

## [0.26.0] - 2026-11-10

### Ajouté

- [9] Mode courant toujours affiché : `MPC`, `KEYS` ou `SOLO` en vidéo
  inverse en bas à gauche de l'écran gauche, même NOTE REPEAT tenu.

### Modifié

- [9] PAD MODE sort de SOLO (sans changer la disposition).
- [9] PB revenu sur SHIFT (`PB: hold SHIFT`), aussi en SOLO.

### Retiré

- [9] Perform par SHIFT + pad tenu : SHIFT + pad joue le pad ; le
  perform passe par SOLO seul.

## [0.25.0] - 2026-11-10

### Modifié

- [9] SOLO : pad n = track n en MPC comme en clavier (la table `mpc` ne
  sert plus sous SOLO).
- [9] PB tenu par MUTE au lieu de SHIFT (`PB: hold MUTE`), aussi en
  perform ; au relâché de MUTE, retour au centre sur chaque track bendée.

## [0.24.2] - 2026-11-10

### Corrigé

- [9] SOLO : rebonds du pad au relâché (un tap basculait plusieurs fois) ;
  un appui moins de `play.tap_debounce_ms` (150 ms) après le relâché du
  même pad est ignoré.

## [0.24.1] - 2026-11-10

### Modifié

- [9] Pads sous SOLO : bleu très faible au repos, vert vif dans le groupe,
  à la place des couleurs du MPC et du clavier (`leds.perform_idle`,
  `leds.perform_on`).

## [0.24.0] - 2026-11-10

### Ajouté

- [9] Perform verrouillé par SOLO (LED pleine) : les pads ne jouent plus,
  un tap ajoute ou retire la track du pad au groupe des encodeurs ; SOLO à
  nouveau vide le groupe. Écran `PERF x2` pour plusieurs tracks.

## [0.23.2] - 2026-11-10

### Corrigé

- [9] Perform : plus de retour de valeur au relâché du pad ; la valeur
  réglée reste, seuls les encodeurs reviennent à la track sélectionnée.
  `Faders.snapshot` / `put_back` retirés.

## [0.23.1] - 2026-11-10

### Modifié

- [9] Pages d'encodeurs réordonnées : page 1 LVL BR OVER SRR / DEL REV CHO
  TUNE, page 2 LVL CUT RES ENV / MW BC PB PAN.

## [0.23.0] - 2026-11-10

### Ajouté

- [9] Perform : SHIFT + pad tenu ne joue pas ; les encodeurs règlent la
  track du pad (entrée `mpc` en MPC, pad n = track n en clavier) tant qu'il
  est tenu, puis chaque paramètre touché reprend sa valeur d'avant,
  renvoyée à la DT2. Écran : `PERF` et la track du pad, ses faders.
  `Faders.steps` / `nudge` / `snapshot` / `put_back`.

### Modifié

- [9] LED GROUP transport arrêté : la banque courante seule, les autres
  éteintes.
- [9] Écrans du clavier = ceux du MPC (pattern, track, mutes, phrase) ;
  restent le cadre, la frappe en note + degré et `oct +1`. Menu et fiche
  de banque retirés de l'écran. Maquette `12-perform` au lieu de
  `12-clavier-menu`.

### Retiré

- [9] PATTERN + pad (Program Change) : la DT2 seule change de pattern ;
  PATTERN n'est plus affecté.

## [0.22.1] - 2026-11-10

### Corrigé

- [7] Service : `PYTHONUNBUFFERED=1`, la sortie de `play` arrive tout de
  suite dans `journalctl` (elle restait en tampon).

## [0.22.0] - 2026-11-10

### Ajouté

- [7] Portage Pi, partie logicielle : `deploy/mk-brain.service` (systemd,
  relances sans fin toutes les 3 s), `deploy/sync.sh` (`git pull` limité à
  10 s une fois par démarrage, `pip install` si `pyproject.toml` change,
  retour à `state/last_good` après 2 échecs d'un nouveau commit),
  `deploy/run.sh`, `deploy/stopped.sh`, règle udev `deploy/99-mk-brain.rules`
  pour la MK2. `boot.py` : la boucle de `play` qui tourne écrit le commit
  dans `state/last_good`.
- [7] Statut de synchro (`sync`, `offline`, `back` + commit ou date) en haut
  à droite de l'écran de sélection.

### Modifié

- [7] `SIGTERM` traité comme Ctrl-C : session sauvegardée, LED et écrans
  éteints à l'arrêt du service.
- [7] Raspberry Pi OS Trixie Lite au lieu de Bookworm (Python 3.12 requis).

## [0.21.0] - 2026-11-09

### Ajouté

- [8] Mode MPC : table `mpc` de `config/default.yaml`, 16 pads
  `{pad, track, note, label, color}`, une tranche (machine SLICE, `SLICE`
  = `NOTE`) sur le canal de sa track ; kit BD/BD2 (T1), SD/SD2/CP (T3),
  RS et toms (T4), hats (T5), CR/RD (T6). Pads au chargement, label et
  cible à l'écran à la frappe. Sonde `scripts/dt2_mpc_probe.py` passée
  (SPEC questions 16-17) : les notes sur le canal d'une track non active
  s'enregistrent sur elle en LIVE REC, la note 60 joue la tranche 1 et
  le trig enregistré porte une NOTE.
- [8] PAD MODE bascule MPC ↔ clavier ; une note tenue s'éteint sur le
  canal et la note où elle est partie.
- [8] `docs/screens.py` : captures des écrans et des LED rendues par le
  vrai code, sans matériel (`docs/img/`).

### Modifié

- [8] Live et design fusionnés en un seul mode : une banque courante (PC
  reçu ou GROUP seul, sans envoi), une quantize, menu et PATTERN + pad
  partout, LED GROUP = compteur transport lancé, banques à l'arrêt.
- [8] Le clavier et les encodeurs visent la track sélectionnée ; SELECT +
  pad 16 = AUTO CHANNEL (track active de la DT2), suivie aussi depuis la
  DT2. Pendant SELECT, MUTE ou PATTERN tenus, les pads montrent la grille
  des tracks ; sous PATTERN, seul le pad du pattern en cours reste allumé.
- [8] Menu en réglage direct : une entrée a toujours le focus (GAMME au
  départ), l'encodeur maître règle sa valeur à chaque cran sans
  validation, en boucle aux extrémités ; son appui passe le focus à
  l'entrée suivante (GAMME, TRACK, QUANT, PHRASE, en boucle) ; les boutons
  d'écran 1-4 y donnent le focus.
- [8] Huit gammes exotiques au menu GAMME, après les sept dispositions
  B-H : Locrian, Hung. min, Dbl harm., Blues, Hirajoshi, In-sen, Pelog,
  Whole tone (sans groupe ni mode de banque). La session garde la
  disposition par son nom ; les sessions d'avant, par sa lettre, restent
  relues.
- [8] Sessions d'avant la 0.21.0 relues : `design_bank` reprise comme
  banque courante ; disposition du clavier gardée par son groupe (`layout`).

### Retiré

- [8] `modes.py`, bascule SHIFT + CONTROL, `play.mode`, rappel `DT2 in
  LIVE REC?`, PATTERN + GROUP, disposition Drums (groupe A).

## [0.20.0] - 2026-11-09

### Ajouté

- [6] La MK2 suit la track active de la DT2 : avec `OUTPUT CH` = TRACK CH
  sur la DT2 (vérifié à l'écoute MIDI brute), un bouton tourné sur la
  machine arrive sur le canal de sa track et la sélectionne sur la MK2
  (`midi.knobs_on_track_channel`, vrai par défaut). Mutes exclus ; track
  16 (AUTO CHANNEL) suivie en design seulement.

## [0.19.0] - 2026-11-09

### Retiré

- [6] Page 3 des niveaux des 16 tracks (0.18.0) : pas retenue. Les flèches
  cyclent sur les deux pages de paramètres.

### Modifié

- [6] Slice 6 close : projets, contexte suivi par Program Change, sélection
  de projet, session, réglages issus des essais. Noms de samples reportés
  (SPEC, question 15).

## [0.18.0] - 2026-11-09

### Ajouté

- [6] Page 3 des encodeurs : niveau (LVL) des 16 tracks, affichage seul
  (`Faders.levels_view`, `render._levels`) ; 1-8 à gauche, 9-16 à droite.

### Modifié

- [6] Ordre des pages : p1 LVL CUT RES ENV / OVER DEL REV SRR ; p2 LVL MW
  BC PB / BR CHO TUNE PAN ; TYPE retiré.
- [6] Flèches BROWSE : page précédente / suivante en boucle (avant :
  gauche = p1, droite = p2) ; LED atténuées, pleines pendant l'appui.

## [0.17.0] - 2026-11-09

### Modifié

- [6] Design : chaque changement de banque (GROUP, PC d'une autre banque,
  premier passage) cale la disposition sur le mode de la banque ; PAD MODE
  ou le menu GAMME la surchargent jusqu'au prochain changement de banque.
- [6] Design : LED GROUP de la banque choisie en blanc plein
  (`leds.bank`), les autres en couleur de leur mode × `dim` ; avant, la
  choisie en couleur pleine se distinguait mal.

## [0.16.0] - 2026-11-09

### Ajouté

- [6] Design : pattern en cours en gros en haut à droite de l'écran droit.

### Modifié

- [6] Design : un Program Change d'une autre banque choisit la banque du
  design comme GROUP (octave à 0, phrase de la banque à la barre) ; un
  autre pattern de la même banque garde le choix fait à la main. Avant,
  le PC était sans effet en design.

## [0.15.3] - 2026-11-09

### Corrigé

- [6] Sens des mutes rétabli après l'essai : la DT2 envoie 1 = muté et
  0 = ouvert ; MUTE + pad renvoie 127 pour muter, 0 pour ouvrir (comme
  avant la 0.15.2). Réception : toute valeur non nulle = muté. Les 0.15.1
  et 0.15.2 reposaient sur une lecture inversée de l'essai.

## [0.15.2] - 2026-11-09

### Corrigé

- [6] MUTE + pad inversé sur la DT2 : envoi de 0 pour muter et 1 pour
  ouvrir, le même sens que ce qu'elle envoie (constaté à l'essai).

## [0.15.1] - 2026-11-09

### Corrigé

- [6] Mutes joués sur la DT2 ignorés : elle envoie le CC 94 avec 0 = muté
  et 1 = ouvert (constaté à l'écoute MIDI brute), le Pi attendait 127 pour
  muté (`Faders.received`).

## [0.15.0] - 2026-11-09

### Ajouté

- [6] Session par projet (`session.py`, `state/session-<projet>.json`) :
  banque du design, disposition, octave, banque, dernier pattern reçu,
  track sélectionnée, page et valeurs des faders, mutes. Sauvée au plus
  toutes les 2 s si elle change et à l'arrêt, reprise au chargement du
  projet sans rien envoyer à la DT2 (faders hors prise, mutes affichés
  seulement, un PC déjà reçu l'emporte). `Engine.snapshot` / `restore`,
  `Faders.values` / `restore`.

## [0.14.1] - 2026-11-09

### Modifié

- [6] Mode au démarrage réglable (`play.mode` de `config/default.yaml`),
  **design** par défaut pendant la préparation ; `live` pour la scène.
  Remplace le `demarrage: design` par projet prévu par la SPEC.

## [0.14.0] - 2026-11-09

### Ajouté

- [6] 6.C : sélection de projet (`selection.py`) au démarrage de
  `mr-brain play` : liste de `projects/*.yaml` (nom, date du dernier
  commit, nombre de banques, fichier invalide marqué et non chargeable),
  encodeur maître pour choisir, appui pour charger, dernier projet joué
  présélectionné (`state/last_project`, ignoré par git). SHIFT + BROWSE
  l'ouvre ou la referme, refusée en live transport lancé ; un Start en live
  la referme. `Engine.set_project` change de projet en cours de séance.

### Modifié

- [6] `mr-brain play --project` charge un projet sans sélection ; il n'a
  plus de défaut (solaris passait d'office).
- [6] Noms de samples à la frappe reportés : le lives JSON n'associe pas
  les samples aux tracks hors `0-KIT` (SPEC, question 15).

## [0.13.0] - 2026-11-09

### Ajouté

- [6] 6.B : en live, la banque du dernier Program Change reçu règle le
  contexte (`Engine.context`, `live_sheet`) : sa longueur de phrase
  s'applique avec la remise à 1 (`PhraseCounter.reset_next_bar(length=)`,
  tout de suite transport arrêté), sa tonique et son mode s'affichent en
  haut à droite du bandeau droit. Le design garde sa banque et ignore le PC.
- [6] Annonce d'une nouvelle banque : clé, titre et description 2 s sur
  l'écran droit en live (le compte à rebours garde la priorité), accents
  retirés (`render.ascii_text`).
- [6] Console de `mr-brain play` : banque, tonique et mode devant chaque note.

### Modifié

- [6] La phrase du live n'est plus seulement celle de la config :
  `play.phrase` ne sert que sans banque du projet.

## [0.12.0] - 2026-11-09

### Ajouté

- [6] 6.A : `mr-brain convert <doctrine>` (`convert.py`) lit le front matter
  `mrbrain:` de la doctrine du set et le lives JSON qu'il référence, recoupe
  banques, tonalités (`Bb` = `A#`, `m` / `phrg`) et tempos, et écrit
  `projects/<set>.yaml` (rejouable, en-tête « GÉNÉRÉ »). Divergence, clé
  inconnue ou front matter absent : `ProjectError` avec `doctrine:ligne`.
- [6] Front matter `mrbrain:` en tête de `digitakt/doctrine-dt2-solaris.md`,
  banques A-G ; **G-JOKER** en chromatique sur A#, 165 BPM.
- [6] `project.note_name` (normalisation des toniques, partagée par le
  modèle et `convert`).

### Modifié

- [6] `projects/solaris.yaml` est généré, plus écrit à la main ; le test
  provisoire de recoupement (5.D) devient `tests/test_convert.py`, qui
  échoue aussi si le projet commité est périmé. GROUP G en design choisit
  désormais G-JOKER.

## [0.11.0] - 2026-11-09

### Ajouté

- [5] Octave des pads en design aux flèches de transport (◀ ▶ à côté de
  RESTART) : ±1 octave par appui, ±4 au plus (essayé), refusé si une note sortait
  de 0-127 (`octave limit`), sans effet en rythmique ni en live ; remise
  à 0 au changement de banque (GROUP) ; LED pleine du côté décalé,
  `oct +1` sur l'écran droit. `layouts.shift_octave` et `layouts.fits`.
- [5] 5.D essayée sur la MK2 : banques, menu, pages d'encodeurs et pitch
  bend validés.

## [0.10.1] - 2026-11-09

### Modifié

- [5] Pitch bend (encodeur 4, page 1) seulement avec SHIFT tenu ; au
  relâché de SHIFT, remis au centre sur le canal où il est parti.

## [0.10.0] - 2026-11-09

### Ajouté

- [5] Deux pages d'encodeurs, flèches à côté des écrans (BROWSE ◀ ▶) :
  p1 LVL, MW (CC 1), BC (CC 2), PB (pitch bend), CUT, RES, TYPE (76),
  ENV ; p2 BR (54), OVER (57), SRR (55), DEL, REV, CHO (12), PAN, TUNE
  (16), numéros de l'annexe B du manuel. Message `PitchBend` vers la DT2.

### Modifié

- [5] Textes d'écran en anglais, sans accent (la police n'en a pas) :
  degrés, gestes, alertes, bascule de mode, noms des dispositions.
- [5] PATTERN sans effet en design : PATTERN + pad y joue la note,
  PATTERN + GROUP = GROUP, LED éteinte.
- [5] Page d'encodeurs : CUT RES ENV DEC LVL PAN DLY REV remplacée par
  les deux pages (DEC retiré).

## [0.9.2] - 2026-11-09

### Modifié

- [5] 5.D Écran gauche du design revu : valeurs du menu sans libellé sur
  une ligne, BANK retirée du menu (GROUP la choisit, l'écran droit
  l'affiche), menu sur les boutons 1-4 ; `DESIGN` remplacé par une icône
  `D` au coin haut gauche ; frappe affichée en note bémolisée et degré
  depuis la tonique (`Db6 tierce mineure`) sur une barre de vélocité.
  Fiche de la banque avec tonique en bémols et titre. Noms courts des
  dispositions (Chroma, Min. harm., Penta min.).

## [0.9.1] - 2026-11-09

### Modifié

- [5] 5.D Couleurs du design : en chromatique, seule la tonique est en
  couleur (rouge), les notes de la gamme en blanc, le hors gamme éteint au
  repos et blanc à la frappe ; familles `mineur` / `majeur` fusionnées en
  `gamme` (bleu), rôle `hors_gamme` retiré de la config.

## [0.9.0] - 2026-11-09

### Ajouté

- [5] 5.D Modèle de projet (`project.py`, `Project` / `Bank`,
  `ProjectError`) au schéma de la SPEC, avancé de la slice 6 ;
  `projects/solaris.yaml` écrit à la main (provisoire jusqu'à `convert`),
  banques A-F, G-JOKER en attente de sa tonalité ; un test vérifie qu'il
  reste aligné sur les tonalités et tempos de `library/lives/solaris.json`.
- [5] 5.D Design : GROUP A-H = banque du projet (LED GROUP = banques, à la
  couleur de leur mode, la choisie pleine) ; tonique de la banque = départ
  des dispositions, gamme de la banque = hors gamme en blanc dans la
  chromatique ; phrase de la banque au compteur. Premier passage en design
  sur la banque de la DT2 si le projet l'a.
- [5] 5.D Menu design : boutons d'écran 1-5 = BANK, GAMME, TRACK, QUANT,
  PHRASE ; encodeur maître = choix, appui = valider, même bouton = fermer.
  Écrans : entrées sous leurs boutons (ouverte inversée), `DESIGN` et
  mutes dessous, fiche de la banque et phrase en petit à droite.
- `mr-brain play --project` (défaut `projects/solaris.yaml`).

### Modifié

- [5] 5.D Clé `mode` sur les dispositions B-H de `config/default.yaml`
  (hub des intervalles des modes) ; en design, GROUP ne choisit plus la
  disposition (PAD MODE ou menu GAMME).

## [0.8.1] - 2026-11-09

### Modifié

- [5] 5.C Écrans revus à l'essai : chaque valeur au-dessus de son
  encodeur (faders 1-4 à gauche, 5-8 à droite, valeurs en gros), tiers
  supérieur des deux écrans en bandeau (contexte et track à gauche,
  phrase et progression à droite, compte à rebours en bandeau inversé) ;
  divisions du repeat sous leurs boutons d'écran ; même structure en
  design, écran gauche bordé.
- [5] 5.C Proportions inversées : bandeau sur les deux tiers (mesure,
  track et compte à rebours en gros), faders sur le tiers bas, nom et
  jauge alignés ; plus de valeur numérique, jauge en pointillé tant
  qu'elle est hors prise (remplace le `~`).
- [5] 5.C Bandeau gauche : pattern en cours et prochain (annoncé par la
  DT2 ou demandé par PATTERN + pad) et track sélectionnée en gros, bande
  des 16 mutes ; tempo, quantize et swing retirés. PC reçu transport
  arrêté = pattern en cours aussitôt.
- [5] 5.C Code de la track à côté de son numéro (`SD/CP T03`), repris de
  la grille de la doctrine §1 dans `track_names` de `config/default.yaml`.

## [0.8.0] - 2026-11-09

### Ajouté

- [5] 5.C `render.py` : écran gauche live (pattern, BPM, transport,
  quantize, swing, mesure / longueur en gros, phrase, cap, barre de
  mesures par blocs de 8 inversée dans les 4 dernières, temps, alerte).
- [5] 5.C Écran droit : 8 faders de la track sélectionnée (nom, valeur,
  `~` hors prise, jauge, pan depuis le centre), colonne touchée inversée
  1 s, dernier geste de contrôle en tête 1,5 s ; superpositions par
  priorité : bascule de mode, division du repeat, compte à rebours,
  frappe d'un pad (track et vélocité, 1 s).
- [5] 5.C `play` : écrans redessinés au plus toutes les 50 ms, envoyés
  seulement s'ils changent ; config `encoders.page[].bipolar`.

## [0.7.1] - 2026-11-09

### Corrigé

- [5] 5.B En live, la track sélectionnée (SELECT + pad) n'était repérée
  que SELECT tenu : son pad reste allumé à mi-intensité (`leds.selected`,
  0.5), plein à la frappe.

## [0.7.0] - 2026-11-09

### Ajouté

- [5] 5.B `modes.py` : modes live / design ; SHIFT + CONTROL tenus 1 s
  proposent l'autre mode, appui sur l'encodeur maître = confirmer (5 s,
  tout autre bouton annule) ; refusé en live transport lancé, à la
  proposition comme à la confirmation.
- [5] 5.B Moteur : live = pads en rythmique, GROUP seul sans effet ;
  design = disposition par GROUP ou PAD MODE (B chromatique au départ),
  encodeurs sur l'AUTO CHANNEL avec rappel `DT2 en LIVE REC ?`, SELECT +
  pad 16 permis ; quantize propre à chaque mode (off en design).
- [5] 5.B LED : CONTROL pleine en design ou proposition en attente,
  atténuée en live ; PAD MODE en design ; GROUP éteints en live arrêté.
- [5] 5.B `play` : écran gauche bordé avec bandeau `DESIGN`, proposition
  de bascule sur l'écran droit (`display.text_image(..., framed=)`).

## [0.6.2] - 2026-11-09

### Ajouté

- [5] 5.A Banque inconnue au lancement : PATTERN + GROUP A-H la choisit
  sans rien envoyer (LED GROUP = banque tant que PATTERN est tenu) ; la
  banque apprise d'un PC est journalisée.

## [0.6.1] - 2026-11-09

### Corrigé

- [5] 5.A Saut de valeur après un bouton tourné sur la DT2 : elle envoie
  ses boutons sur l'AUTO CHANNEL, pas sur le canal de la track ; ces CC
  vont désormais à la track sélectionnée sur la MK2 (mute ignoré).

## [0.6.0] - 2026-11-09

### Ajouté

- [5] 5.A `faders.py` : valeurs des 8 paramètres par track (64 si jamais
  vues), apprises des CC reçus de la DT2 (`ENCODER DEST` / `MUTE DEST` =
  `INT + EXT`), « hors prise » après un changement de pattern, restes de
  rotation cumulés (4 unités brutes par cran), mutes.
- [5] 5.A Moteur : 8 encodeurs → CC sur le canal de la track
  sélectionnée ; SELECT + pad = track des encodeurs, MUTE + pad = CC 94,
  PATTERN + pad = Program Change dans la banque du dernier PC reçu
  (refusé, « banque ? », tant qu'aucun n'est arrivé) ; un pad frappé avec
  un modificateur ne joue pas de note ; track de l'AUTO CHANNEL refusée.
- [5] 5.A LED : SELECT, MUTE, PATTERN atténués, pleins tenus ; MUTE tenu =
  tracks ouvertes allumées, mutées éteintes ; SELECT tenu = track choisie.
- [5] 5.A MIDI : envoi de CC et Program Change, réception des CC ;
  config `encoders` (page, `mute_cc`, `raw_per_step`) et
  `midi.program_channel` ; `play` affiche la track et le dernier geste.

## [0.5.1] - 2026-11-09

### Corrigé

- [4] Écrans peu lisibles (6 lu comme 8) : texte en police vectorielle
  intégrée à Pillow (présente aussi sur le Pi), taille 13, toujours
  5 lignes, au lieu de la police bitmap fine ; gras (1 px) réservé aux
  libellés (`text_image(..., bold=)`) : disposition et alerte dans `play`.

## [0.5.0] - 2026-11-09

### Ajouté

- [4] `phrase.py` : compteur de phrases pur (mesure 1-32/64, numéro de
  phrase, temps, cap 16/32/64, 4 dernières mesures, compte à rebours
  `-2` / `-1`, blocs de 8 mesures), remise à zéro différée à la barre
  suivante, nom de pattern depuis le Program Change (`36` → `C05`).
- [4] Moteur : Start, Stop et Program Change reçus de la DT2
  (`midi_io.feed_engine`) ; PC transport lancé = mesure 1 à la barre
  suivante, ignoré à l'arrêt, oublié si un Stop suit ; SHIFT + PLAY =
  mesure 1, SHIFT + GROUP n = début du bloc n, à la barre suivante.
- [4] LED : transport lancé, GROUP A-H = un bloc de 8 mesures allumé de
  plus toutes les 8 mesures, le bloc clignote au temps pendant la dernière
  mesure avant un cap ; PLAY pulse sur le 1.
- [4] `play` : écran droit `mesure/longueur` et pattern en gros, `*` dans
  les 4 dernières mesures, `-2` / `-1` avant un cap ; recalages, Start et
  Stop journalisés avec la position.
- [4] Config : `play.phrase` (32 ou 64), `leds.phrase` (couleur).

## [0.4.0] - 2026-11-09

### Ajouté

- [3] `quantize.py` : quantize « nearest » 1/16 et 1/8 (moitié du pas =
  immédiat), swing 50-75 % sur les 16ᵉ impairs.
- [3] `repeat.py` : 8 divisions du note repeat (1/4 à 1/64, triolets).
- [3] Moteur : messages datés confiés à l'ordonnanceur ; GRID fait défiler
  off / 1/16 / 1/8 ; SWING + encodeur maître règle le swing ; NOTE REPEAT
  tenu + pad = repeat, vélocité = pression courante, boutons d'écran 1-8 =
  division, SHIFT + NOTE REPEAT verrouille ; note off jamais avant sa note
  on quantizée ; LED GRID, SWING, NOTE REPEAT et division.
- [3] `play` : état `Q16 SW50 R1/16` à l'écran gauche, division en très
  gros pendant NOTE REPEAT ; section `play:` de la config (réglages de
  départ).
- [3] `ClockTracker.ticks_at` : position fractionnaire d'un instant.
- [3] Diagnostic par frappe dans `play` : position, pas visé, écart en
  ms, décision (immédiat ou retardé).
- [3] Essai sur la DT2 : frappes avant le pas posées sur la grille ; la
  quantize de l'enregistrement reste à la DT2 (décidé, cf. `SPEC.md`).

## [0.3.1] - 2026-11-09

### Modifié

- [1] Courbe de vélocité : `gamma` 0,6 → 0,4 et `full_scale` 2500 → 2000,
  les frappes légères sortaient à 2-14.

## [0.3.0] - 2026-11-09

### Ajouté

- [2] `clock.py` : suivi de la clock DT2 par régression linéaire sur 24
  ticks (période, phase, BPM à 0,1), Start / Continue / Stop, position
  mesure.temps.pas, détection du sysex Elektron (Transfer ouvert), écart
  d'arrivée des ticks à la prévision.
- [2] `scheduler.py` : envoi à l'instant cible (sommeil puis attente active
  sur 0,5 ms), écart d'envoi mesuré, abandon au-delà de 20 ms de retard.
- [2] `midi_io.py` : entrée DT2 horodatée dans le callback, `feed_clock`.
- [2] `mr-brain clock [--bench-note N --every T]` : BPM, transport,
  bilan de gigue ; banc d'envoi d'une note sur la grille.
- [2] `mr-brain play` : BPM, transport et position à l'écran gauche, note
  jouée avec degré et nom (`pad 3 -> b3 (D#5, 63)`), alerte Transfer ou
  clock absente.
- [2] Banc sur la DT2 : BPM à 0,1 près, envoi à 0,17 ms rms (p99
  0,72 ms), sans flam à l'oreille (constats dans `SPEC.md`).

### Corrigé

- [2] Ordonnanceur en retard de 1,3 ms en moyenne : attentes découpées
  (2 ms), attente active de 2 ms qui cède le GIL, bascule de fil à 0,2 ms.

## [0.2.0] - 2026-11-09

### Ajouté

- [1] `config/default.yaml` et `config.py` (Pydantic, `ConfigError`) :
  AUTO CHANNEL, courbe de vélocité, couleurs des rôles, des familles et
  des 16 tracks, dispositions A-H du template DT2 Pads.
- [1] `layouts.py` : note et couleur de chaque pad (rythmique pad n =
  track n, chromatique, gammes), courbe pression → vélocité.
- [1] `engine.py` : moteur pur, vélocité = pression maximale sur une
  fenêtre de 2 ms après l'attaque, note off sur la note réellement jouée,
  LED vives à la frappe et atténuées au repos ; GROUP A-H choisit la
  disposition (provisoire, à revoir à la slice 5).
- [1] `midi_io.py` (mido + python-rtmidi, `MidiError`) et
  `mr-brain play [--dry-run]`.
- [1] Essai sur la DT2 : tracks 1-16 en disposition A, gamme sur la track
  active une fois l'AUTO CHANNEL de la DT2 passé de 10 à 16.

### Modifié

- [1] Disposition A : pad n = track n sur les 16 pads (décision « Pads en
  live »), au lieu des tracks 1-8 doublées du template 7.D.

## [0.1.0] - 2026-11-09

### Ajouté

- [0] Paquet `mr-brain` (Python 3.12, hidapi, Pillow ; ruff, mypy strict,
  pytest) et CLI `mr-brain`.
- [0] `hid_mk2.py` : décodage des rapports MK2 repris de cabl (boutons et
  encodeurs 0x01, pads 0x20), rapports LED 0x80/0x81/0x82, accès hidapi,
  exceptions typées `Mk2NotFoundError`, `Mk2OpenError`, `Mk2ReportError`.
- [0] `display.py` : image Pillow 1 bit → 8 rapports `0xE0|écran` de 256
  octets, mire de test.
- [0] `mr-brain list` et `mr-brain spike` : mire sur les deux écrans,
  balayage des LED, écho des contrôles (LED et écran droit), bilan des
  contrôles jamais vus.
- [0] Essai sur la MK2 : mire nette sur les deux écrans, LED justes,
  48 boutons, 16 pads et 9 encodeurs décodés (constats dans `SPEC.md`).

### Modifié

- [0] Bouton `MAIN` de cabl renommé `MASTER_PUSH` (appui sur l'encodeur
  maître, vérifié).
