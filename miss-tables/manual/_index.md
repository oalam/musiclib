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

| Bloc               | Note                    | Contenu                                                                                 |
| ------------------ | ----------------------- | --------------------------------------------------------------------------------------- |
| Mode d'emploi      | [[01-introduction]]     | plan du manuel, conventions                                                             |
|                    | [[02-vue-ensemble]]     | architecture, trajet du son, inspirations, possibilités                                 |
|                    | [[03-prise-en-main]]    | rendre un patch en fichier son                                                          |
|                    | [[04-app-mac]]          | jouer le synthé sur le Mac                                                              |
|                    | [[05-sequenceur]]       | séquenceur de l'app : pas, conditions, retrig, verrous, pages `TRIG`, fichier par pattern |
| Modules            | [[10-voix-jeu]]         | 16 voix, jeu à une voix, glissement, accent                                             |
|                    | [[11-operateurs]]       | hauteur, niveau, enveloppe d'un opérateur                                               |
|                    | [[12-tables]]           | tables d'onde, morphing, liste de formes                                                |
|                    | [[13-mutants]]          | mutants                                                                 |
|                    | [[14-matrice]]          | matrice, liste de matrices, position                                                    |
|                    | [[15-source]]           | source Plaits                                                                           |
|                    | [[15b-machines]]        | machines `SWARMER` et `FM DRUM` : pages, cases, repères chiffrés, recettes               |
|                    | [[16-filtres]]          | filtres                                                                                 |
|                    | [[17-resonateur]]       | résonateur                                                                              |
|                    | [[18-ampli]]            | enveloppe et niveau de la voix                                                          |
|                    | [[18b-effets]]          | effets de la partie : 8 cases, `CLIP`, `EQ`, plafond de sortie                                   |
|                    | [[18c-bus]]             | bus commun : delay, réverbe, envois `DLY` et `REV`                                      |
|                    | [[19-modulation]]       | routes, enveloppes, LFO, macros                                                         |
| Fichiers et outils | [[20-patch]]            | écrire un patch                                                                         |
|                    | [[21-charge]]           | mesurer la charge                                                                       |
| Annexes            | [[30-ecoute]]           | quoi écouter                                                                            |
|                    | [[31-etat]]             | état d'avancement, slice par slice                                                      |
|                    | (fabriquée)             | table des paramètres, réunie par `assemble.sh`                                          |
| Référence          | [[40-moteur]]           | comprendre le moteur, étage par étage                                                   |
|                    | [[41-impl-tables]]      | implémentation : copies par octave, lecture, cycle calculé, formules des tables d'usine |
|                    | [[42-impl-mutants]]      | implémentation : formules des sept mutants, ordre réel                              |
|                    | [[43-impl-matrice]]     | implémentation : cases de phase, d'anneau et de sync, réinjection                       |
|                    | [[44-impl-source]]      | implémentation : branchement des modèles de Plaits                                      |
|                    | [[45-impl-filtres]]     | implémentation : cutoff entendu, drive, les 28 types un par un                          |
|                    | [[46-impl-resonateur]]  | implémentation : modèles de Rings, pont de cadence                                      |
|                    | [[47-impl-modulation]]  | implémentation : courbes d'enveloppe, vitesse des LFO, finesse par destination          |
|                    | [[48-impl-cadences]]    | implémentation : qui tourne à quelle cadence, retour à 48 kHz                           |
|                    | [[49-impl-effets]]      | implémentation : formules des effets de la partie, bus, plafond                              |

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

- un schéma est un fichier SVG dans `manual/img/`, préfixé du numéro
  de sa note, appelé par `![légende](img/NN-nom.svg)` ; `assemble.sh`
  copie le dossier à côté du manuel assemblé ;
- une image de vignette (`NN-icone-<nom>.svg`) n'est jamais dessinée à la
  main : elle a sa ligne dans `manual/img/icones.txt` (fichier, patch,
  réglage ou `page:<MODULE>`, valeurs forcées) et `manual/icones.sh` la
  refait avec le code de dessin des écrans ;
- elle commence par un paragraphe d'introduction qui situe le sujet
  dans le trajet du son et l'explique sans prérequis, avant tout
  exemple ou réglage ;
- un seul titre de niveau 1, celui de la note, sans numéro de slice ;
- un renvoi vers une autre note se fait par son titre entre guillemets ;
- une note de module finit par `## Réglages`, une table à quatre colonnes
  (nom, rôle, plage, défaut) ;
- une slice qui livre un réglage l'ajoute à la fiche de son module et à
  [[31-etat]] ;
- une note d'implémentation (41 et suivantes) n'a pas de fiche
  « Réglages » : elle dit où est le code, ce qu'il calcule avec les
  formules, ce que cela change pour le sound design, puis les limites.
  Un chiffre « calculé » sort d'une formule, pas d'une mesure. Une
  slice qui change un calcul met à jour la note du composant ; les
  références externes vont dans VEILLE.md.
