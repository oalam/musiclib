# Le clavier

Jouer une mélodie sur 16 pads pose deux problèmes : savoir quelle note
est sous quel pad, et ne pas jouer faux. Le clavier règle les deux à la
fois. Il range les pads selon la tonalité de la banque en cours :
la tonique est toujours le pad 1, en rouge, et selon la disposition
choisie les pads ne proposent que les notes de la gamme, ou toutes les
notes avec celles de la gamme allumées. On joue sur la track
sélectionnée, comme on jouerait les touches de la DT2 en mode
chromatique, mais avec la force de frappe et la tonalité sous les yeux.

Exemple : banque E en la# phrygien, SELECT + pad 13. L'étiquette dit
`KEYS`, les pads s'allument : pad 1 rouge (la#),
puis les six autres notes du mode phrygien, la tierce en jaune, la
quinte en vert. Chaque frappe joue la track 13 et affiche sa note et son
degré : `Db6 minor 3rd`.

## Entrer, sortir

- Le clavier est le mode du lancement. **PAD MODE** y ramène depuis
  tout autre mode (`SEQ`, `ARPG`, `ASEQ`, synthé) ; sa LED est pleine.
  SHIFT + PAD MODE ouvre le mode `SEQ` (« Le séquenceur SEQ »).
- Le clavier joue la **track sélectionnée** : SELECT + pad pour en
  changer, sans quitter le clavier.
- Une note tenue au moment de la bascule ou d'un changement de track est
  relâchée proprement : pas de note bloquée.

Un cadre entoure l'écran gauche.

## Deux sortes de disposition

![Clavier chromatique en la# phrygien](img/11-clavier-chromatique.png)

**`Chroma`, le clavier chromatique.** Les 16 pads montent par demi-tons
depuis la tonique : pad 1 = tonique, pad 13 = une octave au-dessus
(12 demi-tons), pad 16 = 15 demi-tons.

| Pad | Couleur |
|---|---|
| tonique | rouge |
| note de la gamme | blanc |
| note hors gamme | éteint au repos, blanc à la frappe : elle reste jouable |

À choisir pour les notes de passage, les tranches d'un sample découpé,
ou quand on veut sortir de la gamme.

![Clavier en fa éolien](img/11-clavier-gamme.png)

**Les gammes.** Les pads ne portent que les notes de la gamme, dans
l'ordre : impossible de jouer faux. Avec une gamme de 7 notes, les 16
pads couvrent 2 octaves et 2 notes (16 = 7 + 7 + 2) ; avec la
pentatonique, plus de 3 octaves (16 = 5 + 5 + 5 + 1).

| Pad | Couleur |
|---|---|
| tonique | rouge |
| tierce | jaune |
| quinte | vert |
| autre degré | bleu |

Les trois couleurs dessinent l'accord de tonique : rouge, jaune et vert
ensemble sonnent toujours juste.

## Les dispositions disponibles

| Nom à l'écran | Mode de la banque | Intervalles, en demi-tons depuis la tonique |
|---|---|---|
| `Chroma` | chromatique | tous |
| `Aeolian` | éolien (mineur naturel) | 0 2 3 5 7 8 10 |
| `Phrygian` | phrygien | 0 1 3 5 7 8 10 |
| `Dorian` | dorien | 0 2 3 5 7 9 10 |
| `Harm. min` | mineur harmonique | 0 2 3 5 7 8 11 |
| `Phryg. dom` | phrygien dominant | 0 1 4 5 7 8 10 |
| `Min. penta` | pentatonique mineure | 0 3 5 7 10 |
| `Locrian` | | 0 1 3 5 6 8 10 |
| `Hung. min` | | 0 2 3 6 7 8 11 |
| `Dbl harm.` | | 0 1 4 5 7 8 11 |
| `Blues` | | 0 3 5 6 7 10 |
| `Hirajoshi` | | 0 2 3 7 8 |
| `In-sen` | | 0 1 5 7 10 |
| `Pelog` | | 0 1 3 7 8 |
| `Whole tone` | | 0 2 4 6 8 10 |

Les sept premières sont celles qu'une banque peut déclarer dans le
projet. Les huit suivantes ne sont choisies par aucune banque : elles
ne s'obtiennent qu'au menu GAMME.

## La disposition suit la banque

À chaque changement de banque (annoncé par la DT2, ou choisi par
GROUP), le clavier prend la disposition du mode de la banque et part de
sa tonique. Une banque en fa mineur harmonique donne `Harm. min` depuis
fa ; une banque déclarée chromatique donne `Chroma`.

Le menu GAMME permet d'en choisir une autre. Ce choix tient **jusqu'au
prochain changement de banque** : un changement de pattern dans la même
banque le garde.

Astuce : dans une banque en gamme, passer GAMME sur `Chroma` pour une
phrase qui a besoin d'une note étrangère. Les pads allumés montrent
toujours la gamme de la banque.

## L'octave

**Flèches de transport ◀ ▶** : une octave plus bas, une octave plus
haut, 4 au plus dans chaque sens. La LED de la flèche est pleine du côté
où l'on est décalé, et l'écran droit affiche `oct +1`. Les notes restent
bornées à ce que le MIDI permet (0 à 127). Un changement de banque
remet l'octave à 0.

Au départ, la tonique du pad 1 est dans l'octave de C5 : en la#, c'est
la#5 (note 70).

## Le menu

Cinq entrées, une par bouton d'écran, de gauche à droite :

| Bouton d'écran | Entrée | Ce qu'elle règle |
|---|---|---|
| 1 | GAMME | la disposition du clavier |
| 2 | TRACK | la track sélectionnée |
| 3 | QUANT | la quantize : off, 1/16, 1/8 |
| 4 | PHRASE | la longueur de phrase : 32 ou 64 |
| 5 | DIV | la division du repeat, de l'arpège et du séquenceur, de 1/4 à 1/64 |

- Une entrée a toujours le focus, GAMME au départ ; la LED de son
  bouton est pleine.
- **L'encodeur maître** change sa valeur à chaque cran, tout de suite,
  en boucle (la division s'arrête aux deux bouts). Il n'y a rien à
  valider.
- **L'appui sur l'encodeur maître** passe à l'entrée suivante ; un
  bouton d'écran donne le focus à la sienne.
- La valeur choisie passe 1,5 s dans le bandeau gauche.

Le menu marche aussi en `ARPG` et en `ASEQ` ; en `SEQ`, ses boutons
d'écran sont pris par le séquenceur, l'appui sur l'encodeur maître le
parcourt encore. Un raccourci :
tant que NOTE REPEAT ou PATTERN est tenu, l'encodeur maître règle la
division, quelle que soit l'entrée au focus.

## Ce que la DT2 reçoit

Une note sur le canal de la track sélectionnée, avec sa vélocité, puis
son relâché. Plusieurs pads tenus envoient plusieurs notes, mais une
track audio de la DT2 n'en joue qu'une : la dernière frappée coupe la
précédente. Pour un accord, il faut l'arpéger (« L'arpégiateur ») ou
jouer une track du synthé (« Le synthé »).

Piège : le nom de note affiché suppose que la track n'est pas
transposée sur la DT2. Avec un `TUNE` différent de 0, ce qu'on entend
est décalé d'autant.

Quoi vérifier : le pad rouge joue la tonique annoncée par la banque ; en
gamme, monter les pads un à un joue la gamme sans trou ; ◀ ▶ déplace
d'une octave juste ; changer de banque sur la DT2 recolore le clavier.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `layouts` | les dispositions du clavier : `name`, `short`, `kind` (chromatique ou gamme), `mode`, `intervals` | une entrée par disposition | 15 dispositions |
