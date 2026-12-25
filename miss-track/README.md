# miss-track

Boîte de transition pour le live DT2 : capture du mix, boucle au tempo,
crossfader. Cadrage, décisions et phases : [SPEC.md](SPEC.md).

État : slice 1 faite et validée à l'essai (prototype sur le Mac : capture et
boucle, fondu à l'encodeur maître de la MK2). Slice 2 faite (la boucle suit le
tempo de la DT2, par tranches). Slice 3.A faite (effets `FILT`, `KILL`, `LOFI`
aux encodeurs). Slices 3.B (`DLY`, `FRZ`, `REV`) et 3.C (`RTRG`, `SPD`) faites. Slice 3.D
faite (menu, rubrique `FX`). Slice 4.A codée (scènes et verrous), à essayer. Slice 4.B codée (menu,
rubrique `SCENE`), à essayer. Slice 4.D codée (écrans de la MK2), à essayer.
Slices 7.A et 7.B codées (bibliothèque `mk2` et outil `mk2-probe`). Slice 7.C codée (l'app lit la MK2 en HID, sans `mr-brain trackz`), à essayer sur la machine.
Slice 8.A codée (`miss-track-pi`, hôte du moteur sur le Pi, sans fenêtre ; code commun aux deux hôtes dans `host/`) : construite et lancée sur le Pi, essayée le 2026-12-09, la sortie par le pont vers la prise casque décroche (SPEC.md, « État de 8.A ») ; limiteur de la boucle ajouté, validé à l'essai sur le Mac ; banc `miss-track-bench` et essai audio du 2026-12-09 dans SPEC.md.
Slices 10.A, 10.B, 10.D, 10.E et 10.H codées (gabarit d'effets par scène : chaque scène choisit ses 8 paramètres et l'ordre de ses inserts ; SHIFT + encodeur change le paramètre d'une case ; lot 1 d'effets : `GATE`, `DUCK`, `DROP`, `COMB` et leurs seconds paramètres `GATE2`, `DUCK2`, `COMB2` ; `LFO` et `LFO2` : un LFO calé sur la clock qui module le paramètre de la case placée juste avant la sienne ; lot 2 : mode `ROLL` de `RTRG`, `RTRG2` qui baisse la hauteur des répétitions, `SCAT` et `SCAT2` qui déplacent et retournent des doubles croches). Essai du 2026-12-10 : `DROP`, `COMB` et `LFO` validés, `GATE` corrigé (porte sur un quart, cran `3/16`), `GAIN` et vu-mètres ajoutés (10.I, v0.25.0) ; restent à essayer le lot 2, `GATE` corrigé, `DUCK` sur un autre pattern, `GAIN`, le reset général et les projets. Slice 10.J codée le 2026-12-13 (v0.29.0, à essayer) : `NOISE` et `NOISE2`, un souffle ajouté à la boucle en insert ; `NOISE` est la position de la variation (le fader fait la montée), `NOISE2` sa forme parmi 8 (`WHT`, `PNK`, `UP`, `DOWN`, `HP`, `BP`, `CRSH`, `DUST`). Slice 10.K codée le 2026-12-13 (v0.30.0, à essayer) : `FLNG` et `FLNG2`, un flanger en insert dont le retard balaie en triangle (6 ms, 0,3 ms, 6 ms) depuis la barre qui précède le départ de la butée A ; `FLNG` dose le signal retardé et la réinjection, `FLNG2` la durée d'un balayage (`8B`, `4B`, `2B`, `1B`, `1/2`, `1/4`). Slice 10.L codée le 2026-12-13 (v0.31.0, à essayer) : `CHOR` et `CHOR2`, un chorus en insert, deux voix autour de 12 ms modulées en quadrature, le canal droit un quart de tour plus loin, grave sec sous 150 Hz ; `CHOR` dose la part des voix et la profondeur, `CHOR2` la vitesse (0,1 à 5 Hz, sans clock). Slice 10.F, `RISE` codé le 2026-12-13 (v0.33.0, à essayer) : second de `DLY`, il ajoute de `-12` à `+12` demi-tons à chaque tour de la réinjection du delay (chaque écho plus haut ou plus bas que le précédent ; sous `FRZ`, le fragment gelé monte sans fin). `GRAIN` et `GRAIN2` codés le même jour (v0.34.0, à essayer) : le point de la boucle se fige quand `GRAIN` quitte 0 et la boucle se dissout en une nappe de 4 grains pris autour de ce point ; `GRAIN2` règle la taille des grains (20 à 250 ms).
Slice 12 codée (clock tirée de l'audio quand aucune clock MIDI n'arrive), essayée dans l'app le 2026-12-19.
Interface en anglais.

## Rangement

| Dossier | Contenu |
|---|---|
| `engine/` | moteur C++ sans JUCE ni libDaisy, le même code ira sur la Seed3 ; `bench/` : outil `miss-track-bench` |
| `app/` | hôte JUCE autonome du prototype Mac : audio, MIDI, fenêtre, projets |
| `host/` | code commun aux hôtes, sans JUCE : évènements vers le moteur (`Events`), case d'état du moteur (`EngineCell`, sur `StatusCell` de `../libs/host/`), `Mk2Facade` (évènements de la MK2 vers commandes, LED), `Mk2Thread` (le fil qui tient la MK2 en HID) ; la file sans verrou (`Queue`) est dans `../libs/host/` |
| `pi/` | hôte du Pi, sans fenêtre : `miss-track-pi` (client JACK `JackHost`, clock de la DT2 par le séquenceur ALSA `AlsaClock`) |
| `../libs/` | bibliothèques partagées avec `miss-tables` (cf. `../libs/README.md`) : `mk2/` (Maschine MK2 en HID, outil `mk2-probe`), `host/` (file sans verrou, suiveur de clock), `screen/` (écran en mémoire et police), `fx/` (les effets, une classe par effet ; `engine/LoopFx` les assemble), et leurs tests |
| `tools/` | `miss-track-fxref` : référence de rendus de `LoopFx` (une empreinte par cas) |
| `tests/engine/` | tests du moteur, en miroir de `engine/` |
| `tests/host/` | tests du code commun, en miroir de `host/` : évènements, case d'état, façade (sur les cas des tests de `mr-brain trackz`), fil de la MK2 sur une fausse poignée HID |

## Prérequis

- macOS, Command Line Tools (`xcode-select --install`).
- CMake 3.25 ou plus : `brew install cmake`.
- Réseau au premier `configure` : JUCE 9.0.6, Catch2 3.16.1 et hidapi 0.15.0 sont récupérés
  par FetchContent, versions épinglées dans `CMakeLists.txt`.

## Build

Le dossier de build vit hors du vault, dans `~/.cache/mr-trackz/build`.

```bash
cmake --preset default              # configure (Release)
cmake --build --preset default -j 8 # app + tests
cmake --preset default -DMISSTRACK_BUILD_APP=OFF   # moteur et tests seuls, sans JUCE
                                                  # (l'app, elle, demande MISSTRACK_BUILD_MK2_HID=ON, valeur par défaut)
```

## Lancer

```bash
open ~/.cache/mr-trackz/build/MissTrack_artefacts/Release/miss-track.app
```

MK2 branchée : l'app la prend elle-même en HID (ligne `MK2: direct (HID)`),
sans `mr-brain`. Un seul programme tient la MK2 à la fois : quitter `mr-brain
play`, `mr-brain trackz` et `mk2-probe` avant de lancer l'app. Débranchée puis
rebranchée, elle est reprise dans la seconde. Repli tant que la slice 7 n'est
pas validée : sans MK2 visible en HID, l'app écoute le port de
`../mr-brain/.venv/bin/mr-brain trackz`, comme avant.

DT2 branchée en USB, Overbridge ouvert. Au premier lancement, bouton
`Audio...` : entrée = le périphérique de la DT2, une seule paire de canaux
cochée (le main L / R), sortie = la carte son du Mac, 48 kHz. Les trois lignes
sous l'écran disent ce qui est branché (clock, MK2, audio).

| Commande MK2 | Effet |
|---|---|
| Encodeur maître | fondu, vers la droite pour aller en B ; quitter la butée A capture |
| REC | capture ; boucle audible : recapture à la barre de mesure suivante |
| SHIFT tenu + encodeur maître | longueur de la prochaine capture : 1, 2 ou 4 mesures |
| Encodeurs 1, 6, 7 | `FILT` (centre neutre), `KILL`, `LOFI` sur la boucle ; un tour pour la course |
| Encodeurs 4, 5 | `RTRG` (le début de chaque croche répété 2, 3, 4, 8 ou 16 fois), `SPD` (centre neutre ; hors du centre la boucle défile en bande libre : à droite jusqu'à 2 fois la vitesse, à gauche ralenti, arrêt, puis à l'envers ; elle se recale au retour au centre) |
| Encodeurs 2, 3, 8 | `DLY` (niveau du delay calé sur la clock), `FRZ` (la boucle se fige sur son dernier fragment), `REV` (envoi dans la reverb) |
| ERASE tenu + encodeur | le paramètre revient au neutre, et ses verrous à leur valeur préparée |
| SHIFT tenu + appui de l'encodeur maître | ouvre le menu, puis valide la ligne choisie, au relâchement ; tenu 0,6 s : referme tout, sans rien valider |
| SHIFT tenu + encodeur maître, menu ouvert | parcourt les lignes ; sur un réglage validé, change sa valeur, entendue aussitôt |
| Bouton de scène (les 8 au-dessus des écrans) | pose en B la scène de son type dans la banque courante : `FILTER`, `SPACE`, `RISER`, `ROLL`, `CHOP`, `CRUSH`, `FREEZE`, `LOOPER`, toujours à la même place ; LED pleine pour la scène en place, faible pour une scène utilisée, éteinte pour une vierge |
| Bouton de la scène en place, appuyé puis relâché seul (reclic) | banque suivante qui porte une variation utilisée de ce type, pour les 8 boutons ; les vierges sont sautées, retour à la première après la dernière |
| GROUP A à H | banque A à H (8 variations de chaque type, 8 x 8 = 64 scènes) ; le bouton de la banque courante est allumé en blanc ; la scène en place laisse la place à celle du même bouton dans la banque choisie ; banque A à chaque lancement |
| Bouton de scène tenu + encodeur | sauve le paramètre dans la scène : l'arrivée (verrou) si le fader est dans la moitié B de sa course, le départ s'il est dans la moitié A ; avec ERASE tenu : côté A le départ seul est retiré, côté B tout le verrou |
| Bouton de scène tenu + SHIFT tenu + encodeur | change le paramètre que cet encodeur tient dans la scène : la liste défile (`--`, puis les paramètres), le choix est rangé au relâchement de SHIFT ; un paramètre déjà présent échange sa case |
| Bouton de scène tenu + ERASE appuyé puis relâché | la scène est libérée (`--` à l'écran) ; elle garde ses verrous |
| ERASE tenu + appui de l'encodeur maître | tout revient au neutre : les valeurs courantes, et la scène 01 (`FILTER A`) revient en B ; les 64 scènes gardent leurs verrous |

Scènes (SPEC.md, « Slice 13 ») : la scène va toujours en B ; le fader mène
chaque paramètre de sa valeur réglée à l'encodeur (côté A) à son verrou dans
la scène (côté B). Un verrou peut porter un départ (SPEC.md, « Slice 14 ») :
le fader mène alors le paramètre du départ sauvé à l'arrivée, par exemple
`FILT` de -30 % à +80 % ; un départ écrit sur un paramètre sans verrou crée
l'arrivée à la valeur courante. Exemple : banque C, 3e bouton, `RISER C` est posée ; un
second appui passe à `RISER D`. Un réglage bougé à l'encodeur sans bouton tenu
reste local à la scène : dès qu'on en change, il est oublié, la nouvelle scène
joue ses verrous et le reste au neutre. Les pads ne servent pas. À l'écran, le
repère de la scène à droite du fondu, un repère sous la vignette de l'effet
pour son verrou. Les scènes se sauvent avec le projet (menu `PROJECT`),
départs compris (liste `starts` de `project-N.json`).

Menu : `BACK`, `FX` et `SCENE` à la racine. Rubrique `FX` : `DLY TIME` (1/16, 1/8,
3/16, 1/4), `DLY FBK` et `FILT RES` (0 à 100 %), `RTRG DIV` (1/4, 1/8, 1/16,
1/32), `FX LOCUT` (coupe-bas à l'entrée du delay et de la reverb : `OFF`, 100, 200, 400 Hz), `LFO WAVE` (forme du LFO : `TRI`, `SAW`, `SQR`, `RND` ; `SAW` revient à son départ sans saut, sur un huitième de la période), `RTRG MODE` (`STEP` : le retrig par divisions ; `ROLL` : chaque noire répétée 1, 2, 4 puis 8 fois sur un cycle de 4, 2 ou 1 mesures réglé à l'encodeur de `RTRG`), `NOISE LVL` (niveau du souffle de `NOISE`, en %), `NOISE RES` (résonance de ses formes filtrées : `HI`, `LO`), `NOISE TIME` (durée minimum de la montée du souffle sur toute sa course, fader poussé d'un coup : `OFF`, `1B`, `2B`, `4B`, `8B`), `FLNG FBK` (réinjection du flanger quand `FLNG` est à fond, de 0 à 90 %). Les réglages reviennent à leur valeur par défaut à chaque lancement.
Rubrique `SCENE` : `CLR B` (affichée avec la scène, `CLR RISER C`) vide la scène en place
(tous ses verrous) ; un premier appui affiche `OK ?`, le second vide, la
molette annule.

Écrans de la MK2 : l'app les dessine et les écrit en HID (ou `mr-brain trackz` les affiche, en repli). À
gauche, tempo, état de la boucle et longueur, puis `FILT`, `DLY`, `FRZ`, `RTRG`
au-dessus des encodeurs 1 à 4 (le menu ouvert prend leur place). À droite, le
fondu puis le repère de la scène (`RISER C`, `--` sans scène), puis `SPD`, `KILL`, `LOFI`, `REV` au-dessus des
encodeurs 5 à 8. Bouton de scène tenu : les cases montrent la scène (le départ si le fader est dans la moitié A, l'arrivée sinon), son repère passe en vidéo inverse. Chaque case
porte la vignette de son effet, animée par la valeur jouée et la clock (courbe
de `FILT`, porte de `GATE`, trous de `DROP`, point du `LFO`... ; SPEC.md,
« Slice 11 »), et son nom dessous ; un second paramètre (`GATE2`, `LFO2`...)
a son propre dessin et change aussi celui de son principal. La fenêtre du Mac affiche ces deux écrans,
agrandis deux fois.

Sous les écrans, la fenêtre montre la forme d'onde de la boucle figée et sa tête
de lecture ; elle s'allume en vert à chaque nouvelle capture. En haut à
droite : le pattern de la DT2 (si elle envoie ses Program Change) et les
mesures passées depuis le dernier mouvement du fondu.

Les mesures sont comptées depuis le Start de la DT2 : si l'écran affiche
`START ?`, arrêter puis relancer la DT2.

## Sans clock MIDI : le tempo vient de l'audio

Pour mixer une source sans clock, par exemple un lecteur du Mac routé dans
BlackHole : bouton `Audio...`, entrée = BlackHole. Sans message de clock MIDI
depuis 2 s, l'app écoute l'entrée ; après 4 à 5 secondes de musique, l'écran
affiche le tempo et `AUDIO`, et REC capture aussitôt. Morceaux finis à tempo
fixe, de 100 à 200 BPM (un morceau à 85 est lu à 170). Le premier temps de la
mesure est deviné : s'il est faux, la boucle part d'un autre temps. La grille
continue seule dans un passage sans kick et repart d'elle-même sur un autre
morceau, en 10 à 15 secondes. Réglé sur un seul vrai morceau, où la grille repart
encore trop souvent : à l'essai. Dès que la DT2 envoie sa clock, elle reprend
la main (`START ?` jusqu'à son Start). Détail : SPEC.md, « Slice 12 ».

Niveau faible à la sortie : BlackHole applique son volume au signal qui le
traverse. Monter le volume de sortie du Mac à 100 % pendant que BlackHole est
la sortie sélectionnée (ampli baissé d'abord), et celui du lecteur.

## Sans la MK2 : le clavier du Mac

Quand l'app ne trouve ni la MK2 ni le port `mr-brain trackz`, le clavier la
remplace, fenêtre de l'app au premier plan (les deux dernières lignes de la
fenêtre le disent). Les touches envoient au moteur les messages de la MK2.

| Geste de la MK2 | Clavier (AZERTY) |
|---|---|
| Encodeurs 1 à 8, vers la droite | `A Z E R T Y U I`, touche tenue |
| Encodeurs 1 à 8, vers la gauche | `Q S D F G H J K`, touche tenue |
| Bouton B tenu (clavier seul : la MK2 n'a plus ce bouton) | `X` tenu |
| SHIFT | Maj |
| Encodeur maître (fader, scène, menu) | flèches gauche et droite, un cran par appui |
| Fader poussé d'un coup en butée | double appui sur une flèche (ni `X`, ni Maj tenu) |
| Appui de l'encodeur maître | Entrée |
| Capture | Espace |
| ERASE tenu | Retour arrière tenu |

Au lancement, la scène 01 (`FILTER A`) est en B avec les 8 paramètres
d'origine sur les 8 encodeurs. Les scènes 02 à 64 partent de `FILT` seul, les
autres cases vides. Exemple : Maj tenu + `Z` tenu fait défiler le paramètre de
la case 2 (`DLY`, `FRZ`, `RTRG`...), sans ceux déjà pris par une autre case ;
relâcher Maj le range. `X` tenu + encodeur sauve un verrou dans la scène en
place, ou son départ si le fader est dans la moitié A. Pas de boutons de scène ni de banques au clavier : `X` tenu + flèches
parcourt les 64 scènes (vide, puis `FILTER A`, `SPACE A`... jusqu'à
`LOOPER H`).

## Tests

```bash
ctest --preset default                               # tout
ctest --preset default -R "recapture"                # un test, par nom
~/.cache/mr-trackz/build/miss-track-tests "[engine]"  # un fichier, par tag
```

Tags : `[clock]` (ClockFollowerTest, dans `../libs/tests/host/`), `[engine]` (EngineTest), `[limiter]` (limiteur de la boucle, dans LoopFxTest), `[stretch]`
(étirement, dans EngineTest), `[slice]` (SlicePlayerTest), `[fx]` (LoopFxTest et encodeurs ; `[delay]`, `[reverb]`), `[speed]` et `[retrig]` (vitesse et retrig, dans SlicePlayerTest et EngineTest), `[screen]`
(ScreenTest), `[menu]` (MenuTest, et le menu dans les autres fichiers), `[scenes]`
(ScenesTest, et les scènes dans les autres fichiers), `[mk2]` (Mk2ScreensTest et bibliothèque `mk2` ; `[input]` InputTest, `[leds]` LedsTest,
`[display]` DisplayTest, `[device]` DeviceTest), `[facade]` (Mk2FacadeTest), `[host]` (code commun ; `[queue]` QueueTest,
`[events]` EventsTest, `[status]` EngineCellTest, `[mk2thread]` Mk2ThreadTest).

Les tests de `../libs/` (`oalam-libs-tests` : bibliothèque `mk2`, file, écran en
mémoire) se construisent et se lancent avec ceux de `miss-track` : `ctest` les
compte dans le même total.

## Hôte du Pi : `miss-track-pi`

Le moteur sur le Pi, sans fenêtre (SPEC.md, « Slice 8 ») : les deux écrans de
la MK2 tiennent lieu de fenêtre. DT2 branchée en USB, `USB CONFIG` en audio
standard (pas Overbridge), envoi de la clock et du transport en USB ; MK2
branchée ; casque sur la prise jack du Pi.

Construire, depuis une copie des dossiers `miss-track/` et `libs/` sur le Pi, côte à côte (paquets `cmake`,
`libjack-jackd2-dev`, `libasound2-dev`, `libudev-dev` ; réseau au premier
`configure` pour Catch2 et hidapi) :

```bash
rsync -a --delete ../libs ../miss-track pi@mk-brain.local:mr-trackz/   # depuis le Mac : les deux dossiers côte à côte
cd ~/mr-trackz/miss-track                           # sur le Pi
cmake --preset pi                                   # sur le Pi : sans l'app JUCE
cmake --build --preset pi --target miss-track-pi -j3 # 2 min sur un 3B
```

Lancer, en SSH. Un seul programme tient la MK2 : le service mr-brain est
arrêté pendant l'essai. `jackd` pilote la carte de la DT2 (entrée) ; la prise
casque est une autre carte, reliée par le pont `alsa_out`, qui
rééchantillonne.

```bash
sudo systemctl stop mk-brain
export JACK_NO_AUDIO_RESERVATION=1
jackd -R -P 70 -d alsa -d hw:II -r 48000 -p 128 -n 3 &
alsa_out -j alsa_out -d hw:Headphones -r 48000 -c 2 &
~/.cache/mr-trackz/build-pi/miss-track-pi
# fin de l'essai : Ctrl-C, puis
pkill -x alsa_out; pkill -x jackd; sudo systemctl start mk-brain
```

Blocs de 128 : en blocs de 64, 103 décrochages en quelques minutes de jeu
le 2026-12-09 (4 en blocs de 128).

`miss-track-pi` relie ses entrées à `system:capture_1` et `2` et ses sorties à
`alsa_out:playback_1` et `2` ; `--in` et `--out` changent ces préfixes. Il
écrit une ligne d'état toutes les 10 secondes :

```
 160.0 BPM  load  35.1 %  xruns 0  in ok  out ok  clock run  MK2 ok
```

`load` : charge vue par JACK, pont compris. `clock` : `--` sans DT2, `stop`
ou `run` selon le transport. Les projets (`LOAD`, `SAVE`) n'ont pas d'effet
sur le Pi avant la 8.B.

## Référence de rendus des effets : `miss-track-fxref`

Avant une retouche de `LoopFx` ou de `../libs/fx/` qui ne doit pas changer
le son, garder la sortie de l'outil ; la comparer après.

```bash
cmake --build --preset default --target miss-track-fxref
~/.cache/mr-trackz/build/miss-track-fxref > /tmp/fxref-avant.txt   # avant la retouche
~/.cache/mr-trackz/build/miss-track-fxref | diff - /tmp/fxref-avant.txt   # après : rien ne doit sortir
```

106 cas, une empreinte par cas : chaque paramètre seul à trois valeurs puis
ramené au neutre, les 8 formes de `NOISE`, le gabarit plein, les réglages du
menu FX, avec et sans tempo. Les empreintes dépendent du compilateur et de
la machine : comparer deux sorties de la même machine.

## Banc du moteur : `miss-track-bench`

Temps de calcul du moteur par bloc, sans matériel audio : bruit en entrée,
48 kHz, 160 BPM, quatre situations (direct seul, boucle en B, mi-fondu avec
tous les effets, idem avec la DT2 passée à 170 BPM), blocs de 64 et de 128.
« Tous les effets » : deux scènes à gabarit plein, 16 paramètres verrouillés.
Puis une ligne par effet (slice 10.C) : la boucle en B avec lui seul, à fond,
et ce qu'il coûte en plus de la boucle sans effet.

```bash
cmake --build --preset default --target miss-track-bench
~/.cache/mr-trackz/build/miss-track-bench        # 20 s par situation ; un nombre en argument pour changer
```

Sur une machine sans CMake (le Pi), depuis une copie de `miss-track/` et de `libs/` côte à côte :

```bash
g++ -O2 -std=c++20 -I. -I../libs engine/*.cpp ../libs/screen/Screen.cpp ../libs/fx/*.cpp engine/bench/Bench.cpp -o miss-track-bench
```

« Charge » = temps de calcul / durée du bloc, sur un seul cœur ; le bloc le
plus lent compte plus que la moyenne. Mesures du 2026-12-09 : SPEC.md,
« Constats du banc sur le Pi ». Mesure par effet du 2026-12-13, sur le Mac :
SPEC.md, « Poids mesurés ».

## Vérifier la MK2 : `mk2-probe`

MK2 branchée, sans `mr-brain` ni l'app (un seul programme tient la MK2 à la fois) :

```bash
cmake --build --preset default --target mk2-probe
~/.cache/mr-trackz/build/mk2-probe     # Ctrl-C pour sortir
```

Attendu : une mire sur les deux écrans (pavé plein à gauche sur l'écran gauche, à droite
sur l'écran droit), le pad 1 en vert ; chaque bouton, encodeur et pad s'affiche dans le
terminal ; le pad frappé s'allume en blanc selon la pression, le bouton tenu s'allume
(GROUP A à H en magenta). À la sortie, LED et écrans s'éteignent. Code de retour 2 :
aucune MK2 visible ; 1 : ouverture ou échange refusé.
