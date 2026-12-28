---
tags: [technique, digitakt, live, sampling, 909]
source: "Ableton Live 12 — Drum Rack « 909 Core Kit » (Core Library)"
updated: 2026-11-07
status: draft
---

# Chaîne 909 : tout le kit dans un sample de 16 slices

Décision du 2026-11-07. Le 909 Core Kit de Live n'est pas une zone où passer du
temps : on l'exporte en un seul fichier, on le bricole sur le DT2.

## Pourquoi un seul sample

- Un slot au lieu de 16, chargé une fois depuis le +Drive, référencé par
  plusieurs tracks (3, 4, 5, 6).
- Un seul fichier à ré-exporter si le traitement change dans Live.
- La machine **Slice** avec 16 tranches égales retrouve chaque hit sans réglage.
- Ce que ça ne libère pas : les tracks. Une track = une voix ; deux sons
  simultanés demandent deux tracks, même depuis le même fichier.

## Ordre des tranches (par famille, dans l'ordre des tracks)

| Tranches | Contenu | Track DT2 | Slice par défaut |
|---|---|---|---|
| 1-3 | clap, snare, rimshot | 3 | clap |
| 4-6 | tom bas, medium, haut | 4 | tom medium |
| 7-8 | CH, OH | 5 | (charley maison) ; OH en p-lock |
| 9-10 | crash, ride | 6 | crash |
| 11-16 | kick 909, cowbell, clave, … | réserve | — |

Ranger par famille sert deux choses : le potard Slice d'une track ne se promène
que dans sa zone, et un LFO sur Slice à faible profondeur balaye juste les toms
ou juste CH / OH sans sauter sur un crash.

## Rendu dans Live

1. Drum Rack 909 Core Kit sur une track MIDI, clip de 16 mesures, une note par
   mesure (C1 → D#2, un pad par mesure, dans l'ordre du tableau), même
   vélocité, même longueur. Laisser du silence après chaque hit : une queue
   qui déborde salit la tranche suivante.
2. Traitement avant export plutôt qu'après pour les hats (Saturator léger,
   passe-bas 10 kHz) ; clap et cymbales bruts, le filtre de track DT2 fera le
   placement.
3. Export (Cmd+Shift+R) : Rendered Track → la piste, Render Length = 16 mesures
   (c'est une durée, pas une fin), **Normalize off**, mono, WAV 48 kHz 16 bit,
   No Dither. Nom court (`909_CHAIN.wav`), dossier hors projet Live.
4. Transfer → +Drive, puis slot projet ; sur chaque track : machine Slice,
   Slices = 16, Slice par défaut selon le tableau.

## Usage sur les tracks

- **5 hats** : charley maison en croches, OH 909 p-locké (Slice + AMP decay
  long) sur quelques contretemps. Une seule voix : l'OH coupe la croche
  suivante, c'est le « tss-tk » du 909 ; si la croche doit ressortir,
  raccourcir le decay de l'OH par p-lock plutôt qu'ouvrir une track.
- **6 cymbales** : crash par conditions (FILL, 1:4), ride en p-lock ; un crash
  qui coupe un ride est musicalement normal.
- **3 et 4** : p-lock Slice pour les variantes ; sur la 4, p-lock Tune aussi,
  c'est la seule famille jouée mélodiquement.
- Si un clap doit coexister avec un OH, charger le même fichier sur une
  seconde track (il ne compte qu'une fois en mémoire).

#technique #digitakt #live #909
