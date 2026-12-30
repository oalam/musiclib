# Implémentation : effets

Cette note dit comment les effets de la partie sont calculés : d'où
vient le code, quelles formules relient une valeur de case à ce qu'on
entend, et où sont les limites. Elle sert à régler un effet en sachant
ce que fait chaque dixième de sa course ; le mode d'emploi est dans
« Effets ».

## Où est le code

- `libs/fx/` : une classe par effet, partagée avec `miss-track`
  (`Lofi`, `DjFilter`, `Kill`, `Comb`, `Chorus`, `Noise`, `Dist`,
  `Gate`, `Drop`, `Flanger`, `Limiter`), et depuis la slice 31
  `Clip`, `Eq` et `Ceiling`. Le
  son d'un effet est donc le même dans les deux projets.
- `engine/Effects` : `PartFx` lit les 8 cases, lisse les valeurs, range
  les effets dans l'ordre des cases et applique `GAIN`.
- `engine/blocks/Effects.cpp` : la table de la famille (nom, libellé,
  neutre). Depuis la slice 26, une case = un effet : les réglages
  d'un effet hors de son niveau sont des paramètres du patch
  (`fx.comb.note`, `fx.dist.type`..., `engine/Params`), lus sans
  lissage à chaque refonte des coefficients.
- `engine/Icons` : les pages de réglages `FX.<effet>`
  (`icon::effectPage`) et le menu d'un patch (`icon::effectPages`, la
  chaîne dans l'ordre des cases puis `BUS`) ; `host/Facade` : le module
  `FXSET` qui le parcourt.
- `engine/Patch.cpp` : la conversion des anciens seconds à la lecture
  (`convertLegacyEffects`) et l'écriture au plus court des réglages de
  page.
- `engine/Bus` : `FxBus`, le delay et la réverbe communs
  (`fx::Delay`, `fx::Reverb` de `libs/fx/`), et la table des réglages
  `bus.*`.
- `engine/Synth` : `PartFx`, puis `FxBus`, puis le limiteur ou le
  plafond (`setOutputCeiling`), après la décimation et la marge de
  sortie (x 0,25).

## Cadences

Les effets tournent à 48 kHz quel que soit le suréchantillonnage. Le
signal est traité échantillon par échantillon ; les valeurs et les
coefficients sont refaits tous les 16 échantillons (0,33 ms). Une
valeur rejoint sa cible par un lissage de 15 ms de constante de temps.

## Formules

`a` est la valeur de la case, de 0 à 1.

| Effet | Calcul |
|---|---|
| `FILT` | état variable 12 dB, avec a la valeur absolue de la case. À gauche (passe-bas) : coupure = 20 000 x (80 / 20 000)^a Hz. À droite (passe-haut) : 20 x (8 000 / 20)^a Hz. Q = 0,707 x 4^`fx.filt.res`, soit de 0,707 à 2,83 |
| `KILL` | deux cellules en série (Butterworth 24 dB), coupure = 20 x 12,5^a Hz |
| `LOFI` | gain d'entrée = 0,01 + 24 x a^1,3, puis tangente hyperbolique. Au-delà de a = 0,5, avec c = (a - 0,5) / 0,5 : part d'écrêtage dur c, 2^(11 - 8c) paliers (12 à 4 bits), cadence de 48 kHz à 4 kHz, passe-bas avant et après |
| `COMB` | ligne à retard d'une période de la note, réinjection = `fx.comb.max` (0,97) x racine de a, à travers un passe-bas à 5 kHz ; niveau de sortie = racine de (1 - réinjection²) |
| `fx.comb.note` | note = do 2 (65,4 Hz) + demi-tons, de 0 à 36, arrondie au demi-ton |
| `CHOR` | pas un insert : la case donne le niveau de l'envoi au chorus du bus (voir « Bus ») |
| `NOISE` | niveau = 0,5 x `fx.noise.level` x une rampe de -`fx.noise.rise` dB (18) à 0 dB sur la course (formes filtrées) ; coupure de `fx.noise.low` (200 Hz) à `fx.noise.high` (12 kHz) en parts égales d'octave |
| `DIST` | gain d'entrée = 10^(36 x a / 20) ; 10^((12 + 18 x a) / 20) pour `LIN FOLD` et `SIN FOLD` ; 10^(12 x a / 20) pour `RECT`. Biais ajouté, montée à 192 kHz par deux filtres demi-bande (59 et 23 coefficients, 80 dB), forme du type, descente, coupe-bas à 10 Hz, gain de compensation, mélange avec le son direct retardé de 35 échantillons |
| `fx.dist.type` | type, 12 crans, écrit par son nom |
| filtre de `DIST` | état variable 12 dB à 48 kHz, hors de la partie suréchantillonnée, coupure `fx.dist.freq`, Q = 0,707 x 4^`fx.dist.res` ; passe-bande à gain 1 à la coupure |
| `GAIN` | gain = 10^(12 x valeur / 20) |

Repères : `FILT` à -0,5 coupe à 1 265 Hz, à -0,8 à 241 Hz ; `KILL` à
0,5 coupe à 71 Hz ; `LOFI` à 0,35 pousse le gain d'entrée à 6,1.

Formes de `DIST`, avec `d` le signal après le gain et le biais :

| Type | Forme |
|---|---|
| `TUBE` | tanh(d) en haut, tanh(0,7 d) / 0,7 en bas |
| `SOFT` | tanh(d) |
| `HARD` | d borné à -1 / +1 |
| `DIODE` | 1 - e^(-d) en haut, -0,3 x (1 - e^d) en bas |
| `OVDR` | le grave sous 250 Hz reçoit les trois quarts des dB du drive, puis tanh, puis passe-bas à 5 kHz |
| `LIN FOLD` | triangle de période 4 : d de 1 à 3 redescend de 1 à -1 |
| `SIN FOLD` | sin(pi / 2 x d) |
| `ASYM` | tanh(d) en haut, d borné à -1 en bas |
| `RECT` | s = tanh(d), sortie = s + a x (valeur absolue de s - s) |
| `ZERO SQ` | s = tanh(d), sortie = s + a x (carré au niveau suivi - s) ; le niveau suivi retombe en 20 ms |
| `SIN SHP` | sin(pi / 2 x (1 + 2 a) x tanh(d)) |
| `STOMP` | 4 d borné à -0,6 / +1, puis passe-bande à 800 Hz retiré à moitié |

Compensation : à chaque réglage, la forme est calculée sur une période
d'un sinus à 0,1 (64 points) et le gain de sortie ramène son niveau
efficace à celui du sinus. 0,1 en crête, soit 0,07 efficace, est le
niveau d'une note seule après la marge de sortie. Un son plus fort
sort donc plus bas qu'il n'entre, un son plus faible plus fort. `OVDR`
reçoit 2 dB de plus, mesurés sur des sons réels.

Repères : drive 0,5 = +18 dB (gain 7,9), +21 dB pour un repli (gain
11,2) ; `SIN SHP` parcourt un quart de tour de sinus à drive 0, trois
quarts à drive 1.

## Effets calés sur la clock

`Synth` tient la position de la clock en tics (24 par noire). Elle
avance à chaque bloc de tempo x 24 / 60 / 48 000 tics par échantillon :
à 160 BPM, 64 tics par seconde, un tic tous les 750 échantillons.
`host/Player` la recale à chaque top MIDI (0xF8) sur le rang du top,
compté depuis le Start (0xFA) ; entre deux tops elle court au tempo
mesuré. Le tempo est la pente d'une droite de régression sur les 384
derniers tops (`libs/host/ClockFollower.h`, le suiveur de `miss-track`),
et la position est lue sur cette droite, pas sur l'instant d'arrivée du
top : une clock dont chaque top arrive à ± 1,5 ms près donne un tempo
stable à 0,05 BPM près et une position à 0,4 ms près. Un top qui
s'écarte d'un quart de tic de la droite vaut changement de tempo : la
mesure repart des deux derniers tops. `PartFx` donne à chaque échantillon sa position.

- `GATE` : phase = position modulo la division (24, 18, 12, 8 ou 6
  tics). Gain visé : 1 si la phase est dans le premier quart, sinon
  1 - valeur. Le gain rejoint sa cible par un lissage de 1,5 ms de
  constante de temps.
- `DROP` : 16 tirages entre 0 et 1, faits une fois (suite fixe). La
  double croche de rang position modulo 96, divisée par 6, est coupée
  si son tirage est sous 0,9 x valeur. Même lissage des bords.
- `FLNG` : avancée du balayage en triangle sur la durée choisie (768 à
  24 tics), retard = 6 ms x (0,3 / 6) ^ avancée, soit de 6 à 0,3 ms en
  parts égales d'octave. Part retardée 0,5 x valeur, réinjection
  `fx.flng.feedback` x valeur, prise après un passe-haut à 150 Hz. Le
  retard rejoint sa cible en 20 échantillons : un recalage de la clock
  ne claque pas.
- Case `LFO` (`libs/fx/Lfo.h`) : valeur visée de la case placée juste
  avant = sa valeur + profondeur x la moitié de sa course x forme de
  `fx.lfo.wave` lue à la position modulo la période (768 à 6 tics, de
  8 mesures à 1/16), bornée à la plage de la cible. Le lissage de 15 ms
  des valeurs passe après. La « moitié » est `fx.lfo.reach`
  (0,5 par défaut), la période `fx.lfo.rate`. Sans effet si la case
  d'avant est libre ou tient `LFO`.
- Routes (`Synth::modulateFx`, une fois par bloc de 64 échantillons) :
  vers une case, la route ajoute à sa valeur avant le lissage ; vers un
  réglage de page continu, les effets lisent une copie des paramètres
  de la partie où ce réglage est déplacé, en octaves s'il est en Hz.
  La copie n'est faite que si une telle route existe.

## Bus

`PartFx` donne au bus, pour chaque échantillon, la valeur lissée des
cases `DLY` et `REV`. Le bus lit ses réglages tous les 16 échantillons.

| Élément | Calcul |
|---|---|
| temps du delay | `delay.time` / 128 x 240 / tempo secondes, borné à la ligne. À 160 BPM, 24 donne 24 / 128 x 240 / 160 = 0,281 s. La ligne rejoint un nouveau temps de 0,05 % de l'écart par échantillon (les deux tiers en 40 ms environ) |
| entrée du delay | partie x `DLY` ; ligne de 4 s (`bus::delayMaxSeconds` ; une seconde dans `miss-track`, défaut de `fx::Delay::prepare`) |
| ping-pong | l'entrée, moyenne des deux canaux, entre dans la ligne gauche ; la réinjection de chaque ligne va dans l'autre |
| filtres de boucle | état variable 12 dB, Q 0,707, sur ce qui est écrit dans la ligne (entrée + réinjection bornée) : passe-haut `delay.hpf`, puis passe-bas `delay.lpf` ; un par canal |
| largeur | milieu = (G + D) / 2, côtés = (G - D) / 2 x (1 + `delay.width`) ; à 0 rien n'est recalculé |
| niveau du retour | échos x `delay.volume`, après la largeur |
| retour du delay | réinjection x écho, à travers un passe-bas et un passe-haut doux, borné à 2 au-delà du plein niveau ; il sort à plein niveau |
| `delay.rise` | décaleur de hauteur dans la réinjection : fenêtre de 40 ms, deux têtes fondues. Rapport par tour = 2^(demi-tons / 12) |
| chorus | un seul, dans le bus (`fx::Chorus::processSend`). Entrée : parties x `CHOR`, passe-haut 24 dB à `chorus.hpf` (deux cellules, Q 0,5412 et 1,3066). Deux voix par canal relisent la ligne à 12 ms ± `chorus.depth`, sur un point qui tourne à `chorus.speed` : voix gauches sur sin et cos, voix droites un quart de tour plus loin. Sortie : les voix seules, largeur comme le delay, puis x `chorus.volume`. Coût mesuré le 2026-12-29 sur le Mac : 0,56 µs par bloc, contre 0,77 µs pour l'ancien insert |
| envois du chorus | voix x `chorus.delay` ajoutées à l'entrée du delay, voix x `chorus.reverb` (moyenne des deux canaux) à celle de la réverbe ; chacun démarre son effet à lui seul |
| entrée de la réverbe | partie x `REV` + échos x `delay.reverb` (après la largeur, avant le niveau du retour), moyenne des deux canaux ; la réverbe démarre aussi sur les seuls échos |
| filtres de l'entrée de la réverbe | état variable 12 dB, Q 0,707, sur l'envoi mono : passe-haut `reverb.hpf`, puis passe-bas `reverb.lpf`, avant le pré-délai (`fx::Reverb::setInputFilters`) |
| pré-délai | ligne de 250 ms (`fx::Reverb::preDelayMax`), lue `reverb.pre` ms en arrière, sans interpolation ni fondu ; à 0 la ligne n'est pas parcourue |
| réverbe | 2 diffuseurs puis 8 lignes de 30 à 62 ms bouclées par une matrice de Householder, passe-bas un pôle à `reverb.freq` (5 kHz par défaut) dans chaque ligne. Gain d'une ligne de n échantillons = 10^(-3 x n / (durée x 48 000)). Retour x `reverb.volume` (0,27 par défaut) : envoi à fond, la queue part au niveau du son |
| étagère de la queue | sortie d'une ligne = bas + `reverb.gain` x (lu - bas), où bas est le passe-bas de la ligne ; à 0 le passe-bas seul, comme avant la slice 26.F ; à 1 le signal lu, sans amorti |
| extinction | envoi à 0 et crête récente sous 0,00001 (-100 dBFS) : la ligne est vidée et le calcul s'arrête. La crête retombe de 60 dB en 2,9 s : le bus s'éteint quelques secondes après la fin de ce qu'on entend |

La durée de la réverbe est refaite quand `bus.reverb.time` bouge : 8
puissances, sans allocation. Queue en cours, la durée rejoint son
réglage en 50 ms, parce que le gain d'une ligne agit d'un coup sur le
niveau de la queue.

## Limiteur

Celui du rendu hors ligne et des essais ; l'app joue le plafond
(section suivante).

Gain commun aux deux canaux. À chaque échantillon : le gain remonte de
1 / (10 s x 48 000) ; si la crête multipliée par le gain dépasse 1, le
gain devient 1 / crête. Sans avance sur le signal : la crête qui
déclenche sort à 1 exactement, donc aplatie. Sous le plein niveau le
gain vaut 1 et la multiplication ne change aucun bit.

## Plafond de sortie

`fx::Ceiling`, à la place du limiteur quand `Synth::setOutputCeiling`
est ouvert (l'app l'ouvre, `miss-tables-render` non).

- **Crête vraie** : chaque voie est interpolée x4 par un sinus
  cardinal fenêtré (fenêtre de Blackman, 4 x 12 + 1 = 49 points, soit
  12 coefficients par phase). La phase 0 est l'échantillon lui-même ;
  les 3 autres donnent les points entre deux échantillons. La crête
  d'un instant est la plus forte des 4 valeurs des deux voies.
- **Gain demandé** : plafond / crête si la crête dépasse, 1 sinon.
- **Tenue** : minimum glissant du gain demandé sur 50 échantillons,
  puis remontée bornée à 1 / (10 s x 48 000) par échantillon.
- **Descente en ligne droite** : moyenne des 48 dernières valeurs
  tenues. Le son, lui, sort retardé de 48 + 6 = 54 échantillons (6 :
  le retard de l'interpolation) : quand la crête sort, le gain est
  déjà arrivé à sa valeur.
- **Gain 1 exact** : un compteur dit si une valeur tenue est sous 1 ;
  sinon le gain vaut 1 sans calcul et la somme glissante est remise à
  48, elle ne dérive pas.

Coût mesuré sur le Mac, bloc de 64 échantillons : 1,1 µs sous le
plafond, 2,3 µs au travail (1 333 µs par bloc : 0,1 à 0,2 %).

## `CLIP` et `EQ`

- **`CLIP`** (`fx::Clip`) : seuil = 10^(-24 x valeur / 20). Signal
  ramené au seuil (u = |x| / seuil), courbe, puis retour. Sous
  1 - `knee` rien ne change ; au-delà, avec
  e = (u - (1 - knee)) / knee : `HARD` e - 4 e³ / 27 jusqu'à e = 1,5,
  `SOFT` e - e² / 4 jusqu'à e = 2, `TANH` tanh(e) ; sortie
  (1 - knee) + knee x forme, jamais au-dessus de 1. Pente 1 à l'entrée
  du coude dans les trois cas. `asym` abaisse un des deux seuils de
  12 dB x |asym|. Montée et descente x4 par les demi-bandes de `Dist`
  (retard 35 échantillons), fondu de 5 ms à l'entrée et à la sortie du
  circuit. Coût : 5,8 µs par bloc en circuit.
- **`EQ`** (`fx::Eq`) : trois filtres à deux pôles en série (formules
  du « Audio EQ Cookbook » : étagère basse, cloche, étagère haute, Q
  des étagères 0,707), forme directe II transposée, puis un gain. Tous
  les dB sont multipliés par la valeur de la case ; les coefficients
  ne sont recalculés que si un réglage a bougé. Coût : 0,35 µs par
  bloc en circuit. `Eq::responseDb` donne la courbe jouée : le dessin
  de la case s'en sert.

## Ce que cela change pour le sound design

- `LOFI` travaille après la marge de sortie : une voix seule à plein
  niveau entre à 0,25 environ, 16 voix peuvent entrer à plus de 1. La
  saturation dépend donc du nombre de notes tenues.
- `COMB` ne s'accorde pas sur la note jouée : c'est un résonateur fixe,
  à poser sur la tonique. Pour un peigne qui suit la note, voir les
  types `Comb +` et `Comb -` des filtres de voix.
- `DIST` avec un filtre `PRE` en passe-haut sature le médium et
  l'aigu sans que le grave les module ; avec `fx.dist.mix` à 0.5, le
  grave revient par le son direct, lui aussi filtré : pour un grave
  intact, préférer `POST`.
- Un repli (`LIN FOLD`, `SIN FOLD`) ne monte pas en niveau avec le
  drive : il ajoute des tours. Le geste utile est le drive, pas le
  volume.
- Le lissage de 15 ms rend un saut de valeur inaudible mais arrondit un
  geste très rapide.

## Limites

- Un seul bus pour les deux parties ; seul le patch de la partie 1 en
  change les réglages (voir « Deux parties » dans « Comprendre le
  moteur »). Le niveau auquel les échos entrent dans la réverbe reste à
  définir avec deux parties (il a été posé sur l'envoi `REV` quand il
  n'y en avait qu'une).
- Le bus n'a pas de niveau de retour : les envois sont le seul dosage.
- Les réglages du bus (`bus.*`) sont lus dans le patch : aucune route
  ne les module. Les cases, elles, se modulent par la case `LFO` et par
  les routes vers `fxN.value` (« Effets », « Moduler un effet »).
- Le motif de `DROP` ne change jamais. Stop et Continue MIDI sont
  ignorés : sans Start, le début de mesure est arbitraire.
- Changer `fxN.type` en cours de jeu fait glisser l'ancien effet vers
  son neutre en 15 ms ; l'effet repart de zéro quand il revient.
- `DIST` retarde la partie de 35 échantillons en circuit ; il entre et
  sort du circuit par un fondu de 5 ms, que son filtre suit.
- Les types à angles de `DIST` replient malgré le calcul à 192 kHz :
  un sinus de 5 kHz à plein niveau, drive à fond, laisse du repliement
  à -12 dB dans `LIN FOLD`, -27 dB dans `HARD`, -53 dB dans `SIN FOLD`.
- `fx.dist.freq`, `fx.dist.res`, `fx.dist.mix` et `fx.dist.bias` ne
  sont pas lissés : un saut dans le patch s'entend comme un saut.
- Le limiteur n'a pas d'avance : il ne remplace pas un niveau bien
  réglé dans le patch.
