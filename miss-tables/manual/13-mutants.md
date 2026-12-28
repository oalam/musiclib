# Mutants

Une table d'onde donne une forme ; un mutant la déforme. Étirer,
plier, écraser, tordre : chaque déformation ajoute ou déplace des
harmoniques, donc change la couleur du son sans changer la note. Le
nom vient de l'Hydrasynth ; les synthés à tables logiciels parlent de
modes de warp. Les mutants agissent à l'intérieur de l'opérateur, juste
après la lecture de la table, avant la matrice et les filtres. Dans un
patch, leurs réglages s'écrivent `opN.proc1.*` et `opN.proc2.*`.

Chaque opérateur a deux emplacements de mutant, `proc1` puis
`proc2`, qui retravaillent sa forme d'onde avant qu'elle ne sorte ou ne
module un autre opérateur. Exemple : une scie dont les formants montent
d'une demi-octave.

```json
"params": { "op1.table": "saw", "op1.proc1.type": "FORMANT", "op1.proc1.amount": 0.5 }
```

| Type      | Ce qu'on entend                                                                                                                           | `amount`                                                                         | Patch d'écoute |
| --------- | ----------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------- | -------------- |
| `STRETCH` | le spectre s'étire (son plus creux et métallique, harmoniques écartés) ou se resserre (son plus dense dans le bas) ; la note ne bouge pas | de -1 (resserré) à 1 (étiré)                                                     | `etirement`    |
| `SMEAR`   | les phases des harmoniques tournent, de plus en plus vers l'aigu : même timbre à l'arrêt, mouvement de balayage quand `amount` bouge      | de -1 à 1                                                                        | `brouillage`   |
| `FORMANT` | la couleur du son monte ou descend comme une voyelle qui change, sans changer la note                                                     | de -1 (une octave plus bas) à 1 (une octave plus haut)                           | `decalage`     |
| `FOLD`    | l'onde est amplifiée puis repliée sur elle-même : des harmoniques apparaissent et se déplacent quand `amount` bouge                       | positif : repli en triangle, mordant ; négatif : repli en sinus, plus rond       | `pli`          |
| `PD`      | la phase est tordue autour d'une cassure : un sinus penche vers la scie, toute table se déforme                                           | de -1 à 1, sens de la pente                                                      | `cassure`      |
| `RESO`    | la table est relue plusieurs fois par cycle sous une fenêtre : son de filtre résonant sans filtre, dont la hauteur suit `amount`          | jusqu'à 16 relectures ; positif : fenêtre en dent de scie, négatif : en triangle | `resonance`    |
| `DRIVE`   | saturation de l'opérateur seul : épaissit un son, durcit un modulateur                                                                    | positif : douce (tanh) ; négatif : écrêtage dur                                  | `grain`        |
| `OFF`     | rien                                                                                                                                      |                                                                                  |                |

Les trois premiers travaillent sur le spectre du cycle ; les quatre
derniers se calculent à chaque échantillon. Dans un opérateur, les
spectraux passent d'abord, puis `PD` et `RESO`, puis `FOLD` et `DRIVE` :
l'ordre `proc1` / `proc2` ne compte qu'entre deux mutants de la même
sorte. `FOLD` et `DRIVE` agissent avant l'enveloppe et le niveau de
l'opérateur, leur dose ne dépend donc que d'`amount`. Ces quatre types
créent des aigus : préférer `--os 2`.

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
  mutants modulés prennent 16 % d'un bloc en `--os 2` sur le Mac,
  34 % en `--os 4`.

Quoi écouter des quatre types par échantillon (rendus `6C-*.wav`) : le
repli de `pli` chante-t-il ou grésille-t-il ; la cassure de `cassure`
va-t-elle assez loin ; la résonance de `resonance` rappelle-t-elle un
filtre ; `grain` épaissit-il sans durcir.

Quoi écouter (rendus `6A-*.wav`) : le mouvement est-il lisse ou
granuleux ; la note reste-t-elle juste pendant `STRETCH` ; le niveau
chute-t-il trop aux extrêmes de `FORMANT` ; `SMEAR` s'entend-il assez
pour mériter sa place.

## Repères par dose

| Type | `amount` | Ce qui se passe |
|---|---|---|
| `STRETCH` | 1 | les harmoniques 2, 3, 4 vont aux rangs 4, 9, 16 : spectre troué, métallique |
| | 0.5 | ils vont vers 2,7, 4,7 et 7,1 : spectre aéré |
| | -1 | ils descendent vers 1,4, 1,7 et 2 : tout se tasse dans le grave |
| `FORMANT` | 0.5 | la couleur monte d'une demi-octave (6 demi-tons) |
| | 1 et -1 | une octave vers le haut, vers le bas |
| `SMEAR` | 1 | l'harmonique 9 est tourné d'un quart de tour, le 17 d'un tour complet |
| `FOLD` | 0.15 | gain de 1 + 7 x 0,15 = 2 : un seul repli, l'onde se creuse au sommet |
| | 1 | gain de 8 : quatre replis par quart de cycle |
| `PD` | 0.5 | cassure à 0,5 - 0,49 x 0,5 = 0,26 du cycle : sinus nettement penché |
| | 1 | cassure à 0,01 : front raide, proche de la scie |
| `RESO` | 0.2, 0.6, 1 | 4, 10, 16 relectures : la bosse est à 4, 10, 16 fois la fréquence de l'opérateur |
| `DRIVE` | 0.25 | gain de 2 avant l'écrêteur doux : épaissit |
| | -0.5 | gain de 4,5 puis écrêtage net : vers le carré |

## Combiner les deux emplacements

| `proc1` puis `proc2` | Ce que ça donne |
|---|---|
| `FORMANT` puis `FOLD` | la couleur déplacée change ce que le repli fabrique : deux réglages, un grand territoire |
| `SMEAR` puis `DRIVE` | même spectre à l'entrée, forme différente : la saturation change de caractère quand `SMEAR` bouge |
| `STRETCH` puis `FORMANT` | spectre étiré puis recalé en hauteur : timbres de métal accordables |
| `PD` puis `RESO` | chaque relecture est celle d'une onde penchée : résonance plus aigre |
| `RESO` puis `FOLD` | la bosse est repliée : très riche, à réserver à `--os 2` |
| `FOLD` puis `DRIVE` | le repli puis un plafond : garde l'énergie, rabote les pointes |

L'ordre des deux emplacements ne compte qu'entre deux mutants de la
même sorte (deux spectraux, `PD` et `RESO`, `FOLD` et `DRIVE`).

## Selon le rôle de l'opérateur

- **Sur un porteur** : le mutant s'entend tel quel.
- **Sur un modulateur** : il change la forme qui module, donc les
  partiels créés chez la cible. `FOLD` ou `DRIVE` sur un modulateur
  sinus revient à lui donner une table plus riche, dosable en jeu.
  `SMEAR` y est le plus utile : il change la FM sans changer le niveau.
- **Avant l'enveloppe** : `FOLD` et `DRIVE` gardent la même couleur
  pendant que la note s'éteint. Pour une saturation qui se calme avec
  le niveau, prendre le `drive` d'un filtre.

## Moduler la dose

`amount` va de -1 à 1, plage de 2 : une route de profondeur 0.5 couvre
toute la course d'un côté.

| Geste | Route |
|---|---|
| repli à l'attaque | enveloppe libre vers `FOLD`, profondeur 0.3 à 0.5 |
| résonance balayée | LFO ou `pressure` vers `RESO`, profondeur 0.2 à 0.4 |
| couleur à la force | `velocity` vers `FORMANT` ou `PD`, profondeur 0.25 |
| mouvement interne lent | LFO très lent vers `SMEAR`, devant un `DRIVE` ou un filtre poussé |

- **Traverser zéro change de variante** sur `FOLD`, `RESO` et `DRIVE`
  (positif et négatif ne sont pas le même effet) : poser `amount` d'un
  côté et moduler sans repasser de l'autre.
- **Un spectral modulé coûte** un calcul de cycle par bloc ; un
  mutant par échantillon coûte la même chose, modulé ou non.

## Correspondance avec les Mutants de l'Hydrasynth

Les mutants d'ici ne sont pas ceux de l'Hydrasynth : une partie des
siens est passée dans la matrice, et quatre des nôtres n'existent pas
chez lui.

| Mutant de l'Hydrasynth | Ici |
|---|---|
| FM-Lin | case de phase de la matrice (« La matrice ») |
| OSC Sync | case de sync de la matrice |
| PW-Orig, PW-Sqeez, PW-ASM | approchés par `PD` : une seule cassure, pas la courbe à 8 points de PW-ASM |
| Harmonic | pas d'équivalent direct ; `FORMANT` et `STRETCH` déplacent le spectre autrement |
| WavStack | absent : pas d'empilement de lecteurs désaccordés |
| PhazDiff | absent |

Sans équivalent chez l'Hydrasynth : `SMEAR`, `FOLD`, `RESO`, `DRIVE`.
Autre différence : deux mutants par opérateur sur les quatre
opérateurs, là où l'Hydrasynth en donne deux à deux oscillateurs sur
trois. Le préréglage de matrice `HYDRA` refait son câblage FM et sync.

## Les réglages à l'écran

Chaque opérateur a sa page de mutants, `OP1MUT` à `OP4MUT` (troisième
page du module, flèche bas). Ici celle de l'opérateur 1 du patch
`cassure` :

![Page des mutants de l'opérateur 1 du patch cassure](img/13-icone-page-mutants.svg)

| Case | Réglage |
|---|---|
| `MUT1`, `MUT2` | le mutant de chaque emplacement (`opN.proc1.type`, `opN.proc2.type`), un cran tous les quarts de seconde |
| `AMT1`, `AMT2` | sa dose, écrite de 0 à 127 |

Un mutant par écran : `MUT1` et `AMT1` à gauche, `MUT2` et `AMT2` à
droite, chaque paire sous un dessin large de deux cases. Celui de
gauche montre la forme d'onde de l'opérateur après le mutant 1 seul,
celui de droite après les deux : on lit d'un écran à l'autre ce que le
second ajoute au premier. Avec un mutant à `OFF` ou une dose à zéro,
son dessin ne bouge pas.

## Réglages

`N` vaut 1, 2, 3 ou 4.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.proc1.type`, `opN.proc2.type` | mutant de l'opérateur, deux en série | `OFF`, `STRETCH`, `SMEAR`, `FORMANT`, `FOLD`, `PD`, `RESO`, `DRIVE` | `OFF` |
| `opN.proc1.amount`, `opN.proc2.amount` | dose du mutant, 0 = sans effet | -1 à 1 | 0 |
