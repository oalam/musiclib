# L'arpégiateur

Un arpège est un accord joué note après note au lieu d'être plaqué. Un
arpégiateur le fait à la place des doigts : on tient des notes, il les
égrène en boucle, dans un ordre et à une vitesse choisis. Celui de
mr-brain est calé sur l'horloge de la DT2 et joue sur la track
sélectionnée : une ligne de basse ou une séquence mélodique tient toute
seule pendant que les mains règlent autre chose. Le mode s'appelle
`ARPG` et s'ouvre par PATTERN.

Trois étages s'ajoutent au principe de base. Le **motif** donne un
rythme à l'arpège (accents, silences, notes liées, ratchets) au lieu
d'une note par division. L'**accord** fait qu'un seul pad apporte trois
ou quatre notes, prises dans la gamme de la banque. La **progression**
déplace cet accord tout seul, de mesure en mesure. Les trois se
combinent, et 16 presets rappellent une combinaison d'un pad.

Exemple : DT2 à 160 BPM, banque D en la# phrygien, SELECT + pad 10.
PATTERN : l'étiquette passe à `ARPG`. Les pads la#, réb et fa tenus,
division 1/16, ordre montant, 2 octaves : la track 10 joue la# réb fa
la# réb fa sur deux octaves, une note toutes les
60 / 160 / 4 = 94 ms. NOTE REPEAT : les doigts se lèvent, l'arpège
continue. PATTERN tenu, encodeur 4 sur `ACID` : la même suite de notes
prend un rythme de ligne acid. Pad 6, PATTERN toujours tenu : le preset
`NAPP` remplace tout par des notes longues en croches.

## Entrer, sortir

| Geste | Effet |
|---|---|
| PATTERN | entre en `ARPG` ; LED allumée |
| PAD MODE | sort vers le clavier `KEYS` |
| SHIFT + PATTERN | passe au séquenceur `ASEQ`, les notes restent (« Le séquenceur ») |
| SHIFT + PAD MODE, SCENE | sort vers `SEQ`, vers le synthé |
| DUPLICATE + PAD MODE, transport lancé | fige 8 mesures de l'arpège dans la `SEQ` de la track et entre en `SEQ` (« Le séquenceur SEQ ») |

- **Un arpège maintenu continue en fond** quand on sort (NOTE REPEAT
  allumé) : PATTERN clignote au temps, les pads du nouveau mode n'y
  ajoutent pas de note. PATTERN y revient avec les mêmes notes. Pour
  l'arrêter : revenir en `ARPG`, puis NOTE REPEAT. Sans maintien,
  l'arpège s'arrête à la sortie.

- Les pads sont ceux du clavier : même disposition, même gamme, même
  octave (« Le clavier »). L'arpège joue la track sélectionnée.
- Un appui est « bref » s'il dure moins de 300 ms et qu'aucun réglage
  n'a été touché pendant qu'il était tenu : régler la config puis
  relâcher PATTERN ne fait pas sortir.
- **Sortir coupe l'arpège et son maintien.**
- **Transport arrêté, il n'y a pas d'arpège** : les pads jouent comme
  au clavier.

## Jouer

- **Les pads tenus forment l'arpège.** Ils ne sonnent pas ensemble : une
  note par division, la première sur la division la plus proche, les
  suivantes calées sur la mesure de la DT2.
- **L'encodeur maître, PATTERN tenu**, choisit la division, de 1/4 à
  1/64 ; PATTERN relâché, c'est l'entrée `DIV` du menu (bouton
  d'écran 5). C'est la même que celle du note repeat et du
  séquenceur (« Quantize, swing, note repeat »).
- **La force se règle en tenant** : appuyer plus fort que la frappe
  sur un pad accentue sa note dans l'arpège. La vélocité de la frappe
  est un plancher : relâcher le doigt y ramène, sans descendre en
  dessous (v0.89.2).
- **NOTE REPEAT est le maintien** (LED allumée) : l'arpège continue
  pads relâchés.
- **Les pads disent ce qui joue** (v0.89.1) : le pad de la note que
  l'arpège joue s'allume à sa couleur pleine le temps du pas. C'est le
  pad de la note entendue, pas forcément celui qu'on tient : avec un
  accord (`CHRD`), une progression ou la mélodie d'`ASEQ`, la lumière
  court sur le clavier. Une note hors des 16 pads allume le pad de la
  même note à une autre octave. Les pads tenus dans l'arpège sont
  éteints tant que leur note ne joue pas ; les autres gardent leur
  lumière de repos. En `ASEQ`, les pads montrent les 16 pas ; le
  clavier, et donc ce clignotement, se voit NAVIGATE tenu.

| Avec le maintien | Effet |
|---|---|
| un pad frappé, aucun autre tenu | remplace les notes |
| un pad frappé pendant qu'un autre est tenu | s'ajoute aux notes |

**Vider l'arpège** (v0.89.1) : ERASE bref, des notes dans l'arpège,
les en sort toutes, pads tenus compris ; l'écran écrit `ARP CLEAR`. Le
maintien et la config restent, un pad frappé relance l'arpège. ERASE
agit en deux temps : sans note dans l'arpège, il vide la boucle de
gestes comme avant (« La boucle de gestes »).

Pour poser un nouvel accord sous maintien : poser tous les doigts et
les tenir un instant avant de relâcher. Des doigts qui arrivent l'un
après l'autre en se relâchant entre-temps donnent une seule note, la
dernière.

Les encodeurs gardent leur rôle pendant que l'arpège joue : filtre,
réverbe, niveau de la track (« Tracks et encodeurs »).

## La config : PATTERN tenu

PATTERN tenu, les écrans montrent la config de l'arpège et les 8
encodeurs la règlent. Relâché, ils retrouvent la track.

![PATTERN tenu : divisions en haut, les 8 réglages en bas, le motif LONG dessiné à droite, les pads en banque de presets](img/18-arpege.png)

| Encodeur | Nom | Valeurs | Rôle |
|---|---|---|---|
| 1 | `ORD` | `UP`, `DOWN`, `UPDN`, `PLAY`, `RAND` | ordre : montant, descendant, aller-retour, ordre d'appui, aléatoire |
| 2 | `OCT` | 1 à 3 | nombre d'octaves parcourues |
| 3 | `GATE` | 10 à 100 %, par pas de 5 | durée de chaque note, en part de la division |
| 4 | `MOT` | `OFF`, puis les 12 motifs | rythme de l'arpège |
| 5 | `INV` | `OFF`, `1`, `2`, `FIX` | renversement des accords |
| 6 | `CHD` | `OFF`, `TRI`, `7TH`, `SUS2`, `SUS4`, `PWR` | un pad = un accord |
| 7 | `PRG` | `OFF`, puis les 6 progressions | suite d'accords |
| 8 | `BAR` | 1/2, 1, 2, 4, 8 mesures | durée de chaque accord de la progression |

- Chaque encodeur est borné : il s'arrête à sa première et à sa
  dernière valeur.
- Tous ces réglages et la division sont gardés dans la session du
  projet.
- Un `GATE` de 50 % en 1/16 à 160 BPM donne des notes de
  0,5 × 94 = 47 ms ; à 100 %, les notes se touchent.

## Les motifs

Avec `MOT` sur `OFF`, l'arpège joue une note par division. Un motif
remplace cette régularité par une ligne de 1 à 16 pas, dessinée sur
l'écran droit quand PATTERN est tenu.

| Dans la config | Sur l'écran | Pas |
|---|---|---|
| `X` | colonne pleine | note accentuée, à la vélocité du pad |
| `x` | demi-colonne | note à 70 % de la vélocité du pad |
| `.` | point | silence |
| `-` | trait | liée : la note précédente dure un pas de plus |
| `r` / `R` | colonne fendue en 2 | ratchet double : la note jouée 2 fois dans le pas ; `R` accentué |
| `t` / `T` | colonne fendue en 3 | ratchet triple |
| `?` | demi-colonne vide | note jouée une fois sur deux, tirée à chaque passage |

Les 12 motifs de la config :

| Nom | Ligne | Idée |
|---|---|---|
| `GALO` | `X.xx X.xx X.xx X.xx` | galop |
| `OFFB` | `..x. ..x. ..x. ..x.` | contretemps |
| `TRES` | `X..x ..x. X..x ..x.` | tresillo 3-3-2 |
| `A332` | `XxxX xxXx XxxX xxXx` | continu, accents en 3-3-2 |
| `SYNC` | `x.xX .x.x X.x. .xX.` | syncopes |
| `ROLL` | `X.x. X.x. X.xx Xxxx` | roulement en fin de mesure |
| `LONG` | `X--- x-x- X--- xxx-` | notes tenues |
| `ACID` | `X-.x x.X- .xx. X.x-` | ligne acid, liées et silences |
| `RATC` | `X.xr X.xx X.xr X.rT` | galop à ratchets |
| `HASA` | `X.?x ?.x? X.?x ?.??` | galop troué au hasard |
| `CINQ` | `X.xx.` | 5 pas contre la mesure |
| `DOUZ` | `X.xx X.x. X.xr` | 12 pas : 3 temps contre 4 |

- **Sur un silence, la note attend.** Ni un silence ni une liée ne
  consomment de note : toutes les notes tenues finissent par sonner,
  dans l'ordre. Le motif donne le rythme, pas le choix des notes.
- **Le motif tourne depuis le départ du transport**, pas depuis la
  frappe : en 1/16, un motif de 16 pas tient exactement une mesure de
  la DT2, et son premier pas tombe sur le premier temps.
- **Un motif plus court tourne contre la mesure.** `CINQ` (5 pas)
  retrouve le premier temps après 5 × 16 = 80 pas, soit 80 / 16 =
  5 mesures. `DOUZ` (12 pas) après 48 pas, soit 48 / 16 = 3 mesures.
- **Un ratchet** joue une seule note de l'arpège, en coups égaux ; le
  `GATE` s'applique à chaque coup. En 1/16 à 160 BPM, un ratchet triple
  donne trois coups espacés de 94 / 3 = 31 ms.
- **La division compte** : un motif de 16 pas dure deux mesures en
  1/8, une demi-mesure en 1/32.

Les motifs s'écrivent dans `arp.motifs` de `config/default.yaml`.

## Les accords

Avec `CHD` sur `OFF`, chaque pad tenu apporte sa note. Sinon **un pad =
un accord**, construit sur la note du pad avec les notes de la gamme de
la banque, et l'arpège en joue les notes.

| `CHD` | Notes | En la# éolien, sur le pad la# |
|---|---|---|
| `TRI` | fondamentale, tierce, quinte | la# réb fa |
| `7TH` | plus la septième | la# réb fa lab |
| `SUS2` | fondamentale, seconde, quinte | la# do fa |
| `SUS4` | fondamentale, quarte, quinte | la# mib fa |
| `PWR` | fondamentale, quinte, octave | la# fa la# |

- **L'accord suit la gamme** : la tierce est mineure ou majeure selon
  ce que la gamme contient au-dessus de ce pad. En la# éolien, `TRI`
  sur le pad réb donne réb fa lab, un accord majeur. Aucune fausse note
  possible.
- **Un doigt suffit.** Plusieurs pads tenus ajoutent leurs accords.
- L'accord se combine avec l'ordre, les octaves et le motif.

### Renversements

`INV` change l'étagement des notes de l'accord, pas ses notes.

| `INV` | Effet | `TRI` sur la# |
|---|---|---|
| `OFF` | l'accord part de sa fondamentale | la# réb fa |
| `1` | la note la plus basse monte d'une octave | réb fa la# |
| `2` | les deux plus basses montent | fa la# réb |
| `FIX` | toutes les notes restent dans l'octave qui part du pad tenu | selon l'accord |

`FIX` sert sous une progression : les accords s'enchaînent sans sauter
de registre, et avec `CHD OFF` la ligne de basse reste dans la même
octave.

## Les progressions

`PRG` fait suivre au pad tenu une suite de degrés, toute seule, calée
sur le transport. Le chiffre 1 est la note du pad ; les degrés 2 à 4
sont pris au-dessus, 5 à 7 en dessous, pour que la suite tourne autour
du pad au lieu de monter d'une octave.

![Progression 1637 sur la tonique en la# phrygien : second accord, le 6 en inverse, Gb](img/18-progression.png)

| `PRG` | Degrés | Sur la# en phrygien |
|---|---|---|
| `1637` | 1, 6, 3, 7 | la#, fa#, do#, sol# |
| `1765` | 1, 7, 6, 5 | cadence andalouse : la#, sol#, fa#, fa |
| `1645` | 1, 6, 4, 5 | la#, fa#, ré#, fa |
| `1474` | 1, 4, 7, 4 | la#, ré#, sol#, ré# |
| `1516` | 1, 5, 1, 6 | la#, fa, la#, fa# |
| `1716` | 1, 7, 1, 6 | la#, sol#, la#, fa# |

- **`BAR`** donne la durée de chaque accord. `1637` avec `BAR` à 2 :
  4 accords × 2 mesures = 8 mesures par tour, soit 8 × 1,5 = 12 s à
  160 BPM (une mesure dure 4 × 60 / 160 = 1,5 s). Avec `BAR` à 8 :
  4 × 8 = 32 mesures, une phrase entière.
- **Calée sur le transport** : l'accord joué dépend de la mesure en
  cours, pas de l'instant où le pad a été posé. Deux soirs de suite, la
  mesure 9 joue le même accord.
- **Un autre pad décale toute la suite** : `1637` sur le pad fa part de
  fa.
- **Avec `CHD OFF`**, c'est la note seule qui se déplace : une ligne de
  basse qui suit la grille d'accords.
- **À l'écran** : tant qu'une progression joue, le bandeau gauche
  montre ses degrés à la place de la banque, celui en cours en vidéo
  inverse, puis le nom de l'accord (`1 6 3 7  Gb`). Plusieurs pads
  tenus : l'accord du premier.

Piège : la progression ne déplace que la track de l'arpège. Un stab ou
une nappe du pattern de la DT2 ne suit pas et peut frotter contre
certains accords.

Les progressions s'écrivent dans `arp.progressions` de
`config/default.yaml`.

## Les presets

PATTERN tenu, les 16 pads sont une banque de presets : tous les
réglages d'un coup.

| Geste, PATTERN tenu | Effet |
|---|---|
| pad n | rappelle le preset n |
| SHIFT + pad n | écrit les réglages courants dans l'emplacement n, sous le nom `U` + numéro (`U03`) |

| LED du pad | Emplacement |
|---|---|
| faible | occupé |
| pleine | le preset en cours |
| éteinte | vide |

- **Un preset contient** : ordre, octaves, gate, division, motif,
  renversement, accord, progression et sa durée. Pas les notes tenues
  ni la track.
- **L'écriture ne demande pas de confirmation** et écrase ce qu'il y
  avait.
- **Pendant l'appui, les pads ne jouent pas.** Pour changer de preset
  sans trou, garder l'arpège avec le maintien.
- **16 emplacements communs à tous les projets.** Les 8 presets de la
  config remplissent les pads 1 à 8 ; un emplacement écrit depuis la
  MK2 l'emporte sur celui de la config. Ils sont gardés dans
  `state/arp-presets.json` et échangés avec le Pi (« Le Pi »).

| Pad | Preset | Contenu |
|---|---|---|
| 1 | `ACD1` | montant, 1 octave, gate 60, 1/16, motif `ACID` |
| 2 | `GAL2` | montant, 2 octaves, gate 50, 1/16, `GALO` |
| 3 | `TRIB` | aller-retour, 2 octaves, gate 40, 1/16, `A332` |
| 4 | `CTPS` | ordre d'appui, 1 octave, gate 50, 1/16, `OFFB` |
| 5 | `RUSH` | montant, 3 octaves, gate 30, 1/32, `ROLL` |
| 6 | `NAPP` | aller-retour, 1 octave, gate 100, 1/8, `LONG` |
| 7 | `HASD` | aléatoire, 2 octaves, gate 50, 1/16, `SYNC` |
| 8 | `TRIO` | montant, 2 octaves, gate 50, 1/16T, sans motif |

## Ce que reçoit la DT2

Des notes ordinaires sur le canal de la track, avec leur vélocité. Elle
ne sait pas qu'un arpégiateur les fabrique. En LIVE REC, l'arpège
s'enregistre donc dans le pattern comme s'il était joué à la main
(« Garder dans la DT2 »). Le swing de la MK2 s'applique à l'arpège : le
régler comme celui du pattern.

## Recettes

| But | Réglages |
|---|---|
| basse acid à une note | un pad tenu, maintien, `ACD1`, puis `CUT` et `RES` aux encodeurs |
| basse qui suit une grille | un pad, `CHD OFF`, `PRG 1637`, `BAR` 2, `INV FIX`, motif `GALO` |
| nappe arpégée | `NAPP`, `CHD 7TH`, un pad tenu |
| montée de fin de phrase | `RUSH`, trois pads, appuyer de plus en plus fort |
| polyrythmie contre le kick | `CINQ` ou `DOUZ`, un pad, maintien |

Quoi vérifier : PATTERN, trois pads tenus, transport lancé : les trois
notes s'enchaînent sans flam contre le charley de la DT2 ; NOTE REPEAT
puis doigts levés, l'arpège continue ; PATTERN tenu, `MOT` sur `GALO` :
le galop tombe sur les temps de la DT2 ; `CHD TRI` et `PRG 1637`, un
seul pad : l'accord change à chaque mesure et l'écran gauche affiche le
degré en cours ; un appui bref sur PATTERN coupe tout.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `arp.order` | ordre au lancement | `up`, `down`, `updown`, `played`, `random` | `up` |
| `arp.octaves` | octaves au lancement | 1 à 3 | 1 |
| `arp.gate` | durée d'une note, en % de la division | 10 à 100, par pas de 5 | 50 |
| `arp.motif` | motif au lancement | un nom de `arp.motifs`, ou `OFF` | `OFF` |
| `arp.chord` | accord au lancement | `off`, `tri`, `7th`, `sus2`, `sus4`, `pwr` | `off` |
| `arp.inversion` | renversement au lancement | `off`, `1`, `2`, `fix` | `off` |
| `arp.progression` | progression au lancement | un nom de `arp.progressions`, ou `OFF` | `OFF` |
| `arp.bars` | durée d'un accord, en mesures | `1/2`, `1`, `2`, `4`, `8` | `1` |
| `arp.unaccented` | vélocité d'un pas `x`, en % de celle du pad | pourcentage | 70 |
| `arp.raw_per_choice` | course d'encodeur par valeur | unités brutes | 24 |
| `arp.raw_per_gate_step` | course d'encodeur par pas de `GATE` | unités brutes | 12 |
| `arp.motifs` | les motifs : nom de 4 caractères au plus, ligne de 1 à 16 pas | texte | 12 motifs |
| `arp.progressions` | les progressions : nom de 4 caractères au plus, suite de degrés 1 à 7 | listes | 6 progressions |
| `arp.presets` | les presets de départ, dans l'ordre des pads | 16 au plus | 8 presets |
