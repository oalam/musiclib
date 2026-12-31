# Introduction

miss-tables est un synthétiseur à tables d'onde : 16 voix, 4 opérateurs
par voix reliés par une matrice, une source Plaits, deux filtres, un
résonateur, des effets, un delay et une réverbe, deux parties qui se
partagent les voix. Ce manuel décrit ce qui marche aujourd'hui. La cible est dans
SPEC.md.

## Comment le manuel est rangé

| Bloc | Notes | Pour quoi faire |
|---|---|---|
| Mode d'emploi | « Vue d'ensemble », « Prise en main », « Jouer le synthé sur le Mac », « Le séquenceur » | savoir ce que fait le synthé, entendre un premier son, écrire des pas |
| Modules | de « Voix et jeu » à « Modulation », dans l'ordre du trajet du son | régler un son, module par module |
| Fichiers et outils | « Écrire un patch », « Mesurer la charge » | écrire un fichier de patch, mesurer |
| Annexes | « Quoi écouter », « État d'avancement », « Table des paramètres » | juger un rendu, retrouver un réglage |
| Référence | « Comprendre le moteur », puis les notes « Implémentation : ... », une par composant | comprendre comment le son est calculé, avec les formules, pour régler finement ; inutile pour jouer |

Une note de module dit ce que fait le module, donne un exemple sur un
patch livré quand il y en a un, décrit ce qu'on entend réglage par
réglage, et finit toujours par la fiche « Réglages ».

## Conventions

| Écriture | Sens |
|---|---|
| `op2.ratio` | nom d'un réglage, tel qu'il s'écrit dans un patch |
| `opN`, `filterN`, `lfoN` | `N` est le numéro de l'exemplaire : 1 à 4 pour un opérateur ou un LFO, 1 ou 2 pour un filtre, 1 à 3 pour une enveloppe libre |
| `SPEC`, `LP Ldr24` | valeur d'un réglage à choix, écrite telle quelle dans le patch |
| `OP 1`, `LFO 2` | un module, dans le texte |
| 2 > 1 | une case de la matrice : `OP 2` agit sur `OP 1` |
| patch `stack` | un patch livré, fichier `patches/essais/stack.json` |
| `--os 2` | une option des outils en ligne de commande |
| « Filtres » | renvoi à une note du manuel, par son titre |
| 0,25 et `0.25` | virgule dans le texte, point dans un patch |

Fiche « Réglages » : une ligne par réglage, avec son nom, son rôle, sa
plage et sa valeur par défaut. Un réglage absent d'un patch garde sa
valeur par défaut.

Les coûts de calcul sont mesurés sur un Mac M4 Pro, pour 16 voix, en part
d'un bloc de 64 échantillons à 48 kHz (1 333 µs).

« Astuce » signale un usage, « Quoi écouter » une question à se poser
devant un rendu.
