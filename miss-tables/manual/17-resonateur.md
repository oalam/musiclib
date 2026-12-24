# Résonateur

Après ses filtres, chaque voix peut passer dans un résonateur : celui
du module Rings de Mutable Instruments, 64 passe-bandes accordés sur la
note. Il transforme ce qu'on lui envoie en corde, barre ou plaque.
Exemple, patch `corde` : une impulsion de scie de 30 ms, résonateur
seul.

```json
"params": { "resonator.type": "MODAL", "resonator.damping": 0.6, "resonator.mix": 1.0 }
```

| Réglage | Ce qu'on entend |
|---|---|
| `resonator.structure` | 0,25 : corde (partiels harmoniques). Plus haut : barre, plaque, cloche (partiels écartés). Plus bas : partiels resserrés |
| `resonator.brightness` | plus ou moins de partiels aigus |
| `resonator.damping` | durée de la résonance, de la percussion sèche à la corde qui tient |
| `resonator.position` | point où l'on frappe : creuse certains partiels, comme pincer une corde près du chevalet ou au milieu |
| `resonator.pitch` | désaccorde le résonateur par rapport à la note, en demi-tons |
| `resonator.mix` | du son direct (0) au son résonné seul (1) |

- **Ce qu'on lui envoie compte** : une impulsion courte et riche (scie,
  bruit de FM, enveloppe d'ampli de 20 à 50 ms) donne un son frappé ou
  pincé ; un son tenu le fait chanter en continu, et fort.
- **La résonance continue après la note** : la voix est libérée, sa
  queue sonne jusqu'à s'éteindre. Changer de patch la coupe.
- **Sortie stéréo** : partiels impairs à gauche, pairs à droite.
- **Coût** : 16 voix résonnées prennent 11 % d'un bloc en `--os 2` sur
  le Mac, 22 % en `--os 4`. `OFF` ne coûte rien.

Quoi écouter (rendus `6D-*.wav`) : `corde` sonne-t-elle comme une corde
pincée, juste ; `plaque` a-t-elle le timbre métallique attendu ;
`caisse` (pile FM tenue, résonateur à l'octave, mélange 0,4) gagne-t-elle
un corps ou devient-elle confuse ; le niveau est-il cohérent avec les
autres patchs.

## `STRING` : corde à retard

Deuxième type du résonateur : une corde de Rings à la place des 64
passe-bandes. Le son de la voix tourne dans une ligne à retard de la
longueur de la note, amorti à chaque tour. Exemple, patch
`corde-retard` : le patch `corde`, `resonator.type` passé à `STRING`.

| Réglage | Ce qu'on entend en `STRING` |
|---|---|
| `resonator.structure` (`INHARM`) | 0,25 : corde idéale. Au-dessus : partiels de plus en plus écartés (corde raide, piano grave, puis barre), avec du bruit en fin de course. En dessous : chevalet courbe, le grésillement d'un sitar, qui ne sort que si l'excitation est forte (`amp.decay` de 0,09 plutôt que 0,03) |
| `resonator.brightness` | éclat : ouvre le passe-bas de la boucle et celui de l'excitation |
| `resonator.damping` | durée, de 70 ms à 18 s ; au-dessus de 0,95 la corde ne s'éteint plus |
| `resonator.position` | place du micro le long de la corde, entendu à droite ; la corde elle-même est à gauche |

- **Même son en `--os 1`, `2` et `4`** : la corde tourne à 48 kHz quel
  que soit le suréchantillonnage, sa durée et son timbre n'en dépendent
  pas. Le `MODAL`, lui, s'éteint plus vite quand le suréchantillonnage
  monte.
- **Notes très graves** : sous 23 Hz la corde est trop courte pour la
  note ; elle tourne au ralenti et le son se dégrade.
- **Coût** : 16 cordes prennent 9,5 % d'un bloc en `--os 2` sur le
  Mac, 18 % en `--os 4`, un peu moins que le `MODAL`.
- **Son tenu** : comme en `MODAL`, une note tenue fait monter la corde
  très fort, surtout `damping` haut. Garder une excitation courte, ou
  baisser `resonator.mix`.

Écoute du 2026-12-24 : plus chaud que le `MODAL` plutôt que plus
pincé ; à `brightness` 0,5 l'attaque est un peu sourde, d'où le 0,75
du patch.

## `SYMPA` et `SYMPA Q` : cordes sympathiques

Huit cordes de Rings par voix, toutes mises en vibration par le son de
la voix, comme les cordes d'un sitar ou d'un piano pédale enfoncée.
Exemple, patch `sympathiques` : une impulsion de scie de 30 ms dans
8 cordes ; patch `cordes-accord` : la même dans un accord mineur.

| Réglage | `SYMPA` | `SYMPA Q` |
|---|---|---|
| `resonator.structure` | `INTERVAL` : à 0 toutes les cordes sont sur la note, légèrement désaccordées (chorus de cordes). En montant elles s'écartent vers la quinte, l'octave, puis deux octaves | `CHORD` : un des 11 accords, dans l'ordre octaves, quintes, sus4, m, m7, m9, m11, 69, M9, M7, M (un accord par dixième de course) |
| `resonator.brightness` | éclat de la boucle et de l'excitation, comme en `STRING` | idem |
| `resonator.damping` | durée ; les cordes ne s'éteignent pas ensemble, la dernière tient toujours longtemps | idem |
| `resonator.position` | place des micros, entendus à droite | idem |

- **Une corde est une octave sous la note** dans tous les accords :
  jouer plutôt haut (`voice.pitch` 12 dans les deux patchs), sinon le
  grave s'empâte.
- **Une note devient un accord** : en `SYMPA Q`, jouer un accord
  empile les accords. Bon pour une voix, une note tenue ou un arpège.
- **Moduler `structure` en `SYMPA Q`** saute d'un accord à l'autre,
  sans glissement.
- **Coût** : 16 voix prennent 12 % d'un bloc en `--os 2` sur le Mac,
  20 % en `--os 4`, à peu près comme le `MODAL`.

Quoi écouter (rendus `6H-sympathiques*.wav` et
`6H-cordes-accord-*.wav`) : le halo des cordes est-il musical ou
confus ; les accords sont-ils reconnaissables et justes ; la queue
est-elle trop longue ; le niveau est-il cohérent avec `STRING`.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `resonator.type` | résonateur par voix, après les filtres | `OFF`, `MODAL`, `STRING`, `SYMPA`, `SYMPA Q` | `OFF` |
| `resonator.pitch` | hauteur du résonateur par rapport à la note, en demi-tons | -24 à 24 | 0 |
| `resonator.structure` | `MODAL` : rapport entre les partiels (corde, barre, plaque). `STRING` : inharmonicité de la corde. `SYMPA` : écart entre les cordes. `SYMPA Q` : accord | 0 à 1 | 0.25 |
| `resonator.brightness` | part des partiels aigus | 0 à 1 | 0.5 |
| `resonator.damping` | durée de la résonance | 0 à 1 | 0.3 |
| `resonator.position` | point d'excitation | 0 à 1 | 0.25 |
| `resonator.mix` | son direct (0) ou résonné (1) | 0 à 1 | 0.5 |
