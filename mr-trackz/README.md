# mr-trackz

Boîte de transition pour le live DT2 : capture du mix, boucle au tempo,
crossfader. Cadrage, décisions et phases : [SPEC.md](SPEC.md).

État : slice 1 faite et validée à l'essai (prototype sur le Mac : capture et
boucle, fondu à l'encodeur maître de la MK2). Slice 2 faite (la boucle suit le
tempo de la DT2, par tranches). Slice 3.A faite (effets `FILT`, `KILL`, `LOFI`
aux encodeurs). Slices 3.B (`DLY`, `FRZ`, `REV`) et 3.C (`RTRG`, `SPD`) faites. Slice 3.D
faite (menu, rubrique `FX`). Slice 4.A codée (scènes et verrous), à essayer. Slice 4.B codée (menu,
rubrique `SCENE`), à essayer. Slice 4.D codée (écrans de la MK2), à essayer.
Slices 7.A et 7.B codées (bibliothèque `mk2` et outil `mk2-probe`). Slice 7.C codée (l'app lit la MK2 en HID, sans `mk-brain trackz`), à essayer sur la machine.
Slice 8 cadrée (hôte du moteur sur le Pi, sans fenêtre), à coder ; banc `mr-trackz-bench` et essai audio du 2026-12-09 dans SPEC.md.
Interface en anglais.

## Rangement

| Dossier | Contenu |
|---|---|
| `engine/` | moteur C++ sans JUCE ni libDaisy, le même code ira sur la Seed3 ; `bench/` : outil `mr-trackz-bench` |
| `app/` | hôte JUCE autonome du prototype Mac : audio, MIDI, fenêtre ; `Mk2Direct` tient la MK2 en HID, `Mk2Facade` (sans JUCE) traduit ses évènements en commandes et allume ses LED |
| `mk2/` | bibliothèque C++ de la Maschine MK2 en HID, sans JUCE ni moteur : entrées, LED, écrans, périphérique (`Device`) ; `Hidapi` ouvre la MK2 par hidapi ; `probe/` : outil `mk2-probe` |
| `tests/engine/` | tests du moteur, en miroir de `engine/` |
| `tests/app/` | tests de la façade MK2 de l'app (`Mk2Facade`), sur les cas des tests de `mk-brain trackz` |
| `tests/mk2/` | tests de la bibliothèque `mk2`, en miroir de `mk2/`, sur les rapports d'exemple de mk-brain |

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
cmake --preset default -DMRTRACKZ_BUILD_APP=OFF   # moteur et tests seuls, sans JUCE
                                                  # (l'app, elle, demande MRTRACKZ_BUILD_MK2_HID=ON, valeur par défaut)
```

## Lancer

```bash
open ~/.cache/mr-trackz/build/MrTrackz_artefacts/Release/mr-trackz.app
```

MK2 branchée : l'app la prend elle-même en HID (ligne `MK2: direct (HID)`),
sans `mk-brain`. Un seul programme tient la MK2 à la fois : quitter `mk-brain
play`, `mk-brain trackz` et `mk2-probe` avant de lancer l'app. Débranchée puis
rebranchée, elle est reprise dans la seconde. Repli tant que la slice 7 n'est
pas validée : sans MK2 visible en HID, l'app écoute le port de
`../mk-brain/.venv/bin/mk-brain trackz`, comme avant.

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
| GROUP A ou B tenu + encodeur | verrou du paramètre dans la scène de cet emplacement ; avec ERASE tenu : le verrou est retiré |
| GROUP A ou B tenu + encodeur maître | scène de cet emplacement : vide (`--`), puis de 01 à 16 (referme aussi le menu) |
| GROUP A ou B tenu + ERASE appuyé puis relâché | l'emplacement est libéré (`A:--` ou `B:--`) ; la scène garde ses verrous |
| ERASE tenu + appui de l'encodeur maître | tout revient au neutre : les 8 valeurs courantes, et les emplacements A et B sont vidés (`A:--`, `B:--`) ; les 16 scènes gardent leurs verrous |

Scènes : le fader mène chaque paramètre de son côté A à son côté B ; un côté
sans verrou vaut la valeur réglée à l'encodeur seul. À l'écran, `A:01` et `B:02`
autour du fondu, un repère au-dessus de la barre pour le verrou de A, dessous
pour celui de B. Les scènes ne sont pas encore sauvées.

Menu : `BACK`, `FX` et `SCENE` à la racine. Rubrique `FX` : `DLY TIME` (1/16, 1/8,
3/16, 1/4), `DLY FBK` et `FILT RES` (0 à 100 %), `RTRG DIV` (1/4, 1/8, 1/16,
1/32). Les réglages reviennent à leur valeur par défaut à chaque lancement.
Rubrique `SCENE` : `CLR A` et `CLR B` (affichées avec la scène, `CLR A:01`) vident la scène en place en A ou en B
(tous ses verrous) ; un premier appui affiche `OK ?`, le second vide, la
molette annule.

Écrans de la MK2 : l'app les dessine et les écrit en HID (ou `mk-brain trackz` les affiche, en repli). À
gauche, tempo, état de la boucle et longueur, puis `FILT`, `DLY`, `FRZ`, `RTRG`
au-dessus des encodeurs 1 à 4 (le menu ouvert prend leur place). À droite, le
fondu entre `A:01` et `B:02`, puis `SPD`, `KILL`, `LOFI`, `REV` au-dessus des
encodeurs 5 à 8. A ou B tenu : les cases montrent la scène tenue.

Sous l'écran, la fenêtre montre la forme d'onde de la boucle figée et sa tête
de lecture ; elle s'allume en vert à chaque nouvelle capture. En haut à
droite : le pattern de la DT2 (si elle envoie ses Program Change) et les
mesures passées depuis le dernier mouvement du fondu.

Les mesures sont comptées depuis le Start de la DT2 : si l'écran affiche
`START ?`, arrêter puis relancer la DT2.

## Tests

```bash
ctest --preset default                               # tout
ctest --preset default -R "recapture"                # un test, par nom
~/.cache/mr-trackz/build/mr-trackz-tests "[engine]"  # un fichier, par tag
```

Tags : `[clock]` (ClockFollowerTest), `[engine]` (EngineTest), `[stretch]`
(étirement, dans EngineTest), `[slice]` (SlicePlayerTest), `[fx]` (LoopFxTest et encodeurs ; `[delay]`, `[reverb]`), `[speed]` et `[retrig]` (vitesse et retrig, dans SlicePlayerTest et EngineTest), `[screen]`
(ScreenTest), `[menu]` (MenuTest, et le menu dans les autres fichiers), `[scenes]`
(ScenesTest, et les scènes dans les autres fichiers), `[mk2]` (Mk2ScreensTest et bibliothèque `mk2` ; `[input]` InputTest, `[leds]` LedsTest,
`[display]` DisplayTest, `[device]` DeviceTest), `[facade]` (Mk2FacadeTest).

## Banc du moteur : `mr-trackz-bench`

Temps de calcul du moteur par bloc, sans matériel audio : bruit en entrée,
48 kHz, 160 BPM, quatre situations (direct seul, boucle en B, mi-fondu avec
tous les effets, idem avec la DT2 passée à 170 BPM), blocs de 64 et de 128.

```bash
cmake --build --preset default --target mr-trackz-bench
~/.cache/mr-trackz/build/mr-trackz-bench        # 20 s par situation ; un nombre en argument pour changer
```

Sur une machine sans CMake (le Pi), depuis une copie de `engine/` :

```bash
g++ -O2 -std=c++20 -I. engine/*.cpp engine/bench/Bench.cpp -o mr-trackz-bench
```

« Charge » = temps de calcul / durée du bloc, sur un seul cœur ; le bloc le
plus lent compte plus que la moyenne. Mesures du 2026-12-09 : SPEC.md,
« Constats du banc sur le Pi ».

## Vérifier la MK2 : `mk2-probe`

MK2 branchée, sans `mk-brain` ni l'app (un seul programme tient la MK2 à la fois) :

```bash
cmake --build --preset default --target mk2-probe
~/.cache/mr-trackz/build/mk2-probe     # Ctrl-C pour sortir
```

Attendu : une mire sur les deux écrans (pavé plein à gauche sur l'écran gauche, à droite
sur l'écran droit), le pad 1 en vert ; chaque bouton, encodeur et pad s'affiche dans le
terminal ; le pad frappé s'allume en blanc selon la pression, le bouton tenu s'allume
(GROUP A à H en magenta). À la sortie, LED et écrans s'éteignent. Code de retour 2 :
aucune MK2 visible ; 1 : ouverture ou échange refusé.
