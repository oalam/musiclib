---
tags: [digitakt, kb]
theme: Configuration MIDI (canaux, sync, import des .mid)
lot: 2
ordre: 7
manuel: "§10.2.3, §14.4 (p43, 77-79)"
os: "1.17"
statut: draft
---

# Configuration MIDI : canaux, sync, import des `.mid`

**En une phrase** : régler d'où la DT2 écoute (USB / DIN), sur quels canaux,
et qui mène l'horloge, pour rejouer les `.mid` des banks générées depuis le
Mac et les enregistrer dans les patterns.

## Gestes rapides

| Réglage | Chemin |
|---|---|
| Horloge et transport | `[SETTINGS]` > MIDI CONFIG > SYNC |
| Entrée / sortie (USB, DIN) | MIDI CONFIG > PORT CONFIG > `INPUT FROM` / `OUTPUT TO` |
| Jouer la DT2 depuis l'extérieur | PORT CONFIG > `RECEIVE NOTES` |
| Canal de chaque track | MIDI CONFIG > CHANNELS > `TRACK 1-16 CHANNEL` |
| Canal qui pilote la track active | CHANNELS > `AUTO CHANNEL` |

## Pas à pas : enregistrer un `.mid` de bank

1. USB entre Mac et DT2. PORT CONFIG : `INPUT FROM` = USB (ou MIDI+USB),
   `RECEIVE NOTES` = on.
2. SYNC : `CLOCK RECEIVE` et `TRANSPORT RECEIVE` = on si le Mac mène le
   tempo (lecteur MIDI ou DAW réglé au BPM de la bank).
3. Méthode sûre, **une track à la fois** : sélectionner la track
   (`[TRK] + [TRIG n]`), router la piste `n` du `.mid` sur l'**AUTO
   CHANNEL**, `[RECORD] + [PLAY]`, lancer la lecture côté Mac.
4. Vérifier en GRID, recaler si besoin (cf. [[01-enregistrement-quantize]]),
   sauver.

Depuis le front (7.E) : panneau « Envoyer à la DT2 » de la vue bank. Il
faut en plus `OUTPUT TO` = USB, `CLOCK SEND` et `TRANSPORT SEND` = on : la
DT2 mène, le Mac attend son Start et envoie la track sur l'AUTO CHANNEL,
calée sur l'horloge, un passage. CLI équivalente : `python dt2_midi.py`.

## En live techno

- Les `.mid` générés mettent la track `n` sur le canal `n` (doctrine §7) et
  les drums sur la note 60. Le manuel ne dit pas que la DT2 **enregistre**
  les notes reçues sur les canaux de track : il décrit l'enregistrement
  externe via l'AUTO CHANNEL vers la track active. **Vérifié le 2026-11-10**
  (sonde `scripts/dt2_mpc_probe.py channels`, track 9 active) : en LIVE
  RECORDING, les notes reçues sur les canaux 1, 3 et 5 s'écrivent sur T1, T3
  et T5, rien sur la track active. Les CC sur une track non active restent à
  vérifier.
- *À vérifier* aussi : quelle note joue un sample à sa hauteur d'origine
  sur une track audio (60 supposé par `digitakt.py`).
- Jouer et enregistrer depuis un contrôleur (Maschine MK2, tout USB via le
  Mac) : [[06-controleur-maschine]].
- `PRG CH RECEIVE` permet de changer de pattern depuis l'extérieur (program
  change), utile plus tard pour piloter la chaîne d'une bank.

## Vérifié sur la machine (2026-10-07, envoi depuis le front)

- Start / Stop et clocks reçus par USB (24 ppqn exacts : 48 clocks/s à
  120 BPM, gigue ±1 ms) ; la DT2 envoie ses clocks **en continu**, même à
  l'arrêt.
- AUTO CHANNEL : les notes jouent et s'enregistrent sur la track active.
- LIVE RECORDING avec quantize : 13 trigs sur 13 au bon pas, sur 64 pas
  (4 pages), premier temps compris.
- Sans quantize : latence négligeable ; un trig décalé d'un cran une fois,
  pas au second essai (gigue ponctuelle). Quantize conseillée.
- L'enregistrement ne remplace que les pas joués : partir d'une track vide.
- NOTE : la note 60 s'enregistre `C5` = hauteur d'origine du sample
  (convention Elektron, 60 = C5, §8.5) ; une basse arrive à la bonne hauteur.
- PREROLL : la DT2 envoie un Start au début du décompte **et** un second au
  vrai départ (96 clocks plus tard pour 1 mesure). Envoi depuis le front :
  `PREROLL = 0` (un Start reçu en cours d'envoi le relance au pas 0, ce qui
  ne couvre que les patterns plus longs que le décompte).
- `AUTO CHANNEL` du front = la valeur réglée sur la DT2, pas le numéro de
  track : c'est la track **active** qui reçoit.

## Vérifié sur la machine (2026-11-09, Program Change envoyés)

- `PRG CH SEND` = on : à chaque changement de pattern, la DT2 envoie un
  Program Change numéroté `banque × 16 + (pattern − 1)`, sur un seul canal
  (canal 10 ici, mido `channel=9`). Relevé : A01 = 0, A02 = 1, A16 = 15,
  B01 = 16, C05 = 2 × 16 + 4 = 36 ; les 8 banques tiennent dans 0-127.
- Transport lancé, le PC part **10 clocks avant** la mesure où le nouveau
  pattern démarre (5 relevés, écarts de 384 clocks = 4 mesures entre
  changements en file) : environ 170 ms d'avance à 145 BPM (10 × 60 / 145 /
  24 = 0,172 s). Le récepteur a le temps de se préparer avant la barre.
- Transport arrêté : PC envoyé tout de suite au changement de pattern. Un
  Stop s'accompagne aussi d'un PC du pattern actif.
- Usage : suivi de contexte par [[mr-brain/SPEC|mr-brain]].
- Réception : `PROGRAM CHG IN CH` se règle à part de `PROGRAM CHG OUT CH`
  (manuel §14.4.2). Resté sur `AUTO`, la DT2 ignorait les PC envoyés sur
  le canal 10 ; réglé à 10, PATTERN + pad de la MK2 change de pattern et
  de banque (vérifié le 2026-11-09). PC 0-127 = A01-H16 (manuel §8.4).
- PC au Stop : non reproduit le 2026-11-09 (une quinzaine de Stop sans PC
  hors changement de pattern), à confirmer.

## Vérifié sur la machine (2026-11-09) : AUTO CHANNEL partagé avec une track

- `AUTO CHANNEL` = 10 et `TRACK 10 CHANNEL` = 10, track 1 active : les
  notes et les CC reçus sur le canal 10 vont à la **track active** (kick),
  jamais à la track 10. L'AUTO CHANNEL l'emporte, et la track qui partage
  son canal n'est plus joignable par ce canal.
- `TRACK 16 CHANNEL` = 16 : une note reçue sur le canal 16 joue la
  track 16, quelle que soit la track active.
- Pour piloter chaque track par son canal (faders, mutes), l'AUTO CHANNEL
  doit tomber sur le canal d'une track qu'on accepte de ne plus piloter
  ainsi.

## Pièges

- **Fermer Transfer** pendant un envoi depuis le Mac : son dialogue sysex
  avec la DT2 fait perdre la moitié des clocks USB (constaté le 2026-10-07 :
  58 BPM lus pour 120 affichés, 48 clocks/s exacts une fois Transfer
  fermé). Overbridge Engine ne gêne pas.
- `OUTPUT TO` = MIDI+USB bride la vitesse USB : USB seul pour les gros
  transferts.
- Les canaux de track (CHANNELS) servent aux **paramètres** ; les notes d'une
  track MIDI partent sur le `CHAN` de sa page SRC.
- Horloge reçue + horloge envoyée sur le même câble = boucle : n'activer
  qu'un sens.

## À essayer (5 min)

Exporter `p01.mid` d'une bank, router la piste du kick sur l'AUTO CHANNEL,
enregistrer en LIVE sur la track 1. Puis tester l'envoi des 16 canaux d'un
coup et noter le résultat ici (passer `statut` à `vérifié`).

Source : manuel DT2 OS 1.17, §10.2.3, §14.4.

## Vidéos

Repérées par les chapitres YouTube (non visionnées en entier) ; la fiche fait foi pour l'OS 1.17.

- [Optoproductions — Digitakt 2 MIDI Setup](https://youtu.be/noEAqTsXL8M) (vidéo entière) · DT2, 2024
- [EZBOT — The Elektron MIDI Syncing Guide](https://youtu.be/i69tj48vfxM?t=173) : « What is Auto Channel? » (2:53) · Elektron, générique, 2023
- [Synthackers — Mastering Recording Modes](https://youtu.be/VOXnpUoH_nQ?t=1070) : « Using an External Keyboard » (17:50) · DT2, 2024
- [loopop — DIGITAKT II vs OG Digitakt, detailed tutorial](https://youtu.be/nepWmWsq84g?t=1330) : « MIDI learn » (22:10) · DT2, 2024
