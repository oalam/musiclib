# Tables d'onde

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
~/.cache/miss-tables/build/miss-tables-render patches/balayage.json ~/Desktop/balayage.wav --os 2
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

- **Format** : des cycles de 2 048 échantillons mis bout à bout, de 1
  à 256 cycles. C'est le format des tables de Serum et de Vital : une
  table exportée de l'un ou de l'autre se lit telle quelle. PCM 16, 24
  ou 32 bits, ou flottant 32 bits ; d'un fichier stéréo, seul le canal
  gauche est lu.
- **Refusé, avec le motif** : une longueur qui n'est pas un multiple de
  2 048 échantillons (cycles d'une autre taille), plus de 256 cycles,
  un fichier qui n'est pas un WAV. Le patch n'est alors pas chargé.
- **Tables d'autrui** (banques Serum, packs) : les poser dans
  `tables/tiers/`, que git ignore. Le synthé y cherche après `tables/`.
- **Où est `tables/`** : à côté du dossier du patch. Un patch de
  `patches/` lit `miss-tables/tables/`.
- **Niveau** : le fichier est lu tel quel, sans mise à niveau.
- **Limites** : une table lue reste en mémoire jusqu'à la fermeture du
  programme. Un fichier modifié n'est donc relu qu'au lancement suivant
  (`Reload` ne suffit pas). 256 tables au plus par lancement. Une table
  de 256 cycles occupe 23 Mo (256 cycles x 11 copies par octave x
  2 049 valeurs x 4 octets).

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

## Réglages

`N` vaut 1, 2, 3 ou 4.

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `opN.table` | table d'onde, par son nom : table d'usine ou fichier de `tables/` | nom de table | `sine` |
| `opN.morph` | fondu entre deux cycles d'une table : morphing spectral ou mélange simple | `SPEC`, `MIX` | `SPEC` |
| `opN.position` | position dans une table à plusieurs cycles, du premier au dernier (sans effet sur une table d'un seul cycle) | 0 à 1 | 0 |
