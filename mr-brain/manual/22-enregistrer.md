# Garder dans la DT2

mr-brain ne garde rien de ce qui est joué. Il n'a ni pattern ni
mémoire de notes : une frappe part vers la DT2 et c'est tout. La boucle
de gestes rejoue bien ce que font les mains, mais c'est un brouillon
perdu à l'extinction. Ce qui doit rester doit être écrit dans le
pattern de la DT2, et c'est elle qui s'en charge, avec son propre
enregistrement en temps réel : le LIVE REC.

Cela marche sans rien de particulier parce que la DT2 ne reçoit que du
MIDI ordinaire. Une note envoyée par la MK2 est pour elle une touche
enfoncée ; un encodeur tourné sur la MK2, un de ses boutons tourné. En
LIVE REC, elle écrit donc les notes en **trigs** (un pas du pattern qui
déclenche le son) et les réglages en **p-locks** (une valeur de
paramètre attachée à un pas). Qu'une note vienne d'un doigt, du note
repeat, de l'arpège ou du séquenceur ne fait aucune différence pour
elle. Une fois dans le pattern, tout se retravaille sur la machine, pas
à pas, et se sauve avec le projet de la DT2.

Exemple : DT2 lancée à 160 BPM sur le pattern B03, track 10
sélectionnée, clavier. GRID sur `off`. Sur la DT2, `[RECORD]` tenu +
`[PLAY]` : la touche `[RECORD]` clignote, le LIVE REC est engagé. Une
ligne de basse de 4 mesures jouée aux pads, puis `CUT` ouvert sur la
dernière mesure. `[PLAY]` sur la DT2 : le LIVE REC s'arrête, la lecture
continue, et le pattern rejoue seul la basse et l'ouverture du filtre.
Sur la DT2, la page de la track 10 montre les trigs et, sur les pas de
la dernière mesure, les valeurs de filtre verrouillées.

## La marche à suivre

1. **GRID sur `off`** sur la MK2 : la DT2 quantize elle-même ce qu'elle
   enregistre.
2. **Choisir le pattern** sur la DT2 et lancer la lecture.
3. **`[RECORD]` tenu + `[PLAY]`** sur la DT2 : LIVE REC.
4. **Jouer** sur la MK2 : pads, encodeurs, arpège, séquenceur, boucle.
5. **`[PLAY]`** sur la DT2 pour sortir du LIVE REC sans arrêter la
   lecture.
6. **Écouter le tour suivant** : le pattern doit rejouer seul ce qui
   vient d'être fait. Remettre GRID sur `1/16`.
7. **Sauver le projet de la DT2** quand le résultat convient.

Rien, sur la MK2, ne dit si la DT2 est en LIVE REC : elle ne
l'annonce pas. Le seul témoin est la touche `[RECORD]` de la DT2.

## Pourquoi couper la quantize

En jeu, la quantize de la MK2 pose sur la grille les frappes en avance
et laisse partir tout de suite les frappes en retard, qu'elle ne peut
pas rattraper (« Quantize, swing, note repeat »). En LIVE REC, la DT2
range elle-même chaque note sur un pas, en avance comme en retard :
elle fait le travail en entier. Laisser les deux quantizer déplace les
notes deux fois, une fois par chaque machine.

À 160 BPM, un pas dure 60 / 160 / 4 = 94 ms. Sans quantize de la MK2,
la DT2 reçoit la frappe à son instant réel et choisit le bon pas tant
que l'écart reste sous un demi-pas, soit 94 / 2 = 47 ms.

Le note repeat, l'arpège et le séquenceur n'ont pas ce problème : leurs
notes partent déjà à l'instant exact du pas, GRID allumé ou non.

## Ce que la DT2 garde

| Ce qu'on joue | Ce qu'elle écrit | Vérifié |
|---|---|---|
| pad du kit | un trig sur la track du pad, **qu'elle soit active ou non** | oui, 2026-11-10 |
| tranche d'un kit en tranches | un trig qui porte la note, et rejoue la même tranche | oui, 2026-11-10 |
| note du clavier | un trig sur la track sélectionnée, à la hauteur jouée | oui |
| vélocité | celle de la frappe | oui |
| note repeat, arpège | les notes telles qu'entendues | oui, à l'usage |
| séquenceur | les notes telles qu'entendues | à essayer |
| encodeur | des p-locks sur la track visée, active ou non | oui, 2026-11-09 |
| encodeur en SOLO | les mêmes p-locks sur toutes les tracks du groupe | oui, à l'usage |
| boucle de gestes | ce qu'elle rejoue pendant le tour | à essayer |

- **Toutes les tracks s'enregistrent en un passage.** Chaque track
  ayant son canal, un kit joué à deux mains s'écrit sur toutes ses
  tracks à la fois, sans changer de track active sur la DT2.
- **Le pad 16 du kit** joue la track active de la DT2 : son trig
  s'écrit sur celle-là.
- **Le hasard est figé.** Un pas `?` d'un motif, le `RND` ou le `PRB`
  du séquenceur sont tirés par mr-brain ; la DT2 n'enregistre que le
  résultat. Le pattern relu rejoue toujours ce tirage-là.
- **Un p-lock par pas.** La DT2 ne garde qu'une valeur par paramètre et
  par pas, y compris sur un pas sans trig. Un filtre ouvert en une
  mesure devient 16 marches ; à 160 BPM, une marche toutes les 94 ms.
  Un mouvement lent se relit lisse, un mouvement vif en escalier.
- **Hors LIVE REC, un encodeur change quand même le pattern** : la
  valeur de la track est modifiée dans le pattern en mémoire, sans
  p-lock, et y reste. Elle ne revient pas toute seule ; recharger le
  pattern sur la DT2 la rend.

## Ce qu'elle ne garde pas, ou pas sûrement

| Quoi | Statut |
|---|---|
| tracks 13 et 14 en machine MIDI (le synthé) | comme les autres : notes et verrous restent dans le pattern (« Le synthé ») |
| réglages de l'arpège, de la séquence, presets | jamais : seul leur résultat en notes est gardé |
| swing de la MK2 | pas comme réglage : seules les positions des notes comptent |
| durée exacte des notes | non vérifié |
| pression des pads (aftertouch) | non vérifié |
| pitch bend, `MW`, `BC` | non vérifié |
| deux notes dans le même pas (1/32 et plus rapide, ratchets, triolets) | non vérifié ; un pas ne porte qu'un trig par track |

Tant que ces points ne sont pas vérifiés, tenir pour acquis seulement
les notes, leur vélocité et les mouvements d'encodeurs. Un roulement en
1/32 ou un ratchet se grave plus sûrement à la main sur la DT2, avec le
retrig du pas.

## La longueur du pattern

La DT2 enregistre en boucle sur la longueur de son pattern, pas sur
celle de ce que joue la MK2. Un pattern fait 16 pas par mesure :

| Ce qui joue | Durée d'un cycle | Longueur de pattern qu'il faut |
|---|---|---|
| motif de 16 pas, boucle de gestes de 1 mesure | 1 mesure | 16 pas |
| boucle de gestes de 4 mesures | 4 mesures | 4 × 16 = 64 pas |
| boucle de gestes de 8 mesures | 8 mesures | 8 × 16 = 128 pas, le plus long |
| séquence `LEN` 16, `OLEN` 5 | 5 mesures | 5 × 16 = 80 pas |
| progression `1637`, `BAR` à 2 | 4 × 2 = 8 mesures | 128 pas |
| progression `1637`, `BAR` à 8 | 4 × 8 = 32 mesures | ne tient pas dans un pattern |

- **Sortir du LIVE REC après un seul tour du pattern.** Laissé engagé,
  le tour suivant écrit par-dessus : les trigs s'ajoutent, et une ligne
  dont le cycle dépasse le pattern s'y empile jusqu'à le remplir.
- **Un cycle plus long que le pattern** ne s'y grave pas en entier : le
  pattern en garde une tranche. Pour une progression de 32 mesures,
  mieux vaut la laisser jouer par mr-brain, ou la répartir sur
  plusieurs patterns.

À essayer : le comportement d'un cycle plus long que le pattern est
déduit du fonctionnement de la DT2, pas encore observé.

## Graver la boucle de gestes

La boucle est le brouillon, le pattern la copie au propre.

1. Mettre la boucle en lecture seule (`LOOP`), GRID sur `off`.
2. Régler le pattern de la DT2 à la longueur de la boucle.
3. LIVE REC sur la DT2 au début d'un tour ; laisser passer un tour
   entier ; sortir.
4. SHIFT + REC sur la MK2 : la boucle se tait. Si le pattern rejoue
   tout, ERASE.

Piège : boucle et pattern jouent en double tant que la boucle n'est pas
coupée. Le son s'épaissit et les notes flamment : ce n'est pas une
erreur d'enregistrement.

## Retravailler sur la DT2

Ce qui est gravé appartient à la DT2 : chaque trig se déplace, se
supprime, reçoit une condition ou une micro-avance ; chaque p-lock se
retouche pas tenu. La MK2 ne voit rien de ces retouches et n'en a pas
besoin.

Une habitude utile : enregistrer large à la MK2, puis nettoyer sur la
DT2. Les frappes y sont, les accidents aussi.

## Recettes

| But | Gestes |
|---|---|
| kit complet en un passage | kit, GRID `off`, LIVE REC, finger drumming sur les deux rangées du bas |
| basse arpégée | `ARPG`, pads posés et maintenus avant d'engager le LIVE REC, un tour, sortir |
| filtre sur trois tracks | SOLO, taps sur les trois pads, LIVE REC, `CUT` |
| variation tirée au hasard, gardée | `ASEQ`, `RND` à 30, LIVE REC sur un tour qui plaît |
| mouvement seul, sans notes | LIVE REC, tourner l'encodeur sans frapper : des p-locks sur des pas sans trig |

Quoi vérifier : après un tour de LIVE REC, la boucle de gestes coupée
et les mains levées, le pattern rejoue seul les notes jouées, sur les
bonnes tracks ; un mouvement de `CUT` se relit ; aucune note n'est
décalée d'un pas par rapport à ce qui a été joué ; le projet de la DT2
sauvé puis rechargé rend le même pattern.
