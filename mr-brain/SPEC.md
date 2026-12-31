---
tags: [projet, spec, maschine, digitakt]
statut: draft
cree: 2026-11-09
---

# SPEC — mr-brain : la Maschine MK2 comme cerveau de jeu devant la Digitakt II

Ce document décrit l'outil : ce qu'il fait aujourd'hui (v0.67.0) et la
cible. Chaque section porte un des trois statuts :

- **en service** : codé et essayé sur la MK2 et la DT2 ;
- **à essayer** : codé, tests verts, jamais joué ou pas encore validé à
  l'essai ;
- **cible** : cadré, non codé.

Ce qui n'est pas de la description vit ailleurs :

- [ARBITRAGES.md](ARBITRAGES.md) : les cadrages slice par slice, les
  décisions datées, ce qui a été posé en codant sans confirmation, les
  mesures et les retours d'essai. Les titres de l'ancienne spec y sont
  gardés mot pour mot : un renvoi « SPEC.md § Slice 33 » ou « SPEC,
  question 15 » du code, du CHANGELOG ou d'un autre projet se lit là.
- [SEQUENCEUR.md](SEQUENCEUR.md) : le mode `ASEQ`, qui y est décrit en
  entier et y fait foi.
- [README.md](README.md) : installer, lancer, tester.
- [CHANGELOG.md](CHANGELOG.md) : ce que chaque version a livré.
- [manual/](manual/_index.md) : le manuel utilisateur (ce qui est codé),
  une note par thème.
- `miss-track/SPEC.md` et `miss-tables/SPEC.md` : les tables de messages
  des deux projets voisins, que `mr-brain` consomme sans les redéfinir.

## En une phrase

Un Raspberry Pi, sans Mac ni logiciel Native Instruments, lit la Maschine
MK2 en HID brut (pads, boutons, encodeurs) et pilote ses LED et ses deux
écrans. Il se cale sur l'horloge MIDI de la Digitakt II et lui envoie des
notes quantizées, du note repeat, des arpèges, des séquences et des CC.
Il affiche le pattern, les mutes, le tempo et la position dans la phrase
de 32 ou 64 mesures.

```
Maschine MK2 --USB HID--> Raspberry Pi (mr-brain) --USB MIDI--> Digitakt II
   pads, boutons,          horloge suivie, quantize,     notes, CC, pitch bend,
   encodeurs               repeat, arpège, séquenceur,   aftertouch
   <-- LED, 2 écrans       boucle de gestes, écrans  <-- clock 24 ppqn, Start/Stop,
                                  |        ^             Program Change, CC, mutes
                                  |        | git (à la maison, au démarrage)
                                  |   mr-brain/projects/*.yaml
                                  |
                                  +--MIDI (port virtuel, sur le Mac)--> miss-tables
                                     relais de la DT2 : clock, tracks MIDI 13 et 14, Program Change
```

Exemple : DT2 lancée à 160 BPM sur le pattern B03. La MK2 affiche `B03`,
la banque `B-FLATIRON` et sa tonalité, la mesure `10 / 32`. Un pad frappé
un peu avant le temps part sur le temps. PAD MODE passe les
pads en clavier dans la gamme de la banque ; PATTERN les arpège ; la DT2 en LIVE
REC garde les notes en trigs et les mouvements d'encodeurs en p-locks.

Le même code tourne sur le Mac (prototypage, travail) et sur le Pi
(live).

## Principes

1. **La DT2 mène.** Elle est maître de l'horloge et du transport ; PLAY
   et REC de la MK2 n'envoient ni Start ni Stop. Les patterns se changent
   sur la DT2, le Pi suit ses Program Change.
2. **La MK2 est la seule interface.** Ni écran, ni clavier, ni front web,
   ni Wi-Fi sur scène. Le réseau ne sert qu'à la maison (git, SSH).
3. **Un seul mode de jeu.** Pas de bascule live / design : les pads
   changent de rôle (`KEYS`, `SEQ`, `ARPG`, `ASEQ`, synthé : un seul
   à la fois depuis la 36.A), le reste garde le même comportement.
4. **La DT2 ne reçoit que du MIDI ordinaire.** Notes, CC, pitch bend,
   aftertouch de canal : tout ce que joue le Pi s'entend et s'enregistre
   en LIVE REC comme une frappe ou un bouton tourné. Ce qui compte est
   figé dans la DT2 ; ce que le Pi tient en mémoire (boucle de gestes)
   est un brouillon.
5. **Le Pi ne sait de la DT2 que ce qu'elle envoie** : clock, transport,
   Program Change, CC des boutons et des mutes joués. Ni noms de samples,
   ni valeurs au chargement d'un pattern, ni track active, ni état du
   LIVE REC.
6. **Un hub par donnée.** Les banques d'un set viennent de sa doctrine
   (front matter `mrbrain:`) et de son `library/lives/<set>.json` ; le
   fichier projet est généré, jamais édité à la main. Matériel,
   dispositions et pages d'encodeurs : `config/default.yaml`.
7. **Paquet autonome.** Aucun import depuis `music/scripts/` : le Pi ne
   déploie que `mr-brain/`. Il ne pousse jamais (clé de déploiement en
   lecture seule).
8. **Moteur pur.** Le moteur ne connaît ni HID ni MIDI : il reçoit des
   événements horodatés et rend des messages datés. Il se teste sans
   matériel, avec une horloge simulée.
9. **Un bouton sans rôle a sa LED éteinte ; tout geste à risque passe
   par SHIFT.**

Hors périmètre : front web ou mobile ; édition de la config ou des
motifs depuis le Pi ; microcontrôleur ; sampling et navigateur de
samples ; MK3, Mikro, Maschine+ ; simulation de la DT2 ; aftertouch
polyphonique.

## État en un coup d'œil

| En service | À essayer | Cible |
|---|---|---|
| pads au clavier, vélocité, aftertouch | boucle de gestes (REC), slice 22 | mode ACID V (23) |
| horloge suivie, quantize, swing, note repeat | journal de session (25.A) | menu des réglages (24) |
| compteur de phrases, banques suivies par Program Change | façade `trackz` avec l'app `miss-track` (28) | audio et rapport de session (25.B à 25.D) |
| encodeurs en CC sur deux pages, valeurs apprises de la DT2, mutes, SOLO | fenêtre `--sim` et clock interne `--synth` (32) | départ d'effet par track (26, non arbitré) |
| arpégiateur `ARPG` : motifs, accords, progressions, renversements, 16 presets | relais des tracks MIDI 13 et 14 vers `miss-tables` (34.A) | grille de pas, mode `STEP` (27) |
| projets, sélection, session, synchro Mac / Pi | séquenceur `ASEQ` (30.A à 30.G, 30.I) | dessin des écrans hors de la boucle (29) |
| service du Pi, retour arrière, extinction depuis la MK2 | | pression des doigts dans l'arpège (31) |
| | mode synthé au bouton SCENE (35.A, 36.A, 36.C), choix du patch à BROWSE (34.E), transition `miss-track` sous SHIFT (35.B, 35.C) | dessins animés d'`ASEQ` (30.H) |
| | modes exclusifs (36.A), SOLO temporaire (36.B) | SHIFT + pad = cellule de la matrice du synthé (36.D) |

Tests : 517 verts à la v0.85.0, sans matériel.

## Matériel et réglages de la DT2 (en service)

- **Pi** : Raspberry Pi 3 Model B, Raspberry Pi OS Trixie Lite 64 bits
  (Python 3.13), hôte `mk-brain.local`, utilisateur `pi`, SSH par clé.
- **MK2** : `17cc:1140`, interface HID 2. Sur le Mac, à brancher en
  direct (pas sur un hub USB 2.0 non alimenté) ; les agents NI peuvent
  tourner. Sous Linux, backend hidraw imposé, et l'état des boutons et
  des encodeurs est lu par GET_REPORT après chaque lecture (la MK2 ne
  l'y envoie pas par interruption).
- **Langage et bibliothèques** : Python 3.12 ou plus, `mido` +
  `python-rtmidi`, `hidapi`, Pillow, Pydantic ; `pygame-ce` dans l'extra
  `sim` (pas sur le Pi).

Réglages requis sur la DT2 (fiche
`digitakt/kb/fiches/2-patterns/02-midi-config.md`) :

| Menu | Réglage | Pourquoi |
|---|---|---|
| USB CONFIG | USB MIDI | en `USB AUDIO/MIDI`, `INT TO MAIN` = `AUTO` coupe le main dès que l'hôte ouvre le flux audio |
| PORT CONFIG | `INPUT FROM` et `OUTPUT TO` = USB | |
| PORT CONFIG | `OUTPUT CH` = TRACK CH | un bouton tourné sur la DT2 sort sur le canal de sa track : la MK2 sélectionne cette track |
| PORT CONFIG | `ENCODER DEST` et `MUTE DEST` = INT + EXT | le Pi apprend les valeurs et les mutes joués sur la machine |
| SYNC | `CLOCK SEND`, `TRANSPORT SEND`, `PRG CH SEND`, `PRG CH RECEIVE` = on | horloge, transport, suivi des patterns |
| PORT CONFIG | `RECEIVE NOTES`, `RECEIVE CC/NRPN` = on | |
| CHANNELS | `TRACK n CHANNEL` = n | une track = un canal |
| CHANNELS | `AUTO CHANNEL` = 16 (`midi.auto_channel`) | sur un canal partagé l'AUTO CHANNEL l'emporte : seule la track 16 perd son canal propre |
| CHANNELS | `PROGRAM CHG IN CH` et `OUT CH` = 10 (`midi.program_channel`) | les deux se règlent à part |
| CHANNELS | `FX CONTROL CH` = 9 (`midi.fx_channel`) | encodeur `FBK` |

Elektron Transfer fermé : ouvert, il fait perdre la moitié des clocks
USB (alerte `TRANSFER OPEN?` à l'écran).

Conséquences de l'AUTO CHANNEL à 16 : la track 16 n'a ni faders ni mute
depuis la MK2 ; le pad 16 du kit et SELECT + pad 16 visent la track
active de la DT2.

## Architecture (en service)

| Fil | Rôle |
|---|---|
| Boucle de jeu (fil principal) | lit la surface (MK2 ou fenêtre), passe les événements au moteur, fait avancer le moteur, pose les LED, redessine les écrans au plus toutes les 50 ms et seulement si l'image change, relaie la clock vers le synthé |
| Callback MIDI (rtmidi) | horodate chaque tick avec `time.perf_counter_ns()`, range clock, transport, Program Change et CC dans une file |
| Ordonnanceur | envoie chaque message planifié à son instant cible : attentes découpées en tranches de 2 ms, puis 2 ms d'attente active qui cède le GIL |
| Journal | écrit les événements de session derrière une file, vidée sur la carte toutes les 2 s |

- **Moteur** (`engine.py`) : seul propriétaire de l'état, sans verrou.
  Il reçoit `PadEvent`, `ButtonEvent`, `EncoderEvent`, ticks, Start, Stop
  et Program Change, et rend des messages datés ; `Engine.leds()` rend
  l'état des LED, `render.left` et `render.right` deux images de
  256 × 64.
- **Surface** (`surface.py`) : la boucle ne parle qu'à une interface
  (lire les événements, poser les LED, montrer une image par écran,
  fermer). La MK2 réelle en est une réalisation, la fenêtre `--sim` une
  autre.
- **Routage des sorties** (`midi_io.Router`) : chaque message dit où il
  va. Tracks 1 à 16 : DT2, canal = numéro de track. Vers le port
  `miss-tables` : ce que la DT2 émet et qu'on lui recopie (34.A).
- **Limite connue** : le dessin se fait dans la boucle de jeu. Sur le
  Pi 3B il prend environ 10,5 ms toutes les 50 ms, pendant lesquelles la
  MK2 n'est pas lue : une frappe sur cinq attend, jusqu'à 10 ms. Cible :
  slice 29.

Mesures de référence (détail dans ARBITRAGES.md, « Constats horloge » et
« Slice 29 ») : envoi contre cible 0,17 ms rms sur le Mac ; sur le Pi,
gigue d'envoi 0,6 ms en moyenne, 1,05 ms au pire, 32,5 % d'un cœur.

## Lancement, projets et état local

### Commandes (en service)

| Commande | Effet |
|---|---|
| `mr-brain play` | le jeu : MK2 + DT2 ; ouvre la sélection de projet |
| `play --project <fichier>` | charge un projet sans passer par la sélection |
| `play --dry-run` | sans DT2 : notes affichées seulement |
| `play --port <nom>` | DT2 sur un autre port MIDI que `midi.port_hint` ; `--port "Maschine Controller MK2"` : DT2 branchée aux prises DIN de la MK2, sur le Mac seulement (à essayer) |
| `play --sim` | fenêtre et clavier du Mac à la place de la MK2 (à essayer) |
| `play --synth [--bpm N]` | sans DT2 : clock interne, tout sort vers `miss-tables` (à essayer) |
| `play --synth --port <nom>` | DT2 gardée sur ce port (clock, kit, CC), les notes des canaux 13 et 14 vont droit à `miss-tables` sans passer par elle (à essayer) |
| `play --random` | `ASEQ` à deux voix dès le lancement, ligne et seconde voix tirées au hasard (à essayer) |
| `play --show-speed`, `--raw-per-step N` | réglage de la course des encodeurs |
| `mr-brain convert <doctrine>` | doctrine du set → `projects/<set>.yaml` (sur le Mac) |
| `mr-brain clock [--bench-note N]` | horloge de la DT2, BPM, gigue ; banc d'envoi |
| `mr-brain trackz [--show]` | façade MK2 de l'app `miss-track` |
| `mr-brain list`, `mr-brain spike` | interfaces HID de la MK2 ; mire, LED, décodage |

### Démarrage et sélection de projet (en service)

1. Dès que la MK2 répond, les deux écrans montrent l'accueil `MK BRAIN`
   et la version, 2,5 s (`play.splash_ms`) ou jusqu'au premier appui. Le
   jeu tourne déjà dessous.
2. **Sélection** : l'encodeur maître fait défiler `projects/*.yaml` (nom,
   date du dernier commit, nombre de banques), son appui charge. Le
   dernier projet joué (`state/last_project`) est présélectionné : un
   appui suffit. Un fichier invalide reste listé, marqué `!`, et ne se
   charge pas. Le statut de synchro du Pi s'affiche en haut à droite.
3. **SHIFT + BROWSE** rouvre la sélection, transport arrêté seulement ;
   un Start la referme sur le projet en cours. Les pads restent jouables.
4. **REC à cet écran** arme le journal de session du projet choisi (cf.
   Journal de session).

### Projet : de la doctrine au fichier (en service)

| Donnée | Hub |
|---|---|
| Samples par banque | `library/lives/<set>.json` |
| Fiche de chaque banque : titre, description, tempo, tonique, mode, longueur de phrase | front matter `mrbrain:` de `digitakt/doctrine-dt2-<set>.md` |
| Matériel, dispositions, pages d'encodeurs, motifs, presets | `mr-brain/config/default.yaml` |
| Projet prêt à jouer | `mr-brain/projects/<set>.yaml`, généré |

```yaml
mrbrain:
  live: library/lives/solaris.json   # relatif à la racine du vault
  defaults: {phrase: 32}
  banks:
    D-TRIBE:
      title: Tribe
      desc: Percussive et bruitée, kickbass à longue queue, phrygien
      tempo: 152
      tonique: A#
      mode: phrygien
      phrase: 64
```

- **Fiche obligatoire** : `title`, `desc`, `tempo`, `tonique`, `mode`.
  Modes acceptés : `eolien`, `phrygien`, `dorien`, `mineur-harmonique`,
  `phrygien-dominant`, `penta-mineure`, `chromatique`. Une clé inconnue
  est refusée.
- **Facultatif** : `phrase` (32 ou 64), `synth` (tracks de la banque
  qui jouent `miss-tables`, `[13]`, `[14]` ou `[13, 14]` ; absent :
  aucune, 34.C).
- **Déduit, jamais saisi** : notes de la gamme, rôle de chaque note,
  couleurs des pads.
- **`convert`** recoupe le front matter avec `keys` et `tempos` du JSON
  et lève `ProjectError` (avec `doctrine:ligne`) s'ils divergent ; le
  front matter fait foi. Sortie rejouable, en-tête « GÉNÉRÉ » ; un test
  échoue si `projects/solaris.yaml` est périmé. Le commit se fait à la
  main.
- **Cible, non lue aujourd'hui** : `quantize`, `swing`, `intro`,
  `paliers` de tempo et longueurs de `patterns` par banque ; durées de
  section (`duree`) pour le rapport de session.

### Session (en service)

Par projet, dans `state/session-<projet>.json` : banque courante,
disposition et octave du clavier, dernier Program Change reçu, track
sélectionnée, page et valeurs des faders, mutes,
division, réglages de l'arpège, séquence et seconde voix d'`ASEQ`,
coupures des parties du synthé.

- Sauvée au plus toutes les 2 s si elle a changé, et à l'arrêt ; écriture
  atomique.
- Reprise au chargement **sans rien envoyer à la DT2** : faders hors
  prise (jauge en pointillé), mutes à l'affichage seulement.
- Fichier illisible ou valeur hors bornes : session neuve, sans erreur.
  Les sessions d'avant le mode unique se relisent.

Autres fichiers de `state/` (ignoré par git) : `arp-presets.json`
(presets sauvés depuis la MK2, communs aux projets),
`aseq-<projet>.json` (banque de séquences), `rec-sessions.json` et
`sessions/` (journal), `last_project`, `last_good`, `fails`,
`sync-base.json`.

### Synchro Mac / Pi (en service)

Le Mac sert à travailler, le Pi au live. `play` lancé sur le Mac échange
avec le Pi par SSH (`pi.host`), au lancement avant de lire la session et
à l'arrêt après l'avoir écrite.

- Ce qui voyage : `session-<projet>.json`, `aseq-<projet>.json`,
  `arp-presets.json`. Rien d'autre de `state/`.
- Fichier entier, sans fusion. Le côté qui a changé depuis la dernière
  synchro est copié vers l'autre ; le changement se lit aux empreintes
  gardées sur le Mac (`state/sync-base.json`), pas aux dates. Modifié des
  deux côtés : le plus récent gagne (à dates égales, le Mac), la ligne
  affichée le dit.
- Le service du Pi est arrêté le temps de l'échange, puis relancé.
- Pi injoignable : `play` démarre sans synchro après `pi.timeout_s`
  (3 s).

### Service du Pi et retour arrière (en service)

Fichiers dans `deploy/` : `mk-brain.service`, `sync.sh`, `run.sh`,
`stopped.sh`, `mk-brain-pull.service`, `pull.sh`, `99-mk-brain.rules`.
Le Pi clone `oalam/musiclib` en partiel (dossier `mr-brain/` seul).

1. **Lancement sans attendre le réseau** : `mk-brain.service` lance la
   copie locale tout de suite.
2. **Mise à jour à l'arrivée du réseau** (`mk-brain-pull.service`,
   oneshot) : `git pull --ff-only` limité à 30 s ; si `mr-brain/` a
   changé, `pip install -e .` quand `pyproject.toml` a bougé, puis une
   relance du service. Sans réseau, rien. Statut affiché à la sélection :
   `sync a1b2c3d`, `offline 2026-11-08` ou `back a1b2c3d`.
3. **Preuve de démarrage** : dès que la boucle tourne, `play` écrit le
   commit courant dans `state/last_good` et remet `state/fails` à zéro.
4. **Échec** : `stopped.sh` incrémente `fails` après chaque arrêt en
   erreur, systemd relance au bout de 3 s. À 2 échecs ou plus, si le
   code diffère de `last_good`, `sync.sh` y revient (`git reset --hard`).
5. **Matériel absent** (MK2 invisible ou pas de port DT2) : sortie avec
   le code 3 (`boot.EXIT_NO_HARDWARE`), qui ne compte pas comme un échec.
   Le service attend le branchement, sans retour arrière.
6. **Arrêt propre** : `SIGTERM` et Ctrl-C lèvent un drapeau que la boucle
   lit ; session sauvée, LED et écrans éteints.
7. **Extinction depuis la MK2** : SHIFT + ERASE tenus 2 s, sous le
   service du Pi seulement. `POWER OFF: hold 2 s`, relâcher avant
   annule ; puis `POWER OFF` / `unplug in 15 s` et
   `sudo systemctl poweroff`.

Couper le courant sans extinction reste le cas de la scène : une coupure
perd au plus 2 s de session.

## Horloge, quantize, repeat (en service)

### Horloge

- 24 ticks par noire, 6 par double croche, 96 par mesure en 4/4.
- Durée de tick = pente de la régression linéaire sur les 24 derniers
  ticks. Un envoi prévu au pas k part à l'instant que cette droite donne
  pour ce tick, pas au tick reçu : la gigue USB (± 1 ms) n'est pas
  recopiée.
- Tempo affiché : lissé par régression sur 96 ticks, soit une mesure
  (`ClockTracker.bpm_smooth`), arrondi à 0,1.
- Clocks sans Start (la DT2 en envoie à l'arrêt) : tempo affiché, aucune
  note planifiée, compteur figé.
- **Transport arrêté** : ni repeat, ni arpège, ni séquence ; les pads
  jouent directement.

### Quantize et swing

- **GRID** fait défiler `off` → `1/16` → `1/8` (LED allumée si active) ;
  valeur de départ `play.quantize`. Une seule quantize, globale.
- **Règle « nearest »** : une frappe dans la première moitié du pas
  (3 ticks en 1/16, 6 en 1/8) part tout de suite ; sinon au pas suivant.
  L'instant pris est celui de la frappe. Retard maximum d'une double
  croche : 60 / 143 / 4 = 0,105 s à 143 BPM.
- **Avant un LIVE REC** : couper la quantize du Pi (GRID → off), la DT2
  quantize l'enregistrement.
- **Swing** : SWING + encodeur maître, 50 à 75 %, à caler à la main sur
  celui de la DT2, qui ne le transmet pas.

### Note repeat

- **NOTE REPEAT tenu + pad** : répétition calée sur la grille d'horloge.
  Premier coup sur la division la plus proche, puis un coup par
  division ; durée d'un coup = moitié de la division. **SHIFT + NOTE
  REPEAT** verrouille le repeat.
- **Division** (1/4, 1/8, 1/8T, 1/16, 1/16T,
  1/32, 1/32T, 1/64) : NOTE REPEAT tenu, l'encodeur maître la règle, bornée
  aux deux bouts ; les 8 valeurs s'affichent en haut des deux écrans, la
  choisie inversée. Sinon, entrée `DIV` du menu. La même division sert
  au repeat, à l'arpège et à `ASEQ`.
- Vélocité de chaque coup = pression courante du pad. Chaque coup part
  sur le canal de son pad. Pas d'aftertouch pendant le repeat.

## Pads (en service)

### Modes (36.A, à essayer)

Exemple : au lancement, `KEYS`. PATTERN : `ARPG`. SHIFT + PATTERN :
`ASEQ`. SCENE : le synthé. SHIFT + PAD MODE : `SEQ`. PAD MODE : retour
au clavier.

Un seul mode à la fois ; on en sort en entrant dans un autre.

| Mode | Entrée | Pads |
|---|---|---|
| `KEYS`, au lancement | PAD MODE | clavier de la track sélectionnée |
| `SEQ` | SHIFT + PAD MODE | les 16 pas d'une page de la séquence de la track, tenue par `miss-tables` |
| `ARPG` | PATTERN | clavier, les notes tenues sont arpégées |
| `ASEQ` | SHIFT + PATTERN | les 16 pas de la séquence |
| synthé (`SYN1`, `SYN2` à l'écran) | SCENE | clavier de la partie visée de `miss-tables` |

- **LED** : le bouton d'entrée du mode en cours est plein (PAD MODE en
  `KEYS` et `SEQ`, PATTERN en `ARPG` et `ASEQ`, SCENE au synthé), les
  autres faibles.
- **Ce qui joue reste en fond** (arbitré le 2026-12-28) : un arpège
  maintenu (NOTE REPEAT en `ARPG`) ou la séquence d'`ASEQ` continue de
  jouer quand on entre en `KEYS`, en `SEQ` ou au synthé. Les pads du
  nouveau mode n'y ajoutent pas de note. PATTERN clignote au temps tant
  qu'il y a un fond. Un arpège sans maintien s'arrête à la sortie.
- **Reprendre ou arrêter le fond** : PATTERN revient en `ARPG` avec les
  mêmes notes (la séquence s'arrête, l'arpège les joue), SHIFT +
  PATTERN en `ASEQ`. Pour tout arrêter : `ARPG`, puis NOTE REPEAT
  (maintien coupé).
- **En `ASEQ`**, PATTERN sans SHIFT : tenu, la config (`KEY`, `SCAL`,
  banque de séquences) ; bref (moins de 300 ms, sans réglage), passage
  en `ARPG`.
- **PAD MODE et SHIFT + PAD MODE** : arbitré le 2026-12-30 (40.A),
  PAD MODE reste `KEYS`, `SEQ` prend la place de `MPC`, retiré avec sa
  table `mpc` et son kit. `KEYS` est le mode du lancement (`play.mode`).
  Une track à machine SLICE se joue au clavier.
- **SELECT, MUTE et SOLO** ne sont pas des modes : ils ne valent que
  tenus.

### Mode `SEQ` (40.B, à essayer)

Exemple : track 5 sélectionnée, SHIFT + PAD MODE. Les 16 pads montrent
la page A de sa séquence, tenue par l'app `miss-tables` : pas 1 en haut
à gauche, une rangée par temps. Un appui sur le pad du pas 7 y pose un
trig, à la force de la frappe, sur la dernière note jouée sur la track.
GROUP B : la page B. SHIFT + GROUP C : la séquence fait 3 pages, soit
3 x 16 = 48 pas.

- **Le moteur est dans l'app** (`miss-tables`, slice 33) : `mr-brain`
  relaie les pads en SysEx (`remote.py` : `seq_press`, `seq_pressure`,
  `seq_release`, `seq_view`, `seq_length`) et lit l'état de la page
  (`seq_page`) pour les LED. Sans l'app, les pads restent éteints et un
  appui affiche `SEQ: NO SYNTH`.
- **Track** : celle qui est sélectionnée ; SELECT + pad en change, la
  page est redemandée. Les tracks 13 et 14 montrent les séquences des
  parties 1 et 2 du synthé.
- **Pad** : pas vide, un trig est posé ; pas posé, un appui de moins de
  250 ms le retire ; pad tenu, la pression monte dans `AT` (l'app garde
  la plus forte). La frappe part à la fin de la fenêtre de vélocité.
- **Note du trig** : la dernière partie des pads de la MK2 sur cette
  track (clavier `KEYS`, mode synthé, NAVIGATE tenu en `SEQ`) ; rien de
  joué : la tonique de la banque à l'octave du clavier (le pad 1 de
  `KEYS`).
- **LED des pads**, à la couleur de la track : trig plein, pas vide
  faible, au-delà de la longueur éteint, pas en lecture blanc.
- **GROUP A à H** : la page. LED pleine = page affichée, faible = page
  de la séquence, éteinte = au-delà de la longueur ; la page en lecture
  clignote en blanc au temps. **SHIFT + GROUP n** : la séquence s'arrête
  à la fin de la page n ; une page gagnée est la copie de la précédente,
  raccourcir n'efface rien.
- **Banque et recalage du compteur de phrases** (GROUP hors de `SEQ`) :
  inaccessibles tant qu'on est en `SEQ`.
- **NAVIGATE tenu** : les pads redeviennent le clavier, comme en `ASEQ`.
- **Boutons d'écran** (40.H, v0.97.0, à essayer), dans l'ordre des
  touches du Digitone :

  | Bouton | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
  |---|---|---|---|---|---|---|---|---|
  | Tracks 13 et 14 | `TRIG` | `SRC` | `FLTR` | `AMP` | `FX` | `MOD` | `OP` | `MTRX` |
  | Tracks de la DT2 | `TRIG` | | | | | | page 1 | page 2 |

  Bouton 1, appuis répétés : `TRIG1`, `TRIG2`, `SETUP`, puis retour aux
  pages de la track. Tracks 13 et 14 (40.J, v0.98.0) : pas de pages de
  track, `TRIG1` s'ouvre d'office et le bouton 1 tourne sur les trois
  pages. Boutons 2 à 8 : une zone de l'app sur la partie de
  la track, sans quitter `SEQ` ; appui répété : exemplaire ou module
  suivant de la zone ; `MOD` enchaîne `LFO 1` à `4`, `STEPS`, `MOD`,
  puis `ENV 1` à `3`. BROWSE ◀ ▶ : page de la zone. Tracks de la DT2 (40.I,
  v0.98.0, à essayer) : boutons 7 et 8 = les deux pages de CC de la
  track, boutons 2 à 6 sans effet (pages calquées sur la DT2
  reportées). LED : page ou zone
  ouverte pleine. Le menu GAMME / TRACK / QUANT / PHRASE / `DIV` n'est
  pas accessible par ses boutons en `SEQ`. SCENE referme tout.
- **Encodeurs et écrans** : ceux de la track (CC de la page), sauf
  page de l'app ouverte par un bouton d'écran : les écrans sont ceux de
  l'app et les encodeurs lui sont relayés. Page `TRIG1` ou `TRIG2`, pad
  de pas tenu : les encodeurs règlent ce pas ; sans pad tenu, les
  valeurs des prochains trigs de la track. `SETUP` : encodeur 5
  `LENGTH` (1 à 128 pas), encodeur 6 `SPEED`. Zone du synthé, pad de
  pas tenu : l'encodeur verrouille la case sur ce pas.
- **Accords** (40.H) : pad de pas tenu + NAVIGATE tenu + clavier. La
  première note frappée remplace celles du pas, les suivantes
  s'ajoutent, 4 au plus ; elles sonnent sur la track.
- **Fond** : les séquences jouent dans l'app, mode `SEQ` ou non.
- **Copier** (40.C, DUPLICATE tenu) : pad source puis pads cibles, un
  pas ; GROUP change alors de page, pour coller ailleurs. Sans pad :
  GROUP source puis GROUP cibles, une page (une cible au-delà de la
  longueur allonge la séquence). + SELECT + pad n : la séquence entière
  de la track sélectionnée vers la track n.
- **Vider** (40.C, ERASE) : tenu + pad, le pas ; tenu + GROUP, la
  page ; bref et seul, deux fois en moins de 3 s, tous les pas de la
  séquence (`SEQ CLEAR ? ERASE` au premier appui). La longueur reste.
- **Figer un `ARPG` ou une `ASEQ`** (40.C) : depuis ce mode, transport
  lancé, DUPLICATE + PAD MODE. Les 8 mesures qui suivent la prochaine
  barre sont déroulées et écrites dans la `SEQ` de la track jouée (une
  par track si la seconde voix joue), l'arpège s'arrête, on entre en
  `SEQ`. Une note va à la double croche la plus proche ; plusieurs
  notes sur un pas font un accord de 4 notes au plus.

**Verrous et relais (40.D, v0.94.0, à essayer).** Un trig verrouillé
a son pad éclairci vers le blanc. Tracks 13 et 14 : pad de pas tenu +
encodeur verrouille la case de la page de l'app sur ce pas. Autres
tracks : pad de pas tenu + encodeur verrouille le CC de la case sur ce
pas (`7D 12` vers l'app), sans rien envoyer à la DT2 ; pitch bend et
réglages globaux ne se verrouillent pas. ERASE tenu + pad retire les
verrous du pas, ou vide le pas s'il n'en porte pas. L'app joue les
séquences des tracks 1 à 12 et 15 : ses notes et ses CC arrivent sur
son port (canal = track) et sont relayés vers la DT2 ; à la fin d'un
verrou (`7D 13`), la valeur de la track est rendue. La track 16 n'est
pas relayée.

### Clavier `KEYS`

**PAD MODE** entre en `KEYS` (36.A). Le clavier joue la **track sélectionnée**, sur son canal.

- **Disposition calée sur la banque** : celle de son mode (éolien →
  `Aeolian`, chromatique → `Chroma`), départ sur sa tonique dans l'octave
  de C5. Le menu GAMME la surcharge jusqu'au prochain changement de
  banque.
- **`Chroma`** : 16 demi-tons, tonique rouge, notes de la gamme en
  blanc, hors gamme éteintes mais jouables.
- **Gammes** : seules les notes du mode ; tonique rouge, tierce jaune,
  quinte verte, autres degrés bleus.
- **15 dispositions** (`layouts`) : les 7 des groupes B à H, puis 8
  gammes exotiques au menu GAMME seulement (Locrian, Hung. min, Dbl
  harm., Blues, Hirajoshi, In-sen, Pelog, Whole tone).
- **Flèches de transport ◀ ▶** : octave − 1 / + 1, ± 4 au plus.
- À la frappe : la note en bémols (convention Elektron, 60 = C5) et son
  degré (`Db6 minor 3rd`) sur une barre de vélocité.
- Une note tenue au moment d'une bascule s'éteint sur le canal et la
  note où elle est partie.
- **Menu**, boutons d'écran 1 à 5 : GAMME (disposition), TRACK, QUANT,
  PHRASE, `DIV` (division). Une entrée a toujours le focus (GAMME au
  départ) : l'encodeur maître règle sa valeur à chaque cran, en boucle
  (`DIV` est bornée) ; son appui passe à l'entrée suivante. La valeur
  passe 1,5 s dans le bandeau gauche. NOTE REPEAT ou PATTERN tenu,
  l'encodeur maître règle la division quel que soit le focus.

### Vélocité et aftertouch

- **Vélocité** = pression maximale sur `velocity.window_ms` (2 ms) après
  l'attaque ; seuil 200, pleine échelle 3000 sur 4095, courbe
  `gamma` 0,4.
- **Aftertouch de canal**, toujours actif : la pression d'un pad tenu
  part sur le canal de sa track. Il n'agit que si le preset de la DT2
  lui assigne des paramètres.
  - Clavier : la pression la plus forte
    des pads tenus l'emporte.
  - La frappe n'en envoie pas : `aftertouch.delay_ms` (120 ms) après la
    note, et seulement au-dessus de `threshold` (1800, baissé de 2350 le
    2026-12-28) ; `full_scale` (3000) donne 127. Course utile :
    3000 − 1800 = 1 200 unités. Un pad tenu sans forcer (1340 à 2263)
    peut donc déjà en envoyer.
  - Au plus un message par canal toutes les 10 ms, si la valeur change ;
    le retour à 0 part tout de suite.

## Tracks, encodeurs, mutes (en service)

### Track sélectionnée

- **SELECT + pad n** : track n pour les encodeurs et le clavier. Sous
  SELECT, seul le pad de la track sélectionnée est allumé.
- **SELECT + pad 16** : l'AUTO CHANNEL, donc la track active de la DT2.
- **Un bouton tourné sur la DT2** sélectionne sa track sur la MK2
  (`T04 selected (DT2)`).
- Anti-rebond : un pad relâché depuis moins de `play.tap_debounce_ms`
  (150 ms) ne rebascule pas sous SELECT, MUTE ou SOLO.

### Encodeurs → CC

Deux pages, les mêmes pour toutes les tracks (`encoders.pages`),
choisies par BROWSE ◀ ▶, en boucle :

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| p1 | LVL 95 | BR 54 | OVER 57 | SRR 55 | DEL 84 | REV 85 | CHO 12 | TUNE 16 |
| p2 | LVL 95 | CUT 74 | RES 75 | ENV 77 | MW 1 | BC 2 | PB | FBK 24 |

- CC sur le canal de la track sélectionnée (l'AUTO CHANNEL pour la 16).
  En LIVE REC ils s'enregistrent en p-locks, que la track soit active ou
  non.
- **Valeurs connues, pas de soft-takeover** : les encodeurs sont
  relatifs. Le Pi part de la dernière valeur connue par track et par
  paramètre (64 si jamais vue) et apprend celles des boutons tournés sur
  la DT2. Un changement de pattern recharge le kit de la DT2 : toutes
  les valeurs passent hors prise (jauge en pointillé) jusqu'à la
  première rotation.
- **SHIFT + encodeur = réglage temporaire** : tout ce qui est tourné
  SHIFT tenu revient à sa valeur d'avant au relâché, sur plusieurs
  encodeurs et, en SOLO, sur toutes les tracks du groupe.
- **PB** : pitch bend, seulement SHIFT tenu (`PB: hold SHIFT` sinon) ;
  il revient au centre au relâché. Son étendue est PITCH BEND DEPTH de
  la DT2.
- **MW** et **BC** n'agissent que si le preset leur assigne des
  paramètres.
- **FBK** : feedback du délai de la DT2, global. Envoyé sur
  `midi.fx_channel` (9), une seule valeur quelle que soit la track,
  plafonné à 125.
- **Course** : 15 unités brutes par cran de CC (`encoders.raw_per_step`),
  soit 0 à 127 en 127 × 15 / 1024 = 1,86 tour. **Accélération**
  (`encoders.accel`) : à pleine vitesse, 4 unités par cran, soit
  127 × 4 / 1024 = 0,50 tour ; interpolation entre 300 et 1500 unités
  brutes par seconde, mesurées sur 40 ms.
- Jauge depuis le centre pour PB, ENV, TUNE (`bipolar`).

### Mutes

- **MUTE + pad n** : mute ou rouvre la track n. C'est le mute de pattern
  de la DT2 (CC 110 sur le canal de la track, `encoders.mute_cc` ; 94 =
  mute global). Pad 16 refusé.
- Les mutes joués sur la DT2 sont appris (valeur non nulle = muté).
- La DT2 n'envoie pas les mutes enregistrés d'un pattern au chargement :
  le Pi réaffiche ceux qu'il a vus la dernière fois sur ce pattern. État
  inconnu : pad en blanc faible sous MUTE, case tramée à l'écran ; une
  track inconnue est traitée comme ouverte.

### Perform : SOLO tenu (36.B, à essayer)

Exemple : SOLO tenu + pads 1 et 3, encodeur 2 tourné : le filtre des
tracks 1 et 3 bouge ensemble. SOLO relâché : les deux reviennent à leur
valeur d'avant.

- **SOLO ne vaut que tenu** ; le perform verrouillé de la slice 9
  n'existe plus. Tenu, les pads ne jouent plus : pad n = track n, pad 16
  refusé. Un tap ajoute la track au groupe, un second la retire.
- Les encodeurs agissent sur toutes les tracks du groupe, sur les pages
  de la track, dans tous les modes (en `ASEQ` et au synthé aussi).
  Groupe vide : les encodeurs gardent leur rôle du mode.
- **Au relâché**, le groupe se vide et chaque paramètre tourné revient à
  sa valeur d'avant (un CC par paramètre et par track, vers la DT2).
- Pads en bleu très faible, ceux du groupe en vert vif. Écran : `SOLO`,
  la première track du groupe, `x2 3` s'il y en a deux.

## Banques et compteur de phrases (en service)

### Banque courante

- **Suivie par Program Change** : PC = banque × 16 + (pattern − 1), sur
  `midi.program_channel`. Un PC d'une autre banque règle la tonique, le
  mode, la disposition du clavier et la longueur de phrase, et annonce
  la banque 2 s (clé et titre en gras, description sur deux lignes).
- **GROUP A-H seul** choisit la banque courante sans rien envoyer. Ce
  choix tient tant que la DT2 ne change pas de banque.
- Banque absente du projet : phrase de la config, pas de tonique.
- Le prochain pattern annoncé par la DT2 s'affiche (`> D04`).

### Compteur

- Mesure 1 au Start. Un PC remet la mesure à 1 **à la barre suivante**
  (il arrive environ 10 clocks avant la mesure du nouveau pattern) ; un
  PC reçu transport arrêté est ignoré.
- Longueur de phrase 32 ou 64 : celle de la banque, sinon `play.phrase`,
  ou le menu PHRASE.
- **SHIFT + PLAY** : mesure 1 à la barre suivante. **SHIFT + GROUP n** :
  la barre suivante prend le numéro (n − 1) × 8 + 1.
- Mesures avant le cap (16, 32, 64) comptées avec la mesure en cours :
  à la mesure 27, 32 − 27 + 1 = 6, affiché `-6 to 32`.
- Les 4 dernières mesures d'une phrase : barre en vidéo inverse. Les 2
  dernières avant un cap : `-2`, `-1` en très gros.
- **LED GROUP** : transport lancé, 8 blocs de 8 mesures ; blocs passés
  en vert fixe, bloc en cours clignotant au temps, en orange la dernière
  mesure avant un cap. Transport arrêté, la banque courante seule, en
  blanc.
- **LED PLAY** : clignote au tempo, transport lancé.
- Temps de jeu en minutes à l'écran droit (`42'`) : depuis le premier
  Start après le chargement du projet.

## Arpégiateur : mode `ARPG` (en service)

Exemple : mode `ARPG`, track 10, division 1/16, ordre montant,
2 octaves. Les pads Bb, Db et F tenus jouent Bb3 Db4 F4 Bb4 Db5 F5 en
boucle, une note par double croche, calée sur l'horloge de la DT2.

- **PATTERN** entre dans le mode (LED allumée). Les pads sont le clavier
  de `KEYS` ; les pads tenus ne sonnent pas en accord, ils forment
  l'arpège. On en sort en entrant dans un autre mode (36.A) : un appui
  bref sur PATTERN n'en sort plus. La sortie coupe l'arpège, sauf s'il
  est maintenu : il reste alors en fond (« Modes », plus haut).
- **Moteur** : celui du repeat. Première note sur la division la plus
  proche, puis une note par division. Vélocité de chaque note = pression
  courante de son pad.
- **Division** : encodeur maître, PATTERN tenu ; sinon entrée `DIV` du
  menu.
- **NOTE REPEAT** : maintien (LED allumée). L'arpège continue pads
  relâchés ; un appui, tous pads relâchés, remplace les notes ; un appui
  pendant qu'un pad est tenu en ajoute.
- **PATTERN tenu** : les écrans montrent la config et les 8 encodeurs la
  règlent ; relâché, ils retrouvent la track.

| Encodeur | Nom | Valeurs |
|---|---|---|
| 1 | `ORD` | montant, descendant, aller-retour, ordre d'appui, aléatoire |
| 2 | `OCT` | 1 à 3 octaves |
| 3 | `GATE` | 10 à 100 % de la division, par pas de 5 |
| 4 | `MOT` | motif rythmique, `OFF` en premier |
| 5 | `INV` | renversement : `OFF`, `1`, `2`, `FIX` |
| 6 | `CHD` | accord : `OFF`, `TRI`, `7TH`, `SUS2`, `SUS4`, `PWR` |
| 7 | `PRG` | progression, `OFF` en premier |
| 8 | `BAR` | durée d'un accord : 1/2, 1, 2, 4 ou 8 mesures |

Course : 24 unités brutes par valeur (`arp.raw_per_choice`), 12 par pas
de `GATE`, bornée. Tous ces réglages et la division sont gardés dans la
session.

### Motifs

Un motif est une ligne de 1 à 16 pas, écrite dans `arp.motifs` (12 dans
la config), un caractère par pas, les espaces séparent les temps :

| Caractère | Pas |
|---|---|
| `x` | note, à `arp.unaccented` % (70) de la vélocité du pad |
| `X` | note accentuée, à la vélocité du pad |
| `.` | silence |
| `-` | liée : la note précédente dure un pas de plus, sans nouvelle attaque |
| `r` / `R` | ratchet double (la note jouée 2 fois dans le pas), `R` accentué |
| `t` / `T` | ratchet triple |
| `?` | note jouée une fois sur deux, tirée à chaque passage |

- **Sur un silence, la note attend** : ni silence ni liée ne consomment
  de note.
- **Boucle depuis le départ du transport** : le pas joué est la position
  sur la grille de la division, modulo la longueur du motif. En 1/16, un
  motif de 16 pas tient la mesure ; un motif plus court tourne contre
  elle (`CINQ`, 5 pas : l'accent retombe sur le premier temps toutes les
  5 mesures).
- Un ratchet joue une seule note de l'arpège, en coups égaux ; le gate
  s'applique à chaque coup.
- Nom de 4 caractères au plus, `OFF` réservé ; un motif mal écrit est
  refusé au chargement de la config.

### Accords, progressions, renversements

- **`CHD`** : un pad = un accord pris dans la gamme de la banque, dont
  l'arpège joue les notes. Chaque note de l'accord est la première
  candidate présente dans la gamme (tierce : 3 puis 4 demi-tons ;
  quinte : 7, 6, 8 ; septième : 10, 11, 9). En la# éolien, `TRI` sur le
  pad la# donne la# réb fa. Plusieurs pads tenus : leurs accords
  s'ajoutent.
- **`PRG`** : une suite de degrés (1 à 7) de `arp.progressions`, comptés
  depuis le pad tenu, dans la gamme. Degrés 2 à 4 vers le haut, 5 à 7
  vers le bas. Calée sur le transport : l'accord joué est celui de la
  position divisée par `BAR`, modulo la longueur de la suite. Avec
  `CHD OFF`, la note seule se déplace (ligne de basse).
- **`INV`** : `1` et `2` montent d'une octave la ou les deux notes les
  plus basses ; `FIX` ramène chaque note dans l'octave qui part du pad
  tenu, les accords d'une progression gardent leur registre.
- **Accord en cours** : tant qu'une progression joue, le bandeau gauche
  montre ses degrés, celui en cours en vidéo inverse, puis le nom de
  l'accord (`1 6 3 7  Gb`).

### Presets

- **PATTERN tenu, pad n** : rappel du preset n. **PATTERN tenu, SHIFT +
  pad n** : les réglages courants (ordre, octaves, gate, division,
  motif, renversement, accord, progression, durée) sont écrits dans
  l'emplacement n, sans confirmation, sous le nom `U` + numéro.
- 16 emplacements communs à tous les projets. Ceux de `arp.presets`
  remplissent les premiers ; un emplacement sauvé depuis la MK2
  (`state/arp-presets.json`) l'emporte.
- LED, PATTERN tenu : emplacement occupé faible, courant plein, vide
  éteint. Les pads ne jouent pas pendant l'appui.

## Séquenceur : mode `ASEQ` (à essayer)

Décrit en entier dans [SEQUENCEUR.md](SEQUENCEUR.md), qui fait foi.

SHIFT + PATTERN entre en `ASEQ` (36.A ; NAVIGATE avant) : les notes tenues de l'`ARPG` sont jouées par
une séquence de 1 à 16 pas éditée aux pads. Un rythme (pas allumés,
types, longueur `LEN`) et une mélodie (décalages `OFS` en degrés de la
gamme, longueur `OLEN`) bouclent chacun à leur longueur.

| Tranche | Contenu | Statut |
|---|---|---|
| 30.A | séquence, pads, LED, page `SEQ` | à essayer |
| 30.B | types, durée, chance, condition, copie d'un pas | à essayer |
| 30.C | NAVIGATE tenu = clavier (seul rôle de NAVIGATE depuis la 36.A), `KEY` et `SCAL`, copie d'un motif | à essayer |
| 30.D | capture et retour (DUPLICATE), banque de 16 séquences par projet | à essayer |
| 30.E | euclidien `PLS`, `ROT`, hasard `RND`, `RAND` | à essayer |
| 30.F | accumulation par pas | à essayer |
| 30.G | seconde voix déduite de la première, page `VOX` | à essayer |
| 30.I | page `TIME` (appui bref sur SWING) : groove et accidents de rythme | à essayer |
| 30.H | dessins animés des écrans | cible, après la slice 29 |

## Boucle de gestes (à essayer)

Exemple : DT2 lancée, mode `ARPG`, boucle de 8 mesures. REC : la boucle
s'arme et part au début de la mesure suivante. Trois pads tenus, un
changement de motif à la mesure 5, le filtre qui s'ouvre aux mesures 7
et 8. À la mesure 9 la boucle reprend seule, avec les mêmes gestes.

- **Le Pi garde les gestes, pas leur résultat** : frappes et relâchés de
  pads avec leur pression, encodeurs (CC, pitch bend), réglages de
  l'arpège, division, maintien, rappel d'un preset. À la lecture ils
  repassent par le moteur. Mutes, SELECT et changements de page ne sont
  pas gardés ; les gestes faits en `ASEQ` non plus.
- **Longueur** 1, 2, 4 ou 8 mesures : REC tenu + boutons d'écran 1 à 4,
  boucle vide seulement (`play.loop_bars`, 8).
- **Une seule boucle**, en mémoire : perdue à l'extinction et au
  changement de projet.

| Geste | Effet |
|---|---|
| REC | armée (`ARM`, LED clignotante), puis enregistrement au premier temps suivant (`REC`, LED pleine) |
| REC encore | lecture seule (`LOOP`, LED faible) ; encore : overdub |
| SHIFT + pad 1 / pad 2 | annuler / rétablir le dernier geste enregistré, sur plusieurs niveaux |
| SHIFT + REC | couper sans vider (`OFF`) ; SHIFT + REC ou REC relance à la mesure suivante |
| ERASE bref | vide la boucle et les piles d'annulation |

- Transport arrêté, REC est refusé. Stop de la DT2 : la boucle se tait ;
  Start : elle repart de son début.
- **La main l'emporte** : un encodeur tourné pendant que la boucle le
  rejoue fait taire la boucle sur ce paramètre jusqu'à la fin du tour ;
  en overdub, le nouveau geste remplace les anciens sur la portion
  parcourue.
- Chaque tour repart des réglages d'arpège photographiés avant leur
  premier geste enregistré.
- Un pad tenu à cheval sur la fin de la boucle est relâché au bouclage.
  Au plus un CC par tick d'horloge et par paramètre.
- Après une annulation, un CC reste à sa dernière valeur sur la DT2.
- Écran droit : `ARM`, `REC`, `LOOP` ou `OFF` à la place de l'étiquette
  du mode, et la mesure de la boucle (`L 5 / 8`).

## Synthé : tracks MIDI 13 et 14, fenêtre, clock interne (à essayer)

### Le synthé joué par la DT2

Les deux parties de l'app `miss-tables` se jouent par les tracks 13 et
14 de la DT2, passées en machine MIDI. Les tracks 17 et 18 de la
slice 33 (`SYN 1`, `SYN 2`) sont retirées depuis la v0.70.0 ; les
bouton `ALL` est libre ; `AUTO WRITE` vise la cible d'un LFO depuis la
slice 41.

**Relais des tracks MIDI 13 et 14 (34.A, à essayer).** En `play`, avec
le port `miss-tables` ouvert :

| Ce que la DT2 émet | Ce qui part au synthé |
|---|---|
| tops, Start, Stop, Continue | recopiés (depuis la 33.A) |
| notes, CC, pitch bend, pression sur les canaux 13 et 14 | recopiés tels quels, même canal |
| Program Change, quel que soit le canal | recopié |
| le reste | rien |

- Réglage de la DT2 : track 13 ou 14 en machine MIDI, `CHAN` 13 ou 14,
  sortie MIDI vers l'USB, envoi des Program Change activé.
- Une note jouée sur la MK2 vers la track 13 ou 14 part à la DT2, qui
  la renvoie : c'est ce renvoi qui fait sonner le synthé, en 1 ms
  environ. `mr-brain` ne l'envoie pas lui-même au synthé.
- Pitch bend et pression joués sur ces tracks partent aux deux ports :
  la DT2 ne les renvoie pas.
- Track 13 ou 14 en audio : la DT2 n'émet rien sur son canal, rien ne
  part.

| Commande | Tracks 1 à 16 | Port `miss-tables` |
|---|---|---|
| `play` | DT2 | relais de la DT2, si le port existe |
| `play --synth` | `miss-tables`, sur leur canal : les tracks 13 et 14 jouent les deux parties | tout |
| `play --dry-run` | rien | rien |

- `MUTE + pad 13` ou `14` coupe la track sur la DT2, donc la partie.
- Sans le port `miss-tables` (le Pi, ou l'app fermée), `play` démarre
  quand même et l'écrit.
- `play --random` pose la voix A sur la track 13 et B sur la 14.

**Zones du synthé aux boutons d'écran (34.C, à essayer).** Elles ne
s'ouvrent qu'en mode synthé, par le bouton SCENE (plus bas) : depuis
la v0.77.0, choisir la track 13 ou 14 n'y mène plus (retiré à la
demande de l'utilisateur le 2026-12-28). Exemple : SCENE bref, bouton
d'écran 4. La fenêtre de `miss-tables` passe sur la partie 1 et affiche
le filtre 1 ; l'encodeur 1 règle sa première case.

| Geste, en mode synthé | Effet dans l'app | Message (canal 16 du port `miss-tables`) |
|---|---|---|
| entrer en mode synthé, changer de partie | partie visée | CC 102 |
| bouton d'écran 1 | page `PERF` des macros (slice 42, v0.99.0) | CC 102 puis CC 108 |
| bouton d'écran 2 à 8 | zone `SRC`, `FLTR`, `AMP`, `FX`, `MOD`, `OP`, `MTRX`, comme en mode `SEQ` (slice 42 ; avant : `OP`, `MATRIX`, `SRC`, `FILTER`, `AMP`, `ENV`, `LFO`, `FX`) ; appui répété : exemplaire ou module suivant | CC 102 puis CC 103 |
| encodeur 1 à 8 | case 1 à 8 de la page affichée. Réglage continu : même course et même accélération que les CC de la DT2 (`encoders`), toute la plage en 127 × 15 / 1024 = 1,86 tour au geste lent, 127 × 4 / 1024 = 0,50 tour au geste rapide. Réglage à choix : sans accélération, 16 crans par tour | le geste part deux fois, l'app choisit selon la case : CC 16 à 23, pas bruts ; CC 24 à 31, pas accélérés (1 024 pour toute la plage) |
| SHIFT + encodeur | réglage fin, sans accélération : 8 tours pour la plage d'un réglage continu, centièmes de `TUNE`, `PIT` et des pas de `STEPS` | CC 32 à 39, pas bruts |
| BROWSE ◀ ▶ | page précédente, suivante de la zone | CC 104 |

- **Tracks 13 et 14 sélectionnées** : comme les autres, encodeurs en CC
  de la DT2, boutons d'écran au menu, que la banque les déclare ou non,
  `play --synth` compris.
- **Clé `synth` d'une banque** : elle ne sert plus qu'à dire que la
  track est une track MIDI (ses CC reçus de la DT2 ne sont pas appris,
  dernière puce).
- Les commandes ne partent jamais vers la DT2. Sans le port
  `miss-tables`, elles sont perdues.
- La table des CC fait foi dans `miss-tables/SPEC.md`, « Commandes de la
  MK2 » ; `remote.py` la recopie.
- **Écran (34.D, à essayer)** : les deux écrans de la MK2 montrent ceux
  de l'app en entier, la page et ses valeurs. L'app les envoie en SysEx
  sur son port de sortie `miss-tables`, par tranches de 8 lignes
  (`miss-tables/SPEC.md`, « Écrans rendus à `mr-brain` ») ; `mr-brain`
  ouvre ce port au lancement. Les bandeaux de `mr-brain` (mode, mutes,
  message, alerte de clock) ne sont pas dessinés pendant ce temps ; la
  zone choisie se lit à la LED pleine de son bouton d'écran.
- **Repli** : port absent au lancement, ou aucune tranche reçue depuis
  3 s (app fermée) : la bande des faders écrit les 8 zones, la dernière
  choisie en vidéo inverse.
- **Menu** : en mode synthé, les boutons d'écran ne posent plus le focus
  du menu ; l'appui sur l'encodeur maître le fait encore.
- **Ce qui garde la main** : la sélection de projet, un groupe SOLO
  tenu, REC + bouton d'écran (longueur de la boucle).
- Un CC reçu de la DT2 sur le canal d'une track déclarée `synth` ne déplace pas
  la sélection et n'est pas appris : ce sont les verrous de la track
  MIDI, pas un bouton tourné.

**Mode synthé au bouton SCENE (35.A, repris par les 36.A et 36.C, à
essayer).** Exemple : les pads jouent le kit. SCENE bref : les boutons
d'écran, les encodeurs, BROWSE et les écrans passent à la partie 1 de
`miss-tables`, les pads jouent cette partie au clavier. SHIFT + PAD
MODE : retour au kit.

| Geste | Effet |
|---|---|
| SCENE appuyé puis relâché, sans autre geste, quelle que soit la durée | entre en mode synthé ; déjà au synthé, rien ne change |
| SCENE tenu + bouton d'écran, encodeur, BROWSE ou pad | le synthé vaut le temps de l'appui, puis le mode d'avant revient |
| SHIFT + SCENE, en mode synthé | l'autre partie ; la dernière choisie est gardée |
| bouton d'un autre mode, SCENE tenu ou non | ce mode ; il reste au relâché de SCENE |

- **Ce que le mode prend** : les gestes de la table des zones
  ci-dessus, avec les mêmes messages, et les pads. La partie visée est
  celle du mode ; la track sélectionnée n'y change rien.
- **Pads (36.C)** : clavier de la gamme de la banque, sur le canal de
  la partie visée (13 ou 14). Les notes partent vers la DT2, dont la
  track MIDI les renvoie au synthé (34.A) ; avec `play --synth`, droit
  au synthé. Octave aux flèches de transport, repeat, pression : comme
  en `KEYS`. Une note tenue garde sa cible au changement de mode.
- **Ce qu'il laisse** : track sélectionnée, mutes, GROUP, encodeur
  maître.
- **Sans clé `synth` dans la banque, ou sans projet** : le mode
  s'ouvre quand même.
- **LED de SCENE** : pleine en mode synthé, faible sinon. La partie se
  lit sur l'écran de l'app et dans l'étiquette du mode (`SYN1`,
  `SYN2`).
- **`ASEQ`** : SCENE tenu + geste règle le synthé puis rend les pages
  `SEQ`, `VOX` et `TIME` ; SCENE bref passe au synthé, la séquence en
  fond.
- **Ce qui garde la main** : la sélection de projet, un groupe SOLO
  tenu, REC + bouton d'écran.
- Le mode n'est pas gardé dans la session : `KEYS` au lancement.
- **SHIFT + pad = cellule de la matrice** : cible, 36.D.

**Choix du patch (34.E, à essayer ; côté app : 21.E de `miss-tables`,
v0.72.0).** Exemple : mode synthé sur la partie 1, BROWSE tenu,
l'encodeur maître d'un cran à droite : le patch suivant de la famille
est chargé.

| Geste, en mode synthé | Effet dans l'app | Message (canal 16 du port `miss-tables`) |
|---|---|---|
| BROWSE tenu | la liste des patchs de la famille s'affiche, pour la partie visée | CC 102, puis CC 105 à 127 |
| BROWSE tenu + encodeur maître | patch précédent ou suivant, chargé à chaque cran | CC 106, relatif, un pas par cran |
| BROWSE tenu + flèche ◀ ▶ sous l'encodeur maître | famille précédente ou suivante | CC 107, relatif |
| BROWSE relâché | la liste se ferme, le patch reste | CC 105 à 0 |

- Hors du synthé, BROWSE ne fait rien et écrit `BROWSE: no synth`.
- Les flèches n'agissent que BROWSE tenu.
- BROWSE tenu, l'encodeur maître ne règle plus le menu.
- LED : BROWSE faible sur le synthé, pleine tenu ; flèches allumées
  tant que BROWSE est tenu.
- Familles, ordre, exclusion du dossier `essais` : l'affaire de l'app
  (`miss-tables/ARBITRAGES.md`, 21.E).

### Patchs du synthé par pattern (39.A, à essayer)

Exemple : `projects/solaris.patterns.yaml` contient
`A12: {13: pad/brume, 14: lead/corne}`. La DT2 annonce A12 : `mr-brain`
fait préparer les deux patchs par l'app, puis les fait jouer à la barre
où la DT2 change.

- **Fichier** : `projects/<set>.patterns.yaml`, à côté du projet,
  versionné. Une entrée par pattern (`A01` à `H16`), un patch par track
  du synthé (13, 14). Le nom est le chemin sous `miss-tables/patches/`,
  sans `.json`. Un fichier invalide est refusé avec son motif, la table
  reste vide. Il n'entre pas dans la liste des projets.
- **Entrée partielle** : la track non citée garde son patch. **Pattern
  sans entrée** : les patchs en place sont gardés.
- **Au chargement du projet** : chaque patch cité est préparé une fois
  par l'app, sans être joué, pour que ses tables de fichier soient déjà
  en mémoire.

| Instant | Envoi au port du synthé |
|---|---|
| Program Change reçu | « prépare », un par track citée : `F0 7D 04 <partie> <nom> F7` |
| barre où la DT2 change (celle où le compteur de phrases repart) | « applique » : `F0 7D 05 <partie> F7`, daté par l'ordonnanceur |
| transport arrêté | les deux à la suite |

- **Patch déjà demandé pour cette partie** : rien ne part, les notes ne
  sont pas coupées. Un patch choisi à BROWSE fait oublier ce souvenir
  pour la partie visée.
- **Second Program Change avant la barre** : le dernier l'emporte.
- **Stop avant la barre** : « applique » part tout de suite.
- **Sans DT2** (`play --synth` seul) : pas de Program Change, pas de
  rappel.

**Ranger depuis la MK2 (39.B, à essayer).** L'app dit à `mr-brain` le
patch de chaque partie (`F0 7D 06 <partie> <état> <nom> F7`, redit
chaque seconde ; état 0 éteinte, 1 en place, 2 retouché).

| Geste, BROWSE tenu en mode synthé | Effet |
|---|---|
| appui sur l'encodeur maître | l'entrée du pattern en cours devient les patchs en place des parties allumées ; fichier réécrit ; `A12 SAVED` |
| ERASE | l'entrée du pattern en cours est retirée ; `A12 ERASED` |

- Partie éteinte : sa track n'entre pas dans l'entrée.
- Patch retouché : rangé par son nom, `A12 SAVED (PATCH NOT SAVED)`.
- Patch hors de `patches/` : refus, `SYN2: NOT IN PATCHES`, rien
  d'écrit.
- App muette depuis plus de 3 s : `NO SYNTH`. Aucun Program Change reçu
  depuis le lancement : `NO PATTERN`.
- Le patch dit par l'app remplace le souvenir de ce que la table a
  demandé : un patch changé au clavier du Mac est vu, repasser sur le
  pattern le redemande.
- Rien n'est écrit sans ce geste ; le fichier n'est pas commité par
  `mr-brain`.

### Fenêtre `--sim` et clock interne `--synth`

- **`--sim`** : une fenêtre (`pygame-ce`) dessine les deux écrans
  agrandis 2 fois, les 16 pads, les GROUP et les boutons avec leur LED.
  Clavier AZERTY lu à la place physique des touches : pads à gauche
  (`& é " '`, `A Z E R`, `Q S D F`, `W X C V`), encodeurs à droite
  (`T Y U I O P ^ $` vers la droite, la rangée du dessous vers la
  gauche), Maj = SHIFT. Souris : clic = frappe brève, clic droit = tenu,
  molette sur un encodeur. Frappe à pression fixe (`sim.pressure`,
  vélocité 108), `Alt` = frappe forte.
- **`--synth`** : pas de DT2. Les tops sont fabriqués au tempo de
  `--bpm` (`sim.bpm`, 160) ; le transport part au lancement, Espace
  l'arrête et le relance. Notes, pression, clock et Start sortent sur le
  port du synthé. Pas de Program Change : banque à la main (GROUP).
- Les deux options sont indépendantes.
- Limites : pas de pression continue au clavier ; certains claviers ne
  rendent pas plus de 3 ou 4 touches tenues.

## Journal de session

### Journal (25.A, à essayer)

- **REC à l'écran de sélection** arme l'enregistrement de la session du
  projet choisi (LED REC, `REC SESSION ON` et l'espace libre). Le choix
  est retenu par projet (`state/rec-sessions.json`). En jeu, un point à
  l'écran droit le rappelle ; REC y reste la boucle de gestes.
- **Dossier** : `state/sessions/<date>-<heure>-<set>/journal.jsonl`,
  ouvert une fois la MK2 et la DT2 ouvertes, fermé au changement de
  projet ou à l'arrêt.
- Une ligne JSON par événement, écrite par un fil dédié, vidée toutes
  les 2 s. Chaque ligne porte `t_ns` et la position (mesure, tick).

| Événement | Contenu | Source |
|---|---|---|
| `session` | projet, version, commit, date | en-tête |
| `transport` | start, stop, continue | DT2 |
| `bar` | numéro de mesure, BPM, position dans la phrase | horloge |
| `pattern` | pattern, banque | Program Change |
| `mute` | track, état, `scope` (`global` CC 94, `pattern` CC 110) | `mk2`, `dt2` ou `loop` |
| `cc` | track, paramètre, valeur | `mk2`, `dt2` ou `loop` |
| `note` | track, note, vélocité | `mk2`, `arp`, `repeat` ou `loop` |
| `geste` | mode, banque, track, quantize, division, boucle, preset d'arpège | `mk2`, écrit quand l'un d'eux change |

Note off, pitch bend et aftertouch ne sont pas notés. Le journal ne
passe pas par la synchro Mac / Pi.

### Audio et rapport (25.B à 25.D, cible)

- **25.B** : capture du main de la DT2 par `arecord` sur le Pi (48 kHz
  16 bits, 48 000 × 2 × 2 × 3 600 = 691 Mo par heure), avec garde-fou
  disque. Préalable : question 19.
- **25.C** : `mr-brain sessions pull` (rsync par SSH, hors git) et
  `scripts/session_report.py`, qui écrit `metrics.json` et un
  `rapport.html` autonome.
- **25.D** : le rapport avec l'audio (énergie, bandes, facteur de
  crête).
- Le rapport critique la conduite du set, pas la matière. Chaque constat
  a cinq parties : où, mesure, seuil, principe cité de la doctrine,
  piste d'action. Règles et seuils : ARBITRAGES.md, « Analyse : la
  critique du set ».

## Façade de miss-track : `mr-brain trackz` (à essayer)

- Ouvre la MK2, crée le port MIDI virtuel `mr-brain trackz` et traduit
  les gestes. N'ouvre pas la DT2 et ne lance pas le moteur ; ne tourne
  pas en même temps que `play`.
- **Table des messages** : celle de `miss-track/SPEC.md`, qui fait foi
  (CC 16 à 30 pour les commandes, CC 32 à 47 pour les pads, canal 1).
  `trackz.py` la consomme. SHIFT, l'accélération et le sens des gestes
  sont interprétés par l'app.
- **Retours de l'app** : elle renvoie l'état des scènes en SysEx
  (LED des pads et de GROUP A / B) et chaque écran par tranches de
  8 lignes, que `mr-brain` pousse telles quelles en HID.
- `--show` : chaque message envoyé s'affiche dans la console.
- La commande de la boîte matérielle depuis le Pi est reportée.

### Transition depuis `play` (35.B et 35.C, à essayer)

Exemple : `mr-brain play` lancé, puis l'app `miss-track`. SHIFT tenu,
bouton d'écran 3 : la scène `RISER` est posée. Encodeur maître vers la
droite : la boucle capturée prend la place du direct. SHIFT relâché :
le direct revient d'un coup.

| Geste | Effet | Message (canal 1 du port `mr-brain trackz`) |
|---|---|---|
| SHIFT tenu + bouton d'écran 1 à 8 | pose la scène `FILTER`, `SPACE`, `RISER`, `ROLL`, `CHOP`, `CRUSH`, `FREEZE`, `LOOPER` ; arme la transition | CC 56 à 63, 127 à l'appui, 0 au relâché |
| encodeur maître, transition armée | fondu ; le premier cran capture | CC 24, relatif autour de 64 |
| encodeur 1 à 8, transition armée | case d'effet de la scène | CC 16 à 23, relatif, pas bruts |
| SHIFT relâché | retour en A, la boucle est relâchée, la MK2 est rendue | CC 31 |
| appui sur l'encodeur maître, transition armée | verrou : SHIFT relâché ne sort plus, les boutons d'écran posent les scènes sans SHIFT | aucun |
| SHIFT bref (moins de 300 ms, seul), transition verrouillée | retour en A et sortie | CC 31 |

- `play` crée le port (sortie et entrée), sauf en `--dry-run`. L'app
  `miss-track` l'ouvre quand elle ne tient pas la MK2, et le cherche de
  nouveau régulièrement : elle peut être lancée après.
- **Écrans** : ceux de l'app, reçus en SysEx, tant que la transition
  dure et que l'app en envoie ; sinon ceux de `mr-brain`, avec
  `TRKZ RISER`, `TRKZ LOCK`, `TRKZ OFF` au dernier geste.
- **LED** : les 8 boutons d'écran faibles, celui de la dernière scène
  posée plein.
- **Ce qui garde son rôle** : SHIFT seul et ses gestes (SHIFT + GROUP,
  SHIFT + PLAY, SHIFT + pad), REC + bouton d'écran, la sélection de
  projet. Le mode synthé revient à la sortie.
- SHIFT n'est pas relayé à l'app. Rien ne part vers la DT2.
- Sur le Pi, le port n'a pas d'auditeur : le geste est sans effet.
- La table fait foi dans `miss-track/SPEC.md` ; `transit.py` la
  recopie, `trackz.py` la reprend.

## Écrans et LED (en service)

Deux écrans de 256 × 64, monochromes. Textes en anglais, sans accent
(la police n'en a pas) ; police vectorielle de Pillow, taille 13.

```
écran gauche                              écran droit
[D03]  D-TRIBE  Bb Phrygian               [PHR 01] 10 / 32  -7 to 16    [MPC]
TR 1   ■ ▣ □ ■ ■ ■ ■ ■ ■ ■ □ ■ ■ ■ ■ ·                      > D04  42' 143.0
                                          [████:████|██░░:░░░░|░░░░:░░░░|░░░░:░░░░]
LVL [██░] BR [░░░] OVER [█░░] SRR [░░░]   DEL [██░] REV [█░░] CHO [░░░] TUNE [─|─]
```

- **Bandeau gauche** : le pattern en noir sur blanc (`---` tant que la
  DT2 n'a rien dit), la track sélectionnée, la banque et sa tonalité.
  Ces dernières cèdent la place 1,5 s au dernier geste, 1 s à la frappe,
  ou à une alerte (`no clock`, `TRANSFER OPEN?`).
- **Bande des mutes** : une case par track, pleine = ouverte, vide =
  mutée, tramée = inconnue ; track sélectionnée soulignée ; un point
  pour la 16. Transport lancé, un carré marque la double croche en
  cours ; un pointillé sépare les temps.
- **Bandeau droit** : la phrase, `mesure / longueur`, les mesures avant
  le cap, le pattern suivant ou l'octave du clavier ; à droite
  l'étiquette du mode (`KEYS`, `SEQ`, `ARPG`, `ASEQ`, `SYN1` ou `SYN2`,
  ou `MUTE`, `SELECT` et `SOLO` tant qu'ils sont tenus), le temps de jeu et le tempo.
- **Barre de la phrase** : une case par mesure, un trait toutes les
  8 mesures, un pointillé toutes les 4.
- **Bas des deux écrans** : les 8 encodeurs, nom et jauge, sans valeur
  numérique ; colonne touchée inversée 1 s.
- **Superpositions** : divisions du repeat, compte à rebours, annonce de
  banque, config de l'arpège, sélection de projet, accueil, extinction.
- **Clavier** : mêmes écrans, encadrés.
- Rafraîchi au plus toutes les 50 ms, seulement si l'image change ;
  polices et tracés en cache.
- Luminosité des écrans : commande HID inconnue (question 14).

## Affectation des contrôles

| Contrôle | Effet | Statut |
|---|---|---|
| Pad | clavier, pas de `SEQ`, arpège ou pas d'`ASEQ` selon le mode | en service |
| PAD MODE | mode `KEYS` ; SHIFT + PAD MODE : mode `SEQ` | à essayer (36.A, 40.B) |
| PATTERN | mode `ARPG` ; SHIFT + PATTERN : mode `ASEQ` ; tenu : config de l'arpège, pad n = preset n, SHIFT + pad n = sauver ; en `ASEQ`, bref : `ARPG` | à essayer (36.A) |
| NAVIGATE | en `ASEQ`, tenu + pads : clavier (changer les notes) ; en `SEQ`, tenu + pad de pas tenu + pads : note ou accord du pas (40.H) | à essayer |
| SHIFT + flèche sous BROWSE | en `ASEQ` : échange des deux voix ; ailleurs : sélection de projet | à essayer (36.A) |
| DUPLICATE | en `ASEQ` : capture et retour ; tenu + pads : copie d'un pas | à essayer |
| SOLO tenu | perform : tap sur pad n = ajoute ou retire la track n ; tout est rendu au relâché | à essayer (36.B) |
| SELECT + pad | track des encodeurs et du clavier (16 = track active de la DT2) | en service |
| MUTE + pad | mute de pattern de la track | en service |
| GROUP A-H | banque courante, sans envoi ; LED : compteur ou banque | en service |
| SHIFT + GROUP n | recale le compteur au bloc n | en service |
| SHIFT + PLAY | phrase à 1 à la barre suivante | en service |
| 8 encodeurs | CC de la page ; config sous PATTERN tenu ; pages `SEQ`, `VOX`, `TIME` en `ASEQ` | en service |
| SHIFT + encodeur | réglage temporaire ; PB | en service |
| SHIFT + bouton d'écran | transition `miss-track` : scène, puis encodeur maître = fondu ; appui sur l'encodeur maître = verrou | à essayer |
| BROWSE ◀ ▶ | page d'encodeurs, en boucle | en service |
| SHIFT + BROWSE | sélection de projet, transport arrêté | en service |
| Flèches de transport ◀ ▶ | octave du clavier | en service |
| GRID | quantize off → 1/16 → 1/8 | en service |
| SWING + encodeur maître | swing 50 à 75 % | en service |
| SWING bref | page `TIME` | à essayer |
| NOTE REPEAT | tenu + pad : repeat ; SHIFT : verrou ; en `ARPG` : maintien | en service |
| 8 boutons d'écran | 1 à 5 : focus du menu GAMME, TRACK, QUANT, PHRASE, `DIV` ; 6 à 8 libres ; en `SEQ` : 1 `TRIG` (`TRIG1`, `TRIG2`, `SETUP`), et sur les tracks 13 et 14, 2 à 8 = `SRC`, `FLTR`, `AMP`, `FX`, `MOD`, `OP`, `MTRX` ; tracks de la DT2 : 7 et 8 = pages de CC 1 et 2 (40.I) | en service ; `DIV` et `SEQ` (40.H, 40.I) à essayer |
| Encodeur maître | valeur de l'entrée au focus ; NOTE REPEAT ou PATTERN tenu : division ; appui : entrée suivante, chargement d'un projet | en service ; division à essayer |
| REC | boucle de gestes ; à la sélection : journal de session ; en `SEQ` : tenu, clavier d'essai sans écriture ; relâché, enregistrement en direct dans la séquence (slice 43) | à essayer |
| SHIFT + pad 1 / pad 2 | boucle : annuler / rétablir | à essayer |
| SHIFT + REC | boucle : couper sans vider | à essayer |
| ERASE | bref : vide la boucle (hors `ASEQ`) | à essayer |
| SHIFT + ERASE tenus 2 s | extinction du Pi | en service |
| SCENE | bref : mode synthé ; tenu + geste : synthé le temps de l'appui ; SHIFT + SCENE : l'autre partie | à essayer |
| BROWSE tenu | en mode synthé : liste des patchs ; + encodeur maître : patch ; + flèches sous l'encodeur maître : famille ; + appui sur l'encodeur maître : ranger les patchs du pattern ; + ERASE : retirer l'entrée | à essayer |
| CONTROL tenu + encodeur | en mode synthé : le `Ctrl` + encodeur de l'app, change ce que la case porte (l'effet d'une case `FX`) ; CC 40 à 47 du canal 16 (slice 38) | à essayer |
| AUTO WRITE tenu | en mode synthé : viser la cible d'un LFO de l'app (32.B de `miss-tables`) ; armé sur une page `LFOn`, puis bouton d'écran ou BROWSE ◀ ▶ pour changer de page, le premier encodeur tourné désigne la cible ; CC 109 du canal 16, 127 à l'appui, 0 au relâché (slice 41) | à essayer |
| STEP, SAMPLING, RESTART, TEMPO, VOLUME, ALL, ENTER | non affectés, LED éteintes | |

Boutons promis par les cibles : STEP (grille de pas), SAMPLING
proposé pour le départ d'effet, SHIFT + appui sur l'encodeur maître pour
le menu des réglages. Les gestes propres à
`ASEQ` sont dans SEQUENCEUR.md.

## Cibles non codées

Chaque cible est cadrée en détail dans ARBITRAGES.md, sous le titre de
sa slice. Seul ce qui est arbitré est repris ici.

### Le synthé séquencé par la DT2 (slice 34)

Les tracks 13 et 14 de la DT2 sont, selon le pattern, des tracks MIDI
qui jouent les parties 1 et 2 de `miss-tables` (canaux 13 et 14) ou de
l'audio samplé. `mr-brain` recopie vers le port `miss-tables` les notes
et les CC de ces deux canaux, les Program Change et la clock ; le
synthé rappellera un état complet par pattern (slice 21 de
`miss-tables`). Relais et retrait des tracks 17 et 18 : codés (34.A). Track 13 ou 14 choisie, les 8 boutons d'écran
choisissent une zone du synthé, les encodeurs règlent la page, les pads
restent un clavier (34.C, codée), les écrans de la MK2 montrent ceux
de l'app (34.D, codée). Les divisions ont
quitté les boutons d'écran (34.B, codée). `mr-brain` et `miss-tables` restent deux
programmes reliés. Le synthé sort en stéréo vers l'entrée de la DT2.
Le détail est proposé, à confirmer ; quatre sondes sur la DT2 avant de
coder.

### Modes exclusifs, pads de la matrice (slice 36)

Les modes exclusifs (36.A), le SOLO temporaire (36.B) et le clavier du
synthé (36.C) sont codés le 2026-12-28, décrits plus haut (« Modes »,
« Perform : SOLO tenu », « Mode synthé au bouton SCENE »). Reste la
36.D : en mode synthé, SHIFT + pad édite une cellule de la matrice
4 x 4 de `miss-tables` (profondeur, type, coupure), avec une sous-slice
de l'app à cadrer (messages nouveaux, retour d'état pour les LED), puis
le manuel.

### Dessin des écrans hors de la boucle de jeu (slice 29)

Le dessin part dans un processus à part : la boucle lui passe un
instantané de ce que les écrans montrent, il rend les rapports HID des
tranches qui ont changé. Un instantané plus récent remplace celui qui
attend. Banc `mr-brain bench`. Critère : tour de boucle au p99 sous
1 ms sur le Pi (10,7 ms aujourd'hui). Préalable de la 30.H.

### Menu des réglages (slice 24)

SHIFT + appui sur l'encodeur maître ouvre le menu ; boutons d'écran 1 à
6 = rubriques (`JEU`, `TOUCH`, `ENC`, `AFF`, `MIDI`, `SYS`), encodeurs =
entrées. Valeurs changées écrites dans `state/settings.json`, qui
l'emporte sur la config et voyage avec la synchro. Contenu arbitré :
décalage des notes calées (`OFS`), profils de vélocité et vélocité
fixe, écran de mesure de la pression, mode deux joueurs (`DUO` : la MK2
ne suit plus la track de la DT2), `PANIC`, santé du Pi, redémarrage et
retour arrière. Découpage 24.A à 24.D.

### Grille de pas, mode `STEP` (slice 27)

STEP bascule une grille tenue et rejouée par le Pi : 1, 2 ou 4 mesures
en 1/16, pads = les 16 pas d'une mesure (pas 1 en haut à gauche), pad
tenu + encodeur = valeur verrouillée sur ce pas (CC des pages, hauteur,
durée, vélocité). Le détail est proposé, à confirmer. Préalables :
sondes des questions 24 et 25 ; deux écarts à régler avec `ASEQ` (nom
`LEN`, sens du blanc).

Deux idées du 2026-12-26 la touchent, à cadrer en slices nouvelles :
verrous par pas vers `miss-tables` (tracks 17 et 18), et jusqu'à
8 pages de 16 pas avec un multiplicateur de résolution. Arbitré : pages
et multiplicateur valent pour `STEP` et pour `ASEQ`, par track, une
page par défaut, les suivantes sont des copies retouchées (variations,
dernière mesure d'une phrase), jouées à la suite comme sur la DT2 et
montrées par les boutons GROUP ; cela remplacera « 1, 2 ou 4 mesures
en 1/16 ». Cf. ARBITRAGES.md, « Idées consignées le 2026-12-26 ».

### Pression des doigts dans l'arpège (slice 31)

En `ARPG`, la pression de chaque pad tenu agit sur sa note : le gate
s'allonge jusqu'à 100 %, puis ratchet double et triple, par zones de
pression (`arp.pressure`). Gate et ratchet arbitrés ; seuils proposés.

### Mode ACID V (slice 23)

Piloter Acid V (Arturia) par une track MIDI de la DT2 : page
d'encodeurs sur ses VAL1 à VAL8 (CC 70 à 77), accent par vélocité fixe
sur les pas `X`, glissé `~` dans les motifs (notes chevauchées). Bouton
à choisir (STEP est pris par la slice 27).

### Départ d'effet par track (slice 26, non arbitré)

Un effet audio hors de la DT2, choisi track par track depuis la MK2.
Deux options décrites, aucune retenue : le pan comme départ vers un
Daisy Pod (sec mono, kits à revoir), ou le routage USB par Overwitch
sur le Pi (le Pi 3B n'y est pas fiable). Rien à coder avant
l'arbitrage. Mesures : ARBITRAGES.md, « Constats pan » et « Constats
Overwitch ».

## Code

```
mr-brain/
├── SPEC.md, ARBITRAGES.md, SEQUENCEUR.md, README.md, CHANGELOG.md
├── config/default.yaml           # matériel, dispositions, pages d'encodeurs, arpège
├── projects/<set>.yaml           # généré par convert, commité, lu par le Pi
├── deploy/                       # service systemd, synchro, retour arrière, udev
├── manual/                       # manuel : une note par thème, captures, assemble.sh
├── docs/                         # générateur des captures (screens.py), maquette d'ASEQ, ancien guide
├── state/                        # état local, ignoré par git
├── src/mr_brain/
│   ├── main.py                   # CLI, boucle de jeu, arrêt propre
│   ├── boot.py                   # codes de sortie, matériel absent
│   ├── config.py                 # modèles Pydantic de la config
│   ├── project.py, convert.py    # modèle du projet ; doctrine + lives JSON → projet
│   ├── selection.py, session.py  # liste des projets, dernier joué ; réglages par projet
│   ├── state_sync.py             # synchro Mac / Pi par SSH
│   ├── presets.py                # presets d'arpège, banque de séquences
│   ├── journal.py                # journal de session
│   ├── hid_mk2.py, display.py    # rapports HID de la MK2 ; image 1 bit → octets d'écran
│   ├── surface.py, sim.py        # interface de surface ; fenêtre de la MK2 simulée
│   ├── midi_io.py                # ports, callback clock, routage DT2 / synthé, relais
│   ├── clock.py, internal_clock.py, timing.py   # suivi d'horloge ; clock interne ; grille
│   ├── scheduler.py              # envoi des messages à l'instant cible
│   ├── quantize.py, repeat.py, phrase.py        # nearest et swing ; repeat ; compteur
│   ├── layouts.py, faders.py     # dispositions du clavier ; valeurs des encodeurs
│   ├── arp.py, aseq.py, voice.py # arpège ; séquence d'ASEQ ; seconde voix
│   ├── loop.py                   # boucle de gestes
│   ├── engine.py                 # moteur : état unique, tous les modes
│   ├── render.py                 # écrans
│   └── trackz.py                 # façade de miss-track
└── tests/                        # miroir de src/
```

Outillage : ruff, mypy strict, pytest ; modèles Pydantic pour la
config, le projet et la session ; exceptions typées (`ProjectError`).

## Phases

Chaque slice livrée produit une entrée de `CHANGELOG.md` balisée `[N]`
et une version mineure dans `pyproject.toml`.

| Slice | Contenu | Statut |
|---|---|---|
| 0 | spike HID : écrans, LED, pads, boutons, encodeurs | fait |
| 1 | relais pads → DT2 | fait |
| 2 | horloge, banc de gigue | fait |
| 3 | quantize, note repeat, swing | fait |
| 4 | compteur de phrases | fait |
| 5 | écrans, encodeurs, modes live et design | fait, modes remplacés par la 8 |
| 6 | projets : front matter, `convert`, sélection, session | fait |
| 7 | portage Pi : service, synchro git, retour arrière, extinction | en service ; critère « jouable en moins de 30 s » à remesurer |
| 8 | mode unique, pads `MPC` | en service ; `MPC` retiré par la 40.A |
| 9 | perform SOLO (verrou retiré par la 36.B), PATTERN libéré, écrans du clavier | en service |
| 10 | aftertouch | en service ; à essayer avec un preset qui l'assigne |
| 11 à 21 | arpégiateur : motifs, presets, accords, progressions, ratchets, longueur libre, pas probabilistes, renversements | fait, validé à l'essai |
| 22 | boucle de gestes | à essayer |
| 23 | mode ACID V | à venir |
| 24 | menu des réglages | à venir |
| 25 | journal de session et rapport | 25.A à essayer ; 25.B à 25.D à venir |
| 26 | départ d'effet par track | non arbitré |
| 27 | grille de pas, mode `STEP` | à venir, après les sondes |
| 28 | façade MK2 de `miss-track` | à essayer avec l'app ; commande depuis le Pi reportée |
| 29 | dessin des écrans hors de la boucle | à venir |
| 30 | séquenceur `ASEQ` | 30.A à 30.G et 30.I à essayer ; 30.H à venir |
| 31 | pression des doigts dans l'arpège | à venir |
| 32 | MK2 simulée, clock interne, sortie vers `miss-tables` | à essayer |
| 33 | tracks 17 et 18 | retirée par la 34.A (v0.70.0) ; la clock relayée reste |
| 34 | la DT2 séquence `miss-tables` par ses tracks 13 et 14, zones du synthé aux boutons d'écran, division au menu | 34.B (division au menu, v0.68.0), 34.A (relais v0.69.0, retrait des tracks 17 et 18 v0.70.0) et 34.C (zones, encodeurs et BROWSE vers l'app, v0.71.0) à essayer ; 34.D cadrée, propositions à confirmer |
| 35 | calque du synthé au bouton SCENE, transition `miss-track` sous SHIFT | 35.A (v0.73.0), 35.B (v0.75.0) et 35.C (v0.76.0) à essayer ; propositions à confirmer |
| 36 | modes exclusifs, SOLO temporaire, pads de la matrice en mode synthé | 36.A (v0.78.0), 36.B (v0.79.0) et 36.C (v0.80.0) à essayer ; 36.D (matrice, avec `miss-tables`) à faire ; manuel des modes et de SOLO tenu fait avec la 40.E (2026-12-31), mode synthé aux pads (36.C) à relire dans « Le synthé » |
| 38 | CONTROL tenu + encodeur en mode synthé : poser un effet dans une case `FX` depuis la MK2 | v0.87.0, à essayer (ARBITRAGES.md, « Slice 38 ») |
| 39 | patchs du synthé par pattern de la DT2 : table pattern vers patch des tracks 13 et 14, rappel à la barre du changement, rangement depuis la MK2 | 39.A (table et rappel à la barre, v0.88.0) et 39.B (rangement depuis la MK2, v0.89.0) à essayer, avec l'app `miss-tables` de la slice 28 ; 39.C (manuel) faite (ARBITRAGES.md, « Slice 39 ») |
| 40 | mode `MPC` retiré, mode `SEQ` : façade du séquenceur de `miss-tables` (sa slice 33) | 40.A, 40.B (v0.91.0) et 40.C (v0.92.0) à essayer avec l'app ; 40.D (v0.94.0 : relais vers la DT2 des tracks 1 à 12 et 15, verrous en CC) à essayer ; 40.F (v0.95.0 : séquences par pattern, fichier `<set>.seq.json` tenu par l'app) à essayer ; 40.G (v0.96.0 : STEP tenu = `FILL`) à essayer ; 40.H (v0.97.0 : boutons d'écran dans l'ordre du Digitone, pages `TRIG` et `SETUP`, zones du synthé, accords) à essayer ; 40.I (v0.98.0 : boutons d'écran 7 et 8 = pages de CC d'une track de la DT2) à essayer ; 40.E (manuel, plan d'essai dans « Le séquenceur SEQ ») faite le 2026-12-31 ; 40.J (`TRIG1` d'office sur les tracks 13 et 14) et 40.K (v0.99.0 : MUTE + pad = mute de la séquence `SEQ` dans l'app, plus de mute envoyé à la DT2) à essayer ; boutons 2 à 6 des tracks de la DT2 reportés (ARBITRAGES.md, « Slice 40 ») |
| 41 | AUTO WRITE tenu en mode synthé : viser la cible d'un LFO de l'app (32.B de `miss-tables`) | v0.90.0, à essayer (ARBITRAGES.md, « Slice 41 ») |
| 43 | REC en mode `SEQ` : enregistrement en direct dans la séquence de la track (slice 34 de `miss-tables`) | 43.A (v0.100.0 : clavier, note et durée) essayée ; v0.104.0 : pression (`7D 1E`), 43.B (swing, `7D 21`), 43.D (REC tenu = clavier d'essai, armé au relâché), à essayer |
| 44 | `SEQ` : SHIFT + flèche du transport décale d'un pas la page affichée, en boucle | v0.101.0, à essayer (ARBITRAGES.md, « Slices 44 à 47 ») |
| 45 | TEMPO verrouillé + encodeur maître quand `mr-brain` tient l'horloge (1 BPM par cran, 0,1 sous SHIFT, 60 à 200), métronome dans l'app ; swing envoyé à l'app | v0.104.0, à essayer |
| 46 | `SEQ` : les notes tenues ensemble sous NAVIGATE sont l'accord des prochains trigs (4 au plus) | v0.102.0, à essayer |
| 47 | BROWSE + encodeur maître dans tous les modes, sur la dernière partie visée | v0.103.0, à essayer |

## Questions ouvertes

Numéros gardés de l'ancienne spec. Les questions tranchées (1, 2, 5, 7,
8, 9, 11, 12, 17, 22) et le détail des autres sont dans ARBITRAGES.md,
« Questions ouvertes ».

3. **Quantize par pad**, ou seulement globale ?
6. **Latence de bout en bout** pad → son : budget visé sous 5 ms hors
   quantize, jamais mesurée.
10. **Polyphonie d'une track audio de la DT2** : conditionne un mode
    accords plaqués.
13. **Notes 0-15 hors AUTO CHANNEL** : déclenchent-elles les tracks sur
    n'importe quel canal ? Sans enjeu tant que l'AUTO CHANNEL est à 16.
14. **Luminosité des écrans** : commande HID inconnue. Piste : capture
    USB sur un PC Windows ; tension du port USB.
15. **Noms de samples à la frappe** : il faut une table banque × pattern
    × track → sample avant de les afficher.
16. **CC sur le canal d'une track non active en LIVE REC** : oui à
    l'usage, sans sonde dédiée.
18. **Faders tactiles TouchOSC sur l'iPhone** : idée en attente, contre
    les principes 2 (pas de front, pas de Wi-Fi sur scène).
19. **Capture audio de la DT2 sur le Pi** (25.B) : carte visible, charge,
    effet sur le jeu, espace disque.
20. **Mutes enregistrés d'un pattern** (25.C) : la DT2 ne les envoie pas
    au chargement ; le rapport a besoin d'une autre source.
21. **Liaison Pi → Daisy Pod** (26, option A).
23. **Fiabilité du Pi 3B avec Overwitch** (26, option B).
24. **Retour à la valeur de la track en LIVE REC** (27) : qu'écrit-il
    dans le pattern ?
25. **Ce que la DT2 garde du MIDI reçu en LIVE REC** (27) : longueur de
    note, molette, breath, pitch bend, aftertouch.
26. **Liaison MIDI Pi → miss-track** (28), reportée.
27. **Recalage frappé sur le 1** : SHIFT + PLAY ou SHIFT + GROUP appuyé
    juste après le premier temps s'applique une mesure plus tard ;
    tolérance à trancher (ARBITRAGES.md, « Constats compteur de
    phrases »).

Les questions propres à `ASEQ` sont dans SEQUENCEUR.md.

## Références

- `cabl` (shaduzlabs, C++) et `maschine.rs` (Rust) : format des rapports
  HID de la MK2.
- Manuel Digitakt II OS 1.17
  (`refs/Digitakt-2-User-Manual_ENG_OS1.17_260930.pdf`) : §10.2.3,
  §10.2.4, §14.4, §14.8.1, annexe B (CC).
- Vault music : `digitakt/kb/fiches/5-midi/06-controleur-maschine.md`,
  `digitakt/kb/fiches/2-patterns/02-midi-config.md`,
  `digitakt/kb/fiches/5-midi/01-cc-nrpn.md`, `digitakt/doctrine.md`.
- EZBOT, « This Arpeggiator Technique Is YOUR Sequencer » (Digitone,
  2022), <https://www.youtube.com/watch?v=26xQvmHsAbg> : source du mode
  `ASEQ`.
