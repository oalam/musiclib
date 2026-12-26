# Tables d'onde

Un oscillateur classique sait faire trois ou quatre formes : sinus,
scie, carré. Un oscillateur à table d'onde lit une forme enregistrée,
n'importe laquelle, et mieux encore une suite de formes rangées comme
les images d'un film : en avançant dans la suite, le timbre se
transforme en continu, sans filtre. C'est ce qui donne son nom au
synthé. Cette note présente les tables livrées, la façon de s'y
promener et celle d'apporter les siennes.

La table d'onde est la matière première d'un opérateur : le dessin d'un
cycle, ou une pile de cycles entre lesquels `opN.position` se promène.
Exemple : une scie sur `OP 1`, puis la même voix avec une table à
balayer ouverte par une enveloppe.

```json
"params": { "op1.table": "saw" }
```

```json
"params": { "op1.table": "harmo", "env1.decay": 0.6 },
"routes": [ { "source": "env1", "dest": "op1.position", "depth": 1.0 } ]
```

Tables d'usine d'un seul cycle :

| Nom | Forme |
|---|---|
| `sine` | sinus |
| `triangle` | triangle |
| `saw` | dent de scie |
| `square` | carré |
| `sinesaw` | moitié sinus, moitié scie |
| `skewsine` | sinus asymétrique |

Ces six tables n'ont qu'un cycle : `opN.position` n'y change rien.

**Tables à balayer.** Une table peut contenir plusieurs
cycles, jusqu'à 256. `opN.position` choisit alors où lire, de 0 (premier
cycle) à 1 (dernier) ; entre deux cycles, le son est un fondu des deux
(voir « Entre deux cycles » plus bas).
La position est une destination de modulation comme une autre : une
enveloppe ou un LFO dessus fait bouger le timbre pendant la note.

Quatre tables d'usine de 64 cycles, chaque cycle ramené à une crête
de 1 :

| Nom | De la position 0 à la position 1 | Patch d'écoute |
|---|---|---|
| `harmo` | du sinus vers la scie : les harmoniques entrent un à un, de 1 à 64. Ressemble à un filtre qui s'ouvre | `balayage` (ouvert par l'enveloppe 1) |
| `pwm` | impulsion dont la largeur va de 50 % (carré) à 3 % (son mince et nasal) | `largeur` (deux opérateurs, deux LFO) |
| `fold` | sinus replié de plus en plus fort : le timbre se charge d'harmoniques qui vont et viennent | `repli` (frappé par l'enveloppe 1, plus fort avec la vélocité) |
| `formant` | une bosse d'harmoniques qui monte dans le spectre, de l'harmonique 1 à l'harmonique 40 | `formant` (promené par un LFO) |

```bash
~/.cache/miss-tables/build/miss-tables-render patches/essais/balayage.json ~/Desktop/balayage.wav --os 2
```

**Liste de formes.** Un opérateur peut lire, au lieu d'une
table, une liste de 1 à 8 formes choisies une à une, à la manière de la
Wavelist de l'Hydrasynth. Chaque emplacement cite une table et un de ses
cycles ; `opN.position` parcourt la liste de la première forme (0) à la
dernière (1).

```json
"wavelists": {
  "op1": [
    { "table": "sine" },
    { "table": "fold", "cycle": 40 },
    null,
    { "table": "saw" }
  ]
}
```

- **`cycle`** : le numéro du cycle dans la table, à partir de 1 ; sans
  lui, le premier. Une table d'un seul cycle (`saw`, `square`...) n'a
  que le cycle 1.
- **`null`** laisse un emplacement vide : il est sauté, les formes
  suivantes remontent. Ici la liste a 3 formes, aux positions 0, 0,5
  et 1.
- **Avec 8 formes**, chacune est à 1 / 7 = 0,143 de la suivante.
- **Une liste l'emporte sur `opN.table`** ; un opérateur sans liste lit
  sa table comme avant.
- **Toutes les sources se mêlent** : tables d'usine et fichiers de
  `tables/` dans la même liste.
- **C'est ici que `opN.morph` compte le plus** : deux formes voisines
  d'une liste sont très différentes, là où deux cycles voisins d'une
  table de 64 se ressemblent.
- **Limite** : la liste est lue au chargement du patch, elle ne se
  change pas en jeu.

Patch d'écoute : `formes` (8 formes sur `OP 1`, parcourues en aller et
retour par un LFO). Rendus `5C-formes-SPEC.wav` et `5C-formes-MIX.wav`.
Quoi écouter : chaque forme se reconnaît-elle au passage ; entre deux
formes, le son se creuse-t-il en `MIX` et pas en `SPEC` ; le niveau
saute-t-il d'une forme à l'autre.

**Tes propres tables.** Un fichier WAV posé dans `miss-tables/tables/`
devient une table, citée par le nom du fichier sans `.wav` :
`tables/basse01.wav` se lit par `"op1.table": "basse01"`.

- **Format** : des cycles mis bout à bout, de 1 à 256 cycles. PCM 16,
  24 ou 32 bits, ou flottant 32 bits ; d'un fichier stéréo, seul le
  canal gauche est lu.
- **Taille du cycle** : celle que le fichier écrit. Une table exportée
  de Serum (bloc `clm `) ou de Surge (bloc `srge`, boucle du bloc
  `smpl`) se lit telle quelle, que ses cycles fassent 256, 1 024, 2 048
  ou 4 096 échantillons. Sans taille écrite, le synthé suppose 2 048
  (le format de Serum et de Vital) ; un fichier court, de 16 à 4 096
  échantillons, est pris pour un cycle isolé (les formes AKWF).
- **Un cycle d'une autre taille est ramené à 2 048** sans changer de
  forme : ses harmoniques sont gardés tels quels. Un cycle de 4 096
  perd ses harmoniques au-delà du 1 023e. Quelques échantillons en trop
  en fin de fichier sont ignorés quand la taille est écrite.
- **Refusé, avec le motif** : une longueur qui n'est pas un multiple de
  2 048 sans taille écrite (un son d'un coup, pas une table), plus de
  256 cycles, des cycles de moins de 16 ou de plus de 8 192
  échantillons, un fichier qui n'est pas un WAV. Le patch n'est alors
  pas chargé.
- **Piège** : une banque au format WaveEdit (64 cycles de 256, sans
  taille écrite) fait 16 384 échantillons, un multiple de 2 048. Elle
  est lue comme 8 cycles de 2 048, de travers, sans erreur.
- **Tables d'autrui** (banques Serum, packs) : les poser dans
  `tables/tiers/`, que git ignore. Le synthé y cherche après `tables/`.
- **Un sous-dossier par banque** : le nom de la table le porte.
  `tables/tiers/venus-theory/acid-vt-acid-1.wav` se lit par
  `"op1.table": "venus-theory/acid-vt-acid-1"`.
- **Où est `tables/`** : à côté du dossier du patch. Un patch de
  `patches/` lit `miss-tables/tables/`.
- **Niveau** : le fichier est lu tel quel, sans mise à niveau.
- **Limites** : la banque tient 256 tables à la fois. Dans l'app, une
  table de fichier qu'aucune des deux parties ne cite plus est retirée
  de la mémoire ; tant qu'un patch chargé la cite, un fichier modifié
  n'est pas relu (`RELOAD` ne suffit pas). Une table de 256 cycles
  occupe 23 Mo (256 cycles x 11 copies par octave x 2 049 valeurs x
  4 octets).

**Parcourir les tables dans l'app.** Exemple : chercher une forme de
violon pour `OP 1`.

1. Page `OP1`, mode `EDIT` : l'encodeur 2 est `TBL`.
2. `Ctrl` tenue, monter `TBL` : chaque cran passe au dossier suivant
   (`usine`, puis les dossiers de `tables/` par ordre alphabétique) et
   pose sa première table. S'arrêter sur `akwf/violin`.
3. Sans `Ctrl`, monter `TBL` : les tables du dossier défilent, une par
   cran, et s'entendent aussitôt sur une note tenue.
4. `Cmd` + `S` : le patch écrit `"op1.table": "akwf/violin/violin-0002"`.

- **Un dossier = un groupe.** Tout dossier de `tables/` ou de
  `tables/tiers/` qui tient des `.wav`, sous-dossiers compris ; les
  tables d'usine forment le premier. Un dossier dont le nom commence par
  `_` ou `.` n'est pas parcouru.
- **Bornes** : `TBL` s'arrête à la première et à la dernière table du
  dossier, `Ctrl` + `TBL` au premier et au dernier dossier.
- **Un fichier illisible est sauté**, sans message.
- **La case `TBL`** écrit le nom de la table sans son dossier (ses
  9 derniers caractères s'il est long). Le dossier n'est pas affiché.
- **Un fichier ajouté pendant que l'app tourne** n'est vu qu'au
  lancement suivant.
- **La banque akwf** (formes d'un seul cycle) est rangée en 53 dossiers
  de 64 tables au plus, par famille (`akwf/violin`, `akwf/fmsynth`,
  `akwf/divers-1` à `divers-4` du plus sombre au plus brillant). Les
  doublons et le surplus sont dans `tables/tiers/_akwf-ecartes/`, hors
  parcours ; une table qui s'y trouve se cite encore par son nom
  (`_akwf-ecartes/...`).

**Entre deux cycles : `opN.morph`.** Deux façons de passer
d'un cycle au suivant, au choix par opérateur :

| Valeur | Ce qui se passe | À savoir |
|---|---|---|
| `SPEC` (par défaut) | morphing spectral : chaque harmonique glisse de son niveau de départ à son niveau d'arrivée, et sa phase tourne par le plus court chemin | le niveau ne se creuse jamais en chemin ; la position est relue une fois par bloc (750 fois par seconde) |
| `MIX` | mélange simple des deux formes, comme Serum et l'Hydrasynth | deux harmoniques de phases opposées s'annulent à mi-chemin : le son peut se creuser entre deux cycles ; la position suit un LFO en bande audio à l'échantillon |

Exemple : dans `largeur`, ajouter `"op1.morph": "MIX", "op2.morph": "MIX"`
aux `params` rend l'ancien fondu, pour comparer.

- **Sur `harmo` et `formant`, les deux valeurs donnent le même son** :
  leurs harmoniques gardent la même phase d'un cycle à l'autre. L'écart
  s'entend sur `pwm`, `fold` et sur les tables de fichier.
- **Sur une table d'un seul cycle**, le réglage ne fait rien.
- **Coût** : nul tant que la position ne bouge pas. Promenée par un LFO
  ou une enveloppe, chaque opérateur recalcule son cycle à chaque bloc :
  16 voix x 4 opérateurs balayés prennent 12 % du temps d'un bloc en
  `--os 2` sur le Mac (contre 4 % en `MIX`).
- **LFO très rapide sur la position** (au-dessus de 20 Hz) : préférer
  `MIX`, qui le suit à l'échantillon.

Quoi écouter, `SPEC` contre `MIX` (rendus `5B-largeur-SPEC.wav` et
`5B-largeur-MIX.wav`, de même pour `repli`) : le timbre entre deux
cycles est-il plus plein en `SPEC` ; entend-on un zézaiement ou un
grain pendant le balayage en `SPEC` ; lequel préfères-tu.

Quoi écouter sur les 4 patchs : le balayage est-il lisse ou entend-on
des marches d'un cycle au suivant ; le niveau reste-t-il stable le long
de la table ; les positions hautes de `pwm` et de `fold` grésillent-elles
dans l'aigu en `--os 1` par rapport à `--os 2`.

## Choisir une table

| Table | Contenu | Entendue directement | En modulateur FM |
|---|---|---|---|
| `sine` | le fondamental seul | pur, sourd ; sous-basse | la FM classique, la plus prévisible |
| `triangle` | harmoniques impairs, très vite faibles | doux, flûté | un peu plus de mordant que le sinus |
| `saw` | tous les harmoniques | plein, brillant ; à filtrer | dur très vite, vers le bruit |
| `square` | harmoniques impairs | creux, boisé | dur, timbre nasal |
| `sinesaw` | un sinus et une demi-scie | grave solide, aigu présent sans dominer | intermédiaire |
| `skewsine` | un sinus penché, quelques harmoniques | chaud, presque pur | proche du sinus, un peu plus riche |

- **Plus une table est riche, moins il faut de profondeur de matrice**
  quand elle module : une scie à 0,2 donne déjà ce qu'un sinus donne à
  0,5.
- **Une table riche sur un porteur modulé** multiplie les partiels :
  chaque harmonique du porteur reçoit ses bandes latérales. Garder le
  sinus pour un son FM net, une table riche pour un son large et
  bruité.

## Promener la position

`opN.position` a une plage de 1 : la profondeur d'une route est
directement la course.

| Geste | Route | Effet |
|---|---|---|
| ouverture à l'attaque | enveloppe libre, profondeur 0.5 à 1, position à 0 | le timbre s'ouvre puis se referme, comme un filtre |
| va-et-vient lent | LFO `triangle`, profondeur 0.3, position à 0.5 | balayage entre 0,2 et 0,8 |
| timbre joué à la force | `velocity`, profondeur 0.5 | une note forte est plus chargée |
| timbre sous le doigt | `pressure`, profondeur 0.5 | la pression ouvre le son |
| une couleur par note | LFO `random` en mode `HLD`, profondeur 0.5 | position tirée au sort à chaque note |

- **Sur une table de 64 cycles**, un cycle vaut 1 / 63 = 0,016 de
  position : en dessous, le mouvement reste entre deux cycles voisins.
- **Sur une liste de formes**, deux formes sont loin l'une de l'autre :
  une course de 0,14 (avec 8 formes) suffit à passer de l'une à la
  suivante.
- **Plusieurs routes s'additionnent** et le total est borné entre 0
  et 1 : une position posée à 0.9 avec une route de 0.5 bute en haut.

## Ce que la note jouée change

Pour ne jamais replier, l'opérateur lit une version de la table limitée
aux harmoniques qui tiennent sous la moitié de la cadence. Deux
conséquences à connaître, détaillées dans « Implémentation : tables
d'onde » :

- **Dans l'aigu, toutes les tables se ressemblent** : au-dessus de
  12 kHz il ne reste que le fondamental, au-dessus de 6 kHz deux
  harmoniques. Une table riche se choisit pour le grave et le médium.
- **En x1, la brillance change un peu entre fa dièse et sol** de chaque
  octave ; en x2 non.

## Recettes

| But | Réglages |
|---|---|
| filtre sans filtre | `harmo`, position ouverte par une enveloppe et la vélocité |
| nappe qui respire | `pwm` sur deux opérateurs en `PARA`, deux LFO lents de vitesses différentes, `detune` léger |
| basse qui grogne | `fold`, position frappée par une enveloppe courte, plus fort avec la vélocité |
| voyelle | `formant`, position promenée lentement ; ou une liste de formes prises dans `formant` |
| son à tiroirs | liste de 4 à 8 formes très différentes, position en `HLD` aléatoire |

## Réglages

`N` vaut 1, 2, 3 ou 4.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.table` | table d'onde, par son nom : table d'usine ou fichier de `tables/` | nom de table | `sine` |
| `opN.morph` | fondu entre deux cycles d'une table : morphing spectral ou mélange simple | `SPEC`, `MIX` | `SPEC` |
| `opN.position` | position dans une table à plusieurs cycles, du premier au dernier (sans effet sur une table d'un seul cycle) | 0 à 1 | 0 |
