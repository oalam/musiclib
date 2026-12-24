# Source Plaits

À côté de ses 4 opérateurs, chaque voix peut jouer un modèle du module
Plaits de Mutable Instruments. Il entre dans le filtre 1 avec les
opérateurs. Exemple, patch `grosse-caisse` : opérateurs muets, modèle
`KICK`.

```json
"params": { "source.model": "KICK", "source.harmonics": 0.4 },
"matrices": [ { "out": [0.0, 0.0, 0.0, 0.0] } ]
```

| `source.model` | Ce que c'est | Patch |
|---|---|---|
| `KICK`, `SNARE`, `HAT` | grosse caisse, caisse claire, charleston analogiques modélisés ; frappés à chaque note | `grosse-caisse`, `caisse-claire`, `charley` |
| `GRAIN` | grains de formants accordés | `grains` |
| `SWARM` | essaim de 8 scies désaccordées, en nuage de grains | `essaim` |
| `SPEECH` | voyelles et mots de synthèse | `parole` |
| `NOISE` | bruit filtré accordé sur la note | `souffle` |
| `PARTICLE` | poussière d'impulsions filtrées | `poussiere` |
| `CHORD` | accord, orgue ou tables d'onde ; `source.harmonics` choisit l'accord | `accord` |
| `ADDITIVE` | harmoniques dosés par bosses ; en `source.aux`, les tirettes d'un orgue | `orgue` |
| `STRING` | corde pincée à chaque note | `pincee` |
| `MODAL` | lame ou cloche frappée à chaque note | `lame` |
| `FM6 A`, `FM6 B`, `FM6 C` | FM à 6 opérateurs, 3 banques de 32 patchs DX7 ; `source.harmonics` choisit le patch | `fm6` |
| `CHIPTUNE` | accord d'ondes carrées de console, basse en triangle en `source.aux` | `puce` |
| `STRING MACHINE` | accord d'ensemble de cordes avec chorus | `nappe` |

- **`source.harmonics`, `source.timbre`, `source.morph`** sont les trois
  boutons de Plaits ; leur sens change avec le modèle (pour `KICK` :
  attaque, brillance, durée). Le manuel de Plaits les détaille.
- **`source.aux`** glisse vers la seconde sortie du modèle, une variante
  du même son.
- **`source.pitch`** décale la source par rapport à la note.
- **Une percussion passe par l'ampli de la voix** : garder
  `amp.sustain` à 1 et tenir la note, ou allonger `amp.release`. Même
  chose pour `STRING`, `MODAL` et les patchs percussifs de `FM6`.
- **`CHORD`, `CHIPTUNE` et `STRING MACHINE` jouent un accord par
  note** : une seule touche suffit, la note donne la fondamentale.
- **La source ne fait pas de FM** avec les opérateurs : elle est
  calculée à part, par bloc.
- **Coût** : de 0,5 à 2,5 % d'un bloc de plus pour 16 voix en `--os 2`
  sur le Mac. `OFF` ne coûte rien.

Quoi écouter (rendus `6E-*.wav`) : chaque modèle sonne-t-il comme
attendu ; les niveaux sont-ils cohérents entre eux et avec les autres
patchs (ils sortent plus bas, crêtes de 0,09 à 0,20) ; `parole` et
`grains` bougent-ils sous leur LFO.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `source.model` | modèle Plaits joué à côté des opérateurs | `OFF`, `KICK`, `SNARE`, `HAT`, `GRAIN`, `SWARM`, `SPEECH`, `NOISE`, `PARTICLE`, `CHORD`, `ADDITIVE`, `STRING`, `MODAL`, `FM6 A`, `FM6 B`, `FM6 C`, `CHIPTUNE`, `STRING MACHINE` | `OFF` |
| `source.pitch` | hauteur de la source par rapport à la note, en demi-tons | -48 à 48 | 0 |
| `source.harmonics`, `source.timbre`, `source.morph` | les trois réglages du modèle | 0 à 1 | 0.5 |
| `source.aux` | de la sortie principale du modèle (0) à sa sortie auxiliaire (1) | 0 à 1 | 0 |
| `source.level` | niveau de la source | 0 à 1 | 0.8 |
