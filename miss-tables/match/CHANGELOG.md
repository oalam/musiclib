# Changelog — miss-match

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `pyproject.toml` : mineure par slice, patch pour un correctif. Chaque
entrée balise sa slice de `miss-tables/ARBITRAGES.md` entre crochets.

## [0.3.0] - 2026-12-26

### Ajouté

- Jeu d'exemples rejouable, rangé hors du dépôt. [15.B]
  - `miss_match.dataset` : `generate` écrit un jeu par lots de 1 000
    exemples dans `~/.cache/miss-tables/match/jeux/<palier>-g<graine>/`
    (`lot-00042.npz` : mel, note, tenue ; `lot-00042.jsonl.gz` : les
    patchs ; `jeu.json` : la fiche). L'exemple de rang n ne dépend que
    de la graine, du palier et de n : un jeu se reprend après une
    interruption et s'agrandit, quels que soient le nombre de
    processus et la taille des lots. Un rendu muet est retiré (8
    tirages au plus par rang). La fiche note la version du moteur, le
    numéro du tirage et l'empreinte de la bibliothèque ; un jeu fait
    autrement n'est pas complété.
  - `miss_match.mel` : mel de 128 bandes de 20 Hz à 20 kHz, gardé sur
    un octet par pas de 0,5 dB.
  - `miss_match.engine.render_notes` : un lot de notes d'un seul
    lancement de `miss-tables-render --notes`.
  - Commande `miss-match dataset --palier a|b|c --nombre N --graine G
    [--fils 8] [--lot 1000] [--os 2] [--son] [--dossier D]`.
  - `miss_match.draw.DRAW_VERSION` : numéro du tirage, à monter dès
    qu'une graine ne donne plus les mêmes patchs.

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
