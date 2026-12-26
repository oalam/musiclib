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
| 15.C | modèle : banc des encodeurs, têtes, entraînement | à venir |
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
  `patches/` ; si l'un des trois a changé, la commande refuse de
  compléter le jeu : il se refait dans un autre dossier (`--dossier`).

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

## Installation

Depuis `miss-tables/match/` :

```bash
uv sync --extra dev
```

numpy, pydantic et soundfile sont installés. PyTorch ne l'est pas : il n'arrive qu'avec la 15.C.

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
