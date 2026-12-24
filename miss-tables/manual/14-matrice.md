# La matrice

Une matrice a 16 cases, une par couple « opérateur source vers opérateur
cible », et 4 niveaux de sortie. Une case a une profondeur de 0 à 1 :
à 0 elle ne fait rien, à 1 la source déplace la phase de la cible de
2 cycles au plus. La case d'un opérateur vers lui-même est sa
réinjection.

Une case a aussi un type. Exemples avec la case 2 > 1 :

| Type | Ce que fait la profondeur | Sur la diagonale |
|---|---|---|
| `phase` | `OP 2` déplace la phase de `OP 1` : timbre FM, de plus en plus brillant | réinjection |
| `ring` | fondu du son direct de `OP 1` vers `OP 1 x OP 2`. À 0,5 : moitié direct, moitié anneau. À 1 : anneau pur, la note de `OP 1` disparaît au profit de la somme et de la différence des deux hauteurs | `OP 1 x OP 1` : l'octave au-dessus |
| `sync` | à chaque cycle de `OP 2`, la phase de `OP 1` est ramenée vers zéro. À 1 : hard sync, `OP 1` prend la hauteur de `OP 2` et son propre `ratio` ne règle plus que le timbre. Entre les deux : la hauteur de `OP 1` s'accroche de plus en plus à celle de `OP 2` | sans effet |

Le sync replie dans l'aigu en x1 : l'écouter en x2 ou x4.

Préréglages (« 2 > 1 » se lit « OP 2 module OP 1 ») :

| Nom | Cases actives | Opérateurs entendus |
|---|---|---|
| `PARA` | aucune | 1, 2, 3, 4 |
| `STACK` | 4 > 3, 3 > 2, 2 > 1 | 1 |
| `STACK FB` | comme `STACK`, plus 4 > 4 | 1 |
| `2 X 2` | 2 > 1, 4 > 3 | 1, 3 |
| `3 > 1` | 2 > 1, 3 > 1, 4 > 1 | 1 |
| `2 > 1 + 1` | 2 > 1, 3 > 1 | 1, 4 |
| `RING` | 2 > 1, 4 > 3 en anneau, à fond | 1, 3 |
| `HYDRA` | 4 > 1 en phase, 1 > 2 en sync à fond, 2 > 3 en anneau à 0,5 | 1, 2, 3 |

`HYDRA` reprend le schéma de l'Hydrasynth : trois oscillateurs entendus,
`OP 4` en modulateur FM du premier, le deuxième synchronisé sur le
premier, le troisième passé à moitié en anneau avec le deuxième. Le sync
ne s'entend que si `op2.ratio` diffère de `op1.ratio`.

## La liste de matrices et la position

Un patch porte jusqu'à 8 matrices. Le paramètre `matrix.position` choisit
ce qu'on entend : 1.0 est la première matrice utilisée, 2.0 la deuxième,
1.5 le milieu entre les deux (profondeurs et niveaux de sortie à
mi-chemin). Un emplacement vide est sauté.

Exemple, patch `glide` : emplacement 1 `PARA`, emplacement 2 `STACK`,
emplacement 3 vide, emplacement 4 `STACK FB` avec une réinjection plus
forte. La position va donc de 1.0 à 3.0. Avec `--sweep`, le rendu passe
de quatre opérateurs en parallèle à un timbre FM de plus en plus dur.

Autre exemple, patch `sync` : emplacement 1 `OP 1` seul (une scie à
2,7 fois la note), emplacement 2 le même avec la case 2 > 1 en sync à
fond. Avec `--sweep`, la scie part de sa propre hauteur et se cale peu à
peu sur la note jouée.

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `matrix.position` | position dans la liste de matrices | 1 à 8 | 1 |
