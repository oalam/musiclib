# Introduction

mr-brain fait de la Maschine MK2 un instrument de jeu branché devant la
Digitakt II. Un Raspberry Pi (ou le Mac) lit les pads, les boutons et
les encodeurs de la MK2, pilote ses LED et ses deux écrans, se cale sur
l'horloge de la DT2 et lui envoie des notes et des réglages. La DT2
reste la machine qui sonne et qui garde les patterns ; la MK2 apporte
ce qui lui manque sous les doigts : 16 pads sensibles à la pression, un
clavier dans la gamme du morceau, un arpégiateur, un séquenceur, un
compteur de phrases.

Ce manuel décrit ce qui est codé aujourd'hui. La cible est dans SPEC.md,
le pourquoi des choix dans ARBITRAGES.md.

## Comment le manuel est rangé

| Bloc | Notes | Pour quoi faire |
|---|---|---|
| Mode d'emploi | « Vue d'ensemble », « Prise en main », « Lire les écrans et les LED » | savoir qui fait quoi, entendre un premier son, comprendre ce que la MK2 affiche |
| Jouer | de « Le kit » à « Garder dans la DT2 », du plus simple au plus construit | une façon de jouer par note : ses gestes, ce qu'on voit, ce que la DT2 reçoit |
| Fichiers et outils | « Projets », « Configuration », « Le Pi », « Sans matériel », « Journal de session », « Façade de miss-track » | préparer un set, régler la machine, travailler sans la MK2 |
| Annexes | « Aide-mémoire », « État d'avancement », « Table des réglages » | retrouver un geste ou un réglage, savoir ce qui est validé |

Une note du bloc « Jouer » commence par dire à quoi sert ce dont elle
parle, donne un exemple joué sur la DT2, décrit les gestes un par un,
puis les pièges, et finit par la fiche « Réglages » quand il y en a.

## Conventions

| Écriture | Sens |
|---|---|
| PAD MODE, SHIFT, GROUP C | un bouton de la MK2, par son nom imprimé |
| `SYN 1` | un bouton renommé : son rôle n'est pas celui de sa sérigraphie (`ALL` sur la face avant) |
| pad 5 | un pad, par son numéro imprimé : 1 en bas à gauche, 16 en haut à droite |
| SHIFT + PLAY | tenir le premier, appuyer sur le second |
| PATTERN tenu, pad 3 | le premier reste enfoncé pendant tout le geste |
| appui bref | appui relâché en moins de 300 ms, sans rien tourner pendant ce temps |
| encodeur 4 | un des 8 encodeurs sous les écrans, de gauche à droite |
| encodeur maître | le gros encodeur cranté, à gauche des écrans ; il se pousse |
| bouton d'écran 2 | un des 8 boutons au-dessus des écrans, de gauche à droite |
| BROWSE ◀ ▶ | les deux flèches à côté des écrans |
| flèches de transport ◀ ▶ | les deux flèches de la rangée du bas, à côté de RESTART |
| `MPC`, `KEYS`, `ARPG` | un texte affiché par la MK2 |
| `play.quantize` | un réglage de `config/default.yaml` |
| `T03`, track 3 | une track de la DT2 ; son canal MIDI porte le même numéro |
| `B03` | un pattern de la DT2 : banque B, pattern 3 |
| « Mutes » | renvoi à une note du manuel, par son titre |
| `[TRK]`, `[FUNC]` | une touche de la DT2 |

Les notes de musique sont écrites comme sur la DT2 : en bémols, 60 = C5.

Les textes des écrans de la MK2 sont en anglais et sans accent : la
police de l'écran n'en a pas.

**Transport** désigne toujours celui de la DT2. PLAY et REC de la MK2
n'envoient ni Start ni Stop.

« Astuce » signale un usage, « Piège » une erreur facile à faire,
« Quoi vérifier » ce qu'il faut voir ou entendre pour dire que ça
marche, « À essayer » ce qui est codé mais pas encore validé sur la
machine.

Fiche « Réglages » : une ligne par réglage de `config/default.yaml`,
avec son nom, son rôle, sa plage et sa valeur de départ. On change un
réglage en éditant ce fichier sur le Mac, pas depuis la MK2
(« Configuration »).
