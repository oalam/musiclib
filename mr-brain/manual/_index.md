# Manuel de mr-brain

Mode d'emploi et référence de mr-brain : la Maschine MK2 jouée devant la
Digitakt II, sans Mac ni logiciel Native Instruments. Ce manuel décrit ce
qui est codé aujourd'hui (v0.99.0), pas ce qui est prévu (voir SPEC.md
pour la cible).

## Notes

Une note par thème. Le fichier final se fabrique en mettant les notes
bout à bout dans l'ordre de leur numéro. La forme suit celle du manuel de
miss-tables et des manuels Elektron : un bloc pour démarrer, un chapitre
par façon de jouer, une fiche de réglages par chapitre, des conventions
d'écriture en tête, des listes en annexe.

| Bloc | Note | Contenu | État |
|---|---|---|---|
| Mode d'emploi | [[01-presentation]] | plan du manuel, conventions | écrite |
| | [[02-qui-fait-quoi]] | qui fait quoi, ce que le Pi sait de la DT2, les rôles des pads, ce qui est gardé où | écrite |
| | [[03-premier-son]] | brancher, régler la DT2, lancer, premier son, pannes courantes | écrite |
| | [[04-ecrans]] | lire les deux écrans et les LED | écrite |
| Jouer | [[11-clavier]] | PAD MODE, dispositions, gammes, octave, menu | écrite |
| | [[12-velocite-pression]] | force de frappe, aftertouch | écrite |
| | [[13-tracks-encodeurs]] | track sélectionnée, pages de CC, valeurs apprises, réglage temporaire, pitch bend | écrite |
| | [[14-mutes]] | mutes de pattern, état inconnu | écrite |
| | [[15-perform]] | SOLO : plusieurs tracks sous les mêmes encodeurs | écrite |
| | [[16-banques-phrases]] | banque courante, compteur de phrases, recalages | écrite |
| | [[17-quantize-repeat]] | quantize, swing, note repeat | écrite |
| | [[18-arpege]] | mode `ARPG` : motifs, accords, progressions, renversements, presets | écrite |
| | [[19-sequenceur]] | mode `ASEQ` : prise en main, renvoi à SEQUENCEUR.md | écrite |
| | [[19b-seq]] | mode `SEQ` : pas, pages, verrous, pages `TRIG`, copies, séquences par pattern, plan d'essai | écrite |
| | [[20-boucle-gestes]] | REC : enregistrer, superposer, annuler, couper (retrait arbitré) | écrite |
| | [[21-synthe]] | le synthé miss-tables joué par les tracks MIDI 13 et 14 de la DT2 | écrite |
| | [[22-enregistrer]] | garder dans la DT2 : LIVE REC, trigs et p-locks | écrite |
| Fichiers et outils | [[30-projets]] | de la doctrine du set au fichier projet | écrite |
| | [[31-config]] | `config/default.yaml` : kit, pages, motifs, presets, couleurs | écrite |
| | [[32-pi]] | le Pi : service, mise à jour, synchro avec le Mac, extinction | écrite |
| | [[33-sans-materiel]] | fenêtre `--sim`, clock interne `--synth` | écrite |
| | [[34-journal]] | journal de session | écrite |
| | [[35-trackz]] | façade de miss-track | écrite |
| Annexes | [[40-aide-memoire]] | tous les gestes, bouton par bouton | écrite |
| | [[41-etat]] | état d'avancement, slice par slice | écrite |
| | (fabriquée) | table des réglages, réunie par `assemble.sh` | |

Toutes les notes sont écrites. L'ancien guide `docs/GUIDE.md` (arrêté à
la v0.49.0) est retiré : le manuel le remplace.

## Fabriquer le fichier final

```bash
mr-brain/manual/assemble.sh            # écrit ~/.cache/mr-brain/MANUEL.md
mr-brain/manual/assemble.sh sortie.md  # ou le fichier donné
```

Le script prend le titre et l'introduction de cette note (tout ce qui
précède « Notes »), puis les notes numérotées dans l'ordre, en
descendant leurs titres d'un niveau. Il termine par l'annexe « Table des
réglages » : toutes les lignes des fiches « Réglages » des notes, dans
l'ordre. Une plage ou une valeur de départ ne s'écrit donc qu'à un
endroit, la fiche de sa note.

## Captures

```bash
cd mr-brain && .venv/bin/python docs/screens.py   # refait manual/img/*.png
```

Une capture n'est jamais dessinée à la main : `docs/screens.py` pilote
le moteur comme les tests (gestes, horloge simulée) et assemble les deux
écrans, les LED GROUP et les 16 pads. Une capture de plus = une scène de
plus dans ce fichier, nommée `NN-nom` avec le numéro de sa note.

## Règles pour une note

- elle commence par un paragraphe d'introduction qui situe le sujet et
  l'explique sans prérequis, avant tout exemple ou réglage ;
- puis un exemple concret, joué sur la DT2 (tempo, banque, track, pads) ;
- puis les gestes, ce qu'on voit (écrans, LED), ce que reçoit la DT2,
  les pièges, et « Quoi vérifier » : ce qu'il faut entendre ou voir pour
  dire que ça marche ;
- les chiffres calculés montrent leur calcul ;
- un seul titre de niveau 1, celui de la note, sans numéro de slice ;
- un renvoi vers une autre note se fait par son titre entre guillemets ;
- une capture est un fichier de `manual/img/`, préfixé du numéro de sa
  note, appelé par `![légende](img/NN-nom.png)` ; `assemble.sh` copie le
  dossier à côté du manuel assemblé ;
- une note qui a des réglages finit par `## Réglages`, une table à
  quatre colonnes (nom dans `config/default.yaml`, rôle, plage, départ) ;
- ce qui est codé mais pas encore validé à l'essai est décrit comme le
  reste et signalé par une ligne « À essayer » ; la liste complète est
  dans [[41-etat]] ;
- la cible (non codée) n'est pas décrite ici : SPEC.md ;
- une slice qui livre un geste ou un réglage met à jour la note de son
  chapitre, la fiche « Réglages », `40-aide-memoire` et [[41-etat]].
