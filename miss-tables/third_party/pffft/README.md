# pffft

Transformée de Fourier vectorisée (SSE, NEON, repli scalaire) de Julien
Pommier, tirée de FFTPACK. Fichiers copiés tels quels, sans
modification ; chacun garde son en-tête de licence (licence FFTPACK de
l'UCAR, de type BSD : redistribution libre, mentions à conserver, pas
d'usage des noms pour la promotion).

| Fichiers | Dépôt | Commit |
|---|---|---|
| `pffft.c`, `pffft.h` | https://bitbucket.org/jpommier/pffft | 67a4a6a113179ab4ac398298f46fce8dd60498dc |

Le moteur ne l'inclut que depuis `engine/Wavetable.cpp`, pour la
transformée inverse réelle du calcul de cycle (SPEC.md, slice 27.B).
