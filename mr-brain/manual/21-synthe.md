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
quatre noires. SELECT + pad 13 sur la MK2, PAD MODE : les pads sont un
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

- **SELECT + pad 13** (ou 14) choisit la track, **PAD MODE** donne le
  clavier. Clavier, `ARPG`, `ASEQ` et note repeat jouent alors la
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

Sur une track au synthé, la MK2 ne règle plus la DT2 : elle pilote la
fenêtre de l'app. Les 8 boutons d'écran choisissent ce qu'on regarde,
les 8 encodeurs tournent ce qui est affiché. Les deux écrans de la MK2
recopient ceux de la fenêtre : la page, ses 8 cases et leurs valeurs,
le nom du patch de chaque partie. On règle sans regarder le Mac.

Pour cela l'app doit être lancée avant `mr-brain`. Si elle est fermée,
les écrans de la MK2 écrivent seulement le nom des 8 zones.

Exemple : SELECT + pad 13, bouton d'écran 4. La fenêtre affiche le
filtre 1 de la partie 1. L'encodeur 1 tourne sa fréquence. Bouton 4
encore : filtre 2. Encore : résonateur.

**Déclarer la track.** Une track 13 ou 14 n'est « au synthé » que si la
banque le dit, dans le front matter `mrbrain:` de la doctrine du set,
puis `mr-brain convert` :

```yaml
    B-FLATIRON:
      title: Flatiron
      ...
      synth: [13]        # ou [13, 14]
```

Sans la clé `synth`, la track reste une track audio : encodeurs en CC
de la DT2, boutons d'écran au menu. `play --synth` (sans DT2) met
toujours les deux tracks au synthé.

| Geste | Effet dans l'app |
|---|---|
| SELECT + pad 13, ou 14 | partie 1, ou partie 2, visée |
| bouton d'écran 1 à 8 | zone `OP`, `MATRIX`, `SRC`, `FILTER`, `AMP`, `ENV`, `LFO`, `FX` |
| le même bouton encore | exemplaire ou module suivant de la zone (filtre 1, filtre 2, résonateur) |
| encodeur 1 à 8 | case 1 à 8 de la page affichée. Réglage continu : 1,86 tour pour toute la plage tourné lentement, un demi tour tourné vite, la même accélération que pour les CC de la DT2. Réglage à choix : 16 crans par tour, sans accélération |
| SHIFT + encodeur | réglage fin, sans accélération : 8 tours pour la plage d'un réglage continu ; `TUNE` et `PIT` au centième |
| BROWSE ◀ ▶ | page précédente, suivante (`OP1`, `OP1ENV`, `OP1MUT`) |

- Le bouton d'écran de la zone choisie est allumé plein, son nom est en
  vidéo inverse sous l'écran.
- Le menu (GAMME, TRACK, QUANT, PHRASE, DIV) se choisit alors par
  l'appui sur l'encodeur maître seulement.
- En `ASEQ`, les pages `SEQ`, `VOX` et `TIME` gardent leurs encodeurs.
  Un bouton d'écran passe à la page du synthé ; BROWSE revient à `SEQ`
  ou à `VOX`.
- SOLO verrouillé, PATTERN tenu en `ARPG` et la sélection de projet
  gardent leurs gestes.
- Ces commandes ne passent pas par la DT2 : elles vont droit au port
  `miss-tables`, sur son canal 16. Rien n'est écrit dans le pattern.

### Le calque : régler le synthé sans quitter sa track

Choisir la track 13 emmène tout avec elle : les pads deviennent le
clavier du synthé, et il faut que la banque la déclare. Or la DT2 joue
souvent le synthé toute seule, par son pattern, pendant que les mains
sont sur le kit. Le bouton SCENE sert à ça : il pose un **calque** du
synthé sur la MK2. Les boutons d'écran, les encodeurs, BROWSE et les
écrans passent à l'app ; les pads, la track sélectionnée, le mode et
les mutes ne bougent pas.

Exemple : track 3 sélectionnée, les pads jouent le kit. SCENE, bref :
sa LED s'allume, les écrans montrent l'app. Bouton d'écran 4,
encodeur 1 : le filtre de la partie 1 s'ouvre pendant que le kit joue.
SCENE, bref : la MK2 est rendue. Pour une seule retouche : SCENE tenu,
encodeur 1 tourné, SCENE relâché.

| Geste | Effet |
|---|---|
| SCENE, bref (moins de 300 ms, rien d'autre) | allume le calque, ou l'éteint |
| SCENE tenu + bouton d'écran, encodeur ou BROWSE | calque le temps de l'appui ; au relâché il revient à ce qu'il était |
| SHIFT + SCENE, calque allumé | passe à l'autre partie |

- Le calque vise la partie 1 la première fois, puis la dernière
  choisie. La partie se lit sur l'écran de l'app.
- Il s'ouvre même sur une banque sans clé `synth` : on prépare un son
  avant la banque suivante.
- Calque allumé sur une track au synthé, c'est la partie du calque qui
  compte, pas celle de la track.
- En `ASEQ`, le calque prend les encodeurs et BROWSE aux pages `SEQ`,
  `VOX` et `TIME`, qui reviennent telles quelles calque éteint. Un pad
  de pas tenu garde ses encodeurs.
- Le calque s'éteint à l'arrêt de `mr-brain`.

### Choisir un patch

Changer de patch se fait aussi depuis la MK2, avec le bouton BROWSE
(app `miss-tables` v0.72.0 ou plus) : tant qu'il est tenu, l'écran
gauche montre les patchs
d'une famille (un dossier de `patches/` : `acid`, `bass`, `pad`…),
l'encodeur maître passe de l'un à l'autre et chaque patch est chargé au
passage, pour l'entendre. Il vaut pour la partie visée : celle de la
track au synthé, ou celle du calque.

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
- Hors du synthé (track audio, calque éteint), BROWSE ne fait rien et
  l'écran écrit `BROWSE: no synth`.
- Ne pas confondre avec BROWSE ◀ ▶, les deux flèches qui changent de
  page.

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
- **Le kit sur la track 13.** PAD MODE revient au kit `MPC`, dont les
  pads visent d'autres tracks : pour le synthé, rester en clavier.
- **Les boutons `ALL` et `AUTO WRITE`** ne choisissent plus rien : les
  tracks 17 et 18 (`SYN 1`, `SYN 2`) ont été retirées en v0.70.0.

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
