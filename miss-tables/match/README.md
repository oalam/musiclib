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
| 15.A | socle : rendu d'une note, table des réglages, mesure d'écart, tirage de patchs | en cours : squelette du paquet seulement |
| 15.B | jeu d'exemples | à venir |
| 15.C | modèle : banc des encodeurs, têtes, entraînement | à venir |
| 15.D | outil : son de référence vers patch, retouche par la mesure | à venir |
| 15.E | manuel | à venir |

Aujourd'hui la commande ne sait que donner les versions :

```bash
uv run miss-match version
```

## Installation

Depuis `miss-tables/match/` :

```bash
uv sync --extra dev
```

PyTorch n'est pas installé : il n'arrive qu'avec la 15.C.

## Vérifications

```bash
uv run pytest                                   # tout
uv run pytest tests/test_engine.py              # un fichier
uv run pytest tests/test_engine.py::test_version_lue_dans_le_cmake   # un test
uv run ruff check . && uv run ruff format --check .
uv run mypy src tests
```

## Lien avec le moteur

L'outil ne s'ajoute pas au build C++ de miss-tables : il appellera
`miss-tables-render`. Il lit la version du moteur dans
`miss-tables/CMakeLists.txt` (`miss_match.engine.engine_version`), parce
qu'un jeu d'exemples et un modèle ne valent que pour la version qui les
a rendus.
