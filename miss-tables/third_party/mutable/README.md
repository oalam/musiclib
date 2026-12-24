# Code repris de Mutable Instruments

Fichiers copiés tels quels, sans modification, pour le résonateur modal,
la corde, la voix FM et la réverbe de Rings (SPEC.md, slices 6.D, 6.H.1, 6.H.3 et 6.H.4) et 17 moteurs de Plaits (slices 6.E et 6.G). Licence MIT, auteur Emilie Gillet ; chaque
fichier garde son en-tête de licence.

| Dossier | Dépôt | Commit |
|---|---|---|
| `rings/`, `plaits/` | https://github.com/pichenettes/eurorack | f4cfa7697095a28d292bff758beb51deb49b5a86 |
| `stmlib/` | https://github.com/pichenettes/stmlib | d18def816c51d1da0c108236928b2bbd25c17481 |

Seuls les fichiers dont `rings/dsp/resonator.cc`, `rings/dsp/string.cc`, `rings/dsp/fm_voice.cc`, `rings/dsp/fx/reverb.h` et les moteurs repris
de `plaits/dsp/engine/` ont besoin sont présents. Le moteur ne les inclut
que depuis `engine/blocks/Resonators.cpp` et `engine/blocks/Sources.cpp`.
