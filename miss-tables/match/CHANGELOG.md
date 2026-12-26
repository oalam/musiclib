# Changelog — miss-match

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `pyproject.toml` : mineure par slice, patch pour un correctif. Chaque
entrée balise sa slice de `miss-tables/ARBITRAGES.md` entre crochets.

## [0.2.0] - 2026-12-26

### Ajouté

- Socle de la slice 15. [15.A]
  - `miss_match.engine` : `load_param_table` lit la table des réglages
    du moteur (`miss-tables-render --params`), `render_note` rend une
    note seule (`--note`).
  - `miss_match.bands` : l'écart par bandes de `tools/cale_fmdrum.py`,
    mis en commun (l'outil de calage le lit ici).
  - `miss_match.gap` : rapport à trois mesures (écart par bandes, écart
    spectral multi-échelle, ressemblance de l'enveloppe RMS).
  - `miss_match.draw` : tirage de patchs jouables par palier (a, b, c),
    calé sur la bibliothèque `patches/` hors `essais/`, rangés sous une
    forme canonique.
  - Commandes `miss-match params`, `miss-match gap`, `miss-match draw`.
- Dépendances : numpy, pydantic, soundfile.

## [0.1.0] - 2026-12-26

### Ajouté

- Squelette du paquet : `pyproject.toml` (ruff, mypy strict, pytest),
  commande `miss-match version`, qui donne la version de l'outil et
  celle du moteur de miss-tables lue dans son `CMakeLists.txt`. Rien de
  la slice 15 n'est encore codé. [15.A]
