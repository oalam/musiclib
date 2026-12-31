# Prise en main

Cette note mène du carton au premier son : brancher, régler une fois la
DT2, lancer mr-brain, choisir un projet, puis dix gestes qui font le
tour de l'instrument. Elle se lit avec la DT2 et la MK2 sous les mains,
sur le Mac. Le Pi se prépare à part (« Le Pi ») et se comporte ensuite
de la même façon, sans la ligne de commande.

Exemple de ce qu'on obtient au bout : la DT2 tourne sur un pattern de la
banque B, la MK2 affiche `B01`, `B-FLATIRON  F Harm. min` et la mesure
`3 / 32` ; les pads sont un clavier en fa mineur harmonique sur la
track sélectionnée, PATTERN arpège les pads tenus.

## Brancher

- **MK2** : en USB, directement sur l'ordinateur. Sur un hub USB 2.0
  non alimenté, elle n'apparaît même pas.
- **DT2** : en USB sur le même ordinateur.
- **Elektron Transfer fermé** : ouvert, il fait perdre la moitié des
  tops d'horloge.
- Le logiciel Maschine n'a pas besoin d'être fermé ni désinstallé.

## Régler la DT2, une fois

Ces réglages sont dans les menus MIDI CONFIG et USB CONFIG de la DT2,
qui les garde.

| Menu | Réglage | Valeur | Si on l'oublie |
|---|---|---|---|
| USB CONFIG | mode | USB MIDI | en USB AUDIO/MIDI, la sortie principale et le casque peuvent se couper |
| PORT CONFIG | `INPUT FROM`, `OUTPUT TO` | USB | rien n'arrive, ou rien ne revient |
| PORT CONFIG | `OUTPUT CH` | TRACK CH | la MK2 ne suit plus la track dont on tourne un bouton |
| PORT CONFIG | `ENCODER DEST`, `MUTE DEST` | INT + EXT | les boutons et les mutes joués sur la DT2 ne s'affichent pas sur la MK2 |
| SYNC | `CLOCK SEND`, `TRANSPORT SEND` | on | `no clock` : ni tempo, ni repeat, ni arpège |
| SYNC | `PRG CH SEND` | on | la MK2 ne suit pas les changements de pattern |
| SYNC | `PRG CH RECEIVE` | on | |
| PORT CONFIG | `RECEIVE NOTES`, `RECEIVE CC/NRPN` | on | les pads ou les encodeurs sont sans effet |
| CHANNELS | `TRACK n CHANNEL` | n, pour les 16 tracks | un pad joue une autre track que la sienne |
| CHANNELS | `AUTO CHANNEL` | 16 | les pads jouent tous la track active |
| CHANNELS | `PROGRAM CHG IN CH`, `PROGRAM CHG OUT CH` | 10 | le pattern affiché reste `---` |
| CHANNELS | `FX CONTROL CH` | 9 | l'encodeur `FBK` est sans effet |

**Pourquoi l'AUTO CHANNEL à 16.** Ce que la DT2 reçoit sur son AUTO
CHANNEL va à la track active, quelle qu'elle soit. Le placer sur le
canal 16 laisse les tracks 1 à 15 joignables chacune par son canal, et
fait du canal 16 une porte vers « la track que je regarde sur la DT2 ».
Le prix : la track 16 n'a plus de canal à elle. Depuis la MK2, on ne
peut ni la régler ni la muter.

## Installer et lancer

L'installation est dans README.md (un environnement Python et une
commande). Ensuite :

```bash
cd mr-brain && .venv/bin/mr-brain play
```

Les deux écrans montrent l'accueil `MK BRAIN` et la version pendant
2,5 s, ou jusqu'au premier appui. La MK2 joue déjà dessous.

Dans le terminal, une ligne dit ce qui a été échangé avec le Pi
(sessions et presets) ; s'il est éteint, `play` démarre sans lui après
3 s.

## Choisir un projet

![Sélection de projet](img/03-selection.png)

Un projet est la fiche d'un set : ses banques, avec pour chacune un
titre, un tempo, une tonalité et une longueur de phrase. Il est fabriqué
à partir de la doctrine du set (« Projets »).

- **Encodeur maître** : fait défiler les projets. Chaque ligne donne le
  nom, la date du dernier commit et le nombre de banques.
- **Appui sur l'encodeur maître** : charge le projet. Le dernier joué
  est présélectionné : un appui suffit.
- **REC**, à cet écran seulement : arme le journal de la session
  (« Journal de session »).
- Un projet marqué `!` est invalide et ne se charge pas ; son erreur est
  affichée à droite.

Pour revenir à cette liste : SHIFT + BROWSE (◀ ou ▶), transport arrêté.

## Dix gestes pour faire le tour

1. **Lancer la DT2.** Le tempo s'affiche à droite, la mesure avance, les
   LED GROUP s'allument une à une toutes les 8 mesures, PLAY clignote au
   temps.
2. **Changer de pattern sur la DT2.** Le coin gauche affiche le nouveau
   pattern ; si la banque change, son nom et sa tonalité passent 2 s en
   grand.
3. **Frapper un pad.** L'étiquette dit `KEYS` : les pads sont un
   clavier sur la track sélectionnée (`TR 1` au premier lancement, le
   kick). Frapper plus fort le fait sonner plus fort.
4. **SELECT + pad 9.** `TR 9` : les encodeurs règlent maintenant la
   basse.
5. **Tourner l'encodeur 2**, après BROWSE ▶ : `CUT`, le filtre de la
   basse bouge sur la DT2.
6. **MUTE + pad 5.** La track 5 se tait, sa case se vide à l'écran.
   MUTE + pad 5 la rouvre.
7. **Frapper les pads.** Le clavier joue maintenant la track 9, dans
   la tonalité de la banque. Le pad rouge est la tonique.
8. **PATTERN.** `ARPG` : tenir trois pads, ils sont joués un par un,
   calés sur la DT2. PATTERN tenu, l'encodeur maître change la division.
9. **NOTE REPEAT.** Sa LED s'allume : l'arpège continue pads relâchés.
10. **NOTE REPEAT**, puis **PAD MODE.** Le maintien est coupé,
    l'arpège s'arrête ; retour au clavier `KEYS`.

## Si ça ne marche pas

| Ce qu'on voit | Cause probable | Remède |
|---|---|---|
| `play` s'arrête : MK2 introuvable | hub non alimenté, câble | brancher la MK2 en direct |
| `play` s'arrête : pas de port Digitakt | DT2 éteinte, ou USB CONFIG hors USB MIDI | allumer, vérifier USB CONFIG |
| `no clock` à l'écran | `CLOCK SEND` coupé | SYNC, tableau ci-dessus |
| `TRANSFER OPEN?` | Elektron Transfer ouvert | le fermer |
| le tempo s'affiche mais la mesure ne bouge pas | DT2 à l'arrêt (elle envoie son horloge même arrêtée), ou `TRANSPORT SEND` coupé | lancer la DT2 |
| pattern `---`, la banque ne suit pas | `PRG CH SEND` coupé, ou canal de Program Change différent de 10 | SYNC et CHANNELS |
| tous les pads jouent la même track | AUTO CHANNEL ailleurs que sur 16 | CHANNELS |
| un pad joue une autre track | `TRACK n CHANNEL` différent de n | CHANNELS |
| les encodeurs bougent à l'écran, pas le son | `RECEIVE CC/NRPN` coupé ; ou paramètre `MW` / `BC` sans affectation dans le preset | PORT CONFIG ; « Tracks et encodeurs » |
| tourner un bouton de la DT2 ne change rien sur la MK2 | `ENCODER DEST` sur INT, ou `OUTPUT CH` sur AUTO CH | PORT CONFIG |
| le son de la DT2 se coupe au lancement | USB CONFIG en USB AUDIO/MIDI | repasser en USB MIDI |
| les pads répondent en retard | sur le Pi : dessin des écrans dans la boucle de jeu | limite connue, SPEC.md |

## Arrêter

- **Sur le Mac** : Ctrl-C dans le terminal. La session est sauvée, les
  LED et les écrans s'éteignent, puis la session part vers le Pi.
- **Sur le Pi** : SHIFT + ERASE tenus 2 s. `POWER OFF: hold 2 s`
  s'affiche ; relâcher avant annule. Attendre ensuite la fin du compte
  affiché avant de débrancher.

Couper le courant sans prévenir ne casse rien : la session est sauvée
toutes les 2 s, on perd au plus ces 2 s.

Quoi vérifier : le tempo affiché est celui de la DT2 à 0,1 près ; un pad
frappé sur le kick de la DT2 ne fait pas de flam ; changer de pattern
sur la DT2 change le pattern affiché avant le premier temps du nouveau
pattern.
