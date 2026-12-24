# Écrire un patch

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
  voir « Liste de formes » dans « Ce qu'est un son ».
- Une erreur (nom de paramètre inconnu, valeur hors plage, table ou
  préréglage inconnu) arrête le rendu avec un message qui la nomme.

## Paramètres

`N` vaut 1, 2, 3 ou 4.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.ratio` | hauteur de l'opérateur, en multiple de la note | 0.25 à 32 | 1 |
| `opN.detune` | désaccord, en cents | -100 à 100 | 0 |
| `opN.level` | niveau de l'opérateur (entendu et envoyé aux cases) | 0 à 1 | 1 |
| `opN.pan` | panoramique, gauche à droite | -1 à 1 | 0 |
| `opN.table` | table d'onde, par son nom : table d'usine ou fichier de `tables/` | voir plus haut | `sine` |
| `opN.morph` | fondu entre deux cycles d'une table : morphing spectral ou mélange simple | `SPEC`, `MIX` | `SPEC` |
| `opN.proc1.type`, `opN.proc2.type` | traitement de l'opérateur, deux en série | `OFF`, `STRETCH`, `SMEAR`, `FORMANT`, `FOLD`, `PD`, `RESO`, `DRIVE` | `OFF` |
| `opN.proc1.amount`, `opN.proc2.amount` | dose du traitement, 0 = sans effet | -1 à 1 | 0 |
| `opN.position` | position dans une table à plusieurs cycles, du premier au dernier (sans effet sur une table d'un seul cycle) | 0 à 1 | 0 |
| `opN.phase` | phase à la note. `RESET` : chaque note repart du début du cycle, attaque identique. `FREE` : l'oscillateur de la voix continue d'où il s'était arrêté, l'attaque varie d'une note à l'autre | `RESET`, `FREE` | `RESET` |
| `opN.env.attack` | attaque de l'enveloppe de niveau, en secondes | 0 à 10 | 0.001 |
| `opN.env.decay` | chute, en secondes | 0 à 10 | 0.2 |
| `opN.env.sustain` | niveau tenu | 0 à 1 | 1 |
| `opN.env.release` | relâchement, en secondes | 0 à 10 | 0.05 |
| `amp.attack`, `amp.decay`, `amp.sustain`, `amp.release` | enveloppe d'ampli de la voix | comme ci-dessus | 0.002, 0.2, 1, 0.05 |
| `amp.level` | niveau de la voix | 0 à 1 | 0.8 |
| `matrix.position` | position dans la liste de matrices | 1 à 8 | 1 |
| `voice.pitch` | hauteur des 4 opérateurs, en demi-tons | -24 à 24 | 0 |
| `envN.attack`, `.decay`, `.sustain`, `.release` (N de 1 à 3) | enveloppes libres | comme ci-dessus | 0.001, 0.2, 0, 0.05 |
| `lfoN.speed` (N de 1 à 4) | vitesse du LFO, multipliée par `mult` | -64 à 63 | 32 |
| `lfoN.mult` | multiplicateur, calé (`BPM`) ou fixe (`FIX`) | `BPM1` à `BPM2K`, `FIX1` à `FIX2K` | `BPM16` |
| `lfoN.shape` | forme | `sine`, `triangle`, `ramp`, `saw`, `square`, `random` | `sine` |
| `lfoN.mode` | comportement à la note | `FRE`, `TRG`, `HLD`, `ONE`, `HLF` | `FRE` |
| `lfoN.fade` | fondu, entrant si négatif | -1 à 1 | 0 |
| `lfoN.phase` | phase de départ | 0 à 1 | 0 |
| `macro1` à `macro8` | valeur d'une macro | 0 à 1 | 0 |
| `routeN.depth` (N de 1 à 32) | profondeur d'une route | -1 à 1 | 0 |
| `opN.filter2` | part de l'opérateur envoyée au filtre 2, quand les filtres sont en parallèle | 0 à 1 | 0 |
| `filterN.type` (N = 1 ou 2) | type du filtre | `OFF`, `LP Ldr24`, `LP Fat12`, `LP Fat24`, `LP MS20`, `HP MS20`, `BP 3-Ler`, `HP 3-Ler`, `SVF LBH`, `SVF LNH`, `LP 1 Pole`, `LP 8 Pole`, `LP 3-Ler`, `LP Ldr12`, `LP Stn12`, `BP Stn12`, `HP Stn12`, `LP Gate`, `Vowel`, `LP Diode24`, `LP Diode12`, `Comb +`, `Comb -`, `S&H`, `LP CWarp`, `BP CWarp`, `LP RWarp`, `BP RWarp`, `AP` | `OFF` |
| `filterN.cutoff` | fréquence de coupure, en Hz | 20 à 20000 | 20000 |
| `filterN.res` | résonance | 0 à 1 | 0 |
| `filterN.drive` | saturation à l'entrée du filtre | 0 à 1 | 0 |
| `filterN.morph` | types `SVF` : 0 passe-bas, 0.5 passe-bande (`LBH`) ou notch (`LNH`), 1 passe-haut. Type `Vowel` : voyelle, de A (0) à U (1) en passant par E, I, O | 0 à 1 | 0 |
| `filterN.env` | ouverture par l'enveloppe 1 (`env1`), sans route ; 1 = toute la plage, négatif = ferme | -1 à 1 | 0 |
| `filterN.key` | suivi de clavier, sans route ; 1 = le cutoff monte d'un demi-ton par demi-ton, autour du do 4 | -2 à 2 | 0 |
| `filter.routing` | `SER` : tout passe dans le filtre 1 puis le filtre 2. `PAR` : chaque opérateur se partage entre les deux par `opN.filter2` | `SER`, `PAR` | `SER` |
| `source.model` | modèle Plaits joué à côté des opérateurs | `OFF`, `KICK`, `SNARE`, `HAT`, `GRAIN`, `SWARM`, `SPEECH`, `NOISE`, `PARTICLE`, `CHORD`, `ADDITIVE`, `STRING`, `MODAL`, `FM6 A`, `FM6 B`, `FM6 C`, `CHIPTUNE`, `STRING MACHINE` | `OFF` |
| `source.pitch` | hauteur de la source par rapport à la note, en demi-tons | -48 à 48 | 0 |
| `source.harmonics`, `source.timbre`, `source.morph` | les trois réglages du modèle | 0 à 1 | 0.5 |
| `source.aux` | de la sortie principale du modèle (0) à sa sortie auxiliaire (1) | 0 à 1 | 0 |
| `source.level` | niveau de la source | 0 à 1 | 0.8 |
| `resonator.type` | résonateur par voix, après les filtres | `OFF`, `MODAL`, `STRING`, `SYMPA`, `SYMPA Q` | `OFF` |
| `resonator.pitch` | hauteur du résonateur par rapport à la note, en demi-tons | -24 à 24 | 0 |
| `resonator.structure` | `MODAL` : rapport entre les partiels (corde, barre, plaque). `STRING` : inharmonicité de la corde. `SYMPA` : écart entre les cordes. `SYMPA Q` : accord | 0 à 1 | 0.25 |
| `resonator.brightness` | part des partiels aigus | 0 à 1 | 0.5 |
| `resonator.damping` | durée de la résonance | 0 à 1 | 0.3 |
| `resonator.position` | point d'excitation | 0 à 1 | 0.25 |
| `resonator.mix` | son direct (0) ou résonné (1) | 0 à 1 | 0.5 |
| `voice.mode` | `POLY` : 16 voix. `MONO` : une voix, chaque note relance les enveloppes. `LEGATO` : une voix, une note liée glisse sans relancer les enveloppes | `POLY`, `MONO`, `LEGATO` | `POLY` |
| `voice.glide` | temps du glissement d'une note liée, en secondes (`LEGATO`) | 0 à 2 | 0 |
| `accent.threshold` | vélocité à partir de laquelle une note est accentuée | 0 à 1 | 0.787 |
| `accent.amount` | dose de l'accent : niveau, ouverture des filtres, chute de l'enveloppe 1 raccourcie | 0 à 1 | 0 |

Le détail des filtres, type par type, est dans « Ce qu'est un son », « Filtres ».

Astuce : l'enveloppe d'un opérateur modulateur règle la durée de la
brillance. Une chute courte sur `OP 2` dans `STACK` donne une attaque
métallique et une queue propre.
