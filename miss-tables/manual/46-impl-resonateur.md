# Implémentation : résonateur

Il y a deux grandes façons d'imiter un objet qui vibre. La première le
décrit par ses modes : une cloche sonne à telles fréquences, chacune
avec sa durée, et l'on aligne autant de petits filtres accordés. La
seconde imite la vibration elle-même : une corde est un écho très
court, bouclé sur lui-même, dont la longueur donne la note. Rings, le
module dont viennent ces modèles, propose les deux. Les brancher
derrière chaque voix pose surtout une question de cadence et de niveau.

Ce que calculent les modèles repris de Rings et comment ils sont
branchés derrière les filtres. L'usage est dans « Résonateur ».

## Où dans le code

| Fichier | Rôle |
|---|---|
| `engine/Resonator.h`, `.cpp` | un résonateur par voix : entrée, mélange, queue après la note |
| `engine/blocks/Resonators.cpp` | les modèles, le pont de cadence, seul fichier qui inclut le code de Rings |
| `third_party/mutable/rings/` | le code de Rings, copié sans modification (licence MIT) |

## Le trajet d'un bloc

1. Entrée : la sortie filtrée de la voix, après l'ampli, ramenée en
   mono (demi-somme gauche et droite).
2. Le modèle rend deux sorties.
3. Mélange : direct x (1 - mix) + résonné x 1,5 x mix. Le mélange
   glisse sur le bloc. Avant le mélange, le son résonné de chaque voix
   passe par un écrêtage doux (`Resonators::softClip`) : tel quel, au
   bit près, sous le plein niveau (1,0) ; au-dessus, il s'arrondit en
   tangente hyperbolique vers un plafond de 2,0 (+6 dB), jamais
   atteint. Exemple : une crête de 13 sort à 2,0, une crête de 1,5 à
   1,46 (1 + tanh(0,5) = 1,462).
4. Quand la voix est libérée, son résonateur continue sur du silence
   jusqu'à ce que sa crête passe sous 0,0001 (-80 dB) sur un bloc.

La classe `Part` de Rings (polyphonie, pinceur interne, limiteur de
sortie) n'est pas reprise. Sans rien, un son tenu avec `damping` haut
monte de 10 à 20 dB au-dessus du plein niveau : l'écrêtage doux du
point 3 le borne.

## `MODAL`

64 passe-bandes à état variable en parallèle, calculés à la cadence du
moteur.

- **Fréquences.** Le mode `i` est à i x note x un facteur d'étirement.
  Le facteur part de 1 et reçoit à chaque mode un pas tiré de
  `structure` : nul vers 0,25 (partiels harmoniques, corde), positif
  au-dessus (partiels de plus en plus écartés : barre, plaque, cloche),
  négatif en dessous (resserrés). Le pas s'use de mode en mode (x 0,98
  ou x 0,93).
- **Durées.** Le Q du mode vaut 1 + fréquence x q. Le `q` de départ est
  500 x une courbe de 4 décades réglée par `damping`. Un Q
  proportionnel à la fréquence donne la même durée à tous les modes.
- **Brillance.** D'un mode au suivant, `q` est multiplié par une perte
  tirée de `brightness` (b x (2 - b) x 0,85 + 0,15) : 1 à fond, tous
  les modes durent autant ; 0,15 à zéro, le mode 2 dure 15 % du
  premier, le 3 encore moins. `brightness` règle donc la durée de
  l'aigu, pas son niveau de départ.
- **Position.** Le niveau du mode `i` suit un cosinus de i x position :
  comme sur une corde, frapper à un endroit éteint les modes qui y ont
  un nœud.
- **Stéréo.** Modes impairs à gauche, pairs à droite.
- **Modes gardés.** Un mode au-dessus de 0,49 x la cadence est ignoré.
  Sur un la 4 harmonique en x1 : 0,49 x 48 000 / 440 = 53 modes ; en x2
  les 64 tiennent.

**Dépendance à la cadence (lu dans le code, non mesuré).** Les
fréquences du modèle sont comptées en fraction de la cadence du moteur.
En x2, la même note vaut une fraction deux fois plus petite, donc un Q
environ deux fois plus bas : la résonance devrait durer à peu près
moitié moins qu'en x1, et moitié encore en x4. À vérifier à l'écoute
sur `corde` en `--os 1` et `--os 2` ; si c'est confirmé, régler
`damping` à l'oreille dans la cadence de jeu.

## `STRING`

Une corde à retard (Karplus-Strong étendu) : une ligne à retard d'une
période, bouclée à travers des filtres. Elle tourne toujours à 48 kHz,
derrière le pont de cadence.

**Avant la corde** (repris de `part.cc`) : gain de 1 / racine(2) =
0,71, passe-bas réglé par `brightness`, continu coupé.

| `brightness` | Coupure du passe-bas d'entrée |
|---|---|
| 0 | 0,4 x 48 000 / 512 = 37 Hz |
| 0,5 | 0,4 x 48 000 x 2^(-2,25) = 4 000 Hz |
| 0,75 | 0,4 x 48 000 x 2^(-0,56) = 13 000 Hz |
| 1 | 19 200 Hz |

`brightness` filtre donc d'abord ce qui excite la corde : bas, même une
impulsion riche ne donne qu'un son sourd.

**Dans la boucle** :

- **Durée.** `damping` passe par d x (2 - d), puis :
  durée = 0,07 s x 2^(8 x cette valeur).

| `damping` | d x (2 - d) | Durée (à -60 dB) |
|---|---|---|
| 0 | 0 | 0,07 s |
| 0,3 | 0,51 | 0,07 x 2^4,1 = 1,2 s |
| 0,6 | 0,84 | 0,07 x 2^6,7 = 7,4 s |
| 0,9 | 0,99 | 17 s |
| 0,95 à 1 | | fondu vers une corde qui ne s'éteint pas |

- **Perte d'aigu.** Deux passe-bas dans la boucle, réglés par `damping`
  et `brightness` : l'aigu s'éteint plus vite que le grave, comme sur
  une vraie corde.
- **`structure`.** Entre 0,24 et 0,26 : corde idéale. Au-dessus : un
  passe-tout dans la boucle écarte les partiels (corde raide, piano) ;
  au-delà des trois quarts de cette course, un bruit module en plus la
  longueur. En dessous : chevalet courbe, la corde bute et grésille
  (sitar), d'autant plus qu'elle est excitée fort.
- **`position`.** Le micro : la sortie de droite est prise à cet
  endroit de la ligne, ce qui creuse un peigne dans les partiels.
- **Stéréo.** Corde à gauche, micro à droite.

## `SYMPA` et `SYMPA Q`

Huit cordes du même modèle, sans dispersion, toutes excitées par le
même signal.

- Gain d'entrée : 1 / racine(2 x 8) = 0,25. Sortie multipliée par 0,55.
- Durées étagées : la corde `i` (0 à 7) a un amortissement de
  damping + i / 8 x (0,95 - damping). Avec `damping` à 0,3 : 0,3, 0,38,
  0,46 ... 0,87. Les dernières cordes sonnent bien plus longtemps que
  la première.
- `SYMPA` : la première corde reste sur la note ; les autres montent le
  long d'une échelle d'octaves et de quintes justes (-12, -7, 0, +7,
  +12, +19, +24 demi-tons) avec `structure` ; trois cordes sont
  doublées à 0,7 à 1,3 centième.
- `SYMPA Q` : `structure` choisit un des 11 accords de la table de
  Bryan Noll, par pas de 0,1. Chaque accord commence par l'octave
  grave (-12).

## `FM`

Un oscillateur FM à deux opérateurs (`rings/dsp/fm_voice.cc`), à la
hauteur de la note, derrière le pont de cadence. Le son de la voix ne
le traverse pas.

- **Suiveur** (`rings/dsp/follower.h`) : il tire du son entrant un
  niveau et une brillance, d'après trois bandes (sous 160 Hz, de 160 à
  1 600 Hz, au-dessus). Le niveau règle celui de l'oscillateur, la
  brillance sa quantité de modulation.
- **Gain d'entrée de 4**, borné à 1 : le suiveur de Rings attend un son
  proche de la pleine échelle, une voix lui arrive vers 0,15.
- **`structure`** : écart du modulateur à la porteuse, de -12 à
  +36 demi-tons, avec des paliers sur les rapports simples.
- **`brightness`** : mis au carré. Sous 0,71 il ne règle que la
  modulation apportée par l'attaque, qui retombe en une demi-seconde ;
  au-dessus il ajoute une modulation qui tient.
- **`damping`** : durée 0,1 x 2^(0,9 x 8 x `damping`) s, soit 0,1 s à
  0, 2,0 s à 0,6, 14,7 s à 1. La course s'arrête avant l'oscillateur
  tenu de Rings.
- **`position`** : réinjection, nulle à 0,5 ; en dessous sur la
  fréquence du modulateur, au-dessus sur sa phase.
- **Sortie** : à gauche la porteuse plus le demi-modulateur, à droite
  la porteuse moins le demi-modulateur. En mono il reste la porteuse.
  Niveau multiplié par 0,5.

## `STRING REV`

La corde de `STRING`, puis la réverbe de Rings
(`rings/dsp/fx/reverb.h`), une par voix, dans la classe
`StringReverbResonator` de `engine/blocks/Resonators.cpp`.

- **La réverbe** : topologie de Griesinger décrite par Dattorro.
  Quatre passe-tout en série diffusent l'entrée (150, 214, 319 et
  527 échantillons), puis une boucle de deux branches, chacune faite
  de deux passe-tout et d'un retard (4 501 et 6 312 échantillons, soit
  94 et 132 ms à 48 kHz), avec un passe-bas par branche. Deux
  oscillateurs lents (0,5 et 0,3 Hz) font varier la lecture des deux
  retards de 40 à 50 échantillons : léger chorus dans la queue.
- **Mémoire en 16 bits** : 32 768 échantillons de 2 octets par voix,
  64 Ko. Ce qui tourne dans la réverbe est borné à la pleine échelle.
- **Réglages** (d'après `rings/dsp/part.cc`) : gain de boucle
  0,35 + 0,63 x `damping` (0,98 au plus) ; coefficient du passe-bas
  0,3 + 0,6 x `brightness` ; diffusion 0,625 ; gain d'entrée 0,2.
- **Corde** : son `damping` vaut min(d x (2 - d), 0,9). À 0,3 la corde
  reçoit 0,51, à 0,6 elle reçoit 0,84, à partir de 0,68 elle reste à
  0,9. Rings ne plafonne pas : la corde y entre dans sa zone de
  maintien vers 0,8 et ne s'éteint plus à 1.
- **Part de réverbe** : 0,3 + 0,3 x `damping` (Rings : 0,1 + 0,5 x
  `damping`).
- **Image** : la corde et son micro entrent à parts égales des deux
  côtés (Rings les croise selon `position`). Après la réverbe, gauche =
  direct + réverbe gauche, droite = direct - réverbe droite (Rings
  inverse tout le côté droit, direct compris). Sur le patch
  `corde-reverbe` : corrélation gauche / droite -0,05, somme en mono à
  -3,2 dB ; -0,70 et -8,2 dB avec l'inversion de Rings.
- **Niveau** multiplié par 1,8.

## Le pont de cadence

Pour `STRING`, `SYMPA`, `SYMPA Q`, `FM` et `STRING REV` en x2 ou x4 : l'entrée descend à
48 kHz par le filtre de sortie du moteur, le modèle tourne, ses deux
sorties remontent par le même filtre. Durée et timbre ne dépendent
plus de la cadence. Prix :

- le son résonné arrive 31 + 31 = 62 échantillons de 96 kHz après le
  direct en x2, soit 0,65 ms (0,66 ms en x4) ; aucun retard en x1 ;
- le pont coûte plus que la corde elle-même (« Mesurer la charge »).

## Pour le sound design

- **L'excitation fait le timbre** : impulsion courte = pincé ou
  frappé ; bruit bref = archet ou souffle ; son tenu = le résonateur
  devient un filtre à peignes accordé.
- **Deux « brillances » sur `STRING`** : `brightness` règle l'entrée et
  la perte dans la boucle. Pour une attaque brillante qui s'éteint
  sourde : `brightness` haut, `damping` moyen.
- **`MODAL` pour l'inharmonique, `STRING` pour le juste** : seul
  `MODAL` fait les cloches et les plaques ; `STRING` garde des partiels
  presque harmoniques sur toute sa course utile.
- **`resonator.pitch`** désaccorde le corps par rapport à la note : à
  +7 ou +12, un son tenu fait chanter une quinte ou une octave.
- **Sitar** : `structure` sous 0,24 et excitation forte (chute d'ampli
  courte, niveau haut).
- **`mix` entre 0,3 et 0,6 avec le pont** : le direct précède le
  résonné de 0,65 ms en x2, sans effet audible sur un son frappé.

## Limites et pistes

- Durée du `MODAL` liée à la cadence (à confirmer, voir plus haut).
- Écrêtage doux par voix, pas de limiteur : sur un son tenu, le niveau reste 10 à 15 dB au-dessus de celui d'un patch calme ; à surveiller.
- Pas de bascule lissée entre deux accords de `SYMPA Q`.
- Lectures : VEILLE.md, « Plaits et Rings ».
