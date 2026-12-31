---
tags: [projet, spec, synthese, wavetable, miss-tables]
statut: draft
cree: 2026-12-23
---

# SPEC — miss-tables : synthé à tables d'onde joué par mr-brain

Ce document décrit l'outil : ce qu'il fait aujourd'hui (v0.50.0) et la
cible. Chaque section dit si elle est **en service** ou **cible** (non
codée).

Ce qui n'est pas de la description vit ailleurs :

- [ARBITRAGES.md](ARBITRAGES.md) : les cadrages slice par slice, les
  décisions datées, ce qui a été posé en codant sans confirmation, les
  mesures du banc, les retours d'écoute. Les titres de l'ancienne spec y
  sont gardés mot pour mot : un renvoi « SPEC.md, « Slice 9 : deux
  parties » » du code, du CHANGELOG ou du manuel se lit là.
- [README.md](README.md) : construire, lancer, chiffres du banc.
- [CHANGELOG.md](CHANGELOG.md) : ce que chaque version a livré.
- [manual/](manual/_index.md) : le manuel utilisateur (ce qui marche).
- [HYDRASYNTH.md](HYDRASYNTH.md) (la machine dont on part),
  [VEILLE.md](VEILLE.md) (formats, algorithmes, sources ouvertes),
  [DUAL-VCO.md](DUAL-VCO.md) (machine du Syntakt, usage d'EZBOT),
  [DIGITONE.md](DIGITONE.md) (les quatre machines du Digitone II,
  écrans et gestes).

## En une phrase

Un moteur de synthé à tables d'onde en C++, dans l'esprit de l'Hydrasynth
Desktop en plus évolué (vers le Leviasynth : opérateurs reliés par une
matrice, traitements venus d'autres synthés). C'est un instrument MIDI,
comme la DT2 : `mr-brain` le joue et l'édite depuis la MK2. Le même
moteur tourne sur le Mac (app) et dans une boîte autonome (Pi 5).

```
MK2 --HID--> mr-brain (Python) --MIDI--> DT2
             façade, séquenceur   |
                                  +--MIDI (port virtuel)--> miss-tables (C++)
                                     notes, pression, NRPN,  moteur de synthé
                                     clock, SysEx                 |
                                                                  v
                                              une paire stéréo (2 parties mêlées)
                                                                  |
                              DT2 AUDIO IN <----------------------+
DT2 MAIN OUT --> miss-track (C++) --> sono
                 boucle, transitions, effets
```

**Liaison `mr-brain` ↔ `miss-tables` : tout en MIDI**, par un port
virtuel nommé `miss-tables`.

- En service : notes, pression, molettes, clock et Start.
- Cible : NRPN pour les paramètres, SysEx pour ce qui n'est pas un
  paramètre (charger un patch, créer une route, copier un emplacement de
  matrice, décrire la liste des paramètres, renvoyer les écrans), sur le
  modèle des tables de `miss-track`. Les deux tables restent à écrire
  (question 26).

## Principes

1. **`mr-brain` est seul maître de la MK2.** `miss-tables` n'ouvre jamais
   la MK2 en HID ; les pages d'édition du synthé sont un mode de
   `mr-brain`. `miss-tables` dessine les écrans, `mr-brain` les affiche.
2. **Deux modes, un moteur** : app sur le Mac, boîte autonome sur un
   Pi 5, même câblage logique (port MIDI virtuel des deux côtés). Le
   moteur est sans JUCE ni accès au matériel. Pas de plugin.
3. **Dans la boîte**, `miss-tables` et `mr-brain` tournent sur le Pi 5,
   `miss-track` sur une Daisy. Une seule carte son côté Pi : le DAC Sabre
   I2S, vers les entrées audio de la DT2. Pas de lien audio direct entre
   `miss-tables` et `miss-track` : le synthé passe par la boucle et les
   transitions de `miss-track` via la DT2.
4. **La voix est un assemblage de blocs interchangeables.** Sources,
   traitements d'opérateur, filtres, résonateurs et effets sont des
   classes inscrites dans une table par famille. Ajouter un modèle = une
   classe et une ligne en fin de table, sans toucher au moteur ni au
   format de patch.
5. **Paramètres déclarés, pas câblés.** Chaque paramètre a un nom stable,
   une plage, une valeur par défaut, et dit s'il est continu. Patchs,
   pages d'édition et modulation se construisent sur cette liste. Les
   numéros NRPN viendront d'une table fixe tenue à la main, pas de
   l'ordre de déclaration.
6. **Le séquenceur est celui de `mr-brain`** : pas d'arpégiateur dans le
   moteur. Le LFO à pas reste dans le moteur, il module par voix.
7. **Hors périmètre** : ducking du synthé par le kick (affaire de la DT2
   et de `miss-track`), MPE, entrée audio, édition pas à pas d'un pattern.

## État en un coup d'œil

| En service (Mac) | Cible |
|---|---|
| moteur complet : 16 voix, 4 opérateurs, matrice, mutants, source, 2 filtres, résonateur, modulation, 2 parties, effets et bus | hôte du Pi 5 |
| app Mac : jeu en MIDI, deux écrans de la MK2 dessinés, réglage et sauvegarde au clavier de l'ordinateur | mode d'édition dans `mr-brain`, affichage sur la MK2 |
| outils hors ligne : rendu, banc, export des vignettes vers le manuel | `LINK`, split, « LIVE REC du Pi » |
| bibliothèque de 128 instruments et dossier d'essais | scènes, NRPN et SysEx, unisson, matrice lue à la note, `BEND` |

## Format audio et cadences (en service)

- 48 kHz, blocs de 64 échantillons : 64 / 48 000 = 1,33 ms par bloc.
- **Suréchantillonnage x1, x2 ou x4** du calcul des voix (opérateurs,
  matrice, filtres, résonateur `MODAL`) ; x2 au lancement de l'app. Sync,
  repli et formes à arêtes ne sont pas limités en bande : le repliement
  est laissé au suréchantillonnage. Le cycle calculé (morphing
  spectral et traitements de spectre) garde en x2 et x4 la bande du
  x1, harmoniques sous 24 kHz : son coût ne suit pas le facteur
  (slice 27.D).
- À 48 kHz quel que soit le facteur : la source (par tranches de 16
  échantillons, remontée par interpolation), les résonateurs à cordes et
  FM (pont de cadence), les effets de partie et le bus.
- **Modulation une fois par bloc**, par voix ; niveaux, panoramiques,
  gain et matrice glissent sur le bloc. Exception : une route dont la
  source est un LFO à 20 Hz ou plus se calcule par échantillon quand elle
  vise la hauteur (`voice.pitch`, `opN.ratio`, `opN.detune`,
  `opN.pitch`), un niveau (`opN.level`, `amp.level`) ou
  `opN.position`.
- Effets : coefficients refaits tous les 16 échantillons, valeurs des
  cases lissées sur 15 ms.
- Pas de seuil de charge fixé avant la mesure du Pi 5. Chiffres du Mac :
  README.md.

## Trajet du signal (en service)

```
par voix (16 voix, réservoir commun aux deux parties)

  4 opérateurs <-> matrice 4 x 4        source (Plaits)
  table, 2 mutants, enveloppe                 |
        | niveau de sortie, panoramique,      | au centre
        | part vers le filtre 2               v
        +-----------------------------> filtre 1 / filtre 2
                                        (série ou parallèle)
                                              |
                                            ampli
                                              |
                                        résonateur (Rings)

par partie

  somme des voix -> décimation (48 kHz) -> 8 cases d'insert -> GAIN
                 -> niveau du patch (level)
                 -> niveau et panoramique de la partie -> P

commun

  P ----------------------------------------------> (+) -> overdrive (bus.drive) -> limiteur (app : plafond bus.ceiling) -> sortie
  P x envoi CHOR -> chorus -> C -------------------> (+)
  P x envoi DLY + C x chorus.delay -> delay -> D --> (+)
  P x envoi REV + D x delay.reverb + C x chorus.reverb -> réverbe -> (+)
```

Une seule paire de sorties : les deux parties y sont mêlées.

## Opérateurs (en service)

Quatre opérateurs par voix. Un opérateur = un oscillateur à table, deux
emplacements de traitement (« mutants ») en série, une enveloppe de
niveau ADSR.

| Réglage (N = 1 à 4) | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.table` | table lue, citée par son nom dans le patch | tables de la banque | `sine` |
| `opN.position` | place dans la table, du premier au dernier cycle | 0 à 1 | 0 |
| `opN.morph` | fondu entre deux cycles voisins : `MIX` mélange simple, `SPEC` morphing spectral | `MIX`, `SPEC` | `SPEC` |
| `opN.ratio` | rapport de fréquence à la note | 0,25 à 32 | 1 |
| `opN.detune` | désaccord, en centièmes de demi-ton | -100 à 100 | 0 |
| `opN.pitch` | décalage en demi-tons, en plus de `ratio` et `detune` | -24 à 24 | 0 |
| `opN.phase` | `RESET` : phase remise à zéro à la note ; `FREE` : l'oscillateur continue d'où il s'était arrêté | `RESET`, `FREE` | `RESET` |
| `opN.level` | niveau avant l'enveloppe | 0 à 1 | 1 |
| `opN.pan` | panoramique, avant les filtres | -1 à 1 | 0 |
| `opN.filter2` | part envoyée au filtre 2, en parallèle | 0 à 1 | 0 |
| `opN.env.attack`, `.decay`, `.release` | durées de l'enveloppe de niveau, en secondes | 0 à 10 | 0,001 / 0,2 / 0,05 |
| `opN.env.sustain` | tenue | 0 à 1 | 1 |
| `opN.proc1.type`, `opN.proc2.type` | mutant de l'emplacement | `OFF` et 7 types | `OFF` |
| `opN.proc1.amount`, `opN.proc2.amount` | dose du mutant, 0 = sans effet | -1 à 1 | 0 |

- **Morphing spectral** (`SPEC`) : amplitude de chaque harmonique
  interpolée en ligne droite, phase par le plus court chemin, transformée
  inverse ; recalculé une fois par bloc quand la position ou l'octave
  bouge, ancien et nouveau cycle fondus sur le bloc. En `SPEC`, une route
  rapide vers `opN.position` est lue par bloc ; `MIX` garde le calcul par
  échantillon.
- **Note qui reprend une voix encore sonnante** : la voix n'est pas
  remise à zéro. Les enveloppes repartent de leur niveau courant, les
  phases sont gardées même en `RESET`, l'état des filtres aussi. `RESET`
  ne vaut que pour une voix au repos.
- Une voix compte 8 enveloppes : 4 d'opérateur, 1 d'ampli, 3 libres.

## Matrice (en service)

Une matrice dit quel opérateur module quel autre, et lesquels
s'entendent. Les 4 opérateurs d'une voix se calculent ensemble,
échantillon par échantillon ; chaque case lit la sortie de l'échantillon
précédent de son opérateur source, ce qui admet les cycles (1 > 2 et
2 > 1) et la réinjection.

Exemple : emplacement 1 = quatre opérateurs en parallèle, sans
modulation ; emplacement 2 = pile FM, 4 module 3 qui module 2 qui module
1, seul 1 sort. Position 1.0 : quatre voix d'orgue. Position 1.5 : les
sorties de 2, 3 et 4 sont à moitié, les modulations à moitié. Position
2.0 : un seul timbre FM. Un LFO lent sur la position fait respirer le
son entre les deux.

- **16 cases** : une par couple « source vers cible ». La diagonale est
  la réinjection d'un opérateur sur lui-même.
- **Une case = une profondeur et un type** :
  - `PHASE` : modulation de phase, jusqu'à 2 cycles d'indice à
    profondeur 1 ; la réinjection est lissée sur deux échantillons.
  - `SYNC` : sync progressif. À chaque cycle de la source, la phase de la
    cible est ramenée d'une fraction vers zéro : rien à 0, hard sync à
    fond. Le sync suit le cycle nu de la source, pas sa phase modulée.
    Sans effet sur la diagonale.
  - `RING` : fondu du direct vers l'anneau, cible x ((1 - d) + d x
    source). Sur la diagonale, l'opérateur est multiplié par lui-même
    (octave au-dessus) et un passe-haut à 20 Hz retire le continu.
- **8 emplacements par patch.** Un emplacement = 16 cases + 4 niveaux de
  sortie, soit 16 + 4 = 20 nombres qui glissent ensemble, plus les
  16 types. Un emplacement vide est sauté.
- **`matrix.position`** (1 à 8) glisse d'un emplacement au suivant en
  interpolant les 20 nombres. Quand une case change de type entre deux
  emplacements, sa profondeur descend à zéro jusqu'à mi-course, le type
  change là, puis elle remonte. La position est un paramètre comme un
  autre (destination de modulation), calculée par voix.
- **Préréglages d'usine**, qu'un emplacement peut citer par leur nom.
  « 2 > 1 » se lit « OP 2 module OP 1 ».

| N° | Nom | Cases actives | Opérateurs qui sortent |
|---|---|---|---|
| 1 | `PARA` | aucune | 1, 2, 3, 4 |
| 2 | `STACK` | 4 > 3, 3 > 2, 2 > 1 en phase | 1 |
| 3 | `STACK FB` | comme `STACK`, plus la réinjection 4 > 4 | 1 |
| 4 | `2 X 2` | 2 > 1, 4 > 3 en phase | 1, 3 |
| 5 | `3 > 1` | 2 > 1, 3 > 1, 4 > 1 en phase | 1 |
| 6 | `2 > 1 + 1` | 2 > 1, 3 > 1 en phase | 1, 4 |
| 7 | `RING` | 2 > 1, 4 > 3 en anneau | 1, 3 |
| 8 | `HYDRA` | 4 > 1 en phase (Mutant FM-Lin), 1 > 2 en sync à fond (Mutant OSC Sync), 2 > 3 en anneau à 0,5 (ring mod mêlé au direct) | 1, 2, 3 |

**Cible** : lecture `GLIDE` (comportement actuel) ou `NOTE` (position
lue au déclenchement de la note et tenue) ; copie d'un emplacement vers
un autre ; édition des cases sur les 16 pads de la MK2, une rangée par
source, `OP 1` en haut :

```
              cible
           OP1  OP2  OP3  OP4
source OP1 [13] [14] [15] [16]     13, 10, 7, 4 : réinjection
       OP2 [ 9] [10] [11] [12]     pad 9 : OP 2 module OP 1
       OP3 [ 5] [ 6] [ 7] [ 8]
       OP4 [ 1] [ 2] [ 3] [ 4]
```

## Mutants : traitements d'opérateur (en service)

« Mutants » est le nom du manuel ; les réglages et le code disent
« traitement » (`opN.procK.*`, `engine/Processor.h`).

Traitements spectraux, appliqués au spectre du cycle (un opérateur qui en
porte un passe par le cycle calculé, même sur une table d'un seul
cycle) :

| Type | Ce qu'il fait | `amount` |
|---|---|---|
| `STRETCH` | étire ou resserre le spectre : l'harmonique k va en k^e, le fondamental ne bouge pas | e = 2^amount, de 0,5 à 2 |
| `SMEAR` | brouille les phases : l'harmonique k tourne de amount x 2 pi x (k - 1)² / 256, les niveaux ne changent pas | à 1, l'harmonique 17 fait un tour |
| `FORMANT` | décale l'enveloppe du spectre sans toucher à la note | 2^amount : une octave vers le bas ou vers le haut |

Le son reste périodique. Après `STRETCH` ou `FORMANT`, les harmoniques
sont ramenés à l'énergie d'avant (gain borné à 4) ; `FORMANT` perd en
plus jusqu'à 3 dB à `amount` = 1.

Traitements par échantillon, sur la phase ou sur l'onde lue :

| Type | Où | `amount` positif | `amount` négatif |
|---|---|---|---|
| `FOLD` | sur l'onde lue | repli en triangle, gain 1 + 7 x amount (8 à 1) | même gain, repli en sinus |
| `PD` | sur la phase | cassure avancée, de 0,5 à 0,5 - 0,49 = 0,01 : le sinus va vers la scie | cassure reculée, jusqu'à 0,99 : scie dans l'autre sens |
| `RESO` | sur la phase, plus une fenêtre | table relue 1 + 15 x amount fois par cycle (16 à 1), fenêtre en dent de scie | mêmes relectures, fenêtre en triangle |
| `DRIVE` | sur l'onde lue | tanh, gain 8 x amount, crête gardée à 1 | écrêtage dur, gain 1 + 7 x amount |

- **Ordre dans un opérateur** : spectraux, puis phase, puis onde ;
  `proc1` avant `proc2` à l'intérieur de chaque sorte.
- Ils passent **avant l'enveloppe et le niveau** de l'opérateur : la dose
  ne dépend pas de `opN.level`.
- Neutres à 0, exactement. La dose est relue par bloc et glissée ; pas
  de route rapide vers `amount`.
- Libellé de `amount` par traitement, déclaré dans la table des blocs.
  Il n'est pas encore affiché : la page `OPnMUT` écrit `AMT1` et `AMT2`
  quel que soit le traitement.

| Traitement | `amount` |
|---|---|
| `STRETCH` | `STRETCH` |
| `SMEAR` | `SMEAR` |
| `FORMANT` | `SHIFT` |
| `FOLD` | `FOLD` |
| `PD` | `KNEE` |
| `RESO` | `RATIO` |
| `DRIVE` | `DRIVE` |

## Source (en service)

Une source par voix, reprise des oscillateurs de Plaits (Mutable
Instruments), mélangée aux opérateurs à l'entrée du filtre 1, au centre.
Elle ne module pas les opérateurs et n'est pas modulée par eux.

| Réglage | Rôle | Plage | Défaut |
|---|---|---|---|
| `source.model` | modèle ; `OFF` : aucun coût | `OFF`, 17 modèles de Plaits et la machine `SWARMER` | `OFF` |
| `source.pitch` | hauteur par rapport à la note, en demi-tons | -48 à 48 | 0 |
| `source.harmonics`, `source.timbre`, `source.morph` | les trois réglages de Plaits, au sens propre à chaque modèle | 0 à 1 | 0,5 |
| `source.aux` | fondu de la sortie principale du modèle vers sa sortie auxiliaire | 0 à 1 | 0 |
| `source.level` | niveau de la source | 0 à 1 | 0,8 |

Les 17 modèles et le libellé de leurs réglages (ordre : `harmonics`,
`timbre`, `morph`, `aux`). Ces libellés sont déclarés dans la table des
blocs et pas encore affichés : la page `SRC` écrit `HARM`, `TIMB`,
`MRPH`, `AUX` pour tous les modèles.

| Modèle | `harmonics` | `timbre` | `morph` | `aux` |
|---|---|---|---|---|
| `KICK` | `ATTACK` | `TONE` | `DECAY` | `VARIANT` |
| `SNARE` | `NOISE` | `MODES` | `DECAY` | `VARIANT` |
| `HAT` | `NOISE` | `HPF` | `DECAY` | `VARIANT` |
| `GRAIN` | `RATIO` | `FORMANT` | `WIDTH` | `FILTERED` |
| `SWARM` | `SPREAD` | `DENSITY` | `LENGTH` | `SINES` |
| `SPEECH` | `VOICE` | `SPECIES` | `PHONEME` | `RAW` |
| `NOISE` | `FILTER` | `CLOCK` | `RES` | `2 BANDS` |
| `PARTICLE` | `SPREAD` | `DENSITY` | `FILTER` | `RAW` |

| `source.model` | Moteur de Plaits | `harmonics` | `timbre` | `morph` | `aux` | Patch |
|---|---|---|---|---|---|---|
| `CHORD` | `chord_engine` | `CHORD` | `INVERSION` | `WAVE` | `ROOT` | `accord` |
| `ADDITIVE` | `additive_engine` | `BUMPS` | `HARMONIC` | `SHAPE` | `ORGAN` | `orgue` |
| `STRING` | `string_engine` | `MATERIAL` | `BRIGHT` | `DECAY` | `EXCITER` | `pincee` |
| `MODAL` | `modal_engine` | `MATERIAL` | `BRIGHT` | `DECAY` | `EXCITER` | `lame` |
| `FM6 A`, `FM6 B`, `FM6 C` | `six_op_engine` | `PATCH` | `BRIGHT` | `ENV` | (sans effet) | `fm6` |
| `CHIPTUNE` | `chiptune_engine` | `CHORD` | `INVERSION` | `SHAPE` | `BASS` | `puce` |
| `STRING MACHINE` | `string_machine_engine` | `CHORD` | `CHORUS` | `REGISTER` | `RIGHT` | `nappe` |

- **Frappe** : chaque note frappe le modèle ; une note liée en `LEGATO`
  ne refrappe pas. L'accent du modèle reçoit la vélocité.
- **Enveloppe** : la source passe par l'ampli de la voix. Une percussion
  ou une corde demande `amp.sustain` à 1 et un relâchement assez long.
- `FM6 A`, `FM6 B`, `FM6 C` : une valeur par banque de 32 patchs DX7 du
  module ; `source.harmonics` choisit le patch. Le relâchement du patch
  DX7 ne s'entend pas (l'ampli de la voix ferme).
- `CHIPTUNE` tient un accord ; l'arpège du module n'est pas repris.
  `STRING` et `MODAL` sont frappés à chaque note, sans excitation
  continue.
- Niveaux de sortie : ceux du module, avec un écrêteur doux là où le
  module met un limiteur.
- Réglages modulables par voix, relus par bloc.

- **32 cases de réglage** (slice 13.A) : les cases 1 à 4 sont
  `source.harmonics`, `source.timbre`, `source.morph` et `source.aux`,
  les suivantes `source.m5` à `source.m32`. Un modèle de Plaits ne se
  sert que des quatre premières. Une machine nomme les cases dont elle
  se sert ; un patch les cite alors par ce nom (`source.sdep`), et une
  case absente prend le défaut de la machine. Le modèle reçoit aussi la
  porte : note tenue, puis relâchée.

**Machine `SWARMER`** (slice 13.C), d'après le Digitone II : un
oscillateur principal et un essaim de 6 oscillateurs désaccordés par
paires. Une page, `TUNE` (`source.pitch`) sur l'encodeur A.

| Enc. | Case | Dans le patch | Rôle | Affiché | Défaut |
|---|---|---|---|---|---|
| B | `SWRM` | `source.swrm` | forme de l'essaim : sinus 0, triangle 40, scie 80, carré 120, fondus entre eux | 0 à 127 | 80 |
| C | `DET` | `source.det` | désaccord de l'essaim : 0,3 demi-ton à 64 et 0,8 à fond pour la paire la plus large, resserré de moitié par octave sous 110 Hz | 0 à 127 | 64 |
| D | `MIX` | `source.mix` | niveau de l'essaim ; 0 : le principal seul | 0 à 127 | 100 |
| E | `M.OCT` | `source.moct` | octave du principal, trois crans | 0, -1, -2 | 0 |
| F | `MAIN` | `source.main` | forme du principal, comme `SWRM` | 0 à 127 | 80 |
| G | `ANIM` | `source.anim` | un LFO lent par paire, qui l'écarte et la resserre | 0 à 127 | 0 |
| H | `N.MOD` | `source.nmod` | bruit lent sur la hauteur de chaque oscillateur de l'essaim | 0 à 127 | 0 |

Dans le patch, une case vaut de 0 à 1 (`"source.swrm": 0.63` pour 80).
À la frappe, le principal repart de zéro et l'essaim de phases tirées
au hasard. Les sept oscillateurs ne prennent qu'une voix.

**`TUNE` et `PIT`** (slice 13.C) : la hauteur `source.pitch` se règle
comme sur le Digitone. Un cran d'encodeur vaut un demi-ton entier ;
`Maj` tenue, un centième de demi-ton ; `Ctrl` tenue (le `FUNC` du
Digitone), une octave. La valeur s'écrit à deux décimales (`+12.00`)
dans le cadre du dessin, au-dessus d'une règle graduée par octave où
glisse un repère.

**Machine `FM DRUM`** (slice 13.D), d'après le Digitone II : quatre
pages, `TUNE` et 29 cases. Exemple : `source.model` = `FM DRUM`,
`source.sdep` à 0,45, `source.dec` à 0,55, `amp.sustain` à 1 et
`amp.release` à 0,8 s : un kick dont la hauteur tombe sur la note et qui
sonne jusqu'au bout de sa chute, même sur une note de 50 ms.

| Page | A | B | C | D | E | F | G | H |
|---|---|---|---|---|---|---|---|---|
| 1 | `TUNE` | `STIM` | `SDEP` | `ALGO` | `OP.C` | `OP.AB` | `FDBK` | `FOLD` |
| 2 | `RATIO` (A) | `DEC` (A) | `END` (A) | `MOD` (A) | `RATIO` (B) | `DEC` (B) | `END` (B) | `MOD` (B) |
| 3 | `HOLD` | `DEC` | `PH.C` | `LEV` | | | `NRST` | `NRM` |
| 4 | `NHLD` | `NDEC` | `TRAN` | `TLEV` | `BASE` | `WDTH` | `GRAN` | `NLEV` |

Le corps : trois opérateurs en modulation de phase, C porteur, sept
algorithmes (1, 2 : A et B modulent C ; 3, 4 : cascade ; 5 à 7 : B
second porteur, hors repli), balayage de hauteur, repli, enveloppe
maintien / chute dont le dernier cran est l'infini. Le bruit (du blanc
au grain clairsemé) et le transitoire (8 transitoires de synthèse
fondus) passent ensemble par un filtre pied / largeur. La machine passe
par l'ampli de la voix, comme les modèles de Plaits. Courbes et valeurs
maison : ARBITRAGES.md, « État de la 13.D » ; relevé :
[DIGITONE.md](DIGITONE.md).

## Filtres (en service)

Deux filtres par voix, en stéréo, qui choisissent dans la même liste de
types. Code : `sst-filters` (Surge) pour 16 types, écriture maison pour
les autres.

| Réglage (N = 1, 2) | Rôle | Plage | Défaut |
|---|---|---|---|
| `filterN.type` | type du filtre | `OFF` et 28 types | `OFF` |
| `filterN.cutoff` | coupure, en Hz ; modulée en octaves (profondeur 1 = 10 octaves) | 20 à 20 000 | 20 000 |
| `filterN.res` | résonance | 0 à 1 | 0 |
| `filterN.drive` | gain d'entrée jusqu'à 24 dB puis écrêteur doux, fondu avec le direct | 0 à 1 | 0 |
| `filterN.morph` | selon le type (tableau des libellés) | 0 à 1 | 0 |
| `filterN.env` | profondeur de l'enveloppe libre 1 sur la coupure ; 1 = 10 octaves | -1 à 1 | 0 |
| `filterN.key` | suivi de clavier, centré sur le do 4 ; 1 = la coupure suit la note | -2 à 2 | 0 |
| `filter.routing` | `SER` : filtre 1 puis filtre 2 ; `PAR` : côte à côte | `SER`, `PAR` | `SER` |
| `filter.base` | pied du filtre pied / largeur : 20 Hz x 1000^base, plafonné à 18 kHz | 0 à 1 | 0 |
| `filter.width` | largeur : haut de bande `width` x 10 octaves au-dessus du pied, plafonné à 20 kHz | 0 à 1 | 1 |

**Pied / largeur (slice 24, v0.76.0).** Un par voix, en stéréo, avant
les deux filtres à types et après l'ajout de la source : un passe-haut
au pied puis un passe-bas en haut de bande, 12 dB par octave de chaque
côté, sans résonance. C'est le bloc `engine/BaseWidth.h`, que la
machine `FM DRUM` appelle aussi pour son bruit. En `PAR`, il passe
avant le partage, sur les deux entrées. À l'état neutre (`base` 0,
`width` 1, les défauts) il est sauté : aucun calcul, rendus identiques
à l'octet. Les deux réglages sont des destinations de route, rangées
dans le module `FILTER1`, lues une fois par bloc. Ils sont en fin de
table : les indices des autres réglages n'ont pas bougé.

**Page 2 du filtre du Digitone II (slice 24.D, v0.77.0).** Trois
réglages, à la suite en fin de table :

| Réglage | Rôle | Plage | Défaut |
|---|---|---|---|
| `env1.delay` | secondes d'attente avant l'attaque de l'enveloppe 1, lues à la note ; vaut pour tout ce que `env1` pilote ; pas une destination de route | 0 à 10 | 0 |
| `env1.reset` | `ON` : l'enveloppe 1 repart de zéro quand la note reprend une voix qui sonne (`MONO`, voix volée) ; `OFF` : elle remonte d'où elle est. Sans effet sur une note liée en `LEGATO` | `OFF`, `ON` | `OFF` |
| `filter.bw` | `PRE` : pied / largeur avant les filtres à types ; `POST` : après eux et l'ampli de la voix, avant le résonateur (la banque rend alors chaque voix à part) | `PRE`, `POST` | `PRE` |

LFO, vélocité et le reste passent par les routes. En série, les deux
entrées passent ensemble dans le filtre 1 ; en parallèle, `opN.filter2`
dit la part de chaque opérateur qui va au filtre 2.

| Famille | `filterN.type` | Modèle |
|---|---|---|
| Hors circuit | `OFF` | un patch sans filtre sonne comme s'il n'y en avait pas |
| Ladder | `LP Ldr24` | Vintage Ladder de `sst-filters` |
| | `LP Fat12`, `LP Fat24` | Legacy Ladder, grave compensé ; coupure plafonnée à 0,187 x la fréquence de calcul |
| | `LP Ldr12` | maison : ladder 4 pôles à zéro retard, sortie au 2e pôle |
| MS20 | `LP MS20`, `HP MS20` | K35, saturation légère |
| 3-Ler | `LP 3-Ler` | Legacy Ladder 18 dB (3 pôles, pas le circuit Threeler) |
| | `BP 3-Ler`, `HP 3-Ler` | Tri-Pole |
| État variable | `SVF LBH`, `SVF LNH` | SVF de Cytomic ; `morph` va du passe-bas au passe-haut par la bande ou par le notch |
| Steiner | `LP Stn12`, `BP Stn12`, `HP Stn12` | maison : état variable à zéro retard, boucle de résonance écrêtée ; chante seul à fond |
| Pôles | `LP 1 Pole` | maison, sans résonance |
| | `LP 8 Pole` | deux Clean 24 dB SVF à la suite, résonance sur le second |
| Porte | `LP Gate` | maison : passe-bas 2 pôles dont le niveau suit le carré de la position de la coupure (20 Hz : silence ; 20 kHz : direct) |
| Voyelles | `Vowel` | maison : 3 passe-bande ; `morph` va de A à U ; coupure à fond = formants en place, plus bas ils descendent jusqu'à 2 octaves ; `res` les resserre |
| Diode | `LP Diode24`, `LP Diode12` | Diode Ladder ; coupe plus bas que la coupure demandée |
| Peignes | `Comb +`, `Comb -` | coupure = hauteur du peigne, `res` = réinjection, `morph` 0 = direct et retardé à parts égales, 1 = retardé seul ; ligne de 2 048 échantillons, note la plus grave 23 Hz en x1, 47 Hz en x2, 94 Hz en x4 |
| Échantillonneur | `S&H` | coupure = cadence de l'échantillonnage |
| Warps | `LP CWarp`, `BP CWarp`, `LP RWarp`, `BP RWarp` | Cutoff Warp et Resonance Warp, 2 étages tanh |
| Passe-tout | `AP` | 12 dB ; utile en parallèle avec l'autre filtre |

Libellés par type, déclarés dans la table des blocs et pas encore
affichés (la page `FILTERn` écrit `CUT`, `RES`, `MRPH` pour tous les
types) : `CUTOFF`, `RES`, rien pour `morph`, sauf :

| Type | `cutoff` | `res` | `morph` |
|---|---|---|---|
| `SVF LBH` | `CUTOFF` | `RES` | `LP BP HP` |
| `SVF LNH` | `CUTOFF` | `RES` | `LP NT HP` |
| `LP 1 Pole` | `CUTOFF` | (rien) | (rien) |
| `LP Gate` | `OPEN` | `RES` | (rien) |
| `Vowel` | `SHIFT` | `SHARP` | `VOWEL` |
| `Comb +`, `Comb -` | `PITCH` | `FEEDBACK` | `MIX` |
| `S&H` | `RATE` | `RES` | (rien) |

## Résonateur (en service)

Un bloc par voix après les filtres et l'ampli, repris de Rings (Mutable
Instruments). Entrée mono, sortie stéréo. Le son de la voix l'excite ; le
pinceur interne de Rings n'est pas repris.

| Réglage | Rôle | Plage | Défaut |
|---|---|---|---|
| `resonator.type` | type ; `OFF` : bloc absent, aucun coût | `OFF` et 6 types | `OFF` |
| `resonator.pitch` | hauteur du résonateur par rapport à la note, en demi-tons | -24 à 24 | 0 |
| `resonator.structure` | rapport entre les partiels : corde, barre, plaque, cloche | 0 à 1 | 0,25 |
| `resonator.brightness` | part des partiels aigus | 0 à 1 | 0,5 |
| `resonator.damping` | durée : 0 s'éteint vite, 1 sonne longtemps | 0 à 1 | 0,3 |
| `resonator.position` | point d'excitation : creuse certains partiels | 0 à 1 | 0,25 |
| `resonator.mix` | 0 : son direct, 1 : son résonné seul | 0 à 1 | 0,5 |

| `resonator.type` | Ce que c'est | `structure` | `position` |
|---|---|---|---|
| `MODAL` | 64 modes par voix | `STRUCT` : corde, barre, plaque, cloche | `POSITION` : point d'excitation |
| `STRING` | une corde à retard | `INHARM` : sous 0,24 chevalet courbe (sitar), vers 0,25 corde idéale, au-dessus partiels écartés | `POSITION` : micro de la corde |
| `SYMPA` | 8 cordes sympathiques accordées autour de la note | `INTERVAL` | `POSITION` |
| `SYMPA Q` | 8 cordes accordées en accord, 11 accords (octaves, quintes, sus4, m, m7, m9, m11, 69, M9, M7, M) | `CHORD` : rang = arrondi de `structure` x 10 | `POSITION` |
| `FM` | oscillateur FM à 2 opérateurs dont le niveau et la brillance suivent le son entrant | `RATIO` : de -12 à +36 demi-tons, paliers sur les rapports simples | `FEEDBACK` : nulle à 0,5 |
| `STRING REV` | la corde de `STRING` suivie de la réverbe de Rings, une par voix | `INHARM` | `POSITION` |

Les deux autres réglages se lisent `BRIGHT` et `DAMPING` pour tous les
types. Ces libellés sont déclarés dans la table des blocs et pas encore
affichés : la page `RESO` écrit `STRC`, `BRT`, `DAMP`, `POS` pour tous
les types.

- **Queue** : le résonateur d'une voix continue après la fin de sa note,
  jusqu'à passer sous 1e-4 de crête sur un bloc. Une voix reprise garde
  son résonateur en l'état (la corde est refrappée, pas étouffée).
- **Cadence** : `MODAL` suit le suréchantillonnage ; les cinq autres
  tournent à 48 kHz derrière un pont de cadence, durée et timbre
  identiques en x1, x2 et x4.
- **Durées** : `FM` va de 0,1 s à 14,7 s (pas d'oscillateur tenu).
  `STRING REV` s'éteint toujours (moins de 30 s à `damping` 1) ;
  `damping` y allonge à la fois la corde et la réverbe. `STRING` seule ne
  s'éteint pas à `damping` 1 (question 30).
- **Écrêtage doux par voix** (arbitré le 2026-12-26, v0.63.2) : le son
  résonné passe tel quel sous le plein niveau et s'arrondit au-dessus
  vers un plafond de +6 dB. Un son tenu dans `MODAL` ou une corde,
  `damping` haut, ne sort plus 10 à 20 dB au-dessus du plein niveau ; il
  reste plus fort qu'un patch calme (question 31).
- Réglages modulables par voix, relus par bloc.

## Ampli et jeu (en service)

| Réglage | Rôle | Plage | Défaut |
|---|---|---|---|
| `amp.attack`, `.decay`, `.release` | enveloppe d'ampli, en secondes | 0 à 10 | 0,002 / 0,2 / 0,05 |
| `amp.sustain` | tenue | 0 à 1 | 1 |
| `amp.level` | niveau de la voix | 0 à 1 | 0,8 |
| `voice.pitch` | hauteur commune aux 4 opérateurs, en demi-tons | -24 à 24 | 0 |
| `voice.mode` | `POLY` : 16 voix. `MONO` : une voix, chaque note relance les enveloppes, sans glissement. `LEGATO` : une voix, note liée = glissement sans relance | `POLY`, `MONO`, `LEGATO` | `POLY` |
| `voice.glide` | temps du glissement (99 % du chemin, courbe exponentielle), entendu en `LEGATO` seulement | 0 à 2 s | 0 |
| `accent.threshold` | vélocité à partir de laquelle une note est accentuée | 0 à 1 | 100 / 127 = 0,787 |
| `accent.amount` | dose de l'accent ; 0 = pas d'accent | 0 à 1 | 0 |

Marge de sortie de 0,25 après la somme des voix. L'app la rattrape par
son gain de sortie (`session.json`, clé `gain`, 12 dB au départ) ; le
moteur et `miss-tables-render` sortent toujours avec la marge.

**Famille acide.** Exemple : une scie dans `LP Diode24`, `voice.mode` =
`LEGATO`, `voice.glide` = 0,06 s, `accent.amount` = 0,8 : les notes
jouées fort claquent, les notes liées glissent.

- **Slide** = `LEGATO` + temps de glissement. Deux notes liées glissent
  sans relancer les enveloppes ; une note détachée attaque normalement.
- **Accent** : une note dont la vélocité atteint `accent.threshold` est
  accentuée. À `accent.amount` = 1, au prorata en dessous : +2 dB de
  niveau, +24 demi-tons d'ouverture des deux filtres portés par
  l'enveloppe libre 1, chute de cette enveloppe multipliée par 0,25.
  L'accent se décide au départ de la note ; une note liée garde celui de
  la note qui a ouvert la phrase.
- **Pile de notes** en `MONO` et `LEGATO` : relâcher la note entendue
  rend la main à la précédente encore tenue. 16 notes au plus.
- En `MONO` ou `LEGATO`, la partie prend une seule voix du réservoir.

**Cible** : `BEND` (enveloppe de hauteur courte à un seul réglage),
unisson, gamme, dérive.

## Modulation (en service)

**32 routes par patch** : source, destination, profondeur.

- Valeur = base + profondeur x source x plage du paramètre, bornée à la
  plage. Profondeur de -1 à 1.
- La profondeur est le paramètre `routeN.depth` : une route peut en
  moduler une autre, sur un seul niveau.
- **Sources** (25) : `env1` à `env3`, `lfo1` à `lfo4`, `op1.env` à
  `op4.env`, `amp.env`, `velocity`, `pressure`, `key`, `wheel`, `bend`,
  `macro1` à `macro8`.
- **Destinations** : tout paramètre continu. Une route vers une durée
  d'enveloppe est sans effet (la durée est lue à la note). Une route vers
  un paramètre en Hz compte en octaves.
- **Routes vers les effets** : une case (`fxN.value`, slice 7.E) ou un
  réglage de page continu (`fx.comb.note`, `fx.dist.freq`,
  `fx.noise.level`..., slice 26.C). Les effets sont par partie, pas par
  voix : une source de voix y est lue sur la dernière note jouée, tenue
  quand elle finit ; molettes et macros en direct. La route est
  calculée une fois par bloc de rendu, le réglage lu sans lissage. Les
  réglages à crans (`fx.dist.type`, `fx.gate.div`...) et ceux du bus
  (`FX.DLY`, `FX.REV`, `BUS`) ne sont pas des destinations. À l'écran
  d'une route, l'effet tient lieu de module : `NOISE RES`, `DIST FREQ`.
- `key` : 0 à la note 60, plus ou moins 1 à 4 octaves. `bend` : source
  seulement, aucun câblage d'office.

**3 enveloppes libres** en ADSR (`envN.attack`, `.decay`, `.sustain`,
`.release` ; tenue à 0 par défaut). L'enveloppe 1 est aussi câblée aux
filtres (`filterN.env`) et à l'accent.

**4 LFO, toujours par voix** : chaque note a le sien.

| Réglage (N = 1 à 4) | Rôle | Valeurs | Défaut |
|---|---|---|---|
| `lfoN.shape` | forme | `sine`, `triangle`, `ramp`, `saw`, `square`, `random`, `step` | `sine` |
| `lfoN.speed` | vitesse | -64 à 63 | 32 |
| `lfoN.mult` | multiplicateur, calé sur le tempo ou sur 120 BPM fixe | `BPM1` à `BPM2K`, `FIX1` à `FIX2K` | `BPM16` |
| `lfoN.mode` | `FRE` libre, `TRG` relancé à la note, `HLD` valeur prise à la note et tenue, `ONE` un cycle, `HLF` un demi-cycle | | `FRE` |
| `lfoN.fade` | fondu, compté depuis la note : positif sortant, négatif entrant ; durée fade² x 10 s | -1 à 1 | 0 |
| `lfoN.phase` | phase de départ, pour `TRG`, `ONE`, `HLF` | 0 à 1 | 0 |

- Vitesse en Hz = speed x mult / 128 x tempo / 240 : speed x mult = 128
  fait un cycle par mesure de 4 temps. Le défaut (32 x 16) fait un cycle
  par temps.
- `random` tire une valeur à chaque cycle. `ONE` et `HLF` s'arrêtent sur
  la valeur de fin de course.
- Au-dessus de 20 Hz le LFO passe en bande audio (voir « Format audio et
  cadences ») ; le seuil se lit bloc par bloc sur sa vitesse courante.

**LFO à pas** (`shape` = `step`). Exemple :
`"steps": { "lfo1": [0, 7, 12, 3] }`, route de `lfo1` vers `op1.pitch` à
0,5 : la touche tenue fait jouer à `OP 1` la note, sa quinte, son
octave, sa tierce mineure, en boucle.

- Un pas s'écrit en demi-tons, de -24 à 24 ; le LFO sort pas / 24. Une
  route de profondeur 0,5 vers une hauteur (plage de 48 demi-tons) donne
  les demi-tons exacts.
- Un cycle du LFO = toute la liste. 64 pas au plus, sans fondu entre deux
  pas. Un LFO en `step` sans liste rend 0.

**8 macros** (`macro1` à `macro8`) : une macro est une source de plus
dans les routes, sans destinations à elle. Cible : en mode jeu, les
8 encodeurs de la MK2 sont les 8 macros du patch de la track choisie.
Elles n'ont pas encore de commande MIDI (table NRPN).

**Macros des patchs livrés** (v0.73.1, réglées à la mesure, un seul
retour d'écoute). Exemple :
dans `acid/core`, la macro 1 ouvre le filtre de 2,5 octaves, la 2 pousse
la résonance et le drive du filtre, la 3 creuse l'enveloppe du filtre,
la 4 pousse la saturation. Les 150 patchs de `patches/` hors `essais/`
portent les macros 1 à 4 ; les macros 5 à 8 restent libres.

- **Macro à 0 = le patch tel qu'il est écrit** : seules des routes ont
  été écrites, aucun `params`.
- **Une macro doit s'entendre.** Chaque macro est mesurée par rendu,
  macro à 0 puis à 1 : écart de spectre visé 5 dB, niveau tenu entre
  -6 et +7 dB. Une cinquantaine restent sous la cible (gestes brefs
  que la mesure sur une note voit mal : enveloppe du filtre des acid,
  chute de hauteur des kicks).
- **La macro 1 va du côté où il y a de la place** : elle ouvre un son
  sombre, elle assombrit un son déjà ouvert (32 patchs, dont
  `lead/supersaw`, `pad/nuee`, `keys/epiano-fm`).
- **Même rôle par rang**, pour que le geste soit le même d'un patch à
  l'autre :

| Macro | Rôle | Ce qu'elle vise, selon le patch |
|---|---|---|
| 1 | ton : plus ouvert, ou plus sombre si le patch est déjà ouvert | coupure du filtre 1 (0,1 = une octave) ; sans filtre : niveau du modulateur FM, position de table, `source.timbre`, brillance du résonateur, un partiel à l'octave (kicks à opérateurs), `TLEV` ou `BASE` (FM DRUM) |
| 2 | mordant : plus de résonance, de grain | résonance et drive du filtre, niveau ou hauteur d'un modulateur (`keys/celesta` : modulateur une octave plus haut), repli (`FOLD`), valeur de `DIST`, `LOFI` ou `NOISE` |
| 3 | mouvement | profondeur des routes de LFO du patch (`routeN.depth`), vitesse du LFO, désaccord, enveloppe du filtre (acid, stabs), balayage de hauteur (kicks, toms) |
| 4 | espace | envois `REV` et `DLY`, chorus ou flanger ; patch sans envoi : le geste de la famille (tableau suivant) |

| Famille sans envoi | Macro 4 |
|---|---|
| `acid`, basses | saturation (`DIST` ou drive du filtre), ou enveloppe du filtre si la 3 est prise par un LFO |
| kicks et percussions à opérateurs | montée de hauteur, +12 demi-tons |
| FM DRUM, `KICK`, `HAT`, résonateur seul | queue plus longue (`DEC`, `NDEC`, `DECAY`, `damping`) |

- **Deux exceptions** : `bass/wobble` et `fx/sirene` avaient déjà une
  macro 1 à 0,5 (profondeur du wobble, vitesse de la sirène). Elle est
  gardée. Dans `wobble`, 2 = mordant, 3 = vitesse du wobble,
  4 = ouverture ; dans `sirene`, 2 = second oscillateur,
  3 = profondeur du balayage, 4 = delay.
- **Patch sans LFO** : la macro 3 peut ouvrir un LFO câblé à
  profondeur 0. `keys/celesta` : `lfo1` (un cycle par temps) vers
  `op2.level`, `op1.pan` et `op3.pan`, trois routes à 0 que la macro 3
  monte ; le timbre ondule et les deux porteurs se croisent en stéréo.
  Même recette dans `keys/cloche-fm`, `keys/epiano-fm` (les deux
  porteurs panoramiqués du même côté : deux porteurs de même hauteur
  qui se croisent ne déplacent rien), `keys/donk`, `lead/laser`
  (coupure et vibrato) et `perc/rim` (chaque frappe prend le LFO où il
  en est).
- 4 destinations au plus par macro ; le patch le plus chargé a
  16 routes sur 32.
- Une durée d'enveloppe ne se route pas (lue à la note) : la queue
  d'un kick à opérateurs n'est pas à portée d'une macro.

## Tables d'onde (en service)

Un cycle fait 2 048 échantillons ; une table en garde de 1 à 256, avec le
spectre (amplitudes et phases) de chacun.

- **10 tables d'usine.** Un cycle : `sine`, `triangle`, `saw`, `square`,
  `sinesaw`, `skewsine`. 64 cycles :

| Nom | Balayage de la position 0 à 1 |
|---|---|
| `harmo` | du sinus vers la scie : les harmoniques entrent un à un, de 1 à 64 |
| `pwm` | impulsion dont la largeur va de 50 % (carré) à 3 % |
| `fold` | sinus replié de plus en plus fort |
| `formant` | une bosse d'harmoniques qui monte dans le spectre |

- **Fichiers WAV** de `miss-tables/tables/`, cités par leur nom sans
  `.wav`, sous-dossiers compris (`venus-theory/acid-vt-acid-1`). Le
  sous-dossier `tables/tiers/` est ignoré par git : il reçoit les banques
  sous droit d'auteur. Un nom d'usine l'emporte sur un fichier.
  - WAV mono (premier canal d'un stéréo), PCM 16, 24, 32 bits ou flottant.
  - Taille du cycle lue dans le fichier : bloc `clm ` (Serum), sinon
    `srge` (Surge), sinon première boucle du bloc `smpl` ; de 16 à 8 192
    échantillons. Sans taille écrite : 2 048 si la longueur en est un
    multiple, sinon un fichier de 16 à 4 096 échantillons est un cycle
    isolé, sinon refus.
  - Le cycle est ramené à 2 048 par son spectre ; le reste en fin de
    fichier est ignoré ; la composante continue est retirée. Plus de
    256 cycles : refus.
  - Non lus : `.wt` de Surge, `.vitaltable` de Vital. Une banque WaveEdit
    (64 x 256 sans taille écrite) est lue de travers.
- **Lecture au chargement du patch ou au cran de l'encodeur `TBL`**,
  hors du fil audio. La banque tient 256 tables au plus à la fois.
  `loadPatchFile` remonte du dossier du patch jusqu'au premier dossier
  `tables/`.
- **Retrait** : dans l'app, une table de fichier que le patch d'aucune
  partie ne cite plus quitte la banque et rend sa mémoire ; son
  emplacement ressert. Le retrait se fait pendant que le moteur ne rend
  pas, une fois le réglage en file appliqué. Les outils en ligne de
  commande ne retirent rien.
- **Parcours par dossier** (`host/TableCatalog`) : un dossier de
  `tables/` ou de `tables/tiers/` qui tient des `.wav` est un groupe,
  nommé par son chemin (`akwf/violin`) ; les tables d'usine forment le
  premier groupe. Les dossiers dont le nom commence par `_` ou `.` sont
  ignorés. L'encodeur `TBL` passe d'une table à sa voisine dans le
  groupe, `Ctrl` + `TBL` à la première table du groupe voisin ; bornés
  aux deux bouts. Un fichier refusé à la lecture est sauté.
- **Erreur** : table introuvable ou fichier refusé = patch refusé, avec
  le motif.
- **Liste de 8 formes par opérateur** (`wavelists`), à la manière de la
  Wavelist de l'Hydrasynth :
  `"wavelists": { "op1": [ { "table": "saw" }, null, { "table": "harmo", "cycle": 32 } ] }`.
  `cycle` se compte à partir de 1. Les vides sont sautés ; la liste
  devient une table du patch, que `opN.position` parcourt de 0 à 1, et
  l'emporte sur `opN.table`. Elle ne se règle pas en jeu.

## Parties (en service)

Deux parties, chacune avec son patch, jouées sur deux canaux MIDI.

- **Par partie** : patch, paramètres, modulations (pression, molettes et
  bend de son canal), inserts, niveau et panoramique (`part.level`,
  `part.pan`, hors du patch). **Commun** : le réservoir de voix, le bus
  delay / réverbe, le limiteur, la clock et le tempo.
- **16 voix partagées**, réparties à la demande. Réservoir plein : la
  voix relâchée la plus ancienne cède d'abord, puis la plus ancienne
  tenue. Chaque partie garde un plancher de 4 voix que l'autre ne peut
  pas lui prendre (4 + 4 = 8 réservées, 16 - 8 = 8 libres).
- **Canaux** : la partie 2 est éteinte au départ, tous les canaux jouent
  la partie 1. Dès qu'elle a un patch, elle prend son canal (14 par
  défaut) et la partie 1 garde tous les autres ; le canal de la partie 1
  (13 par défaut) ne sert qu'à `mr-brain`. Les canaux sont des réglages
  de l'app (`CH 1`, `CH 2`), pas du patch.
- **Bus** : chaque partie y envoie par ses propres cases. Ses réglages
  viennent du patch qui fait foi (slice 28.A, « Bus commun »).
- Changer le patch d'une partie ne coupe que ses notes. « Tout relâcher »
  (CC 120, 123) ne relâche que la partie de son canal.
- Pression polyphonique simple, une valeur par note. La pression de
  canal est lue aussi : elle pose la même valeur sur toutes les notes
  tenues de la partie.

### CC de jeu (slice 29, codée le 2026-12-30, jamais essayée)

Exemple : track 13 de la DT2 en machine MIDI, `VAL3` assigné au CC 72.
Trig du pas 5 tenu, `VAL3` tourné à 110 : ce pas seul joue avec la
macro 3 de la partie 1 à 110 / 127 = 0,87 ; au trig suivant la DT2
renvoie la valeur de la track.

| CC | Réglage | Valeur |
|---|---|---|
| 70 à 77 | macros 1 à 8 de la partie | 0 à 127 = 0 à 1 |
| 80 à 87 | niveau des cases `FX1` à `FX8` de la partie (`fxN.value`) | 0 à 127 = 0 à 1 ; case `FILT`, `GAIN` ou `LFO` : 64 = 0, 0 = -1, 127 = +1 ; case à `OFF` : ignoré |
| 20 à 31, 102 à 119 | table du patch, 16 entrées au plus (29.C) | 0 à 127 sur toute la course du réglage, celle de sa case de page : en octaves pour un réglage en Hz ; réglage à crans : le cran le plus proche |

**Table du patch** : objet `"cc"` à la racine, numéro de CC vers nom de
réglage. Un paramètre par son nom, un réglage du bus par `bus.` + son
nom, le niveau du patch par `level`.

```json
"cc": { "20": "filter1.cutoff", "23": "fx.dist.mix", "24": "bus.delay.feedback", "25": "level" }
```

- Sans objet `"cc"`, la table par défaut : CC 20 `filter1.cutoff`,
  CC 21 `filter1.res`, CC 22 `level`. Un objet `"cc"` la remplace en
  entier.
- Patch refusé, avec le motif : numéro hors de 20 à 31 et de 102 à 119,
  réglage inconnu, réglage ou numéro cité deux fois, plus de 16 entrées.
- Tout paramètre de la table est accepté, à crans compris (table
  d'onde, type de machine) : un changement de machine en cours de note
  peut claquer.
- **Bus** : le CC règle le bus qui joue, sur le canal de l'une ou
  l'autre partie. Il n'est écrit dans aucun patch ; le prochain patch
  chargé rend le bus du patch qui fait foi.
- **Assigner depuis une page** (29.D) : `C` tenue + touche d'un
  encodeur. Le réglage de la case prend la première entrée libre, sur
  le plus petit numéro libre ; le bandeau l'écrit (`FILTER1 FREQ CC
  23`). Déjà assigné, macro ou niveau de case : le bandeau redit le
  numéro. `CC FULL` : 16 entrées prises. Avec `Maj` : le réglage sort
  de la table (`CC OFF 23`). La table changée marque le patch
  retouché ; `Cmd` + `S` l'écrit.

- **Canal** : comme les notes. Le canal de la partie 2 règle la
  partie 2 si elle est allumée, tout autre canal la partie 1.
- **Valeur de jeu** : elle va au moteur seul. La copie du patch que
  tient la fenêtre ne change pas : le patch n'est pas marqué retouché,
  `Cmd` + `S` n'écrit pas la valeur reçue, et un patch chargé l'oublie.
  Le même réglage retouché depuis la fenêtre ou la MK2 reprend la main :
  le dernier venu l'emporte.
- **Affichage** : la page `PERF` montre la valeur jouée des macros. Les
  autres pages montrent la valeur jouée tant qu'une voix sonne (8.D),
  celle du patch au repos.
- **Envois** : `DLY`, `REV` et `CHOR` sont des cases ; leur niveau passe
  par le CC de leur case. Les CC 88 à 90 restent libres.
- **Rampe** : un réglage continu rejoint la valeur reçue en
  256 échantillons (256 / 48 000 = 5,3 ms, `ccmap::glideSamples`), à
  régler à l'écoute. Un réglage à crans et un réglage du bus sont posés
  d'un coup ; le niveau du patch glisse comme depuis la page `AMP`.
- Les numéros sont tenus dans `engine/Patch.h` (`ccmap`), la réception
  dans `Synth::controlChange`. Rien à coder dans `mr-brain`, qui recopie déjà les
  CC des canaux 13 et 14 (sa tranche 34.A).

## Effets (en service)

Les effets viennent de `libs/fx/`, partagés avec `miss-track` : une
classe par effet.

**8 cases d'insert par partie**, dans le patch : `fx1.type` à `fx8.type`
et `fx1.value` à `fx8.value`. Exemple :

```json
"fx1.type": "LOFI",  "fx1.value": 0.3,
"fx2.type": "CHOR",  "fx2.value": 0.8,
"fx3.type": "DLY",   "fx3.value": 0.4,
"fx4.type": "REV",   "fx4.value": 0.25,
"fx.dist.type": "TUBE"
```

- **Chaîne par défaut** (slice 30, codée le 2026-12-30, jamais
  essayée) : `DIST` `LOFI` `EQ` `CLIP` `CHOR` `DLY` `REV` `GAIN`,
  cases 1 à 8 (`efx::chain`, rangée dans l'ordre du signal par la
  slice 31 : inserts, envois au bus, `GAIN` ; `FILT` en est sorti, il
  doublait la page `FILTER` ; avant elle `DIST` `CHOR`
  `DLY` `REV` `FILT` `LOFI` `COMB` `GAIN`). Une case que le patch ne cite pas porte l'effet
  de la chaîne, à 0. Un effet ne se pose qu'une fois : une case dont
  l'effet de chaîne est pris par une case citée prend le premier effet
  de la chaîne encore absent, sinon le premier type absent dans l'ordre
  des rangs. `OFF` n'est plus un choix : `Ctrl` + encodeur le saute,
  ainsi que les effets déjà posés dans une autre case ; un ancien patch
  qui l'écrit est lu comme une case non citée. Sauver n'écrit que les
  cases qui jouent (valeur non nulle, type toujours écrit avec elle) ou
  dont l'effet s'écarte de la chaîne ; une case à 0 sur l'effet de la
  chaîne quitte le fichier. Rendu des 217 patchs inchangé à l'octet
  près ; coût mesuré sur le banc : + 4,3 µs par bloc en moyenne
  (101,8 - 97,5 sur 186 situations, soit 4,3 / 1 333 = 0,3 % d'un bloc).
- Une case = un effet = son niveau, 0 pour hors circuit (slice 26.A) :
  elle met l'effet en circuit et lui donne sa place dans la chaîne. Ses
  autres réglages sont hors case, dans le patch (`fx.comb.note`,
  `fx.dist.type`...).
- `value` va de 0 à 1 ; de -1 à 1 pour `FILT`, `GAIN` et `LFO`.
- Un effet une seule fois par partie ; l'ordre des inserts est celui
  des cases ; la place de `GAIN`, `DLY`, `REV` et `CHOR` ne change rien
  au son (`CHOR` est un envoi au chorus commun depuis la slice 26.G).
- **Anciens patchs** : jusqu'à la v0.78, un second (`COMB2`, `CHOR2`,
  `NOISE2`, `DIST2`, `GATE2`, `FLNG2`, `LFO2`) se posait dans une case.
  Il est encore lu : converti au chargement vers son réglage, la case
  libérée ; une route qui visait la case suit le réglage s'il est
  continu (`fx.comb.note`), sinon elle est retirée. La vitesse de
  `CHOR2`, et `fx.chor.rate` qui l'a suivie jusqu'à la slice 26.G, vont
  à `chorus.speed` de l'objet `"bus"` ; une route qui les visait est
  retirée.
  Sauver réécrit le fichier sous les nouveaux noms.
- Changer `fxN.type` fait glisser l'ancien effet vers son neutre en
  15 ms ; ce n'est pas un geste de jeu.

| `fxN.type` (dans l'ordre des rangs) | Effet | Réglage hors case (ancien second) |
|---|---|---|
| `FILT` | passe-bas à gauche, passe-haut à droite | |
| `KILL` | passe-haut 24 dB | |
| `LOFI` | saturation puis réduction | |
| `COMB` | peigne accordé | `fx.comb.note` : note, en demi-tons au-dessus de do 2, de 0 à 36, défaut 5 (fa 2) |
| `CHOR` | envoi au chorus commun du bus | (bus : `chorus.speed`) |
| `NOISE` | souffle ajouté | `fx.noise.type` : `WHT`, `PNK`, `UP`, `DOWN`, `HP`, `BP`, `CRSH`, `DUST`, défaut `UP` |
| `GAIN` | de -12 à +12 dB, après les inserts | |
| `DLY`, `REV` | niveaux d'envoi vers le bus | |
| `DIST` | saturation à types, drive | `fx.dist.type` : 12 types, défaut `TUBE` |
| `GATE` | porte calée sur la clock | `fx.gate.div` : `1/4`, `3/16`, `1/8`, `1/8T`, `1/16`, défaut `3/16` |
| `DROP` | trous tirés par double croche, motif fixe | |
| `FLNG` | flanger balayé sur la clock | `fx.flng.rate` : `8B`, `4B`, `2B`, `1B`, `1/2`, `1/4`, défaut `4B` |
| `LFO` | module la case placée juste avant elle, calé sur la clock | `fx.lfo.rate` : de `8B` à `1/16`, 8 crans, défaut `1B` |
| `CLIP` | écrêteur x4 ; la case règle le seuil, de 0 (hors circuit) à -24 dBFS (slice 31.A) | `fx.clip.knee`, `fx.clip.shape` (`HARD`, `SOFT`, `TANH`), `fx.clip.asym`, `fx.clip.mix`, `fx.clip.gain` (0 à 1 : 0 à +24 dB) |
| `EQ` | égaliseur à trois bandes ; la case dose la courbe (slice 31.B) | `fx.eq.low.freq` / `.gain`, `fx.eq.mid.freq` / `.gain` / `.q`, `fx.eq.high.freq` / `.gain`, `fx.eq.gain` ; gains de -12 à +12 dB, 0 par défaut |

Soit 16 effets (21 avant la slice 26, 14 avant la slice 31) ; `OFF` reste une valeur du moteur, hors du choix. Les effets de boucle de `miss-track`
(`FRZ`, `RTRG`, `SPD`, `SCAT`, `GRAIN`) et `DUCK` n'existent pas dans une
partie.

**Constantes ouvertes** (slice 26.A) : douze valeurs figées dans
`libs/fx` sont des réglages du patch, continus. Leur défaut est
l'ancienne constante : un patch qui n'en cite aucun sort à l'octet près
comme avant.

| Réglage | Rôle | Plage | Défaut |
|---|---|---|---|
| `fx.comb.max` | réinjection du peigne à fond de course | 0 à 0,99 | 0,97 |
| `fx.noise.low`, `fx.noise.high` | bornes de la course de la coupure du souffle, en Hz (`UP`, `DOWN`, `HP` ; le bas vaut aussi pour `BP`, dont le haut reste à 8 kHz) | 20 à 2 000 ; 1 000 à 20 000 | 200 ; 12 000 |
| `fx.noise.rise` | montée du niveau des formes filtrées, en dB | 0 à 36 | 18 |
| `fx.gate.open` | part de la division où la porte est ouverte | 0,05 à 0,95 | 0,25 |
| `fx.gate.edge` | lissage des bords de `GATE` et de `DROP`, en ms, au millième | 0,5 à 20 | 1,5 |
| `fx.drop.max` | part de trous de `DROP` à fond de course | 0 à 1 | 0,9 |
| `fx.flng.long`, `fx.flng.short` | retard du flanger à l'origine et à mi-balayage, en ms, au millième ; le long est borné entre le court et 10 ms | 1 à 10 ; 0,1 à 5 | 6 ; 0,3 |
| `fx.flng.hpf` | la réinjection du flanger ne reprend que ce qui est au-dessus, en Hz | 20 à 2 000 | 150 |
| `fx.flng.mix` | part du signal retardé à fond de course | 0 à 1 | 0,5 |
| `fx.lfo.reach` | portée de la case `LFO` à fond, en part de la course de sa cible | 0 à 1 | 0,5 |

Autres réglages hors case, dans le patch : `fx.filt.res` (0,2),
`fx.noise.level` (0,25), `fx.noise.res` (Q de 0,5 à 16, défaut 4),
`fx.flng.feedback` (0 à 0,9, défaut 0,6), `fx.lfo.wave` (`TRI`, `SAW`,
`SQR`, `RND`), et les six `fx.dist.*`.

**Moduler un effet.** Une route peut viser `fxN.value` : macros et
molettes sont lues telles quelles ; LFO, enveloppes, vélocité, pression
et suivi de clavier sont lus sur la dernière voix déclenchée (ses valeurs
sont tenues quand elle est finie). La case `LFO`, elle, ne dépend pas
des notes : son origine est le Start de la clock. Constat du
2026-12-28 : une route vers `fx.dist.freq` ou `fx.dist.bias` ne change
pas le rendu (réglages lus hors des routes) ; à corriger ou à écrire
dans la règle des destinations.

**Saturation `DIST`.** Elle tourne toujours à x4 (192 kHz), quel que
soit le suréchantillonnage des voix, et retarde la partie de
35 échantillons (0,73 ms) quand elle est en circuit. Drive à 0 : hors
circuit, son intact au bit près.

| Rang | `fx.dist.type` | Forme |
|---|---|---|
| 0 | `TUBE` | tangente hyperbolique, alternance négative à 70 % du gain |
| 1 | `SOFT` | tangente hyperbolique symétrique |
| 2 | `HARD` | borne à -1 / +1 |
| 3 | `DIODE` | exponentielle d'une diode en positif, négative à 30 % du niveau |
| 4 | `OVDR` | le grave (sous 250 Hz) reçoit les trois quarts des dB du drive, écrêtage doux, passe-bas après |
| 5 | `LIN FOLD` | repli en triangle |
| 6 | `SIN FOLD` | sinus de (pi / 2 x d) |
| 7 | `ASYM` | écrêtage doux en haut, dur en bas |
| 8 | `RECT` | fondu vers la valeur absolue quand le drive monte |
| 9 | `ZERO SQ` | fondu vers un carré calé sur les passages à zéro, au niveau suivi du signal |
| 10 | `SIN SHP` | sinus de (pi / 2 x (1 + 2 x drive) x tanh(d)) |
| 11 | `STOMP` | gain x 4, écrêtage à -0,6 / +1, médium creusé de moitié à 800 Hz |

Drive : de 0 à +36 dB ; de +12 à +30 dB pour les deux replis ; +12 dB au
plus pour `RECT`. Le niveau de sortie est compensé sur un sinus de
référence à 0,1 : une note seule sort à 3 dB près de son niveau sans
effet ; un son plus fort que la référence sort plus bas. Les replis à
fond sont faits pour une note, pas pour un accord.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `fxN.type` = `DIST` | drive : gain d'entrée de 0 à +36 dB, en parts égales de dB | 0 à 1 | 0 (hors circuit) |
| `fx.dist.type` | type, 12 crans, cité par son nom court (`TUBE`, `SOFT`, `HARD`, `DIODE`, `OVDR`, `LFOLD`, `SFOLD`, `ASYM`, `RECT`, `ZSQ`, `SSHP`, `STOMP`) | 12 crans | `TUBE` |
| `fx.dist.mix` | part du son traité (0 : direct seul) | 0 à 1 | 1 |
| `fx.dist.filter` | place du filtre | `OFF`, `PRE`, `POST` | `OFF` |
| `fx.dist.freq` | coupure du filtre, en Hz | 20 à 20 000 | 2 000 |
| `fx.dist.res` | résonance du filtre | 0 à 1 | 0.2 |
| `fx.dist.shape` | forme du filtre : passe-bas, passe-bande, passe-haut | `LP`, `BP`, `HP` | `LP` |
| `fx.dist.bias` | continu ajouté avant la forme (asymétrie), retiré en sortie par un coupe-bas à 10 Hz | -1 à 1 | 0 |

Le filtre de `DIST` est un état variable 12 dB à 48 kHz ; il n'est en
circuit qu'avec la saturation et agit sur tout ce qui traverse l'insert,
son direct compris.

**Bus commun** : un delay et une réverbe. L'envoi dose ce qui entre, pas
le retour : baisser `DLY` laisse la queue finir. Les échos du delay
sortent secs : ils n'entrent dans la réverbe que par `delay.reverb`
(slice 26.E ; avant, l'envoi `REV` de la partie les réverbérait). Le
retour sort au niveau `delay.volume`, plein par défaut. Le bus s'éteint
quand l'envoi est à 0 et que sa crête passe sous -100 dBFS.

| Réglage (objet `"bus"` du patch, noms sans préfixe) | Rôle | Plage | Défaut |
|---|---|---|---|
| `delay.time` | temps, en 128es de mesure, sur le tempo mesuré (16 : croche, 32 : noire) ; les anciens noms `1/16`, `1/8`, `3/16`, `1/4` sont encore lus (8, 16, 24, 32) | 1 à 128 | 24 |
| `delay.ping` | ping-pong : entrée en mono, échos alternés gauche, droite | `OFF`, `ON` | `OFF` |
| `delay.width` | largeur du retour : côtés x (1 + largeur) | -1 à 1 | 0 |
| `delay.feedback` | réinjection | 0 à 0,95 | 0,5 |
| `delay.hpf` | passe-haut 12 dB dans la boucle, en Hz ; 0 = hors circuit | 0 à 2 000 | 0 |
| `delay.lpf` | passe-bas 12 dB dans la boucle, en Hz ; 20 000 = hors circuit | 200 à 20 000 | 20 000 |
| `delay.reverb` | envoi des échos à la réverbe, avant le niveau du retour | 0 à 1 | 0 |
| `delay.volume` | niveau du retour | 0 à 1 | 1 |
| `delay.rise` | hauteur de la réinjection, en demi-tons | -12 à 12 | 0 |
| `reverb.pre` | pré-délai de la réverbe, en ms ; 0 = hors circuit | 0 à 250 | 0 |
| `reverb.time` | durée de la réverbe, en secondes ; glisse en jeu | 0,3 à 12 | 3 |
| `reverb.freq` | pied de l'étagère de la queue, en Hz : au-dessus, chaque tour d'une ligne est amorti | 500 à 16 000 | 5 000 |
| `reverb.gain` | part des aigus gardée à chaque tour ; 0 = l'amorti d'avant la slice 26.F, 1 = aucun | 0 à 1 | 0 |
| `reverb.hpf` | passe-haut 12 dB à l'entrée de la réverbe, en Hz ; 0 = hors circuit | 0 à 2 000 | 0 |
| `reverb.lpf` | passe-bas 12 dB à l'entrée de la réverbe, en Hz ; 20 000 = hors circuit | 200 à 20 000 | 20 000 |
| `reverb.volume` | niveau du retour de la réverbe | 0 à 1 | 0,27 |
| `chorus.depth` | écart du retard des voix du chorus autour de 12 ms, en ms | 0 à 8 | 4 |
| `chorus.speed` | vitesse du chorus, en Hz | 0,1 à 5 | 0,6 |
| `chorus.hpf` | passe-haut 24 dB à l'entrée du chorus, en Hz ; 0 = hors circuit | 0 à 2 000 | 150 |
| `chorus.width` | largeur des voix : côtés x (1 + largeur) | -1 à 1 | 0 |
| `chorus.delay` | envoi des voix au delay | 0 à 1 | 0 |
| `chorus.reverb` | envoi des voix à la réverbe | 0 à 1 | 0 |
| `chorus.volume` | niveau des voix | 0 à 1 | 0,5 |
| `lowcut` (ancien, lu seulement) | coupe-bas commun d'avant la slice 26.F : posé sur `delay.hpf` et `reverb.hpf`, sauf celui que le patch cite ; jamais écrit | 0 à 1 000 | |
| `drive` | overdrive de la somme (parties, échos, réverbe), type `OVDR`, avant le limiteur ; 0 = hors circuit, sortie inchangée | 0 à 1 | 0 |
| `ceiling` | plafond de sortie en crête vraie, en dBFS (slice 31.C) : lu par `Synth` quand `setOutputCeiling` est ouvert (l'app), à la place du limiteur ; sortie retardée de 54 échantillons ; sans effet sur le rendu hors ligne | -12 à 0 | -6 |

**Niveau du patch** (slice 22.B) : clé `level` à la racine du patch, en
dB, de -24 à 12, 0 sans la clé. Hors de `params`. Il s'applique après
les inserts et `GAIN`, avant le niveau de la partie ; les envois le
suivent. Case `VOL` de la page `AMP`.

**Quel patch règle le bus** (slice 28.A). Exemple : partie 1 sur
`bass/sub`, sans objet `"bus"`, partie 2 sur un patch à delay : le bus
suit la partie 2. La règle est rejouée à chaque patch chargé, dans
l'une ou l'autre partie, et quand la partie 2 s'éteint :

| Patchs qui portent un bus | Le bus prend |
|---|---|
| un seul | le sien |
| les deux | celui de la partie 1 |
| aucun | les défauts |

- Un patch « porte un bus » si son objet `"bus"` s'écarte des défauts.
  Un objet vide ou entièrement aux défauts compte pour « sans bus »,
  une partie 2 éteinte aussi.
- Un objet partiel remet les réglages non cités à leur défaut.
- Une retouche des pages `FX.DLY`, `FX.REV`, `FX.CHOR` et `BUS` va au
  patch qui fait foi, quelle que soit la partie visée. Si aucun ne
  porte de bus, elle va au patch de la partie visée, qui devient
  porteur. Sauver l'autre patch n'écrit pas de bus.

**Limiteur** : un seul, en sortie, toujours en circuit. Sous le plein
niveau son gain vaut 1 et la sortie ne change pas d'un bit.

## Clock (en service)

- `host/Player` suit la clock MIDI (24 tops par noire) avec le suiveur
  de `libs/host/`, de 30 à 300 BPM ; sans top depuis 2 s, retour à
  120 BPM.
- Il compte les tics depuis le Start (0xFA) et donne la position au
  moteur : `GATE`, `DROP`, `FLNG` et la case `LFO` s'y calent. Sans
  clock, la position court seule à 120 BPM. Clock prise en route sans
  Start : le début de mesure est arbitraire jusqu'au prochain Start.
- Stop (0xFC) et Continue (0xFB) ne touchent ni au tempo ni à la
  position : ils arrêtent et reprennent le séquenceur `SEQ` (ci-dessous).
- Les LFO de voix et le temps du delay suivent le tempo, pas la position.

## Séquenceur `SEQ` (33.A, 33.B, 33.D à 33.H codées le 2026-12-30, jamais essayées)

Cadrage, arbitrages et tranches : `ARBITRAGES.md`, « Slice 33 ». En
service dans le code : le modèle, la lecture, le fichier et les
messages des pads, les verrous, la sauvegarde par pattern (33.F) et le
multiplicateur de vitesse (33.H), les valeurs de la page `TRIG` dans la
lecture et le fichier (33.C.1), les pages `TRIG1`, `TRIG2` et `SETUP`
(33.C.2, v0.97.0, jamais essayées). Le manuel (33.I, v0.97.1) est
écrit : `manual/05-sequenceur.md`, « Le séquenceur » ; les gestes et
le plan d'essai sont dans le manuel de `mr-brain`, « Le séquenceur
SEQ ».

- **Pages `TRIG1`, `TRIG2`, `SETUP`** (33.C.2, `host/TrigPages`) :
  ouvertes par `mr-brain` (`CC 110` du canal 16 : 0 aucune, 1, 2, 3),
  elles prennent les deux écrans et les 8 encodeurs ; pas d'édition
  sans la MK2. Une case à la place de son encodeur, comme sur le
  Digitone II :

  | Page | A | B | C | D | E | F | G | H |
  |---|---|---|---|---|---|---|---|---|
  | `TRIG1` | `NOTE` | `VEL` | `LEN` | `PROB` | | | `FILL` | `COND` |
  | `TRIG2` | `RTRG` | `VFAD` | `LEN` | `RATE` | `MICR` | | | |
  | `SETUP` | | | | | `LENGTH` | `SPEED` | | |

  Pad de pas tenu sur un trig : les cases montrent et règlent ce pas
  (bandeau `STEP 7`), qui reste posé au relâché. Sans pad tenu
  (bandeau `NEXT TRIGS`) : `LEN`, `PROB` et les quatre cases du retrig
  règlent les valeurs des prochains trigs posés sur la track, rangées
  dans le fichier (clé `next`) ; `NOTE` et `VEL` viennent de la frappe
  (`KB`, `PAD`) ; `FILL`, `COND` et `MICR` montrent un cadenas. `LEN` :
  46 crans, de 1/8 à 128 pas (`INF` pour le retrig). `SETUP` : longueur
  au pas près (1 à 128) et vitesse de la track. Places vides : `LFO.T`,
  `FLT.T`, `PTIM`, `PORT` (le moteur ne les joue pas).
- **Accords** (33.C.2) : `F0 7D 1B <track> <pas> <note> <0 ou 1> F7`.
  Pad de pas tenu, NAVIGATE tenu sur la MK2 : la première note frappée
  remplace celles du pas, les suivantes s'ajoutent, 4 au plus.

- **Mute d'une séquence** (33.J, v0.98.0) : `F0 7D 1C <track> <0 ou 1>
  F7`, MUTE + pad de `mr-brain`. La séquence avance en silence et
  reprend à sa place ; hors du fichier.

- **Enregistrement en direct** (34.B, v0.99.0) : `F0 7D 1D <track>
  <note> <vélocité> F7` note jouée au clavier de la MK2, REC armé en
  mode `SEQ` ; `F0 7D 1F <track> <note> F7` la même, relâchée. Le trig
  va au pas le plus proche de la position de lecture, micro-décalage à
  0 ; `LEN` prend au relâché le cran le plus proche de la durée tenue,
  plafonnée à la longueur de la séquence. Même pas, même tour : un
  accord, 4 notes au plus. Un trig déjà posé est remplacé (notes,
  vélocité, durée, pression) et garde verrous, condition, probabilité
  et `FILL`. Le trig écrit ne joue qu'au tour suivant. Lecture
  arrêtée : rien.
- **Courbe de pression** (34.A, v0.101.0) : un trig enregistré en
  jouant porte la pression de la note, 4 points par pas (512 au plus),
  rejouée sur les parties en ligne droite entre deux points ; elle
  passe devant `AT`. Clé `atc` du fichier.
- **Swing** (34.C, v0.101.0) : de 50 à 75 %, commun aux séquences,
  envoyé par `mr-brain` ; les pas pairs sont retardés de
  (swing - 50) / 50 pas. Hors du fichier.
- **Décalage d'une page** (35, v0.100.0) et **métronome** (36,
  v0.102.0) : ARBITRAGES.md, « Slices 35 et 36 ».

- **Valeurs de trig** (33.C.1, v0.96.0) : par pas, probabilité,
  condition (`PRE`, `NEI`, `1ST`, `LST`, `A:B` et leurs contraires),
  `FILL` (`F0 7D 1A 00 <0 ou 1> F7`, bouton STEP de la MK2 tenu),
  micro-décalage en 24es de pas, retrig (cadence 1/1 à 1/80, durée,
  fondu de vélocité). Écarts : `ARBITRAGES.md`, « 33.C ».

- **Sauvegarde par pattern** (33.F, v0.94.0, `seq::Store`) : `mr-brain`
  annonce le fichier du projet puis, à chaque Program Change de la DT2,
  le pattern, à la barre du changement. L'entrée du pattern est
  chargée ; sans entrée, les séquences en place restent. Le geste
  d'enregistrement de `mr-brain` (BROWSE tenu + encodeur maître) range
  les séquences en place et écrit le fichier. Un pattern quitté
  retouché est gardé en mémoire jusqu'à l'enregistrement suivant ; il
  est perdu si l'app ferme avant. Un fichier refusé à la lecture n'est
  jamais écrasé.

  | SysEx | Sens | Contenu |
  |---|---|---|
  | `F0 7D 14 <chemin ASCII> F7` | vers l'app | fichier `<projet>.seq.json`, chemin absolu |
  | `F0 7D 15 <programme> F7` | vers l'app | pattern en cours, 0 = `A01`, 127 = `H16` |
  | `F0 7D 16 <0 ou 1> F7` | vers l'app | 0 : ranger et écrire ; 1 : retirer l'entrée |
  | `F0 7D 17 <état> <programme> F7` | vers `mr-brain` | 0 pas de fichier, 1 `SAVED`, 2 `UNSAVED`, 3 fichier refusé ; programme `7F` sans pattern |
- **Vitesse et longueur** (33.H, v0.95.0) : par track, `1/8X`, `1/4X`,
  `1/2X`, `3/4X`, `1X`, `3/2X`, `2X` (un pas = 48 à 3 tics), et la
  longueur au pas près. `F0 7D 18 <track> <vitesse 0 à 6> F7`,
  `F0 7D 19 <track> <longueur - 1> F7`. Clé `speed` de la track dans le
  fichier.

- **Modèle** (`host/Sequence.h`) : 18 séquences, une par track de la
  DT2 (rangs 0 à 15) et une par partie (rangs 16 et 17). Une séquence :
  de 1 à 128 pas en doubles croches, 8 pages de 16, 16 pas au départ.
  Un pas : de 1 à 4 notes, `VEL` (1 à 127), `LEN` en pas (0.0625 à
  128), `AT` (0 à 127, rendue à la note comme pression).
- **Verrous** (33.D.1, v0.91.0, parties seulement) : un pas pose
  verrouille des réglages du patch, 32 distincts au plus par séquence,
  en unités du patch. Posés à l'échantillon du pas, avant la note, sans
  rampe ; le trig suivant rend la valeur de jeu d'un réglage qu'il ne
  verrouille pas ; Stop et Start les rendent toutes. Verrouillable :
  tout réglage de la table des paramètres sauf `fxN.type`
  (`lockable`). Dans le fichier : clé `locks` du pas,
  `{ "filter1.cutoff": 2400 }`. Geste (33.D.2, v0.92.0) : pad de pas
  tenu + encodeur d'une case de la page ; pad tenu, les cases montrent
  les valeurs du pas, une case verrouillée a son nom en vidéo inverse ;
  ERASE + pad retire les verrous du pas (`7D 10`, étendue 3), ou vide
  le pas s'il n'en porte pas. État 3 de `7D 0B` : trig verrouillé.
- **Tracks de la DT2** (33.G, v0.93.0) : les séquences des tracks 1 à
  12 et 15 sont jouées ; notes et CC verrouillés sortent en messages de
  canal (canal = track) sur le port virtuel de l'app, à l'heure de
  l'échantillon du pas, et `mr-brain` les relaie. Verrou = un CC, posé
  par `F0 7D 12 <track> <cc> <valeur> F7` (pad tenu + encodeur de
  `mr-brain`) ; quand il cesse, l'app envoie `F0 7D 13 <track> <cc>
  F7` et `mr-brain` rend la valeur de la track. Fichier :
  `"locks": { "cc74": 100 }`. Tracks 13 et 14 : les parties ; track
  16 : pas jouée.
- **Lecture** (`Sequencer`, joué par `host/Player`) : un pas = 6 tics
  de la position de la clock ; le rendu est coupé à l'échantillon du
  pas. Seules les séquences des deux parties sont jouées.
- **Transport** : Start arme la lecture, le top qui suit porte le
  pas 1 ; Stop relâche les notes des séquences et garde la place ;
  Continue reprend au pas de l'arrêt. Sans Start, rien ne joue.
- **Pads de pas** (33.B, `host/Remote.h`, recopié dans le `remote.py`
  de `mr-brain`) : SysEx sur le port de l'app.

  | SysEx | Sens | Contenu |
  |---|---|---|
  | `F0 7D 07 <track> <pas> <vélocité> <note> F7` | vers l'app | pad frappé : un pas vide reçoit un trig, à cette force et sur cette note |
  | `F0 7D 08 <track> <pas> <pression> F7` | vers l'app | pad tenu : passé 250 ms, la pression la plus forte est gardée dans `AT` |
  | `F0 7D 09 <track> <pas> F7` | vers l'app | pad relâché : un pas déjà posé, tenu moins de 250 ms, est retiré |
  | `F0 7D 0A <track> <page> F7` | vers l'app | page affichée (0 à 7) |
  | `F0 7D 0C <track> <pages> F7` | vers l'app | longueur en pages (1 à 8) ; une page gagnée copie la précédente (v0.89.1) |
  | `F0 7D 0D <track> <pas source> <pas cible> F7` | vers l'app | pas recopié (33.E, v0.90.0) |
  | `F0 7D 0E <track> <page source> <page cible> F7` | vers l'app | page recopiée ; la séquence s'allonge si la cible est au-delà |
  | `F0 7D 0F <track source> <track cible> F7` | vers l'app | séquence entière recopiée, longueur comprise |
  | `F0 7D 10 <track> <étendue> <rang> F7` | vers l'app | vider : étendue 0 le pas, 1 la page, 2 tous les pas, 3 les verrous du pas, sinon le pas (33.D.2) |
  | `F0 7D 11 <track> <pas> <vélocité> <quarts de pas> <note> F7` | vers l'app | note écrite sur un pas, accord de 4 notes au plus |
  | `F0 7D 0B <track> <page> <longueur - 1> <lecture> <pas en cours> <16 états> F7` | vers `mr-brain` | état de la page, quand il change et chaque seconde ; état : 0 au-delà de la longueur, 1 vide, 2 trig, 3 trig verrouillé |

  Track de 0 à 17, pas de 0 à 127. Les tracks 13 et 14 (rangs 12 et
  13) éditent et montrent les séquences des parties 1 et 2.
- **Fichier** (`host/SequenceFile`) : `<projet>.seq.json`, rangé à
  côté du `patterns.yaml` de `mr-brain`, une entrée par pattern :

  ```json
  { "version": 1,
    "patterns": {
      "A01": { "tracks": {
        "part1": { "length": 32,
                   "steps": { "1": { "notes": [48], "vel": 100, "len": 1, "at": 0 },
                              "20": { "notes": [48, 51, 55], "vel": 90, "len": 2.5, "at": 64 } } } } } } }
  ```

  Tracks `"1"` à `"16"`, `"part1"`, `"part2"` ; pas de `"1"` à la
  longueur, un pas absent n'a pas de trig. Lecture stricte : une clé
  inconnue ou une valeur hors plage refuse le fichier entier.

## Patchs et projet

**Patch (en service).** Un fichier JSON par patch, dans
`miss-tables/patches/`, versionné par git. Il porte le son d'une partie :
opérateurs, matrices, filtres, modulation, macros, cases d'insert et
niveaux d'envoi. Les paramètres y sont écrits par leur nom ; un paramètre
à choix par le nom de sa valeur ; une table par son nom. Un paramètre
inconnu ou une table introuvable = patch refusé, avec le motif. Format
détaillé : `manual/20-patch.md`.

**Projet (cible).** Il porte ce qui est commun ou relève du jeu :
réglages du bus, `LINK`, split, choix du patch de chaque partie. `LINK`
et le split sont des comportements de `mr-brain` : ils vivent dans son
état de projet, pas dans le moteur.

**Bibliothèque (en service)**, classée par rôle :

| Dossier | Contenu |
|---|---|
| `bass/`, `acid/`, `lead/`, `pad/`, `keys/`, `perc/`, `fx/` | 128 instruments (16, 13, 14, 14, 14, 45, 12), sur tables d'usine seulement ; liste dans `manual/20-patch.md` |
| `exp/` | 10 instruments expérimentaux sur les tables de `tables/tiers/` ; ne se chargent pas sur une machine qui n'a pas les banques |
| `essais/` | 74 patchs d'essai des slices, qui servent aussi de rendus de référence |

## App Mac (en service)

L'app (JUCE, `app/`) joue le moteur en MIDI et tient lieu de MK2 tant
que le mode d'édition de `mr-brain` n'existe pas. Elle sort sur la sortie
audio courante du Mac.

**Fenêtre** (habillage de la slice 16.A, 1112 x 678 points) : un
bandeau à trois cadres (état `AUDIO`, `MIDI`, `LOAD` ; afficheur des
deux patchs, la partie visée mise en avant ; boutons `AUDIO / MIDI`
(avec `CH 1` et `CH 2`), `PATCH`, `RELOAD`, `SAVE`, choix du
suréchantillonnage) ; la colonne `PARTS` (partie visée, niveau,
panoramique et canal de chaque partie, en lecture) et, à sa droite, le
schéma de la voix (slice 16.B, ci-dessous) avec l'oscilloscope de
sortie (slice 16.C) ; les deux écrans de
la MK2 agrandis 2 fois (512 x 128 chacun) et, sous chaque case, son
encodeur dessiné avec ses deux touches, allumé quand on le tourne ; les
témoins `EDIT` / `PLAY` et le clavier dessiné ; deux lignes d'aide des
touches. La fenêtre au premier plan prend le focus clavier d'elle-même.
C'est un affichage : hors des boutons, rien ne s'y règle à la souris.

**Schéma de la voix** (slice 16.B) : un bloc par module, dans l'ordre
du signal, et la rangée de modulation dessous. Il ne se clique pas : le
bloc du module affiché sur les écrans s'allume et suit les flèches.

| Signe | Sens |
|---|---|
| bloc allumé en cyan (ou cadre `MATRIX` en trait plein) | le module affiché |
| bloc sombre | module coupé : source ou résonateur sans modèle, opérateur qui ne sort pas et ne module personne, enveloppe ou LFO sans route, `STEPS` sans pas, `MOD` sans route |
| liseré orange | enveloppe ou LFO qui porte au moins une route |
| pointillé orange | les routes du module affiché : ce qu'il vise, ou ce qui le vise |
| flèche entre opérateurs | une case non nulle de la matrice entendue à `matrix.position` : cyan `PHASE`, orange `RING`, tirets `SYNC`, épaisseur selon la profondeur, valeur de 0 à 127 ; boucle au-dessus du bloc pour la réinjection |

Les opérateurs se rangent d'après l'emplacement de matrice le plus
proche de la position : porteurs (niveau de sortie non nul) contre le
`MIXER`, puis une colonne par case de distance à un porteur. Exemple,
préréglage `STACK` : `OP 4`, `OP 3`, `OP 2`, `OP 1` en ligne, trois
flèches cyan, seul `OP 1` relié au `MIXER`. Les deux filtres sont
câblés en série ou en parallèle selon `ROUT`. La description
(`host/Schema`) se calcule sans JUCE ; la fenêtre la peint.

**Cadre `MATRIX`** (slice 16.D) : il porte ce que la page `MATRIX` ne
montre pas. Exemple : `essais/hydra`, opérateurs en deux colonnes ; la
grille écrit 127 en ligne 1 colonne 2, 64 orange en ligne 2 colonne 3,
64 cyan en ligne 4 colonne 1, et `A` est allumé dans la frise.

| Élément | Règle |
|---|---|
| frise | ligne du titre, `A` à `H` : emplacement pris en clair, libre en sombre, le plus proche de la position allumé (la position compte les emplacements pris) |
| grille 4 x 4 | à gauche, quand les opérateurs tiennent en une ou deux colonnes ; ligne = source, colonne = cible ; la matrice entendue, comme les flèches ; profondeur de 0 à 127, cyan `PHASE`, orange `RING`, blanc `SYNC` |
| blocs enrichis | quand les opérateurs tiennent en une colonne : nom, forme d'onde de la table (vignette de `TBL`), niveau de sortie entendu en barre à droite |
| trois ou quatre colonnes | blocs simples, sans grille : la pile remplit le cadre |

**Oscilloscope de sortie** (slice 16.C), dans le cadre `OUT` : une
période du son de la partie visée, en cyan pour la partie 1, en orange
pour la partie 2. Exemple : la 440 Hz tenu sur un patch à un sinus, le
cadre montre un cycle de sinus immobile (48 000 / 440 = 109
échantillons) et sa crête en dBFS.

| Point | Règle |
|---|---|
| prise | après l'ampli et le résonateur, avant les effets de la partie, son niveau, son panoramique et le bus ; gauche et droite moyennées ; la marge de sortie (x 0,25) est comprise |
| période | celle de la dernière note déclenchée parmi celles qui sonnent (note, glissement et `voice.pitch`, sans le rapport des opérateurs) ; le tracé part du début de la période de la note et ne défile pas |
| sans voix | la période de la dernière note est gardée : la queue du résonateur se trace, puis le trait du milieu |
| échelle | tracé ramené à sa crête ; sous -60 dBFS il n'est plus agrandi |
| niveau | crête de la période en dBFS, 0 dBFS = plein niveau de la sortie ; `-- dBFS` sous -100 dBFS |
| valeur non numérique | trait du milieu, `-- dBFS` |

Le relevé (`engine/Scope`) se fait dans le moteur, sans JUCE : 256
colonnes au plus, le plus bas et le plus haut échantillon de chacune
quand la période est plus longue. Le fil audio le publie sans verrou à
chaque bloc ; la fenêtre le relit 30 fois par seconde.

| Touches | Geste |
|---|---|
| `Tab` | bascule le clavier entre `PLAY` (notes) et `EDIT` (encodeurs) |
| `A Z E R T Y U I` / `Q S D F G H J K` (par leur place) | en `EDIT`, tournent les 8 encodeurs de la page ; `Maj` : 8 fois plus fin |
| `Ctrl` + encodeur | change le type d'une case `FX` au lieu de sa valeur ; sur `TBL`, passe au dossier de tables voisin |
| barre d'espace | en `EDIT`, tient une note d'essai (la dernière jouée, do 3 à défaut) |
| flèches gauche / droite | module précédent, suivant |
| flèches haut / bas | page ou exemplaire précédent, suivant du module |
| `Alt` ou `Ctrl` + gauche / droite | patch voisin du dossier, en boucle (macOS réserve `Ctrl` + flèches à Mission Control par défaut) |
| `Alt` ou `Ctrl` + haut / bas | premier patch du dossier voisin |
| `1`, `2` (par leur place) | partie visée par les pages, le clavier et la sauvegarde ; `P1:NOM` au bandeau de l'écran gauche, `P2:NOM` à celui du droit, la partie visée en vidéo inverse |
| `Maj` + `2` | éteint la partie 2 |
| `Retour arrière` tenue + touche d'encodeur | en `EDIT`, le réglage revient à son défaut (slice 14.D) |
| `Ctrl` + `Retour arrière` | en `EDIT`, la page revient à l'état sauvé (le patch tel que lu ou écrit dans son fichier) ; avec `Maj`, la page aux défauts |
| `Ctrl` + `Entrée` | en `EDIT`, tirage au hasard des cases de la page, nouveau à chaque appui ; épargne `MDL`, `TYP`, `MUT1`, `MUT2`, les niveaux en dernière case et le nombre de pas d'un LFO |
| `V` tenue | en `EDIT`, les 8 valeurs chiffrées à la place des dessins |
| `C` tenue + touche d'encodeur | en `EDIT`, le réglage de la case entre dans la table de CC du patch, le bandeau dit son numéro (slice 29.D) ; avec `Maj`, il en sort |
| `L` tenue + touche d'encodeur | en `EDIT`, viser en tournant (slice 32.B) : `L` pressée sur une page `LFOn` arme la visée du LFO affiché, le bandeau écrit `LFO1 DEST ?` ; les flèches changent de page ; la première touche d'encodeur fait de sa case la cible du LFO et la page du LFO revient. Une case qui n'est pas une cible proposée ne fait rien. `L` relâchée sans viser : rien ne change |
| `X` | menu des réglages des effets (slice 26.B), à la place de SHIFT + `FX` : la page du premier effet réglable de la chaîne ; flèches haut, bas : l'effet suivant, puis `BUS` ; `X` de nouveau : retour aux 8 cases |
| `Cmd` + `S` | écrit le patch dans son fichier |

- **Modules et pages**, dans l'ordre : `OP 1` à `OP 4` (`OPn`, `OPnENV`,
  `OPnMUT`), `SRC`, `MATRIX`, `MIXER`, `FILTER` (`FILTER1`, `FILTER1B`, `FILTER2`),
  `RESO`, `AMP`, `ENV` (1 à 3), `LFO` (1 à 4), `STEPS`, `MOD` (`MOD1` à
  `MOD4`), `FX` (les 8 cases), `FXSET` (le menu des réglages des effets, slice
  26.B : une page `FX.<effet>` par effet posé dans une case, dans
  l'ordre des cases, puis `BUS`). `PERF`, `VOICE` et
  `PART` se règlent dans le fichier JSON.
- **Course d'un encodeur** : touche tenue, toute la plage en 4 s
  environ ; en octaves pour une fréquence, au cube pour une durée
  d'enveloppe, linéaire pour le reste. Un réglage à choix avance d'un
  cran toutes les 0,27 s.
- **Chemin d'un réglage** : la fenêtre change sa copie du patch et empile
  un événement dans la file de l'hôte ; le fil audio l'applique. Pas de
  verrou, pas de rechargement.
- **Sauver** ne réécrit que les réglages qui ont changé dans le texte du
  fichier (`updatePatchJson`), une clé par ligne, ordre gardé. `Reload`,
  le changement de patch et la fermeture jettent les réglages non sauvés
  sans demander.
- **Pas d'un LFO** : case `LEN` de la page `LFOnB` (1 à 64 pas ; la
  page suit les LFO en forme `step`, slice 32) ; module
  `STEPS`, 8 pas par page, un cran par demi-ton, `Maj` par centième.
- **Matrice** (8.G) : page `MATRIX` pour `POS` ; pages `MATRIXA`
  (sources `OP 1` et `OP 2`) et `MATRIXB` (sources `OP 3` et `OP 4`),
  un encodeur par cellule pour la profondeur, de 0 à 127, `Ctrl` +
  encodeur pour le type (`PHASE`, `SYNC`, `RING`) ; page `MATRIXOUT`,
  les 4 niveaux de sortie en fader. Elles règlent l'emplacement pris
  le plus proche de `matrix.position` (`MatrixList::nearest`), celui
  que la frise du schéma allume ; le bandeau écrit son rang
  (`MATRIXA 3/8`). Sauver réécrit un emplacement touché en `"cells"`
  et `"out"`, à la place du préréglage qu'il citait. Prendre ou
  libérer un emplacement se fait encore dans le fichier.
- **Routes** (8.H) : module `MOD`, pages `MOD1` à `MOD4`, une case par
  route (32 places fixes, une route libre laisse sa case vide).
  Encodeur : profondeur ; `Ctrl` + encodeur : source (`NONE` libère la
  route) ; `Alt` + encodeur : réglage voisin dans le module de la
  destination ; `Ctrl` + `Alt` + encodeur : module voisin. Sauver
  réécrit la liste `routes` en entier.
- **Session** : `session.json` garde d'un lancement à l'autre les deux
  chemins de patch, les deux canaux, niveau et panoramique de chaque
  partie. Ces deux derniers n'ont pas de réglage dans la fenêtre.
- **Gain de sortie** (v0.71.0, à écouter) : clé `gain` de
  `session.json`, en dB, de 0 à 24, 12 par défaut, soit un facteur
  10^(12 / 20) = 3,98. Appliqué par l'app après le moteur, suivi d'un
  écrêtage doux : tel quel jusqu'à 0,7 du plein niveau, arrondi
  au-dessus, jamais 1. Pas de réglage dans la fenêtre. Une note seule,
  mesurée de -19 à -28 dBFS en crête sans gain, sort donc de -7 à
  -16 dBFS.
- La logique des pages vit hors de JUCE (`host/Facade`) : `mr-brain` et
  l'hôte du Pi s'en serviront.
- **Cible (16)** : autour des deux écrans, inchangés, un bandeau d'état,
  un schéma de la voix où s'allume le module courant, le détail de ce
  module dessous, et l'oscilloscope de la note jouée. Un affichage
  seulement : pas de souris, aucun réglage qui n'existe que là, tout
  reste faisable à la MK2 sans écran.
  Maquette : `maquettes/fenetre-mac.html`.

### Vignettes

Mêmes règles que `miss-track`, pour que les deux instruments se lisent
pareil.

- **Case** de 64 px par encodeur : vignette de 58 x 28, un bit par pixel,
  nom dessous en 5 x 7, valeur en clair quand elle parle plus que le
  dessin. Une page = 8 cases = les deux écrans de 256 x 64.
- Pas de barre de valeur quand un dessin peut la dire. Un paramètre à
  choix : le nom de la valeur en gros pour une liste longue (`TYP`,
  `MDL`, `MUT1`), sauf quand le choix est une forme. Pointillé ou cadre
  vide au neutre.
- **Choix courts** (slice 14.C) : une pilule d'interrupteur pour deux
  états oui / non (`PHS` d'un opérateur : bouton à droite sur `RESET`, à
  gauche sur `FREE`) ; sinon le mot de la valeur sur une pilule (`MRPH`
  d'un opérateur, `FLT` et `SHP` de `FX.DIST`, `ROUT` des filtres).
- **Titre de groupe** (slice 14.C) : sous le tracé d'une enveloppe,
  `ENV` entre deux traits à la place des quatre noms ; ils reviennent
  tant qu'un encodeur du groupe tourne.
- **Dessins larges** : quand plusieurs cases voisines règlent le même
  objet, un seul dessin s'étale sur elles (n x 64 - 6 pixels), chaque nom
  sous son encodeur.

| Page | Cases groupées | Dessin |
|---|---|---|
| `OPn` | `TBL` `POS` ; `RAT` `DET` `PIT` | la forme d'onde réellement lue ; la forme répétée selon le ratio |
| `OPnMUT` | `MUT1` `AMT1` ; `MUT2` `AMT2` | la forme après le mutant 1 seul ; la forme, les deux mutants appliqués |
| `OPnENV`, `AMP`, `ENVn` | `ATK` `DEC` `SUS` `REL` | tracé ADSR, poignées carrées aux cassures |
| `FILTERn` | `CUT` `RES` | courbe de réponse par famille de type |
| `LFOn` | `WAVE` `SPH` (`SHP` `PHS` avant la slice 32) | la forme sur un cycle, entre deux accolades, depuis la phase de départ ; les autres cases reprennent la page LFO des Elektron (cadran à deux sens `SPD`, cadres `MULT`, `FADE`, `MODE`) |
| `FX.DIST` | `FREQ` `RES` | courbe du filtre de la saturation |

- **Un écran = un objet** (slice 14.B) : les cases 1 à 4, sur l'écran
  gauche, règlent un objet, les cases 5 à 8 un autre ; un réglage commun
  aux deux va à droite. Un niveau est un fader dans son cadre, en
  dernière case de l'écran de son objet.

| Page | Écran gauche | Écran droit |
|---|---|---|
| `OPn` | `TBL POS MRPH PHS` | `RAT DET PIT LVL` |
| `OPnENV` | `ATK DEC SUS REL` | – – `PAN FLT2` |
| `OPnMUT` | `MUT1 AMT1` – – | `MUT2 AMT2` – – |
| `AMP` | `ATK DEC SUS REL` | – – `VOL` `LVL` |
| `FILTER1` | `CUT RES TYP ENV` (la rangée des Elektron : `FREQ RESO TYPE ENV`) | `MRPH DRV` – `ROUT` |
| `FILTER1B` (page 2 de `FILTER1`, slices 24 et 24.D) | `DEL` – – `KEY` | `BASE WDTH BWRT RSET` (case pour case la page 2 du filtre du Digitone II : `DEL` – – `KEY.T` / `BASE WDTH BW.RT RSET`) |
| `FILTER2` | `CUT RES TYP ENV` | `MRPH DRV KEY ROUT` |
| `RESO` | `TYP PIT STRC BRT` | `DAMP POS` – `MIX` |
| `FX.FILT` | `RES` – – – | – – – – |
| `FX.COMB` | `NOTE FMAX` – – | – – – – |
| `FX.NOISE` | `TYP RES LOW HIGH` | `RISE` – – `LVL` |
| `FX.DIST` | `TYP BIAS` – `MIX` | `FLT SHP FREQ RES` |
| `FX.GATE` | `DIV OPEN EDGE` – | – – – – |
| `FX.DROP` | `MAX EDGE` – – | – – – – |
| `FX.FLNG` | `RATE FBK LONG SHRT` | `FHPF` – – `MIX` |
| `FX.LFO` | `RATE WAVE RCH` – | – – – – |
| `FX.DLY` | `TIME` `X` `WID` `FDBK` (case pour case la page delay des Elektron, slice 26.E) | `HPF` `LPF` `REV` `VOL` |
| `FX.REV` | `PRE DEC FREQ GAIN` | `HPF LPF` – `VOL` |
| `FX.CHOR` | `DEP SPD HPF WID` | `DEL REV` – `VOL` |
| `BUS` | `RISE DRV` – – | – – – – |

- **Menu des réglages des effets** (slice 26.B ; ARBITRAGES.md,
  « Slice 26 », « Pages de réglages ») : le module `FX` ne garde que ses
  8 cases. Les pages `FX.<effet>` et `BUS` forment un menu à part, qui
  suit la chaîne du patch : une page par effet posé dans une case, dans
  l'ordre des cases ; `KILL`, `LOFI` et `GAIN`, qui n'ont qu'un niveau,
  sont sautés ; un effet posé deux fois ne compte qu'à sa première
  case ; `BUS` est toujours la dernière. Une chaîne vide : `BUS` seule.
- **Vignettes des pages de réglages** : les anciens seconds gardent
  leur vignette (`NOTE` la réglette, `TYP` de `NOISE` le nuage, `TYP` de
  `DIST` la courbe, `SPD` l'onde) ; les autres cases prennent un
  pictogramme du vocabulaire du Digitone : losanges pour une
  réinjection (`FDBK`, `FBK`, `FMAX`), bosse qui se déplace pour une
  fréquence (`LOW`, `HIGH`, `FHPF`), bosse qui s'élargit (`RES`,
  `OPEN`), curseur entre deux bornes (`MIX`), fader (`RISE`, `RCH`),
  pente (`EDGE`), nuage (`MAX`), cadran (`LONG`, `SHRT`), cadre ouvert
  pour un cran calé sur la clock (`DIV`, `RATE`), pilule pour `WAVE`.
- **Valeurs** : `NOTE` s'écrit à l'anglaise (`F2`, `A#2`) et avance d'un
  demi-ton par cran ; Hz, ms et dB gardent leur unité ; le reste de 0 à
  127.

- **Cadre d'une page** (slices 13.B et 14.A), sur tous les modules : une
  colonne de points au bord droit de l'écran droit, un par page ou
  exemplaire, le courant en carré ; quand un encodeur tourne, le
  bandeau de l'écran qui porte l'encodeur (gauche : A à D, droit : E à H)
  écrit son nom long et sa valeur (`AMP RELEASE=320MS`), la
  valeur prend la place du nom sous le dessin, le nom revient 1 s après
  le dernier cran. Le nom long est déclaré avec le réglage
  (`ParamInfo::title`).
- **Valeurs en clair** : un réglage continu sans unité s'écrit comme sur
  les machines Elektron, de 0 à 127 (niveau, dose, résonance) ou de -64
  à 63 (panoramique, profondeur à signe). Durées, Hz, demi-tons,
  centièmes de ton et suivi de clavier gardent leur unité. Le patch,
  lui, garde ses unités propres (0 à 1, secondes, Hz).
- `PIT` du résonateur se règle et s'écrit comme `TUNE` (demi-ton par
  cran, centième avec `Maj`, octave avec `Ctrl`).
- **Filtre** : `TYP` porte le pictogramme du type (sa forme à une
  coupure au milieu : pente selon les pôles, bande, creux, peigne,
  voyelles), qui ne bouge pas avec `CUT` ni `RES` ; la courbe large à
  côté montre le réglage. `DRV` : la courbe de transfert, de plus en plus
  écrasée. `ENV` : une silhouette d'enveloppe au-dessus (profondeur
  positive) ou au-dessous du milieu. `KEY` : la coupure selon la note,
  une droite dont la pente suit le réglage, sur un clavier.
- **Résonateur** : `STRC` montre huit partiels, serrés ou étirés.
- `PAN` se dessine en
  nœud papillon ; `SRC` et `RESO` portent un pictogramme par modèle ;
  `DIST` montre sa courbe de transfert ; `MATRIX` une grille 4 x 4 (carré
  plein `PHASE`, cadre `SYNC`, damier `RING`, taille selon la
  profondeur).
- **Valeurs jouées** : une fois par bloc, le fil audio publie sans verrou
  l'état de la dernière voix déclenchée parmi celles qui sonnent
  (étape et niveau des 8 enveloppes, phase des 4 LFO, valeur modulée des
  8 réglages de la page). La fenêtre redessine 30 fois par seconde :
  curseur sur les enveloppes et les LFO, dessin qui suit la modulation,
  valeur en clair qui reste celle du patch.
- **Export vers le manuel** : les images du manuel ne sont pas dessinées
  à la main, elles sortent du même code. La liste
  `manual/img/icones.txt` donne une ligne par image ;
  `manual/icones.sh` la rejoue avec l'outil `miss-tables-icons` (SVG,
  pixel agrandi 4 fois, fond `#fbfaf7`, trait `#222`).

## Jeu et édition depuis `mr-brain` et la MK2 (cible)

Seules les commandes de la MK2 sont codées (21.A, ci-dessous) ; le reste
de la section est une cible. Ce qui touche `mr-brain` se cadre dans
`mr-brain/SPEC.md` (zones du synthé : sa slice 34).

### Commandes de la MK2 (21.A, codée le 2026-12-28, à essayer)

Exemple : sur la MK2, track 13 choisie, le bouton d'écran 4 est pressé.
`mr-brain` envoie au port `miss-tables` le CC 102 à 0 puis le CC 103 à
3, sur le canal 16 : la fenêtre passe sur la partie 1 et affiche
`FILTER1`. L'encodeur 2 tourné envoie le CC 17 : la case 2 de la page
bouge.

| CC (canal 16) | Commande | Valeur |
|---|---|---|
| 16 à 23 | tour de l'encodeur 1 à 8, pas bruts : pris pour une case à crans | relative : 1 à 63 = vers la droite, 65 à 127 = vers la gauche (valeur - 128) ; 0 et 64 : rien |
| 24 à 31 | le même tour, pas accélérés : pris pour une case continue | relative, de même |
| 32 à 39 | tour de l'encodeur 1 à 8, SHIFT tenu : réglage fin, pas bruts | relative, de même |
| 40 à 47 | le même tour, CONTROL tenu, pas bruts : le `Ctrl` + encodeur du clavier (slice 25) | relative, de même |
| 102 | partie visée | 0 = partie 1, 1 = partie 2 |
| 103 | zone | 0 à 7, le bouton d'écran 1 à 8 ; la zone déjà affichée = appui répété |
| 104 | page de la zone | relative : 1 = suivante, 127 = précédente |
| 105 | liste des patchs de la partie visée, sur l'écran gauche (21.E) | 127 = ouverte (BROWSE tenu), 0 = fermée |
| 106 | patch dans la famille (le dossier du patch chargé), en boucle, chargé à chaque cran (21.E) | relative, un pas par cran de l'encodeur maître |
| 107 | famille de patchs : premier patch du dossier voisin, `essais` laissé de côté (21.E) | relative : 1 = suivante, 127 = précédente |
| 108 | page `PERF` : macros 1 à 4 de la partie 1 (encodeurs 1 à 4) et de la partie 2 (encodeurs 5 à 8) ; un CC 103 ou 104 la quitte (slice 23) | 127 |
| 109 | visée de la cible d'un LFO (slice 32.B) : armée sur une page `LFOn` seulement ; tant qu'elle l'est, le premier CC d'encodeur (16 à 47) désigne sa case comme cible, les suivants sont ignorés jusqu'au relâché | 127 = armée (AUTO WRITE tenu), 0 = relâchée |

- La table est tenue à la main ici, dans `host/Remote.h` et dans
  `mr-brain/src/mr_brain/remote.py`.
- Un tour d'encodeur compte en pas de la façade : 1 024 pas pour toute
  la plage d'un réglage continu, 64 par cran d'un réglage à choix.
- Trois échelles pour un tour (arbitré le 2026-12-28) : `mr-brain` ne
  sait pas ce que règle la case, il envoie chaque geste sans SHIFT deux
  fois, en pas bruts et en pas accélérés, et l'app choisit
  (`Facade::continuousAt`).
  - Case à crans (choix, `TUNE`, `PIT`, pas de `STEPS`, case à crans
    d'une machine) : les pas bruts, sans accélération. Un encodeur de la
    MK2 fait 1 024 pas par tour, soit 1 024 / 64 = 16 crans par tour.
  - Case continue : les pas accélérés, par l'accélération des encodeurs
    de CC de `mr-brain`. Geste lent : toute la plage en 1,86 tour ;
    geste rapide : en 0,50 tour.
  - SHIFT tenu : réglage fin de la façade, celui de `Maj` au clavier,
    en pas bruts, sans accélération. Case continue : la plage en
    8 tours. `TUNE`, `PIT`, pas de `STEPS` : au centième, 1 024 / 8 =
    128 centièmes par tour. Sans effet sur un choix.
- CONTROL tenu (slice 25, CC 40 à 47) : le geste `Ctrl` + encodeur du
  clavier, en pas bruts, 16 crans par tour. Sur une case `FX`, il
  change l'effet que la case porte ; sur `TBL`, le dossier de tables ;
  sur `TUNE` et `PIT`, l'octave ; dans la matrice, la source. Sans
  effet sur les autres cases et sur la page `PERF`. `mr-brain`
  n'envoie alors que cette plage, CONTROL passe devant SHIFT.
- Ces CC ne vont pas au moteur. Tout autre message du canal 16 suit le
  chemin de jeu (partie 1, ou partie 2 si son canal est le 16).
- La fenêtre suit dans les deux modes du clavier, `PLAY` et `EDIT`.

Zones (`host/Facade`, `pressZone`) :

| Bouton | Zone | Appui répété |
|---|---|---|
| 1 | `OP` | opérateur suivant, 1 à 4 ; chacun garde sa page |
| 2 | `MATRIX` | `MATRIX`, `MATRIXA`, `MATRIXB`, `MATRIXOUT` |
| 3 | `SRC` | `SRC`, puis `MIXER` |
| 4 | `FILTER` | filtre 1, filtre 2, puis `RESO` |
| 5 | `AMP` | rien : une seule page |
| 6 | `ENV` | enveloppe suivante, 1 à 3 |
| 7 | `LFO` | LFO 1 à 4, puis `STEPS`, puis `MOD` |
| 8 | `FX` | `FX`, puis le menu des réglages des effets (`FXSET`) ; de là, retour aux 8 cases |

- Zone `FX` (slice 26.B) : depuis une autre zone, le bouton montre
  toujours les 8 cases. L'appui répété qui ouvre le menu des réglages
  tient lieu de SHIFT + bouton d'écran 8 tant que `mr-brain` n'envoie
  pas cette commande (à cadrer de son côté) ; il sera retiré alors.
- Une zone quittée puis reprise retrouve le module qu'elle montrait, à
  sa page.
- `OP`, `SRC`, `MIXER`, `RESO`, `STEPS`, `MOD`, `FX` et `FXSET` gardent
  leurs pages pour le CC 104 (les flèches verticales du clavier).
- `VOICE`, `PERF` et `PART` du cadrage n'ont pas de module : elles
  entreront dans les zones 5 et 8 quand ils existeront.

### Patch demandé par son nom (28.B, codée le 2026-12-29, jamais essayée)

Exemple : la DT2 va passer de A11 à A12. `mr-brain` envoie
`F0 7D 04 00 "pad/brume" F7` à la réception du Program Change, puis
`F0 7D 05 00 F7` à la barre : la partie 1 joue `pad/brume` dès cet
instant.

| Message (port d'entrée, SysEx) | Effet |
|---|---|
| `F0 7D 04 <partie 0 ou 1> <nom en ASCII> F7` | prépare : le fichier est lu et contrôlé sur un fil à part, rien ne change dans le son |
| `F0 7D 05 <partie 0 ou 1> F7` | applique le patch préparé, sur le fil MIDI, sans attendre la fenêtre |

- **Nom** : le chemin sous `patches/`, sans `.json` (`pad/brume`),
  96 caractères au plus : lettres, chiffres, `-`, `_`, et `/` entre deux
  segments. Un nom à point ou à `/` de tête est ignoré.
- **`patches/`** : le dossier de ce nom au-dessus du patch de la
  partie 1. Sans patch de fichier dans la partie 1, la demande est
  refusée.
- **Un « prépare » remplace le précédent** de la même partie et annule
  un « applique » en attente. Le fichier remplacé est lu quand même :
  sa table reste en mémoire. `mr-brain` s'en sert pour préparer une
  fois tous les patchs de sa table au chargement du projet.
- **« Applique » avant la fin de la lecture** : le patch est appliqué
  dès qu'il est lu. Sans patch préparé ni lecture en cours : rien.
- **Patch refusé ou introuvable** : la partie garde le sien, le motif
  s'affiche dans la fenêtre.
- **Durées mesurées** (Mac, les 186 patchs du dépôt, trois passes) :
  échange dans le moteur 0,06 ms en médiane, 0,15 ms au plus ; lecture
  0,02 ms en médiane, mais 41 à 255 ms à la première lecture d'un patch
  à table de fichier (`fx/boucle`, `exp/maree`, `exp/bugle`...), table
  gardée ensuite. D'où les deux temps.
- La fenêtre rattrape le moteur au passage suivant de son minuteur
  (30 fois par seconde) : nom, page, bus affiché.

### Patch en place rendu à `mr-brain` (28.C, codée le 2026-12-29, jamais essayée)

Exemple : `pad/brume` chargé dans la partie 2 puis retouché : le port de
sortie émet `F0 7D 06 01 01 "pad/brume" F7`, puis
`F0 7D 06 01 02 "pad/brume" F7` à la première retouche.

`F0 7D 06 <partie 0 ou 1> <état> <nom en ASCII> F7`, sur le port de
sortie `miss-tables`, celui des écrans.

| État | Sens |
|---|---|
| 0 | partie éteinte (nom vide) |
| 1 | patch en place, tel que son fichier |
| 2 | patch en place, retouché depuis sa lecture |

- **Nom** : comme pour la demande (28.B). Vide si le patch ne vient pas
  de `patches/` ou n'a pas de fichier.
- **Quand** : dès que le nom ou l'état d'une partie change, au passage
  du minuteur (30 fois par seconde) ; les deux parties sont redites
  chaque seconde, au cas où `mr-brain` a été relancé.

### Écrans rendus à `mr-brain` (21.D, à essayer)

Les deux écrans de la fenêtre sont déjà au format de la MK2 : 256 x 64
pixels, 1 bit, 8 pixels par octet, bit de poids fort à gauche. L'app
les envoie à `mr-brain`, qui les pose tels quels sur la MK2 quand une
track au synthé est choisie (sa 34.D).

- **Lien** : un port MIDI de sortie virtuel `miss-tables`, du même nom
  que le port d'entrée. `mr-brain` l'ouvre en entrée.
- **Message** : un SysEx par tranche de 8 lignes,
  `F0 7D 01 <écran 0 ou 1> <tranche 0 à 7> <293 octets> F7`. Les
  256 octets de la tranche sont tassés par groupes de 7, chacun précédé
  d'un octet qui porte leurs bits de poids fort : 256 + 37 = 293. C'est
  le format des écrans de `miss-track` (`host/ScreenLink.h`).
- **Bande partielle** (v0.73.0) : `7D 03 <écran> <tranche> <col>
  <count> <octets de 7 bits>`, les colonnes d'octets `col` à
  `col + count - 1` (0 à 31) des 8 lignes de la tranche, ligne après
  ligne, tassées comme une tranche. Une case de 8 colonnes fait
  6 + 64 + 10 + 2 = 82 octets au lieu de 299.
- **Cadence** : 9 000 octets par seconde au plus (`maxBytesPerSecond`),
  F0 et F7 compris. Les bandes qui ont changé passent d'abord, à tour
  de rôle, réduites aux colonnes changées (la tranche entière si elles
  le sont presque toutes). Sans rien de changé, une tranche entière est
  redite à tour de rôle, 16 par seconde : les deux écrans en une
  seconde, pour un `mr-brain` lancé après l'app.
- **Pourquoi un plafond** (mesures du 2026-12-28 sur le port de l'app) :
  sans lui, une page qui bouge envoyait 26 à 91 tranches par seconde,
  puis plus rien n'arrivait aux auditeurs pendant 12 à 38 s. 30 tranches
  par seconde en continu (8 970 octets) : aucun silence en 120 s, mais
  l'écran de la MK2 traînait, d'où les bandes partielles. La cause de la
  perte au-delà n'est pas établie.
- L'app envoie toujours, qu'on l'écoute ou non, et ce qu'elle affiche :
  la partie visée, la page, les valeurs jouées.

### Cible

> Arbitrage du 2026-12-28 (slice 21, ARBITRAGES.md) : la DT2 séquence
> le synthé par ses tracks MIDI 13 et 14, `mr-brain` relaie ses notes,
> ses CC et ses Program Change, et le synthé rappelle un état complet
> par pattern. Sont retirés de ce qui suit : les tracks 17 et 18,
> `FREEZE`, le « LIVE REC du Pi » et « un pad = un module » (les zones
> passent aux 8 boutons d'écran, les pads restent un clavier). `LINK`
> et le split sont en suspens. La section sera réécrite quand les
> propositions de la slice 21 seront confirmées.

**Tracks 17 et 18.** Les deux parties sont deux tracks de plus dans la
sélection de `mr-brain` : track 17 = partie 1, track 18 = partie 2, avec
les mêmes gestes que les 16 tracks de la DT2. La DT2 ne séquence pas le
synthé.

| Besoin | Bouton d'origine | Étiquette | Geste |
|---|---|---|---|
| Choisir la track 17 (partie 1) | `ALL` | `SYN 1` | appui |
| Choisir la track 18 (partie 2) | `AUTO_WRITE` | `SYN 2` | appui |
| Revenir à une track de la DT2 | SELECT | | SELECT + pad n, comme aujourd'hui |
| Entrer en édition, en sortir | `CONTROL` | `EDIT` | appui bref ; LED pleine en édition |
| Changer de module depuis `MATRIX` | `CONTROL` | `EDIT` | tenu + pad (marche aussi dans les autres modules) |
| Figer la boucle en pattern | `BROWSE` | `FREEZE` | appui : fige la track du synthé choisie |
| Effacer le pattern figé | ERASE | | ERASE tenu + `SYN 1` ou `SYN 2` |

- `FREEZE` ne concerne que les tracks 17 et 18.
- Le suivi automatique de la track est neutralisé quand une track du
  synthé est choisie.
- Les étiquettes sont des autocollants : un bouton se choisit sur sa
  place et sa LED. Leur table est tenue dans `mr-brain`.

**`LINK`**, réglage du projet : `OFF` (la track choisie joue sa partie
seule), `STACK` (17 ou 18 joue les deux parties), `SPLIT` (les pads du
bas jouent la partie 1, ceux du haut la partie 2).

**Split.** Exemple : limite après la rangée 1, track 17 choisie, arpège
tenu. Les 4 pads du bas tiennent une basse arpégée sur la partie 1 ; les
12 pads du haut jouent un lead en direct sur la partie 2.

- Limite réglable par rangée : 4 / 12, 8 / 8 (défaut) ou 12 / 4 pads.
- Chaque zone repart de la tonique, avec sa propre octave.
- L'arpège, le maintien et les encodeurs agissent sur la zone de la track
  choisie ; l'autre zone se joue en direct.

**« LIVE REC du Pi ».** Exemple : pattern B03 de la DT2, track 17
choisie. Une ligne est jouée dans la boucle de gestes sur 4 mesures, avec
un mouvement de la position de matrice. `FREEZE` la fige : la track 17 a
un pattern pour B03. La DT2 passe à B04, où rien n'est figé : la track 17
se tait. Retour à B03 : la ligne et son mouvement reprennent, même après
un redémarrage du Pi.

- La boucle de gestes reste le brouillon ; elle se fige en pattern par
  track du synthé, rangé par pattern de la DT2, rappelé par son Program
  Change, sauvé dans le projet.
- Le pattern garde le résultat (notes, pression, valeurs de paramètres
  telles qu'elles ont sonné) et le patch de chaque partie, pas les
  gestes. Longueur 1, 2, 4 ou 8 mesures.
- Pattern vide = silence. Pas d'édition pas à pas : on rejoue par-dessus
  ou on efface. À l'arrêt du transport les patterns se taisent et
  repartent du début au Start.

**Édition d'un patch.** En mode édition, un pad = un module, les
8 encodeurs règlent la page, les flèches changent de page. Pad 1 en bas à
gauche ; une rangée = un rôle, dans l'ordre du signal.

```
+----------+----------+----------+----------+
| 13       | 14       | 15       | 16       |
| OP 1     | OP 2     | OP 3     | OP 4     |  sources
+----------+----------+----------+----------+
| 9        | 10       | 11       | 12       |
| MATRIX   | MIXER    | FILTER   | AMP      |  chemin du signal
+----------+----------+----------+----------+
| 5        | 6        | 7        | 8        |
| ENV      | LFO      | MOD      | PERF     |  modulation
+----------+----------+----------+----------+
| 1        | 2        | 3        | 4        |
| FX       | BUS      | VOICE    | PART     |  sortie et réglages
+----------+----------+----------+----------+
```

| Pad | Module | Pages (8 encodeurs par page) |
|---|---|---|
| 13 à 16 | `OP 1` à `OP 4` | table et position, liste de formes, accord, phase à la note, traitements, enveloppe de niveau |
| 9 | `MATRIX` | les 16 pads deviennent les 16 cases ; encodeurs : profondeur et type de la case tenue, position dans la liste de matrices, lecture `GLIDE` / `NOTE` |
| 10 | `MIXER` | panoramique de chaque opérateur, niveau général, bruit, part filtre 1 / filtre 2 (les niveaux de sortie des opérateurs sont dans `MATRIX`) |
| 11 | `FILTER` | type, cutoff, résonance, drive, enveloppe, suivi de clavier |
| 12 | `AMP` | niveau, vélocité, enveloppe d'ampli |
| 5 | `ENV` | segments, courbes, boucle, déclenchement |
| 6 | `LFO` | forme, vitesse et multiplicateur, synchro, mode (`FRE` `TRG` `HLD` `ONE` `HLF`), fondu, phase de départ, pas |
| 7 | `MOD` | les 32 routes, 8 par page |
| 8 | `PERF` | les 8 macros (une page), scènes de la partie |
| 1 | `FX` | le gabarit de 8 cases de la partie |
| 2 | `BUS` | delay et reverb communs |
| 3 | `VOICE` | polyphonie, unisson, glide, `BEND`, gamme, dérive |
| 4 | `PART` | patch, niveau et panoramique de la partie, `LINK`, limite du split et octave de chaque zone, envois au bus |

- Un appui répété sur le pad passe à l'exemplaire suivant (`ENV` 1 à 3,
  `LFO` 1 à 4, `FILTER` 1 ou 2, pages de `MOD`).
- Créer une modulation : tenir `ENV` ou `LFO` et toucher un paramètre.
  Les sources sans pad se choisissent dans la page `MOD`.
- Dans `MATRIX`, les 16 pads sont les 16 cases : pad tenu + encodeur
  pour la profondeur, un autre pour le type. `EDIT` tenu + pad change de
  module.
- Les pads ne jouent pas de notes en mode édition : l'arpège tenu ou la
  boucle de gestes font entendre le patch.
- `SRC`, `RESO` et `STEPS` n'ont pas encore de pad (question 32).

**Scènes.** Le principe des scènes et verrous de `miss-track` (fondu
entre deux jeux de valeurs) s'appliquera aux paramètres d'une partie,
dans le module `PERF`. Seuls les paramètres continus entrent dans une
scène ; les autres gardent la valeur du patch. À cadrer.

## Code

```
music/
  libs/           partagé avec miss-track (cibles oalam-*)
    mk2/          HID, LED, écrans de la MK2 (ne sert pas à miss-tables)
    host/         file sans verrou, StatusCell, table des touches, suiveur de clock
    fx/           une classe par effet (Svf, Lofi, DjFilter, Kill, Gate, Drop, Comb,
                  Noise, Flanger, Chorus, Delay, Reverb, Limiter, Dist, Lfo)
    screen/       Screen, police 5 x 7, Pen, FxIcons
  miss-tables/
    engine/       moteur, sans JUCE ni matériel
      blocks/     les tables de familles : Sources, Processors, Filters,
                  Resonators, Effects
    host/         Player (MIDI vers moteur, clock), Facade (pages), Session,
                  PatchBrowser, TableCatalog ; sans JUCE
    app/          app Mac (JUCE)
    tools/        miss-tables-render, miss-tables-icons, akwf_tri.py
    bench/        miss-tables-bench
    patches/, tables/, manual/, tests/, third_party/
```

- **Familles enfichables** (`engine/Block.h`) : une table par famille,
  tenue à la main ; l'ordre de la table est l'ordre des valeurs du
  réglage `type` ou `model`. Une classe s'ajoute en fin de table : les
  valeurs écrites par nom dans les patchs ne bougent pas. Une classe
  donne son nom et un libellé par réglage de son emplacement ; les
  réglages restent ceux de l'emplacement. Pas de fonction virtuelle dans
  une boucle par échantillon.
- **Dépendances** : `sst-filters`, `sst-basic-blocks` (GPL-3.0) et
  `simde` (MIT), épinglés par commit ; code de Rings et de Plaits (MIT)
  copié sans modification dans `third_party/mutable/` ; nlohmann/json
  (MIT) ; JUCE pour l'app. Conséquence : `miss-tables` est GPL-3.0 s'il
  est diffusé.
- **Non-régression** : un jeu de rendus de référence (chaque patch en x1,
  x2, x4 et sur la phrase `--acid`) doit sortir identique à l'octet
  avant et après une slice qui ne vise pas à changer le son. Ils ne
  valent que pour une même construction.
- Commandes de construction, de test et de banc : README.md.

## Matériel

- **Pi 5**, 4 ou 8 Go, alimentation officielle, refroidisseur ; pas
  encore acheté.
- **Audio** : le DAC Sabre I2S de l'utilisateur est la sortie du synthé,
  câblée aux entrées de la DT2. Aucun DAC à ajouter.
- **Daisy** : elle porte `miss-track` dans la boîte, pas `miss-tables`.
- **Sur le Mac** : sortie audio courante, sans passer par la DT2.

## Phases

Chaque slice livre, avec son code, sa part du manuel. Le détail de
chaque slice (cadrage, critères, mesures, écoutes) est dans
ARBITRAGES.md, sous le même nom.

| Slice | Contenu | Version | Statut |
|---|---|---|---|
| 0 | `music/libs/` : `mk2`, `host`, `screen` sortis de `miss-track` | `libs/` 0.1.0 | fait ; hôte du Pi non reconstruit |
| 1.A | moteur seul, patch JSON, banc | 0.1.0 | fait |
| 1.B | app Mac jouée en MIDI | 0.2.0 | fait |
| 2 | cases anneau et sync, préréglages, phase à la note | 0.3.0 | fait, écouté |
| 3.A à 3.C | routes, enveloppes, LFO, macros ; SPD x MULT, modes, clock ; LFO en bande audio | 0.4.0 à 0.6.0 | fait, écouté |
| 4.A à 4.C | filtres : socle `sst-filters`, types écrits ici, types hors Hydrasynth | 0.7.0 à 0.11.0 | fait, écouté |
| 5.A à 5.D | tables à plusieurs cycles, morphing spectral, liste de formes, vraies tables WAV | 0.12.0 à 0.14.0, 0.39.0 | fait, écouté |
| 6.A à 6.C | mutants spectraux, famille acide, mutants par échantillon | 0.15.0 à 0.17.0 | fait, écouté |
| 6.D, 6.E | résonateur modal de Rings, source Plaits (8 modèles) | 0.18.0, 0.19.0 | fait, écouté |
| 6.F | interface enfichable par classe | 0.20.0 à 0.23.0 | fait |
| 6.G, 6.H | modèles de Plaits et de Rings restants | jusqu'à 0.28.0 | fait, écouté |
| 7.A à 7.E | `libs/fx/`, inserts, bus, effets calés sur la clock, modulation des effets | 0.29.0, 0.30.0, 0.34.0, 0.38.0 | fait, écouté ; clock essayée par simulation, pas sur la DT2 |
| 7.F | saturation à types `DIST` | 0.31.0, 0.31.1 | fait, écouté |
| 8.A à 8.E | vignettes, export vers le manuel, fenêtre du Mac, valeurs jouées | 0.32.0 à 0.38.2 | fait, essayé : « à affiner, mais ça me convient » |
| 8.F | vignettes larges, pictogrammes des modèles | 0.40.0, 0.41.0 | codé ; à regarder à l'écran |
| 8.G | cellules de la matrice dans la fenêtre : pages `MATRIXA`, `MATRIXB`, `MATRIXOUT` sur l'emplacement le plus proche de `POS` ; `MatrixList::nearest`, `setMatrix`, événement `matrix` ; sauvegarde d'un emplacement touché en cases | 0.68.0 | codé le 2026-12-26 ; pages vues en capture sur `essais/hydra` ; réglage à l'encodeur couvert par les tests ; essayée par l'utilisateur dans la fenêtre le 2026-12-27 (« essai fructueux ») |
| 8.H | routes de modulation dans la fenêtre (module `MOD`, 4 pages de 8 routes) | 0.61.0 | codé ; essayé dans la fenêtre le 2026-12-26 |
| 9.A | moteur à deux parties | 0.46.0 | fait ; rendu à deux patchs à écouter |
| 9.B | deux parties dans l'hôte et l'app | 0.47.0, 0.48.1 | codé ; fenêtre à essayer |
| 10 | bibliothèque de patchs par instrument, lot `exp/`, second lot | 0.42.0, 0.43.0, 0.49.0 | fait ; tri à l'oreille à faire |
| 11.A | LFO à pas, `opN.pitch` | 0.45.0 | fait ; jamais écouté |
| 11.B | édition des pas dans l'app | 0.48.0 | codé ; à essayer |
| 12.A à 12.C | tables de fichier à l'encodeur `TBL` par dossier, retrait des tables inutilisées, tri de la banque akwf | 0.50.0 | codé ; à essayer dans la fenêtre |
| 13.A | prise à machines dans le moteur : 32 cases par source, déclaration d'une machine, porte, noms de cases dans le patch | 0.51.0 | fait ; aucune machine dans la table, rien à écouter |
| 13.B (socle) | pages du module `SRC` selon le modèle, page commune (`MDL`, `PIT`, `LVL` en dernière case), geste `MDL`, crans des cases | 0.52.0 | codé ; à essayer dans la fenêtre |
| 13.B (suite) | points de page, encodeur tourné (nom long au bandeau, valeur sous le dessin, retour au nom après 1 s), case sans réglage vide ; module `SRC` seul, les autres en 14.A | 0.55.0 | fait le 2026-12-26 ; essayé dans la fenêtre par l'utilisateur, concluant |
| 13.C | machine `SWARMER` ; `TUNE` et `PIT` à la manière du Digitone (demi-ton par cran, centième en fin, octave avec `Ctrl`, deux décimales, règle graduée) ; dessin large `DET` / `MIX` | 0.53.0 | fait ; `DET` réglé à l'écoute, patchs `nuee` écoutés le 2026-12-26 |
| 13.D | machine `FM DRUM` : 4 pages, 29 cases, 7 algorithmes, bruit, transitoires de synthèse ; ses dessins | 0.54.0 | fait ; écouté le 2026-12-26 (kick, caisse, charley) |
| 13.E | quatorze patchs des machines (`perc/fmd-*`, `pad/nuee`, `pad/nuee-sombre`, `lead/nuee-scie`, `bass/nuee-basse`) et chapitre « Machines » du manuel | 0.56.0 | fait le 2026-12-26 ; écouté le 2026-12-26 : charleys calés sur des samples de 909, lead et basse repris ; slice 13 close |
| 14.A | cadre commun à toutes les pages : points de page, encodeur tourné, nom long par réglage ; valeurs de 0 à 127 et de -64 à 63 ; `PIT` du résonateur comme `TUNE` | 0.57.0 | codé le 2026-12-26 ; à essayer dans la fenêtre |
| 14.B | ordre des cases : un écran = un objet, niveau en fader en dernière case | 0.58.0 | codé le 2026-12-26 ; à essayer dans la fenêtre |
| 14 (retours d'essai) | bandeau par écran (`P1:` / `P2:`, nom long du côté de l'encodeur), flèches latérales = module et verticales = page, pictogramme du type de filtre, dessins de `DRV` / `ENV` / `KEY` et de `STRC`, sortie muette sur une valeur non numérique | 0.59.0 | codé le 2026-12-26 ; à essayer dans la fenêtre ; visuels Elektron des LFO et protection de niveau à cadrer |
| 14.C | réglages à choix : pilule d'interrupteur (`PHS`), mot sur une pilule (`MRPH`, `FLT`, `SHP`, `ROUT`) ; titre de groupe `ENV` sous les enveloppes | 0.62.0 | codé le 2026-12-26 ; à essayer dans la fenêtre |
| 14.D | gestes de page dans l'app : défaut d'un réglage, page aux défauts, à l'état sauvé, au hasard, valeurs chiffrées | 0.63.0 | codé le 2026-12-26, touches arbitrées le même jour ; à essayer dans la fenêtre |
| 14.E | manuel : vignettes réexportées avec leurs points de page, textes des pages des modules repris | 0.63.1 | fait le 2026-12-26 ; slice 14 codée en entier, 14.C et 14.D à essayer dans la fenêtre |
| 15.A à 15.E | outil Mac à part : un patch complet tiré d'un son de référence, par un modèle audio pré-entraîné que l'on affine sur des rendus du moteur, puis retouche par la mesure | | cadré le 2026-12-26 (ARBITRAGES.md, « Slice 15 ») ; propositions 1 à 10 confirmées ; 15.A (socle) codée le 2026-12-26, miss-match v0.2.0 ; 15.B (jeu d'exemples) codée le 2026-12-26, miss-match v0.3.0 ; 15.C entamée le 2026-12-26, miss-match v0.5.0 (15.C1 : modèle de zéro au palier a, 7,24 dB d'écart médian contre 13,21 au hasard ; entraînement sur 300 000 puis 1 000 000 fait dans la nuit : 6,31 puis 5,13 dB contre 12,55 au hasard sur les mêmes exemples ; banc des pré-entraînés et paliers b, c à venir) ; 15.D et 15.E à venir |
| 16.A | habillage de la fenêtre : bandeau, afficheur des deux patchs, rang des parties, encodeurs dessinés, focus clavier pris d'office | 0.64.0 | codé le 2026-12-26 ; regardé à l'écran le même jour |
| 16.B | schéma de la voix : blocs dans l'ordre du signal, module affiché allumé, opérateurs rangés d'après la matrice, blocs coupés, routes du module affiché ; `host/Schema` sans JUCE | 0.65.0 | codé le 2026-12-26 ; regardé en capture sur deux patchs, pas essayé au clavier |
| 16.C | oscilloscope de sortie dans le cadre `OUT` : une période de la partie visée, calée sur la dernière note, ramenée à sa crête, crête en dBFS ; `engine/Scope` sans JUCE | 0.66.0 | codé le 2026-12-26 ; regardé en capture sur un patch (`fx/vortex`, deux notes) ; essayé par l'utilisateur le même jour : « c'est fonctionnel » |
| 16.D | cadre `MATRIX` du schéma : frise des emplacements, grille 4 x 4, blocs d'opérateur enrichis ; `Schema::slots` | 0.67.0 | codé le 2026-12-26 à la place de la zone de détail du focus, codée puis retirée le même jour sur décision de l'utilisateur (elle répétait les écrans ; ARBITRAGES.md, « État de la 16.D ») ; regardé en capture sur `fx/vortex` et `essais/hydra` ; essayé par l'utilisateur le même jour : « essai fructueux » |
| 16.E | manuel : note `04-app-mac.md` reprise (zones de la fenêtre, schéma de la voix, cadre `MATRIX`, oscilloscope), trois captures | 0.67.1 | fait le 2026-12-26 ; slice 16 close |
| 17 | morphing entre les deux parties par transport du spectre, commandé par un crossfader | | cadrée et arbitrée le 2026-12-27 (ARBITRAGES.md, « Slice 17 ») ; essai hors ligne écouté ; à coder |
| 18 | variante d'un patch capturée dans une macro : routes écrites depuis l'écart entre l'état sauvé et l'état réglé, page `PERF`, commande MIDI des macros | | cadrée et arbitrée le 2026-12-27 (ARBITRAGES.md, « Slice 18 ») ; à coder ; tiendra lieu de scènes |
| 19 | table d'onde tirée d'un sample : outil hors ligne `tools/sample_table.py`, découpe par la hauteur ou par tranches, 256 cycles au plus | | cadrée le 2026-12-27, propositions à confirmer (ARBITRAGES.md, « Slice 19 ») |
| 20 | machine granulaire `GRANULAR` dans la source : banque de samples, grains, tête de lecture, hasards | | cadrée le 2026-12-27, propositions à confirmer (ARBITRAGES.md, « Slice 20 ») |
| 21 | le synthé séquencé par la DT2 et réglé depuis la MK2 : commandes de zone et d'encodeurs, macros et CC de base (repris par la slice 29), état par pattern rappelé au Program Change, écrans rendus à `mr-brain` | | cadrée le 2026-12-28 (ARBITRAGES.md, « Slice 21 »), propositions 1 à 10 à confirmer ; 21.B à 21.D à coder |
| 21.A | commandes de la MK2 reçues par le port (CC du canal 16 : partie, zone, page, encodeurs), huit zones dans la façade, la fenêtre suit | 0.69.0 | codé le 2026-12-28 ; 380 tests verts ; jamais essayé avec `mr-brain` ni la MK2 (ARBITRAGES.md, « État de la 21.A ») |
| 21.E | choix du patch depuis la MK2 : liste par famille à l'écran gauche, chargement à chaque cran | 0.72.0 | codé le 2026-12-28, à essayer avec `mr-brain` |
| 21.D | écrans de la fenêtre envoyés à `mr-brain` en SysEx sur un port de sortie `miss-tables` | 0.70.0 | codé le 2026-12-28 ; 382 tests verts ; lien jamais essayé (ARBITRAGES.md, « État de la 21.D ») |
| 24 | filtre pied / largeur (`BASE`, `WDTH`) avant les filtres à types, en page 2 de `FILTER1`, à la manière du base-width des Elektron | | cadrée le 2026-12-28 (ARBITRAGES.md, « Slice 24 »), propositions 1 à 10 confirmées, places de la page 2 arbitrées sur le relevé du manuel du Digitone II ; **24.A à 24.C codées le 2026-12-28** (v0.76.0, 400 tests, 200 rendus de patchs identiques à l'octet), jamais écoutée ni essayée dans la fenêtre ; **24.D (`DEL`, `RSET`, `BW.RT`) cadrée, confirmée et codée le 2026-12-28** (v0.77.0, 405 tests, rendus identiques à l'octet), jamais écoutée ni essayée dans la fenêtre |
| 25 | CONTROL tenu + encodeur sur la MK2 : le `Ctrl` + encodeur du clavier, CC 40 à 47 du canal 16 (poser un effet dans une case `FX` sans le Mac) | 0.78.0 | bouton arbitré le 2026-12-28 (ARBITRAGES.md, « Slice 25 ») ; codée le 2026-12-28, 405 tests verts ; jamais essayée avec `mr-brain` ni la MK2 |
| 26 | une case `FX` = un effet = son niveau ; les seconds (`COMB2`, `DIST2`...) quittent les cases pour une page de réglages par effet, écrite dans le patch quand elle s'écarte des défauts | | cadrée le 2026-12-28 (ARBITRAGES.md, « Slice 26 ») ; 7 points arbitrés le 2026-12-29 (menu de pages par SHIFT + `FX`, delay / réverbe / chorus des Elektron) ; chorus en envoi commun, 12 constantes ouvertes ; pages de réglages confirmées le même jour ; 26.A codée le 2026-12-29 (seconds sortis des cases, 12 constantes ouvertes, 409 tests verts, jamais écoutée) ; 26.B codée le 2026-12-29 (menu des réglages `FXSET`, 11 pages `FX.<effet>` et `BUS`, pictogrammes, écriture au plus court, touche `X` du Mac, 414 tests verts, jamais essayée) ; 26.C codée le 2026-12-29 (une route déplace un réglage de page continu, 416 tests verts, jamais écoutée) ; 26.D : les 40 patchs migrés le 2026-12-29 (`miss-tables-render --migrate`, rendu identique à l'octet), manuel repris le même jour ; 26.E codée le 2026-12-29 (page delay des Elektron, 8 cases ; les échos ne vont plus à la réverbe que par `delay.reverb`, 15 patchs changent de son) ; 26.F codée le 2026-12-29 (page réverbe des Elektron, 7 cases ; `lowcut` remplacé par `delay.hpf` et `reverb.hpf`, 11 patchs migrés, 6 changent de son, 427 tests verts, jamais écoutée) ; 26.G codée le 2026-12-29 (chorus en envoi commun dans le bus, page chorus des Elektron, 7 cases ; les 24 patchs à `CHOR` changent de son, 434 tests verts, jamais écoutée) ; reste SHIFT + bouton 8 côté `mr-brain` ; v0.79.0 |
| 27 | calcul de cycle vectorisé : transformée inverse réelle et vectorisée, fondu des deux cycles et `STRETCH` / `FORMANT` sans puissance par harmonique ; borne de bande du cycle en x2 et x4 après écoute | | cadrée le 2026-12-29 après le banc du Pi 3 (ARBITRAGES.md, « Slice 27 ») ; arbitré le même jour : pffft, références refaites au seuil de -100 dB, borne de bande après écoute ; pas d'entraînement `miss-match` en cours, références refaites à la 27.B ; question 5 (mesure sur ARM) ouverte ; 27.A (mode `morph` du banc, compte des cycles) codée le 2026-12-29, 406 tests verts, mesurée sur le Mac et le Pi 3 ; 27.B (transformée inverse réelle de pffft) codée le 2026-12-29 sur la branche `slice-27b`, 398 tests verts, transformée 5,7 fois plus rapide sur le Mac, jamais écoutée ; 27.C (fondu vectorisé, `STRETCH` sans puissance par harmonique) codée le 2026-12-29 sur la même branche, 399 tests verts, `2 trait.` en x4 de 430,8 à 236,1 µs par bloc sur le Mac et de 14 487,8 à 8 114,9 µs sur le Pi 3, fondu sans gain sur le Pi 3 (cause à profiler), jamais écoutée ; 27.D (borne de bande du cycle en x2 et x4) écoutée par l'utilisateur le 2026-12-29 (« la différence n'est pas flagrante, ça vaut l'optimisation ») et codée le même jour, 400 tests verts, `2 trait.` en x4 à 152,4 µs par bloc sur le Mac et 4 762,0 µs sur le Pi 3 (14 487,8 avant la slice, 3,0 fois moins) ; slice ramenée sur `master` le 2026-12-29 par un commit de fusion repéré par le tag `miss-tables-slice-27-fusion` (annulable par `git revert -m 1`) ; v0.80.0 |
| 28 | bus choisi entre les deux parties (un seul porteur fait foi, partie 1 en cas de conflit, défauts sinon) ; patch chargé par son nom et nom rendu à `mr-brain`, pour ses patchs par pattern | | cadrée et arbitrée le 2026-12-29 (ARBITRAGES.md, « Slice 28 ») ; 28.A codée le 2026-12-29 (règle du bus, jamais écoutée) ; 28.B codée le 2026-12-29 (patch demandé par son nom, SysEx `7D 04` et `7D 05`, jamais essayée) ; 28.C codée le 2026-12-29 (nom du patch en place rendu à `mr-brain`, SysEx `7D 06`, 430 tests verts, jamais essayée) ; v0.81.0 |
| 29 | les CC de la DT2 règlent le synthé : macros (CC 70 à 77), niveau des cases d'effets et envois (CC 80 à 90), puis tout paramètre par une table `"cc"` du patch (16 entrées, le plafond des `VAL` de la DT2) ; valeurs de jeu, non écrites dans le patch | 0.82.0, 0.83.0 | cadrée le 2026-12-29, arbitrée le 2026-12-30 (ARBITRAGES.md, « Slice 29 ») ; remplace la tranche 21.B ; 29.A à 29.D codées le 2026-12-30, jamais essayées |
| 30 | chaîne d'effets par défaut, plus de case à `OFF` | 0.84.0 | codée le 2026-12-30, jamais essayée |
| 31 | effets `CLIP` et `EQ`, plafond de sortie en crête vraie | 0.85.0 | 31.A à 31.D codées le 2026-12-30, jamais écoutées ; 31.E à cadrer |
| 32 | cible et profondeur sur la page `LFOn`, viser en tournant | 0.86.0, 0.87.0 | codée le 2026-12-30, jamais essayée |
| 33 | séquenceur `SEQ` dans l'app : une séquence par track, 8 pages de 16 pas, page `TRIG`, verrous, sauvegarde par pattern | 0.88.0 à 0.97.1 | arbitrée le 2026-12-30 (ARBITRAGES.md, « Slice 33 ») ; 33.A (modèle, lecture, fichier) et 33.B (messages des pads, état de la page) codées, jamais essayées ; 33.D, 33.E, 33.G codées ; 33.F (sauvegarde par pattern, v0.94.0) et 33.H (vitesse par track, v0.95.0) codées le 2026-12-30, jamais essayées ; 33.C.1 (valeurs de trig : modèle, lecture, fichier, v0.96.0) codée ; 33.C.2 (pages `TRIG1`, `TRIG2`, `SETUP`, accords, v0.97.0) codée le 2026-12-31, jamais essayée ; 33.I (manuel, v0.97.1) faite le 2026-12-31 ; 33.J (mute d'une séquence, v0.98.0) codée le 2026-12-31, jamais essayée |
| 34 | enregistrement en direct dans `SEQ` : durée tenue vers `LEN`, courbe de pression dans le trig, swing du séquenceur | 0.99.0 | arbitrée le 2026-12-31 (ARBITRAGES.md, « Slice 34 ») ; 34.B (note et durée écrites au pas le plus proche) essayée ; 34.A (courbe de pression) et 34.C (swing) codées en 0.101.0, jamais essayées ; 34.D (manuel) complétée |
| 35 | décaler d'un pas la page d'une séquence `SEQ` (slice 44 de `mr-brain`) | 0.100.0 | codée le 2026-12-31 (ARBITRAGES.md, « Slices 35 et 36 »), jamais essayée |
| 36 | métronome de l'app quand `mr-brain` tient l'horloge (slice 45 de `mr-brain`) | 0.102.0 | codée le 2026-12-31, jamais écoutée |
| à venir | hôte du Pi 5 ; `LINK` et split (en suspens, slice 21) ; scènes | | à cadrer, ordre non arbitré |

## Questions ouvertes

Les numéros jusqu'à 28 sont ceux de l'ancienne spec, que le code et le
journal citent ; les questions tranchées n'y figurent plus. Les numéros
30 et suivants ont été relevés dans le corps du texte à la relecture du
2026-12-25.

1. **Sortie** : une paire suffit-elle, ou deux paires un jour ?
2. **Licence** : ouvert pour une reprise de code de Vital.
4. **Scènes et verrous** sur les paramètres d'une partie : à cadrer avec
   le module `PERF`.
5. **Ordre des slices à venir**, et numéro de la slice « LIVE REC du
   Pi » dans `mr-brain`.
6. **Apports DUAL-VCO** : position de matrice par voix en lecture
   `NOTE` ; `BEND` commun ou par opérateur ; sort du patch d'essai
   « Duck ».
18. **Unisson** : son coût dans le réservoir de 16 voix.
22. **Latence du synthé** par rapport aux tracks de la DT2 : à mesurer.
23. **Couleur des pads par zone de split**, clignotement des LED
    `SYN 1` / `SYN 2`.
25. **Effets partagés avec une Daisy** : `libs/fx/` compilé pour deux
    cibles.
26. **Table des SysEx** et **table des numéros NRPN**.
27. **Câblage du Mac vers les entrées de la DT2.**
30. **`STRING` à `damping` 1** ne s'éteint pas : borner la course comme
    pour `FM` et `STRING REV`, ou garder le maintien comme effet.
31. **Limiteur par voix dans le résonateur**, pour un son tenu.
32. **Place de `SRC`, `RESO` et `STEPS`** sur les 16 pads de la MK2 ;
    geste de sortie du module `MATRIX` ; bascule rapide édition / jeu.
33. **96 kHz** si le Pi 5 suit : calcul à 96 kHz avec sortie à 48 kHz
    (le x2 actuel) ou sortie à 96 kHz.
34. **Deux parties et bus** : niveau auquel les échos entrent dans la
    réverbe.
35. **Déclenchement d'une enveloppe par un LFO** (lot `exp/`).
36. **Page `SRC` sans effet à l'oreille dans l'app** : le nom du modèle
    change, pas le son ; non reproduit dans le moteur ni dans l'hôte.
37. **Propositions posées en codant et jamais confirmées** : elles sont
    décrites ici comme le comportement de l'outil ; leur liste, slice par
    slice, est dans ARBITRAGES.md (« Posé en codant », « Posé sans
    arbitrage »).
38. **Source dans la matrice** (notée le 2026-12-25) : la source
    (modèle de Plaits, `SWARMER`, `FM DRUM`) n'a ni ligne ni colonne
    dans la matrice 4 x 4 ; elle ne fait que s'additionner aux
    opérateurs à l'entrée du filtre 1. Lui donner une cinquième ligne
    (la source module un opérateur en `PHASE`, `SYNC` ou `RING`), une
    cinquième colonne (un opérateur module la source), ou les deux ?
    Obstacle : la matrice calcule les 4 opérateurs échantillon par
    échantillon, la source tourne par tranches de 16.
39. **Overdrive à la manière de la DT2** (idée du 2026-12-26) : un
    overdrive qui réchauffe le son, en insert et sur le mix final.
    L'insert existe (`DIST`, type `OVDR`, slice 7.F). L'étage sur le
    mix final est fait (slice 22.A, `bus.drive`, v0.74.0).
40. **Niveau global d'effet et page de configuration des envois**
    (idée du 2026-12-26, d'après la DT2) : un niveau global par effet
    d'envoi et une page de réglages communs. Aujourd'hui : pages `FX.DLY`,
    `FX.REV` et `BUS` du menu des réglages (slice 26.B), envois par les cases `DLY`
    et `REV` de chaque partie. À cadrer avec la question 34.
41. **Macros** (constat du 2026-12-26) : seules les sources `macro1` à
    `macro8` existent dans les routes (slice 3.A). Pas de page `PERF`
    dans la fenêtre, pas de commande MIDI, pas de nom ni de valeur
    gardée par macro ; les routes se règlent dans la fenêtre depuis
    la 8.H (module `MOD`).
42. **Matrice à deux niveaux** (idée du 2026-12-26) : un premier niveau
    où l'on choisit un préréglage par emplacement, avec ses quelques
    réglages éventuels ; un second niveau, éditeur de préréglage,
    cellule par cellule. La 8.G cadrée ne décrit que le second.
43. **La source dans la matrice** (idée du 2026-12-27) : aujourd'hui
    la source ne module pas les opérateurs et n'est pas modulée par
    eux. Deux pistes : une ligne « source vers OP n » de plus dans la
    matrice (4 cases ; phase ou anneau depuis un modèle de Plaits, une
    machine ou le nuage de grains de la slice 20), ou un type
    d'opérateur qui lit un sample en grains (jusqu'à 4 nuages par
    voix, charge multipliée, phase et sync sans prise sur eux). Non
    retenu pour la slice 20, qui reste une machine de la source
    (ARBITRAGES.md, « Slice 20 »).
