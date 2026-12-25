# Implémentation : source Plaits

Plaits est un module de synthé modulaire dont le concepteur a publié le
programme. Le reprendre, c'est greffer un instrument fini dans un
autre : il a été écrit pour tourner seul, à sa cadence, avec ses prises
d'entrée et de sortie. Il faut donc un adaptateur entre lui et la voix,
et c'est dans cet adaptateur que se logent les différences avec le
module d'origine.

Comment les modèles du module Plaits sont branchés dans une voix, et ce
qui diffère du module. L'usage est dans « Source Plaits ».

## Où dans le code

| Fichier | Rôle |
|---|---|
| `engine/Source.h`, `.cpp` | une source par voix : choix du modèle, frappe, retour à la cadence du moteur |
| `engine/blocks/Sources.cpp` | la table des 17 modèles de Plaits et des machines, seul fichier qui inclut le code de Plaits |
| `engine/blocks/Swarmer.cpp` | la machine `SWARMER` : 7 oscillateurs lus dans les tables d'usine `sine`, `triangle`, `saw`, `square` |
| `third_party/mutable/plaits/` | les moteurs de Plaits, copiés sans modification (licence MIT) |

## Ce qui est repris, ce qui ne l'est pas

Seuls les moteurs de son sont repris (`plaits/dsp/engine`,
`plaits/dsp/engine2`). La « voix » du module, qui les entoure, ne l'est
pas :

| Dans le module | Ici |
|---|---|
| porte passe-bas et enveloppe interne à la frappe | absentes : c'est l'enveloppe d'ampli et les filtres de la voix qui sculptent |
| limiteur sur les sorties de certains modèles | écrêteur doux, tanh(gain x signal) |
| modulation de fréquence et de timbre par les entrées | les routes de la voix vers `source.*` |
| deux sorties, OUT et AUX | mélangées par `source.aux` |

Gains de sortie, repris de `plaits/dsp/voice.cc` : 0,8 pour la plupart,
0,7 et 0,6 pour `GRAIN`, 0,5 pour `CHIPTUNE`, 1 pour les `FM6`.
Écrêteur doux à la place du limiteur sur `SWARM` (gain 3), `PARTICLE`
(2), `NOISE`, `STRING`, `MODAL` (1) et `SPEECH` (0,7).

## Le trajet d'un bloc

1. Le modèle est calculé à 48 kHz, quelle que soit la cadence du moteur,
   par tranches de 16 échantillons.
2. La note frappe le modèle à la première tranche, puis la porte reste
   ouverte. `CHIPTUNE` ne reçoit pas de frappe : il tient son accord.
   Le modèle reçoit aussi les 32 cases, bornées de 0 à 1, et la porte de
   la note (tenue, puis relâchée) ; les modèles de Plaits ne lisent que
   les trois premières cases et ignorent la porte.
3. Les deux sorties sont mêlées par `source.aux`. Pour une machine
   (modèle qui déclare ses cases), la case 4 est une case comme les
   autres : seule la sortie principale est entendue.
4. En x2 ou x4, le signal remonte à la cadence du moteur par une droite
   entre deux échantillons.
5. Le résultat, multiplié par `source.level` et par 0,71, s'ajoute au
   centre de l'entrée du filtre 1. Le niveau glisse sur le bloc.

**La droite de l'étape 4 adoucit l'aigu** en x2 et x4 (calculé, gain
sinc² de fréquence / 48 000) :

| Fréquence | Gain en x2 ou x4 |
|---|---|
| 5 kHz | -0,3 dB |
| 10 kHz | -1,3 dB |
| 20 kHz | -2,6 dB |

En x1 rien n'est touché. Les images que la droite laisse au-dessus de
24 kHz (vers -24 dB pour un partiel à 10 kHz) sont retirées par le
retour à 48 kHz en sortie, sauf si un filtre poussé en `drive` les a
rabattues entre-temps.

**Les `FM6`.** Ce moteur calcule ses deux voix internes une tranche sur
deux et veut des tranches entières : il est rendu par 16 échantillons
d'avance, lus ensuite à la demande. Une frappe peut donc attendre
jusqu'à 15 échantillons (0,3 ms).

## Mémoire et état

- Chaque voix porte un exemplaire de chaque modèle, créé au lancement :
  16 voix x 17 modèles x 16 384 octets de travail = 4,5 Mo.
- Changer de modèle pendant une note remet le nouveau à zéro.
- Les modèles à bruit tirent dans un générateur commun à Plaits et
  Rings (`stmlib::Random`) : le bruit d'une voix dépend de ce que les
  autres ont tiré avant elle. Deux rendus du même patch sont identiques,
  deux notes ne le sont pas.
- Une valeur non finie en sortie d'un modèle est remplacée par zéro.

## Pour le sound design

- **La source passe par les filtres et le résonateur**, pas par la
  matrice : elle ne module pas les opérateurs et n'est pas modulée par
  eux.
- **Pas d'enveloppe propre** : un `KICK` ou un `HAT` s'éteint par son
  réglage `DECAY` (`source.morph`), mais c'est `amp.*` qui ferme la
  voix. Une chute d'ampli plus courte que celle du modèle le coupe.
- **La vélocité entre comme accent du modèle** (attaque plus dure sur
  les percussions) en plus du gain d'ampli.
- **Source brillante en x2** : monter un peu le cutoff ou le
  `source.timbre` compense le -1 à -3 dB d'aigu de la remontée.
- **`SWARM` et `PARTICLE` saturent par construction** (gains 3 et 2
  dans un écrêteur doux) : baisser `source.level` ne les nettoie pas,
  c'est le réglage de densité qui le fait.
- **Modèles à accord** (`CHORD`, `CHIPTUNE`, `STRING MACHINE`) : une
  note de la voix = un accord entier. Joués en accord, ils empilent
  des accords ; préférer une note à la fois et `source.pitch` haut.

## Limites et pistes

- Remontée par une droite : un vrai filtre d'interpolation (celui du
  pont de cadence du résonateur) garderait l'aigu, pour un coût à
  mesurer.
- Les libellés des réglages par modèle sont posés d'après le manuel de
  Plaits, de mémoire (VEILLE.md, « Plaits et Rings »).
