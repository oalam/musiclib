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
- Les 8 encodeurs de la MK2 envoient encore les CC des pages de la DT2,
  qui ne règlent rien sur une track MIDI. Les zones du synthé aux
  boutons d'écran ne sont pas codées (SPEC.md, « Cibles non codées »).
- L'app ne lit pas encore de CC : les macros commandées en MIDI et
  l'état rappelé par pattern sont à venir dans `miss-tables`.

## Pièges

- **Rien ne sonne.** L'app doit être ouverte avant `mr-brain play` : le
  port `miss-tables` s'ouvre au lancement, et `play` écrit s'il manque.
- **La track joue un sample au lieu du synthé.** Elle n'est pas en
  machine MIDI dans ce pattern : la machine se choisit par pattern.
- **Les deux tracks jouent le même son.** Tant que la partie 2 n'a pas
  de patch, l'app joue tous les canaux sur la partie 1.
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
