# Jouer le synthé sur le Mac

Le synthé n'a pas encore de façade : sur le Mac, c'est une petite app
qui reçoit des notes MIDI et sort le son sur la carte son, comme un
instrument virtuel sans ses boutons. Le son, lui, vient d'un fichier de
patch. Cette note dit comment la lancer, lui envoyer des notes et
changer de patch.

```bash
cd miss-tables
cmake --preset default && cmake --build --preset default
open ~/.cache/miss-tables/build/MissTables_artefacts/Release/miss-tables.app --args "$PWD/patches/stack.json"
```

L'app sort sur la sortie audio courante du Mac. Sans chemin en argument,
elle reprend le dernier patch chargé ; au tout premier lancement, le patch
par défaut du moteur (`PARA`).

## D'où viennent les notes

| Source | Comment |
|---|---|
| Port MIDI virtuel `miss-tables` | créé par l'app tant qu'elle tourne ; un séquenceur, un DAW ou `mr-brain` y envoient leurs notes |
| Un clavier ou une interface MIDI | à cocher une fois dans `Audio / MIDI...`, liste « Active MIDI inputs » ; le choix est gardé |
| Le clavier dessiné dans la fenêtre | clic sur une touche, ou les touches du Mac (`A W S E D F T G Y H U J K`, rangée de do 2 à do 3) quand la fenêtre a le focus |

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
| `Audio / MIDI...` | carte de sortie, taille de bloc, entrées MIDI |
| `Patch...` | choisir un fichier de patch |
| `Reload` | relire le fichier du patch en place |
| `x1` / `x2` / `x4` | suréchantillonnage du calcul (x2 au lancement) ; en changer coupe les notes |
| `patch` | nom du patch et de son fichier |
| `audio` | carte, fréquence, taille de bloc ; en rouge si la carte n'est pas à 48 kHz |
| `midi in` | les entrées écoutées |
| `voices` / `load` / `worst` | voix qui sonnent sur 16, charge moyenne, pire bloc des 2 dernières secondes |

Le synthé calcule à 48 kHz. Si la carte tourne à une autre fréquence, la
ligne `audio` passe en rouge et tout sonne trop haut ou trop bas : régler
48000 Hz dans `Audio / MIDI...`.

## Régler un son

Exemple : raccourcir la brillance du patch `stack`.

1. Ouvrir `patches/stack.json` dans un éditeur de texte, à côté de l'app.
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
