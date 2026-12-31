---
tags: [projet, spec, journal, maschine, digitakt]
statut: journal
cree: 2026-12-26
---

# ARBITRAGES — mr-brain : cadrages, décisions, mesures et essais

Ce fichier est le journal du projet : les cadrages slice par slice, les
décisions datées de l'utilisateur, ce qui a été posé en codant sans
confirmation, les mesures (horloge, pression des pads, pan, Overwitch,
rendu des écrans) et les retours d'essai.

- **D'où il vient** : c'est le texte de `SPEC.md` tel qu'il était le
  2026-12-26 (v0.67.0), déplacé ici en entier quand la spec a été
  réduite à la description de l'outil. Les titres sont gardés mot pour
  mot : un renvoi « SPEC.md § Slice 33 » ou « SPEC, question 15 » du
  code, du CHANGELOG, du guide ou d'un autre projet se lit ici.
- **Ce qui fait foi** : [SPEC.md](SPEC.md) pour ce que fait l'outil et
  pour la cible, [SEQUENCEUR.md](SEQUENCEUR.md) pour le mode `ASEQ` ; ce
  fichier pour le pourquoi, le quand et les chiffres. Les descriptions
  qu'on lit ici sont celles du jour où elles ont été écrites ; elles ne
  sont plus tenues à jour, et plusieurs se contredisent d'une slice à
  l'autre (la plus récente l'emporte).
- **Pour la suite** : un nouveau cadrage ou un nouvel arbitrage s'ajoute
  ici, dans la section de sa slice ou dans une section neuve ; la
  description qui en découle va dans `SPEC.md`.

## En une phrase

Un Raspberry Pi, sans Mac ni logiciel Native Instruments, lit la Maschine MK2
en HID brut (pads, boutons, encodeurs) et pilote ses LED et ses deux écrans.
Il se cale sur l'horloge MIDI de la Digitakt II et lui envoie des notes
quantizées, du note repeat et des CC. Il affiche aussi BPM, paramètres et
position dans la phrase de 32/64 mesures.

```
Maschine MK2 --USB HID--> Raspberry Pi (mr-brain) --USB MIDI--> Digitakt II
   pads, boutons,          horloge suivie (PLL),       notes, CC, Program Change
   encodeurs               quantize, note repeat,  <--  clock 24 ppqn, Start/Stop,
   <-- LED, 2 écrans       phrases, rendu écrans        Program Change
                                  ^
                                  | git (à la maison, au démarrage)
                           mr-brain/projects/*.yaml, convertis depuis la doctrine du set
```

Un seul mode depuis la slice 8 (2026-11-09) : les pads jouent un kit en
tranches façon **MPC** ou un **clavier** calé sur la banque, bascule à
PAD MODE ; le contexte suit la DT2, et on enregistre mélodies et
mouvements de paramètres en LIVE REC sur la DT2 (live et design
fusionnés, cf. Mode unique et pads MPC). Aucun écran, clavier, front web ni
Wi-Fi sur scène : la MK2 est la seule interface, projet choisi à
l'encodeur maître.

Prototypage d'abord sur le Mac, avec le même code et le même câblage logique.
Le portage sur le Pi vient en fin de MVP.

## D'où on part

- **7.D (vault music)** : la MK2 joue déjà la DT2 via le Mac, en mode MIDI
  par Controller Editor, avec le template `digitakt/maschine/DT2 Pads.ncm2`
  et un routeur mido. Fiche : `digitakt/kb/fiches/5-midi/06-controleur-maschine.md`.
  Limites : il faut le Mac et Controller Editor, sans horloge, sans
  quantize, sans écrans.
- **7.E (vault music)** : `scripts/dt2_midi.py` suit déjà l'horloge de la
  DT2 (24 ppqn, 6 clocks par double-croche, Start/Stop) pour rejouer une
  track en LIVE REC. Pièges déjà constatés et repris ici (fiche
  `digitakt/kb/fiches/2-patterns/02-midi-config.md`) :
  - Elektron Transfer ouvert fait perdre la moitié des clocks USB ;
  - la DT2 envoie ses clocks en continu, même à l'arrêt ;
  - la gigue USB est d'environ ±1 ms.
- **Chat de cadrage du 2026-11-09** : clock + quantize + note repeat,
  écrans, compteur de phrases. Le présent document l'arbitre.

## Périmètre

### Dans le MVP (choisi le 2026-11-09)

1. **Pads → notes DT2 + LED** : reprise des 8 dispositions du template
   `DT2 Pads` (groupe A rythmique notes 0-15 = tracks, groupes B-H
   chromatique et modes), même code couleur, vélocité depuis la pression.
2. **Horloge + quantize + note repeat** : suivi de la clock DT2 avec
   verrouillage de phase, quantize « nearest » réglable à la volée, note
   repeat sur pad maintenu, swing.
3. **Écrans** : écran gauche = contexte (BPM, pattern, quantize, position) ;
   écran droit = 8 encodeurs → 8 paramètres DT2 en CC, avec soft-takeover.
4. **Compteur de phrases 32/64** : mesure et phrase depuis le Start, remise à
   zéro manuelle et automatique sur Program Change, LED Group A-H, compte à
   rebours avant le cap.
5. **Deux modes, live et design** (ajouté le 2026-11-09), nettement
   distincts à l'écran et dans le comportement des contrôles.
   **Fusionnés le 2026-11-09** (slice 8) : un seul mode, pads MPC ou
   clavier à PAD MODE (cf. Mode unique et pads MPC).
6. **Projets** (ajouté le 2026-11-09) : conversion de la doctrine d'un set
   (front matter + `solaris.json`) en fichier projet, commit dans
   `mr-brain/projects/`, récupération par git au démarrage du Pi, choix du
   projet à l'encodeur maître.

### Hors périmètre (pas de pré-construction)

- **Front web, mobile ou non** : écarté le 2026-11-09, la MK2 suffit à
  choisir le projet et à régler la session.
- **Wi-Fi sur scène, point d'accès** : le réseau ne sert qu'à la
  synchronisation git, à la maison.
- Édition de la config depuis le Pi : on modifie la doctrine sur le Mac,
  on reconvertit, on commite. Les réglages de session (quantize, swing,
  longueur de phrase) se font à la MK2 et ne sont pas réécrits dans le
  projet.

- Tout ce qui demande un état renvoyé par la DT2 au-delà de la clock, du
  transport, des Program Change et des notes : noms de samples, valeurs
  réelles des paramètres, pattern en cours de lecture.
- Microcontrôleur (Teensy, ESP32) : écarté pour le MVP, le HID des écrans y
  serait trop coûteux à porter.
- Audio (sauf la capture du main pour le journal de session, slice 25,
  révisé le 2026-11-26, et le départ d'effet, slice 26, en cadrage
  depuis le 2026-11-30), sampling, navigateur de samples, séquenceur
  propre (sauf la grille de pas du mode STEP, slice 27, levé le
  2026-12-07 : 1, 2 ou 4 mesures tenues et rejouées par le Pi, et le mode
  ASEQ, slice 30, cf. [SEQUENCEUR.md](SEQUENCEUR.md)).
- Maschine MK3, Mikro, Maschine+ : MK2 seulement.

## Décisions arbitrées

| Sujet | Décision | Pourquoi |
|---|---|---|
| Matériel | Raspberry Pi 3 Model B (Linux), prototypage sur Mac | HID et écrans en Python ; MK2 + DT2 disponibles ; Pi 3B déjà en main, retenu le 2026-11-10 (question 5) |
| Langage | Python 3.12, paquet autonome `mr-brain` | même outillage que le vault (ruff, mypy strict, pytest, Pydantic) |
| Indépendance | aucun import depuis `music/scripts/` | le Pi ne déploie que `mr-brain/` ; les constantes utiles (6 clocks par pas, message sysex Transfer) sont recopiées et citées |
| Maître d'horloge | la DT2 mène (Clock Send + Transport Send) ; le Pi ne fait que suivre | les notes restent alignées sur les trigs de la DT2 |
| MIDI | `mido` + `python-rtmidi` (CoreMIDI sur Mac, ALSA sur Pi) | déjà éprouvé en 7.E |
| HID | `hidapi` (bindings Python `hid`, module `hidraw` sous Linux) | le même code sur Mac et sur Linux (hidraw) |
| Rendu écrans | Pillow, image 1 bit, thread dédié | la boucle MIDI ne doit jamais attendre le rendu |
| Configuration | `config/default.yaml` (matériel, dispositions, page d'encodeurs) + un `projects/<set>.yaml` par set, validés par Pydantic | modifiable sans toucher au code |
| Canal de jeu | AUTO CHANNEL de la DT2 sur le **canal 16** (décidé le 2026-11-09 ; c'était 10 en 7.D) | sur un canal partagé l'AUTO CHANNEL l'emporte : seule la track 16, jouée depuis la DT2, perd son canal propre |
| Source d'un projet | la doctrine du set (front matter `mrbrain:`) + le `library/lives/<set>.json` qu'elle référence ; convertis sur le Mac | un seul hub par donnée, pas de recopie des tonalités et tempos à la main |
| Transport des projets | git : le Pi clone `oalam/musiclib` en partiel (`--filter=blob:none --sparse`, dossier `mr-brain/` seul), `git pull` au démarrage si le réseau répond, sinon dernière copie locale | le dépôt fait 677 Mo, le Pi n'en prend que `mr-brain/` ; le même mécanisme met à jour le code |
| Accès GitHub du Pi | clé de déploiement en lecture seule | moindre privilège, le Pi ne pousse jamais |
| Interface | la MK2 seule, aucun front web | décidé le 2026-11-09 |
| Modes | un seul mode ; pads MPC (kit en tranches, table `mpc`) ou clavier, bascule PAD MODE | décidé le 2026-11-09 (slice 8) : live et design ne se distinguaient plus, la disposition Drums ne servait pas |

## Architecture

### Fils d'exécution

| Fil | Rôle | Contrainte |
|---|---|---|
| HID in | lit les rapports MK2 (pads, boutons, encodeurs), pousse des évènements typés dans une file | poll serré, aucun traitement lourd |
| MIDI in | callback rtmidi : clock, Start/Stop/Continue, Program Change | horodate chaque tick avec `time.perf_counter_ns()`, rien d'autre |
| Moteur | consomme évènements et ticks ; quantize, repeat, phrases ; planifie les envois | seul propriétaire de l'état, pas de verrous éparpillés |
| Ordonnanceur | envoie les messages MIDI planifiés à l'instant cible | boucle à haute priorité, attente active sur les dernières centaines de µs |
| Rendu | dessine les écrans et les LED à partir d'instantanés de l'état | au plus 30 fps, seulement sur changement |

### Cœur pur et testable

Le moteur ne connaît ni HID ni MIDI. Il reçoit des évènements horodatés
(`PadPressed`, `ClockTick`, `Start`, `ProgramChange`…) et rend des
messages datés. On le teste avec une horloge simulée, sans matériel.

```
mr-brain/
├── SPEC.md, CHANGELOG.md, pyproject.toml, README.md
├── config/default.yaml           # matériel, dispositions, page d'encodeurs
├── projects/solaris.yaml         # généré par convert, commité, lu par le Pi
├── src/mr_brain/
│   ├── convert.py                # doctrine (front matter) + lives JSON → projet (Mac)
│   ├── project.py                # modèle Pydantic du projet, chargement
│   ├── selection.py              # liste des projets, dernier joué (6.C)
│   ├── session.py                # derniers réglages par projet (state/)
│   ├── journal.py                # journal de session : une ligne JSON par événement (25.A)
│   ├── state_sync.py             # synchro Mac / Pi des sessions et presets (SSH)
│   ├── presets.py                # banques sauvées : presets d'arpège (state/arp-presets.json), séquences d'ASEQ (state/aseq-<projet>.json)
│   ├── modes.py                  # bascule live / design
│   ├── hid_mk2.py                # rapports HID MK2 : parse entrée, LED, écrans
│   ├── display.py                # Pillow 1 bit → octets écran
│   ├── midi_io.py                # ports DT2, callback clock
│   ├── clock.py                  # suivi d'horloge + PLL, BPM, position
│   ├── quantize.py               # nearest / grille / off, swing
│   ├── repeat.py                 # note repeat
│   ├── phrase.py                 # mesure / phrase / reset
│   ├── loop.py                   # boucle de gestes : gestes gardés, annuler / rétablir (22)
│   ├── layouts.py                # dispositions A-H (portées de DT2 Pads)
│   ├── engine.py                 # assemble le tout, état unique
│   ├── render.py                 # pages d'écran et LED
│   └── main.py                   # CLI, fils, arrêt propre
└── tests/                        # miroir de src/
```

## Démarrage et choix du projet

1. Le Pi démarre et le service `mr-brain` se lance. Dès que la MK2 répond,
   les deux écrans montrent l'accueil (v0.47.0) : `MK BRAIN` à cheval sur
   les deux écrans, `MASCHINE MK2` / `DIGITAKT II` et la version dessous,
   pendant 2,5 s (`play.splash_ms`) ou jusqu'au premier appui. Le jeu
   tourne déjà dessous : rien n'est retardé.
2. Synchronisation : si le réseau répond (Wi-Fi ou Ethernet de la maison),
   `git pull` du dossier `mr-brain/` (projets et code), avec un délai
   maximum de 10 s. Sinon, on garde la copie locale. L'écran affiche
   `sync ok · a1b2c3d` ou `hors ligne · copie du 2026-11-08`.
3. Écran de **sélection de projet** :
   - l'encodeur maître fait défiler la liste de `projects/*.yaml`, avec le
     nom, la date du commit et le nombre de banques ;
   - un appui sur l'encodeur charge le projet ;
   - le dernier projet joué est présélectionné : un seul appui suffit sur
     scène.
4. Le Pi entre en mode **live**, prêt dès que la DT2 envoie sa clock.

Changer de projet en cours de route : SHIFT + BROWSE ramène à la sélection.
Refusé en mode live tant que le transport tourne.

Le code n'est mis à jour qu'au démarrage, jamais pendant le jeu. Un code qui
ne démarre pas après un pull revient au commit précédent.

### Service et retour arrière (slice 7, décidé le 2026-11-10)

Fichiers dans `deploy/` : `mk-brain.service` (systemd), `sync.sh` (avant
chaque lancement), `run.sh` (lancement), `stopped.sh` (après chaque arrêt),
`mk-brain-pull.service` et `pull.sh` (mise à jour à l'arrivée du réseau),
`99-mk-brain.rules` (udev). État local dans `state/` (ignoré par git),
statut de synchro dans `/run/mk-brain/sync` (effacé à l'extinction).

1. **Synchro, une fois par démarrage du Pi, sans retarder le jeu** (révisé
   le 2026-11-11 : le service attendait le réseau, boot en 65,6 s pour un
   objectif de 30 s). `mk-brain.service` ne dépend plus du réseau et lance
   la copie locale tout de suite. `mk-brain-pull.service` (oneshot, après
   `network-online.target`) lance `pull.sh` : `git pull --ff-only` limité
   à 30 s ; si `mr-brain/` a changé, `pip install -e .` quand
   `pyproject.toml` a bougé, puis **une relance du service** (coupure de
   quelques secondes, une trentaine de secondes après le boot). Un commit
   du reste du dépôt ne relance rien. Sans réseau, rien ne se passe. Le
   statut écrit est `sync a1b2c3d`, `offline 2026-11-08` (date du commit
   local) ou `back a1b2c3d` après un retour arrière ; il s'affiche en haut
   à droite de l'écran de sélection, vide tant que le pull n'a pas eu lieu.
2. **Lancement** (`run.sh`) : `mr-brain play` reçoit le commit courant dans
   `MRBRAIN_COMMIT`. Dès que la boucle principale tourne, il écrit ce commit
   dans `state/last_good` et remet `state/fails` à zéro : c'est la preuve
   que ce code démarre.
3. **Échec** : après chaque arrêt en erreur, `stopped.sh` incrémente
   `state/fails`. systemd relance au bout de 3 s. Au lancement suivant,
   `sync.sh` revient à `state/last_good` (`git reset --hard`) si `fails`
   vaut 2 ou plus **et** que `mr-brain/` diffère de `last_good`. Si le
   code est celui de `last_good`, la panne vient de l'environnement
   (MK2 ou DT2 débranchée) : on relance sans toucher au code.
   **Matériel absent** (révisé le 2026-11-11 : le Pi avait tiré un
   nouveau commit sans MK2 ni DT2 branchées, deux échecs « aucun port
   Digitakt » l'avaient ramené au commit précédent) : quand la MK2 n'est
   pas visible en HID ou qu'aucun port MIDI ne porte le nom de la DT2,
   `mr-brain` sort avec le code **3** (`boot.EXIT_NO_HARDWARE`), que
   `stopped.sh` ne compte pas. Le service relance toutes les 3 s et
   attend le branchement, sans retour arrière. Les autres erreurs
   (code 2, exception non prévue, signal) comptent toujours. Limite
   acceptée : un code tiré qui casserait la détection du matériel
   lui-même ne déclencherait plus le retour arrière.
4. **Arrêt propre** : `SIGTERM` (arrêt du service, extinction du Pi) est
   traité comme Ctrl-C : session sauvegardée, LED et écrans éteints. Les
   deux signaux lèvent un drapeau que la boucle de jeu lit, sans exception
   (v0.30.6) : une exception levée par le signal tombait pendant la
   sauvegarde et la faisait perdre, vu sur le Pi le 2026-11-11.
   Couper le courant sans extinction reste le cas de la scène : la carte SD
   n'est protégée que par la journalisation d'ext4 (système en lecture seule
   hors périmètre tant que le `git pull` au démarrage écrit sur la carte).
5. **Extinction depuis la MK2** (décidé le 2026-11-11) : **SHIFT + ERASE
   tenus 2 s**, sous le service du Pi seulement (`MRBRAIN_COMMIT` posé ;
   sans effet sur le Mac). L'écran affiche `POWER OFF: hold 2 s`, relâcher
   avant annule. Au bout de 2 s : session sauvegardée, LED éteintes, les
   écrans gardent `POWER OFF` / `unplug in 15 s` (la MK2 reste alimentée
   et conserve l'image une fois le Pi arrêté), puis `sudo systemctl
   poweroff`. Le délai de 15 s est une marge, à confirmer par mesure.

## Mode unique et pads MPC (slice 8, décidé le 2026-11-09)

**Fait foi sur les sections « Modes : live et design », « Pads en live » et
« Affectation des contrôles »**, qui décrivent l'état jusqu'à la slice 6 et
restent comme historique. Ordre : la slice 8 passe **avant** le portage Pi
(slice 7).

### Pourquoi

- La disposition rythmique « Drums » (groupe A, pad n = track n) ne sert
  pas au jeu : elle frappe chaque track à sa hauteur d'origine, une voix
  par track. Le **mode MPC** la remplace : un kit joué en tranches, sur les
  tracks de la grille (doctrine §1), sans rien changer aux canaux.
- Les deux modes ne se distinguent presque plus : le design suit déjà les
  PC d'une autre banque, la MK2 suit la track active de la DT2 (v0.20.0),
  et la bascule MPC ↔ clavier rend inutile de réserver une disposition au
  live. **Live et design fusionnent** : la seule bascule est celle des
  pads, à PAD MODE.

### Pads : deux dispositions, PAD MODE bascule

| | **MPC** (au chargement) | **Clavier** |
|---|---|---|
| Pad | joue l'entrée de la table `mpc` : canal de sa track + note de sa tranche | joue la disposition de la banque (chromatique, gammes B-H) sur la **track sélectionnée** |
| Couleurs | celle de l'entrée, × `dim` au repos, pleine à la frappe | rôles de la note (tonique, tierce, quinte, hors gamme éteint), comme le design |
| Flèches de transport | sans effet | octave ±4 |
| Écran gauche | vue « live » : pattern, track, mutes, compteur | vue « design » : disposition, note jouée et degré, cadre (slice 9 : vue « live », cadre et frappe en note + degré) |

- **PAD MODE** bascule MPC ↔ clavier, LED pleine en clavier. Le cycle des
  dispositions passe par le menu GAMME seulement.
- La disposition du clavier reste calée sur le mode de la banque (5.D) ;
  GAMME la surcharge jusqu'au prochain changement de banque.
- Une note tenue au moment de la bascule s'éteint sur le canal et la note
  où elle est partie (pas de note bloquée).
- Un PC ne remplace la banque courante que si la DT2 change de banque et
  pas vers celle déjà choisie : GROUP A pendant que la DT2 joue E, puis
  D02, garde A (règle de la 5.D, précisée au code le 2026-11-09).
- Au chargement d'un projet : MPC. La session retient la dernière
  disposition du clavier, pas la bascule.

**Table `mpc` de `config/default.yaml`** (routage minimal, choisi le
2026-11-09) : 16 entrées `{pad, track, note, label, color}`. Le canal
est celui de la track (`TRACK n CHANNEL` = n).

**Table revue le 2026-11-13 (v0.50.0, demande de l'utilisateur, à
essayer) : un pad par track, note 60 pour tous.** Lecture MPC (rangée du
bas = pads 1-4) :

```
 BL  T13   ML  T14   FX  T15   AUTO T16
 BS  T9    ST  T10   PD  T11   VX  T12
 DL  T8    PC  T4    BR  T7    CY  T6
 BD  T1    RM  T2    SD  T3    HH  T5
```

- Rangées du bas rangées pour le finger drumming (arbitré le 2026-11-13) :
  kick et rumble à gauche, snare et hat à droite, la perc au-dessus du
  rumble, la cymbale au-dessus du hat ; tracks 9 à 16 dans l'ordre.

- Pad 16 : la track 16 est celle de l'AUTO CHANNEL, il joue donc la
  track active de la DT2 (label `AUTO`, magenta). La validation ne refuse
  plus cette track.
- Couleurs par parenté, données par l'utilisateur le 2026-11-13 et
  propres au mode MPC (`track_colors` reste la couleur des tracks sous
  MUTE et SELECT) : pads 1, 2 et 9 rouges (`BD`, `RM`, `BS`) ; 3 et 6 orange (`SD`, `PC`) ; 4, 7 et 8
  jaunes (`HH`, `BR`, `CY`) ; 10 bleu (`ST`) ; 11 à 14 cyan (`PD`, `VX`,
  `BL`, `ML`) ; `DL` vert, `FX` blanc, `AUTO` magenta.
- Les tranches 2 et plus ne sont plus jouées aux pads du mode MPC (plus
  de `BD2`, `SD2`, `OH` séparés, donc plus de choke OH / CH aux pads) ;
  elles restent accessibles au clavier (PAD MODE) sur la track choisie.
- La table reste libre dans la config : le kit par tranches ci-dessous
  peut y être remis.

Kit d'origine (2026-11-09, remplacé le 2026-11-13) :

```
 CR  T6/60   RD  T6/61   CH2 T5/63   OH2 T5/64     cymbales / variantes
 LT  T4/61   MT  T4/62   HT  T4/63   OH  T5/62     toms, open hat
 RS  T4/60   CP  T3/62   SD2 T3/61   CH  T5/61     rim, clap, snare 2, hat
 BD  T1/60   BD2 T1/61   SD  T3/60   CH1 T5/60     kick, kick long, snare, hat
```

- Couleurs : BD rouge ; SD, SD2, CP, RS orange ; CH jaune ; OH blanc ;
  toms bleu ; cymbales violet.
- Chaque track joue un **sample découpé en tranches** (machine SLICE,
  `SLICE` = `NOTE`) ; la note choisit la tranche. La note 60 joue la
  tranche 1 (vérifié le 2026-11-10, question 17). Au-delà de la dernière
  tranche, la note reboucle (grille de 6 : 66 rejoue la tranche 1) : la
  grille d'un sample doit compter au moins autant de tranches que ses
  pads dans la table.
- **Choke gratuit** : une track ne joue qu'une voix, OH coupe CH (T5),
  le clap coupe la snare (T3), un tom coupe le précédent (T4). Assumé.
- Vélocité depuis la pression, quantize et note repeat **globaux**, comme
  aujourd'hui ; chaque coup répété part sur le canal de son pad.
- À la frappe, l'écran gauche affiche le label et la cible (`CH1 T05 60`).

**Hors périmètre de la slice 8** (notés, pas pré-construits) :
- options par pad (quantize, repeat automatique, sans retrig : question 3) ;
- round-robin sur deux tracks, un pad vers plusieurs cibles (stack), layer
  ou CC par la pression (question 4) ;
- plusieurs tables `mpc` ou une table par projet ; rechargement à chaud de
  la config.

### Modifieurs, banque, encodeurs : un seul comportement

- **SELECT + pad n** : track n pour les encodeurs et le clavier, quelle
  que soit la disposition. **SELECT + pad 16** = l'AUTO CHANNEL, donc la
  track active de la DT2 (comme le design). Un bouton tourné sur la DT2
  sélectionne sa track (v0.20.0, inchangé).
- **MUTE + pad n** : mute de la track n (pad 16 refusé, inchangé).
- **PATTERN + pad n** : pattern n de la banque courante (PC), toujours
  permis. **Retiré à la slice 9** : PATTERN non affecté.
- Pendant SELECT, MUTE ou PATTERN tenus, les pads montrent la grille des
  tracks (`track_colors`), pas la table `mpc` : pad n = track n. Sous
  PATTERN (retiré à la slice 9) (pad n = pattern n de la banque courante), seul le pad du
  pattern en cours est allumé, les autres éteints (demandé le 2026-11-10) ;
  tout éteint si le pattern en cours n'est pas dans la banque courante.
- **Banque courante, une seule** : suivie par PC (la DT2 la donne), ou
  choisie par **GROUP seul** (sans envoi). Elle règle la tonique, le mode,
  la disposition du clavier, la phrase et la banque de PATTERN + pad.
  PATTERN + GROUP disparaît (doublon). GROUP ne touche que l'état du Pi :
  un appui par erreur ne change aucun son.
- **LED GROUP** : transport lancé, le compteur de phrases ; arrêté, les
  banques du projet (choisie en blanc), comme le design. **Slice 9** :
  arrêté, la banque courante seule.
- **Encodeurs** : CC sur le canal de la track sélectionnée (ou l'AUTO
  CHANNEL pour la 16). En LIVE REC, les CC reçus sur le canal de la track
  active s'enregistrent en p-locks (vérifié) ; sur une track non active
  aussi : en SOLO, les tracks du groupe enregistrent toutes les mêmes
  p-locks (constaté par l'utilisateur le 2026-11-11, question 16).
- **Clavier** : notes sur le canal de la track sélectionnée, l'AUTO
  CHANNEL pour la 16. Les notes reçues sur le canal d'une track non
  active s'enregistrent sur cette track en LIVE REC (vérifié le
  2026-11-10, question 16).

### Ce qui disparaît

- La bascule SHIFT + CONTROL 1 s, la confirmation à l'encodeur maître,
  `modes.py`, la clé `play.mode`, le verrou « live locked ». Le bouton
  CONTROL redevient non affecté.
- La quantize propre à chaque mode : **une seule quantize**, au réglage
  `play.quantize` (1/16) au chargement, GRID la fait défiler. À couper
  (GRID → off) avant un LIVE REC, la DT2 quantize l'enregistrement
  (décision de la slice 3 inchangée). L'indicateur `Qoff` / `Q16` reste
  dans le bandeau des deux vues.
- Le rappel `DT2 en LIVE REC ?` du design.
- La disposition rythmique « Drums » (groupe A) : `layouts` ne garde que
  B-H, la table `mpc` prend sa place.

Restent refusés transport lancé : SHIFT + BROWSE (sélection de projet).
Le menu (boutons d'écran 1-4 : GAMME, TRACK, QUANT, PHRASE) est
accessible dans les deux vues ; NOTE REPEAT garde la priorité.

**Compatibilité** : les sessions écrites avant la slice 8 se relisent
(`extra = "ignore"`, champs en trop ignorés) ; `design_bank` et `bank`
convergent sur la banque courante, le premier présent l'emporte.

### Préalable : sonde LIVE REC (passée le 2026-11-10, notes validées)

`scripts/dt2_mpc_probe.py` (vault, hors `mr-brain/`), DT2 en LIVE REC :

1. `channels` : notes 60 sur les canaux 1, 3 et 5, track 9 active. Les
   trigs s'écrivent-ils sur T1, T3 et T5 ? (question 16)
2. `slices --channel 5 --base 60` (puis `--base 0`) : quelle note joue la
   tranche 1, et la relecture rejoue-t-elle la même tranche ? (question 17)

Si 1 échoue : le MPC reste jouable, l'enregistrement d'un kit en un geste
passe par une capture côté Pi puis une réinjection track par track sur
l'AUTO CHANNEL (slice à part). Si la tranche ne s'enregistre pas : CC du
paramètre `SLICE` envoyé juste avant la note (p-lock), CC à chercher dans
l'annexe B.

### Critère de fin

Sur la DT2, kit de tranches chargé sur T1, T3, T4, T5, T6 : les 16 pads
jouent leur tranche, OH coupe CH ; PAD MODE passe au clavier sur la track
sélectionnée et revient sans note bloquée ; GROUP et PC changent la
banque dans les deux dispositions ; plus aucune trace des modes à l'écran.

## Slice 9 : perform, PATTERN retiré, écrans du clavier (décidé le 2026-11-10)

**Fait foi sur « Mode unique et pads MPC »** pour les points ci-dessous.

- **Révisions du 2026-11-11** (demandées à l'essai sur le Pi, font foi sur
  les points de cette section et des précédentes qu'elles contredisent) :
  - **mode affiché** : l'étiquette en bas à gauche montre `MUTE` ou
    `SELECT` tant que le bouton est tenu, sinon `SOLO`, `KEYS` ou `MPC` ;
    plus de message qui répète le mode (`MPC`, `SOLO`, `SOLO off`
    supprimés ; au passage en clavier, seul le nom de la gamme) ;
  - **SELECT tenu** : seul le pad de la track sélectionnée est allumé,
    les autres éteints (plus de couleur × `dim`), comme sous MUTE ;
  - **SHIFT + encodeur = réglage temporaire**, sur tous les paramètres et
    plus seulement le PB : chaque paramètre tourné SHIFT tenu revient à sa
    valeur d'avant au relâché de SHIFT (CC renvoyé), cumulable sur
    plusieurs encodeurs et, en SOLO, sur toutes les tracks du groupe. Le
    PB reste réservé à SHIFT et revient au centre. Sans SHIFT, rien ne
    change : le réglage est gardé ;
  - **LED GROUP, transport lancé** : blocs passés en vert fixe, bloc en
    cours clignotant au temps (allumé la première moitié de chaque temps),
    en vert, puis en orange (`leds.phrase_warn`) la dernière mesure avant
    un cap (16, 32, 64) ;
  - **LED PLAY** : clignote au tempo, allumée la première moitié de chaque
    temps, transport lancé ; éteinte à l'arrêt (elle ne pulsait que sur le
    1 de la mesure).
- **PATTERN non affecté** : la DT2 seule change de pattern. PATTERN + pad
  joue le pad comme sans modificateur ; LED PATTERN éteinte (slice 11 :
  PATTERN devient l'entrée du mode `ARPG`). Le prochain
  pattern affiché (`> D07`) ne vient plus que de la DT2.
- **LED GROUP** : transport arrêté, seule la banque courante (PC reçu ou
  GROUP seul) est allumée, en `leds.bank` ; les autres éteintes. Transport
  lancé, le compteur de phrases inchangé.
- **Perform par SHIFT + pad tenu** : essayé puis **retiré le 2026-11-10**
  (SHIFT réservé au PB) ; SHIFT + pad joue le pad. Le perform passe par
  SOLO seul (ci-dessous). Au relâché, aucune valeur ne revient (précisé le
  2026-11-10).
- **Écrans du clavier = ceux du MPC** : bandeau gauche (pattern, track,
  mutes), bandeau droit (mesure, phrase, barre). Restent propres au
  clavier : le cadre, la frappe en note et degré (`Db6 minor 3rd` sur une
  barre de vélocité, sous le pattern) et `oct +1` à droite. Menu (GAMME,
  TRACK, QUANT, PHRASE) et fiche de banque retirés de l'écran : le menu
  reste aux boutons d'écran 1-4 et à l'encodeur maître, sa valeur passe
  1,5 s dans le bandeau gauche.

- **Perform : SOLO** (décidé le 2026-11-10). SOLO bascule le mode, LED
  SOLO pleine quand il est mis ; **PAD MODE en sort** aussi, sans changer
  la disposition (MPC ou clavier). Les pads ne jouent plus : **pad n =
  track n**, en MPC comme en clavier (la table `mpc` n'y sert pas), pad 16
  refusé. Un tap ajoute la track au groupe, un second tap la retire ; les
  encodeurs agissent sur toutes les tracks du groupe (une fois par track),
  sans rien tenir, et la valeur reste. Groupe vide = track sélectionnée.
  Sortie : groupe vidé, pads rejoués. SELECT et MUTE + pad gardent leur
  rôle. Écran : la première track du groupe et ses faders, `x2` devant son
  code s'il y en a plusieurs.
  **Couleurs sous SOLO**, à la place de celles du MPC et du clavier : pads
  en bleu très faible (`leds.perform_idle`), pads du groupe en vert vif
  (`leds.perform_on`). **Anti-rebond** (constaté à l'essai : un tap
  basculait plusieurs fois en levant le doigt) : un appui sur un pad
  relâché depuis moins de `play.tap_debounce_ms` (150 ms) est ignoré ;
  **étendu le 2026-11-10 à MUTE + pad et SELECT + pad** (un mute
  rebondissait en démute).
- **Mode courant toujours affiché** (2026-11-10) : `MPC`, `KEYS` ou `SOLO`
  en vidéo inverse, en bas à gauche du bandeau gauche, mutes et messages
  décalés à sa droite ; les divisions du NOTE REPEAT s'arrêtent au-dessus
  pour le laisser visible. Seule la sélection de projet (écran entier) le
  masque. **Déplacé le 2026-11-11** en haut à droite du bandeau droit (cf.
  Écrans, revue du 2026-11-11).

**Critère de fin** : sur la DT2, SOLO, taps sur les pads 3 et 7, CUT
tourné : le filtre de T3 et T7 bouge, aucune note ; PAD MODE sort de SOLO
(`MPC` ou `KEYS` affiché) ;
PATTERN + pad joue ; transport arrêté, une seule LED GROUP ; en clavier,
les écrans sont ceux du MPC encadrés.

## Slice 10 : aftertouch (décidé le 2026-11-11)

La pression d'un pad tenu module sa track : la MK2 la mesure en continu
(12 bits, environ 755 relevés par seconde), mr-brain l'envoie en
**aftertouch de canal** sur le canal de la track du pad.

- **Toujours actif**, en MPC comme au clavier, sans geste ni réglage à la
  MK2. Il n'agit que si le preset de la track assigne des paramètres à
  l'aftertouch (page de modulation de la DT2, comme MW, BC et PB).
- **MPC** : chaque pad joue sa track sur son canal, donc chaque pad a son
  aftertouch. **Clavier** : tous les pads jouent la track sélectionnée,
  la pression la plus forte des pads tenus l'emporte.
- **La frappe n'en envoie pas** : un pad compte `aftertouch.delay_ms`
  (120 ms) après sa note, et seulement au-dessus de `aftertouch.threshold`
  (2350 sur 4095, baissé à 1800 le 2026-12-28, voir plus bas) ; `full_scale` (3000) donne 127, en ligne droite entre
  les deux. Seuils **réglés sur une mesure de la MK2 le 2026-11-11**
  (capture guidée sur le Pi, un seul joueur) : frappes de 54 à 80 ms,
  pics de 2553 à 3203 ; pad tenu sans forcer, médianes de 1340 à 2263,
  pointe 2334 ; pad enfoncé au maximum confortable, médianes de 2882 à
  3171, pointe 3213. La course utile est donc étroite : 3000 − 2350 =
  650 unités pour 127 valeurs. **Le 2026-12-28, seuil baissé à 1800** sur
  retour d'essai avec `miss-tables` (il fallait trop appuyer) : milieu
  de la plage d'un pad tenu sans forcer, course utile de 3000 − 1800 =
  1 200 unités ; un pad tenu fermement module donc déjà. Valeurs d'avant, choisies sans mesure :
  80 ms, 900, 3600 (un pad simplement tenu envoyait déjà de l'aftertouch
  et 127 n'était jamais atteint).
- **Débit** : un message par canal au plus toutes les
  `aftertouch.interval_ms` (10 ms, soit 100 par seconde et par canal),
  seulement si la valeur change ; le retour à 0 au relâché part tout de
  suite.
- **NOTE REPEAT** : les coups répétés n'en envoient pas, leur pression
  règle déjà la vélocité (question ouverte 4, tranchée ainsi).
- Rien à l'écran ni aux LED. Hors périmètre : aftertouch polyphonique
  (la DT2 ne le reçoit pas, à ma connaissance), pression vers un CC.

**Critère de fin** : sur la DT2, un preset dont l'aftertouch ouvre le
filtre ; frapper le pad ne change pas le timbre, appuyer plus fort en le
tenant l'ouvre, relâcher le referme.

## Slice 11 : arpégiateur (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : mode ARPG, track 10, division 1/16, ordre montant, 2 octaves.
Les pads Bb, Db et F tenus jouent Bb3 Db4 F4 Bb4 Db5 F5 en boucle, une
note par double croche, calée sur l'horloge de la DT2. Appuyer plus fort
sur un pad accentue sa note.

**Arbitré le 2026-11-11** :

- **Un mode à part, `ARPG`, sur le bouton PATTERN** (libre depuis la
  slice 9). Il s'ajoute à `MPC`, `KEYS` et `SOLO` ; l'étiquette du mode
  affiche `ARPG`, la LED PATTERN est allumée.
- **Pads** : le clavier de `KEYS` (gamme de la banque, track sélectionnée,
  octave par les flèches de transport). Les pads tenus ne sonnent pas en
  accord : ils forment l'arpège. L'arpège **remplace** donc le repeat
  d'accord ; pas de NOTE REPEAT d'accord dans ce mode.
- **Réglages par menus contextuels**, propres au mode : les 8 boutons
  au-dessus des écrans et les encodeurs changent de rôle tant que `ARPG`
  est actif, et retrouvent le leur à la sortie.
- **La DT2 reçoit l'arpège comme des notes ordinaires** (note on, vélocité,
  note off à la durée du gate) sur le canal de la track : il s'entend, et
  s'enregistre en LIVE REC comme n'importe quelle frappe. Les CC des
  encodeurs partent comme d'habitude et s'enregistrent en p-locks.
- **Durée des notes (gate) réglable**, valeur de départ dans
  `config/default.yaml` (`arp.gate`).

**Validé le 2026-11-11** (repris du NOTE REPEAT quand c'est possible) :

- **Moteur** : celui du repeat (divisions, grille d'horloge, swing, envoi
  planifié). Première note sur la division la plus proche, puis une note
  par division. **Transport arrêté : pas d'arpège**, les pads jouent comme
  en `KEYS` (le Pi n'a pas d'horloge à lui).
- **Vélocité** de chaque note = pression courante de son pad, comme le
  repeat ; pas d'aftertouch pendant l'arpège.
- **Config sur PATTERN tenu** (révisé le 2026-11-11 après essai, v0.33.0 ;
  remplace la page `ARP` en tête des pages de son, où l'on entrait et
  sortait par BROWSE) : tant que PATTERN est tenu en `ARPG`, les écrans
  montrent la config (les 8 divisions en haut, la choisie inversée ;
  `ORD`, `OCT`, `GATE` en bas) et les encodeurs 1-3 la règlent. Relâché,
  les écrans principaux reviennent (pattern, mutes, compteur de phrases)
  et les encodeurs retrouvent la track ; BROWSE ne change que les pages
  de son.
- **8 boutons d'écran** : les 8 divisions du repeat, tant que le mode est
  actif, PATTERN tenu ou non (changer de division en jouant reste un geste
  à une main). Le menu GAMME, TRACK, QUANT, PHRASE n'a donc plus ses
  boutons d'écran en `ARPG` ; l'encodeur maître règle toujours l'entrée au
  focus.
- **Encodeurs 1-3, PATTERN tenu** : `ORD` (montant, descendant,
  aller-retour, ordre d'appui, aléatoire), `OCT` (1 à 3), `GATE` (10 à
  100 % de la division) ; les 5 autres sont sans effet pendant l'appui.
  Course propre à la config (v0.32.1, après essai : au pas d'un CC, 4 unités
  brutes, le moindre mouvement sautait plusieurs valeurs) : 24 unités
  brutes par valeur de `ORD` et `OCT`, 12 par pas de 5 % de `GATE`
  (`arp.raw_per_choice`, `arp.raw_per_gate_step`), à régler à la main.
- **Maintien** : NOTE REPEAT bascule le maintien (LED allumée). Maintenu,
  l'arpège continue pads relâchés ; un nouvel appui, tous pads relâchés,
  remplace les notes ; un appui pendant qu'un pad est tenu en ajoute.
  Limite connue : un accord tapé très bref (pads relâchés avant la fin de
  la fenêtre de vélocité) ne garde que sa dernière note.
- **Entrée et sortie** : un appui sur PATTERN entre ; en `ARPG`, un appui
  bref (moins de 300 ms, sans réglage pendant l'appui) sort vers `KEYS`,
  au relâché ; un appui long ou qui a servi à régler ne sort pas. PAD MODE
  sort aussi, vers `MPC`. La sortie coupe l'arpège et son maintien, note
  off envoyé.
- **Réglages gardés** dans la session (ordre, octaves, gate, division),
  valeurs de départ dans `arp:` de `config/default.yaml`.

**Hors périmètre** : motifs rythmiques (silences, liaisons : slice 12 ;
ratchets), accords plaqués, arpège en `MPC`, plusieurs arpèges à la fois, horloge
interne au Pi.

**Critère de fin** : DT2 lancée à 143 BPM, mode `ARPG`, trois pads tenus :
l'arpège tourne en 1/16 sans flam sur le kick ; changer la division, l'ordre
et le gate s'entend aussitôt ; en LIVE REC, le pattern relu rejoue les
mêmes notes ; PATTERN ramène au clavier sans note bloquée.

## Slice 12 : motifs de l'arpège (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : mode ARPG, division 1/16, pads Bb, Db et F tenus, motif `GALO`
(`X.xx X.xx X.xx X.xx`). Sur une mesure, la DT2 reçoit Bb accentué,
silence, Db, F, puis Bb accentué, silence, Db, F : le rythme vient du
motif, les notes de l'arpège. Sans motif (`OFF`), l'arpège joue comme en
slice 11, une note par division.

Un **motif** est une ligne de 16 pas, écrite en YAML, un caractère par pas
(les espaces ne comptent pas, ils séparent les temps) :

| Caractère | Pas | Effet |
|---|---|---|
| `x` | note | la note suivante de l'arpège, atténuée |
| `X` | note accentuée | la note suivante de l'arpège, à la pression du pad |
| `.` | silence | rien n'est joué |
| `-` | liée | la note précédente dure un pas de plus, sans nouvelle attaque |

**Arbitré le 2026-11-11** :

- **Bibliothèque en YAML, pas d'édition sur la machine** : les motifs
  nommés vivent dans `arp.motifs` de `config/default.yaml` (8 au départ),
  dans l'ordre du fichier. Le nom fait 4 caractères au plus (largeur de la
  case à l'écran) ; `OFF` est réservé à « pas de motif ».
- **Choix par l'encodeur 4, PATTERN tenu** : `MOT`, à la suite de `ORD`,
  `OCT` et `GATE`, même course (`arp.raw_per_choice`), borné, `OFF` en
  premier. L'écran droit montre le motif choisi en 16 cases sous les
  divisions.
- **Sur un silence, la note attend** : ni le silence ni la liée ne
  consomment de note. Bb Db F sur `x.xx` donne Bb, silence, Db, F ; toutes
  les notes tenues sonnent, la mélodie se décale contre le motif.
- **Accent par atténuation du reste** : un pas `X` part à la vélocité de la
  pression du pad, un pas `x` à `arp.unaccented` % de cette vélocité (70 au
  départ, jamais sous 1). Sans motif (`OFF`), rien n'est atténué.

**Tranché à l'écriture, à confirmer à l'essai** :

- **Motif calé sur la mesure**, pas sur le début de l'arpège : le pas joué
  est la position sur la grille de la division depuis le départ du
  transport, modulo 16. En 1/16 le motif fait une mesure et ses accents
  tombent toujours aux mêmes endroits, quel que soit l'instant où les pads
  sont posés ; dans une autre division il s'étire ou se resserre (1/8 :
  deux mesures ; 1/16T : 16 pas sur 12 par mesure, il tourne contre la
  mesure).
- **Liée = durée, pas glissé** : une note suivie de n pas `-` dure n pas
  de plus, puis son gate (`n × division + GATE`), coupée au plus tard
  juste avant le pas suivant. Un `-` sans note en cours (première note pas
  encore jouée, ou notes relâchées) vaut un silence. Le glissé façon
  Acid V (notes qui se chevauchent) n'est pas fait : il dépend de la
  réaction de la DT2 aux chevauchements, à vérifier sur la machine d'abord.
- **Longueur fixe de 16 pas**, au moins une note par motif ; un motif mal
  écrit (longueur, caractère inconnu, aucune note, nom trop long ou `OFF`)
  est refusé au chargement de la config.
- **Motif gardé dans la session** par son nom, valeur de départ
  `arp.motif` ; un nom disparu de la config retombe sur la valeur de
  départ.

**Hors périmètre** : édition des motifs sur les pads, longueurs autres
que 16 (slice 19), ratchets (slice 18), glissé, probabilités (slice 20), tête de lecture à l'écran,
presets nommés (ordre + octaves + gate + division + motif : slice 13).

**Critère de fin** : DT2 lancée à 143 BPM, mode `ARPG`, trois pads tenus,
motif `GALO` : le silence et les accents s'entendent, calés sur le kick ;
`LONG` fait entendre des notes tenues ; revenir à `OFF` rend l'arpège
continu ; en LIVE REC, le pattern relu rejoue le motif.

## Slice 13 : presets de l'arpège (cadré, codé et validé à l'essai le 2026-11-11)

> **Encodeur 5 repris par `INV` (slice 21, 2026-11-11).** Les presets ne
> se rappellent plus qu'aux pads (slice 14) ; `PRE` et `----` ont quitté
> l'écran. Le reste de la slice (bibliothèque, réglages gardés) tient.

Exemple : mode ARPG, PATTERN tenu, encodeur 5 tourné jusqu'à `RUSH` :
l'arpège passe d'un coup en 1/32, montant, 3 octaves, gate 30 %, motif
`ROLL`. Un cran de plus, `NAPP` : 1/8, aller-retour, gate 100 %, motif
`LONG`.

Un **preset** est un nom et cinq réglages : ordre, octaves, gate,
division, motif.

**Arbitré le 2026-11-11** :

- **Bibliothèque globale en YAML** : `arp.presets` de
  `config/default.yaml` (8 au départ), à côté des motifs, dans l'ordre du
  fichier ; les mêmes pour tous les projets. Pas d'enregistrement depuis
  la machine (levé par la slice 14). Nom de 4 caractères au plus.
- **Rappel par l'encodeur 5, PATTERN tenu** : `PRE`, à la suite de `ORD`,
  `OCT`, `GATE` et `MOT`, même course (`arp.raw_per_choice`), borné. Le
  preset s'applique dès qu'il est affiché, arpège en cours compris.

**Tranché à l'écriture, à confirmer à l'essai** :

- **`----` en premier** : pas de preset. Y revenir ne change aucun réglage.
- **Un preset est un point de départ** : après le rappel, `ORD`, `OCT`,
  `GATE`, `MOT` et la division se règlent comme avant. Dès qu'un réglage
  s'écarte du preset, `PRE` affiche `----` ; l'encodeur repart quand même
  du dernier preset rappelé (pas du début de la liste), et le nom revient
  si les réglages retombent sur les siens.
- **Écran droit, PATTERN tenu** : `PRE` au-dessus de l'encodeur 5 ; le
  motif se resserre sur les trois colonnes suivantes (12 px par pas).
- **Dernier preset rappelé gardé dans la session** par son nom, avec les
  réglages. Pas de preset de départ dans la config : les valeurs de départ
  restent `arp.order`, `arp.octaves`, `arp.gate`, `arp.motif` et
  `play.repeat`.
- Un preset mal écrit (division ou motif inconnus, valeurs hors bornes,
  nom trop long) est refusé au chargement de la config.

**Hors périmètre** : enregistrement d'un preset depuis la MK2, presets par
projet ou par banque, rappel direct par pads ou boutons, swing et maintien
dans le preset.

**Critère de fin** : DT2 lancée, mode `ARPG`, trois pads tenus : faire
défiler `PRE` change l'arpège à chaque cran, sans note bloquée ; retoucher
`GATE` affiche `----` ; éteindre et rallumer le Pi retrouve les réglages.

## Slice 14 : banque de 16 presets, sauvés depuis la MK2 (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : mode ARPG, l'arpège réglé à l'oreille (1/16, aller-retour,
2 octaves, gate 35 %, motif `SYNC`). PATTERN tenu, SHIFT + pad 3 : ces
réglages sont écrits dans l'emplacement 3, `PRE` affiche `U03`. Plus
tard, PATTERN tenu, pad 3 : ils reviennent d'un coup.

Demandé le 2026-11-11 après l'essai de la slice 13 (les presets écrits à
l'estime ne suffisent pas, `TRIB` en tête) : la décision « pas
d'enregistrement depuis la machine » de la slice 13 est levée.

**Arbitré le 2026-11-11** :

- **Une banque de 16 emplacements, un par pad**, commune à tous les
  projets.
- **PATTERN tenu, pad n** : rappel de l'emplacement n. **PATTERN tenu,
  SHIFT + pad n** : les cinq réglages courants (ordre, octaves, gate,
  division, motif) sont écrits dans l'emplacement n, sans confirmation.
- **L'encodeur 5 `PRE` reste** : il fait défiler les emplacements
  occupés, dans l'ordre des pads.
- **Fichier `state/arp-presets.json`** sur la machine (hors dépôt, comme
  les sessions), écrit à chaque sauvegarde. Il ne contient que les
  emplacements écrits depuis la MK2 ; les autres viennent de
  `arp.presets` de la config, qui remplit les emplacements 1, 2, 3… dans
  l'ordre du fichier (16 au plus). Un emplacement sauvé depuis la MK2
  l'emporte sur celui de la config.

**Tranché à l'écriture, à confirmer à l'essai** :

- **PATTERN tenu, les pads ne jouent plus** : ils n'ajoutent pas de note à
  l'arpège ; les notes déjà tenues ou maintenues (NOTE REPEAT) continuent.
  Un rappel ou une sauvegarde compte comme un réglage : le relâché de
  PATTERN ne sort pas du mode.
- **Noms** : un emplacement de la config garde son nom (`NAPP`) ; un
  emplacement sauvé depuis la MK2 s'appelle `U` + son numéro (`U03`). La
  config ne peut donc pas nommer un preset `U01` à `U16`.
- **LED des pads, PATTERN tenu** : emplacement occupé faible, emplacement
  courant (réglages intacts) plein, emplacement vide éteint
  (`leds.preset`).
- **Pad d'un emplacement vide** : rien ne change.
- Un emplacement du fichier dont le motif n'existe plus dans la config
  est ignoré (celui de la config, s'il y en a un, reprend sa place).

**Hors périmètre** : effacer un emplacement ou revenir à celui de la
config depuis la MK2 (supprimer la ligne dans `state/arp-presets.json`),
nommer un preset, banques par projet, copie du fichier du Pi vers le
dépôt.

**Critère de fin** : régler un arpège, PATTERN + SHIFT + pad 9 ; changer
tous les réglages ; PATTERN + pad 9 les rend ; éteindre et rallumer le
Pi, PATTERN + pad 9 les rend encore.

## Slice 15 : accords de l'arpège (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : banque C (la# éolien), mode ARPG, `CHD` sur `TRI`. Un seul pad
tenu, la# : l'arpège joue la# réb fa. Le pad réb à la place : réb fa lab.
Avec `7TH`, le pad la# donne la# réb fa lab. Un doigt suffit, changer de
pad change d'accord.

**Arbitré le 2026-11-11** :

- **Un pad = un accord** : chaque pad tenu devient la fondamentale d'un
  accord pris dans la gamme de la banque ; l'arpège en joue les notes à
  la place de la seule note du pad.
- **Encodeur 6 `CHD`, PATTERN tenu**, à la suite de `PRE`, même course,
  borné : `OFF` (comme avant), `TRI` (1-3-5), `7TH` (1-3-5-7), `SUS2`
  (1-2-5), `SUS4` (1-4-5), `PWR` (1-5-8). Réglage à part du motif
  rythmique : `GALO` + `7TH` se combinent.
- **Gardé dans les presets** (sixième réglage, avec ordre, octaves, gate,
  division, motif) et dans la session ; valeur de départ `arp.chord`.

**Tranché à l'écriture, à confirmer à l'essai** :

- **Construction dans la gamme, par intervalle** : pour chaque note de
  l'accord, la première candidate présente dans la gamme, en demi-tons
  au-dessus de la fondamentale. Tierce : 3 puis 4 ; quinte : 7, 6, 8 ;
  septième : 10, 11, 9 ; seconde : 2, 1, 3 ; quarte : 5, 6, 4 ; octave :
  12. En éolien on retrouve les accords diatoniques (i mineur, III
  majeur, ii° diminué). Dans une gamme à 5 ou 6 notes, où la candidate
  manque parfois, la première de la liste est prise même hors gamme
  (tierce mineure, quinte juste, septième mineure).
- **Gamme** : celle de la disposition du clavier, calée sur la tonique de
  la banque ; en chromatique, celle de la banque. Sans banque ni gamme
  (chromatique hors projet), accords mineurs par défaut (premières
  candidates).
- **Plusieurs pads tenus** : leurs accords s'ajoutent, dans l'ordre
  d'appui, une même note n'étant jouée qu'une fois par tour ; la vélocité
  d'une note est celle du pad qui l'apporte. `OCT` étend le tout comme
  d'habitude.
- **Écran droit, PATTERN tenu** : `CHD` au-dessus de l'encodeur 6 ; le
  motif se resserre sur les deux dernières colonnes (8 px par pas).
- Un preset sauvé avant cette slice (sans accord) vaut `OFF`.

**Hors périmètre** : progressions d'accords automatiques (slice 16), renversements,
accords plaqués (non arpégés), accords hors `ARPG`, choix majeur / mineur
forcé hors gamme.

**Critère de fin** : banque en éolien, `CHD TRI`, un pad tenu : trois
notes arpégées, justes dans la gamme sur chaque degré ; `7TH` en ajoute
une quatrième ; `OFF` revient à la note seule ; sauvé dans un preset,
l'accord revient au rappel.

## Slice 16 : progressions d'accords de l'arpège (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : banque C (la# éolien), mode ARPG, `CHD TRI`, `PRG 1637`,
`BAR 1`. Le pad la# tenu, sans rien toucher d'autre : une mesure de la#
mineur (la# réb fa), une de fa# majeur, une de réb majeur, une de sol#
majeur, et la boucle reprend. Le pad réb à la place : la même suite,
partie de réb, toujours dans la gamme.

Une **progression** est une suite de degrés (1 à 7) écrite en YAML :
`"1637": [1, 6, 3, 7]`.

**Arbitré le 2026-11-11** :

- **Degrés comptés depuis le pad tenu** : le degré 1 est la note du pad,
  les autres la déplacent dans la gamme de la banque. Pad sur la tonique :
  la progression classique ; un autre pad décale toute la suite. Plusieurs
  pads tenus bougent ensemble.
- **Encodeur 7 `PRG`, PATTERN tenu** : la progression, `OFF` en premier,
  puis celles de `arp.progressions` dans l'ordre du fichier (6 au départ,
  nommées par leurs degrés). **Encodeur 8 `BAR`** : durée de chaque
  accord, `1/2`, `1`, `2` ou `4` mesures. Même course que les autres
  réglages, bornés.
- **Gardés dans les presets** (septième et huitième réglages) et dans la
  session ; valeurs de départ `arp.progression` et `arp.bars`.

**Tranché à l'écriture, à confirmer à l'essai** :

- **Calée sur le transport** : l'accord joué est celui de la position
  depuis le départ du transport, divisée par la durée `BAR`, modulo la
  longueur de la suite. Poser le pad en cours de route prend la
  progression là où elle en est ; elle ne repart pas à l'appui.
- **Sens du déplacement** : degrés 2 à 4 vers le haut, 5 à 7 vers le bas
  (le 5 est une quarte sous le pad, le 7 une seconde sous lui) : la
  fondamentale reste à une quarte au plus du pad.
- **À chaque changement d'accord l'arpège repart de sa première note**
  (la fondamentale en ordre montant).
- **Avec `CHD OFF`** la progression déplace la note seule : une ligne de
  basse qui suit les degrés.
- **Gamme** : comme pour les accords, celle de la disposition du clavier
  calée sur la banque. Gamme à 5 ou 6 notes : les degrés comptent les
  notes de cette gamme. Sans gamme (chromatique hors projet) : éolien
  construit sur la note du pad. Pad hors gamme (chromatique dans une
  banque) : il garde son écart avec la note de la gamme juste en dessous.
- **Écran droit, PATTERN tenu** : `PRE`, `CHD`, `PRG`, `BAR` au-dessus des
  encodeurs 5 à 8 ; le motif remonte à droite de l'étiquette `ARPG`, sous
  les divisions (12 px par pas).
- Une progression mal écrite (degré hors 1-7, plus de 16 accords, nom de
  plus de 4 caractères ou `OFF`) est refusée au chargement ; un preset
  sauvé dont la progression a disparu de la config est ignoré.

**Hors périmètre** : accords empruntés ou altérés (degrés hors gamme),
qualité d'accord par degré, durées différentes par accord, progression
relancée à l'appui, édition sur la machine, affichage de l'accord en
cours (slice 17).

**Critère de fin** : banque en éolien, `CHD TRI`, `PRG 1637`, `BAR 1`, pad
de la tonique tenu : quatre accords d'une mesure chacun, changement sur
le premier temps, calé sur le kick ; `BAR 2` double la durée ; `PRG OFF`
revient à l'accord du pad.

## Slice 17 : accord en cours à l'écran (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : banque E (la# phrygien), mode ARPG, `CHD TRI`, `PRG 1637`, pad
la# tenu. Sur le deuxième accord, l'écran gauche affiche `1 6 3 7  Gb`,
le `6` en vidéo inverse.

- **Bandeau gauche, à la place de la banque et de sa tonalité**, tant
  qu'une progression joue : ses degrés (jusqu'à 16, cases resserrées
  au-delà de 8), celui de l'accord en cours en vidéo inverse, puis le nom
  de l'accord. Une alerte, le dernier geste ou la frappe d'un pad passent
  devant, comme pour la banque.
- **Nom de l'accord** : la fondamentale (noms en bémols, comme la
  tonalité) et la qualité lue sur les notes réellement jouées : `Gb`,
  `Bbm`, `Cdim`, `Ebmaj7`, `Bbm7`, `F7`, `Cm7b5`, `Absus2`, `Bbsus4`,
  `Bb5`. Avec `CHD OFF` : la note seule. Un accord sans nom connu (gamme
  à 5 ou 6 notes) ne garde que sa fondamentale.
- **Plusieurs pads tenus** : l'accord du premier pad appuyé.
- L'affichage suit les notes planifiées (quelques millisecondes d'avance
  sur le son). Sans progression (`PRG OFF`), arpège arrêté ou sorti du
  mode : la banque revient.
- PATTERN tenu, rien ne change : les divisions gardent le haut de l'écran.

**Hors périmètre** : accord en cours PATTERN tenu, accord affiché sans
progression, tête de lecture du motif, chiffrage en degrés romains.

**Critère de fin** : `PRG 1637`, `BAR 1`, pad de la tonique tenu : le
degré en inverse avance d'une case par mesure, sur le premier temps, et
le nom affiché est l'accord entendu ; relâcher le pad rend la banque.

## Slice 18 : ratchets dans les motifs (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : motif `RATC` (`X.xr X.xx X.xr X.rT`), division 1/16. Sur le
quatrième pas de la mesure, la note de l'arpège part deux fois, en deux
1/32 ; sur le dernier pas, trois fois, accentuée.

| Caractère | Pas | Effet |
|---|---|---|
| `r` | ratchet double | la note suivante de l'arpège, jouée 2 fois dans le pas, atténuée |
| `R` | ratchet double accentué | idem, à la pression du pad |
| `t` | ratchet triple | la note jouée 3 fois dans le pas, atténuée |
| `T` | ratchet triple accentué | idem, à la pression du pad |

- **Une seule note de l'arpège par ratchet** : les coups rejouent la même
  note, l'arpège avance d'une note comme pour un `x`.
- **Coups égaux** : le pas est partagé en 2 ou 3 parts ; le gate
  s'applique à chaque coup (gate 50 % en 1/16, ratchet double : deux
  notes d'un 1/64 chacune). Une liée après un ratchet prolonge son
  dernier coup.
- **Écran** : la colonne du pas fendue en 2 ou 3, pleine si accentuée.
- Un motif fait seulement de ratchets est valide. `RATC` rejoint la
  bibliothèque de départ (9 motifs).

**Hors périmètre** : ratchet réglable à la volée (encodeur), vélocité
décroissante des coups, ratchets de plus de 3 coups.

**Critère de fin** : motif `RATC`, trois pads tenus, DT2 lancée : les
roulements s'entendent sur les pas 4, 12, 15 et 16, calés sur le kick,
sans note bloquée ; en LIVE REC, le pattern relu les rejoue (dans la
limite de la quantification de la DT2).

## Slice 19 : motifs de longueur libre (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : motif `CINQ` (`X.xx.`, 5 pas), division 1/16, kick en 4/4 sur la
DT2. L'accent tombe sur les pas 1, 6, 11, 16 de la première mesure, puis
5, 10, 15 de la suivante : il tourne contre le kick et retombe sur le
premier temps toutes les 5 mesures.

- **Un motif fait de 1 à 16 pas** (16 restait la seule longueur en
  slice 12). Même écriture, mêmes caractères ; les espaces séparent
  toujours les temps.
- **Boucle depuis le départ du transport** : le pas joué est la position
  sur la grille de la division, modulo la longueur du motif. Un motif de
  16 pas reste calé sur la mesure en 1/16 ; un motif plus court se décale
  d'une mesure à l'autre. Relancer la DT2 remet tous les motifs au pas 1.
- **Liées** : elles bouclent sur la longueur du motif.
- **Écran** : autant de cases que de pas, à gauche ; les repères de temps
  restent tous les 4 pas.
- `CINQ` (5 pas) et `DOUZ` (12 pas, 3 temps contre 4) rejoignent la
  bibliothèque de départ (11 motifs).

**Hors périmètre** : longueur réglable à la volée (encodeur), motifs de
plus de 16 pas, remise au pas 1 à l'appui ou à chaque phrase.

**Critère de fin** : motif `CINQ`, un pad tenu, DT2 lancée : l'accent se
déplace d'une mesure à l'autre et revient sur le premier temps à la
mesure 6 ; `GALO` reste calé comme avant.

## Slice 20 : pas probabilistes (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : motif `HASA` (`X.?x ?.x? X.?x ?.??`), division 1/16. Les `X` et
les `x` jouent à chaque mesure ; chaque `?` ne joue qu'une fois sur deux,
tiré à chaque passage : le galop se troue différemment à chaque tour.

- **Un caractère, `?`** : une note ordinaire (atténuée comme un `x`) qui
  joue une fois sur deux. Quand elle ne joue pas, c'est un silence : la
  note de l'arpège attend le pas suivant, aucune note n'est sautée.
- **Tirage à chaque passage**, indépendant d'un pas à l'autre ; rien n'est
  mémorisé.
- **LIVE REC** : la DT2 enregistre les notes reçues, donc le tirage du
  moment. Le pattern relu rejoue ce tirage, figé.
- **Écran** : demi-colonne vide (contour seul).
- Un motif fait seulement de `?` est valide. `HASA` rejoint la
  bibliothèque de départ (12 motifs).

**Hors périmètre** : probabilité réglable (autre que 50 %), accent ou
ratchet probabilistes, tirage reproductible (graine).

**Critère de fin** : motif `HASA`, trois pads tenus, DT2 lancée : les `X`
restent sur les temps 1 et 3, le reste change d'une mesure à l'autre,
sans note bloquée ni note sautée dans l'ordre de l'arpège.

## Slice 21 : renversements (cadré, codé et validé à l'essai le 2026-11-11)

Exemple : banque C (la# éolien), `CHD TRI`, `PRG 1637`, `INV FIX`, pad la#
tenu. Sans `FIX` les accords sautent avec leur fondamentale (la# en bas,
puis solb une tierce dessous, puis réb au-dessus, puis lab dessous). Avec
`FIX` ils restent entre le la# du pad et le la# suivant : la# réb fa, puis
la# réb solb, puis réb fa lab, puis do mib lab.

- **Encodeur 5 `INV`, PATTERN tenu**, à la place de `PRE` (arbitré par
  l'utilisateur le 2026-11-11 : les presets se rappellent aux pads, slice
  14). Valeurs `OFF`, `1`, `2`, `FIX`, même course (`arp.raw_per_choice`),
  borné. Gardé dans la session et dans les presets (champ `inversion`,
  facultatif, `off` par défaut) ; valeur de départ `arp.inversion`.
- **`1` et `2`** : la ou les deux notes les plus basses de l'accord
  montent d'une octave (premier et deuxième renversement). La note la
  plus haute ne bouge jamais ; sans accord (`CHD OFF`) rien ne change.
  Chaque pad tenu renverse son propre accord.
- **`FIX`** : chaque note de l'accord est ramenée dans l'octave qui part
  de la note du pad tenu. Sous une progression, les accords gardent leur
  registre ; avec `CHD OFF`, la ligne de basse reste dans cette octave
  (les degrés 5 à 7 passent au-dessus du pad au lieu de dessous).
- **À chaque changement d'accord l'arpège repart de la note la plus basse**
  du renversement en ordre montant, qui n'est plus forcément la
  fondamentale.
- **Accord en cours (slice 17)** : le nom affiché reste celui de l'accord,
  renversé ou non.
- **Preset courant** : sans `PRE` à l'écran, il se lit au pad allumé en
  plein, PATTERN tenu ; le pad retombe en faible dès qu'un réglage s'en
  écarte.

**Hors périmètre** : conduite de voix au plus proche de l'accord
précédent, renversement différent par degré, basse séparée (accord
renversé sur fondamentale tenue), drop 2.

**Critère de fin** : `CHD TRI`, `PRG 1637`, `BAR 1`, pad de la tonique
tenu : `INV OFF` fait sauter les accords, `INV FIX` les garde dans une
octave ; `INV 1` sans progression joue tierce, quinte, fondamentale à
l'octave ; sauvé dans un preset, le renversement revient au rappel.

## Slice 22 : boucle de gestes, REC de la MK2 (cadré le 2026-11-11, annulation ajoutée le 2026-11-12, codée le 2026-11-12 en v0.46.0, à essayer)

Exemple : DT2 lancée à 143 BPM, mode ARPG, track 10, boucle de 8 mesures.
REC : la boucle s'arme et part au début de la mesure suivante. Mesures 1
à 4, trois pads tenus en motif `GALO` ; mesure 5, PATTERN tenu, l'encodeur
4 passe à `CINQ` et un bouton d'écran met la division en 1/8T ; mesures 7
et 8, l'encodeur CUT s'ouvre. À la mesure 9 la boucle reprend seule :
mêmes pads, même changement de motif et de division à la mesure 5, même
ouverture de filtre. Un deuxième tour ajoute un mouvement de RES par
dessus. La DT2 passée en LIVE REC pendant un tour garde les notes en trigs
et les CC en p-locks, à bricoler ensuite sur la machine.

**Arbitré le 2026-11-11** (réponses de l'utilisateur) :

- **Le Pi enregistre les gestes, pas leur résultat.** Sont gardés, avec
  leur position dans la boucle : frappes et relâchés de pads (pression
  comprise), encodeurs (CC, pitch bend), réglages de l'arpège (ordre,
  octaves, gate, motif, renversement, accord, progression, durée d'un
  accord), division, maintien, rappel d'un preset. À la lecture ils
  repassent par le moteur, comme s'ils venaient de la MK2 : un changement
  de motif ou de division rejoue donc son effet, pas seulement ses notes.
- **Longueur 1, 2, 4 ou 8 mesures**, choisie avant d'enregistrer, 8 par
  défaut (128 pas, le plus long pattern de la DT2). Calée sur le
  transport : la boucle part et reboucle sur un premier temps.
- **Overdub** : tant que REC est allumé, la boucle tourne et les nouveaux
  gestes s'ajoutent aux anciens. REC éteint : lecture seule, les mains
  jouent par-dessus sans rien enregistrer.
- **En mémoire seulement** : la boucle est un brouillon, perdue à
  l'extinction du Pi et au changement de projet. Ce qui compte est figé
  dans la DT2 par son LIVE REC.

**Annuler et rétablir, arbitré le 2026-11-12** (réponses de
l'utilisateur ; l'annulation était hors périmètre la veille) :

Exemple : la boucle tourne avec trois pads en `GALO` ; en overdub, un
mouvement de RES puis une frappe de pad en trop. SHIFT + pad 1 retire la
frappe, un second SHIFT + pad 1 retire le mouvement de RES, SHIFT + pad 2
remet le mouvement de RES.

- **Portée : le dernier geste enregistré**, pas la prise ni le tour.
  L'ordre est celui de l'enregistrement (le dernier joué), pas la
  position dans la boucle.
- **SHIFT + pad 1 = annuler, SHIFT + pad 2 = rétablir**, comme la
  sérigraphie Undo / Redo de la MK2.
- **Plusieurs niveaux** : chaque annulation retire un geste de plus,
  jusqu'à la boucle vide ; rétablir les remet dans l'ordre inverse. Un
  nouveau geste enregistré vide la pile de ce qui peut être rétabli.

**Détail de l'annulation, confirmé par l'utilisateur le 2026-11-12** :

- **Ce qu'est un geste** (unité d'annulation) :
  - pad : de la frappe au relâché d'un pad, pression comprise ; des pads
    frappés sur le même pas de quantize (un accord) forment un seul geste ;
  - encodeur : un mouvement continu d'un encodeur, clos par 300 ms sans
    rotation ; en groupe SOLO, un seul geste pour toutes les tracks du
    groupe ;
  - réglage de l'arpège, division, maintien, rappel de preset : un
    changement = un geste ; un encodeur de choix tourné d'une traite à
    travers plusieurs valeurs = un seul geste.
- **Effet immédiat** : une note tenue par le geste annulé est coupée tout
  de suite ; un geste rétabli rejoue à son prochain passage dans la
  boucle. Annuler un geste en cours (pad encore tenu, encodeur en
  mouvement) le clôt et le retire.
- **Encodeurs** : le CC reste à sa dernière valeur sur la DT2 après
  l'annulation, jusqu'au prochain geste qui le bouge (le Pi ne renvoie
  pas de valeur « d'avant »). Les réglages de l'arpège reviennent au tour
  suivant par la photo de l'état de départ.
- **SHIFT + pad 1 / 2 hors boucle** : sans boucle ni geste à rétablir,
  SHIFT + pad joue la note comme aujourd'hui (slice 9) ; dès qu'une
  boucle existe, les pads 1 et 2 sous SHIFT ne jouent plus.
- **ERASE** vide la boucle et les deux piles : pas de retour par SHIFT +
  pad 1.
- **Retour à l'écran** : bandeau gauche, `UNDO CUT T10` ou `REDO pad T03`,
  et `nothing to undo` / `nothing to redo` quand la pile est vide.
- **Hors enregistrement** : annuler et rétablir marchent aussi REC éteint
  (lecture seule).

**Codé tel que proposé** (accord « continue la slice » du 2026-11-12, sans
retour point par point : à valider à l'essai sur la MK2) :

- **REC** : premier appui, armé (LED clignotante) jusqu'au premier temps
  suivant, puis enregistrement (LED pleine). Nouvel appui : lecture seule
  (LED faible). Encore un appui : overdub. Ajouts du code : REC agit au
  relâché (l'appui tenu sert à la longueur) ; armée et encore vide, un
  second appui abandonne ; transport arrêté, REC est refusé
  (`REC: start the DT2 first`).
- **ERASE** (seul, appui bref) : vide la boucle et arrête la lecture, au
  relâché. SHIFT + ERASE tenu reste l'extinction du Pi.
- **Longueur** : REC tenu + boutons d'écran 1 à 4 = 1, 2, 4, 8 mesures,
  boucle vide seulement.
- **État de départ** : au début de l'enregistrement, les réglages de
  l'arpège et la division sont photographiés ; chaque tour de boucle
  repart de cette photo, sinon un changement fait en mesure 5 resterait
  en place à la mesure 1 du tour suivant. Dans le code, la photo est prise
  réglage par réglage, juste avant son premier geste enregistré, et seuls
  les réglages que la boucle change sont remis en début de tour : un
  réglage que la boucle ne touche pas reste à la main.
- **Écran droit** : `ARM`, `REC`, `LOOP` ou `OFF` à la place de l'étiquette du
  mode pendant que la boucle tourne (MUTE et SELECT tenus restent
  affichés), et la mesure de la boucle (`L 5 / 8`) sous le compteur, là où
  s'affiche le pattern suivant quand la DT2 en annonce un.
- **Couper sans vider (demandé le 2026-11-12, v0.49.0, à essayer)** :
  SHIFT + REC coupe la boucle dès l'appui, notes arrêtées, boucle gardée
  (`OFF` fixe à l'écran, LED REC éteinte). SHIFT + REC ou REC seul la
  relance en lecture, de son début, au premier temps de la mesure
  suivante. Un Stop de la DT2 la laisse coupée. Sans boucle : `no loop`.
- **Étiquette clignotante (demandé le 2026-11-12)** : `LOOP` et `ARM`
  clignotent au temps (plein la première moitié du temps, contour seul la
  seconde) ; `REC` et `OFF` restent fixes.
- **Transport** : Stop de la DT2 arrête la lecture, notes coupées ; Start
  repart du début de la boucle. La DT2 reste maître, REC n'envoie ni
  Start ni Stop.
- **Une seule boucle**, toutes tracks confondues : chaque geste garde la
  track et le canal sur lesquels il a été joué.
- **Quantize** : les gestes sont rejoués à leur position enregistrée ; les
  frappes ont déjà reçu la quantize du Pi à l'enregistrement.

**Points durs, tranchés en codant le 2026-11-12** (détail à la suite de
chaque point) :

1. Geste en main contre geste enregistré sur le même réglage (un
   encodeur tourné pendant que la boucle le rejoue) : la main l'emporte
   jusqu'à la fin du tour, ou remplace ce qui était enregistré en overdub.
   Codé : les deux. Lecture seule ou overdub, la boucle se tait sur ce
   paramètre jusqu'à la fin du tour ; en overdub, le nouveau geste
   remplace les anciens sur la portion de boucle qu'il a parcourue, le
   reste de leur mouvement continue de jouer ; annulé, il leur rend leur
   portion.
2. Pad tenu à cheval sur la fin de la boucle : relâché forcé au bouclage,
   pour ne laisser aucune note bloquée. Codé : relâché écrit dans la
   boucle juste avant le bouclage ; la main, elle, tient sa note jusqu'à
   son vrai relâché, sans que la suite soit gardée.
3. Densité des CC : un encodeur tourné vite donne des dizaines de
   messages par mesure ; plafonner ce que la boucle garde (un par tick
   d'horloge et par paramètre). Codé ainsi, pression des pads comprise.
4. P-locks en LIVE REC : les CC reçus sur le canal d'une track
   s'enregistrent sur cette track, active ou non. En SOLO, toutes les
   tracks du groupe reçoivent les mêmes mouvements et enregistrent donc
   les mêmes p-locks (constaté par l'utilisateur, 2026-11-11) : une
   boucle qui bouge des encodeurs sur plusieurs tracks se fige en un
   seul tour. La boucle doit donc garder aussi le groupe SOLO de chaque
   geste d'encodeur. Codé : un geste d'encodeur en SOLO garde une valeur
   par track du groupe, et s'annule d'un bloc.
5. Pas `?` et ordre `RAND` : rejoués, ils retirent au sort à chaque tour
   (c'est le geste qui est gardé, pas le tirage). Codé ainsi.

Précisions de mise en œuvre :

- **Deux façons de rejouer.** Une note directe (MPC, clavier hors ARPG)
  est confiée à l'ordonnanceur `play.horizon_ms` avant sa position, note
  on et note off à leur instant exact. Tout le reste (entrée d'un pad dans
  l'arpège ou le repeat, pression, encodeurs, réglages) est appliqué au
  passage de sa position, à un appel du moteur près (1 ms environ), comme
  un geste de la main ; les notes de l'arpège qui en découlent restent
  planifiées à leur instant exact.
- **Un geste enregistré ne se rejoue pas pendant son tour** (la main vient
  de le jouer) : il entre en lecture au bouclage suivant.
- **Annuler un geste en cours** : la note que la main tient encore sonne
  jusqu'à son relâché, seule sa trace dans la boucle disparaît.
- **Mutes, SELECT, changement de page** : pas gardés (hors de la liste
  arbitrée).
- **Stop** en cours d'enregistrement : la boucle passe en lecture seule ;
  armée et vide, elle est abandonnée.

**Hors périmètre** : sauvegarde des boucles (par pattern DT2, par
projet), plusieurs boucles ou une par track, édition d'un geste
enregistré (hors annuler / rétablir), retour des CC à leur valeur d'avant
après une annulation, longueurs au-delà de 8 mesures, pilotage du LIVE REC de la DT2 depuis la MK2, boucle transport
arrêté.

**Critère de fin** : l'exemple ci-dessus se rejoue à l'identique sur
trois tours, sans note bloquée ni dérive contre le kick ; un overdub
s'ajoute sans effacer ; SHIFT + pad 1 retire les gestes un par un dans
l'ordre inverse de leur enregistrement, sans note bloquée, et SHIFT +
pad 2 les remet ; ERASE vide tout ; un tour capté en LIVE REC sur
la DT2 relit les mêmes notes et le mouvement de CUT.

## Slice 23 : mode ACID V (cadré le 2026-11-13, à coder)

> **Révisé le 2026-12-07** : STEP passe à la grille de pas (slice 27).
> ACID V doit prendre un autre bouton, **à confirmer** ; proposé : SCENE
> (non affecté ; SAMPLING est cité pour le départ d'effet, slice 26). Le
> texte ci-dessous dit encore STEP.

Exemple : track 10 de la DT2 en machine MIDI, `CHAN` = 1, sortie vers une
piste Live armée qui joue Acid V (Arturia, émulation 303). STEP allume
ACID V. En ARPG, motif `ACID` (`X-.x x~X- .xx~ X.x-`), pads Bb, Db et F
tenus : les `X` partent à la vélocité d'accent d'Acid V, les autres en
dessous ; le Db du pas 6 glisse vers la note suivante au lieu d'être
rattaqué. Les encodeurs règlent cutoff, résonance, env mod, decay,
accent et drive d'Acid V, et la DT2 enregistre leurs mouvements en
p-locks en LIVE REC.

**Arbitré le 2026-11-13** :

- **Le chemin passe par la track MIDI de la DT2**, pas par une seconde
  sortie : mr-brain envoie notes et CC sur le canal de la track comme
  d'habitude ; la track MIDI réémet les notes sur son `CHAN` et ses VAL1-8
  sur les CC choisis en page FLTR 2. Marche depuis le Pi (DIN MIDI OUT de
  la DT2 vers le Mac) comme depuis le Mac (USB), et tout s'enregistre en
  LIVE REC.
- **STEP bascule ACID V** (appui bref, LED allumée quand actif), quelle
  que soit la track sélectionnée. L'étiquette du mode affiche `ACID` à
  côté de `ARPG` / `KEYS` / `MPC`. Réglage gardé dans la session.
- **Page d'encodeurs ACID**, à la place des pages p1 / p2 tant qu'ACID V
  est actif (les flèches ne changent plus de page). Les encodeurs envoient
  les CC des VAL1-8 de la track MIDI (manuel, annexe B.8 : CC 70 à 77) ;
  la page FLTR 2 de la track fait le lien avec Acid V :

  | Encodeur | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
  |---|---|---|---|---|---|---|---|---|
  | Étiquette | CUT | RES | ENV | DEC | ACC | DRV | DIST | FX1 |
  | CC envoyé (VAL) | 70 (VAL1) | 71 (VAL2) | 72 (VAL3) | 73 (VAL4) | 74 (VAL5) | 75 (VAL6) | 76 (VAL7) | 77 (VAL8) |
  | CC Acid V (FLTR 2, SEL) | 74 Cutoff | 71 Resonance | 19 Envelope Mod | 16 Decay | 17 Accent | 81 Distortion Drive | 82 Distortion Dry/Wet | 93 FX1 Dry/Wet |

  Table dans `config/default.yaml` (`acid.knobs`), comme les pages p1 / p2.
- **Accent** : en ACID V, un pas `X` part à `acid.accent_velocity` (127)
  et un pas `x` à `acid.velocity` (90), au lieu de la pression du pad et
  de l'atténuation (slice 12) ; Acid V fait l'accent par la vélocité.
  Seuil exact d'Acid V **à vérifier à l'essai**. Pas de nouveau caractère
  pour l'accent : `X` le porte déjà.
- **Slide** : nouveau caractère `~` dans les motifs, écrit à la place d'un
  `x` ou d'un `X` (`~` = note glissée, sans accent ; le pas suivant porte
  la note d'arrivée). La note du pas `~` n'est coupée qu'après l'attaque
  de la suivante (chevauchement de `acid.slide_overlap_ms`, 10 ms) : Acid
  V glisse quand deux notes se chevauchent (legato), **à vérifier à
  l'essai**, comme le passage des notes chevauchées par la track MIDI de
  la DT2 et leur relecture après LIVE REC. Hors ACID V, `~` se joue comme
  un `x`. Le motif `ACID` de la bibliothèque est réécrit avec des `~`.

**Hors périmètre** : seconde sortie MIDI directe vers Live (bus IAC, MIDI
réseau), autres synthés que Acid V (la table `acid.knobs` reste propre à
Acid V, un autre synthé = une autre slice), édition des motifs sur la
machine, réglage des CC Acid V depuis la MK2 (la page FLTR 2 se règle sur
la DT2).

**Réglages requis** : track MIDI sur la DT2 (`[FUNC] + [SRC]` > MIDI,
`CHAN` = canal de la piste Live), VAL1-8 activés (`[FUNC]` + appui sur
chaque DATA ENTRY) et SEL1-8 de la page FLTR 2 = 74, 71, 19, 16, 17, 81,
82, 93 ; `OUTPUT TO` = MIDI (Pi) ou USB (Mac) ; piste Live armée.

**Critère de fin** : STEP allumé, motif `ACID`, trois pads tenus, DT2
lancée : Acid V joue la ligne, accents audibles sur les `X`, glissés sur
les `~` ; les 8 encodeurs font bouger les bons réglages d'Acid V ; en
LIVE REC, le pattern relu rejoue notes, accents, glissés et mouvements
des encodeurs. STEP éteint : retour aux pages p1 / p2 et aux vélocités
de la slice 12.

## Slice 24 : menu des réglages (cadré le 2026-11-13, à coder)

Exemple : un ami joue sur la DT2, toi sur la MK2. SHIFT + appui sur
l'encodeur maître : l'écran gauche affiche les rubriques, `MIDI` choisi
au bouton d'écran 5, l'encodeur 1 passe `2J` de `SOLO` à `DUO`. Ton ami
change de track sur la DT2 : ta MK2 reste sur la sienne. Plus tard, les
pads te semblent durs : rubrique `TOUCH`, encodeur 1 sur `DOUX`, sans
ouvrir le Mac. Éteindre et rallumer le Pi retrouve ces réglages.

**Arbitré le 2026-11-13** :

- **SHIFT + appui sur l'encodeur maître** ouvre et ferme le menu. L'appui
  seul garde son rôle (entrée suivante du menu, chargement de projet).
  Les pads jouent toujours, menu ouvert ; seuls les encodeurs et les
  boutons d'écran sont pris par le menu.
- **Navigation calquée sur les pages d'encodeurs** : boutons d'écran 1-6
  = rubriques (`JEU`, `TOUCH`, `ENC`, `AFF`, `MIDI`, `SYS`), l'écran
  gauche les liste avec la rubrique courante en vidéo inverse ;
  encodeurs 1-8 = les entrées de la rubrique, étiquette et valeur sous
  chacun, comme une page de faders. Une entrée de type action (`PANIC`,
  `RST`, `BACK`) part à la rotation de son encodeur vers la droite.
- **Transport lancé, tout se règle sauf `SYS`** : ses actions affichent
  `transport lancé` et ne font rien ; ses entrées en lecture restent
  visibles.
- **Fichier `state/settings.json`** (hors dépôt, comme
  `arp-presets.json`), commun aux projets : seules les valeurs changées
  depuis la MK2 y sont écrites, elles l'emportent sur `config/default.yaml`.
  Il voyage avec la synchro Mac / Pi (fichier entier, mêmes règles que
  `session-<projet>.json`). Fichier illisible ou valeur hors bornes :
  valeur de la config, sans erreur.
- **Entrées** (bornes et pas dans la config, bloc `settings`) :

  | Rubrique | Encodeur | Étiquette | Valeurs | Clé remplacée |
  |---|---|---|---|---|
  | JEU | 1 | `PHR` | 32, 64 | `play.phrase` (sans banque du projet) |
  | JEU | 2 | `REP` | les 8 divisions | `play.repeat` |
  | JEU | 3 | `LOOP` | 1, 2, 4, 8 | `play.loop_bars` |
  | JEU | 4 | `OFS` | −20 à +20 ms, pas de 1 | nouveau `play.offset_ms` (0) |
  | TOUCH | 1 | `VEL` | `DOUX`, `NORM`, `DUR` | nouveau `velocity.profile` ; profils dans `velocity.profiles` (gamma, full_scale), `NORM` = valeurs actuelles (0,4 ; 3000) |
  | TOUCH | 2 | `FIX` | `OFF`, 1 à 127 | nouveau `velocity.fixed` (`off`) |
  | TOUCH | 3 | `AT` | `ON`, `OFF` | nouveau `aftertouch.enabled` (on) |
  | TOUCH | 4 | `ATS` | 1500 à 3500, pas de 50 | `aftertouch.threshold` |
  | TOUCH | 5 | `MES` | écran de mesure | — |
  | ENC | 1 | `ACC` | `ON`, `OFF` | bloc `encoders.accel` (absent = `OFF`) |
  | ENC | 2 | `SENS` | 8 à 30, pas de 1 | `encoders.raw_per_step` |
  | AFF | 1 | `DIM` | 0,05 à 0,50, pas de 0,05 | `leds.dim` |
  | AFF | 2 | `SEL` | 0,20 à 0,80, pas de 0,05 | `leds.selected` |
  | AFF | 3 | `ECR` | luminosité des écrans | nouveau, **à vérifier** (commande HID non décodée) |
  | AFF | 4 | `SPL` | `ON`, `OFF` | `play.splash_ms` (`OFF` = 0) |
  | MIDI | 1 | `2J` | `SOLO`, `DUO` | nouveau `midi.players` (`solo`) |
  | MIDI | 2 | `PANIC` | action | — |
  | SYS | 1 | `VER` | version, lecture | — |
  | SYS | 2 | `SYNC` | statut de synchro, lecture (`sync a1b2c3d`, `offline 2026-11-08`) | — |
  | SYS | 3 | `IP` | adresse, lecture | — |
  | SYS | 4 | `ALIM` | `OK`, `SOUS-T`, `EU SOUS-T`, lecture | — |
  | SYS | 5 | `RST` | action | — |
  | SYS | 6 | `BACK` | action | — |

- **`OFS`** : décalage des notes calées sur l'horloge (quantize, repeat,
  arpège, boucle de gestes) pour les aligner à l'oreille sur les trigs de
  la DT2. Une frappe non quantizée part toujours tout de suite.
- **`FIX`** : toutes les notes des pads à cette vélocité (le kick en
  live) ; les accents des motifs gardent leur rapport (slice 12).
- **`MES`** : tant que l'entrée a le focus, l'écran droit affiche la
  pression de la dernière frappe (crête sur `window_ms`), la vélocité
  obtenue et la pression tenue, sur 4095. On recale les seuils sans Mac.
- **`2J` = `DUO`** : la MK2 ne change plus de track quand la DT2 en
  change (ni au bouton tourné sur la DT2, ni au Program Change). Seuls
  SELECT + pad choisissent sa track ; les encodeurs restent dessus. En
  `SOLO`, comportement actuel.
- **`PANIC`** : All Notes Off (CC 123) sur les 16 canaux, notes tenues et
  repeat relâchés, arpège en maintien coupé ; la boucle de gestes est
  gardée.
- **`ALIM`** : `vcgencmd get_throttled` sur le Pi (`SOUS-T` en cours, `EU
  SOUS-T` depuis le démarrage) ; `--` sur le Mac.
- **`RST`** et **`BACK`** : redémarrer le service, revenir à
  `state/last_good` (slice 7). Confirmation à l'appui sur l'encodeur
  maître dans les 5 s, comme l'extinction ; Pi seulement (`Pi seul` sur
  le Mac).

**Découpage** : 24.A cadre du menu, `settings.json`, synchro, rubriques
`JEU`, `ENC` et `AFF` (sans `ECR`) ; 24.B `TOUCH` avec l'écran de mesure ;
24.C `MIDI` ; 24.D `SYS` ; `ECR` à part, une fois la commande HID trouvée.
Une version mineure par sous-slice.

**Hors périmètre** : réglages par projet (ils restent dans la session),
édition des motifs, presets ou progressions depuis le menu, réglages DT2
(MIDI CONFIG se règle sur la DT2), Wi-Fi.

**Critère de fin** : chaque entrée changée depuis la MK2 agit tout de
suite, survit à un redémarrage du Pi et revient sur le Mac après `play`.
En `DUO`, la DT2 change de track pendant que la MK2 joue : pads et
encodeurs de la MK2 restent sur leur track. `PANIC` coupe une note
coincée. `RST` refusé transport lancé, accepté à l'arrêt.

## Slice 25 : journal de session et rapport (cadré le 2026-11-26, 25.A codée)

Exemple : à l'écran de sélection, `solaris` présélectionné, un appui sur
REC allume sa LED et l'écran droit affiche `REC SESSION · 21 Go · 30 h`.
Appui sur l'encodeur maître, tu joues une heure, tu éteins. Le lendemain
sur le Mac, `mr-brain sessions pull` rapatrie la session, le rapport HTML
s'ouvre : « A01 à A04 : 96 mesures pour une phrase de 32, 2 gestes »,
« E03 : grave à 62 % de l'énergie pendant 48 mesures », la frise des
patterns au-dessus de la courbe d'énergie et des mutes par track.

But : relire un set pour progresser (sections trop longues, manque de
variété, mutes, zones trop chargées, déséquilibre des fréquences).

**Arbitré le 2026-11-26** :

- **Armement à l'écran de sélection de projet**, pas en jeu : un bouton
  y bascule l'enregistrement de la session, qui démarre au chargement du
  projet et se ferme au changement de projet ou à l'arrêt. En jeu, REC
  garde la boucle de gestes (slice 22).
- **Origine des mutes distinguée** : faits à la main (MK2 ou DT2),
  rejoués par la boucle de gestes, ou silences programmés dans le
  pattern. Les deux premiers viennent du journal ; les silences
  programmés ne passent pas en MIDI, l'analyse les déduit du son (chute
  d'énergie sans mute au journal).
- **Audio sur le Pi à étudier**, en surveillant l'espace disque.
  Révise la ligne « Audio » du hors périmètre : la capture du main de la
  DT2 entre dans le périmètre, rien d'autre (ni sampling, ni traitement).
- **Rapport HTML** consultable d'un double-clic, produit sur le Mac.
  Fichier statique sans serveur : la décision « Front web » du
  2026-11-09 (pilotage de la MK2) n'est pas touchée.

**Confirmé par l'utilisateur le 2026-11-26** :

- Bouton d'armement : **REC**, à l'écran de sélection seulement. Choix
  retenu par projet dans `state/` (armé une fois, armé aux démarrages
  suivants), LED REC et mention à l'écran pour ne pas l'ignorer.
- Rappel en jeu : un point `●` dans le bandeau de l'écran droit. Si
  l'audio s'arrête faute de place : `REC AUDIO OFF` 3 s, le journal
  continue.
- Dossier d'une session sur le Pi : `state/sessions/<date>-<heure>-<set>/`
  avec `journal.jsonl` et, si l'audio est actif, `audio.wav`.
- Rangement sur le Mac : journal, métriques et rapport dans
  `library/sessions/<date>-<set>/`, audio sur le SSD par `scripts/paths.py`.

**Journal** (`journal.py`, 25.A) : une ligne JSON par événement, écrite
par un thread dédié derrière une file (la boucle MIDI n'attend jamais le
disque), vidée sur la carte toutes les 2 s : une coupure de courant perd
2 s au plus. Chaque ligne porte `t_ns`, la position (mesure, tick) et :

| Événement | Contenu | Source |
|---|---|---|
| `session` | projet, version, commit, date | en-tête |
| `transport` | start, stop, continue | DT2 |
| `bar` | numéro de mesure, BPM, position dans la phrase | horloge |
| `pattern` | pattern (`A03`), banque | Program Change |
| `mute` | track, état, `scope` (`global` CC 94, `pattern` CC 110) | `mk2`, `dt2` ou `loop` |
| `cc` | track, paramètre, valeur | `mk2`, `dt2` ou `loop` |
| `note` | track, note, vélocité | `mk2`, `arp` ou `loop` |
| `geste` | mode, groupe, preset d'arpège, quantize, REC de la boucle | `mk2` |

**Codé en 25.A (v0.51.0, 2026-11-26)**, écarts au cadrage compris :

- Origine des notes : `repeat` s'ajoute à `mk2`, `arp` et `loop` (les
  coups du NOTE REPEAT ne sont pas des frappes).
- `geste` porte les réglages de jeu (`mode`, `bank`, `track`, `quantize`,
  `division`, `loop`, `arp_preset`) et n'est écrit que quand l'un d'eux
  change, quel que soit le bouton ou l'encodeur qui l'a changé.
- Position prise à l'envoi : une note d'arpège ou de boucle confiée à
  l'ordonnanceur en avance (`play.horizon_ms`) est notée quelques
  millisecondes avant de sonner.
- Note off, pitch bend et aftertouch ne sont pas notés.
- L'écran de sélection donne l'espace libre (`REC SESSION ON   21 GB
  free`) ; l'autonomie en heures viendra avec l'audio (25.B), dont elle
  dépend.
- Le journal s'ouvre une fois la MK2 et la DT2 ouvertes : une relance du
  service faute de matériel ne crée pas de dossier de session.
- `state/sessions/` et `state/rec-sessions.json` ne passent pas par la
  synchro Mac / Pi (`state_sync.py`) : `sessions pull` s'en chargera (25.C).

Volume : `bar` à 165 BPM = 165 / 4 × 60 = 2 475 lignes par heure ; les CC
dominent, de l'ordre de quelques Mo par heure, sans enjeu pour la carte.

**Audio** (25.B, après vérification sur le Pi) : `arecord` en processus
séparé sur la carte USB de la DT2 (main stéréo, mode USB class-compliant),
48 kHz 16 bits. Taille : 48 000 × 2 × 2 = 192 000 octets/s, × 3 600 =
691 Mo par heure. L'heure de départ de la capture est notée au journal
pour caler le son sur les mesures.

- **Garde-fou disque** : à l'armement, l'écran donne l'espace libre et
  l'autonomie (libre − 2 Go de réserve, divisé par 691 Mo/h). Sous 2 Go
  libres, l'audio n'est pas lancé (journal seul). En jeu, la capture
  s'arrête proprement sous 1 Go libre. Aucune suppression automatique :
  `sessions pull --purge` efface du Pi ce qui a été rapatrié et vérifié.
- FLAC (environ 60 % du WAV, estimation) seulement si la charge mesurée
  le permet.

**Rapatriement et rapport** (25.C sans audio, 25.D avec) :

- `mr-brain sessions pull` sur le Mac : `rsync` par ssh depuis le Pi,
  rejouable, hors git (trop lourd pour le dépôt).
- `scripts/session_report.py` : lit le journal, et l'audio s'il existe,
  en réutilisant `scripts/analyze.py` (LUFS, bandes, structure). Écrit
  `metrics.json` et `rapport.html` autonome (SVG en ligne, pas de CDN).
- Ce que le rapport mesure et critique : cf. « Analyse » ci-dessous.

### Analyse : la critique du set (25.C et 25.D, précisé le 2026-11-26)

Exemple de ce que le rapport doit dire, en tête :

> **Axe 1. L'ouverture stagne.** A01 à A04, mesures 1 à 96 (0:00 à
> 2:24) : 3 phrases de 32 sans entrée ni sortie de track, 2 gestes
> d'encodeur, énergie stable à ± 0,5 LU. Principe 2 de la doctrine : une
> boucle peut tourner longtemps *si quelque chose évolue lentement*.
> Piste : une entrée par phrase (ordre des mutes, doctrine §4) ou un
> filtre qui s'ouvre sur les 96 mesures.

Un constat a toujours ces cinq parties : **où** (pattern, mesures,
minutes), **mesure**, **seuil**, **principe** cité avec son renvoi,
**piste d'action**. Pas de constat sans mesure, pas de jugement de goût
(« ce son est faible ») : le rapport critique la conduite du set, pas la
matière.

**Référence de la critique**, trois sources, aucune valeur recopiée :

- les **principes** de `digitakt/doctrine.md` §4 (mutes), §6
  (construction du set), §9 (partage des fréquences) ;
- le **plan** du set : tempos, phrases et banques du projet, durées des
  sections de la doctrine du set. Les durées ne sont que dans un tableau
  en prose : à ajouter au front matter `mrbrain.banks` (`duree: [10, 15]`,
  en minutes) et à faire suivre par `convert` ;
- les **morceaux de référence** de la bibliothèque, par genre de banque :
  l'équilibre des bandes et le facteur de crête de la session sont
  comparés aux leurs, calculés par la même fonction de `scripts/analyze.py`.

**Unités** : la mesure (grain des courbes), la **phrase** de la banque
(grain des constats), le pattern, la section (banque), le set. Un
**geste** = une suite de CC d'un même paramètre séparés de moins de 2 s,
gardée avec son amplitude ; une **décision** = entrée ou sortie d'une
track structurante (kick 1, rumble 2, basse 9, lead 10) ou changement de
pattern.

**Règles.** Journal seul (25.C) :

| Règle | Mesure | Principe |
|---|---|---|
| Section hors durée | durée jouée par banque contre la plage du plan | §6.1, arc |
| Stagnation | phrases consécutives sans décision ni geste | §6.2 |
| Agitation | plus d'un mute par 8 mesures ou plus d'une décision par 16, sur une fenêtre | §4, §6.2, §6.3 |
| Changements empilés | plusieurs décisions sur la même mesure, hors bascule de section | §6.3 |
| Hors phrase | part des décisions qui ne tombent pas sur le 1 d'une phrase de 8, écart en mesures | §6.6 |
| Kick coupé | nombre de coupures, durée de chacune, durée de kick tourné avant, retour sur le 1 ou non | §6.4 |
| Jamais retranché | tracks entrées et jamais ressorties d'une section ; rapport entrées / sorties | §6.5 |
| Textures | gestes par famille de paramètres (filtre, drive, delay, reverb) et par section ; familles jamais touchées | §6.8 |
| Origine des mutes | part main / boucle de gestes par section | §4 |
| Tempo | paliers joués contre le plan (C et D : + 2 BPM par 32 mesures), stabilité ailleurs | plan du set |
| Matière inutilisée | patterns jamais joués, tracks jamais démutées | §6.9 |
| Début et fin | fiche des 2 premières et 2 dernières minutes : délai avant la première décision, fin nette ou étirée | §6.11 |

Avec l'audio (25.D) :

| Règle | Mesure | Principe |
|---|---|---|
| Arc d'énergie | LUFS par phrase, lissé : nombre de sommets, place du premier, respirations, pente par section | §6.1 |
| Énergie plate | phrases consécutives à ± 1 LU sans respiration | §6.1, §6.10 |
| Pas d'espace | part du temps à pleine charge ; plus longue durée sans chute d'au moins 3 LU | §6.10 |
| Zone chargée | facteur de crête sous celui des références pendant plus d'une phrase, crêtes au plafond | §6.10, §9 |
| Équilibre des bandes | parts sub / grave / bas-médium / médium / aigu par phrase contre la plage des références du genre | §9 |
| Grave encombré | part du sub et du grave au-dessus de la plage alors que kick, rumble et basse jouent ensemble | §9, KT23 |
| Stagnation réelle | règle « Stagnation » confirmée ou levée par le son : énergie et centre spectral stables ou non | §6.2 |
| Silences programmés | chute d'une bande sans mute au journal : variation écrite dans le pattern | §6.3, étage du tour |
| Effet d'un retour | gain d'énergie au retour du kick selon la durée de son absence | §6.4, §6.5 |

**Seuils** : ceux que la doctrine chiffre sont repris d'elle (un mute par
phrase de 8, une décision par 16 ou 32, paliers de 2 BPM) ; les autres
(LU, parts de bandes, nombre de phrases) partent des valeurs ci-dessus,
marquées « à étalonner » et réglées sur les trois premières sessions.
Tous dans un seul bloc de configuration, affichés dans le rapport à côté
de chaque mesure.

**Rapport** (`rapport.html`), du plus utile au plus détaillé :

1. **Verdict** : trois axes d'amélioration au plus, classés par poids
   (durée touchée × écart au seuil), et deux points forts mesurés de la
   même façon (une règle largement respectée est dite).
2. **L'arc** : frise des banques et patterns, courbe d'énergie, tempo,
   plan en filigrane.
3. **Une fiche par section** : durée contre le plan, constats, couloirs
   de mutes par track colorés par origine, gestes, bandes.
4. **Détail** : tableau des patterns (mesures jouées, phrases, décisions,
   gestes), tous les constats, seuils utilisés.

**Limites, dites dans le rapport** : le main seul, donc pas de niveau
par track (« la basse est trop forte » ne se mesure pas, seulement « le
grave déborde ») ; pas de jugement sur le choix des sons ni sur la
justesse d'une transition à l'oreille ; l'état des mutes de pattern à
l'entrée d'un pattern n'est connu que si la DT2 l'envoie (question
ouverte 20), sinon les couloirs de mutes partent du premier mute vu.

**À vérifier sur le Pi avant 25.B** (question ouverte 19) : la DT2
apparaît-elle en capture (`arecord -l`), charge CPU d'`arecord` pendant
le jeu, retour du lag des pads ou de la gigue d'envoi (banc de la
slice 2), espace libre de la carte (`df -h`).

**Hors périmètre** : marqueur posé en jeu depuis la MK2 (« à revoir »),
capture piste par piste (Overbridge, absent du Pi),
écoute ou lecture depuis la MK2, analyse sur le Pi, comparaison entre
sessions, envoi automatique par le réseau.

**Critère de fin** : une session solaris de 30 min armée à la MK2 donne,
après `sessions pull`, un rapport qui retrouve chaque changement de
pattern à la mesure près, l'origine de chaque mute, et au moins un
constat juste à la relecture ; aucun lag aux pads pendant la capture.

## Slice 26 : départ d'effet par track (cadrage ouvert le 2026-11-30, deux options, non arbitré)

Exemple : le pattern tourne, tu tiens le bouton de départ de la MK2 et tu
frappes le pad 3. La caisse claire de la track 3 part dans une reverb
longue pendant que tu tiens ; tu relâches, la queue de reverb finit seule
et le sec reprend. Avec l'encodeur maître tu doses le retour de l'effet.

But : un effet audio temps réel, hors de la DT2, utilisé comme départ
créatif, **choisi track par track** depuis la MK2 (priorité donnée par
l'utilisateur le 2026-11-30). Le retour de l'effet dans la DT2 n'est pas
une exigence.

**Statut** : deux options décrites, aucune retenue. Rien n'est à coder
avant l'arbitrage. Cette slice révise la ligne « Audio » du hors
périmètre.

**Projet voisin** (2026-12-08) : la boîte de transition
[[miss-track/SPEC]] (capture du mix, boucle au tempo, crossfader) est un
projet distinct, sans lien avec le Pi. Elle a besoin du main stéréo de la
DT2, que l'option A transforme en deux bus mono : la cohabitation est à
reprendre à l'arbitrage (question 8 de sa spec).

### Ce que mr-brain fait dans les deux options

- **Choisir les tracks envoyées** : un bouton tenu + pad n ouvre le
  départ de la track n tant que le pad est tenu ; avec SHIFT, le départ
  reste ouvert (bascule). Bouton à choisir parmi les non affectés
  (proposition : `SAMPLING`), à arbitrer.
- **Doser l'effet** : niveau du retour à l'encodeur maître, bouton de
  départ tenu ; coupure du retour d'un geste (à arbitrer).
- **Montrer l'état** : pads des tracks envoyées allumés bouton tenu,
  niveau du retour à l'écran droit.
- **Boucle de gestes** (slice 22) : les gestes de départ s'y enregistrent
  comme les autres.

### Option A : le pan comme départ, effet dans un Daisy Pod

```
MK2 <--USB HID--> Pi (mr-brain) <--USB MIDI--> DT2 (USB MIDI seul)
                       |                        |            |
                       | MIDI : mutes, niveaux, | MAIN OUT L | MAIN OUT R
                       | paramètres d'effet     | (sec)      | (départ)
                       v                        |            v
                   Daisy Pod <------------------|------------+
                   (effet seul, 100 % traité)   |
                       | OUT L / R              |
                       v                        v
                   table : voies 2-3 (retour)   voie 1 (sec, au centre)
```

- **Principe** : le main de la DT2 n'est plus une paire stéréo mais deux
  bus mono. À gauche le sec, à droite ce qui part dans l'effet. Le pan
  d'une track règle sa part envoyée.
- **mr-brain** : le départ de la track n est son pan, CC 90 sur le canal
  de la track (`digitakt/kb/fiches/5-midi/01-cc-nrpn.md`). Départ fermé = pan à fond à
  gauche, départ ouvert = pan vers la droite, à une valeur réglable.
  Aucun flux audio sur le Pi.
- **Daisy Pod** : livrable séparé, hors du paquet `mr-brain` (firmware
  C++ ou Pure Data compilé, à cadrer à part). Entrée = main R, sortie
  stéréo 100 % traitée, commandé en MIDI par le Pi : mute de l'entrée
  (la queue d'effet continue), niveau du retour, paramètres de l'effet.
  Ses potentiomètres servent de secours si le Pi tombe.
- **Liaison Pi → Daisy**, à choisir (question 21) : MIDI série depuis les
  broches du Pi vers la prise TRS du Pod (préférée, rien de plus sur le
  bus USB) ; USB MIDI ; ou la sortie DIN de la DT2.
- **Variante additive** : un câble en Y sur MAIN OUT R, une branche vers
  la table (voie 2, au centre), l'autre vers le Daisy. La table somme L
  et R pour le sec : la track reste présente quel que soit son pan, le
  pan ne règle plus que l'envoi. Quatre voies de table au lieu de trois.
  Sans ce Y, tourner le pan fait baisser le sec à mesure que l'envoi
  monte.

Coûts connus :

- **Le sec est mono.**
- **Les pans des kits sont à revoir** : tracks sèches à fond à gauche
  dans tous les patterns de solaris.
- **Ce qui est stéréo dans la DT2 fuit dans le départ** : delay, reverb
  et chorus internes, samples stéréo, LFO sur le pan.
- **Une table** avec trois ou quatre voies libres.
- **Un second firmware** à écrire et à maintenir.

Vérifié sur la DT2 le 2026-11-30 (cf. Constats pan, question 22) :

- **Le CC 90 sur le canal de la track pilote son pan**, 0 = gauche,
  127 = droite. Loi à puissance constante : sans le Y, le sec perd
  2,7 dB au centre puis disparaît ; avec le Y, la somme L + R est la
  même aux deux extrêmes et gonfle de 3,2 dB au centre.
- **Le geste ouvre donc le départ à 127 et le referme à 0**, sans
  valeur intermédiaire par défaut : avec le Y le sec ne bouge pas.
- **Le pan ne revient pas tout seul** : la valeur reçue reste dans le
  pattern en mémoire, y compris après un changement de pattern et
  retour. mr-brain referme lui-même chaque départ : au relâchement, au
  changement de pattern, à l'arrêt du transport, à son extinction. Une
  sauvegarde faite départ ouvert enregistre le pan à droite.
- **En LIVE REC, les gestes de départ s'écrivent dans le pattern** en
  trigs de verrouillage portant un p-lock de pan. À arbitrer : les
  laisser s'écrire (un départ enregistré se rejoue seul) ou bloquer le
  geste pendant le LIVE REC.

Reste à vérifier : les prises MIDI du Pod.

### Option B : routage USB par Overwitch, effet dans le Pi

```
MK2 <--USB HID--> Pi (mr-brain) <--USB MIDI--> DT2 (mode Overbridge)
                   |                             ^      |
                   | JACK : branche la track n   |      | USB audio : 16 tracks
                   v sur l'entrée de l'effet     |      v séparées
              moteur d'effets <---- Overwitch <--+------+
                   |                    |
                   +---> retour USB ----+--> entrée Main de la DT2 --> MAIN OUT
                                                                       stéréo
```

- **Principe** : la DT2 en mode Overbridge livre ses 16 tracks séparées
  par USB. Overwitch (Overbridge sous Linux) les expose à JACK sur le
  Pi ; un moteur d'effets traite les tracks choisies et renvoie son
  retour par USB dans l'entrée Main de la DT2.
- **mr-brain** : le départ de la track n est une connexion JACK (track n
  L / R vers l'entrée de l'effet), ouverte et fermée par le geste. Les
  pans ne sont pas touchés.
- **Ce que ça garde** : le sec stéréo, les kits tels quels, une seule
  paire de sorties vers la sono, pas de table.
- **Réglage DT2** : `USB CONFIG` en Overbridge, contre la valeur de
  « Réglages DT2 requis » (USB MIDI). Le port MIDI USB reste présent
  dans ce mode (constaté).
- **Moteur d'effets** : non choisi, non mesuré.

Coûts et blocages connus (cf. Constats Overwitch) :

- **Le Pi 3B n'est pas fiable sur la durée avec ce flux** : trois
  plantages noyau et une carte SD devenue illisible le 2026-11-30, cause
  non départagée entre alimentation, carte SD et pilote USB. Un
  plantage fige l'USB, donc la MK2 et le MIDI : tout l'instrument tombe.
- **Deux règles d'exploitation** : après un plantage du Pi, éteindre
  puis rallumer la DT2 ; ne pas éteindre la DT2 après un passage
  d'Overwitch.
- **Jamais mesurés** : la latence de la boucle track → Pi → DT2, la
  charge avec un moteur d'effets.

Préalables, dans l'ordre : alimentation officielle 2,5 A et carte SD
neuve (commandées le 2026-11-30), journal persistant sur le Pi, banc
long en réception seule, essai du pilote `dwc2` refait proprement,
mesure de la latence du retour.

### Comparaison

| | A : pan + Daisy Pod | B : Overwitch sur le Pi |
|---|---|---|
| Sélection par track | oui, par le pan | oui, par connexion JACK |
| Sec | mono | stéréo |
| Kits solaris | pans à revoir | inchangés |
| Table | 3 ou 4 voies | aucune |
| Audio sur le Pi | aucun | 16 tracks + retour |
| Latence de l'effet | environ 1 ms (annoncé, à mesurer) | non mesurée |
| Risque pour mr-brain en live | nul (pannes indépendantes) | fort tant que la cause des plantages n'est pas trouvée |
| À développer | gestes mr-brain + firmware Daisy | gestes mr-brain + moteur d'effets + service Overwitch |
| Matériel à acheter | Daisy Pod, câbles | rien si le 3B tient, sinon Pi 4 ou 5 |

### Critère de fin (par option, à préciser à l'arbitrage)

- **A** : sur un pattern de solaris aux pans révisés, bouton de départ
  tenu + pad 3 envoie la seule track 3 dans l'effet, le relâchement
  laisse finir la queue, le sec ne bouge pas de niveau (variante
  additive) ; Pi débranché, le Daisy continue de sonner.
- **B** : même geste, sec stéréo intact, une heure de jeu sans xrun,
  sans erreur Overwitch et sans plantage, mr-brain actif.

## Slice 27 : grille de pas, mode STEP (cadré le 2026-12-07, jamais codée, remplacée le 2026-12-30 par la slice 40)

Exemple : DT2 lancée à 152 BPM, track 3 sélectionnée, grille de 2 mesures.
STEP allume la grille : les 16 pads montrent la mesure 1, pas 1 en haut à
gauche, une rangée par temps. Un appui sur les pads des pas 1, 5, 9 et 13
pose quatre coups, qui jouent dès le tour suivant. Pad du pas 13 tenu,
l'encodeur CUT descend à 40 : ce coup seul sonne fermé, les trois autres
gardent le filtre de la track. Flèche de transport ▶ : mesure 2, encore
vide ; un coup sur le pas 15, pad tenu, encodeur `NOTE` monté d'un degré.
La DT2 passée en LIVE REC pendant un tour garde les coups en trigs et les
valeurs en p-locks.

**Arbitré le 2026-12-07** (réponses de l'utilisateur) :

- **Le Pi tient la grille et la rejoue**, il ne reflète pas le pattern de
  la DT2 : il ne peut ni lire les trigs de la machine ni en effacer en
  MIDI. La ligne « séquenceur propre » du hors-périmètre est levée pour
  ce mode (cf. Périmètre).
- **STEP bascule la grille** ; le mode ACID V de la slice 23 quitte ce
  bouton (cf. slice 23, bouton de remplacement à confirmer).
- **Longueur 1, 2 ou 4 mesures**, en 1/16 (16, 32 ou 64 pas).
- **Pads = pas** d'une mesure, de gauche à droite et de haut en bas :

  | Rangée | Pads MK2 | Pas |
  |---|---|---|
  | haut | 13 14 15 16 | 1 2 3 4 |
  | | 9 10 11 12 | 5 6 7 8 |
  | | 5 6 7 8 | 9 10 11 12 |
  | bas | 1 2 3 4 | 13 14 15 16 |

- **Pad tenu + encodeur = valeur verrouillée sur ce pas**, comme TRIG
  tenu + bouton sur la DT2 : tous les paramètres des pages d'encodeurs
  (p1, p2, dont MW, BC et PB), plus la hauteur et la longueur de la note.

**Proposé, à confirmer** (détail non arbitré, à valider avant ou pendant
le code) :

- **Une grille par track**, 16 au plus ; toutes jouent ensemble, les pads
  montrent et éditent celle de la track sélectionnée. SELECT + pad et
  MUTE + pad gardent leur rôle (track n), la grille affichée suit la
  sélection.
- **Appui** : sur un pas vide, le pas est posé à l'appui, vélocité = la
  pression. Sur un pas posé, un appui bref (moins de 300 ms, sans
  encodeur tourné) le retire au relâché ; tenu ou suivi d'un réglage, il
  reste. Transport arrêté, poser un pas fait entendre sa note une fois.
- **Page `STP`**, en tête des pages d'encodeurs tant que la grille est
  active (BROWSE ◀ ▶ passe ensuite à p1 et p2) :

  | Encodeur | 1 | 2 | 3 | 4-8 |
  |---|---|---|---|---|
  | Étiquette | NOTE | LEN | VEL | — |
  | Effet, pad tenu | hauteur du pas : par degré de la gamme de la banque, par tranche sur une track de la table `mpc` | durée de la note, de 1/4 de pas à 16 pas | vélocité du pas | sans effet |

  Sans pad tenu, `NOTE`, `LEN` et `VEL` règlent les valeurs des prochains
  pas posés sur cette track. Note de départ : la dernière jouée aux pads
  sur la track, sinon `step.default_note`.
- **Encodeur de p1 / p2, pad tenu** : la valeur est verrouillée sur le
  pas, rien ne part vers la DT2 avant le passage du pas. Sans pad tenu,
  l'encodeur fait ce qu'il fait hors grille (CC immédiat, valeur de la
  track). Plusieurs pads tenus : le même verrou sur chacun.
- **Lecture d'un verrou** : au pas, le Pi envoie les CC verrouillés puis
  la note ; au pas suivant, il renvoie la valeur de la track pour chaque
  paramètre que ce pas ne verrouille pas à son tour (valeur connue du Pi,
  cf. Encodeurs → DT2). MW, BC et PB suivent la même règle.
- **Retirer les verrous d'un pas** : ERASE tenu + pad. ERASE bref, grille
  active : vide la grille de la track sélectionnée (la boucle de gestes
  n'est vidée par ERASE que hors grille).
- **Copier un pas** (ajouté le 2026-12-15) : DUPLICATE tenu, le premier
  pad frappé est la source, les suivants reçoivent la copie. Tout le pas
  est copié : posé ou vide, hauteur, durée, vélocité et verrous. La source
  est gardée tant que DUPLICATE est tenu : changer de mesure affichée (◀ ▶)
  permet de coller dans une autre mesure. Même geste qu'en `ASEQ`
  ([SEQUENCEUR.md](SEQUENCEUR.md), « Copier un pas »).
- **Longueur** : STEP tenu + boutons d'écran 1 à 3 = 1, 2, 4 mesures,
  commune à toutes les grilles. Allonger ajoute des mesures vides ;
  raccourcir cache les mesures en trop sans les effacer.
- **Mesure affichée** : flèches de transport ◀ ▶ (l'octave passe par
  `NOTE`), LED pleine du côté où il reste une mesure. Pas de suivi
  automatique de la lecture.
- **LED des pads** : pas vide éteint, pas posé à la couleur de la track,
  pas verrouillé en blanc, pas en cours de lecture en surbrillance (sur
  la mesure affichée seulement).
- **Écrans** : à gauche, les 1 à 4 mesures en miniature (pas posés,
  mesure affichée encadrée, tête de lecture) ; à droite, étiquette de
  mode `STEP` et, pad tenu, les valeurs du pas (`NOTE`, `LEN`, `VEL` et
  les verrous de la page en cours, les autres en `--`).
- **Entrée et sortie** : STEP entre depuis `MPC`, `KEYS` ou `ARPG` (LED
  allumée) et y ramène ; PAD MODE sort vers `MPC`. Sortie du mode : les
  grilles continuent de jouer, les pads retrouvent leur rôle. SHIFT +
  STEP coupe ou relance toutes les grilles sans les vider.
- **Transport** : calé sur le départ du transport, Start repart du pas 1,
  Stop coupe les notes. Swing du Pi appliqué, comme au repeat. La grille
  s'édite transport arrêté.
- **En mémoire seulement**, comme la boucle de gestes : perdue à
  l'extinction et au changement de projet ; un changement de pattern sur
  la DT2 la laisse tourner.
- **Boucle de gestes (slice 22)** : les deux jouent ensemble ; les gestes
  faits en mode STEP ne sont pas enregistrés par REC.

**Points durs, à trancher en codant** :

1. Valeur de la track inconnue du Pi (jamais vue : 64 par défaut) : le
   retour après un pas verrouillé enverrait 64 au lieu de la vraie
   valeur. Proposé : refuser le verrou tant que le paramètre n'a pas été
   tourné une fois (`turn it first`).
2. Encodeur tourné à la main pendant que la grille renvoie la valeur de
   la track : la main l'emporte, la nouvelle valeur devient celle du
   retour.
3. Note plus longue que l'écart au pas suivant de la même track : note
   off avant le nouveau note on, ou chevauchement laissé à la DT2.
4. Paramètres globaux (`FBK`, marqué `fx`) : verrouillables par pas ou
   exclus.

**Préalables, sondes sur la DT2** (questions 24 et 25) : ce que le
retour à la valeur de la track écrit en LIVE REC, et ce que la DT2 garde
de la longueur de note, de MW, BC, PB et de l'aftertouch reçus en MIDI.
Leur résultat borne ce que la gravure promet ; tant que le Pi rejoue,
tout s'entend.

**Hors périmètre** : lecture ou effacement des trigs de la DT2,
sauvegarde des grilles (par pattern, par projet), plus de 4 mesures,
autre division que le 1/16, longueur propre à chaque track, micro-timing,
probabilité, conditions et ratchets par pas, copie d'une rangée ou d'une
mesure entière, annuler / rétablir, pas saisis en jouant (LIVE REC du Pi), pilotage du LIVE REC de
la DT2 depuis la MK2.

**Critère de fin** : l'exemple ci-dessus tourne trois tours sans note
bloquée ni dérive contre le kick ; le coup verrouillé sonne fermé et les
autres gardent le filtre de la track ; retirer un pas le fait taire au
tour suivant ; changer de track montre une autre grille pendant que la
première joue ; un tour capté en LIVE REC sur la DT2 relit les mêmes
coups et le verrou de CUT.

## Slice 28 : façade MK2 de miss-track, `mr-brain trackz` (reprise et codée le 2026-12-08, v0.54.0)

Exemple : sur le Mac, MK2 branchée, `mr-brain trackz --show` dans un
terminal. L'écran gauche affiche `TRACKZ`, GROUP A, GROUP B et REC
luisent faiblement. Un cran de l'encodeur maître vers la droite :
`CC  24   65` part sur le port MIDI virtuel `mr-brain trackz`. REC
appuyé puis relâché : `CC  29  127`, `CC  29    0`, et sa LED passe en
plein le temps de l'appui.

But : donner à l'app `miss-track` (prototype sur le Mac, « Slice 1 » de
[[miss-track/SPEC]]) la MK2 pour façade, sans qu'elle lise le HID.

- **Sous-commande `mr-brain trackz`** : ouvre la MK2, crée le port
  virtuel `mr-brain trackz` et traduit. Elle n'ouvre pas la DT2 et ne
  lance pas le moteur : pendant l'essai, la MK2 ne joue pas la DT2.
  `mr-brain play` et `mr-brain trackz` ne tournent pas en même temps
  (une seule ouverture de la MK2).
- **Table des messages** : celle de [[miss-track/SPEC]] (« Slice 1 »,
  CC 16 à 30, canal 1), qui fait foi. `trackz.py` la consomme et ne la
  redéfinit pas ici.
- **Traduction seule** : SHIFT, l'accélération et le sens des gestes
  sont interprétés par l'app. Les pads et les boutons hors table
  n'envoient rien.
- **Déplacement de plus de 63 pas** entre deux lectures : envoyé en
  plusieurs messages dont la somme rend le déplacement (la valeur
  relative porte au plus 64 ± 63).
- **LED** (proposition de miss-track, codée ainsi) : GROUP A, GROUP B et
  REC faibles au repos, pleins tant qu'ils sont tenus. Aucun retour de
  l'app dans cette slice.
- **Pads et LED des scènes** (v0.56.0, 2026-12-08) : les 16 pads partent
  en CC 32 à 47, une fois à la frappe et une fois au relâchement ; l'app
  renvoie l'état des scènes en SysEx et mr-brain allume les pads et
  GROUP A / GROUP B. Messages, couleurs et règles : [[miss-track/SPEC]],
  « Scènes aux pads de la MK2 (4.E) », qui fait foi. Code :
  `trackz.pad_messages`, `trackz.scene_state`, `trackz.leds`.
- **Écrans** : `TRACKZ` à gauche, rien à droite ; éteints à la sortie.
  Depuis la v0.55.0 (2026-12-08), dès que l'app tourne, ce sont ses
  images qui s'affichent : le port `mr-brain trackz` existe aussi en
  entrée, l'app y envoie chaque écran par tranches de 8 lignes en SysEx
  et mr-brain pousse chaque tranche telle quelle en HID, sans rien
  dessiner. Format et mise en page : [[miss-track/SPEC]], « Écrans de la
  MK2 (4.D) », qui fait foi. Un SysEx qui n'est pas une tranche valide
  est ignoré. Code : `trackz.screen_report`, `midi_io.VirtualSysexIn`,
  `display.chunk_report`.
- **`--show`** : chaque message envoyé s'affiche dans la console.

Critère de fin : les messages de la table arrivent tels quels à une app
qui écoute le port (vérifié le 2026-12-08 en boucle locale : CC 24, CC
18 et CC 29 reçus) ; à confirmer avec l'app `miss-track` quand elle
existe, et à la main sur chaque commande de la table avec `--show`.

### Commande de la boîte depuis le Pi (reportée le 2026-12-08)

> **Reportée le 2026-12-08** : la boîte miss-track porte finalement ses
> propres contrôles (8 potards, 3 boutons, crossfader). La commande
> depuis la MK2, sur le Pi et en live, devient une option pour plus
> tard ; le texte ci-dessous date de la version sans contrôles et sera
> à reprendre, en particulier « la capture se lance depuis la MK2
> seulement », qui ne tient plus.

Exemple : fin de la banque B-FLATIRON. Le geste de capture sur la MK2
fait figer à la boîte [[miss-track/SPEC]] les 2 mesures qui viennent
de passer, la boucle tourne. Les 8 encodeurs règlent les effets de la boucle ; bouton de
scène B tenu, l'encodeur du filtre descend : la valeur est mémorisée
pour le côté B. Le crossfader, lui, est sur la boîte.

But : mr-brain est le contrôleur de la boîte de transition miss-track,
qui n'a ni potards ni boutons (décision du 2026-12-08). La boîte est un
projet distinct ; cette slice ne couvre que le côté MK2 et Pi.

**Arbitré le 2026-12-08** :

- **La capture se lance depuis la MK2 seulement.**
- **Le crossfader et le bypass restent sur la boîte**, mr-brain ne les
  commande pas.
- **La clock de la boîte vient de la DT2 en DIN**, mr-brain ne la relaie
  pas.

**À cadrer** (rien n'est arbitré, rien à coder avant) :

- **Entrée dans le mode** : quel bouton, parmi les non affectés (SCENE
  et SAMPLING sont déjà proposés pour les slices 23 et 26).
- **Capture et longueur** : geste de capture, choix de 1, 2 ou 4 mesures.
- **Encodeurs** : une page de 8 paramètres d'effet.
- **Scènes** : geste de mémorisation pour A et pour B.
- **Écrans** : longueur, paramètres, valeurs mémorisées ; mr-brain
  n'affiche que ce qu'il a envoyé tant que la boîte ne renvoie rien
  (question 11 de la spec miss-track).
- **Boucle de gestes** (slice 22) : ces gestes s'y enregistrent-ils ?
- **Sortie MIDI vers la boîte** : liaison isolée, question 26.
- **Réglage DT2** : la boîte prend sa clock sur la prise MIDI OUT, ce
  qui demande `OUTPUT TO` = `MIDI+USB` au lieu de `USB` (« Réglages DT2
  requis »). À essayer avant de changer la valeur requise (question 13
  de la spec miss-track).

Dépendances : la table des messages MIDI est tenue dans
`miss-track/SPEC.md` (question 11) et fait foi ; mr-brain la consomme.
Préalable : slice 1 de miss-track.

Critère de fin, à préciser : boîte branchée, le geste de capture lance
une boucle de la longueur choisie, les 8 encodeurs agissent sur elle,
une valeur mémorisée en B s'entend quand le crossfader y arrive ; boîte
débranchée, mr-brain fonctionne comme avant.

## Slice 29 : dessin des écrans hors de la boucle de jeu (cadrée le 2026-12-09, à coder)

Exemple : sur le Pi, un pad frappé pendant que l'écran droit se
redessine. Aujourd'hui la note attend la fin du dessin, une dizaine de
millisecondes ; après la slice elle part au tour de boucle suivant, en
moins d'une milliseconde.

Constat, banc sans matériel du 2026-12-09 sur le Pi 3B (boucle de
`play` rejouée 30 s, clock simulée à 165 BPM, un pad par double croche,
version `bc1f102`) :

| Mesure | Valeur |
|---|---|
| Dessin des deux écrans | 10,5 ms médian, 13,5 ms au p99, un pic à 98 ms ; 6 053 ms sur 9 137 ms de boucle, soit 66 % |
| Tick du moteur | 0,09 ms médian ; 1 779 ms sur 9 137, soit 19 % |
| Traitement d'un pad | 0,15 ms médian |
| Processeur | 9,74 s sur 30 s, 32,5 % d'un coeur |
| Gigue d'envoi (fin de `send` − cible) | moyenne +0,6 ms, maximum 1,05 ms ; la même attente en C : 0,007 ms |
| Mémoire | 42 Mo |

Lecture : l'envoi tient à 1 ms près, le processeur n'est pas saturé,
une réécriture en C++ n'est pas justifiée (idée écartée sur mesure le
2026-12-09). Le seul point faible est le dessin : il se fait dans la
boucle, qui ne lit plus la MK2 pendant ce temps. Il occupe 10,5 ms
toutes les 50 ms, donc une frappe sur cinq attend, jusqu'à 10 ms.

But : la boucle de jeu (lecture HID, moteur, envois) ne s'arrête plus
pour dessiner.

- **Le dessin part dans un processus à part** (proposition ; un fil ne
  suffit pas, le GIL rendrait la main au dessin pendant la boucle). La
  boucle lui passe, au plus toutes les 50 ms, un instantané de ce que
  les écrans montrent ; il rend les rapports HID des tranches qui ont
  changé, que la boucle écrit. Un seul fil écrit sur la MK2.
- **Instantané** : ce que `render.left` et `render.right` lisent du
  moteur, figé dans un modèle (pydantic). À délimiter en lisant
  `render.py` : c'est le gros du travail.
- **Dessin en retard** : un instantané plus récent remplace celui qui
  attend ; aucune file ne grossit.
- **Processus de dessin mort** : la boucle continue de jouer, écrans
  figés, une ligne au journal ; relance au prochain instantané.
- **Banc intégré** : `mr-brain bench [--seconds 30]`, le banc du constat
  rangé dans le dépôt (`bench.py`, sans matériel), pour comparer avant
  et après, sur le Mac et sur le Pi.
- **Hors périmètre** : accélérer le dessin lui-même, les LED (déjà hors
  du dessin), le rendu en C++.

Limites du constat, à lever à l'essai : pas de vraie lecture HID ni
d'écriture USB dans le banc, un seul scénario (ni arpège ni boucle de
gestes), pic de 98 ms vu une fois.

Critère de fin : au banc sur le Pi, le tour de boucle au p99 passe sous
1 ms (10,7 ms aujourd'hui) sans que la gigue d'envoi monte ; MK2 et DT2
branchées, les écrans suivent comme avant et le jeu aux pads ne montre
pas de retard.

## Slice 30 : séquenceur, mode ASEQ (cadrée le 2026-12-10, reprise le 2026-12-15, 30.A codée le 2026-12-24, 30.B à 30.E le 2026-12-25)

Spec complète : **[SEQUENCEUR.md](SEQUENCEUR.md)**, qui fait foi.

NAVIGATE allume `ASEQ` : les notes tenues de l'`ARPG` sont jouées par une
séquence éditée aux pads. Un rythme (pas allumés, types, longueur `LEN`) et
une mélodie (décalages `OFS` en degrés de la gamme, longueur `OLEN`)
bouclent chacun à leur longueur. S'y ajoutent une capture avec retour
(DUPLICATE), une banque de 16 séquences par projet (PATTERN tenu + pad), un
générateur euclidien, un hasard qui n'écrit rien, une accumulation par
pas et une seconde voix déduite de la première (contrepoint), et une page
`TIME` (groove et accidents de rythme périodiques). Tranches 30.A à 30.I.

## Slice 31 : la pression des doigts dans l'arpège, gate et ratchet (cadrée le 2026-12-22, à coder)

Exemple : mode `ARPG`, division 1/16, `GATE` 50 %, pads Bb, Db et F tenus
sans forcer : l'arpège tourne comme aujourd'hui. Le doigt du Db appuie un
peu plus : chaque Db s'allonge jusqu'à toucher la note suivante, Bb et F
restent courts. Il appuie à fond : chaque Db part deux fois dans son pas,
puis trois. Il relâche la pression : le Db redevient une note ordinaire.

D'où on part : la pression courante de chaque pad règle déjà la vélocité
de sa note, relue à chaque pas (slice 11). Idée venue du latch et de
l'aftertouch polyphonique de l'Hydrasynth ; la DT2 ne reçoit pas
d'aftertouch polyphonique, mais ici tout se décide dans le Pi avant
l'envoi : elle ne reçoit que des notes ordinaires, plus longues ou
répétées.

**Arbitré le 2026-12-22** : la DT2 reste le seul instrument piloté ; la
pression agit note par note sur la **durée** (gate) et sur le **ratchet**.
Poids, présence et octave par la pression : écartés pour l'instant.

**Proposé, à confirmer** :

- **Quatre zones de pression par pad**, lues au moment où le pas est
  planifié (une lecture par note, pas de changement en cours de note) :

  | Pression (sur 4095) | Effet sur la note du pad | Clé |
  |---|---|---|
  | sous 2350 | aucun : `GATE` réglé, pas de ratchet | `arp.pressure.from` |
  | de 2350 à 2800 | le gate monte en ligne droite de `GATE` à 100 % | `arp.pressure.gate_full` |
  | de 2800 à 3050 | ratchet double | `arp.pressure.ratchet2` (2800) |
  | au-dessus de 3050 | ratchet triple | `arp.pressure.ratchet3` (3050) |

  Exemple de calcul : `GATE` 50 %, pression 2575 : (2575 − 2350) /
  (2800 − 2350) = 225 / 450 = 0,5 ; gate = 50 + 0,5 × (100 − 50) = 75 %.
- **Seuils posés d'après la mesure du 2026-11-11** (slice 10) : pad tenu
  sans forcer, pointe 2334, donc rien sous 2350 ; pad enfoncé, médianes
  de 2882 à 3171. La zone du gate fait 2800 − 2350 = 450 unités, celle
  du ratchet double 3050 − 2800 = 250 : c'est étroit, le triple ne sera
  peut-être pas tenable par tous les doigts. À régler à l'essai ;
  `ratchet3: 0` le coupe.
- **Un ratchet venu de la pression garde le `GATE` réglé**, pas le gate
  allongé : chaque coup du pas dure `GATE` % de sa part, comme un `r` de
  motif (slice 18). Appuyer un peu allonge, appuyer fort roule.
- **Réglage `arp.pressure.mode`** dans `config/default.yaml` : `off`,
  `gate`, `ratchet`, `both` (départ : `both`). En `ratchet` seul, la zone
  de 2350 à 2800 ne fait rien. Pas de réglage à la MK2 dans cette slice :
  les 8 encodeurs de PATTERN tenu sont pris ; entrée `PRS` à ajouter à la
  rubrique `JEU` du menu des réglages quand la slice 24 sera codée.
- **La frappe ne compte pas** : un pad ne module rien pendant
  `aftertouch.delay_ms` (120 ms) après sa frappe, sinon le pic d'une
  frappe forte (2553 à 3203 mesurés) roulerait la première note.
- **Avec un motif** : un pas `r`, `R`, `t` ou `T` garde au moins son
  ratchet, la pression peut seulement en ajouter (le plus grand des deux
  l'emporte) ; l'atténuation d'un pas `x` ne change pas ; silences et
  liées ne sont pas touchés ; une liée prolonge toujours le dernier coup.
- **Avec `CHD`** (un pad = un accord) : la pression du pad vaut pour
  toutes les notes qu'il donne.
- **Maintien (NOTE REPEAT), pad relâché** : plus de pression, donc ni
  gate allongé ni ratchet ; la note garde sa dernière vélocité, comme
  aujourd'hui.
- **Vélocité** : inchangée. Dans ces zones elle est déjà presque au
  maximum (`velocity.full_scale` 3000) : une note allongée ou roulée est
  aussi une note forte.
- **Boucle de gestes (slice 22)** : la pression des pads y est déjà
  enregistrée, donc gate et ratchet se rejouent avec la boucle ; à
  vérifier à l'essai.
- Rien à l'écran ni aux LED.

**Hors périmètre** : moduler une note maintenue en rappuyant sur son pad
(aujourd'hui cet appui, tous pads relâchés, remplace les notes ; il
faudrait changer la règle du maintien), latch en `KEYS`, mode `ASEQ`
(slice 30, à reprendre quand elle sera codée), hystérésis entre deux
zones, aftertouch envoyé à la DT2 pendant l'arpège, pilotage de
l'Hydrasynth.

**Limite connue** : une pression qui flotte autour d'un seuil fait
alterner les notes entre deux zones d'un pas à l'autre.

**Critère de fin** : DT2 lancée à 143 BPM, `ARPG` en 1/16, `GATE` 50 %,
trois pads tenus. Sans forcer, l'arpège sonne comme avant la slice ; un
doigt qui appuie allonge sa seule note ; à fond, sa note roule, calée sur
le kick, sans note bloquée ; une frappe forte ne roule pas sa première
note ; `mode: off` retrouve le comportement d'avant.

## Slice 32 : MK2 simulée, clock interne et sortie vers miss-tables (cadrée et codée le 2026-12-24, v0.57.0, à essayer)

Exemple : sur le Mac, ni MK2 ni DT2 branchées, l'app `miss-tables`
ouverte sur un patch. `mr-brain play --sim --synth --bpm 160 --project
projects/solaris.yaml` ouvre une fenêtre : les deux écrans, les 16 pads
et les boutons de la MK2. La touche `Q` tenue (pad 5) en `ARPG` : la note
part en doubles croches à 160 BPM dans `miss-tables`, l'écran gauche de
la fenêtre montre ce que la MK2 montrerait.

Origine : demande de l'utilisateur du 2026-12-24. Il veut séquencer et
arpéger la DT2 et `miss-tables`, et essayer sans la MK2. Arbitré le même
jour : **un seul séquenceur, dans `mr-brain`** (l'arpège et `ASEQ` ne
sont pas réécrits en C++ dans `miss-tables`, qui reçoit des notes en
MIDI), et une MK2 simulée pour l'essai. Les sept propositions (bibliothèque,
clavier, écart avec `miss-track`, souris, frappe, clock interne, noms des
options) ont été **confirmées par l'utilisateur le 2026-12-24**.

Constat, relevé du code le 2026-12-24 :

- **Le moteur ne connaît pas la MK2.** `Engine.handle` reçoit des
  `PadEvent`, `ButtonEvent` et `EncoderEvent` ; `Engine.leds()` rend un
  `LedState` ; `render.left` et `render.right` rendent deux images de
  256 x 64. Seule la boucle de `cmd_play` (`main.py`) parle à
  `Mk2Device` : `read`, `send_leds`, `write`, `close`.
- **Sans DT2, rien ne tourne.** `--dry-run` n'ouvre aucun port et la
  clock reste vide : pas de tempo, donc ni arpège ni note repeat.
- **`miss-tables` écoute déjà.** Son app crée le port MIDI virtuel
  `miss-tables`, joue les notes de tous les canaux et cale ses effets
  sur la clock MIDI et le Start (sa slice 7.D).
- **Pas de `tkinter`** dans le Python du projet (`.venv`) : une fenêtre
  demande une dépendance.

### Contenu

- **Une surface à la place de la MK2** (32.A). La boucle de jeu ne parle
  plus qu'à une interface : lire les événements, poser les LED, montrer
  une image par écran, fermer. La MK2 réelle (HID + `InputDecoder`) en
  est une réalisation, la fenêtre une autre. Aucun changement de
  comportement avec la MK2 branchée.
- **Fenêtre de la MK2 simulée** (32.B), option `--sim` de `play`. Elle
  dessine les deux écrans (les images de `render`, agrandies 2 fois),
  les 16 pads à leur couleur de LED, les 8 GROUP et les boutons avec
  leur LED. Bibliothèque : `pygame-ce`, dans un extra `sim` de
  `pyproject.toml` (le Pi ne l'installe pas).
- **Clock interne et sortie vers le synthé** (32.C), option `--synth`
  de `play`, à la place de la DT2 : les tops (24 par noire) sont
  fabriqués au tempo de `--bpm` (160 par défaut) et donnés à
  `ClockTracker` à leur heure théorique ; le transport part au
  lancement. Notes, pression, clock et Start sortent sur le port
  `miss-tables`. App `miss-tables` fermée : erreur dite en clair, comme
  pour une DT2 absente.
- **Les deux options sont indépendantes** :

  | Lancement | MK2 | Sortie et clock |
  |---|---|---|
  | `play` | réelle | DT2 (aujourd'hui) |
  | `play --sim` | fenêtre | DT2 |
  | `play --synth` | réelle | `miss-tables`, clock interne |
  | `play --sim --synth` | fenêtre | `miss-tables`, clock interne |

### Clavier de la fenêtre (AZERTY, touches lues à leur place physique)

| Geste de la MK2 | Clavier | Souris |
|---|---|---|
| Pads 13 à 16, 9 à 12, 5 à 8, 1 à 4 | `& é " '`, `A Z E R`, `Q S D F`, `W X C V`, touche tenue = pad tenu | clic = frappe brève ; clic droit = pad tenu jusqu'au clic suivant |
| Encodeurs 1 à 8, vers la droite | `T Y U I O P ^ $`, touche tenue | molette sur l'encodeur dessiné |
| Encodeurs 1 à 8, vers la gauche | `G H J K L M ù` et la touche suivante | molette |
| 8 boutons d'écran | les 8 touches de chiffres au-dessus des encodeurs, de `(` à `-` | clic |
| SHIFT | Maj | |
| Encodeur maître, son appui | flèches gauche et droite, Entrée | molette, clic |
| ERASE | Retour arrière | clic, clic droit = tenu |
| PAD MODE, PATTERN, NAVIGATE, DUPLICATE, NOTE REPEAT, SELECT, MUTE | Tab, puis `B N , ; : =` | clic, clic droit = tenu |
| Autres boutons (GROUP, BROWSE, REC, PLAY, SOLO...) | | clic, clic droit = tenu |
| Transport de la clock interne (`--synth`) | Espace : arrêt, puis départ sur un Start | |

- **Pads à gauche, encodeurs à droite** : un pad tenu d'une main, un
  encodeur tourné de l'autre, comme sur la MK2. C'est le geste de base
  d'`ASEQ` et de `STEP`. Écart avec l'app `miss-track`, où les encodeurs
  partent de `A` : elle n'a pas de pads au clavier.
- **Frappe** : pression fixe, réglable (`sim.pressure` : 2080 sur 4095,
  soit la vélocité 100 avec la courbe actuelle). `Alt` tenu : frappe
  forte (4095, vélocité 127). La pression ne varie pas pendant l'appui.
- **Encodeur au clavier** : touche tenue, pas répétés à vitesse fixe ;
  la vitesse et l'accélération se règlent à l'essai.
- **La ligne du bas de la fenêtre** rappelle les touches.

### Limites

- **Pression continue** (aftertouch de la slice 10, zones de la
  slice 31) : pas au clavier. À ajouter si la slice 31 doit s'essayer
  sans MK2 (proposé : molette sur un pad tenu).
- **`--synth` ne suit pas de Program Change** : pas de DT2, donc banque
  et pattern se changent à la main (GROUP).
- **Toutes les tracks sonnent dans le même patch** : `miss-tables`
  écoute tous les canaux. Les tracks 17 et 18, et DT2 + synthé joués
  ensemble, viennent avec le mode synthé de `mr-brain` (spec de
  `miss-tables`, « Gestes sur la MK2 »).
- **Le clavier garde ses limites** : certains claviers ne rendent pas
  plus de 3 ou 4 touches tenues à la fois.

### Hors périmètre

Simuler la DT2 (CC reçus, LIVE REC, Program Change) ; fenêtre sur le
Pi ; fenêtre commune avec l'app `miss-tables` ; tempo réglable en jeu ;
`trackz --sim` (l'app `miss-track` a déjà son clavier) ; enregistrer
les gestes du clavier pour les rejouer en test.

### Découpage

| Tranche | Contenu | Ce qu'on a à la fin |
|---|---|---|
| **32.A** | interface de surface tirée de la boucle de `cmd_play`, MK2 réelle derrière ; tests avec une surface factice | rien de visible : la boucle se teste sans matériel |
| **32.B** | fenêtre `--sim` : écrans, pads, boutons, LED, clavier et souris | `mr-brain` se pilote sans MK2, avec la DT2 |
| **32.C** | `--synth` : clock interne, sortie vers le port `miss-tables`, Espace | arpège et note repeat dans `miss-tables`, rien de branché |

La slice 30 (`ASEQ`) vient ensuite, essayée d'abord dans la fenêtre.

**Codé le 2026-12-24** (v0.57.0, les trois tranches) : `surface.py`
(`Surface`, `Mk2Surface`), `sim.py` (`SimPanel` pur, `SimSurface` en
pygame), `internal_clock.py`, `Realtime` dans `midi_io.py`, bloc `sim` de
la config, options `--sim`, `--synth`, `--bpm` de `play`. 23 tests, 358
verts, ruff et mypy propres.

**Posé en codant, à confirmer ou retirer** :

- **Sans `--project`, le transport ne part qu'une fois un projet
  choisi** : un Start ferme l'écran de sélection (règle du moteur).
- **Le top suivant est envoyé d'avance** au synthé, à son heure, par
  l'ordonnanceur ; le moteur, lui, reçoit chaque top à son heure
  théorique, donc sa mesure du tempo est sans gigue.
- **Boucle bloquée plus de 2 noires** (48 tops) : la clock repart de
  l'instant présent, sans rafale de tops en retard.
- **Stop envoyé au synthé à la fermeture**, et la fenêtre fermée arrête
  `play` comme Ctrl-C.
- **Deux réglages de plus** dans le bloc `sim` : `synth_port`
  (`miss-tables`) et `bpm` (160), le tempo sans `--bpm`.
- **Encodeur au clavier** : 8 unités brutes toutes les 30 ms (267 par
  seconde, un tour en 3,8 s) ; un cran de molette = 24 unités, une
  valeur à choix de l'arpège.
- **Clic sur l'encodeur maître dessiné** : son appui. Les deux touches
  Maj tiennent le même SHIFT.

**Vérifié sans écran le 2026-12-24** (pilote vidéo factice, port MIDI de
test dans un autre processus, touches injectées) : sur 3,9 s à 160 BPM,
1 Start, 252 tops, écart moyen entre deux tops reçus 15,643 ms (15,625
attendus, de 14,5 à 20,1 ms), 1 Stop ; un pad frappé en `MPC` puis en
clavier donne 2 note on et 2 note off ; envoi contre cible 0,10 ms en
moyenne, 4,5 ms au pire. **Jamais ouvert dans une vraie fenêtre ni joué à
la main, jamais écouté dans `miss-tables`, pas réessayé avec la MK2 et la
DT2** : essai par l'utilisateur à faire.

**Critère de fin** : sans MK2 ni DT2, `play --sim --synth --bpm 160` et
l'app `miss-tables` ouverte : un pad tenu en `ARPG` arpège à 160 BPM dans
le synthé, sans note bloquée à l'arrêt ; PATTERN tenu + encodeur 2 change
les octaves ; les écrans de la fenêtre sont ceux de la MK2 au pixel ;
un effet calé de `miss-tables` (`GATE`) suit le tempo. Avec la MK2 et la
DT2 branchées, `play` se comporte comme avant la slice (tests verts,
essai rapide).

## Slice 33 : tracks 17 et 18, les deux parties de miss-tables (cadrée le 2026-12-25)

Exemple : `play --sim --synth`, l'app `miss-tables` ouverte avec deux
patchs. `SYN 1` : la track 17 est choisie, les pads jouent la basse de
la partie 1. `SYN 2` : la track 18, le lead de la partie 2. En `ASEQ`,
page `VOX`, `TRK` à 18 : la ligne reste sur la 17 et sa réponse sort de
la partie 2. SELECT + pad 13 revient à une track de la DT2.

Demandée le 2026-12-25 avec la seconde voix d'`ASEQ` (tranche 30.G) :
jouer les deux voix dans deux patchs de `miss-tables`. Les tracks 17 et
18, leurs boutons (`ALL` devient `SYN 1`, `AUTO_WRITE` devient `SYN 2`)
et le suivi automatique neutralisé sont **arbitrés depuis le
2026-12-23** dans `miss-tables/SPEC.md` (« Deux voies », « Gestes sur la
MK2 »). **Arbitré le 2026-12-25** : on les fait maintenant, avant la
30.G et après la slice 9 de `miss-tables`. Le reste est proposé.

**Ce qui manque aujourd'hui** (relevé du 2026-12-25) :

- **Un seul port de sortie.** `cmd_play` ouvre la DT2, ou le port
  `miss-tables` avec `--synth`, jamais les deux. Un message ne porte
  qu'un canal, pas de destination.
- **Une track = un canal**, de 1 à 16. La liste du menu TRACK et le
  dessin de l'écran de sélection s'arrêtent à 16.
- `ALL` et `AUTO_WRITE` sont lus par `hid_mk2.py`, sans rôle.
- La clock de la DT2 n'est pas relayée : sans `--synth`, les effets
  calés de `miss-tables` n'ont pas de tempo.

**Propositions** (1, 2, 5 et 6 confirmées par l'utilisateur le
2026-12-25 ; les autres à valider à l'essai) :

1. **Deux destinations.** Chaque message sortant dit où il va : DT2 ou
   synthé. Tracks 1 à 16 : DT2, canal = numéro de track, comme
   aujourd'hui. Tracks 17 et 18 : port `miss-tables`, sur les canaux
   `synth.channels` de la config (13 et 14 au départ, ceux des parties
   dans `miss-tables`).
2. **Trois lancements** :

   | Commande | Tracks 1 à 16 | Tracks 17 et 18 |
   |---|---|---|
   | `play` | DT2 | `miss-tables` si son port existe, sinon muettes |
   | `play --synth` | `miss-tables` (comme en slice 32) | `miss-tables` |
   | `play --dry-run` | rien | rien |

   Sans le port `miss-tables` (le Pi, ou l'app fermée), `play` démarre
   quand même : `SYN 1` et `SYN 2` restent éteints et sans effet, une
   ligne le dit au lancement.
3. **Clock relayée** : en `play`, les tops, Start et Stop de la DT2 sont
   recopiés vers le port `miss-tables`.
4. **Tout ce qui joue des notes vaut pour la 17 et la 18** : pads en
   clavier, `ARPG`, `ASEQ`, note repeat, pression. Le mode `MPC` (kit en
   tranches) n'a pas de sens sur le synthé : la track 17 ou 18 choisie,
   les pads restent en clavier.
5. **Encodeurs de pages** (CC de la DT2) : sans effet sur la 17 et la
   18, cases vides à l'écran, jusqu'au mode d'édition du synthé. Les
   encodeurs de `ARPG`, `ASEQ` et du clavier marchent.
6. **Couper une partie** : MUTE + `SYN 1` ou `SYN 2`. La coupure est
   tenue par `mr-brain` (les notes ne partent pas, celles qui sonnent
   sont relâchées) ; la LED du bouton est faible quand la partie est
   coupée, pleine quand sa track est choisie.
7. **Écrans** : la track s'écrit `S1` ou `S2` là où on lit `T13`. Deux
   couleurs de plus dans `track_colors`.
8. **Menu TRACK** : la liste va jusqu'à 18.
9. **Session** : la track 17 ou 18 choisie et les deux coupures se
   gardent comme le reste.
10. **Boucle de gestes** : un geste garde sa destination comme il garde
    son canal ; une boucle captée sur la 17 continue d'y jouer.
11. **Perform (SOLO)** et l'écran de sélection gardent 16 pads : la 17
    et la 18 n'y figurent pas.

**Découpage** :

| Tranche | Contenu | Ce qu'on peut vérifier à la fin |
|---|---|---|
| **33.A** | destination par message, deux ports, table de lancement, clock relayée, `synth.channels` | tests : une note de la track 18 sort sur le port du synthé, canal 14 ; `play` sans le port démarre |
| **33.B** | `SYN 1`, `SYN 2`, LED, MUTE + `SYN n`, écrans, menu TRACK, session, fenêtre `--sim` | les deux patchs joués aux pads, à l'`ARPG` et à l'`ASEQ` |

**Critère de fin** : `play --sim --synth`, deux patchs dans
`miss-tables` : `SYN 1` puis `SYN 2` jouent chacun leur patch ; un
arpège tenu sur la 17 continue quand on choisit la 18 puis une track de
la DT2 ; MUTE + `SYN 2` tait la partie 2 sans note bloquée. Avec la DT2
branchée et l'app fermée, `play` se comporte comme avant la slice.
Tourner un bouton de la DT2 ne fait pas quitter la 17.

**État de la 33.A (codée le 2026-12-25, v0.64.0, à essayer)** :
`midi_io.Router` trie les messages (canal du moteur = track - 1 ; 16 et
17 vont au port `miss-tables` sur `synth.channels`), `midi_io.relay`
recopie la clock de la DT2, `cmd_play` ouvre les deux ports. 429 tests
verts, ports réels jamais ouverts ensemble. Écarts et points posés sans
arbitrage :

- le nom du port reste `sim.synth_port` (bloc `sim` de la slice 32),
  seuls les canaux sont dans le nouveau bloc `synth` ;
- Continue est relayé comme Start et Stop ;
- la clock relayée passe par la boucle principale (1 ms de scrutation),
  pas par le callback MIDI : gigue à écouter sur les effets calés ;
- à la sortie de `play`, un Stop part au synthé pour relâcher ses notes.

**État de la 33.B (codée le 2026-12-25, v0.65.0, à essayer)** :
`SYN 1` et `SYN 2` (`engine.SYN_BUTTONS`), coupure par MUTE + `SYN n`
(`Engine._synth_mute`, filtre `_synth_gate` à la sortie de `handle` et de
`tick`), `config.track_label`, menu TRACK, session, étiquettes de la
fenêtre `--sim`. 439 tests verts, jamais essayée avec l'app. Écarts et
points posés sans arbitrage :

- choisir `SYN n` met les pads en clavier, et ils y restent au retour sur
  une track de la DT2 (PAD MODE rend le MPC) ;
- LED éteinte quand la partie n'est ni choisie ni coupée ;
- sans le port du synthé, le menu TRACK s'arrête à 16 et une session
  reprise sur la 17 ou la 18 revient à la track 1 ;
- DT2 en `OUTPUT CH` = AUTO CH : un bouton tourné sur la DT2 pendant que
  la 17 ou la 18 est choisie n'est pas appris (track de la DT2 inconnue) ;
- le journal de session note une note retenue par la coupure ;
- couleurs posées : 17 comme la basse (track 9), 18 comme Id3 (track 14) ;
- pas de touche de clavier pour `SYN 1` et `SYN 2` dans `--sim`, le clic
  seul.

**Hors périmètre** : `FREEZE` et « LIVE REC du Pi » (les tracks 17 et
18 ne s'enregistrent nulle part pour l'instant), mode d'édition (`EDIT`),
`LINK`, `STACK`, split, étiquettes des boutons, `miss-tables` sur le Pi.

## Idées consignées le 2026-12-26 : p-locks vers miss-tables, 8 pages et multiplicateur (six points arbitrés, à cadrer)

Deux demandes de l'utilisateur, notées telles quelles. Six points
sont arbitrés (ci-dessous) ; le reste de ce qui suit chaque demande est
une lecture à confirmer. Aucun numéro de slice n'est encore attribué.

**Arbitré le 2026-12-26** (réponses de l'utilisateur) :

- **Les pages et le multiplicateur valent pour la grille `STEP` et pour
  `ASEQ`.** Une page par défaut. Les pages suivantes servent à « intégrer
  des variations subtiles sur certaines pages (notamment la dernière
  mesure d'une phrase) ». Pour `ASEQ`, la ligne « plus de 16 pas » du
  hors-périmètre de `SEQUENCEUR.md` est donc levée.
- **Longueur et multiplicateur par track**, et non communs à toutes les
  grilles comme le proposait la slice 27.
- **Slices nouvelles** : la slice 27 n'est pas réécrite ; ses points
  « 1, 2 ou 4 mesures, en 1/16 » et « longueur commune » seront
  remplacés par le cadrage de ces slices.
- **Une page de variation est une copie retouchée** : ajouter une page
  recopie une page existante, qu'on modifie ensuite.
- **Les pages jouent à la suite, comme sur la DT2** (1, 2, ... n, puis
  retour à la 1). Pas de placement dans la phrase par le compteur.
- **Les boutons GROUP montrent la page** : 8 boutons A à H pour 8 pages.

**Idée 1 : « gérer des p-locks à la Elektron pour piloter miss-tables ».**

Exemple visé (lecture) : `SYN 1` choisi, grille de pas ouverte, pad du
pas 5 tenu, un encodeur de la page du synthé tourné : ce pas seul joue
avec la table d'onde déplacée, les autres gardent le réglage du patch.

- Le geste existe déjà sur le papier pour la DT2 : slice 27, « pad tenu
  + encodeur = valeur verrouillée sur ce pas », avec le retour à la
  valeur de la track au pas suivant. L'idée l'étend aux tracks 17 et 18.
- Ce qui manque pour le faire :
  - des pages d'encodeurs sur la 17 et la 18 : elles sont sans effet
    depuis la slice 33 (proposition 5), « jusqu'au mode d'édition du
    synthé », lui-même à cadrer (`miss-tables/SPEC.md`, phases à venir) ;
  - une commande MIDI des paramètres de `miss-tables` : la table des
    NRPN n'est pas écrite (`miss-tables/SPEC.md`, question 26) ;
  - la grille de pas elle-même (slice 27, non codée).
- Différence avec la DT2 : la DT2 peut graver les verrous (LIVE REC),
  `miss-tables` non ; les verrous vivraient dans `mr-brain` seul, d'où
  la question de leur sauvegarde (la slice 27 garde la grille en mémoire
  seulement).

**Idée 2 : « gérer 8 pages de 16 pas avec un multiplicateur de
time-resolution ».**

- 8 pages × 16 pas = 128 pas, la taille d'un pattern de la DT2. En
  1/16 : 128 / 16 = 8 mesures ; multiplicateur 1/2 : 16 mesures ;
  multiplicateur 2 : 4 mesures.
- Référence Elektron (SCALE de la DT2) : 1/8, 1/4, 1/2, 3/4, 1, 3/2, 2.
- Cela revient sur deux points de la slice 27 : la longueur arbitrée le
  2026-12-07 (« 1, 2 ou 4 mesures, en 1/16 ») et son hors-périmètre
  (« plus de 4 mesures, autre division que le 1/16 »), et sur le
  hors-périmètre d'`ASEQ` (« plus de 16 pas »).

**À trancher au cadrage** :

1. Copie retouchée : de quelle page part la copie (la 1, la
   précédente, celle qu'on choisit) ? Une retouche de la source après
   coup se reporte-t-elle sur ses copies (lecture retenue : non, comme
   sur la DT2) ?
2. Boutons GROUP : ils choisissent aujourd'hui la banque courante, leurs
   LED montrent le compteur de phrases ou la banque, et SHIFT + GROUP n
   recale le compteur. En `STEP` et en `ASEQ`, la page prend-elle leur
   place (banque et compteur accessibles hors de ces modes), ou par un
   bouton tenu ? LED : page affichée, page en lecture, pages existantes.
   GROUP sert-il aussi à créer une page et à fixer leur nombre ?
3. « Par track » en `ASEQ` : une séquence par track, ou pages et
   multiplicateur réglés pour chacune des deux voix ?
4. Rencontre avec les longueurs séparées d'`ASEQ` (`LEN` du rythme,
   `OLEN` de la mélodie) : les pages allongent-elles l'un, l'autre, ou
   les deux ?
5. Valeurs du multiplicateur : celles de la DT2, ou une liste réduite ?
6. La dernière mesure d'une phrase : avec des pages jouées à la suite,
   une variation en fin de phrase de 32 mesures demande 8 pages au
   multiplicateur 1/4 (8 pages x 4 mesures), ou une page de 16 pas
   rejouée et un autre moyen. À voir à l'usage.
7. Idée 1 : quels paramètres de `miss-tables` sont verrouillables, et
   par quel message (NRPN de la table à écrire, ou CC provisoires) ?
8. Idée 1 : les verrous valent-ils aussi pour les pas d'`ASEQ` joués sur
   la 17 et la 18, ou pour la grille `STEP` seule ?
9. Sauvegarde des grilles, des pages et de leurs verrous (par projet ?),
   puisque rien n'est gravé côté synthé.
10. Numéros et ordre des slices nouvelles, par rapport à la slice 27, au
    mode d'édition du synthé et à la table des NRPN.

## Slice 34 : la DT2 séquence miss-tables par ses tracks 13 et 14, zones du synthé aux boutons d'écran (cadrée le 2026-12-28, sept points arbitrés, propositions 1 à 12 à confirmer, 34.A à 34.C codées)

Exemple visé, sur le Mac : pattern B03 de la DT2, la track 13 est une
track MIDI sur le canal 13. Ses trigs jouent la partie 1 de
`miss-tables`, ses verrous de CC bougent les macros. On choisit la
track 13 sur la MK2 (SELECT + pad 13) : les 8 boutons d'écran
deviennent 8 zones du synthé, les 8 encodeurs règlent la page affichée,
les pads restent un clavier. La DT2 passe à B04 : `miss-tables` rappelle
l'état rangé pour B04.

Le pendant côté synthé est la slice 21 de `miss-tables`
(`miss-tables/ARBITRAGES.md`) : elle porte le contenu du lien (zones,
commandes, état par pattern). Cette slice porte les gestes de la MK2 et
le relais MIDI.

**Arbitré le 2026-12-28** (réponses de l'utilisateur) :

- **La DT2 séquence le synthé.** Ses tracks 13 et 14 sont, selon le
  pattern, soit des tracks MIDI qui pilotent `miss-tables` (canal 13 =
  partie 1, canal 14 = partie 2), soit de l'audio samplé. Cela renverse
  « la DT2 ne séquence pas le synthé » (arbitrage du 2026-12-23).
- **Les tracks 17 et 18 sont retirées** (slice 33) : `SYN 1`, `SYN 2`,
  `S1` / `S2` à l'écran et dans `TRK` de la page `VOX`, menu TRACK
  jusqu'à 18. Les boutons `ALL` et `AUTO WRITE` redeviennent libres.
- **`FREEZE` et le « LIVE REC du Pi » sont retirés** : le pattern de la
  DT2 garde les notes et les verrous.
- **Les Program Change vont jusqu'à `miss-tables`**, qui rappelle un
  état complet par pattern (patchs des deux parties, valeurs des macros,
  réglages du bus). **Remplacé le 2026-12-29** : `mr-brain` mémorise les
  patchs par pattern, le bus reste dans les patchs (slice 39).
- **Audio** : le synthé sort un mixage stéréo vers l'entrée de la DT2.
  L'idée « partie 1 à gauche, partie 2 à droite » est abandonnée.
- **Les divisions quittent les boutons d'écran** pour un réglage global,
  dans un menu minimal codé tout de suite (extrait de la slice 24).
- **`mr-brain` et `miss-tables` se connectent, ils ne fusionnent pas** :
  deux programmes, un lien local. Confirme l'arbitrage du 2026-12-24.

**Ce qui existe** (vérifié dans le code le 2026-12-28) :

- L'app n'ouvre qu'un port, son entrée virtuelle `miss-tables`
  (`app/SynthHost.cpp`). Elle ne lit pas la DT2.
- `mr-brain` lit déjà la DT2 et recopie vers ce port les tops et le
  transport (`midi_io.relay`, slice 33.A). Le relais des notes, des CC
  et des Program Change de la DT2 n'existe pas.
- Une track MIDI de la DT2 a 16 CC assignables (`VAL1` à `VAL8` en
  `[FLTR]`, `VAL9` à `VAL16` en `[AMP]`) et des accords de 4 notes
  (`digitakt/kb/fiches/5-midi/02-tracks-midi.md`).
- La fenêtre de l'app dessine déjà les deux écrans de la MK2 et les
  8 encodeurs, pilotés au clavier du Mac.

**Propositions, à confirmer** :

1. **Relais.** `mr-brain` recopie vers le port `miss-tables` ce que la
   DT2 émet sur les canaux 13 et 14 (notes, CC, pitch bend, pression) et
   ses Program Change, en plus de la clock. Rien d'autre ne passe. Sur
   le Pi 5, même relais.
2. **Jouer le synthé depuis la MK2.** Track 13 ou 14 choisie, les notes
   des pads, de `ARPG` et d'`ASEQ` partent vers la DT2 sur le canal de
   la track, comme pour les autres tracks : la DT2 les enregistre en
   LIVE REC. Le chemin jusqu'au synthé dépend de la sonde A.
3. **Track MIDI ou audio : déclaré dans le projet.** Le front matter
   `mrbrain:` de la doctrine dit, par banque, si les tracks 13 et 14
   sont au synthé. Sans déclaration : audio, rien ne change.
4. **Zones aux boutons d'écran**, dès que la track choisie est au
   synthé, sans mode `EDIT`. Huit zones, dans l'ordre du signal ; un
   appui répété passe à l'exemplaire ou à la page suivante (liste des
   zones : slice 21 de `miss-tables`, proposition 2).
5. **Encodeurs** : sur une track au synthé, les 8 encodeurs règlent les
   8 cases de la page affichée. Les pages de CC de la DT2 n'y ont pas
   cours. BROWSE ◀ ▶ change de page dans la zone.
6. **Pads** : ils restent un clavier pendant l'édition. Cela remplace
   « un pad = un module » (arbitrage du 2026-12-23).
7. **Écrans.** Première étape : la fenêtre du Mac sert d'écran, la MK2
   garde ses écrans de jeu et affiche le nom de la zone. Seconde
   étape : `miss-tables` rend ses écrans à `mr-brain`, qui les affiche
   (principe 1 de `miss-tables/SPEC.md`).
8. **Menu minimal des divisions.** SHIFT + appui sur l'encodeur maître
   ouvre le menu (geste de la slice 24), une seule rubrique `JEU`, trois
   entrées : division du repeat, de l'arpège, d'`ASEQ`. Valeurs écrites
   dans `state/settings.json`.
9. **Division sous NOTE REPEAT tenu.** Changer la division du repeat est
   un geste de jeu : NOTE REPEAT tenu, les boutons d'écran gardent les
   divisions, sur toutes les tracks. À confirmer, l'arbitrage dit
   « ailleurs ».
10. **Presets de l'arpège** : ils gardent leur division ; rappeler un
    preset la pose, le menu la montre.
11. **`play --synth` et `--random`** (slice 32) restent : sans DT2, les
    tracks 13 et 14 sortent sur le port du synthé. `--random` passe de
    `S1` / `S2` aux tracks 13 et 14.
12. **Grille de la DT2** : `Id2` et `Id3` occupent les tracks 13 et 14
    dans la doctrine. Leur sort dans les banques au synthé est à dire
    dans la doctrine du set, pas ici.

**Sondes à passer sur la DT2 avant de coder** :

- **A.** Une track MIDI renvoie-t-elle vers sa sortie USB les notes
  reçues sur son canal ? Si oui, le relais suffit. Si non, `mr-brain`
  envoie les notes aux deux ports, et il faut vérifier qu'elles ne
  sonnent pas deux fois en lecture du pattern.
- **B.** Le Program Change sort-il en USB, sur quel canal, et combien de
  tops avant la mesure (10 relevés en entrée le 2026-11-09) ?
- **C.** Un verrou de CC sur une track MIDI : la valeur de la track
  est-elle renvoyée au trig suivant sans verrou ?
- **D.** L'entrée externe passe-t-elle par le compresseur de la DT2
  (ducking par le kick) ? Sinon, un LFO du synthé calé sur la clock
  vers le niveau de la partie tient lieu de ducking à la noire.

**Sondes A, B et C passées le 2026-12-28** (« Constats track MIDI de
la DT2 », plus bas). Ce qu'elles changent :

- Proposition 1 : le relais suffit pour les notes et pour les CC
  assignés à un `VAL` de la track. Le Program Change arrive sur le
  canal 16, environ 11 tops avant le changement.
- Proposition 2 : les notes de la MK2 passent par la DT2 et reviennent
  en 1 ms. Le pitch bend, la pression et les CC non assignés ne
  reviennent pas : `mr-brain` les envoie lui-même au port du synthé, en
  plus de la DT2. Les notes, elles, ne partent que vers la DT2, sinon
  elles sonnent deux fois.
- Proposition 5 de la slice 21 de `miss-tables` : un CC envoyé à la DT2
  sur un `VAL` assigné déplace la valeur de base de la track. Les
  encodeurs de la MK2 peuvent donc régler les macros par la DT2, et le
  réglage reste dans le pattern.
- Sonde D : l'entrée externe peut passer par le compresseur de la DT2.
  Le ducking par le kick reste l'affaire de la DT2, rien à coder dans
  le synthé.

**Découpage proposé** :

| Tranche | Contenu | Dépend de |
|---|---|---|
| 34.A | relais des canaux 13 et 14 et des Program Change ; retrait des tracks 17 et 18 | sondes A et B |
| 34.B | menu minimal des divisions, boutons d'écran libérés | |
| 34.C | zones aux boutons d'écran, encodeurs vers la page affichée, fenêtre du Mac comme écran | 21.A de `miss-tables` |
| 34.D | écrans du synthé sur la MK2 (codée le 2026-12-28, v0.72.0) | 21.D de `miss-tables` |
| 34.E | choix du patch : BROWSE tenu + encodeur maître, flèches sous l'encodeur maître pour la famille (codée côté `mr-brain` le 2026-12-28, v0.74.0) | 21.E de `miss-tables` (v0.72.0) |

**34.E, choix du patch** (demandée et arbitrée le 2026-12-28, codée le
même jour côté `mr-brain`, v0.74.0, 505 tests verts, jamais essayée).
Exemple : calque du synthé allumé, BROWSE tenu, deux crans d'encodeur
maître : deux patchs plus loin dans la famille, chacun chargé au
passage ; flèche droite sous l'encodeur maître : famille suivante.

Arbitré par l'utilisateur le 2026-12-28 :

- **Geste** : BROWSE + encodeur maître, et les flèches sous l'encodeur
  maître.
- **Chargement à chaque cran**, pour entendre en parcourant.
- **Flèches par famille** (`acid`, `bass`, `exp`, `fx`, `keys`,
  `lead`, `pad`, `perc`).
- **Le dossier `essais` est exclu** de la liste.

Choix posés en codant, à confirmer :

- **Messages** : CC 105 (liste ouverte 127, fermée 0), CC 106 (patch,
  relatif, un pas par cran), CC 107 (famille, relatif), canal 16.
  Table dans `miss-tables/SPEC.md`, recopiée dans `remote.py`.
- **Les flèches n'agissent que BROWSE tenu** : une flèche touchée par
  mégarde ne change pas le son en jeu.
- **BROWSE hors du synthé** : sans effet, `BROWSE: no synth`.
- **La partie est redite à l'appui de BROWSE**, comme pour une zone.
- **BROWSE tenu sous SCENE tenu** compte pour un geste du calque.
- **Côté app** : 21.E de `miss-tables`, codée le 2026-12-28 (v0.72.0).
  L'ensemble n'a jamais été essayé.

**État de la 34.A** (codée le 2026-12-28 : relais en v0.69.0, retrait
des tracks 17 et 18 en v0.70.0, 476 tests verts, jamais essayée avec
la MK2). Choix posés en codant :

- **Retrait complet**, sans coexistence : `SYN 1`, `SYN 2`, coupure de
  partie, `S1` / `S2`. Une session gardée sur la track 17 ou 18 revient
  sur la track 1. `play --random` passe aux tracks 13 et 14.
- **Plus de règle propre au synthé sur les tracks 13 et 14** : PAD MODE
  y bascule encore vers le kit, les encodeurs y envoient les CC de la
  DT2. Les zones du synthé viendront avec la 34.C.

- **Le relais ne dépend pas du projet** : pas de déclaration par banque
  (proposition 3). Une track 13 ou 14 en audio n'émet rien sur son
  canal, il n'y a donc rien à filtrer.
- **Tout Program Change est relayé**, quel que soit son canal, tel
  quel. L'app n'en fait rien tant que la 21.C n'est pas codée.
- **Canaux** : ceux de `synth.channels` (13 et 14), qui servaient aux
  tracks 17 et 18. Les changer déplace aussi le relais.
- **Bend et pression en double** vers le synthé pour les tracks 13 et
  14, que la track soit MIDI ou audio : sans déclaration, `mr-brain` ne
  sait pas. Sur une track audio le synthé reçoit un bend sans note.
- **Les CC des encodeurs** ne sont pas doublés : un CC assigné à un
  `VAL` revient par la DT2, les autres n'ont pas de sens pour le synthé.
- Le relais passe par l'ordonnanceur, comme la clock : il sort au tour
  de boucle suivant.

**État de la 34.C** (codée le 2026-12-28, v0.71.0, 493 tests verts,
jamais essayée avec l'app ni la MK2 ; pendant : 21.A de `miss-tables`,
v0.69.0). Elle suit les propositions 3 à 7. Le détail des gestes est
dans `SPEC.md`, « Zones du synthé aux boutons d'écran ». Choix posés en
codant, à confirmer à l'essai :

- **Déclaration par banque, par track** (proposition 3) : clé `synth`
  de la fiche de banque, liste de tracks (`[13]`, `[13, 14]`), et non un
  oui / non pour les deux. Elle revient sur le choix de la 34.A (« pas
  de déclaration ») pour les zones seulement : le relais, lui, ne lit
  toujours pas le projet. La doctrine de `solaris` ne déclare rien :
  rien ne change tant qu'une banque n'y est pas déclarée.
- **`play --synth`** : les tracks 13 et 14 sont au synthé sans projet,
  pour essayer les zones sans DT2 ni doctrine.
- **Trois échelles pour un tour d'encodeur** (arbitré par
  l'utilisateur le 2026-12-28, en deux temps, avant tout essai ; le
  premier jet envoyait les pas bruts seuls).
  - Réglage continu : la course et l'accélération d'un CC de la DT2
    (`encoders.raw_per_step`, `encoders.accel`), toute la plage en
    127 × 15 = 1 905 unités brutes au geste lent (1,86 tour), en
    127 × 4 = 508 au geste rapide (0,50 tour). `Faders.span_steps`
    convertit en pas de l'app (1 024 pour la plage).
  - Réglage à choix : sans accélération, les unités brutes telles
    quelles, 1 024 / 64 = 16 crans par tour.
  - SHIFT tenu : réglage fin de l'app, unités brutes, sans
    accélération, sans retour de la valeur au relâché (le « réglage
    temporaire » de la slice 9 ne vaut que pour les CC de la DT2).
  `mr-brain` ne sait pas ce que règle la case affichée : sans SHIFT, il
  envoie chaque geste deux fois (CC 16 à 23 bruts, CC 24 à 31
  accélérés) et l'app garde l'un des deux selon la case. Le trafic des
  encodeurs double ; à surveiller à l'essai.
- **La partie visée est dite à l'app** quand la track au synthé change
  (SELECT, menu TRACK, banque reçue de la DT2) et redite à chaque bouton
  d'écran, au cas où l'app a été relancée.
- **Le menu perd ses boutons d'écran** sur une track au synthé : GAMME,
  TRACK, QUANT, PHRASE et DIV restent à l'appui sur l'encodeur maître.
- **PAD MODE n'est pas verrouillé** : il bascule encore vers le kit sur
  une track au synthé (proposition 6 dit « les pads restent un
  clavier » ; ici ils le restent si on ne touche pas PAD MODE).
- **`ASEQ`** : la page du synthé prend la place des pages de CC dans le
  tour de BROWSE, en un seul arrêt. Conséquence : en `ASEQ`, BROWSE ne
  change pas de page dans la zone ; seul l'appui répété d'un bouton
  d'écran y avance.
- **SOLO verrouillé garde les encodeurs** pour les tracks de ses pads ;
  les boutons d'écran y reviennent au menu.
- **Les CC d'une track au synthé venus de la DT2 sont ignorés** par la
  sélection et par les valeurs d'encodeur. Sans cela, chaque verrou de
  CC joué par la track MIDI 13 choisissait la track 13 sur la MK2.
  Contrepartie : la MK2 ne suit plus la DT2 quand on y passe sur une
  track au synthé.
- **Écran** : les 8 noms de zone à la place des faders, sans valeur ni
  nom de page (remplacé par les écrans de l'app depuis la 34.D, sauf
  repli). La zone
  affichée est la dernière demandée depuis la MK2 ; un changement fait
  au clavier du Mac ne s'y voit pas.
- **Pas de journal** : les commandes vers l'app ne sont pas notées dans
  le journal de session.
- **Les encodeurs ne règlent pas encore les macros par la DT2** (constat
  des sondes sur la proposition 5 de la slice 21) : cela attend la 21.B.

**État de la 34.B** (codée le 2026-12-28, v0.68.0, 495 tests verts,
jamais essayée sur la MK2). Demandée par l'utilisateur avant les
propositions 8 à 10, qu'elle ne suit pas à la lettre. Choix posés en
codant, à confirmer à l'essai :

- **Pas de menu neuf.** Le menu à l'encodeur maître existait (GAMME,
  TRACK, QUANT, PHRASE) : la division en devient la cinquième entrée,
  `DIV`, bouton d'écran 5. Ni SHIFT + appui sur l'encodeur maître, ni
  `state/settings.json` : la division était déjà gardée dans la session.
  Le menu de la slice 24 reste à faire.
- **Une seule division**, comme avant : le repeat, l'arpège et `ASEQ`
  partagent la même valeur dans le code. Pas trois entrées.
- **Raccourci de jeu** à la place de la proposition 9 : NOTE REPEAT ou
  PATTERN tenu, l'encodeur maître règle la division quel que soit le
  focus. Les boutons d'écran ne portent plus de division nulle part.
- **`DIV` est bornée** de 1/4 à 1/64, alors que les autres entrées du
  menu tournent en boucle : un saut de 1/64 à 1/4 en plein jeu
  s'entendrait.
- **Affichage** : la règle des 8 divisions en haut des écrans est
  gardée sous NOTE REPEAT et PATTERN tenus, la choisie inversée. Elle
  tombe encore sous les boutons d'écran, qui ne la règlent plus. Hors
  de ces deux gestes, la division ne se lit qu'au passage du message
  `DIV 1/16` ; les LED des boutons d'écran ne la montrent plus.
- **Presets** : inchangés, un preset rappelé pose sa division.
- Les boutons d'écran 6 à 8 sont libres ; REC tenu + boutons 1 à 4
  règle toujours la longueur de la boucle.

**État de la 34.D** (codée le 2026-12-28, v0.72.0, 496 tests verts,
jamais essayée avec l'app ni la MK2). Deux points arbitrés par
l'utilisateur le 2026-12-28 : le lien est du SysEx MIDI, et les écrans
de l'app prennent les deux écrans de la MK2 en entier. Choix posés en
codant, à confirmer à l'essai :

- **Quand** : tant que `Engine.synth_page` est vrai, soit une track au
  synthé choisie, hors sélection de projet, SOLO verrouillé, config de
  l'arpège et pages `SEQ`, `VOX`, `TIME` d'`ASEQ`.
- **Ce qui disparaît pendant ce temps** : le bandeau de contexte, les
  mutes, le mode, le message et l'alerte « no clock » de `mr-brain`.
- **Repli sur les 8 noms de zone** : port de sortie de l'app absent au
  lancement de `mr-brain` (il n'est pas cherché de nouveau ensuite), ou
  plus de 3 s sans tranche (l'app redit tout chaque seconde).
- **Même format que `mr-brain trackz`** : `synth_screens.py` reprend le
  décodage de `trackz.py`. Les tranches sont rangées dans une image de
  256 x 64 par écran, puis envoyées par le chemin ordinaire (une image
  qui n'a pas changé n'est pas renvoyée à la MK2).
- **Le nom du port** est `sim.synth_port`, le même pour l'entrée et la
  sortie de l'app.
- **La fenêtre de `play --sim`** montre les mêmes écrans.

**Ce que la slice défait** : le code de la 33.B (`SYN 1`, `SYN 2`,
coupure de partie, `S1` / `S2`) et la moitié du routeur de la 33.A
(canaux 16 et 17 vers `synth.channels`) ; la clock relayée reste. La
slice 33 n'a jamais été essayée avec l'app.

## Slice 35 : calque du synthé au bouton SCENE, transition miss-track sous SHIFT (cadrée le 2026-12-28, trois points arbitrés, propositions 1 à 16 à confirmer, 35.A à 35.D codées)

Exemple visé, calque : banque D, la track 3 est sélectionnée, les pads
jouent le kit. Un appui bref sur SCENE : sa LED s'allume, les boutons
d'écran deviennent les 8 zones de `miss-tables`, les encodeurs règlent
la page affichée, les écrans montrent ceux de l'app. Les pads jouent
toujours le kit, la track 3 reste sélectionnée. Un second appui bref :
tout revient. SCENE tenu, encodeur 2 tourné, SCENE relâché : une
retouche, et la MK2 est rendue aussitôt.

Exemple visé, transition : fin de la banque B. SHIFT tenu, bouton
d'écran 3 : la scène `RISER` de `miss-track` est posée, rien ne
s'entend. SHIFT toujours tenu, l'encodeur maître vers la droite : le
premier cran capture les dernières mesures, la boucle traitée prend la
place du direct. SHIFT relâché : le direct revient d'un coup. Avec un
appui sur l'encodeur maître avant de relâcher SHIFT, la transition
reste en place, les deux mains sont libres pour changer de pattern sur
la DT2 ; un SHIFT bref y met fin.

D'où ça vient : demande de l'utilisateur du 2026-12-28. Le synthé ne
s'atteint que par SELECT + pad 13 ou 14, sur une banque qui déclare
`synth`, et les pads partent avec les encodeurs. `miss-track` ne se
commande à la MK2 que `mr-brain play` arrêté.

**Arbitré le 2026-12-28** (réponses de l'utilisateur) :

- **SCENE ouvre un calque du synthé, verrouillé à l'appui bref,
  momentané tant que le bouton est tenu.** Le raccourci simple vers la
  track 13 est écarté.
- **La transition `miss-track` est un geste momentané sous SHIFT**
  (SHIFT + bouton d'écran, puis encodeur maître), **avec un verrou**
  pour libérer les mains.
- **Au relâché de SHIFT, le retour au direct est immédiat**, ni calé sur
  la barre de mesure, ni en rampe.

**Ce qui existe** (vérifié dans le code et les specs le 2026-12-28) :

- SCENE n'a aucun rôle (`SPEC.md`, « Affectation des contrôles »). Il
  était proposé pour ACID V (slice 23), sans confirmation.
- La partie visée par les boutons d'écran et les encodeurs vient de la
  track sélectionnée et de la clé `synth` de la banque
  (`engine.synth_part`, 34.C).
- SHIFT + bouton d'écran et SHIFT + encodeur maître tourné n'ont pas de
  rôle dans `play`. SHIFT + appui sur l'encodeur maître est promis au
  menu des réglages (slice 24, non codée).
- Dans `miss-track`, les 8 boutons d'écran posent un type de scène en B,
  l'encodeur maître est le fondu, quitter la butée A capture, le retour
  en butée A relâche la boucle (`miss-track/SPEC.md`, « Slice 13 »,
  « Capture et boucle »).
- L'app `miss-track` lit la MK2 en direct quand elle est libre, et
  n'écoute le port `mr-brain trackz` que sinon. Ce port n'est créé que
  par `mr-brain trackz`, qui n'émet pas les CC 56 à 63 des boutons
  d'écran (13.E de `miss-track`, à coder).
- Le fondu part en CC 24 relatif : `mr-brain` ne connaît pas sa
  position.

**Propositions, à confirmer.** Calque du synthé :

1. **Ce que le calque prend** : les 8 boutons d'écran (zones), les
   encodeurs 1 à 8 et SHIFT + encodeur (réglage fin), BROWSE (page de
   la zone), les deux écrans. Mêmes messages que la 34.C.
2. **Ce qu'il laisse** : les pads, la track sélectionnée, le mode, les
   mutes, l'encodeur maître, GROUP.
3. **Bref ou tenu** : relâché en moins de 300 ms sans autre geste, SCENE
   bascule le calque. Tenu avec un geste du calque (bouton d'écran,
   encodeur, BROWSE), le calque vaut le temps de l'appui, puis revient à
   son état d'avant l'appui : éteint s'il l'était, verrouillé sinon
   (précisé en codant la 35.A).
4. **Partie** : partie 1 au premier allumage, la dernière choisie
   ensuite. SHIFT + SCENE passe à l'autre partie, calque allumé.
5. **LED de SCENE** : pleine calque allumé, éteinte sinon. La partie se
   lit sur l'écran de l'app.
6. **Banque sans clé `synth`** : le calque s'ouvre quand même, pour
   préparer un son avant la banque suivante.
7. **Avec une track au synthé sélectionnée** (34.C) : rien ne change
   calque éteint. Calque allumé, c'est la partie du calque qui compte.
8. **Ce qui garde la main** : la sélection de projet, SOLO verrouillé,
   PATTERN tenu, REC + bouton d'écran, comme en 34.C. En `ASEQ`, le
   calque allumé prend les encodeurs aux pages `SEQ`, `VOX` et `TIME` ;
   l'éteindre les rend.
9. **ACID V** (slice 23) quitte SCENE. Bouton à choisir à son cadrage
   parmi ALL, AUTO WRITE et CONTROL.

Transition `miss-track` :

10. **Port** : `play` crée le port virtuel `mr-brain trackz`, même nom,
    même table, canal 1. L'app l'écoute puisque la MK2 est prise ;
    `mr-brain` se lance avant elle. Sur le Pi, le port n'a pas
    d'auditeur : le geste est sans effet.
11. **Armement** : SHIFT tenu + bouton d'écran n. Le bouton part tel
    quel (CC 56 à 63, 127 à l'appui, 0 au relâché) : l'app pose la
    scène du type n, et son reclic passe à la banque suivante. Un autre
    bouton d'écran, SHIFT toujours tenu, change de scène.
12. **Transition armée** : l'encodeur maître part en CC 24 (fondu), les
    encodeurs 1 à 8 en CC 16 à 23 (effets de la scène), les écrans
    montrent ceux de l'app. SHIFT lui-même (CC 26) n'est pas relayé.
    SHIFT + GROUP, SHIFT + PLAY et SHIFT + pad gardent leur rôle. Sans
    bouton d'écran appuyé, SHIFT garde tous ses rôles actuels.
13. **Retour** : SHIFT relâché, `mr-brain` envoie un message nouveau,
    « retour en A » (CC 31, proposé dans la table de
    `miss-track/SPEC.md`). L'app ramène le fondu en butée A d'un coup
    et relâche la boucle. Écrans et encodeurs reviennent à `mr-brain`.
14. **Verrou** : transition armée, un appui sur l'encodeur maître. SHIFT
    relâché ne sort plus ; l'encodeur maître reste le fondu, les
    encodeurs les effets, les boutons d'écran posent les scènes sans
    SHIFT. Un SHIFT bref envoie le retour en A et sort. Cet appui
    emprunte, dans ce seul contexte, le geste SHIFT + appui de
    l'encodeur maître de la slice 24.
15. **LED** : transition armée ou verrouillée, le bouton d'écran de la
    scène posée en plein, les 7 autres faibles.
16. **Boucle de gestes et calque** : les gestes de la transition ne
    s'enregistrent pas dans la boucle. SHIFT + bouton d'écran arme la
    transition même calque du synthé allumé ; le calque revient à la
    sortie.

**Découpage** :

| Sous-slice | Contenu | Préalable |
|---|---|---|
| 35.A | calque du synthé au bouton SCENE, bref et tenu, choix de la partie | |
| 35.B | port `mr-brain trackz` dans `play`, armement, fondu, effets, écrans de l'app, retour au relâché | message « retour en A » et réception des CC 56 à 63 par le port dans `miss-track` |
| 35.C | verrou à l'appui de l'encodeur maître, sortie au SHIFT bref | 35.B |
| 35.D | manuel : « Le synthé », « Façade de miss-track », « Aide-mémoire » | |

**État de la 35.A** (codée le 2026-12-28, v0.73.0, 502 tests verts,
jamais essayée avec l'app). Propositions 1 à 8 codées telles
qu'écrites, sauf la précision de la 3. Choix posés en codant, à
confirmer :

- **Le calque vaut dès l'appui de SCENE**, sans attendre 300 ms : un
  appui bref qui l'éteint le montre donc encore le temps de l'appui.
- **SCENE tenu plus de 300 ms sans geste** : rien ne change. Révisé le
  2026-12-28 (v0.77.2), après essai de l'utilisateur : il fallait
  plusieurs appuis pour ouvrir le calque. La limite de durée est
  retirée, SCENE relâché sans geste bascule toujours. Cause probable,
  non mesurée : le dessin des écrans de l'app à l'appui retarde la
  lecture du relâché.
- **SHIFT + SCENE, calque éteint** : sans effet.
- **Pad de pas tenu en `ASEQ`** : ses encodeurs règlent le pas, même
  calque allumé.
- **Un bouton d'écran sous le calque ne quitte pas les pages `SEQ`,
  `VOX`, `TIME`** : elles reviennent telles quelles calque éteint.
- **Menu** : calque allumé, les boutons d'écran ne posent plus le
  focus ; l'appui sur l'encodeur maître le fait encore.
- **Session** : le calque n'est pas gardé, éteint au lancement.
- **Dernier geste à l'écran** : `SYN1 LAYER`, `SYN2 LAYER`, `LAYER OFF`
  (visible quand l'app ne renvoie pas ses écrans).
- Code : `engine.overlay`, `overlay_part`, `overlay_on`,
  `_scene_pressed`, `_scene_released` ; `synth_part` et `synth_page`
  en tiennent compte, `render` et `main` les lisent sans changement de
  fond.

**Arbitré le 2026-12-28, après la 35.A** (demande de l'utilisateur) :
le mode synthé qui venait avec la sélection de la track 13 ou 14 (34.C)
est retiré (v0.77.0). Le calque de SCENE est le seul accès aux zones,
aux encodeurs vers l'app, à BROWSE et aux écrans du synthé. La
proposition 7 tombe. Choix posés en codant : `play --synth` suit la
même règle ; la clé `synth` des banques reste lue, pour ne pas
apprendre les CC des tracks MIDI.

**Vérifié dans le code de `miss-track` le 2026-12-28, avant la 35.B** :
l'app cherche le port `mr-brain trackz` à intervalles réguliers
(`AudioHost::timerCallback`), relaie au moteur les CC du canal 1 tant
qu'elle ne tient pas la MK2 en direct, et renvoie ses écrans au port
du même nom (`Mk2Display`), tout redit périodiquement. Le moteur lit
les CC 56 à 63. Jamais rejoué sur la machine.

**État des 35.B et 35.C** (codées le 2026-12-28, v0.75.0 et v0.76.0,
512 tests verts, jamais essayées avec l'app ; port virtuel créé et
envoi vérifiés sur le Mac sans MK2). Propositions 10 à 16 codées
telles qu'écrites. Côté app : `miss-track` v0.46.0 (CC 31). Choix
posés en codant, à confirmer :

- **Le retour en A part comme un bouton** : CC 31 à 127 puis à 0.
- **Un bouton de scène encore tenu à la sortie** est relâché pour
  l'app avant le retour en A.
- **SHIFT bref du verrou** : moins de 300 ms, et aucun autre geste
  entre l'appui et le relâché (un pad tenu qui presse l'annule).
- **Verrouillée, l'appui sur l'encodeur maître ne fait rien** ; le
  focus du menu attend la sortie.
- **Écrans de repli** : sans tranche de l'app depuis 3 s, les écrans
  de `mr-brain` restent, avec `TRKZ <type>` au dernier geste.
- **`--dry-run`** : pas de port. Sur le Pi le port est créé, sans
  auditeur.
- **La transition passe devant le calque du synthé** et le rend à la
  sortie.
- Code : `transit.py` (table, `Transit`), `engine.transit`,
  `_transit_scene`, `_transit_exit`, `Router` (port `trackz`),
  `main` (port virtuel, écrans).

Critère de fin : `play` lancé, app `miss-tables` ouverte, SCENE bref
ouvre le calque pendant que les pads jouent le kit, SCENE tenu +
encodeur règle puis rend la MK2. App `miss-track` ouverte après
`mr-brain`, SHIFT + bouton d'écran 3 puis encodeur maître : la boucle
s'entend avec la scène `RISER` ; SHIFT relâché, le direct revient sans
clic. Avec le verrou, SHIFT relâché ne change rien, SHIFT bref rend le
direct. Sans les deux apps, `play` fonctionne comme avant.

## Slice 36 : modes exclusifs, pads de la matrice en mode SCENE (cadrée le 2026-12-28, huit points arbitrés, 36.A à 36.C codées)

Exemple visé : au lancement, `MPC`. PATTERN : `ARPG`. SHIFT + PATTERN :
`ASEQ`. SCENE : le mode synthé, les écrans et les encodeurs sont à
`miss-tables`, les pads jouent le synthé ; SHIFT + pad 7 : la cellule 7
de la matrice, à régler.
PAD MODE : retour au kit. SOLO tenu + pads 1 et 3, un encodeur tourné :
les deux tracks bougent ensemble ; SOLO relâché, tout est rendu.

D'où ça vient : demande de l'utilisateur du 2026-12-28, après essai du
calque SCENE et des modes empilés (`ARPG` sous `ASEQ`, calque par-dessus
un mode, SOLO verrouillé).

**Arbitré le 2026-12-28** (réponses de l'utilisateur) :

- **Un seul mode à la fois**, on en sort en entrant dans un autre :

  | Mode | Entrée |
  |---|---|
  | `MPC`, par défaut | PAD MODE |
  | `KEYS` | SHIFT + PAD MODE |
  | `ARPG` | PATTERN |
  | `ASEQ` | SHIFT + PATTERN |
  | synthé | SCENE |

- **SELECT, SOLO et MUTE sont temporaires** : ils ne valent que tenus.
- **SOLO temporaire** : SOLO tenu + pads forme le groupe, les encodeurs
  le règlent tant que SOLO est tenu, tout est rendu au relâché. Le
  perform verrouillé disparaît.
- **NAVIGATE n'est plus un bouton de mode.** Il garde « tenu + pads =
  changer les notes » en `ASEQ`.
- **Échange des deux voix** : SHIFT + flèche sous BROWSE, en `ASEQ`
  seulement. Hors `ASEQ`, SHIFT + flèche garde la sélection de projet
  (transport arrêté) : depuis `ASEQ`, repasser d'abord par un autre
  mode.
- **PATTERN tenu** garde la config de l'arpège et les presets (PATTERN
  tenu + encodeur, + pad ; PATTERN tenu puis SHIFT + pad = sauver).
  SHIFT enfoncé le premier, puis PATTERN : `ASEQ`.
- **Pads en mode SCENE** : ils jouent le synthé, clavier de la partie
  visée, dans toutes les zones. **L'édition de la matrice passe par
  SHIFT + pad** : une cellule de la matrice 4 x 4 par pad (ligne =
  opérateur source, colonne = cible). Révisé par l'utilisateur le
  2026-12-28 : la première version (pads = cellules dans la zone
  `MATRIX`, clavier ailleurs) est abandonnée.

**Propositions, à confirmer** :

1. **SHIFT + pad, cellule de la matrice** : SHIFT tenu, pad n tenu +
   encodeur 1 = profondeur de la cellule (0 à 127), encodeur 2 = type
   (`PHASE`, `SYNC`, `RING`) ; SHIFT + pad bref = cellule coupée ou
   rendue, profondeur gardée. Valable dans toutes les zones du mode
   SCENE ; l'écran passe sur la matrice le temps du geste. SHIFT tenu,
   les LED des pads montrent la matrice (intensité selon la profondeur,
   couleur selon le type) ; SHIFT relâché, celles du clavier.
   En mode SCENE, SHIFT + pad 1 / pad 2 (annuler / rétablir de la
   boucle de gestes) cède la place ; SHIFT + bouton d'écran reste la
   transition `miss-track`.
2. **Côté app** : messages nouveaux vers `miss-tables` (cellule,
   profondeur, type) et retour de l'état de la matrice pour les LED ;
   sous-slice de `miss-tables` à cadrer. L'emplacement réglé reste le
   plus proche de `POS`, comme les pages `MATRIXA` et `MATRIXB`.
3. **Gardés sans changement** : SCENE tenu en momentané (le mode
   d'avant revient au relâché), SHIFT + SCENE pour l'autre partie,
   BROWSE tenu pour le patch, la transition `miss-track` sous SHIFT +
   bouton d'écran.
4. **Notes tenues** : arbitré le 2026-12-28, **laissé en fond**.
   L'arpège maintenu ou la séquence d'`ASEQ` continue de jouer quand on
   entre en `MPC`, en `KEYS` ou au synthé ; on y revient par PATTERN ou
   SHIFT + PATTERN. Un seul joueur de fond : d'`ASEQ` à `ARPG`,
   l'arpège reprend les notes de la séquence, comme avant.
5. **Découpage**, fait à l'ouverture de la slice le 2026-12-28 :

   | Tranche | Contenu | Statut |
   |---|---|---|
   | 36.A | modes exclusifs et boutons d'entrée, fond, NAVIGATE sorti des modes, échange des voix | codée, v0.78.0, à essayer |
   | 36.B | SOLO temporaire, perform verrouillé retiré | codée, v0.79.0, à essayer |
   | 36.C | pads au clavier de la partie visée en mode synthé | codée, v0.80.0, à essayer |
   | 36.D | SHIFT + pad = cellule de la matrice, avec la sous-slice de `miss-tables` | à cadrer côté app, à coder |
   | 36.E | manuel (`manual/`, notes 11, 15, 18, 19, 21, 40) | à faire |

**État des 36.A, 36.B et 36.C** (codées le 2026-12-28, v0.78.0 à
v0.80.0, 513 tests verts, non commitées, jamais essayées sur la MK2).
Choix posés en codant, à confirmer à l'essai :

1. **PATTERN en `ASEQ`** : la table d'entrée dit PATTERN = `ARPG`, et
   PATTERN tenu garde la config. Les deux sont tenus par la durée :
   tenu ou suivi d'un réglage, la config d'`ASEQ` (`KEY`, `SCAL`,
   banque de séquences, `RAND`) et le mode reste ; bref (moins de
   300 ms, sans réglage), passage en `ARPG` au relâché. Depuis les
   autres modes, PATTERN entre en `ARPG` dès l'appui.
2. **Un appui bref sur PATTERN ne sort plus d'`ARPG`** (la bascule
   `ARPG` ↔ clavier est défaite) ; PAD MODE ne bascule plus, il entre
   en `MPC`.
3. **Fond** : seul un arpège *maintenu* reste en fond ; sans maintien,
   il s'arrête à la sortie d'`ARPG`, pads tenus compris. Les pads du
   nouveau mode n'entrent pas dans l'arpège de fond et ne s'allument
   pas pour lui. Le note repeat redevient disponible hors d'`ARPG` et
   d'`ASEQ`, même avec un fond.
4. **Arrêter le fond** : pas de geste nouveau. Revenir en `ARPG`
   (PATTERN), puis NOTE REPEAT coupe le maintien ; depuis `ASEQ` en
   fond, cela fait deux appuis. Un geste direct reste à décider si
   l'essai le demande.
5. **LED** : le bouton d'entrée du mode en cours est plein (PAD MODE
   pour `MPC` et `KEYS`, sans distinction) ; PATTERN clignote au temps
   tant qu'un fond joue ; SCENE faible hors du mode synthé (éteinte
   avant) ; NAVIGATE faible en `ASEQ`, pleine tenu, éteinte ailleurs.
6. **SCENE** : l'appui vaut dès l'enfoncement. Relâché sans geste : le
   mode synthé reste (il n'y a plus de second appui pour l'éteindre).
   Relâché après un geste (bouton d'écran, encodeur, BROWSE, pad
   frappé) : le mode d'avant revient. Rien n'est quitté tant que SCENE
   est tenu : un arpège sans maintien n'est coupé qu'au relâché sans
   geste. Un autre bouton de mode appuyé SCENE tenu l'emporte.
7. **SHIFT + SCENE hors du mode synthé** : sans effet, comme avant.
8. **Étiquette du mode au synthé** : `SYN1` ou `SYN2` ; les messages
   `SYN1 LAYER` et `LAYER OFF` disparaissent.
9. **Échange des voix** : SHIFT + l'une ou l'autre flèche sous BROWSE,
   en `ASEQ`. Sans voix B : message `SWAP: no voice B`, la sélection de
   projet ne s'ouvre pas.
10. **SOLO tenu** : rejoint MUTE et SELECT (même anti-rebond, même
    étiquette à l'écran). MUTE ou SELECT tenu en même temps l'emporte
    sur SOLO. Les valeurs rendues au relâché le sont par track et par
    paramètre, même pour une track retirée du groupe entre-temps ; le
    pitch bend revient par SHIFT, comme ailleurs. SOLO tenu avec un
    groupe passe devant les pages d'`ASEQ` et du synthé : les encodeurs
    règlent les pages de la track.
11. **Clavier du synthé** : gamme et octave du clavier de `KEYS`
    (celles de la banque) ; canal de la partie visée, que la banque
    déclare `synth` ou non. Les notes prennent le chemin des autres
    (DT2, puis relais 34.A). SHIFT + pad 1 / pad 2 garde pour l'instant
    annuler / rétablir de la boucle de gestes ; la 36.D le reprendra.
12. **Session** : le mode n'y est pas gardé, `MPC` au lancement ;
    `play --random` entre en `ASEQ`.
13. **PAD MODE et SHIFT + PAD MODE inversés** le 2026-12-28, après
    essai, à la demande de l'utilisateur : PAD MODE = `KEYS`,
    SHIFT + PAD MODE = `MPC` (v0.84.0). La table d'entrée plus haut
    garde le cadrage d'origine. Mode du lancement : `KEYS`, demandé
    par l'utilisateur le 2026-12-28 (v0.85.0, `play.mode` de la config).

Ce que la slice défait : le calque posé par-dessus un mode (35.A), le
perform verrouillé (slice 9), l'entrée en `ASEQ` par NAVIGATE (30.A),
la bascule `MPC` ↔ `KEYS` et `ARPG` ↔ clavier par appuis répétés.

## Slice 37 : page des macros à l'entrée du mode SCENE (cadrée et arbitrée le 2026-12-28 : propositions 1 à 6 confirmées ; codée, v0.86.0, 518 tests verts, jamais essayée)

Exemple visé : SCENE pressé, les écrans de la MK2 montrent la page
`PERF` de miss-tables. Les encodeurs 1 à 4 tournent les macros 1 à 4 de
la partie 1, les encodeurs 5 à 8 celles de la partie 2. Le bouton
d'écran 4 passe aux filtres ; SCENE pressé de nouveau revient aux
macros.

Demande de l'utilisateur du 2026-12-28. Ce que l'app affiche et reçoit
est dans `miss-tables/ARBITRAGES.md`, « Slice 23 » ; arbitré le même
jour : 4 + 4, et page d'arrivée du mode SCENE sans prendre de bouton
d'écran.

**Propositions, confirmées le 2026-12-28** :

1. **Entrer en mode SCENE envoie le CC 108** (valeur 127, canal 16) :
   l'app affiche `PERF`. Aucun bouton d'écran n'est allumé plein tant
   que `PERF` est affichée.
2. **SCENE pressé seul, déjà en mode SCENE** : retour à `PERF`. SCENE
   ne quitte donc pas le mode ; on en sort par les boutons des autres
   modes, comme aujourd'hui.
3. **SCENE tenu + geste** (momentané) : inchangé, le mode d'avant
   revient au relâché ; `PERF` est affichée pendant la tenue.
4. **Encodeurs sur `PERF`** : mêmes CC qu'ailleurs (24 à 31 accéléré,
   32 à 39 sous SHIFT), l'app sait que la page est `PERF`. Aucun CC de
   partie n'est envoyé : la page porte les deux.
5. **SHIFT + SCENE** (autre partie) : sans effet sur `PERF` ; la partie
   choisie vaut pour la zone ouverte ensuite et pour le clavier.
6. **Pads** : inchangés, le clavier joue la partie visée (36.C).

**État** (codée le 2026-12-28). Deux écarts aux propositions, à
confirmer à l'essai : le CC 108 part à l'appui de SCENE, pas au
relâché, donc `PERF` s'affiche aussi pendant un appui tenu ; le CC de
partie (102) part toujours quand la partie visée change, `PERF`
affichée ou non (l'app l'ignore pour cette page). Le manuel (notes sur
le mode SCENE) n'est pas repris : il attend la 36.E.

## Slice 38 : CONTROL tenu + encodeur, poser un effet depuis la MK2 (bouton arbitré le 2026-12-28 ; codée, v0.87.0, jamais essayée)

Exemple visé : mode SCENE, bouton d'écran 8, la page `FX`. CONTROL
tenu, encodeur 3 tourné d'un cran : la case 3 de l'app passe de `OFF`
à `FILT`. CONTROL relâché, l'encodeur 3 dose l'effet.

Demande de l'utilisateur du 2026-12-28. Ce que l'app fait du geste est
dans `miss-tables/ARBITRAGES.md`, « Slice 25 ».

**Arbitré par l'utilisateur le 2026-12-28** : le bouton est CONTROL,
parmi les boutons sans rôle, pour sa place (à gauche des écrans,
au-dessus de BROWSE : main gauche tenue, main droite sur l'encodeur).

**Codé, sans proposition à part** (à confirmer à l'essai) :

1. **CONTROL tenu + encodeur 1 à 8, en mode synthé** : le tour part sur
   les CC 40 à 47 du canal 16, en pas bruts, sans accélération, et sur
   cette plage seulement. L'app le prend pour son `Ctrl` + encodeur.
2. **CONTROL passe devant SHIFT** : les deux tenus, c'est le geste de
   CONTROL.
3. **LED de CONTROL** : faible en mode synthé, pleine tant qu'il est
   tenu, éteinte hors du mode (bouton sans rôle).
4. **SCENE tenu + CONTROL + encodeur** : le tour vaut geste du synthé,
   le mode d'avant revient au relâché de SCENE, comme pour tout
   encodeur.
5. **Hors du mode synthé** : CONTROL reste sans effet.
6. **Hors périmètre** : sauver le patch depuis la MK2. L'effet posé
   n'est gardé que par `Cmd` + `S` au Mac.

## Slice 39 : patchs du synthé par pattern de la DT2 (cadrée et arbitrée le 2026-12-29 : propositions 1 à 12 confirmées, questions 1 à 4 tranchées ; rien de codé)

Exemple visé : la DT2 joue A11, la partie 1 de `miss-tables` sonne avec
`bass/sub`. Elle passe à A12 : à la barre du changement, `mr-brain`
fait charger `pad/brume` dans la partie 1 (track 13) et `lead/corne`
dans la partie 2 (track 14). Elle passe à A13, qui n'a pas d'entrée :
`pad/brume` et `lead/corne` restent.

Le pendant côté synthé est la slice 28 de `miss-tables`
(`miss-tables/ARBITRAGES.md`) : règle du bus entre les deux parties,
chargement d'un patch par son nom, retour du nom du patch en place.

**Arbitré par l'utilisateur le 2026-12-29** :

- **`mr-brain` mémorise les patterns** : « mr-brain est vraiment la
  zone où je programme et exécute le live, il a déjà les infos du maître
  DT2 et il connaît les banks et patterns ». Le fichier de patterns côté
  `miss-tables` est écarté. Cela remplace « les Program Change vont
  jusqu'à `miss-tables`, qui rappelle un état complet par pattern »
  (slice 34, arbitrage du 2026-12-28).
- **Le bus n'est pas un objet de pattern** : il reste dans les patchs
  (règle de choix entre les deux parties : slice 28 de `miss-tables`).
- **Pattern sans entrée dans la table** : les patchs en place sont
  gardés.
- **Instant du changement** : « comme la DT2 ».

**Ce qui existe** (vérifié dans le code le 2026-12-29) :

- `Engine.on_program_change` reçoit le Program Change (canal 16, numéro
  = banque x 16 + pattern - 1), environ 11 tops avant la barre (sonde B
  du 2026-12-28), et cale déjà la remise du compteur de phrases sur la
  barre suivante (`phrase.reset_next_bar`). Transport arrêté : tout de
  suite.
- Le Program Change est relayé tel quel à l'app, qui n'en fait rien.
- Le choix du patch depuis la MK2 est relatif (BROWSE tenu + encodeur
  maître, CC 105 à 107, slice 34.E) : `mr-brain` ne sait pas quel patch
  est chargé, et aucun message ne demande un patch par son nom.
- L'app charge un patch sur son fil d'interface (lecture du JSON, puis
  échange sous verrou, `SynthHost::loadPatch`). Changer le patch d'une
  partie coupe ses notes et elles seules.
- `projects/<set>.yaml` est généré par `convert`, jamais édité à la
  main ; la session (`state/session-<set>.json`) porte des réglages
  appris, pas un programme de set.

**Propositions, confirmées par l'utilisateur le 2026-12-29** (« geste
explicite pour la table, le reste comme proposé ») :

1. **Table** : une entrée par pattern, nommée comme à l'écran (`A12`),
   qui donne un patch par track : `A12: {13: pad/brume, 14: lead/corne}`.
   Le nom est le chemin sous `miss-tables/patches/`, sans `.json`.
2. **Entrée partielle** : une entrée peut ne nommer qu'une track ;
   l'autre partie garde son patch (prolonge « pattern sans entrée : on
   garde »).
3. **Hub** : un fichier par set, `mr-brain/projects/<set>.patterns.yaml`,
   versionné, écrit par le geste de la MK2 et lisible à la main. Ni le
   `projects/<set>.yaml` généré, ni la session. Question 1.
4. **Envoi** : un message par partie, qui nomme le patch (SysEx du port
   du synthé, format dans la slice 28 de `miss-tables`). Pas un numéro :
   la liste des patchs est alphabétique, un patch ajouté décalerait les
   suivants.
5. **Instant, ma lecture de « comme la DT2 »** : au Program Change reçu,
   `mr-brain` lit l'entrée et envoie « prépare » (l'app lit le fichier
   hors du son) ; à la barre où la DT2 change, celle où le compteur de
   phrases repart, il envoie « applique ». Avance disponible : 11 tops,
   soit 11 / 48 = 0,23 s à 120 BPM et 11 / 68 = 0,16 s à 170 BPM
   (170 x 24 / 60 = 68 tops par seconde). Transport arrêté : les deux
   messages à la suite. Question 2.
6. **Patch déjà en place** : rien n'est envoyé, les notes ne sont pas
   coupées. `mr-brain` le sait par le retour de l'app (proposition 8).
7. **Second Program Change avant la barre** : le dernier l'emporte, le
   patch préparé pour le premier est abandonné.
8. **Retour de l'app** : elle dit à `mr-brain` le nom du patch de chaque
   partie (slice 28). Sans ce retour, le geste de rangement ne peut pas
   savoir ce qui sonne.
9. **Ranger** : en mode synthé, BROWSE tenu + appui sur l'encodeur
   maître range les patchs des deux parties pour le pattern en cours,
   message `A12 SAVED`. Rien n'est écrit sans ce geste : parcourir les
   patchs en jeu ne touche pas la table. Question 1.
10. **Effacer** : BROWSE tenu + ERASE retire l'entrée du pattern en
    cours.
11. **Patch retouché non sauvé, ou hors de `patches/`** : la table ne
    garde qu'un nom de fichier. Retouché : le nom est rangé, message
    `PATCH NOT SAVED`. Hors de `patches/` : refus, la table n'est pas
    écrite.
12. **Sans DT2** (`play --synth` seul) : pas de Program Change, donc pas
    de rappel. La table n'est lue qu'avec une DT2.

**Ce qui ne change pas** : le relais (34.A), Program Change compris ;
la déclaration `synth` par banque (34.C), qui dit toujours quelles
tracks ouvrent les zones ; une entrée pour une track non déclarée est
envoyée quand même. Les valeurs des macros restent dans le pattern de
la DT2 (verrous et valeurs de `VAL1` à `VAL8`, réémises au premier trig
après un changement de pattern, sonde C).

**Hors périmètre** : bus par pattern ; niveau et panoramique des parties
par pattern ; volume des entrées L/R de la DT2, posé par pattern dans la
DT2 (cause établie de la perte du son du synthé au changement de
pattern, 2026-12-28) ; éteindre la partie 2 depuis une entrée.

**Questions, tranchées le 2026-12-29** : 1, le geste explicite, rien
d'écrit sans lui ; 2, la barre du changement relevée par `mr-brain` ;
3, on laisse faire, à réentendre à l'essai ; 4, l'appui sur l'encodeur
maître sous BROWSE tenu.

1. **Qui écrit la table ?** Proposé : le geste explicite de la
   proposition 9, dans un fichier lisible à la main. Autres voies :
   mémoire automatique à chaque patch choisi à BROWSE (plus court, mais
   parcourir en jeu réécrit le set) ; saisie dans le front matter
   `mrbrain:` de la doctrine, sans geste (un seul hub avec les fiches
   de banque, mais rien ne se programme depuis la MK2).
2. **Instant** : la barre du changement, relevée par `mr-brain`
   (proposition 5), est-elle bien « comme la DT2 » ? Le réglage de
   changement de pattern de la DT2 n'a pas été relu sur la machine ;
   les quatre relevés de la sonde B donnent tous 11 tops d'avance.
3. **Queues** : les notes de la partie sont coupées à la barre, les
   échos et la réverbe du bus continuent. Si les réglages du bus
   changent au même instant (slice 28), la queue en cours change de
   couleur. Laisser faire, ou à entendre avant de trancher ?
4. **Bouton du geste** : l'appui sur l'encodeur maître sous BROWSE tenu
   est-il le bon, ou un bouton mieux placé (autocollants) ?

**Découpage proposé** :

| Tranche | Contenu | Dépend de |
|---|---|---|
| 39.A | table (modèle Pydantic, lecture, écriture rejouable), rappel au Program Change calé sur la barre, « prépare » puis « applique » | 28.B de `miss-tables` |
| 39.B | retour du nom des patchs, rien d'envoyé si le patch est en place, gestes ranger et effacer | 28.C de `miss-tables` |
| 39.C | manuel et `SPEC.md` | essai sur la DT2 |

**État de la 39.A** (codée le 2026-12-29, v0.88.0, 535 tests verts,
jamais essayée avec l'app ni la DT2). Propositions 1 à 5, 7 et 12
codées. Le détail est dans `SPEC.md`, « Patchs du synthé par pattern ».
Choix posés en codant, à confirmer à l'essai :

- **Tous les patchs de la table sont préparés au chargement du
  projet**, sur la partie 1, sans « applique ». Mesuré dans
  `miss-tables` (28.B) : la première lecture d'un patch à table de
  fichier prend jusqu'à 255 ms, plus que l'avance de 11 tops
  (11 / 68 = 0,16 s à 170 BPM). L'app doit tourner à ce moment-là ;
  sinon la première demande d'un tel patch arrive en retard.
- **Proposition 6 par le souvenir de `mr-brain`**, en attendant le
  retour de l'app (39.B) : un patch déjà demandé par la table pour une
  partie n'est pas redemandé. Un patch choisi à BROWSE efface ce
  souvenir pour la partie visée. Un patch chargé au clavier du Mac
  n'est pas vu : repasser sur le pattern ne le remplace pas.
- **Stop avant la barre** : « applique » part tout de suite.
- **Track hors de `synth.channels`** dans une entrée : ignorée.
- **Fichier invalide** : refusé en entier, table vide, motif au journal
  de l'écran (`patterns: invalid file`) ou à la console au lancement.
- **Le fichier de table n'est pas un projet** : la sélection de projet
  saute `*.patterns.yaml`.
- **« Applique » daté par l'ordonnanceur** à l'instant prévu de la
  barre, confié 20 ms avant (`play.horizon_ms`), comme une note.
- **Écriture** (`save_patterns`) codée et testée, patterns et tracks
  triés, atomique ; aucun geste ne l'appelle avant la 39.B.

**État de la 39.B** (codée le 2026-12-29, v0.89.0, 540 tests verts,
jamais essayée avec l'app ni la MK2). Propositions 6 et 8 à 11 codées.
Détail dans `SPEC.md`, « Ranger depuis la MK2 ». Choix posés en codant,
à confirmer à l'essai :

- **L'entrée est remplacée en entier** : ranger avec la partie 2
  éteinte retire la track 14 d'une entrée qui la citait.
- **Partie éteinte** : sa track n'entre pas dans l'entrée (état 0 du
  message de l'app, écart à la proposition 7 de la slice 28).
- **Pattern en cours** = le dernier Program Change reçu. Sans aucun
  depuis le lancement : `NO PATTERN`, même si la DT2 joue.
- **App muette depuis plus de 3 s** : `NO SYNTH`, rien d'écrit (l'app
  redit ses patchs chaque seconde).
- **Le patch dit par l'app remplace le souvenir de la 39.A** : un patch
  changé au clavier du Mac est vu. Le souvenir sert encore pendant les
  33 ms où l'app n'a pas redit son patch.
- **ERASE sous BROWSE tenu** ne vide pas la boucle de gestes au
  relâché. SHIFT + ERASE (extinction) passe devant.
- **Le fichier n'est pas commité** par `mr-brain` : `git` à la main.
- **Messages en anglais**, comme les autres messages de l'écran.

**39.C** (faite le 2026-12-29) : `manual/21-synthe.md`, « Un patch par
pattern » ; aide-mémoire, état, hub des projets ; `SPEC.md`. Écrit
sans essai sur la DT2 : à relire après le premier essai.

## Slice 40 : mode `MPC` retiré, mode `SEQ`, façade du séquenceur de miss-tables (cadrée le 2026-12-30 ; 40.A et 40.B arbitrées et codées le 2026-12-30, v0.91.0 ; 40.C codée le 2026-12-30, v0.92.0 ; 40.D codée le 2026-12-30, v0.94.0 ; jamais essayées ; proposition 11 à confirmer)

Le séquenceur lui-même est cadré dans `miss-tables/ARBITRAGES.md`
(« Notes du 2026-12-30 », slice 33), qui fait foi pour ce que porte un
pas, les verrous, la sauvegarde. Ici : les modes et les gestes de la
MK2.

**Arbitré le 2026-12-30** (réponses de l'utilisateur) :

- **Le mode `MPC` est retiré.**
- **Un mode `SEQ` le remplace dans la paire de PAD MODE** : les pads
  sont les 16 pas d'une page de la séquence de la track sélectionnée.
- **Le moteur du séquenceur est dans `miss-tables`** ; `mr-brain` relaie
  les pads et affiche.
- **`SEQ` vaut pour toute track sélectionnée** (16 tracks de la DT2,
  2 parties). La slice 27 (grille `STEP`), jamais codée, est remplacée ;
  les idées du 2026-12-26 (8 pages, GROUP = page) y sont reprises.

**Propositions, à confirmer** :

1. **Boutons** : PAD MODE entre en `SEQ` ; SHIFT + PAD MODE entre en
   `KEYS` (le clavier d'aujourd'hui, à la place de `MPC`). Lecture de
   « il prend le comportement du mode KEYS actuel » ; l'inverse est
   possible (question 1).
2. **Mode du lancement** : `KEYS`. `play.mode` n'accepte plus `MPC`.
3. **Ce qui part avec `MPC`** : la table `mpc` de
   `config/default.yaml`, le kit en tranches, la hauteur par tranche de
   la page `STP` de la slice 27. Une track à machine SLICE se joue au
   clavier `KEYS` comme les autres.
4. **Pads = pas**, pas 1 en haut à gauche, une rangée par temps
   (disposition de la slice 27).
5. **Pages** : boutons GROUP A à H. LED pleine = page affichée,
   clignotante = page en lecture, faible = page existante, éteinte =
   au-delà de la longueur. SHIFT + GROUP n : la longueur s'arrête à la
   page n ; une page nouvelle est la copie de la précédente.
6. **Banque et compteur de phrases**, que GROUP porte hors de `SEQ` :
   inaccessibles tant qu'on est en `SEQ`.
7. **Clavier dans `SEQ`** : NAVIGATE tenu, comme en `ASEQ` (30.C).
8. **Copier** : DUPLICATE tenu + pad source puis pads cibles (un pas) ;
   DUPLICATE tenu + GROUP source puis GROUP cible (une page) ;
   DUPLICATE + SELECT + pad de track (la séquence entière vers une
   autre track). Coller d'un pattern à l'autre : la source est gardée
   tant que DUPLICATE est tenu, le pattern changé sur la DT2.
9. **Vider** : ERASE tenu + pad (verrous du pas), ERASE tenu + GROUP
   (la page), ERASE en deux temps (la séquence), comme depuis la
   v0.89.1.
10. **Copier un `ARPG` ou une `ASEQ` vers `SEQ`** : depuis `ARPG` ou
    `ASEQ`, DUPLICATE + PAD MODE. `mr-brain` fige ce qui joue sur la
    longueur de la `SEQ` de la track et l'envoie à l'app, puis entre
    en `SEQ`.
11. **`FILL`** (condition des trigs) : bouton à choisir, tenu = fill
    actif.
12. **Fond** : les séquences continuent de jouer hors du mode `SEQ`,
    comme une track de la DT2. Pas de bouton pour couper toutes les
    `SEQ` d'un coup : MUTE + pad coupe une track.

**Questions** :

1. PAD MODE = `SEQ` et SHIFT + PAD MODE = `KEYS`, ou l'inverse ?
2. Le bouton STEP, libéré par l'abandon de la slice 27 : `FILL`, le
   mode ACID V de la slice 23, ou autre ?
3. Les parties du synthé en `SEQ` : par la track sélectionnée (17 et
   18, `SYN 1` et `SYN 2`), ou depuis le mode synthé de SCENE ?
4. Tracks 13 et 14 : voir la question 2 de la slice 33 de
   `miss-tables`.

**Arbitré le 2026-12-30 dans `miss-tables/ARBITRAGES.md`** (slice 33,
réponses de l'utilisateur), à reprendre ici :

- **Question 4** : en `SEQ`, les tracks 13 et 14 montrent la séquence
  des parties 1 et 2.
- **La boucle de gestes (REC de la MK2) est supprimée**, elle fait
  doublon avec `SEQ`. Tranche à cadrer : ce qui part (code, boutons,
  manuel) et ce que REC devient.
- **`FILL`** : un bouton libre de la MK2 existe, à nommer (question 2).
- **Le fichier `<projet>.seq.json`** est rangé dans `projects/`, à côté
  de `patterns.yaml`, écrit par l'app : `mr-brain` doit lui en
  annoncer le chemin (proposé pour la 33.F, non codé).

Les propositions 1 à 12 et les questions 1 à 3 ci-dessus restent à
confirmer.

**Fait le 2026-12-30, avant arbitrage** : la table des messages de la
33.B de `miss-tables` est recopiée dans `remote.py` (`seq_press`,
`seq_pressure`, `seq_release`, `seq_view`, `seq_page`), avec ses tests.
Aucun geste de la MK2 ne les émet, aucune LED ne lit l'état : c'est la
40.B. Ce que la 40.B devra faire, d'après le code de l'app :

- envoyer `seq_view(track, page)` à l'entrée en `SEQ`, au changement de
  track et de page : l'app ne rend l'état que de la page demandée ;
- joindre à `seq_press` la dernière note jouée sur la track (l'app ne
  voit pas les notes des tracks de la DT2) ;
- n'envoyer `seq_pressure` que pad tenu ; l'app ignore la pression des
  250 premières millisecondes et garde ensuite la plus forte ;
- viser les parties par les tracks 13 et 14 (rangs 12 et 13) ou par les
  rangs 16 et 17 : l'app les confond.

**Arbitré le 2026-12-30 pour la 40.A et la 40.B** (réponses de
l'utilisateur) :

- **Question 1** : PAD MODE reste `KEYS`, SHIFT + PAD MODE entre en
  `SEQ`, à la place de `MPC` (l'inverse de la proposition 1). `MPC` est
  retiré dans la foulée : propositions 2 et 3 confirmées.
- **Propositions 4 à 7 et 12 confirmées en bloc**, avec ces
  précisions : pads à la couleur de la track (trig plein, pas vide
  faible, au-delà de la longueur éteint, pas en lecture blanc) ;
  SELECT + pad change de track et redemande la page ; encodeurs et
  écrans inchangés (pages de la track) jusqu'à la 33.C de
  `miss-tables`.
- **Longueur** : l'app n'avait pas de message pour la changer. Un SysEx
  `7D 0C <track> <pages>` lui est ajouté (complément de sa 33.B,
  v0.89.1) ; SHIFT + GROUP n l'envoie.
- **Note d'un trig** : la dernière partie des pads de la MK2 sur la
  track ; rien de joué : la tonique de la banque à l'octave du clavier
  (le pad 1 de `KEYS`).
- **Question 3** : réglée par l'arbitrage de la slice 33, les tracks 13
  et 14 montrent les parties.

**État de la 40.A et de la 40.B (codées le 2026-12-30, v0.91.0, 557
tests verts, jamais essayées sur la MK2 ni avec l'app)** :

- `Mode` = `KEYS`, `SEQ`, `ARPG`, `ASEQ`, `SYNTH` ; `Engine.grid_mode`,
  `_grid_pad`, `_grid_tick`, `_grid_group`, `_grid_groups`,
  `on_seq_page` ; `remote.seq_length` ; la CLI passe l'état `7D 0B` au
  moteur.
- Retirés : table `mpc` de `config/default.yaml`, `MpcPad`,
  `Config.mpc_pad`, `Engine.mpc`, `Engine.keyboard`, la ligne « label,
  track, tranche » de l'écran gauche.

**Écarts et choix du code, à confirmer** :

1. **Cadre de l'écran gauche** : il distinguait `KEYS` de `MPC` ; gardé
   dans tous les modes, pour ne rien changer à ce qui s'affiche en
   `KEYS`.
2. **Sans l'app** (aucun état reçu pour la track et la page) : pads
   éteints, un appui n'envoie rien et affiche `SEQ: NO SYNTH`. La page
   est redemandée toutes les 3 s tant que l'app ne rend rien.
3. **Pression** : à l'échelle de l'aftertouch (`aftertouch.threshold`,
   `full_scale`), envoyée seulement quand elle monte.
4. **Frappe** : envoyée à la fin de la fenêtre de vélocité
   (`velocity.window_ms`), ou au relâché s'il vient avant ; les 250 ms
   de l'appui bref sont comptées par l'app à la réception.
5. **Page en lecture** : sa LED GROUP clignote en blanc au temps, y
   compris quand c'est la page affichée.
6. **SHIFT + GROUP n, page affichée au-delà de n** : la page n est
   affichée.
7. **Raccourcir puis rallonger** : l'app garde les pas d'une page
   masquée ; une page gagnée n'est la copie de la précédente que si
   elle ne porte aucun trig.
8. **Sortie de `SEQ` pad tenu** : le relâché est dit à l'app, le pad ne
   joue pas de note dans le mode suivant.
9. **Octave** : les flèches de transport décalent le clavier dans tous
   les modes (elles étaient refusées en `MPC`).
10. **Manuel** : non repris (40.E) ; `manual/10-pads-mpc.md` et les
    mentions de `MPC` des autres chapitres sont périmés. `docs/screens.py`
    garde la vue `10-frappe`, devenue une frappe au clavier.

**40.C, arbitrée et codée le 2026-12-30 (v0.92.0, 561 tests verts,
jamais essayée)**, avec la 33.E de `miss-tables` (v0.90.0) :

- **Arbitré** : la 40.C entière, copie d'un `ARPG` ou d'une `ASEQ`
  comprise ; ERASE tenu + pad vide le pas entier tant que les verrous
  n'existent pas (33.D), à revoir ensuite.
- **Messages** : `seq_copy_step` (`7D 0D`), `seq_copy_page` (`7D 0E`),
  `seq_copy_track` (`7D 0F`), `seq_clear` (`7D 10`), `seq_write`
  (`7D 11`).
- **Gestes** : ceux des propositions 8 à 10 (`SPEC.md`, « Mode `SEQ` »).

**Écarts et choix de la 40.C, à confirmer** :

1. **Coller d'un pattern à l'autre** (fin de la proposition 8) : non
   codé, il attend la sauvegarde par pattern (33.F).
2. **DUPLICATE + GROUP** : source = le premier GROUP appuyé, pas la page
   affichée ; la page cible devient la page affichée. Un pas source
   déjà choisi : GROUP ne copie pas, il change de page.
3. **Copie d'un pas** : dans la séquence d'une seule track ; la track
   changée DUPLICATE tenu, le pad suivant redevient une source.
4. **ERASE en deux temps** : le premier appui bref demande
   (`SEQ CLEAR ? ERASE`), le second, moins de 3 s après, vide. Les pas
   des pages masquées sont vidés aussi ; la longueur reste.
5. **Figer** : transport lancé seulement (`SEQ COPY: PLAY FIRST`) ; 8
   mesures toujours, écrites au pas de leur position depuis le Start
   modulo 128, sans toucher à la longueur de la `SEQ` : une `SEQ` d'une
   page joue la mesure tombée sur sa page, les autres restent sur les
   pages masquées.
6. **Figer, résolution** : la double croche. Le swing, le groove de la
   page `TIME` et les ratchets plus fins sont ramenés au pas le plus
   proche (pas de micro-décalage avant la 33.C) ; au-delà de 4 notes
   sur un pas, les suivantes sont perdues.
7. **Figer, durée** : en quarts de pas, d'après le note off déroulé ;
   une note encore tenue à la fin des 8 mesures prend un pas.
8. **Figer, track** : le canal de chaque note jouée ; la seconde voix
   remplace donc la `SEQ` de sa propre track. La track sélectionnée
   devient celle de la ligne.
9. **Méthode** : le moteur est copié (`copy.deepcopy`) et son arpège
   déroulé hors temps réel, avec les mêmes tirages que ceux qui
   auraient joué. Le journal de session n'en reçoit rien.
10. **LED DUPLICATE** : faible en `SEQ`, pleine dès qu'une source est
    choisie.

**Découpage proposé** : 40.A `MPC` retiré, `KEYS` sous SHIFT + PAD MODE
(propositions 1 à 3), sans attendre `miss-tables` ; 40.B pads, LED et
pages de `SEQ` (4 à 7, 12 ; après 33.B), 40.A et 40.B codées ensemble
le 2026-12-30 ; 40.C copier, vider, copie
d'un `ARPG` ou d'une `ASEQ` (8 à 10 ; après 33.E) ; 40.D relais des
notes et des CC de l'app vers la DT2 (après 33.G) ; 40.E manuel.

**Arbitré le 2026-12-30 pour la 40.D** (réponses de l'utilisateur) :

- **Tracks relayées** : 1 à 12 et 15. La 16 (kick fantôme) n'est pas
  jouée par `SEQ` ; les 13 et 14 sont les parties du synthé.
- **Ordre** : la 40.D attend la 33.D (verrous) puis la 33.G de
  `miss-tables`, pas de tranche réduite aux notes. La 33.D est cadrée
  dans `miss-tables/ARBITRAGES.md` (« 33.D : verrous des parties »), à
  arbitrer ; elle demande ici un complément de la 40.B (état 3 d'un
  pas : trig verrouillé) et de la 40.C (ERASE + pad).

**État de la 40.D (codée le 2026-12-30, v0.94.0, 564 tests verts,
jamais essayée)**, après les compléments de la v0.93.0 (état 3,
étendue 3 de `7D 10`) : `Engine.on_seq_relay`, `on_seq_free`,
`_grid_lock`, `remote.seq_lock_cc`, `seq_free_cc`, `RELAY_TRACKS`,
`SysexIn` ouvert aux notes et CC de canal.

**État de la 40.F (codée le 2026-12-30, v0.95.0, 571 tests verts,
jamais essayée)** : pendant de la 33.F de `miss-tables`
(`miss-tables/ARBITRAGES.md`, « 33.F et 33.H », où sont listés les
écarts). `Engine.seq_path` (`<set>.seq.json`), `_seq_tell`,
`_seq_recall`, `_seq_tick`, `on_seq_state`, `_seq_saved` ;
`remote.seq_file`, `seq_pattern`, `seq_store`, `seq_state`. Le geste
d'enregistrement et celui d'effacement de la slice 39 valent pour les
séquences. Choix à confirmer : le message de pattern est renvoyé à
l'app tant qu'elle en dit un autre (au plus chaque seconde, hors de
l'attente d'une barre) ; une app qui ne dit rien de ses séquences ne
retient pas le témoin `SAVED`.

**40.G (codée le 2026-12-30, v0.96.0, jamais essayée)** : `FILL` sur
le bouton STEP, tenu (arbitré le 2026-12-30 ; proposition 11 et
question 2 closes). Pas de verrouillage du `FILL`. Les pages `TRIG` et
`SETUP` de l'app et leurs gestes restent à cadrer (33.C.2 de
`miss-tables`).

**40.H (codée le 2026-12-31, v0.97.0, 577 tests verts, jamais
essayée)** : pendant de la 33.C.2 de `miss-tables`
(`miss-tables/ARBITRAGES.md`, « 33.C », où sont les écarts des pages).
Exemple : track 13, mode `SEQ`, bouton d'écran 3 : les écrans montrent
`FILTER1` de la partie 1 ; pad du pas 5 tenu + encodeur 1 : la coupure
est verrouillée sur ce pas. Bouton 1 : `TRIG1` ; encodeur 4, pad
toujours tenu : `PROB` du pas 5.

**Arbitré le 2026-12-31** (réponses de l'utilisateur) : pas de bouton
dédié ; en `SEQ` les boutons d'écran prennent l'ordre des touches du
Digitone (`TRIG`, `SRC`, `FLTR`, `AMP`, `FX`, `MOD`), les deux restants
vont au synthé pur (7 `OP`, 8 `MATRIX`), `ENV` passe sous `MOD` ;
`SETUP` au troisième appui du bouton `TRIG` ; tracks de la DT2 :
boutons 2 à 8 « rien dans un premier temps » ; accords : la première
note remplace, les suivantes s'ajoutent.

Code : `Engine.grid_view`, `grid_zone`, `grid_app`, `_grid_screen`,
`_grid_chord` ; `remote.seq_show` (CC 110), `seq_note` (`7D 1B`),
`ZONE_MOD`.

**Écarts et choix de la 40.H, à confirmer** :

1. **Quatrième appui du bouton `TRIG`** : retour aux pages de la track
   (sur une track de la DT2, c'est la seule sortie ; l'arbitrage disait
   « en boucle » sans la nommer).
2. **Menu** : GAMME, TRACK, QUANT, PHRASE et `DIV` n'ont plus leur
   bouton en `SEQ` ; l'appui sur l'encodeur maître les parcourt encore.
3. **Zone ouverte sur la track 13, puis track de la DT2 sélectionnée** :
   les écrans reviennent aux pages de la track ; la zone est retrouvée
   au retour sur une track du synthé. Une page `TRIG` ouverte suit la
   track sélectionnée.
4. **SCENE** (bref ou tenu) referme la page `TRIG` et la zone ; au
   retour en `SEQ`, les pages de la track.
5. **Encodeurs d'une page `TRIG`** : les pas bruts, sans accélération ;
   SHIFT et CONTROL sans effet propre. La course de chaque case est
   posée par l'app (son écart 5).
6. **Accord** : la note sonne sur la track comme au clavier, et devient
   la note des prochains trigs de la track. Encodeur ou note avant la
   fin de la fenêtre de vélocité du pad de pas : la frappe est dite à
   l'app d'abord (l'écart 7 de la 40.D ne vaut pas ici).
7. **Écrans de l'app périmés** (app fermée) : la ligne des zones du
   mode synthé s'affiche à la place, sans les noms de `SEQ`.
8. **LED des boutons 2 à 8** : éteintes sur une track de la DT2
   (jusqu'à la 40.I : 7 et 8 allumés).

**40.I et 40.E (2026-12-31, v0.98.0, 578 tests verts, jamais
essayées).**

**Arbitré le 2026-12-31** (réponses de l'utilisateur) :

- **Boutons d'écran 2 à 6 sur une track de la DT2** : reportés. La
  proposition écartée pour l'instant : une page de 8 CC par bouton,
  calquée sur la page du même nom de la DT2 (`SRC`, `FLTR`, `AMP`,
  `FX`, `MOD` = LFO 1 à 3). Elle demande la table des CC de l'annexe B
  du manuel de la DT2, que le dépôt n'a pas en entier
  (`digitakt/kb/fiches/5-midi/01-cc-nrpn.md` n'en donne qu'une
  douzaine).
- **Boutons 7 et 8 sur une track de la DT2** : les deux pages de CC
  actuelles de la track (page 1 `LVL BR OVER SRR DEL REV CHO TUNE`,
  page 2 `LVL CUT RES ENV MW BC PB FBK`).
- **Manuel (40.E)** : le mode `SEQ` et le rattrapage des modes dans
  les autres notes ; plan d'essai écrit dans la note.

Code de la 40.I : `GRID_TRACK_PAGES`, `Engine._grid_screen`,
`Engine.leds`.

**Écarts et choix de la 40.I et de la 40.E, à confirmer** :

1. **Depuis une page `TRIG`**, le bouton 7 ou 8 la referme et rend les
   écrans à la track (CC 110 valeur 0 vers l'app).
2. **LED** : 7 ou 8 pleine pour la page affichée, les deux faibles
   quand une page `TRIG` est ouverte.
3. **La page est celle de toutes les tracks** : `faders.page_index`
   n'est pas tenu par track ; le bouton 8 sur la track 5 laisse la
   page 2 affichée sur la track 9.
4. **Une config à plus de deux pages** : seules les deux premières ont
   un bouton ; BROWSE ◀ ▶ atteint les autres.
5. **Manuel** : la note « Le kit » est retirée, la nouvelle note est
   `19b-seq`, « Le séquenceur SEQ », après « Le séquenceur » (`ASEQ`).
   La note « La boucle de gestes » reste, avec une ligne qui dit son
   retrait arbitré : le code existe encore.
7. **40.J, constat de l'essai du 2026-12-31** : en `SEQ` sur la
   track 13, les écrans montraient les pages de CC et pad tenu +
   encodeur posait un verrou de CC sans effet sur une partie. Corrigé
   sans arbitrage explicite (proposé, constat confirmé par
   l'utilisateur) : `TRIG1` ouverte d'office sur les tracks 13 et 14,
   bouton 1 sans retour aux pages de track ; elle se referme en
   passant à une track de la DT2 (`Engine._grid_auto`). Revient sur
   l'écart 1 de la 40.H pour ces deux tracks.
8. **40.K, arbitrée le 2026-12-31 pendant l'essai** (v0.99.0, avec la
   33.J de `miss-tables`) : MUTE + pad ne s'adresse plus qu'au
   séquenceur `SEQ` de l'app (option 2 de trois : les deux, le
   séquenceur seul, selon le mode). Les mutes de la DT2 se font sur la
   DT2. Trois points posés sans réponse, codés par défaut, à
   confirmer : la séquence mutée avance en silence et reprend à sa
   place ; une note en cours finit, un retrig s'arrête ; le mute est
   gardé en mémoire par `mr-brain` (ni session, ni fichier par
   pattern) et redit à l'app. Autres choix : l'écran gauche montre
   toujours les mutes de la DT2, les pads sous MUTE ceux des
   séquences ; pad 16 refusé comme avant ; les mutes de la boucle de
   gestes et la mémoire des mutes de la DT2 par pattern ne changent
   pas. Le tableau « SELECT, MUTE » de SPEC.md et la section
   « Mutes » de ce journal décrivent encore l'envoi du CC 110.
9. **Slice 42, arbitrée le 2026-12-31 pendant l'essai** (v0.99.0) :
   les boutons d'écran du mode synthé prennent l'ordre de `SEQ`
   (`SRC FLTR AMP FX MOD OP MTRX` aux boutons 2 à 8), le bouton 1
   ouvre la page `PERF`. `ENV` et `LFO` n'ont plus de bouton à eux :
   `MOD` les parcourt (zone élargie de l'app, 40.H). L'app ne change
   pas. À confirmer : `PERF` au bouton 1.
6. **Manuel, rattrapage** : « Perform » réécrit pour SOLO tenu (36.B),
   ce qui clôt le manuel de la slice 36 pour les modes ; la cellule de
   la matrice (36.D) reste hors manuel, non codée.

**Écarts et choix de la 40.D, à confirmer** :

1. **Valeur de départ d'un verrou de CC** : la valeur de la track, ou
   celle posée pendant ce geste. `mr-brain` ne connaît pas un verrou
   déjà posé sur le pas : le reprendre repart de la valeur de la track.
2. **Écrans** : pad tenu, les pages de la track ne montrent pas les
   valeurs du pas ; le tour s'écrit sur la ligne de contrôle
   (`T05 LOCK LVL 66`).
3. **Non verrouillables** : pitch bend, réglages globaux (FX CONTROL
   CH), track de l'AUTO CHANNEL ; le CC de mute n'est jamais relayé.
4. **Écoute** : le tour ne s'entend pas tant que le pas n'est pas
   joué.
5. **Mute** : une note relayée vers une track mutée part quand même ;
   la DT2 décide.
6. **Journal de session** : notes et CC relayés notés avec l'origine
   `seq`.
7. **Encodeur tourné avant la fin de la fenêtre de vélocité** : la
   frappe n'est pas encore dite à l'app, le verrou est perdu.
8. **Heure** : relais au fil de la boucle (1 ms), par l'ordonnanceur.

## Modes : live et design

> **Remplacé par « Mode unique et pads MPC » (slice 8, 2026-11-09).**
> Historique de la séparation live / design, slices 5.B à 6.

| | **Live** | **Design** |
|---|---|---|
| Objectif | jouer le set, lire d'un coup d'œil, zéro fausse manœuvre | préparer les patterns sur la DT2 : enregistrer des mélodies et des mouvements de paramètres en LIVE REC |
| Contexte (banque, gamme, phrase) | suit la DT2 : Program Change reçu → banque et pattern → réglages de la banque dans le projet | choisi à la main (GROUP) ; un Program Change d'une autre banque la choisit aussi (2026-11-09) |
| Quantize du Pi | active, au réglage par défaut du projet | coupée par défaut (la DT2 quantize déjà en LIVE REC), activable |
| Pads | rythmique : pad n = track n ; SELECT / MUTE / PATTERN + pad | toute disposition, au choix par le menu ; sélection de track et de canal |
| Encodeurs | les 8 faders de la track sélectionnée (SELECT + pad), sur son canal, soft-takeover | pages de paramètres de la track ; les mouvements partent en CC sur l'AUTO CHANNEL et s'enregistrent comme p-locks de la track active si la DT2 est en LIVE REC (vérifié le 2026-11-09) |
| Compteur de phrases | affiché en grand | affiché en petit (repère pour enregistrer sur 1, 2, 4 mesures) |
| Écrans | grosses polices, peu d'infos | détail : messages MIDI envoyés, valeurs, notes jouées |
| Menus | inaccessibles | navigués par les 8 boutons au-dessus des écrans et l'encodeur maître |
| Distinction visuelle | fond normal, bandeau `LIVE` absent | écran gauche bordé, bandeau `DESIGN` permanent, pads en couleurs atténuées hors notes de la gamme |

- **Changer de mode** : SHIFT + CONTROL maintenu 1 s. L'écran droit affiche
  une confirmation (`→ DESIGN ? encodeur maître`). Désactivé en live tant
  que le transport tourne.
- **Mode au chargement** : `play.mode` de `config/default.yaml`,
  **design** depuis le 2026-11-09 (période de préparation, demande
  utilisateur) ; repasser à `live` pour la scène. Remplace l'idée d'un
  `demarrage: design` par projet. La clé `mode` d'une banque reste le mode
  musical.
- Le Pi ne sait pas si la DT2 est en LIVE REC (rien n'est transmis). Le mode
  design le rappelle à l'écran (`DT2 en LIVE REC ?`) au premier mouvement
  d'encodeur.
- **Précisé le 2026-11-09 (slice 5.B, provisoire jusqu'à l'essai sur la
  MK2)** :
  - la proposition (`-> DESIGN ?` sur l'écran droit, LED CONTROL pleine)
    attend 5 s l'appui sur l'encodeur maître ; tout autre bouton l'annule.
    En live, un Start pendant l'attente l'annule et la confirmation revérifie
    le transport ;
  - quantize propre à chaque mode : on retrouve celle du live en revenant ;
  - live : GROUP seul sans effet, LED GROUP éteintes transport arrêté
    (compteur transport lancé) ; PAD MODE éteint ;
  - design : GROUP seul ou PAD MODE choisit la disposition (B chromatique au
    départ ; GROUP en design = banque depuis la 5.D), LED CONTROL pleine ;
    SELECT + pad 16 permis (la track active est visée par l'AUTO CHANNEL),
    valeurs des encodeurs tenues sous la track sélectionnée ; rappel
    `DT2 en LIVE REC ?` au premier mouvement de chaque passage en design ;
  - Program Change reçu en design : banque de PATTERN + pad, faders hors
    prise et mesure 1 comme en live (faits de la DT2) ; depuis le
    2026-11-09, un PC d'une **autre banque** choisit aussi la banque du
    design (comme GROUP : octave à 0, phrase de la banque à la barre) ; un
    autre pattern de la même banque laisse le choix fait à la main ;
  - bandeau `DESIGN` et cadre de l'écran gauche dès 5.B ; couleurs des pads
    hors gamme et pages complètes : 5.C et 5.D ; `demarrage: design` avec
    les projets (slice 6).
- **Cadrage de la 5.D (décidé le 2026-11-09)** :
  - en design, **GROUP A-H seul = banque** : la tonique, le mode et la
    phrase de la banque colorent les pads par degré et calent la
    chromatique sur la tonique ; PAD MODE seul fait défiler les
    dispositions ; LED GROUP = banque choisie ;
  - **banques initialisées avec solaris** sans attendre la slice 6 (tonique,
    mode, tempo, phrase des banques A-G depuis la doctrine solaris et
    `library/lives/solaris.json`) ; à trancher en début de 5.D : fichier
    provisoire tenu à la main (doublon assumé jusqu'à `convert`) ou avance
    du modèle de projet et de `projects/solaris.yaml` ;
  - menu design : entrées de la maquette, BANK et GAMME alimentées par
    solaris.
- **Fait le 2026-11-09 (slice 5.D)** :
  - tranché en début de 5.D : **modèle de projet avancé** (`project.py`,
    `Project` / `Bank` au schéma du front matter, `ProjectError`) et
    `projects/solaris.yaml` écrit à la main, marqué provisoire, jusqu'à
    `convert` (slice 6) ; `tests/test_project.py` le recoupe avec les
    `keys` et `tempos` de `solaris.json`. Banques A-F ; **G-JOKER absent** (ajouté à la 6.A, cf. Projets)
    (ni tonalité ni tempo dans le JSON : kick + sub en fa, la# et do), à
    trancher avec le front matter. Phrase de 32 partout (`defaults`), la
    doctrine ne fixe pas de longueur par banque ;
  - le mode d'une banque désigne la disposition qui porte ses intervalles
    (clé `mode` des dispositions B-H, `config/default.yaml`, un seul hub) ;
  - GROUP A-H = banque : départ des dispositions sur la tonique dans
    l'octave de C5 (la# → A#5, note 70), chromatique avec la gamme de la
    banque (hors gamme en blanc, avant les rôles : la tierce majeure d'un
    mode mineur est blanche), phrase de la banque au compteur (en live, la
    config jusqu'à la slice 6) ; GROUP d'une banque absente : `pas de
    banque G`, sans changement ; LED GROUP en design = banques du projet à
    la couleur de la famille de leur mode × `dim`, la choisie en **blanc
    plein** (`leds.bank`, revu le 2026-11-09 : la choisie en couleur pleine
    se distinguait mal), quel que soit le transport (le compteur reste à
    l'écran) ;
  - **disposition calée sur le mode de la banque** (demandé le
    2026-11-09) : chaque changement de banque du design (GROUP, PC d'une
    autre banque, premier passage) choisit la disposition de son mode
    (éolien → Aeolian, chromatique → Chroma) ; PAD MODE ou le menu GAMME la
    surchargent jusqu'au prochain changement de banque ; un PC de la banque
    déjà choisie garde la surcharge ;
  - premier passage en design : banque du dernier PC reçu si le projet
    l'a, sinon la première ; gardée ensuite d'un passage à l'autre ;
  - **menu réduit** (décidé le 2026-11-09) : boutons d'écran 1-4 =
    GAMME (disposition), TRACK, QUANT, PHRASE ; BANK retirée à l'essai
    des écrans (GROUP la choisit, l'écran droit l'affiche) ; SLOTS, CANAL
    et MON reportés tant que leur rôle n'est pas précisé. **Réglage
    direct** (demandé le 2026-11-10, à l'essai de la slice 8) : une entrée
    a toujours le focus, GAMME au départ ; l'encodeur maître règle sa
    valeur, appliquée à chaque cran, en boucle ; son appui
    passe le focus à l'entrée suivante (GAMME → TRACK → QUANT → PHRASE,
    en boucle) ; un bouton d'écran 1-4 donne le focus à son entrée, 5-8
    sans effet ; NOTE REPEAT garde la priorité sur les boutons d'écran ;
  - **gammes exotiques** (ajoutées le 2026-11-10) : après les 7
    dispositions B-H, GAMME propose Locrian, Hung. min, Dbl harm., Blues,
    Hirajoshi, In-sen, Pelog, Whole tone ; sans groupe ni mode de banque
    (aucune banque ne les choisit), calées sur la tonique de la banque
    courante ; la session garde la disposition par son nom (les sessions
    d'avant, par sa lettre de groupe, restent relues) ;
  - provisoire jusqu'à l'essai sur la MK2 : disposition des écrans (cf.
    Écrans, design).

## Projets : de la doctrine au fichier projet

### Où vit chaque donnée (un hub par donnée)

| Donnée | Hub | Exemple |
|---|---|---|
| Samples par banque et track | `library/lives/<set>.json` | `items[].bank`, `items[].track`, `items[].name` |
| Fiche de chaque banque : titre, description, tempo, tonique, mode ; et ce que mr-brain ajoute pour jouer : longueur de phrase, paliers de tempo, longueur des patterns | front matter `mrbrain:` de la doctrine du set (`digitakt/doctrine-dt2-<set>.md`) | `D-TRIBE: {title: Tribe, tempo: 152, tonique: A#, mode: phrygien, phrase: 64}` |
| Matériel, dispositions de pads, page d'encodeurs (CC) | `mr-brain/config/default.yaml` | `encodeurs: [{nom: CUT, cc: 74}, …]` |
| Projet résolu, prêt à jouer | `mr-brain/projects/<set>.yaml` (généré par `convert` depuis la slice 6.A, jamais édité à la main) | tout ce qui précède, aplati par banque |

### Formalisme du front matter (validé ; posé dans la doctrine solaris à la 6.A)

```yaml
---
mrbrain:
  live: library/lives/solaris.json   # samples par banque et track
  auto_channel: 16
  defaults: {phrase: 32, quantize: "1/16", swing: 50}
  banks:
    A-HALF:
      title: Half-time
      desc: Ouverture lourde et lente, drone puis beat half-time
      tempo: 160
      tonique: F
      mode: eolien
      intro: 16
    C-GROOVE:
      title: Groove tribe
      desc: Kick glissant la#, stab à la tierce, charley
      tempo: 143
      tonique: A#
      mode: eolien
      quantize: "1/8"
      paliers: {de: 143, a: 152, pas: 2, toutes: 32}
    D-TRIBE:
      title: Tribe
      desc: Percussive et bruitée, kickbass à longue queue, phrygien
      tempo: 152
      tonique: A#
      mode: phrygien
      phrase: 64
    # … B-DNB, E-ACID, F-MENTAL, G-JOKER sur le même modèle
  patterns:                          # facultatif, longueur si ≠ 64 pas
    D-TRIBE: {13: 32, 14: 16}
---
```

- **Fiche de banque obligatoire** : `title`, `desc`, `tempo`, `tonique`,
  `mode`. `title` et `desc` s'affichent au premier Program Change de la
  banque (écran droit, 2 s) et dans le menu design.
- **Modes acceptés** : `eolien`, `phrygien`, `dorien`, `mineur-harmonique`,
  `phrygien-dominant`, `penta-mineure`, `chromatique` (les 7 gammes des
  groupes B-H de `DT2 Pads`).
- **Recoupement avec le JSON** : `solaris.json` porte aussi `keys` et
  `tempos`. Pour mr-brain, le front matter fait foi ; `convert` lève
  `ProjectError` si les deux divergent, pour que les deux sources ne
  dérivent pas en silence (décidé le 2026-11-09).
- **Déduit, jamais saisi** : notes de la gamme, rôle de chaque note
  (tonique, tierce, quinte, autre degré, hors gamme), couleurs des pads.
- **Paliers de tempo** (groove et acid) : rappel à l'écran
  `palier 147 dans 3 mes`. Le Pi ne change pas le tempo, la DT2 mène.
- `mr-brain convert digitakt/doctrine-dt2-solaris.md` lit le front matter
  et le JSON, valide (banque inconnue, tonalité illisible, clé inconnue →
  exception typée `ProjectError` avec la ligne fautive), écrit
  `projects/solaris.yaml`. Le commit est fait à la main, avec le reste.

**Découpage de la slice 6 (décidé le 2026-11-09)** :
- **6.A** front matter `mrbrain:` dans la doctrine solaris, `convert`,
  `projects/solaris.yaml` généré ;
- **6.B** contexte live suivi par Program Change : banque du projet, donc
  gamme, tonique et phrase ; titre et description 2 s ; tonique et vraie
  note sur l'écran play ;
- **6.C** écran de sélection de projet (encodeur maître, dernier joué
  présélectionné, SHIFT + BROWSE), noms de samples à la frappe depuis le
  JSON.

**Fait le 2026-11-09 (slice 6.A, `convert.py`)** :
- front matter posé en tête de `digitakt/doctrine-dt2-solaris.md`, banques
  A-G ; seules les clés que mr-brain emploie déjà y figurent (`live`,
  `defaults.phrase`, fiche de banque, `phrase` par banque) ; `auto_channel`,
  `quantize`, `swing`, `intro`, `paliers` et `patterns` viendront avec
  leur usage (pas de pré-construction), une clé inconnue est refusée ;
- **G-JOKER** (tranché le 2026-11-09) : `chromatique` sur A#, 165 BPM
  (milieu de la plage 160-168, celui du `0-KIT`). Le JSON n'a ni tonalité
  ni tempo pour G : rien à recouper ;
- `live` est relatif à la racine du vault (parent de `digitakt/`) ; le nom
  du projet est le `name` du JSON ;
- recoupement : chaque banque du front matter existe dans `banks` du JSON ;
  chaque `keys` du JSON a sa fiche, même tonique (bémols normalisés,
  `Bb` = `A#`) et même mode (`m` = `eolien`, `phrg` = `phrygien`, une
  autre abréviation est refusée) ; chaque `tempos` d'une banque du projet
  est égal (le `0-KIT` est ignoré). Erreur = `ProjectError` avec
  `doctrine:ligne` de la banque ;
- sortie rejouable (même texte à source égale), en-tête « GÉNÉRÉ » ;
  `tests/test_convert.py` échoue si `projects/solaris.yaml` est périmé
  (sauté sans le vault, sur le Pi).

**Fait le 2026-11-09 (slice 6.B)**, provisoire jusqu'à l'essai sur la MK2 :
- en live, la banque du **dernier PC reçu** règle le contexte (`Engine.context`) ;
  PATTERN + GROUP choisit seulement la banque de PATTERN + pad. Banque
  absente du projet (H) : phrase de la config, pas de tonique ;
- sa longueur de phrase s'applique **avec la remise à 1**, à la barre
  suivante (transport arrêté : tout de suite) ; le mode design garde la
  sienne (banque choisie par GROUP, menu PHRASE) et ignore le PC ;
- **annonce** au changement de banque (premier PC d'une autre banque, pas
  d'un autre pattern de la même) : clé et titre en gras, description sur
  deux lignes, 2 s à la place du bandeau droit ; le compte à rebours
  garde la priorité. Accents retirés (`Cœur` → `Coeur`, police sans
  accents) ;
- **tonique et mode** en haut à droite du bandeau droit live
  (`Bb Phrygian`), phrase et cap dessous (`ph 2  -6 to 32`) ;
- console de `mr-brain play` : banque, tonique et mode devant chaque note
  (`D-TRIBE A# Phrygian : pad 3 -> b2 (B5, 71)`) ; en design, la
  disposition part de la tonique (5.D), le nom MIDI est donc la vraie
  note ; en live (rythmique), la track.

**Fait le 2026-11-09 (slice 6.C, `selection.py`)**, provisoire jusqu'à
l'essai sur la MK2 :
- `mr-brain play` sans `--project` ouvre la sélection au démarrage ;
  `--project <fichier>` charge directement (essais) ;
- liste de `projects/*.yaml` par nom : nom, date du dernier commit (`git
  log`, sinon date de modification), nombre de banques ; un fichier
  invalide reste listé, marqué `!`, son erreur à droite, et ne se charge
  pas ;
- dernier projet chargé retenu dans `mr-brain/state/last_project` (local,
  ignoré par git) et présélectionné ;
- écrans : liste à gauche (choisi en gros, inversé, 3 lignes visibles),
  projet choisi et gestes à droite ; les deux écrans entiers ;
- SHIFT + BROWSE (l'une ou l'autre flèche) ouvre ou referme sans charger ;
  ouverture refusée en live transport lancé, permise en design ; un Start
  en live referme la sélection sur le projet en cours. Les pads restent
  jouables pendant la sélection ;
- chargement : banque du design à rechoisir (la DT2 d'abord, cf. 5.D),
  contexte live repris du dernier PC reçu, mode inchangé ;
- **noms de samples à la frappe reportés** (décidé le 2026-11-09) : le
  lives JSON ne dit pas quel sample est sur quelle track hors `0-KIT`, et
  le sample d'une track change d'un pattern à l'autre (cf. Questions
  ouvertes) ; le mode de démarrage est réglé par la config (`play.mode`),
  pas par projet.

**Session : derniers réglages (demandé et fait le 2026-11-09)** :
- par projet, dans `mr-brain/state/session-<projet>.json` (local, ignoré
  par git) : banque du design, disposition, octave, banque de PATTERN +
  pad, dernier PC reçu (pattern et banque live), track sélectionnée, page
  et valeurs des faders, mutes ;
- sauvée au plus toutes les 2 s si elle a changé, et à l'arrêt (Ctrl-C, arrêt du service) :
  une coupure du Pi perd au plus 2 s ; écriture atomique ;
- reprise au chargement du projet (`--project` ou sélection), **sans rien
  envoyer à la DT2** : faders hors prise (pointillé), mutes à l'affichage
  seulement (décidé le 2026-11-09 : la DT2 a pu changer entre-temps) ; un
  PC déjà reçu de la DT2 l'emporte sur le pattern sauvé ; une banque
  absente du projet ou une octave hors bornes est ignorée ; pitch bend non
  sauvé (ressort) ;
- fichier illisible ou hors bornes : session neuve, sans erreur.

**Synchro Mac / Pi des réglages appris (demandé et codé le 2026-11-12,
v0.48.0, à essayer)** : le Mac sert à travailler, le Pi au live.
- `play` lancé sur le Mac (jamais par le service du Pi) échange avec le
  Pi, par SSH (`pi.host`, clé sans mot de passe), au lancement avant de
  lire la session, et à l'arrêt après l'avoir écrite ;
- ce qui voyage : `session-<projet>.json`, `aseq-<projet>.json` (banque
  de séquences d'`ASEQ`, slice 30.D) et `arp-presets.json`, rien
  d'autre de `state/` (`last_good`, `fails`, `last_project` restent
  locaux) ;
- fichier entier, sans fusion (décidé le 2026-11-12). Le côté qui a
  changé depuis la dernière synchro est copié vers l'autre ; ce qui a
  changé se lit aux empreintes gardées sur le Mac
  (`state/sync-base.json`), pas aux dates : le Pi 3 n'a pas d'horloge
  sauvegardée, ses dates hors ligne ne valent rien ;
- modifié des deux côtés : le plus récent gagne (à dates égales, le Mac),
  l'autre version est perdue, la ligne affichée le dit ; un fichier absent
  d'un côté y est copié, une suppression ne se propage pas ;
- le service du Pi est arrêté le temps de l'échange (`sudo systemctl
  stop`, il écrit alors sa session), puis relancé : en marche, il
  réécrirait sa session par-dessus la copie ;
- Pi injoignable : `play` démarre sans synchro après `pi.timeout_s` (3 s).

## Comportements

### Horloge et PLL

- 24 ticks par noire, 6 par double-croche, 96 par mesure en 4/4.
- Durée de tick = pente de la régression linéaire sur les 24 derniers
  ticks (affiné le 2026-11-09 à la slice 2 : la moyenne glissante des
  intervalles ne dépend que des deux ticks extrêmes, donc de leur gigue).
  BPM affiché = 60 / (24 × durée de tick), arrondi à 0,1.
- Un envoi prévu au pas k part à l'instant que la droite de régression
  donne pour ce tick, pas au tick reçu : la gigue USB (±1 ms) n'est pas
  recopiée. Cible : erreur sous 0,3 ms. Mesuré sur Mac le 2026-11-09 :
  0,17 ms rms, p99 0,72 ms (cf. Constats horloge).
- Clocks sans Start (la DT2 en envoie à l'arrêt) : BPM affiché, aucune note
  planifiée, compteur de phrases figé.
- Trafic sysex Elektron détecté : avertissement à l'écran (Transfer ouvert).

### Quantize

- Modes : `off`, `1/16`, `1/8`, globaux, réglables à la volée par un bouton.
  Quantize par pad : **à arbitrer** (question ouverte 3).
- « Nearest » : pression dans les 3 premiers ticks après un pas → envoi
  immédiat ; sinon → au pas suivant. En 1/8 : 6 ticks (la moitié du pas).
  L'instant pris en compte est celui de la frappe, pas la fin de la fenêtre
  de vélocité. Retard maximum d'un 16ᵉ = 105 ms à
  143 BPM (60 / 143 / 4 = 0,105 s), d'un demi-16ᵉ en moyenne.
- Swing : décalage des 16ᵉ impairs d'un pourcentage réglable (50-75 %),
  à caler à la main sur celui de la DT2, qui ne le transmet pas.
- En LIVE REC sur la DT2 : couper la quantize du Pi (bouton), pour ne pas
  quantizer deux fois. Indicateur visible à l'écran. **Décidé le
  2026-11-09** : l'enregistrement se quantize par la DT2 ; la quantize du
  Pi sert au jeu live. Pas de mode « strict » (toute frappe au pas
  suivant) : jusqu'à 105 ms de retard au jeu.

### Note repeat

- Pad maintenu + bouton repeat (NOTE REPEAT de la MK2) : répétition à 1/8,
  1/16, 1/32, triolets (1/8T, 1/16T), calée sur la grille d'horloge. Premier
  coup sur la division la plus proche (règle « nearest »), puis un coup par
  division ; durée de chaque coup = moitié de la division. Transport
  arrêté : pas de repeat, le pad joue une fois.
- Vélocité de chaque coup = pression courante du pad (aftertouch MK2).
  Pression vers un CC (filtre) : **tranché le 2026-11-11**, vélocité seule
  en repeat ; hors repeat, la pression part en aftertouch (slice 10).
- Division courante en gros caractères sur l'écran gauche pendant le maintien.

### Pads, dispositions, LED

- Reprise des groupes A-H de `DT2 Pads.ncm2` (table dans
  `digitakt/kb/fiches/5-midi/06-controleur-maschine.md`) en données YAML :
  - A : notes 0-15 sur l'AUTO CHANNEL = tracks 1-16, pad n = track n (les
    doublons 9-16 du template 7.D sont abandonnés, cf. Pads en live) ;
  - B : chromatique ;
  - C-H : modes à partir de 60.
- Couleurs reprises : tonique rouge, tierce jaune, quinte verte, groupe A
  rouge/bleu ; pad vif à la frappe, atténué au repos. Les LED sont pilotées
  par le Pi, plus besoin de retour MIDI.
- Vélocité : courbe réglable dans la config. Les frappes légères donnaient
  5 à 26 en 7.D.

**Pads en live** (décidé le 2026-11-09 ; remplacé par le mode MPC, slice 8) :

- **Pad seul = jouer**, disposition rythmique : pad n = note n − 1 sur
  l'AUTO CHANNEL = track n, à sa hauteur d'origine, quelle que soit la
  track active (16 pads = 16 tracks). Quantize et note repeat s'appliquent.
- **SELECT + pad = sélectionner la track n** pour les 8 encodeurs (cf.
  Encodeurs). Rien ne sonne. La track sélectionnée est celle du Pi, pas la
  track active de la DT2, que le MIDI ne peut ni lire ni changer.
- **MUTE + pad = mute / démute de la track n** : mute de pattern, CC 110
  sur son canal depuis la v0.52.0 (CC 94, mute global, avant ; réglage
  `encoders.mute_cc`). État inconnu affiché en blanc faible (pad, `leds.mute_unknown`) et en
  case tramée (écran) depuis la v0.53.0. Les mutes vus sont gardés par
  pattern (v0.53.1) et réaffichés au retour ; pour un pattern jamais
  joué, rien n'est connu, la DT2 n'envoyant pas les mutes du pattern
  chargé.
- **PATTERN + pad = pattern n de la banque courante** : Program Change
  `banque × 16 + (n − 1)` envoyé à la DT2, qui le met en file comme ses
  propres changements.
- LED : pad de la track sélectionnée allumé en permanence (à mi-intensité,
  `leds.selected`, pour que la frappe reste visible en plein), tracks mutées
  éteintes, couleurs par rôle de la grille (doctrine §1).
- **Track 16 et Preset Pool** : le pool se joue depuis les touches `[TRIG]`
  de la DT2, en trig mode Preset Pool. La MK2 ne peut pas choisir un preset
  du pool (vérifié le 2026-11-09, fiche `digitakt/kb/fiches/3-sons-transitions/12-preset-pool.md`).

**Couleurs des pads en mode design** (décidé le 2026-11-09), calculées
depuis la tonique et le mode de la banque :

| Rôle de la note | Chromatique (B) | Gamme (C-H) |
|---|---|---|
| Tonique | rouge | rouge |
| Tierce (mineure ou majeure) | blanc | jaune |
| Quinte | blanc | vert |
| Autres degrés de la gamme | blanc | bleu (une seule famille `gamme`) |
| Hors gamme | éteint au repos, blanc à la frappe | — (absent) |

- **Révisé le 2026-11-09 (après la 5.D)** : en chromatique, seule la
  tonique est en couleur ; la gamme se lit par les pads allumés, le hors
  gamme éteint reste jouable. Distinction mineur / majeur supprimée : elle
  ne disait que la tierce du phrygien dominant, la disposition gamme est
  la même pour tous les modes, seules les notes changent. Piste écartée
  pour l'instant : marquer la note caractéristique du mode (♭2 phrygien,
  6 dorien…).
- Disposition par défaut en design : **chromatique** (16 demi-tons à partir
  de la tonique), pour que les notes hors gamme restent jouables.
  Les dispositions « gamme seule » restent dans le menu.
- Pad frappé : couleur vive ; au repos : atténuée.

**Mode accords (design, piste à explorer)** : un pad = un degré de la gamme
de la banque, qui joue l'accord diatonique (triade, puis 7e en option) bâti
sur ce degré. Couleurs : celle du degré fondamental. **À vérifier
d'abord** : combien de voix une track audio de la DT2 joue à la fois. Si
c'est une seule, il faut répartir l'accord sur plusieurs tracks (Id1 à Id3)
ou passer par une track MIDI. Hors MVP tant que ce point n'est pas tranché.

### Écrans (256 × 64, monochromes) — maquettes à valider

Grille de travail : police 6 × 8, soit 42 colonnes × 8 lignes ; police
double 12 × 16 pour les chiffres clés. **Constaté sur la MK2 le
2026-11-09** : la police bitmap 6 × 8 se lit mal (6 pris pour 8) ; texte
courant en police vectorielle de Pillow, taille 13, 5 lignes de 12,8 px,
gras d'1 px pour les libellés. Les maquettes ci-dessous sont en
caractères, une ligne = 8 pixels.

**Sélection de projet** (au démarrage)
```
mr-brain                   sync ok a1b2c3d
                                          
 > SOLARIS        7 banques   2026-11-08  <- police double sur la ligne active
   DEMO-TRIBE     2 banques   2026-10-30
                                          
 encodeur : choisir · appui : charger     
```

**Live, écran gauche : contexte et phrase**
```
E·TRIBE  A# phrg        162.0 ▶  Q16 SW54
                                          
  27 / 64              PAT D04  2/4       <- chiffres doubles
                                          
[████████|████████|████████|██▒░░░░░░░░░] <- 8 blocs de 8 mesures
 ● ○ ○ ○                     cap 32 : -6  <- temps, mesures avant le cap
```
- 4 dernières mesures d'une phrase : la barre passe en vidéo inverse.
- BPM lu sur la clock, arrondi à 0,1 ; `■` à l'arrêt, `▶` en lecture.

**Live, écran droit : les 8 faders de la track sélectionnée**
```
T07 PERC A  ch7            palier 147 -3
 CUT   RES   ENV   DEC   LVL   PAN   DLY  REV
  87    40    12    64   100    0     0   20
 ▮▮▮▯  ▮▯▯▯  ▯▯▯▯  ▮▮▯▯  ▮▮▮▮  ·▮·   ▯▯▯▯ ▮▯▯▯
```
- Colonne touchée en vidéo inverse ; `~` devant la valeur tant que le
  soft-takeover n'a pas rattrapé la DT2.

**Note jouée et tonique** (demandé le 2026-11-09) : l'écran affiche le
mode, la note jouée avec son degré et son nom (`pad 3 -> b3 (D#5, 63)`,
convention Elektron 60 = C5). Fait à la slice 2, sur l'écran gauche de
`mr-brain play`. Tant qu'aucun projet n'est chargé, le nom suppose la DT2
sans `TUNE` ; avec le projet (slice 6), la tonique s'affiche à côté du
mode et le nom devient la vraie note (tonique + degré) : fait à la 6.B.

**Superpositions temporaires sur l'écran droit**, par ordre de priorité :
1. Note repeat : la division en très gros (`1/16T`) tant que le pad est
   tenu.
2. Compte à rebours `-2`, `-1` en très gros dans les 2 dernières mesures
   avant un cap.
3. Frappe d'un pad : nom du sample, slot, track, pendant 1 s. Les noms
   viennent du projet (samples par banque et track du JSON), la DT2 ne les
   renvoie pas. **Reporté le 2026-11-09** (6.C) : le JSON n'a pas de track
   par banque.

**Fait le 2026-11-09 (slice 5.C, `render.py`), revu à l'essai le même
jour** : chaque valeur s'affiche juste au-dessus de son encodeur. Les deux
écrans ont la même structure, qui remplace les maquettes live ci-dessus :

```
écran gauche                              écran droit
D04 > D06 (gros)       SD/CP T03 (gros)  25 / 32 (gros)       phrase 1
                                                               cap 32 : -8
■ ■ □ ■ ■ ■ ■ ■ ■ ■ □ ■ ■ ■ ■ ·           [████████|████████|████████|██░░]
----------------------------------------  ---------------------------------
CUT [███░] RES [██░░] ENV [██░░] DEC [██░] LVL [██░] PAN [─|─] DLY [██░] REV [██░]
```

- deux tiers supérieurs (40 px) = bandeau ; dessous, 4 colonnes de 64 px
  par écran, encodeurs 1-4 à gauche, 5-8 à droite : nom et jauge sur une
  ligne, sans valeur numérique (inutile, décidé à l'essai) ; jauge en
  pointillé tant qu'elle est hors prise (remplace le `~`) ; le pan depuis le centre
  (`bipolar` dans la page d'encodeurs) ; colonne touchée inversée 1 s ;
- bandeau gauche (revu à l'essai) : en gros, le pattern en cours, suivi
  du prochain (`> D06`) annoncé par la DT2 ou demandé par PATTERN + pad,
  et la track sélectionnée avec son code de la grille (doctrine §1,
  `T03` + `SD/CP` ; `track_names` de `config/default.yaml`, deux codes au
  plus, à remplacer par le projet à la slice 6) ; dessous, 16 cases de mutes (pleine =
  ouverte, vide = mutée, point = track de l'AUTO CHANNEL, track
  sélectionnée soulignée), remplacées 1,5 s par le dernier geste ou par
  une alerte (`pas de clock`, `TRANSFER OUVERT ?`). Ni tempo, ni quantize,
  ni swing : la DT2 affiche le tempo, les LED GRID et SWING disent si
  quantize et swing du Pi sont actifs. Frappe de pad : rien en live (les
  LED suffisent), `pad n vel v` en design ;
- bandeau droit : `mesure / longueur`, phrase, cap ; barre d'une case par
  mesure, séparée tous les 8, inversée dans les 4 dernières mesures ;
  dans les 2 dernières avant un cap, bandeau inversé avec `-2` / `-1` ;
- NOTE REPEAT (tenu, ou pad qui répète) : les 8 divisions remplacent les
  bandeaux, chacune sous son bouton d'écran, la choisie inversée ;
- bascule de mode proposée : écran droit entier ;
- design : cadre autour de l'écran gauche, menu dans les bandeaux depuis
  la 5.D (cf. ci-dessous) ;
- tonique et mode de la banque en live, titre et description 2 s au
  changement de banque : slice 6.B (cf. Projets) ;
- rafraîchi au plus toutes les 50 ms dans la boucle principale, envoyé
  seulement si l'image change ; moins d'1 ms la paire d'écrans sur le
  Mac. Si le Pi est trop lent, passer au fil de rendu dédié (slice 7).

**Revu le 2026-11-11 (v0.29.0), remplace les deux bandeaux ci-dessus** ;
les faders, le NOTE REPEAT, le compte à rebours et l'annonce de banque ne
changent pas :

```
écran gauche                              écran droit
[D03]  D-TRIBE  Bb Phrygian               [PHR 01] 10 / 32  -7 to 16    [MPC]
TR 1   ■ ▣ □ ■ ■ ■ ■ ■ ■ ■ □ ■ ■ ■ ■ ·                      > D04      143.0
                                          [████:████|██░░:░░░░|░░░░:░░░░|░░░░:░░░░]
```

- bandeau gauche, colonne « écran de la DT2 » : le pattern en noir sur
  blanc, puis `TR 12`, la track des faders, sans son code de la grille
  (`x2 3` : groupe SOLO de 2 tracks, la première étant la 3) ;
- à sa droite, la clé de la banque et sa tonalité (`D-TRIBE  Bb
  Phrygian`), remplacées 1,5 s par le dernier geste, 1 s par la frappe, ou
  par une alerte ; les mutes ne sont plus jamais masqués ;
- mutes sur toute la largeur restante, cases de 10 px ; elles comptent
  aussi les 16 doubles croches de la mesure : un carré intérieur, en
  inverse de sa case, marque celle qui joue (rien à l'arrêt), 7 × 6 px.
  Un fin pointillé vertical sépare les temps, entre les cases 4/5, 8/9 et
  12/13 (demandé le 2026-11-11, v0.31.0) ; les 4 groupes de cases
  s'écartent de 1 px pour lui laisser 3 px. Les cases plus grosses sur les
  temps, essayées en v0.30.5 et v0.30.6, ne se voyaient pas sur l'écran de
  la MK2. L'écran gauche est donc redessiné à chaque
  double croche, soit 60 / 165 / 4 = 91 ms à 165 BPM, environ 11 images
  par seconde ; essayé sur le Pi le 2026-11-11, sans retard depuis le
  cache du rendu (v0.30.2) ;
- bandeau droit : la phrase en noir sur blanc dans le coin gauche (`PHR
  01`, `PHR --` à l'arrêt), `mesure / longueur` en gros, les mesures avant
  le cap, dessous le pattern suivant (`> D04`) ou l'octave du clavier ;
- à droite, l'étiquette du mode (`MPC`, `KEYS`, `SOLO`, `MUTE`, `SELECT`),
  qui quitte l'écran gauche, et dessous le **tempo de la clock** (la
  décision « ni tempo » du 2026-11-09 est levée), lissé par régression sur
  les 96 derniers ticks, soit une mesure : 4 × 60 / 160 = 1,5 s à 160 BPM
  (`ClockTracker.bpm_smooth`) ; le placement des notes garde l'estimation
  sur une noire (`bpm`) ;
- barre de la phrase : en plus du trait tous les 8 mesures, un pointillé
  à chaque tour de pattern, fixé à 4 mesures (64 pas) ; les longueurs par
  pattern du front matter (`patterns:`) ne sont pas lues par le projet ;
- NOTE REPEAT : l'étiquette du mode descend sous les divisions de l'écran
  droit.

**Fait le 2026-11-09 (slice 5.D), remplace les deux maquettes design
ci-dessous** : les entrées du menu sous leurs boutons d'écran, comme les
divisions du repeat ; faders inchangés.

```
écran gauche (bordé)                          écran droit
[D] Chroma   T03 SD/CP   Q off   32 mes       D-TRIBE 152 (gras)
[██Db6 tierce mineure██████░░░░░░░░░░░]       Bb phrygien · Tribe
                                              6 / 32  cap 16 : -11  [██░░░░]
```

- **textes d'écran en anglais, sans accent** (décidé le 2026-11-09 : la
  police de Pillow n'a pas les accents) : degrés (`minor 3rd`, `2nd, out of
  scale`), gestes (`T03 selected`, `switch cancelled`), alertes (`no
  clock`, `TRANSFER OPEN?`), noms des dispositions (Drums, Chroma, Aeolian,
  Phrygian, Dorian, Harm. min, Phryg. dom, Min. penta), cap noté `-8 to
  32` ; la console et le code restent en français ;
- revu le 2026-11-09 : valeurs seules, sans libellé (`Q` et `bars` gardés,
  `off` et `32` seuls seraient muets) ; plus de `DESIGN` écrit, une icône
  `D` inversée au coin haut gauche (le cadre reste) ;
- entrée ouverte en vidéo inverse, avec la valeur en cours de choix ;
- sous le menu, 1 s après une frappe : la note en bémols, comme la
  doctrine (`Db6`, convention Elektron 60 = C5), et sa place depuis la
  tonique de la banque (`tierce mineure`, `seconde, hors gamme`), sur une
  barre de vélocité, texte inversé sur la partie pleine ; en rythmique,
  la track et son code ; sinon le dernier geste (1,5 s), une alerte ou les
  mutes ;
- écran droit : fiche de la banque (clé, tempo, tonique en bémols, mode,
  titre), `pas de projet` sans projet ; **pattern en cours en gros en haut
  à droite** (`D04`, demandé le 2026-11-09), la fiche rétrécit sa police
  pour lui laisser la place ; phrase en petit, sans compte à rebours en
  gros ;
- noms courts des dispositions pour tenir sous un bouton (Chroma, Min.
  harm., Penta min.).

**Design, écran gauche : ce qui part vers la DT2** (maquette d'origine)
```
╔DESIGN═ D-TRIBE ═ T10 acid ═ ch11 ═══════╗
║ pad 6 -> A#3 (70) vel 96   Grp H penta  ║
║ MIDI > CC74=87 ch11                     ║
║ clock 162.0 ■   Q off   mes 3 / 4       ║
╚═════════════════════════════════════════╝
```
- Le cadre et le bandeau `DESIGN` ne disparaissent jamais : un coup d'œil
  suffit à savoir dans quel mode on est.

**Design, écran droit : menu ou page de paramètres** (maquette d'origine)
```
 BANK  TRACK GAMME SLOTS QUANT PHRASE CANAL MON
  E     10   penta 33-48  off   32    11    ·
 [sous-page de l'entrée choisie, ou les 8 paramètres de la track]
```
- Les 8 boutons au-dessus des écrans choisissent l'entrée, l'encodeur
  maître règle la valeur, un appui valide.

- Format supposé (chat de cadrage) : 8 pages de 256 octets par écran, un
  octet = 8 pixels verticaux, environ 2 ko par écran envoyés en rapports HID
  d'environ 250 octets avec en-tête. **À vérifier contre cabl / maschine.rs
  en phase 0.**

### Encodeurs → DT2

**Deux pages, les mêmes pour toutes les tracks** (décidé le 2026-11-09,
remplace la page unique CUT RES ENV DEC LVL PAN DLY REV), définies dans
`config/default.yaml`, choisies par les flèches à côté des écrans, en
live comme en design. Numéros de l'annexe B du manuel DT2
(`refs/Digitakt-2-User-Manual_ENG_OS1.17_260930.pdf`, B.1-B.7). **Ordre
revu le 2026-11-09** (demande utilisateur), TYPE retiré, **puis le
2026-11-10** (demande utilisateur : grain et envois en page 1, filtre et
modulations en page 2) :

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| p1 | LVL 95 (niveau de track) | BR 54 (bit reduction) | OVER 57 (overdrive) | SRR 55 | DEL 84 (envoi delay) | REV 85 | CHO 12 (chorus) | TUNE 16 |
| p2 | LVL 95 | CUT 74 | RES 75 | ENV 77 | MW 1 (mod wheel) | BC 2 (breath) | PB (pitch bend) | FBK 24 (feedback du délai, global) |

- **FBK** (2026-11-11, à la place de `PAN 90`, inutilisé) : feedback du
  délai de la DT2 (SEND FX > DELAY > `FDBK`, annexe B.9 : CC 24). Réglage
  global, pas de track : l'encodeur est marqué `fx` et envoie sur
  `midi.fx_channel` (9, le `FX CONTROL CH` de la DT2), une seule valeur
  quelle que soit la track sélectionnée, envoyée une fois en groupe SOLO.
  Plafond `max: 125` sur les valeurs envoyées (au-delà le délai s'emballe).
  Tourné sur la DT2, il est appris sans changer la track sélectionnée.
  Console et bandeau : `FX FBK 90`. Le canal 9 est aussi celui de la
  track 9 : à vérifier à l'essai que le CC 24 y agit bien sur le délai.

- **Flèches** (2026-11-09) : `BROWSE_RIGHT` = page suivante,
  `BROWSE_LEFT` = précédente, **en boucle** ; LED des
  deux flèches atténuées, pleine pendant l'appui ; `page 2/2` dans le
  bandeau.
- Page des niveaux des 16 tracks : faite puis retirée le 2026-11-09 (pas retenue).

- TYPE (CC 76, knob G du filtre) retiré des pages le 2026-11-09 : le type
  sur la machine MULTI-MODE seulement, un autre paramètre ailleurs.
- MW et BC n'agissent que si le preset leur assigne jusqu'à 4
  paramètres (menus MODULATION WHEEL et BREATH CTRL du preset, manuel
  p. 39). **PB change toujours la hauteur** (corrigé le 2026-11-11, constat
  de l'utilisateur) : son étendue est PITCH BEND DEPTH, dans SOUND SETUP >
  TRACK (manuel p. 38), sans aucune assignation ; le menu PITCH BEND
  (p. 39) n'ajoute que jusqu'à 4 paramètres modulés en plus de la hauteur.
  PITCH BEND DEPTH à 0 : PB ne pilote que ces paramètres. PB part en message pitch bend (0-127 → -8192..8191,
  64 = centre). **PB seulement avec SHIFT tenu** (décidé le 2026-11-09 ;
  passé un temps sur MUTE le 2026-11-10, revenu à SHIFT le même jour,
  SHIFT lui est réservé) : sans SHIFT, l'encodeur ne fait rien
  (`PB: hold SHIFT`) ; au relâché de SHIFT, pitch
  bend remis au centre sur chaque track où il est parti (track
  sélectionnée ou groupe du perform), comme une molette à ressort.
- Jauge depuis le centre : PB, ENV, TUNE (`bipolar`). Valeurs gardées
  par track et par paramètre, quelle que soit la page ; un CC reçu de la
  DT2 est appris même si sa page n'est pas affichée.

- **Live** : CC sur le canal de la track sélectionnée (SELECT + pad),
  `TRACK n CHANNEL` = n. Une track répond sur son canal (vérifié le
  2026-11-09).
- **Design** : CC sur l'AUTO CHANNEL, donc vers la track active de la DT2 ;
  enregistrés en p-locks en LIVE REC (vérifié le 2026-11-09).
- **Valeurs connues, pas de vrai soft-takeover** (décidé le 2026-11-09,
  slice 5.A) : les encodeurs de la MK2 sont relatifs et la DT2 ne dit rien
  au changement de pattern, un rattrapage n'a donc rien à rattraper. Le Pi
  part de la dernière valeur connue, par track et par paramètre (64 si
  jamais vue). Il **écoute la DT2** : `ENCODER DEST` et `MUTE DEST` =
  `INT + EXT`, les boutons et mutes joués sur la machine mettent à jour
  ses valeurs. Une rotation de la MK2 = un CC, sans attente.
- **Constaté le 2026-11-09** : la DT2 envoie ses boutons sur l'AUTO
  CHANNEL (16), pas sur le canal de la track, et ne dit pas quelle track
  est active. Un CC reçu sur l'AUTO CHANNEL met donc à jour la track
  sélectionnée sur la MK2 (décidé : on tourne sur la DT2 la track
  sélectionnée sur la MK2). Un mute reçu sur ce canal est ignoré.
  **Remplacé le 2026-11-09** : c'était le réglage `OUTPUT CH` = AUTO CH
  de la DT2 (PORT CONFIG, manuel §14.4.2). Avec `OUTPUT CH` = TRACK CH,
  ses boutons sortent sur le canal de la track active (vérifié à l'écoute
  MIDI brute : tracks 4, 5, 6 sur leurs canaux, la 16 sur le canal 16) ;
  le Pi **sélectionne cette track sur la MK2** au premier bouton tourné
  (`T04 selected (DT2)`). [TRK] + trig seul n'envoie rien : la synchro
  attend un bouton. Vérifié aussi avec `TRIG KEY DEST` = `INT + EXT` :
  ni [TRK] + trig ni un trig seul n'envoient de message (écoute MIDI
  brute, 2026-11-09) ; pas d'autre moyen de connaître la track active. Un CC sur l'AUTO CHANNEL vient alors de la track 16 :
  suivie en design, valeur seulement apprise en live (la track 16 n'y est
  pas joignable). Les mutes ne changent pas la sélection.
  `midi.knobs_on_track_channel: false` rend l'ancien comportement.
- Mutes : la DT2 ne donne pas leur état, elle n'envoie que leurs
  changements. Au lancement, toutes les tracks sont supposées ouvertes
  jusqu'au premier mute joué (limite assumée, 2026-11-09).
- **Constaté le 2026-11-09** (écoute MIDI brute, mutes joués sur la DT2,
  `MUTE DEST` = `INT + EXT`) : la DT2 envoie un CC 94 **sur le canal de la
  track**, valeur **1 = muté, 0 = ouvert** (pas 127). Le Pi lisait
  « muté » à partir de 64 et ne voyait donc aucun mute : il lit désormais
  toute valeur non nulle comme muté. MUTE + pad envoie 127 pour muter et 0
  pour ouvrir (vérifié). Une première lecture inversée (0 = muté, erreur
  de manip) a été corrigée le même jour, après l'essai.
- PATTERN + pad : banque choisie par PATTERN + GROUP A-H (sans envoi,
  décidé le 2026-11-09) ou apprise du dernier PC reçu ; avant, `banque ?`.
  Le PC au Stop relevé en 7.E ne s'est pas reproduit : sur une quinzaine
  de Stop, aucun PC sans changement de pattern (à confirmer).
- Un changement de pattern (PC d'un autre pattern) recharge le kit de la
  DT2 : toutes les valeurs passent « hors prise », jauge en pointillé
  (c'était un `~` devant la valeur avant la 5.C). La première rotation
  repart de la dernière valeur connue (saut possible, assumé) et rend la
  jauge pleine.
- Rotation : 15 unités brutes de la MK2 par cran de CC
  (`encoders.raw_per_step`), restes cumulés. Course calée le 2026-11-11 sur
  celle d'un potard de la DT2, mesurée par l'utilisateur à environ 17 crans
  par quart de tour : un tour d'encodeur MK2 = 1024 unités brutes (10 bits),
  un quart de tour = 256, 256 / 17 = 15,06 ; 0 à 127 en 127 × 15 / 1024 =
  1,86 tour. Avant : 4 unités par cran (le pas minimal de la MK2), soit
  64 crans par quart de tour.
- Accélération (`encoders.accel`, 2026-11-11, demandée après un essai à
  4 unités par cran) : geste lent = course fine ci-dessus, geste rapide =
  course courte, `accel.raw_per_step` 4, soit 0 à 127 en 127 × 4 / 1024 =
  0,50 tour. Vitesse d'un encodeur = somme signée de ses rotations sur
  `window_ms` (40 ms), en unités brutes par seconde (1024 = un tour par
  seconde) ; sous `slow` (300) le pas reste lent, au-dessus de `fast`
  (1500) il est rapide, interpolation linéaire entre les deux. Une
  rotation isolée dans la fenêtre compte toujours comme lente. Vaut aussi
  pour le groupe SOLO ; les réglages de l'arpège (`arp.raw_per_choice`)
  gardent leur course fixe. Bloc `accel` absent : course fixe. Seuils de
  départ, à régler à l'essai : `mr-brain play --show-speed` affiche la
  vitesse de chaque geste, `--raw-per-step N` essaie une course fixe sans
  accélération.

### Affectation des contrôles

> **Jusqu'à la slice 6.** Depuis la slice 8 : une seule colonne, cf.
> « Mode unique et pads MPC » (PAD MODE = MPC ↔ clavier, GROUP = banque,
> PATTERN + pad partout, CONTROL non affecté).

Noms de la face avant MK2, tous décodés en HID le 2026-11-09 (slice 0, cf. Constats HID).

| Contrôle | Live | Design |
|---|---|---|
| Pad | joue la track n (rythmique) | joue la disposition choisie (chromatique par défaut) |
| SELECT + pad | sélectionne la track n pour les encodeurs | sélectionne la track n (canal) |
| MUTE + pad | mute / démute la track n | idem |
| PATTERN + pad | pattern n de la banque courante (PC) | sans effet, le pad joue (décidé le 2026-11-09) |
| PATTERN + GROUP n | banque n pour PATTERN + pad (sans envoi) ; GROUP tenus = banque | sans effet (GROUP seul = banque du design) |
| 8 encodeurs | les 8 faders de la track sélectionnée | les 8 faders de la track active (p-locks en LIVE REC) |
| Flèches à côté des écrans (BROWSE ◀ ▶) | page d'encodeurs précédente / suivante, en boucle | idem |
| Flèches de transport (◀ ▶, à côté de RESTART) | sans effet, LED éteintes | octave des pads −1 / +1, ±4 au plus, notes bornées à 0-127, remise à 0 par GROUP ; sans effet en rythmique ; LED pleine du côté décalé, `oct +1` sur l'écran droit (décidé le 2026-11-09) |
| NOTE REPEAT tenu + pad | répétition ; les 8 boutons au-dessus des écrans choisissent la division (1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T, 1/64) | idem |
| SHIFT + NOTE REPEAT | verrouillage du repeat | idem |
| GRID | quantize off → 1/16 → 1/8 | idem (off par défaut) |
| SWING + encodeur maître | swing 50-75 % | idem |
| SHIFT + PLAY | phrase remise à 1 à la prochaine mesure | idem |
| SHIFT + GROUP n | recale le compteur au début du bloc n | idem |
| GROUP A-H | LED du compteur 8 × 8 mesures | banque n : sa tonique, son mode et sa phrase colorent et calent les pads (décidé le 2026-11-09) |
| PAD MODE | — | cycle des dispositions |
| 8 boutons au-dessus des écrans | divisions du repeat (pendant NOTE REPEAT) | 1-4 : GAMME, TRACK, QUANT, PHRASE (5.D) ; divisions pendant NOTE REPEAT |
| Encodeur maître | sans effet (sauf avec SWING) | valeur de l'entrée de menu ; appui = valider |
| SHIFT + CONTROL (1 s) | changer de mode (refusé transport lancé) | changer de mode |
| SHIFT + BROWSE | sélection de projet (refusé transport lancé) | idem |
| SHIFT + ERASE (2 s) | extinction du Pi (service seulement) | idem |
| SHIFT + appui maître | menu des réglages, ouvert / fermé (slice 24) | idem |
| Autres (PLAY, REC, ERASE, RESTART, STEP, SAMPLING, ALL, AUTO WRITE, SCENE, NAVIGATE, DUPLICATE, SOLO, TEMPO, VOLUME, flèches du maître) | non affectés, LED éteintes | idem |

- **La DT2 reste maître du transport** : PLAY et REC de la MK2 n'envoient
  ni Start ni Stop.
- **En live, tout geste à risque passe par SHIFT.**
- **Un bouton non affecté a sa LED éteinte.**

### Compteur de phrases

- Mesure courante depuis le Start (96 ticks par mesure), longueur de phrase
  32 ou 64, réglable à l'encodeur ; intro de 16 possible.
- Les 4 dernières mesures d'une phrase en vidéo inverse ; compte à rebours
  `-2`, `-1` sur l'écran droit dans les 2 dernières.
- LED Group A-H : 8 × 8 = 64 mesures, un bouton de plus allumé toutes les
  8 mesures ; la dernière mesure avant un cap (16, 32, 64) clignote au temps.
- Un pad ou un bouton pulse sur le 1 de chaque mesure.
- Remise à zéro :
  - manuelle : SHIFT + PLAY → mesure 1 à la prochaine barre ;
  - automatique : Program Change reçu (DT2 `PRG CH SEND` = on) → mesure 1
    à la frontière suivante. En live, le même PC change aussi la banque
    courante et ses réglages (cf. Modes). Changement de pattern dans la
    même banque (D03 → D04) : remise à zéro aussi (décidé le 2026-11-09).
- Longueur de phrase par banque, lue dans le projet. `intro: 16` = première
  phrase de 16 mesures après le premier PC de la banque.
- Patterns de longueur non puissance de 2 : le compteur dérive, c'est
  assumé ; le bouton manuel corrige.
- **Précisé le 2026-11-09 (slice 4)** :
  - toute remise à zéro (SHIFT + PLAY, SHIFT + GROUP n, PC) s'applique à
    la barre suivante ; SHIFT + GROUP n donne à cette barre le numéro
    (n − 1) × 8 + 1, ignoré au-delà de la longueur de phrase ;
  - mesures avant le cap comptées avec la mesure en cours : `-1` pendant la
    dernière, donc `cap 32 : -6` à la mesure 27 (32 − 27 + 1 = 6) ;
  - PC reçu transport arrêté : ignoré (le Start remet à 1) ; Stop reçu
    avant la barre : la remise en attente est oubliée ;
  - la LED PLAY clignote au tempo (révisé le 2026-11-11 ; avant : pulse
    sur le 1 de chaque mesure) ;
  - transport lancé, les LED GROUP montrent le compteur ; arrêté, la
    disposition en design, rien en live, où GROUP seul est sans effet
    (slice 5.B, cf. Modes). Longueur de phrase dans `config/default.yaml`
    (`play.phrase`), par banque avec les projets (slice 6), comme `intro`.

## Réglages DT2 requis

Repris de `digitakt/kb/fiches/2-patterns/02-midi-config.md` :

- `USB CONFIG` = USB MIDI. En `USB AUDIO/MIDI`, `INT TO MAIN` = `AUTO`
  coupe la sortie principale et le casque dès que l'hôte ouvre le flux
  audio USB (constaté le 2026-11-09, cf.
  `digitakt/kb/fiches/5-midi/03-audio-routing-overbridge.md`) ;
- `INPUT FROM` et `OUTPUT TO` = USB ;
- `RECEIVE NOTES` et `RECEIVE CC/NRPN` = on ;
- `CLOCK SEND` et `TRANSPORT SEND` = on ;
- `PRG CH SEND` = on (suivi de contexte, reset du compteur) et
  `PRG CH RECEIVE` = on (PATTERN + pad), avec `PROGRAM CHG OUT CH` **et**
  `PROGRAM CHG IN CH` = `midi.program_channel` de `config/default.yaml`
  (10). Le canal d'entrée est réglé à part : resté sur `AUTO` (16), la DT2
  ignorait les PC du Pi (constaté le 2026-11-09) ;
- `OUTPUT CH` = TRACK CH : la MK2 suit la track active de la DT2 (2026-11-09) ;
- `ENCODER DEST` et `MUTE DEST` = `INT + EXT` : le Pi apprend les valeurs
  des boutons et les mutes joués sur la DT2 (décidé le 2026-11-09) ;
- `TRACK n CHANNEL` = n pour les 16 tracks (faders et mutes par track) ;
- `AUTO CHANNEL` = 16 (valeur `auto_channel` du projet). La track 16 n'est
  plus joignable par son canal : SELECT + pad 16 et MUTE + pad 16 sont
  désactivés (LED éteinte) ; le pad 16 la joue toujours (note 15) ;
- Transfer fermé.

## Phases

**Spec UX (2026-11-09)** : maquettes des écrans retenues en l'état, à
ajuster à l'usage ; formalisme du front matter validé avec la fiche de
banque (titre, description, tempo, tonique, mode).

Slices 0 à 6 faites le 2026-11-09 ; 8 (mode MPC, mode unique) codée, à essayer, avant la 7 (Pi). L'ordre suit le risque : le HID (phase 0)
conditionne tout le reste.

| Slice | Contenu | Critère de fin | Statut |
|---|---|---|---|
| 0 | **Spike HID sur Mac** : ouvrir la MK2 sans NI, lire pads, boutons, encodeurs ; allumer une LED ; afficher une mire sur chaque écran | une mire nette sur les deux écrans, tous les contrôles décodés et listés | fait 2026-11-09 : mire nette, 48 boutons, 16 pads, 9 encodeurs |
| 1 | **Relais pads → DT2** : dispositions A-H, couleurs, vélocité, sans horloge | la page A joue les tracks 1-16, les groupes changent de gamme, LED justes | fait 2026-11-09 : tracks 1-16 en A, gamme du groupe C jouée sur la track active (9) |
| 2 | **Horloge** : suivi, PLL, BPM, transport, détection Transfer ; banc de mesure de gigue | BPM juste à 0,1 près, gigue d'envoi mesurée et notée | fait 2026-11-09 : BPM à 0,1 près (145, 151), envoi 0,17 ms rms, pas de flam à l'oreille |
| 3 | **Quantize + note repeat + swing** | à 143 BPM, des frappes volontairement décalées tombent sur la grille de la DT2, à l'oreille et à l'enregistrement LIVE | fait 2026-11-09 : frappes avant le pas posées sur la grille ; frappes après le pas envoyées tout de suite (règle « nearest »), donc à quantizer par la DT2 en LIVE REC (critère précisé le 2026-11-09) |
| 4 | **Compteur de phrases** : mesure, phrase, LED Group, resets manuel et PC | compteur juste sur un set de 64 mesures avec deux changements de pattern | fait 2026-11-09 : PC C02 et C16 remettent à 1 sur la mesure du nouveau pattern, recalages manuels justes, LED GROUP et PLAY conformes |
| 5 | **Écrans, encodeurs, modes** : pages live et design, superpositions, CC, soft-takeover, bascule de mode verrouillée | lisible dans le noir d'un coup d'œil ; aucun saut de valeur à la reprise ; impossible de quitter le live par erreur transport lancé | en cours, découpée le 2026-11-09 : 5.A encodeurs, SELECT / MUTE / PATTERN + pad, faite et essayée sur la DT2 le 2026-11-09 ; 5.B modes et bascule, faite et essayée sur la MK2 le 2026-11-09 ; 5.C écrans live et superpositions, faite le 2026-11-09 et revue à l'essai ; 5.D design (banques solaris, GROUP = banque, menu à 4 entrées), faite et essayée sur la MK2 le 2026-11-09, octave aux flèches de transport (±4) essayée |
| 6 | **Projets** : front matter `mrbrain:` dans la doctrine solaris, `convert`, `projects/solaris.yaml`, écran de sélection, contexte suivi par Program Change | changer de pattern sur la DT2 change banque, gamme et phrase sur la MK2 | **faite, close le 2026-11-09** : 6.A front matter et `convert` ; 6.B contexte suivi par PC ; 6.C sélection de projet ; en plus, à l'essai : session par projet, mutes DT2 (1 = muté), design qui suit la banque de la DT2 et cale la disposition sur son mode, pattern en gros, GROUP choisi en blanc, pages d'encodeurs réordonnées et flèches en boucle. Noms de samples reportés (question 15). Reste à essayer : sélection de projet et reprise de session |
| 7 | **Portage Pi** (Pi 3 Model B, question 5) : image Trixie Lite 64 bits (Python 3.13 ; Bookworm n'a que 3.11), udev (hidraw), clone partiel + clé de déploiement, `git pull` au démarrage, service systemd, alimentation, arrêt propre, retour au commit précédent si échec | débrancher le Mac, allumer le Pi : projet présélectionné, jouable en moins de 30 s, sans réseau | en cours (2026-11-10) |
| 10 | **Aftertouch** : pression d'un pad tenu → aftertouch de canal de sa track, MPC et clavier, toujours actif | cf. « Slice 10 : aftertouch » | codée le 2026-11-11 (v0.30.0) ; seuils réglés sur mesure le 2026-11-11 (v0.30.3), à essayer avec un preset DT2 qui assigne l'aftertouch |
| 11 | **Arpégiateur** : mode `ARPG` sur PATTERN, clavier de `KEYS`, pads tenus arpégés sur l'horloge, menus contextuels (divisions, ordre, octaves, gate), maintien | cf. « Slice 11 : arpégiateur », critère de fin | codée le 2026-11-11 (v0.32.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 12 | **Motifs de l'arpège** : bibliothèque `arp.motifs` (16 pas : note, accent, silence, liée), choix par l'encodeur 4 `MOT` PATTERN tenu, motif calé sur la mesure, pas ordinaires atténués | cf. « Slice 12 : motifs de l'arpège », critère de fin | codée le 2026-11-11 (v0.34.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 13 | **Presets de l'arpège** : bibliothèque `arp.presets` (ordre, octaves, gate, division, motif), rappel par l'encodeur 5 `PRE` PATTERN tenu, `----` dès qu'un réglage s'en écarte | cf. « Slice 13 : presets de l'arpège », critère de fin | codée le 2026-11-11 (v0.35.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 14 | **Banque de 16 presets** : PATTERN tenu, pad n = rappel, SHIFT + pad n = sauvegarde des réglages courants ; `state/arp-presets.json`, commun aux projets ; la config remplit les emplacements non sauvés | cf. « Slice 14 », critère de fin | codée le 2026-11-11 (v0.36.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 15 | **Accords de l'arpège** : encodeur 6 `CHD` PATTERN tenu (`OFF`, `TRI`, `7TH`, `SUS2`, `SUS4`, `PWR`), un pad = un accord pris dans la gamme de la banque, gardé dans les presets | cf. « Slice 15 », critère de fin | codée le 2026-11-11 (v0.37.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 16 | **Progressions d'accords** : `arp.progressions` (suites de degrés), encodeur 7 `PRG` et encodeur 8 `BAR` (1/2 à 4 mesures par accord) PATTERN tenu, degrés comptés depuis le pad tenu, calées sur le transport, gardées dans les presets | cf. « Slice 16 », critère de fin | codée le 2026-11-11 (v0.38.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 17 | **Accord en cours à l'écran** : progression qui joue, bandeau gauche : ses degrés, celui en cours en vidéo inverse, nom de l'accord (`1 6 3 7  Gb`) | cf. « Slice 17 », critère de fin | codée le 2026-11-11 (v0.39.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 18 | **Ratchets** : pas `r` / `R` (note jouée 2 fois dans le pas) et `t` / `T` (3 fois) dans `arp.motifs`, motif `RATC` | cf. « Slice 18 », critère de fin | codée le 2026-11-11 (v0.40.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 19 | **Motifs de longueur libre** : 1 à 16 pas, en boucle depuis le départ du transport (polyrythmie contre la mesure), motifs `CINQ` et `DOUZ` | cf. « Slice 19 », critère de fin | codée le 2026-11-11 (v0.41.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 20 | **Pas probabilistes** : pas `?` dans `arp.motifs` (note jouée une fois sur deux, silence sinon), motif `HASA` | cf. « Slice 20 », critère de fin | codée le 2026-11-11 (v0.42.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 21 | **Renversements** : encodeur 5 `INV` PATTERN tenu, à la place de `PRE` (`OFF`, `1`, `2`, `FIX` = accords gardés dans l'octave au-dessus du pad), gardé dans les presets | cf. « Slice 21 », critère de fin | codée le 2026-11-11 (v0.43.0), essayée sur la DT2 et validée par l'utilisateur le 2026-11-11 |
| 22 | **Boucle de gestes** : REC de la MK2 enregistre dans le Pi pads, encodeurs, réglages de l'arpège et divisions sur 1, 2, 4 ou 8 mesures, rejoués en boucle par le moteur, overdub, annuler / rétablir geste par geste (SHIFT + pad 1 / pad 2), ERASE pour vider ; en mémoire | cf. « Slice 22 », critère de fin | cadrée le 2026-11-11, annulation arbitrée le 2026-11-12, codée le 2026-11-12 (v0.46.0), gestes REC / ERASE tels que proposés ; SHIFT + REC (couper sans vider) et étiquette clignotante ajoutés en v0.49.0 ; à essayer sur la MK2 et la DT2 (critère de fin, LIVE REC) |
| 23 | **Mode ACID V** : STEP bascule (bouton à changer, STEP pris par la slice 27 le 2026-12-07), page d'encodeurs ACID sur les VAL1-8 de la track MIDI (cutoff, résonance, env mod, decay, accent, drive, distorsion, FX1 d'Acid V), accent par vélocité fixe sur les `X`, slide `~` (notes chevauchées) dans les motifs | cf. « Slice 23 », critère de fin | cadrée le 2026-11-13, à coder après le commit de la slice 22 |
| 24 | **Menu des réglages** : SHIFT + appui maître, 6 rubriques aux boutons d'écran (`JEU`, `TOUCH`, `ENC`, `AFF`, `MIDI`, `SYS`), entrées aux encodeurs, `state/settings.json` synchronisé ; mode 2 joueurs, panique, profils de vélocité, écran de mesure, santé du Pi | cf. « Slice 24 », critère de fin | cadrée le 2026-11-13, à coder après la 23 (24.A à 24.D) |
| 25 | **Journal de session et rapport** : armé par REC à l'écran de sélection, journal des patterns, mutes (origine), CC, notes et gestes ; capture audio du main de la DT2 avec garde-fou disque ; `sessions pull` et rapport HTML sur le Mac | cf. « Slice 25 », critère de fin | 25.A journal codée le 2026-11-26 (v0.51.0), à essayer sur le Pi ; restent 25.B audio après vérification sur le Pi, 25.C rapport sans audio, 25.D rapport avec audio ; analyse précisée le 2026-11-26 |
| 26 | **Départ d'effet par track** : effet audio externe à la DT2, tracks envoyées choisies depuis la MK2 ; option A pan comme départ + Daisy Pod, option B routage USB par Overwitch sur le Pi | cf. « Slice 26 », critère de fin par option | cadrage ouvert le 2026-11-30, deux options, non arbitré ; bancs Overwitch du même jour dans « Constats Overwitch » ; rien à coder avant l'arbitrage |
| 27 | **Grille de pas, mode STEP** : STEP bascule, pads = 16 pas d'une mesure (gauche à droite, haut en bas), 1, 2 ou 4 mesures tenues et rejouées par le Pi, une grille par track, pad tenu + encodeur = valeur verrouillée sur le pas (CC des pages, MW, BC, PB, hauteur, longueur, vélocité) | cf. « Slice 27 », critère de fin | cadrée le 2026-12-07 (détail proposé à confirmer), à coder après les sondes des questions 24 et 25 |
| 28 | **Façade MK2 de miss-track** : sous-commande `mr-brain trackz`, la MK2 traduite en CC 16 à 30 sur le port MIDI virtuel `mr-brain trackz`, sans DT2 ni moteur ; la commande de la boîte depuis le Pi reste reportée | cf. « Slice 28 », critère de fin | codée le 2026-12-08 (v0.54.0), port vérifié en boucle locale, à essayer avec l'app `miss-track` ; écrans dessinés par l'app et affichés par mr-brain ajoutés le 2026-12-08 (v0.55.0), à essayer ; commande depuis le Pi reportée le 2026-12-08 |
| 29 | **Dessin des écrans hors de la boucle de jeu** : processus de dessin à part, instantané de l'affichage, banc `mr-brain bench` | cf. « Slice 29 », critère de fin | cadrée le 2026-12-09 d'après le banc sans matériel sur le Pi, à coder |
| 30 | **Séquenceur, mode ASEQ** : NAVIGATE bascule, les notes tenues de l'`ARPG` jouées par une séquence de 1 à 16 pas éditée aux pads, rythme et mélodie à longueurs séparées, capture et retour, banque de 16 séquences par projet, euclidien, hasard, accumulation, seconde voix déduite | cf. [SEQUENCEUR.md](SEQUENCEUR.md), critères de fin par tranche | cadrée le 2026-12-10, reprise le 2026-12-15 ; **30.A codée le 2026-12-24** (v0.58.0, 20 tests, 378 verts, à essayer dans la fenêtre de la slice 32) ; **30.B à 30.F codées le 2026-12-25** (v0.63.0, 420 verts, à essayer) ; **30.G codée le 2026-12-25** (v0.66.0, 469 verts, seconde voix d'un bloc, à essayer) ; 30.H et 30.I à coder |
| 31 | **Pression des doigts dans l'arpège** : en `ARPG`, la pression de chaque pad tenu agit sur sa note, gate allongé jusqu'à 100 % puis ratchet double et triple, par zones de pression ; réglage `arp.pressure` | cf. « Slice 31 », critère de fin | cadrée le 2026-12-22 (gate et ratchet arbitrés, zones et détail proposés à confirmer), à coder |
| 32 | **MK2 simulée, clock interne, sortie vers miss-tables** : `play --sim` (fenêtre : écrans, pads, boutons, LED, clavier du Mac), `play --synth` (clock interne à `--bpm`, notes et clock vers le port `miss-tables`), interface de surface tirée de la boucle de jeu | cf. « Slice 32 », critère de fin | cadrée le 2026-12-24 en 32.A à 32.C, propositions confirmées le même jour ; **codée le 2026-12-24** (v0.57.0, 23 tests, 358 verts), vérifiée sans écran sur un port de test, à essayer à la main avec l'app `miss-tables`, puis avec la MK2 et la DT2 |
| 33 | **Tracks 17 et 18** : les deux parties de `miss-tables` choisies par `SYN 1` (`ALL`) et `SYN 2` (`AUTO_WRITE`), deux ports de sortie (DT2 et synthé), clock relayée, MUTE + `SYN n` | cf. « Slice 33 », critère de fin | cadrée le 2026-12-25 en 33.A et 33.B, propositions principales confirmées le même jour ; **33.A et 33.B codées le 2026-12-25** (v0.64.0 et v0.65.0, 439 tests verts, à essayer avec l'app `miss-tables` : critère de fin non vérifié) ; avant la 30.G |
| 9 | **Perform et simplifications** : PATTERN retiré, LED GROUP = banque courante seule, perform par SOLO (pad n = track n, groupe par taps, PAD MODE en sort), PB sur SHIFT, mode toujours affiché, écrans du clavier = MPC | cf. « Slice 9 », critère de fin | codée le 2026-11-10 (v0.23.0 à v0.26.0), à essayer sur la MK2 et la DT2 |
| 8 | **Mode MPC et mode unique** : table `mpc` (kit en tranches sur T1, T3-T6), PAD MODE = MPC ↔ clavier, fusion live / design, une quantize, banque courante unique | cf. « Mode unique et pads MPC », critère de fin ; préalable : sonde LIVE REC (`scripts/dt2_mpc_probe.py`) | codée le 2026-11-09 (v0.21.0), à essayer sur la MK2 ; sonde LIVE REC à passer sur la DT2 |

Chaque slice livrée produit une entrée de `CHANGELOG.md` balisée `[N]` et
une version mineure dans `pyproject.toml`. Les deux fichiers sont créés à
la slice 0.

## Questions ouvertes

1. ~~Pilotes NI sur le Mac~~ : **tranché le 2026-11-09** (slice 0). hidapi
   ouvre la MK2 alors que NIHardwareAgent et NIHostIntegrationAgent
   tournent ; aucune autorisation macOS demandée. Seul prérequis constaté :
   la brancher en direct sur le Mac, pas sur un hub USB 2.0 non alimenté
   (elle n'y apparaît même pas en USB).
2. ~~« CC slot + note »~~ : **tranché le 2026-11-09**. L'annexe B donne
   CC 19 (slot) et CC 24 (banque de samples), mais le Preset Pool ne se
   pilote pas en MIDI (vérifié) et la track 16 garde son pool joué depuis
   la DT2. Pas de changement de sample par la MK2 dans le MVP.
3. **Quantize par pad** ou seulement globale ?
4. **Pression en note repeat** : vélocité seule, ou aussi un CC (filtre) ?
5. ~~**Modèle de Pi**~~ : **Raspberry Pi 3 Model B Rev 1.2**, retenu le
   2026-11-10 (déjà en main ; Pi 4 ou 5 envisagés avant). Trouvé sur le
   réseau en `pi@10.20.20.56` (clé SSH du Mac acceptée), sous Raspbian 8
   Jessie (Python 3.4) : reflashé en Raspberry Pi OS **Trixie** Lite
   64 bits à l'ouverture de la slice 7 (décidé le 2026-11-10 : Bookworm
   n'a que Python 3.11, le projet exige 3.12). Hôte `mk-brain.local`,
   utilisateur `pi`, SSH par clé seule, Ethernet + Wi-Fi maison. Restent à vérifier sur ce Pi : la
   MK2 sur l'alimentation par bus (USB 2.0 partagé avec l'Ethernet, sinon
   hub alimenté), le rendu des deux écrans et la gigue d'horloge
   (`mr-brain clock --bench-note`).
6. **Latence de bout en bout** pad → son : budget visé sous 5 ms hors
   quantize. À mesurer en phase 2.
7. ~~Numérotation des Program Change~~ : **vérifiée le 2026-11-09**
   (fiche `digitakt/kb/fiches/2-patterns/02-midi-config.md`). PC = banque × 16 + (pattern − 1),
   sur un seul canal. Transport lancé, le PC arrive 10 clocks avant la
   mesure du nouveau pattern : le Pi bascule le contexte et remet la phrase
   à 1 sur la mesure suivante, pas à la réception. Le PC qui accompagne un
   Stop ne change pas le contexte.
8. ~~CC reçus en LIVE REC~~ : **vérifié le 2026-11-09** (fiche
   `digitakt/kb/fiches/5-midi/01-cc-nrpn.md`). La DT2 les enregistre en p-locks, un par pas,
   qu'ils arrivent sur l'AUTO CHANNEL ou sur le canal de la track. En mode
   design, les encodeurs envoient donc sur l'AUTO CHANNEL, et la track
   active est visée sans régler de canal. ~~Reste à préciser : un pas
   sans trig reçoit-il un p-lock ?~~ Oui (constaté le 2026-11-30, CC 90
   de pan) : la DT2 y pose un trig de verrouillage qui porte le p-lock
   (cf. Constats pan).
9. ~~SHIFT + CONTROL~~ : **tranché le 2026-11-09** (slice 0). En HID brut,
   la combinaison remonte au Pi (SHIFT on, CONTROL on/off, SHIFT off) et la
   MK2 ne bascule pas en mode MIDI : la bascule de mode est conservée.
10. **Polyphonie d'une track audio DT2** : conditionne le mode accords.
11. ~~AUTO CHANNEL et canaux de track~~ : **vérifié le 2026-11-09** (fiche
    `digitakt/kb/fiches/2-patterns/02-midi-config.md`). Sur un canal partagé, l'AUTO CHANNEL
    l'emporte : notes et CC vont à la track active, la track de ce canal
    n'est plus joignable. AUTO CHANNEL = 16 (décidé le 2026-11-09) : seule
    la track 16, jouée depuis la DT2, perd ses faders et son mute en live.
13. **Notes 0-15 hors AUTO CHANNEL** : à l'essai de la slice 1, AUTO
    CHANNEL resté à 10, le groupe A (notes 0-15 sur le canal 16) a semblé
    jouer les tracks 1-16, alors que les notes 60+ allaient à la track 16.
    Les notes 0-15 déclenchent-elles les tracks sur n'importe quel canal de
    track ? À réécouter, sans enjeu tant que l'AUTO CHANNEL est à 16.
12. ~~Canal 16 au test du pool~~ : la track 16 répond bien sur le canal 16
    (vérifié le 2026-11-09).
14. **Luminosité des écrans** : la commande n'est pas connue (cabl :
    `//!\todo set backlight`). Écarté le 2026-11-09 : octets libres des
    rapports LED (`0x82`[31], `0x81`[56]) sans effet ; aucun feature report
    ne change quand on règle Display dans Maschine 2 ; le réglage n'est pas
    gardé par la MK2 à la réouverture. Pas de capture USB sur Mac Apple
    Silicon (SIP), et Maschine ne tourne pas sur le Pi : piste restante,
    capturer sur un PC Windows (Wireshark + USBPcap) en bougeant le
    curseur Display de Maschine 2. Ne pas sonder au hasard les rapports de
    sortie (`0xd0`-`0xdf` ressemblent à la flash : calibration, série).
    **Constat du 2026-11-11** : les écrans sont nettement plus lumineux
    sur le Pi que sur le Mac. Écarté le même jour : les agents NI (essai
    sur le Mac agents coupés, pas plus lumineux) et un réglage gardé par
    la MK2 (rapports `0xf0`, `0xf8`, `0xf9`, `0xd0`, `0xd1`, `0xd8`
    identiques octet pour octet sur le Pi et sur le Mac). Piste restante,
    non vérifiée : la tension fournie par le port USB (essayer la MK2 sur
    le Mac derrière un hub alimenté).
15. **Noms de samples à la frappe** (reporté le 2026-11-09, 6.C) : le
    lives JSON range les samples par banque sans track (288 sur 304), seuls
    les 16 du `0-KIT` ont une track, et le sample d'une track change d'un
    pattern à l'autre. Il faudrait une table banque × pattern × track →
    sample, tenue dans le JSON ou la doctrine, avant de l'afficher.
16. **Notes et CC sur le canal d'une track non active, en LIVE REC**
    (slice 8) : pour les notes, oui (vérifié le 2026-11-10, sonde
    `dt2_mpc_probe.py channels`, track 9 active : trigs sur T1, T3 et T5,
    rien sur la 9). Pour les CC, oui aussi : en SOLO, les tracks du
    groupe enregistrent toutes les mêmes p-locks (constaté par
    l'utilisateur à l'usage le 2026-11-11, sans sonde dédiée).
17. ~~**Note → tranche** avec `SLICE` = `NOTE`~~ (slice 8) : vérifié le
    2026-11-10 (sonde `dt2_mpc_probe.py slices --channel 5 --base 60`,
    grille de 6 tranches) : 60 joue la tranche 1, 61 la 2… ; au-delà, la
    note reboucle (66 et 67 rejouent les tranches 1 et 2). Le trig
    enregistré porte une NOTE (pas un lock SLICE) et rejoue sa tranche.
18. **Faders tactiles TouchOSC sur l'iPhone** (idée du 2026-11-13, en
    attente, non cadrée) : une interface tactile reçue par mr-brain, qui
    la traduit en CC vers la DT2. Elle **va contre deux décisions du
    2026-11-09** (« Front web, mobile ou non » et « Wi-Fi sur scène »,
    Périmètre) : à réviser si l'idée est retenue.
    - Liaison iPhone → Pi, à choisir : OSC en Wi-Fi avec le Pi en point
      d'accès, réseau fermé, option désactivée par défaut (piste
      préférée : démarrage et jeu sans réseau intacts) ; MIDI Bluetooth
      (sans Wi-Fi, mais support bluez sur le Pi **à vérifier**) ; partage
      de connexion de l'iPhone (le Pi dépend du téléphone).
    - Apport de mr-brain par rapport à TouchOSC branché seul : la track
      sélectionnée (`SOLO` / `DUO`, slice 24), les valeurs apprises de la
      DT2 renvoyées aux faders (pas de saut), la gamme, les presets
      d'arpège et la boucle de gestes pilotables.
    - Usage, à choisir : table de mixage (16 niveaux et mutes) ; gestes
      expressifs (XY cutoff / résonance, macros) ; copie des 8 encodeurs
      (doublon) ; interface du 2e joueur en `DUO`.

19. **Capture audio de la DT2 sur le Pi** (slice 25.B, à vérifier, Pi
    injoignable le 2026-11-26) : carte de capture visible par
    `arecord -l` en mode USB class-compliant ? charge CPU du Pi 3B et
    effet sur le lag des pads et la gigue d'envoi ? espace libre de la
    carte SD ?

20. **Mutes de pattern au changement de pattern** (slice 25.C, à
    vérifier sur la DT2) : la DT2 envoie-t-elle l'état des mutes
    enregistré avec le pattern quand elle le charge ? Sinon le journal
    ne connaît une track mutée qu'à partir de son premier mute joué.
    Constat du 2026-11-26 : un mute de pattern joué sort en CC 110
    (1 = muté, 0 = ouvert), noté au journal depuis la v0.51.1. Au
    chargement d'un pattern, la DT2 n'envoie rien : essai B16 → B01
    (l'un tout ouvert, l'autre avec la seule track 1 ouverte), deux
    Program Change reçus, aucun CC 110. Réponse : non. Le rapport 25.C
    ne peut pas lire dans le journal les mutes enregistrés d'un pattern ;
    il lui faut une autre source, à choisir au cadrage de 25.C.

21. **Liaison Pi → Daisy Pod** (slice 26, option A, à choisir) : MIDI
    série depuis les broches du Pi vers la prise TRS du Pod (petit
    montage à faire, prises du Pod à vérifier sur sa fiche) ; USB MIDI
    (un appareil de plus sur un bus déjà en sous-tension) ; ou la sortie
    DIN de la DT2, si elle peut émettre vers le Daisy des CC commandés
    par le Pi (à vérifier dans le manuel).

22. ~~**Le pan comme départ**~~ (slice 26, option A) : **vérifié le
    2026-11-30** sur la DT2 branchée au Mac (cf. Constats pan). CC 90 :
    0 = gauche, 127 = droite, loi à puissance constante ; le pan reçu
    reste dans le pattern en mémoire, sans retour au changement de
    pattern ; en LIVE REC il s'écrit en trigs de verrouillage. Reste
    ouvert : l'effet audible de ces verrouillages à la relecture (non
    retrouvé à la mesure, valeurs écrites non relevées).

23. **Fiabilité du Pi 3B avec Overwitch** (slice 26, option B) : les
    plantages du 2026-11-30 viennent-ils de l'alimentation, de la carte
    SD ou du pilote USB ? À reprendre avec l'alimentation officielle et
    la carte neuve, journal persistant activé (cf. Constats Overwitch).

24. **Retour à la valeur de la track en LIVE REC** (slice 27, à sonder
    sur la DT2) : après un pas verrouillé, le Pi renvoie la valeur de la
    track au pas suivant. Ce CC écrit-il un trig de verrouillage sur ce
    pas (attendu d'après la question 8) ? S'entend-il à la relecture, et
    encombre-t-il le pattern au point de gêner l'édition sur la machine ?

25. **Ce que la DT2 garde du MIDI reçu en LIVE REC** (slice 27, à sonder) :
    la longueur de la note (écart note on / note off), la molette, le
    breath, le pitch bend et l'aftertouch, pas par pas ?
26. **Liaison MIDI Pi → miss-track** (slice 28) : sortie série des
    broches du Pi ou interface USB MIDI, isolée par optocoupleur côté
    boîte. Reportée avec la commande depuis le Pi (slice 28). Cf. question 11 de
    [[miss-track/SPEC]].

## Constats HID (slice 0, 2026-11-09)

Formats de cabl confirmés sur la MK2 (`src/mr_brain/hid_mk2.py` en garde
le détail) :

- **USB** : `17cc:1140`, interface HID 2, page d'usage vendeur `0xff01`.
- **Écrans** : 256 × 64, octets horizontaux, bit fort à gauche, 8 tranches
  `E0|écran` de 256 octets ; pas de séquence d'init, image nette.
- **LED** : rapports 0x80 (pads RGB), 0x81 (groupes RGB + transport),
  0x82 (boutons) ; valeur 255 = pleine luminosité, couleurs justes ;
  balayage une à une : chaque LED de bouton, de groupe et de pad à sa place.
- **Pads** : rapport 0x20 en continu (environ 755 par seconde au repos :
  2266 en 3 s, 2266 / 3 ≈ 755), 16 pressions sur 12 bits, deux relevés
  par rapport. Index 0 = pad 13 (en haut à gauche), index 12 = pad 1.
  Frappe légère vers 240, appuis francs 1000-2500 sur 4095 ; seuil 200.
- **Boutons** : rapport 0x01 envoyé seulement sur changement, 48 boutons
  nommés comme dans cabl, sauf `Main` = appui sur l'encodeur maître, renommé
  `MASTER_PUSH`.
- **Encodeurs** : 8 compteurs absolus sur 10 bits qui bouclent à 1024,
  pas minimal remonté de 4 (zone morte du matériel), jusqu'à 70 par rapport
  en rotation rapide ; maître sur 4 bits, 1 par cran.
- **Sur le Pi (2026-11-11, Pi 3 Model B, Trixie)** : la MK2 n'émet jamais
  le rapport 0x01 par interruption, avec le backend libusb comme avec
  hidraw (0 rapport en 60 s, presque tous les boutons pressés) ; les pads
  arrivent à 500 rapports par seconde (1015 en 2 s) contre 755 sur le Mac.
  L'état 0x01 se lit en revanche par GET_REPORT (0,09 ms par appel, suit
  boutons et encodeurs en direct) : `Mk2Device` l'interroge après chaque
  lecture, sous Linux seulement. Avec libusb, le rapport de pads de
  65 octets arrive coupé en 64 + 1 (d'où des rapports d'un octet `f0`) :
  backend hidraw imposé sous Linux. Cause non établie (hypothèse : le flux
  de pads écrase le rapport de boutons en attente, le Pi relevant
  l'interruption moins vite que le Mac).

## Constat DT2 (slice 1, 2026-11-09)

- L'AUTO CHANNEL de la DT2 était resté à 10 (réglage 7.D) : les notes du
  Pi sur le canal 16 jouaient la track 16 au lieu de la track active.
  Réglé à 16, la gamme joue sur la track active. Premier point à vérifier
  si les pads visent la mauvaise track.

## Constats horloge (slice 2, 2026-11-09, Mac)

`mr-brain clock --bench-note 3` : note de la track 4 envoyée à chaque
noire sur la droite de régression, DT2 à 151 BPM, 2 minutes.

| Mesure | Résultat |
|---|---|
| BPM lu | 145,0 / 145,1 puis 151,0 / 151,1 ; recalé en une seconde après un changement |
| Arrivée des ticks vs prévision | 0,22 à 0,38 ms rms, p99 0,44 ms ; rares pics isolés (max 12,8 ms, un tick) |
| Envoi vs cible | moyenne +0,13 ms, 0,17 ms rms, p99 0,72 ms, max 1,47 ms, 464 envois, aucun abandon |
| Durée de `send()` vers la DT2 | 0,06 ms en moyenne, p99 0,22 ms |
| Oreille | perc du Pi pile avec le kick de la DT2, pas de flam |

- Premier banc à 1,8 ms rms et +1,3 ms de retard : macOS réveille tard les
  longues attentes (jusqu'à 3,6 ms). Corrigé par des attentes découpées en
  tranches de 2 ms et 2 ms d'attente active avant la cible.
- L'attente active doit céder le GIL (`time.sleep(0)`) : sinon le callback
  MIDI horodate en retard et la gigue d'arrivée triple (0,63 ms rms).
- Cible SPEC (0,3 ms) tenue en rms, pas au p99 (0,72 ms) : sans effet
  audible ; à remesurer sur le Pi (slice 7).

## Constats quantize (slice 3, 2026-11-09)

`mr-brain play` affiche pour chaque frappe sa position et la décision
(`frappe 287.2 -> pas 288 (-15 ms) retardé`).

- Frappes avant le pas (−15 à −44 ms) : retardées, enregistrées sur la
  grille par la DT2.
- Frappes visées « juste avant le temps », écoute au casque de la DT2 :
  mesurées de +12 à +38 ms après le pas, et enregistrées après le temps
  par la DT2 aussi. Le Pi et la DT2 concordent ; le retard est celui du
  jeu, pas de la chaîne.

## Constats compteur de phrases (slice 4, 2026-11-09)

`mr-brain play`, DT2 avec `PRG CH SEND` activé :

| Évènement (position à la réception) | Effet |
|---|---|
| `PC C02` à 8.4.3 | mesure 1 à la barre 9 |
| `PC C16` à 24.4.3 | mesure 1 à la barre 25 |
| SHIFT + GROUP C à 14.1.3 | mesure 17 à la barre 15 |

- Le PC arrive à 8.4.3, soit 756 ticks (7 × 96 + 3 × 24 + 2 × 6) ; la
  barre 9 commence à 768, soit 12 ticks plus tard. La position affichée
  est arrondie au pas : le PC arrive bien autour de 10 clocks avant la
  mesure, comme constaté en 7.E.
- SHIFT + PLAY ne recale que la MK2 : la DT2 reste maître du transport,
  c'est voulu.
- Appuis de recalage souvent frappés sur le 1 (12.1.1, 9.1.3, 6.1.2,
  23.1.1) : appliqués une mesure plus tard. Tolérance sur le premier
  temps proposée, **à trancher**.

## Essai du 2026-12-29 : arbitrages et idées consignées (DT2 en USB sur le Mac, MK2, app `miss-tables`)

Premier essai des patchs par pattern (slice 39) avec la MK2. Ce qui a
été corrigé le jour même est en v0.89.1 (`CHANGELOG.md`).

**Arbitré le 2026-12-29** (réponses de l'utilisateur) :

- **Messages du mode synthé incrustés sur les écrans de l'app.** En mode
  synthé la MK2 montre les écrans de `miss-tables` : `A12 SAVED` et les
  autres messages du rangement ne sortaient que dans la console. Ils
  sont incrustés 1,5 s en haut de l'écran gauche, par `mr-brain`, plutôt
  que de rendre un instant les deux écrans à `mr-brain`.
- **Vider l'arpège : ERASE bref, en deux temps.** Des notes dans
  l'arpège : ERASE les vide (`ARP CLEAR`), maintien et config gardés ;
  sans note, il fait comme avant (boucle de gestes en `ARPG`, séquence à
  plat en `ASEQ`). Écartés : ERASE tenu + NOTE REPEAT, ERASE tenu +
  PATTERN.
- **Pads de l'arpège éteints, allumés quand leur note joue.** Un niveau
  intermédiaire (0,45 de la couleur) ne se lisait pas sur la MK2. Le pad
  allumé est celui de la note entendue (accord, progression), pas celui
  qu'on tient.

**Demandé et codé le même jour**, sans arbitrage particulier : sur la
page des macros, le pattern de la DT2, `SAVED` ou `UNSAVED` par partie,
la partie visée en vidéo inverse, un témoin des notes reçues.

**Idées consignées, à cadrer** (notées telles quelles, la lecture qui
suit chaque note est à confirmer) :

- « dble click sur SCENE peut amener aux FX » : un double appui sur
  SCENE ouvrirait les pages d'effets de l'app (aujourd'hui touche X du
  Mac ; SHIFT + bouton 8 prévu, slice 26 de `miss-tables`).
- « les potards vont trop vite au max » : l'accélération des encodeurs
  va trop loin à vitesse maximale (`encoders.accel.fast` ;
  `play --show-speed` pour mesurer).
- Gain par effet : côté `miss-tables`, voir son `ARBITRAGES.md`.

**Constats :**

- La pression (aftertouch) jouée sur une track MIDI n'est pas
  enregistrée par la DT2 en LIVE REC ; les accords le sont. Cohérent
  avec la sonde A de la slice 34 (la DT2 ne renvoie pas la pression de
  canal). Piste non essayée : envoyer la pression en CC assigné à un
  `VAL` de la track, que la DT2 renvoie ; reste à sonder si elle
  l'enregistre en verrous en LIVE REC.
- Le rangement et le rappel des patchs par pattern « ont l'air de
  marcher » (F01, G15, G16 rangés) ; le plan d'essai du manuel n'a pas
  été déroulé.
- L'app ne lit que l'horloge et le Start (pas Stop ni Continue) : lu
  dans `miss-tables/host/Player.cpp`, pas essayé.

## Constat rendu des écrans (slice 7, 2026-11-11, Pi 3B)

Symptôme : pads en retard sur le Pi depuis la v0.29.0. Mesure : `render.left`
35,8 ms et `render.right` 43,5 ms, soit environ 80 ms toutes les 50 ms dans
la boucle qui lit les pads ; l'essentiel dans FreeType (tracé et mesure des
textes) et le rechargement de la police à chaque texte. L'aftertouch n'y
était pour rien (au plus un message par canal toutes les 10 ms). Correctif
v0.30.2 : polices et tracés en cache (`render._CachedFont`), 1,8 + 2,2 ms,
pixels identiques. Non mesuré : le temps d'écriture HID d'une trame d'écran.

## Slice 41 : AUTO WRITE tenu, viser la cible d'un LFO de l'app (arbitrée et codée le 2026-12-30, v0.90.0, jamais essayée)

Exemple : mode synthé, bouton d'écran 7 jusqu'à la page `LFO1`, AUTO
WRITE tenu, bouton d'écran 4 (`FILTER`), encodeur de `FREQ` tourné : le
LFO 1 vise la fréquence du filtre, la page `LFO1` revient.

Le geste est cadré dans `miss-tables/ARBITRAGES.md` (« Slice 32 »,
32.B), qui fait foi : « `DEST` tenue, le premier encodeur tourné sur
n'importe quelle page devient la cible ».

- **Constat** : la MK2 n'a pas d'encodeurs sensibles au toucher, son
  rapport HID ne porte que leur position (`hid_mk2.py`). « `DEST`
  tenue » demande un bouton.
- **Arbitré le 2026-12-30** : AUTO WRITE tenu, bouton libre jusque-là.
- **Codé** : CC 109 du canal 16, 127 à l'appui et 0 au relâché
  (`remote.aim`), précédé du CC 102 de la partie visée, comme BROWSE.
  `mr-brain` ne sait pas quelle page l'app montre : c'est l'app qui
  arme ou non. Les encodeurs partent comme d'habitude, l'app en fait
  la cible. LED faible en mode synthé, pleine bouton tenu.
- **Hors du mode synthé** : rien, `AIM: no synth` à l'écran.
- **À confirmer** : rien ne dit sur l'écran de la MK2 qu'une case a été
  refusée (la mention `DEST ?` de l'app reste au bandeau des écrans
  relayés).

## Slice 43 : REC en mode `SEQ`, enregistrement en direct dans la séquence (cadrée le 2026-12-31, geste arbitré, propositions 1 à 7 confirmées le même jour ; 43.A codée, v0.100.0, essayée le 2026-12-31 : « le mode REC est ok »)

Exemple : mode `SEQ`, track 13, la séquence tourne. REC : LED pleine,
`REC SEQ` à l'écran, les pads sont le clavier de la track. Une ligne
jouée sur une mesure, pads tenus et pressés. REC : les pads
redeviennent les pas, les trigs de la ligne y sont, avec leur durée
et leur pression.

Le modèle, le calage, la courbe de pression et le swing sont cadrés
dans `miss-tables/ARBITRAGES.md` (« Slice 34 »), qui fait foi.

- **Arbitré le 2026-12-31** : REC en mode `SEQ` arme l'enregistrement
  dans la séquence de la track ; hors du mode `SEQ`, REC reste la
  boucle de gestes.

**Propositions, à confirmer :**

1. **Le clavier de REC** est celui de NAVIGATE tenu en `SEQ` (gamme,
   octave, tonique de la banque) ; NAVIGATE n'a plus d'effet tant que
   REC est armé.
2. **Les notes sonnent comme en `KEYS`** (synthé pour les tracks 13 et
   14, DT2 pour les autres) et partent en plus vers l'app par les
   messages `7D 1D` (frappe), `7D 1E` (pression), `7D 1F` (relâché).
3. **Quantize de la MK2** (GRID) : sans effet sur ce qui s'écrit ;
   l'app cale au pas. La note entendue suit GRID comme d'habitude.
4. **Pression** : envoyée dès la fin de la fenêtre de vélocité, au
   plus un message par tic d'horloge et par pad ; la règle des 250 ms
   des pads de pas ne joue pas ici.
5. **Swing** : la valeur de SWING + encodeur maître part vers l'app à
   chaque changement et à l'entrée en `SEQ`.
6. **Sortie de REC** : REC, ou tout changement de mode ; les pads
   tenus sont relâchés (`7D 1F`) avant.
7. **Écrans et LED** : LED REC pleine armée, faible en `SEQ` sans
   REC ; écran droit `REC SEQ` et le pas en lecture ; SELECT + pad
   change de track sans quitter REC.

**Tranches :**

| Tranche | Contenu | État |
|---|---|---|
| 43.A | REC en `SEQ`, clavier, messages `7D 1D` et `7D 1F` ; pression `7D 1E` | codée le 2026-12-31, v0.100.0, essayée ; pression codée en v0.104.0, jamais essayée |
| 43.B | swing envoyé à l'app (`7D 21`) | codée le 2026-12-31, v0.104.0, jamais essayée |
| 43.D | REC tenu = clavier d'essai, l'enregistrement s'arme au relâché | codée le 2026-12-31, v0.104.0, jamais essayée |
| 43.C | manuel `19b-seq` et plan d'essai | section « Enregistrer en jouant » écrite avec la 43.A ; à compléter (pression, swing) |

**43.A, codée le 2026-12-31.** Précisions, à confirmer :

- La note part vers l'app à la fin de la fenêtre de vélocité, comme
  la note entendue ; l'app la date à sa réception.
- En `SEQ`, REC n'arme plus la boucle de gestes. SHIFT + REC et REC +
  bouton d'écran la règlent encore (non revus).
- REC armé avec des pads de pas tenus : ils sont relâchés d'abord.
- NAVIGATE tenu reste le clavier, REC armé ou non ; un pad de pas ne
  peut plus être tenu REC armé, donc plus d'accord écrit par
  NAVIGATE tant que REC est armé.
- Transport arrêté : REC s'arme quand même, les notes sonnent, l'app
  n'écrit rien.

**43.D, demandée et codée le 2026-12-31** (« REC tenu permet de
s'entraîner et REC lâché active vraiment les recording »). Exemple :
REC tenu, une ligne cherchée au clavier, rien ne s'écrit ; REC
relâché, la même ligne rejouée s'écrit. Précisions, à confirmer :

- REC tenu : `REC SEQ try`, LED pleine. Une note encore tenue au
  relâché de REC n'est pas écrite ; seules les suivantes le sont.
- REC appuyé alors qu'il est armé : l'écriture cesse dès l'appui (les
  notes tenues sont dites relâchées), le clavier reste tant que REC
  est tenu, le relâché rend les pas.
- SHIFT + REC et REC + bouton d'écran (boucle de gestes) : inchangés,
  et un REC qui a réglé la longueur de la boucle n'arme rien.

**Pression et swing, codés le 2026-12-31 (v0.104.0).** Précisions, à
confirmer :

- Pression (proposition 4) : à l'échelle de l'aftertouch (`threshold`
  à `full_scale`), envoyée quand elle change, au plus une fois par tic
  d'horloge et par pad ; sans clock, une fois toutes les 20 ms.
- Swing (proposition 5) : envoyé à chaque changement et à l'entrée en
  `SEQ`, pas au lancement (l'app part à 50 %).

## Essai du 2026-12-31 (REC en `SEQ`) : demandes consignées, cadrées le même jour en slices 44 à 47

Retour de l'utilisateur après l'essai de la 43.A : « le mode REC est
ok ». Cinq demandes, notées telles quelles ; les précisions de
l'utilisateur et le cadrage sont dans la section suivante.

1. **Décaler la séquence** : en `SEQ`, SHIFT + les flèches du
   transport (`<` et `>`) décalent la séquence d'un pas.
2. **TEMPO et SWING hors DT2** : TEMPO règle le tempo, avec un léger
   métronome tant qu'il est actif ; « pareil pour le swing », quand la
   DT2 n'est pas l'horloge.
3. **NAVIGATE choisit aussi un accord** : les prochains trigs posés
   portent l'accord joué au clavier, pas une seule note.
4. **Constat** : pad de pas tenu sur `SRC` (verrou), « on ne peut pas
   accéder aux sous-menus ». Cause non trouvée à la lecture du code :
   le geste exact est à préciser.
5. **BROWSE + encodeur maître** change de patch « dans n'importe
   quel » mode (aujourd'hui BROWSE répond `BROWSE: no synth` hors
   d'une track du synthé).


## Slices 44 à 47 : décalage d'une page, TEMPO et métronome, accord par NAVIGATE, BROWSE partout (cadrées le 2026-12-31, réponses de l'utilisateur reprises ; codées le même jour sur demande, v0.101.0 à v0.104.0, propositions et écarts à confirmer, jamais essayées)

Les pendants côté app sont les slices 35 et 36 de `miss-tables`
(`miss-tables/ARBITRAGES.md`).

### Slice 44 : décaler la page d'une séquence

Exemple : `SEQ`, track 5, page A, trigs aux pas 1, 5, 9 et 13. SHIFT +
flèche `>` du transport : les trigs passent aux pas 2, 6, 10 et 14.
Encore quinze fois : ils sont revenus à leur place.

- **Arbitré** : le décalage tourne en boucle, sur la page affichée.

Propositions :

1. SHIFT + flèche `<` ou `>` du transport, en `SEQ` : la page affichée
   de la track choisie tourne d'un pas. Sans SHIFT, les flèches
   restent l'octave du clavier.
2. Le pas entier se déplace : notes, vélocité, durée, pression,
   condition, micro-décalage, retrig, verrous.
3. Sur la dernière page d'une séquence qui ne la remplit pas (20 pas :
   4 pas en page B), seuls les pas dans la longueur tournent.
4. Écran : `SHIFT A >` ou `SHIFT A <`. Message vers l'app : slice 35.

**44, codée (v0.101.0).** Le message part même si l'app ne rend pas la
page ; rien d'autre à signaler.

### Slice 45 : TEMPO, métronome, swing quand `mr-brain` tient l'horloge

Exemple : `mr-brain` lancé sans DT2 (horloge interne), 143 BPM. TEMPO :
la LED s'allume, un clic léger sonne à chaque temps dans le synthé.
Encodeur maître de 5 crans : 148 BPM, le clic suit. TEMPO : le clic se
tait, l'encodeur maître retrouve son rôle.

- **Arbitré** : TEMPO est un appui qui verrouille jusqu'au suivant ;
  le métronome sonne dans le synthé de l'app ; pas de métronome pour
  le swing.

Propositions :

1. TEMPO n'agit que si `mr-brain` tient l'horloge (lancé seul,
   `InternalClock`). DT2 maître : `TEMPO: DT2 clock`, rien d'autre.
2. TEMPO verrouillé : l'encodeur maître règle le tempo, 1 BPM par
   cran, 0,1 avec SHIFT, de 60 à 200 BPM. Écran : `TEMPO 148.0`.
3. Le métronome : un clic par temps, plus fort sur le premier temps de
   la mesure, tant que TEMPO est verrouillé et que l'horloge tourne.
   Produit par l'app (slice 36), hors des deux parties.
4. Le tempo réglé vaut pour la session ; il n'est pas écrit dans le
   projet.
5. Swing : le geste ne change pas (SWING tenu + encodeur maître ;
   bref : page `TIME`). Sa valeur part vers l'app, qui l'applique à
   ses séquences (43.B, 34.C de `miss-tables`), que la DT2 soit
   maître ou non.

**Arbitré le 2026-12-31** : SWING reste un bouton tenu, il ne
verrouille pas.

**45, codée (v0.104.0).** Écarts et précisions, à confirmer :

- Le tempo change au top suivant (`InternalClock.set_bpm`).
- TEMPO verrouillé prend l'encodeur maître dans tous les modes ; la
  sélection de projet, la transition `miss-track`, BROWSE tenu et
  SWING tenu passent devant lui.
- Le métronome n'est dit à l'app qu'à l'appui de TEMPO : une app
  relancée TEMPO verrouillé reste muette jusqu'au prochain appui.
- Rien à l'écran de l'app ; `TEMPO 148.0` sur la ligne de contrôle.

### Slice 46 : NAVIGATE choisit aussi un accord

Exemple : `SEQ`, track 13. NAVIGATE tenu, trois pads tenus ensemble
(do, mi bémol, sol), relâchés, NAVIGATE relâché. Un pad de pas
frappé : le trig porte les trois notes.

- **Arbitré** : oui, les notes tenues ensemble sous NAVIGATE
  deviennent l'accord des prochains trigs.

Propositions :

1. L'accord est fait des notes tenues en même temps, 4 au plus (les
   suivantes sonnent sans y entrer). Tous les pads relâchés, la
   prochaine note frappée commence un nouvel accord ou une note seule.
2. Un accord par track, gardé pour la session, comme la dernière note
   jouée aujourd'hui.
3. Rien à changer dans l'app : le trig est posé avec la première note
   (`7D 07`), les autres s'ajoutent par le message d'accord (`7D 1B`).
4. Écran : `SEQ CHORD 3` (le nombre de notes).
5. Pad de pas tenu + NAVIGATE + clavier (40.H) : inchangé.

**46, codée (v0.102.0).** Écarts et précisions, à confirmer :

- L'accord se forme en `SEQ` seulement, NAVIGATE tenu, sans pad de pas
  tenu. Une note jouée ailleurs sur la track (mode `KEYS`, REC) le
  remplace par cette note seule, comme la dernière note jouée.
- « Tenues en même temps » : une note entre dans l'accord si un autre
  pad du clavier est encore tenu quand elle part.

### Slice 47 : BROWSE et l'encodeur maître dans tous les modes

Exemple : mode `KEYS`, track 5. BROWSE tenu : la liste des patchs de
la dernière partie visée s'ouvre sur les écrans. Encodeur maître : le
patch change. BROWSE relâché : la liste se ferme, le patch reste.

- **Arbitré** : hors d'une track du synthé, BROWSE vise la dernière
  partie visée.

Propositions :

1. Dernière partie visée : celle du dernier geste adressé au synthé
   (mode synthé, track 13 ou 14 en `SEQ`, BROWSE) ; rien encore : la
   partie 1.
2. BROWSE tenu rend les écrans à l'app dans tous les modes, comme en
   mode synthé ; relâché, ils reviennent au mode en cours.
3. `BROWSE: no synth` ne reste que si l'app ne répond pas.

**47, codée (v0.103.0).** Écarts et précisions, à confirmer :

- L'app « répond » si elle a dit ses patchs depuis moins de 3 s
  (message `7D 06`, redit chaque seconde) ; sinon `BROWSE: no synth`.
- En `SEQ` sur une track du synthé, BROWSE vise la partie de la track.
- Les encodeurs 1 à 8 gardent leur rôle du mode en cours, BROWSE tenu.
- ERASE et l'appui de l'encodeur maître, BROWSE tenu (39.B), valent
  aussi hors du mode synthé.

### Demande du 2026-12-31 : UNDO (consignée, à cadrer)

« Je voudrais aussi pouvoir faire un UNDO. » Rien de codé : ce que
l'UNDO annule n'est pas dit. Aujourd'hui seule la boucle de gestes en
a un (SHIFT + pad 1 / pad 2). Question posée à l'utilisateur :
annule-t-il la dernière retouche d'une séquence `SEQ` (trig posé,
prise de REC, décalage, effacement), et par quel geste ?

### Constat : pages de `SRC` inaccessibles en `SEQ` (non corrigé)

Précision de l'utilisateur : aucun pad tenu, flèches de page. En
`SEQ`, zone `SRC` ouverte sur une track du synthé (pour y poser un
verrou), les flèches de page n'ouvrent pas les autres pages de `SRC`.

- À la lecture : `mr-brain` envoie bien le pas de page (CC 104) quand
  une zone est ouverte, et l'app le lit (`Facade::stepPage`). La
  cause n'est pas trouvée.
- À faire en premier : reproduire avec le journal de session, pour
  voir si le CC part et ce que l'app affiche.

**Instruit le 2026-12-31, à la lecture et par les tests (pas de journal
de session sur le Mac, rien reproduit sur la machine) :**

- La chaîne est juste des deux côtés. `mr-brain` : zone ouverte en
  `SEQ`, la flèche envoie CC 104 (`engine._button`, couvert par
  `test_seq_screen_buttons_open_the_synth_zones_in_elektron_order`).
  App : CC 104 donne `Facade::stepPage`, qui parcourt les pages du
  module affiché, les écrans suivent.
- Seul cas trouvé où les flèches ne font rien : un patch sans modèle
  de source. `SRC` n'a alors qu'une page (`MDL`, `PIT`, `LVL`,
  `icon::buildSourcePages`). C'est le cas de 166 patchs sur 229 de
  `patches/` (229 - 63 qui portent `source.model`). Les autres pages
  viennent avec un modèle : encodeur 1 (`MDL`).
- `MIXER`, second module de la zone, s'ouvre par un nouvel appui sur
  le bouton `SRC`, pas par les flèches.
- Cause probable, non établie : à confirmer avec le nom du patch
  essayé. Rien de corrigé.

## Constats pan (slice 26 option A, 2026-11-30, DT2 sur le Mac)

DT2 en `USB AUDIO/MIDI` sur le Mac, pattern de test, track 1 seule,
envois d'effets à zéro, capture du main USB, CC 90 envoyé sur le
canal 1. Niveaux RMS sur 2,7 s, répétables à 0,2 dB près.

| CC 90 | Gauche | Droite | Somme L + R |
|---|---|---|---|
| 0 | -16,4 dB | -55,1 dB | -16,4 dB |
| 16 | -16,6 | -30,2 | -15,0 |
| 32 | -17,2 | -24,6 | -14,2 |
| 48 | -18,2 | -21,7 | -13,9 |
| 64 | -19,1 | -19,2 | -13,2 |
| 80 | -21,4 | -18,0 | -13,6 |
| 96 | -24,7 | -17,3 | -14,3 |
| 112 | -30,6 | -16,6 | -15,1 |
| 127 | -60,8 | -16,6 | -16,6 |

- **Loi à puissance constante** : -2,7 dB par côté au centre
  (-16,4 → -19,1), somme L + R à +3,2 dB au centre (-13,2 contre -16,4).
- **Dosage du départ** par rapport au plein envoi (-16,6 dB) : CC 16 =
  -13,6 dB, CC 32 = -8,0 dB, CC 64 = -2,6 dB.
- **Fuite d'une track à fond à gauche dans le côté droit** : -55,1 dB,
  soit 38,7 dB sous le sec, non corrélée au signal. Le son de test
  n'était pas parfaitement mono (corrélation L / R de 0,95 au centre).
- **Persistance** : pan mis à 127 par CC, changement de pattern puis
  retour : toujours à droite (-61,0 dB à gauche, -16,5 dB à droite).
- **LIVE REC** : 8 s d'alternance 127 / 0 (un message par seconde)
  envoyées enregistrement armé. Relevé sur la DT2 par l'utilisateur : la
  track porte 4 trigs et 4 trigs de verrouillage avec p-lock de pan.
  À la relecture, capture de 12 s sans envoi : pan resté au centre à
  5 dB près, aucun saut franc ; les valeurs des p-locks n'ont pas été
  relevées, l'écart avec l'écriture constatée n'est pas expliqué.
- Écart non expliqué : centre remesuré à -20,1 dB par côté après le
  changement de pattern, contre -19,2 dB avant.

## Constats Overwitch (2026-11-30, Pi 3B, DT2 en Overbridge)

Bancs de la slice 26, option B. Overwitch 2.3 compilé dans
`~/bench/overwitch` sur le Pi (non installé dans le système), JACK en
backend `dummy`, sans DAC et sans moteur d'effets.

- **La source ne peut pas être le main** : le main USB contient les
  entrées audio dès que leur monitoring est ouvert (gain mesuré
  +17,7 dB), d'où une boucle. Les tracks séparées ne les contiennent
  pas.
- **Carte des 42 canaux reçus** : main 1-2, track n sur 2n+1 / 2n+2
  (3 à 34), delay 35-36, reverb 37-38, chorus 39-40, entrées 41-42.
  **8 canaux vers la DT2** : main, delay, reverb, chorus (ports JACK
  `Digitakt II:Main L Input`, etc.).
- **Rééchantillonnage** : `-q 4` ou `-q 3`, environ 24 % d'un cœur,
  0 xrun aux périodes 256 et 1024. La qualité par défaut (2) dépasse
  100 % d'un cœur et produit des xruns : inutilisable sur le 3B.
- **Cohabitation** : avec mr-brain actif (environ 40 % d'un cœur),
  horloge MIDI de la DT2 toujours reçue, service stable, 10 cycles
  démarrage / arrêt sans casse. Banc propre de 5 min en réception seule
  sans xrun ni erreur (noyau 6.12.75).
- **Retour USB** : un signal envoyé sur `Main L / R Input` sort sur la
  sortie analogique de la DT2 (entendu par l'utilisateur). Latence non
  mesurée : le main USB était au zéro numérique pendant l'essai.
- **Plantages** : trois Oops noyau dans la journée, dans trois
  sous-systèmes sans rapport (kernfs à la libération USB, déchargement
  de module, libération de mémoire), puis `Input/output error` sur le
  système de fichiers racine. `Undervoltage detected` à chaque
  démarrage (chargeur de téléphone et câble micro-USB séparé). Une ligne
  `dwc_otg: ... trimming xfer length` à chaque premier lancement
  d'Overwitch. Cause non départagée.
- **DT2 bloquée après un plantage du Pi** : au lancement suivant,
  `LIBUSB_TRANSFER_TIMED_OUT` en continu à l'envoi et silence en
  réception, quels que soient le pilote et le noyau ; seul un
  extinction / rallumage de la DT2 rétablit. L'essai du pilote `dwc2`
  du même jour a été fait dans cet état : il ne prouve rien.
- **Éteindre la DT2 après un passage d'Overwitch fige le Pi** (ping
  présent, plus de session SSH), sous les noyaux 6.18.60 et 6.12.75.
- **Pièges de banc** : changer la période JACK à chaud fait planter
  Overwitch ; l'Ethernet du 3B passe par l'USB, tout essai de pilote ou
  de noyau demande une garde de retour arrière qui se désactive
  elle-même ; contrôler le contenu des canaux, pas seulement les xruns,
  et ne rien renvoyer vers la DT2 sans l'avoir contrôlé.

## Constats track MIDI de la DT2 (slice 34, 2026-12-28, DT2 en USB sur le Mac)

Pattern G16 à 120 BPM, track 13 en machine MIDI, `CHAN` 13, `VAL1` sur
le CC 70 à 20, trigs aux pas 1, 5, 9, 13, verrou de `VAL1` à 100 sur le
pas 5. `PROGRAM CHG OUT CH` à 16. Sondes hors dépôt (scripts jetables),
transport lancé.

- **Sonde A, notes reçues sur le canal de la track** : renvoyées par la
  sortie USB, en 0,8 à 1,2 ms aller-retour. Note off renvoyée en note
  on de vélocité 0. Un accord de deux notes revient note par note.
- **Sonde A, le reste** : un CC assigné à un `VAL` (CC 70) revient, en
  12 ms, et devient la valeur de base de la track (elle est réémise au
  trig suivant). Un CC non assigné (74), la molette (CC 1), le pitch
  bend et la pression de canal ne reviennent pas.
- **Sonde B, Program Change** : émis en USB sur le canal 16, numéro =
  banque x 16 + pattern - 1 (G16 = 6 x 16 + 15 = 111, G14 = 109). Il
  part 0,23 s avant le changement, aux quatre changements relevés :
  0,23 s x 48 tops par seconde = 11 tops avant la barre. Il part à ce
  moment, pas à la sélection du pattern.
- **Sonde C, verrou de CC** : la valeur verrouillée part avec la note
  du pas 5 (CC 70 = 100), la valeur de la track revient avec la note du
  pas 9 (CC 70 = 20). Rien aux pas 13 et 1 : le CC n'est émis que
  lorsqu'il change. Il est réémis une fois au premier trig après un
  changement de pattern.
- **Gate** : note off 0,12 s après la note on, soit un pas à 120 BPM
  (60 / 120 / 4 = 0,125 s).
- **Sonde D, entrée externe et compresseur** : la page de routage du
  compresseur propose `IN L/R` (lu sur la machine par l'utilisateur).
  L'entrée externe peut donc passer par le compresseur. Le pompage par
  le kick n'a pas été écouté.
- Pas relevé : la position exacte en tops depuis le Start (le transport
  tournait déjà au début de l'écoute).

## Références

- `cabl` (shaduzlabs, C++) : pilotage HID des contrôleurs NI, Canvas pour
  les écrans MK2.
- `maschine.rs` (Rust) : implémentation HID de la MK2 sous Linux.
- Le format des rapports HID se vérifie sur ces deux sources en phase 0,
  sans se fier au chat de cadrage.
- EZBOT, « This Arpeggiator Technique Is YOUR Sequencer » (Digitone,
  2022), <https://www.youtube.com/watch?v=26xQvmHsAbg> : source de la
  slice 30, avec le manuel de l'OXI One MKII (cf.
  [SEQUENCEUR.md](SEQUENCEUR.md)).
- Manuel Digitakt II OS 1.17 : §10.2.3, §10.2.4, §14.4, §14.8.1, annexe MIDI
  (CC).
- Vault music : `digitakt/kb/fiches/5-midi/06-controleur-maschine.md`,
  `digitakt/kb/fiches/2-patterns/02-midi-config.md`, `scripts/dt2_midi.py`, `SPEC.md` 7.D et 7.E.
