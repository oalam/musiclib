# Le kit

Sur la DT2, jouer une track à la main demande de la choisir d'abord : on
ne frappe qu'un son à la fois. Le kit lève cette limite. Les 16 pads de
la MK2 deviennent les 16 tracks, toutes jouables en même temps, comme
sur une MPC : un doigt sur le kick, un autre sur la snare, un troisième
sur le charley. C'est le rôle des pads au chargement d'un projet, et
celui auquel PAD MODE ramène toujours. L'étiquette de l'écran droit
affiche `MPC`.

Exemple : DT2 lancée sur B01 à 160 BPM, quantize en 1/16. Pad 1 sur les
temps, pad 3 sur les temps 2 et 4, pad 4 en croches : kick, snare et
charley sonnent sur leurs tracks 1, 3 et 5, calés sur la grille de la
DT2, quelle que soit la track affichée sur la DT2.

## La disposition

Pad 1 en bas à gauche, pad 16 en haut à droite, comme imprimé sur la
MK2 :

```
 pad 13  BL  T13    pad 14  ML  T14    pad 15  FX  T15    pad 16  AUTO T16
 pad 9   BS  T9     pad 10  ST  T10    pad 11  PD  T11    pad 12  VX  T12
 pad 5   DL  T8     pad 6   PC  T4     pad 7   BR  T7     pad 8   CY  T6
 pad 1   BD  T1     pad 2   RM  T2     pad 3   SD  T3     pad 4   HH  T5
```

| Rangée | Ce qu'on y trouve | Logique |
|---|---|---|
| bas (pads 1 à 4) | kick, rumble, snare, charley | la main gauche sur le grave, la droite sur snare et charley |
| deuxième (5 à 8) | réponse, perc, appel, cymbale | la perc au-dessus du rumble, la cymbale au-dessus du charley |
| troisième et haut (9 à 16) | tracks 9 à 16 dans l'ordre | basse, séquence, nappe, voix, puis les identités, les effets |

**Attention, pad n n'est pas track n** dans les deux rangées du bas : le
pad 4 joue la track 5, le pad 5 la track 8. C'est voulu pour le jeu au
doigt. Sous SELECT, MUTE et SOLO en revanche, pad n = track n.

![Frappe d'un pad en MPC](img/10-frappe.png)

## Ce que joue un pad

- **Une note 60 sur le canal de sa track.** Sur une track ordinaire,
  c'est le sample à sa hauteur d'origine. Sur une track en machine SLICE
  (sample découpé), c'est la tranche 1.
- **La force de frappe donne la vélocité** (« Vélocité et pression »).
- **Tenir le pad et appuyer** module la track par l'aftertouch, si le
  preset de la DT2 l'emploie.
- **La quantize et le repeat s'appliquent** (« Quantize, swing, note
  repeat »).
- À la frappe, l'écran gauche affiche un instant le label, la track et
  la note à la place de la banque.

## Le pad 16, `AUTO`

La track 16 n'a pas de canal à elle : son canal est l'AUTO CHANNEL de la
DT2, qui joue toujours la track active. Le pad 16 joue donc **la track
affichée sur la DT2**, quelle qu'elle soit. Il sert à frapper un son
qu'on est en train de régler sur la machine sans chercher son pad.

## Les couleurs

Les pads apparentés ont la même couleur, faible au repos, pleine à la
frappe :

| Couleur | Pads | Famille |
|---|---|---|
| rouge | 1, 2, 9 | le grave : kick, rumble, basse |
| orange | 3, 6 | snare, perc |
| jaune | 4, 7, 8 | charley, bruit, cymbale |
| vert | 5 | réponse |
| bleu | 10 | séquence |
| cyan | 11 à 14 | nappe, voix, mélodies |
| blanc | 15 | effets |
| magenta | 16 | `AUTO` |

## Une track, une voix

Une track de la DT2 ne joue qu'un son à la fois. Deux frappes
rapprochées sur le même pad se coupent : la seconde arrête la première.
C'est ce qui fait qu'un charley fermé coupe un charley ouvert quand les
deux sont sur la même track.

## Les autres tranches d'une track

Le kit ne joue que la note 60 de chaque track. Pour jouer les tranches
2, 3, 4 d'un sample découpé, ou une track à d'autres hauteurs : SELECT +
le pad de la track, puis PAD MODE. Les pads deviennent un clavier sur
cette track ; avec la disposition `Chroma`, chaque pad monte d'un
demi-ton, donc d'une tranche (« Le clavier »). Au-delà de la dernière
tranche, la note reboucle : sur un sample en 6 tranches, la note 66
rejoue la tranche 1.

## Changer le kit

La table est dans `config/default.yaml`, sous `mpc` : une ligne par pad,
avec sa track, sa note, son label (4 caractères au plus) et sa couleur.
On peut y mettre deux pads sur la même track avec deux notes
différentes : un kit de tranches (kick court et kick long sur la
track 1, par exemple). Détail dans « Configuration ».

Piège : après un changement de kit sur la DT2, les labels de la MK2 ne
changent pas. Ils nomment le rôle de la track dans la grille du set, pas
le sample chargé.

Quoi vérifier : chaque pad fait sonner la track annoncée par son label ;
le pad 16 suit la track choisie sur la DT2 ; frappé sur le kick de la
DT2, le pad 1 ne fait pas de flam.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `mpc` | les 16 pads du kit : `pad`, `track`, `note`, `label`, `color` | 16 entrées ; track 1 à 16, note 0 à 127 | un pad par track, note 60 |
