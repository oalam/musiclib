# Jouer le synthé sur le Mac

Sur le Mac, le synthé est une app qui reçoit des notes MIDI et sort le
son sur la carte son. Sa fenêtre montre les deux écrans de la MK2, et le
clavier de l'ordinateur tient lieu des 8 encodeurs. Le son vient d'un
fichier de patch. Cette note dit comment lancer l'app, lui envoyer des
notes, régler un son et le sauver.

```bash
cd miss-tables
cmake --preset default && cmake --build --preset default
open ~/.cache/miss-tables/build/MissTables_artefacts/Release/miss-tables.app --args "$PWD/patches/essais/stack.json"
```

L'app sort sur la sortie audio courante du Mac. Sans chemin en argument,
elle reprend le dernier patch chargé ; au tout premier lancement, le patch
par défaut du moteur (`PARA`).

## D'où viennent les notes

| Source | Comment |
|---|---|
| Port MIDI virtuel `miss-tables` | créé par l'app tant qu'elle tourne ; un séquenceur, un DAW ou `mr-brain` y envoient leurs notes |
| Un clavier ou une interface MIDI | à cocher une fois dans `Audio / MIDI...`, liste « Active MIDI inputs » ; le choix est gardé |
| Le clavier dessiné dans la fenêtre | clic sur une touche, ou les touches du Mac (`A W S E D F T G Y H U J K`, rangée de do 2 à do 3) quand la fenêtre a le focus et que le clavier est en mode `PLAY` |

Aucune entrée matérielle n'est cochée au départ : la DT2 ou la MK2
branchées ne font donc rien sonner tant qu'on ne les a pas choisies.

Ce que le synthé entend : note on (avec sa vélocité), note off, et « tout
relâcher » (CC 120 ou 123), la pression (par note et de canal), la
molette de modulation, le pitch bend et la clock MIDI, dont il tire le
tempo des LFO calés et, avec le Start, la position des effets calés
(`GATE`, `DROP`, `FLNG`). Tous les canaux MIDI sont écoutés.

## La fenêtre

| Élément | Rôle |
|---|---|
| Les deux écrans | la page du module affiché : 8 cases, une par encodeur, comme sur la MK2 ; tant qu'une note sonne, les dessins suivent le jeu (voir « Les valeurs jouées ») |
| `Audio / MIDI...` | carte de sortie, taille de bloc, entrées MIDI |
| `Patch...` | choisir un fichier de patch |
| `Reload` | relire le fichier du patch en place ; les réglages non sauvés sont perdus |
| `Save` | écrire les réglages dans le fichier du patch (`Cmd` + `S`) |
| `x1` / `x2` / `x4` | suréchantillonnage du calcul (x2 au lancement) ; en changer coupe les notes |
| `patch` | nom du patch et de son fichier ; `modified` tant que des réglages ne sont pas sauvés |
| `keys` | mode du clavier (`PLAY` ou `EDIT`) et rappel de ses touches |
| `audio` | carte, fréquence, taille de bloc ; en rouge si la carte n'est pas à 48 kHz |
| `midi in` | les entrées écoutées |
| `voices` / `load` / `worst` | voix qui sonnent sur 16, charge moyenne, pire bloc des 2 dernières secondes |

Le synthé calcule à 48 kHz. Si la carte tourne à une autre fréquence, la
ligne `audio` passe en rouge et tout sonne trop haut ou trop bas : régler
48000 Hz dans `Audio / MIDI...`.

## Régler un son au clavier

Exemple : fermer le filtre du patch `fx-dist`.

1. Flèche bas jusqu'à la page `FILTER1` (les écrans la montrent).
2. `Tab` : la ligne `keys` passe à `EDIT`.
3. Tenir la barre d'espace (une note sonne) et tenir `S` : la coupure
   descend, la courbe de la case `CUT` glisse vers la gauche.
4. `Cmd` + `S` : le réglage est écrit dans `patches/essais/fx-dist.json`.

| Touche | Rôle |
|---|---|
| Flèches haut, bas | module précédent, suivant : `OP 1` à `OP 4`, `SRC`, `MATRIX`, `MIXER`, `FILTER`, `RESO`, `AMP`, `ENV`, `LFO`, `FX`, `BUS` |
| Flèches gauche, droite | page ou exemplaire du module (`OP1`, `OP1ENV` et `OP1MUT`, `FILTER1` et `FILTER2`, `ENV1` à `ENV3`, `LFO1` à `LFO4`, `FX`, `FX2` et `FXDIST`) |
| `Alt` + flèches haut, bas | patch précédent, suivant du dossier du patch courant, par ordre alphabétique, en boucle. Les retouches non sauvées sont perdues |
| `Alt` + flèches gauche, droite | premier patch du dossier précédent, suivant (`acid/`, `bass/`, `exp/`...). `Ctrl` fait de même si macOS ne garde pas `Ctrl` + flèches pour Mission Control |
| `Tab` | mode du clavier : `PLAY` (notes) ou `EDIT` (encodeurs) |
| `A Z E R T Y U I` | en `EDIT` : monter les encodeurs 1 à 8, tant que la touche est tenue |
| `Q S D F G H J K` | en `EDIT` : les descendre |
| `Maj` tenue | réglage 8 fois plus fin |
| `Ctrl` tenue | page `FX` : l'encodeur change l'effet de la case au lieu de sa valeur |
| Barre d'espace | en `EDIT` : note d'essai, la dernière note jouée (do 3 à défaut) |
| `Cmd` + `S` | sauver |

Les touches sont celles d'un clavier AZERTY ; sur un autre clavier, ce
sont les mêmes places (les 8 premières touches des rangées du haut et du
milieu).

Une touche tenue parcourt toute la plage d'un réglage en 4 secondes
environ. Une fréquence avance en octaves ; une durée d'enveloppe avance
finement au début de sa course (le premier quart couvre de 0 à 156 ms).
Un réglage à choix (table, type de filtre, forme de LFO) avance d'un
cran tous les quarts de seconde.

Un clavier MIDI branché joue dans les deux modes. Sur la page `MATRIX`,
seule la position dans la liste de matrices se règle ; les cases d'une
matrice, les routes de modulation et les macros se règlent encore dans
le fichier.

## Les valeurs jouées

Exemple : page `AMP`, une note tenue. Sur le tracé de l'enveloppe, qui
occupe l'écran de droite (cases `ATK` `DEC` `SUS` `REL`), une colonne
claire monte l'attaque, descend la chute, s'arrête au
début de la tenue, puis repart au relâchement.

Tant qu'une voix sonne, les écrans se redessinent 30 fois par seconde :

| Case | Ce qui bouge |
|---|---|
| Enveloppe (`ATK` `DEC` `SUS` `REL` d'un opérateur, de `AMP`, de `ENV1` à `ENV3`) | une colonne inversée à la place courante du tracé |
| LFO (`SHP`, `PHS`) | une colonne inversée parcourt la forme à la vitesse du LFO |
| Réglage modulé par une route (forme d'onde, courbe de filtre, niveau, panoramique) | le dessin suit la valeur jouée |

La valeur écrite en clair reste celle du patch : c'est elle que
l'encodeur règle. Les dessins montrent la dernière note jouée parmi
celles qui sonnent. Sans note, l'image est celle du patch.

Ce qui ne bouge pas : un réglage modulé par un LFO à 20 Hz ou plus
(trop rapide pour se lire), les réglages du bus, et le dessin de `CHOR`.

Les réglages de la page `BUS` sont ceux du delay et de la réverbe
communs : ils ne s'écrivent dans le patch (objet `"bus"`) que si on les
a touchés.

Sauver n'écrit que les réglages qui ont changé ; la première sauvegarde
remet le fichier en page, une clé par ligne. Un patch sans fichier (celui
par défaut) demande un nom. `Reload`, `Patch...` et la fermeture de l'app
jettent les réglages non sauvés sans demander.

## Régler un son dans le fichier

Exemple : raccourcir la brillance du patch `stack`.

1. Ouvrir `patches/essais/stack.json` dans un éditeur de texte, à côté de l'app.
2. Baisser `op2.decay`, enregistrer.
3. Cliquer `Reload`, jouer.

Si le fichier a une erreur (paramètre inconnu, valeur hors plage, JSON
mal formé), elle s'affiche en rouge sous la ligne `voices` et le son
d'avant reste en place. `Reload` coupe les notes en cours.

## Retard

Une note sonne un bloc de la carte après son arrivée (512 échantillons =
10,7 ms, 128 = 2,7 ms), le même retard pour toutes : c'est ce qui garde
un rythme régulier quand plusieurs notes arrivent dans un même bloc. Pour
jouer au clavier, baisser la taille de bloc dans `Audio / MIDI...`.
