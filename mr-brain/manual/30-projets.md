# Projets

Pour afficher la tonalité d'une banque, ranger le clavier dans sa gamme
ou compter ses phrases, mr-brain doit connaître le set : quelles
banques, à quel tempo, dans quel mode. La DT2 ne le lui dira pas : elle
n'envoie que des numéros de pattern. Ces informations viennent donc
d'un fichier, le **projet**, un par set.

Un projet ne s'écrit pas à la main. Le set est déjà décrit ailleurs :
dans sa doctrine (la note qui dit ce que joue chaque banque) et dans le
fichier de ses samples. Recopier ces données dans mr-brain ferait deux
vérités qui finiraient par diverger. Le projet est donc **fabriqué** à
partir de la doctrine par une commande, `mr-brain convert`, qui vérifie
au passage que la doctrine et le fichier des samples disent la même
chose.

Exemple : dans `digitakt/doctrine-dt2-solaris.md`, la banque D passe de
154 à 156 BPM. `mr-brain convert digitakt/doctrine-dt2-solaris.md`
réécrit `mr-brain/projects/solaris.yaml`. Au prochain `mr-brain play`,
l'annonce de la banque D affiche 156. Si le fichier des samples dit
encore 154, la commande s'arrête et donne la ligne de la doctrine en
cause.

## D'où vient chaque donnée

| Donnée | Où elle est écrite, une seule fois |
|---|---|
| samples de chaque banque, tonalités et tempos relevés | `library/lives/<set>.json` |
| fiche de chaque banque : titre, description, tempo, tonique, mode, longueur de phrase | front matter `mrbrain:` de `digitakt/doctrine-dt2-<set>.md` |
| dispositions, pages d'encodeurs, motifs, presets, couleurs | `mr-brain/config/default.yaml` (« Configuration ») |
| projet prêt à jouer | `mr-brain/projects/<set>.yaml`, généré |
| séquences `SEQ` par pattern | `mr-brain/projects/<set>.seq.json`, écrit par l'app `miss-tables` (« Le séquenceur SEQ ») |
| patchs du synthé par pattern | `mr-brain/projects/<set>.patterns.yaml`, écrit depuis la MK2 (« Le synthé », « Un patch par pattern ») |

## Écrire la fiche d'une banque

Dans le front matter de la doctrine :

```yaml
mrbrain:
  live: library/lives/solaris.json   # relatif à la racine du vault
  defaults: {phrase: 32}
  banks:
    D-AVIRUS:
      title: A Virus
      desc: Acid en la# phrygien
      tempo: 154
      tonique: A#
      mode: phrygien
      phrase: 64
```

| Clé | Rôle | Obligatoire |
|---|---|---|
| `title` | titre affiché à l'annonce de la banque | oui |
| `desc` | une ligne de description, affichée dessous | oui |
| `tempo` | tempo de la banque, en BPM | oui |
| `tonique` | note de la tonique : `F`, `A#` | oui |
| `mode` | gamme de la banque | oui |
| `phrase` | longueur de phrase en mesures, 32 ou 64 | non : `defaults.phrase` sinon |
| `synth` | tracks MIDI de la banque qui jouent miss-tables : `[13]`, `[14]` ou `[13, 14]`. Leurs CC reçus de la DT2 ne sont pas appris ; la clé n'ouvre rien sur la MK2 (« Le synthé ») | non : aucune, les tracks 13 et 14 sont audio |

- **La lettre de la banque est la première du nom** : `D-AVIRUS` est la
  banque D de la DT2, celle des patterns `D01` à `D16`.
- **Modes acceptés** : `eolien`, `phrygien`, `dorien`,
  `mineur-harmonique`, `phrygien-dominant`, `penta-mineure`,
  `chromatique`.
- **Une clé inconnue est refusée**, pour qu'une faute de frappe ne
  passe pas en silence.
- **Titre et description s'écrivent comme on veut** : la police des
  écrans n'a pas d'accents, ils sont retirés à l'affichage.
- **Rien d'autre à saisir.** Les notes de la gamme, le rôle de chaque
  note et les couleurs des pads se déduisent de la tonique et du mode.

## Convertir

```bash
cd mr-brain
.venv/bin/mr-brain convert ../digitakt/doctrine-dt2-solaris.md
git add projects/solaris.yaml && git commit   # à la main
```

- **La commande recoupe** la fiche avec les tonalités (`keys`) et les
  tempos (`tempos`) du fichier des samples. S'ils diffèrent, elle
  s'arrête avec l'emplacement (`doctrine:ligne`). **Le front matter
  fait foi** : c'est le fichier des samples qu'on corrige.
- **La sortie est rejouable** : relancée sans changement, elle écrit le
  même fichier. Son en-tête dit `GÉNÉRÉ` : ne pas l'éditer.
- **Un test échoue si le projet est périmé** : `pytest` compare
  `projects/solaris.yaml` à ce que la doctrine donnerait.
- **Elle se lance sur le Mac**, où est le vault. Le Pi ne reçoit que le
  fichier généré, par git (« Le Pi »).

## Ce que le projet change en jeu

| Où | Effet |
|---|---|
| sélection au lancement | le projet apparaît dans la liste, avec la date de son dernier commit et son nombre de banques |
| changement de banque | titre et description affichés 2 s, tonalité dans le bandeau gauche |
| clavier | tonique sur le pad 1, disposition calée sur le mode de la banque |
| arpège, séquenceur | accords, progressions et décalages pris dans la gamme de la banque |
| compteur de phrases | longueur de phrase de la banque |
| session, banque de séquences | un fichier par projet dans `state/` |

Le choix du projet se fait à l'encodeur maître (« Prise en main ») ;
`mr-brain play --project projects/solaris.yaml` le charge sans passer
par la liste.

## La session d'un projet

Chaque projet garde sa session dans `state/session-<projet>.json` :
banque courante, disposition et octave du clavier, dernier pattern
reçu, track sélectionnée, page et valeurs des encodeurs, mutes,
division, réglages de l'arpège, séquence et seconde voix, coupures des
parties du synthé.

- **Sauvée au plus toutes les 2 s** si quelque chose a changé, et à
  l'arrêt.
- **Reprise sans rien envoyer à la DT2.** Les valeurs des encodeurs
  reviennent hors prise (jauge en pointillé), les mutes à l'affichage
  seulement : mr-brain ne prétend pas savoir où en est la DT2.
- **Fichier illisible ou valeur hors bornes** : session neuve, sans
  erreur.
- Pour repartir de zéro : supprimer le fichier, mr-brain arrêté.

## Pièges

- **Un projet invalide reste dans la liste**, marqué `!`, et ne se
  charge pas ; son erreur est affichée à droite.
- **Changer la doctrine sans convertir ne change rien** : la MK2 lit le
  projet, pas la doctrine.
- **Convertir sans commiter ne met pas le Pi à jour** : il tire ses
  fichiers de git.
- **Une banque absente de la fiche** : ses patterns s'affichent, mais
  sans titre, sans tonalité et avec la longueur de phrase par défaut.

À essayer : le dernier point est le comportement attendu du code, pas
encore constaté sur la machine avec le set en cours.

Quoi vérifier : après `convert`, `git diff projects/` montre seulement
la valeur changée ; au lancement, le projet est dans la liste avec la
date de son dernier commit ; passer sur la banque modifiée affiche le nouveau titre
ou la nouvelle tonalité ; `pytest` passe.
