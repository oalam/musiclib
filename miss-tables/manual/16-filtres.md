# Filtres

Exemple : `patches/filtre.json` passe deux scies dans un `LP MS20` fermé
à 180 Hz. `filter1.env` à 0.45 laisse l'enveloppe 1 l'ouvrir de
4,5 octaves à chaque note, et la vélocité l'ouvre d'une octave de plus
par une route.

```bash
~/.cache/miss-tables/build/miss-tables-render patches/filtre.json ~/Desktop/filtre.wav --os 2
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
  sorties s'additionnent. Exemple : `patches/deux-filtres.json`.
- Un filtre sur `OFF` (défaut) laisse passer le signal tel quel : un
  patch qui ne cite aucun filtre sonne comme s'il n'y avait pas de filtre.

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
| `LP Gate` | passe-bas dont le cutoff ouvre aussi le niveau | 20 Hz = silence, 20 kHz = direct ; avec `env` haut et une enveloppe 1 courte, chaque note est frappée (`patches/porte.json`) |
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

Écoutés et jugés bons : `filtre` et `deux-filtres`. Les six autres n'ont
pas encore été écoutés. Sans patch d'écoute : les 3-Ler, `LP Ldr24`,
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
