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

## 6. Veille du 2026-12-24 : notes d'implémentation

Faite pour les notes `manual/41` à `manual/48` (« Implémentation :
... »). Une étiquette de plus : **[extrait]** = lu dans l'extrait rendu
par la recherche, page non ouverte ; à relire avant de s'appuyer dessus.
Ce que les notes affirment sur le moteur vient du code, pas d'ici : la
veille donne les références et les pistes.

### Tables d'onde : lecture et copies

- Une copie limitée en bande par octave, faite par transformée, mise à
  zéro des harmoniques hauts et transformée inverse, est la pratique
  courante ; 11 copies pour une table de 2 048 points **[extrait]** (fil
  KVR). C'est ce que fait `Wavetable::buildLevels`.
- Avec une table de 2 048 points limitée en bande, la lecture par une
  droite suffit, selon Nigel Redmon (EarLevel) **[extrait]**. Les
  articles d'EarLevel eux-mêmes n'ont pas été retrouvés par la
  recherche.
- Changer de copie au même seuil en montant et en descendant peut
  faire crépiter une note qui oscille autour du seuil ; remède : une
  hystérésis **[extrait]**. `miss-tables` n'en a pas.
- Garder une copie par note évite le fondu mais replie sous un grand
  pitch bend **[extrait]**. Ici la copie est rechoisie à chaque bloc.

Pistes **[idée]** : fondu entre deux copies ; hystérésis du seuil ;
cycle calculé à 8 points par période au lieu de 4 (« Implémentation :
tables d'onde », image à -21 dB).

### Matrice : réinjection FM

- La moyenne de deux échantillons dans la boucle de réinjection est
  décrite comme la méthode des FM Yamaha, vue comme un passe-bas à
  réponse finie très simple **[extrait]** (forum Native Instruments).
- Les sources se contredisent sur le détail : somme des deux dernières
  sorties sur les puces OPL, retard d'un seul échantillon sur le DX7
  d'après un autre fil **[extrait]**. Non tranché.
- La série de Ken Shirriff sur la puce du DX7 décrit les 32 algorithmes
  et l'accumulateur de phase partagé ; les extraits ne parlent pas de
  la réinjection. Le code de Dexed est cité comme reproduction fidèle
  **[extrait]**.

### Repli, saturation, sync : repliement

- Anti-repliement par primitive (ADAA) : au lieu de suréchantillonner,
  la non-linéarité est remplacée par la différence de sa primitive
  entre deux échantillons. Proposé pour le repli d'onde par Esqueda et
  al. (2017), étendu aux fonctions par morceaux (DAFx 2023) et à des
  tables de primitives (DAFx 2025, essais sur un repli simple et sur le
  Buchla 259) **[extrait]**.
- Pour le Buchla 259, Esqueda et al. (DAFx 2017) retiennent une rampe
  limitée en bande (BLAMP) avec suréchantillonnage x8 **[extrait]**.
- Hard sync : La Pastina et D'Angelo filtrent le sinus synchronisé par
  un noyau passe-bas ; un article DAFx 2026 passe par un
  rééchantillonnage du spectre **[extrait]**.
- La méthode courante pour une scie ou un carré synchronisé reste la
  correction du saut par un résidu précalculé (BLEP, polyBLEP)
  **[mémoire]** ; la recherche n'a rien rendu dessus.

Pistes **[idée]** : `FOLD` positif et `DRIVE` négatif sont des
fonctions par morceaux, cas simple de l'ADAA ; le sync connaît déjà
l'instant exact du passage, ce qui est la moitié du travail d'un BLEP.
Sur une table quelconque, la hauteur du saut dépend de la table : à
mesurer avant de cadrer.

### Distorsion de phase

- Introduite par Casio en 1984 sur la série CZ **[extrait]**.
- Trois des huit formes du CZ imitent une résonance : un sinus à la
  fréquence de résonance, synchronisé sur le fondamental et multiplié
  par une fenêtre (dent de scie, triangle, trapèze) qui finit à zéro et
  efface le saut du sync **[extrait]** (Wikipédia, exemple Csound
  `syncphasor-CZresonance`). C'est exactement `RESO`, moins la fenêtre
  en trapèze.
- Le multiple de résonance suit la valeur DCW **[extrait]** : ici
  `amount`.

Piste **[idée]** : fenêtre en trapèze pour `RESO`, troisième couleur à
coût nul.

### Filtres

- État variable de Cytomic : Andrew Simper, « SvfLinearTrapOptimised2 »,
  intégration trapézoïdale des équations du filtre ; réponse identique
  à celle d'un filtre obtenu par transformée bilinéaire ;
  auto-oscillation si k vaut 0 **[extrait]**. Le PDF n'a pas été
  ouvert.
- Porte passe-bas : Parker et D'Angelo, « A Digital Model of the Buchla
  Lowpass-Gate » (DAFx 2013). Modèle de la partie audio, de la partie
  commande et du vactrol, d'après le module 292 ; jugé assez léger pour
  le temps réel **[extrait]**. La coupure y est réglée par la
  résistance du vactrol, dont l'inertie fait le caractère.
- Formants du `Vowel` : la ligne /i/ (270, 2 290, 3 010 Hz) est
  confirmée dans la table des voix d'homme de Peterson et Barney (1952)
  **[extrait]** ; les quatre autres lignes sont attribuées à la même
  table de mémoire **[mémoire]**. La table complète est dans Praat.
- Manuel de Surge XT : la section sur les filtres n'a pas été rendue
  par la recherche. À lire pour le Vintage Ladder (types 1 et 2), le
  Legacy Ladder, les Warp et le Tri-Pole avant d'écrire davantage sur
  leur caractère.
- Diode ladder : celui de la TB-303, dont la résonance ne place pas les
  pôles comme le ladder Moog **[extrait]**.

Pistes **[idée]** : inertie de vactrol pour `LP Gate` (un passe-bas
asymétrique sur la commande, montée rapide, descente lente) ; vrai
Steiner-Parker d'après Zavalishin.

### Plaits et Rings

- Rings, page du fabricant : trois résonateurs, à savoir le modal
  d'Elements, des cordes sympathiques faites d'un réseau de filtres en
  peigne, et une corde à non-linéarité et dispersion (peigne avec
  filtre multimode et non-linéarités dans la boucle). `damping` va de
  100 ms à 10 s ; `position` est le point d'excitation **[extrait]**.
- Lu dans `third_party/mutable/rings` **[vérifié]** : 64 modes au plus
  (`kMaxModes`), Q = 1 + fréquence x q, durée de la corde
  0,07 s x 2^(8 x d x (2 - d)).
- Karplus-Strong étendu, Julius O. Smith : filtre d'amortissement,
  passe-tout de raideur (la dispersion peut être regroupée en un point
  de la boucle), passe-tout d'accord fin, peigne de position de
  pincement 1 - z^(-beta N) **[extrait]**. C'est la structure de
  `rings::String`.
- Libellés des réglages par modèle de Plaits : toujours posés de
  mémoire, manuel non relu.

### Modulation

- Elektron, vitesse des LFO : MULT multiplie SPD, soit par le tempo
  courant (BPM), soit par un tempo fixe de 120 BPM ; le manuel
  conseille 8, 16 ou 32 pour des divisions droites **[extrait]**.
- « SPD x MULT = 128 = un cycle par mesure de 16 pas » : dit par deux
  sources de la communauté (Elektronauts, guide non officiel), pas par
  le manuel, dont la table des durées est jugée confuse **[extrait]**.
  La règle codée dans `lfo::hertz` s'y conforme. Reste à vérifier sur
  la DT2.

### Retour à 48 kHz

Rien de cherché : le filtre est un sinus cardinal fenêtré classique.
Largeur de transition et rejet de la fenêtre de Blackman cités dans
« Implémentation : cadences et suréchantillonnage » : valeurs d'école
**[mémoire]**, à mesurer sur `Decimator::design` si le sujet revient.

### Constats sortis de la lecture du code

À arbitrer, rien n'est corrigé :

| Constat | Où | État |
|---|---|---|
| cycle calculé : image à -21 dB sous le dernier harmonique | `Wavetable::morphSize` | calculé, non mesuré |
| `MODAL` : durée divisée par 2 en x2, par 4 en x4 | `ModalResonator::process` | lu, non mesuré |
| source Plaits : -1 à -3 dB d'aigu en x2 et x4 | `Sources::process` | calculé, non mesuré |
| hauteur modulée par marches de 1,33 ms | `Voice::update` | lu |
| pas de fondu ni d'hystérésis au changement de copie | `Voice::update` | lu |

## 7. Veille du 2026-12-26 : un patch tiré d'un son de référence (slice 15)

Faite pour la proposition 2 du cadrage (ARBITRAGES.md, « Slice 15 ») :
choisir l'encodeur sur veille puis sur banc. Étiquettes : **[lu]** =
page ouverte ; **[résumé]** = page tronquée à la lecture, la suite vient
d'un résumé automatique, à relire avant de s'appuyer dessus ;
**[extrait]** = extrait de recherche ; **[mémoire]** = non vérifié.
Ce que la veille change au cadrage est dans ARBITRAGES.md, « Apports de
la veille du 2026-12-26 ».

### Encodeurs pré-entraînés : cadence et licence

Lu sur le dépôt ou la fiche de chaque modèle. « Bande » = moitié de la
cadence d'entrée ; « non trouvé » = la page ne le dit pas.

| Modèle | Entrée | Bande | Licence du code | Licence des poids |
|---|---|---|---|---|
| Descript Audio Codec (DAC) | 44,1 kHz (variantes 24 et 16 kHz) | 22 kHz | MIT | MIT |
| EnCodec 48 kHz | 48 kHz stéréo, musique | 24 kHz | MIT | non trouvé sur le dépôt |
| VAE de Stable Audio Open 1.0 | 44,1 kHz stéréo | 22 kHz | non trouvé | licence communautaire Stability, dépôt à accès conditionné |
| LAION-CLAP | 48 kHz | plafond du mel non trouvé | CC0-1.0 | non trouvé |
| PaSST | 32 kHz mono | 16 kHz | Apache-2.0 | non trouvé |
| MERT v1 95M | 24 kHz | 12 kHz | non trouvé | CC BY-NC 4.0 |
| BEATs | 16 kHz | 8 kHz | non trouvé | non trouvé |
| M2D | 16 kHz (variante 32 kHz) | 8 ou 16 kHz | LICENSE.pdf non lu | non trouvé |
| AST | 16 kHz | 8 kHz | BSD-3-Clause | non trouvé |

À retenir :

- **Seuls les codecs voient au-dessus de 16 kHz** : DAC 44,1 kHz,
  EnCodec 48 kHz, VAE de Stable Audio Open. DAC est le seul dont code
  et poids sont sous MIT, sans accès conditionné. **[lu]**
- Les encodeurs « de compréhension » (BEATs, MERT, M2D, AST, PaSST)
  s'arrêtent à 8, 12 ou 16 kHz : aveugles à la bande de 8 à 20 kHz qui
  a départagé les charleys, comme le cadrage le craignait.
- LAION-CLAP prend du 48 kHz, mais le plafond de son banc de filtres
  mel n'est pas écrit sur la page du dépôt. Il serait à 14 kHz
  **[mémoire]** : à lire dans sa configuration avant de le mettre au
  banc.
- Un codec est entraîné à reconstruire le signal, pas à ranger des
  timbres : ses vecteurs gardent tout (phase, détail), ce qui n'en fait
  pas d'office un bon point de départ pour prédire des réglages. Une
  étude sur les distances d'embedding note EnCodec très sensible au
  passe-bas et à la distorsion **[extrait]**. À juger au banc.

### Ce que font les travaux publiés

| Travail | Synthé, réglages | Exemples | Encodeur | Sortie |
|---|---|---|---|---|
| Bruford et al., DAFx 2024 **[lu]** | Massive, 16 continus choisis à la main, aucun réglage à choix | 1 000 000, note de 1 s dans 4 s, do 4 fixe | AST 12 couches, **entraîné de zéro**, mel 64 bandes | régression, écart quadratique sur les réglages |
| Hayes et al., ISMIR 2025 **[lu]** puis **[résumé]** | Surge XT, 92 puis 165 réglages, choix en un-parmi-n | 2 000 000 par jeu, 4 s stéréo 44,1 kHz, hauteur tirée sur deux octaves | AST 8 couches, 40 M de poids, pré-entraînement non mentionné, mel 128 bandes | modèle génératif (flow matching), 100 pas de tirage |
| Synth-JEPA, 2026 **[lu]** | Surge XT, 139 réglages, sans effets | rendus à la volée, 1 M de pas x 64 | transformeur sur mel stéréo 128 bandes, 53 M de poids, **entraîné avec le reste** | recherche dans un espace appris, sans rendu |
| Braun et Finkelstein, 2026 **[résumé]** | DX7 (Dexed), 31 443 patchs réels | 4 s, 22,05 kHz | CNN14 **entraîné de zéro** | recherche dans une galerie de patchs, pas de prédiction |
| SynthRL, IJCAI 2025 **[extrait]** | Dexed, puis Surge XT hors domaine | non lu | non lu | apprentissage par renforcement, récompense = ressemblance du son |

Constats :

1. **Aucun de ces travaux n'affine un encodeur pré-entraîné.** Tous
   entraînent de zéro un transformeur sur spectrogramme mel, calculé à
   la cadence du rendu (44,1 kHz chez Hayes et Synth-JEPA). Les
   modèles pré-entraînés n'y servent que de point de comparaison
   (EfficientAT) ou d'instrument de mesure (CLAP). Bruford écarte même
   le pré-entraînement ImageNet d'AST.
2. **Tailles** : 1 à 2 millions d'exemples, 40 à 53 millions de poids,
   1 million de pas (Hayes : lot de 128, sur une grappe de calcul
   **[résumé]**). Le jeu de Bruford tient en 22 Go de mel ; ses rendus
   ont pris 24 h sur un Mac mini de 2018.
3. **Tirage des patchs** : Bruford tire chaque réglage dans la
   distribution relevée sur les patchs d'usine, pas uniformément.
   Hayes tire uniformément mais force les choix (profondeur de LFO
   nulle une fois sur deux, pas de mise en forme une fois sur deux)
   **[résumé]**.
4. **La hauteur doit varier dans les exemples.** Bruford rend tout au
   do 4 et rate les désaccords d'oscillateur ; les auteurs l'imputent
   à la note fixe et à l'écart mesuré sur les seuls réglages.
5. **Plusieurs patchs, un même son** : sujet central de Hayes. Quand
   des blocs sont interchangeables (oscillateurs, opérateurs), une
   régression répond par la moyenne des solutions, qui n'en est pas
   une. Trier les cibles n'est qu'un remède partiel. Leur réponse : un
   modèle qui tire une solution au lieu de rendre une moyenne, et un
   jugement sur le son seulement. Chiffres, Surge 165 réglages, écart
   spectral multi-échelle : 6,13 contre 14,73 pour la régression AST.
6. **Hors domaine, tout se dégrade** : le même modèle passe de 6,13 à
   11,04 (NSynth) et 15,40 (FSD50K). Synth-JEPA : ressemblance CLAP
   0,793 sur des sons de Surge, 0,465 sur NSynth, 0,250 sur FSD50K.
7. **Plusieurs candidats, on garde le meilleur après rendu** : améliore
   à la fois le flow matching et Synth-JEPA (Synth-JEPA, sélection
   « best of k » sur l'écart mel).
8. **Affiner hors domaine** demande soit un synthé dérivable (DiffMoog,
   Smith et al. : écart spectral après l'écart sur les réglages
   **[extrait]**), soit le renforcement (SynthRL). miss-tables n'est
   pas dérivable : c'est la retouche par la mesure qui tient ce rôle.

### Mesures d'écart

- Mesures courantes : écart spectral multi-échelle (MSS), MFCC
  déformés dans le temps (wMFCC), transport optimal spectral (SOT),
  ressemblance de l'enveloppe RMS (Hayes ; Synth-JEPA ajoute CLAP).
  Aucune mesure sur les réglages : elle punirait une solution
  équivalente.
- **Pas de mesure universelle** : sur 16 couples synthé / mesure, la
  meilleure dépend du synthé (Salimi et al., 2025 **[extrait]**) ;
  même constat en 2026 : spectre pour un filtre, enveloppe pour une
  modulation d'amplitude, JTFS pour un glissement de hauteur **[lu]**.
- L'écart spectral juge mal les intervalles de hauteur et coûte cher
  (Han, Lostanlen, Lagrange, 2023 **[extrait]**).

### Entraîner sur le Mac

PyTorch sur MPS : pas de `bfloat16` sur une partie des configurations
(Hayes s'en sert), nombres complexes mal couverts (donc spectrogramme
à calculer sur le processeur), pas de mesure publiée trouvée pour
l'affinage d'un transformeur audio. À mesurer en 15.C. **[extrait]**

## 8. Veille du 2026-12-27 : oscillateurs de Serum 2 (slices 19 et 20)

Source : « Serum 2 User Guide » (PDF de Xfer Records, 26,5 Mo, lu le
2026-12-27, chapitres « Using Granular Synthesis », « Using Spectral
Synthesis » et « Importing Multi-Cycle Waveforms »). **[extrait]** =
lu dans le guide ; **[à nous]** = déduction.

### Cinq modes par oscillateur

Wavetable, Multisample (format SFZ), Sample, Granular, Spectral, sur
trois oscillateurs. **[extrait]**

### Granular

- **`SCAN`** : vitesse de la tête de lecture dans le sample ; plage de
  +/- 200 % (défaut), 400 % ou 800 % ; négatif = lecture à l'envers,
  0 = tête arrêtée. Options : `Reverse`, `Key Track` (la vitesse suit
  la note), calage sur le tempo. **[extrait]**
- **`DENS`** : cadence de naissance des grains, au choix en Hz
  (`Free`), en division du tempo (`BPM Sync`), ou en nombre de grains
  tenus à la fois (`Grains`). `Jump Start` : pleine densité dès la
  frappe, sinon elle monte. `Max Grains` : plafond de grains en même
  temps ; un grain en trop est sauté. **[extrait]**
- **`LENGTH`** : durée d'un grain, en temps (`Free`), en division du
  tempo, ou en pourcentage de la période de densité. **[extrait]**
- **Hasard par grain** : `OFFSET` (position), `DIR` (sens), `PITCH`,
  et un hasard sur la longueur, le panoramique et le niveau.
  **[extrait]**
- **Fenêtre du grain** : `AMOUNT`, `SKEW`, `SHAPE` parmi Hann, Welch,
  Gaussian, Blackman-Harris, Sinc, Tukey, Triangle, Trapezoid, ExpDec,
  Exp Dec Rev. **[extrait]**
- Boucle (début, fin, fondu par grain), unisson, modes de warp, `PAN`,
  `LEVEL`. Le guide prévient que le mode est gourmand. **[extrait]**
- Le plafond de 256 grains vient de la page produit, pas du guide.
  **[extrait]**

### Spectral

- Analyse par FFT en direct ; taille de FFT et nombre de partiels non
  donnés. **[extrait]**
- **`SCAN`** comme en Granular. `Phase Lock` : phases recalées entre
  blocs de FFT, pour les sons tenus. `Transients` : garde les
  transitoires que la FFT étale, pour les percussions. **[extrait]**
- **Filtre spectral** : `CUT`, courbe dessinée à la main, préréglage,
  ou table d'onde servant de courbe ; `MIX`. **[extrait]**
- Modes de warp, `PAN`, `LEVEL`. **[extrait]**

### Import d'un sample en table d'onde

Le menu « Switch to Wavetable » des modes Granular et Spectral renvoie
aux options d'import de table : **[extrait]**

| Option | Ce qu'elle fait | Pour quel son |
|---|---|---|
| `Constant framesize (Pitch Average)` | une hauteur moyenne pour tout le fichier, donc une taille de cycle fixe | note tenue à hauteur fixe ; « à essayer d'abord » |
| `Dynamic Pitch - Follow` | carte de hauteur, un segment de taille variable par cycle | son complexe à hauteur qui bouge |
| `Dynamic Pitch - Zero Snap` | carte de hauteur, calage sur les passages à zéro | son simple à hauteur qui bouge |
| `Frequency Estimation` | fondamentale et harmoniques estimées, table alignée sur la note | lead, basse, voix tenue, corde pincée, FM |
| `FFT 256 / 512 / 1024 / 2048` | import spectral par tranches de temps : « moyenne floue du contenu en fréquence » | boucle de batterie, parole, matière abstraite |

### Conséquences **[à nous]**

- Ce que la slice 19 appelle « spectral à l'import » est l'import en
  table de Serum, pas son mode Spectral : le filtre spectral dessiné,
  `Phase Lock` et `Transients` n'y sont pas.
- Le moteur lit déjà une table WAV de 256 cycles de 2 048 avec sa
  taille écrite (bloc `clm `) : un outil qui écrit ce fichier suffit.

## Sources

- Vital, code : https://github.com/mtytel/vital
- Forum Vital, modes de warp : https://forum.vital.audio/t/achieving-serums-remap-warp-mode/12239
- Format de table, fil KVR : https://www.kvraudio.com/forum/viewtopic.php?p=7265444
- Guide MusicRadar : https://musicradar.com/news/ultimate-guide-wavetable-synthesis
- Tables d'onde libres, liste de banques (donné par l'utilisateur le 2026-12-23, lu le 2026-12-24 : une seule banque en CC0, AKWF, en cycles de 600 échantillons ; cycles de 2 048 annoncés pour Devoted Cycles, KRC Mathwaves, kimura taro et Wavetable Designer Free Surf, licences non précisées, la plupart derrière Gumroad ; le dépôt de Surge XT, GPL-3.0, donne plus de 480 WAV en accès direct, essayés dans `tables/tiers/`, voir SPEC.md, slices 5.A et 5.D) : https://wavestack.app/learn/free-wavetables/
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
- Copies par octave, fil KVR : https://www.kvraudio.com/forum/viewtopic.php?p=7139015
- Réinjection FM, forum Native Instruments : https://community.native-instruments.com/discussion/40317/phase-modulation-feedback-averaging-yiehaa
- Réinjection FM, forum VCV Rack : https://community.vcvrack.com/t/frequency-modulation-feedback-behaviour/9981
- Puce du DX7, Ken Shirriff : https://www.righto.com/2021/12/yamaha-dx7-chip-reverse-engineering.html
- ADAA, notes de Jatin Chowdhury : https://ccrma.stanford.edu/~jatin/Notebooks/adaa.html
- ADAA par morceaux, DAFx 2023 : https://www.dafx.de/paper-archive/2023/DAFx23_paper_61.pdf
- Repli d'onde, Esqueda et al. 2017 : https://acris.aalto.fi/ws/portalfiles/portal/16820117/esqueda_et_al_applsci_07_01328_v2_1.pdf
- Buchla 259, DAFx : https://dafx.de/paper-archive/details/zmNQ8s5sZVhM_ObMB_D8tg
- Hard sync, DAFx 2020 / 2022 : https://dafx2020.mdw.ac.at/Proceedings/papers/DAFx20in22_paper_3.pdf
- Distorsion de phase : https://en.wikipedia.org/wiki/Phase_distortion_synthesis
- Résonance CZ en Csound : https://sources.debian.org/src/csound-manual/1%3A6.08.0~dfsg-1/examples/syncphasor-CZresonance.csd
- État variable de Cytomic (non ouvert) : http://cytomic.com/files/dsp/SvfLinearTrapOptimised2.pdf
- État variable de Cytomic, résumé : https://gist.github.com/hollance/2891d89c57adc71d9560bcf0e1e55c4b
- Porte passe-bas Buchla, DAFx 2013 : https://dafx.de/paper-archive/details/uqLQLFI9j52bBmv10UKKMg
- Formants, Peterson et Barney : https://www.cs.princeton.edu/courses/archive/spr99/cs325/formants.html
- Formants, table de Praat : https://www.fon.hum.uva.nl/praat/manual/Create_formant_table__Peterson___Barney_1952_.html
- Manuel de Surge XT (section filtres à lire) : https://surge-synthesizer.github.io/manual-xt
- Rings, page du fabricant : https://mutable-instruments.net/modules/rings
- Karplus-Strong étendu, J. O. Smith : https://ccrma.stanford.edu/~jos/pasp/Extended_Karplus_Strong_Algorithm.html
- LFO Elektron, fil Elektronauts : https://www.elektronauts.com/t/ive-a-question-about-lfo-spd-64-in-the-dt-manual/125817
- Manuel Digitakt (table des LFO à relire) : https://cdn.www.elektron.se/media/downloads/digitakt/Digitakt_User_Manual_ENG_OS1.50_230303.pdf
- Sound matching par AST (Bruford et al., DAFx 2024) : https://arxiv.org/abs/2407.16643
- Inversion de synthé et symétries, flow matching (Hayes et al., ISMIR 2025) : https://arxiv.org/abs/2506.07199 ; code : https://github.com/ben-hayes/synth-permutations (non ouvert)
- Synth-JEPA (2026) : https://arxiv.org/abs/2609.31024 ; exemples : https://benhayes.net/synth-jepa
- SynthRL (IJCAI 2025, non lu, PDF illisible par l'outil) : https://www.ijcai.org/proceedings/2025/1129
- Embeddings partagés son / réglages du DX7 (2026) : https://arxiv.org/abs/2608.18226
- Mesures d'écart hors domaine, distance partielle sur les réglages (2026) : https://arxiv.org/abs/2608.27698
- Mesures de ressemblance pour le sound matching itératif (Salimi et al., 2025) : https://arxiv.org/abs/2506.22628
- Perceptual-Neural-Physical sound matching (Han et al., 2023) : https://arxiv.org/abs/2301.02886
- DiffMoog : https://arxiv.org/abs/2401.12570
- Distances d'embedding de codecs audio : https://arxiv.org/abs/2509.18823
- Descript Audio Codec : https://github.com/descriptinc/descript-audio-codec
- EnCodec : https://github.com/facebookresearch/encodec
- LAION-CLAP : https://github.com/LAION-AI/CLAP
- MERT v1 95M : https://huggingface.co/m-a-p/MERT-v1-95M
- BEATs : https://github.com/microsoft/unilm/tree/master/beats
- PaSST : https://github.com/kkoutini/PaSST
- M2D : https://github.com/nttcslab/m2d
- Stable Audio Open 1.0 : https://huggingface.co/stabilityai/stable-audio-open-1.0
- AST : https://github.com/YuanGongND/ast
- PyTorch sur Apple Silicon : https://huggingface.co/docs/transformers/main/perf_train_special
- Serum 2 User Guide (Xfer Records, lu le 2026-12-27) : https://xferrecords.com/manual/serum-2
- Serum 2, page produit : https://xferrecords.com/products/serum-2
