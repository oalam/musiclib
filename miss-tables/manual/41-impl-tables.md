# Implémentation : tables d'onde

Lire une forme d'onde enregistrée paraît simple : on la rejoue plus ou
moins vite selon la note. Le piège est dans l'aigu. Un son numérique ne
peut rien contenir au-dessus de la moitié de sa cadence ; ce qui
dépasse ne disparaît pas, il revient dans le grave sous forme de notes
fausses, le repliement. Tout l'art d'un oscillateur à tables est de
ne jamais demander à la table plus d'aigu que la note ne peut en
porter, et de passer d'une forme à l'autre sans accroc.

Comment une table est rangée, lue et recalculée, et ce que cela change
pour le timbre. Pour régler un son, « Tables d'onde » suffit ; cette note
sert à comprendre pourquoi une table sonne comme elle sonne. Les chiffres
marqués « calculé » sortent des formules, pas d'une mesure.

## Où dans le code

| Fichier | Rôle |
|---|---|
| `engine/Wavetable.h`, `.cpp` | spectre par cycle, copies par octave, lecture, cycle calculé (`morph`), tables d'usine |
| `engine/TableBank.h`, `.cpp` | banque du processus, lecture des fichiers WAV |
| `engine/Voice.cpp` (`renderInto`) | choix de la copie, déclenchement du calcul de cycle, fondu |

## Du fichier à la mémoire

1. Chaque cycle de 2 048 échantillons passe par une transformée de
   Fourier. Le continu (rang 0) est mis à zéro, le rang 1 024 n'est
   jamais relu : restent les harmoniques 1 à 1 023.
2. Ce spectre est gardé (amplitude et phase de chaque harmonique). C'est
   lui la table ; les échantillons n'en sont qu'un rendu.
3. Onze copies sont reconstruites par transformée inverse, avec 1 023,
   512, 256 ... 1 harmoniques. Chacune a 2 049 valeurs (la dernière
   répète la première, pour lire sans test de bord).

Un fichier est lu tel quel, sans mise à niveau. Les quatre tables
d'usine de 64 cycles sont ramenées à une crête de 1 par cycle ; les six
tables d'un cycle ne le sont pas : scie et carré dépassent 1 d'environ
0,18 (ressaut de Gibbs : 9 % d'un saut de 2).

## Quelle copie pour quelle note

La copie lue est la plus riche dont le dernier harmonique tient sous la
moitié de la cadence. En x1 (48 kHz) :

| Note jouée | Copie | Harmoniques |
|---|---|---|
| jusqu'à 23,4 Hz (24 000 / 1 023) | 0 | 1 023 |
| jusqu'à 46,9 Hz (24 000 / 512) | 1 | 512 |
| jusqu'à 93,75 Hz | 2 | 256 |
| jusqu'à 187,5 Hz | 3 | 128 |
| jusqu'à 375 Hz | 4 | 64 |
| jusqu'à 750 Hz | 5 | 32 |
| jusqu'à 1 500 Hz | 6 | 16 |
| au-dessus | 7 à 10 | 8, 4, 2, 1 |

- **Les seuils tombent toujours entre fa dièse et sol** (fa dièse 4 =
  370 Hz, seuil 375 Hz, sol 4 = 392 Hz).
- **Juste au-dessus d'un seuil, il manque presque une octave d'aigu** :
  un sol 4 lit 32 harmoniques, le dernier à 32 x 392 = 12 544 Hz, rien
  entre 12,5 et 24 kHz. Un fa dièse 4 en lit 64, jusqu'à
  64 x 370 = 23 680 Hz.
- **En x2 ce trou disparaît de la bande audible** : la limite monte à
  48 kHz, le dernier harmonique tombe entre 24 et 48 kHz, et le retour
  à 48 kHz coupe ce qui dépasse. Le son est plein jusqu'à 21 kHz sur
  toutes les notes.
- **Le changement de copie est sec** en lecture simple : une note qui
  glisse à travers un seuil change de copie d'un bloc au suivant, sans
  fondu. La fréquence comptée est celle de l'opérateur (note,
  glissement, `voice.pitch`, `opN.ratio`, `opN.detune`, `opN.pitch`).

## Lecture simple

Utilisée par une table d'un seul cycle, ou en `opN.morph` = `MIX`, tant
qu'aucun mutant spectral n'est actif. Deux droites : entre deux
cases voisines du cycle, puis entre deux cycles voisins.

Lire entre deux cases par une droite adoucit l'aigu de la table et
laisse une image de chaque harmonique. Pour l'harmonique `k` d'une table
de `N` points, le gain vaut sinc²(k / N) et l'image, placée à
(N - k) fois la note, sinc²((N - k) / N) (calculé) :

| Cas | k / N | Gain de l'harmonique | Niveau de son image |
|---|---|---|---|
| la 4, copie 5, harmonique 32 | 32 / 2 048 = 0,016 | -0,007 dB | -72 dB |
| la 1, copie 2, harmonique 256 | 256 / 2 048 = 0,125 | -0,45 dB | -34 dB |
| sous 47 Hz, copie 1, harmonique 512 | 0,25 | -1,8 dB | -21 dB |

En pratique : rien d'audible au-dessus de 100 Hz. Dans l'extrême grave,
l'aigu d'une table riche est un peu adouci.

En `MIX`, la position saute d'un bloc au suivant ; sous un LFO de 20 Hz
ou plus elle est suivie à chaque échantillon. C'est le seul mode où un
LFO en bande audio sur `opN.position` est suivi exactement.

## Cycle calculé

Utilisé en `SPEC` sur une table de plusieurs cycles, et dès qu'un
mutant spectral (`STRETCH`, `SMEAR`, `FORMANT`) est actif, même sur
une table d'un cycle. Au lieu de lire les copies, l'opérateur fabrique
son propre cycle :

1. Pour chaque harmonique, l'amplitude est prise sur la droite entre les
   deux cycles voisins. La phase est tenue en vecteur de longueur 1 ;
   les deux vecteurs sont mêlés en ligne droite puis ramenés à la
   longueur 1, ce qui fait tourner la phase par le plus court chemin.
   Si les deux phases sont opposées, celle du cycle le plus proche est
   gardée.
2. Les mutants spectraux passent sur ce spectre, dans l'ordre
   `proc1` puis `proc2` (« Implémentation : mutants »).
3. Une transformée inverse rend le cycle, limité aux harmoniques de la
   copie de la note.
4. Le nouveau cycle remplace l'ancien par un fondu d'un bloc (1,33 ms).

Pourquoi `MIX` se creuse et pas `SPEC` : un harmonique de niveau 1 dans
les deux cycles, de phases opposées, donne à mi-chemin
1 x 0,5 - 1 x 0,5 = 0 en `MIX`, et reste à 1 en `SPEC`.

**Taille du cycle calculé.** Quatre points par période du dernier
harmonique, entre 64 et 2 048 points. Le niveau du cycle est celui que
la note aurait en x1, quel que soit le suréchantillonnage
(`Voice::morphLevel`, slice 27.D : un niveau de plus en x2, deux en
x4) ; la transformée inverse est celle de pffft (slice 27.B) :

| Copie | Harmoniques | Points du cycle |
|---|---|---|
| 0, 1 | 1 023, 512 | 2 048 |
| 2 | 256 | 4 x 256 = 1 024 |
| 5 (la 4 en x1) | 32 | 4 x 32 = 128 |
| 6 à 10 | 16 à 1 | 64 |

Ce cycle court est lui aussi lu par une droite. Le dernier harmonique y
a k / N = 0,25 quelle que soit la note : il perd 1,8 dB et laisse une
image 21 dB sous lui (calculé). Sur un la 4 en x1, l'image de
l'harmonique 32 tombe à (128 - 32) x 440 = 42 240 Hz, repliée à
48 000 - 42 240 = 5 760 Hz. Pour une scie, où l'harmonique 32 est à
1 / 32 du fondamental (-30 dB), cette image est vers -51 dB. Le cycle
calculé est donc un peu moins propre dans l'aigu que la lecture simple
de la même table (-72 dB plus haut).

**Quand le calcul a lieu.** Seulement si la table, la copie, la
position ou la dose d'un mutant a bougé de plus de 0,0001, et
jamais pendant un fondu en cours. Une position modulée est donc relue
une fois par bloc, 750 fois par seconde.

## Tables d'usine : formules

`a(k)` est l'amplitude de l'harmonique `k`, tous en sinus.

| Table | Formule |
|---|---|
| `sine` | a(1) = 1 |
| `triangle` | k impair : 8 / (pi² k²), signe alterné |
| `saw` | 2 / (pi k) |
| `square` | k impair : 4 / (pi k) |
| `sinesaw` | la moitié de `saw`, plus 0,5 sur le fondamental |
| `skewsine` | sin(2 pi phase^1,6) |
| `harmo` | cycle `c` (1 à 64) : la scie limitée aux `c` premiers harmoniques |
| `pwm` | impulsion de largeur 0,5 - 0,47 t, t de 0 à 1 le long de la table |
| `fold` | sin(g sin(phase)), g de pi / 2 à 4 pi |
| `formant` | bosse en cloche centrée sur l'harmonique 1 + 39 t, de largeur 1 + centre / 8, fondamental tenu à 0,3 au moins, rien au-dessus de l'harmonique 128 |

## Pour le sound design

- **Basse riche qui change de couleur d'une note à l'autre en x1** :
  c'est le seuil fa dièse / sol. Jouer en x2, ou accepter.
- **`SPEC` ou `MIX`** : `SPEC` pour un balayage lent entre formes très
  différentes (liste de formes, `pwm`, `fold`), `MIX` pour une position
  secouée par un LFO au-dessus de 20 Hz, ou pour l'aigu le plus propre
  sur une position fixe.
- **Une position fixe ne coûte rien** dans les deux modes ; le prix du
  `SPEC` vient du mouvement.
- **Tables de fichier** : le continu est retiré à la lecture, inutile de
  le corriger avant. Le niveau n'est pas retouché : une table faible
  reste faible.
- **`harmo` est un filtre idéal** : passe-bas à pente infinie dont la
  coupure monte d'un harmonique par cycle, sans résonance. Un vrai
  filtre derrière ajoute la bosse.

## Limites et pistes

- Image à -21 dB sous le dernier harmonique en cycle calculé : passer à
  8 points par période la ramènerait à -34 dB pour une transformée deux
  fois plus longue. Non arbitré, à mesurer avant.
- Pas de fondu entre deux copies en lecture simple.
- Phase mêlée en ligne droite puis ramenée à 1 : la rotation n'est pas
  à vitesse constante le long du chemin (plus rapide au milieu).
- Lectures utiles : VEILLE.md, « Tables d'onde : lecture et copies ».
