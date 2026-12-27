# Journal de session

Après un set, il reste une impression : c'était trop long avant le
premier break, la banque D est arrivée tard, le filtre a servi tout le
temps. Le journal de session remplace l'impression par une trace.
Quand il est armé, mr-brain écrit dans un fichier tout ce qui s'est
passé, avec l'heure et la position dans la mesure : les patterns
changés, les mutes, les encodeurs tournés, les notes jouées, sur la MK2
comme sur la DT2.

Ce n'est pas un enregistrement audio et ce n'est pas rejouable : c'est
un relevé, fait pour être lu après coup, à la main ou par un script. Le
rapport qui en tirera une critique du set n'est pas encore codé
(SPEC.md, « Journal de session »).

À essayer : le journal est codé et a tourné sur le Mac et sur le Pi ;
son usage sur un set entier reste à faire.

Exemple : au lancement, à l'écran de sélection, le projet `solaris`
choisi. REC : la LED REC s'allume, l'écran affiche `REC SESSION ON` et
l'espace libre. Appui sur l'encodeur maître : le projet se charge, un
point à l'écran droit rappelle que le journal tourne. Une heure de
jeu, puis Ctrl-C. Le dossier
`state/sessions/2026-12-25-1607-solaris/` contient `journal.jsonl`.

## Armer, désarmer

| Geste | Effet |
|---|---|
| REC, à l'écran de sélection | arme le journal pour le projet choisi ; même geste pour le désarmer |
| appui sur l'encodeur maître | charge le projet ; le journal s'ouvre si armé |

- **Le choix est retenu par projet** (`state/rec-sessions.json`) : armé
  une fois, le journal se rouvre à chaque lancement de ce projet,
  jusqu'à ce qu'on le désarme. Sur le Pi, où l'on ne fait qu'un appui
  au démarrage, c'est ce qui permet de journaliser sans y penser.
- **REC n'a ce rôle qu'à la sélection.** En jeu, REC est la boucle de
  gestes (« La boucle de gestes »).
- **Non armé**, la sélection affiche `REC: record session`.
- **En jeu, un point à l'écran droit** dit que le journal tourne.
- Pour revenir à la sélection : SHIFT + BROWSE, transport arrêté.

## Où il s'écrit

`state/sessions/<date>-<heure>-<projet>/journal.jsonl`, un dossier par
session. Le fichier s'ouvre une fois la MK2 et la DT2 ouvertes et se
ferme au changement de projet ou à l'arrêt.

- **Une ligne par événement**, en JSON, écrite par un fil à part : le
  jeu n'attend jamais le disque.
- **Vidé sur le disque toutes les 2 s** : une coupure de courant perd
  au plus ces 2 s.
- **Taille** : une session de 1 h 42 min sur le Mac a donné 906 Ko,
  soit 906 / 102 = 8,9 Ko par minute, environ 0,5 Mo par heure. Une
  carte de 16 Go ne se remplit pas avec ça.
- **Il ne voyage pas avec les sessions** entre le Pi et le Mac. Pour
  le récupérer depuis le Pi :

```bash
rsync -av pi@mk-brain.local:musiclib/mr-brain/state/sessions/ mr-brain/state/sessions/
```

## Ce qu'il contient

Chaque ligne porte `t_ns` (l'instant, en nanosecondes), `kind` (le type
d'événement), `bar` et `tick` (la mesure et la position dans la mesure,
96 ticks par mesure).

| `kind` | Contenu | D'où il vient (`src`) |
|---|---|---|
| `session` | projet, version, commit, date | en-tête, une fois |
| `transport` | `start`, `stop`, `continue` | DT2 |
| `bar` | numéro de mesure, tempo, phrase, mesure dans la phrase | horloge, une par mesure |
| `pattern` | pattern, banque | changement de pattern de la DT2 |
| `mute` | track, état, portée (`pattern` ou `global`) | `mk2`, `dt2` ou `loop` |
| `cc` | track, paramètre, valeur | `mk2`, `dt2` ou `loop` |
| `note` | track, note, vélocité | `mk2`, `arp`, `repeat` ou `loop` |
| `geste` | mode, banque, track, quantize, division, état de la boucle, preset d'arpège | `mk2`, quand l'un d'eux change |

Trois lignes d'un journal réel :

```json
{"t_ns":878247445435708,"kind":"transport","bar":null,"tick":null,"action":"start"}
{"t_ns":878247493618250,"kind":"bar","bar":1,"tick":2,"n":1,"bpm":null,"phrase":1,"phrase_bar":1,"length":32}
{"t_ns":878247571680541,"kind":"note","bar":1,"tick":7,"track":17,"note":68,"vel":70,"src":"arp"}
```

- **`src` dit qui a agi** : `mk2` pour un geste de la main, `dt2` pour
  un bouton tourné ou un mute fait sur la DT2, `arp` et `repeat` pour
  les notes fabriquées, `loop` pour ce que rejoue la boucle de gestes.
  On peut donc séparer ce qui a été joué de ce qui a tourné tout seul.
- **Ne sont pas notés** : les relâchés de notes, le pitch bend, la
  pression. Le journal dit quand une note part, pas combien elle dure.
- **Ce que la DT2 joue de son pattern n'y est pas** : elle ne l'envoie
  pas. Le journal connaît le pattern en cours, pas ses trigs.
- **Les mutes enregistrés dans un pattern n'y sont pas** non plus : la
  DT2 ne les annonce pas au chargement. Seuls les mutes joués, sur la
  MK2 ou sur la DT2, sont vus.

## Le lire

Le fichier se lit avec n'importe quel outil JSON. Avec `jq` :

```bash
cd mr-brain/state/sessions/2026-12-25-1607-solaris

# les changements de pattern, avec leur mesure
jq -c 'select(.kind=="pattern") | [.bar, .pattern]' journal.jsonl

# nombre de notes par source
jq -r 'select(.kind=="note") | .src' journal.jsonl | sort | uniq -c

# les mutes faits à la main
jq -c 'select(.kind=="mute" and .src=="mk2")' journal.jsonl

# durée de la session, en minutes
jq -s '(.[-1].t_ns - .[0].t_ns) / 60e9' journal.jsonl
```

Questions auxquelles il répond déjà, sans rapport :

| Question | Événements |
|---|---|
| combien de mesures par pattern, par banque | `pattern`, `bar` |
| où tombent les changements de pattern dans la phrase | `pattern`, `bar` (`phrase_bar`) |
| quels encodeurs servent, sur quelles tracks | `cc` |
| combien de temps une track reste mutée | `mute` |
| part de jeu à la main, à l'arpège, à la boucle | `note`, par `src` |
| temps passé dans chaque mode | `geste` |

## Pièges

- **Sans transport, pas de position** : les lignes écrites transport
  arrêté ont `bar` et `tick` à `null`.
- **Changer de projet ferme le journal** et en ouvre un autre si le
  nouveau projet est armé.
- **Le tempo d'une ligne `bar` peut manquer** (`null`) sur les
  premières mesures, tant que l'horloge n'a pas assez de tops pour le
  calculer.
- **`t_ns` n'est pas une heure** : c'est un compteur de la machine,
  utile pour mesurer des écarts. L'heure de début est dans la ligne
  `session`.

Quoi vérifier : REC à la sélection allume sa LED et affiche
`REC SESSION ON` ; après le chargement, le point est à l'écran droit ;
après quelques mesures et un arrêt, `journal.jsonl` existe, commence
par une ligne `session` et contient une ligne `bar` par mesure jouée ;
un mute fait sur la DT2 y apparaît avec `"src":"dt2"`.
