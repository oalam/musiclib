# Source Plaits

Les opérateurs sont très bons pour les sons tenus et les timbres FM,
moins pour une caisse claire, une voix ou un nuage de grains. Plutôt
que de tout reconstruire, chaque voix embarque un second générateur de
son : les modèles de Plaits, un module de synthé modulaire dont le code
est libre, où chaque modèle est une recette complète (percussion, corde
pincée, parole, accord). Cette source se joue seule ou sous les
opérateurs, et passe par les mêmes filtres qu'eux.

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

Sur les écrans, le module `SRC` a deux pages pour un modèle de Plaits
(flèches gauche et droite). La première porte le nom du modèle et ses
réglages, chacun sous le libellé que le modèle lui donne, avec sa valeur
de 0 à 127. Le dessin dépend du libellé, dans le vocabulaire des écrans
Elektron : une bosse qui se déplace pour un filtre ou un formant, une
bosse qui s'élargit pour une largeur, une pente pour une chute, un
nuage de points pour une densité, un fader pour un niveau, un curseur
entre deux bornes pour le fondu des deux sorties du modèle, un cadran
pour un sélecteur. Le même mot donne le même dessin d'un modèle à
l'autre. Ici le patch `grains` :

![Page du modèle GRAIN, patch grains](img/15-icone-page-modele.svg)

La seconde, la page commune `SRC`, est la même pour tous les modèles :
`MDL` en première case (un pictogramme par modèle, son nom écrit
dessous), la hauteur `PIT` en demi-tons, et le niveau `LVL` en dernière
case.

`PIT` se règle comme le `TUNE` d'une machine Elektron : un cran
d'encodeur vaut un demi-ton entier, `Maj` tenue un centième de
demi-ton, `Ctrl` tenue une octave. La valeur s'écrit à deux décimales
dans le cadre du dessin (`+12.00`), au-dessus d'une règle graduée par
octave où glisse un repère. Sur la page d'une machine (`SWARMER`), le
même réglage s'appelle `TUNE` et prend la première case ; il quitte
alors la page commune.

![Page commune SRC du patch grains](img/15-icone-page-source.svg)

Changer de modèle à l'encodeur `MDL` change les pages du module ; la
fenêtre reste sur la page commune. Source sur `OFF`, il ne reste qu'elle.

| Modèle | Pictogramme |
|---|---|
| `KICK` | grosse caisse de face et sa mailloche |
| `SNARE` | caisse claire de profil, timbre en zigzag, deux baguettes |
| `HAT` | deux cymbales face à face sur leur pied |
| `GRAIN` | trois grains : une onde sous sa fenêtre |
| `SWARM` | une nuée de chevrons en vol |
| `SPEECH` | une bulle de parole |
| `NOISE` | des hauteurs tirées au sort |
| `PARTICLE` | des grains épars, gros et fins |
| `CHORD` | trois notes empilées sur une portée |
| `ADDITIVE` | des harmoniques en barres qui décroissent |
| `STRING` | une corde tirée en pointe par un médiator |
| `MODAL` | une cloche et son battant |
| `FM6 A`, `FM6 B`, `FM6 C` | six opérateurs : trois piles de deux, deux piles de trois, une pyramide |
| `CHIPTUNE` | un arpège en marches carrées |
| `STRING MACHINE` | un clavier, les archets au-dessus |

## Les réglages, modèle par modèle

Le sens des trois réglages et de la seconde sortie change avec le
modèle. Libellés repris du manuel de Plaits, à confirmer à l'usage :

| Modèle | `harmonics` | `timbre` | `morph` | `aux` à 1 |
|---|---|---|---|---|
| `KICK` | attaque | brillance | durée | variante |
| `SNARE` | part de bruit | modes de la peau | durée | variante |
| `HAT` | part de bruit | passe-haut | durée | variante |
| `GRAIN` | rapport des formants | formant | largeur | version filtrée |
| `SWARM` | écart de hauteur | densité | longueur des grains | sinus à la place des scies |
| `SPEECH` | type de voix | espèce (taille du conduit) | phonème | signal brut |
| `NOISE` | type de filtre | fréquence d'horloge | résonance | deux bandes |
| `PARTICLE` | écart | densité | filtre | signal brut |
| `CHORD` | accord | renversement | forme d'onde | fondamentale |
| `ADDITIVE` | nombre de bosses | harmonique visé | forme des bosses | orgue |
| `STRING`, `MODAL` | matériau | brillance | durée | excitateur seul |
| `FM6 A`, `B`, `C` | patch (1 à 32) | brillance | enveloppe | |
| `CHIPTUNE` | accord | renversement | forme | basse |
| `STRING MACHINE` | accord | chorus | registre | sortie droite |

Les trois réglages sont des destinations de modulation : une enveloppe
sur `source.timbre` ou un LFO sur `source.morph` font vivre le modèle
comme les entrées de tension du module.

## Mêler la source et les opérateurs

La source entre au centre du filtre 1, à côté des opérateurs. Elle
passe par les mêmes filtres, le même ampli et le même résonateur.

| But | Réglages |
|---|---|
| percussion seule | sorties de matrice à 0, `amp.sustain` 1, note tenue ou `amp.release` long |
| kick avec corps réglable | `KICK`, plus `OP 1` en sinus avec une chute de hauteur (enveloppe vers `voice.pitch`) |
| attaque de bruit sur un son FM | `NOISE` ou `PARTICLE`, `source.level` ouvert par une enveloppe libre très courte |
| nappe sous un lead | `STRING MACHINE` à bas niveau, opérateurs par-dessus |
| percussion accordée | `MODAL` ou `STRING` de la source dans le résonateur `MODAL` : deux corps en série |
| voix qui parle dans un filtre | `SPEECH`, `source.morph` promené, filtre `Vowel` ou passe-bande derrière |

- **`source.level` à 0 dans le patch et ouvert par une route** : la
  source devient une couche jouée à la vélocité, à la pression ou par
  une enveloppe.
- **`source.pitch` vaut pour la source seule** : à 12 ou 24 sur les
  modèles à accord, pour les sortir du grave ; à -12 sur `KICK` pour
  un coup plus sourd.
- **En `filter.routing` = `PAR`, la source va toujours au filtre 1** :
  envoyer les opérateurs au filtre 2 (`opN.filter2` à 1) donne un
  filtre pour la source, un pour les opérateurs.

Pièges :

- **Niveau bas** : les modèles sortent sous les opérateurs. Monter
  `amp.level` plutôt que chercher au-delà de `source.level` = 1.
- **Un peu moins d'aigu en `--os 2` et `--os 4`** (1 à 3 dB au-dessus
  de 10 kHz) : régler la brillance dans la cadence de jeu.
- **Changer de modèle pendant une note** le fait repartir de zéro.
- **`SWARM` et `PARTICLE` saturent par construction** : c'est la
  densité (`timbre`) qui les nettoie, pas le niveau.

## Les 32 cases

La source a 32 cases de réglage, toutes de 0 à 1 : quatre pages de huit
encodeurs, la taille d'une machine du Digitone. Le rang d'une case est
sa place : page 1 encodeur A pour la case 1, page 2 encodeur A pour la
case 9, page 4 encodeur H pour la case 32. Les quatre premières
sont `source.harmonics`, `source.timbre`, `source.morph` et
`source.aux` ; les 28 autres s'appellent `source.m5` à `source.m32`. Un
modèle de Plaits ne se sert que des quatre premières.

Les cases 5 à 32 servent aux machines `SWARMER` et `FM DRUM`
(« Machines »), qui donnent à chaque case un nom à elles. Un patch cite
alors la case par ce nom, par exemple `"source.sdep": 0.32` ; une case
qu'il ne cite pas prend la valeur par défaut de la machine.

Trois choses à savoir :

- une case se cite aussi par son rang, `source.m1` à `source.m32`, quel
  que soit le modèle. `source.m1` et `source.harmonics` sont la même
  case : les écrire toutes les deux dans un patch est refusé ;
- chaque case est une destination de modulation comme les autres :
  `{ "source": "lfo1", "dest": "source.m7", "depth": 0.5 }` ;
- dans la fenêtre, une machine a une à quatre pages à son nom
  (`FM DRUM 2/4`), chaque case à sa place, avant la page commune. Pour
  un modèle de Plaits, la page du modèle ne montre que ses quatre
  réglages.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `source.model` | modèle Plaits ou machine joué à côté des opérateurs | `OFF`, `KICK`, `SNARE`, `HAT`, `GRAIN`, `SWARM`, `SPEECH`, `NOISE`, `PARTICLE`, `CHORD`, `ADDITIVE`, `STRING`, `MODAL`, `FM6 A`, `FM6 B`, `FM6 C`, `CHIPTUNE`, `STRING MACHINE`, `SWARMER`, `FM DRUM` | `OFF` |
| `source.pitch` | hauteur de la source par rapport à la note, en demi-tons | -48 à 48 | 0 |
| `source.harmonics`, `source.timbre`, `source.morph` | les trois réglages du modèle | 0 à 1 | 0.5 |
| `source.aux` | de la sortie principale du modèle (0) à sa sortie auxiliaire (1) | 0 à 1 | 0 |
| `source.m5` à `source.m32` | cases 5 à 32 de la source, réservées aux machines, qui les nomment (« Machines », « Réglages ») ; sans effet sur un modèle de Plaits | 0 à 1 | 0 |
| `source.level` | niveau de la source | 0 à 1 | 0.8 |
