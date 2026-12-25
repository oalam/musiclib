# Écrire un patch

Un patch est la mémoire d'un son : la liste de tous ses réglages. Sur
une machine, on l'enregistre d'un bouton ; ici, en attendant une page
d'édition, c'est un fichier texte qu'on écrit à la main, où ne figurent
que les réglages qui s'écartent de leur valeur par défaut. Cette note
donne la forme du fichier ; le sens de chaque réglage est dans la note
de son module.

Un patch est un fichier JSON dans `patches/`. Tout ce qui n'est pas écrit
garde sa valeur par défaut.

```json
{
  "name": "stack",
  "params": {
    "op2.ratio": 2.0, "op2.env.decay": 0.4, "op2.env.sustain": 0.3,
    "op1.table": "saw",
    "amp.release": 0.3
  },
  "matrices": [
    { "preset": "STACK" },
    null,
    { "cells": [ { "from": 2, "to": 1, "depth": 0.3, "type": "phase" } ],
      "out": [1, 0, 0.5, 0] }
  ]
}
```

- `matrices` : au plus 8 entrées. `null` laisse l'emplacement vide.
  `preset` part d'un préréglage ; `cells` ajoute ou remplace des cases
  (`type` : `phase` par défaut, `ring` ou `sync`) ;
  `out` donne les 4 niveaux de sortie, de `OP 1` à `OP 4`.
- `routes` : au plus 32 entrées, `null` laisse une route libre.
- `wavelists` : une liste de 1 à 8 formes par opérateur (`op1` à `op4`),
  voir « Liste de formes » dans « Tables d'onde ».
- `steps` : objet facultatif, une liste de 1 à 64 pas en demi-tons par
  LFO (`"steps": { "lfo1": [0, 7, 12, 3] }`), lue par la forme `step`,
  voir « Le LFO à pas » dans « Modulation ».
- `bus` : objet facultatif, les réglages du delay et de la réverbe
  communs, écrits sans le préfixe `bus.`
  (`"bus": { "delay.time": "1/8", "reverb.time": 5 }`), voir « Bus :
  delay et réverbe ». Sans cet objet, le bus garde ses réglages.
- Une erreur (nom de paramètre inconnu, valeur hors plage, table ou
  préréglage inconnu) arrête le rendu avec un message qui la nomme.

## La bibliothèque de patchs

`patches/` est rangé par rôle de l'instrument dans un morceau. Le bouton
`Patch...` de l'app ouvre sur le dossier du patch en cours : de là, on
remonte d'un cran pour changer de famille.

| Dossier | Instruments |
|---|---|
| `bass/` | `reese` (deux scies désaccordées), `sub` (sinus), `rolling` (basse courte qui roule), `growl-fm` (FM qui grogne), `wobble` (filtre balancé à la croche), `kickbass` (sinus à chute de hauteur, longue queue), `pulse` (largeur d'impulsion qui bouge) |
| `acid/` | `diode-saw`, `diode-square` (les deux formes de la 303), `ms20-cri`, `core` (diode puis saturation dure), `pli` (sinus replié par l'enveloppe), `steiner` (passe-bande) |
| `lead/` | `sync`, `hoover`, `cri-fm`, `voyelle`, `pwm`, `supersaw` |
| `pad/` | `verre`, `cordes`, `choeur`, `drone-anneau`, `balayage`, `sympathique` |
| `keys/` | `epiano-fm`, `cloche-fm`, `pluck-scie`, `orgue`, `marimba`, `harpe`, `clav` |
| `perc/` | `kick-tribe`, `snare`, `hat-ferme`, `hat-ouvert`, `tom-fm`, `zap`, `bois`, `metal` |
| `fx/` | `montee`, `descente`, `impact`, `souffle`, `sirene`, `grains`, `drone-sombre` |
| `essais/` | les 74 patchs d'essai des slices, un par réglage ou par bloc à écouter ; le manuel les cite |

Repères de jeu : les basses et les acides sont en `MONO` ou `LEGATO` ;
les basses sonnent une octave sous la note jouée (`voice.pitch` à -12) ;
`montee` et `descente` durent 4 mesures (LFO en mode `ONE`) ; la molette
ouvre `sync`, `voyelle`, `cri-fm` et `orgue`. Ces patchs n'utilisent que
les tables d'usine. Ils ont été écrits sans écoute, niveaux recalés sur
mesure : à trier à l'oreille.

Un patch rangé dans un sous-dossier trouve les tables dans le premier
dossier `tables/` rencontré en remontant.

## Paramètres

Chaque module porte la fiche de ses réglages (nom, rôle, plage, valeur
par défaut) à la fin de sa note, sous « Réglages ». Le manuel assemblé les
réunit en annexe, « Table des paramètres ».
