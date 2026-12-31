# Écrire un patch

Un patch est la mémoire d'un son : la liste de tous ses réglages. Sur
une machine, on l'enregistre d'un bouton ; ici c'est un fichier texte,
que la fenêtre de l'app écrit quand on sauve (« Jouer le synthé sur le
Mac ») et qu'on peut aussi écrire à la main : les cases d'une matrice
et les macros ne se règlent encore que là. N'y figurent que
les réglages qui s'écartent de leur valeur par défaut. Cette note
donne la forme du fichier ; le sens de chaque réglage est dans la note
de son module.

Un patch est un fichier JSON dans `patches/`. Tout ce qui n'est pas écrit
garde sa valeur par défaut.

```json
{
  "name": "stack",
  "params": {
    "op2.ratio": 2.0, "op2.env.decay": 0.4, "op2.env.sustain": 0.3,
    "op1.table": "saw",
    "amp.release": 0.3
  },
  "matrices": [
    { "preset": "STACK" },
    null,
    { "cells": [ { "from": 2, "to": 1, "depth": 0.3, "type": "phase" } ],
      "out": [1, 0, 0.5, 0] }
  ]
}
```

- `matrices` : au plus 8 entrées. `null` laisse l'emplacement vide.
  `preset` part d'un préréglage ; `cells` ajoute ou remplace des cases
  (`type` : `phase` par défaut, `ring` ou `sync`) ;
  `out` donne les 4 niveaux de sortie, de `OP 1` à `OP 4`.
- `routes` : au plus 32 entrées, `null` laisse une route libre.
- `wavelists` : une liste de 1 à 8 formes par opérateur (`op1` à `op4`),
  voir « Liste de formes » dans « Tables d'onde ».
- `steps` : objet facultatif, une liste de 1 à 64 pas en demi-tons par
  LFO (`"steps": { "lfo1": [0, 7, 12, 3] }`), lue par la forme `step`,
  voir « Le LFO à pas » dans « Modulation ».
- **Réglages de page d'un effet** (`fx.comb.note`, `fx.dist.type`,
  `fx.gate.div`... ; voir « Effets », « Réglages ») : dans `params`,
  comme les autres. Un réglage à crans s'écrit par son nom
  (`"fx.dist.type": "DIODE"`, `"fx.gate.div": "1/8"`), la note du
  peigne en demi-tons au-dessus du do 2. La sauvegarde les écrit au
  plus court : un réglage de page à son défaut n'est pas écrit, et sa
  ligne quitte le fichier quand il y revient.
- `bus` : objet facultatif, les réglages du delay et de la réverbe
  communs, écrits sans le préfixe `bus.`
  (`"bus": { "delay.time": 16, "reverb.time": 5 }`), voir « Bus :
  delay et réverbe ». Le bus est commun aux deux parties : si un seul
  des deux patchs chargés porte un objet `bus` qui s'écarte des
  défauts, le bus prend le sien ; si les deux en portent, celui de la
  partie 1 ; si aucun n'en porte, le bus revient aux défauts. Le choix
  est refait à chaque patch chargé.
- Cases d'effets : un patch qui ne cite pas `fxN.type` porte dans la
  case `N` l'effet de la chaîne par défaut (`DIST`, `LOFI`, `EQ`,
  `CLIP`, `CHOR`, `DLY`, `REV`, `GAIN`), à 0. Il suffit donc d'écrire
  les cases qui jouent, avec leur type et leur valeur
  ([Les effets](18b-effets.md), « La chaîne par défaut »).
- `cc` : objet facultatif, la table de CC du patch : numéro de CC vers
  nom de réglage (`"cc": {"20": "filter1.cutoff", "23": "fx.dist.mix",
  "24": "bus.delay.feedback", "25": "level"}`). 16 entrées au plus, sur
  les numéros 20 à 31 et 102 à 119 ; un réglage du bus s'écrit `bus.` +
  son nom. Un CC reçu sur le canal de la partie pose la valeur du
  réglage, de 0 à 127 sur toute sa course, sans retoucher le patch.
  Sans cet objet : CC 20 `filter1.cutoff`, CC 21 `filter1.res`, CC 22
  `level`.
- `level` : nombre facultatif, le niveau du patch en dB, de -24 à 12
  (`"level": 4`). Il sert à mettre deux patchs à égalité : il agit
  après les effets d'insert et la case `GAIN`, donc sans changer ce qui
  entre dans une saturation. Sans la clé : 0 dB. Dans la fenêtre, c'est
  la case `VOL` de la page `AMP`.
- Une erreur (nom de paramètre inconnu, valeur hors plage, table ou
  préréglage inconnu) arrête le rendu avec un message qui la nomme.

## Anciens patchs

Jusqu'à la version 0.78, sept réglages d'effet occupaient une case à
eux, à côté de la case de l'effet : les « seconds ». Un peigne sur le
la 2 s'écrivait sur deux cases :

```json
"fx1.type": "COMB",  "fx1.value": 0.5,
"fx2.type": "COMB2", "fx2.value": 0.257
```

Il s'écrit maintenant sur une case et un réglage de page :

```json
"fx1.type": "COMB", "fx1.value": 0.5,
"fx.comb.note": 9
```

| Ancienne case | Réglage de page | Conversion de la valeur |
|---|---|---|
| `COMB2` | `fx.comb.note` | cran de 0 à 36 : 0.257 x 37 = 9,5, soit 9 (la 2) |
| `CHOR2` | `chorus.speed` de l'objet `"bus"` | en Hz : 0,1 x 50^valeur (0.7 donne 1,55 Hz) |
| `NOISE2` | `fx.noise.type` | cran parmi 8, écrit par son nom |
| `DIST2` | `fx.dist.type` | cran parmi 12, écrit par son nom |
| `GATE2` | `fx.gate.div` | cran parmi 5, écrit par son nom |
| `FLNG2` | `fx.flng.rate` | cran parmi 6, écrit par son nom |
| `LFO2` | `fx.lfo.rate` | cran parmi 8, écrit par son nom |

Un cran se lit par valeur x nombre de crans, arrondi vers le bas.

- **Un ancien patch se charge toujours.** Le second est converti à la
  lecture, sa case est libérée ; les autres cases ne bougent pas de
  place. Le son est le même.
- **La sauvegarde réécrit le fichier** sous les nouveaux noms.
- **Une route qui visait la case d'un second** suit le réglage s'il est
  continu (`COMB2`) ; vers un second à crans ou vers la vitesse du
  chorus, elle est retirée.
- **La vitesse du chorus s'écrivait `"fx.chor.rate"`** dans `"params"`,
  quand le chorus était un effet de la partie. Il est commun depuis la
  version 0.79 : la valeur est lue et va à `chorus.speed` de l'objet
  `"bus"`, créé s'il manque (un `chorus.speed` déjà écrit l'emporte).
  Une route qui visait `fx.chor.rate` est retirée. La sauvegarde et
  `--migrate` réécrivent le fichier.
- **La case `LFO` ne module plus un second** : elle ne vise que le
  niveau de la case d'avant.
- **Le coupe-bas du bus s'écrivait `"lowcut"`**, un seul réglage pour
  l'entrée du delay et celle de la réverbe. Il est encore lu : sa
  valeur va à `delay.hpf` et à `reverb.hpf`, sauf pour celui des deux
  que le patch cite lui-même. La sauvegarde et `--migrate` écrivent les
  deux noms. La réverbe sonne pareil ; les échos du delay perdent un
  peu plus de grave à chaque tour (voir « Bus », « L'ancien
  coupe-bas »).
- **Le temps du delay s'écrivait par un nom** (`"delay.time": "1/8"`).
  Les quatre anciens noms sont encore lus : `"1/16"` vaut 8, `"1/8"`
  16, `"3/16"` 24, `"1/4"` 32, en 128es de mesure. La sauvegarde écrit
  le nombre.
- **Les échos n'entrent plus d'office dans la réverbe** : un ancien
  patch qui ouvre ses deux envois `DLY` et `REV` n'a pas le même son
  qu'avant (voir « Bus : delay et réverbe », « Les deux envois »).
- **Migrer d'un coup** : `miss-tables-render --migrate patches/*/*.json`
  réécrit sur place les patchs qui portent un ancien second et ne
  touche pas aux autres. Un fichier n'est écrit que si le patch relu a
  les mêmes réglages qu'avant ; relancer la commande ne change plus
  rien. Les patchs livrés sont déjà migrés.

## La bibliothèque de patchs

`patches/` est rangé par rôle de l'instrument dans un morceau. Le bouton
`PATCH` de l'app ouvre sur le dossier du patch en cours : de là, on
remonte d'un cran pour changer de famille.

| Dossier | Instruments |
|---|---|
| `bass/` | `reese` (deux scies désaccordées), `sub` (sinus), `rolling` (basse courte qui roule), `growl-fm` (FM qui grogne), `wobble` (filtre balancé à la croche), `kickbass` (sinus à chute de hauteur, longue queue), `pulse` (largeur d'impulsion qui bouge), `offbeat` (donk FM court, pour le contretemps tribe), `rumble` (grave saturé puis coupé à 160 Hz), `hardtek` (scie et carré dans un `LP MS20` poussé), `neuro` (scies désaccordées dans un `SVF LBH` balancé à la noire, pour la DnB), `808` (sinus long à légère chute de hauteur, lié en `LEGATO`), `sub-clic` (sinus avec un clic FM à l'attaque), `corde-basse` (modèle `STRING` une octave sous la note), `peigne-basse` (scie et carré dans un `Comb -` qui suit la note) |
| `acid/` | `diode-saw`, `diode-square` (les deux formes de la 303), `ms20-cri`, `core` (diode puis saturation dure), `pli` (sinus replié par l'enveloppe), `steiner` (passe-bande), `mental` (carré, diode très résonante, fuzz `STOMP`), `tordu` (`LP RWarp` et repli), `voyelle-acide` (carré dans le filtre `Vowel`, l'enveloppe promène la voyelle), `fm-acide` (sinus modulé en FM dans la diode), `sync-acide` (scie synchronisée balayée par l'enveloppe, `LP Ldr24`), `peigne-acide` (diode puis `Comb +` qui suit la note), `double` (diode et `BP Stn12` en parallèle) |
| `lead/` | `sync`, `hoover`, `cri-fm`, `voyelle`, `pwm`, `supersaw`, `stab-rave` (accord mineur sur une note), `laser` (chute de hauteur, Steiner qui suit la note), `flute` (triangle et souffle du modèle `NOISE`, vibrato retardé à 5 Hz, liée en `LEGATO`), `sifflet` (sinus, vibrato retardé, glissé de 0,1 s), `corne` (deux scies dans un `LP MS20`, la note arrive par en dessous), `stab-dub` (accord court du modèle `CHORD` en passe-bas, envois delay et réverbe), `puce` (modèle `CHIPTUNE`) |
| `pad/` | `verre`, `cordes`, `choeur`, `drone-anneau`, `balayage`, `sympathique`, `brume` (sombre, tables `formant` et `harmo`), et trois pads sombres qui bougent sur plusieurs mesures : `abysse` (tables `fold` et `harmo` une octave sous la note, passe-bas à 420 Hz), `maree-noire` (FM et anneau dont les modulateurs montent et descendent), `cendre` (`SWARMER` dans le résonateur `SYMPA`, `LOFI`), `solina` (modèle `STRING MACHINE`, chorus), `givre` (modèle `PARTICLE` une octave au-dessus de la note, grains dans la réverbe) |
| `keys/` | `epiano-fm`, `cloche-fm`, `pluck-scie`, `orgue`, `marimba`, `harpe`, `clav`, `donk` (FM frappée), `celesta` (deux paires FM, attaque de verre, à jouer dans l'aigu), `kalimba` (modèle `MODAL`, lame courte), `vibra` (modèle `MODAL` long, trémolo à 5,5 Hz), `orgue-rave` (modèle `ADDITIVE`, attaque percussive), `koto` (résonateur `STRING` pincé près du chevalet), `balafon` (lame de bois courte dans le résonateur `MODAL`, grésillement de la calebasse par une saturation `ASYM`) |
| `perc/` | `kick-tribe`, `snare`, `hat-ferme`, `hat-ouvert`, `tom-fm`, `zap`, `bois`, `metal`, `clap`, `rim`, `conga`, `tabla-dayan` (peau aiguë accordée, partiels 1, 2 et 3), `tabla-bayan` (grave dont la hauteur remonte après la frappe), `darbouka-doum` (coup grave), `darbouka-tek` (coup de bord, résonateur `MODAL`), `kick-dnb` et `snare-dnb` (kick court à la note jouée, caisse claire à corps de sinus), `ride` (cymbale longue, anneau des quatre opérateurs), `shaker` (bruit en passe-haut, attaque douce), `cloche-vache` (deux carrés à 1 et 1,48 en passe-bande), `udu` (peau dont la hauteur monte puis retombe), quatre percussions orientales de plus : `riq` (cymbalettes du modèle `HAT` sur une frappe de peau), `bendir` (peau grave et timbre du modèle `SNARE`), `sagattes` (deux sinus à 1 et 1,012 qui battent, deux octaves au-dessus de la note), `darbouka-slap` (claque étouffée, bruit et peau courte), et dix kicks (table ci-dessous) |
| `fx/` | `montee`, `descente`, `impact`, `souffle`, `sirene`, `grains`, `drone-sombre`, `alarme` (deux notes alternées à la noire), `vortex` (bruit en passe-bande promené, flanger), `radio` (bruit dans `S&H` puis passe-bande tiré au hasard à la noire), `robot` (modèle `SPEECH`, phonèmes tirés au hasard à la noire), `inverse` (deux scies et bruit, montée de 1,5 s puis coupure sèche) |
| machines | quatorze instruments sur `FM DRUM` et `SWARMER`, rangés dans les dossiers ci-dessus : `perc/fmd-*` (quatre kicks, tom, deux caisses, deux charlestons, cloche), `pad/nuee`, `pad/nuee-sombre`, `lead/nuee-scie`, `bass/nuee-basse` (table dans « Machines », « Les patchs des machines ») |
| `minimal-glitch/` | un jeu de 12 patchs pour la techno minimale et le glitch, sur les tables d'usine. Glitch : `clic` (sinus de 18 ms à clic FM, hauteur et panoramique tirés à chaque frappe), `begaie` (scie et impulsion hachées à la double croche par `GATE`, coupure tirée à chaque double croche), `bits` (carré dans `S&H` puis `LOFI` à 0.72), `hasard` (blip FM dont le modulateur, la table, le panoramique et la coupure sont tirés à chaque note), `trame` (bruit en passe-bande troué par `DROP`), `poussiere` (drone du modèle `GRAIN` une octave sous la note, craquements `DUST`, peigne sur le fa 2). Techno minimale : `stab-mineur` (accord mineur 7 de quatre scies sur une note, delay aux 3/16), `basse-ronde` (sinus une octave sous la note, `LP Ldr24` à 300 Hz, `MONO`), `blip-fm` (deux opérateurs, 0,12 s), `tonale` (percussion accordée, résonateur `MODAL`), `pouls` (deux impulsions courtes dans `LP Diode12`, largeur promenée sur 4 et 8 mesures), `tic` (bruit en passe-haut de 25 ms). Les 12 portent le même objet `bus` (delay ping-pong aux 3/16, réinjection 0.45, filtré de 250 Hz à 6 kHz ; réverbe de 2,5 s) : deux d'entre eux chargés dans les deux parties ne se disputent pas le bus. Macros 1 à 4 selon la convention, la 4 sur les envois `DLY` et `REV` (saturation pour `basse-ronde`, queue du résonateur pour `tonale`). Écrits sans écoute, macros et niveaux réglés à la mesure |
| `exp/` | 10 instruments expérimentaux sur les tables de `tables/tiers/` et les listes de matrices ; ils ne se chargent pas sur une machine qui n'a pas ces banques |
| `essais/` | les 74 patchs d'essai des slices, un par réglage ou par bloc à écouter ; le manuel les cite |

Les kicks de `perc/`, du plus rond au plus dur. Tous partent d'un sinus
(`OP 1`) dont la hauteur chute à l'attaque (`env2` vers `voice.pitch`),
puis passent dans `DIST` ; ils sonnent une octave sous la note jouée et
sont en `MONO` (une frappe coupe la queue de la précédente).

| Kick | Terrain | Chute de hauteur | Durée (`amp.decay`) | Saturation | Particularité |
|---|---|---|---|---|---|
| `kick-tribe-rond` | tribe | 24 demi-tons en 0,05 s, puis 4 en 0,18 s | 0,38 s | `SOFT` 0.3 | deux chutes : claque puis corps qui descend |
| `kick-tribe-sec` | tribe | 34 demi-tons en 0,025 s | 0,16 s | `HARD` 0.45, passe-bas 6 kHz | court, laisse la place à une basse |
| `kick-tribe-rebond` | tribe | 19 demi-tons en 0,09 s | 0,3 s | `TUBE` 0.4 | chute lente, qui s'entend comme une note |
| `kick-piou` | tribe, acid | 41 demi-tons en 0,16 s | 0,3 s | `SOFT` 0.35 | grand glissement, kick « qui chante » |
| `kick-fm` | tribe, mental | 26 demi-tons en 0,04 s | 0,3 s | `OVDR` 0.35 | `OP 2` (ratio 3,5) module l'attaque : clic métallique |
| `kick-creux` | mental | 26 demi-tons en 0,04 s | 0,32 s | `ZERO SQ` 0.5, passe-bas 3,5 kHz | timbre creux et nasal |
| `kick-mental` | mental | 31 demi-tons en 0,03 s, puis 6 en 0,25 s | 0,55 s | mutant `DRIVE`, puis `HARD` 0.6, passe-bas 4,5 kHz | longue queue saturée |
| `kick-mental-acide` | mental, acid | 29 demi-tons en 0,035 s | 0,5 s | `LP MS20` résonant ouvert par `env1`, puis `DIODE` 0.55 | la queue passe dans un filtre qui se referme |
| `kick-hardtek` | hardtek | 29 demi-tons en 0,04 s, puis 5 en 0,2 s | 0,45 s | `HARD` 0.8, passe-bas 3 kHz résonant | sinus plaqué en carré |
| `kick-hardtek-plie` | hardtek | 26 demi-tons en 0,04 s | 0,5 s | mutant `FOLD` ouvert par `env3`, puis `SIN FOLD` 0.5 | attaque repliée qui se nettoie dans la queue |

Chute en demi-tons : profondeur de la route x 48 (0,5 x 48 = 24). Pour
régler un kick : `env2.decay` et la profondeur de sa route pour la
claque, `amp.decay` pour la longueur, la case `DIST` pour la dureté.

Repères de jeu : les basses et les acides sont en `MONO` ou `LEGATO` ;
les basses sonnent une octave sous la note jouée (`voice.pitch` à -12) ;
`montee` et `descente` durent 4 mesures (LFO en mode `ONE`) ; la molette
ouvre `sync`, `voyelle`, `cri-fm` et `orgue` ; **la pression du doigt
(aftertouch) agit sur 158 des 229 patchs** : le plus souvent elle ouvre
le filtre ou éclaircit le timbre, sur quelques patchs elle monte le
volume. Les sons courts (la plupart des percussions) n'en ont pas : ils
sont éteints avant que la pression n'arrive. Hors `exp/`, ces patchs
n'utilisent que les tables d'usine. Ils ont été écrits sans écoute, niveaux recalés sur
mesure : à trier à l'oreille. Le second lot (24 patchs, dont les dix
kicks) est dans le même cas.

Un patch rangé dans un sous-dossier trouve les tables dans le premier
dossier `tables/` rencontré en remontant.

## Paramètres

Chaque module porte la fiche de ses réglages (nom, rôle, plage, valeur
par défaut) à la fin de sa note, sous « Réglages ». Le manuel assemblé les
réunit en annexe, « Table des paramètres ».
