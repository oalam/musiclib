# Comprendre le moteur : de la table d'onde aux 16 voix

Cette partie explique comment le son est fabriqué, étage par étage. Les
réglages eux-mêmes sont dans les notes de modules (« Opérateurs » à « Modulation »), avec leurs
noms et leurs plages sous « Réglages ».

Fil conducteur : on joue un la 4 (note 69, 440 Hz) avec le patch
`stack`, en x1 (48 kHz).

## 1. Lire une table d'onde

Une table d'onde est le dessin d'un seul cycle de son, rangé dans
2 048 cases. L'oscillateur ne calcule pas la forme : il la relit en
boucle, plus ou moins vite selon la note.

- **La phase.** Chaque opérateur tient un compteur qui va de 0 à 1 :
  0 = début du cycle, 1 = fin, puis retour à 0. À chaque échantillon il
  avance d'un pas égal à fréquence / 48 000.
  Pour 440 Hz : 440 / 48 000 = 0,00917. Un cycle prend donc
  1 / 0,00917 = 109 échantillons, et la lecture saute de
  2 048 x 0,00917 = 18,8 cases à chaque fois.
- **Entre deux cases.** La phase tombe rarement pile sur une case : la
  valeur lue est prise sur la droite qui relie les deux cases voisines.
- **Changer la note ne change que le pas.** Une octave plus haut, le pas
  double (37,5 cases par échantillon) ; le dessin reste le même.

**Pourquoi 11 copies de chaque cycle.** Une scie contient tous les
harmoniques : 440, 880, 1 320 Hz, et ainsi de suite. À 48 kHz, rien ne
peut dépasser 24 kHz : un harmonique plus haut ne disparaît pas, il se
replie et revient en bas du spectre comme un son faux (le repliement).
Le moteur garde donc chaque cycle en 11 versions de moins en moins
riches, et choisit à chaque note la plus riche qui tient sous 24 kHz.

| Copie | Harmoniques gardés |
|---|---|
| 0 | 1 023 |
| 1 | 512 |
| 2 | 256 |
| 3 à 10 | 128, 64, 32, 16, 8, 4, 2, 1 |

| Note | Harmoniques possibles sous 24 kHz | Copie lue | Dernier harmonique |
|---|---|---|---|
| la 1 (55 Hz) | 24 000 / 55 = 436 | 256 harmoniques | 256 x 55 = 14 080 Hz |
| la 4 (440 Hz) | 24 000 / 440 = 54 | 32 harmoniques | 32 x 440 = 14 080 Hz |
| la 6 (1 760 Hz) | 24 000 / 1 760 = 13 | 8 harmoniques | 8 x 1 760 = 14 080 Hz |

Une copie par octave : selon la note, le dernier harmonique tombe entre
12 et 24 kHz. En x2, le calcul se fait à 96 kHz, la limite monte à
48 kHz et le la 4 lit la copie à 64 harmoniques.

Ces copies sont fabriquées au chargement, pas pendant le jeu : le cycle
est décomposé en harmoniques (transformée de Fourier), et chaque copie
est reconstruite en n'en gardant que les premiers. Une table d'un cycle
occupe 11 copies x 2 049 valeurs x 4 octets = 90 ko.

**Tables à plusieurs cycles.** Une table de 64 cycles est une pile de
64 dessins. `opN.position` dit où lire dans la pile : à 0,5 sur
64 cycles, la position tombe à 0,5 x 63 = 31,5, soit moitié cycle 32,
moitié cycle 33 (en comptant à partir de 1). Le moteur lit les deux et
les mêle. C'est ce qui distingue une table d'onde d'un oscillateur
classique : le timbre devient un réglage continu, qu'une enveloppe ou
un LFO peut promener.

Ce que la copie par octave ne protège pas : la modulation de phase,
l'anneau et le sync ajoutent des partiels après la lecture, donc
au-delà de ce que la copie contenait. C'est pour eux que le
suréchantillonnage x2 ou x4 existe.

## 2. L'opérateur

Un opérateur est un lecteur de table complet, avec sa hauteur et son
volume propres. Il y en a 4 par voix, tous identiques : rien ne
distingue d'avance un « porteur » d'un « modulateur », c'est la matrice
qui donne les rôles.

```
  note jouée --> x ratio, + detune --> pas de phase --+
                                                      v
  cases de la matrice (phase, sync) ------------> PHASE --> lecture de la table (position)
                                                                    |
                                    enveloppe de niveau (ADSR) --> x
                                                 opN.level -----> x
                                                                    |
                              +-------------------------------------+
                              v                                     v
              vers les cases de la matrice             x niveau de sortie de la matrice
              (il module les autres)                   --> panoramique --> filtres (on l'entend)
```

- **Hauteur** : fréquence de la note x `opN.ratio`, décalée de
  `opN.detune` cents. Avec `op2.ratio` à 2 sur un la 4, `OP 2` tourne à
  440 x 2 = 880 Hz. Un ratio entier donne un harmonique de la note ; un
  ratio comme 3,5 ou 1,41 donne un son de cloche ou de métal.
- **Niveau** : la valeur lue est multipliée par l'enveloppe de
  l'opérateur puis par `opN.level`.
- **Deux usages du même signal.** Ce signal part d'un côté vers les
  cases de la matrice, de l'autre vers la sortie. L'enveloppe et le
  niveau d'un opérateur comptent donc dans les deux cas : sur un
  opérateur entendu ils règlent son volume, sur un opérateur qui en
  module un autre ils règlent la force de la modulation, donc la
  brillance. C'est la base du son FM : une enveloppe courte sur le
  modulateur donne une attaque brillante qui s'éteint en son pur.
- **Sortie** : le niveau de sortie de la matrice (`out`) dit si on
  entend l'opérateur. Dans `STACK`, seul `OP 1` sort ; les trois autres
  ne servent qu'à le moduler.

## 3. La matrice

La matrice est un tableau à 4 lignes et 4 colonnes : la ligne est
l'opérateur qui agit (la source), la colonne celui qui subit (la
cible). Une case vide ne fait rien. Voici `STACK`, avec ses profondeurs
d'usine :

```
                 cible
              OP 1   OP 2   OP 3   OP 4
  source OP 1   .      .      .      .
         OP 2  0,5     .      .      .       2 > 1
         OP 3   .     0,5     .      .       3 > 2
         OP 4   .      .     0,5     .       4 > 3

  sortie        1      0      0      0       on n'entend que OP 1
```

La diagonale (1 > 1, 2 > 2...) est la réinjection d'un opérateur sur
lui-même. `STACK FB` ajoute 4 > 4 à 0,4.

**Ce que fait une case de phase.** À chaque échantillon, la phase de la
cible est décalée de : profondeur x 2 cycles x signal de la source. Le
signal de la source va de -1 à 1 ; à la profondeur d'usine 0,5, la
lecture de `OP 1` est donc poussée jusqu'à 0,5 x 2 = 1 cycle en avant
et en arrière, à la cadence de `OP 2`. La forme lue est tordue, et de
nouveaux partiels apparaissent, placés à :

  fréquence de la cible, plus ou moins 1, 2, 3... fois la fréquence de
  la source

| Cible | Source | Partiels | Ce qu'on entend |
|---|---|---|---|
| 440 Hz (ratio 1) | 440 Hz (ratio 1) | 440, 880, 1 320... | tous les harmoniques : vers la scie |
| 440 Hz (ratio 1) | 880 Hz (ratio 2) | 440, 1 320, 2 200... | harmoniques impairs : vers le carré |
| 440 Hz (ratio 1) | 1 540 Hz (ratio 3,5) | 440, 1 100, 1 980, 2 640... | partiels sans rapport simple : cloche |

Plus la profondeur monte, plus les partiels lointains prennent de
niveau. La force réelle est profondeur x enveloppe x niveau de la
source : une case à 0,5 lue par une source dont l'enveloppe est
retombée à 0,2 agit comme une case à 0,1.

**Les deux autres types** (table complète dans « La matrice ») :

- `ring` : la cible est multipliée par la source. Deux sinus à 440 et
  660 Hz donnent 660 - 440 = 220 Hz et 660 + 440 = 1 100 Hz, et les
  deux notes de départ disparaissent. La profondeur dose le mélange
  entre le son direct et ce produit.
- `sync` : chaque fois que la source finit un cycle, la cible est
  renvoyée au début du sien. La cible prend la hauteur de la source, et
  sa propre hauteur ne règle plus que le timbre.

**Tout est calculé en même temps, avec un échantillon de retard.** À
chaque échantillon, une case lit la sortie de sa source à l'échantillon
précédent, soit 1 / 48 000 s = 0,02 ms plus tôt. Conséquences :

- l'ordre des opérateurs ne compte pas : aucun n'est calculé « avant »
  un autre ;
- les boucles sont permises (1 module 2 qui module 1), ce qu'une liste
  fermée d'algorithmes interdit ;
- la réinjection lit la moyenne des deux dernières sorties de
  l'opérateur, sans quoi elle tourne au bruit dès les profondeurs
  moyennes.

**Glisser d'une matrice à l'autre.** Un patch range jusqu'à 8 matrices,
et `matrix.position` se promène entre elles. Entre deux emplacements,
chaque case et chaque niveau de sortie est à mi-chemin en proportion :

| `matrix.position` | Case 2 > 1 | Sortie de `OP 2` |
|---|---|---|
| 1,0 (`PARA`) | 0 | 1 |
| 1,5 | 0,25 | 0,5 |
| 2,0 (`STACK`) | 0,5 | 0 |

Si une même case change de type entre deux emplacements (phase d'un
côté, anneau de l'autre), sa profondeur descend à zéro à mi-course,
change de type, puis remonte : on ne passe jamais d'un type à l'autre à
pleine profondeur. Dans un bloc, la matrice glisse en ligne droite de
la position du bloc précédent à la nouvelle, sans marche.

## 4. La modulation

Moduler, c'est laisser une source bouger un réglage pendant la note. Le
patch écrit la valeur de repos ; les routes y ajoutent leur part.

```
  valeur entendue = valeur du patch + profondeur x source x plage du réglage
```

Exemple : `op1.pan` va de -1 à 1, soit une plage de 2. Une route de
`lfo1` vers `op1.pan` à 0,25 déplace le panoramique de
0,25 x 1 x 2 = 0,5 quand le LFO est à 1, et de -0,5 quand il est à -1.
Plusieurs routes vers le même réglage s'additionnent ; le total est
borné à la plage du réglage.

Les réglages en Hz (les cutoffs) comptent en octaves, parce que
l'oreille entend des rapports : la plage 20 à 20 000 Hz fait 10 octaves
(rapport 1 000), une profondeur de 0,1 vaut une octave. Un cutoff à
180 Hz avec une route de `velocity` à 0,1 et une note jouée à fond
passe à 180 x 2 = 360 Hz.

**Ce qui se passe à chaque bloc, pour chaque voix** (un bloc = 64
échantillons = 1,33 ms) :

1. Les sources de la voix avancent de 64 échantillons : ses 3 enveloppes
   libres, ses 4 LFO. Vélocité, pression, note, molettes et macros sont
   relues.
2. Les valeurs du patch sont recopiées, puis les routes appliquées, en
   deux tours : d'abord les routes qui règlent la profondeur d'une autre
   route, ensuite toutes les autres. D'où la limite à un seul niveau de
   « route sur une route ».
3. Deux liaisons sont câblées sans route : l'enveloppe 1 et le suivi de
   clavier vers les cutoffs (`filterN.env`, `filterN.key`).
4. Les valeurs obtenues deviennent les cibles du bloc : pas de phase de
   chaque opérateur, copie de table à lire, niveaux, panoramiques,
   matrice à la position modulée, réglages des filtres.
5. Pendant les 64 échantillons, niveaux, panoramiques, parts de filtre,
   gain et matrice glissent en ligne droite de leur ancienne valeur vers
   la cible. C'est ce qui évite les marches et les clics.

**Deux vitesses de calcul.** Une valeur par bloc, soit 750 valeurs par
seconde, suffit pour un mouvement lent mais ferait un escalier audible
sous un LFO à 300 Hz. Pour un LFO au-dessus de 20 Hz routé vers la
hauteur, un niveau ou une position de table, le moteur garde donc la
trace du LFO échantillon par échantillon et applique la route à chaque
échantillon (« Modulation », « LFO en bande audio »).

**Par voix, pas par patch.** Chaque note calcule sa propre modulation :
ses enveloppes partent à son attaque, sa vélocité et sa pression sont
les siennes, ses LFO ont leur propre phase. Dans un accord, un filtre
ouvert par la vélocité s'ouvre donc différemment pour chaque note.
Seules les molettes, les macros et le tempo sont communs.

## 5. De 4 opérateurs à 16 voix

Les 4 opérateurs, la matrice, les filtres et la modulation décrits plus
haut forment **une voix** : de quoi jouer une note. Pour jouer un
accord, le moteur tient 16 voix, toutes construites pareil, qui lisent
le même patch.

```
  patch (un seul, lu par toutes les voix)
     |
     +--> voix 1  : 4 opérateurs, matrice, 3 enveloppes, 4 LFO --+
     +--> voix 2  : idem ----------------------------------------+  groupe 1 --> 2 filtres
     +--> voix 3  : idem ----------------------------------------+               stéréo, ampli --+
     +--> voix 4  : idem ----------------------------------------+                               |
     +--> voix 5 à 8 ............................................. groupe 2 --> idem ------------+
     +--> voix 9 à 12 ............................................ groupe 3 --> idem ------------+--> somme
     +--> voix 13 à 16 ........................................... groupe 4 --> idem ------------+     |
                                                                                                       v
                                               retour à 48 kHz (si x2 ou x4) --> x 0,25 --> gauche, droite
```

**Ce qu'une voix possède en propre** : les phases et les enveloppes de
ses 4 opérateurs, ses 3 enveloppes libres, ses 4 LFO, son enveloppe
d'ampli, sa note, sa vélocité, sa pression, sa matrice entendue (la
position se module par note) et l'état de ses filtres. **Ce qui est
commun** : le patch, les tables, les molettes, les macros, le tempo.

À 16 voix tenues, le moteur calcule donc :

| Quoi | Compte |
|---|---|
| opérateurs | 16 voix x 4 = 64 |
| lectures de table par seconde, en x1 | 64 x 48 000 = 3 072 000 |
| enveloppes | 16 x (4 d'opérateur + 3 libres + 1 d'ampli) = 128 |
| LFO | 16 x 4 = 64 |
| cases de matrice au plus | 16 x 16 = 256 |
| routes évaluées par bloc au plus | 16 x 32 = 512 |
| filtres mono | 16 x 2 filtres x 2 côtés = 64 |

En x2, tout ce qui se calcule par échantillon double (6 144 000
lectures par seconde) ; le bloc reste de 1,33 ms.

**Qui joue quelle note.**

1. Une note arrive : elle prend une voix libre.
2. S'il n'y en a pas : la voix relâchée la plus ancienne cède (sa queue
   de son est coupée).
3. Si les 16 sont encore tenues : la plus ancienne tenue cède.
4. Une voix redevient libre quand son enveloppe d'ampli est retombée à
   zéro. Une voix libre n'est pas calculée du tout : un accord de
   3 notes coûte 3 voix, pas 16.

**Pourquoi les filtres vont par groupes de 4.** Les opérateurs sont
calculés voix par voix, échantillon par échantillon. Les filtres, eux,
sont calculés par paquets : le processeur sait faire la même opération
sur 4 nombres à la fois, et la bibliothèque `sst-filters` s'en sert.
Les 16 voix sont rangées en 4 groupes de 4 ; dans un groupe, un seul
calcul filtre le côté gauche des 4 voix, un autre leur côté droit.

- Par groupe : 2 filtres x 2 côtés = 4 calculs, au lieu de
  4 voix x 2 filtres x 2 côtés = 16.
- Pour les 16 voix : 4 groupes x 4 = 16 calculs au lieu de 64. Un
  groupe sans voix qui sonne n'est pas calculé.
- Chaque voix garde pourtant son propre cutoff, sa résonance et son
  état : dans le paquet de 4, chaque place a ses réglages.
- Le type de filtre et le choix série / parallèle sont ceux du patch,
  donc les mêmes pour toutes les voix.

**Après les filtres.** Chaque voix est multipliée par son ampli
(enveloppe x vélocité x `amp.level`), puis les 16 sont additionnées
dans une paire stéréo. En x2 ou x4, un filtre passe-bas ramène le
signal à 48 kHz. Le tout est multiplié par 0,25 (voir « La sortie
audio »).

**Trois mots à ne pas confondre.**

| Mot | Sens ici |
|---|---|
| voix | une note qui sonne ; 16 au plus |
| voie | dans le code des filtres, une des 4 places d'un groupe (« calcul à 4 voies ») |
| partie | un instrument complet avec son patch ; une seule aujourd'hui, deux prévues, qui se partageront les 16 voix (SPEC.md, « Deux voies ») |

Il n'y a ni unisson ni empilement de voix pour l'instant : une note =
une voix.

## 6. Deux parties : deux patchs dans le même réservoir

Jusqu'ici, toutes les voix lisent le même patch : le synthé est un seul
instrument. Une **partie** est un instrument complet, avec son patch.
Le moteur en tient deux, pour jouer par exemple une basse et sa réponse
dans deux timbres. Elles ne doublent pas le synthé : elles se partagent
les mêmes 16 voix, comme deux musiciens qui piochent dans la même
réserve de mains.

Exemple : la partie 1 joue `bass/rolling`, la partie 2 `lead/cri-fm`.
Une note pour la partie 1 prend une voix libre et lui fait lire le
patch de la basse ; une note pour la partie 2 prend une autre voix, qui
lit le patch du lead. Les deux sons se mêlent à la sortie.

```
  partie 1 : patch, molettes --> ses voix --> filtres, résonateur --> ses effets --> niveau, pan --+
                                                                                                    +--> bus delay / réverbe --> limiteur --> sortie
  partie 2 : patch, molettes --> ses voix --> filtres, résonateur --> ses effets --> niveau, pan --+
                 (éteinte tant qu'elle n'a pas de patch)
```

| Par partie | Commun aux deux |
|---|---|
| patch et ses réglages | réservoir de 16 voix |
| molettes, bend, pression | bus delay / réverbe et ses réglages |
| types de filtre, de source et de résonateur | limiteur de sortie |
| effets (les 8 cases) et leurs envois au bus | tempo et position de la clock |
| niveau et panoramique | |

- **La partie 2 est éteinte au départ.** Tant qu'elle n'a pas reçu de
  patch, ses notes sont ignorées et le moteur rend exactement ce qu'il
  rendait à une partie : 381 rendus comparés avant et après, identiques
  à l'octet.
- **Niveau et panoramique** se règlent hors du patch, après les effets
  de la partie. Le niveau vaut aussi pour ses envois au bus : baisser
  une partie baisse aussi son écho. Au neutre (niveau 1, centre), le
  son n'est pas touché.
- **Le bus appartient au moteur.** Seul le patch de la partie 1 peut
  changer ses réglages (objet `bus`) : charger un lead dans la partie 2
  ne change pas l'écho de la basse.
- **Changer le patch d'une partie** coupe ses notes et laisse l'autre
  sonner.
- **Jeu à une voix** (`voice.mode` `MONO` ou `LEGATO`) : la partie
  prend une seule voix du réservoir et la garde.

**Qui cède quand le réservoir est plein.** La règle de la section 5
vaut toujours (la relâchée la plus ancienne, sinon la tenue la plus
ancienne), avec un garde-fou : une partie ne prend pas de voix à
l'autre quand celle-ci n'en a plus que 4. Il reste donc
16 - 4 - 4 = 8 voix que les parties se disputent.

| Situation | Partie 1 | Partie 2 |
|---|---|---|
| la partie 1 tient 16 notes | 16 | 0 |
| la partie 2 joue alors 12 notes | 4 | 12 |
| elle en joue 4 de plus | 4 | 12 (elle se vole elle-même) |

**Ce que la seconde partie coûte.** Les voix sont les mêmes 16 ; ce qui
s'ajoute est un second passage dans les filtres, un second retour à
48 kHz et une seconde chaîne d'effets. Mesuré sur le Mac en x2 avec le
même patch `STACK FB` des deux côtés : 54,6 µs pour 16 voix dans une
partie, 57,0 µs pour 8 + 8, soit 57,0 - 54,6 = 2,4 µs de plus par bloc
(0,2 % des 1 333 µs).

**Où ça s'entend aujourd'hui.** Dans le rendu en fichier, avec
`--part2` (voir « Quoi écouter »). L'app ne charge encore qu'un patch
et joue tous les canaux MIDI dans la partie 1 ; le canal par partie
vient avec la tranche suivante.
