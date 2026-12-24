# Traitements d'opérateur

Chaque opérateur a deux emplacements de traitement, `proc1` puis
`proc2`, qui retravaillent sa forme d'onde avant qu'elle ne sorte ou ne
module un autre opérateur. Exemple : une scie dont les formants montent
d'une demi-octave.

```json
"params": { "op1.table": "saw", "op1.proc1.type": "FORMANT", "op1.proc1.amount": 0.5 }
```

| Type | Ce qu'on entend | `amount` | Patch d'écoute |
|---|---|---|---|
| `STRETCH` | le spectre s'étire (son plus creux et métallique, harmoniques écartés) ou se resserre (son plus dense dans le bas) ; la note ne bouge pas | de -1 (resserré) à 1 (étiré) | `etirement` |
| `SMEAR` | les phases des harmoniques tournent, de plus en plus vers l'aigu : même timbre à l'arrêt, mouvement de balayage quand `amount` bouge | de -1 à 1 | `brouillage` |
| `FORMANT` | la couleur du son monte ou descend comme une voyelle qui change, sans changer la note | de -1 (une octave plus bas) à 1 (une octave plus haut) | `decalage` |
| `FOLD` | l'onde est amplifiée puis repliée sur elle-même : des harmoniques apparaissent et se déplacent quand `amount` bouge | positif : repli en triangle, mordant ; négatif : repli en sinus, plus rond | `pli` |
| `PD` | la phase est tordue autour d'une cassure : un sinus penche vers la scie, toute table se déforme | de -1 à 1, sens de la pente | `cassure` |
| `RESO` | la table est relue plusieurs fois par cycle sous une fenêtre : son de filtre résonant sans filtre, dont la hauteur suit `amount` | jusqu'à 16 relectures ; positif : fenêtre en dent de scie, négatif : en triangle | `resonance` |
| `DRIVE` | saturation de l'opérateur seul : épaissit un son, durcit un modulateur | positif : douce (tanh) ; négatif : écrêtage dur | `grain` |

Les trois premiers travaillent sur le spectre du cycle ; les quatre
derniers se calculent à chaque échantillon. Dans un opérateur, les
spectraux passent d'abord, puis `PD` et `RESO`, puis `FOLD` et `DRIVE` :
l'ordre `proc1` / `proc2` ne compte qu'entre deux traitements de la même
sorte. `FOLD` et `DRIVE` agissent avant l'enveloppe et le niveau de
l'opérateur, leur dose ne dépend donc que d'`amount`. Ces quatre types
créent des aigus : préférer `--os 2`.
| `OFF` | rien | | |

- **`amount` à 0 ne fait rien**, quel que soit le type.
- **`amount` se module** comme un autre réglage : c'est le geste
  principal (enveloppe, LFO, pression, macro).
- **Les trois agissent aussi sur une table d'un seul cycle** (`saw`,
  `square`...), et après le fondu entre deux cycles sur une table à
  balayer ou une liste de formes.
- **Le son reste une note** : `STRETCH` déplace les niveaux d'un
  harmonique vers un autre, il ne désaccorde pas les partiels.
- **`SMEAR` seul et immobile s'entend peu** sur un opérateur écouté
  directement. Il compte davantage sur un opérateur qui en module un
  autre, ou devant un filtre poussé (`drive`).
- **Niveau** : `STRETCH` et `FORMANT` gardent l'énergie du son, pour
  qu'un spectre déplacé ne sonne pas plus fort. La crête, elle, peut
  monter ou descendre : `FORMANT` vers le haut vide le grave. Comme un
  son plus aigu paraît plus fort à énergie égale, `FORMANT` baisse en
  plus le niveau quand `amount` est positif, de 3 dB à 1.
- **Coût** : nul tant qu'`amount` ne bouge pas. Modulé, l'opérateur
  recalcule son cycle à chaque bloc : 16 voix x 4 opérateurs avec deux
  traitements modulés prennent 16 % d'un bloc en `--os 2` sur le Mac,
  34 % en `--os 4`.

Quoi écouter des quatre types par échantillon (rendus `6C-*.wav`) : le
repli de `pli` chante-t-il ou grésille-t-il ; la cassure de `cassure`
va-t-elle assez loin ; la résonance de `resonance` rappelle-t-elle un
filtre ; `grain` épaissit-il sans durcir.

Quoi écouter (rendus `6A-*.wav`) : le mouvement est-il lisse ou
granuleux ; la note reste-t-elle juste pendant `STRETCH` ; le niveau
chute-t-il trop aux extrêmes de `FORMANT` ; `SMEAR` s'entend-il assez
pour mériter sa place.

## Réglages

`N` vaut 1, 2, 3 ou 4.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.proc1.type`, `opN.proc2.type` | traitement de l'opérateur, deux en série | `OFF`, `STRETCH`, `SMEAR`, `FORMANT`, `FOLD`, `PD`, `RESO`, `DRIVE` | `OFF` |
| `opN.proc1.amount`, `opN.proc2.amount` | dose du traitement, 0 = sans effet | -1 à 1 | 0 |
