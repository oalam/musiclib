# Résonateur

Une corde de guitare, une lame de vibraphone, une peau de tambour : des
objets qui, une fois frappés, continuent de sonner à leurs propres
fréquences. Un résonateur imite cela. Il ne fabrique pas de son, il
répond à celui qu'on lui envoie : un coup bref devient une note qui
dure, un son tenu prend la couleur de l'objet. C'est le dernier étage
de la voix, après les filtres et l'ampli, et le seul qui continue de
sonner quand la note est finie.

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

Sur un son tenu (un essaim, une nappe), le résonateur est nourri sans
arrêt et monte vite : chaque voix est écrêtée en douceur au-dessus du
plein niveau, ce qui borne le pire, mais le son reste nettement plus
fort qu'avec une excitation frappée. Baisser `MIX` ou `DAMP` avant
d'allumer un type sur un son tenu.

Sur les écrans, la page `RESO`. À gauche, le modèle : son type, sa
hauteur `PIT` (une règle graduée par octave, comme `TUNE`), `STRC`
(huit partiels, serrés ou étirés) et `BRT` (la pente du spectre). À
droite, la tenue et le dosage : `DAMP` (la courbe d'extinction), `POS`
(le point où la corde est tirée), une case vide, puis `MIX` en dernière
case. Ici le patch `corde` :

![Page RESO du patch corde](img/17-icone-page-resonateur.svg)

La case `TYP` porte un pictogramme par type, son nom dessous : `MODAL`,
une plaque vibrante et ses lignes de nœuds ; `STRING`, une corde en
deux ventres entre ses chevalets ; `SYMPA`, une corde jouée et trois
qui frémissent ; `SYMPA Q`, les mêmes cordes barrées de frettes ; `FM`,
une onde dont la fréquence respire ; `STRING REV`, la corde suivie de
sa traînée.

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

## `FM` : voix FM déclenchée par le son

Un oscillateur FM à deux opérateurs de Rings par voix, à la hauteur de
la note. Le son de la voix ne le traverse pas : il le déclenche. Son
niveau règle celui de l'oscillateur, sa brillance la quantité de
modulation. Exemple, patch `voix-fm` : une impulsion de scie de 30 ms
devient une note FM de 2 s, modulateur une octave au-dessus de la
porteuse.

| Réglage | Ce qu'on entend en `FM` |
|---|---|
| `resonator.structure` (`RATIO`) | hauteur du modulateur par rapport à la porteuse. Paliers sur les rapports simples : 0,5 à 0 ; 1 vers 0,235 ; 2 vers 0,475 ; 3 vers 0,65 ; 4 vers 0,75 ; 8 à 1. Entre les paliers, rapports inharmoniques (cloches, métal) |
| `resonator.brightness` | quantité de modulation. À 0 : sinus pur. Jusqu'à 0,7 : seule l'attaque s'éclaire, le timbre retombe en une demi-seconde. Au-dessus : le corps de la note reste chargé |
| `resonator.damping` | durée de l'extinction après le son entrant, de 0,1 s à 15 s (2 s à 0,6) |
| `resonator.position` (`FEEDBACK`) | réinjection, nulle à 0,5. Vers 1 : le timbre se durcit puis part vers le bruit. Vers 0 : la hauteur du modulateur se trouble |

- **Ce qu'on lui envoie compte autrement** : le timbre de la voix ne
  s'entend pas, seuls son niveau et sa brillance passent. Un son entrant
  aigu donne une FM plus brillante ; un son tenu tient la note FM.
- **Niveau d'entrée** : la modulation s'ouvre d'autant plus que la
  voix entre fort. Une voix à bas niveau (`amp.level`, vélocité) donne
  une FM plus sourde.
- **Suivi de vélocité et d'enveloppe** : le niveau de sortie suit celui
  qui entre. L'enveloppe d'ampli de la voix dessine donc l'attaque et
  la tenue, `damping` l'extinction.
- **Sortie stéréo** : porteuse au centre, modulateur sur les côtés.
- **Son tenu** : pas d'emballement, à la différence des cordes.
- **Coût** : 16 voix prennent 9 % d'un bloc en `--os 2` sur le Mac,
  17 % en `--os 4`, comme `STRING`.

Écoute du 2026-12-24 : note juste, image centrée, rapports 1, 2 et 3
distincts, réinjection utilisable des deux côtés (vers 1 le son paraît
plus fort, à crête égale), niveau cohérent avec `STRING`. L'effet de
`brightness` se lit mieux à la mesure qu'à l'oreille : sur une note de
55 Hz, tout est sous 150 Hz à 0 ; à 1 l'énergie monte jusqu'à 5 kHz
(rendus `6H-voix-fm-echelle-*.wav`).

## `STRING REV` : la corde dans une réverbe

La corde de `STRING`, suivie de la réverbe de Rings : une réverbe par
voix, qui ne reçoit que cette voix. Exemple, patch `corde-reverbe` : le
patch `corde-retard` avec `resonator.type` = `STRING REV` ; la note
pincée se prolonge en halo.

| Réglage | Ce qu'on entend en `STRING REV` |
|---|---|
| `resonator.structure` (`INHARM`) | comme en `STRING` : sitar sous 0,24, corde idéale à 0,25, partiels écartés au-dessus |
| `resonator.brightness` | éclat de la corde, et aigu gardé par la réverbe |
| `resonator.damping` | un seul geste pour trois choses : durée de la corde, durée de la réverbe, part de réverbe dans le son (de 30 % à 0 à 60 % à 1) |
| `resonator.position` | place du micro sur la corde, comme en `STRING` |

- **Pas de réglage de réverbe à part** : pour une corde longue dans
  peu de réverbe, prendre `STRING` et un envoi vers la réverbe du bus
  (case `REV`, voir « Bus : delay et réverbe »).
- **`damping` en deux temps** : jusqu'à 0,68 la corde s'allonge, plus
  vite qu'en `STRING` au même réglage ; au-dessus elle ne bouge plus,
  seule la réverbe s'allonge. La queue s'éteint toujours, en moins de
  30 s au plus long.
- **Une réverbe par voix** : les queues de deux notes ne se mêlent pas
  dans la réverbe, chaque note garde la sienne. Un accord sonne plus
  net que dans une réverbe commune.
- **Stéréo et mono** : la corde est au centre, la réverbe est large
  (son côté droit est inversé). En mono la corde reste entière et la
  réverbe s'efface en partie : environ -3 dB au réglage du patch,
  davantage quand `damping` monte.
- **Son tenu** : comme en `STRING`, une note tenue fait monter la
  corde très fort.
- **Coût** : 16 voix prennent 10 % d'un bloc en `--os 2` sur le Mac,
  18 % en `--os 4` ; la réverbe ajoute très peu à la corde.

Écoute du 2026-12-24 : niveau proche de `STRING`, image bien large,
réverbe entendue dès `damping` 0,3. Le plafond de la corde vient de
là : avec la course entière de Rings, `damping` 0,85 tournait à la
bouillie.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `resonator.type` | résonateur par voix, après les filtres | `OFF`, `MODAL`, `STRING`, `SYMPA`, `SYMPA Q`, `FM`, `STRING REV` | `OFF` |
| `resonator.pitch` | hauteur du résonateur par rapport à la note, en demi-tons | -24 à 24 | 0 |
| `resonator.structure` | `MODAL` : rapport entre les partiels (corde, barre, plaque). `STRING`, `STRING REV` : inharmonicité de la corde. `SYMPA` : écart entre les cordes. `SYMPA Q` : accord. `FM` : rapport du modulateur | 0 à 1 | 0.25 |
| `resonator.brightness` | part des partiels aigus. `FM` : quantité de modulation. `STRING REV` : aussi l'aigu de la réverbe | 0 à 1 | 0.5 |
| `resonator.damping` | durée de la résonance. `STRING REV` : aussi durée et part de la réverbe | 0 à 1 | 0.3 |
| `resonator.position` | point d'excitation. `FM` : réinjection, nulle à 0,5 | 0 à 1 | 0.25 |
| `resonator.mix` | son direct (0) ou résonné (1) | 0 à 1 | 0.5 |
