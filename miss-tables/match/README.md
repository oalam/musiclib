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
| 15.B | jeu d'exemples | à venir |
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
```

`draw` écrit un patch par fichier (`tirage-b-000003.json`), dit la note
et la durée à jouer, et avec `--rendre` rend chaque note et dit si elle
s'entend. Paliers : `a` percussions sur `FM DRUM`, `b` 4 opérateurs +
matrice + filtre 1, `c` le patch complet. À graine égale, le tirage est
le même.

## Modules

| Module | Rôle |
|---|---|
| `engine.py` | version du moteur, table des réglages, rendu d'une note |
| `params.py` | modèle de la table des réglages (rien n'est recopié du moteur) |
| `bands.py` | écart par bandes, le juge ; lu aussi par `tools/cale_fmdrum.py` (numpy seul) |
| `gap.py` | rapport d'écart : bandes, multi-échelle, enveloppe |
| `draw.py` | tirage par palier, forme canonique, test « s'entend » |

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
