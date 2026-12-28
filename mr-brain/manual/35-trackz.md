# Façade de miss-track

`miss-track` est un autre outil du même atelier : une app sur le Mac
qui se place entre la DT2 et la sono, capture les dernières mesures
jouées et les fait tourner en boucle avec des effets, le temps d'une
transition. Elle se commande à la MK2, comme mr-brain. Or une MK2 ne
parle qu'à un programme à la fois.

`mr-brain trackz` a été écrit pour ça, avant que l'app sache lire la
MK2 elle-même. C'est une **façade** : mr-brain ouvre la MK2, traduit
chaque geste en message MIDI sur un port virtuel, et l'app écoute ce
port. Dans l'autre sens, l'app dessine ses écrans et les renvoie à
mr-brain, qui les pousse sur la MK2. mr-brain ne décide de rien : il
transporte.

Aujourd'hui, l'app `miss-track` lit la MK2 directement quand elle la
trouve. La façade n'est plus que le **chemin de repli**, gardé tant que
la lecture directe n'est pas validée, et destiné à être retiré ensuite.
Elle est en retard sur l'app : voir « Ce que la façade ne fait plus ».

À essayer : la façade a servi aux premiers essais de miss-track
(décembre 2026) ; elle n'a pas été rejouée depuis que l'app lit la MK2
en direct.

Exemple : la DT2 joue, branchée au Mac. Dans un terminal,
`mr-brain trackz --show`. L'app `miss-track` ouverte : ses écrans
apparaissent sur la MK2. REC : la console affiche le message parti
(CC 29), l'app capture. Encodeur maître vers la droite : le direct
s'efface, la boucle prend la place.

## Lancer

```bash
cd mr-brain && .venv/bin/mr-brain trackz          # la façade
cd mr-brain && .venv/bin/mr-brain trackz --show   # avec chaque message dans la console
```

- **Elle ne tourne pas en même temps que `mr-brain play`** : la MK2 est
  à l'un ou à l'autre.
- **Elle n'ouvre pas la DT2 et ne lance pas le moteur** : pendant
  qu'elle tourne, la MK2 ne joue pas la DT2. Ni pads, ni arpège, ni
  compteur de phrases.
- **Elle crée le port MIDI `mr-brain trackz`**, que l'app ouvre. L'app
  prend la MK2 en direct si elle la trouve libre ; elle n'écoute le
  port que sinon. Lancer la façade **avant** l'app.
- Ctrl-C l'arrête.

## Ce qui part vers l'app

Tout part sur le canal 1 du port virtuel.

| Commande de la MK2 | Message | Rôle dans l'app |
|---|---|---|
| encodeurs 1 à 8 | CC 16 à 23, relatif | paramètres d'effet |
| encodeur maître | CC 24, relatif | fondu entre le direct et la boucle |
| appui sur l'encodeur maître | CC 25 | validation |
| SHIFT | CC 26 | second rôle de l'encodeur maître |
| GROUP A, GROUP B | CC 27, CC 28 | emplacements A et B (anciens) |
| REC | CC 29 | capture |
| ERASE | CC 30 | effacement |
| pads 1 à 16 | CC 32 à 47 | scènes (anciens) |

- **Relatif** : la valeur dit de combien l'encodeur a tourné depuis le
  message précédent, 64 + n vers la droite, 64 - n vers la gauche. Un
  geste de plus de 63 pas part en plusieurs messages. Les encodeurs 1
  à 8 comptent en pas fins (1 024 par tour), l'encodeur maître en
  crans (16 par tour).
- **Boutons et pads** : 127 à l'appui, 0 au relâché. Un pad n'envoie
  rien tant qu'il reste enfoncé, quelle que soit la pression.
- **mr-brain n'interprète rien** : SHIFT, l'accélération des encodeurs
  et le sens des gestes sont l'affaire de l'app.

La table qui fait foi est dans `miss-track/SPEC.md`, « Table des
messages MIDI ».

## Ce qui revient de l'app

| Retour | Forme | Effet sur la MK2 |
|---|---|---|
| image d'un écran | par tranches de 8 lignes | poussée telle quelle sur l'écran |
| état des scènes | emplacements A et B, scènes occupées | LED des pads et de GROUP A et B |

- **Les écrans sont ceux de l'app**, pas ceux de mr-brain : aucun des
  affichages décrits dans ce manuel n'apparaît.
- **Couleurs des pads** : une scène occupée est allumée faiblement, par
  groupe de quatre (rouge, jaune, vert, bleu, de la rangée du bas à
  celle du haut) ; la scène en place est pleine, blanche en A, magenta
  en B.
- **LED tenues par mr-brain** : GROUP A, GROUP B et REC, faibles au
  repos, pleines quand le bouton est tenu.

## Ce que la façade ne fait plus

Depuis que l'app choisit ses scènes aux 8 boutons d'écran et ses
banques aux boutons GROUP A à H, sa table attend des messages que la
façade n'envoie pas :

| Commande | Attendu par l'app | Envoyé par la façade |
|---|---|---|
| GROUP A à H | CC 48 à 55 : banque de scènes | rien pour C à H ; CC 27 et 28 pour A et B, que l'app ne lit plus depuis la MK2 |
| boutons d'écran 1 à 8 | CC 56 à 63 : scène de ce type | rien |
| pads | sans rôle | CC 32 à 47, ignorés |

Par la façade, on a donc la capture, le fondu, les effets aux
encodeurs et l'effacement, mais **pas le choix des scènes ni des
banques**. Pour ces gestes, il faut la lecture directe de la MK2 par
l'app, mr-brain arrêté.

## La transition sans quitter le jeu

Depuis la v0.75.0, `mr-brain play` sait jouer une transition de
miss-track lui-même, sans passer par la façade : la MK2 reste au jeu,
et un geste sous SHIFT l'emprunte le temps de la transition. `play`
crée pour cela le même port `mr-brain trackz` ; l'app, qui ne trouve
pas la MK2 libre, l'écoute. À essayer : jamais joué sur la machine.

Exemple : fin de la banque B. SHIFT tenu, bouton d'écran 3 : la scène
`RISER` est posée, rien ne s'entend encore. SHIFT toujours tenu,
encodeur maître vers la droite : le premier cran capture les dernières
mesures, la boucle traitée prend la place du direct. SHIFT relâché : le
direct revient d'un coup.

| Geste | Effet |
|---|---|
| SHIFT tenu + bouton d'écran 1 à 8 | pose la scène `FILTER`, `SPACE`, `RISER`, `ROLL`, `CHOP`, `CRUSH`, `FREEZE`, `LOOPER` |
| SHIFT tenu + encodeur maître | fondu entre le direct et la boucle |
| SHIFT tenu + encodeur 1 à 8 | effets de la scène |
| SHIFT relâché | retour immédiat au direct, la MK2 est rendue |
| appui sur l'encodeur maître, SHIFT encore tenu | **verrou** : on peut lâcher SHIFT, la transition reste |
| SHIFT bref, transition verrouillée | retour au direct, sortie |

- Le verrou sert à changer de pattern sur la DT2 pendant que la boucle
  tient : les deux mains sont libres. Verrouillée, les boutons d'écran
  posent les scènes sans SHIFT et l'encodeur maître reste le fondu.
- Pendant la transition, les écrans sont ceux de miss-track. Si l'app
  est fermée, ceux de mr-brain restent et écrivent `TRKZ RISER`.
- SHIFT sans bouton d'écran garde tous ses gestes. REC + bouton d'écran
  règle toujours la longueur de la boucle de gestes.
- Rien ne part vers la DT2. Sur le Pi, l'app n'est pas là : le geste
  est sans effet.
- Le reclic de miss-track marche : le même bouton d'écran une seconde
  fois passe à la banque de scènes suivante.

## Pièges

- **Deux programmes sur la même MK2 se gênent.** L'app ouverte avant
  la façade prend la MK2 en direct et n'écoute pas le port : fermer
  l'app, lancer la façade, rouvrir l'app.
- **Passer de la façade au jeu** : Ctrl-C, puis `mr-brain play`.
- **La boîte matérielle de miss-track n'est pas pilotée** : la commande
  depuis le Pi est reportée.

Quoi vérifier : `mr-brain trackz --show` affiche un message par geste
(REC donne CC 29 à 127 puis à 0) ; l'app ouverte ensuite, ses écrans
apparaissent sur la MK2 ; l'encodeur maître fait bouger le fondu dans
l'app ; Ctrl-C rend la MK2.
