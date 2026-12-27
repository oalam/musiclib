# Sans matériel

mr-brain est fait pour deux machines posées sur une table : la MK2 et
la DT2. On ne les a pas toujours sous la main, et on n'a pas toujours
envie de les brancher pour essayer une idée d'arpège ou vérifier un
changement de config. Deux options de `mr-brain play` les remplacent,
chacune de son côté :

- **`--sim`** remplace la MK2 par une fenêtre sur le Mac : les deux
  écrans, les pads et les boutons y sont dessinés, et le clavier du Mac
  joue les pads ;
- **`--synth`** remplace la DT2 par une horloge fabriquée par mr-brain
  et envoie les notes au synthé `miss-tables`, qui fait le son.

Elles sont indépendantes. Avec les deux, on joue sans rien brancher :
le Mac seul, le clavier sous les doigts et le synthé dans les
oreilles. Avec `--sim` seule, la fenêtre pilote la vraie DT2. Avec
`--synth` seule, la vraie MK2 joue le synthé.

À essayer : la fenêtre et l'horloge interne sont codées et couvertes
par des tests, mais n'ont pas encore été validées à la main dans toutes
leurs combinaisons.

Exemple : l'app `miss-tables` ouverte, puis
`mr-brain play --sim --synth --bpm 150`. La fenêtre s'ouvre, le
transport tourne déjà à 150 BPM. `B` (PATTERN) : mode `ARPG`. `W`, `C`
et `Q` tenues : trois pads, l'arpège sort du synthé. Espace arrête le
transport, Espace le relance.

## Les quatre combinaisons

| Commande | À la place de la MK2 | À la place de la DT2 | Sert à |
|---|---|---|---|
| `play` | rien : la vraie | rien : la vraie | jouer |
| `play --sim` | la fenêtre | rien : la vraie | essayer sur la DT2 sans sortir la MK2 |
| `play --synth` | rien : la vraie | horloge interne + synthé | jouer la MK2 sans la DT2 |
| `play --sim --synth` | la fenêtre | horloge interne + synthé | travailler sur le Mac seul |

`play --dry-run` est un cinquième cas : la vraie MK2, pas de DT2, pas
de son ; les notes s'affichent dans le terminal. Sans horloge, il n'y a
ni arpège ni repeat.

## La fenêtre : `--sim`

La fenêtre montre les deux écrans agrandis 2 fois, les 16 pads, les
8 boutons GROUP et tous les boutons de la MK2 avec leur LED, rangés
comme sur la face avant. Chaque élément porte la touche qui le joue.

Les touches sont lues **à leur place physique**, pas à leur lettre :
les légendes sont celles d'un clavier AZERTY de Mac.

| Zone du clavier | Touches | Rôle |
|---|---|---|
| quatre rangées de gauche | `& é " '` / `A Z E R` / `Q S D F` / `W X C V` | les 16 pads : 13 à 16 en haut, 1 à 4 en bas |
| rangée du haut, à droite | `T Y U I O P ^ $` | encodeurs 1 à 8, vers la droite |
| rangée du dessous | `G H J K L M ù` et la touche suivante | encodeurs 1 à 8, vers la gauche |
| rangée des chiffres, à droite | `( § è ! ç à ) -` | boutons d'écran 1 à 8 |
| flèches gauche, droite | | encodeur maître |
| flèches bas, haut | | octave du clavier |
| Entrée | | appui sur l'encodeur maître |
| Espace | | transport (avec `--synth`) |

| Touche | Bouton |
|---|---|
| Maj | SHIFT |
| Tab | PAD MODE |
| `B` | PATTERN |
| `N` | NAVIGATE |
| `,` | DUPLICATE |
| `;` | NOTE REPEAT |
| `:` | SELECT |
| `=` | MUTE |
| Retour arrière | ERASE |
| Échap | SWING |
| `@` et `<` | BROWSE ◀ et ▶ |
| Ctrl | `RAND` du séquenceur ; avec Maj : `PREV` |

- **Tenir une touche tient le bouton ou le pad** : PATTERN tenu + pad
  se joue `B` tenue + la touche du pad.
- **Une touche d'encodeur tenue** tourne en continu, à vitesse lente :
  8 unités toutes les 30 ms, soit 8 / 0,03 = 267 unités par seconde,
  un quart de tour par seconde environ (1 024 unités par tour).
- **Alt tenu** : la frappe est forte (vélocité 127). Sans Alt, toutes
  les frappes ont la même force (vélocité 108).
- Les boutons sans touche se cliquent.

À la souris :

| Geste | Effet |
|---|---|
| clic sur un pad ou un bouton | frappe brève |
| clic droit | tient le pad ou le bouton ; un second clic droit le relâche |
| molette sur un encodeur | un cran par cran de molette, une valeur à la fois pour les réglages à choix |

Le clic droit sert aux gestes à plusieurs boutons qu'une main au
clavier ne tient pas : PATTERN + SHIFT tenus, puis un pad.

## L'horloge interne : `--synth`

- **Le tempo** vient de `--bpm`, sinon de `sim.bpm` (160). Il est fixe :
  pas de changement de tempo en cours de jeu.
- **Le transport part au lancement.** Avec la fenêtre, Espace l'arrête
  et le relance ; avec la vraie MK2 seule, il tourne jusqu'à l'arrêt de
  mr-brain.
- **Tout sort vers le synthé** : les notes des 16 tracks, la pression,
  l'horloge et le Start. Les tracks 1 à 16 jouent sur leur canal ; les
  tracks 13 et 14 tombent donc sur les canaux des deux parties
  (« Le synthé »).
- **Pas de changement de pattern** : rien n'envoie de Program Change.
  La banque se choisit à la main, par GROUP ; le pattern affiché reste
  `---`.
- **Les encodeurs de pages tournent dans le vide** : le synthé ne
  connaît pas les réglages de la DT2.
- L'app `miss-tables` doit être ouverte avant le lancement.

## Démarrer en séquence : `--random`

`mr-brain play --random` entre en `ASEQ` à deux voix dès le lancement,
la ligne et la seconde voix tirées au hasard. Avec `--sim --synth`,
c'est le moyen le plus court d'entendre le séquenceur : une commande,
et ça joue. Le terminal dit ce qui a été tiré.

## Limites

- **Pas de pression continue** : une touche est enfoncée ou non.
  L'aftertouch, le crescendo au note repeat et l'accent par pad dans
  l'arpège ne s'essaient qu'avec la vraie MK2.
- **Touches tenues** : beaucoup de claviers ne transmettent pas plus de
  3 ou 4 touches à la fois, selon lesquelles. Un accord de quatre pads
  peut perdre une note ; le maintien de l'arpège contourne le problème.
- **Le calage se juge mal** : le son du synthé passe par la carte son
  du Mac, avec sa latence. Un flam entendu ici ne dit rien du calage
  sur la DT2.
- **La fenêtre ne tourne pas sur le Pi** : elle demande `pygame-ce`,
  qui s'installe avec l'extra `sim` sur le Mac seulement.

## Installer

```bash
cd mr-brain && .venv/bin/pip install -e ".[sim]"
```

Sans cet extra, `--sim` s'arrête avec un message qui le demande.

Quoi vérifier : `mr-brain play --sim --synth` ouvre la fenêtre, le
tempo affiché est 160 ; `W` allume le pad 1 et fait sonner le synthé ;
`B` puis trois touches de pads tenues donnent un arpège ; `T` tenue
fait monter la jauge du premier encodeur ; Espace arrête puis relance
le transport ; Maj + clic sur un bouton se comporte comme SHIFT +
bouton.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `sim.pressure` | pression d'une frappe au clavier du Mac, sur 4095 | 1 à 4095 | 2080 (vélocité 108) |
| `sim.bpm` | tempo de l'horloge interne sans `--bpm` | BPM | 160 |
