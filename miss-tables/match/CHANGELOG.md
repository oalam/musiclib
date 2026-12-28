# Changelog — miss-match

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `pyproject.toml` : mineure par slice, patch pour un correctif. Chaque
entrée balise sa slice de `miss-tables/ARBITRAGES.md` entre crochets.

## [0.7.0] - 2026-12-28

### Ajouté

- Banc des encodeurs pré-entraînés, étape 2 : affinage. [15.C]
  - `miss-match features <jeu> --encodeur <e> --entrees` : garde, sur
    16 bits, ce que lit le réseau de l'encodeur (forme d'onde à
    44,1 kHz pour DAC, mel pour CLAP et AST, plus la ligne de bandes)
    dans `/Volumes/xtreme/miss-match/traits/<jeu>-<e>-entrees/`.
  - `miss-match train --traits <ce dossier>` : le réseau de l'encodeur
    est mis devant le lecteur et s'entraîne avec lui
    (`TunedTransformer`). `--depart <modèle gelé>` reprend le lecteur
    déjà entraîné sur les jetons gelés ; `--pas-encodeur` règle le pas
    d'apprentissage de l'encodeur (3e-5, le lecteur garde 3e-4).
    `evaluate` et `predict` lisent ces modèles.

### Modifié

- `miss_match.features` : chaque encodeur est en deux temps (`Parts` :
  calcul fixe `front`, réseau `body`). L'encodeur gelé enchaîne les
  deux, ses jetons ne changent pas.
- `train` : un `reprise.pt` écrit avant l'ajout d'un réglage reste
  repris (les réglages sont comparés une fois relus, plus au caractère).
- `evaluate` prédit par paquets de la taille de l'entraînement.
- `train` écrit `modele.pt` et `modele.json` à chaque époque, et non
  plus à la fin seulement : un entraînement long se juge en cours de
  route, le relevé de la fiche dit combien d'époques sont faites.

## [0.6.0] - 2026-12-27

### Ajouté

- Banc des encodeurs pré-entraînés, étape 1 : encodeurs gelés. [15.C]
  - `miss-match features <jeu> --encodeur {dac,clap,ast-bandes}` :
    passe le son d'un jeu écrit avec `--son` dans un encodeur gelé et
    garde ses jetons par lot, hors du dépôt
    (`/Volumes/xtreme/miss-match/traits/`). Reprend où il s'est arrêté.
  - `miss-match train --traits <dossier>` : entraîne le lecteur sur ces
    jetons à la place du mel (`TokenTransformer`, même tronc que le
    modèle de zéro). `evaluate` et `predict` lisent ces modèles.
  - Groupe optionnel `banc` (`uv sync --extra banc`) : `transformers`
    et `torchaudio`, demandés par `miss_match.features` seulement. Les
    poids vont dans `/Volumes/xtreme/miss-match/poids/`.

### Modifié

- `miss_match.model` : tronc commun `Reader`, `build_model` choisit le
  modèle d'après sa fiche. Les modèles déjà entraînés se relisent tels
  quels.

## [0.5.0] - 2026-12-26

### Ajouté

- De quoi entraîner sur un million d'exemples. [15.C]
  - `miss-match dataset` agrandit un jeu rendu par un autre moteur
    quand le son n'a pas changé : les 100 premiers exemples sont
    rejoués ; s'ils donnent les mêmes mel à l'octet, la fiche prend la
    nouvelle version et garde l'ancienne dans `replayed`. Sinon, refus
    comme avant.
  - `miss-match train` garde son état à chaque époque (`reprise.pt`) :
    relancé avec les mêmes réglages après une coupure, il repart de la
    dernière époque finie et rend les mêmes poids.
  - `miss-match evaluate <modèle> --jeu <dossier>` : juge un modèle sur
    les derniers lots d'un jeu agrandi depuis, pour comparer des
    modèles sur les mêmes exemples tenus à part.

### Modifié

- `miss_match.train` : le mel reste en mémoire centrale, seuls les
  paquets passent sur la carte graphique (un million d'exemples du
  palier a : 19,2 Go). L'ordre d'une époque ne dépend que de la graine
  et de son rang. Cadence inchangée.

## [0.4.0] - 2026-12-26

### Ajouté

- Première part de la 15.C : modèle entraîné de zéro au palier a, jugé
  au son. [15.C]
  - `miss_match.targets` : cibles du palier a (31 valeurs de 0 à 1, 3
    classes), patch vers cibles et retour.
  - `miss_match.model` : transformeur sur mel (6 couches de 256
    valeurs, 4,8 millions de poids) ; le niveau est retiré à l'entrée,
    la note et la durée tenue entrent à côté du mel.
  - `miss_match.train` : entraînement sur un jeu, exemples tenus à part
    (2 derniers lots), fiche `modele.json`, relecture, prédiction.
  - `miss_match.evaluate` : écart au son sur les exemples tenus à part
    (patch vrai et patch prédit rendus à la même note, repère
    « hasard »), patch tiré d'un fichier son.
  - Commandes `miss-match train <jeu> --nom N [--epoques 20]
    [--lots N] [--a-part 2] [--paquet 256]`, `miss-match evaluate
    <modèle> [--nombre 500] [--court]`, `miss-match predict <modèle>
    <référence> <sortie.json> [--note 33] [--tenue 0.2] [--court]`.
- Dépendance : PyTorch.

### Modifié

- `miss_match.draw` : `to_unit` et `from_unit` publics, `drum_frame`
  (cadre fixe du palier a) mis en commun avec les cibles. Le tirage ne
  change pas.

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
