# Vue d'ensemble

Trois appareils se partagent le travail. La Digitakt II sonne, tient le
tempo et garde les patterns. La Maschine MK2 n'est qu'une surface : des
pads, des boutons, des encodeurs, des LED et deux écrans, sans
intelligence propre une fois sortie du logiciel de Native Instruments.
Entre les deux, mr-brain (sur un Raspberry Pi, ou sur le Mac) lit la
surface, écoute l'horloge de la DT2, décide quelle note part et à quel
instant, et dessine ce que la MK2 affiche. Comprendre ce partage évite
la plupart des surprises : presque tout ce qui étonne à l'usage vient de
ce que le Pi ne sait pas de la DT2.

```
Maschine MK2 --USB--> Pi ou Mac (mr-brain) --USB MIDI--> Digitakt II --> son
  pads, boutons,        suit l'horloge,           notes, CC,
  encodeurs             place les notes,          pitch bend, pression
  <-- LED, 2 écrans     dessine les écrans   <--  horloge, Start / Stop,
                             |                    changements de pattern,
                             |                    boutons et mutes joués
                             +--MIDI (sur le Mac)--> app miss-tables --> son
                                relais de la DT2 : tracks MIDI 13 et 14
```

Exemple : la DT2 joue le pattern B03 à 160 BPM. Elle envoie 24 tops
d'horloge par noire ; mr-brain en déduit le tempo et la place dans la
mesure. Un pad frappé 20 ms avant une double croche attend ces 20 ms et
part sur la double croche ; frappé 20 ms après, il part tout de suite.
Quand la DT2 passe à C01, elle l'annonce : la MK2 change de banque,
recale son clavier sur la tonalité de la banque C et remet son compteur
de mesures à 1.

## Qui fait quoi

| | Digitakt II | mr-brain | Maschine MK2 |
|---|---|---|---|
| Son | toutes les tracks, les effets | aucun | aucun |
| Tempo et transport | maître | suit | affiche |
| Patterns | les garde, les change | suit les changements | affiche |
| Notes | les joue, les enregistre en LIVE REC | les place sur la grille, les répète, les arpège, les séquence | les pads |
| Réglages d'une track | les applique, les enregistre en p-locks | les envoie en CC, retient la dernière valeur connue | les 8 encodeurs |
| Tonalité, longueur de phrase | ne les connaît pas | les lit dans le projet du set | couleurs des pads, compteur |
| Mémoire | patterns, kits, samples | session du projet, presets d'arpège, banque de séquences | aucune |

**La DT2 mène.** Elle seule lance, arrête et change de pattern. PLAY et
REC de la MK2 ne sont pas des boutons de transport : PLAY ne sert
qu'avec SHIFT (recalage du compteur), REC est la boucle de gestes.
Seule exception à « la DT2 joue » : les séquences du mode `SEQ` sont
tenues par l'app `miss-tables`, qui envoie leurs notes à la DT2 à
travers `mr-brain` (« Le séquenceur SEQ »).

**La DT2 ne reçoit que du MIDI ordinaire.** Une note d'arpège, un coup
de repeat ou un encodeur tourné lui arrivent comme si on jouait ses
touches et ses boutons. Passée en LIVE REC, elle les garde : notes en
trigs, encodeurs en p-locks (« Garder dans la DT2 »).

## Ce que le Pi sait de la DT2, et ce qu'il ignore

| Il sait | Parce que la DT2 l'envoie | Ce que ça donne |
|---|---|---|
| le tempo et la place dans la mesure | horloge MIDI | notes calées, tempo affiché |
| si le transport tourne | Start, Stop | repeat, arpège et séquence ne jouent que transport lancé |
| le pattern en cours et le suivant | Program Change, environ 10 tops avant la mesure | banque suivie, compteur remis à 1 |
| un bouton tourné sur la DT2 | CC, sur le canal de la track | valeur apprise, track sélectionnée sur la MK2 |
| un mute joué sur la DT2 | CC | mute affiché |

| Il ignore | Conséquence à l'usage |
|---|---|
| la valeur des réglages au chargement d'un pattern | après un changement de pattern, les jauges passent en pointillé jusqu'à la première rotation, qui peut faire un saut |
| les mutes enregistrés dans un pattern | cases tramées tant qu'aucun mute n'a été joué sur ce pattern |
| la track active de la DT2 | changer de track avec `[TRK]` ne se voit pas ; il faut tourner un bouton de la DT2 pour que la MK2 suive |
| si la DT2 est en LIVE REC | rien ne le rappelle à l'écran |
| le swing de la DT2 | celui du Pi se règle à la main, à l'oreille |
| les noms des samples | les tracks sont nommées par leur rôle (`BD`, `SD`), pas par leur sample |

## La face avant, zone par zone

| Zone | Ce qu'elle fait dans mr-brain |
|---|---|
| 16 pads | jouent ; leur rôle dépend du mode (ci-dessous) |
| 8 encodeurs, sous les écrans | les 8 réglages de la track sélectionnée, ou ceux du mode quand un bouton est tenu |
| 8 boutons d'écran, au-dessus des écrans | menu (1 à 5 ; le 5 = division du repeat, de l'arpège et du séquenceur) ; zones du synthé sous SCENE ; pages du séquenceur en `SEQ` |
| Encodeur maître | valeur de l'entrée de menu, division (NOTE REPEAT ou PATTERN tenu), choix du projet |
| BROWSE ◀ ▶ | page d'encodeurs |
| GROUP A à H | banque courante ; transport lancé, leurs LED comptent les mesures ; en `SEQ`, les 8 pages de la séquence |
| Colonne de gauche (SCENE, PATTERN, PAD MODE, NAVIGATE, DUPLICATE, SELECT, SOLO, MUTE) et SHIFT | modes et modificateurs |
| Rangée du bas (flèches, GRID, PLAY, REC, ERASE) | octave du clavier, quantize, recalage, boucle de gestes |

Un bouton sans rôle a sa LED éteinte. Tout geste à risque (recaler,
éteindre, changer de projet, annuler) passe par SHIFT.

## Les rôles des pads

Les pads ont un seul rôle à la fois, et on quitte un rôle en entrant
dans un autre. L'étiquette en haut à droite de l'écran droit dit
lequel est en cours. Encodeurs, mutes et compteur se comportent de la
même façon dans tous, sauf en `SEQ` et au synthé, qui prennent aussi
les boutons d'écran.

| Étiquette | Les pads | On y entre par | On en sort par | Note |
|---|---|---|---|---|
| `KEYS` | un clavier dans la gamme de la banque, sur la track sélectionnée | au chargement ; PAD MODE | un autre mode | « Le clavier » |
| `SEQ` | les 16 pas d'une page de la séquence de la track sélectionnée | SHIFT + PAD MODE | un autre mode | « Le séquenceur SEQ » |
| `ARPG` | le même clavier, mais les pads tenus sont joués un par un | PATTERN | un autre mode | « L'arpégiateur » |
| `ASEQ` | 16 pas d'une séquence qui joue les notes tenues de l'arpège | SHIFT + PATTERN | PATTERN bref (vers `ARPG`), un autre mode | « Le séquenceur » |
| `SYN1`, `SYN2` | le clavier d'une partie du synthé `miss-tables` | SCENE | un autre mode | « Le synthé » |
| `SOLO` | pad n = track n, pour mettre plusieurs tracks sous les encodeurs | SOLO tenu | SOLO relâché | « Perform » |

Tant que SELECT, MUTE ou SOLO est tenu, les pads montrent les 16
tracks (pad n = track n) et l'étiquette affiche le nom du bouton : ce
ne sont pas des modes, ils ne valent que tenus.

Un arpège maintenu ou une séquence `ASEQ` continue de jouer en fond
quand on entre dans un autre mode ; PATTERN clignote alors au temps.
Les séquences `SEQ` jouent toujours en fond.

## Deux notions à garder en tête

**La track sélectionnée.** C'est celle que règlent les encodeurs et que
joue le clavier. Elle est affichée à gauche (`TR 9`). On la choisit par
SELECT + pad, ou en tournant un bouton de cette track sur la DT2. Ce
n'est pas la track active de la DT2 : les deux peuvent différer.

**La banque courante.** C'est elle qui donne la tonalité (couleurs et
notes du clavier), la longueur de phrase et le nom affiché en haut à
gauche (`D-TRIBE  Bb Phrygian`). Elle suit la DT2 à chaque changement
de banque ; GROUP A à H la choisit à la main, sans rien envoyer.

## Ce qui est gardé, et où

| Quoi | Où | Durée de vie |
|---|---|---|
| notes et mouvements enregistrés | pattern de la DT2 (LIVE REC) | tant que le projet de la DT2 est sauvé |
| track sélectionnée, banque, page, valeurs des encodeurs, réglages de l'arpège, séquence | session du projet, sur le Pi ou le Mac | retrouvée au prochain chargement du projet |
| presets d'arpège sauvés depuis la MK2 | fichier commun à tous les projets | permanent |
| banque de 16 séquences `ASEQ` | un fichier par projet | permanent |
| séquences `SEQ`, par pattern de la DT2 | `<set>.seq.json`, à côté du projet, écrit par l'app `miss-tables` | permanent, une fois rangées (« Le séquenceur SEQ ») |
| boucle de gestes | mémoire | perdue à l'extinction et au changement de projet |
| quantize, swing | mémoire | repartent de la config à chaque lancement |

À la reprise d'une session, rien n'est envoyé à la DT2 : elle a pu
changer entre-temps. Les valeurs retrouvées sont affichées en pointillé
jusqu'à ce qu'on les touche.

## Le Mac et le Pi

Le même programme tourne des deux côtés. Le Mac sert à préparer : écrire
la doctrine du set, la convertir en projet, régler la config, essayer.
Le Pi sert au live : il démarre seul, sans écran ni réseau, et s'éteint
depuis la MK2. Les sessions, les presets et les séquences passent de
l'un à l'autre à chaque lancement sur le Mac (« Le Pi »).

Sans MK2 ni DT2, une fenêtre remplace la MK2 et une horloge interne
remplace la DT2 (« Sans matériel »).

## Ce qu'on peut en faire

- **Jouer un kit au doigt**, 16 tracks sous 16 pads, avec la force de
  frappe, calé sur la grille de la DT2.
- **Jouer juste sans connaître la gamme** : le clavier ne propose que
  les notes de la tonalité de la banque, tonique en rouge.
- **Tenir un accord d'un doigt et le laisser tourner** : arpège, motif
  rythmique, accord pris dans la gamme, progression sur plusieurs
  mesures.
- **Fabriquer une ligne de basse et la faire évoluer** : séquenceur à
  deux boucles, hasard, seconde voix.
- **Sculpter plusieurs tracks d'un geste** : SOLO met un groupe de
  tracks sous les mêmes encodeurs ; SHIFT rend un réglage temporaire.
- **Savoir où on en est** : mesure dans la phrase, mesures avant le
  prochain cap, minutes jouées.
- **Tout garder dans la DT2** : ce qui est joué s'enregistre en LIVE REC
  et se retravaille sur la machine.

## Ce qu'il n'a pas encore

Menu des réglages sur la MK2 (tout réglage passe par le fichier de
config), grille de pas avec réglages verrouillés par pas, pression des
doigts sur la durée des notes de l'arpège, enregistrement audio et
rapport de session, départ d'effet par track. Sur le Pi, le dessin des
écrans retarde encore une frappe sur cinq, de 10 ms au plus. Détail et
statut : SPEC.md, « Cibles non codées », et « État d'avancement ».
