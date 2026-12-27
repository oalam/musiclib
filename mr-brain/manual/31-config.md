# Configuration

Tout ce qui se règle dans mr-brain et qui n'appartient pas à un set est
dans un seul fichier : `mr-brain/config/default.yaml`. Le kit de pads,
les pages d'encodeurs, les gammes du clavier, les motifs et les presets
de l'arpège, la courbe de vélocité, les couleurs. C'est un fichier
texte, commenté, qu'on édite sur le Mac.

Il n'y a pas de menu de réglages sur la MK2. Les gestes de la MK2
changent l'état de jeu (quantize, swing, division, réglages de
l'arpège), qui est gardé dans la session du projet ; le fichier donne
les valeurs de départ et tout ce qui ne se règle pas en jouant. Un
changement dans le fichier demande de relancer mr-brain.

Chaque note de ce manuel finit par la fiche « Réglages » de son sujet,
et l'annexe « Table des réglages » les réunit toutes. Cette note-ci dit
comment le fichier est rangé et comment y faire les changements les
plus courants.

Exemple : ajouter un motif d'arpège. Dans le bloc `arp.motifs`, une
ligne de plus : `"BASS": "X..x ..X. x..x .x.."`. `mr-brain play`
relancé, PATTERN tenu, l'encodeur 4 propose `BASS` après `DOUZ`. Une
faute dans la ligne (un caractère inconnu, plus de 16 pas, un nom de
5 lettres) et mr-brain refuse de démarrer, en donnant le bloc en
cause.

## Changer un réglage

1. Éditer `config/default.yaml` sur le Mac.
2. Relancer `mr-brain play` : le fichier n'est lu qu'au lancement.
3. Essayer.
4. Commiter. Le Pi reçoit le fichier par git à son prochain démarrage
   avec du réseau (« Le Pi »).

- **Le fichier est vérifié en entier au lancement.** Une valeur hors
  plage, un nom mal écrit, un motif invalide : mr-brain s'arrête avec
  un message qui nomme le réglage. Rien ne démarre sur une config à
  moitié juste.
- **Les numéros sont ceux qu'on lit sur les machines** : canaux de 1 à
  16, tracks de 1 à 18, pads de 1 à 16.
- **Un réglage de départ ne remplace pas la session.** Changer
  `arp.gate` ne change pas le gate d'un projet déjà joué : la session
  le garde. Pour retrouver les valeurs du fichier, supprimer
  `state/session-<projet>.json`, mr-brain arrêté.

Astuce : pour essayer une course d'encodeur sans toucher au fichier,
`mr-brain play --raw-per-step 8` ; `--show-speed` affiche la vitesse du
geste dans le terminal (« Tracks et encodeurs »).

## Le plan du fichier

| Bloc | Ce qu'il règle | Note |
|---|---|---|
| `midi` | port de la DT2, canaux réservés | celle-ci, « Tracks et encodeurs », « Banques et phrases » |
| `sim` | fenêtre et horloge interne | « Sans matériel » |
| `synth` | canaux des deux parties du synthé | « Le synthé » |
| `velocity`, `aftertouch` | force de frappe, pression | « Vélocité et pression » |
| `play` | quantize, swing, division, phrase, boucle, accueil | « Quantize, swing, note repeat », « Banques et phrases », « La boucle de gestes » |
| `pi` | échange des sessions avec le Pi | « Le Pi » |
| `arp` | arpège : départs, motifs, progressions, presets, hasard du séquenceur | « L'arpégiateur », « Le séquenceur » |
| `encoders` | pages de réglages, course, mute | « Tracks et encodeurs », « Mutes » |
| `leds`, `roles`, `families`, `track_colors` | couleurs | « Lire les écrans et les LED » |
| `track_names` | codes de track affichés | celle-ci |
| `layouts` | dispositions et gammes du clavier | « Le clavier » |
| `mpc` | le kit, pad par pad | « Le kit » |

## Changements courants

### Un pad du kit

```yaml
mpc:
  - {pad: 6, track: 4, note: 60, label: PC, color: [255, 80, 0]}
```

Une ligne par pad, 16 lignes. `track` est la track jouée, `note` la
note envoyée (60 = le sample à sa hauteur, ou la tranche 1 d'un kit en
tranches ; 61 la tranche 2), `label` 4 caractères au plus. Deux pads
peuvent viser la même track avec deux notes : deux tranches d'un même
kit.

### Une page d'encodeurs

```yaml
encoders:
  pages:
    - - {name: LVL, cc: 95}
      - {name: TUNE, cc: 16, bipolar: true}
```

Une page a 8 cases, dans l'ordre des encodeurs. `cc` est le numéro de
contrôleur de la DT2 (annexe B de son manuel). `bipolar` dessine une
jauge centrée ; `max` plafonne la valeur ; `fx` envoie sur le canal des
effets plutôt que sur celui de la track ; `pitchbend` remplace le CC
par le pitch bend. Une troisième page s'ajoute en ajoutant un bloc :
BROWSE la fera défiler.

### Une gamme

```yaml
layouts:
  - {name: Locrian, short: LOCR, kind: gamme, base: 60, intervals: [0, 1, 3, 5, 6, 8, 10], family: gamme}
```

`intervals` donne les notes en demi-tons depuis la tonique. `name`
s'affiche au menu GAMME, `short` (4 lettres) dans la case `SCAL` du
séquenceur. Sans `group` ni `mode`, la gamme n'est proposée qu'au
menu : ce sont les 7 premières, liées à un bouton GROUP et à un mode de
banque, qui servent aux projets.

### Un motif, une progression, un preset d'arpège

```yaml
arp:
  motifs:
    "BASS": "X..x ..X. x..x .x.."
  progressions:
    "1464": [1, 4, 6, 4]
  presets:
    "BAS1": {order: up, octaves: 1, gate: 40, division: "1/16", motif: "BASS"}
```

Noms de 4 caractères au plus, entre guillemets ; `OFF` et `U01` à
`U16` sont réservés. Les caractères d'un motif sont décrits dans
« L'arpégiateur ». Les presets remplissent les pads dans l'ordre du
fichier, 16 au plus ; un emplacement écrit depuis la MK2 l'emporte sur
celui du fichier.

### La vélocité

`velocity.gamma` règle l'écart entre frappe légère et frappe forte,
`velocity.full_scale` la pression qui donne 127. La méthode pour les
régler à la main est dans « Vélocité et pression ».

## Ce qui n'est pas dans ce fichier

| Quoi | Où |
|---|---|
| banques, tempos, tonalités d'un set | le projet, fabriqué depuis la doctrine (« Projets ») |
| état de jeu : banque, track, valeurs, arpège, séquence | `state/session-<projet>.json` |
| presets d'arpège écrits depuis la MK2 | `state/arp-presets.json` |
| séquences sauvées | `state/aseq-<projet>.json` |
| réglages de la DT2 | sur la DT2 (« Prise en main ») |

Le dossier `state/` n'est pas dans git : il est propre à chaque
machine, et seuls trois de ses fichiers voyagent entre le Mac et le Pi.

## Pièges

- **Les textes d'écran sont sans accent.** Un `label` ou un `name`
  accentué s'affiche sans.
- **Les canaux réservés ne sont pas libres** : 16 pour l'AUTO CHANNEL,
  10 pour les changements de pattern, 9 pour les effets. Les changer
  ici sans les changer sur la DT2 coupe le lien.
- **Le Pi ne voit un changement qu'après un commit poussé.**
- **Un commentaire vaut une mesure** : plusieurs valeurs portent en
  commentaire la date et la mesure qui les ont fixées. Les garder à
  jour en changeant la valeur.

Quoi vérifier : après un changement, `mr-brain play` démarre sans
message d'erreur ; le changement se voit (un pad a sa nouvelle couleur,
une page son nouvel encodeur, `MOT` son nouveau motif) ; `pytest`
passe.

## Réglages

| Nom | Rôle | Plage | Départ |
|---|---|---|---|
| `midi.port_hint` | morceau du nom du port MIDI de la DT2, pour la trouver | texte | `Digitakt` |
| `midi.auto_channel` | canal de l'AUTO CHANNEL de la DT2 | 1 à 16 | 16 |
| `track_names` | codes affichés à côté du numéro de track, deux au plus par track | texte par track | grille de la doctrine |
