# Vélocité et pression

Les touches de la DT2 ne sentent pas la force : chaque note part à la
vélocité réglée dans le trig. Les pads de la MK2, eux, mesurent en
continu la pression du doigt, sur 4096 niveaux et environ 750 fois par
seconde. mr-brain en tire deux choses. À la frappe, la **vélocité** : la
force du coup, qui règle le volume de la note et tout ce que le preset
de la DT2 lie à la vélocité. Pendant que le pad reste tenu, la
**pression** (aftertouch) : un réglage continu sous le doigt, pour
ouvrir un filtre ou creuser un son après l'attaque.

Exemple : track 9, un preset de basse dont l'aftertouch ouvre le filtre.
Une frappe légère joue la note doucement, filtre fermé. Le doigt reste
posé et appuie : le filtre s'ouvre à mesure. Il relâche la pression sans
lever le doigt : le filtre se referme. Il lève le doigt : la note
s'arrête.

## La vélocité

La vélocité est prise sur la pression la plus forte mesurée dans les
2 ms qui suivent l'attaque. Un pad compte comme frappé au-dessus de
200 sur 4095.

La courbe remonte les frappes légères, pour qu'un jeu doux reste
audible :

| Pression (sur 4095) | Vélocité | Repère |
|---|---|---|
| 200 | 1 | seuil de frappe |
| 240 | 24 | effleurement |
| 400 | 45 | |
| 700 | 64 | frappe légère |
| 1000 | 77 | |
| 1500 | 94 | frappe moyenne |
| 2000 | 107 | |
| 2500 | 117 | frappe franche |
| 3000 et plus | 127 | plein |

Le calcul : part = (pression − 200) / (3000 − 200), puis vélocité =
1 + 126 × part puissance 0,4. À 1500 : part = 1300 / 2800 = 0,464 ;
0,464 puissance 0,4 = 0,736 ; 1 + 126 × 0,736 = 94.

- **La moitié basse de la course donne déjà la moitié haute des
  vélocités** : à 700, soit 18 % de la course, on est à 64. Les nuances
  se jouent surtout dans les frappes légères.
- **Ce que fait la vélocité sur la DT2** dépend du preset : par défaut
  le volume, et tout paramètre que le preset lui assigne.
- **Repeat, arpège, séquence** : la vélocité de chaque coup est la
  pression du pad à cet instant. Appuyer plus fort en tenant accentue
  les coups suivants.
- **Arpège et séquence : la frappe est un plancher** (v0.89.2). Tant
  que le pad est tenu, appuyer plus fort que la frappe monte la
  vélocité ; relâcher le doigt la ramène à celle de la frappe, jamais
  en dessous. Avant, un doigt qui se détendait après l'attaque faisait
  tomber les notes (jusqu'à 20 sur 127 dans les journaux du
  2026-12-29). Le repeat, lui, suit toujours la pression seule.

## La pression (aftertouch)

Elle est toujours active, sans geste ni réglage sur la MK2. Elle part
en aftertouch de canal sur le canal de la track du pad.

**Elle n'agit que si le preset de la DT2 lui assigne des paramètres**,
dans sa page de modulation (comme pour la molette et le breath). Sans
assignation, rien ne s'entend.

| Pression (sur 4095) | Aftertouch envoyé |
|---|---|
| sous 1800 | 0 |
| 2000 | 21 |
| 2400 | 64 |
| 2700 | 95 |
| 3000 et plus | 127 |

Le calcul : 127 × (pression − 1800) / (3000 − 1800). À 2400 :
127 × 600 / 1200 = 64.

- **La frappe n'en envoie pas.** Un pad n'envoie de pression que 120 ms
  après sa note, et seulement au-dessus de 1800. Sans cela, le pic de la
  frappe ouvrirait le filtre à chaque coup.
- **Un appui modéré suffit.** La course utile va de 1800 à 3000, soit
  1 200 unités sur 4095. Un pad tenu sans forcer se mesure entre 1340
  et 2263 : tenu légèrement il n'envoie rien, tenu un peu plus fermement
  il module déjà. Le seuil valait 2350 jusqu'au 2026-12-28 ; il fallait
  alors trop appuyer.
- **Au clavier**, tous les pads jouent la même track : c'est la
  pression la plus forte des pads tenus qui compte. **En `SEQ`**, la
  pression d'un pad de pas tenu est écrite dans le pas (`AT`).
- **Au relâché**, la pression retombe à 0 tout de suite.
- **Pas de pression pendant un repeat ou un arpège** : la pression du
  pad y règle déjà la vélocité des coups.
- Au plus un message toutes les 10 ms par track, et seulement si la
  valeur change : le flux reste léger.

## Recettes

| But | Sur la DT2 | Sur la MK2 |
|---|---|---|
| filtre qui s'ouvre sous le doigt | aftertouch vers la fréquence du filtre, profondeur positive | tenir le pad, appuyer |
| vibrato à la demande | aftertouch vers la profondeur d'un LFO de hauteur | tenir, appuyer en fin de note |
| coup fantôme et coup accentué | vélocité vers le volume (défaut) | frappe légère, frappe franche |
| roulement qui monte | rien | NOTE REPEAT tenu, appuyer de plus en plus fort |

Piège : la pression s'enregistre-t-elle en LIVE REC ? Ce n'est pas
vérifié sur la DT2. Tenir pour acquis seulement les notes, leur
vélocité et les mouvements d'encodeurs.

À essayer : l'aftertouch n'a pas encore été joué avec un preset qui
l'assigne. Les seuils viennent d'une mesure de la MK2 (un seul joueur) ;
ils se règlent dans la config si le geste paraît trop dur ou trop
sensible.

Quoi vérifier : la frappe la plus légère reste audible ; la plus forte
ne sature pas ; frapper un pad ne change pas le timbre, appuyer en le
tenant le change, relâcher la pression le rend.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `velocity.threshold` | pression à partir de laquelle un pad est frappé | 0 à 4095 | 200 |
| `velocity.full_scale` | pression qui donne la vélocité maximale | 0 à 4095 | 3000 |
| `velocity.gamma` | courbe : sous 1, remonte les frappes légères ; 1 : ligne droite | au-dessus de 0 | 0.4 |
| `velocity.window_ms` | fenêtre après l'attaque où la pression maximale est prise | millisecondes | 2.0 |
| `velocity.min`, `velocity.max` | bornes de la vélocité envoyée | 1 à 127 | 1, 127 |
| `aftertouch.delay_ms` | délai après la note avant toute pression | millisecondes | 120 |
| `aftertouch.threshold` | pression à partir de laquelle l'aftertouch part | 0 à 4095 | 1800 |
| `aftertouch.full_scale` | pression qui donne 127 | 0 à 4095 | 3000 |
| `aftertouch.interval_ms` | délai minimal entre deux messages d'une même track | millisecondes | 10 |
