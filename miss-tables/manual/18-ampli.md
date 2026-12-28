# Ampli

Un son a une forme dans le temps : il arrive d'un coup ou lentement,
tient ou non, s'éteint vite ou traîne. C'est ce qui distingue un piano
d'un orgue à timbre égal. L'ampli donne cette forme à la voix, par une
enveloppe en quatre temps (attaque, chute, tenue, relâchement), et la
règle sur la force avec laquelle la note est jouée.

Dernier étage de la voix : une enveloppe règle le niveau de la voix
entière, après les filtres et avant le résonateur. C'est aussi elle qui
décide quand la voix est libre. Exemple, un son frappé qui s'éteint
seul en 0,8 s :

```json
"params": { "amp.decay": 0.8, "amp.sustain": 0.0, "amp.release": 0.3 }
```

## Trajet du signal

```
  opérateurs, source --> filtres --> x enveloppe d'ampli x vélocité x amp.level
                                 --> résonateur --> somme des voix --> x 0,25
                                 --> effets de la partie, bus --> limiteur --> sortie
```

- Le niveau de chaque opérateur et sa place dans la stéréo se règlent
  en amont (« Opérateurs »).
- Le `drive` et la résonance des filtres sont avant l'ampli : ils ne
  changent pas quand la note s'éteint par l'ampli.
- Le résonateur est après : il continue de sonner quand l'ampli s'est
  refermé.

## L'enveloppe

![Page de l'ampli du patch stack](img/18-icone-page-ampli.svg)

L'enveloppe occupe l'écran de gauche, un seul tracé pour ses quatre
encodeurs, avec `ENV` entre deux traits dessous ; les noms `ATK`,
`DEC`, `SUS`, `REL` et leurs durées reviennent dès qu'un des quatre
encodeurs tourne. Sur l'écran de droite, deux cases vides, `VOL`, puis
`LVL`, un fader dans son cadre, en dernière case : c'est la place de
tout niveau sur ces écrans.

`VOL` est le niveau du patch, en dB, de -24 à +12 (clé `level` du
patch). `LVL` règle chaque voix avant les filtres et les effets : le
monter change aussi ce qui entre dans une saturation. `VOL` agit tout
au bout de la partie, après les effets : il sert à mettre deux patchs à
égalité sans toucher à leur son.

Attaque en ligne droite, chute et relâchement en courbe qui ralentit.
Pour une chute ou un relâchement réglé à `T` secondes :

| Moment | Niveau restant |
|---|---|
| 0,15 x T | la moitié (-6 dB) |
| 0,5 x T | 10 % (-20 dB) |
| T | 1 % (-40 dB) |
| 2 x T | la voix est libérée |

| Forme | `attack` | `decay` | `sustain` | `release` |
|---|---|---|---|---|
| orgue (défaut) | 0.002 | sans effet | 1 | 0.05 |
| pincé, frappé | 0.001 | 0.3 à 2 | 0 | égal à `decay` ou plus court |
| piano | 0.001 | 2 à 4 | 0 | 0.2 |
| nappe | 0.5 à 3 | 1 | 0.7 | 1 à 3 |
| percussion sèche | 0.001 | 0.05 à 0.15 | 0 | 0.05 |
| impulsion pour le résonateur | 0.001 | 0.02 à 0.05 | 0 | 0.02 |

- **La chute s'entend plus courte que le réglage** : à mi-temps il ne
  reste que 10 %. Régler le double de la durée voulue à l'oreille.
- **Attaque à 0.001 ou 0.002** : assez courte pour claquer, assez
  longue pour ne pas cliquer. À 0, un clic est possible sur un son
  grave.
- **`sustain` à 0 avec une note courte** : c'est `release` qui finit
  le son, depuis le niveau atteint. Le mettre au niveau de `decay`
  garde la même extinction que la note soit tenue ou non.
- **L'enveloppe d'ampli est aussi une source**, `amp.env` : vers un
  cutoff, elle ferme le timbre avec le volume.

## La vélocité et le niveau

Le gain d'une voix vaut enveloppe x vélocité x `amp.level`. La
vélocité compte en ligne droite, sans courbe :

| Vélocité | Gain | En dB |
|---|---|---|
| 127 | 1 | 0 |
| 100 | 100 / 127 = 0,79 | -2,1 |
| 64 | 0,50 | -5,9 |
| 32 | 0,25 | -12 |
| 16 | 0,13 | -18 |

- **Pour un jeu moins sensible à la force**, il n'y a pas de réglage :
  jouer ou séquencer dans une plage de vélocité plus étroite.
- **Pour un timbre sensible à la force**, router `velocity` vers un
  cutoff, un niveau de modulateur ou une position de table
  (« Modulation »).
- **Une note accentuée** sort jusqu'à 2 dB plus fort (« Voix et
  jeu »).

**Marge de sortie.** Les voix sont additionnées puis multipliées par
0,25. Avec un seul porteur à crête 1 et `amp.level` à 0.8 (défaut),
une voix jouée à fond sort à 0,8 x 0,25 = 0,2 (-14 dB) ; quatre voix
en phase à 0,8 ; au-delà, le mélange peut dépasser 1. Le limiteur de
sortie le retient alors, et tout le son baisse (« Effets », « Le
limiteur de sortie ») : quatre porteurs en `PARA`, une résonance forte,
un `drive` ou un résonateur tenu demandent de baisser `amp.level`.

## L'ampli et les voix

- **Une voix est occupée jusqu'à 2 x `amp.release`** après le
  relâchement. Des relâchements longs sur un jeu dense épuisent les 16
  voix, et la plus ancienne est coupée (« Voix et jeu »).
- **Les enveloppes des opérateurs ne libèrent pas la voix** : un patch
  dont tous les porteurs se sont éteints mais dont l'ampli tient encore
  occupe une voix muette. Avec `amp.sustain` à 1, penser à un
  `amp.release` court.
- **Deux enveloppes en série sur un porteur** : la sienne et celle de
  l'ampli. Laisser l'une des deux tenue évite les extinctions à double
  pente.

## Recettes

| But | Réglages |
|---|---|
| longue résonance, peu de voix | ampli en impulsion, `resonator.damping` haut |
| trémolo | LFO vers `amp.level`, profondeur 0.2 à 0.5 ; au-dessus de 20 Hz il est suivi à l'échantillon |
| hachage calé au tempo | LFO `square` vers `amp.level`, speed x mult = 2 048 pour la double croche (patch `gate`) |
| volume sous le doigt | `pressure` vers `amp.level`, `amp.level` bas dans le patch |
| timbre et volume liés | `amp.env` vers un cutoff, profondeur 0.2 à 0.4 |

Quoi écouter : l'attaque clique-t-elle sur une note grave ; la fin de
note est-elle la même tenue ou piquée ; un accord de 4 notes jouées
fort sature-t-il ; des notes rapides se coupent-elles les unes les
autres.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `amp.attack`, `amp.decay`, `amp.sustain`, `amp.release` | enveloppe d'ampli de la voix | comme ci-dessus | 0.002, 0.2, 1, 0.05 |
| `amp.level` | niveau de la voix | 0 à 1 | 0.8 |
