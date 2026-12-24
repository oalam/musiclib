# Manuel de miss-tables

Mode d'emploi et référence du synthétiseur miss-tables. Ce manuel décrit
ce qui marche aujourd'hui, pas ce qui est prévu (voir SPEC.md pour la
cible).

## Notes

Une note par thème. Le fichier final se fabrique en mettant les notes bout
à bout dans l'ordre de leur numéro. La forme suit celle des manuels ASM
(Hydrasynth) et Elektron (Digitakt, Digitone) : un chapitre par module
dans l'ordre du trajet du son, une fiche de réglages par module, des
conventions d'écriture en tête, des listes en annexe.

| Bloc | Note | Contenu |
|---|---|---|
| Mode d'emploi | [[01-introduction]] | plan du manuel, conventions |
| | [[02-vue-ensemble]] | architecture, trajet du son, inspirations, possibilités |
| | [[03-prise-en-main]] | rendre un patch en fichier son |
| | [[04-app-mac]] | jouer le synthé sur le Mac |
| Modules | [[10-voix-jeu]] | 16 voix, jeu à une voix, glissement, accent |
| | [[11-operateurs]] | hauteur, niveau, enveloppe d'un opérateur |
| | [[12-tables]] | tables d'onde, morphing, liste de formes |
| | [[13-traitements]] | traitements d'opérateur |
| | [[14-matrice]] | matrice, liste de matrices, position |
| | [[15-source]] | source Plaits |
| | [[16-filtres]] | filtres |
| | [[17-resonateur]] | résonateur |
| | [[18-ampli]] | enveloppe et niveau de la voix |
| | [[19-modulation]] | routes, enveloppes, LFO, macros |
| Fichiers et outils | [[20-patch]] | écrire un patch |
| | [[21-charge]] | mesurer la charge |
| Annexes | [[30-ecoute]] | quoi écouter |
| | [[31-etat]] | état d'avancement, slice par slice |
| | (fabriquée) | table des paramètres, réunie par `assemble.sh` |
| Référence | [[40-moteur]] | comprendre le moteur ; les notes d'implémentation par composant suivront ici (41 et suivantes) |

## Fabriquer le fichier final

```bash
miss-tables/manual/assemble.sh            # écrit ~/.cache/miss-tables/MANUEL.md
miss-tables/manual/assemble.sh sortie.md  # ou le fichier donné
```

Le script prend le titre et l'introduction de cette note (tout ce qui
précède « Notes »), puis les notes numérotées dans l'ordre, en descendant
leurs titres d'un niveau.

Il termine par l'annexe « Table des paramètres » : toutes les lignes des
fiches « Réglages » des notes, dans l'ordre. Une valeur de plage ou de
défaut ne s'écrit donc qu'à un endroit, la fiche de son module.

Règles pour une note :

- un seul titre de niveau 1, celui de la note, sans numéro de slice ;
- un renvoi vers une autre note se fait par son titre entre guillemets ;
- une note de module finit par `## Réglages`, une table à quatre colonnes
  (nom, rôle, plage, défaut) ;
- une slice qui livre un réglage l'ajoute à la fiche de son module et à
  [[31-etat]].
