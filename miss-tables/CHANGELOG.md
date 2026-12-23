# Changelog — miss-tables

Format [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/). La version
suit `CMakeLists.txt` : mineure par slice, patch pour un correctif. Chaque
entrée balise sa slice de SPEC.md entre crochets.

## [0.1.0] - 2026-12-23

### Ajouté

- [1.A] Moteur hors ligne : une partie, réservoir de 16 voix, 4 opérateurs
  à table par voix, matrice 4 x 4 en modulation de phase calculée
  échantillon par échantillon (cycles et réinjection admis), enveloppe de
  niveau par opérateur et enveloppe d'ampli.
- [1.A] Tables d'onde gardées en spectre, lues dans des copies limitées en
  bande (une par octave). Six tables d'usine : `sine`, `triangle`, `saw`,
  `square`, `sinesaw`, `skewsine`.
- [1.A] Liste de 8 emplacements de matrice, position de 1.0 à 8.0,
  emplacements vides sautés, changement de type par passage par zéro.
  Préréglages `PARA`, `STACK`, `STACK FB`, `2 X 2`, `3 > 1`, `2 > 1 + 1`.
- [1.A] Paramètres déclarés par nom (46 paramètres) et patch JSON
  (`patches/para.json`, `stack.json`, `glide.json`), erreurs levées en
  `PatchError`.
- [1.A] Suréchantillonnage x1, x2 ou x4 du bloc opérateurs + matrice.
- [1.A] `miss-tables-bench` (banc de charge) et `miss-tables-render`
  (rendu WAV d'un patch).
- [1.A] MANUEL.md, première partie.

### Limites connues

- Les cases de type sync et anneau sont lues dans les patchs mais muettes ;
  `RING` et `HYDRA` ne sont pas dans les préréglages.
- Le plancher de 4 voix par partie n'a pas d'objet avec une seule partie.
- La phase des opérateurs repart de zéro à chaque note (réglage à venir).
- Rien n'a été écouté : les profondeurs d'usine (0,5 ; réinjection 0,4),
  l'indice de modulation maximal (2 cycles) et la marge de sortie (0,25)
  sont posés sans écoute.
