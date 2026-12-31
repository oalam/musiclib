# Aide-mémoire

Tous les gestes de mr-brain, sans explication : une ligne par geste,
rangée par bouton, avec la note qui le décrit. C'est la page à garder
ouverte à côté de la MK2. « SHIFT + PLAY » veut dire tenir le premier
et appuyer sur le second ; « tenu » veut dire que le bouton reste
enfoncé pendant tout le geste ; « bref » est un appui de moins de
300 ms sans rien tourner.

Les lignes marquées d'un astérisque sont codées mais pas encore
validées sur la machine (« État d'avancement »).

Exemple de lecture : pour faire entrer une basse arpégée, on lit
« Modes » (PATTERN), puis « Arpège » (pads tenus, NOTE REPEAT pour le
maintien), puis « Encodeurs » pour ouvrir son filtre.

**PLAY et REC de la MK2 n'envoient ni Start ni Stop** : le transport
est toujours celui de la DT2.

## Modes

L'étiquette en haut à droite de l'écran droit dit le mode.

| Geste | Mode | Étiquette | Note |
|---|---|---|---|
| au lancement, PAD MODE | clavier de la track sélectionnée | `KEYS` | « Le clavier » |
| SHIFT + PAD MODE * | 16 pas de la séquence de la track, tenue par l'app `miss-tables` | `SEQ` | « Le séquenceur SEQ » |
| PATTERN * | arpège | `ARPG` | « L'arpégiateur » |
| SHIFT + PATTERN * | séquenceur de l'arpège ; PATTERN bref : retour à l'arpège | `ASEQ` | « Le séquenceur » |
| SCENE * | synthé : clavier d'une partie, boutons d'écran, encodeurs et écrans à `miss-tables` | `SYN1`, `SYN2` | « Le synthé » |
| SOLO tenu * | perform, le temps de l'appui | `SOLO` | « Perform » |

Un seul mode à la fois ; on en sort en entrant dans un autre. Un
arpège maintenu, une séquence `ASEQ` et les séquences `SEQ` continuent
en fond.

## Pads

| Geste | Effet | Note |
|---|---|---|
| pad, en `KEYS` | joue une note sur la track sélectionnée | « Le clavier » |
| pads tenus, en `ARPG` | forment l'arpège | « L'arpégiateur » |
| pad, en `SEQ` * | pose un trig ; bref sur un trig : le retire ; tenu : pression dans `AT` | « Le séquenceur SEQ » |
| pad tenu + encodeur, en `SEQ` * | verrou sur ce pas, ou réglage du trig sur une page `TRIG` | « Le séquenceur SEQ » |
| pad bref, en `ASEQ` * | allume ou éteint le pas | « Le séquenceur » |
| pad tenu + encodeur, en `ASEQ` * | règle ce pas | « Le séquenceur » |
| tap sur un pad, SOLO tenu * | ajoute ou retire la track du groupe | « Perform » |
| pad tenu, plus fort | pression : aftertouch de la track | « Vélocité et pression » |
| SELECT + pad | track sélectionnée ; pad 16 : la track active de la DT2 | « Tracks et encodeurs » |
| MUTE + pad * | mute de la séquence `SEQ` de la track, dans l'app | « Mutes » |
| SHIFT + pad 1 / pad 2 * | boucle : annuler / rétablir | « La boucle de gestes » |

## Tracks, banques, phrases

| Geste | Effet | Note |
|---|---|---|
| SELECT + pad | track des encodeurs et du clavier | « Tracks et encodeurs » |
| GROUP A à H | banque courante, sans rien envoyer à la DT2 ; en `SEQ` * : page de la séquence | « Banques et phrases », « Le séquenceur SEQ » |
| SHIFT + GROUP n | recale le compteur de phrases au bloc n ; en `SEQ` * : la séquence s'arrête à la page n | « Banques et phrases », « Le séquenceur SEQ » |
| SHIFT + PLAY | phrase à 1 à la barre de mesure suivante | « Banques et phrases » |
| flèches de transport ◀ ▶ | octave du clavier | « Le clavier » |

## Encodeurs

| Geste | Effet | Note |
|---|---|---|
| encodeur 1 à 8 | réglage de la track sélectionnée, ou du groupe SOLO tenu | « Tracks et encodeurs » |
| SHIFT + encodeur | réglage temporaire, rendu au relâché ; `PB` : pitch bend, revient au centre | « Tracks et encodeurs » |
| BROWSE ◀ ▶ | page d'encodeurs, en boucle | « Tracks et encodeurs » |
| PATTERN tenu + encodeur | config de l'arpège : `ORD OCT GATE MOT INV CHD PRG BAR` | « L'arpégiateur » |
| encodeur, en `ASEQ`, aucun pad tenu * | page `SEQ` : `LEN PLS ROT OLEN RND GATE TRS AMP` | « Le séquenceur » |
| encodeur, en `ASEQ`, pad tenu * | le pas : `OFS TYP DUR ACC MAX MOD PRB CND` | « Le séquenceur » |
| SCENE bref * | calque du synthé : boutons d'écran, encodeurs, BROWSE et écrans à `miss-tables` | « Le synthé » |
| SCENE tenu + geste * | calque le temps de l'appui | « Le synthé » |
| SHIFT + SCENE * | calque : l'autre partie | « Le synthé » |
| CONTROL tenu + encodeur * | synthé : ce que la case porte (l'effet d'une case `FX`) | « Le synthé » |
| AUTO WRITE tenu + encodeur * | synthé : sur une page `LFOn`, la case d'une autre page devient la cible du LFO | « Le synthé » |
| BROWSE tenu + encodeur maître * | synthé : patch précédent, suivant | « Le synthé » |
| BROWSE tenu + flèches sous l'encodeur maître * | synthé : famille de patchs | « Le synthé » |
| BROWSE tenu + appui sur l'encodeur maître * | synthé : range les patchs des deux parties pour le pattern en cours | « Le synthé » |
| BROWSE tenu + ERASE * | synthé : retire les patchs rangés pour le pattern en cours | « Le synthé » |
| BROWSE, en `ASEQ` * | pages `SEQ`, `VOX`, puis celles de la track | « Le séquenceur » |
| PATTERN tenu + encodeur, en `ASEQ` * | `ORD OCT KEY SCAL INV CHD PRG BAR` ; avec SHIFT, encodeur 4 : `MOT` | « Le séquenceur » |
| encodeur maître | valeur de l'entrée de menu au focus ; choix du projet | « Le clavier », « Prise en main » |
| appui sur l'encodeur maître | entrée suivante ; charge le projet | « Le clavier », « Prise en main » |
| SWING tenu + encodeur maître | swing, 50 à 75 % | « Quantize, swing, note repeat » |

Pages de la track :

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| p1 | `LVL` | `BR` | `OVER` | `SRR` | `DEL` | `REV` | `CHO` | `TUNE` |
| p2 | `LVL` | `CUT` | `RES` | `ENV` | `MW` | `BC` | `PB` | `FBK` |

## Temps : quantize, swing, repeat

| Geste | Effet | Note |
|---|---|---|
| GRID | quantize : `off` → `1/16` → `1/8` | « Quantize, swing, note repeat » |
| SWING tenu + encodeur maître | swing | « Quantize, swing, note repeat » |
| SWING bref * | page `TIME` du séquenceur | « Le séquenceur » |
| NOTE REPEAT tenu + pad tenu | le pad se répète | « Quantize, swing, note repeat » |
| SHIFT + NOTE REPEAT | verrouille le repeat | « Quantize, swing, note repeat » |
| NOTE REPEAT ou PATTERN tenu + encodeur maître | division : 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T, 1/64 | « Quantize, swing, note repeat » |
| boutons d'écran 1 à 5 | focus du menu : GAMME, TRACK, QUANT, PHRASE, DIV | « Le clavier » |

## Arpège

| Geste | Effet |
|---|---|
| NOTE REPEAT | maintien : l'arpège continue pads relâchés |
| pad frappé sous maintien, aucun autre tenu | remplace les notes |
| pad frappé sous maintien, un autre tenu | s'ajoute |
| PATTERN tenu + pad n | rappelle le preset n |
| PATTERN tenu, SHIFT + pad n | écrit les réglages dans l'emplacement n |
| ERASE bref | vide les notes de l'arpège |

## Séquenceur `ASEQ` *

| Geste | Effet |
|---|---|
| NAVIGATE tenu + pads | clavier : change les notes tenues |
| ERASE tenu + pad | remet le pas à neuf |
| DUPLICATE tenu + pads | copie le premier pad frappé sur les suivants |
| DUPLICATE bref | capture ; de nouveau : retour à la capture, à la mesure suivante |
| SHIFT + DUPLICATE | oublie la capture |
| ERASE bref | vide les notes de l'arpège s'il y en a, sinon séquence à plat ; en page `VOX` : rend les coups coupés de la voix B |
| PATTERN tenu + NOTE REPEAT | `RAND` : nouvelle séquence au hasard |
| PATTERN + SHIFT tenus + NOTE REPEAT | `PREV` : ligne précédente |
| PATTERN tenu + pad n | rappelle la séquence n |
| PATTERN tenu, SHIFT + pad n | sauve la séquence dans l'emplacement n |
| PATTERN tenu + ERASE | tonalité et gamme de la banque |
| SHIFT + NAVIGATE | échange les deux voix |
| pad bref, page `VOX` | coupe ou rend un coup de la voix B |

## Séquenceur `SEQ` *

| Geste | Effet |
|---|---|
| SHIFT + PAD MODE | entre ; PAD MODE : retour au clavier |
| pad | pose un trig, sur la dernière note jouée sur la track ; bref sur un trig : le retire |
| GROUP n / SHIFT + GROUP n | page n / longueur en pages |
| NAVIGATE tenu + pads | clavier : choisit la note des prochains trigs |
| pad de pas tenu + NAVIGATE tenu + pads | note ou accord du pas, 4 notes au plus |
| pad de pas tenu + encodeur | verrou : case de l'app (tracks 13, 14) ou CC (tracks de la DT2) ; sur une page `TRIG` : réglage du trig |
| bouton d'écran 1 | `TRIG1`, `TRIG2`, `SETUP`, puis les pages de la track |
| boutons d'écran 2 à 8, tracks 13 et 14 | `SRC`, `FLTR`, `AMP`, `FX`, `MOD`, `OP`, `MTRX` |
| boutons d'écran 7 et 8, tracks de la DT2 | pages de CC 1 et 2 de la track |
| STEP tenu | `FILL` |
| DUPLICATE tenu + pad, puis pads | copie le pas |
| DUPLICATE tenu + GROUP, puis GROUP | copie la page |
| DUPLICATE tenu + SELECT + pad n | copie la séquence vers la track n |
| ERASE tenu + pad | retire les verrous du pas, sinon vide le pas |
| ERASE tenu + GROUP n | vide la page n |
| ERASE bref, deux fois en 3 s | vide la séquence |
| DUPLICATE + PAD MODE, depuis `ARPG` ou `ASEQ`, transport lancé | fige 8 mesures dans la `SEQ` de la track |
| synthé, BROWSE tenu + appui sur l'encodeur maître | range séquences et patchs pour le pattern en cours |

Pages de l'app :

| Page | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| `TRIG1` | `NOTE` | `VEL` | `LEN` | `PROB` | | | `FILL` | `COND` |
| `TRIG2` | `RTRG` | `VFAD` | `LEN` | `RATE` | `MICR` | | | |
| `SETUP` | | | | | `LENGTH` | `SPEED` | | |

## Boucle de gestes *

| Geste | Effet | Écran |
|---|---|---|
| REC tenu + bouton d'écran 1 à 4 | longueur : 1, 2, 4, 8 mesures, boucle vide | |
| REC | arme, puis enregistre à la mesure suivante | `ARM`, `REC` |
| REC | lecture seule ; de nouveau : overdub | `LOOP`, `REC` |
| SHIFT + pad 1 / pad 2 | annuler / rétablir le dernier geste | `UNDO…`, `REDO…` |
| SHIFT + REC | coupe sans vider ; de nouveau, ou REC : relance | `OFF`, `LOOP` |
| ERASE bref, hors `ASEQ` et `SEQ` | vide la boucle ; en `ARPG`, d'abord les notes de l'arpège s'il y en a | |

## Transition miss-track *

| Geste | Effet |
|---|---|
| SHIFT tenu + bouton d'écran 1 à 8 | pose la scène, arme la transition |
| SHIFT tenu + encodeur maître | fondu ; le premier cran capture |
| SHIFT tenu + encodeur 1 à 8 | effets de la scène |
| SHIFT relâché | retour immédiat au direct |
| appui sur l'encodeur maître, SHIFT tenu | verrou, mains libres |
| SHIFT bref, verrouillée | retour au direct, sortie |

## Projet, session, machine

| Geste | Effet | Note |
|---|---|---|
| encodeur maître, puis son appui, au lancement | choisit et charge le projet | « Prise en main » |
| SHIFT + BROWSE, transport arrêté | rouvre la sélection de projet | « Prise en main » |
| REC, à la sélection * | arme ou désarme le journal de session | « Journal de session » |
| SHIFT + ERASE tenus 2 s, sur le Pi | éteint le Pi ; relâcher avant annule | « Le Pi » |
| Ctrl-C, sur le Mac | arrête mr-brain, sauve la session | « Prise en main » |

## Sur la DT2

| Geste | Effet | Note |
|---|---|---|
| `[RECORD]` tenu + `[PLAY]` | LIVE REC : garde ce que joue la MK2 ; mettre GRID sur `off` avant | « Garder dans la DT2 » |
| un bouton tourné | la MK2 sélectionne cette track et apprend la valeur | « Tracks et encodeurs » |
| changement de pattern | la MK2 suit : pattern, banque, tonalité, phrase | « Banques et phrases » |

## Boutons sans rôle

SAMPLING, RESTART, TEMPO, VOLUME, ALL : LED éteintes, sans effet.

## Commandes

| Commande | Effet | Note |
|---|---|---|
| `mr-brain play` | le jeu | « Prise en main » |
| `play --project <fichier>` | charge un projet sans passer par la sélection | « Projets » |
| `play --sim` * | fenêtre à la place de la MK2 | « Sans matériel » |
| `play --synth [--bpm N]` * | horloge interne et synthé à la place de la DT2 | « Sans matériel » |
| `play --random` * | séquenceur à deux voix tiré au hasard dès le lancement | « Sans matériel » |
| `play --dry-run` | sans DT2 : notes affichées dans le terminal | « Sans matériel » |
| `play --show-speed`, `--raw-per-step N` | réglage de la course des encodeurs | « Tracks et encodeurs » |
| `mr-brain convert <doctrine>` | fabrique le projet d'un set | « Projets » |
| `mr-brain clock [--bench-note N]` | tempo lu, régularité de l'horloge, banc d'envoi | « Quantize, swing, note repeat » |
| `mr-brain trackz [--show]` * | façade de l'app miss-track | « Façade de miss-track » |
| `mr-brain list`, `mr-brain spike` | diagnostic de la MK2 : interfaces, LED, décodage | README.md |
