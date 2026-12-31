# Lire les écrans et les LED

La MK2 a deux écrans monochromes de 256 × 64 points et une LED sous
chaque pad et chaque bouton. mr-brain s'en sert pour répondre, sans
quitter la machine des yeux, à quatre questions : où en est la DT2
(pattern, mesure, tempo), sur quoi agissent les mains (track, mode des
pads), dans quel état sont les tracks (mutes, réglages), et combien de
temps il reste avant le prochain changement (phrase, cap). Tout est
pensé pour se lire d'un coup d'œil dans le noir : peu de texte, des
positions fixes, et une règle simple pour les LED, un bouton éteint ne
fait rien.

Exemple : DT2 lancée sur D03 à 143 BPM, banque D en la# phrygien,
phrase de 32 mesures, mesure 10. À gauche : `D03`, `TR 1`,
`D-TRIBE  Bb Phrygian`, 16 cases de mutes dont un carré avance à chaque
double croche. À droite : `PHR 01`, `10 / 32`, `-7 to 16`, `KEYS`,
`143.0`. Deux LED GROUP allumées, la seconde clignote.

![Transport arrêté, pads en clavier](img/04-ecrans-arret.png)

## Le plan des deux écrans

```
écran gauche                              écran droit
[D03]  D-TRIBE  Bb Phrygian               [PHR 01] 10 / 32  -7 to 16   [KEYS]
TR 1   ■ ▣ □ ■ ■ ■ ■ ■ ■ ■ □ ■ ■ ■ ■ ·                      > D04  42' 143.0
                                          [████:████|██░░:░░░░|░░░░:░░░░|░░░░:░░░░]
LVL [██░] BR [░░░] OVER [█░░] SRR [░░░]   DEL [██░] REV [█░░] CHO [░░░] TUNE [─|─]
```

Les deux tiers du haut sont le bandeau, propre à chaque écran. Le tiers
du bas est commun : les 8 encodeurs, quatre par écran, chacun au-dessus
de son encodeur.

## Écran gauche : la DT2 et les tracks

| Où | Ce qu'on lit | Détail |
|---|---|---|
| coin haut gauche, noir sur blanc | le pattern en cours | `---` tant que la DT2 n'a annoncé aucun pattern |
| dessous | la track sélectionnée | `TR 9` ; `x2 3` en SOLO : groupe de 2 tracks dont la première est la 3 |
| en haut, à droite du pattern | la banque et sa tonalité | `D-TRIBE  Bb Phrygian` ; cède la place un instant à un message (ci-dessous) |
| bande du milieu | les 16 mutes | une case par track |

**La bande des mutes** se lit ainsi :

| Case | Sens |
|---|---|
| pleine | track ouverte |
| vide | track mutée |
| tramée | état inconnu : aucun mute vu sur ce pattern |
| soulignée | track sélectionnée |
| un point | track 16 : pas de mute depuis la MK2 |
| petit carré en inverse | la double croche en cours, transport lancé |

Un pointillé vertical sépare les quatre temps. La bande sert donc aussi
de métronome visuel : le carré parcourt les 16 cases en une mesure, soit
une case toutes les 60 / 143 / 4 = 105 ms à 143 BPM.

![Transport lancé](img/04-ecrans-jeu.png)

## Écran droit : la phrase et le mode

| Où | Ce qu'on lit | Détail |
|---|---|---|
| coin haut gauche, noir sur blanc | le numéro de phrase | `PHR 01` ; `PHR --` à l'arrêt |
| en gros | mesure / longueur de la phrase | `10 / 32` |
| à sa droite | mesures avant le prochain cap | `-7 to 16` : le cap est la mesure 16, 32 ou 64 ; la mesure en cours compte |
| dessous | le pattern suivant, ou l'octave du clavier | `> D04` quand la DT2 l'annonce ; `oct +1` |
| coin haut droit | le rôle des pads | `KEYS`, `SEQ`, `ARPG`, `ASEQ`, `SYN1` ou `SYN2` ; `MUTE`, `SELECT` ou `SOLO` tant que le bouton est tenu ; l'état de la boucle de gestes quand elle tourne |
| dessous, noir sur blanc | minutes jouées | `42'`, depuis le premier Start après le chargement du projet ; continue pendant les arrêts |
| à sa droite | le tempo | lu sur l'horloge de la DT2, lissé sur une mesure |
| barre du bas du bandeau | la phrase, une case par mesure | trait toutes les 8 mesures, pointillé toutes les 4 |

Exemple de calcul du cap : à la mesure 27 d'une phrase de 32, il reste
32 − 27 + 1 = 6 mesures, celle en cours comprise : `-6 to 32`.

**Avant un changement**, trois alertes de plus en plus fortes :

| Quand | Ce qui change |
|---|---|
| 4 dernières mesures de la phrase | la barre passe en vidéo inverse |
| dernière mesure avant un cap | la LED GROUP du bloc en cours passe à l'orange |
| 2 dernières mesures avant un cap | `-2` puis `-1` en très gros sur l'écran droit |

Détail du compteur : « Banques et phrases ».

## Le bas des écrans : les 8 encodeurs

Un nom et une jauge par encodeur, sans valeur chiffrée : la jauge suffit
pour jouer, et la DT2 affiche le chiffre.

| Jauge | Sens |
|---|---|
| pleine | valeur connue : envoyée par la MK2 ou apprise de la DT2 |
| en pointillé | valeur hors prise : dernière connue, mais la DT2 a rechargé un kit ou la session vient d'être reprise |
| depuis le centre | réglage à deux sens (`TUNE`, `ENV`, `PB`) |
| colonne inversée | encodeur touché dans la dernière seconde |
| vide, sans nom | pas de réglage à cet encodeur (track du synthé) |

`page 2/2` passe dans le bandeau gauche quand on change de page.

## Ce qui passe devant

Certaines informations remplacent un instant ce qu'il y a dessous. Par
ordre de priorité, la première qui s'applique gagne :

| Quoi | Où | Durée |
|---|---|---|
| sélection de projet, accueil, extinction | les deux écrans entiers | tant que l'écran est ouvert |
| PATTERN tenu en `ARPG` ou `ASEQ` : les réglages de l'arpège | les deux bandeaux et le bas | tant que PATTERN est tenu |
| NOTE REPEAT tenu, ou pad qui répète : les 8 divisions | les deux bandeaux, la division choisie inversée (elle se règle à l'encodeur maître) | tant que le repeat est actif |
| compte à rebours `-2`, `-1` | bandeau droit | les 2 dernières mesures avant un cap |
| annonce de banque : clé, titre, description | bandeau droit | 2 s, au changement de banque |
| alerte | à la place de la banque, bandeau gauche | tant qu'elle dure |
| frappe d'un pad | à la place de la banque | 1 s |
| dernier geste | à la place de la banque | 1,5 s |
| degrés et accord d'une progression | à la place de la banque | tant que la progression joue |

Les mutes ne sont jamais masqués par un message.

## Messages

| Message | Sens | Quoi faire |
|---|---|---|
| `no clock` | la DT2 n'envoie pas d'horloge | `CLOCK SEND`, câble USB |
| `TRANSFER OPEN?` | du trafic Elektron Transfer est vu sur le port | fermer Transfer |
| `T04 selected (DT2)` | un bouton tourné sur la DT2 a sélectionné la track 4 | rien |
| `PB: hold SHIFT` | l'encodeur du pitch bend ne joue que SHIFT tenu | tenir SHIFT |
| `page 2/2`, `page SEQ`, `page VOX`, `page TIME` | page d'encodeurs affichée | |
| `NOTES ?` | `ASEQ` ouvert sans note tenue | tenir NAVIGATE et frapper des pads |
| `SEQ: NO SYNTH` | pad frappé en `SEQ`, l'app `miss-tables` ne rend pas la page | lancer l'app |
| `SEQ CLEAR ? ERASE` | premier ERASE bref en `SEQ` | ERASE de nouveau en moins de 3 s pour vider la séquence |
| `SEQ COPY: PLAY FIRST` | DUPLICATE + PAD MODE, transport arrêté | lancer la DT2 |
| `REC: start the DT2 first` | la boucle de gestes ne s'arme que transport lancé | lancer la DT2 |
| `no loop` | SHIFT + REC sans boucle | |
| `nothing to undo`, `nothing to redo` | pile d'annulation vide | |
| `UNDO CUT T10`, `REDO pad T03` | geste annulé ou rétabli | |
| `POWER OFF: hold 2 s` | extinction du Pi en cours d'armement | relâcher pour annuler |
| `REC SESSION ON  21 GB free` | à la sélection : le journal de session est armé | |

À la frappe d'un pad du clavier, le bandeau écrit la note et son degré
sur une barre de vélocité (`Db6 minor 3rd`). En `SEQ`, il écrit le
geste fait sur la séquence (`COPY STEP 1`, `T05 LOCK REV 66`).

## Les LED des pads

Un pad au repos est allumé faiblement dans sa couleur ; frappé, il passe
en plein. Ce que disent les couleurs dépend du rôle des pads :

| Mode | Couleur d'un pad | Détail |
|---|---|---|
| `KEYS`, `ARPG` | le rôle de la note dans la gamme | tonique rouge, tierce jaune, quinte verte, autres degrés bleus ; en chromatique : tonique rouge, notes de la gamme blanches, hors gamme éteintes ; « Le clavier » |
| `SEQ` | l'état du pas | trig : couleur de la track, pleine ; trig verrouillé : éclairci vers le blanc ; vide : couleur faible ; en lecture : blanc ; hors longueur : noir ; « Le séquenceur SEQ » |
| `ASEQ` | l'état du pas | allumé : couleur de la track, pleine ; accentué : blanc ; éteint : couleur faible ; hors longueur : noir |
| `SOLO` | l'appartenance au groupe | vert vif : dans le groupe ; bleu très faible : hors groupe |
| MUTE tenu | l'état de la track | sa couleur : ouverte ; éteint : mutée ; blanc faible : inconnu |
| SELECT tenu | la track sélectionnée | elle seule est allumée |
| PATTERN tenu en `ARPG` | les presets | faible : emplacement occupé ; plein : preset courant ; éteint : vide |

## Les LED GROUP

| Transport | Ce qu'elles montrent |
|---|---|
| arrêté | la banque courante seule, en blanc |
| lancé | le compteur : 8 boutons × 8 mesures = 64 mesures. Blocs passés en vert fixe ; bloc en cours clignotant au temps, vert, puis orange la dernière mesure avant un cap |

Exemple : à la mesure 10, le bloc A (mesures 1 à 8) est vert fixe, le
bloc B (9 à 16) clignote. À la mesure 16, B clignote en orange : le cap
de 16 arrive.

## Les LED des boutons

Un bouton qui a un rôle luit faiblement ; il passe en plein quand ce
rôle est actif ou pendant l'appui.

| Bouton | Faible | Pleine |
|---|---|---|
| PLAY | | clignote au temps, allumée la première moitié de chaque temps, transport lancé (éteinte à l'arrêt) |
| GRID | | quantize active (éteinte sur `off`) |
| SWING | | swing au-dessus de 50 %, ou page `TIME` ouverte (éteinte sinon) |
| PAD MODE | hors `KEYS` et `SEQ` | mode `KEYS` ou `SEQ` |
| PATTERN | hors `ARPG` et `ASEQ` ; clignote au temps si un arpège joue en fond | mode `ARPG` ou `ASEQ` |
| SCENE | hors synthé | mode synthé |
| STEP | `FILL` relâché | `FILL` tenu |
| SOLO | relâché | tenu : perform |
| NOTE REPEAT | | repeat actif ; en `ARPG`, maintien (éteinte sinon) |
| DUPLICATE | | une capture d'`ASEQ` existe ; clignote en attendant son retour |
| REC | boucle en lecture seule | boucle qui enregistre ; clignote quand elle est armée ; à la sélection de projet : journal armé |
| SHIFT, SELECT, MUTE | au repos | tenu |
| BROWSE ◀ ▶ | au repos | pendant l'appui |
| flèches de transport, en clavier | octave à 0 | du côté où l'octave est décalée |
| boutons d'écran 1 à 5 | entrées du menu | l'entrée au focus |

Piège : PLAY qui clignote ne dit pas que la MK2 a lancé quelque chose.
Il recopie le transport de la DT2.

Quoi vérifier : dans le noir, à un mètre, on lit sans chercher le
pattern, la mesure et le rôle des pads ; le carré des mutes tombe sur le
kick ; aucune LED n'est allumée sur un bouton qui ne fait rien.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `play.splash_ms` | durée de l'écran d'accueil ; 0 : aucun | millisecondes | 2500 |
| `leds.dim` | luminosité d'un pad au repos, en part de sa couleur | 0 à 1 | 0.15 |
| `leds.selected` | luminosité du pad de la track sélectionnée | 0 à 1 | 0.5 |
| `leds.mute_unknown` | couleur d'une track au mute inconnu, MUTE tenu | rouge, vert, bleu de 0 à 255 | 90, 90, 90 |
| `leds.phrase` | couleur des LED GROUP du compteur | rouge, vert, bleu | 0, 255, 0 |
| `leds.phrase_warn` | couleur du bloc en cours, dernière mesure avant un cap | rouge, vert, bleu | 255, 110, 0 |
| `leds.bank` | couleur de la LED GROUP de la banque courante | rouge, vert, bleu | 255, 255, 255 |
| `leds.perform_idle`, `leds.perform_on` | couleurs des pads en SOLO : hors groupe, dans le groupe | rouge, vert, bleu | 0, 0, 40 et 0, 255, 0 |
| `leds.preset` | couleur des pads des presets, PATTERN tenu | rouge, vert, bleu | 255, 255, 255 |
| `roles.tonique`, `roles.tierce`, `roles.quinte` | couleurs des rôles de note au clavier | rouge, vert, bleu | rouge, jaune, vert |
| `families.chromatique`, `families.gamme` | couleur des autres notes : en chromatique, en gamme | rouge, vert, bleu | blanc, bleu |
| `track_colors` | couleur de chaque track, sous MUTE et en `ASEQ` | une couleur par track, 1 à 18 | grille de la doctrine |
