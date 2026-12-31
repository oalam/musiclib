# miss-tables

Synthé à tables d'onde joué par `mr-brain`. Le cadrage est dans
[SPEC.md](SPEC.md) (fait foi), le mode d'emploi dans [manual/](manual/_index.md),
l'historique dans [CHANGELOG.md](CHANGELOG.md).

État (v0.72.1) : slices 0 à 7 faites et écoutées ; slice 8 (fenêtre du
Mac) faite, matrice comprise (8.G essayée le 2026-12-27) ; slices 9 (deux parties), 10
(71 instruments) et 11 (LFO à pas) codées, à écouter et à essayer ;
slice 13 (machines `SWARMER` et `FM DRUM`, 14 instruments) faite et
écoutée ; slice 14 (écrans à la manière du Digitone) codée en entier,
14.C et 14.D à essayer ; slice 16 (fenêtre du Mac en panneau : schéma
de la voix, cadre `MATRIX`, oscilloscope de sortie) faite et essayée. Le
synthé se joue en MIDI dans une app Mac : 4 opérateurs à table, matrice
4 x 4, source Plaits ou machine, deux filtres par voix, résonateur, effets d'insert
par partie, bus delay / réverbe, deux parties. Un patch se règle dans la
fenêtre, au clavier du Mac, matrice comprise (pages `MATRIXA`,
`MATRIXB`, `MATRIXOUT`) ; pas encore de page d'édition à la MK2 ni de version Pi 5. Le
détail slice par slice est dans manual/31-etat.md. Le fonctionnement du moteur (table d'onde, opérateur, matrice,
modulation, passage de 4 opérateurs à 16 voix) est expliqué dans
manual/40-moteur.md, « Comprendre le moteur ».

## Ce qui existe

| Dossier | Contenu |
|---|---|
| `engine/` | moteur C++ sans JUCE ni accès au matériel : sources et routes de modulation (`Mod`), 2 filtres par voix calculés par `sst-filters` par groupes de 4 voix (`Filters`), tables d'onde (`Wavetable`), banque de tables et lecture des fichiers WAV (`TableBank`), enveloppe (`Envelope`), matrice 4 x 4 et liste de 8 emplacements (`Matrix`), voix à 4 opérateurs (`Voice`), réservoir de 16 voix (`Synth`), paramètres déclarés par nom (`Params`), lecture d'un patch JSON (`Patch`), décimateur du suréchantillonnage et interpolateur du chemin inverse (`Decimator`), résonateur par voix (`Resonator`), source par voix (`Source`), interface enfichable (`Block` : nom et libellés d'une classe ; `blocks/` : une table par famille, `blocks/Sources.cpp` pour les 8 modèles de Plaits, `blocks/Resonators.cpp` pour le résonateur modal, la corde et les cordes sympathiques de Rings, `blocks/Processors.cpp` pour les 7 traitements d'opérateur, décrits par `Processor`, `blocks/Filters.cpp` pour les 28 types de filtre, décrits par `blocks/FilterModel.h`) ; bus delay / réverbe commun (`Bus`) |
| `third_party/mutable/` | résonateur modal et corde de Rings et 17 moteurs de Plaits (Mutable Instruments, licence MIT), copiés tels quels ; provenance dans son README |
| `third_party/pffft/` | transformée de Fourier vectorisée de Julien Pommier (licence FFTPACK, de type BSD), copiée telle quelle : transformée inverse du calcul de cycle ; provenance dans son README |
| `host/` | entre un hôte et le moteur, sans JUCE (`Player`) : évènements de jeu, traduction du MIDI, canal vers partie, file vers le fil audio, rendu par tranches qui pose chaque note à sa place dans le bloc ; `Session` : ce qui est gardé d'un lancement à l'autre (`session.json`) ; `Sequence` et `SequenceFile` : séquenceur `SEQ` (slice 33.A), modèle, lecture sur la clock et fichier `<projet>.seq.json` |
| `app/` | app Mac (JUCE) : `SynthHost` (sortie audio, entrées MIDI, port virtuel `miss-tables`), `MainComponent` (fenêtre) |
| `../libs/` | bibliothèques partagées avec `miss-track` ; servent ici `host/Queue.h` (file sans verrou), `host/StatusCell.h` (case d'état du fil audio vers la fenêtre), `fx/` (effets) et `screen/` (écran en mémoire et boîte à dessin des vignettes) |
| `bench/` | `miss-tables-bench`, banc de charge hors ligne |
| `tools/` | `miss-tables-render`, rendu d'un patch dans un fichier WAV (une phrase, ou une note seule avec `--note`) et export de la table des réglages (`--params`) ; `miss-tables-icons`, export SVG des vignettes pour le manuel (`manual/icones.sh`) ; `cale_fmdrum.py`, calage d'un patch `FM DRUM` sur un sample de référence ; `akwf_tri.py`, tri de la banque akwf ; `prepare_midi.py`, préparation d'une interprétation de piano pour le jeu en direct ; `play_midi.py`, lecture d'un fichier MIDI sur le port virtuel, à vitesse réglable |
| `midi/` | interprétations de piano à deux mains (MAESTRO v3), prêtes à jouer sur le port virtuel ; voir « Jouer une interprétation de piano » |
| `patches/` | un fichier JSON par patch, rangés par rôle : `bass/`, `acid/`, `lead/`, `pad/`, `keys/`, `perc/`, `fx/` (128 instruments), `exp/` (10 instruments expérimentaux sur les tables de `tables/tiers/`), `essais/` (74 patchs d'essai des slices) |
| `tables/` | tables d'onde en fichiers WAV (cycles de 2 048 échantillons, ou de la taille que le fichier écrit) ; `tables/tiers/` est ignoré par git |
| `tests/` | tests Catch2, en miroir de `engine/` et de `host/` |

## Construire

Le build se fait hors du vault, dans `~/.cache/miss-tables/build`. Catch2,
nlohmann/json et JUCE (9.0.6) sont téléchargés par CMake à la première
configuration.

```bash
cd miss-tables
cmake --preset default
cmake --build --preset default -j 8
cmake --preset default -DMISSTABLES_BUILD_APP=OFF   # moteur, outils et tests seuls, sans JUCE
```

Pour ne pas télécharger JUCE une seconde fois quand `miss-track` est déjà
construit :

```bash
cmake --preset default -DFETCHCONTENT_SOURCE_DIR_JUCE=$HOME/.cache/mr-trackz/build/_deps/juce-src
```

## Lancer l'app

```bash
open ~/.cache/miss-tables/build/MissTables_artefacts/Release/miss-tables.app --args "$PWD/patches/essais/stack.json"
```

Sortie audio courante du Mac, notes par le port MIDI virtuel `miss-tables`,
par une entrée cochée dans `AUDIO / MIDI` ou par le clavier de la
fenêtre. Réglages gardés dans `~/Library/Application Support/miss-tables/`
(`audio.xml`, `session.json` : patch, canal MIDI, niveau et panoramique de
chaque partie). Mode d'emploi : [manual/](manual/_index.md),
partie 5.

La fenêtre montre les deux écrans de la MK2 sur la page d'un module,
et autour d'eux un bandeau d'état, le schéma de la voix (le module
affiché allumé, la matrice dessinée) et l'oscilloscope de la note jouée.
Flèches : module (gauche, droite) et page (haut, bas). `Alt` + flèches (ou `Ctrl`, si Mission Control ne les prend pas) :
patch voisin du dossier (gauche, droite), dossier voisin (haut, bas).
`Tab` : le
clavier passe des notes (`PLAY`) au réglage des 8 encodeurs (`EDIT` :
`A Z E R T Y U I` monte, `Q S D F G H J K` descend, `Maj` affine, barre
d'espace = note d'essai). `Cmd` + `S` écrit le patch dans son fichier.

Pas d'un LFO en forme `step` : case `LEN` de la page `LFOnB` pour leur
nombre, module `STEPS` pour leurs valeurs (8 pas par page, un cran par
demi-ton, `Maj` au centième).

Deux parties : touches `1` et `2` pour la partie visée (pages, clavier,
changement de patch, sauvegarde), `Maj` + `2` pour éteindre la partie 2.
Dès que la partie 2 a un patch, son canal MIDI (14 au départ, `CH 2` dans
`AUDIO / MIDI`) joue ce patch et tous les autres canaux la partie 1.

## Tests

```bash
ctest --preset default                                    # tout
~/.cache/miss-tables/build/miss-tables-tests --list-tests # la liste des tests
~/.cache/miss-tables/build/miss-tables-tests "la position glisse*"   # un test, par son nom
ctest --preset default -R "prereglages"                   # les tests dont le nom contient un mot
~/.cache/miss-tables/build/miss-tables-tests "[player]"   # un fichier de `tests/host/`, par tag
~/.cache/miss-tables/build/miss-tables-tests "[seq],[seqfile],[trig]"   # le séquenceur `SEQ`, son fichier, ses pages `TRIG`
```

Les tests d'un fichier portent sur une classe (`tests/engine/MatrixTest.cpp`
pour `engine/Matrix`) ; ceux de `engine/` se lancent par leurs noms, ceux
de `tests/host/PlayerTest.cpp` portent les tags `[host]`, `[midi]` et
`[player]`, ceux des vignettes (`tests/engine/IconsTest.cpp`) le tag
`[icons]`, ceux des valeurs jouées le tag `[live]`. L'app (`app/`) n'a pas de test.

## Banc de charge

```bash
~/.cache/miss-tables/build/miss-tables-bench [secondes par situation]
~/.cache/miss-tables/build/miss-tables-bench live   # relevé de l'état joué seul
~/.cache/miss-tables/build/miss-tables-bench parts  # 16 voix dans une partie, puis 8 + 8 dans deux (slice 9)
~/.cache/miss-tables/build/miss-tables-bench morph  # coût d'un calcul de cycle par niveau et par traitement, cycles calculés par bloc (slice 27.A)
```

48 kHz, blocs de 64, soit 64 / 48 000 = 1 333 µs par bloc. La charge est le
temps de calcul rapporté à cette durée. Pas de seuil avant la mesure du Pi 5
(SPEC.md) : sur le Mac, le banc compare les variantes.

Mesure du 2026-12-23 (slice 5.A, Mac M4 Pro, 16 voix, `STACK FB`, moyenne
par bloc) : les 4 opérateurs entre deux cycles d'une table de 64 coûtent
27,2 µs contre 25,8 en x1, 56,9 contre 51,4 en x2, 114,1 contre 105,2 en
x4, soit 5 à 11 % de plus (une seconde lecture de table par opérateur).

Mesure du 2026-12-23 (slice 5.B, mêmes conditions, table `pwm`) : en
morphing spectral, position fixe 52,7 µs en x2 (rien à recalculer) ;
position promenée par un LFO sur les 4 opérateurs 78,4 µs en x1, 165,8 µs
en x2 (12,4 % du bloc), 321,1 µs en x4 (24,1 %). Détail dans SPEC.md.

Mesure du 2026-12-23 (slice 6.A, mêmes conditions, table `saw`, `STRETCH`
puis `SMEAR` modulés sur les 4 opérateurs) : 104,2 µs en x1, 216,2 µs en
x2 (16,2 %), 449,3 µs en x4 (33,7 %).

Mesure du 2026-12-23 (slice 6.C, mêmes conditions, `FOLD` en sinus puis
`RESO` sur les 4 opérateurs) : 90,0 µs en x1, 181,9 µs en x2 (13,6 %),
369,9 µs en x4 (27,7 %).

Mesure du 2026-12-23 (slice 6.D, mêmes conditions, 16 voix dans le
résonateur de Rings) : 74,0 µs en x1, 146,6 µs en x2 (11,0 %), 291,2 µs
en x4 (21,8 %).

Mesure du 2026-12-23 (slice 6.H.1, mêmes conditions, 16 voix dans la
corde `STRING` de Rings, qui tourne à 48 kHz derrière un pont de
cadence) : 50,4 µs en x1, 126,2 µs en x2 (9,5 %), 240,0 µs en x4
(18,0 %).

Mesure du 2026-12-24 (slice 6.H.2, mêmes conditions, 16 voix dans les
8 cordes sympathiques `SYMPA`) : 83,0 µs en x1, 164,5 µs en x2
(12,3 %), 268,1 µs en x4 (20,1 %).

Mesure du 2026-12-24 (slice 6.H.3, mêmes conditions, 16 voix dans la
voix `FM` de Rings) : 44,0 µs en x1, 120,3 µs en x2 (9,0 %), 229,4 µs
en x4 (17,2 %).

Mesure du 2026-12-24 (slice 6.H.4, mêmes conditions, 16 voix dans
`STRING REV`, la corde suivie d'une réverbe par voix) : 57,7 µs en x1,
133,7 µs en x2 (10,0 %), 244,9 µs en x4 (18,4 %).

Mesure du 2026-12-23 sur un Mac M4 Pro, 16 voix
tenues, 3 s par situation :

| Suréchantillonnage | `PARA` | `STACK FB` | `HYDRA` | 16 cases actives |
|---|---|---|---|---|
| x1 | 15 µs (1,1 %) | 23 µs (1,7 %) | 11 µs (0,8 %) | 25 µs (1,9 %) |
| x2 | 17 µs (1,3 %) | 40 µs (3,0 %) | 22 µs (1,7 %) | 51 µs (3,8 %) |
| x4 | 34 µs (2,6 %) | 77 µs (5,8 %) | 45 µs (3,4 %) | 102 µs (7,6 %) |

Après la slice 3.A (v0.4.0), la charge de base a monté d'environ un
quart (glissements par échantillon, matrice par voix) : `STACK FB` à
16 voix prend 26 µs en x1, 51 µs en x2, 105 µs en x4 (7,8 %). Avec
8 routes actives en plus : 25, 52 et 106 µs, soit rien de mesurable.
Le tableau ci-dessus date d'avant.

Après la slice 3.C (v0.6.0), `STACK FB` à 16 voix avec des LFO en bande
audio (x2, puis x4) :

| Situation | x2 | x4 |
|---|---|---|
| sans route | 49 µs | 103 µs |
| 8 routes, LFO lents (par bloc) | 51 µs | 102 µs |
| les mêmes, forcées par échantillon | 86 µs | 170 µs |
| un LFO audio vers la hauteur | 63 µs | 128 µs |
| trois LFO audio (hauteur, niveau, table) | 87 µs (6,5 %) | 173 µs (12,9 %) |
| les trois mêmes, par bloc | 49 µs | 100 µs |

D'où le seuil de 20 Hz : en dessous, un LFO reste calculé par bloc.

Après la slice 4.A (v0.7.0), `STACK FB` à 16 voix dans un filtre
(cutoff 1,2 kHz, résonance 0,5, drive 0,3), moyenne par bloc, 1 s par
situation :

| Filtre 1 | x1 | x2 | x4 |
|---|---|---|---|
| `OFF` | 34 µs | 60 µs | 105 µs |
| `LP Fat12`, `LP Fat24` | 31 µs | 59 µs | 121 µs |
| `LP MS20`, `HP MS20` | 30 µs | 66 µs | 127 µs |
| `SVF LBH`, `SVF LNH` | 28 µs | 58 µs | 114 µs |
| `BP 3-Ler`, `HP 3-Ler` | 76 µs | 158 µs | 305 µs (22,9 %) |
| `LP Ldr24` | 115 µs | 227 µs | 455 µs (34,1 %) |
| `LP Ldr24` puis `SVF LBH` en série | 110 µs | 223 µs | 442 µs |
| v0.8.0 : `LP 1 Pole`, `LP 3-Ler` | 29 à 30 µs | 56 à 61 µs | 115 à 120 µs |
| v0.8.0 : `LP 8 Pole`, `LP Ldr12` | 33 µs | 63 à 65 µs | 127 à 128 µs |
| v0.9.0 : `LP Stn12`, `BP Stn12`, `HP Stn12` | 31 µs | 61 à 62 µs | 124 à 127 µs |
| v0.10.0 : `LP Gate`, `Vowel` | 30 à 32 µs | 60 à 62 µs | 124 à 125 µs |
| v0.11.0 : `LP Diode24`, `Comb +`, `LP CWarp`, `LP RWarp` | 32 à 33 µs | 63 à 68 µs | 128 à 137 µs |
| v0.11.0 : `S&H` | 29 µs | 60 µs | 117 µs |

Lecture : ladders compensés, MS20 et état variable ne se distinguent pas
du bruit de mesure en x1 et x2 ; `LP Ldr24` coûte 115 - 34 = 81 µs pour
16 voix en x1, soit 5 µs par voix. Sans filtre, x2 a monté de 49 à 60 µs
depuis la v0.6.0 (passage par le bus de voix), à confirmer sur une
mesure plus longue.

Mesure refaite après la slice 2 (v0.3.0) : `HYDRA` porte une case de
chaque type (phase, sync, anneau) ; anneau et sync ne coûtent pas plus
qu'une case de phase. Pire bloc relevé : 178 µs (13,3 %), en x4 avec
16 cases. Les chiffres x1 sont bruités (blocs de 20 µs).

## Vignettes et images du manuel

`engine/Icons` dessine la vignette de chaque réglage (58 x 28 pixels, un
bit par pixel) à partir d'un patch : forme d'onde, accord, enveloppe,
LFO, filtre, matrice, niveau et panoramique. Le code est dans sa propre
cible (`miss-tables-icons-draw`), à part du moteur. Les images du manuel
en sortent, par la liste `manual/img/icones.txt` :

```bash
cmake --build --preset default --target miss-tables-icons
manual/icones.sh        # refait toutes les images de la liste
```

Une ligne de la liste : `<sortie.svg> <patch.json> <cible> [réglage=valeur ...]`,
chemins depuis le dossier de la liste. `cible` est un réglage
(`op2.ratio`, une case seule) ou `page:<MODULE>` (planche de 8 cases :
`OP1` à `OP4`, `OP1ENV` à `OP4ENV`, `OP1MUT` à `OP4MUT`, `MATRIX`, `FILTER1`, `FILTER2`,
`AMP`, `ENV1` à `ENV3`, `LFO1` à `LFO4`). Rejouer la liste réécrit les
mêmes fichiers à l'octet près.

## Jouer une interprétation de piano

`midi/` contient quatre interprétations réelles, captées sur Disklavier
(jeu de données MAESTRO v3, Piano-e-Competition, licence CC BY-NC-SA 4.0,
usage non commercial) : timing et vélocités du pianiste, sans
quantification. Chacune existe en deux versions sur le canal 13 (partie 1
par défaut) : `-sec.mid`, les notes telles que tenues par les doigts, et
`-pedale.mid`, où la pédale forte (CC 64, que le moteur ne lit pas) est
cuite dans la durée des notes.

| Fichier | Pièce | Durée | Notes | Polyphonie max (sec / pédale) |
|---|---|---|---|---|
| `scarlatti-k27` | Scarlatti, Sonate K. 27 en si mineur | 94 s | 978 | 7 / 8 |
| `grieg-op38-7` | Grieg, Valse op. 38 n° 7 | 75 s | 405 | 5 / 8 |
| `chopin-op10-4` | Chopin, Étude op. 10 n° 4 | 112 s | 2 183 | 9 / 16 |
| `rachmaninov-op32-12` | Rachmaninov, Prélude op. 32 n° 12 | 127 s | 1 628 | 7 / 20 |

La polyphonie ne compte que les notes tenues : les queues de relâchement
et de résonateur prennent des voix en plus.

**Deux mains sur deux patchs** : chaque fichier existe aussi en
`-2mains.mid` (`-sec-2mains`, `-pedale-2mains`), main droite sur le canal
13 (partie 1), main gauche sur le canal 14 (partie 2). MAESTRO ne note
pas les mains : le partage est estimé par `tools/prepare_midi.py`
(accords coupés au plus près de la position courante de chaque main,
empan d'une neuvième au plus). Il est juste sur l'essentiel, pas note à
note : un croisement de mains à l'intérieur d'un accord n'est pas vu. Les
16 voix restent communes aux deux parties.

| Fichier | Main gauche | Main droite |
|---|---|---|
| `scarlatti-k27` | 250 notes | 728 notes |
| `grieg-op38-7` | 141 notes | 264 notes |
| `chopin-op10-4` | 940 notes | 1 243 notes |
| `rachmaninov-op32-12` | 577 notes | 1 051 notes |

```bash
# app lancée, patch chargé ; Ctrl-C arrête la lecture
../scripts/.venv/bin/mido-play -o miss-tables midi/scarlatti-k27-pedale.mid
# deux patchs : un sur la partie 1 (main droite), un sur la partie 2 (main gauche)
../scripts/.venv/bin/mido-play -o miss-tables midi/scarlatti-k27-pedale-2mains.mid
# plus lent : 0.7 = 70 % du tempo du pianiste, phrasé et vélocités gardés ; Ctrl-C coupe les notes tenues
../scripts/.venv/bin/python tools/play_midi.py midi/scarlatti-k27-pedale-2mains.mid --vitesse 0.7
# préparer une autre interprétation (fichier .midi de MAESTRO) : écrit <radical>-sec.mid, <radical>-pedale.mid et leurs versions -2mains
../scripts/.venv/bin/python tools/prepare_midi.py chemin/vers/source.midi midi/<radical>
```

## Écouter un patch

```bash
~/.cache/miss-tables/build/miss-tables-render patches/essais/stack.json /tmp/stack.wav --os 2
~/.cache/miss-tables/build/miss-tables-render patches/perc/fmd-kick-rond.json /tmp/note.wav --note 33 --dur 0.3   # une note seule, relachee apres 0,3 s, puis 0,5 s de queue (--tail)
~/.cache/miss-tables/build/miss-tables-render --params                                          # la table des reglages en JSON, lue par miss-match
~/.cache/miss-tables/build/miss-tables-render --notes /tmp/lot.tsv --os 2                       # un lot de notes seules (patch, sortie.wav, note, duree, velocite, queue, separes par des tabulations) : memes fichiers que --note, tables calculees une seule fois
~/.cache/miss-tables/build/miss-tables-render patches/bass/rolling.json /tmp/deux.wav --os 2 --part2 patches/lead/cri-fm.json   # deux parties : la partie 2 rejoue la ligne en canon, une croche plus tard, une octave plus haut
~/.cache/miss-tables/build/miss-tables-render patches/essais/glide.json /tmp/glide.wav --os 2 --sweep
~/.cache/miss-tables/build/miss-tables-render patches/essais/gate.json /tmp/gate.wav --os 2            # LFO calé sur les 160 BPM du rendu
~/.cache/miss-tables/build/miss-tables-render patches/essais/sync.json /tmp/sync.wav --os 2 --sweep    # du son libre au hard sync
~/.cache/miss-tables/build/miss-tables-render patches/essais/cloche.json /tmp/cloche.wav --os 2        # LFO en bande audio sur un niveau
~/.cache/miss-tables/build/miss-tables-render patches/essais/filtre.json /tmp/filtre.wav --os 2        # passe-bas MS20 ouvert par l'enveloppe 1
~/.cache/miss-tables/build/miss-tables-render patches/essais/deux-filtres.json /tmp/deux.wav --os 2    # deux filtres en parallele
~/.cache/miss-tables/build/miss-tables-render patches/essais/poles.json /tmp/poles.wav --os 2          # LP Ldr12 a gauche, LP 8 Pole a droite
~/.cache/miss-tables/build/miss-tables-render patches/essais/steiner.json /tmp/steiner.wav --os 2      # Steiner, resonance forte
~/.cache/miss-tables/build/miss-tables-render patches/essais/porte.json /tmp/porte.wav --os 2          # LP Gate frappe par l'enveloppe 1
~/.cache/miss-tables/build/miss-tables-render patches/essais/voyelles.json /tmp/voyelles.wav --os 2    # Vowel, voyelle promenee par un LFO
~/.cache/miss-tables/build/miss-tables-render patches/essais/acide.json /tmp/acide.wav --os 2          # diode ladder
~/.cache/miss-tables/build/miss-tables-render patches/essais/peigne.json /tmp/peigne.wav --os 2        # peigne qui suit la note
~/.cache/miss-tables/build/miss-tables-render patches/essais/balayage.json /tmp/balayage.wav --os 2    # table harmo ouverte par l'enveloppe 1
~/.cache/miss-tables/build/miss-tables-render patches/essais/largeur.json /tmp/largeur.wav --os 2      # table pwm, deux LFO
~/.cache/miss-tables/build/miss-tables-render patches/essais/repli.json /tmp/repli.wav --os 2          # table fold frappee par l'enveloppe 1
~/.cache/miss-tables/build/miss-tables-render patches/essais/formant.json /tmp/formant.wav --os 2      # table formant promenee par un LFO
~/.cache/miss-tables/build/miss-tables-render patches/essais/formes.json /tmp/formes.wav --os 2        # liste de 8 formes parcourue par un LFO
~/.cache/miss-tables/build/miss-tables-render patches/essais/etirement.json /tmp/etirement.wav --os 2  # STRETCH frappe par l'enveloppe 1
~/.cache/miss-tables/build/miss-tables-render patches/essais/brouillage.json /tmp/brouillage.wav --os 2 # SMEAR promene par un LFO
~/.cache/miss-tables/build/miss-tables-render patches/essais/decalage.json /tmp/decalage.wav --os 2    # FORMANT, deux operateurs en sens contraires
~/.cache/miss-tables/build/miss-tables-render patches/essais/slide.json /tmp/slide.wav --os 2 --acid   # une voix, notes liees et accents
~/.cache/miss-tables/build/miss-tables-render patches/essais/pli.json /tmp/pli.wav --os 2              # FOLD frappe par l'enveloppe 1
~/.cache/miss-tables/build/miss-tables-render patches/essais/cassure.json /tmp/cassure.wav --os 2      # PD : du sinus vers la scie
~/.cache/miss-tables/build/miss-tables-render patches/essais/resonance.json /tmp/resonance.wav --os 2  # RESO : resonance sans filtre
~/.cache/miss-tables/build/miss-tables-render patches/essais/grain.json /tmp/grain.wav --os 2          # DRIVE promene par un LFO
~/.cache/miss-tables/build/miss-tables-render patches/essais/corde.json /tmp/corde.wav --os 2          # resonateur de Rings : corde pincee
~/.cache/miss-tables/build/miss-tables-render patches/essais/corde-retard.json /tmp/corde-retard.wav --os 2 # resonateur STRING : corde a retard
~/.cache/miss-tables/build/miss-tables-render patches/essais/sympathiques.json /tmp/sympa.wav --os 2      # resonateur SYMPA : 8 cordes sympathiques (aussi cordes-accord, SYMPA Q)
~/.cache/miss-tables/build/miss-tables-render patches/essais/voix-fm.json /tmp/voix-fm.wav --os 2          # resonateur FM : voix FM declenchee par le son de la voix
~/.cache/miss-tables/build/miss-tables-render patches/essais/corde-reverbe.json /tmp/corde-reverbe.wav --os 2 # resonateur STRING REV : la corde dans la reverbe de Rings
~/.cache/miss-tables/build/miss-tables-render patches/essais/plaque.json /tmp/plaque.wav --os 2        # resonateur : partiels ecartes
~/.cache/miss-tables/build/miss-tables-render patches/essais/caisse.json /tmp/caisse.wav --os 2        # pile FM tenue dans le resonateur
~/.cache/miss-tables/build/miss-tables-render patches/essais/grosse-caisse.json /tmp/kick.wav --os 2   # source Plaits : KICK (aussi caisse-claire, charley)
~/.cache/miss-tables/build/miss-tables-render patches/essais/essaim.json /tmp/essaim.wav --os 2        # source Plaits : SWARM (aussi grains, parole, souffle, poussiere)
~/.cache/miss-tables/build/miss-tables-render patches/essais/fm6.json /tmp/fm6.wav --os 2              # source Plaits : FM6 A (aussi accord, orgue, pincee, lame, puce, nappe)
~/.cache/miss-tables/build/miss-tables-render patches/essais/fx-delay.json /tmp/delay.wav --os 2 --tail 6  # bus delay / reverbe : 6 s de plus pour la queue
~/.cache/miss-tables/build/miss-tables-render patches/essais/fx-porte.json /tmp/porte-clock.wav --os 2     # GATE cale sur les 160 BPM du rendu (aussi fx-trous, fx-flanger)
```

Détail dans [manual/](manual/_index.md).
