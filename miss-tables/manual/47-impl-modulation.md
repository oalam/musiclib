# Implémentation : enveloppes, LFO et routes

Une enveloppe et un LFO ne sont que des nombres qui changent dans le
temps ; ce qui compte à l'oreille, c'est la forme exacte de ce
changement et sa finesse. Une chute en ligne droite et une chute en
courbe ne donnent pas la même percussion ; un réglage mis à jour
750 fois par seconde suffit pour un filtre, pas pour un vibrato très
rapide. Cette note donne ces formes et ces finesses, réglage par
réglage.

Les courbes exactes des enveloppes, la vitesse des LFO, la finesse de
chaque destination. L'usage est dans « Modulation », le déroulé d'un
bloc dans « Comprendre le moteur ».

## Où dans le code

| Fichier | Rôle |
|---|---|
| `engine/Envelope.h` | l'enveloppe ADSR, une seule classe pour les 8 enveloppes d'une voix |
| `engine/Mod.h` | la liste des sources, la route |
| `engine/Params.h` | vitesse des LFO (`lfo::hertz`), fondu, constantes de l'accent |
| `engine/Voice.cpp` (`modulate`, `update`) | avance des sources, application des routes |

## L'enveloppe

- **Attaque** : droite de 0 à 1, en `attack` secondes.
- **Chute** : à chaque échantillon, l'écart au niveau de tenue est
  multiplié par un nombre fixe, choisi pour qu'il reste 1 % de l'écart
  au bout de `decay` secondes (exp(-4,6) = 0,01).
- **Relâchement** : même courbe vers zéro, depuis la valeur du moment.
  L'enveloppe s'arrête sous 0,0001.

Repères, pour une chute ou un relâchement réglé à `T` secondes :

| Moment | Écart restant |
|---|---|
| T x 0,15 | la moitié (-6 dB) |
| T x 0,5 | 10 % (-20 dB) |
| T | 1 % (-40 dB) |
| T x 2 | 0,01 % (-80 dB) : arrêt |

- **Une voix reste donc occupée 2 x `amp.release`** après le
  relâchement d'une note tenue à plein niveau (ln(10 000) / 4,6 = 2).
  Avec un relâchement de 1 s et des notes rapides, les 16 voix se
  remplissent vite.
- **La chute perçue est plus courte que le réglage** : à la moitié du
  temps affiché, il ne reste que 10 %.
- **Relâcher pendant l'attaque** part de la valeur atteinte, sans saut.
- **Une note qui reprend une voix encore sonnante** (voix volée, note
  suivante en `MONO` sans silence) ne remet pas ses enveloppes à zéro :
  l'attaque repart du niveau du moment, sans quoi la reprise claque.
  Sur une voix au repos, elle part de 0.

Les enveloppes d'opérateur et d'ampli avancent à chaque échantillon.
Les trois enveloppes libres avancent aussi à chaque échantillon mais
ne sont lues qu'une fois par bloc.

## Le LFO

Vitesse : speed x mult / 128 x tempo / 240, en Hz. `mult` vaut 1, 2,
4 ... 2 048 ; les valeurs `FIX` comptent à 120 BPM.

| Réglage | Calcul | Résultat |
|---|---|---|
| speed 32, `BPM4`, 160 BPM | 32 x 4 / 128 x 160 / 240 | 0,67 Hz : un cycle par mesure |
| speed 16, `BPM16`, 160 BPM | 16 x 16 / 128 x 160 / 240 | 1,33 Hz : un cycle par blanche |
| speed 37, `FIX2K` | 37 x 2 048 / 128 x 0,5 | 296 Hz |

Règle : speed x mult = 128 donne un cycle par mesure de 4 temps, 256
deux cycles, 64 un cycle pour deux mesures. C'est la convention des
machines Elektron.

- **Formes.** `triangle` part de 0 en montant ; `ramp` monte de -1 à
  1, `saw` descend ; `random` tire une nouvelle valeur à chaque tour.
- **Aléatoire par voix.** Chaque voix a son tirage, relancé à la note
  avec l'âge de la voix : deux notes d'un accord n'ont pas les mêmes
  valeurs, deux rendus du même patch si.
- **Fondu** : durée = fade² x 10 s. À 0,3 : 0,9 s ; à 1 : 10 s.
- **Un LFO est par voix**, même en mode `FRE` : il continue d'où il
  était sur cette voix, pas en phase avec les autres voix.
- **Les sources avancent avec les valeurs du bloc précédent** : un LFO
  qui règle la vitesse d'un autre agit avec 1,33 ms de retard.

## Les routes

```
  valeur = valeur du patch + profondeur x source x plage      (réglage ordinaire)
  valeur = valeur du patch x (max / min)^(profondeur x source) (réglage en Hz)
```

- Chaque route est bornée à la plage du réglage dès qu'elle est
  appliquée : deux routes de sens opposés dont la première sature ne
  se compensent pas exactement.
- Deux tours : les routes vers une profondeur de route d'abord, les
  autres ensuite.
- `key` vaut (note - 60) / 48, borné à ±1 : une octave = 0,25.
- La vélocité règle le gain en ligne droite : vélocité 64 = 64 / 127 =
  0,5, soit -6 dB. Pas de courbe.

## Finesse de chaque destination

Tout est calculé 750 fois par seconde (une fois par bloc de 1,33 ms,
en x1 comme en x2). Ce qui se passe entre deux valeurs dépend de la
destination :

| Destination | Entre deux blocs |
|---|---|
| niveaux, panoramiques, part vers le filtre 2, gain d'ampli | glissent en ligne droite |
| matrice (cases et sorties) | glisse en ligne droite |
| dose d'un mutant par échantillon | glisse en ligne droite |
| cutoff, résonance, morph des filtres | les coefficients glissent |
| position de table en `MIX` | saute, sauf LFO rapide |
| position en `SPEC`, dose d'un mutant spectral | fondu d'un bloc entre deux cycles |
| hauteur (`voice.pitch`, `opN.ratio`, `opN.detune`, `opN.pitch`, glissement) | saute, sauf LFO rapide |
| réglages de la source et du résonateur | repris par le modèle, à sa façon |

**La hauteur saute.** Une enveloppe qui fait tomber la note d'une
octave en 50 ms donne 50 / 1,33 = 37 marches de 1 200 / 37 = 32
centièmes. Inaudible sur une chute rapide, perceptible comme un léger
grain sur un glissando lent et ample dans l'aigu.

**LFO rapide.** Un LFO à 20 Hz ou plus, routé vers la hauteur, un
niveau, le gain d'ampli ou la position, est tracé échantillon par
échantillon, et la route appliquée à chaque échantillon. Pour la
hauteur, la copie de table lue est celle de la note la plus haute
atteinte dans le bloc. En `SPEC`, la position n'est relue qu'au début
du bloc, même avec un LFO rapide.

## L'accent

Décidé à la note : vélocité au-dessus du seuil. Il ajoute
2 dB x `accent.amount` au gain, ouvre les deux filtres de
24 demi-tons x `amount` x enveloppe 1, et raccourcit la chute de
l'enveloppe 1 de 75 % x `amount`.

## Pour le sound design

- **Régler une chute au double de la durée voulue à l'oreille** : la
  courbe a déjà perdu 20 dB à mi-temps.
- **Libérer des voix** : `amp.release` court, la queue venant du
  résonateur (qui survit à la voix).
- **Chute de hauteur d'un kick** : route d'une enveloppe libre vers
  `voice.pitch`, marches de 1,33 ms. Pour une chute sans marches : un
  LFO `saw` en mode `ONE` à 20 Hz ou plus (une rampe de 50 ms au plus),
  suivi à l'échantillon.
- **Vibrato d'accord vivant** : LFO par voix en `FRE`, chaque note a sa
  phase. Pour un vibrato commun, `TRG` avec la même phase de départ et
  des notes plaquées ensemble.
- **Trémolo rythmique** : speed x mult = 128 x le nombre de cycles par
  mesure.

## Limites et pistes

- Hauteur par marches d'un bloc : la faire glisser comme les niveaux
  demanderait un calcul de pas par échantillon.
- Pas de LFO commun à toutes les voix.
- Règle « 128 = une mesure » : confirmée par des sources de la
  communauté Elektron, table du manuel non relue (VEILLE.md,
  « Modulation »).
