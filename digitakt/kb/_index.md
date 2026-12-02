---
tags: [digitakt, kb, index]
manuel: "refs/Digitakt-2-User-Manual_ENG_OS1.17_260930.pdf"
os: "1.17"
updated: 2026-10-07
---
ok
# Base de connaissance Digitakt II

Fiches courtes et pratiques, rédigées depuis le manuel (OS 1.17), dans l'ordre
de **préparation d'un set** : du projet vide au set prêt à jouer. Les
conventions (grille des 16 tracks, banks, mutes, FX) restent dans
[[../doctrine]] ; les fiches disent *comment le faire sur la machine*.

Format d'une fiche : frontmatter (`theme`, `lot`, `ordre`, `manuel`, `os`, `statut`),
puis *En une phrase*, *Gestes rapides*, *Pas à pas*, *En live techno*,
*Pièges*, *À essayer (5 min)*, puis *Vidéos* (tutos YouTube horodatés au
chapitre, repérés par les chapitres, modèle DT1 / DT2 précisé). `statut: draft` passe à `vérifié` une fois
testé sur la machine.

Rangement (2026-12-01) : les fiches sont sous `fiches/`, un dossier par lot
(`1-cadre/`, `2-patterns/`, `3-sons-transitions/`, `4-set-live/`,
`5-midi/`), préfixées à deux chiffres dans l'ordre du champ `ordre`, qui
est aussi celui de création. Une nouvelle fiche prend le numéro suivant de
son dossier ; le préfixe fait partie du nom (`[[05-lfo]]`). Ce fichier
reste le hub du groupe, à la racine de la KB.

Recherche : panneau `/` du front ou `python scripts/kb.py search "..."`.

**Théorie** : les notes de KT (transmission) sur la construction rythmique
et harmonique, style par style, vivent dans [[theorie/_index]] (SPEC
§ 7.M). Elles donnent le *pourquoi* et le vocabulaire ; les fiches ci-dessous
gardent le *comment* sur la machine.

**Tutos** : les sessions vidéo complètes décortiquées trick par trick
(track, instrument, pas, chapitre horodaté), les astuces Elektronauts par
famille et les recettes maison à vérifier vivent dans [[tutos/_index]].

## Parcours dans l'ordre (Dataview)

Fiches rédigées, triées par lot puis par `ordre` (le numéro des tableaux
ci-dessous). Vue dynamique dans Obsidian (plugin Dataview) ; les tableaux
statiques plus bas restent la liste de référence, thèmes à rédiger compris.

```dataview
TABLE WITHOUT ID ordre AS "#", file.link AS "Fiche", lot AS "Lot", statut AS "Statut"
FROM "digitakt/kb"
WHERE ordre
SORT lot ASC, ordre ASC
```

Pour ne voir que ce qui reste à tester sur la machine : ajouter
`AND statut = "draft"` à la ligne `WHERE`.

## Lot 1 — Poser le cadre du projet

| # | Fiche | Manuel | Statut |
|---|---|---|---|
| 1 | [[01-projet-sauvegarde]] | §6.9, §14.1, §14.3 | draft |
| 2 | [[02-presets-kits-pool]] | §5, §9 | draft |
| 3 | [[03-copier-coller]] | §6.4, §10.1, §17 | draft |
| 4 | [[04-page-setup]] | §10.7 | draft |
| 5 | [[05-tempo-metronome]] | §7.3 | draft |

## Lot 2 — Remplir les patterns depuis les banks générées

| # | Fiche | Manuel | Statut |
|---|---|---|---|
| 6 | [[01-enregistrement-quantize]] | §10.2, §10.6 | draft |
| 7 | [[02-midi-config]] | §14.4 | draft (import multi-canal à vérifier) |
| 8 | [[03-parameter-preset-locks]] | §10.8 | draft |
| 9 | [[04-microtiming-retrigs]] | §10.4, §10.5, §11.3 | draft |
| 10 | [[05-euclidien]] | §10.3 | draft |
| 26 | [[06-keyboard-gammes]] | §8.5.1, §8.5.2, §14.7.6, annexe D | draft |
| 29 | [[07-polymetrie]] | §10.7, §10.3 | draft |

## Lot 3 — Sons et transitions

| # | Fiche | Manuel | Statut |
|---|---|---|---|
| 11 | [[01-sampling-resampling]] | §13 | draft |
| 12 | [[02-machines-src]] | annexe A.2 | draft |
| 13 | [[03-amp-overdrive-bitreduction]] | §11.7, §11.8 | draft |
| 14 | [[04-filtres]] | §11.5, §11.6, A.3 | draft |
| 15 | [[05-lfo]] | §11.9-11.11, annexe C | draft |
| 16 | [[06-send-fx-compresseur]] | §12 | draft |
| 17 | [[07-mixer-setup]] | §6.2.2, §9.8, §12.6-12.9 | draft |
| 18 | [[08-fill-conditions]] | §10.7.3, §10.8.4 | draft |
| 28 | [[09-rumble-grave]] | §11.5-11.8, §12.3, §12.5, §13 | draft |
| 30 | [[10-slice-breaks]] | A.2.5, A.2.6, §8.5.4 | draft |
| 31 | [[11-kick-mental-vst]] | §13.1.1, §13.6.7, A.2.1 | draft |
| 34 | [[12-preset-pool]] | §8.5.4, §9.1, §9.3.4, §9.8.2, §10.8.2 | draft |
| 36 | [[13-oneshots-synthe]] | §8.4, §9.1, §13.1, A.2.1, A.2.3 | draft |
| 37 | [[14-presets-substance]] | §9, §14.4 | draft |

## Lot 4 — Structurer le set, puis le jouer

| # | Fiche | Manuel | Statut |
|---|---|---|---|
| 19 | [[01-song-mode]] | §10.9 | draft |
| 20 | [[02-patterns-chaines]] | §10.1, §10.7 | draft |
| 21 | [[03-mutes]] | §8.5.3 | draft |
| 22 | [[04-perform-kit-temp-save]] | §10.10, §10.8.6 | draft |
| 27 | [[05-live-looping]] | §13.1, §13.2, A.2.3 | draft |

## Lot 5 — MIDI et intégration

| # | Fiche | Manuel | Statut |
|---|---|---|---|
| 23 | [[01-cc-nrpn]] | annexe B, §14.4.2-14.4.3 | draft (numéros à tester) |
| 24 | [[02-tracks-midi]] | §5.3.2, §16.3, A.2.7 | draft |
| 25 | [[03-audio-routing-overbridge]] | §6.6, §14.6, §14.8.1 | draft |
| 32 | [[04-overbridge-live-vst]] | §6.6, §13.1.1, §14.6, §14.8.1 | draft |
| 33 | [[05-midi-vst]] | §16.3, A.2.7, §14.4, §14.6.3 | draft |
| 35 | [[06-controleur-maschine]] | §10.2.3, §10.2.4, §14.4, §14.8.1 | draft |
