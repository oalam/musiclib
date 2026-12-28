# miss-match

Outil Mac à part : on lui donne un son de référence (une note), il écrit
un patch de miss-tables qui s'en approche et dit de combien il s'en
écarte. Exemple visé : `HH 909 5 sr2.wav` donne
`patches/perso/hh-909-5.json`.

Le cadrage fait foi : `miss-tables/ARBITRAGES.md`, « Slice 15 : un patch
tiré d'un son de référence ». La veille est dans `miss-tables/VEILLE.md`,
section 7.

## État

| Sous-slice | Contenu | État |
|---|---|---|
| 15.A | socle : rendu d'une note, table des réglages, mesure d'écart, tirage de patchs | codé le 2026-12-26 (v0.2.0), jamais écouté ; 11 choix à confirmer dans ARBITRAGES.md, « État de la 15.A » |
| 15.B | jeu d'exemples : générateur rejouable, hors du dépôt | codé le 2026-12-26 (v0.3.0) ; trois jeux de 100 000 écrits dans `/Volumes/xtreme/miss-match/jeux/` (`a-g1`, `b-g1`, `c-g1`) ; 9 choix à confirmer dans ARBITRAGES.md, « État de la 15.B » |
| 15.C | modèle : banc des encodeurs, têtes, entraînement | entamée le 2026-12-26 (v0.5.0) : cibles du palier `a`, modèle entraîné de zéro (`a-zero-100k` : 7,24 dB d'écart par bandes médian contre 13,21 au hasard, 43 min d'entraînement), évaluation au son ; entraînement sur 300 000 puis 1 000 000 fait dans la nuit du 2026-12-26 (`a-zero-300k` : 6,31 dB en 2 h 07 ; `a-zero-1m` : 5,13 dB en 7 h 00, contre 12,55 au hasard sur les mêmes exemples ; la courbe de taille ne plafonne pas) ; banc des pré-entraînés (15.C2) entamé le 2026-12-27 (v0.6.0) : encodeurs gelés de DAC, CLAP et AST + bandes sur 100 000 exemples (écart par bandes médian : CLAP 6,81 dB, AST + bandes 7,01 dB, DAC 7,47 dB) ; affinage codé le 2026-12-28 (v0.7.0) : AST affiné 6,91 dB en 7 h 34, sur-apprentissage dès l'époque 8 ; CLAP affiné sur 8 époques 6,16 dB en 5 h 51, le meilleur du banc ; banc à trancher ; restent les paliers `b` et `c` (15.C3) ; choix à confirmer dans ARBITRAGES.md, « État de la 15.C » |
| 15.D | outil : son de référence vers patch, retouche par la mesure | à venir |
| 15.E | manuel | à venir |

Ce que la commande sait faire aujourd'hui (il faut `miss-tables-render`
compilé : `cmake --build --preset default --target miss-tables-render`
depuis `miss-tables/`) :

```bash
uv run miss-match version                      # versions de l'outil et du moteur
uv run miss-match params                       # résumé de la table des réglages lue dans le moteur
uv run miss-match gap ref.wav rendu.wav        # les trois mesures d'écart ; --court pour un son bref
uv run miss-match draw /tmp/tirage --palier b --nombre 20 --graine 1 --rendre
uv run miss-match dataset --palier a --nombre 100000 --graine 1   # écrit ou complète ~/.cache/miss-tables/match/jeux/a-g1/
uv run miss-match train /Volumes/xtreme/miss-match/jeux/a-g1 --nom a-zero-100k --epoques 20   # entraîne, écrit ~/.cache/miss-tables/match/modeles/a-zero-100k/
uv run miss-match evaluate a-zero-100k --nombre 500               # écart au son sur les exemples tenus à part
uv run miss-match predict a-zero-100k "HH 909 5 sr2.wav" /tmp/hh5.json --note 33 --tenue 0.3   # patch tiré d'un son par le modèle seul
uv run --extra banc miss-match features /Volumes/xtreme/miss-match/jeux/a-son-g1 --encodeur dac   # jetons d'un encodeur gelé, pour un jeu écrit avec --son
uv run --extra banc miss-match train /Volumes/xtreme/miss-match/jeux/a-son-g1 --nom a-gele-dac --traits /Volumes/xtreme/miss-match/traits/a-son-g1-dac   # lecteur entraîné sur ces jetons
uv run --extra banc miss-match features /Volumes/xtreme/miss-match/jeux/a-son-g1 --encodeur dac --entrees   # entrées du réseau de l'encodeur, pour l'affinage
uv run --extra banc miss-match train /Volumes/xtreme/miss-match/jeux/a-son-g1 --nom a-affine-dac --traits /Volumes/xtreme/miss-match/traits/a-son-g1-dac-entrees --depart a-gele-dac --paquet 32   # encodeur et lecteur entraînés ensemble
```

`draw` écrit un patch par fichier (`tirage-b-000003.json`), dit la note
et la durée à jouer, et avec `--rendre` rend chaque note et dit si elle
s'entend. Paliers : `a` percussions sur `FM DRUM`, `b` 4 opérateurs +
matrice + filtre 1, `c` le patch complet. À graine égale, le tirage est
le même.

`dataset` écrit un jeu d'exemples : des paires (mel d'une note, patch
qui l'a rendue). Exemple : 100 000 exemples du palier `a` donnent 100
lots dans `~/.cache/miss-tables/match/jeux/a-g1/`, en 3 min 40 s et
500 Mo environ.

- **Rejouable.** L'exemple de rang n ne dépend que de la graine, du
  palier et de n. Relancer la même commande ne refait que les lots qui
  manquent ; avec un `--nombre` plus grand, elle agrandit le jeu ; ni
  `--fils` ni `--lot` ne changent les exemples.
- **Fichiers.** `jeu.json` (la fiche), puis par lot `lot-00042.npz`
  (`mel` [exemples, 128 bandes, trames] sur un octet, `note`, `held`,
  `index`, `attempt`) et `lot-00042.jsonl.gz` (un patch par ligne, avec
  sa note et sa durée). `miss_match.dataset.load_shard` relit un lot,
  `miss_match.mel.decode` rend les dB.
- **Muets.** Un rendu dont la crête est sous -50 dBFS est retiré et
  son rang tiré de nouveau (2 à 10 % des tirages selon le palier).
- **Le mel, pas le son.** `--son` garde aussi le son (mono, 16 bits)
  dans le lot, pour les encodeurs qui lisent une forme d'onde.
- **Un jeu ne vaut que pour son moteur.** La fiche note la version de
  miss-tables, le numéro du tirage et l'empreinte de la bibliothèque
  `patches/` ; si le tirage ou la bibliothèque a changé, la commande
  refuse de compléter le jeu : il se refait dans un autre dossier
  (`--dossier`). Si seule la version du moteur a changé, elle rejoue
  les 100 premiers exemples : mêmes mel à l'octet, le son n'a pas
  bougé, le jeu s'agrandit et la fiche garde l'ancienne version dans
  `replayed` ; sinon elle refuse.

`train` entraîne un modèle sur un jeu (palier `a` seulement pour
l'instant) : un petit transformeur qui lit le mel, entraîné de zéro.

- **Exemples tenus à part.** Les 2 derniers lots du jeu (`--a-part`),
  soit 2 000 exemples, ne servent jamais à l'entraînement. `--lots 10`
  n'entraîne que sur les 10 premiers lots : c'est ainsi que l'on trace
  l'écart en fonction de la taille du jeu.
- **Reprise.** L'état est gardé à chaque époque (`reprise.pt`) :
  après une coupure, la même commande repart de la dernière époque
  finie. Le fichier est retiré à la fin.
- **Fichiers.** `modele.pt` (les poids) et `modele.json` (la fiche :
  forme du modèle, ordre des cibles, fiche du jeu, version du moteur,
  relevé par époque).
- **Ce que le modèle lit.** Le mel d'où le niveau est retiré (dB sous
  la bande la plus forte), la note jouée et la durée tenue.
- **Ce qu'il rend.** Une valeur de 0 à 1 par réglage continu, une
  classe par réglage à crans (`miss_match.targets`).

`evaluate` juge le modèle au son, jamais sur les réglages : il rend le
patch vrai et le patch prédit de chaque exemple tenu à part, à la même
note, et donne la médiane des trois mesures de `gap`. La ligne
« hasard » est le repère : le patch d'un autre exemple, à la même note.
`--jeu <dossier>` juge sur les derniers lots du jeu agrandi depuis
l'entraînement : c'est ainsi que des modèles entraînés sur 10 000,
100 000 et 1 000 000 d'exemples se comparent sur les mêmes sons.

`predict` passe un fichier son (48 kHz, une note) dans le modèle, écrit
le patch, le rend à côté et dit l'écart. C'est le modèle seul, sans la
retouche par la mesure de la 15.D.

Cadence relevée sur le Mac (M4 Pro, 8 processus, x2) : 456 exemples par
seconde au palier `a`, 356 au `b`, 272 au `c`. Place : 3 à 5 ko par
exemple.

## Modules

| Module | Rôle |
|---|---|
| `engine.py` | version du moteur, table des réglages, rendu d'une note |
| `params.py` | modèle de la table des réglages (rien n'est recopié du moteur) |
| `bands.py` | écart par bandes, le juge ; lu aussi par `tools/cale_fmdrum.py` (numpy seul) |
| `gap.py` | rapport d'écart : bandes, multi-échelle, enveloppe |
| `draw.py` | tirage par palier, forme canonique, test « s'entend » |
| `mel.py` | mel d'un exemple, tel qu'il est gardé sur disque |
| `dataset.py` | jeu d'exemples : fiche, lots, rejet des muets, reprise |
| `targets.py` | cibles du modèle : patch vers valeurs de 0 à 1 et classes, et retour (palier a) |
| `model.py` | transformeur sur mel, entraîné de zéro, le même sur les jetons d'un encodeur gelé, et l'encodeur affiné devant ce lecteur (PyTorch) |
| `features.py` | encodeurs pré-entraînés (DAC, CLAP, AST + bandes) en deux temps : jetons de l'encodeur gelé ou entrées de son réseau, calculés une fois par jeu |
| `train.py` | entraînement, fiche du modèle, relecture, prédiction |
| `evaluate.py` | écart au son sur les exemples tenus à part, patch tiré d'un fichier |

## Installation

Depuis `miss-tables/match/` :

```bash
uv sync --extra dev
```

numpy, pydantic, soundfile et PyTorch sont installés (PyTorch : 400 Mo environ dans `.venv`).

Le banc des encodeurs pré-entraînés (15.C2) demande en plus `uv sync --extra dev --extra banc`
(`transformers`, `torchaudio`) ; leurs poids se téléchargent au premier appel dans
`/Volumes/xtreme/miss-match/poids/` (2,1 Go).

## Vérifications

```bash
uv run pytest                                   # tout ; les essais avec le moteur sont sautés s'il n'est pas compilé
uv run pytest -m "not integration"              # sans le moteur
uv run pytest tests/test_engine.py              # un fichier
uv run pytest tests/test_engine.py::test_version_lue_dans_le_cmake   # un test
uv run ruff check . && uv run ruff format --check .
uv run mypy src tests
```

## Lien avec le moteur

L'outil ne s'ajoute pas au build C++ de miss-tables : il appelle
`miss-tables-render` (`~/.cache/miss-tables/build/`, ou le chemin donné
par `MISS_TABLES_RENDER`). Il lit la version du moteur dans
`miss-tables/CMakeLists.txt` (`miss_match.engine.engine_version`), parce
qu'un jeu d'exemples et un modèle ne valent que pour la version qui les
a rendus.
