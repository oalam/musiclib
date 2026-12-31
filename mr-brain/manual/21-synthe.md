# Le synthé

`miss-tables` est le synthé à tables d'onde qui tourne sur le Mac. Il a
deux parties : deux sons complets, chacun avec son patch et son canal
MIDI. Pour le jouer, on ne lui donne pas de track à part : ce sont deux
tracks de la DT2, la 13 et la 14, qu'on passe en machine MIDI. Une
track MIDI ne lit pas de sample ; ses trigs envoient des notes, et ses
réglages envoient des CC. La DT2 séquence donc le synthé comme elle
séquence un charley : les notes, les verrous par pas et les changements
de pattern restent dans le projet de la DT2.

`mr-brain` est le fil entre les deux. La DT2 n'est reliée qu'à lui ; il
recopie vers l'app ce que la DT2 émet pour le synthé, avec son horloge.

À essayer : le relais est codé et couvert par des tests, et les sondes
sur la DT2 sont passées, mais l'ensemble n'a pas encore été joué avec
la MK2.

Exemple : l'app `miss-tables` ouverte, puis `mr-brain play`. Sur la
DT2, pattern G16 à 120 BPM, track 13 en machine MIDI sur le canal 13,
quatre trigs aux pas 1, 5, 9 et 13. PLAY : la partie 1 du synthé joue
quatre noires. SELECT + pad 13 sur la MK2 : les pads sont un
clavier, une frappe sonne dans le synthé. PATTERN, trois pads tenus :
la partie 1 arpège, calée sur le kick. La DT2 en LIVE REC garde ce que
l'arpège joue.

## Préparer la DT2

| Réglage | Où | Valeur |
|---|---|---|
| track 13 en machine MIDI | `[FUNC] + [SRC]`, machine MIDI, `[YES]` | partie 1 |
| canal de la track | `[SRC]`, `CHAN` | 13 (14 pour la track 14, partie 2) |
| sortie MIDI | `SETTINGS > MIDI CONFIG > PORT CONFIG`, `OUTPUT TO` | `USB` ou `MIDI+USB` |
| Program Change | `SETTINGS > MIDI CONFIG > SYNC` | envoi activé |
| un CC par réglage | `[FLTR]` (`VAL1` à `VAL8`), `[AMP]` (`VAL9` à `VAL16`) | à assigner |

Une track 13 ou 14 laissée en sample reste une track audio ordinaire :
la DT2 n'émet rien sur son canal, rien ne part au synthé.

## Ce que mr-brain recopie

| Ce que la DT2 émet | Ce qui part à l'app |
|---|---|
| l'horloge, Start, Stop, Continue | recopiés : les effets calés au tempo suivent la DT2 |
| notes des canaux 13 et 14 | recopiées, même canal |
| CC, pitch bend, pression des canaux 13 et 14 | recopiés |
| Program Change, quel que soit son canal | recopié |
| tout le reste (mutes, boutons des autres tracks) | rien |

- Les canaux sont ceux de `synth.channels` dans la config ; ils doivent
  être ceux des parties dans l'app (`CH 1`, `CH 2`).
- Le Program Change part environ 11 tops avant la barre où le pattern
  change. L'app n'en fait rien pour l'instant.

## Jouer le synthé depuis la MK2

- **SELECT + pad 13** (ou 14) choisit la track, le clavier `KEYS` la
  joue. Clavier, `ARPG`, `ASEQ` et note repeat jouent alors la
  partie.
- **Le chemin d'une note** : MK2, `mr-brain`, DT2, puis retour par
  `mr-brain` vers l'app. La DT2 renvoie par l'USB toute note reçue sur
  le canal d'une track MIDI, en 1 ms environ. `mr-brain` n'envoie donc
  pas la note lui-même à l'app : elle sonnerait deux fois.
- **Pitch bend et pression** : la DT2 ne les renvoie pas. `mr-brain`
  les envoie aux deux, à la DT2 et à l'app.
- **MUTE + pad 13** coupe la track sur la DT2 : ses trigs se taisent,
  la partie aussi.
- **Deux voix d'`ASEQ`** : A sur la track 13, B sur la 14, chacune dans
  son patch (« Le séquenceur »).

## Les réglages du son

- Un CC assigné à un `VAL` de la track part avec ses trigs. Un verrou
  sur un pas envoie sa valeur avec la note du pas ; la valeur de la
  track revient au trig suivant. Le CC n'est émis que s'il change.
- Un CC reçu par la DT2 sur un `VAL` assigné devient la valeur de la
  track : il ressort vers l'app et reste dans le pattern.
- L'app ne lit pas encore ces CC : les macros commandées en MIDI et
  l'état rappelé par pattern sont à venir dans `miss-tables`.

## Régler le patch depuis la MK2

La DT2 joue souvent le synthé toute seule, par son pattern, pendant que
les mains sont sur une autre track. Le bouton SCENE pose un **calque** du synthé
sur la MK2 : les 8 boutons d'écran choisissent ce qu'on regarde dans la
fenêtre de l'app, les 8 encodeurs tournent ce qui est affiché, et les
deux écrans de la MK2 recopient ceux de la fenêtre (la page, ses
8 cases et leurs valeurs, le nom du patch de chaque partie). Les pads,
la track sélectionnée, le mode et les mutes ne bougent pas. On règle
sans regarder le Mac et sans quitter ce qu'on joue.

Le calque est le seul accès : choisir la track 13 ou 14 ne l'ouvre pas.
Ces deux tracks se règlent comme les autres, en CC de la DT2.

Pour cela l'app doit être lancée avant `mr-brain`. Si elle est fermée,
les écrans de la MK2 écrivent seulement le nom des 8 zones.

Exemple : track 3 sélectionnée, les pads jouent son clavier. SCENE, bref :
sa LED s'allume, les écrans montrent l'app. Bouton d'écran 4 : le
filtre 1 de la partie 1. Encodeur 1 : sa fréquence s'ouvre pendant que
la track 3 joue. Bouton 4 encore : filtre 2. SCENE, bref : la MK2 est
rendue. Pour une seule retouche : SCENE tenu, encodeur 1 tourné, SCENE
relâché.

| Geste | Effet |
|---|---|
| SCENE, appuyé puis relâché sans rien d'autre | allume le calque, ou l'éteint |
| SCENE tenu + bouton d'écran, encodeur ou BROWSE | calque le temps de l'appui ; au relâché il revient à ce qu'il était |
| SHIFT + SCENE, calque allumé | passe à l'autre partie |

Calque allumé :

| Geste | Effet dans l'app |
|---|---|
| bouton d'écran 1 | page `PERF` des macros (LED pleine tant qu'elle est affichée) |
| bouton d'écran 2 à 8 | zone `SRC`, `FLTR`, `AMP`, `FX`, `MOD`, `OP`, `MTRX` : l'ordre des touches du Digitone, le même qu'en mode `SEQ` ; `MOD` parcourt `ENV` 1 à 3 puis `LFO`, `STEPS`, `MOD` |
| le même bouton encore | exemplaire ou module suivant de la zone (filtre 1, filtre 2, résonateur) |
| encodeur 1 à 8 | case 1 à 8 de la page affichée. Réglage continu : 1,86 tour pour toute la plage tourné lentement, un demi tour tourné vite, la même accélération que pour les CC de la DT2. Réglage à choix : 16 crans par tour, sans accélération |
| SHIFT + encodeur | réglage fin, sans accélération : 8 tours pour la plage d'un réglage continu ; `TUNE` et `PIT` au centième |
| CONTROL tenu + encodeur | ce que la case porte, un cran à la fois, 16 crans par tour : l'effet d'une case `FX`, le dossier de tables sur `TBL`, l'octave sur `TUNE` et `PIT`, la source d'une route de la matrice. Sans effet ailleurs (app `miss-tables` v0.78.0 ou plus) |
| AUTO WRITE tenu + encodeur | viser en tournant : sur une page `LFOn`, AUTO WRITE tenu arme la visée (`LFO1 DEST ?` au bandeau) ; un bouton d'écran ou BROWSE ◀ ▶ change de page, le premier encodeur tourné fait de sa case la cible du LFO, la page du LFO revient. Relâcher pour doser `DEP` (app `miss-tables` v0.87.0 ou plus) |
| BROWSE ◀ ▶ | page précédente, suivante (`OP1`, `OP1ENV`, `OP1MUT`) |

- **Poser un effet** : bouton d'écran 5 (page `FX`), CONTROL tenu,
  encodeur de la case tourné jusqu'à l'effet voulu (`FILT`, `KILL`,
  `LOFI`…, `OFF` pour le retirer). CONTROL relâché, le même encodeur
  le dose. L'effet n'est gardé dans le patch que par `Cmd` + `S` au
  clavier du Mac.
- Le calque vise la partie 1 la première fois, puis la dernière
  choisie. La partie se lit sur l'écran de l'app.
- Le bouton d'écran de la zone choisie est allumé plein, son nom est en
  vidéo inverse sous l'écran.
- Le menu (GAMME, TRACK, QUANT, PHRASE, DIV) se choisit alors par
  l'appui sur l'encodeur maître seulement.
- En `ASEQ`, le calque prend les encodeurs et BROWSE aux pages `SEQ`,
  `VOX` et `TIME`, qui reviennent telles quelles calque éteint. Un pad
  de pas tenu garde ses encodeurs.
- SOLO verrouillé, PATTERN tenu en `ARPG` et la sélection de projet
  gardent leurs gestes.
- Ces commandes ne passent pas par la DT2 : elles vont droit au port
  `miss-tables`, sur son canal 16. Rien n'est écrit dans le pattern.
- Le calque s'éteint à l'arrêt de `mr-brain`.

**La clé `synth` d'une banque.** Dans le front matter `mrbrain:` de la
doctrine du set, `synth: [13]` (ou `[13, 14]`) dit que la track est une
track MIDI dans cette banque. Elle n'ouvre plus rien sur la MK2 ; elle
sert à ne pas prendre les verrous de CC de cette track pour un bouton
tourné sur la DT2.

### Choisir un patch

Changer de patch se fait aussi depuis la MK2, avec le bouton BROWSE
(app `miss-tables` v0.72.0 ou plus) : tant qu'il est tenu, l'écran
gauche montre les patchs
d'une famille (un dossier de `patches/` : `acid`, `bass`, `pad`…),
l'encodeur maître passe de l'un à l'autre et chaque patch est chargé au
passage, pour l'entendre. Il vaut pour la partie visée par le calque.

| Geste | Effet |
|---|---|
| BROWSE tenu | la liste des patchs de la famille s'affiche |
| BROWSE tenu + encodeur maître | patch précédent ou suivant, chargé à chaque cran |
| BROWSE tenu + flèche ◀ ▶ sous l'encodeur maître | premier patch de la famille précédente ou suivante |
| BROWSE relâché | la liste se ferme, le patch reste |

- Les flèches sautent le dossier `essais`.
- La liste tourne en boucle. Les retouches non sauvées du patch
  quitté sont perdues.
- Les flèches ne font rien si BROWSE n'est pas tenu.
- Calque éteint, BROWSE ne fait rien et
  l'écran écrit `BROWSE: no synth`.
- Ne pas confondre avec BROWSE ◀ ▶, les deux flèches qui changent de
  page.

### Un patch par pattern

Sur la DT2, changer de pattern change les samples : chaque pattern a
ses sons. Le synthé, lui, garde le patch qu'on lui a donné, quel que
soit le pattern. `mr-brain` comble ce manque : il retient, pour chaque
pattern de la DT2, quel patch joue sur la track 13 et lequel sur la
track 14, et il les fait charger par l'app au moment où la DT2 change
de pattern. Le son du synthé suit alors le set comme les samples.

À essayer : codé et couvert par des tests, jamais joué avec l'app ni la
DT2.

Exemple : la DT2 joue A12. Calque du synthé, BROWSE tenu, on choisit
`pad/brume` pour la partie 1 ; SHIFT + SCENE, BROWSE tenu, `lead/corne`
pour la partie 2. BROWSE toujours tenu, un appui sur l'encodeur
maître : l'écran écrit `A12 SAVED`. On passe à A13 sur la DT2, on y
choisit d'autres patchs sans les ranger. Retour à A12 : à la première
barre de A12, `pad/brume` et `lead/corne` reviennent.

| Geste, calque du synthé allumé | Effet |
|---|---|
| BROWSE tenu + appui sur l'encodeur maître | range les patchs en place des deux parties pour le pattern en cours ; l'entrée d'avant est remplacée |
| BROWSE tenu + ERASE | retire l'entrée du pattern en cours |

**Ce qui est rangé.** Le nom du patch de chaque partie allumée, rien
d'autre : ni les retouches, ni les macros, ni le bus. Les valeurs des
macros restent dans le pattern de la DT2 (les `VAL` de la track MIDI).
Le bus vient des patchs : si un seul des deux en porte un, c'est le
sien ; si les deux en portent, celui de la partie 1.

**Rien ne s'écrit sans le geste.** Parcourir les patchs en jeu ne
touche pas à ce qui est rangé : au prochain passage sur le pattern, les
patchs rangés reviennent.

**Quand le patch change.** La DT2 annonce le pattern suivant un peu
avant la barre (11 tops, soit 0,16 s à 170 BPM). `mr-brain` fait
préparer les patchs à cet instant et les fait jouer à la barre, celle
où le compteur de phrases repart. Les notes de la partie sont coupées à
la barre ; les échos et la réverbe continuent. Transport arrêté, le
changement est immédiat.

| Cas | Ce qui se passe |
|---|---|
| pattern sans entrée | les patchs en place sont gardés |
| partie 2 éteinte au rangement | seule la track 13 entre dans l'entrée ; au rappel, la partie 2 garde ce qu'elle a |
| patch déjà en place | rien n'est envoyé, les notes ne sont pas coupées |
| deux changements de pattern avant la barre | le dernier l'emporte |

**Ce que l'écran en dit.** Sur la page des macros (SCENE), `mr-brain`
écrit à droite du nom de chaque patch le pattern de la DT2 et l'état de
la partie :

| Étiquette | Sens |
|---|---|
| `G16 SAVED` | le patch en place est celui rangé pour ce pattern |
| `G16 UNSAVED` | rien n'est rangé pour cette partie sur ce pattern, ou un autre patch que celui en place |
| `NO PATTERN` | la DT2 n'a pas encore annoncé de pattern |
| nom du patch en vidéo inverse | la partie visée : celle que BROWSE et les boutons d'écran règlent (l'étiquette, elle, n'est jamais inversée) |
| carré en haut à droite de l'écran | la partie vient de recevoir une note d'une track MIDI de la DT2 (0,2 s par note) |

L'étiquette de la partie 1 disparaît tant que la liste des patchs
occupe l'écran gauche (BROWSE tenu). Elle ne dit rien des retouches du
patch : seul son nom est comparé.

Messages, en haut de l'écran gauche pendant 1,5 s (v0.89.1 ; avant,
dans la console seulement) :

| Message | Sens |
|---|---|
| `A12 SAVED` | entrée écrite |
| `A12 SAVED (PATCH NOT SAVED)` | entrée écrite, mais un des patchs a des retouches non sauvées : c'est le fichier, sans les retouches, qui reviendra. `Cmd` + `S` au Mac pour les garder |
| `SYN2: NOT IN PATCHES` | le patch de la partie 2 ne vient pas du dossier `patches/` : rien n'est écrit |
| `NO SYNTH` | l'app ne répond pas (pas lancée, ou lancée après `mr-brain`) |
| `NO PATTERN` | la DT2 n'a pas encore annoncé de pattern depuis le lancement : en changer une fois |
| `A12 ERASED`, `A12: NO ENTRY` | entrée retirée ; rien à retirer |

Le fichier est `mr-brain/projects/<set>.patterns.yaml`, à côté du
projet. Il se lit et se corrige à la main :

```yaml
A12:
  13: pad/brume
  14: lead/corne
B03:
  14: lead/corne
```

Il n'est pas commité par le geste : `git add` et `git commit` à la
main, comme pour le projet.

- Lancer l'app avant `mr-brain`, patch de la partie 1 pris dans
  `patches/` : au chargement du projet, `mr-brain` fait lire une fois
  tous les patchs rangés, pour que les grosses tables d'onde soient
  déjà en mémoire. Sans cela, le premier rappel d'un patch à table de
  fichier arrive jusqu'à 0,25 s après la barre.
- Sans DT2 (`play --synth` seul), il n'y a pas de changement de
  pattern, donc pas de rappel.
- Si le son du synthé disparaît à un changement de pattern, regarder
  d'abord le volume des entrées L/R de la DT2 : il est réglé par
  pattern, dans la DT2.

### Plan d'essai des patchs par pattern

Les patchs par pattern tiennent sur trois morceaux qui n'ont jamais
été joués ensemble : la règle du bus dans l'app, le rangement depuis la
MK2, le rappel au changement de pattern. Ce plan les essaie dans cet
ordre, parce que chaque groupe suppose que le précédent marche. Il
sert au premier essai sur la machine ; une fois passé, les résultats
vont dans `ARBITRAGES.md` (slice 39, et slice 28 de `miss-tables`) et
cette section peut être retirée.

Versions essayées : `miss-tables` v0.81.0, `mr-brain` v0.89.1. Noter
surtout ce qui s'écarte de la colonne « Attendu ».

**1. L'app seule : la règle du bus.** Sans MK2 ni DT2, au clavier du
Mac.

| Geste | Attendu |
|---|---|
| partie 1 : un patch sans bus (`bass/sub`) ; partie 2 : un patch à delay ou réverbe réglés | le bus prend les réglages du patch de la partie 2 |
| partie 1 : un autre patch qui porte un bus (`lead/hoover`) | le bus passe à celui de la partie 1 |
| partie 1 : de nouveau un patch sans bus | le bus revient à celui de la partie 2 |
| les deux parties sur des patchs sans bus | le bus revient aux défauts (réverbe de 3 s) |
| retoucher la page `FX.REV` en visant la partie qui ne porte pas le bus, puis sauver chacun des deux patchs | la retouche est écrite dans le patch qui fait foi, pas dans l'autre |

À écouter : le retour aux défauts quand on charge un patch sans bus.
C'est le changement de comportement le plus sensible ; noter s'il gêne
à l'usage.

**2. Ranger depuis la MK2.** Préparation, dans cet ordre : l'app
d'abord, avec un patch de `patches/` dans la partie 1 ; puis
`mr-brain play` avec le projet ; sur la DT2, envoi des Program Change
sur le canal 16, et un changement de pattern (sinon l'écran écrit
`NO PATTERN`).

| Geste | Attendu |
|---|---|
| SCENE, BROWSE tenu, un patch pour la partie 1 ; SHIFT + SCENE, de même pour la partie 2 | les patchs changent, comme avant |
| BROWSE tenu + appui sur l'encodeur maître | `A12 SAVED` (le pattern en cours) |
| ouvrir `mr-brain/projects/<set>.patterns.yaml` | l'entrée y est, avec les deux noms |
| regarder la page des macros (SCENE) | `A12 SAVED` à droite des deux noms, le nom du patch de la partie visée en vidéo inverse ; un autre patch parcouru : `A12 UNSAVED` |
| retoucher un patch sans le sauver, puis ranger | `A12 SAVED (PATCH NOT SAVED)` |
| BROWSE tenu + ERASE | `A12 ERASED`, l'entrée a quitté le fichier, la boucle de gestes n'est pas vidée |
| ranger avec l'app fermée | `NO SYNTH` |

À juger : l'appui sur l'encodeur maître sous BROWSE tenu est-il un bon
geste, ou part-il par mégarde en parcourant les patchs ?

**3. Le rappel au changement de pattern.** Des patchs différents
rangés sur deux patterns (A12 et A13), transport lancé.

| Geste | Attendu |
|---|---|
| passer de A12 à A13 sur la DT2 | les patchs de A13 arrivent à la barre où la DT2 change, ni avant ni après |
| passer sur un pattern sans entrée | les patchs en place restent |
| revenir sur un pattern dont les patchs sont déjà en place | aucune note coupée |
| parcourir d'autres patchs sans ranger, quitter le pattern, y revenir | les patchs rangés reviennent |
| changer deux fois de pattern avant la barre | seul le dernier compte |
| transport arrêté, changer de pattern | changement immédiat |

À écouter :

- **L'instant.** La première note du nouveau pattern sonne-t-elle avec
  le nouveau patch ? C'est le point le plus incertain.
- **Les queues.** Les notes sont coupées à la barre, les échos et la
  réverbe continuent. Si le bus change au même instant, la queue
  change de couleur : noter si cela s'entend comme un défaut.
- **Les gros patchs.** `fx/boucle`, `exp/maree` et `exp/bugle` ont des
  tables de fichier lourdes. Ils doivent arriver à l'heure si l'app
  tournait avant `mr-brain`. Refaire l'essai en lançant `mr-brain`
  avant l'app : le premier rappel peut arriver jusqu'à 0,25 s après la
  barre.

**4. Deux pièges connus.**

- Son du synthé perdu au changement de pattern : le volume des entrées
  L/R de la DT2, réglé par pattern dans la DT2, avant de soupçonner le
  rappel.
- Patch changé au clavier du Mac : `mr-brain` le voit en moins d'une
  seconde ; repasser sur le pattern doit remettre le patch rangé.

**5. Régression, en passant.** Les slices 24, 26 et 27 de
`miss-tables` n'ont pas été écoutées non plus, et la 27 a changé le
calcul des cycles en profondeur. Un patch connu qui ne sonne plus
pareil peut venir de là plutôt que de la règle du bus : noter son nom.

## Pièges

- **Rien ne sonne.** L'app doit être ouverte avant `mr-brain play` : le
  port `miss-tables` s'ouvre au lancement, et `play` écrit s'il manque.
- **La track joue un sample au lieu du synthé.** Elle n'est pas en
  machine MIDI dans ce pattern : la machine se choisit par pattern.
- **Les deux tracks jouent le même son.** Tant que la partie 2 n'a pas
  de patch, l'app joue tous les canaux sur la partie 1.
- **Les boutons d'écran posent encore le focus du menu.** La banque en
  cours ne déclare pas la track (`synth:`), ou la DT2 n'a pas encore
  envoyé de Program Change : sans banque connue, la track est audio.
  Choisir la banque par GROUP, ou attendre le premier changement de
  pattern.
- **L'écran de la MK2 montre `FILTER`, la fenêtre autre chose.** Rien ne
  revient de l'app : un module choisi au clavier du Mac ne se voit pas
  sur la MK2.
- **Écrire des pas pour le synthé** : SELECT + pad 13 ou 14, puis
  SHIFT + PAD MODE. La séquence est celle de la partie, les boutons
  d'écran 2 à 8 ouvrent ses zones sans quitter `SEQ` (« Le séquenceur
  SEQ »).
- **Le bouton `ALL`** ne choisit plus rien : les tracks 17 et 18
  (`SYN 1`, `SYN 2`) ont été retirées en v0.70.0. `AUTO WRITE` sert
  depuis la v0.90.0 à viser la cible d'un LFO.
- **AUTO WRITE tenu hors d'une page `LFOn`** : rien ne s'arme, les
  encodeurs règlent leurs cases comme d'habitude. La MK2 n'a pas
  d'encodeurs sensibles au toucher : tenir l'encodeur `DEST` ne vise
  rien.

## Recettes

- **Une basse écrite, un lead joué** : trigs et verrous sur la track 13
  dans la DT2 ; track 14 choisie sur la MK2, clavier ou `ARPG` par
  dessus.
- **Garder une ligne jouée** : DT2 en LIVE REC, track 13 choisie,
  `ARPG` tenu sur une phrase. La DT2 écrit les notes dans le pattern.
- **Faire pomper le synthé par le kick** : dans la DT2, routage du
  compresseur sur `IN L/R`, la sortie du synthé branchée aux entrées.
- **Sans DT2** : `mr-brain play --sim --synth` envoie tout à l'app, les
  tracks 13 et 14 sur les canaux des deux parties (« Sans matériel »).

## Réglages

| Clé de la config | Valeur | Rôle |
|---|---|---|
| `synth.channels` | `[13, 14]` | canaux relayés vers l'app : partie 1, partie 2 |
| `sim.synth_port` | `miss-tables` | nom du port MIDI de l'app |
