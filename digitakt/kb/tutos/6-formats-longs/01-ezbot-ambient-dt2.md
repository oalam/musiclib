---
tags: [digitakt, kb, tutos]
theme: Ambient génératif sur DT2, du pattern vide au morceau resamplé (EZBot)
lot: 6
ordre: 1
source: "https://www.youtube.com/watch?v=4xBD3wQRR3I"
auteur: EZBot (Matthew)
modele: DT2
duree: "1:55:08"
publie: 2025-03-05
transcription: "automatique, anglais"
statut: draft
updated: 2026-12-02
---

# EZBot — Ambient sur Digitakt II, tuto long

**En une phrase** : EZBot part d'un projet vide et des seuls sons d'usine,
pose des séquences courtes en gamme jouées à faible probabilité, les
resample avec leurs effets, puis retravaille ces boucles (boucles de bande
déphasées, balayage du point de départ, accord fabriqué, découpe en
tranches aléatoires) jusqu'à un morceau complet.

Source : [Digitakt II Ambient Music Tutorial // Tips and Tricks](https://www.youtube.com/watch?v=4xBD3wQRR3I)
· DT2, live stream du 2025-03-05, 1 h 55, sans montage. Fiche rédigée
depuis la transcription automatique et les huit chapitres YouTube.

Trois limites à garder en tête en lisant :

- Les horodatages sont relevés par tranches de 30 s : un lien tombe au
  plus 30 s avant le geste.
- Les valeurs et les noms de samples sont ceux **entendus** dans une
  transcription automatique ; ceux marqués « (à l'oreille) » sont douteux
  et se confirment à l'image.
- Après 1:00:00 l'auteur joue de longues plages sans parler. Les sections
  11 à 15 décrivent ce qu'il annonce, pas tout ce qu'il fait : le détail
  des réglages est à lire à l'écran de la machine.

## Cadre

- **Machine** : Digitakt II seul, projet vide nommé « ambient », un seul
  pattern (un second à la toute fin).
- **Sons** : uniquement l'usine (`Factory` : oscillateurs, wavetables,
  single cycles, textures de bruit, percussions synthétiques).
- **Niveau visé** : débutant sur la DT2, chaque raccourci est énoncé.
- **Forme** : live stream ; bavardage, lecture du chat et plages de jeu
  sans commentaire, listés dans *Passages écartés*.
- **Rangement des tracks annoncé** (22:30) : tracks 1 à 8 pour les sources
  génératives, tracks 9 à 16 pour les resamples.

## Plan de la vidéo

| # | Section | Début | Durée | Ce qu'on en tire |
|---|---|---|---|---|
| 1 | Pattern sans fin : échelle par track, reset infini | [5:04](https://youtu.be/4xBD3wQRR3I?t=304) | 2 min | 5 commandes |
| 2 | Wavetable en pluck (machine Grid) | [7:14](https://youtu.be/4xBD3wQRR3I?t=434) | 3 min | 6 commandes |
| 3 | Gamme et trigs calés sur la gamme | [10:10](https://youtu.be/4xBD3wQRR3I?t=610) | 3 min | 4 commandes |
| 4 | Effets et tempo | [12:58](https://youtu.be/4xBD3wQRR3I?t=778) | 1 min 30 | 6 commandes |
| 5 | Probabilité, doublure décalée, LFO lents | [14:33](https://youtu.be/4xBD3wQRR3I?t=873) | 8 min | 9 commandes |
| 6 | Resample 1 et relecture (trig long, repitch, reverse) | [22:30](https://youtu.be/4xBD3wQRR3I?t=1350) | 10 min | 9 commandes |
| 7 | Boucles de bande déphasées (Steve Reich) | [32:42](https://youtu.be/4xBD3wQRR3I?t=1962) | 5 min 30 | 7 commandes |
| 8 | Bruit en houle | [38:20](https://youtu.be/4xBD3wQRR3I?t=2300) | 3 min | 5 commandes |
| 9 | Basse en single cycle, step recording | [41:29](https://youtu.be/4xBD3wQRR3I?t=2489) | 9 min | 7 commandes |
| 10 | Faux arpégiateur | [50:42](https://youtu.be/4xBD3wQRR3I?t=3042) | 5 min 30 | 9 commandes |
| 11 | Resample 2 et balayage du point de départ | [56:04](https://youtu.be/4xBD3wQRR3I?t=3364) | 8 min | 5 commandes |
| 12 | Accord fabriqué puis resamplé | [1:03:57](https://youtu.be/4xBD3wQRR3I?t=3837) | 8 min | 4 commandes |
| 13 | Percussions et kick sur 13 pas | [1:12:22](https://youtu.be/4xBD3wQRR3I?t=4342) | 15 min | 5 commandes |
| 14 | Tout à demi-vitesse | [1:33:15](https://youtu.be/4xBD3wQRR3I?t=5595) | 8 min | 1 commande |
| 15 | Resampler le morceau entier, Grid et random locks | [1:41:19](https://youtu.be/4xBD3wQRR3I?t=6079) | 11 min | 6 commandes |

Total des sections : 2 + 3 + 3 + 1,5 + 8 + 10 + 5,5 + 3 + 9 + 5,5 + 8 + 8 +
15 + 8 + 11 = 100,5 min sur 115 ; le reste (14,5 min) est dans *Passages
écartés*.

## Sections

### 1. Pattern sans fin : échelle par track, reset infini

- **Séquence** : [5:04](https://youtu.be/4xBD3wQRR3I?t=304) → 7:14 ·
  [le reset expliqué (6:13)](https://youtu.be/4xBD3wQRR3I?t=373)
- **Ce qu'il fait** : il règle l'échelle du pattern avant tout son, parce
  que la changer plus tard duplique des pages sans qu'on le veuille. Chaque
  track aura sa longueur, et le pattern ne se réinitialise jamais : des
  longueurs de 7, 9, 16 ou 17 pas tournent les unes contre les autres sans
  retomber ensemble.
- **À refaire** :
  1. `FUNC + PAGE` : ouvrir le réglage d'échelle.
  2. `FUNC + YES` dans cet écran : passer en échelle par track.
  3. Le paramètre qu'il appelle « reset » (longueur maître) = `INF`.
  4. Laisser `CHANGE` tel quel : il ne sert qu'au changement de pattern, et
     devient nécessaire dès qu'on en a plusieurs avec un reset infini.
  5. Track 1 : longueur = 7 pas ; copier la page de la track et la coller
     sur la track 2 (les deux à 7 pas).
- **Chez nous** : c'est le réglage de polymétrie de
  [[../../fiches/2-patterns/07-polymetrie]] et de
  [[../../fiches/1-cadre/04-page-setup]], poussé à l'infini. À réserver à un
  pattern d'intro ou d'atmosphère : avec un reset infini, les phrases ne
  retombent plus sur la mesure.

### 2. Wavetable en pluck (machine Grid)

- **Séquence** : [7:14](https://youtu.be/4xBD3wQRR3I?t=434) → 10:10 ·
  [passage en Grid (8:50)](https://youtu.be/4xBD3wQRR3I?t=530)
- **Ce qu'il fait** : il remplace le kick d'usine de la track 1 par une
  wavetable, qui n'est pas un cycle unique mais un court sample contenant
  plusieurs formes d'onde à la suite. La machine Grid la découpe en
  tranches : chaque tranche est une position dans la table. La DT2 n'a pas
  de paramètre « scan » ; on déplace la tranche à la main, par LFO ou par
  vélocité.
- **À refaire** :
  1. Page `SRC`, sélection du sample : `FUNC + YES` sur le sample en cours
     ouvre le navigateur à l'endroit où il est rangé.
  2. Dans le navigateur : `FUNC + UP` remonte vite, `NO` sort.
  3. Choisir `Factory > Oscillators > Wavetables`, les wavetables
     s'écoutent en pré-écoute ; il prend « Reed Plastic » (à l'oreille).
  4. `FUNC + SRC` : machine = `GRID`.
  5. Grille = 64 tranches, boucle activée.
  6. Page `AMP` : enveloppe courte, en pluck.
- **Chez nous** : même geste que
  [[../../fiches/3-sons-transitions/02-machines-src]] et les astuces de
  [[../2-elektronauts/09-elektronauts-grid-wavetables]].

### 3. Gamme et trigs calés sur la gamme

- **Séquence** : [10:10](https://youtu.be/4xBD3wQRR3I?t=610) → 12:58 ·
  [caler une note sur la gamme (11:55)](https://youtu.be/4xBD3wQRR3I?t=715)
- **Ce qu'il fait** : il choisit une gamme pour ne plus avoir à réfléchir
  aux notes. Il essaie mineur mélodique, par tons, blues, et garde le
  mineur harmonique, qu'il juge plus tard responsable de la couleur
  inquiétante du morceau. La tonique n'est pas lisible dans la
  transcription.
- **À refaire** :
  1. `FUNC + KEYBOARD` : gamme = mineur harmonique.
  2. `KEYBOARD FOLD` = on (deux octaves sous les doigts).
  3. Poser quelques trigs sur les 7 pas de la track 1.
  4. Tenir un trig, **enfoncer** l'encodeur de note et le tourner : la note
     se cale sur la gamme. Dépend de ses réglages de personnalisation.
- **Chez nous** : [[../../fiches/2-patterns/06-keyboard-gammes]]. Le
  calage sur la gamme en p-lock est à vérifier sur notre machine (réglage
  de personnalisation non précisé dans la vidéo).

### 4. Effets et tempo

- **Séquence** : [12:58](https://youtu.be/4xBD3wQRR3I?t=778) → 14:33 ·
  [lire les valeurs exactes (13:59)](https://youtu.be/4xBD3wQRR3I?t=839)
- **Ce qu'il fait** : il règle delay et reverb avant d'écouter la séquence,
  puis ralentit le tempo et ferme le filtre. Les réglages de fond des
  effets ne se p-lockent pas : ils valent pour tout le pattern.
- **À refaire** :
  1. `FUNC + FX` : réglages de fond des effets.
  2. Delay : ping-pong = on, largeur haute (gauche et droite franches).
  3. Delay « vers 88 » (paramètre non nommé, à l'image), un peu de delay
     envoyé dans la reverb.
  4. Reverb « vers 90 » (paramètre non nommé, à l'image), filtres laissés
     par défaut.
  5. Monter les envois delay et reverb de la track ; fermer le filtre.
  6. Tempo = 80 BPM (il essaie 90 puis 85).
- **Astuce de lecture** : tenir `FUNC` et appuyer sur un encodeur affiche
  la valeur exacte dans les menus secondaires ; dans les pages ordinaires,
  appuyer sur l'encodeur suffit.
- **Chez nous** : [[../../fiches/3-sons-transitions/06-send-fx-compresseur]].
  Le ping-pong large est un réglage de pattern d'atmosphère, pas de
  pattern de set.

### 5. Probabilité, doublure décalée, LFO lents

- **Séquence** : [14:33](https://youtu.be/4xBD3wQRR3I?t=873) → 22:30 ·
  [doublure sur la track 2 (15:35)](https://youtu.be/4xBD3wQRR3I?t=935) ·
  [LFO lent sur le filtre (17:16)](https://youtu.be/4xBD3wQRR3I?t=1036) ·
  [position de wavetable par trig (18:19)](https://youtu.be/4xBD3wQRR3I?t=1099)
- **Ce qu'il fait** : la séquence devient générative par la probabilité de
  la track entière. Seul le fait qu'un trig joue est aléatoire : sa place
  et sa note restent fixes. Il double la track, décale la copie d'un ou
  deux pas pour que les deux voix ne tombent jamais ensemble, les écarte
  dans la stéréo et les anime par des LFO très lents.
- **À refaire** :
  1. Track 1 : probabilité de la **track** abaissée (plutôt qu'un p-lock
     par trig), puis ramenée vers 20 % sur les deux tracks.
  2. `TRK + COPY` sur la track 1, `TRK + PASTE` sur la track 2 : le son,
     le filtre et les envois sont copiés.
  3. Copier la séquence de la track 1 sur la track 2, décaler ses trigs
     d'un ou deux pas.
  4. Track 2 : notes plus hautes ; une track panoramiquée un peu à gauche,
     l'autre un peu à droite.
  5. Track 1, LFO 1 : multiplicateur = 1, vitesse = 16, forme = triangle,
     mode = `FREE`, destination = fréquence du filtre multimode, faible
     profondeur.
  6. Tenir la touche de page LFO + `COPY`, aller sur la track 2, tenir +
     `PASTE` ; changer la vitesse et augmenter la profondeur.
  7. Page `SRC` : un p-lock de position dans la wavetable par trig, sur
     les deux tracks.
  8. Couper le grave de chaque track et donner du suivi de clavier au
     filtre (les notes hautes l'ouvrent davantage).
  9. Track 2 : changer de wavetable en gardant tous les réglages
     ([21:30](https://youtu.be/4xBD3wQRR3I?t=1290)) ; baisser le feedback
     du delay.
- **Chez nous** : [[../../fiches/3-sons-transitions/05-lfo]],
  [[../../fiches/3-sons-transitions/08-fill-conditions]],
  [[../../fiches/1-cadre/03-copier-coller]]. Il le dit lui-même à
  [19:56](https://youtu.be/4xBD3wQRR3I?t=1196) : ces départs servent
  surtout de matière à resampler pour un morceau plus énergique.

### 6. Resample 1 et relecture (trig long, repitch, reverse)

- **Séquence** : [22:30](https://youtu.be/4xBD3wQRR3I?t=1350) → 32:42 ·
  [seuil ou PLAY (25:09)](https://youtu.be/4xBD3wQRR3I?t=1509) ·
  [prise (26:43)](https://youtu.be/4xBD3wQRR3I?t=1603) ·
  [relecture (27:54)](https://youtu.be/4xBD3wQRR3I?t=1674)
- **Ce qu'il fait** : il enregistre la sortie principale, donc les deux
  voix avec leur delay et leur reverb, sur 4 mesures. Il préfère
  l'enregistrement lancé par `PLAY` à l'enregistrement par seuil : le seuil
  mange toujours un peu du début du son, alors que `PLAY` démarre la prise
  sur le premier pas et donne une boucle calée. La boucle revient sur la
  track 9, où il la transpose, la retourne et la salit.
- **À refaire** :
  1. Ouvrir l'enregistreur ; source = `MAIN` gauche et droite.
  2. Mode de déclenchement = `PLAY` (et non seuil) ; longueur = 4 mesures.
  3. Armer, appuyer sur `PLAY`, laisser tourner les 4 mesures.
  4. `YES` pour garder, nommer « loop 1 », l'assigner à la track 9.
  5. Muter les tracks 1 et 2.
  6. Track 9 : un trig au pas 1, longueur de trig = 64 pas (4 mesures × 16
     pas = 64).
  7. Baisser le pitch ; variante : machine = `REPITCH` et changer le
     nombre de mesures.
  8. Lecture inversée (suggestion du chat,
     [30:02](https://youtu.be/4xBD3wQRR3I?t=1802)) ; un LFO sur la
     réduction de bits pour une étrangeté intermittente.
  9. Couper l'extrême grave, fermer le passe-bas, rouvrir les tracks 1 et
     2 par-dessus.
- **Chez nous** : [[../../fiches/3-sons-transitions/01-sampling-resampling]]
  et [[../2-elektronauts/05-elektronauts-resampling]]. La prise lancée par
  `PLAY` est celle à retenir pour toute boucle qui doit rester calée.

### 7. Boucles de bande déphasées (Steve Reich)

- **Séquence** : [32:42](https://youtu.be/4xBD3wQRR3I?t=1962) → 38:20 ·
  [le principe (34:16)](https://youtu.be/4xBD3wQRR3I?t=2056) ·
  [l'erreur et sa correction (37:19)](https://youtu.be/4xBD3wQRR3I?t=2239)
- **Ce qu'il fait** : la même boucle sur deux tracks, l'une à gauche,
  l'autre à droite, la seconde un peu plus courte. Chacune boucle sur
  elle-même sans être redéclenchée : l'écart grandit à chaque tour et les
  deux copies se déphasent, comme deux magnétophones de vitesses
  légèrement différentes. Son premier essai échoue parce que le trig
  rejoue à chaque tour de séquence et remet les deux boucles en phase.
- **À refaire** :
  1. Copier la track 9 sur deux tracks libres ; machine = `ONE SHOT`,
     lecture à l'endroit, sur les deux.
  2. Les deux tracks à 64 pas, un trig au pas 1 sur chacune.
  3. Boucle du sample = on, sur les deux.
  4. Une track panoramiquée à fond à gauche, l'autre à fond à droite.
  5. Sur l'une des deux, raccourcir la longueur de lecture du sample : la
     boucle ne va plus jusqu'au bout.
  6. Condition des deux trigs = `1ST` : ils ne jouent qu'une fois.
  7. Longueur des deux trigs = `INF` (et non 64). Un peu d'attaque sur
     l'ampli pour adoucir le transitoire du bouclage.
- **Chez nous** : [[../../fiches/3-sons-transitions/08-fill-conditions]]
  pour `1ST`. Une fois lancées, les deux boucles ne se recalent qu'en
  arrêtant et relançant le séquenceur : à réserver à une intro ou une
  sortie.

### 8. Bruit en houle

- **Séquence** : [38:20](https://youtu.be/4xBD3wQRR3I?t=2300) → 41:29
- **Ce qu'il fait** : un bruit d'usine tenu sans fin, dont le filtre
  s'ouvre et se referme très lentement, et qui se promène dans la stéréo.
  Il le décrit plus tard comme un bruit d'océan lointain.
- **À refaire** :
  1. Track 3 : sample dans `Factory > Textures > Noise`.
  2. Un trig, longueur = `INF`, boucle du sample = on.
  3. LFO 1 : destination = fréquence du filtre, triangle, vitesse très
     basse (il la remonte un peu ensuite).
  4. LFO 2 : destination = pan, mode `FREE`.
  5. Niveau bas dans le mix.
- **Chez nous** : [[../../fiches/3-sons-transitions/05-lfo]],
  [[../../fiches/3-sons-transitions/04-filtres]].

### 9. Basse en single cycle, step recording

- **Séquence** : [41:29](https://youtu.be/4xBD3wQRR3I?t=2489) → 50:42 ·
  [le single cycle (43:01)](https://youtu.be/4xBD3wQRR3I?t=2581) ·
  [step recording (45:37)](https://youtu.be/4xBD3wQRR3I?t=2737)
- **Ce qu'il fait** : le morceau flotte dans le bas-médium ; il lui donne
  un fond avec une note grave tenue, tirée d'un cycle unique bouclé. Il
  pose la note en step recording et allonge la track jusqu'à 256 pas pour
  que la note revienne rarement. Passage brouillon : des notes entrent par
  erreur et il doit nettoyer la track.
- **À refaire** :
  1. Sample dans `Factory > Oscillators > Single Cycles`.
  2. Boucle du sample = on (avant ou arrière, peu importe) : sans boucle,
     un cycle unique ne tient pas la note.
  3. Filtre = passe-bas 4 pôles.
  4. `REC + STOP` : step recording, mode « standard » ; choisir le pas,
     passer en mode clavier, jouer la note (fa 3, à l'oreille).
  5. Longueur du trig = une blanche ; un peu de delay.
  6. Track à 128 pas, puis 256 pas en divisant sa vitesse par deux.
  7. Copier la page et la coller sur les suivantes plutôt que d'utiliser
     une condition `1:2`, qu'il essaie puis abandonne.
- **Chez nous** : [[../../fiches/2-patterns/01-enregistrement-quantize]],
  [[../../fiches/3-sons-transitions/13-oneshots-synthe]]. Un cycle unique
  bouclé est une basse sans attaque : utile en nappe grave, pas en basse
  de contretemps.

### 10. Faux arpégiateur

- **Séquence** : [50:42](https://youtu.be/4xBD3wQRR3I?t=3042) → 56:04 ·
  [LFO sur la tranche (51:13)](https://youtu.be/4xBD3wQRR3I?t=3073) ·
  [vitesse double et pan alterné (54:22)](https://youtu.be/4xBD3wQRR3I?t=3262)
- **Ce qu'il fait** : huit pas tous remplis de notes de la gamme, joués à
  vitesse double sur une wavetable en plucks très courts, chaque note
  jetée à gauche ou à droite, noyée de delay et de reverb. Un LFO promène
  la tranche lue autour du milieu de la table, un second ouvre lentement
  le filtre. C'est le scintillement aigu du morceau.
- **À refaire** :
  1. Track à 8 pas, un trig par pas, une note de la gamme par trig.
  2. Sample = une autre wavetable ; machine `GRID`, grille = 64, boucle
     avant.
  3. LFO 1 : destination = sélection de tranche ; sinus pour comprendre,
     puis aléatoire lissé.
  4. Tranche de départ au milieu de la table : le LFO oscille autour du
     centre au lieu de buter sur un bord.
  5. Enveloppes d'ampli et de filtre à décroissance courte ; couper
     l'extrême aigu.
  6. Volume bas, beaucoup de reverb et de delay.
  7. LFO 2 : destination = coupure du filtre, très lent.
  8. Vitesse de la track = 2×.
  9. P-lock de pan à fond à gauche puis à fond à droite, une note sur
     deux ; un peu d'attaque sur l'ampli et le filtre pour gommer le clic.
- **Chez nous** : [[../../fiches/2-patterns/03-parameter-preset-locks]],
  [[../2-elektronauts/09-elektronauts-grid-wavetables]]. Le geste se
  transpose sur une track de séquence ; à 160 BPM, la vitesse 2× est à
  réévaluer.

### 11. Resample 2 et balayage du point de départ

- **Séquence** : [56:04](https://youtu.be/4xBD3wQRR3I?t=3364) → 1:03:57 ·
  [la prise (57:07)](https://youtu.be/4xBD3wQRR3I?t=3427) ·
  [le LFO sur le départ (1:00:10)](https://youtu.be/4xBD3wQRR3I?t=3610)
- **Ce qu'il fait** : seconde prise de la sortie principale, cette fois
  avec le bruit, la basse et l'arpège. Il la pose sur la track 16 et fait
  balayer le point de départ du sample par un LFO, ce qu'il annonce comme
  du granulaire et requalifie en « plutôt une astuce de time stretch ». À
  partir de 1:01:25, deux minutes de réglages sans commentaire.
- **À refaire** :
  1. Enregistreur : source `MAIN`, armer, `PLAY`.
  2. `YES`, nommer « loop 2 », assigner à la track 16.
  3. Muter les autres tracks pour entendre le traitement.
  4. LFO : vitesse doublée, destination = point de départ du sample,
     point de départ au milieu.
  5. Page `TRIG` : essayer le redéclenchement du LFO par le trig, off puis
     on (les deux essais ne sont pas commentés).
- **À lire à l'image** : forme du LFO, profondeur, longueur du trig, type
  de machine.
- **Chez nous** : [[../../fiches/3-sons-transitions/05-lfo]],
  [[../../fiches/3-sons-transitions/02-machines-src]].

### 12. Accord fabriqué puis resamplé

- **Séquence** : [1:03:57](https://youtu.be/4xBD3wQRR3I?t=3837) → 1:12:22 ·
  [la prise (1:06:41)](https://youtu.be/4xBD3wQRR3I?t=4001) ·
  [chapitre « Really sitting in a sweet spot here » (1:11:11)](https://youtu.be/4xBD3wQRR3I?t=4271)
- **Ce qu'il fait** : il manque une note longue dans le médium. Il copie
  le son de basse en cycle unique sur plusieurs tracks libres, accorde
  chacune sur une note différente pour former une triade, enregistre le
  tout et récupère l'accord en un seul sample sur la track 15. Il ne sait
  pas nommer l'accord obtenu et s'en accommode. Jeu sans commentaire de
  1:07:42 à 1:12:22.
- **À refaire** :
  1. `TRK + COPY` sur la track de basse, `TRK + PASTE` sur trois tracks
     libres.
  2. Une note par track, pour une triade dans la gamme.
  3. Enregistreur : source `MAIN`, prise de l'accord seul.
  4. `YES`, nommer, assigner à la track 15 ; les trois tracks redeviennent
     libres.
- **Chez nous** : même geste que le vieux tuto EZBot « Make your own chord
  samples instantly » ; à rapprocher de
  [[../../theorie/2-socle-harmonique-forme/04-kt-accords-voicings]].

### 13. Percussions et kick sur 13 pas

- **Séquence** : [1:12:22](https://youtu.be/4xBD3wQRR3I?t=4342) → 1:27:11 ·
  [le récapitulatif (1:12:22)](https://youtu.be/4xBD3wQRR3I?t=4342) ·
  [charger depuis le +Drive (1:13:59)](https://youtu.be/4xBD3wQRR3I?t=4439) ·
  [chapitre « adding percs » (1:16:22)](https://youtu.be/4xBD3wQRR3I?t=4582) ·
  [le kick (1:18:06)](https://youtu.be/4xBD3wQRR3I?t=4686)
- **Ce qu'il fait** : il récapitule les techniques, puis sort de l'ambient
  strict : de petites percussions synthétiques, raccourcies et dispersées
  dans la stéréo, et un kick discret sur une track de 13 pas. Presque rien
  n'est commenté après 1:19:00 ; il sauvegarde le projet à 1:24:53.
- **À refaire** :
  1. Navigateur du +Drive : `Factory > Drum Hits > Percussion >
     Synthetic`.
  2. Flèche droite pour cocher plusieurs samples, puis les charger dans le
     projet en une fois.
  3. Les poser sur des tracks libres, raccourcir leur enveloppe, les
     panoramiquer.
  4. Déplacer un son vers la track 8 pour libérer une track ; y mettre un
     kick d'usine doux.
  5. Track du kick = 13 pas.
- **À lire à l'image** : placement des trigs de percussion et du kick.
- **Chez nous** : [[../../fiches/2-patterns/07-polymetrie]]. Un kick sur
  13 pas contre des tracks de 7 et 8 pas ne retombe jamais sur un temps
  fort : c'est l'opposé de notre kick de set.

### 14. Tout à demi-vitesse

- **Séquence** : [1:33:15](https://youtu.be/4xBD3wQRR3I?t=5595) → 1:41:19 ·
  [chapitre « Half speed » (1:33:58)](https://youtu.be/4xBD3wQRR3I?t=5638)
- **Ce qu'il fait** : sur une demande du chat, il veut tout passer à
  demi-vitesse. La vitesse de plusieurs tracks ne se règle pas d'un seul
  geste, donc il divise le tempo. Suite sans commentaire ; à 1:38:32 il
  regrette de n'avoir mis de vibrato nulle part.
- **À refaire** :
  1. Tempo = 40 BPM (80 / 2 = 40 ; le minimum de la machine est 30).
- **Chez nous** : [[../../fiches/1-cadre/05-tempo-metronome]]. Les
  boucles resamplées ne suivent pas le tempo : elles gardent leur durée,
  seules les séquences ralentissent.

### 15. Resampler le morceau entier, Grid et random locks

- **Séquence** : [1:41:19](https://youtu.be/4xBD3wQRR3I?t=6079) → 1:52:02 ·
  [nouveau pattern (1:42:57)](https://youtu.be/4xBD3wQRR3I?t=6177) ·
  [Grid et random locks (1:45:10)](https://youtu.be/4xBD3wQRR3I?t=6310) ·
  [chapitre « This sounds so sick » (1:47:12)](https://youtu.be/4xBD3wQRR3I?t=6432) ·
  [chapitre « What a trip » (1:50:52)](https://youtu.be/4xBD3wQRR3I?t=6652)
- **Ce qu'il fait** : il enregistre 128 pas du morceau complet, ouvre un
  second pattern et y rejoue cette boucle seule. Il essaie un filtre en
  peigne, qu'il écarte. Puis il la passe en machine Grid, couvre la track
  de trigs et tire les tranches au hasard avec les random locks, fonction
  venue de l'Octatrack. Il cite aussi, dans son bilan, un retrig sur
  chaque trig.
- **À refaire** :
  1. Enregistreur : source `MAIN`, longueur = 128 pas (8 mesures × 16 pas
     = 128), armer, `PLAY`.
  2. `YES`, nommer « loop 3 ».
  3. Nouveau pattern : même échelle par track et reset `INF`, track à 8
     mesures, « loop 3 » dessus.
  4. Machine = `GRID`, grille = 64.
  5. Remplir la track de trigs, puis random locks sur la tranche.
  6. Variante : retrig sur chaque trig.
- **Chez nous** : [[../../fiches/3-sons-transitions/10-slice-breaks]],
  [[../../fiches/2-patterns/04-microtiming-retrigs]]. C'est la section la
  plus proche de notre usage : une boucle maison resamplée et redécoupée
  donne une matière rythmique neuve sans rien composer.

## Antisèche

Les commandes regroupées par thème, sans le récit.

**Pattern et séquenceur**

- `FUNC + PAGE`, puis `FUNC + YES` : échelle par track.
- Reset (longueur maître) = `INF` : les tracks ne se recalent jamais.
- Longueurs utilisées : 7 pas (tracks 1 et 2), 8 pas à vitesse 2×
  (arpège), 13 pas (kick), 64 pas (boucles), 256 pas (basse).
- `FUNC + KEYBOARD` : gamme, `KEYBOARD FOLD` on ; encodeur de note enfoncé
  pour caler un p-lock sur la gamme.
- `REC + STOP` : step recording.
- Probabilité de la track entière vers 20 %.
- Condition `1ST` + longueur de trig `INF` : un sample bouclé lancé une
  fois pour toutes.

**Sources**

- `FUNC + YES` sur le sample : navigateur à son emplacement ; `FUNC + UP`
  remonte, `NO` sort.
- Wavetable : machine `GRID`, grille 64, boucle on ; la tranche = la
  position dans la table.
- Single cycle : boucle on obligatoire.
- +Drive : flèche droite pour une sélection multiple, puis charger.

**Modulation**

- LFO lent : multiplicateur 1, vitesse 16, triangle, `FREE`, vers la
  fréquence du filtre.
- LFO vers la sélection de tranche, tranche de départ au milieu.
- LFO vers le pan sur un son tenu.
- LFO vers le point de départ du sample sur une boucle resamplée.
- Tenir la page LFO + `COPY` / `PASTE` : copier un LFO d'une track à
  l'autre.

**Effets**

- `FUNC + FX` : réglages de fond (ping-pong on, largeur haute) ; ils ne
  se p-lockent pas.
- `FUNC` + appui sur l'encodeur : valeur exacte.

**Resampling**

- Source `MAIN`, déclenchement par `PLAY`, longueur en mesures, armer,
  `PLAY`, `YES`, nommer, assigner.
- Relecture : un trig de la longueur de la boucle, puis pitch, `REPITCH`,
  reverse, réduction de bits modulée.
- Boucles déphasées : deux copies en `ONE SHOT` bouclé, pans opposés, une
  copie raccourcie, `1ST`, `INF`.
- Découpe : `GRID` 64, trigs partout, random locks sur la tranche.

**Copie**

- `TRK + COPY` / `TRK + PASTE` : le son complet d'une track.
- Copier et coller une page de séquence pour allonger une track.

## Passages écartés

| Plage | Contenu |
|---|---|
| [0:00](https://youtu.be/4xBD3wQRR3I?t=0) → 5:04 | présentation, plan annoncé, sponsor, plaisanterie de la plante |
| [19:24](https://youtu.be/4xBD3wQRR3I?t=1164) → 21:30 | digression : ces départs servent aussi à la minimale, au dub techno, à l'electro (résumée en section 5) |
| [23:35](https://youtu.be/4xBD3wQRR3I?t=1415) → 25:09 | explication de la fréquence d'échantillonnage et de la réduction de bits (bords plus anguleux, donc plus d'harmoniques) |
| [25:41](https://youtu.be/4xBD3wQRR3I?t=1541) → 26:43 | comparaison avec l'enregistrement de l'Octatrack |
| [1:27:11](https://youtu.be/4xBD3wQRR3I?t=5231) → 1:33:15 | écoute avec et sans percussions, éloge des samplers, Digitone II, artistes ambient cités par lui et par le chat |
| [1:52:02](https://youtu.be/4xBD3wQRR3I?t=6722) → 1:55:08 | bilan, liens d'affiliation, Patreon |

Les plages de jeu sans commentaire sont signalées dans les sections 11 à
15, pas ici : elles contiennent des gestes, seulement non décrits.

## À essayer (15 min)

1. **Le générateur (5 min)** : sections 1 à 5 sur deux tracks. Reset
   `INF`, 7 pas, wavetable en `GRID` 64, mineur harmonique, probabilité
   20 %, la track 2 décalée d'un pas.
2. **La prise calée (3 min)** : section 6. Source `MAIN`, déclenchement
   par `PLAY`, 4 mesures ; relire sur la track 9 avec un trig de 64 pas,
   puis en reverse.
3. **Le déphasage (4 min)** : section 7. Deux copies, pans opposés, une
   raccourcie, `1ST`, `INF`. Vérifier à l'oreille que l'écart grandit, et
   reproduire l'erreur (condition retirée) pour l'entendre se recaler.
4. **La découpe (3 min)** : section 15 sur la boucle de l'étape 2. `GRID`
   64, trigs partout, random locks sur la tranche.

Le statut passe de `draft` à `vérifié` une fois ces quatre exercices
rejoués et les valeurs marquées « à l'oreille » ou « à l'image »
confirmées.
