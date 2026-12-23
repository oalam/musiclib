# Code repris de Mutable Instruments

Fichiers copiés tels quels, sans modification, pour le résonateur modal
de Rings (SPEC.md, slice 6.D). Licence MIT, auteur Emilie Gillet ; chaque
fichier garde son en-tête de licence.

| Dossier | Dépôt | Commit |
|---|---|---|
| `rings/` | https://github.com/pichenettes/eurorack | f4cfa7697095a28d292bff758beb51deb49b5a86 |
| `stmlib/` | https://github.com/pichenettes/stmlib | d18def816c51d1da0c108236928b2bbd25c17481 |

Seuls les fichiers dont `rings/dsp/resonator.cc` a besoin sont présents.
Le moteur ne les inclut que depuis `engine/Resonator.cpp`.
