# Perform

Certains gestes de set portent sur plusieurs tracks à la fois : fermer
le filtre de tout le haut du spectre, noyer les percussions dans la
réverbe, baisser trois tracks ensemble avant un retour. Sur la DT2, cela
passe par CTRL-ALL, qui prend toutes les tracks, ou par des gestes track
à track. Le mode perform de la MK2 est entre les deux : on choisit un
groupe de tracks en tapant leurs pads, et les 8 encodeurs agissent sur
tout le groupe d'un seul mouvement. L'étiquette affiche `SOLO`, du nom
du bouton qui l'ouvre.

Exemple : SOLO. Les pads passent au bleu très faible. Un tap sur les
pads 5, 6 et 7 : ils deviennent verts. `CUT` tourné vers le bas : les
filtres des tracks 5, 6 et 7 se ferment ensemble, aucune note ne part.
SHIFT tenu, `REV` monté : la réverbe gonfle sur les trois ; SHIFT
relâché, elle retombe. SOLO : retour au kit.

![SOLO : pads 3 et 7 dans le groupe](img/15-perform.png)

## Le geste

| Geste | Effet |
|---|---|
| SOLO | entre en perform ; LED pleine |
| tap sur un pad | ajoute sa track au groupe ; un second tap la retire |
| encodeur | règle le paramètre sur toutes les tracks du groupe |
| SHIFT + encodeur | réglage temporaire sur tout le groupe, rendu au relâché |
| SOLO, ou PAD MODE | sort ; le groupe est vidé, les pads rejouent |

- **Les pads ne jouent plus.** Pad n = track n, quelle que soit la
  disposition d'avant ; le pad 16 est refusé.
- **Rien à tenir** : le groupe reste formé tant qu'on est en perform.
- **Groupe vide** : les encodeurs règlent la track sélectionnée, comme
  d'habitude.
- **PAD MODE sort sans changer la disposition** : on retrouve le kit ou
  le clavier qu'on avait.
- SELECT + pad et MUTE + pad gardent leur rôle.

## Ce qu'on voit

| Où | Quoi |
|---|---|
| pads | bleu très faible : hors groupe ; vert vif : dans le groupe |
| écran gauche | `x3 5` : groupe de 3 tracks, dont la première est la 5 |
| bas des écrans | les jauges de la première track du groupe |

## Ce que fait un encodeur sur un groupe

Chaque track du groupe reçoit le même mouvement, appliqué à sa propre
valeur : les tracks bougent ensemble, **en gardant leurs écarts**. Si
`CUT` vaut 90 sur la track 5 et 60 sur la track 6, dix crans vers le bas
donnent 80 et 50.

- Les valeurs restent après la sortie de perform.
- Une track arrivée en butée (0 ou 127) y reste pendant que les autres
  continuent : l'écart se resserre, et ne revient pas en sens inverse.
- `FBK` est global : il ne part qu'une fois, quel que soit le groupe.
- `PB` (SHIFT tenu) part sur toutes les tracks du groupe et revient au
  centre sur chacune.

Piège : la jauge affichée est celle de la première track du groupe
seulement. Les autres peuvent être ailleurs, voire hors prise après un
changement de pattern.

## En LIVE REC

Toutes les tracks du groupe reçoivent leurs messages, et la DT2 les
enregistre toutes : un mouvement de filtre sur trois tracks se grave en
p-locks sur les trois, en un seul passage.

## Recettes

| But | Groupe | Encodeur |
|---|---|---|
| fermer le haut avant un retour | charleys, cymbales, bruits | `CUT` vers le bas, SHIFT tenu : tout revient au relâché |
| noyer les percussions | snare, perc, charleys | `REV` |
| salir le rythme | kick, snare, charleys | `SRR` ou `BR` |
| baisser les mélodies sous une voix | identités, séquence | `LVL` |
| chute de hauteur collective | tout sauf le kick | `PB`, SHIFT tenu |

Quoi vérifier : SOLO, taps sur les pads 3 et 7, `CUT` tourné : le filtre
des tracks 3 et 7 bouge, aucune note ne sonne ; un second tap sur le
pad 7 le retire du groupe ; PAD MODE rend les pads au jeu.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `leds.perform_idle` | couleur d'un pad hors groupe | rouge, vert, bleu | 0, 0, 40 |
| `leds.perform_on` | couleur d'un pad du groupe | rouge, vert, bleu | 0, 255, 0 |
