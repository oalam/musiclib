# Implémentation : traitements d'opérateur

Déformer une onde peut se faire de deux façons. Soit on agit sur sa
recette, la liste de ses harmoniques : on en déplace, on en décale, et
on refabrique l'onde ; c'est propre mais lent, fait une fois de temps
en temps. Soit on agit sur l'onde elle-même, point par point : on la
plie, on l'écrête, on la relit autrement ; c'est immédiat mais cela
crée de l'aigu incontrôlé. Les sept traitements se partagent entre ces
deux familles, et c'est ce qui explique leurs comportements.

Ce que calcule chacun des sept traitements, avec les formules et les
repères chiffrés. L'usage est dans « Traitements d'opérateur ».

## Où dans le code

| Fichier | Rôle |
|---|---|
| `engine/Processor.h` | la table de la famille : une ligne par traitement, quatre adresses de fonction |
| `engine/blocks/Processors.cpp` | les sept classes, sans état |
| `engine/Wavetable.cpp` (`morph`) | passage des traitements spectraux |
| `engine/Voice.cpp` (`renderInto`) | passage des traitements par échantillon |

Un traitement n'est pas appelé par fonction virtuelle : la voix garde
l'adresse de sa fonction pour le bloc. Ajouter un traitement = une
classe et une ligne en fin de table.

## Ordre réel dans un opérateur

```
  spectre du cycle --> spectraux (proc1 puis proc2) --> cycle calculé
  phase --> PD, RESO (proc1 puis proc2) --> lecture du cycle --> x fenêtre
        --> FOLD, DRIVE (proc1 puis proc2) --> x enveloppe x niveau
```

Conséquences :

- `FOLD` et `DRIVE` voient un signal de crête 1 environ, quelle que
  soit l'enveloppe : leur couleur ne change pas pendant que la note
  s'éteint. Pour une saturation qui suit le niveau, passer par le
  `drive` d'un filtre.
- `PD` puis `RESO` : la phase tordue est ensuite relue plusieurs fois.
  `RESO` puis `PD` : chaque relecture est tordue. L'ordre des deux
  emplacements compte ici.
- La dose d'un traitement par échantillon glisse en ligne droite sur le
  bloc ; celle d'un traitement spectral change par fondu d'un bloc.

## Traitements sur le spectre

Ils agissent sur les amplitudes et les phases des harmoniques, avant la
transformée. Pas de repliement possible : seuls les harmoniques de la
copie de la note sont rendus.

**`STRETCH`.** L'harmonique `k` va au rang `k^e`, avec e = 2^amount.

| `amount` | e | Où vont les harmoniques 2, 3, 4 |
|---|---|---|
| 1 | 2 | 4, 9, 16 |
| 0,5 | 1,41 | 2,7, 4,7, 7,1 |
| -1 | 0,5 | 1,4, 1,7, 2 |

Le son reste fait d'harmoniques entiers : c'est le dessin du spectre
qui est étiré, lu entre deux rangs quand il tombe entre deux. À +1 les
rangs intermédiaires (5, 6, 7, 8) reçoivent un niveau pris entre les
harmoniques 2 et 3 d'origine. La phase est celle du plus fort des deux
voisins. L'énergie totale est ramenée à celle d'avant (gain plafonné à
4, soit 12 dB).

**`FORMANT`.** Le rang `j` reçoit le niveau du rang j / 2^amount : tout
le dessin du spectre glisse, d'une octave à ±1. Un harmonique qui
existait garde sa propre phase. Énergie ramenée comme pour `STRETCH`,
puis baisse de 3 dB x amount quand il est positif (à 1 :
10^(-3 / 20) = 0,71).

**`SMEAR`.** Les amplitudes ne bougent pas. La phase de l'harmonique `k`
tourne de amount x (k - 1)² x 2 pi / 256.

| Harmonique | Rotation à `amount` = 1 |
|---|---|
| 2 | 1 / 256 de tour (1,4 degré) |
| 9 | 64 / 256 = un quart de tour |
| 17 | 256 / 256 = un tour complet |

Une rotation qui croît comme le carré du rang retarde chaque harmonique
en proportion de son rang : amount x (k - 1) / 128 de cycle. À 1,
l'harmonique 65 arrive un demi-cycle après le fondamental. La forme
d'onde devient un glissando très court à l'intérieur du cycle, et sa
crête baisse à niveau égal.

## Traitements par échantillon

Aucun n'est limité en bande : ce qu'ils créent au-dessus de la moitié
de la cadence se replie. Leur garde-fou est le suréchantillonnage.

**`PD`.** La cassure est à 0,5 - 0,49 x amount du cycle. La première
moitié de la table est lue avant la cassure, la seconde après. À
`amount` = 1 : cassure à 0,01, la première moitié est lue en 1 % de la
période (50 fois plus vite), la seconde en 99 %. Sur un sinus, la
montée devient un front : c'est la scie de la distorsion de phase des
Casio CZ.

**`RESO`.** La phase est multipliée par 1 + 15 x |amount| puis repliée :
la table est relue ce nombre de fois par cycle, sous une fenêtre qui
retombe à zéro en fin de cycle (dent de scie si positif, triangle si
négatif). La bosse de timbre se place à ce multiple de la note :

| `amount` | Relectures | Bosse sur un la 2 (110 Hz) |
|---|---|---|
| 0,2 | 1 + 15 x 0,2 = 4 | 440 Hz |
| 0,6 | 10 | 1 100 Hz |
| 1 | 16 | 1 760 Hz |

Balayer `amount` déplace la bosse comme un cutoff résonant. La fenêtre
arrive sur le premier huitième de la course (0 à 0,125), pour qu'une
petite dose ne change pas le niveau d'un coup.

**`FOLD`.** Le signal est multiplié par 1 + 7 x |amount| puis replié
entre -1 et 1. Positif : repli en triangle, sans effet tant que le
signal reste sous 1. À 1, un sinus de crête 1 monte à 8 et se replie
4 fois par quart de cycle. Négatif : sin(pi / 2 x signal), plus rond ;
à -1 c'est la dernière forme de la table `fold`.

**`DRIVE`.** Positif : tanh(g x) / tanh(g), g = 8 x amount, crête
gardée à 1. Négatif : gain 1 + 7 x |amount| puis écrêtage net à ±1.

## Pour le sound design

- **`SMEAR` devant une non-linéarité** : il ne change pas le spectre
  mais la forme, donc ce que `FOLD`, `DRIVE`, un `drive` de filtre ou
  une case de phase en feront. Même spectre à l'entrée, timbre
  différent à la sortie.
- **`SMEAR` sur un modulateur FM** : le modulateur garde ses
  harmoniques mais sa forme change, donc les bandes latérales aussi.
- **`STRETCH` négatif sur une scie** : resserre le spectre vers le
  grave sans filtre, donc sans pente ni résonance.
- **`FORMANT` suit la note** : le dessin glisse en rapport de
  fréquence. Pour des formants fixes en Hz, prendre le filtre `Vowel`.
- **`RESO` avec `opN.ratio`** : la bosse est un multiple de la
  fréquence de l'opérateur, pas de la note jouée.
- **`FOLD` après `SMEAR` ou sur une table à crête haute** : le repli
  commence dès que la crête passe 1 ; `saw` et `square` (crête 1,18)
  replient un peu même à très faible dose.

## Limites et pistes

- Pas d'anti-repliement sur `FOLD`, `DRIVE`, `PD`, `RESO`. La méthode
  de référence pour un repli ou un écrêtage est l'anti-repliement par
  primitive (VEILLE.md, « Repli, saturation, sync : repliement »).
- `STRETCH` et `FORMANT` lisent le niveau entre deux rangs par une
  droite : un spectre à trous (carré) est lissé.
- Un traitement spectral force le cycle calculé, avec sa limite d'aigu
  (« Implémentation : tables d'onde »).
