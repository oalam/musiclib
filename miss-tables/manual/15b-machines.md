# Machines : `SWARMER` et `FM DRUM`

Un modèle de Plaits se règle avec quatre boutons : c'est une recette
toute faite, on en dose le caractère. Une machine est un instrument
complet logé à la même place, avec ses propres pages de réglages, comme
sur un Digitone : `SWARMER` est un essaim de sept oscillateurs
désaccordés (la « supersaw » des nappes et des leads), `FM DRUM` une
boîte à percussions en synthèse FM (grosse caisse, caisse claire,
charleston, tom, cloche). Les deux reprennent, case pour case, les
machines du même nom du Digitone II d'Elektron.

Exemple, patch `perc/fmd-kick-rond` : opérateurs muets, machine
`FM DRUM`, chaque case citée par son nom.

```json
"params": {
  "op1.level": 0.0, "op2.level": 0.0, "op3.level": 0.0, "op4.level": 0.0,
  "amp.attack": 0.0, "amp.sustain": 1.0, "amp.release": 1.2,
  "source.model": "FM DRUM",
  "source.stim": 0.5, "source.sdep": 0.6,
  "source.moda": 0.3, "source.deca": 0.25,
  "source.hold": 0.2, "source.dec": 0.62, "source.body": 0.8,
  "source.tran": 0.15, "source.tlev": 0.35
}
```

## Ce qu'une machine change

Une machine est une valeur de `source.model`, après les modèles de
Plaits dans la liste `MDL`. Elle se joue seule ou sous les opérateurs,
entre dans le filtre 1 et passe par l'ampli de la voix, comme eux. Ce
qui la distingue :

- **Jusqu'à 32 réglages**, sur une à quatre pages de huit encodeurs. La
  place donne la case : page 1 encodeur A pour la case 1, page 4
  encodeur H pour la case 32 (« Source », « Les 32 cases »).
- **Chaque case a trois noms** : un nom court sous le dessin (`SDEP`),
  un nom long écrit au bandeau quand on tourne l'encodeur (`SWEEP
  DEPTH`), un nom de patch (`source.sdep`). Le nom de patch est en
  minuscules, sans point ; quand le nom court revient plusieurs fois, la
  lettre de l'opérateur le suit (`source.deca`, `source.decb`,
  `source.dec` pour le corps).
- **`TUNE` est `source.pitch`**, en page 1 encodeur A. Un demi-ton par
  cran, un centième avec `Maj`, une octave avec `Ctrl`.
- **Dans le patch, une case vaut toujours de 0 à 1**, quelle que soit la
  plage affichée. Une valeur lue à l'écran se divise par 127 : `SDEP`
  à 76 s'écrit `"source.sdep": 0.6` (76 / 127 = 0,598). Une case à
  crans partage la course en parts égales : `M.OCT` à -1, cran 2 sur 3,
  s'écrit 0.5.
- **Une case absente du patch prend le défaut de la machine**, pas zéro.
- **Changer de machine à l'encodeur `MDL` remet les 32 cases aux
  défauts de la nouvelle** : une case n'a pas le même sens d'une machine
  à l'autre. D'un modèle de Plaits à un autre, rien n'est remis.
- **Pas d'enveloppe de sortie propre** : c'est l'ampli de la voix qui
  ouvre et ferme le son. Voir « L'ampli décide de la fin » plus bas,
  c'est le piège principal des percussions.

Une route de modulation vise une case par son nom (`"dest":
"source.sdep"`) ou par son rang (`source.m3`). Elle garde sa case quand
la machine change : une route vers `source.m2` module `SWRM` sur
`SWARMER` et `STIM` sur `FM DRUM`.

## Les pages dans la fenêtre

Le module `SRC` montre les pages de la machine, puis la page commune.
`FM DRUM` en a quatre, titrées `FM DRUM 1/4` à `FM DRUM 4/4` ;
`SWARMER` une seule, `SWARMER 1/1`. La page commune garde `MDL` en
première case et `LVL` en dernière ; `PIT` n'y est plus, puisque `TUNE`
est sur la page 1.

![Page 1 de FM DRUM, patch fmd-kick-rond](img/15b-icone-page-fmdrum-1.svg)

Trois repères, repris de l'écran du Digitone :

- **Points de page** : une colonne de points au bord droit de l'écran
  droit, un par page du module (cinq pour `FM DRUM` : quatre pages et
  la page commune). Le point de la page affichée est un carré.
- **Encodeur tourné** : le bandeau écrit le nom long et la valeur à la
  place du nom du patch (`SWEEP DEPTH=76`), et la valeur prend la place
  du nom court sous le dessin. Le nom revient une seconde après le
  dernier cran. Les quatre lettres ne sont donc jamais seules : le nom
  complet arrive au moment où l'on touche au réglage.
- **Case sans réglage** : vide, sans tiret ni cadre. Un cadre en
  pointillé garde son sens habituel, « réglage au neutre ».

Ces trois repères ne valent pour l'instant que dans le module `SRC` ;
les autres modules les recevront plus tard.

## `SWARMER`

Un oscillateur principal au centre, et autour de lui un essaim de six
oscillateurs rangés en trois paires, l'un au-dessus de la note, l'autre
autant au-dessous. Tant que l'essaim est accordé, on entend un seul
son ; désaccordé, les sept battent entre eux et le son s'élargit.

![Page de SWARMER, patch swarmer](img/15b-icone-page-swarmer.svg)

| Enc. | Court | Nom long | Ce qu'il fait |
|---|---|---|---|
| A | `TUNE` | Tune | hauteur de la machine, en demi-tons |
| B | `SWRM` | Swarm Waveform | forme des six oscillateurs de l'essaim |
| C | `DET` | Swarm Detune | écart de l'essaim autour de la note |
| D | `MIX` | Swarm Mix | niveau de l'essaim ; 0 = principal seul |
| E | `M.OCT` | Main Octave | octave du principal : 0, -1, -2 |
| F | `MAIN` | Main Waveform | forme du principal |
| G | `ANIM` | Swarm Animation | mouvement lent des écarts |
| H | `N.MOD` | Noise Modulation | hauteur de l'essaim bousculée par un bruit |

`DET` et `MIX` partagent un dessin large : sept barres, dont l'écart
suit `DET` et la hauteur `MIX`.

### Repères chiffrés

- **Formes** (`SWRM`, `MAIN`) : sinus à 0, triangle à 40, scie à 80,
  carré à 120, fondus entre deux voisines. De 120 à 127, le carré est
  tenu.
- **Écarts** : les trois paires sont à 1, 0,62 et 0,27 fois l'écart de
  la plus large. Celui-ci vaut 0,3 demi-ton à `DET` 64 (± 30 centièmes)
  et 0,8 demi-ton à 127. La course est douce jusqu'à 64 (au carré),
  droite au-delà.
- **Resserrement dans le grave** : sous le la 2 (110 Hz, `TUNE`
  compris), l'essaim se resserre de moitié par octave, jusqu'au quart.
  À 55 Hz, `DET` 64 donne ± 15 centièmes. Sans cela, un accord grave
  tourne au bruit (écoute du 2026-12-26).
- **`ANIM`** : trois LFO cachés, un par paire, à 0,31, 0,53 et 0,83 Hz.
  À fond, l'écart d'une paire bouge de la moitié de sa valeur plus
  0,08 demi-ton : `ANIM` s'entend donc même à `DET` 0.
- **`N.MOD`** : un bruit lent (passe-bas à 30 Hz) par oscillateur de
  l'essaim, de l'ordre d'un demi-ton à fond.
- **Niveaux** : à `MIX` 127, l'essaim a la puissance du principal.

### Régler un essaim

| Pour obtenir | Réglages |
|---|---|
| une nappe large | `SWRM` et `MAIN` à 80 (scie), `DET` 64 à 72, `MIX` 100 à 127, `ANIM` 30 à 60, attaque et relâchement longs à l'ampli, un passe-bas |
| un lead chaud | `SWRM` 68, `M.OCT` -1, `DET` 58, `ANIM` 56, `voice.pitch` + 12, filtre ouvert par `env1` et la vélocité, vibrato en retard par un LFO vers `source.pitch` ; l'essaim nu, filtre grand ouvert, sonne froid |
| une basse chaude | `M.OCT` -1 et `MAIN` vers 24 (presque sinus) pour le fondamental, essaim en scie serré au-dessus (`DET` 40, `MIX` 84), un passe-bas en échelle poussé que `env1` referme à chaque note |
| un son sombre et mouvant | `SWRM` 40 (triangle), `MAIN` 0 (sinus), `M.OCT` -1, `ANIM` haut, un peu de `N.MOD` |
| un seul oscillateur | `MIX` 0 : le principal seul, sans battement |

### Pièges

- **Les phases de l'essaim partent au hasard** à chaque note, celle du
  principal de zéro. Deux notes identiques ne battent pas pareil ; deux
  rendus du même patch sont identiques (tirage à graine fixe).
- **Sortie au centre** : la largeur vient des battements, pas d'une
  image stéréo. Un `CHOR` ou la réverbe du bus l'ouvrent.
- **Ne pas confondre avec `SWARM`**, le modèle de Plaits voisin dans la
  liste : un nuage de grains, autre principe, quatre réglages.
- **Un glissement de note monte par marches de 0,3 ms** : la hauteur
  est relue toutes les 16 échantillons.

## `FM DRUM`

Trois couches qui se règlent à part et sortent ensemble :

1. **Le corps** : trois opérateurs en modulation de phase. C porte le
   son, A et B le modulent (ou B sort à côté, selon l'algorithme). Sa
   hauteur part de haut et retombe sur la note : c'est le « piou » d'une
   grosse caisse. Il peut être replié (`FOLD`).
2. **Le bruit** : blanc ou en grains clairsemés, avec sa propre chute.
   C'est le timbre d'une caisse claire, le corps d'un charleston.
3. **Le transitoire** : un extrait très court (21 ms au plus) joué à la
   frappe : clic, impulsion, salve de bruit. C'est l'attaque.

Le bruit et le transitoire passent ensemble dans un filtre de bande
(`BASE`, `WDTH`) ; le corps n'y passe pas.

### Page 1 : hauteur, algorithme, formes

| Enc. | Court | Nom long | Ce qu'il fait |
|---|---|---|---|
| A | `TUNE` | Tune | hauteur de la machine |
| B | `STIM` | Sweep Time | durée de la descente de hauteur |
| C | `SDEP` | Sweep Depth | hauteur de départ de la descente |
| D | `ALGO` | Algorithm | câblage des trois opérateurs, 1 à 7 |
| E | `OP.C` | Operator C Wave | forme du porteur |
| F | `OP.AB` | Operator AB Wave | forme des modulateurs |
| G | `FDBK` | Feedback | réinjection, sur les opérateurs que l'algorithme marque |
| H | `FOLD` | Fold | repli du corps |

Les sept algorithmes, dessinés dans la case `ALGO` (double bordure =
opérateur réinjecté, trait vers le bas = B à la sortie) :

| `ALGO` | Câblage | Réinjection |
|---|---|---|
| 1 | A et B modulent C | B |
| 2 | A et B modulent C | A et B |
| 3 | B module A et C, A module C | B |
| 4 | chaîne : B module A, A module C | B |
| 5 | A module C ; B second porteur | B |
| 6 | A module C ; B second porteur | A |
| 7 | A module C ; B second porteur | A et B |

Dans les algorithmes 5 à 7, B sort à côté du corps, hors repli et hors
enveloppe du corps : `MOD` B est alors son niveau, `DEC` et `END` son
enveloppe. Il s'entend même avec `LEV` à 0. C'est le second timbre
d'une caisse claire ou d'un tom.

Les formes `OP.C` et `OP.AB` glissent entre six séries d'harmoniques :
sinus (0), scie, scie réduite à 8 harmoniques, carré, carré réduit aux
impairs jusqu'à 7, cloche (127, partiels inégaux). Le dessin montre le
cycle réel.

### Page 2 : les deux modulateurs

![Page 2 de FM DRUM](img/15b-icone-page-fmdrum-2.svg)

| Enc. | Court | Nom long | Ce qu'il fait |
|---|---|---|---|
| A, E | `RATIO` | Ratio A, Ratio B | fréquence du modulateur par rapport à C, de 0.25 à 16.00 |
| B, F | `DEC` | Decay A, Decay B | durée de la chute de la modulation |
| C, G | `END` | End A, End B | niveau où la chute s'arrête |
| D, H | `MOD` | Mod A, Mod B | dose de modulation |

Chaque modulateur a sa petite enveloppe : elle part du plein niveau,
tombe en `DEC` et s'arrête à `END`. Avec `END` à 0, la modulation n'est
qu'un éclat à la frappe ; avec `END` haut, le timbre reste riche toute
la note. `DEC` et `END` partagent un dessin large, la chute vers son
niveau de fin.

### Page 3 : le corps

| Enc. | Court | Nom long | Ce qu'il fait |
|---|---|---|---|
| A | `HOLD` | Body Hold | durée tenue au plein niveau avant la chute |
| B | `DEC` | Body Decay | durée de la chute du corps ; 127 = infini |
| C | `PH.C` | Phase C | phase de départ de C, 0 à 90 degrés ; 91 = libre |
| D | `LEV` | Body Level | niveau du corps (`source.body` dans le patch) |
| G | `NRST` | Noise Reset | le bruit repart du même tirage à chaque note |
| H | `NRM` | Noise Ring Mod | le bruit est multiplié par C |

Les encodeurs E et F n'ont pas de réglage : leurs cases sont vides.
`PH.C` à 0 fait partir le sinus de zéro, sans clic ; à 90, il part de
son sommet et l'attaque claque. À 91, C tourne sans être remis à zéro :
chaque frappe diffère un peu.

### Page 4 : bruit, transitoire, filtre

| Enc. | Court | Nom long | Ce qu'il fait |
|---|---|---|---|
| A | `NHLD` | Noise Hold | durée tenue du bruit avant sa chute |
| B | `NDEC` | Noise Decay | durée de la chute du bruit |
| C | `TRAN` | Drum Transient | choix du transitoire, fondu entre deux voisins |
| D | `TLEV` | Transient Level | niveau du transitoire |
| E | `BASE` | Filter Base | pied de la bande : passe-haut |
| F | `WDTH` | Filter Width | largeur de la bande au-dessus du pied |
| G | `GRAN` | Noise Grain | du bruit blanc (0) au grain clairsemé |
| H | `NLEV` | Noise Level | niveau du bruit |

Les huit transitoires, le long de `TRAN` : clic de 0,1 ms (0), sinus
amorti à 800 Hz, sinus amorti à 3,5 kHz, salves de bruit de 2, 5, 10 et
20 ms, salve de 20 ms assombrie à 2 kHz (127). Ils sont calculés au
lancement, sans fichier.

### Repères chiffrés

Valeurs lues à l'écran, de 0 à 127.

| Réglage | 0 | 32 | 64 | 96 | 127 |
|---|---|---|---|---|---|
| `STIM`, constante de temps de la descente | 1 ms | 4,8 ms | 23 ms | 110 ms | 500 ms |
| `SDEP`, départ au-dessus de la note | 0 | 18 demi-tons | 36 | 54 | 72 |
| `DEC` A et B, `NDEC`, temps à -60 dB | 5 ms | 29 ms | 163 ms | 0,93 s | 5 s |
| `DEC` du corps, temps à -60 dB | 10 ms | 57 ms | 325 ms | 1,9 s | infini |
| `HOLD`, `NHLD` | 0 | 63 ms | 254 ms | 571 ms | tant que la note est tenue |
| `BASE`, pied du filtre | 20 Hz | 114 Hz | 650 Hz | 3,7 kHz | 18 kHz |
| `WDTH`, largeur | 0 octave | 2,5 | 5 | 7,6 | 10 (plafond 20 kHz) |

D'où viennent ces chiffres : `STIM` = 1 ms x 500^v, `SDEP` = 72 x v
demi-tons, chutes = 5 ms x 1000^v (10 ms pour le corps), `HOLD` = v² x
1 s, `BASE` = 20 Hz x 1000^v, avec v = valeur / 127. Exemple : `STIM`
64 donne 1 ms x 500^0,504 = 22,9 ms.

Autres repères : `MOD` à fond déplace la phase de 1,3 cycle (dose au
carré) ; `FDBK` à fond de 0,45 cycle ; `GRAN` à fond laisse environ
47 grains par seconde ; le filtre est à 12 dB par octave de chaque
côté.

### L'ampli décide de la fin

La machine n'a pas d'enveloppe de sortie : le corps et le bruit ont
leurs chutes, mais c'est `amp.*` qui ferme la voix. Une note de
percussion est courte (50 ms sur un pad), et dès qu'elle est relâchée,
`amp.release` coupe ce qui reste.

Règle pour un patch de percussion : `amp.attack` à 0, `amp.sustain`
à 1, et un `amp.release` plus long que la chute la plus longue de la
machine. Le kick `fmd-kick-rond` a `DEC` à 79 (environ 0,7 s) et
`amp.release` à 1,2 s. Un `amp.release` court fait au contraire un bon
étouffoir : `fmd-charley-ferme` le pose à 0,1 s, `fmd-charley-ouvert`
à 0,6 s.

`DEC` à 127 (infini) et `HOLD` à 127 tiennent tant que la note est
tenue : la machine devient un son tenu, fermé par le relâchement de
l'ampli.

### Recettes

| Pour obtenir | Réglages |
|---|---|
| un kick rond | `STIM` 64, `SDEP` 76, `ALGO` 1, `MOD` A 38 et `DEC` A 32 (un éclat à la frappe), `HOLD` 25, `DEC` 79, clic léger (`TRAN` bas, `TLEV` 44) |
| un kick sec | descente plus courte et plus profonde (`STIM` 48, `SDEP` 88), `DEC` 60, `amp.release` 0,5 s |
| un kick dur | ajouter `FOLD` 40 à 60 et un peu de `FDBK` ; baisser `source.level`, le repli monte le niveau |
| un kick à longue queue | `HOLD` 58, `DEC` 100, `END` A au-dessus de 0 pour garder du grain dans la queue, `amp.release` 2,5 s |
| une caisse claire | `TUNE` + 12, `ALGO` 5 (B second porteur à `RATIO` 1.50), corps court (`DEC` 54), bruit fort (`NLEV` 92, `NDEC` 58) dans une bande large (`BASE` 44, `WDTH` 100), salve de bruit en transitoire |
| un charleston fermé | calé sur un charley fermé de 909 : `TUNE` + 35, `ALGO` 2, rapports bas (`RATIO` A 1.71, B 2.83), `MOD` A 90 et B 70 en éclat (`DEC` 40, `END` bas), `FDBK` 90, `FOLD` 30, corps très court (`DEC` 22), bruit en grains (`NLEV` 79, `GRAN` 33) entre 0,6 et 18 kHz, `amp.release` 0,1 s |
| un charleston ouvert | calé sur un charley ouvert de 909 : `TUNE` + 19, `ALGO` 3, `RATIO` A 12.00 et B 9.01, `OP.C` 81, `FDBK` 78, `FOLD` 25, corps tenu (`HOLD` 19, `DEC` 78), bruit fort mais grave (`NLEV` 127 entre 0,45 et 9 kHz : `BASE` 57, `WDTH` 56), salve de bruit en transitoire (`TRAN` 81, `TLEV` 85). Le piège est l'aigu : un charley de 909 a son énergie entre 2 et 8 kHz et retombe au-dessus de 10 kHz ; un charley FM centré vers 10 kHz sonne agressif |
| un tom | le kick, `TUNE` + 7, descente peu profonde (`SDEP` 34) et plus lente |
| une cloche | `OP.C` 127, `SDEP` 0, `RATIO` A 3.50 avec `END` A au-dessus de 0, `DEC` du corps 98 |

### Caler un patch sur un sample

`tools/cale_fmdrum.py` cherche les réglages de la machine qui se
rapprochent le plus d'un sample de référence. La machine ne lit pas de
sample : la référence est une cible de spectre et de chute. Le script
tire 500 jeux de réglages, rend chacun, mesure son écart au sample
(énergie par 16 bandes de 300 Hz à 20 kHz, sur 3 fenêtres de temps
depuis l'attaque), puis affine les six meilleurs par petites
retouches. Il écrit le patch le plus proche et son écart moyen en dB.

```bash
../scripts/.venv/bin/python tools/cale_fmdrum.py \
    "$HOME/Documents/samples/solaris/07 HAT/HH 909 5 sr2.wav" \
    patches/perc/fmd-charley-ouvert.json            # son long
../scripts/.venv/bin/python tools/cale_fmdrum.py \
    "$HOME/Documents/samples/solaris/07 HAT/HH 909 1 sr2.wav" \
    patches/perc/fmd-charley-ferme.json --court     # son bref
```

`--court` resserre les fenêtres de mesure (70 ms au lieu de 180) et
pose un `amp.release` de 0,1 s. `--bruit 60` plafonne `NLEV`.
`--tirage` et `--tours` règlent l'effort ; une recherche prend une
vingtaine de secondes. Trois limites : le calage porte sur une seule
note (la 33, première de la phrase de l'outil de rendu) ; `SDEP` reste
à 0, le script ne sert donc pas pour un kick ; l'écart ne descend
guère sous 2 dB, la FM approche un spectre, elle ne recopie pas un
enregistrement. Les deux charleys de la bibliothèque sont à 2,19 et
1,92 dB de leur référence.

### Pièges

- **Toutes les cases à 0, la machine se tait** (`LEV` à 0). Un patch
  qui ne cite pas une case reçoit son défaut, donc un patch réduit à
  `"source.model": "FM DRUM"` sonne ; mais écrire `"source.body": 0`
  coupe le corps.
- **Le balayage porte les trois opérateurs**, pas seulement C : les
  rapports restent justes pendant la descente.
- **Le repli et la FM replient dans l'aigu** : la machine tourne à
  48 kHz sans suréchantillonnage propre. Sur un charleston, c'est du
  bruit de plus ; sur une cloche aiguë, cela peut s'entendre.
- **Les niveaux sautent toutes les 0,33 ms**, sans glissement : une
  route rapide vers `LEV` ou `NLEV` fait des marches.
- **Sans `NRST`, chaque voix a son bruit** : deux frappes diffèrent.
  Avec `NRST`, la caisse est la même à chaque coup, « comme un
  sample ».
- **`RATIO` est continu**, de 0.25 à 16.00, et non une liste de
  rapports : un rapport entier se pose à la main (1.00, 2.00, 3.50).

## Les patchs des machines

Quatorze instruments. Écoutés le 2026-12-26 : les deux charlestons ont
été calés sur des samples de 909 (« Caler un patch sur un sample »), le
lead et la basse repris pour gagner en chaleur ; les autres sont
retenus tels quels.

| Dossier | Patch | Machine | Ce que c'est |
|---|---|---|---|
| `perc/` | `fmd-kick-rond` | `FM DRUM` | le kick retenu à l'écoute, rond, 0,7 s |
| | `fmd-kick-sec` | | descente courte et profonde, clic franc |
| | `fmd-kick-plie` | | corps replié et réinjecté, plus dur |
| | `fmd-kick-long` | | longue queue, pour un kick qui sert de basse |
| | `fmd-tom` | | tom, une quinte au-dessus |
| | `fmd-caisse` | | caisse claire : corps, second porteur et bruit |
| | `fmd-caisse-grain` | | bruit en grains multiplié par le corps |
| | `fmd-charley-ferme` | | calé à la mesure sur le charley fermé de 909 du pack `solaris` (`HH 909 1`) : chute de 45 ms |
| | `fmd-charley-ouvert` | | calé de même sur le charley ouvert (`HH 909 5`) : énergie entre 2 et 8 kHz, chute de 0,6 s |
| | `fmd-cloche` | | porteur en forme de cloche, tenue longue |
| `pad/` | `nuee` | `SWARMER` | nappe de scies, large, réverbe |
| | `nuee-sombre` | | triangle sur sinus à l'octave basse, mouvante |
| `lead/` | `nuee-scie` | | lead lié : essaim adouci, filtre en échelle ouvert par l'enveloppe et la vélocité, vibrato en retard |
| `bass/` | `nuee-basse` | | sinus à l'octave basse sous un essaim serré, filtre poussé qui se referme à chaque note |

Les patchs d'essai `essais/fm-drum` et `essais/swarmer` restent ceux
des premières écoutes.

## Réglages

`TUNE` est `source.pitch` et le niveau `source.level`, dans la fiche de
« Source ». Toutes les cases valent de 0 à 1 dans le patch ; la plage
est celle que l'écran affiche, le défaut aussi.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `source.swrm` | `SWARMER` : forme de l'essaim, du sinus au carré | 0 à 127 | 80 |
| `source.det` | `SWARMER` : écart de l'essaim | 0 à 127 | 64 |
| `source.mix` | `SWARMER` : niveau de l'essaim | 0 à 127 | 100 |
| `source.moct` | `SWARMER` : octave du principal | 0, -1, -2 | 0 |
| `source.main` | `SWARMER` : forme du principal | 0 à 127 | 80 |
| `source.anim` | `SWARMER` : mouvement des écarts | 0 à 127 | 0 |
| `source.nmod` | `SWARMER` : bruit sur la hauteur de l'essaim | 0 à 127 | 0 |
| `source.stim` | `FM DRUM` : durée de la descente de hauteur | 0 à 127 | 64 |
| `source.sdep` | `FM DRUM` : profondeur de la descente | 0 à 127 | 64 |
| `source.algo` | `FM DRUM` : algorithme | 1 à 7 | 1 |
| `source.opc` | `FM DRUM` : forme du porteur C | 0 à 127 | 0 |
| `source.opab` | `FM DRUM` : forme des modulateurs A et B | 0 à 127 | 0 |
| `source.fdbk` | `FM DRUM` : réinjection | 0 à 127 | 0 |
| `source.fold` | `FM DRUM` : repli du corps | 0 à 127 | 0 |
| `source.ratioa`, `source.ratiob` | `FM DRUM` : rapport de A, de B, compté par rapport à C | 0.25 à 16.00 | 1.00 |
| `source.deca`, `source.decb` | `FM DRUM` : chute de la modulation de A, de B | 0 à 127 | 48 |
| `source.enda`, `source.endb` | `FM DRUM` : niveau de fin de la chute | 0 à 127 | 0 |
| `source.moda`, `source.modb` | `FM DRUM` : dose de modulation de A, de B ; niveau de B porteur | 0 à 127 | 0 |
| `source.hold` | `FM DRUM` : maintien du corps ; 127 = tant que la note est tenue | 0 à 127 | 0 |
| `source.dec` | `FM DRUM` : chute du corps ; 127 = infini | 0 à 127 | 127 |
| `source.phc` | `FM DRUM` : phase de départ de C en degrés ; 91 = libre | 0 à 91 | 0 |
| `source.body` | `FM DRUM` : niveau du corps (`LEV`) | 0 à 127 | 100 |
| `source.nrst` | `FM DRUM` : bruit repris du même tirage à chaque note | 0, 1 | 0 |
| `source.nrm` | `FM DRUM` : bruit multiplié par C | 0, 1 | 0 |
| `source.nhld` | `FM DRUM` : maintien du bruit ; 127 = tant que la note est tenue | 0 à 127 | 0 |
| `source.ndec` | `FM DRUM` : chute du bruit | 0 à 127 | 56 |
| `source.tran` | `FM DRUM` : choix du transitoire | 0 à 127 | 0 |
| `source.tlev` | `FM DRUM` : niveau du transitoire | 0 à 127 | 0 |
| `source.base` | `FM DRUM` : pied du filtre du bruit et du transitoire | 0 à 127 | 0 |
| `source.wdth` | `FM DRUM` : largeur du filtre | 0 à 127 | 127 |
| `source.gran` | `FM DRUM` : du bruit blanc au grain clairsemé | 0 à 127 | 0 |
| `source.nlev` | `FM DRUM` : niveau du bruit | 0 à 127 | 0 |
