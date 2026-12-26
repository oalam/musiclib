# Changelog — miss-match

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `pyproject.toml` : mineure par slice, patch pour un correctif. Chaque
entrée balise sa slice de `miss-tables/ARBITRAGES.md` entre crochets.

## [0.1.0] - 2026-12-26

### Ajouté

- Squelette du paquet : `pyproject.toml` (ruff, mypy strict, pytest),
  commande `miss-match version`, qui donne la version de l'outil et
  celle du moteur de miss-tables lue dans son `CMakeLists.txt`. Rien de
  la slice 15 n'est encore codé. [15.A]
