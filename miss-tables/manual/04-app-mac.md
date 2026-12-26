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
| Un clavier ou une interface MIDI | à cocher une fois dans `Audio / MIDI...`, liste « Active MIDI inputs » ; le choix est gardé |
| Le clavier dessiné dans la fenêtre | clic sur une touche, ou les touches du Mac (`A W S E D F T G Y H U J K`, rangée de do 2 à do 3) quand la fenêtre a le focus et que le clavier est en mode `PLAY` |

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

| Élément | Rôle |
|---|---|
| Les deux écrans | la page du module affiché : 8 cases, une par encodeur, comme sur la MK2 ; tant qu'une note sonne, les dessins suivent le jeu (voir « Les valeurs jouées »). Au bandeau de l'écran gauche, `P1:` et le nom du patch de la partie 1 ; à celui de l'écran droit, `P2:` et le sien quand la partie 2 joue ; la partie visée est en vidéo inverse |
| `Audio / MIDI...` | canal MIDI de chaque partie (`CH 1`, `CH 2`), carte de sortie, taille de bloc, entrées MIDI |
| `Patch...` | choisir un fichier de patch pour la partie visée |
| `Reload` | relire le fichier du patch de la partie visée ; ses réglages non sauvés sont perdus |
| `Save` | écrire les réglages dans le fichier du patch de la partie visée (`Cmd` + `S`) |
| `x1` / `x2` / `x4` | suréchantillonnage du calcul (x2 au lancement) ; en changer coupe les notes |
| `patch` | la partie visée d'abord (`P1` ou `P2`, nom du patch et de son fichier, `modified` tant que des réglages ne sont pas sauvés), puis l'autre partie en rappel : `off` si elle est éteinte, `*` si elle a des réglages non sauvés, `ch 14` pour le canal de la partie 2 |
| `keys` | mode du clavier (`PLAY` ou `EDIT`) et rappel de ses touches |
| `audio` | carte, fréquence, taille de bloc ; en rouge si la carte n'est pas à 48 kHz |
| `midi in` | les entrées écoutées |
| `voices` / `load` / `worst` | voix qui sonnent sur 16, partie 1 + partie 2 (`5 + 3 / 16`), charge moyenne, pire bloc des 2 dernières secondes |

Le synthé calcule à 48 kHz. Si la carte tourne à une autre fréquence, la
ligne `audio` passe en rouge et tout sonne trop haut ou trop bas : régler
48000 Hz dans `Audio / MIDI...`.

## Régler un son au clavier

Exemple : fermer le filtre du patch `fx-dist`.

1. Flèche droite jusqu'à la page `FILTER1` (les écrans la montrent).
2. `Tab` : la ligne `keys` passe à `EDIT`.
3. Tenir la barre d'espace (une note sonne) et tenir `S` : la coupure
   descend, la courbe de la case `CUT` glisse vers la gauche.
4. `Cmd` + `S` : le réglage est écrit dans `patches/essais/fx-dist.json`.

| Touche | Rôle |
|---|---|
| Flèches gauche, droite | module précédent, suivant : `OP 1` à `OP 4`, `SRC`, `MATRIX`, `MIXER`, `FILTER`, `RESO`, `AMP`, `ENV`, `LFO`, `STEPS`, `FX`, `BUS` |
| Flèches haut, bas | page ou exemplaire du module (`OP1`, `OP1ENV` et `OP1MUT`, `FILTER1` et `FILTER2`, `ENV1` à `ENV3`, `LFO1` à `LFO4`, pages de 8 pas des LFO en forme `step` dans `STEPS`, `FX`, `FX2` et `FXDIST`) |
| `Alt` + flèches gauche, droite | patch précédent, suivant du dossier du patch courant, par ordre alphabétique, en boucle. Les retouches non sauvées sont perdues |
| `Alt` + flèches haut, bas | premier patch du dossier précédent, suivant (`acid/`, `bass/`, `exp/`...). `Ctrl` fait de même si macOS ne garde pas `Ctrl` + flèches pour Mission Control |
| `1`, `2` | partie visée : pages, clavier dessiné, changement de patch, `Reload` et sauvegarde agissent sur elle. Dans les deux modes |
| `Maj` + `2` | éteindre la partie 2 |
| `Tab` | mode du clavier : `PLAY` (notes) ou `EDIT` (encodeurs) |
| `A Z E R T Y U I` | en `EDIT` : monter les encodeurs 1 à 8, tant que la touche est tenue |
| `Q S D F G H J K` | en `EDIT` : les descendre |
| `Maj` tenue | réglage 8 fois plus fin ; sur `TUNE` et `PIT` de la source, au centième de demi-ton |
| `Ctrl` tenue | page `FX` : l'encodeur change l'effet de la case au lieu de sa valeur. Case `TBL` d'un opérateur : l'encodeur change de dossier de tables (« Tables d'onde », « Parcourir les tables dans l'app »). `TUNE` et `PIT` de la source : l'encodeur saute d'octave en octave. Module `MOD` : l'encodeur change la source de la route |
| `Alt` tenue | module `MOD` seulement : l'encodeur change la destination de la route, réglage voisin du même module ; avec `Ctrl`, module voisin (« Modulation », « Régler les routes dans l'app »). Ailleurs, `Alt` tenue coupe les encodeurs |
| Barre d'espace | en `EDIT` : note d'essai, la dernière note jouée (do 3 à défaut) |
| `Retour arrière` tenue + touche d'encodeur | en `EDIT` : le réglage revient à son défaut (celui de son modèle pour une case de la source) |
| `Ctrl` + `Retour arrière` | en `EDIT` : les 8 cases de la page reviennent à l'état sauvé, le patch tel que lu ou écrit dans son fichier |
| `Ctrl` + `Maj` + `Retour arrière` | en `EDIT` : les 8 cases de la page à leurs défauts |
| `Ctrl` + `Entrée` | en `EDIT` : tirage au hasard des cases de la page, nouveau à chaque appui. Épargnés : `MDL`, `TYP`, `MUT1`, `MUT2`, les niveaux en dernière case (`LVL`, `NLVL`), le nombre de pas d'un LFO |
| `V` tenue | en `EDIT` : les 8 valeurs chiffrées à la place des dessins |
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

Un clavier MIDI branché joue dans les deux modes. Sur la page `MATRIX`,
seule la position dans la liste de matrices se règle ; les cases d'une
matrice et les macros se règlent encore dans le fichier. Les routes de
modulation se règlent sur le module `MOD`.

## Deux parties

Un synthé à deux parties, c'est deux instruments dans la même boîte :
chacun a son son (son patch) et répond à son propre canal MIDI, comme
deux musiciens qui lisent chacun leur portée. Ici les deux se partagent
les 16 voix, le delay et la réverbe. Tant que la partie 2 n'a pas de
patch, elle est éteinte et le synthé se comporte comme s'il n'avait
qu'une partie.

Exemple : une basse et sa réponse depuis `mr-brain`.

1. L'app est lancée sur `patches/bass/rolling.json` : c'est la partie 1,
   l'écran gauche porte `P1`.
2. Touche `2` : l'écran gauche passe à `P2`, le nom du patch à `OFF`. La
   partie 2 est visée mais encore éteinte.
3. `Alt` + flèche bas jusqu'au dossier `lead/`, `Alt` + flèche droite
   jusqu'à `cri-fm` : la partie 2 reçoit ce patch et s'allume. La basse
   n'a pas été coupée.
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

Les deux canaux se règlent dans `Audio / MIDI...`, listes `CH 1` et
`CH 2`. Ils ne sont pas dans le patch : un même patch se charge dans
l'une ou l'autre partie.

Ce qui suit le canal : les notes, la pression, la molette de modulation,
le pitch bend et « tout relâcher » (CC 120 ou 123), qui ne relâche que
la partie de son canal. La clock et le Start valent pour les deux.

Une note garde la partie de son enfoncement. Si la partie 2 s'allume, ou
si son canal change, pendant qu'une note est tenue, le relâchement
retrouve la bonne partie : aucune note ne reste collée.

### Ce que vise la partie visée

| Geste | Effet |
|---|---|
| Encodeurs en `EDIT`, note d'essai | règlent et jouent la partie visée |
| Clavier dessiné, touches de notes en `PLAY` | jouent la partie visée, quel que soit le canal |
| `Alt` + flèches, `Patch...`, `Reload` | changent le patch de la partie visée ; l'autre continue de sonner |
| `Cmd` + `S`, `Save` | écrivent le fichier du patch de la partie visée |
| Dessins des écrans, valeurs jouées | montrent la partie visée |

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
- **Le bus delay / réverbe.** La page `BUS` montre les mêmes réglages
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
  ]
}
```

| Clé | Rôle | Plage |
|---|---|---|
| `patch` | chemin du patch de la partie ; vide : pas de patch (partie 2 éteinte) | |
| `channel` | canal MIDI de la partie | 1 à 16 |
| `level` | niveau de la partie après ses effets ; vaut aussi pour ses envois au bus | 0 à 1 |
| `pan` | place de la partie entre gauche et droite, en balance | -1 à 1 |

Le fichier est réécrit à chaque changement de patch, de canal, et à
l'extinction de la partie 2. `level` et `pan` n'ont pas encore de
réglage dans la fenêtre : ils se changent dans le fichier, app fermée.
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
2. Baisser `op2.env.decay`, enregistrer.
3. Cliquer `Reload`, jouer.

Si le fichier a une erreur (paramètre inconnu, valeur hors plage, JSON
mal formé), elle s'affiche en rouge sous la ligne `voices` et le son
d'avant reste en place. `Reload` coupe les notes en cours.

## Retard

Une note sonne un bloc de la carte après son arrivée (512 échantillons =
10,7 ms, 128 = 2,7 ms), le même retard pour toutes : c'est ce qui garde
un rythme régulier quand plusieurs notes arrivent dans un même bloc. Pour
jouer au clavier, baisser la taille de bloc dans `Audio / MIDI...`.
