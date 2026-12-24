# Implémentation : effets

Cette note dit comment les effets de la partie sont calculés : d'où
vient le code, quelles formules relient une valeur de case à ce qu'on
entend, et où sont les limites. Elle sert à régler un effet en sachant
ce que fait chaque dixième de sa course ; le mode d'emploi est dans
« Effets ».

## Où est le code

- `libs/fx/` : une classe par effet, partagée avec `miss-track`
  (`Lofi`, `DjFilter`, `Kill`, `Comb`, `Chorus`, `Noise`, `Limiter`). Le
  son d'un effet est donc le même dans les deux projets.
- `engine/Effects` : `PartFx` lit les 8 cases, lisse les valeurs, range
  les effets dans l'ordre des cases et applique `GAIN`.
- `engine/blocks/Effects.cpp` : la table de la famille (nom, libellé,
  principal d'un second, neutre).
- `engine/Synth` : `PartFx` puis le limiteur, après la décimation et la
  marge de sortie (x 0,25).

## Cadences

Les effets tournent à 48 kHz quel que soit le suréchantillonnage. Le
signal est traité échantillon par échantillon ; les valeurs et les
coefficients sont refaits tous les 16 échantillons (0,33 ms). Une
valeur rejoint sa cible par un lissage de 15 ms de constante de temps.

## Formules

`a` est la valeur de la case, de 0 à 1.

| Effet | Calcul |
|---|---|
| `FILT` | état variable 12 dB, avec a la valeur absolue de la case. À gauche (passe-bas) : coupure = 20 000 x (80 / 20 000)^a Hz. À droite (passe-haut) : 20 x (8 000 / 20)^a Hz. Q = 0,707 x 4^`fx.filt.res`, soit de 0,707 à 2,83 |
| `KILL` | deux cellules en série (Butterworth 24 dB), coupure = 20 x 12,5^a Hz |
| `LOFI` | gain d'entrée = 0,01 + 24 x a^1,3, puis tangente hyperbolique. Au-delà de a = 0,5, avec c = (a - 0,5) / 0,5 : part d'écrêtage dur c, 2^(11 - 8c) paliers (12 à 4 bits), cadence de 48 kHz à 4 kHz, passe-bas avant et après |
| `COMB` | ligne à retard d'une période de la note, réinjection = 0,97 x racine de a, à travers un passe-bas à 5 kHz ; niveau de sortie = racine de (1 - réinjection²) |
| `COMB2` | note = do 2 (65,4 Hz) + cran, 37 crans |
| `CHOR` | deux voix par canal autour de 12 ms, profondeur 4 ms x a, part des voix 0,5 x a ; seul ce qui passe 150 Hz est échangé contre les voix |
| `CHOR2` | vitesse = 0,1 x 50^valeur Hz |
| `NOISE` | niveau = 0,5 x `fx.noise.level` x une rampe de -18 dB à 0 dB sur la course (formes filtrées) ; coupure de 200 Hz à 12 kHz en parts égales d'octave |
| `GAIN` | gain = 10^(12 x valeur / 20) |

Repères : `FILT` à -0,5 coupe à 1 265 Hz, à -0,8 à 241 Hz ; `KILL` à
0,5 coupe à 71 Hz ; `LOFI` à 0,35 pousse le gain d'entrée à 6,1.

## Limiteur

Gain commun aux deux canaux. À chaque échantillon : le gain remonte de
1 / (10 s x 48 000) ; si la crête multipliée par le gain dépasse 1, le
gain devient 1 / crête. Sans avance sur le signal : la crête qui
déclenche sort à 1 exactement, donc aplatie. Sous le plein niveau le
gain vaut 1 et la multiplication ne change aucun bit.

## Ce que cela change pour le sound design

- `LOFI` travaille après la marge de sortie : une voix seule à plein
  niveau entre à 0,25 environ, 16 voix peuvent entrer à plus de 1. La
  saturation dépend donc du nombre de notes tenues.
- `COMB` ne s'accorde pas sur la note jouée : c'est un résonateur fixe,
  à poser sur la tonique. Pour un peigne qui suit la note, voir les
  types `Comb +` et `Comb -` des filtres de voix.
- Le lissage de 15 ms rend un saut de valeur inaudible mais arrondit un
  geste très rapide.

## Limites

- Les valeurs sont lues dans le patch : aucune route ne les module.
- Changer `fxN.type` en cours de jeu fait glisser l'ancien effet vers
  son neutre en 15 ms ; l'effet repart de zéro quand il revient.
- Le limiteur n'a pas d'avance : il ne remplace pas un niveau bien
  réglé dans le patch.
