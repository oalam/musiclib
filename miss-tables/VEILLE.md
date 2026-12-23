---
tags: [projet, veille, synthese, wavetable, miss-tables]
statut: veille
cree: 2026-12-23
---

# Veille — combler les quatre trous de la doc Hydrasynth

Suite de [HYDRASYNTH.md](HYDRASYNTH.md), section « Ce que la doc ne dit
pas ». Pour chaque point : ce qui est établi (avec la source), puis des
pistes pour `miss-tables`. Les pistes sont des propositions, rien n'est
arbitré.

Légende : **[vérifié]** lu dans la source le 2026-12-23 ; **[mémoire]**
connaissance générale non relue, à vérifier avant de s'appuyer dessus ;
**[idée]** proposition de ma part.

## Bilan rapide

| Point | État |
|---|---|
| Numérotation des Mutants | Résolu : Mutants 1 et 2 sur l'OSC 1, Mutants 3 et 4 sur l'OSC 2 |
| NRPN et SysEx | Résolu par la communauté : Edisyn publie l'encodage SysEx, le format du patch et une table NRPN corrigée |
| Taille des tables de l'Hydrasynth | Introuvable. Sans importance : le standard de fait (2048 x 256) est le bon point de départ |
| Algorithmes des Mutants et des filtres | Non publiés. Des équivalents ouverts existent pour presque tout |

## 1. Taille et format des tables d'onde

### Ce qui est établi

- **Hydrasynth** : aucune source ne donne la taille interne des 219
  formes. La machine n'importe pas de tables.
- **Standard de fait** : 2048 échantillons par cycle, 256 cycles au plus
  par table (Serum, repris par la plupart des synthés logiciels). Fichier
  WAV dont les cycles se suivent. Serum suppose toujours 2048.
- **Vital [vérifié]** : `kWaveformSize = 2048` (11 bits), 257 cycles par
  table (`kNumOscillatorWaveFrames`). Chaque cycle est gardé deux fois :
  en échantillons (`time_domain`) et en spectre (`frequency_domain`).
- **Eurorack** : 256 échantillons par cycle, format de l'outil libre
  WaveEdit (64 cycles par table **[mémoire]**).

### Pistes

1. **Format d'entrée : WAV 2048 x N [idée].** Compatible avec les banques
   Serum et Vital, et avec ce qu'exportent les éditeurs. Les 219 formes
   et la liste de 8 de l'Hydrasynth deviennent un cas particulier : une
   liste de N emplacements qui piochent un cycle dans n'importe quelle
   table.
2. **Garder le spectre, pas seulement les échantillons [idée], comme
   Vital.** Avec 1024 harmoniques par cycle :
   - l'anti-repliement devient exact : on coupe les harmoniques au-dessus
     de la moitié de la fréquence d'échantillonnage selon la note, au lieu
     de préparer une pile de copies filtrées par octave ;
   - le fondu entre deux cycles peut se faire sur les amplitudes et les
     phases (morphing spectral) et non par simple mélange, ce que
     l'Hydrasynth ne fait pas ;
   - plusieurs Mutants se calculent sans repliement (voir point 2).
3. **Tables apprises sur ses propres sons.** L'article « Differentiable
   Wavetable Synthesis » (Shan et al., ICASSP 2022) apprend un petit
   dictionnaire de cycles à partir d'enregistrements : 20 tables suffisent
   pour faire mieux qu'une synthèse additive apprise, 10 font presque
   aussi bien. En version simple, hors temps réel **[idée]** : un script
   Python qui tire 8 à 20 cycles d'un sample du pack (kick, rumble, stab)
   et écrit une table. Le son du set devient la matière des oscillateurs.
   Attention : ByteDance a un brevet américain sur le sujet (US 12198673).
4. **Table en deux dimensions [idée].** Une grille de cycles (par exemple
   8 x 8) lue par deux positions X et Y au lieu d'une seule. Deux
   modulations indépendantes, par exemple pression du pad et encodeur.

## 2. Algorithmes des Mutants

### Ce qui est établi

- ASM ne publie rien au-delà du manuel.
- Dans Serum et Vital, les modes de « warp » sont tous une fonction qui
  transforme la phase de lecture : la synchro n'est qu'une phase qui
  repasse plusieurs fois par zéro (forum Vital).
- Vital est ouvert (GPL-3.0) : le code de ses déformations se lit dans
  `src/synthesis/modules/synth_oscillator.*` et
  `src/common/wavetable/wave_warp_modifier.cpp`. Il a deux familles
  **[mémoire]** : déformations de phase (sync, formant, bend, squeeze,
  pulse width, FM) et déformations de spectre (vocode, étirement
  harmonique, inharmonique, smear, phase disperse, skew).
- Massive X documente dix modes de lecture : Standard, Bend, Mirror,
  Hardsync, Wrap, Formant, ART, Gorilla, Random, Jitter.

### Lecture des huit Mutants

| Mutant | Lecture probable | Domaine |
|---|---|---|
| FM-Lin | modulation de phase par une source, avec réinjection | phase |
| OSC Sync | phase multipliée par Ratio puis repliée, fenêtre de Hann sur la jointure | phase |
| PW-Orig | phase comprimée de part et d'autre du centre | phase |
| PW-Sqeez | phase lente puis rapide dans le cycle | phase |
| PW-ASM | courbe de phase à 8 points | phase |
| WavStack | 5 lecteurs désaccordés de la même table | lecteurs |
| Harmonic | gain par harmonique, centré sur l'harmonique Ratio | spectre |
| PhazDiff | cycle moins sa copie décalée : un peigne sur les harmoniques | spectre |

Ce tableau est ma lecture du manuel **[idée]**, pas une source. Pour
PhazDiff, le calcul : soustraire d'un cycle sa copie décalée de `d`
multiplie l'harmonique `k` par `2 sin(k d / 2)`.

### Pistes

1. **Un seul moteur de courbe de phase [idée].** Cinq Mutants sur huit
   sont une fonction phase vers phase. Un moteur unique, une courbe par
   mode. La courbe à 8 points de PW-ASM devient le cas général : courbes
   dessinées, à 16 points ou plus, et fondu entre deux courbes.
2. **Cuire les Mutants dans le cycle [idée].** Déformer la phase crée du
   repliement. Au lieu de suréchantillonner, recalculer le cycle déformé
   à cadence lente (par exemple 1 000 fois par seconde), le repasser en
   spectre, couper les harmoniques trop hautes, puis lire ce cycle propre.
   Coût : une FFT de 2048 points par voix et par mise à jour. À mesurer,
   surtout sur le Pi.
3. **Mutants de spectre en plus [idée]** : étirement inharmonique,
   brouillage des phases, décalage de formants. C'est ce que Vital ajoute
   aux synthés à tables classiques, et un vrai « plus évolué ».
4. **Chaîne libre [idée]** : l'Hydrasynth fixe deux Mutants par
   oscillateur et aucun sur l'OSC 3. Une chaîne de longueur libre par
   oscillateur lève les deux limites.

## 3. Algorithmes des filtres

### Ce qui est établi

- **Méthode de référence** : filtres à réinjection sans retard (ZDF, TPT),
  livre libre de Vadim Zavalishin, « The Art of VA Filter Design ».
- **Code ouvert** :
  - `sst-filters` (Surge, GPL-3.0, bibliothèque d'en-têtes) **[vérifié]** :
    ladder d'origine et ladder « Vintage », filtres OB-Xd, K35 et diode
    ladder (venus d'Odin 2), filtres à cutoff et résonance déformés,
    Tri-Pole, peigne, Sample & Hold. Écrit en SSE : sur ARM (Pi), passer
    par `simde`.
  - `MoogLadders` (GitHub, ddiakopoulos) : plusieurs ladders en C++, avec
    la licence de chacun.
  - Csound `zdf_ladder` : ladder 4 pôles ZDF, d'après Zavalishin.
  - Diode ladder ZDF sous licence MIT, publié sur KVR par l'auteur du
    synthé Charlatan (suréchantillonnage 2x conseillé).
- Un article DAFx 2026 compare cinq ladders numériques à une référence
  SPICE.

### Correspondance avec le filtre 1

Ma lecture des noms d'ASM **[mémoire]**, à confirmer :

| Type Hydrasynth | Circuit visé | Équivalent ouvert |
|---|---|---|
| LP Ldr12 / Ldr24, LP Fat12 / Fat24 | ladder Moog, sans et avec compensation du grave | sst-filters Vintage Ladder, MoogLadders |
| LP MS20, HP MS20 | Korg 35 (Sallen-Key) | sst-filters K35 |
| LP / BP / HP 3-Ler | Threeler d'Ian Fritz | sst-filters Tri-Pole |
| LP / BP / HP Stn12 | Steiner-Parker | à écrire d'après Zavalishin |
| LP Gate | passe-bas à vactrol, type Buchla | à écrire |
| LP 1 Pole, LP 8 Pole | cascades simples | trivial |
| Vowel | banc de formants | à écrire |
| Filtre 2 | état variable 12 dB, type Oberheim SEM | sst-filters OB-Xd, ou SVF de Zavalishin |

### Pistes

1. **Partir de `sst-filters` [idée]** pour couvrir d'un coup ladder, K35,
   Tri-Pole et SEM, et n'écrire que Steiner, LPG et Vowel.
2. **Question de licence à arbitrer.** `sst-filters` et Vital sont en
   GPL-3.0 : les intégrer rend `miss-tables` GPL s'il est distribué.
   Sans effet pour un usage personnel. S'inspirer d'un code sans le copier
   et écrire d'après Zavalishin laisse le choix ouvert.

## 4. NRPN et SysEx

### Ce qui est établi

Sean Luke a tout documenté pour son éditeur Edisyn (Apache-2.0), dossier
`edisyn/synth/asmhydrasynth/info` **[vérifié]** :

| Fichier | Contenu |
|---|---|
| `SysexEncoding.txt` | encodage et dialogue SysEx, valable pour les firmwares 1.5.5 et 2.0.0 |
| `SysexPatchFormat.txt` | place de chaque paramètre dans le patch décodé |
| `nrpn.csv`, `nrpn.pdf` | table NRPN corrigée, avec plages et affichage |
| `nrpn.tables.txt` | listes de valeurs citées par la table |
| `bugs.txt` | défauts relevés sur la machine |

- **Trame** : `F0 00 20 2B 00 6F ... F7` (`00 20 2B` = Medeli, maison
  mère d'ASM). Charge utile en Base64 : 4 octets de contrôle (CRC-32
  retourné et complémenté) puis les données.
- **Patch** : 22 morceaux, 21 x 128 + 102 = 2790 octets. Chaque morceau
  s'acquitte. Environ 1 140 paramètres d'après l'éditeur web de
  privatepublic-de.
- **Limites** : on ne peut pas lire le patch en cours d'édition, seulement
  les emplacements de mémoire. La machine perd des NRPN envoyés trop
  vite (2 ms de pause après les paramètres de matrice et de macro).
- ASM a publié une liste NRPN, jugée fausse à plusieurs endroits par
  Edisyn. Je n'ai pas vérifié ce jugement.
- Pour le Leviasynth, ASM publie une spécification SysEx (1.2.0), et un
  dépôt communautaire (chrislongo/asm-leviasynth-reference) documente
  formats et NRPN.

### Pistes

1. **Modèle de patch [idée]** : `SysexPatchFormat.txt` donne la liste
   complète des paramètres d'une machine de cette classe. Bonne liste de
   contrôle pour le format de patch de `miss-tables`, sans en reprendre
   le codage binaire.
2. **NRPN dès le départ [idée]** : les CC 7 bits donnent 128 valeurs,
   trop peu pour une position de table ou un cutoff. Prévoir une adresse
   14 bits par paramètre, les CC restant un sous-ensemble pour `mr-brain`.
3. **Lire les patchs Hydrasynth [idée]**, hors périmètre tant que ce
   n'est pas demandé : le format est assez documenté pour importer un
   `.syx`, mais le rendu ne serait fidèle que si les moteurs se
   ressemblent.

## 5. Numérotation des Mutants

Résolu, deux sources concordantes :

- le code d'Edisyn intitule ses panneaux « Mutant 1 (Oscillator 1) »,
  « Mutant 2 (Oscillator 1) », « Mutant 3 (Oscillator 2) », « Mutant 4
  (Oscillator 2) » **[vérifié]** ;
- l'ordre des libellés de façade dans un manuel (OSC 2, OSC 1, MUTANT 3,
  MUTANT 1, MUTANT 4, MUTANT 2) se lit colonne par colonne : rangée du
  haut OSC 1, Mutant 1, Mutant 2 ; rangée du bas OSC 2, Mutant 3,
  Mutant 4.

Je n'ai pas regardé de photo de la façade.

## Sources

- Vital, code : https://github.com/mtytel/vital
- Forum Vital, modes de warp : https://forum.vital.audio/t/achieving-serums-remap-warp-mode/12239
- Format de table, fil KVR : https://www.kvraudio.com/forum/viewtopic.php?p=7265444
- Guide MusicRadar : https://musicradar.com/news/ultimate-guide-wavetable-synthesis
- Tables d'onde libres, liste de banques (donné par l'utilisateur le 2026-12-23, pas encore lu ; à essayer dans `tables/tiers/`) : https://wavestack.app/learn/free-wavetables/
- Format Serum, notes : https://gist.github.com/0xdevalias/135a18e979ac8e302ebbc700a50a8d74
- Differentiable Wavetable Synthesis : https://arxiv.org/abs/2111.10003
- Brevet US 12198673 : https://patents.google.com/patent/US12198673
- Massive X, oscillateurs : https://native-instruments.com/ni-tech-manuals/massive-x-manual/en/wavetable-oscillators
- sst-filters : https://github.com/surge-synthesizer/sst-filters
- MoogLadders : https://github.com/ddiakopoulos/MoogLadders
- Csound zdf_ladder : https://csound.com/manual/zdf_ladder.html
- Diode ladder ZDF, KVR : https://www.kvraudio.com/forum/viewtopic.php?p=4878971
- DAFx 2026, comparaison de ladders : https://www.dafx.de/paper-archive/2026/papers/DAFx26_paper_29.pdf
- Edisyn, documents Hydrasynth : https://github.com/eclab/edisyn/tree/master/edisyn/synth/asmhydrasynth/info
- Éditeur web Hydrasynth : https://github.com/privatepublic-de/hydrasynth-editor
- Référence Leviasynth : https://github.com/chrislongo/asm-leviasynth-reference
- Perfect Circuit, Hydrasynth en détail : https://www.perfectcircuit.com/signal/asm-hydrasynth-in-depth
