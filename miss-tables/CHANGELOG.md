# Changelog — miss-tables

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `CMakeLists.txt` : mineure par slice, patch pour un correctif. Chaque
entrée balise sa slice de SPEC.md entre crochets.

## [Non publié]

## [0.102.1] - 2026-12-31

### Corrigé

- [33.H] Une track ralentie à la page `SETUP` se taisait (constat de
  l'utilisateur : « quand on repasse par 1 il n'y a plus de son ») : le
  rang du prochain pas restait compté à l'ancienne vitesse, loin devant
  la lecture. `Sequencer::setSpeed` le recale sur le pas qui suit la
  position, à la nouvelle vitesse.

### Ajouté

- [33.H] SHIFT + `LENGTH` (page `SETUP`) : la longueur va au multiple
  de 16 suivant ou précédent, de 16 à 128, comme `FUNC` sur le Digitone
  (`seq::field::pages`, geste de `turnTrig`). 532 tests verts.

## [0.102.0] - 2026-12-31

### Ajouté

- [36] Métronome (TEMPO verrouillé sur la MK2, slice 45 de `mr-brain`) :
  SysEx `F0 7D 22 <0 ou 1> F7` (`remote::metronomeFromSysex`,
  `Event::Kind::metronome`). `Player::click` ajoute à la sortie, après
  les parties et leurs effets, un sinus de 20 ms en fondu, 2 kHz sur
  le premier temps de la mesure, 1 kHz sur les autres, -18 dBFS en
  crête, un par temps (24 tics de la position du moteur) tant que la
  lecture tourne. Hors du rendu hors ligne. 531 tests verts. Jamais
  écouté.

## [0.101.0] - 2026-12-31

### Ajouté

- [34.C] Swing du séquenceur, de 50 à 75 %, commun aux 18 séquences
  (`Sequencer::setSwing`, SysEx `F0 7D 21 <track ignorée> <swing> F7`) :
  les pas pairs sont retardés de (swing - 50) / 50 pas, soit 0,2 pas à
  60 % (21 ms à 143 BPM : 0,2 x 105). Hors du fichier des séquences.
  L'enregistrement en direct vise le pas dont l'instant de lecture,
  swing compris, est le plus proche.
- [34.A] Courbe de pression d'un trig : 4 points par pas sur la durée
  de la note, 512 au plus (`Step::curveAt` / `curveCount`, réserve
  `Sequence::curves` de 2048 points par séquence, `seq::putCurve`,
  `curveOf`, `packCurves`). SysEx `F0 7D 1E <track> <note> <pression>
  F7` (`Sequencer::recPressure`) : le point d'un quart de pas garde la
  plus forte pression reçue, un quart sans message celle d'avant ; la
  courbe est posée au relâché. À la lecture, sur les parties : une
  valeur tous les seizièmes de pas, en ligne droite entre deux points ;
  `AT` est ignoré. Un pad de pas tenu efface la courbe. Clé `atc` du
  trig dans `<set>.seq.json`.

## [0.100.0] - 2026-12-31

### Ajouté

- [35] Décalage d'une page d'une séquence (SHIFT + flèche du transport
  en `SEQ`, slice 44 de `mr-brain`) : SysEx
  `F0 7D 20 <track> <page> <0 gauche, 1 droite> F7`,
  `Sequencer::shiftPage` ; les pas de la page qui sont dans la longueur
  tournent d'un cran, en boucle, avec tout ce qu'ils portent.

## [0.99.0] - 2026-12-31

### Ajouté

- [34.B] Enregistrement en direct dans une séquence `SEQ` (REC en mode
  `SEQ` sur la MK2, slice 43.A de `mr-brain`) : SysEx
  `F0 7D 1D <track> <note> <vélocité> F7` (note jouée) et
  `F0 7D 1F <track> <note> F7` (relâchée). `Sequencer::recOn` /
  `recOff` : le trig va au pas le plus proche de la position de
  lecture, micro-décalage à 0 ; au relâché `LEN` prend le cran le plus
  proche de la durée tenue, plafonnée à la longueur de la séquence ;
  les notes jouées sur le même pas dans le même tour forment un accord
  de 4 notes au plus (la plus longue durée) ; un trig déjà posé est
  remplacé et garde ses verrous, sa condition, sa probabilité et son
  `FILL` ; le trig écrit ne joue qu'au tour suivant ; lecture arrêtée,
  rien ne s'écrit. Pas encore : courbe de pression (34.A), swing
  (34.C). Le retard du relais n'est ni mesuré ni compensé. 525 tests
  verts (4 nouveaux), app reconstruite. Jamais essayé.
- [hors slice] `patches/minimal-glitch/` : 12 patchs pour la techno
  minimale et le glitch, sur les tables d'usine. Glitch : `clic`,
  `begaie`, `bits`, `hasard`, `trame`, `poussiere` ; techno minimale :
  `stab-mineur`, `basse-ronde`, `blip-fm`, `tonale`, `pouls`, `tic`.
  Chacun porte des effets, les macros 1 à 4 de la convention et le
  même objet `bus`. Macros mesurées par rendu (macro à 0 puis à 1) :
  45 sur 48 au-dessus de 5 dB d'écart de spectre (90e centile des
  écarts par tiers d'octave), 3 en dessous : macro 4 de `poussiere`
  (3,7 dB), macro 3 de `stab-mineur` (4,2 dB) et de `basse-ronde`
  (4,9 dB). Crêtes entre -24 et -15 dBFS sur une
  note. La bibliothèque passe de 138 à 150 patchs hors `essais/` :
  l'empreinte relevée par `miss-match` change. Jamais écoutés.

## [0.98.1] - 2026-12-31

### Corrigé

- Page `PERF`, ligne du haut : les noms des zones suivent le nouvel
  ordre des boutons d'écran de `mr-brain` (sa slice 42, constat
  d'essai du 2026-12-31) : `PERF SRC FLTR AMP FX MOD OP MTRX` au lieu
  de `OP MTRX SRC FILT AMP ENV LFO FX`.

## [0.98.0] - 2026-12-31

### Ajouté

- [33.J] Mute d'une séquence `SEQ` : SysEx `F0 7D 1C <track> <0 ou 1>
  F7`, émis par MUTE + pad de `mr-brain` (sa 40.K, v0.99.0).
  `Sequencer::setMute` / `muted` : la séquence avance en silence
  (conditions et tours comptés) et reprend à sa place ; ses trigs ne
  posent ni notes ni verrous ; une note en cours finit, un retrig
  s'arrête. Gardé en mémoire, hors du fichier. 521 tests verts
  (1 nouveau), app reconstruite. Jamais essayé.

## [0.97.1] - 2026-12-31

### Ajouté

- [33.I] Manuel : note « Le séquenceur » (`manual/05-sequenceur.md`) :
  ce que porte un pas, le temps (clock, longueur et vitesse par track),
  conditions, micro-décalage, retrig, verrous, pages `TRIG1`, `TRIG2`
  et `SETUP`, sauvegarde par pattern, format de `<set>.seq.json`,
  résumé des messages avec `mr-brain`, recettes, pièges. Les gestes de
  la MK2 et le plan d'essai sont dans le manuel de `mr-brain` (sa
  40.E).

### Corrigé

- Case d'un effet à un seul sens (tout sauf `FILT`, `GAIN`, `LFO`),
  constat de l'essai du 2026-12-31 : la valeur `fxN.value` va de -1 à
  1 dans la table, l'effet ne lit que de 0 à 1, et l'encodeur tourné
  sous 0 creusait une valeur négative, affichée 0 et inaudible, qu'il
  fallait remonter avant d'entendre l'effet. `Facade::turn` bute
  maintenant à 0, et la course entière (1024 pas) couvre 0 à 1 au lieu
  de 512 pas : même geste que les autres cases de 0 à 127. Une valeur
  négative déjà dans un patch repart de 0 au premier tour. Les effets
  à deux sens sont inchangés. 520 tests verts, app reconstruite.
- Macros de la page `PERF`, constat de l'essai du 2026-12-31 (« un peu
  trop sensibles ») : un pas valait 1 / 127 de la plage, alors que
  `mr-brain` envoie des pas d'une course de 1024, soit toute la plage
  en 127 / 1024 = 12 % du geste d'une autre case. `turnPerf` prend la
  course d'une case continue (`Facade::course`, 1024 pas ; 8 fois plus
  sous SHIFT), 8 fois moins sensible. Ctrl et Alt sans effet sur une
  macro au clavier du Mac. Code de l'app, sans test automatique.
- Plantage du mode `SEQ`, essai du 2026-12-31 (rapports macOS :
  `MIDIServer` tombé sur une liste de paquets mal formée, puis l'app
  dans `SynthHost::relayLoop`) : le fil du relais des séquences (33.G)
  et le fil des messages (écrans, états) envoyaient en même temps sur
  le même port MIDI, sans protection. Tous les envois passent par
  `SynthHost::sendOut`, sous un verrou. Sans test automatique.

## [0.97.0] - 2026-12-31

### Ajouté

- [33.C.2] Pages `TRIG1`, `TRIG2` et `SETUP` du séquenceur, dessinées
  par l'app (`host/TrigPages`), une case à la place de son encodeur
  comme sur le Digitone II : `NOTE VEL LEN PROB / - - FILL COND`,
  `RTRG VFAD LEN RATE / MICR - - -`, `LENGTH` et `SPEED` sur les
  encodeurs E et F. `LFO.T`, `FLT.T`, `PTIM` et `PORT` : places vides.
- Pad de pas tenu : les cases règlent ce pas (`Sequencer::turnTrig`).
  Sans pad tenu : les valeurs des prochains trigs de la track
  (`seq::Next` : `LEN`, `PROB`, retrig), prises à la pose d'un trig et
  rangées dans le fichier sous la clé `next` ; `FILL`, `COND` et `MICR`
  montrent un cadenas.
- Crans des cases `LEN` (`seq::lengthAt`, 46 crans de 1/8 à 128 pas).
- Accords : `F0 7D 1B <track> <pas> <note> <0 ou 1> F7`, la première
  note d'un geste remplace celles du pas, les suivantes s'ajoutent
  (`Sequencer::setNote`).
- Commande `CC 110` du canal 16 : page du séquenceur à l'écran (0
  aucune, 1 `TRIG1`, 2 `TRIG2`, 3 `SETUP`).
- Zone MOD élargie (`CC 103` valeur 8, `Facade::modZone`) : `ENV 1` à
  `ENV 3` puis `LFO`, `STEPS`, `MOD` sous un seul bouton, pour le mode
  `SEQ` de `mr-brain`.
- Relevé des figures des pages TRIG, du micro timing et du menu PAGE
  SETUP (`DIGITONE.md`).
- 520 tests verts (12 nouveaux). Jamais essayé.

## [0.96.0] - 2026-12-30

### Ajouté

- [33.C.1] Valeurs de la page `TRIG` dans le modèle, la lecture et le
  fichier, sans la page elle-même : probabilité (`prob`), condition
  (`cond` : `PRE`, `NEI`, `1ST`, `LST`, `A:B` et leurs contraires),
  `FILL` (`ON` / `OFF`, tenu par `7D 1A`), micro-décalage (`micro`, en
  24es de pas), retrig (`retrig` : cadence de 1/1 à 1/80, durée, fondu
  de vélocité). `Sequencer::passes`, `setFill`, `seq::condName`.
- Relevé des pages TRIG, du retrig, du micro timing et du menu PAGE
  SETUP du manuel du Digitone II (`DIGITONE.md`).
- 508 tests verts (4 nouveaux). Jamais essayé ; rien ne pose ces
  valeurs depuis la MK2 avant la 33.C.2 (pages `TRIG` et `SETUP`).

## [0.95.0] - 2026-12-30

### Ajouté

- [33.H] Multiplicateur de vitesse par track, les sept valeurs du menu
  PAGE SETUP du Digitone II (`1/8X` à `2X`, `seq::speedTicks`) : un pas
  vaut 48, 24, 12, 8, 6, 4 ou 3 tics, chaque track avance sur son propre
  curseur (`Sequencer::advance`), calée sur le Start. Une durée (`LEN`)
  se compte en pas de la track.
- [33.H] Longueur au pas près (`Sequencer::setLength`, 1 à 128).
  SysEx `7D 18 <track> <vitesse>` et `7D 19 <track> <longueur - 1>`.
  Fichier : clé `speed` de la track (`"3/4X"`), absente à `1X`.
- 504 tests verts (4 nouveaux). Jamais essayé ; aucun geste de la MK2
  n'émet encore ces messages (page `SETUP`, avec la 33.C).

## [0.94.0] - 2026-12-30

### Ajouté

- [33.F] Sauvegarde par pattern : l'app lit `<projet>.seq.json` au
  chemin que `mr-brain` annonce (`7D 14`), charge l'entrée du pattern
  annoncé à la barre du changement (`7D 15 <programme>`), range les
  séquences en place et écrit le fichier (`7D 16 0`) ou retire l'entrée
  (`7D 16 1`). Pattern sans entrée : les séquences en place restent.
- [33.F] Témoin : `7D 17 <état> <programme>` vers `mr-brain` (pas de
  fichier, `SAVED`, `UNSAVED`, fichier refusé), quand il change et
  chaque seconde. Une séquence retouchée marque le pattern `UNSAVED`
  (`Sequencer::edits`).
- [33.F] `seq::Store` (`host/SequenceFile`) : la banque en mémoire. Un
  pattern quitté retouché sans être enregistré est gardé en mémoire et
  écrit au prochain enregistrement. Un fichier que la lecture stricte
  refuse n'est jamais écrasé.
- 500 tests verts (6 nouveaux). Jamais essayé.

## [0.93.0] - 2026-12-30

### Ajouté

- [33.G] Les séquences des tracks 1 à 12 et 15 de la DT2 sont jouées
  (`seq::relayed`) : notes et CC verrouillés partent en messages de
  canal (canal = track) sur le port virtuel de l'app, datés à
  l'échantillon du pas et envoyés à la milliseconde par un fil à part
  (`Player::Relay`, `Player::popRelay`, `SynthHost::relayLoop`).
  `mr-brain` les relaie vers la DT2 (sa 40.D).
- [33.G] Verrou d'une track de la DT2 = un CC : SysEx `7D 12 <track>
  <cc> <valeur>` de `mr-brain` (pad de pas tenu + encodeur) ; fin du
  verrou dite à `mr-brain` par `7D 13 <track> <cc>`, qui rend la valeur
  de la track. Dans le fichier : `"locks": { "cc74": 100 }`.
- 494 tests verts (1 nouveau). Jamais essayé.

## [0.92.0] - 2026-12-30

### Ajouté

- [33.D.2] Pad de pas tenu + encodeur : la case de la page est
  verrouillée sur le pas, le patch ne change pas (`Sequencer::lockHeld`,
  `Event::Kind::seqLock`). Pad tenu, les cases montrent les valeurs du
  pas, le nom d'une case verrouillée en vidéo inverse
  (`icon::Marks::locked`) ; plafond atteint : `LOCKS FULL` au bandeau.
- [33.D.2] État 3 d'un pas dans `7D 0B` : trig qui porte un verrou.
  Étendue 3 de `7D 10` : ERASE + pad retire les verrous du pas, ou vide
  le pas s'il n'en porte pas.
- 493 tests verts (1 nouveau). Jamais essayé.

## [0.91.0] - 2026-12-30

### Ajouté

- [33.D.1] Verrous des parties dans le séquenceur `SEQ` : un pas
  verrouille jusqu'à 32 réglages distincts par séquence
  (`seq::maxLocks`, `Step::locked` / `locks`, `Sequence::lockParams`,
  `seq::setLock`, `Sequencer::lock`). À la lecture, la valeur est posée
  à l'échantillon du pas, avant la note, sans rampe ; le trig suivant
  rend la valeur de jeu s'il ne verrouille pas le même réglage ; Stop et
  Start les rendent toutes.
- [33.D.1] Un réglage tourné en jeu pendant qu'un verrou le tient attend
  le trig suivant (`Sequencer::retouch`) ; un patch chargé fait oublier
  les valeurs gardées (`Player::forgetLocks`).
- [33.D.1] `lockable(id)` (`engine/Params.h`) : tout réglage de la table
  des paramètres sauf l'effet d'une case (`fxN.type`).
- [33.D.1] Clé `locks` d'un pas dans `<projet>.seq.json`, par nom de
  réglage et en unités du patch, pour `part1` et `part2` seulement ;
  lecture stricte (nom inconnu, valeur hors plage ou entre deux crans,
  plus de 32 réglages : fichier refusé).
- [33.D.1] `Sequencer::clearLocks` : un pas perd ses verrous et garde
  son trig, un pas sans verrou est vidé. Le message `7D 10` ne le
  porte pas encore (33.D.2).
- 492 tests verts (5 nouveaux). Rien à entendre : aucun geste ne pose
  encore de verrou (33.D.2), l'app ne lit aucun fichier (33.F).

## [0.90.0] - 2026-12-30

### Ajouté

- [33.E] Copier, vider et écrire dans une séquence, depuis `mr-brain`
  (sa 40.C) : SysEx `7D 0D` (pas recopié), `7D 0E` (page recopiée, la
  séquence s'allonge si la cible est au-delà), `7D 0F` (séquence
  entière d'une track vers une autre), `7D 10` (vider un pas, une page
  ou tous les pas), `7D 11` (une note écrite sur un pas, accord de 4
  notes au plus : copie d'un `ARPG` ou d'une `ASEQ`).
  `Sequencer::copyStep`, `copyPage`, `copyTrack`, `clear`, `write` ;
  champ `extra2` de `host::Event`.
- 487 tests verts (1 nouveau). Jamais essayé. Le collage d'un pattern à
  l'autre attend la 33.F.

## [0.89.1] - 2026-12-30

### Ajouté

- [33.B] Longueur d'une séquence depuis `mr-brain` : SysEx
  `7D 0C <track> <pages 1 à 8>`, `Sequencer::setPages`, évènement
  `seqLength`. La séquence s'arrête à la fin de la page ; une page
  gagnée est la copie de la précédente, sauf si elle porte déjà un trig
  (raccourcir n'efface rien). Demandé par la 40.B de `mr-brain`
  (SHIFT + GROUP n). 486 tests verts (1 nouveau), jamais essayé.

## [0.89.0] - 2026-12-30

### Ajouté

- [33.B] Pads de pas du séquenceur `SEQ`, depuis `mr-brain` : SysEx
  `7D 07` (pad frappé : track, pas, vélocité, note), `7D 08` (pression
  du pad tenu), `7D 09` (relâché), `7D 0A` (page affichée). Un appui sur
  un pas vide pose un trig à la force de la frappe, sur la note jointe ;
  un appui de moins de 250 ms sur un pas posé le retire ; pad tenu, la
  pression la plus forte est gardée dans `AT`. Les tracks 13 et 14
  éditent les séquences des parties 1 et 2.
- [33.B] État de la page affichée rendu à `mr-brain` pour ses LED,
  SysEx `7D 0B` (longueur, pas en cours, 16 états), envoyé quand il
  change et redit chaque seconde. `Sequencer::press`, `pressure`,
  `release`, `view`, `page` ; `remote::seqFromSysex`, `seqPageSysex` ;
  `SynthHost::sendSeqPage`.
- 485 tests verts (8 nouveaux). `mr-brain` n'émet encore aucun de ces
  messages (sa 40.B) : jamais essayé, rien à entendre sans lui.

## [0.88.0] - 2026-12-30

### Ajouté

- [33.A] Séquenceur `SEQ`, première tranche : modèle et lecture, sans
  la MK2. `host/Sequence.h` : un pas porte de 1 à 4 notes, `VEL`, `LEN`
  (en pas) et `AT` ; une séquence par track (16 de la DT2, 2 parties),
  de 1 à 128 pas, 8 pages de 16. Le `Player` joue les séquences des
  deux parties dans le rendu, chaque pas à son échantillon sur la
  position de la clock (6 tics par pas). Start : le top qui suit porte
  le pas 1 ; Stop (0xFC) relâche les notes des séquences ; Continue
  (0xFB) reprend au pas de l'arrêt. Sans Start, rien ne joue.
- [33.A] Fichier `<projet>.seq.json` (`host/SequenceFile`), une entrée
  par pattern de `A01` à `H16` : lecture stricte, écriture à côté puis
  renommage.
- 477 tests verts (15 nouveaux : `[seq]`, `[seqfile]`). L'app ne lit
  encore aucun fichier et ne reçoit aucun pas : rien à entendre avant
  la 33.B ou la 33.F. Jamais essayé.

### Modifié

- Documentation : slice 33 arbitrée le 2026-12-30 dans `ARBITRAGES.md`
  (propositions 1 à 24 confirmées, accords par pas, fichier rangé dans
  `mr-brain/projects/`, pas d'édition sans MK2, slice 29 gardée, boucle
  de gestes de `mr-brain` à retirer) ; trois points encore ouverts.

## [0.87.0] - 2026-12-30

### Ajouté

- [32.B] Viser en tournant : sur une page `LFOn`, `L` tenue (fenêtre du
  Mac) ou AUTO WRITE tenu (MK2, CC 109 du canal 16) arme la visée du
  LFO affiché ; on change de page, la première touche d'encodeur
  désigne sa case comme cible de la route principale du LFO, ouverte
  dans la première route libre s'il n'en a pas ; la profondeur d'une
  route déjà ouverte est gardée. La page du LFO revient, `DEP` sous la
  main. Le bandeau de l'écran droit écrit `LFO1 DEST ?` tant que la
  visée attend sa cible. `Facade::aim`, `aimAt`, `endAim` ;
  `remote::ccAim`. 462 tests verts, jamais essayé dans l'app.
- [32.B] Manuel : « Modulation », section « Viser en tournant » ;
  « L'app Mac », table des touches.

## [0.86.0] - 2026-12-30

### Ajouté

- [32.A] Cases `DEST` et `DEP` sur la page `LFOn` : la cible et la
  profondeur de la route principale du LFO (la première dont il est la
  source), sans réglage nouveau dans le patch. `DEST` ouvre une route
  libre au premier cran, défile à plat sur les cibles de tous les
  modules, appliquée à chaque cran ; tout en bas, `---` libère la
  route ; `Ctrl` ou `Alt` saute de module en module. Encodeur touché,
  la liste des cibles s'affiche sur l'écran gauche. `+N` sous `DEST`
  quand d'autres routes partent du même LFO.
- [32.C] Manuel : « Modulation », section « Viser une cible depuis la
  page du LFO ».

### Modifié

- [32.A] Page `LFOn` case pour case celle du Digitone II : `SPD` `MULT`
  `FADE` `DEST` / `WAVE` `SPH` `MODE` `DEP` (`SHP` et `PHS` renommées).
  `LEN` passe sur une page `LFOnB`, montrée seulement pour un LFO en
  forme `step`. 460 tests verts, jamais essayé dans l'app ; 32.B (viser
  en tournant) non codée.

## [0.85.0] - 2026-12-30

### Ajouté

- [31.A] Effet `CLIP`, écrêteur à seuil réglé, calculé à 4 fois la
  cadence : la case règle le seuil, de 0 (hors circuit) à -24 dBFS.
  Page `FX.CLIP` : `THR` (la case elle-même), `KNEE`, `SHP` (`HARD`,
  `SOFT`, `TANH`), `ASYM`, `MIX`, `GAIN` (0 à +24 dB). Réglages
  `fx.clip.*`.
- [31.B] Effet `EQ`, égaliseur à trois bandes (étagère basse, cloche,
  étagère haute) et gain de sortie : la case dose la courbe. Page
  `FX.EQ`, réglages `fx.eq.*`, gains de -12 à +12 dB, à 0 par défaut.
- [31.C] Plafond de sortie en crête vraie, à la place du limiteur dans
  l'app : `bus.ceiling`, de -12 à 0 dBFS, -6 par défaut, case `CEIL`
  de la page `BUS`. Anticipation de 1 ms, sortie retardée de 54
  échantillons. `Synth::setOutputCeiling` ; le rendu hors ligne garde
  le limiteur au plein niveau.
- [31.D] Manuel : sections `CLIP`, `EQ` et plafond de sortie dans
  « Effets », `CEIL` dans « Bus », formules dans « Implémentation :
  effets ».

### Modifié

- [31] Chaîne d'effets par défaut rangée dans l'ordre du signal :
  `DIST` `LOFI` `EQ` `CLIP` `CHOR` `DLY` `REV` `GAIN` (avant : `DIST`
  `CHOR` `DLY` `REV` `FILT` `LOFI` `COMB` `GAIN`). `FILT` et `COMB`
  sortent de la chaîne et se posent en changeant le type d'une case.
  Les CC 80 à 87 suivent les cases : CC 81 règle `LOFI`, CC 84 à 86
  les envois. Rendu des 217 patchs de `patches/`
  inchangé à l'octet près. 458 tests verts. Jamais écouté ni essayé
  dans l'app ; 31.E (niveaux de la banque) reste à cadrer.

### Modifié

- Documentation : slices 30, 31 et 32 arbitrées le 2026-12-30 dans
  `ARBITRAGES.md` : chaîne par défaut confirmée [30] ; `CLIP` à part
  (page `THR` `KNEE` `SHAPE` `ASYM` `MIX` `GAIN`), plafond de sortie
  réglable sur la page `BUS` et en crête vraie, rendu hors ligne hors
  plafond, niveaux de la banque harmonisés par `level` [31] ; cible des
  LFO appliquée à chaque cran, LFO seuls, une cible [32].
- Documentation : notes du 2026-12-30 cadrées dans `ARBITRAGES.md`,
  sans code, en quatre slices : chaîne d'effets par défaut [30],
  effets `CLIP` et `EQ` et plafond de sortie à -6 dBFS [31], cible et
  profondeur sur la page `LFOn` [32], séquenceur `SEQ` dans l'app, une
  séquence par track [33]. Quatre points arbitrés, propositions à
  confirmer.
- Documentation : slice 29 cadrée le 2026-12-29 dans `ARBITRAGES.md`,
  sans code : les CC de la DT2 règlent les macros, les effets, puis
  tout paramètre par une table de CC du patch. Quatorze propositions à
  confirmer, deux sondes à faire sur la DT2. Remplace la tranche 21.B.
  `SPEC.md` (phases) y renvoie.

- Documentation : idées consignées le 2026-12-29 dans `ARBITRAGES.md`
  (gain dans chaque page d'effet, à la dernière case), sans code.

- Patch `lead/hoover` : la queue métallique après la note venait de la
  réverbe du bus, que le patch ne réglait pas (salle par défaut de 3 s,
  entrée non filtrée). Il porte un objet `"bus"` : `reverb.time` 1.5,
  `reverb.freq` 2000, `reverb.lpf` 2500. Le son direct est inchangé, la
  queue est plus courte et plus sombre. Jamais écouté.

### Ajouté

- [hors slice] 21 patchs de plus dans la bibliothèque, chacun avec ses
  quatre macros au même rôle par rang (1 ton, 2 mordant, 3 mouvement,
  4 espace ou geste de la famille). `bass/` : `neuro`, `808`,
  `sub-clic`, `corde-basse`, `peigne-basse`. `acid/` : `voyelle-acide`,
  `fm-acide`, `sync-acide`, `peigne-acide`, `double`. `perc/` :
  `kick-dnb`, `snare-dnb`, `ride`, `shaker`, `cloche-vache`, `udu`, et
  quatre percussions orientales, `riq`, `bendir`, `sagattes`,
  `darbouka-slap`. `lead/` : `flute`. Tables d'usine seulement, écrits
  sans écoute. Niveaux calés sur les patchs voisins (crête de -12,7 à
  -21 dB sur le rendu de référence). Macros mesurées par rendu comme
  en 0.73.1 (écart de spectre macro à 0 / à 1, cible 5 dB) : 84 macros,
  aucune sans effet, 41 sous la cible, les plus faibles étant
  `kick-dnb` 3 (1,0 dB), `bendir` 3 (2,2 dB) et `sagattes` 3 (2,2 dB,
  un battement que la mesure voit mal). Les routes vers `amp.attack`, `amp.decay` et `amp.release`
  n'ont aucun effet (écart mesuré 0,0 dB) : aucune macro ne s'en sert.
  Le moteur ne change pas.
- [hors slice] Second lot, 13 patchs avec leurs quatre macros.
  `lead/` : `sifflet`, `corne`, `stab-dub`, `puce`. `pad/` : `solina`,
  `givre`. `keys/` : `kalimba`, `vibra`, `orgue-rave`, `koto`. `fx/` :
  `radio`, `robot`, `inverse`. Tables d'usine seulement, écrits sans
  écoute, crêtes de -8,8 à -20 dB sur le rendu de référence. Même
  mesure des macros : 52 macros, aucune sans effet, 15 sous la cible
  de 5 dB, les plus faibles étant `sifflet` 3 (1,0 dB, un vibrato sur
  un sinus, que la mesure voit mal), `pad/solina` 4 (2,0 dB) et
  `keys/koto` 2 (2,4 dB). La bibliothèque compte 127 instruments hors
  `exp/` et `essais/`. Le moteur ne change pas.
- [hors slice] `lead/flute`, retour d'écoute (« on ne sent pas le
  souffle ») : le bruit était 19 dB sous le ton (-44,4 contre -25,5 dB)
  et le passe-bas à 1 kHz lui coupait l'aigu. Souffle remonté à 11 dB
  sous le ton, bande du bruit deux octaves au-dessus de la note, filtre
  ouvert à 4 kHz : la part d'énergie au-dessus de 3 kHz passe de -41,4
  à -19,8 dB. Bouffée à l'attaque, turbulence (LFO aléatoire à 20 Hz
  sur le niveau du bruit), souffle qui suit la vélocité. La macro 1
  assombrit au lieu d'ouvrir. Second retour (« un peu trop de noise ») :
  niveau du bruit de 0,7 à 0,4, la macro 2 le remonte.
  Troisième retour (« souffle très prononcé dans les graves ») : mesuré
  à -11,2 dB sous le son au do 3 contre -20,4 au do 6 ; niveau du bruit
  à 0,25 avec suivi de clavier (route `key` à 1), soit -15,3 dB au
  do 3 et -17,9 au do 6.
- [hors slice] `keys/balafon`, avec ses quatre macros : lame de bois
  courte dans le résonateur `MODAL`, grésillement de la calebasse par
  une saturation `ASYM`. Écrit sans écoute. 128 instruments.
- `miss-tables-render --note <midi> [--dur s] [--vel 0..1] [--tail s]` :
  rendu d'une note seule à la place de la phrase, pour les exemples de
  miss-match. `miss-tables-render --params` : la table des réglages en
  JSON (nom, plage, défaut, choix ; cases de chaque modèle de source ;
  types de case de la matrice). Le son du moteur ne change pas. [15.A]
- `miss-tables-render --notes <liste.tsv> [--os 1|2|4]` : rendu d'un lot
  de notes seules, une ligne `patch`, `sortie.wav`, note, durée,
  vélocité, queue (séparés par des tabulations) par note. Les tables
  d'usine ne sont calculées qu'une fois, puis chaque note est rendue
  dans un processus fils : le fichier est identique à l'octet à celui
  de `--note` (vérifié sur 1 200 rendus), à 59 à 115 notes par seconde
  sur un fil au lieu de 12. Le son du moteur ne change pas. [15.B]
- `midi/` : quatre interprétations de piano à deux mains (MAESTRO v3,
  CC BY-NC-SA 4.0), en version sèche et en version pédale cuite, sur le
  canal 13, à jouer sur le port virtuel avec `mido-play`.
  `tools/prepare_midi.py` les prépare depuis un fichier de MAESTRO. Le
  moteur ne change pas. [hors slice]
- Versions `-2mains.mid` des mêmes pièces : main droite sur le canal 13
  (partie 1), main gauche sur le canal 14 (partie 2), pour jouer les deux
  mains sur deux patchs. Le partage des mains est estimé par
  `tools/prepare_midi.py`. [hors slice]
- `tools/play_midi.py <fichier> [--vitesse 0.05..4] [--port nom]` : joue
  un fichier MIDI sur le port virtuel en étirant le temps (0.5 = deux
  fois plus lent), et coupe les notes tenues à l'arrêt. [hors slice]

### Modifié

- `tools/cale_fmdrum.py` lit sa mesure d'écart dans
  `match/src/miss_match/bands.py`, mise en commun avec miss-match.
  Mêmes chiffres qu'avant (vérifié à graine égale). [15.A]

- Documentation : veille de la slice 15 (encodeurs audio pré-entraînés,
  travaux de sound matching, mesures d'écart) dans `VEILLE.md`,
  section 7 ; sept points ajoutés au cadrage et arbitrés le
  2026-12-26 (ARBITRAGES.md, « Apports de la veille du 2026-12-26 ») :
  modèle entraîné de zéro au banc s'il tient sur le Mac, forme
  canonique des patchs tirés, plusieurs candidats, jeu d'exemples
  vers le million. [15]
- Documentation : résonance du filtre à fond mesurée sur les 27 types
  (ARBITRAGES.md, slice 14) ; rien à coder, point clos le 2026-12-26.
- Documentation : `SPEC.md` réduite à la description de l'outil (en
  service et cible), 4 364 lignes ramenées à 1 073. Les cadrages, les
  décisions datées, les mesures et les retours d'écoute passent dans
  `ARBITRAGES.md`, qui reprend l'ancien texte en entier, titres
  inchangés : les renvois « SPEC.md, « Slice N » » du code et de ce
  fichier s'y lisent.
- Documentation : manuel réaligné sur la spec réécrite. Passages
  d'avant les deux parties, les effets, le limiteur et la fenêtre
  d'édition corrigés (notes 01 à 04, 10, 11, 17 à 21, 31, 40, 48),
  reprise d'une voix sonnante rectifiée dans les notes 45 et 47, case
  `LFO` décrite dans la note 49,
  `opN.pitch` ajouté aux destinations suivies à l'échantillon, dossier
  `exp/` et slices 5.D et 7.E ajoutés, 28 types de filtre partout. La
  vignette de la page `SRC` est tirée du patch `grains` (elle l'était de
  `grain`, sans source). Dans `SPEC.md` : les libellés par type sont
  dits déclarés et pas encore affichés, la pression de canal est
  décrite.
- Documentation : `MANUEL.md` scindé en 19 notes thématiques dans
  `manual/` (index `manual/_index.md`). `manual/assemble.sh` fabrique le
  manuel en un seul fichier.
- Documentation : forme reprise des manuels ASM et Elektron. Un chapitre
  par module dans l'ordre du trajet du son, une fiche « Réglages » (nom,
  rôle, plage, défaut) à la fin de chaque module, une note
  « Introduction » avec les conventions d'écriture, une note « État
  d'avancement ». Les titres ne portent plus de numéro de slice, les
  renvois se font par titre. La table des paramètres de « Écrire un
  patch » est répartie dans les fiches ; l'assemblage la reconstitue en
  annexe.
- Documentation : les traitements d'opérateur s'appellent « mutants »
  dans le manuel (choix du 2026-12-24). Notes renommées
  `manual/13-mutants.md` et `manual/42-impl-mutants.md`, section
  « Correspondance avec les Mutants de l'Hydrasynth ». Les réglages
  gardent leur nom `opN.proc1.*` / `opN.proc2.*`, le code aussi.

### Ajouté

- Documentation : « Vue d'ensemble » revue : sept schémas SVG
  (`manual/img/` : trajet du son dans une voix, préréglage `STACK` en
  grille et en chaîne, trois types de case, 8 préréglages en chaînes,
  deux montages des filtres, modulation, montage Mac et visé), la
  matrice présentée comme un câblage libre gardé dans le patch,
  sections « Deux filtres » et « La modulation », table des étapes, section « Trois sons, trois
  trajets » sur les patchs `filtre`, `stack` et `corde`. Le schéma
  montre désormais la source Plaits et le résonateur. `assemble.sh`
  copie les schémas à côté du manuel assemblé.
- Documentation : notes de modules étoffées (« Voix et jeu » à
  « Modulation ») : trajet du signal, repères chiffrés, choix d'un
  type ou d'un préréglage, recettes, pièges. « Opérateurs » et
  « Ampli » réécrites. Les fiches « Réglages » sont inchangées.
- Documentation : un paragraphe d'introduction en tête de chaque note,
  qui situe le sujet et l'explique sans prérequis.
- Documentation : huit notes d'implémentation par composant dans
  `manual/` (41 à 48 : tables d'onde, traitements d'opérateur, matrice,
  source Plaits, filtres, résonateur, modulation, cadences). Chacune
  dit où est le code, ce qu'il calcule avec les formules et des repères
  chiffrés, ce que cela change pour le sound design, et les limites.
- Documentation : VEILLE.md, section 6, veille web du 2026-12-24 pour
  ces notes, et cinq constats sortis de la lecture du code, à arbitrer
  (image du cycle calculé, durée du `MODAL` selon la cadence, aigu de
  la source en x2 et x4, hauteur modulée par marches, changement de
  copie sans fondu).

## [0.84.0] - 2026-12-30

### Modifié

- [30] Chaîne d'effets par défaut : une case que le patch ne cite pas
  porte `DIST`, `CHOR`, `DLY`, `REV`, `FILT`, `LOFI`, `COMB` ou `GAIN`
  (cases 1 à 8), à 0, au lieu de `OFF`. Un effet ne se pose qu'une
  fois : la case dont l'effet est pris par une case citée prend le
  premier effet de la chaîne encore absent. Le rendu des 217 patchs de
  `patches/` est inchangé à l'octet près. Jamais essayé dans l'app.
- [30] `OFF` n'est plus un choix d'une case : `Ctrl` + encodeur le
  saute, ainsi que les effets déjà posés dans une autre case. Un ancien
  patch qui écrit `OFF` est lu comme une case non citée.
- [30] Sauver n'écrit que les cases qui jouent (valeur non nulle, avec
  leur type) ou dont l'effet s'écarte de la chaîne ; une case à 0 sur
  l'effet de la chaîne quitte le fichier.
- [30] Le menu `FXSET` parcourt les effets des 8 cases, puis `BUS`.
  Charge : + 4,3 µs par bloc en moyenne sur le banc (0,3 % d'un bloc).


### Ajouté

- [29.C] Table de CC du patch, objet `"cc"` : numéro de CC (20 à 31,
  102 à 119) vers nom de réglage, 16 entrées au plus ; paramètre du
  patch, réglage du bus (`bus.<nom>`) ou `level`. Sans objet : CC 20
  `filter1.cutoff`, CC 21 `filter1.res`, CC 22 `level`. La valeur 0 à
  127 parcourt la course de la case de page (octaves pour un réglage en
  Hz) ; un réglage à crans prend le cran le plus proche. Un CC vers le
  bus règle le bus qui joue, sans l'écrire dans un patch.
- [29.C] Rampe des CC de jeu : un réglage continu, macros et niveaux de
  cases compris, rejoint la valeur reçue en 256 échantillons (5,3 ms).
  Jamais écouté.
- [29.D] `C` tenue + touche d'encodeur : le réglage de la case entre
  dans la table de CC du patch, le bandeau écrit son numéro ; avec
  `Maj`, il en sort. Jamais essayé.

### Modifié

- [29.C] Les courbes des cases (octaves, durées) passent de
  `host/Facade.cpp` à `engine/Params.h` (`courseOf`, `atCourse`) : une
  seule règle pour les encodeurs et les CC. Les numéros de CC passent
  de `host/Player.h` à `engine/Patch.h` (`ccmap`). Aucun rendu ne
  change.


### Ajouté

- [29.A] CC de jeu lus sur le canal de la partie, comme les notes :
  les CC 70 à 77 règlent les macros 1 à 8. Valeur absolue (0 à 127 sur
  la plage), posée dans le moteur seul : le patch n'est pas marqué
  retouché, `Cmd` + `S` ne l'écrit pas, un patch chargé l'oublie. La
  page `PERF` montre la valeur jouée des macros. Jamais essayé avec la
  DT2.
- [29.B] Les CC 80 à 87 règlent le niveau des cases `FX1` à `FX8` de la
  partie : 0 à 127 pour 0 à 1 ; 64 = 0 pour une case `FILT`, `GAIN` ou
  `LFO` ; ignoré sur une case à `OFF`. Les envois passent par leur
  case : les CC 88 à 90 restent libres. Jamais essayé.


### Ajouté

- [28.C] L'app dit à `mr-brain` le patch de chaque partie, sur son port
  de sortie : `F0 7D 06 <partie> <état> <nom> F7`, état 0 partie
  éteinte, 1 en place, 2 retouché ; envoyé à chaque changement, redit
  chaque seconde.
- [28.B] Un patch se demande par son nom sur le port d'entrée, en deux
  SysEx : `F0 7D 04 <partie> <nom> F7` le prépare (lecture sur un fil à
  part), `F0 7D 05 <partie> F7` l'applique sur le fil MIDI. Le nom est
  le chemin sous `patches/`, sans `.json`. Pour les patchs par pattern
  de `mr-brain` (sa slice 39).

### Modifié

- [28.A] Le bus commun est choisi entre les deux parties à chaque patch
  chargé : un seul patch porte un objet `"bus"` qui s'écarte des
  défauts, le bus prend le sien ; les deux, celui de la partie 1 ;
  aucun, les défauts. Avant, seul un patch chargé dans la partie 1
  réglait le bus, et un patch sans bus le laissait tel quel.
- [28.A] **Changement de comportement** : charger un patch sans bus
  remet le bus aux défauts si l'autre partie n'en porte pas. Une
  retouche des pages du bus va au patch qui fait foi, pas à celui de la
  partie visée ; sauver l'autre patch n'écrit pas de bus.

## [0.80.0] - 2026-12-29

### Ajouté

- [27.A] `miss-tables-bench morph` : coût d'un calcul de cycle
  (`Wavetable::morph`) seul, par niveau et par traitement de spectre,
  puis nombre de cycles calculés par bloc et coût de l'un d'eux dans
  les situations `64 c. SPEC`, `SPEC balaye` et `2 trait.`.
  `Synth::morphCount` et `Voice::morphCount` comptent les cycles
  calculés. Le son ne change pas ; 406 tests verts. Mesure du Mac dans
  ARBITRAGES.md, « Slice 27 », avec celle du Pi 3.

### Modifié

- [27.D] En x2 et x4, le cycle calculé garde la bande du x1
  (harmoniques sous 24 kHz) au lieu de la moitié de la cadence
  suréchantillonnée (`Voice::morphLevel`). **Le son change en x2 et x4**
  pour les patchs à morphing spectral ou à traitement de spectre (34
  patchs de la bibliothèque, 102 rendus sur 716) ; le x1 est identique
  à l'octet. Écouté par l'utilisateur sur 12 patchs en x4 : différence
  « pas flagrante ». Sur le Mac, `2 trait.` en x4 passe de 236,1 à
  152,4 µs par bloc et un cycle coûte en x4 presque comme en x1 (0,67
  contre 0,55 µs). Les jeux de `miss-match` (rendus en x2) faits avant
  ne correspondent plus au moteur pour ces réglages. 400 tests verts.
- [27.C] Calcul de cycle : fondu des deux cycles en boucles
  vectorisables (phases en deux plans de flottants), `STRETCH` sans
  `std::pow` par harmonique (`proc::powers`), somme d'énergie en quatre
  voies. Sur le Mac, `STRETCH` coûte 1,62 µs au lieu de 4,62 pour
  1 023 harmoniques ; `2 trait.` en x4 passe de 287,7 à 236,1 µs par
  bloc. Cycles sans traitement identiques au bit près ; avec `STRETCH`,
  au pire 103 dB sous la crête ; 704 rendus sur 716 identiques à
  l'octet, 12 à 1 pas de 16 bits. `SMEAR` inchangé. Sur le Pi 3,
  `2 trait.` en x4 passe de 9 126,4 à 8 114,9 µs par bloc ; le fondu
  n'y gagne rien, cause à profiler. 399 tests verts. Jamais écoutée.
- [27.B] Calcul de cycle : la transformée inverse de `Wavetable::morph`
  passe à pffft (transformée réelle, vectorisée SSE / NEON), copiée
  dans `third_party/pffft/`. Sur le Mac, la transformée de 2 048 points
  va 5,7 fois plus vite ; `2 trait.` en x4 passe de 430,8 à 287,7 µs
  par bloc. Les cycles calculés bougent de 6e-7 au plus (125 dB sous
  leur crête) ; sur 716 rendus, 580 sont identiques à l'octet, 130 à 1
  ou 2 pas de 16 bits près, 6 au-delà (`exp/boucle` et `exp/bugle`,
  patchs rebouclés qui amplifient tout écart). 398 tests verts.
  Jamais écoutée.

## [0.79.0] - 2026-12-29

### Ajouté

- [26.B] Menu des réglages des effets : une page par effet posé dans
  une case, dans l'ordre des cases, puis `BUS`. Onze pages, `FX.FILT`,
  `FX.COMB`, `FX.NOISE`, `FX.DIST`, `FX.GATE`, `FX.DROP`, `FX.FLNG`,
  `FX.LFO`, `FX.DLY`, `FX.REV`, `FX.CHOR` : les 7 anciens seconds et
  les 12 constantes ouvertes en 26.A ont leur case, `fx.lfo.wave`
  aussi, qui n'en avait pas. `KILL`, `LOFI` et `GAIN` sont sautés.
  Clavier du Mac : `X` ouvre le menu et revient aux 8 cases, flèches
  haut et bas d'un effet au suivant. Façade : `openFxPages`,
  `closeFxPages`, module `FXSET` suivi par `follow`.
- [26.D] `miss-tables-render --migrate <patch.json>...` : réécrit sur
  place les patchs qui portent un ancien second dans une case, sous
  les noms de réglage de la slice 26. Rejouable. Les 40 patchs
  concernés sont migrés ; leur rendu est identique à l'octet.
- [26.D] Manuel : « Effets » repris autour d'une case = un effet
  (section « Les pages de réglages », table des 12 pages, lecture des
  pictogrammes, table des réglages avec leur page et leur case),
  « Bus : delay et réverbe » (pages `FX.DLY`, `FX.REV`, `BUS`),
  « Écrire un patch » (section « Anciens patchs »), implémentation des
  effets. Trois images de page ajoutées, quatre refaites.
- [26.C] Une route déplace un réglage de page d'effet continu
  (`fx.chor.rate`, `fx.dist.freq`, `fx.dist.mix`, `fx.noise.level`,
  `fx.comb.note`...), comme elle déplaçait déjà une case : source de
  voix lue sur la dernière note jouée, molettes et macros en direct, en
  octaves pour un réglage en Hz. Jusqu'ici ces routes étaient lues et
  sans effet. Deux patchs livrés changent donc de son quand leur macro
  quitte 0 : `keys/balafon` (`macro2` vers `fx.dist.mix`) et
  `keys/orgue` (`macro3` vers la vitesse du chorus). À l'écran d'une
  route, l'effet tient lieu de module (`NOISE RES`, `DIST FREQ`).
  416 tests verts ; jamais écoutée.
- [26.B] Vignettes des pages de réglages : celles des seconds reprises
  (`NOTE`, `TYP`, `SPD`), pictogrammes du Digitone pour le reste
  (losanges d'une réinjection, bosse d'une fréquence, curseur d'un
  `MIX`, cadre ouvert pour `DIV` et `RATE`...). `NOTE` du peigne en nom
  de note (`F2`, `A#2`), un demi-ton par cran. 414 tests verts ; jamais
  essayée dans l'app.

### Modifié

- [26.G] Le chorus devient un envoi commun, comme sur les Elektron : un
  seul chorus pour les deux parties, dans le bus. La case `CHOR` est le
  niveau de l'envoi, sa place dans la chaîne ne change plus rien. La
  page `FX.CHOR` porte `DEP` `SPD` `HPF` `WID` / `DEL` `REV` – `VOL` ;
  ses réglages sont dans l'objet `"bus"` : `chorus.depth`,
  `chorus.speed`, `chorus.hpf`, `chorus.width`, `chorus.delay`,
  `chorus.reverb`, `chorus.volume`.
- [26.G] **Changement de son** : le chorus ajoute ses voix au son
  entier (il remplaçait une part de l'aigu) et sa profondeur ne suit
  plus le niveau de la case. Les 24 patchs à `CHOR` ne sonnent plus
  pareil, à réécouter ; les 192 autres ont un rendu identique à
  l'octet.
- [26.G] `fx.chor.rate` n'est plus un réglage de la partie : un ancien
  patch est encore lu, la valeur va à `chorus.speed` du bus ; une route
  qui la visait est retirée (`keys/orgue` : `macro3` n'a plus de
  route). `--migrate` réécrit ces patchs, `keys/orgue` et
  `essais/fx-chorus` sont migrés. La vitesse du chorus n'est plus une
  destination de route.
- [26.G] `libs/fx/Chorus` : mode envoi (`setSend`, `processSend`), les
  voix seules ; l'insert de `miss-track` est inchangé.
- [26.F] Réverbe du bus à la manière des Elektron : la page `FX.REV`
  porte `PRE` `DEC` `FREQ` `GAIN` / `HPF` `LPF` – `VOL`. Nouveaux
  réglages du bus : `reverb.pre` (pré-délai, 0 à 250 ms), `reverb.freq`
  et `reverb.gain` (amorti des aigus de la queue : pied en Hz, part des
  aigus gardée à chaque tour), `reverb.hpf` et `reverb.lpf` (filtres de
  l'entrée), `reverb.volume` (niveau du retour, 0,27 par défaut). Aux
  défauts la réverbe sonne comme avant. Patch d'essai
  `essais/fx-reverbe-claire`.
- [26.F] `lowcut` disparaît : le coupe-bas commun laisse la place à
  `delay.hpf` et `reverb.hpf`, la page `BUS` est réduite à `RISE` et
  `DRV`. Un ancien patch est encore lu (sa valeur va aux deux
  passe-haut), la sauvegarde et `miss-tables-render --migrate`
  écrivent les deux noms ; les 11 patchs qui portaient `lowcut` sont
  migrés.
- [26.F] **Changement de son** : côté delay, le passe-haut agit
  désormais à chaque tour de la boucle, plus une seule fois à l'entrée.
  Les 6 patchs à `lowcut` et case `DLY` ne sonnent plus pareil, à
  partir du deuxième écho (`essais/fx-delay`, `exp/carillon`,
  `exp/larsen`, `exp/loterie`, `exp/maree`, `exp/rebond`) ; les 210
  autres ont un rendu identique à l'octet.
- [26.F] `libs/fx/Reverb` : pré-délai, filtres de l'entrée, étagère de
  la queue et niveau du retour en option, hors circuit par défaut ;
  `miss-track` inchangé.
- [26.E] Delay du bus à la manière des Elektron : la page `FX.DLY`
  porte `TIME` `X` `WID` `FDBK` / `HPF` `LPF` `REV` `VOL`. Le temps
  se règle en 128es de mesure, de 1 à 128 (`delay.time`, 24 par
  défaut ; les anciens noms `1/16`, `1/8`, `3/16`, `1/4` sont encore
  lus). Nouveaux réglages du bus : `delay.ping` (ping-pong),
  `delay.width` (largeur du retour), `delay.hpf` et `delay.lpf`
  (filtres dans la boucle), `delay.reverb` (envoi des échos à la
  réverbe), `delay.volume` (niveau du retour). Ligne du delay de 4 s.
  Patch d'essai `essais/fx-ping-pong`.
- [26.E] **Changement de son** : les échos du delay n'entrent plus dans
  la réverbe par l'envoi `REV` de la partie, seulement par
  `delay.reverb`, à 0 par défaut. Les 15 patchs qui ouvrent les deux
  envois ne sonnent plus pareil (liste dans ARBITRAGES.md, « État de
  la 26.E ») ; les 200 autres ont un rendu identique à l'octet.
- [26.E] `libs/fx/Delay` : ping-pong, filtres de boucle et longueur de
  ligne en option, hors circuit par défaut ; `miss-track` inchangé.
- [26.A] Une case `FX` = un effet = son niveau. Les sept seconds
  (`COMB2`, `CHOR2`, `NOISE2`, `DIST2`, `GATE2`, `FLNG2`, `LFO2`) ne se
  posent plus dans une case : ce sont des réglages du patch,
  `fx.comb.note` (demi-tons au-dessus de do 2), `fx.chor.rate` (Hz),
  `fx.noise.type`, `fx.dist.type`, `fx.gate.div`, `fx.flng.rate`,
  `fx.lfo.rate` (cités par leur nom). `fxN.type` passe de 21 à
  14 valeurs après `OFF`. Leurs défauts sont les neutres d'avant.
- [26.A] Anciens patchs encore lus : un second posé dans une case est
  converti au chargement, la case libérée ; Sauver réécrit le fichier
  sous les nouveaux noms. Une route qui visait la case suit le réglage
  s'il est continu, sinon elle est retirée.
- [26.A] Non-régression sur les 215 patchs (phrase de
  `miss-tables-render`, queue de 2 s) : 191 identiques à l'octet ;
  22 patchs à `CHOR` diffèrent d'un pas de quantification du WAV
  (3,05e-05, -90 dBFS), la vitesse du chorus étant désormais tenue en
  Hz sur un flottant ; `essais/fx-chorus` (-52 dBFS) et `keys/orgue`
  (-30 dBFS) portaient un `CHOR2` hors de son neutre, qui ne glisse
  plus en 15 ms au chargement. Dans `keys/orgue`, la route de `macro3`
  vers la vitesse du chorus est gardée mais sans effet jusqu'à la 26.C.
- [26.A] Douze constantes de `libs/fx` ouvertes en réglages du patch,
  continus, à leur valeur d'avant par défaut : `fx.comb.max`,
  `fx.noise.low`, `fx.noise.high`, `fx.noise.rise`, `fx.gate.open`,
  `fx.gate.edge` (commun à `GATE` et `DROP`), `fx.drop.max`,
  `fx.flng.long`, `fx.flng.short`, `fx.flng.hpf`, `fx.flng.mix`,
  `fx.lfo.reach`. Non-régression : les 215 patchs sortent identiques à
  l'octet. Pas encore de case à l'écran (26.B).
- [26.B] Le module `FX` ne garde que ses 8 cases. Les pages `FX2` et
  `FXDIST` disparaissent, la page `BUS` est réduite à `RISE`, `DRV` et
  `LCUT` (ce dernier jusqu'aux `HPF` du delay et de la réverbe, 26.E et
  26.F) ; `TIME` et `FDBK` passent sur `FX.DLY`, la durée de la réverbe
  sur `FX.REV` (`DEC`). Bouton d'écran 8 de la MK2 : les 8 cases, puis
  le menu des réglages par appui répété, en attendant SHIFT + bouton 8
  côté `mr-brain` ; depuis une autre zone, toujours les 8 cases.
- [26.B] Sauver écrit un réglage de page d'effet et un réglage du bus
  au plus court : au défaut, la ligne n'est pas écrite, et elle est
  retirée du fichier si elle y était. L'objet `"bus"` reste, même vide.
- [26.A] Retiré avec les cases de second : la case `LFO` ne peut plus
  moduler un second (elle ne vise que le niveau de la case d'avant).

## [0.78.0] - 2026-12-28

### Ajouté

- [25] Commande de la MK2 : CC 40 à 47 du canal 16, le tour de
  l'encodeur 1 à 8 fait CONTROL tenu. La fenêtre le prend pour le geste
  `Ctrl` + encodeur du clavier : l'effet d'une case `FX` (un cran par
  effet, 16 par tour), le dossier de tables sur `TBL`, l'octave sur
  `TUNE` et `PIT`, la source d'une route de la matrice. Sans effet sur
  la page `PERF`. Demande mr-brain v0.87.0.

## [0.77.0] - 2026-12-28

### Ajouté

- [24.D1] `env1.delay` (case `DEL`) : l'enveloppe 1, celle des
  filtres, attend de 0 à 10 s avant son attaque. Vaut pour tout ce
  qu'elle pilote ; lu à la note, pas une destination de route.
- [24.D2] `env1.reset` (case `RSET`) : sur `ON`, l'enveloppe 1 repart
  de zéro quand une note reprend une voix qui sonne (`MONO`, voix
  volée). `OFF` par défaut, le comportement d'avant.
- [24.D3] `filter.bw` (case `BWRT`) : pied / largeur avant (`PRE`,
  défaut) ou après (`POST`) les filtres à types et l'ampli de la
  voix. Au banc, `POST` ne coûte pas plus que `PRE` (41 contre 42 µs
  par bloc en x1, 16 voix).
- [24.D3] Banc : situations `BW PRE` et `BW POST`.
- [24.D4] Manuel : `DEL`, `RSET` et `BWRT` dans `16-filtres.md`,
  fiche « Réglages » de `19-modulation.md`.

### Modifié

- [24.D4] Page `FILTER1B` : `DEL` – – `KEY` / `BASE WDTH BWRT RSET`,
  case pour case la page 2 du filtre du Digitone II. `ROUT` revient en
  case 8 de la page 1 de `FILTER1`.
- [24.D] La table lue par `miss-tables-render --params` a trois lignes
  de plus, en fin de table. Les patchs existants rendent des fichiers
  identiques à l'octet. Jamais écouté.

## [0.76.0] - 2026-12-28

### Ajouté

- [24.A] Filtre pied / largeur par voix, avant les deux filtres à
  types : `filter.base` (pied, 20 Hz x 1000^base) et `filter.width`
  (haut de bande `width` x 10 octaves au-dessus), 12 dB par octave de
  chaque côté, sans résonance. Neutre par défaut (`base` 0, `width`
  1) : le bloc est alors sauté, les 200 patchs de `patches/` rendent
  des fichiers identiques à l'octet. La source le traverse ; en `PAR`
  il passe avant le partage. Les deux réglages sont des destinations
  de route du module `FILTER1`. Le bloc (`engine/BaseWidth.h`) est
  celui du bruit de `FM DRUM`, sorti de `FmDrum.cpp` sans changement
  de son. Jamais écouté.
- [24.B] Page 2 de `FILTER1` (`FILTER1B`), aux places de la page 2 du
  filtre du Digitone II : – – – `KEY` / `BASE WDTH ROUT` –, `BASE` et
  `WDTH` sous un seul trapèze. Jamais essayée dans la fenêtre.
- [24.A] Patch d'essai `patches/essais/pied-largeur.json`.
- [24.C] Manuel : section « Pied / largeur : la page 2 du filtre 1 »
  de `16-filtres.md`, image `16-icone-page-filtre-2.svg`.

### Modifié

- [24.B] Page 1 de `FILTER1` : `KEY` et `ROUT` passent en page 2, les
  cases 7 et 8 sont vides. `FILTER2` garde ses huit cases. Le bouton
  d'écran `FILTER` passe par la page 2 (`FILTER1`, `FILTER1B`,
  `FILTER2`, `RESO`).
- [24.A] La table lue par `miss-tables-render --params` a deux lignes
  de plus, en fin de table ; les indices des autres réglages ne
  bougent pas.
- [24.C] Images `18-icone-page-ampli.svg`, `18c-icone-page-bus.svg` et
  `19-icone-page-mod.svg` rejouées par `manual/icones.sh` : elles
  n'avaient pas suivi des changements antérieurs à cette slice.

## [0.75.1] - 2026-12-28

### Modifié

- [14.B] Page `FILTERn` dans l'ordre des Elektron : `CUT RES TYP ENV` /
  `MRPH DRV KEY ROUT` au lieu de `TYP CUT RES MRPH` / `DRV ENV KEY
  ROUT`. La courbe de réponse large tient sur `CUT` et `RES` ; `MRPH`
  reprend sa case à elle, sur l'écran de droite. Les patchs et le son
  ne changent pas ; depuis la MK2, l'encodeur 1 règle maintenant la
  coupure, le 3 le type, le 4 l'enveloppe.

## [0.75.0] - 2026-12-28

### Ajouté

- [23.A] Page `PERF` : les macros 1 à 4 des deux parties sur une seule
  page, écran gauche pour la partie 1, écran droit pour la partie 2.
  Encodeurs 1 à 4 : partie 1 ; 5 à 8 : partie 2, sans changer de partie
  visée. Cases `TON`, `BITE`, `MOVE`, `SPACE`, barre et valeur de 0 à
  127 ; une macro sans route dans le patch reste vide. Touche `P` dans
  la fenêtre ; les flèches la quittent.
- [23.A] Ligne du haut de la page `PERF` : le nom de la zone de chaque
  bouton d'écran de la MK2 (`OP MTRX SRC FILT`, `AMP ENV LFO FX`).
- [23.B] Commande de la MK2 : CC 108 du canal 16, valeur 127, affiche
  `PERF` ; un CC de zone (103) ou de page (104) la quitte.

## [0.74.0] - 2026-12-28

### Ajouté

- [22.A] Overdrive du bus : réglage `bus.drive` (0 à 1, 0 par défaut),
  case 4 `DRV` de la page `BUS`. La somme des parties, des échos et de
  la réverbe passe par la saturation `OVDR` de `libs/fx` avant le
  limiteur. À 0 le circuit est hors service : un rendu refait avec ce
  binaire est identique, octet pour octet, à celui du binaire du
  2026-12-26. Coût mesuré sur le Mac : 0,40 s contre 0,17 s pour rendre
  58,2 s de son, soit (0,40 - 0,17) / 58,2 = 0,4 % du temps réel.
- [22.B] Niveau du patch : clé `level` à la racine du patch, en dB, de
  -24 à 12, hors de `params` (la table lue par miss-match ne change
  pas). Appliqué après les inserts et `GAIN`, avant le niveau de la
  partie ; il glisse en une dizaine de millisecondes. Case 7 `VOL` de la
  page `AMP`. Mesuré sur une note : -21,1 dBFS à 0 dB, -15,1 à +6,
  -33,1 à -12.
- `DRV` et `VOL` sont épargnés par le tirage au hasard d'une page.

### Constaté

- Le delay du bus fonctionne (deux rendus comparés, 18 patchs à case
  `DLY`). La page `BUS` seule ne fait rien entendre : il faut une case
  `DLY` dans une partie. Détail dans ARBITRAGES.md, slice 22.

## [0.73.1] - 2026-12-28

### Ajouté

- [hors slice] Quatre macros de jeu dans chacun des 103 patchs de
  `patches/` (hors `essais/`) : 548 routes ajoutées depuis `macro1` à
  `macro4`, rien d'autre. Macro à 0 : le patch sonne comme avant ; les
  `params` ne changent pas. Même rôle par rang dans tous les patchs :
  1 ton, 2 mordant, 3 mouvement, 4 espace (ou le geste de la famille
  quand le patch n'a pas d'envoi). Convention dans SPEC.md,
  « Modulation », « Macros des patchs livrés ». `bass/wobble` et
  `fx/sirene` gardent leur macro 1 d'origine (profondeur du wobble,
  vitesse de la sirène, à 0,5 au départ). Chaque macro est mesurée par
  rendu : écart de spectre entre macro à 0 et macro à 1 (bandes mel,
  moyenne des 30 % de trames les plus touchées), cible 5 dB, écart de
  niveau tenu entre -6 et +7 dB. Les macros trop discrètes du premier
  jet (retour d'écoute sur `keys/celesta`) ont été reprises d'après
  cette mesure ; une cinquantaine restent sous la cible. Dans
  32 patchs déjà ouverts, la macro 1 assombrit au lieu d'ouvrir.
  `keys/celesta`, second retour d'écoute : la macro 3 n'est plus un
  désaccord mais un LFO câblé à profondeur 0 qu'elle ouvre (timbre et
  panoramique croisé des deux porteurs, un cycle par temps). Même
  recette, sur accord, dans `keys/cloche-fm`, `keys/epiano-fm`,
  `keys/donk`, `lead/laser` et `perc/rim`.

### Constaté

- Une route vers `fx.dist.freq` ou `fx.dist.bias` ne change pas le
  rendu, alors que SPEC.md annonce « tout paramètre continu » en
  destination. Noté dans SPEC.md, non corrigé.

## [0.73.0] - 2026-12-28

### Ajouté

- [21.D] Bandes partielles vers `mr-brain` : message `7D 03 <écran>
  <tranche> <col> <count>`, les seules colonnes d'octets changées d'une
  tranche (82 octets pour une case de 8 colonnes, au lieu de 299). Le
  plafond se compte en octets : 9 000 par seconde, le débit tenu sans
  silence à l'essai. Au repos, une tranche entière redite à tour de
  rôle, 16 par seconde. Demande `mr-brain` v0.83.0 ou plus.

## [0.72.3] - 2026-12-28

### Modifié

- [21.D] Plafond des écrans vers `mr-brain` remonté de 20 à 30 tranches
  par seconde : à 20 l'écran de la MK2 ne décrochait plus mais traînait.
  À l'essai, 30 est dans la zone non mesurée.

## [0.72.2] - 2026-12-28

### Corrigé

- [21.D] Écrans vers `mr-brain` à débit plafonné : 20 tranches par
  seconde au plus, les tranches changées d'abord, les autres redites à
  tour de rôle (`screenlink::Pacer`, `host/ScreenLink.h`). Avant, une
  page qui bouge (filtre réglé, voix qui sonne) envoyait 26 à 50
  tranches par seconde, puis plus rien n'arrivait aux auditeurs du port
  pendant 12 à 38 s : l'écran de la MK2 revenait à celui de `mr-brain`.
  La cause de la perte n'est pas établie ; à remesurer avec l'app
  relancée.

## [0.72.1] - 2026-12-28

### Corrigé

- Écrans envoyés à `mr-brain` [21.D] : la fenêtre en arrière-plan, macOS
  mettait l'app en veille (App Nap) et son minuteur s'arrêtait plusieurs
  secondes ; 13,7 s sans une tranche mesurées le 2026-12-28, iTerm2 au
  premier plan. Passé 3 s, `mr-brain` reprenait ses propres écrans sur
  la MK2. L'app demande maintenant à rester éveillée tant qu'elle tourne
  (`app/StayAwake.mm`, `NSProcessInfo beginActivityWithOptions`). Bâtie,
  pas encore remesurée après relance de l'app.

## [0.72.0] - 2026-12-28

### Ajouté

- Choix du patch depuis la MK2 [21.E] : trois CC de plus sur le canal 16
  du port `miss-tables`, envoyés par `mr-brain` (sa 34.E). CC 105 à 127,
  BROWSE tenu : la liste des patchs de la famille prend l'écran gauche
  (bandeau `P1 BASS 2/11`, patch courant en vidéo inverse, 6 lignes
  autour de lui), la page reste à droite ; à 0, la liste se ferme.
  CC 106, relatif : autant de patchs plus loin dans la famille, en
  boucle, chargé à chaque cran (plusieurs crans dans un même message :
  seul le dernier est chargé). CC 107, relatif : premier patch de la
  famille suivante ou précédente, le dossier `essais` laissé de côté.
  Le parcours au clavier du Mac ne change pas et garde `essais`.
  Décodage dans `host/Remote.h`, liste et dessin sans JUCE dans
  `host/PatchBrowser`. 388 tests verts, jamais essayé avec la MK2.

## [0.71.1] - 2026-12-28

### Modifié

- Bibliothèque de patchs : 123 patchs de plus répondent à la pression
  (aftertouch), par une route `pressure` ajoutée en fin de liste, soit
  132 sur 179 avec les 9 qui en avaient une. Destination choisie par
  famille puis retenue sur mesure, note tenue à pression 0 puis 1 :
  cutoff du filtre 1 (45 patchs), niveau d'un opérateur (23), timbre
  ou harmoniques de la source (18), position de table (10), brillance
  du résonateur (10), dose du pli (8), résonance ou drive du filtre
  (7), position de matrice (2). Crête la plus haute à pression pleine :
  -8,4 dBFS avant le gain de sortie. Restent sans route : 29 patchs
  déjà éteints 200 ms après la frappe (la pression n'arrive qu'après
  120 ms), 18 où aucune destination essayée ne s'entend. Aucun réglage
  (`params`) ne change : l'empreinte de la bibliothèque relevée par
  `miss-match` reste la même. Jamais écouté.

## [0.71.0] - 2026-12-28

### Ajouté

- Gain de sortie de l'app : clé `gain` de `session.json`, en dB, de 0 à
  24, 12 sans la clé (facteur 3,98). Il rattrape la marge de sortie du
  moteur (0,25, soit -12 dB), jugée trop basse à l'écoute : une note
  seule sortait entre -19 et -28 dBFS en crête. Un écrêtage doux suit
  le gain (tel quel jusqu'à 0,7, arrondi ensuite, jamais au plein
  niveau). Le moteur et `miss-tables-render` ne changent pas : les
  rendus de référence et les jeux de `miss-match` restent les mêmes.

## [0.70.0] - 2026-12-28

### Ajouté

- Écrans rendus à `mr-brain` pour la MK2 [21.D] : l'app ouvre un port
  MIDI de sortie virtuel `miss-tables`, du même nom que son port
  d'entrée, et y envoie ses deux écrans de 256 x 64 en SysEx, par
  tranches de 8 lignes (`7D 01 <écran> <tranche> <293 octets>`, le
  format des écrans de `miss-track`). Tranches changées à 15 Hz, les 16
  tranches redites chaque seconde. Tassage sans JUCE dans
  `host/ScreenLink.h`. `mr-brain` les montre sur la MK2 (sa 34.D).

## [0.69.0] - 2026-12-28

### Ajouté

- Commandes de la MK2 reçues par le port MIDI `miss-tables` [21.A] : des
  CC sur le canal 16, envoyés par `mr-brain` (sa slice 34.C). CC 102, la
  partie visée ; CC 103, la zone d'un bouton d'écran ; CC 104, la page
  suivante ou précédente ; CC 16 à 23, les tours des 8 encodeurs en
  relatif, en pas bruts, pris pour une case à crans ; CC 24 à 31, les
  mêmes tours accélérés par `mr-brain`, pris pour une case continue ;
  CC 32 à 39, le réglage fin, SHIFT tenu. La fenêtre suit, dans les deux
  modes du clavier. Ces messages ne vont pas au moteur. Table dans
  `SPEC.md`, « Commandes de la MK2 » ; décodage sans JUCE dans
  `host/Remote.h`.
- Huit zones dans la façade [21.A] (`Facade::pressZone`) : `OP`,
  `MATRIX`, `SRC`, `FILTER`, `AMP`, `ENV`, `LFO`, `FX`. Une zone retrouve
  le module qu'elle montrait ; un appui répété passe à l'exemplaire ou
  au module suivant.

## [0.68.0] - 2026-12-26

### Ajouté

- Cases de la matrice dans la fenêtre du Mac [8.G] : le module
  `MATRIX` gagne trois pages. `MATRIXA` (sources `OP 1` et `OP 2`) et
  `MATRIXB` (sources `OP 3` et `OP 4`) : un encodeur par case règle sa
  profondeur, de 0 à 127 ; `Ctrl` + encodeur change son type (`PHASE`,
  `SYNC`, `RING`). `MATRIXOUT` : les 4 niveaux de sortie, en fader.
  Les pages règlent l'emplacement pris le plus proche de `POS`, celui
  que la frise du schéma allume ; le bandeau écrit son rang
  (`MATRIXA 3/8`).
- Sauvegarde [8.G] : un emplacement de matrice dont une case ou une
  sortie a changé est écrit en `"cells"` et `"out"`, à la place du
  préréglage qu'il citait ; les autres emplacements gardent leur
  écriture. Un patch sans `"matrices"` reçoit une liste d'un
  emplacement.
- Manuel [8.G] : « Matrice », « Régler la matrice dans l'app », avec
  les images des pages `MATRIXA` et `MATRIXOUT` ; « Jouer le synthé
  sur le Mac » et « État d'avancement » mis à jour.

### Modifié

- `host/Schema` lit l'emplacement le plus proche par
  `MatrixList::nearest`, mis en commun avec les pages [8.G]. Même
  résultat qu'avant.

## [0.67.1] - 2026-12-26

### Modifié

- Manuel [16.E] : « Jouer le synthé sur le Mac » reprise sur la fenêtre
  en panneau de la slice 16. Section « La fenêtre » réécrite par zones
  (cadre d'état, afficheur des deux patchs, boutons, colonne `PARTS`,
  encodeurs dessinés, témoins `EDIT` / `PLAY`) ; sections nouvelles
  « Le schéma de la voix », « Le cadre `MATRIX` », « L'oscilloscope de
  sortie » ; trois captures (`manual/img/04-fenetre.png`,
  `04-schema-hydra.png`, `04-schema-stack.png`). Noms des boutons
  réalignés (`AUDIO / MIDI`, `PATCH`, `RELOAD`, `SAVE`) dans cette note
  et dans « Vue d'ensemble », « Tables d'onde », « Écrire un patch » ;
  « État d'avancement » et `README.md` mis à jour. Aucun changement de
  code.

## [0.67.0] - 2026-12-26

### Ajouté

- Cadre `MATRIX` du schéma de la fenêtre du Mac [16.D] : sur la ligne
  du titre, la frise des 8 emplacements `A` à `H` (pris, libre, le
  plus proche de la position allumé) ; à gauche, tant que les
  opérateurs tiennent en deux colonnes, la grille 4 x 4 de la matrice
  entendue (ligne = source, colonne = cible, profondeur de 0 à 127,
  cyan `PHASE`, orange `RING`, blanc `SYNC`) ; quand ils tiennent en
  une colonne, des blocs d'opérateur enrichis : la forme d'onde de la
  table (vignette des écrans) et le niveau de sortie en barre.
- `host/Schema` : `Schema::slots` et `Schema::slot`. 1 test (367 au
  total).

## [0.66.0] - 2026-12-26

### Ajouté

- Oscilloscope de sortie dans le cadre `OUT` de la fenêtre du Mac
  [16.C] : une période du son de la partie visée, prise après l'ampli
  et le résonateur, avant ses effets, son niveau et le bus ; calée sur
  la dernière note déclenchée parmi celles qui sonnent, elle ne défile
  pas. Le tracé est ramené à sa crête, écrite à côté en dBFS ; cyan
  pour la partie 1, orange pour la partie 2. Sans son, ou sur une
  valeur non numérique : `-- dBFS` et le trait du milieu. La queue du
  résonateur se trace après la fin de la note.
- `engine/Scope` : le relevé, sans JUCE (`Scope`, `ScopeFrame` de 256
  colonnes, plus bas et plus haut échantillon de chacune) ;
  `Synth::scope`, `Voice::hertz`. L'app le publie sans verrou à chaque
  bloc (`SynthHost::scope`). 7 tests (366 au total).

## [0.65.0] - 2026-12-26

### Ajouté

- Schéma de la voix dans la fenêtre du Mac [16.B] : un bloc par module
  dans l'ordre du signal (`OP 1` à `OP 4` dans le cadre `MATRIX`, `SRC`,
  `MIXER`, `FILTER 1`, `FILTER 2`, `AMP`, `RESO`, `FX`, `BUS`, cadre
  `OUT`) et la rangée de modulation (`ENV 1` à `3`, `LFO 1` à `4`,
  `STEPS`, `MOD`). Le bloc du module affiché s'allume et suit les
  flèches. Les opérateurs se rangent d'après la matrice : porteurs
  contre le `MIXER`, modulateurs à gauche, une flèche par case non
  nulle (cyan `PHASE`, orange `RING`, tirets `SYNC`, épaisseur selon la
  profondeur, valeur de 0 à 127), une boucle pour la réinjection. Bloc
  sombre : module coupé. Liseré orange : enveloppe ou LFO qui module.
  Les routes du bloc affiché sont tracées en pointillé. Les filtres
  sont câblés selon `ROUT`.
- `host/Schema` : la description du schéma, sans JUCE, tirée du patch
  et de la page affichée ; la fenêtre ne fait que la peindre. 7 tests
  (359 au total).

### Modifié

- Le rang `PARTS` devient la colonne de gauche du schéma. Fenêtre de
  1112 x 678 points (518 avant).

## [0.64.0] - 2026-12-26

### Modifié

- Fenêtre du Mac, habillage [16.A] : fond bleu nuit, cadres titrés,
  cyan pour la partie 1 et l'actif, orange pour la partie 2. Bandeau à
  trois cadres : état (`AUDIO`, `MIDI`, `LOAD`), afficheur des deux
  patchs (la partie visée mise en avant, dossier du patch, `modified`,
  `OFF` pour une partie 2 éteinte), boutons. Rang `PARTS` : témoin de
  la partie visée, niveau, panoramique et canal de chaque partie, en
  lecture (0 à 127, -64 à 63). Huit encodeurs dessinés sous leur case,
  avec les deux touches qui les tournent ; celui qu'on tourne s'allume.
  Témoins `EDIT` / `PLAY`. Fenêtre de 1112 x 518 points (1060 x 444
  avant). Les gestes ne changent pas.
- Focus clavier pris d'office [16.A] : la fenêtre au premier plan lit
  les touches sans clic préalable ; un dialogue ouvert garde le sien.
- L'aide des touches tient sur deux lignes (elle était coupée en bout
  de fenêtre) ; les boutons s'écrivent `AUDIO / MIDI`, `PATCH`,
  `RELOAD`, `SAVE`.

## [0.63.2] - 2026-12-26

### Corrigé

- Résonateur sur un son tenu [14, retours d'essai] : écrêtage doux du
  son résonné, par voix, avant le mélange (`Resonators::softClip`).
  Sous le plein niveau le son passe au bit près ; au-dessus, il
  s'arrondit vers un plafond de +6 dB. Sur `nuee-basse` avec `STRING`,
  `MIX` 0,5, `DAMP` 0,9, la fenêtre de 50 ms la plus forte passe de
  -4,9 à -12,2 dB (crête de 0,0 à -11,2 dBFS). Neuf des seize patchs à
  résonateur rendent le même fichier ; six bougent de 0,1 dB au plus,
  `exp/vitrail` de -1,1 dB.

## [0.63.1] - 2026-12-26

### Modifié

- Manuel [14.E] : 14 images des pages réexportées (`manual/icones.sh`)
  avec l'ordre des cases de la 14.B, les pilules et le titre de groupe
  de la 14.C, les points de page de la 14.A. Textes « Les réglages à
  l'écran » repris dans « Opérateurs », « Mutants », « Filtres »,
  « Résonateur », « Ampli », « Effets », « Bus », « Modulation » ;
  « L'app Mac » et « État d'avancement » mis à jour.
- Outil `miss-tables-icons` : une planche `page:<MODULE>` porte les
  points de page de son module, ceux de la façade (il ne les posait
  que sur `SRC`).

## [0.63.0] - 2026-12-26

### Ajouté

- Gestes de page dans la fenêtre [14.D], à la manière du Digitone, en
  mode `EDIT` : `Retour arrière` tenue + touche d'encodeur, le réglage
  revient à son défaut ; `Ctrl` + `Retour arrière`, la page revient à
  l'état sauvé ; `Ctrl` + `Maj` + `Retour arrière`, la page aux
  défauts ; `Ctrl` + `Entrée`, tirage au hasard des cases de la page,
  nouveau à chaque appui (`MDL`, `TYP`, `MUT1`, `MUT2`, les niveaux en
  dernière case et le nombre de pas d'un LFO épargnés) ; `V` tenue, les
  8 valeurs chiffrées à la place des dessins.
- Façade : `reset`, `pageDefaults`, `pageSaved`, `pageRandom`
  (`host/Facade.h`) ; un geste qui change le modèle de la source
  entraîne ses cases. `icon::Marks::values` pour les valeurs chiffrées.
- Hôte de la fenêtre : l'état sauvé de chaque partie (`savedPatch`), le
  patch tel que lu ou écrit dans son fichier ; une table de fichier
  qu'il cite reste dans la banque.
- Manuel : les cinq gestes dans le tableau des touches de « L'app Mac ».

## [0.62.0] - 2026-12-26

### Modifié

- Réglages à choix [14.C] : `PHS` d'un opérateur en pilule
  d'interrupteur (bouton à droite sur `RESET`, à gauche sur `FREE`, la
  valeur à côté du nom) ; `MRPH` d'un opérateur, `FLT` et `SHP` de
  `FXDIST`, `ROUT` des filtres écrivent le mot de leur valeur sur une
  pilule, sans rien à côté du nom. Les listes longues (`TYP`, `MDL`,
  `MUT1`) gardent leur écriture ; `MODE` d'un LFO garde son dessin
  Elektron de la v0.60.0.
- Titre de groupe [14.C] : sous le tracé d'une enveloppe (`OPnENV`,
  `AMP`, `ENVn`), `ENV` entre deux traits à la place de `ATK DEC SUS
  REL` et de leurs durées. Les quatre noms reviennent tant qu'un
  encodeur du groupe tourne (`Page::Group::title`).
- `icon::Kind::choice`, famille de dessin des réglages à choix court ;
  `MRPH` d'un opérateur ne redessine plus un cycle dans sa case.

## [0.61.0] - 2026-12-26

### Ajouté

- Routes de modulation dans la fenêtre [8.H] : module `MOD` après
  `STEPS`, pages `MOD1` à `MOD4`, une case par route (8 x 4 = 32). Sans
  touche, l'encodeur règle la profondeur (-1 à 1, `Maj` pour le réglage
  fin) ; `Ctrl` + encodeur la source, de `NONE` (route libérée) à
  `macro8` ; `Alt` + encodeur le réglage voisin dans le module de la
  destination ; `Ctrl` + `Alt` + encodeur le premier réglage du module
  voisin. Une route posée naît vers `op1.level`, à 0. `Alt` tenue ne
  coupe plus l'édition sur le module `MOD`.
- Dessin d'une case de route : la source, le module et le réglage de la
  destination sur trois lignes, la barre de profondeur qui part du
  milieu, le rang de la route et la profondeur en clair dessous ; une
  route libre laisse sa case vide. Encodeur tourné : le bandeau écrit
  la route entière (`ROUTE 3=LFO2 FILTER1 CUT +25`).
- Moteur et hôte : `setRoute` (`engine/Patch.h`), `Synth::setRoute`,
  événement `route` (`host/Player.h`), appliqué sans verrou ;
  `destGroups` (`engine/Mod.h`) range les destinations par module.
- Sauvegarde : dès qu'une source ou une destination a changé, la liste
  `routes` du patch est réécrite en entier (route libre au milieu en
  `null`, routes libres de fin omises, clé retirée sans route).
- Manuel : « Régler les routes dans l'app » (note Modulation), image
  `19-icone-page-mod.svg`.

## [0.60.1] - 2026-12-26

### Modifié

- Page `LFOn` : la forme entre les accolades se répète de nouveau selon
  `SPD` x `MULT` (la largeur vaut une mesure, 128 = un cycle, 8 au
  plus, à l'envers si `SPD` est négatif, pointillé à l'arrêt), comme
  avant la v0.60.0. La colonne de la phase jouée ne s'affiche que
  lorsque le dessin porte un cycle entier [14].

## [0.60.0] - 2026-12-26

### Modifié

- **Page `LFOn` aux visuels des Elektron** (relevé de l'écran « MOD
  PAGE 1 » du manuel de la Digitakt II, consigné dans DIGITONE.md)
  [14] : `SPD` en cadran à deux sens (aiguille en haut à 0, `-` à
  gauche, `+` à droite), `MULT` dans un cadre à deux lignes (`BPM` /
  `16`), `FADE` dans un cadre (croix sur pointillé sans fondu, rampe
  montante ou descendante), `MODE` dans un cadre (le parcours du LFO
  après une note, un triangle pour la note), `SHP` et `PHS` en une
  forme entre deux accolades, avec un petit carré au départ quand elle
  part d'un passage par zéro. `SPD` et `MULT` ne partagent plus un
  dessin large ; l'ordre des cases ne change pas.

## [0.59.1] - 2026-12-26

### Modifié

- `Alt` (ou `Ctrl`) + flèches inversées comme les flèches seules :
  gauche / droite = patch voisin du dossier, haut / bas = dossier
  voisin [14].

## [0.59.0] - 2026-12-26

Retours d'essai de la fenêtre du 2026-12-26 (ARBITRAGES.md, « Retours
d'essai des 14.A et 14.B ») [14].

### Modifié

- **Bandeau par écran** : `P1:NOM` à droite du bandeau de l'écran
  gauche, `P2:NOM` sur l'écran droit quand la partie 2 joue ; la partie
  visée en vidéo inverse. Le repère `P1` / `P2` seul disparaît.
- **Encodeur tourné** : le nom long et la valeur s'écrivent au bandeau
  de l'écran qui porte l'encodeur (A à D : gauche, E à H : droit).
- **Flèches inversées** : gauche / droite changent de module, haut /
  bas de page. `Alt` + flèches (patch, dossier) ne bougent pas.
- **Filtre** : la case `TYP` porte le pictogramme du type (pente selon
  les pôles, bande, creux, peigne, voyelles, paliers), fixe quels que
  soient `CUT` et `RES` ; elle redessinait la courbe du réglage. `DRV`,
  `ENV` et `KEY` quittent la barre et les nœuds papillon : courbe de
  transfert, silhouette d'enveloppe à signe, pente sur un clavier.
- **Résonateur** : `STRC` montre huit partiels serrés ou étirés, à la
  place d'une barre.

### Ajouté

- **Garde de sortie de l'app** : un bloc qui porte une valeur non
  numérique (calcul divergent) sort muet au lieu de partir vers la
  carte son. Le niveau reste borné au plein niveau par le limiteur du
  moteur ; une protection plus basse est à cadrer.
- Documentation : « Effets », section « Poser un effet dans la
  fenêtre » (choisir l'effet d'une case avec `Ctrl` + encodeur, doser,
  retirer ; pas encore de geste à la MK2).

## [0.58.0] - 2026-12-26

### Modifié

- **Ordre des cases** (ARBITRAGES.md, « 14.B ») [14.B] : un écran = un
  objet, le niveau en dernière case de l'écran de son objet. Neuf pages
  suivent le tableau arbitré le 2026-12-25 : `OPn` (`TBL POS MRPH PHS` /
  `RAT DET PIT LVL`), `OPnENV` (`ATK DEC SUS REL` / – – `PAN FLT2`),
  `OPnMUT` (`MUT1 AMT1` – – / `MUT2 AMT2` – –), `AMP` (`ATK DEC SUS REL`
  / – – – `LVL`), `RESO` (`MIX` en dernière case), `FX2` (`FRES FFBK` –
  – / `NRES` – – `NLVL`), `FXDIST` (`BIAS` – – `MIX` / `FLT SHP FREQ
  RES`), `BUS` (`TIME FBK RISE` – / `REV LCUT` – –). `FILTERn`, `ENVn`,
  `LFOn`, `MIXER`, `FX` ne bougent pas. Les patchs ne changent pas.
- `OPnMUT` : un dessin de 2 cases par mutant au lieu d'un de 4. Celui du
  mutant 1 montre l'onde après lui seul, celui du mutant 2 le résultat
  des deux.
- Un niveau se dessine en fader dans son cadre, comme `LVL` de la
  source : `LVL` d'un opérateur, `LVL` de l'ampli ; `NLVL` prend le
  fader rempli de points du bruit. `MIX` (`RESO`, `FXDIST`) garde sa
  barre.

## [0.57.0] - 2026-12-26

### Ajouté

- **Cadre commun à toutes les pages** (ARBITRAGES.md, « 14.A ») [14.A] :
  les points de page au bord droit de l'écran droit et l'encodeur tourné
  (nom long et valeur au bandeau, valeur à la place du nom sous le
  dessin, retour au nom après 1 s) valent pour tous les modules, plus
  seulement `SRC`. Un point par page ou exemplaire : 3 pour `OP 1`, 4
  pour `LFO`, 3 pour `ENV`.
- **Nom long par réglage**, en anglais comme sur le Digitone : champ
  `ParamInfo::title` (`Amp Release`, `Filter1 Cutoff`, `Op2 Mutant 2
  Amount`), 24 signes au plus. Les pas d'un LFO (`LFO1 STEP 12`), le bus
  (`DELAY TIME`) et les cases d'effet (`FX3 LOFI`, le nom de l'effet
  porté) reçoivent le leur dans `engine/Icons`.

### Modifié

- **Valeurs à la manière Elektron** (arbitrage du 2026-12-26) : un
  réglage continu sans unité s'écrit de 0 à 127 (niveau, dose,
  résonance, sustain) ou de -64 à 63 (panoramique, profondeur à signe,
  dose d'un mutant), au repos comme à l'encodeur tourné. Durées, Hz,
  demi-tons, centièmes de ton et suivi de clavier gardent leur unité.
  `POS`, `AMT1`, `AMT2`, `DRV` et `ENV` du filtre quittent les
  centièmes. Les patchs gardent leurs unités, aucun fichier ne change.
- **`PIT` du résonateur** (`resonator.pitch`) aligné sur `TUNE`
  (arbitrage du 2026-12-26) : un demi-ton par cran, centième avec
  `Maj`, octave avec `Ctrl`, deux décimales dans un cadre, règle
  graduée de -24 à +24.

## [0.56.0] - 2026-12-26

### Ajouté

- **Patchs des machines** (ARBITRAGES.md, « 13.E ») [13.E] : quatorze
  instruments. `perc/fmd-kick-rond` (le kick retenu à l'écoute du
  2026-12-26), `fmd-kick-sec`, `fmd-kick-plie`, `fmd-kick-long`,
  `fmd-tom`, `fmd-caisse`, `fmd-caisse-grain`, `fmd-charley-ferme`,
  `fmd-charley-ouvert`, `fmd-cloche` sur `FM DRUM` ; `pad/nuee`,
  `pad/nuee-sombre`, `lead/nuee-scie`, `bass/nuee-basse` sur `SWARMER`.
  Écrits sans écoute, niveaux recalés sur la crête mesurée (-13,5 à
  -19,5 dBFS sur la phrase de l'outil). Rendus `13E-*.wav` dans
  `~/Desktop/miss-tables-slice13/`.
- **Charleys calés sur des samples de 909** [13.E] :
  `fmd-charley-ouvert` et `fmd-charley-ferme` sont réglés à la mesure
  sur `HH 909 5` et `HH 909 1` du pack `solaris` de l'utilisateur
  (écart moyen de 2,19 et 1,92 dB sur 16 bandes et 3 fenêtres de
  temps, contre 6,85 et 5,70 dB avant). `lead/nuee-scie` et
  `bass/nuee-basse` repris après écoute (filtre en échelle ouvert par
  l'enveloppe, mouvement, jeu lié).
- **`tools/cale_fmdrum.py`** [13.E] : cale un patch `FM DRUM` sur un
  sample de référence, par tirage de réglages puis mutations, classés
  sur l'écart de spectre et de chute. Python avec numpy et soundfile
  (`music/scripts/.venv`).
- **Manuel, chapitre « Machines »** (`manual/15b-machines.md`) [13.E] :
  ce qu'une machine change, pages dans la fenêtre, `SWARMER` et
  `FM DRUM` case par case, repères chiffrés avec leurs formules,
  recettes, pièges, table des quatorze patchs, fiche « Réglages » des
  36 cases. Trois images tirées des vignettes (`15b-icone-page-*`).

### Modifié

- Manuel [13.E] : « Source » ne parle plus des machines au futur et
  cite `SWARMER` et `FM DRUM` dans `source.model` ; « Écrire un
  patch » liste les patchs des machines ; « État d'avancement » porte
  les lignes 13.B (cadre), 13.C, 13.D et 13.E.

## [0.55.0] - 2026-12-26

### Ajouté

- **Cadre de page du module `SRC`** (ARBITRAGES.md, « 13.B : pages par
  modèle », points 2, 3 et 5) [13.B], à la manière du Digitone :
  - points de page au bord droit de l'écran droit, un par page du
    module, le point de la page affichée en carré (`icon::Marks`,
    dernier argument de `icon::drawPage`) ;
  - encodeur tourné : le bandeau écrit le nom long et la valeur à la
    place du nom du patch (`SWEEP DEPTH=41`), la valeur prend la place
    du nom court sous le dessin ; retour au nom 1 s après le dernier
    pas (`Facade::touch`, `release`, `marks` ; `icon::longName`,
    `icon::valueText`) ;
  - `miss-tables-icons` : `page:SRC1` à `page:SRC4` portent leurs
    points de page ; `page:SRC` tire la page commune du modèle du patch
    (elle montrait `PIT` même pour une machine).
- 3 essais (`[marks]`), 333 en tout.

### Modifié

- **Case sans réglage : vide** [13.B]. Elle n'écrit plus `--`, sur
  toutes les pages. Un pas de LFO au-delà du nombre de pas garde son
  `--`. Dix images du manuel réexportées (`manual/icones.sh`).
- `libs` 0.11.0 : signe `=` dans la police de l'écran.

## [0.54.0] - 2026-12-26

### Ajouté

- **Machine `FM DRUM`** (ARBITRAGES.md, « 13.D : `FM DRUM` »), d'après
  le Digitone II : un corps en modulation de phase à 3 opérateurs
  (C porteur, A et B modulateurs, 7 algorithmes), balayé en hauteur et
  replié ; une couche de bruit et une couche de transitoire, filtrées
  ensemble. Quatre pages, `TUNE` + 29 cases aux places du Digitone.
  Pas d'enveloppe de sortie propre : la machine passe par l'ampli de la
  voix. Dans le patch : `source.model` `FM DRUM`, cases `source.stim`,
  `source.sdep`, `source.algo`, `source.opc`, `source.opab`,
  `source.fdbk`, `source.fold`, `source.ratioa`, `source.deca`,
  `source.enda`, `source.moda` (et les mêmes en `b`), `source.hold`,
  `source.dec`, `source.phc`, `source.body`, `source.nrst`,
  `source.nrm`, `source.nhld`, `source.ndec`, `source.tran`,
  `source.tlev`, `source.base`, `source.wdth`, `source.gran`,
  `source.nlev`. `engine/blocks/FmDrum.cpp`, `src::fmDrum`. Patch
  d'essai `patches/essais/fm-drum.json`. [13.D]
- **Dessins de `FM DRUM`** : mini-schéma de l'algorithme
  (`icon::Sign::algo`), forme réelle de `OP.C` et `OP.AB`
  (`Sign::series`), losanges emboîtés de `FDBK` (`Sign::feedback`),
  pilule de `NRST` et `NRM` (`Sign::toggle`), rapport dans un cadre à
  la lettre de son opérateur, dessins larges `DEC` / `END` de chaque
  opérateur et `BASE` / `WDTH`, pictogramme du modèle. [13.D]
- `CaseInfo::decimals` : une case peut afficher sa valeur avec deux
  décimales (`RATIO`). [13.D]
- `miss-tables-icons` : `page:SRC2` à `page:SRC4` pour les pages
  suivantes d'une machine. [13.D]

### Modifié

- Nom court d'une case : `RATIO` (5 lettres sans point) est admis,
  écrit ainsi sur le Digitone. [13.D]

## [0.53.0] - 2026-12-25

### Ajouté

- **Machine `SWARMER`** (ARBITRAGES.md, « 13.C : `SWARMER` »), première
  machine de la prise : un oscillateur principal et un essaim de
  6 oscillateurs désaccordés en 3 paires, d'après le Digitone II. Une
  page : `TUNE`, `SWRM`, `DET`, `MIX`, `M.OCT`, `MAIN`, `ANIM`, `N.MOD`.
  Course de `DET` réglée à l'écoute : l'essaim se resserre sous 110 Hz.
  Dans le patch : `source.model` `SWARMER`, cases `source.swrm`,
  `source.det`, `source.mix`, `source.moct`, `source.main`,
  `source.anim`, `source.nmod`. `engine/blocks/Swarmer.cpp`,
  `src::swarmer`. Patch d'essai `patches/essais/swarmer.json`. [13.C]
- **Dessins de `SWARMER`** : forme d'onde continue pour `SWRM` et `MAIN`
  (`icon::Sign::wave`), dessin large des sept barres pour `DET` et `MIX`
  (groupe posé par `icon::buildSourcePages`), fader de bruit pour
  `N.MOD`, pictogramme du modèle dans la case `MDL`. [13.C]
- `miss-tables-icons` : une valeur forcée peut citer une case par son
  nom dans le modèle du patch (`source.det=0.5`). [13.C]

### Modifié

- **`TUNE` et `PIT` (`source.pitch`) à la manière du Digitone** : un
  demi-ton entier par cran d'encodeur, un centième de demi-ton avec
  `Maj`, une octave avec `Ctrl` (`Facade::turn`) ; valeur à deux
  décimales (`+12.00`) ; dessin en cadre et règle graduée par octave, à
  la place du nombre en gros. Avant : réglage continu de 0,094 demi-ton
  par pas (96 / 1024), affiché arrondi à l'entier. [13.C]

## [0.52.0] - 2026-12-25

### Ajouté

- **Pages du module `SRC` selon le modèle** (ARBITRAGES.md, « 13.B :
  pages par modèle », points 1 et 6, titre du point 2) : une machine a
  une page par page déclarée, titrée `FM DRUM 2/4`, chaque case à sa
  place sous son nom court, `TUNE` (`source.pitch`) en page 1
  encodeur A ; un modèle de Plaits a une page à son nom, ses réglages
  sous leurs libellés, enfin affichés. `icon::buildSourcePages`,
  `icon::sourcePages`. `Facade::follow` suit le modèle du patch ; la
  façade reste sur la page commune quand `MDL` change les pages. [13.B]
- **Geste `MDL`** (13.A, point 5) : `Facade::alongWith` rend les cases à
  remettre aux défauts quand le modèle change et qu'une machine est en
  jeu (`srccase::resets`) ; l'app les applique. D'un modèle de Plaits à
  un autre, les réglages sont gardés. [13.B]
- Case à crans d'une machine : un cran d'encodeur par cran de la case
  (`caseValue`), valeur écrite en clair sur sa plage affichée
  (`caseShown`). [13.B]
- **Pictogrammes des cases de la source**, dans le vocabulaire relevé
  sur le Digitone II (DIGITONE.md, « Vocabulaire des pictogrammes ») :
  fader de niveau, fader de bruit, pente de chute, bosse de filtre ou
  de formant, largeur, lignes qui s'écartent, nuage de densité, curseur
  entre les deux sorties, cadran, valeur dans un cadre. Le libellé
  choisit le dessin (`icon::signOf`) : le même mot donne le même dessin
  d'un modèle à l'autre. Les barres ne servent plus qu'aux cases sans
  nom. La valeur s'écrit en clair de 0 à 127. [13.B]
- `miss-tables-icons` : `page:SRC1` rend la première page du module
  `SRC` pour le modèle du patch. [13.B]

### Modifié

- Page commune `SRC` : `MDL` en première case, `PIT`, puis `LVL` en
  dernière case (elle portait `LVL`, `MDL`, `PIT` et les quatre réglages
  du modèle). [13.B]

## [0.51.1] - 2026-12-25

### Modifié

- **La place donne la case, comme sur le Digitone** (arbitrage du
  2026-12-25) : la case d'une machine est sa place à l'écran, page 1
  encodeur A = case 1, page 4 encodeur H = case 32 (`caseIndex`,
  `caseAt`). Elle n'est plus le rang de sa déclaration. Une route garde
  ainsi sa place (« page 1, encodeur B ») quand le modèle change. La
  place de `TUNE`, réglé par `source.pitch`, reste une case vide. Sans
  effet sur les modèles de Plaits ni sur les patchs du dépôt. [13.A]

## [0.51.0] - 2026-12-25

### Ajouté

- **Prise à machines dans le moteur** (ARBITRAGES.md, « Slice 13 »,
  « 13.A : prise à machines ») : la source passe de 4 à 32 cases de
  réglage. Les cases 1 à 4 gardent leurs noms (`source.harmonics`,
  `source.timbre`, `source.morph`, `source.aux`), les suivantes
  s'appellent `source.m5` à `source.m32` ; toutes sont des destinations
  de route, relues par bloc. Aucune machine n'est encore dans la table :
  `SWARMER` vient en 13.C, `FM DRUM` en 13.D. [13.A]
- Déclaration d'une machine : `CaseInfo` dans `engine/Block.h` (nom de
  patch, nom court, nom long, plage affichée, défaut, crans, place),
  `BlockInfo::cases`, contrôle par `checkCases` et `srccase::check`,
  `caseStep` pour une case à crans. [13.A]
- Un modèle de source reçoit la porte (`Frame::gate` : note tenue, puis
  relâchée) et les 32 cases (`Frame::cases`). Pour une machine, la
  case 4 n'est plus le fondu vers la sortie auxiliaire. [13.A]
- Patch : une case de la source se lit par son rang (`source.m1` à
  `source.m32`), par son nom de Plaits (cases 1 à 4) ou par le nom que
  lui donne la machine en service ; `source.model` est lu avant les
  autres réglages ; une case absente prend le défaut de la machine ;
  une case citée deux fois lève `PatchError`. Une route désigne sa
  destination de la même façon. À l'écriture, une seule forme par
  case. [13.A]
- Essais : empreintes de référence des 17 modèles de Plaits en x1 et x2
  (`tests/engine/SourceTest.cpp`), relevées avant la prise à machines et
  inchangées après, comme les 620 rendus des 155 patchs du dépôt. [13.A]

### Modifié

- `Sources` prend la table de ses modèles à la construction
  (`sourceTable()` par défaut), pour les essais. [13.A]

## [0.50.0] - 2026-12-25

### Ajouté

- **Tables de fichier à l'encodeur `TBL`** (ARBITRAGES.md, « Slice 12 :
  tables de fichier à l'encodeur TBL ») : `TBL` parcourt les tables du
  dossier de la table courante (usine, ou un dossier de `tables/` et de
  `tables/tiers/`), `Ctrl` + `TBL` passe au dossier voisin. La table est
  lue au cran, hors du fil audio ; un fichier refusé est sauté.
  `host/TableCatalog`, `Facade::setTableFolder`, `tableFolderOf`. La
  case `TBL` écrit le nom d'une table de fichier. [12.A]
- **Retrait des tables inutilisées** : dans l'app, une table de fichier
  que plus aucune partie ne cite quitte la banque et rend sa mémoire.
  `TableBank::release`, `owned`, `full` ; `Synth::usesTable`,
  `forgetTable`. [12.B]
- `tools/akwf_tri.py` : tri de la banque akwf en sous-dossiers par
  famille, doublons et surplus écartés sans suppression. [12.C]

### Modifié

- L'encodeur `TBL` ne parcourt plus les tables de fichier restées en
  mémoire à la suite des tables d'usine : elles se trouvent par leur
  dossier. [12.A]

## [0.49.0] - 2026-12-25

### Ajouté

- **Second lot d'instruments** (SPEC.md, « Second lot d'instruments ») :
  24 patchs dans les dossiers de famille, 71 instruments en tout
  (47 + 24). Dix kicks dans `perc/`, du tribe au hardtek
  (`kick-tribe-rond`, `kick-tribe-sec`, `kick-tribe-rebond`,
  `kick-piou`, `kick-fm`, `kick-creux`, `kick-mental`,
  `kick-mental-acide`, `kick-hardtek`, `kick-hardtek-plie`), plus
  `clap`, `rim`, `conga` ; `bass/offbeat`, `bass/rumble`,
  `bass/hardtek` ; `acid/mental`, `acid/tordu` ; `lead/stab-rave`,
  `lead/laser` ; `keys/donk` ; `pad/brume` ; `fx/alarme`, `fx/vortex`.
  Tables d'usine seulement. Écrits sans écoute, niveaux recalés sur la
  crête mesurée : à trier à l'oreille. [10]
- Manuel, « Écrire un patch » : table des dix kicks (terrain, chute de
  hauteur, durée, saturation) et repères pour les régler. [10]

### Modifié

- Manuel mis à niveau : « État d'avancement » cite la 8.F, la 11.B et
  les deux lots d'instruments, avec la liste de ce qui reste à écouter
  et de ce qui manque ; « Vue d'ensemble », « Ce qu'il n'a pas encore »
  ne dit plus qu'il manque le delay, la réverbe et la seconde partie.
  SPEC.md : ligne de la slice 10 du tableau des phases à jour. [10]
- README : paragraphe « État » réécrit (il s'arrêtait à la v0.12.0).
  Manuel : « Mesurer la charge » et l'implémentation des effets ne
  disent plus que la seconde partie n'existe pas ; « Filtres » : les
  patchs d'écoute sont notés écoutés. [9] [4]

## [0.48.1] - 2026-12-25

### Corrigé

- App : un chemin de patch refusé en ligne de commande (fichier
  introuvable, patch mal formé) n'efface plus la session. L'erreur
  s'affiche et la partie 1 reprend le patch gardé dans `session.json`.
  Avant, la partie 1 restait sur le patch par défaut et `session.json`
  était réécrit avec un chemin vide : le dernier patch était perdu à
  chaque lancement. Un patch gardé dont le fichier manque garde aussi
  son chemin. [9.B]

## [0.48.0] - 2026-12-25

### Ajouté

- **Édition des pas d'un LFO dans l'app** (SPEC.md, « Slice 11 : LFO à
  pas », 11.B). [11.B]
  - Case `LEN` (7e) de la page `LFOn` : nombre de pas, 1 à 64, un cran
    par pas. Un pas ajouté vaut 0 ; raccourcir garde les valeurs le
    temps de la session.
  - Module `STEPS`, après `LFO` : 8 pas par page, un encodeur par pas,
    pour chaque LFO en forme `step`, autant de pages que sa liste en
    demande (`STEP2 9-16`). Aucun LFO en `step` : une page vide.
  - Un pas tourne par demi-ton entier ; `Maj` tenue : par centième de
    demi-ton. Case : barre depuis le zéro, valeur en clair (`+7`,
    `+7.25`), vignette inversée sur le pas que le LFO joue.
  - Le pas réglé s'entend aussitôt, note tenue (`Synth::setStep`,
    évènement `step` de l'hôte). `Cmd` + `S` réécrit dans `"steps"` la
    liste des LFO touchés, au centième de demi-ton ; les autres listes
    restent telles qu'écrites.
  - 7 tests (`[steps]`), 294 verts. Jamais essayé dans la fenêtre.

## [0.47.0] - 2026-12-25

### Ajouté

- **Deux parties dans l'hôte et dans l'app** (SPEC.md, « Slice 9 : deux
  parties »). [9.B]
  - `host::Player` route par canal : un message sur le canal de la
    partie 2 (14 au départ) va à la partie 2 si elle est allumée, tout
    autre canal à la partie 1 ; partie 2 éteinte, tous les canaux jouent
    la partie 1 comme avant. Notes, pression, molettes et « tout
    relâcher » suivent le canal. Un relâchement suit la partie de
    l'enfoncement : pas de note collée quand la partie 2 s'allume ou
    change de canal, note tenue.
  - `host::Event` porte `channel` (du message MIDI) et `part` (pour un
    évènement de la fenêtre) ; évènement `channel` pour changer le canal
    d'une partie depuis un autre fil.
  - `host::Session` (sans JUCE) : `session.json` garde, par partie, le
    chemin du patch, le canal, le niveau et le panoramique. Lecture
    tolérante, écriture à côté puis renommage. L'ancien `last-patch.txt`
    est relu tant que `session.json` n'existe pas.
  - App : touches `1` et `2` (lues par leur place, `&` et `é` en AZERTY)
    pour la partie visée, `Maj` + `2` pour éteindre la partie 2. Pages,
    clavier dessiné, note d'essai, `Alt` + flèches, `Patch...`, `Reload`
    et `Cmd` + `S` agissent sur la partie visée. Repère `P1` / `P2` au
    bout du bandeau de l'écran gauche. Ligne `patch` : la partie visée
    puis l'autre en rappel. Ligne `voices` : `5 + 3 / 16`.
  - App : listes `CH 1` et `CH 2` en tête de la fenêtre `Audio / MIDI`.
  - 11 tests (`[parts]`, `[session]`), 287 verts.
  - Manuel : section « Deux parties » de « Jouer le synthé sur le Mac ».

### Modifié

- Un chemin de patch en ligne de commande remplace le patch de la
  partie 1 ; la partie 2 reprend celui de la session.

## [0.46.0] - 2026-12-25

### Ajouté

- **Moteur à deux parties** (SPEC.md, « Slice 9 : deux parties »). [9.A]
  - `Synth` tient deux parties, chacune avec son patch, ses molettes,
    ses banques (source, filtres, résonateur), ses effets, son niveau
    et son panoramique. Bus delay / réverbe, limiteur, tempo et
    réservoir de 16 voix restent communs.
  - La partie 2 est éteinte tant qu'elle n'a pas reçu de patch
    (`loadPatch(1, …)`), `clearPart(1)` l'éteint. Éteinte, le moteur
    rend ce qu'il rendait : 381 rendus (127 patchs en x2, `--acid` et
    x4 `--sweep --tail 2`) identiques à l'octet avant et après.
  - Vol de voix : une partie ne prend pas de voix à l'autre quand
    celle-ci n'en a plus que 4 (`partFloor`).
  - `voice.mode` `MONO` / `LEGATO` : la partie prend une voix du
    réservoir au lieu de « la voix 1 ».
  - Seul le patch de la partie 1 change les réglages du bus. Changer le
    patch d'une partie ne coupe que ses notes.
  - Les méthodes de `Synth` sans rang de partie visent la partie 1 :
    l'hôte et l'app sont inchangés, tous les canaux MIDI jouent encore
    la partie 1 (le canal par partie vient en 9.B).
  - `miss-tables-render --part2 <patch.json>` : la partie 2 rejoue la
    ligne en canon, une croche plus tard et une octave plus haut.
  - `miss-tables-bench parts` : 16 voix dans une partie, puis 8 + 8.
    En x2, 54,6 µs contre 57,0 µs par bloc (2,4 µs de plus).
  - 11 tests (`[parts]`), 276 verts. Manuel : « Comprendre le moteur »
    (section 6), « Mesurer la charge », « État d'avancement ».

## [0.45.0] - 2026-12-25

### Ajouté

- LFO à pas : forme `step` de `lfoN.shape`. Les pas s'écrivent dans
  l'objet `"steps"` du patch (`"lfo1": [0, 7, 12, 3]`, 1 à 64 pas, en
  demi-tons de -24 à 24). Un cycle parcourt toute la liste, sans fondu
  entre les pas ; les modes, la phase et le fondu du LFO s'appliquent
  comme aux autres formes. Une route de profondeur 0,5 vers une hauteur
  donne les demi-tons exacts. [11.A]
- `opN.pitch` : hauteur d'un opérateur seul, -24 à 24 demi-tons, en plus
  de `ratio` et `detune` ; destination de route suivie à l'échantillon
  comme `voice.pitch`. Case `PIT` de la page `OPn`. [11.A]
- La page d'un LFO dessine ses pas. 7 tests. [11.A]

### Modifié

- `patches/exp/carillon` : trois séquences à pas superposées (croches,
  6 par mesure, basse sur 4 mesures) à la place des LFO carrés. [10]

## [0.43.0] - 2026-12-25

### Ajouté

- App Mac : `Alt` (ou `Ctrl`) + flèche haut ou bas charge le patch précédent ou
  suivant du dossier du patch courant (ordre alphabétique, en boucle) ;
  `Alt` (ou `Ctrl`) + flèche gauche ou droite charge le premier patch du dossier
  voisin (`bass/`, `exp/`, `pad/`...). Les retouches non sauvées du
  patch quitté sont perdues, comme avec `Reload`. `host/PatchBrowser`
  (sans JUCE), 3 tests. `Alt` double `Ctrl` parce que macOS
  garde par défaut `Ctrl` + flèches pour Mission Control. [8.C]
- `patches/exp/` : 10 instruments chauds et expérimentaux sur les tables
  de `tables/tiers/` et des listes de matrices. Six du premier jet
  (`braise`, `vitrail`, `larsen`, `maree`, `bugle`, `chaman`), quatre
  d'après le tutoriel Hydrasynth de Sarah Belle Reid : `boucle`
  (réinjection croisée), `loterie` (hasard tiré à la note), `rebond`
  (porte refrappée par un LFO), `carillon` (deux LFO carrés en guise de
  séquenceur). `ronron` et `tourbe`, écartés à l'écoute, sont retirés.
  Écrits sans écoute, recalés sur mesure (crête 0,16 à 0,39 en x2). Ils ne se
  chargent que si `tables/tiers/` est présent (dossier hors git). [10]

## [0.42.1] - 2026-12-25

### Corrigé

- [6.B] **Clic au changement de note** sur une voix encore sonnante
  (basses en `MONO`, entendu par l'utilisateur sur `bass/reese` ; aussi
  une voix reprise en `POLY`). `Voice::start` remettait à zéro
  l'enveloppe d'ampli, les phases des opérateurs et l'état des filtres
  pendant que la voix sonnait. Maintenant les enveloppes remontent de
  leur niveau courant, les phases et l'état des filtres sont gardés,
  les niveaux glissent sur un bloc. Une voix au repos repart de zéro
  comme avant. 1 test ajouté, le test du `LEGATO` réécrit sur ce
  comportement (255 tests). Les rendus de référence des patchs en
  `MONO` ou `LEGATO` changent.

## [0.42.0] - 2026-12-25

### Ajouté

- [10] **Bibliothèque de patchs par instrument** : 47 patchs neufs dans
  `patches/bass/` (7), `acid/` (6), `lead/` (6), `pad/` (6), `keys/`
  (7), `perc/` (8), `fx/` (7). Tables d'usine seulement. Écrits sans
  écoute ; niveaux recalés sur la mesure de crête de leur rendu (de -26
  à -7 dB selon le jeu, aucun ne sature). Rendus d'écoute dans
  `~/Desktop/miss-tables-patchs/`, un dossier par famille. Table des
  instruments dans la note 20 du manuel.

### Modifié

- [10] Les 74 patchs d'essai passent dans `patches/essais/` ; le
  manuel, le README, `manual/img/icones.txt` et les tests suivent.
- [10] `loadPatchFile` cherche les tables dans le premier dossier
  `tables/` rencontré en remontant depuis le patch, au lieu du seul
  dossier voisin : un patch peut vivre dans un sous-dossier.
- [10] Le test d'aller-retour de sauvegarde parcourt les sous-dossiers
  (121 patchs).

## [0.41.0] - 2026-12-25

### Ajouté

- [8.F] **Un pictogramme par modèle** dans les cases `MDL` (page `SRC`,
  17 modèles de la source) et `TYP` (page `RESO`, 6 types du
  résonateur), à la place du nom écrit en gros ; le nom reste en clair
  sous la case. Famille de dessin `icon::Kind::model`. Révise la
  proposition 11 de la 8.E (« source sans dessin par modèle »), à la
  demande de l'utilisateur. 1 test (254 en tout) : chaque modèle a son
  dessin, tous différents, dans la zone. Planches `SRC` et `RESO` du
  manuel rejouées, table des pictogrammes dans la note 15.

## [0.40.0] - 2026-12-25

### Modifié

- [8.F] **Vignettes larges, à la manière des écrans Elektron.** Quand
  plusieurs cases voisines règlent le même objet, il est dessiné une
  seule fois sur toute leur largeur ; chaque encodeur garde son nom et
  sa valeur dessous. Groupes : `TBL` `POS` et `RAT` `DET` (pages
  `OPn`), `ATK` `DEC` `SUS` `REL` (`OPnENV`, `AMP`, `ENVn`), les 4 cases
  de `OPnMUT`, `CUT` `RES` `MRPH` (`FILTERn`), `SHP` `PHS` et `SPD`
  `MULT` (`LFOn`), `TIME` `FBK` (`BUS`), `FREQ` `RES` (`FXDIST`, courbe
  du filtre de la saturation, nouvelle). `icon::Page` porte ses groupes
  (`Page::Group`), `icon::drawPage` les dessine.
- [8.F] `DRV`, `ENV` et `KEY` du filtre ne redessinent plus la courbe :
  une barre pour `DRV`, un nœud papillon pour les deux profondeurs à
  signe.
- [8.F] **Ordre des cases changé sur quatre pages**, pour que les cases
  d'un groupe se touchent et tiennent sur un écran : `OPn` (`LVL` `TBL`
  `POS` `PAN` | `RAT` `DET`), `AMP` (`LVL` seul à gauche, l'enveloppe à
  droite), `FILTERn` (`TYP` `CUT` `RES` `MRPH` | `DRV` `ENV` `KEY`
  `ROUT`), `LFOn` (`SHP` `PHS` `SPD` `MULT` | `MODE` `FADE`).
- [8.F] Manuel : 8 planches rejouées, texte des notes 04, 11, 13, 16,
  18, 18b et 19 repris. 2 tests de dessin large (253 en tout).

## [0.39.2] - 2026-12-25

### Corrigé

- [7.D] **Tempo et position de la clock MIDI lissés.** Essai sur une
  clock simulée (165 BPM, 2 minutes, chaque top décalé au hasard de
  ± 1,5 ms comme en USB) : le tempo mesuré oscillait de 162,6 à
  167,4 BPM et la position suivait la gigue (écart jusqu'à 1,7 ms). Le
  delay du bus, dont le temps suit le tempo, aurait chevroté.
  `host/Player` mesure maintenant le tempo par le suiveur de clock de
  `miss-track` (`../libs/host/ClockFollower.h`, droite de régression sur
  4 mesures) et lit la position sur cette droite : même essai, tempo de
  164,95 à 165,02 BPM, écart de position 0,4 ms. Saut de 160 à 170 BPM
  pris en moins d'une seconde, sans saut de position.

### Ajouté

- [7.D] Tests de clock simulée avec gigue (`[sim]`, 2 tests) : tenue sur
  2 minutes à quatre niveaux de gigue, saut de tempo, arrêt de la clock
  puis nouveau Start.
- [8.E.3] Tests du modèle de la source choisi en jeu : par
  `Synth::setParam` et par l'événement `param` de l'hôte, note tenue, en
  x2 (2 tests, 251 en tout). Cherchaient la cause d'une page `SRC` sans
  effet à l'essai ; ils passent, la cause n'est pas dans le moteur ni
  dans l'hôte.

## [0.39.1] - 2026-12-24

### Modifié

- [5.D] Un nom de table peut porter un sous-dossier : `"op1.table":
  "venus-theory/acid-vt-acid-1"` lit
  `tables/tiers/venus-theory/acid-vt-acid-1.wav`. Un nom ne sort jamais
  du dossier (pas de `..`, de segment vide ni de barre inverse).
  `tables/tiers/` est rangé par banque.

## [0.39.0] - 2026-12-24

### Ajouté

- [5.D] **Le lecteur de tables lit la taille de cycle écrite dans le
  fichier** : bloc `clm ` de Serum, bloc `srge` de Surge, boucle du bloc
  `smpl` (dans cet ordre). Sans elle : 2 048 si la longueur en est un
  multiple, sinon un fichier de 16 à 4 096 échantillons est un cycle
  isolé (formes AKWF).
- [5.D] **Un cycle d'une autre taille que 2 048 y est ramené par son
  spectre** (de 16 à 8 192 échantillons) : ses harmoniques sont gardés
  tels quels jusqu'au 1 023e, un cycle plus long perd ce qui dépasse,
  sans repliement.
- [5.D] Avec une taille écrite, un reste en fin de fichier est ignoré
  (32 échantillons en trop dans certaines tables de Serum).
- [5.D] 4 tests (`TableBankTest`), 247 en tout.

### Corrigé

- [5.D] Une table à cycles de 1 024 ou de 4 096 dont la longueur tombait
  sur un multiple de 2 048 était lue de travers, sans erreur (prise pour
  des cycles de 2 048). Les rendus de référence ne changent pas : aucun
  patch du dépôt ne lit de fichier.

## [0.38.2] - 2026-12-24

### Modifié

- [8.B] `LVL` passe en première case des pages `OP1` à `OP4`, `AMP` et
  `SRC`, comme `LEV` sur la Digitakt II ; les autres cases se décalent.
- [8.B] Vignette `PAN` en nœud papillon, reprise de la Digitakt II : le
  côté vers lequel le son part se remplit depuis le centre.
- [8.B] Enveloppes : poignée carrée à chaque point de cassure, pointillé
  sous les deux bouts du segment que la case règle.
- [8.B] `POS` et les doses des mutants écrivent leur valeur en
  centièmes.

### Ajouté

- [8.C] Pages `OP1MUT` à `OP4MUT` (troisième page de chaque opérateur) :
  `MUT1`, `AMT1`, `MUT2`, `AMT2`. Le mutant d'un opérateur se choisit
  enfin dans la fenêtre ; `PR1` et `PR2` quittent la page `OPn`.
- Manuel : planche des mutants (note « Mutants »), vignette du
  panoramique (note « Opérateurs ») ; planches `OP`, `AMP`, `SRC` et
  enveloppes régénérées.

## [0.38.1] - 2026-12-24

### Modifié

- [8.E.2] Fenêtre du Mac : l'effet d'une case de la page `FX` se change
  avec `Ctrl` tenue seule, au lieu de `Maj` + `Ctrl` (demande du
  2026-12-24). `Maj` reste le réglage fin et ne compte pas quand `Ctrl`
  est tenue.

## [0.38.0] - 2026-12-24

### Ajouté

- [7.E] **Case `LFO` et son second `LFO2`** : deux nouvelles valeurs de
  `fxN.type` (rangs 20 et 21, 21 valeurs après `OFF`). La case `LFO`
  déplace la valeur de la case placée juste avant elle, calée sur la
  position de la clock, indépendante des notes : à fond, de la moitié
  de la course de la cible de chaque côté. `LFO2` règle la période en
  8 crans (8, 4, 2, 1 mesures, 1/2, 1/4, 1/8, 1/16 de mesure ; 1 mesure
  sans la case). Sans cible en case 1, après une case libre, en double
  ou tenant `LFO2`.
- [7.E] Réglage `fx.lfo.wave` : forme du LFO de case, `TRI` (défaut),
  `SAW`, `SQR`, `RND`, celles de `miss-track`.
- [7.E] **Routes vers `fxN.value`** : une route qui vise la valeur d'une
  case agit (`Synth::modulateFx`). Molettes et macros sont lues en
  direct ; enveloppes, LFO, vélocité, pression et suivi de clavier sur
  la dernière note jouée, leur dernière valeur tenue quand elle est
  finie. La profondeur d'une telle route peut être réglée par une autre
  route.
- [7.E] Patchs `fx-lfo`, `fx-route`. 7 tests (`EffectsTest`, étiquette
  `[lfo]`), 243 en tout avec ceux de la 8.D.

### Modifié

- [7.E] `PartFx::process` reçoit le décalage des cases par les routes
  (`shift`) ; `Voice::sources()` rend les sources lues au dernier bloc.
  Les 288 rendus de référence (72 patchs en x1, x2, x4 et `--acid`)
  sont identiques à l'octet.

## [0.37.0] - 2026-12-24

### Ajouté

- [8.D] **Valeurs jouées sur les écrans.** Tant qu'une voix sonne, la
  page se redessine 30 fois par seconde : une colonne inversée suit
  l'enveloppe sur ses 4 cases `ATK` `DEC` `SUS` `REL`, une autre
  parcourt la forme du LFO (`SHP`, `PHS`), et le dessin d'un réglage
  modulé (forme d'onde, courbe de filtre, barre de niveau, panoramique)
  suit la valeur jouée. La valeur en clair reste celle du patch.
- [8.D.2] `engine/Live.h` : l'état joué (étape et niveau des 8
  enveloppes, phase des 4 LFO, valeur après modulation de 8 réglages).
  `Synth::watch` (réglages suivis) et `Synth::live` (relevé de la
  dernière voix déclenchée parmi celles qui sonnent), `Voice::live`,
  `Adsr::stage`. Événement `watch` de l'hôte : la fenêtre dit au fil
  audio quelle page elle montre. L'app publie l'état à chaque bloc dans
  une case sans verrou (`libs/host/StatusCell.h`).
- [8.D.3] `icon::draw`, `icon::drawCase` et `icon::drawPage` reçoivent
  l'état joué en option ; `icon::played` rend le patch tel qu'il est
  joué. Sans état : image fixe, celle du manuel (images de
  `icones.txt` inchangées).
- [8.D.2] `miss-tables-bench live` : coût du relevé et de la
  publication, 13,4 ns par bloc sur le Mac (0,0010 % d'un bloc).
- 9 tests (236 en tout) : 4 du moteur (`[live]`), 1 de l'hôte, 4 de
  dessin.

## [0.36.0] - 2026-12-24

### Ajouté

- [8.E.3] **Pages `SRC` et `RESO`** dans la fenêtre (`SRC` après
  `OP 4`, `RESO` après `FILTER`). Source Plaits : nom du modèle en gros,
  `HARM`, `TIMB`, `MRPH`, `AUX` et `LVL` en barres. Résonateur : nom du
  modèle en gros, `DAMP` en courbe d'extinction, `BRT` en pente de
  spectre, `POS` en point sur une corde, `STRC` et `MIX` en barres.
- [8.E.3] Manuel : planches des notes « Source Plaits » et
  « Résonateur ». 1 test (227 en tout).

## [0.35.0] - 2026-12-24

### Ajouté

- [8.E.2] **Pages `FX`, `FX2`, `FXDIST` et `BUS`** dans la fenêtre
  (modules `FX` et `BUS`, à la suite de `LFO`). Page `FX` : les 8 cases
  de la partie, chacune avec le dessin et le nom de l'effet qu'elle
  porte (dessins communs de `libs/screen/FxIcons.h`) ; `DIST` montre sa
  courbe de transfert, mesurée sur `fx::Dist`, et son type en clair.
  `FX2` et `FXDIST` : les réglages hors case. `BUS` : temps, réinjection
  et montée du delay, coupe-bas, durée de la réverbe.
- [8.E.2] **Changer l'effet d'une case** : en mode `EDIT`, `Maj` + `Ctrl`
  tenues, l'encodeur de la case parcourt les effets ; sans elles, il
  règle la valeur.
- [8.E.2] **Bus réglé en jeu et sauvé** : événement `bus` dans
  `host::Event`, objet `"bus"` écrit par `updatePatchJson` quand un de
  ses réglages a changé.
- [8.E.2] Manuel : 4 planches (`FX` de deux patchs, `FXDIST`, `BUS`)
  dans les notes « Effets » et « Bus ». 5 tests.

## [0.34.0] - 2026-12-24

### Ajouté

- [7.D] **Effets calés sur la clock** : cinq nouvelles valeurs de
  `fxN.type`, en fin de liste. `GATE` (porte, profondeur de la
  fermeture) et `GATE2` (division : `1/4`, `3/16`, `1/8`, `1/8T`,
  `1/16` de mesure), `DROP` (trous tirés par double croche, motif d'une
  mesure), `FLNG` (flanger balayé sur la clock) et `FLNG2` (durée d'un
  aller-retour : 8, 4, 2, 1 mesures, 1/2, 1/4 de mesure). Classes
  `fx::Gate`, `fx::Drop`, `fx::Flanger` de `libs/fx/`, non retouchées.
- [7.D] Réglage `fx.flng.feedback` (0 à 0,9, défaut 0,6) : réinjection
  de `FLNG` à fond.
- [7.D] **Position de la clock** : `Synth::setPosition` / `position`,
  en tics (24 par noire). Elle avance seule au tempo, à 120 BPM sans
  clock. `host/Player` lit le Start MIDI (0xFA, événement `start`),
  compte les tops et recale la position à chaque top.
- [7.D] Patchs `fx-porte`, `fx-trous`, `fx-flanger` ; cas `FX clock`
  du banc (2,7 µs par bloc en x1 de plus que `STACK FB`).
- 9 tests (`EffectsTest`, `PlayerTest`), dont la porte suivie sur une
  clock MIDI simulée. 206 tests verts.

### Modifié

- [7.D] `fromMidi` rend un événement pour le Start (0xFA), ignoré
  jusque-là. `PartFx::process` reçoit la position et son avancée par
  échantillon (0 par défaut : effets calés hors circuit).

## [0.33.0] - 2026-12-24

### Ajouté

- [8.C] **Fenêtre à deux écrans** : l'app montre les deux écrans de la
  MK2 agrandis 2 fois, sur la page d'un module (`icon::drawPage`).
  Flèches haut et bas : module suivant ou précédent, dans l'ordre des
  pads (`OP 1` à `OP 4`, `MATRIX`, `MIXER`, `FILTER`, `AMP`, `ENV`,
  `LFO`) ; flèches gauche et droite : page ou exemplaire du module.
- [8.C] **Réglage au clavier du Mac** : `Tab` bascule entre `PLAY` (les
  notes, comme avant) et `EDIT` (`A Z E R T Y U I` et `Q S D F G H J K`
  tournent les 8 encodeurs de la page, `Maj` pour un réglage 8 fois plus
  fin, barre d'espace pour une note d'essai : la dernière note jouée).
  Le son change pendant qu'on tourne, sans recharger le patch.
- [8.C] **Sauver** : `Cmd` + `S` ou le bouton `Save` écrivent dans le
  fichier du patch les réglages qui ont changé (`updatePatchJson` dans
  `engine/Patch`) ; un patch sans fichier demande un nom. La ligne
  `patch` et le titre de la fenêtre marquent un patch non sauvé.
- [8.C] `host/Facade` (cible `miss-tables-facade`, sans JUCE) : page
  affichée et course des encodeurs (octaves pour une fréquence, cube
  pour une durée d'enveloppe, un cran tous les 64 pas pour un choix).
- [8.C] Événement `param` dans `host::Event` : un réglage arrive au
  moteur par la file, à sa place dans le bloc.
- [8.C] Page `MIXER` : panoramique et part filtre 2 des 4 opérateurs.
- 7 tests (`tests/host/FacadeTest.cpp`, `PatchTest`, `PlayerTest`), dont
  l'aller-retour de sauvegarde sur tous les patchs de `patches/`.

### Modifié

- [8.C] Sauver un patch refait la mise en page de son fichier (une clé
  par ligne) ; l'ordre des clés et tout ce qui n'est pas un réglage
  changé sont gardés.

## [0.32.0] - 2026-12-24

### Ajouté

- [8.B] **Vignettes des réglages** (`engine/Icons`, cible
  `miss-tables-icons-draw`, à part du moteur) : un dessin de 58 x 28
  pixels par réglage, lu dans le patch, avec la boîte à dessin
  `screen::Pen` de `../libs`. Lot 1, sept familles : forme d'onde (le
  cycle lu, traitements du spectre et par échantillon appliqués comme
  dans la voix), accord (la forme répétée selon le `ratio`), enveloppe
  (tracé entier, segment du réglage en trait épais), LFO (un cycle, ou
  ce qu'il parcourt en une mesure pour `speed` et `mult`), filtre
  (courbe dessinée par famille de type), matrice (grille 4 x 4 et
  niveaux de sortie), niveau et panoramique. `drawCase` (vignette, nom,
  valeur en clair) et `drawPage` (8 cases sur deux écrans de 256 x 64) ;
  20 pages de module déclarées.
- [8.B] Outil `miss-tables-icons` (`tools/Icons.cpp`) : sort en SVG une
  case ou une planche de 8 cases, d'après la liste
  `manual/img/icones.txt` ; `manual/icones.sh` rejoue la liste, mêmes
  fichiers à l'octet près.
- [8.B] Manuel : 9 images tirées des vignettes dans les notes
  Opérateurs, Matrice, Filtres, Ampli et Modulation ; règle ajoutée à
  `manual/_index.md`.
- 10 tests (`tests/engine/IconsTest.cpp`, tag `[icons]`).

## [0.31.1] - 2026-12-24

### Corrigé

- [7.F.2] Niveau de `DIST` : la compensation est recalée dans
  `libs/fx/` (`libs/` v0.5.1) sur le niveau d'une note seule. Les
  replis sortaient 8 dB trop fort, `STOMP` 9,5 dB, `SIN SHP` 12 dB ;
  les 12 types sortent maintenant à moins de 3,2 dB du son sans effet
  sur les quatre sons d'essai. Test des 12 types refait à ce niveau,
  à 2,5 dB près.

## [0.31.0] - 2026-12-24

### Ajouté

- [7.F.2] Saturation à types dans une partie : deux nouvelles valeurs
  de `fxN.type`, `DIST` (drive, 0 : hors circuit) et `DIST2` (12 crans :
  `TUBE`, `SOFT`, `HARD`, `DIODE`, `OVDR`, `LIN FOLD`, `SIN FOLD`,
  `ASYM`, `RECT`, `ZERO SQ`, `SIN SHP`, `STOMP`), sur `fx::Dist` de
  `libs/fx/` (`libs/` v0.4.1). `DIST` est un insert : sa case compte.
  En circuit, il retarde la partie de 35 échantillons (0,73 ms).
- [7.F.2] Réglages hors case `fx.dist.mix`, `fx.dist.bias`,
  `fx.dist.filter` (`OFF`, `PRE`, `POST`), `fx.dist.freq`,
  `fx.dist.res`, `fx.dist.shape` (`LP`, `BP`, `HP`) : un filtre 12 dB
  placé avant ou après la forme, fondu avec la saturation à l'entrée
  et à la sortie du circuit.
- [7.F.2] Après deux écoutes : replis poussés de +12 à +30 dB et
  `OVDR` retouché dans `libs/fx/` (voir le CHANGELOG de `libs/`).
- [7.F.2] Patchs `fx-dist`, `fx-dist-fuzz`, `fx-dist-biais`. Banc :
  situation `FX DIST` (8,8 µs par bloc en x1 pour 16 voix, 0,7 % du
  bloc). 6 tests (197 en tout). Manuel : « Effets », section « La
  saturation `DIST` », et « Implémentation : effets ».

### Corrigé

- Banc : les situations `FX plein` et `FX + bus` ajoutaient par erreur
  une source Plaits à chaque voix (leur numéro de cas, 600 et 601,
  tombait dans la plage « 500 + modèle »). Les coûts publiés en 7.B et
  7.C étaient donc trop hauts : un gabarit plein coûte 4,6 µs par bloc
  en x1 (annoncé : 20,7 µs), six inserts et le bus 5,8 µs (annoncé :
  23,9 µs). « Charge du processeur » et SPEC.md corrigés.

## [0.30.0] - 2026-12-24

### Ajouté

- [7.C] Bus commun delay / réverbe (`engine/Bus`, `FxBus`, sur
  `fx::Delay` et `fx::Reverb` de `libs/fx/`). Deux nouvelles valeurs de
  `fxN.type`, `DLY` et `REV` : des envois, pris après les inserts et
  `GAIN`, dont la case ne change rien au son. L'envoi dose ce qui entre
  dans l'effet : fermé, la queue finit seule. Les échos du delay
  passent dans la réverbe au niveau de l'envoi `REV`. Envois à 0 et
  queues finies, le bus est éteint et la sortie est la même au bit
  près.
- [7.C] Réglages du bus, au moteur (`Synth::setBus`) : `bus.delay.time`
  (`1/16`, `1/8`, `3/16`, `1/4`, sur le tempo mesuré),
  `bus.delay.feedback`, `bus.delay.rise` (-12 à +12 demi-tons par
  tour), `bus.lowcut` (Hz), `bus.reverb.time` (0,3 à 12 s, glisse en
  jeu). Un patch les pose par un objet `"bus"` facultatif ; sans lui le
  bus garde ses réglages.
- [7.C] `miss-tables-render --tail <secondes>` : du temps en plus après
  la phrase, pour entendre finir la queue du bus.
- [7.C] Banc : situation `FX + bus`. Patchs `fx-delay`, `fx-reverbe`,
  `fx-echo-montant`. Manuel : note « Bus : delay et réverbe »
  (`manual/18c-bus.md`), « Effets », « Implémentation : effets »,
  « Écrire un patch », « Mesurer la charge » complétées. 13 tests
  (`tests/engine/BusTest.cpp`, 191 en tout).

## [0.29.0] - 2026-12-24

### Ajouté

- [7.B] Effets de la partie, tirés de `miss-track` par `libs/fx/` :
  8 cases, `fx1.type` à `fx8.type` (`OFF`, `FILT`, `KILL`, `LOFI`,
  `COMB`, `COMB2`, `CHOR`, `CHOR2`, `NOISE`, `NOISE2`, `GAIN`) et
  `fx1.value` à `fx8.value`. L'ordre des inserts est celui des cases,
  un effet ne compte qu'une fois, un second règle son principal. Les
  valeurs sont lissées sur 15 ms. Réglages hors case : `fx.filt.res`,
  `fx.noise.level`, `fx.noise.res`. `engine/Effects` (`PartFx`),
  cinquième famille enfichable (`engine/blocks/Effects.cpp`).
- [7.B] Limiteur de sortie, toujours en circuit (`fx::Limiter`) : sans
  effet au bit près sous le plein niveau.
- Patchs `fx-lofi`, `fx-broyeur`, `fx-filtre`, `fx-chorus`, `fx-peigne`,
  `fx-souffle`. Ligne `FX plein` du banc : un gabarit plein coûte
  environ 21 µs par bloc pour 16 voix (1,6 %), en x1, x2 et x4.
- Manuel : notes « Effets » (`manual/18b-effets.md`) et
  « Implémentation : effets » (`manual/49-impl-effets.md`).

### Modifié

- Un son qui dépassait le plein niveau n'écrête plus à la carte son :
  le limiteur le baisse, et le gain remonte en 1,1 s par dB. Aucun des
  228 rendus de référence (57 patchs en x1, x2, x4 et `--acid`) ne
  dépassait le plein niveau : tous restent identiques à l'octet.
- Test « réservoir plein » : niveau du patch au dixième, pour que
  16 voix tenues restent sous le plein niveau.

## [0.28.0] - 2026-12-24

### Ajouté

- [6.H.4] `resonator.type` = `STRING REV` : la corde de `STRING`
  suivie de la réverbe de Rings, une par voix. `damping` allonge la
  corde et la réverbe et monte la part de réverbe ; `brightness` règle
  aussi le passe-bas de la réverbe. `rings/dsp/fx/reverb.h` et
  `fx/fx_engine.h` copiés sans modification. Écarts avec le module,
  réglés à l'écoute : son direct au centre et réverbe seule inversée à
  droite (image large, somme en mono à -3 dB), part de réverbe de
  30 à 60 %, course de la corde plafonnée (la queue s'éteint toujours),
  niveau recalé à 1,8. Patch
  `corde-reverbe`, situation `R. STR REV` au banc, 5 tests.

Les 224 rendus de référence d'avant la slice sortent identiques à
l'octet. La slice 6.H est complète.

## [0.27.0] - 2026-12-24

### Ajouté

- [6.H.3] `resonator.type` = `FM` : voix FM à deux opérateurs de Rings
  par voix. Le son de la voix ne la traverse pas, il règle son niveau
  et sa quantité de modulation (suiveur d'enveloppe). `structure` :
  rapport du modulateur (libellé `RATIO`) ; `position` : réinjection
  (libellé `FEEDBACK`). `rings/dsp/fm_voice.cc`, `fm_voice.h` et
  `follower.h` copiés sans modification. Porteuse au centre, modulateur
  sur les côtés. Gain d'entrée de 4 devant le suiveur, pour que la
  modulation s'ouvre au niveau d'une voix. `damping` ne va pas jusqu'à l'oscillateur tenu de
  Rings : la voix s'éteint toujours. Patch `voix-fm`, situation `R. FM`
  au banc, 6 tests.

Les 220 rendus de référence d'avant la slice sortent identiques à
l'octet.

## [0.26.0] - 2026-12-24

### Ajouté

- [6.H.2] `resonator.type` = `SYMPA` et `SYMPA Q` : 8 cordes
  sympathiques de Rings par voix, mises en vibration par le son de la
  voix. `SYMPA` : `structure` écarte les cordes (libellé `INTERVAL`).
  `SYMPA Q` : `structure` choisit un des 11 accords de la table de
  Bryan Noll (libellé `CHORD`). Accordage recopié de
  `rings/dsp/part.cc`. Patchs `sympathiques` et `cordes-accord`, deux
  situations au banc, 5 tests
  (dont la justesse de chaque corde d'un accord).

### Modifié

- [6.H.2] `Resonators.cpp` : entrée des cordes (`Excitation`) et remise
  à zéro d'une corde (`initString`) partagées entre `STRING` et les
  cordes sympathiques. Le son de `STRING` ne change pas.

Les 212 rendus de référence d'avant la slice sortent identiques à
l'octet.

## [0.25.0] - 2026-12-23

### Ajouté

- [6.H.1] `resonator.type` = `STRING` : corde à retard de Rings par
  voix, excitée par le son de la voix (`rings/dsp/string.cc` et
  `string.h` copiés sans modification dans `third_party/mutable/`).
  `structure` règle l'inharmonicité (libellé `INHARM`). Réglages
  recopiés de `rings/dsp/part.cc`, passe-bas d'excitation compris.
- [6.H.1] Pont de cadence : les modèles de la slice 6.H tournent à
  48 kHz quel que soit le suréchantillonnage (arbitré le 2026-12-23,
  à la place de la correction d'amortissement du cadrage). Classe
  `Interpolator` dans `engine/Decimator`, `Decimator::design` et
  `reset()`. `ResonatorModel::Setting` reçoit `factor`.
- [6.H.1] Patch `corde-retard`, situation `R. STRING` au banc, 6 tests.

Les 208 rendus de référence d'avant la slice sortent identiques à
l'octet.

## [0.24.0] - 2026-12-23

### Ajouté

- [6.G] Sept modèles de Plaits de plus pour la source de la voix, en
  neuf valeurs de `source.model` ajoutées en fin de table : `CHORD`,
  `ADDITIVE`, `STRING`, `MODAL`, `FM6 A`, `FM6 B`, `FM6 C` (FM à
  6 opérateurs, une valeur par banque de 32 patchs DX7 du module),
  `CHIPTUNE` (accord tenu, sans l'arpège du module), `STRING MACHINE`.
  41 fichiers de Plaits copiés sans modification dans
  `third_party/mutable/plaits/`. Patchs `accord`, `orgue`, `pincee`,
  `lame`, `fm6`, `puce`, `nappe`. Sept situations de plus au banc. Les
  180 rendus de référence d'avant la slice sortent identiques à
  l'octet.

## [0.23.0] - 2026-12-23

### Modifié

- [6.F.4] Interface enfichable, famille des filtres : chaque type est
  une classe (`FilterModel`, en-tête privé
  `engine/blocks/FilterModel.h`) inscrite dans `filterTable()` de
  `engine/blocks/Filters.cpp` ; `filter1.type` et `filter2.type` tirent
  leurs valeurs de la table. `engine/Filters.cpp` ne garde que la banque
  (groupes de 4 voix, drive, routage) et ne cite plus aucun type. Le son
  ne change pas : 180 rendus de référence identiques à l'octet, plus
  112 rendus qui passent par chacun des 28 types.

### Ajouté

- [6.F.4] Libellés de `filterN.cutoff`, `.res`, `.morph` par type.

## [0.22.0] - 2026-12-23

### Modifié

- [6.F.3] Interface enfichable, famille des traitements d'opérateur :
  chaque traitement (`STRETCH`, `SMEAR`, `FORMANT`, `FOLD`, `PD`,
  `RESO`, `DRIVE`) est une classe aux fonctions statiques, inscrite dans
  `processorTable()` de `engine/blocks/Processors.cpp` ;
  `opN.proc1.type` et `opN.proc2.type` tirent leurs valeurs de la table.
  `engine/Processor.h` porte la table et l'espace `proc` (ex
  `engine/Wavetable.h`). `Voice::procPhase`, `Voice::procWave` et leurs
  constantes disparaissent : la voix appelle les fonctions de la table
  par leur adresse, sans fonction virtuelle. Le son ne change pas :
  180 rendus de référence identiques à l'octet.
- [6.F.3] La somme d'énergie de `STRETCH` et `FORMANT` passe par
  `std::fma` : son dernier bit ne dépend plus de la façon dont le
  compilateur traite la boucle.

### Ajouté

- [6.F.3] Libellés de `opN.procK.amount` par traitement (`STRETCH`,
  `SMEAR`, `SHIFT`, `FOLD`, `KNEE`, `RATIO`, `DRIVE`).
- [6.F.3] `tests/engine/ProcessorTest.cpp` : table, libellés, et les
  essais des traitements par échantillon repris de `VoiceTest.cpp`.

## [0.21.0] - 2026-12-23

### Modifié

- [6.F.2] Interface enfichable, famille du résonateur : chaque type est
  une classe (`ResonatorModel`) inscrite dans `resonatorTable()` de
  `engine/blocks/Resonators.cpp` ; `resonator.type` tire ses valeurs de
  la table. Le son ne change pas : 180 rendus de référence identiques à
  l'octet.

### Ajouté

- [6.F.2] Libellés de `MODAL` pour `resonator.structure`,
  `.brightness`, `.damping`, `.position`.

## [0.20.0] - 2026-12-23

### Modifié

- [6.F.1] Interface enfichable, socle et famille des sources : chaque
  modèle de la source est une classe (`SourceModel`) inscrite dans la
  table `sourceTable()` de `engine/blocks/Sources.cpp` ; `source.model`
  tire ses valeurs de la table. `engine/Plaits` devient `engine/Source`
  (`PlaitsBank` devient `Sources`). Le son ne change pas : 180 rendus
  de référence identiques à l'octet.

### Ajouté

- [6.F.1] `engine/Block.h` : nom et libellés d'une classe enfichable,
  `blockLabel(réglage, modèle)` pour l'écran d'édition. Libellés des
  8 modèles pour `source.harmonics`, `.timbre`, `.morph`, `.aux`.

## [0.19.0] - 2026-12-23

### Ajouté

- [6.E] Source Plaits par voix, ajoutée aux opérateurs à l'entrée du
  filtre 1 : 8 modèles du module Plaits (Mutable Instruments, licence
  MIT) repris tels quels dans `third_party/mutable/`. Réglages
  `source.model` (`OFF`, `KICK`, `SNARE`, `HAT`, `GRAIN`, `SWARM`,
  `SPEECH`, `NOISE`, `PARTICLE`), `.pitch`, `.harmonics`, `.timbre`,
  `.morph`, `.aux`, `.level`.
- [6.E] Patchs `grosse-caisse`, `caisse-claire`, `charley`, `grains`,
  `essaim`, `parole`, `souffle`, `poussiere` ; cas `P. *` du banc.

## [0.18.0] - 2026-12-23

### Ajouté

- [6.D] Résonateur par voix, après les filtres : le résonateur modal de
  Rings (Mutable Instruments, licence MIT), repris tel quel dans
  `third_party/mutable/`. Réglages `resonator.type` (`OFF`, `MODAL`),
  `.pitch`, `.structure`, `.brightness`, `.damping`, `.position`, `.mix`.
  La queue d'une voix sonne après la fin de sa note.
- [6.D] Patchs `corde`, `plaque`, `caisse` ; cas `Resonateur` du banc.

## [0.17.0] - 2026-12-23

### Ajouté

- [6.C] Traitements d'opérateur calculés par échantillon, dans les deux
  emplacements `proc1` / `proc2` : `FOLD` (repli en triangle, en sinus si
  `amount` est négatif), `PD` (distorsion de phase à cassure), `RESO`
  (table relue jusqu'à 16 fois par cycle sous une fenêtre), `DRIVE`
  (tanh, écrêtage si `amount` est négatif). La dose glisse sur le bloc.
- [6.C] Patchs `pli`, `cassure`, `resonance`, `grain` ; cas `FOLD + RESO`
  du banc.

## [0.16.0] - 2026-12-23

### Ajouté

- [6.B] Famille acide, le jeu : `voice.mode` (`POLY`, `MONO`, `LEGATO`)
  et `voice.glide` (0 à 2 s). En `MONO` et `LEGATO` une seule voix joue
  la dernière note enfoncée, et la relâcher rend la main à la précédente
  encore tenue. En `LEGATO`, une note liée glisse vers sa hauteur sans
  relancer les enveloppes ; une note détachée attaque normalement.
- [6.B] Accent : `accent.threshold` (vélocité, 100 / 127 par défaut) et
  `accent.amount` (0 à 1). Une note accentuée sonne plus fort (2 dB à 1),
  ouvre plus les deux filtres par l'enveloppe 1 (2 octaves à 1) et
  raccourcit la chute de cette enveloppe (au quart à 1).
- [6.B] Patch `slide` ; option `--acid` de `miss-tables-render` (4 mesures
  de doubles-croches avec accents et notes liées).

## [0.15.1] - 2026-12-23

### Corrigé

- [6.A] `FORMANT` vers le haut sonnait plus fort que le son d'origine à
  énergie égale (écoute du 2026-12-23) : niveau baissé de 3 dB à
  `amount` = 1, au prorata entre 0 et 1. Valeur confirmée à l'écoute
  (contre 2 et 4 dB).

## [0.15.0] - 2026-12-23

### Ajouté

- [6.A] Traitements d'opérateur : 2 emplacements en série par opérateur
  (`opN.proc1.type`, `opN.proc1.amount`, `opN.proc2.type`,
  `opN.proc2.amount`), `amount` de -1 à 1, modulable.
- [6.A] Famille spectrale : `STRETCH` (l'harmonique k va en k^e, e de
  0,5 à 2), `SMEAR` (phases tournées en (k - 1)², niveaux inchangés),
  `FORMANT` (enveloppe du spectre décalée d'une octave au plus). Ils
  agissent sur le spectre du cycle calculé par voix, aussi sur une
  table d'un seul cycle. `STRETCH` et `FORMANT` gardent l'énergie des
  harmoniques entendus.
- [6.A] Patchs `etirement`, `brouillage`, `decalage`. Banc : situation
  `2 trait.`. 6 tests de plus, 116 au total.

### Modifié

- [6.A] `Wavetable::morph` reçoit un espace de travail (`MorphWork`) et
  des options (`MorphOptions`) ; avec `opN.morph` en `MIX` et un
  traitement, le mélange des deux cycles se fait sur les spectres.

### Limites connues

- Écoute partielle (rendus hors ligne, x2) : mouvement pas trop
  granuleux, sauf peut-être `brouillage` ; note juste sous `STRETCH`.
- 4 opérateurs x 16 voix avec deux traitements modulés : 16,2 % du bloc
  en x2 et 33,7 % en x4 sur le Mac ; non mesuré sur le Pi 5.
- Avec un traitement, `opN.position` est relue par bloc, même en `MIX`.

## [0.14.0] - 2026-12-23

### Ajouté

- [5.C] Liste de formes par opérateur : `"wavelists"` dans le patch,
  de 1 à 8 emplacements par opérateur, chacun citant une table et un
  cycle (`null` : emplacement vide, sauté). `opN.position` parcourt la
  liste, en morphing spectral ou en mélange selon `opN.morph`. La liste
  l'emporte sur `opN.table`.
- [5.C] Patch `formes`. 3 tests de plus, 110 au total.

### Limites connues

- Écouté sur `formes` (rendu hors ligne, x2) : formes reconnaissables ;
  en `MIX` le niveau baisse un peu entre deux formes, pas en `SPEC`.
- La liste ne se règle pas en jeu : elle est lue au chargement du patch.

## [0.13.0] - 2026-12-23

### Ajouté

- [5.B] Morphing spectral entre deux cycles d'une table, calculé en
  direct par voix : amplitude de chaque harmonique interpolée en ligne
  droite, phase par le plus court chemin, une transformée inverse par
  opérateur et par bloc quand la position a bougé, fondu de l'ancien
  cycle au nouveau sur le bloc.
- [5.B] Réglage `opN.morph` : `SPEC` (morphing spectral, par défaut) ou
  `MIX` (mélange simple de la 5.A).
- [5.B] Banc : situations `64 c. MIX`, `64 c. SPEC`, `SPEC balaye`.
  6 tests de plus, 107 au total.

### Modifié

- [5.B] Les patchs `balayage`, `largeur`, `repli` et `formant` sonnent
  en morphing spectral (valeur par défaut de `opN.morph`).

### Limites connues

- Écouté sur `largeur` seulement (rendu hors ligne, x2) : `SPEC` plus
  riche que `MIX`, sans zézaiement au balayage.
- En `SPEC`, une route d'un LFO en bande audio vers `opN.position` est
  lue une fois par bloc et non par échantillon.
- Coût d'une position promenée, 16 voix et 4 opérateurs : 12,4 % du bloc
  en x2 et 24,1 % en x4 sur le Mac ; non mesuré sur le Pi 5.

## [0.12.0] - 2026-12-23

### Ajouté

- [5.A] Tables à plusieurs cycles. 4 tables d'usine de 64 cycles,
  chaque cycle ramené à une crête de 1 : `harmo` (du sinus à
  64 harmoniques), `pwm` (largeur de 50 % à 3 %), `fold` (sinus replié),
  `formant` (bosse d'harmoniques de 1 à 40).
- [5.A] Tables de fichier : un WAV de 1 à 256 cycles de
  2 048 échantillons (format Serum / Vital ; PCM 16, 24, 32 bits ou
  flottant 32 bits) posé dans `tables/` ou `tables/tiers/` se cite par
  son nom dans `opN.table`. `tables/tiers/` est ignoré par git.
- [5.A] `engine/TableBank` : banque de 256 tables au plus, lue sans
  verrou par le fil audio ; `TableError` pour un fichier refusé, repris
  en `PatchError` au chargement du patch.
- [5.A] Patchs `balayage`, `largeur`, `repli`, `formant`. Banc :
  situation `64 cycles`. 7 tests de plus, 101 au total.

### Modifié

- [5.A] Les tables d'usine se calculent à la construction du synthé, et
  non plus à la première note.
- [5.A] `parsePatch` reçoit le dossier des tables ; `loadPatchFile` lit
  `tables/` à côté du dossier du patch.
- Documentation : MANUEL.md reçoit la partie « Comprendre le moteur »
  (lecture d'une table et copies par octave, opérateur, matrice,
  modulation, passage de 4 opérateurs à 16 voix). Passages périmés
  corrigés : MIDI entendu par l'app (MANUEL.md, partie 5), état du
  projet (README.md).

### Limites connues

- Jamais écouté.
- Entre deux cycles, mélange simple ; le morphing spectral est la 5.B.
- Une table de fichier lue n'est pas relue avant le lancement suivant.
- `opN.table` n'a pas de numéro stable au-delà des tables d'usine.

## [0.11.0] - 2026-12-23

### Ajouté

- [4.C] Types de filtre hors Hydrasynth, tous de `sst-filters` :
  `LP Diode24`, `LP Diode12` (diode ladder), `Comb +`, `Comb -`
  (peignes : `cutoff` = hauteur, `res` = réinjection, `morph` de parts
  égales à retardé seul), `S&H` (échantillonneur-bloqueur, `cutoff` =
  cadence), `LP CWarp`, `BP CWarp`, `LP RWarp`, `BP RWarp` (2 étages
  tanh), `AP` (passe-tout).
- [4.C] Une ligne à retard de 2 048 échantillons par voie pour les
  peignes, allouée à la construction (environ 530 ko en tout).
- [4.C] Banc : 5 situations de plus. Patchs `acide` et `peigne`.
  4 tests de plus, 94 au total.

### Limites connues

- Jamais écouté. Warps, `S&H` et `AP` sans patch d'écoute.
- Diode ladder : coupe plus bas que le cutoff demandé (-17,8 dB à 500 Hz
  pour 1 kHz, sans résonance), laissé tel quel.
- Peignes : note la plus grave 23 Hz en x1, 47 Hz en x2, 94 Hz en x4.

## [0.10.0] - 2026-12-23

### Ajouté

- [4.B3] Type `LP Gate` : passe-bas 2 pôles dont le cutoff ouvre aussi
  le niveau (20 Hz : silence, 20 kHz : direct).
- [4.B3] Type `Vowel` : 3 formants en parallèle ; `filterN.morph`
  parcourt A, E, I, O, U ; `filterN.cutoff` sous son maximum descend les
  formants (jusqu'à 2 octaves) ; `filterN.res` les resserre.
- [4.B3] Banc : `F LP Gate`, `F Vowel`. Patchs `porte` et `voyelles`.
  2 tests de plus, 90 au total.

### Limites connues

- Jamais écouté. Niveau de `Vowel` bas, sans compensation ; courbe de
  niveau de `LP Gate` posée d'office.
- Un seul ordre de voyelles (l'Hydrasynth en a 8).

## [0.9.0] - 2026-12-23

### Ajouté

- [4.B2] Types `LP Stn12`, `BP Stn12`, `HP Stn12` : 2 pôles à zéro
  retard, boucle de résonance écrêtée, auto-oscillation bornée à
  résonance pleine.
- [4.B2] Banc : `F Stn LP`, `F Stn BP`, `F Stn HP`. Patch `steiner`.
  1 test de plus, 88 au total.

### Limites connues

- Jamais écouté. Le coeur est un état variable écrêté, pas le
  Sallen-Key du circuit Steiner-Parker (écart avec le cadrage, noté dans
  SPEC.md).

## [0.8.0] - 2026-12-23

### Ajouté

- [4.B1] Types de filtre `LP 1 Pole` (6 dB, sans résonance), `LP 8 Pole`
  (48 dB : deux Clean 24 dB SVF de `sst-filters` à la suite, résonance
  sur le second), `LP 3-Ler` (Legacy Ladder 18 dB de `sst-filters`) et
  `LP Ldr12` (ladder 4 pôles à zéro retard, sortie au 2e pôle, grave non
  compensé). `LP 1 Pole` et `LP Ldr12` sont écrits ici, à 4 voies.
- [4.B1] Banc : une situation par nouveau type. Patch `poles`. 2 tests
  de plus, 87 au total.

### Limites connues

- Jamais écouté : rendu hors ligne de `poles` seulement.
- `LP 3-Ler` porte le nom sans être le circuit Threeler (arbitré).
- `LP Ldr12` : réinjection et écrêteur posés sans écoute.
- App Mac non recompilée pour cette version.

## [0.7.0] - 2026-12-23

### Ajouté

- [4.A] **Deux filtres par voix**, en stéréo, en série ou en parallèle,
  calculés par `sst-filters` (Surge, GPL-3.0) par groupes de 4 voix
  (`engine/Filters`). Coefficients refaits une fois par bloc, glissés.
- [4.A] Paramètres `filterN.type`, `.cutoff` (Hz), `.res`, `.drive`,
  `.morph`, `.env` (enveloppe 1, câblée), `.key` (suivi de clavier,
  câblé), `filter.routing` (`SER`, `PAR`), `opN.filter2` (part de
  l'opérateur envoyée au filtre 2).
- [4.A] Types : `OFF` (défaut), `LP Ldr24`, `LP Fat12`, `LP Fat24`,
  `LP MS20`, `HP MS20`, `BP 3-Ler`, `HP 3-Ler`, `SVF LBH`, `SVF LNH`
  (état variable à morph).
- [4.A] Une route vers un paramètre en Hz compte en octaves.
- [4.A] Banc : une situation par type de filtre, et `Ldr24 + SVF`.
- [4.A] Patchs `filtre` et `deux-filtres`. 14 tests de plus, 85 au
  total.

### Modifié

- [4.A] La voix n'écrit plus dans le mélange : elle remet à la banque de
  filtres ses deux entrées et le gain de son ampli (`VoiceBus`). Un
  patch sans filtre rend le même fichier qu'en v0.6.0, au bit près
  (vérifié sur `stack` en x2).
- [4.A] Dépendances nouvelles, épinglées par commit : `sst-filters`,
  `sst-basic-blocks`, `simde`.

### Limites connues

- Écoutés en rendu hors ligne seulement (`filtre`, `deux-filtres`,
  jugés bons) ; jamais joués dans l'app. `LP Ldr24`, 3-Ler, `HP MS20`
  et `SVF LNH` n'ont pas de patch d'écoute.
- `LP 3-Ler` et `LP Ldr12` ne sont pas livrés (absents ou inexploitables
  dans `sst-filters`, voir SPEC.md) ; renvoyés à la 4.B.
- Drive et saturation des MS20 : réglages posés d'office, entendus
  seulement dans `filtre` (drive 0,3).
- `LP Fat12` / `LP Fat24` : cutoff plafonné à 9 kHz en x1.
- Changer `filterN.type` pendant une note remet les filtres à zéro
  (clic possible).
- App Mac recompilée, non lancée.

## [0.6.0] - 2026-12-23

### Ajouté

- [3.C] **LFO en bande audio.** Une route d'un LFO vers `voice.pitch`,
  `opN.ratio`, `opN.detune`, `opN.level`, `opN.position` ou `amp.level`
  est calculée à chaque échantillon dès que le LFO tourne à 20 Hz ou
  plus. En dessous, et pour toute autre destination, le calcul reste
  d'une valeur par bloc, glissée.
- [3.C] `Synth::setFastLfoHz` : seuil du calcul par échantillon (20 Hz
  d'usine, 0 = toujours).
- [3.C] Banc : situations `8 r. ech.`, `LFO hauteur`, `3 LFO audio`,
  `3 LFO bloc`.
- [3.C] Patchs `cloche`, `grogne`, `montee`. 6 tests de plus, 71 au
  total.

### Limites connues

- Écoutés en rendu hors ligne seulement (`cloche`, `montee`, `grogne`
  réglé à l'écoute) ; jamais joués dans l'app.
- `opN.position` suit le LFO à l'échantillon, mais reste sans effet
  audible : les 6 tables d'usine n'ont qu'un cycle.
- Un LFO vers la hauteur compte en demi-tons : la note monte un peu avec
  la profondeur (440 Hz devient 442,1 Hz à plus ou moins 2,4 demi-tons).
- Formes `square`, `ramp`, `saw` et `random` à vitesse audio : sans
  limitation de bande, le repliement est laissé au suréchantillonnage.
- Position de matrice, panoramique et autres destinations : toujours par
  bloc, donc en escalier sous un LFO rapide.

## [0.5.0] - 2026-12-23

### Ajouté

- [3.B] Modes de LFO `HLD` (valeur prise à la note et tenue), `ONE` (un
  cycle puis l'arrêt), `HLF` (un demi-cycle), en plus de `FRE` et `TRG`.
- [3.B] `lfoN.fade` : fondu bipolaire (positif sortant, négatif entrant),
  durée de fade² x 10 s. `lfoN.phase` : phase de départ.
- [3.B] Tempo : `Synth::setTempo`, mesuré par `host/Player` sur la clock
  MIDI (24 tops par noire), retour à 120 BPM après 2 s sans top.
  L'outil de rendu joue à 160 BPM.
- [3.B] Patchs `gate` et `rampe`. 7 tests de plus, 65 au total.

### Modifié

- [3.B] **Vitesse des LFO à la manière d'Elektron** : `lfoN.speed`
  (-64 à 63) x `lfoN.mult` (`BPM1` à `BPM2K` calés sur le tempo, `FIX1` à
  `FIX2K` sur la base fixe de 120 BPM) remplacent `lfoN.rate` en Hz.
  speed x mult = 128 donne un cycle par mesure. Le patch `breathe` est
  réécrit.

### Limites connues

- Écoutés en rendu hors ligne : `gate` (en place, sans clic), `rampe`
  (glissement par note et vibrato retardé conformes), `breathe` (difficile
  à juger). Clock MIDI jamais essayée avec un vrai
  émetteur. La règle « 128 = une mesure » est celle du manuel Elektron
  de mémoire : à vérifier sur la DT2.
- Au-dessus de quelques dizaines de Hz (multiplicateurs élevés), le LFO
  est calculé une fois par bloc et sonne en escalier : c'est l'objet de
  la 3.C.
- Pas de `SLEW` pour la forme `random`.

## [0.4.0] - 2026-12-23

### Ajouté

- [3.A] **32 routes de modulation** par patch (`routes` dans le JSON) :
  source, destination, profondeur de -1 à 1. Une route ajoute
  profondeur x source x plage du paramètre. La profondeur est un
  paramètre (`routeN.depth`) : une route peut régler celle d'une autre.
- [3.A] Sources, toutes par voix : 3 enveloppes libres ADSR (`env1` à
  `env3`), 4 LFO (`lfo1` à `lfo4` ; formes sine, triangle, ramp, saw,
  square, random ; modes `FRE` et `TRG`), enveloppes des opérateurs et de
  l'ampli, vélocité, pression, suivi de clavier, molettes, 8 macros.
- [3.A] Paramètre `voice.pitch` (-24 à +24 demi-tons).
- [3.A] La position de matrice est lue par voix ; niveaux, panoramiques
  et gain glissent sur le bloc.
- [3.A] MIDI : pression par note et de canal, molette de modulation
  (CC 1), molette de hauteur.
- [3.A] Patchs `breathe` et `pluck` ; situation « 8 routes » au banc.
- [3.A] MANUEL.md, partie « Modulation ». 10 tests de plus, 58 au total.

### Modifié

- [3.A] `Voice::start` prend le patch ; `Voice::process` fait un bloc
  complet (modulation, puis rendu). Un paramètre à choix cite ses valeurs
  par leur nom dans la table des paramètres.
- [3.A] Charge de base en hausse d'environ un quart (16 voix, `STACK FB`,
  x2 : 40 µs avant, 51 µs après), due aux glissements par échantillon et
  à la matrice par voix. Les routes elles-mêmes ne se mesurent pas.

### Limites connues

- Écoutés en rendu hors ligne : `breathe` (bon), `pluck` (chute plutôt
  lisse). Molette et pression jamais essayées au contrôleur. Posé sans
  arbitrage : calcul une
  fois par bloc (1,33 ms), plage du LFO 0,02 à 150 Hz, suivi de clavier
  centré sur la note 60 et plein à 4 octaves, noms des sources.
- Les macros n'ont pas encore de commande MIDI (table NRPN à écrire) :
  elles se règlent dans le patch.
- La molette de hauteur ne fait rien sans route.

## [0.3.0] - 2026-12-23

### Ajouté

- [2] Cases **anneau** calculées : fondu du direct vers « cible x source »
  (`cible x ((1 - d) + d x source)`). Sur la diagonale, l'opérateur est
  multiplié par lui-même et un passe-haut à 20 Hz retire la tension
  continue.
- [2] Cases **sync** calculées : à chaque cycle de la source, la phase de
  la cible est ramenée vers zéro d'une fraction égale à la profondeur
  (1 = hard sync), à la fraction d'échantillon près. Sans effet sur la
  diagonale.
- [2] Préréglages de matrice `RING` et `HYDRA` : les 8 préréglages
  d'usine existent.
- [2] Paramètre `opN.phase` : `RESET` (défaut) ou `FREE`.
- [2] Patchs `ring`, `sync` et `hydra` ; situation `HYDRA` au banc.
- [2] MANUEL.md : types de case, phase à la note, « Quoi écouter ».
  7 tests de plus, 48 au total.

### Limites connues

- Écoutés en rendu hors ligne : `ring` (utilisable), `sync` (glissement
  sans marche), `hydra` (saturait un peu sur l'accord, `amp.level` baissé
  à 0,5, à réécouter). Jamais écoutés : anneau sur la diagonale,
  `opN.phase` en `FREE`.
- Le sync n'est pas limité en bande : son repliement est laissé au
  suréchantillonnage (x2 ou x4).

## [0.2.0] - 2026-12-23

### Ajouté

- [1.B] App Mac `miss-tables` (JUCE 9.0.6, option `MISSTABLES_BUILD_APP`) :
  sortie audio courante du Mac à 48 kHz, notes par le port MIDI virtuel
  `miss-tables`, par les entrées cochées dans `Audio / MIDI...` ou par le
  clavier de la fenêtre. Patch donné au lancement, sinon le dernier
  chargé ; boutons `Patch...` et `Reload` ; choix x1 / x2 / x4 ;
  voix actives, charge moyenne et pire bloc à l'écran.
- [1.B] `host/Player` (sans JUCE) : note on, note off, CC 120 / 123, tous
  canaux ; file sans verrou de `../libs/host/` ; rendu par tranches de 64
  au plus, chaque note posée à sa place dans le bloc de la carte (retard
  constant d'un bloc). 6 tests, 41 au total.
- [1.B] MANUEL.md, partie 5 « Jouer le synthé sur le Mac ».

### Modifié

- [0] Le projet prend `../libs/` par `add_subdirectory` (file sans verrou).

### Limites connues

- L'app a été lancée (elle démarre, charge un patch, ouvre son port MIDI),
  mais **aucune note n'a été jouée ni écoutée**.
- Pitch bend, molette, pression et clock ignorés. Un seul canal logique :
  tous les canaux MIDI jouent la même partie.
- Carte à une autre fréquence que 48 kHz : pas de conversion, alerte à
  l'écran.
- Posé sans arbitrage : x2 au lancement de l'app, clavier dans la fenêtre,
  bouton `Reload`, aucune entrée MIDI matérielle cochée au départ.

## [0.1.0] - 2026-12-23

### Ajouté

- [1.A] Moteur hors ligne : une partie, réservoir de 16 voix, 4 opérateurs
  à table par voix, matrice 4 x 4 en modulation de phase calculée
  échantillon par échantillon (cycles et réinjection admis), enveloppe de
  niveau par opérateur et enveloppe d'ampli.
- [1.A] Tables d'onde gardées en spectre, lues dans des copies limitées en
  bande (une par octave). Six tables d'usine : `sine`, `triangle`, `saw`,
  `square`, `sinesaw`, `skewsine`.
- [1.A] Liste de 8 emplacements de matrice, position de 1.0 à 8.0,
  emplacements vides sautés, changement de type par passage par zéro.
  Préréglages `PARA`, `STACK`, `STACK FB`, `2 X 2`, `3 > 1`, `2 > 1 + 1`.
- [1.A] Paramètres déclarés par nom (46 paramètres) et patch JSON
  (`patches/para.json`, `stack.json`, `glide.json`), erreurs levées en
  `PatchError`.
- [1.A] Suréchantillonnage x1, x2 ou x4 du bloc opérateurs + matrice.
- [1.A] `miss-tables-bench` (banc de charge) et `miss-tables-render`
  (rendu WAV d'un patch).
- [1.A] MANUEL.md, première partie.

### Limites connues

- Les cases de type sync et anneau sont lues dans les patchs mais muettes ;
  `RING` et `HYDRA` ne sont pas dans les préréglages.
- Le plancher de 4 voix par partie n'a pas d'objet avec une seule partie.
- La phase des opérateurs repart de zéro à chaque note (réglage à venir).
- Rien n'a été écouté : les profondeurs d'usine (0,5 ; réinjection 0,4),
  l'indice de modulation maximal (2 cycles) et la marge de sortie (0,25)
  sont posés sans écoute.
