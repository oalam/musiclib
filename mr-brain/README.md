# mr-brain

Maschine MK2 en HID brut devant la Digitakt II. La spec fait foi :
[SPEC.md](SPEC.md) (ce que fait l'outil et la cible). Cadrages, décisions
datées et mesures : [ARBITRAGES.md](ARBITRAGES.md). Mode `ASEQ` :
[SEQUENCEUR.md](SEQUENCEUR.md). Avancement : [CHANGELOG.md](CHANGELOG.md).

## Installation (Mac, prototype)

```bash
cd mr-brain
python3.12 -m venv .venv
.venv/bin/pip install -e '.[dev]'
```

## Installation (Raspberry Pi, slice 7)

Pi 3 Model B sous Raspberry Pi OS Trixie Lite 64 bits (hôte `mk-brain.local`,
utilisateur `pi`). Clone partiel du seul dossier `mr-brain/`, avec une clé de
déploiement en lecture seule (`~/.ssh/mkbrain_deploy`) :

```bash
sudo apt install git python3-venv python3-dev build-essential libasound2-dev \
  libusb-1.0-0-dev libudev-dev
git clone --filter=blob:none --no-checkout git@github.com:oalam/musiclib.git
cd musiclib && git sparse-checkout set mr-brain && git checkout master
cd mr-brain && python3 -m venv .venv && .venv/bin/pip install -e '.[dev]'
sudo cp deploy/99-mk-brain.rules /etc/udev/rules.d/
sudo udevadm control --reload && sudo udevadm trigger
sudo cp deploy/mk-brain.service deploy/mk-brain-pull.service /etc/systemd/system/
sudo systemctl daemon-reload && sudo systemctl enable mk-brain-pull
sudo systemctl enable --now mk-brain
journalctl -u mk-brain -f        # journal du service
```

### Migration du Pi après le renommage (2026-12-10, à faire une fois)

Le clone du Pi ne suit que l'ancien dossier `mk-brain/`. À son prochain
`git pull`, ce dossier se vide de ses fichiers suivis et le service ne
démarre plus. À faire sur le Pi, avant ou juste après le premier pull qui
apporte le renommage :

```bash
sudo systemctl stop mk-brain mk-brain-pull
cd ~/musiclib && git sparse-checkout set mr-brain && git pull
mv mk-brain/state mr-brain/state        # sessions et presets du Pi
rm -rf mk-brain                         # l'ancien environnement Python
cd mr-brain && python3 -m venv .venv && .venv/bin/pip install -e '.[dev]'
sudo cp deploy/mk-brain.service deploy/mk-brain-pull.service /etc/systemd/system/
sudo systemctl daemon-reload && sudo systemctl start mk-brain
```

L'hôte (`mk-brain.local`), les unités systemd, la règle udev et
`/run/mk-brain` gardent leur nom. Procédure écrite sans le Pi, non essayée.

Au démarrage : `mr-brain play` sans attendre le réseau ; le `git pull` se
fait à part quand le réseau arrive et relance le service si `mr-brain/` a
changé. Extinction propre : SHIFT + ERASE tenus 2 s. Un nouveau
commit qui échoue deux fois revient à `state/last_good` ; MK2 ou DT2
absente (code de sortie 3) ne compte pas comme un échec, le service attend
le branchement (SPEC « Service et retour arrière »).

Synchro Mac / Pi : `play` lancé sur le Mac échange avec le Pi, par SSH, au
lancement et à l'arrêt, `state/session-<projet>.json`,
`state/aseq-<projet>.json` (banque de séquences d'`ASEQ`) et
`state/arp-presets.json` (section `pi` de la config, `host: ""` pour la
couper ; SPEC « Synchro Mac / Pi des réglages appris »).

## Configuration

`config/default.yaml` : canal, courbe de vélocité, seuils d'aftertouch, quantize, arpégiateur, ses motifs et ses presets (`arp`, `arp.motifs`, `arp.progressions`, `arp.presets` ; presets sauvés depuis la MK2 dans `state/arp-presets.json`), longueur de phrase, boucle de gestes (`play.loop_bars`), écran d'accueil
(`play.splash_ms`), synchro avec le Pi (`pi`),
couleurs, dispositions du clavier (B-H), table `mpc` des 16 pads (track, tranche,
label, couleur).

Manuel : [manual/](manual/_index.md), une note par thème, assemblé par
`manual/assemble.sh` ; captures régénérées dans `manual/img/` par
`.venv/bin/python docs/screens.py` (écrans et LED rendus par le vrai code).
L'ancien guide, [docs/GUIDE.md](docs/GUIDE.md) (v0.49.0), reste jusqu'à ce que
toutes les notes du manuel soient écrites.

`projects/<set>.yaml` : fiche de chaque banque (titre, tempo, tonique, mode,
phrase), **généré** par `mr-brain convert` depuis le front matter `mrbrain:` de
la doctrine du set (`digitakt/doctrine-dt2-<set>.md`), recoupé avec le
`library/lives/<set>.json` qu'il référence (banques, tonalités, tempos : une
divergence est une erreur qui donne la ligne fautive). Ne pas l'éditer à la
main : modifier la doctrine, reconvertir, commiter les deux.
En live, la banque du dernier Program Change reçu de la DT2 donne la phrase,
la tonique et le mode affichés ; en design, celle choisie par GROUP.
`tests/test_convert.py` échoue si le projet commité est périmé.

## Commandes

```bash
.venv/bin/mr-brain list               # interfaces HID de la MK2
.venv/bin/mr-brain spike              # mire, balayage LED, écho des contrôles, bilan à Ctrl-C
.venv/bin/mr-brain spike --raw --no-chase   # + rapports bruts en hexa
.venv/bin/mr-brain play               # sélection de projet (maître : choisir, appui : charger ;
                                      # dernier joué présélectionné, SHIFT + BROWSE = y revenir),
                                      # pads en MPC (table mpc), PAD MODE = MPC / clavier,
                                      # GROUP A-H = banque, boutons d'écran 1-4 = menu
                                      # (maître : régler l'entrée au focus,
                                      # appui : focus suivant),
                                      # flèches BROWSE = page d'encodeurs ◀ ▶ en boucle,
                                      # flèches de transport = octave du clavier (±4),
                                      # compteur de phrases (SHIFT + PLAY / GROUP n = recalage)
.venv/bin/mr-brain play --dry-run     # sans DT2, notes affichées
.venv/bin/mr-brain play --project projects/solaris.yaml   # projet chargé sans sélection
.venv/bin/mr-brain play --sim         # sans MK2 : fenêtre et clavier du Mac (cf. « Sans la MK2 »)
.venv/bin/mr-brain play --synth --bpm 160   # sans DT2 : clock interne, notes vers l'app miss-tables
.venv/bin/mr-brain play --sim --synth --project projects/solaris.yaml   # rien de branché
.venv/bin/mr-brain play --sim --synth --random --project projects/solaris.yaml   # deux voix d'ASEQ tirées au hasard, qui jouent dès le lancement
.venv/bin/mr-brain play --raw-per-step 8   # essai d'une course d'encodeur fixe, sans accélération
                                      # ni toucher à encoders.raw_per_step (8 : 0-127 en un tour)
.venv/bin/mr-brain play --show-speed  # console : vitesse de l'encodeur tourné (brut/s), pour
                                      # régler encoders.accel.slow et fast
                                      # derniers réglages repris de state/session-<projet>.json
.venv/bin/mr-brain convert ../digitakt/doctrine-dt2-solaris.md   # → projects/solaris.yaml
.venv/bin/mr-brain clock              # BPM, transport, gigue d'arrivée des ticks
.venv/bin/mr-brain clock --bench-note 3   # + note 3 (track 4) envoyée à chaque noire, gigue d'envoi
.venv/bin/mr-brain trackz             # façade MK2 de miss-track : encodeurs, maître, SHIFT, GROUP A / B,
                                      # REC, ERASE → CC 16 à 30, pads → CC 32 à 47, sur le port virtuel « mr-brain trackz »
                                      # (table dans miss-track/SPEC.md) ; sans DT2 ni moteur ;
                                      # affiche les écrans que l'app miss-track renvoie en SysEx
.venv/bin/mr-brain trackz --show      # + chaque message envoyé dans la console
```

## Sans la MK2 ni la DT2 (slice 32)

```bash
uv pip install --python .venv/bin/python -e '.[sim]'   # une fois : pygame-ce
.venv/bin/mr-brain play --sim --synth --project projects/solaris.yaml
```

`--sim` ouvre une fenêtre à la place de la MK2 ; `--synth` remplace la DT2
par une clock interne (`--bpm`, sinon `sim.bpm`) et envoie notes et clock
sur le port MIDI `miss-tables` : l'app `miss-tables` doit être ouverte. Les
deux options sont indépendantes (`--sim` seule joue la DT2, `--synth` seule
joue le synthé depuis la vraie MK2). Sans `--project`, le transport part
quand un projet est choisi.

Sans `--synth`, `play` ouvre aussi le port `miss-tables` s'il existe : les
tracks 17 et 18 y jouent les deux parties de l'app, sur les canaux
`synth.channels` de la config (13 et 14), et la clock de la DT2 y est
recopiée. App fermée, `play` démarre comme avant et l'écrit au lancement.

Sur la MK2, `ALL` choisit la track 17 et `AUTO WRITE` la 18 (étiquettes
`SYN 1` et `SYN 2`) : les pads passent en clavier et jouent la partie,
`ARPG` et `ASEQ` aussi. À l'écran la track se lit `S1` ou `S2`, les cases
des encodeurs de page restent vides. MUTE + `SYN n` coupe ou rend la
partie (LED faible : coupée ; pleine : track choisie). SELECT + pad
revient à une track de la DT2. Dans la fenêtre `--sim`, les deux boutons
se cliquent (`ALL` et `AUTO WRITE`, sous-titrés `SYN 1` et `SYN 2`).

Clavier AZERTY, touches lues à leur place physique, fenêtre au premier plan :

| Geste de la MK2 | Clavier | Souris |
|---|---|---|
| Pads 13-16, 9-12, 5-8, 1-4 | `& é " '`, `A Z E R`, `Q S D F`, `W X C V` ; tenue = pad tenu | clic ; clic droit = tenu jusqu'au suivant |
| Encodeurs 1 à 8, vers la droite | `T Y U I O P ^ $`, tenue | molette sur l'encodeur |
| Encodeurs 1 à 8, vers la gauche | `G H J K L M ù` et la touche suivante, tenue | molette |
| 8 boutons d'écran | les 8 chiffres au-dessus, de `(` à `-` | clic |
| SHIFT, ERASE, PAD MODE | Maj, Retour arrière, Tab | clic, clic droit = tenu |
| PATTERN, NAVIGATE, DUPLICATE, NOTE REPEAT, SELECT, MUTE | `B N , ; : =` | clic, clic droit = tenu |
| Encodeur maître, son appui | flèches gauche et droite, Entrée | molette, clic |
| Octave du clavier (flèches de transport) | flèches bas et haut | clic |
| Frappe forte (vélocité 127 au lieu de 100) | Alt tenu | |
| Transport de la clock interne | Espace | |
| Pages d'encodeurs (BROWSE gauche et droite) | les deux touches du bord gauche, `@` et `<` | clic |
| SWING (page `TIME` d'`ASEQ`) | Échap | clic |
| `RAND` d'`ASEQ` (PATTERN tenu + NOTE REPEAT) | Ctrl gauche ; avec Maj : `PREV` | clic sur `RAND` ou `PREV` |
| Autres boutons | | clic, clic droit = tenu |

Les boutons sont rangés comme sur la MK2 (blocs de gauche, colonne des
modes le long des pads). Chaque touche est écrite en pastille claire sur sa
commande ; autour d'un encodeur, la touche de gauche baisse, celle de
droite monte. La ligne jaune du bas dit ce qu'on peut faire dans le mode
en cours.

Pas de pression continue au clavier : l'aftertouch garde la valeur de la
frappe.

Essayer `ASEQ` (slices 30.A à 30.F et 30.I, [SEQUENCEUR.md](SEQUENCEUR.md)) : `B` (ARPG),
`;` (maintien), une touche de pad, `N` (NAVIGATE) ; sans le maintien, garder
la touche de pad enfoncée pendant l'appui sur `N`. Les 16 touches de pad sont alors
les 16 pas : appui bref = allumé ou éteint, touche tenue + `T` / `G` =
décalage `OFS` du pas. Sans pad tenu : `T` / `G` `LEN`, `I` / `K` `OLEN`,
`P` / `M` `GATE`, `^` / `ù` `TRS`, `$` et la touche du dessous `AMP`.
Touche de pad tenue (30.B) : `Y` / `H` `TYP`, `U` / `J` `DUR`, `^` / `ù`
`PRB`, `$` et la touche du dessous `CND`.
Touche de pad tenue (30.F) : `I` / `K` `ACC`, `O` / `L` `MAX`, `P` / `M`
`MOD`. Un pas à `ACC` +1 monte d'un degré à chaque tour, jusqu'à `MAX`.
Sans pad tenu (30.E) : `Y` / `H` `PLS`, `U` / `J` `ROT`, `O` / `L` `RND`.
`B` tenue + `;` : `RAND`, une ligne tirée au hasard à la mesure suivante ;
`B` et Maj tenues + `;` : `PREV`, la ligne d'avant.
Retour arrière (ERASE) tenu + touche de pad : le pas à neuf ; bref : la
séquence à plat. `,` (DUPLICATE) tenue + touches de pad : la première est
copiée sur les suivantes.
`N` tenue + touches de pad (30.C) : le clavier, pour changer de notes ; `N`
brève : retour en `ARPG`. `B` tenue : `U` / `J` `KEY`, `I` / `K` `SCAL`
(effet à la mesure suivante), Retour arrière : tonalité et gamme de la
bank ; `B` et Maj tenues, `I` / `K` : `MOT`, le motif copié dans le rythme.
Clic sur SWING (30.I) : la page `TIME` ; nouveau clic : retour à `SEQ`.
`T` / `G` `SWNG`, `Y` / `H` `GRV`, `U` / `J` `AMT`, `I` / `K` `SRC`, `O` /
`L` `HOLD`, `P` / `M` `EVRY`, `^` / `ù` `DEST`, `$` et la touche du dessous
`DPTH`. Pour entendre un accident : `SRC` à `RAMP`, `EVRY` à `2B`, `DPTH`
à 100 % ; la seconde mesure de chaque paire tourne en 12, 7, 5 puis 3 pas,
et `SIG 12/16` s'écrit en haut de l'écran droit.
`,` brève (30.D) : capture, puis retour à la mesure suivante ; Maj + `,` :
capture oubliée. `B` et Maj tenues + touche de pad : la séquence sauvée
dans cet emplacement ; `B` tenue + touche de pad : son rappel.

## Tests

```bash
.venv/bin/pytest                                  # tout (hors matériel)
.venv/bin/pytest tests/test_hid_mk2.py            # un fichier
.venv/bin/pytest tests/test_hid_mk2.py::test_encoder_wraps_both_ways   # un test
.venv/bin/ruff check . && .venv/bin/ruff format --check . && .venv/bin/mypy src tests
```
