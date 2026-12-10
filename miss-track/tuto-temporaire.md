---
tags: [projet, tuto, daisy, live]
statut: temporaire
cree: 2026-12-08
---

# miss-track : mini tuto (document temporaire)

Ce document raconte comment la boîte se jouera, d'après [[miss-track/SPEC]]
au 2026-12-08. Rien n'est construit. Il sert à vérifier que le
fonctionnement prévu vous convient, puis il est à supprimer : la spec
fait foi. Les points marqués (P) sont des propositions non validées.

## La façade

Disposition indicative, la façade se dessine en slice 5.

```
+--------------------------------------------------------------+
|  +------------------------------+                            |
|  |            ÉCRAN             |            ( SELECT )      |
|  +------------------------------+          gros, à crans,    |
|                                              à poussoir      |
|    (1)      (2)      (3)      (4)                            |
|    FILT     DLY      GEL      RTRG                           |
|                                                              |
|    (5)      (6)      (7)      (8)                            |
|    VIT      KILL     LOFI     REV          [ BYPASS ]        |
|                                                              |
|   [ A ]                                  [ B ]               |
|            A ======[]============== B          [ CAPTURE ]   |
+--------------------------------------------------------------+
```

- **Crossfader** : en butée A, la sono joue la DT2 en direct. En butée B,
  elle joue la boucle traitée. Entre les deux, un fondu.
- **8 encodeurs d'effet** : un paramètre chacun, sur la boucle seulement
  (filtre, delay, gel du delay, retrig, vitesse, kill du grave, lo-fi,
  reverb). Chacun a un poussoir.
- **Boutons A et B** : on les tient pour agir sur la scène de ce côté.
- **CAPTURE** : fige les mesures qui viennent de passer.
- **SELECT** : tourné seul, il choisit la longueur de la boucle (1, 2
  ou 4 mesures) ; il choisit aussi les scènes, et ouvre le menu.
- **BYPASS** : la DT2 va droit à la sono, boîte hors circuit.

## L'écran

```
 A 01 / B 07          160 BPM    2 BAR    LOOP  
 FILT        DLY         GEL         RTRG
 a----#---b  -#-------b  -#--------  -#--------
 VIT         KILL        LOFI        REV
 ----#-----  a#-------b  -#--------  -#--------
```

- **Ligne du haut** : la scène en place de chaque côté, le tempo reçu de
  la DT2, la longueur choisie, et si une boucle est en mémoire.
- **Une case par encodeur**, rangées comme eux. `#` est la valeur jouée
  en ce moment, `a` et `b` les valeurs verrouillées dans les scènes A et
  B. Pas de `a` ni de `b` : ce paramètre n'est verrouillé nulle part.

## 1. Brancher

1. DT2 MAIN OUT L / R vers les entrées de la boîte, sorties de la boîte
   vers la sono.
2. DT2 MIDI OUT (DIN) vers l'entrée MIDI de la boîte.
3. Sur la DT2 : `CLOCK SEND` et `TRANSPORT SEND` sur on, `OUT PORT
   FUNCTIONALITY` sur `MIDI`, `OUTPUT TO` sur `MIDI+USB` (ce dernier
   réglage reste à essayer avec mr-brain, question 13 de la spec).
4. PLAY sur la DT2 : le tempo s'affiche sur la boîte.

Fader en butée A, vous entendez la DT2 comme si la boîte n'était pas là.
C'est aussi vrai boîte éteinte.

## 2. Première transition, sans scène

La boîte enregistre en permanence ce que joue la DT2, dans une mémoire
qui tourne. Il y a donc toujours de quoi faire une boucle.

1. La DT2 joue. Tournez SELECT jusqu'à lire `2 BAR` à l'écran.
2. Poussez le fader vers B. Dès qu'il quitte la butée A, la boîte fige
   d'elle-même les 2 dernières mesures et les fait tourner, calées sur
   la DT2. La boucle remplace peu à peu le direct.
3. En butée B, la sono ne joue plus que la boucle. Changez de banque sur
   la DT2 : personne ne l'entend, et la boucle suit le nouveau tempo.
4. Tournez l'encodeur FILT : la boucle s'amincit. Un encodeur tourné
   seul règle la valeur courante du paramètre.
5. Ramenez le fader en A : le direct de la nouvelle banque reprend. En
   butée A, la boucle est relâchée et la mémoire recommence à tourner.
   La transition suivante partira d'une matière fraîche.

À ce stade, tout se fait à la main. Les scènes servent à ce que le fader
fasse ces réglages à votre place.

### Le bouton CAPTURE : choisir le moment

Le fader seul capture au moment où il quitte A. CAPTURE sert quand vous
voulez choisir ce moment vous-même.

- **Avant le fondu, fader en A** : appuyez sur CAPTURE à la fin d'une
  phrase. Les 2 mesures qui viennent de passer sont figées et tournent,
  sans qu'on les entende. Vous lancez le fondu quand vous voulez, c'est
  cette boucle qui joue. Pas satisfait : un nouvel appui la remplace.
- **Pendant le fondu ou en butée B** : CAPTURE fait une recapture. À la
  barre de mesure suivante, la boucle est remplacée par ce que la DT2
  vient de jouer. Après un changement de banque, la boucle saute donc
  de l'ancienne banque à la nouvelle : à réserver à un effet voulu.

## 3. Poser des verrous dans une scène

But : en poussant le fader, le filtre monte en passe-haut et le delay
s'ouvre, sans toucher aux encodeurs.

1. Fader en A. L'écran indique `A 01 / B 01` : la scène 01 des deux
   côtés, vide.
2. Tenez B et tournez SELECT d'un cran : `B 02`. La scène 02 est
   maintenant du côté B.
3. Tenez B et tournez FILT vers le passe-haut. Un `b` apparaît dans la
   case FILT : c'est un verrou, la valeur de FILT dans la scène 02.
4. Tenez B et tournez DLY à mi-course : second verrou.
5. Relâchez B et poussez le fader : FILT et DLY glissent de
   leur valeur courante vers les valeurs verrouillées, en même temps que
   la boucle remplace le direct.

Les 6 autres paramètres n'ont pas de verrou : le fader ne les touche
pas, ils restent jouables à la main pendant le fondu.

Règle (P) : un paramètre verrouillé d'un seul côté voyage entre sa
valeur courante et la valeur verrouillée. Verrouillé des deux côtés, il
voyage de `a` à `b`.

## 4. Retirer un verrou : CLEAR

1. Tenez B.
2. Appuyez sur l'encodeur DLY.
3. Le `b` disparaît de la case DLY : le fader ne touche plus au delay.

Pour vider toute une scène : menu, `SCÈNE`, `vider la scène en B` (P).

## 5. Changer de type de transition

Une scène est un type de transition. Préparez-en plusieurs à l'avance :

| Scène | Verrous | Effet au fader |
|---|---|---|
| 02 | FILT passe-haut, DLY | la boucle s'amincit et s'étale |
| 03 | RTRG, LOFI | la boucle se hache et se salit |
| 04 | KILL à fond, REV | plus de grave, la boucle se noie |

Un projet contient 16 scènes. Pour passer de l'une à l'autre : tenir B
et tourner SELECT.

Ce qui s'entend et ce qui ne s'entend pas :

- **Fader en butée A, vous changez la scène de B** : rien ne s'entend.
  C'est le geste normal avant une transition.
- **Fader en butée B, vous changez la scène de A** : rien ne s'entend
  non plus, et le retour vers le direct prendra un autre chemin que
  l'aller.
- **Vous changez la scène du côté où se trouve le fader** : les
  paramètres sautent d'un coup. C'est permis, comme effet.

## 6. Sauver, recharger

Les scènes vivent en mémoire tant que vous ne sauvez pas. Éteindre la
boîte sans sauver, c'est perdre les verrous posés depuis la dernière
sauvegarde.

1. Appuyez sur SELECT : le menu s'ouvre.
2. Molette jusqu'à `PROJET`, appui.
3. Molette jusqu'à `SAUVER`, appui, puis un second appui pour confirmer.

Dans le même menu, rubrique `PROJET` :

- **`CHARGER`** : un autre projet parmi 8, avec ses 16 scènes.
- **`RECHARGER`** : revient au dernier état sauvé. Utile après un live
  où vous avez malmené vos scènes.

La rubrique `EFFETS` porte les réglages qui n'ont pas d'encodeur : temps
et feedback du delay, résonance du filtre, division du retrig. Ils sont
sauvés avec le projet et ne suivent pas le fader.

Le menu ne bloque rien : fader, encodeurs et CAPTURE répondent pendant
qu'il est ouvert. Tenir A ou B le referme.

## 7. Une transition complète : B-FLATIRON vers C-DAVYL

1. Avant le set : scène 01 en A (vide), scène 02 en B (FILT passe-haut,
   KILL à fond, DLY à mi-course). Projet sauvé.
2. Fin de B-FLATIRON, 160 BPM, longueur sur 2. CAPTURE à la fin de la
   dernière phrase, pour choisir les 2 mesures (ou rien : le fader
   capturera en quittant A).
3. Fader vers B : la boucle prend la place du direct, perd son grave et
   s'amincit.
4. En butée B : sur la DT2, passage à C-DAVYL. La boucle ralentit avec
   la clock jusqu'à 142 BPM.
5. Tenez A, SELECT jusqu'à la scène 04 (REV). Rien ne s'entend.
6. Fader vers A : le kick de C-DAVYL entre dans un grave libre, pendant
   que la boucle se noie dans la reverb et disparaît.
7. En butée A : direct intact, boucle relâchée. La boîte est prête pour
   la transition suivante.

## Aide-mémoire

| Geste | Effet |
|---|---|
| Encodeur d'effet tourné seul | règle la valeur courante du paramètre |
| A ou B tenu + encodeur tourné | pose un verrou dans la scène de ce côté |
| A ou B tenu + appui sur l'encodeur | CLEAR : retire ce verrou |
| SELECT tourné seul, menu fermé | longueur de la boucle : 1, 2 ou 4 mesures |
| A ou B tenu + SELECT tourné | change la scène de ce côté (1 à 16) |
| Fader qui quitte A | capture automatique des 1, 2 ou 4 dernières mesures, sauf si CAPTURE l'a déjà fait |
| CAPTURE, fader en A | fige les dernières mesures, pour un fondu lancé plus tard |
| CAPTURE, fader hors de A | recapture à la barre de mesure suivante |
| Fader qui revient en A | la boucle est relâchée |
| Appui sur SELECT | ouvre le menu, puis valide |
| SELECT tourné, menu ouvert | parcourt le menu |
| Appui long sur SELECT (P) | referme le menu |

## Ce qui n'est pas encore décidé

- **Le calage exact des captures** sur la barre de mesure, à vérifier
  sur la machine (question 4).
- **Les courses exactes des 8 paramètres** (question 5) ; la reverb cède sa place au comb si le
  Daisy ne suit pas.
- **Le reste des questions ouvertes** : voir la spec.
