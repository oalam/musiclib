# Manuel de miss-tables

Chaque slice livrée ajoute ici la partie qui la concerne. Ce manuel décrit
ce qui marche aujourd'hui, pas ce qui est prévu (voir SPEC.md pour la
cible).

## Notes

Une note par thème. Le fichier final se fabrique en mettant les notes bout
à bout dans l'ordre de leur numéro.

| Note | Contenu |
|---|---|
| [[01-etat]] | où on en est, premier rendu d'un patch |
| [[02-vue-ensemble]] | architecture, trajet du son, inspirations, possibilités |
| [[03-moteur]] | comprendre le moteur, de la table d'onde aux 16 voix |
| [[10-son]] | ce qu'est un son : opérateurs, voix |
| [[11-tables]] | tables d'onde, morphing, liste de formes |
| [[12-traitements]] | traitements d'opérateur |
| [[13-source]] | source Plaits |
| [[14-resonateur]] | résonateur |
| [[15-jeu]] | jeu à une voix, glissement, accent |
| [[16-matrice]] | matrice, liste de matrices, position |
| [[17-ecoute]] | quoi écouter |
| [[18-modulation]] | routes, enveloppes, LFO |
| [[19-filtres]] | filtres |
| [[20-patch]] | écrire un patch, table des paramètres |
| [[21-charge]] | mesurer la charge |
| [[22-app-mac]] | jouer le synthé sur le Mac |

## Fabriquer le fichier final

```bash
miss-tables/manual/assemble.sh            # écrit ~/.cache/miss-tables/MANUEL.md
miss-tables/manual/assemble.sh sortie.md  # ou le fichier donné
```

Le script prend le titre et l'introduction de cette note (tout ce qui
précède « Notes »), puis les notes numérotées dans l'ordre, en descendant
leurs titres d'un niveau.

Règles pour une note : un seul titre de niveau 1, celui de la note ; un
renvoi vers une autre note se fait par son titre entre guillemets, pas par
un numéro de partie.
