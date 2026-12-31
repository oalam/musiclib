# Jouer le synthé sur le Mac

Sur le Mac, le synthé est une app qui reçoit des notes MIDI et sort le
son sur la carte son. Sa fenêtre tient lieu de MK2 tant que la machine
n'a pas sa page d'édition : elle montre les deux écrans de la MK2, et le
clavier de l'ordinateur remplace les 8 encodeurs. Autour des écrans, elle
ajoute ce qu'une machine n'a pas la place de montrer : un schéma de la
voix qui dit où l'on est dans le son, et un oscilloscope qui trace la
forme d'onde de la note jouée. Le son vient d'un fichier de patch. Cette
note dit comment lancer l'app, lui envoyer des notes, lire la fenêtre,
régler un son et le sauver.

```bash
cd miss-tables
cmake --preset default && cmake --build --preset default
open ~/.cache/miss-tables/build/MissTables_artefacts/Release/miss-tables.app --args "$PWD/patches/essais/stack.json"
```

L'app sort sur la sortie audio courante du Mac. Sans chemin en argument,
elle reprend les patchs du dernier lancement ; au tout premier lancement,
le patch par défaut du moteur (`PARA`). Un chemin en argument remplace le
patch de la partie 1 ; la partie 2 reprend quand même le sien (voir
« Deux parties »). Si ce chemin est refusé (fichier introuvable, patch
mal formé), l'erreur s'affiche en rouge et la partie 1 reprend le patch
du dernier lancement.

## D'où viennent les notes

| Source | Comment |
|---|---|
| Port MIDI virtuel `miss-tables` | créé par l'app tant qu'elle tourne ; un séquenceur, un DAW ou `mr-brain` y envoient leurs notes |
| Un clavier ou une interface MIDI | à cocher une fois dans `AUDIO / MIDI`, liste « Active MIDI inputs » ; le choix est gardé |
| Le clavier dessiné dans la fenêtre | clic sur une touche, ou les touches du Mac (`A W S E D F T G Y H U J K`, rangée de do 2 à do 3) quand la fenêtre a le focus et que le clavier est en mode `PLAY` |

Une quatrième source est dans l'app elle-même : son séquenceur, dont
les pas se posent aux pads de la MK2 (« Le séquenceur »). Il suit la
clock et le Start reçus sur le port virtuel.

Aucune entrée matérielle n'est cochée au départ : la DT2 ou la MK2
branchées ne font donc rien sonner tant qu'on ne les a pas choisies.

Ce que le synthé entend : note on (avec sa vélocité), note off, et « tout
relâcher » (CC 120 ou 123), la pression (par note et de canal), la
molette de modulation, le pitch bend et la clock MIDI, dont il tire le
tempo des LFO calés et, avec le Start, la position des effets calés
(`GATE`, `DROP`, `FLNG`). Tous les canaux MIDI sont écoutés ; quand la
partie 2 a un patch, son canal joue ce patch et tous les autres canaux
jouent la partie 1 (voir « Deux parties »).

## La fenêtre

![La fenêtre de l'app : patch `bass/wobble` en partie 1, page `FILTER1`, une note tenue](img/04-fenetre.png)

La fenêtre est un panneau de taille fixe (1112 x 678 points) qui se lit
de haut en bas : le bandeau, le schéma de la voix, les deux écrans de la
MK2, le clavier. C'est un affichage. Les réglages se font au clavier de
l'ordinateur ; seuls les boutons du bandeau et le clavier dessiné
répondent à la souris. Dès que la fenêtre passe au premier plan, elle
lit les touches, sans qu'on ait à la cliquer.

Sur la capture : `wobble` est en partie 1, `stab-rave` en partie 2 ; le
clavier est en mode `EDIT` ; les écrans montrent la page `FILTER1` et le
bloc `FILTER 1` du schéma est allumé ; une note sonne (`voices 1 + 0 /
16`), sa forme d'onde se trace dans le cadre `OUT`.

| Zone | Ce qu'elle montre |
|---|---|
| Cadre d'état, en haut à gauche | `AUDIO` : carte, fréquence, taille de bloc ; la ligne passe en rouge et ajoute `NOT 48 kHz: out of tune` si la carte n'est pas à 48 kHz. `MIDI` : le port virtuel et les entrées cochées. `LOAD` : charge moyenne, pire bloc des 2 dernières secondes (`worst`), voix qui sonnent sur 16, partie 1 + partie 2 (`voices 5 + 3 / 16`) |
| Afficheur, au centre du bandeau | une ligne par partie : `P1` (cyan) et `P2` (orange), le nom du patch, puis à droite son dossier (`bass`, ou `default` pour le patch par défaut du moteur, sans fichier), le canal de la partie 2 (`ch 14`) et `modified`, en orange, tant que des réglages ne sont pas sauvés. La partie visée a son repère sur fond plein et son nom en grand. Partie 2 éteinte : `P2` en gris et `OFF` |
| Boutons, en haut à droite | voir la table suivante |
| Colonne `PARTS` | un témoin `P1` et un témoin `P2`, celui de la partie visée allumé ; sous chacun, le niveau (`LVL`, de 0 à 127), le panoramique (`PAN`, de -64 à 63) et le canal MIDI (`CH`) de la partie, en lecture seule |
| Schéma de la voix | un bloc par module dans l'ordre du son, le module affiché allumé ; le cadre `MATRIX` à gauche, l'oscilloscope `OUT` à droite, la rangée `MODULATION` en bas (sections suivantes) |
| Les deux écrans | la page du module affiché : 8 cases, une par encodeur, comme sur la MK2 ; tant qu'une note sonne, les dessins suivent le jeu (voir « Les valeurs jouées »). Au bandeau de l'écran gauche, `P1:` et le nom du patch de la partie 1 ; à celui de l'écran droit, `P2:` et le sien quand la partie 2 joue ; la partie visée est en vidéo inverse |
| Huit encodeurs dessinés | sous chaque case, un cercle et les deux touches qui le tournent (`A / Q` : monter, descendre). Le cercle s'allume en cyan quand on tourne, et s'éteint une seconde après. Il n'a pas d'aiguille : comme sur la MK2 l'encodeur est sans fin, la valeur se lit sur l'écran |
| Témoins `EDIT` et `PLAY` | le mode du clavier de l'ordinateur ; `Tab` bascule |
| Clavier dessiné | 6 octaves, de `C0` à `C6` ; un clic joue la note sur la partie visée |
| Deux lignes d'aide | le rappel des touches du mode courant, en anglais |
| Dernière ligne, en rouge | l'erreur du dernier chargement ou de la dernière sauvegarde ; vide quand tout va bien |
| Titre de la fenêtre | `miss-tables *` tant qu'une des deux parties a des réglages non sauvés |

| Bouton | Rôle |
|---|---|
| `AUDIO / MIDI` | canal MIDI de chaque partie (`CH 1`, `CH 2`), carte de sortie, taille de bloc, entrées MIDI |
| `PATCH` | choisir un fichier de patch pour la partie visée |
| `RELOAD` | relire le fichier du patch de la partie visée ; ses réglages non sauvés sont perdus |
| `SAVE` | écrire les réglages dans le fichier du patch de la partie visée (`Cmd` + `S`) |
| `x1` / `x2` / `x4` | suréchantillonnage du calcul (x2 au lancement) ; en changer coupe les notes |

Le synthé calcule à 48 kHz. Si la carte tourne à une autre fréquence, la
ligne `AUDIO` passe en rouge et tout sonne trop haut ou trop bas : régler
48000 Hz dans `AUDIO / MIDI`.

## Le schéma de la voix

Le schéma répond à une question : où est-on dans le son ? Un patch a une
quinzaine de modules et les écrans n'en montrent qu'un à la fois. Le
schéma les dessine tous, un bloc par module, rangés dans l'ordre où le
son les traverse (le dessin de « Vue d'ensemble », « Le trajet du son »),
et allume celui dont les écrans montrent la page. Il ne se clique pas :
il suit les flèches du clavier.

Exemple, la capture du haut (`bass/wobble`, page `FILTER1`) :

1. `FILTER 1` est allumé en cyan : c'est le module affiché.
2. `LFO 1` porte un liseré orange : il module quelque chose. Un
   pointillé orange le relie à `FILTER 1` : c'est la route `lfo1` vers
   `filter1.cutoff` du patch.
3. `SRC` et `RESO` sont sombres : le patch n'a ni source ni résonateur.
   `ENV 1` à `ENV 3`, `LFO 2` à `LFO 4` et `STEPS` aussi : ils ne
   modulent rien. `MOD` est clair : le patch a des routes.
4. Flèche droite : `RESO` s'allume, le pointillé disparaît (rien ne
   vise le résonateur).

| Signe | Sens |
|---|---|
| bloc allumé en cyan, ou cadre `MATRIX` en trait plein | le module affiché sur les écrans |
| bloc sombre | module coupé : source ou résonateur sans modèle, opérateur qui ne sort pas et ne module personne, enveloppe ou LFO sans route, `STEPS` sans pas, `MOD` sans route |
| liseré orange | enveloppe ou LFO qui porte au moins une route |
| pointillé orange | les routes du module affiché : ce qu'il vise, ou ce qui le vise |
| mot sous le nom du bloc | le modèle de la source, le type du résonateur ; au titre du cadre `MATRIX`, la position (`pos 1.0`) |
| flèches grises | le trajet du son ; `FILTER 1` descend vers `FILTER 2` quand `ROUT` est en série, les deux partent du `MIXER` quand il est en parallèle |

Le bloc allumé suit l'ordre des modules de la façade, qui n'est pas
toujours celui du dessin : de `FILTER` la flèche droite passe à `RESO`,
puis revient à `AMP`, descend dans la rangée `MODULATION` (`ENV`, `LFO`,
`STEPS`, `MOD`) et remonte à `FX`, puis au menu des réglages des
effets, dont `BUS` est la dernière page. Les flèches haut et bas
allument l'exemplaire exact : `FILTER 2`, `ENV 3`, `LFO 2`. Les pages
d'un même module (`OP1`, `OP1ENV`, `OP1MUT` ; `MOD1` à `MOD4` ; `FX` et les pages
`FX.DIST`, `FX.DLY`... du menu des réglages) gardent le même bloc
allumé ; la page `BUS` allume le bloc `BUS`.

Ce que le schéma ne montre pas :

- **Les valeurs jouées.** Il lit le patch : une position de matrice
  balayée par un LFO ne fait pas bouger les flèches.
- **Toutes les routes à la fois.** Seules celles du module affiché sont
  tracées, une par couple de blocs même si plusieurs routes relient les
  deux. Pour les voir toutes : module `MOD`.
- **Les sources sans bloc** (vélocité, pression, suivi de clavier,
  molettes, macros, enveloppes d'opérateur et d'ampli) et les
  destinations `MACRO`, `VOICE` et `ACCENT` : leurs routes ne sont pas
  tracées.
- **Les cases d'effet.** `FX` et `BUS` ne sont jamais sombres, même
  sans effet.

## Le cadre `MATRIX`

Les pages du module `MATRIX` montrent la matrice huit cases à la fois.
Le cadre `MATRIX` du schéma la montre en entier : quel opérateur module
quel autre, lesquels on entend, et quels emplacements de la liste sont
pris (« Matrice » pour le principe). Il suit les réglages des pages
`MATRIXA`, `MATRIXB` et `MATRIXOUT` au fur et à mesure.

![Cadre `MATRIX`, patch `essais/hydra` : grille et opérateurs en deux colonnes](img/04-schema-hydra.png)

Exemple, `essais/hydra`, module `MATRIX` affiché (le trait du cadre est
plein) :

1. À droite, `OP 1`, `OP 2` et `OP 3` sont contre le `MIXER` : on les
   entend. `OP 4` est une colonne plus à gauche : il ne sort pas, il
   module `OP 1` (flèche cyan, 64).
2. À gauche, la grille dit la même chose en chiffres : ligne 4,
   colonne 1, 64 en cyan (`OP 4` module `OP 1` en `PHASE`) ; ligne 1,
   colonne 2, 127 en blanc (`SYNC`) ; ligne 2, colonne 3, 64 en orange
   (`RING`).
3. Sur la ligne du titre, `A` est allumé et `B` à `H` sont sombres : la
   liste n'a qu'un emplacement pris, et c'est lui qu'on entend.

![Cadre `MATRIX`, patch `essais/stack` : quatre opérateurs en pile](img/04-schema-stack.png)

Autre exemple, `essais/stack` (préréglage `STACK`) : `OP 4` module
`OP 3`, qui module `OP 2`, qui module `OP 1`, seul relié au `MIXER`.
Les quatre blocs en ligne remplissent le cadre : la grille n'est pas
dessinée.

| Élément | Règle |
|---|---|
| place des opérateurs | les porteurs (niveau de sortie de la matrice non nul) à droite, contre le `MIXER` ; puis une colonne par case de distance à un porteur, jusqu'à quatre colonnes. Un opérateur qui ne sort pas et ne mène à aucun porteur va en deuxième colonne, sombre. Aucun porteur : les quatre en colonne, sans fil vers le `MIXER` |
| flèche entre opérateurs | une case non nulle de la matrice : cyan pour `PHASE`, orange pour `RING`, tirets pour `SYNC` ; épaisseur selon la profondeur, valeur de 0 à 127 écrite à côté ; une boucle au-dessus du bloc pour la réinjection |
| frise `A` à `H` | les 8 emplacements de la liste : pris en clair, libre en sombre, le plus proche de la position allumé |
| grille 4 x 4 | dessinée quand les opérateurs tiennent en une ou deux colonnes ; ligne = source, colonne = cible (`row: source  col: target`) ; profondeur de 0 à 127, cyan pour `PHASE`, orange pour `RING`, blanc pour `SYNC` |
| blocs enrichis | quand les opérateurs tiennent en une seule colonne (capture du haut, `wobble`) : nom, forme d'onde de la table (le dessin de la case `TBL`), niveau de sortie en barre au bord droit |
| trois ou quatre colonnes | blocs simples, sans grille |

À savoir :

- **Entre deux emplacements** (position 1.5), flèches et grille
  montrent le mélange entendu, à demi-profondeur ; les blocs gardent la
  place de l'emplacement le plus proche, pour ne pas sauter pendant un
  glissement.
- **Le niveau de sortie est celui de la matrice** (`out`), pas le `LVL`
  de l'opérateur. Dans `wobble`, `op4.level` vaut 0 et `OP 4` reste
  dessiné comme un porteur, barre pleine : la matrice le laisse sortir,
  c'est son propre niveau qui le tait.
- **La grille ne se règle pas ici** mais sur les pages `MATRIXA`,
  `MATRIXB` et `MATRIXOUT` du module, qui règlent l'emplacement allumé
  dans la frise (« Matrice », « Régler la matrice dans l'app »).

## L'oscilloscope de sortie

Un oscilloscope dessine la forme d'onde : la pression du son au fil du
temps, sur la durée d'un cycle. Un sinus y trace une vague lisse, une
dent de scie une rampe, un son saturé des plateaux. Celui du cadre `OUT`
montre une période de la dernière note jouée sur la partie visée, en
cyan pour la partie 1, en orange pour la partie 2, et écrit sa crête en
dBFS en haut à droite.

Exemple : la 440 Hz tenu sur un patch à un sinus. Le cadre montre un
cycle de sinus immobile (48 000 / 440 = 109 échantillons) et sa crête.

| Point | Règle |
|---|---|
| prise du son | après l'ampli et le résonateur, avant les effets de la partie, son niveau, son panoramique et le bus : un delay ou une saturation de `FX` ne s'y voient pas. Gauche et droite sont moyennées |
| période | celle de la dernière note déclenchée parmi celles qui sonnent (note, glissement et `voice.pitch`) ; le tracé part du début de la période et ne défile pas |
| échelle | le tracé est ramené à sa crête : un son faible remplit le cadre comme un son fort, c'est le nombre en dBFS qui dit le niveau. Sous -60 dBFS il n'est plus agrandi et retombe vers le trait du milieu |
| niveau | crête de la période tracée, 0 dBFS = plein niveau de la sortie. La marge de sortie du moteur est comprise (x 0,25, soit -12 dB : 20 x log10 0,25 = -12,04) |
| sans note | la période de la dernière note est gardée : la queue du résonateur se trace, puis le trait du milieu et `-- dBFS` (sous -100 dBFS). Charger un patch efface le tracé |
| note grave | sous 187,5 Hz (48 000 / 256), une période compte plus d'échantillons que le cadre n'a de colonnes (256) : chaque colonne va du plus bas au plus haut de ses échantillons |

Ce qui peut surprendre :

- **Deux cycles au lieu d'un** : la période est celle de la note, pas
  celle d'un opérateur. Un porteur au rapport 2 trace deux cycles.
- **Un tracé qui dérive** : un désaccord (`DET`) ou une hauteur modulée
  décalent le son par rapport à la note ; le tracé glisse lentement.
- **Un tracé sans forme stable** sur un son de bruit (`fx/vortex`) : le
  bruit n'a pas de période.
- **Un nombre qui bouge** : c'est la crête d'une seule période, pas une
  crête tenue.
- **Un son large qui s'efface** : deux canaux en opposition de phase
  s'annulent dans la moyenne.

## Régler un son au clavier

Exemple : fermer le filtre du patch `fx-dist`.

1. Flèche droite jusqu'à la page `FILTER1` (les écrans la montrent).
2. `Tab` : le témoin `EDIT` s'allume.
3. Tenir la barre d'espace (une note sonne) et tenir `S` : la coupure
   descend, la courbe de la case `CUT` glisse vers la gauche, le
   deuxième encodeur dessiné s'allume et la forme d'onde du cadre `OUT`
   s'arrondit.
4. `Cmd` + `S` : le réglage est écrit dans `patches/essais/fx-dist.json`.

| Touche | Rôle |
|---|---|
| Flèches gauche, droite | module précédent, suivant : `OP 1` à `OP 4`, `SRC`, `MATRIX`, `MIXER`, `FILTER`, `RESO`, `AMP`, `ENV`, `LFO`, `STEPS`, `MOD`, `FX`, puis le menu des réglages des effets ; le bloc du module s'allume dans le schéma |
| Flèches haut, bas | page ou exemplaire du module (`OP1`, `OP1ENV` et `OP1MUT`, `FILTER1`, sa page 2 `FILTER1B` et `FILTER2`, `ENV1` à `ENV3`, `LFO1` à `LFO4`, `MATRIX`, `MATRIXA`, `MATRIXB` et `MATRIXOUT`, pages de 8 pas des LFO en forme `step` dans `STEPS`, `MOD1` à `MOD4`, `FX`, `FX2` et `FXDIST`) |
| `Alt` + flèches gauche, droite | patch précédent, suivant du dossier du patch courant, par ordre alphabétique, en boucle. Les retouches non sauvées sont perdues |
| `Alt` + flèches haut, bas | premier patch du dossier précédent, suivant (`acid/`, `bass/`, `exp/`...). `Ctrl` fait de même si macOS ne garde pas `Ctrl` + flèches pour Mission Control |
| `1`, `2` | partie visée : pages, clavier dessiné, changement de patch, `RELOAD`, sauvegarde, schéma et oscilloscope la suivent. Dans les deux modes |
| `Maj` + `2` | éteindre la partie 2 |
| `Tab` | mode du clavier : `PLAY` (notes) ou `EDIT` (encodeurs) |
| `A Z E R T Y U I` | en `EDIT` : monter les encodeurs 1 à 8, tant que la touche est tenue |
| `Q S D F G H J K` | en `EDIT` : les descendre |
| `Maj` tenue | réglage 8 fois plus fin ; sur `TUNE` et `PIT` de la source, au centième de demi-ton |
| `Ctrl` tenue | page `FX` : l'encodeur change l'effet de la case au lieu de sa valeur. Case `TBL` d'un opérateur : l'encodeur change de dossier de tables (« Tables d'onde », « Parcourir les tables dans l'app »). `TUNE` et `PIT` de la source : l'encodeur saute d'octave en octave. Pages `MATRIXA` et `MATRIXB` : l'encodeur change le type de la case (`PHASE`, `SYNC`, `RING`). Module `MOD` : l'encodeur change la source de la route |
| `Alt` tenue | module `MOD` seulement : l'encodeur change la destination de la route, réglage voisin du même module ; avec `Ctrl`, module voisin (« Modulation », « Régler les routes dans l'app »). Ailleurs, `Alt` tenue coupe les encodeurs |
| Barre d'espace | en `EDIT` : note d'essai, la dernière note jouée (do 3 à défaut) |
| `Retour arrière` tenue + touche d'encodeur | en `EDIT` : le réglage revient à son défaut (celui de son modèle pour une case de la source) |
| `Ctrl` + `Retour arrière` | en `EDIT` : les 8 cases de la page reviennent à l'état sauvé, le patch tel que lu ou écrit dans son fichier |
| `Ctrl` + `Maj` + `Retour arrière` | en `EDIT` : les 8 cases de la page à leurs défauts |
| `Ctrl` + `Entrée` | en `EDIT` : tirage au hasard des cases de la page, nouveau à chaque appui. Épargnés : `MDL`, `TYP`, `MUT1`, `MUT2`, les niveaux en dernière case (`LVL`, `NLVL`), le nombre de pas d'un LFO |
| `V` tenue | en `EDIT` : les 8 valeurs chiffrées à la place des dessins |
| `C` tenue + touche d'encodeur | en `EDIT` : le réglage de la case entre dans la table de CC du patch, le bandeau écrit son numéro (`CC 23`) ; avec `Maj`, il en sort |
| `L` tenue + touche d'encodeur | en `EDIT` : viser en tournant. `L` pressée sur une page `LFOn` arme la visée (`LFO1 DEST ?` au bandeau), les flèches changent de page, la première touche d'encodeur fait de sa case la cible du LFO et la page du LFO revient (« Modulation », « Viser en tournant ») |
| `X` | menu des réglages des effets, à la place de SHIFT + `FX` de la boîte : la page du premier effet réglable de la chaîne (`FX.DIST`, `FX.COMB`...). Flèches haut, bas : l'effet suivant dans l'ordre des cases, puis la page `BUS` (`RISE`, `DRV`, `LCUT`). `KILL`, `LOFI` et `GAIN` n'ont pas de page. `X` de nouveau : retour aux 8 cases. Dans les deux modes |
| `P` | page `PERF` : les macros 1 à 4 des deux parties, partie 1 sur l'écran gauche (encodeurs 1 à 4), partie 2 sur le droit (encodeurs 5 à 8) ; `P` de nouveau ou une flèche la quitte. La ligne du haut nomme la zone de chaque bouton d'écran de la MK2 ; une macro que le patch ne route nulle part reste vide |
| `Cmd` + `S` | sauver |

Les touches sont celles d'un clavier AZERTY ; sur un autre clavier, ce
sont les mêmes places (les 8 premières touches des rangées du haut et du
milieu). `1` et `2` sont les deux premières touches de la rangée des
chiffres, sans `Maj` : sur un clavier AZERTY, celles qui écrivent `&` et
`é`.

Sur tous les modules, l'écran reprend trois repères du Digitone : une
colonne de points de page au bord droit, un par page du module, le
point courant en carré ; quand un encodeur tourne, son nom long et sa
valeur au bandeau de l'écran qui le porte (`AMP RELEASE=320MS`, `SWEEP DEPTH=41`) et la valeur
à la place du nom sous le dessin, pendant une seconde après le dernier
cran ; une case sans réglage reste vide (« Machines », « Les pages
dans la fenêtre »).

Un réglage sans unité s'écrit comme sur les machines Elektron : de 0 à
127 pour un niveau, une dose, une résonance ; de -64 à 63 pour un
panoramique ou une profondeur à signe. Une durée s'écrit en
millisecondes ou en secondes, une fréquence en Hz, une hauteur en
demi-tons. Le fichier du patch garde ses unités propres : `amp.level`
à 0.8 s'affiche 102 (0,8 x 127 = 101,6). Les fiches « Réglages » de ce
manuel donnent les plages du patch.

Chaque écran règle un objet : sur `AMP`, l'enveloppe à gauche et le
niveau, en fader, en dernière case à droite ; sur `OP1`, l'onde à
gauche (`TBL POS MRPH PHS`), la hauteur et le niveau à droite (`RAT DET
PIT LVL`). Un choix court s'écrit sur une pilule (`MRPH`, `ROUT`), ou
se lit sur un interrupteur (`PHS`) ; sous le tracé d'une enveloppe,
`ENV` entre deux traits remplace les quatre noms, qui reviennent dès
qu'un de ses encodeurs tourne.

Une touche tenue parcourt toute la plage d'un réglage en 4 secondes
environ. Une fréquence avance en octaves ; une durée d'enveloppe avance
finement au début de sa course (le premier quart couvre de 0 à 156 ms).
Un réglage à choix (table, type de filtre, forme de LFO) avance d'un
cran tous les quarts de seconde.

Un clavier MIDI branché joue dans les deux modes. Les cases et les
sorties de la matrice se règlent sur les pages `MATRIXA`, `MATRIXB` et
`MATRIXOUT` (« Matrice », « Régler la matrice dans l'app »), les routes
de modulation sur le module `MOD`. Les macros se règlent encore dans le
fichier.

## Régler un son depuis la MK2

Le clavier du Mac n'est pas la seule main sur la fenêtre. Quand
`mr-brain` tourne et qu'une track au synthé est choisie sur la MK2
(track 13 ou 14), ses 8 boutons d'écran, ses 8 encodeurs et ses flèches
BROWSE pilotent la fenêtre à distance : la fenêtre reste l'écran, la MK2
devient les mains. Rien ne se branche de plus : les commandes passent
par le port MIDI `miss-tables`, celui qui porte déjà les notes.

Exemple : SELECT + pad 13 sur la MK2, puis le bouton d'écran 4. La
fenêtre passe sur la partie 1 et affiche le filtre 1. L'encodeur 1
tourne `FREQ`. Un second appui sur le bouton 4 montre le filtre 2, un
troisième le résonateur.

Les 8 boutons d'écran sont 8 zones, dans l'ordre du signal :

| Bouton | Zone | Appui répété |
|---|---|---|
| 1 | `OP` | opérateur suivant, 1 à 4 ; chacun garde sa page |
| 2 | `MATRIX` | `MATRIX`, `MATRIXA`, `MATRIXB`, `MATRIXOUT` |
| 3 | `SRC` | `SRC`, puis `MIXER` |
| 4 | `FILTER` | filtre 1, filtre 2, puis `RESO` |
| 5 | `AMP` | rien : une seule page |
| 6 | `ENV` | enveloppe suivante, 1 à 3 |
| 7 | `LFO` | LFO 1 à 4, puis `STEPS`, puis `MOD` |
| 8 | `FX` | les 8 cases, puis le menu des réglages des effets ; de là, retour aux 8 cases |

- **Une zone se souvient.** Quitter `LFO` sur le LFO 3 puis y revenir
  montre le LFO 3, pas le LFO 1.
- **Les flèches BROWSE** changent de page dans le module affiché, comme
  les flèches haut et bas du clavier : `OP1`, `OP1ENV`, `OP1MUT` ; les
  4 pages de `MOD` ; dans le menu des réglages des effets, une page
  par effet de la chaîne (`FX.DIST`, `FX.DLY`...), puis `BUS`.
- **Un réglage continu accélère**, comme les CC de la DT2 : tourné
  lentement, un encodeur de la MK2 parcourt sa plage en 1,86 tour ;
  tourné vite, en un demi tour.
- **Un réglage à choix n'accélère pas** : 16 crans par tour, quelle que
  soit la vitesse. De même `TUNE`, `PIT` et les pas de `STEPS`, par
  demi-ton ou par unité.
- **SHIFT tenu** : réglage fin, sans accélération, comme `Maj` au
  clavier. Un réglage continu demande 8 tours pour sa plage ; `TUNE`,
  `PIT` et les pas de `STEPS` avancent au centième.
- **La partie visée suit la track** : track 13, partie 1 ; track 14,
  partie 2.
- La fenêtre suit dans les deux modes du clavier, `PLAY` et `EDIT`, et
  le clavier du Mac garde tous ses gestes.

Ce qui reste au clavier du Mac : les gestes à `Ctrl` et à `Alt` (type
d'un effet, source et destination d'une route, type d'une case de
matrice, dossier de tables voisin), le retour d'un réglage à son défaut,
la page au hasard, la sauvegarde et le choix du patch.

Les deux écrans de la fenêtre sont recopiés sur ceux de la MK2 tant
qu'une track au synthé y est choisie : l'app les envoie à `mr-brain`
par un port MIDI de sortie, lui aussi nommé `miss-tables`. On règle
donc un son sans regarder le Mac. L'app doit être lancée avant
`mr-brain`. Les gestes de la MK2 sont décrits dans le manuel de
`mr-brain`, « Le synthé ».

## Deux parties

Un synthé à deux parties, c'est deux instruments dans la même boîte :
chacun a son son (son patch) et répond à son propre canal MIDI, comme
deux musiciens qui lisent chacun leur portée. Ici les deux se partagent
les 16 voix, le delay et la réverbe. Tant que la partie 2 n'a pas de
patch, elle est éteinte et le synthé se comporte comme s'il n'avait
qu'une partie.

Exemple : une basse et sa réponse depuis `mr-brain`.

1. L'app est lancée sur `patches/bass/rolling.json` : c'est la partie 1.
   L'afficheur écrit `P1` sur fond cyan et `rolling` en grand ; dessous,
   `P2` en gris et `OFF`. Le bandeau de l'écran gauche porte
   `P1:ROLLING`.
2. Touche `2` : `P2` passe sur fond orange à l'afficheur et dans la
   colonne `PARTS`, le bandeau de l'écran droit écrit `P2:OFF` en vidéo
   inverse. La partie 2 est visée mais encore éteinte.
3. `Alt` + flèche bas jusqu'au dossier `lead/`, `Alt` + flèche droite
   jusqu'à `cri-fm` : la partie 2 reçoit ce patch et s'allume ; le
   schéma dessine maintenant la voix de `cri-fm`. La basse n'a pas été
   coupée.
4. Dans `mr-brain`, la ligne joue sur le canal 13 et sa réponse sur le
   canal 14 : la basse sort de la partie 1, la réponse de la partie 2.
5. Touche `1` : les pages et le clavier règlent de nouveau la basse.

### Quel canal joue quelle partie

| État | Canal de la partie 2 (14 au départ) | Tout autre canal |
|---|---|---|
| Partie 2 éteinte | partie 1 | partie 1 |
| Partie 2 allumée | partie 2 | partie 1 |

Le canal de la partie 1 (13 au départ) ne trie rien dans le synthé : la
partie 1 prend tout ce qui n'est pas pour la partie 2. Il est gardé pour
que l'émetteur sache où envoyer la première voix.

Les deux canaux se règlent dans `AUDIO / MIDI`, listes `CH 1` et
`CH 2` ; la colonne `PARTS` les rappelle (`CH 13`, `CH 14`). Ils ne sont pas dans le patch : un même patch se charge dans
l'une ou l'autre partie.

Ce qui suit le canal : les notes, la pression, la molette de modulation,
le pitch bend et « tout relâcher » (CC 120 ou 123), qui ne relâche que
la partie de son canal. Les CC 70 à 77 règlent les macros 1 à 8 de la
partie, les CC 80 à 87 le niveau de ses cases d'effets `FX1` à `FX8`
(64 = 0 pour une case `FILT`, `GAIN` ou `LFO`). Ce sont des valeurs de
jeu, faites pour les verrous par pas de la DT2 (`VAL` d'une track
MIDI) : elles ne sont pas écrites dans le patch, et un patch chargé les
oublie.

Tout autre réglage se verrouille par la table de CC du patch : 16
entrées au plus (une track de la DT2 n'a que 16 `VAL`), sur les CC 20 à
31 et 102 à 119. Sans table, un patch répond au CC 20 (fréquence du
filtre 1), au CC 21 (sa résonance) et au CC 22 (niveau du patch). Pour
y mettre un réglage : `C` tenue, puis la touche de son encodeur ; le
bandeau écrit le numéro à assigner au `VAL` de la DT2. La valeur 0 à
127 parcourt toute la course de la case. Format dans le fichier :
[Le patch](20-patch.md). La clock et le Start valent pour les deux.

Une note garde la partie de son enfoncement. Si la partie 2 s'allume, ou
si son canal change, pendant qu'une note est tenue, le relâchement
retrouve la bonne partie : aucune note ne reste collée.

### Ce que vise la partie visée

| Geste | Effet |
|---|---|
| Encodeurs en `EDIT`, note d'essai | règlent et jouent la partie visée |
| Clavier dessiné, touches de notes en `PLAY` | jouent la partie visée, quel que soit le canal |
| `Alt` + flèches, `PATCH`, `RELOAD` | changent le patch de la partie visée ; l'autre continue de sonner |
| `Cmd` + `S`, `SAVE` | écrivent le fichier du patch de la partie visée |
| Dessins des écrans, valeurs jouées, schéma de la voix, oscilloscope | montrent la partie visée |

Un clavier MIDI branché, lui, passe par son canal comme tout émetteur :
pour jouer la partie 2 au clavier MIDI, régler le clavier sur le canal
de la partie 2.

Partie 2 visée mais éteinte : `Alt` + flèches partent du patch de la
partie 1 (le premier `Alt` + flèche droite charge son voisin dans la
partie 2), les encodeurs et la sauvegarde ne font rien.

### Éteindre la partie 2

`Maj` + `2` : ses notes sont coupées, la partie 1 reprend tous les
canaux et redevient la partie visée. Les réglages non sauvés de la
partie 2 sont perdus, sans demander.

### Ce qui est commun aux deux parties

- **Les 16 voix.** Une partie qui joue beaucoup de notes en prend à
  l'autre, mais lui en laisse toujours 4 (voir « Comprendre le moteur »,
  « Deux parties »).
- **Le bus delay / réverbe.** Les pages `FX.DLY`, `FX.REV` et `BUS` montrent les mêmes réglages
  dans les deux parties. Charger un patch dans la partie 2 ne les change
  jamais, même s'il porte un objet `"bus"` : charger la réponse ne doit
  pas changer l'écho de la ligne. Un réglage du bus touché à la main
  s'écrit dans le patch de la partie visée à ce moment-là.
- **Le suréchantillonnage, la clock, le limiteur de sortie.**

### Ce qui est gardé d'un lancement à l'autre

`~/Library/Application Support/miss-tables/session.json` :

```json
{
  "parts": [
    { "patch": "/…/patches/bass/rolling.json", "channel": 13, "level": 1.0, "pan": 0.0 },
    { "patch": "/…/patches/lead/cri-fm.json", "channel": 14, "level": 1.0, "pan": 0.0 }
  ],
  "gain": 12.0
}
```

| Clé | Rôle | Plage |
|---|---|---|
| `patch` | chemin du patch de la partie ; vide : pas de patch (partie 2 éteinte) | |
| `channel` | canal MIDI de la partie | 1 à 16 |
| `level` | niveau de la partie après ses effets ; vaut aussi pour ses envois au bus | 0 à 1 |
| `pan` | place de la partie entre gauche et droite, en balance | -1 à 1 |
| `gain` | gain de sortie de l'app, en dB, pour les deux parties ensemble | 0 à 24 (12 sans la clé) |

Le gain de sortie remonte le niveau général. Le moteur garde une
grande marge pour que 16 voix ensemble ne saturent pas ; une note
seule sortait donc très bas. À 12 dB le son est 4 fois plus fort. Si
un accord dense dépasse, il est arrondi en douceur plutôt qu'écrêté
net ; si cet arrondi s'entend, baisser `gain` à 6 ou 9.

Le fichier est réécrit à chaque changement de patch, de canal, et à
l'extinction de la partie 2. `level` et `pan` n'ont pas encore de
réglage dans la fenêtre, `gain` non plus : ils se changent dans le
fichier, app fermée.
La colonne `PARTS` les affiche à l'échelle des écrans : `level` à 1.0
s'écrit `LVL 127`, `pan` à -0.5 s'écrit `PAN -32` (-0,5 x 64).
Un patch dont le fichier a disparu est ignoré au lancement. L'ancien
`last-patch.txt` est relu une fois, tant que `session.json` n'existe pas.

## Les valeurs jouées

Exemple : page `AMP`, une note tenue. Sur le tracé de l'enveloppe, qui
occupe l'écran de gauche (cases `ATK` `DEC` `SUS` `REL`), une colonne
claire monte l'attaque, descend la chute, s'arrête au
début de la tenue, puis repart au relâchement.

Tant qu'une voix sonne, les écrans se redessinent 30 fois par seconde :

| Case | Ce qui bouge |
|---|---|
| Enveloppe (`ATK` `DEC` `SUS` `REL` d'un opérateur, de `AMP`, de `ENV1` à `ENV3`) | une colonne inversée à la place courante du tracé |
| LFO (`WAVE`, `SPH`) | une colonne inversée parcourt la forme à la vitesse du LFO |
| Réglage modulé par une route (forme d'onde, courbe de filtre, niveau, panoramique) | le dessin suit la valeur jouée |

La valeur écrite en clair reste celle du patch : c'est elle que
l'encodeur règle. Les dessins montrent la dernière note jouée parmi
celles qui sonnent. Sans note, l'image est celle du patch.

Ce qui ne bouge pas : un réglage modulé par un LFO à 20 Hz ou plus
(trop rapide pour se lire), les réglages du bus, le dessin de `CHOR`,
et le schéma de la voix, qui lit toujours le patch. L'oscilloscope,
lui, trace le son tel qu'il sort de la voix, modulations comprises.

Les réglages des pages `FX.DLY`, `FX.REV` et `BUS` sont ceux du delay et de la réverbe
communs : ils ne s'écrivent dans le patch (objet `"bus"`) que si on les
a touchés.

Sauver n'écrit que les réglages qui ont changé ; la première sauvegarde
remet le fichier en page, une clé par ligne. Un patch sans fichier (celui
par défaut) demande un nom. `RELOAD`, `PATCH` et la fermeture de l'app
jettent les réglages non sauvés sans demander.

## Régler un son dans le fichier

Exemple : raccourcir la brillance du patch `stack`.

1. Ouvrir `patches/essais/stack.json` dans un éditeur de texte, à côté de l'app.
2. Baisser `op2.env.decay`, enregistrer.
3. Cliquer `RELOAD`, jouer.

Si le fichier a une erreur (paramètre inconnu, valeur hors plage, JSON
mal formé), elle s'affiche en rouge sur la dernière ligne de la fenêtre
et le son d'avant reste en place. `RELOAD` coupe les notes en cours.

## Retard

Une note sonne un bloc de la carte après son arrivée (512 échantillons =
10,7 ms, 128 = 2,7 ms), le même retard pour toutes : c'est ce qui garde
un rythme régulier quand plusieurs notes arrivent dans un même bloc. Pour
jouer au clavier, baisser la taille de bloc dans `AUDIO / MIDI`.
