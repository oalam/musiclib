# Filtres

Un filtre retire une partie du son : le passe-bas laisse le grave et
coupe l'aigu, comme une porte qu'on ferme sur une pièce où l'on joue de
la musique. Le cutoff est la fréquence où la coupe commence ; la
résonance ajoute une bosse juste à cet endroit, jusqu'à siffler. Faire
bouger le cutoff pendant la note est le geste le plus connu de la
synthèse. Chaque circuit célèbre a son caractère, d'où la longue liste
de types. Les deux filtres viennent après les opérateurs et la source,
avant l'ampli.

Exemple : `patches/essais/filtre.json` passe deux scies dans un `LP MS20` fermé
à 180 Hz. `filter1.env` à 0.45 laisse l'enveloppe 1 l'ouvrir de
4,5 octaves à chaque note, et la vélocité l'ouvre d'une octave de plus
par une route.

```bash
~/.cache/miss-tables/build/miss-tables-render patches/essais/filtre.json ~/Desktop/filtre.wav --os 2
```

## Chemin du signal

```
OP 1 à 4 --> niveau, panoramique --+--> FILTRE 1 --+--> ampli --> sortie
                                   +--> FILTRE 2 --+
```

- Les filtres sont en stéréo : le panoramique de chaque opérateur est
  avant eux. L'ampli (`amp.*`) est après.
- **`filter.routing` sur `SER`** (défaut) : tout passe dans le filtre 1,
  puis dans le filtre 2. `opN.filter2` est sans effet.
- **Sur `PAR`** : chaque opérateur se partage entre les deux filtres par
  `opN.filter2` (0 = tout au filtre 1, 1 = tout au filtre 2), et les deux
  sorties s'additionnent. Exemple : `patches/essais/deux-filtres.json`.
- Un filtre sur `OFF` (défaut) laisse passer le signal tel quel : un
  patch qui ne cite aucun filtre sonne comme s'il n'y avait pas de filtre.

## Les réglages à l'écran

![Page du filtre 1 du patch filtre](img/16-icone-page-filtre.svg)

`CUT`, `RES` et `MRPH` partagent une seule courbe de réponse, dessinée
sur leurs trois cases : les graves à gauche, les aigus à droite, de
20 Hz à 20 kHz. `TYP` en garde une petite, la forme du type choisi,
qui ne bouge pas avec les réglages. L'écran de droite porte ce qui
pousse le filtre : `DRV` dessine la courbe de transfert de la
saturation, de plus en plus coudée ; `ENV` une silhouette d'enveloppe,
vers le haut ou vers le bas selon le signe ; `KEY` une pente posée sur
un clavier. `ROUT`, commun aux deux filtres, écrit `SER` ou `PAR` sur
une pilule, en dernière case. La coupure
déplace la courbe, le type en change la forme et la pente. C'est une
courbe **dessinée par famille de type** (passe-bas, passe-bande,
passe-haut, notch, peigne, voyelle), pas la réponse mesurée de chaque
type : deux passe-bas de même pente ont la même vignette.

![Vignette de filter1.res à 0,9](img/16-icone-resonance.svg)

La résonance lève une bosse à la coupure.

## Réglages communs

| Réglage | Effet |
|---|---|
| `filterN.cutoff` | fréquence de coupure, en Hz |
| `filterN.res` | résonance : bosse au cutoff |
| `filterN.drive` | avant le filtre : gain jusqu'à 24 dB puis écrêtage doux. À 0, rien |
| `filterN.env` | l'enveloppe 1 (`env1`) ouvre le cutoff, sans route. 1 = 10 octaves ; négatif = elle le ferme |
| `filterN.key` | le cutoff suit la note, sans route. 1 = un demi-ton par demi-ton, autour du do 4 |
| `filterN.morph` | propre à quelques types, voir plus bas |

Tout le reste passe par les routes (LFO, vélocité, pression, macros).
**Une route vers un cutoff compte en octaves** : profondeur 0.1 = une
octave, soit un dixième des 10 octaves de la plage. Enveloppe 1 et
clavier sont lus une fois par bloc ; une route d'un LFO vers un cutoff
reste calculée par bloc, même en bande audio.

## Les types

Les deux filtres choisissent dans la même liste.

| Type | Ce que c'est | À savoir |
|---|---|---|
| `LP Ldr24` | ladder 24 dB | le grave baisse quand la résonance monte ; le plus cher à calculer |
| `LP Ldr12` | ladder 12 dB | idem, plus ouvert |
| `LP Fat12`, `LP Fat24` | ladder 12 et 24 dB, grave compensé | cutoff plafonné à 9 kHz en x1, 18 kHz en x2 |
| `LP MS20`, `HP MS20` | passe-bas et passe-haut 12 dB | une saturation légère est dans le filtre, en plus du `drive` |
| `LP 3-Ler` | passe-bas 18 dB | un ladder à 3 pôles, pas le circuit Threeler |
| `BP 3-Ler`, `HP 3-Ler` | passe-bande et passe-haut du Tri-Pole | la résonance déplace la bosse du passe-bande vers l'aigu |
| `LP Stn12`, `BP Stn12`, `HP Stn12` | Steiner 12 dB | résonance écrêtée ; à 1, le filtre chante seul |
| `LP 1 Pole` | passe-bas 6 dB | `res` sans effet |
| `LP 8 Pole` | passe-bas 48 dB | coupe très raide |
| `LP Gate` | passe-bas dont le cutoff ouvre aussi le niveau | 20 Hz = silence, 20 kHz = direct ; avec `env` haut et une enveloppe 1 courte, chaque note est frappée (`patches/essais/porte.json`) |
| `Vowel` | 3 formants | `morph` : voyelle, de A (0) à U (1) par E, I, O. Cutoff au maximum : formants à leur place ; plus bas, ils descendent (2 octaves à 20 Hz). `res` les resserre. Niveau de sortie bas |
| `SVF LBH` | état variable 12 dB | `morph` : 0 passe-bas, 0.5 passe-bande, 1 passe-haut |
| `SVF LNH` | état variable 12 dB | `morph` : 0 passe-bas, 0.5 notch, 1 passe-haut |
| `LP Diode24`, `LP Diode12` | diode ladder (famille acide) | coupe plus bas que le cutoff affiché : le régler plus haut qu'ailleurs |
| `Comb +`, `Comb -` | peigne | cutoff = hauteur du peigne, `res` = réinjection, `morph` : 0 direct et retardé à parts égales, 1 retardé seul. `key` à 1 : il suit la note. Note la plus grave : 23 Hz en x1, 47 Hz en x2, 94 Hz en x4 |
| `S&H` | échantillonneur-bloqueur | cutoff = cadence ; bas, le son s'écrase en marches |
| `LP CWarp`, `BP CWarp` | cutoff warp, saturation dans le filtre | niveau très variable avec la résonance |
| `LP RWarp`, `BP RWarp` | resonance warp | idem |
| `AP` | passe-tout | ne change que la phase : s'entend en parallèle avec l'autre filtre |

Changer `filterN.type` pendant une note remet les filtres à zéro : un
clic est possible.

## Choisir un type

| But | Types | Pourquoi |
|---|---|---|
| basse qui garde son poids | `LP Fat24`, `LP Fat12` | le grave ne baisse pas quand la résonance monte |
| ligne acide | `LP Diode24`, `LP Diode12` | la résonance des diodes ; cutoff à poser plus haut qu'ailleurs |
| ladder qui s'affine | `LP Ldr24`, `LP Ldr12` | le grave recule avec la résonance (jusqu'à 14 dB sur `Ldr12`) : le son devient un sifflement |
| agressif, qui crie | `LP MS20`, `HP MS20`, les `Stn12` | saturation dans le filtre ; les `Stn12` chantent seuls à `res` 1 |
| neutre, transparent | `SVF LBH`, `SVF LNH`, `LP 1 Pole` | pas de couleur propre ; le `1 Pole` adoucit sans creuser |
| coupe nette | `LP 8 Pole` | 48 dB par octave : isoler un sous-grave, retirer un aigu sans queue |
| frappé, pincé | `LP Gate` | une seule enveloppe ferme le niveau et l'aigu |
| vocal | `Vowel` | trois formants, voyelle au `morph` |
| métallique, accordé | `Comb +`, `Comb -` | un peigne qui suit la note avec `key` à 1 |
| sale, cassé | `S&H`, les `CWarp` et `RWarp` | écrasement en marches, résonance qui se tord |
| phase | `AP` | à mettre en parallèle d'un autre filtre ou du direct |

## Repères chiffrés

| Réglage | Valeur | Effet |
|---|---|---|
| `filterN.env` | 0.1 | l'enveloppe 1 ouvre d'une octave |
| | 0.25 | de 2,5 octaves : de 200 Hz à 200 x 2^2,5 = 1 130 Hz |
| | 0.45 | de 4,5 octaves : de 180 Hz à 4 070 Hz (patch `filtre`) |
| `filterN.key` | 1 | le cutoff écrit est celui du do 4 ; un la 4 (9 demi-tons plus haut) le monte de 9 demi-tons |
| | 0.5 | il suit la note à moitié : une octave de clavier = une demi-octave de cutoff |
| `filterN.drive` | 0.125 | gain de 3 dB, écrêteur doux pleinement en service |
| | 0.5 | 12 dB |
| | 1 | 24 dB : le signal est plaqué au plafond |
| `filterN.res` sur les `SVF` | 0 | très amorti, 6 dB sous le signal à la coupure |
| | 0.29 | réponse plate : le réglage « sans résonance » |
| | 0.9 | bosse de 14 dB |
| route vers un cutoff | 0.1 | une octave |

- **Le cutoff d'un patch est celui du repos** : l'enveloppe 1, le
  clavier, l'accent et les routes s'y ajoutent, et le total est borné
  entre 20 Hz et 20 kHz.
- **`drive` n'est pas compensé** : il monte le niveau avant de le
  plafonner. Baisser `amp.level` quand on le pousse.
- **Le drive est par voix** : un accord ne s'intermodule pas, chaque
  note sature seule.

## Deux filtres

| Montage | Réglages | Résultat |
|---|---|---|
| passe-bande à bords réglables | `SER`, filtre 1 `HP MS20`, filtre 2 passe-bas | deux cutoffs, deux résonances |
| pente plus raide | `SER`, deux passe-bas au même cutoff | les pentes s'ajoutent ; résonance sur un seul des deux |
| drive puis nettoyage | `SER`, filtre 1 ouvert avec `drive`, filtre 2 passe-bas | la saturation est filtrée après coup |
| un filtre par couche | `PAR`, porteurs graves au filtre 1, aigus au filtre 2 (`opN.filter2` à 1) | basse ronde et aigu résonant dans la même voix |
| formant mobile sur un son plein | `PAR`, filtre 1 passe-bas, filtre 2 `Vowel` ou passe-bande, un opérateur partagé à 0.5 | couleur ajoutée sans perdre le corps |
| phaser | `PAR`, filtre 2 `AP`, cutoff promené par un LFO | creux qui se déplacent |

- **En `PAR`, la source Plaits va au filtre 1.**
- **Une route par cutoff** : pour que les deux filtres bougent
  ensemble, deux routes de la même source, ou `filterN.env` sur les
  deux.

## Recettes

| But | Réglages |
|---|---|
| pluck | passe-bas, cutoff 150 à 300 Hz, `env` 0.3 à 0.5, enveloppe 1 frappée de 0,1 à 0,3 s, vélocité vers le cutoff à 0.1 |
| basse acide | `LP Diode24`, cutoff 300 à 600 Hz, `res` 0.6 à 0.85, `env` 0.2 à 0.35, accent |
| nappe qui s'ouvre | `LP Fat24`, enveloppe 1 à attaque lente, `env` 0.3, LFO lent à 0.03 sur le cutoff |
| sifflement accordé | `BP Stn12` ou `LP Stn12`, `res` 1, `key` 1, cutoff posé sur la note voulue au do 4 |
| percussion frappée | `LP Gate`, cutoff 20 Hz, `env` 0.8 à 1, enveloppe 1 courte |

## Patchs d'écoute

| Patch | Ce qu'il montre |
|---|---|
| `filtre` | `LP MS20` ouvert par l'enveloppe 1 et la vélocité |
| `deux-filtres` | `LP Fat24` et `SVF LBH` en parallèle, un opérateur chacun |
| `poles` | `LP Ldr12` à gauche, `LP 8 Pole` à droite |
| `steiner` | `LP Stn12`, résonance forte |
| `porte` | `LP Gate` frappé par l'enveloppe 1 |
| `voyelles` | `Vowel`, voyelle promenée par un LFO |
| `acide` | `LP Diode24` |
| `peigne` | `Comb +` qui suit la note |

Écoutés et jugés bons : `filtre` et `deux-filtres`. Les six autres ont
été écoutés par l'utilisateur (dit le 2026-12-25), sans retour détaillé. Sans patch d'écoute : les 3-Ler, `LP Ldr24`,
`HP MS20`, `SVF LNH`, `LP 1 Pole`, les warps, `S&H`, `AP`.

## Réglages

`N` vaut 1 ou 2 pour un filtre, 1 à 4 pour un opérateur.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.filter2` | part de l'opérateur envoyée au filtre 2, quand les filtres sont en parallèle | 0 à 1 | 0 |
| `filterN.type` (N = 1 ou 2) | type du filtre | `OFF`, `LP Ldr24`, `LP Fat12`, `LP Fat24`, `LP MS20`, `HP MS20`, `BP 3-Ler`, `HP 3-Ler`, `SVF LBH`, `SVF LNH`, `LP 1 Pole`, `LP 8 Pole`, `LP 3-Ler`, `LP Ldr12`, `LP Stn12`, `BP Stn12`, `HP Stn12`, `LP Gate`, `Vowel`, `LP Diode24`, `LP Diode12`, `Comb +`, `Comb -`, `S&H`, `LP CWarp`, `BP CWarp`, `LP RWarp`, `BP RWarp`, `AP` | `OFF` |
| `filterN.cutoff` | fréquence de coupure, en Hz | 20 à 20000 | 20000 |
| `filterN.res` | résonance | 0 à 1 | 0 |
| `filterN.drive` | saturation à l'entrée du filtre | 0 à 1 | 0 |
| `filterN.morph` | types `SVF` : 0 passe-bas, 0.5 passe-bande (`LBH`) ou notch (`LNH`), 1 passe-haut. Type `Vowel` : voyelle, de A (0) à U (1) en passant par E, I, O | 0 à 1 | 0 |
| `filterN.env` | ouverture par l'enveloppe 1 (`env1`), sans route ; 1 = toute la plage, négatif = ferme | -1 à 1 | 0 |
| `filterN.key` | suivi de clavier, sans route ; 1 = le cutoff monte d'un demi-ton par demi-ton, autour du do 4 | -2 à 2 | 0 |
| `filter.routing` | `SER` : tout passe dans le filtre 1 puis le filtre 2. `PAR` : chaque opérateur se partage entre les deux par `opN.filter2` | `SER`, `PAR` | `SER` |
