---
tags: [digitakt, kb, tutos]
theme: La DT2 en synthétiseur, quatorze patches depuis les sons d'usine (EZBot)
lot: 6
ordre: 4
source: "https://www.youtube.com/watch?v=TY5zLfpFzfI"
auteur: EZBot (Matthew)
modele: DT2
duree: "2:14:12"
publie: 2025-01-28
transcription: "automatique, anglais"
statut: draft
updated: 2026-12-02
---

# EZBot — Le meilleur synthé que vous aviez déjà : quatorze patches sur Digitakt II

**En une phrase** : EZBot fabrique quatorze presets de synthèse sur la
DT2 avec les seuls sons d'usine (single cycles, wavetables, bruits), en
trois familles : un cycle unique bouclé derrière un filtre, une wavetable
balayée en machine Grid, et un bruit excitant le filtre en peigne ; un LFO
en un coup lui sert d'enveloppe supplémentaire.

Source : [The Best Synthesizer You Didn't Know You Had](https://www.youtube.com/watch?v=TY5zLfpFzfI)
· DT2, live stream du 2025-01-28, 2 h 14, sans montage. Fiche rédigée
depuis la transcription automatique et les vingt-trois chapitres YouTube.

Trois limites à garder en tête en lisant :

- Les chapitres YouTube sont décalés à partir d'une heure (un chapitre
  porte parfois le nom du patch précédent) : les débuts de section ci-
  dessous sont ceux de la transcription, par tranches de 30 s.
- Il lit ses réglages sur une feuille et les énonce pour les quatre
  premiers patches ; ensuite il règle à l'oreille sans donner de valeurs.
  Une recette sans chiffre donne la structure du patch, pas son réglage.
- Les valeurs marquées « (à l'oreille) » sont douteuses.

## Cadre

- **Machine** : DT2 seule, projet vide, un patch par track, sauvés dans la
  banque C de presets.
- **Contrainte** : rien que `Factory > Oscillators` (single cycles,
  wavetables) et `Factory > Textures > Noise`, pour pouvoir distribuer les
  presets.
- **Origine des recettes** : une quarantaine de patches de monosynthé
  classique qu'il transpose, la DT2 offrant trois LFO par track.
- **Usage qu'il en fait** : leads, basses et textures posés par-dessus le
  mix d'une autre machine.

## Plan de la vidéo

| # | Section | Famille | Début | Durée |
|---|---|---|---|---|
| 1 | Acid growl | single cycle | [3:29](https://youtu.be/TY5zLfpFzfI?t=209) | 7 min |
| 2 | Effets de fond et sauvegarde d'un preset | méthode | [10:34](https://youtu.be/TY5zLfpFzfI?t=634) | 2 min 30 |
| 3 | Nappe désaccordée « Boards of DT » | single cycle | [13:02](https://youtu.be/TY5zLfpFzfI?t=782) | 7 min |
| 4 | Basse carrée | single cycle | [20:02](https://youtu.be/TY5zLfpFzfI?t=1202) | 6 min 30 |
| 5 | Laser (bruit filtré) | bruit | [28:38](https://youtu.be/TY5zLfpFzfI?t=1718) | 6 min |
| 6 | Largeur d'impulsion modulée | wavetable | [34:49](https://youtu.be/TY5zLfpFzfI?t=2089) | 6 min 30 |
| 7 | Flûte au filtre en peigne, LFO en enveloppe | peigne | [45:20](https://youtu.be/TY5zLfpFzfI?t=2720) | 8 min 30 |
| 8 | Formant écrasé | wavetable | [53:45](https://youtu.be/TY5zLfpFzfI?t=3225) | 8 min |
| 9 | Scintillement | wavetable | [1:05:45](https://youtu.be/TY5zLfpFzfI?t=3945) | 5 min |
| 10 | Basse façon Moog | single cycle | [1:10:31](https://youtu.be/TY5zLfpFzfI?t=4231) | 8 min |
| 11 | Lead de verre | wavetable + peigne | [1:18:33](https://youtu.be/TY5zLfpFzfI?t=4713) | 9 min 30 |
| 12 | Nappe inquiétante | single cycle | [1:28:12](https://youtu.be/TY5zLfpFzfI?t=5292) | 9 min |
| 13 | Basse SH-101 | wavetable | [1:36:59](https://youtu.be/TY5zLfpFzfI?t=5819) | 6 min 30 |
| 14 | Corde pincée | peigne | [1:43:30](https://youtu.be/TY5zLfpFzfI?t=6210) | 13 min |
| 15 | Sub | single cycle | [1:56:34](https://youtu.be/TY5zLfpFzfI?t=6994) | 3 min 30 |
| 16 | Les patches dans un morceau | méthode | [2:01:35](https://youtu.be/TY5zLfpFzfI?t=7295) | 9 min 30 |

Total des sections : 7 + 2,5 + 7 + 6,5 + 6 + 6,5 + 8,5 + 8 + 5 + 8 + 9,5 +
9 + 6,5 + 13 + 3,5 + 9,5 = 116 min sur 134 ; le reste (18 min) est dans
*Passages écartés*.

## Les trois familles

À lire avant les recettes : tous les patches partent d'un de ces trois
montages.

- **Single cycle** : page `SRC`, sample dans `Oscillators > Single
  Cycles`, lecture en boucle avant. Sans boucle, un cycle ne tient pas la
  note. Enveloppe d'ampli en `ADSR`, puis filtre.
- **Wavetable** : sample dans `Oscillators > Wavetables`, boucle avant,
  machine `GRID` à 64 tranches. La tranche est la position dans la table ;
  un LFO vers la sélection de tranche la balaie. Partir de la tranche 32,
  au milieu.
- **Peigne** : sample de bruit, filtre = peigne, feedback haut, suivi de
  clavier à 100 %. Le bruit excite le filtre, qui donne la note.

## Sections

### 1. Acid growl

- **Séquence** : [3:29](https://youtu.be/TY5zLfpFzfI?t=209) → 10:34 ·
  [enveloppe d'ampli (5:51)](https://youtu.be/TY5zLfpFzfI?t=351) ·
  [filtre (6:56)](https://youtu.be/TY5zLfpFzfI?t=416) ·
  [LFO (8:29)](https://youtu.be/TY5zLfpFzfI?t=509)
- **Ce qu'il fait** : une dent de scie très résonante dont la coupure est
  secouée par un LFO aléatoire, lui-même accéléré par un second LFO. Basse
  ou lead. C'est le patch le plus chiffré de la vidéo.
- **À refaire** :
  1. Track 1, mode clavier. Page `SRC`, sur le sample : `FUNC + YES` ouvre
     le dossier d'origine pour le remplacer ; `FUNC + bas` défile vite.
  2. `Oscillators > Single Cycles`, une dent de scie ; lecture en boucle
     avant ; baisser le niveau.
  3. Page `AMP` : enveloppe en `ADSR` (le symbole de note dans cette page
     indique le mode porte, où le son tient tant que le trig dure) ;
     décroissance = 100, maintien = 30, relâchement = 20.
  4. Filtre multimode : fréquence = 60, résonance = 100.
  5. Enveloppe du filtre : décroissance = 80, maintien = 30, relâchement =
     20.
  6. Descendre de deux octaves.
  7. LFO 1 : forme aléatoire, destination = fréquence du filtre,
     profondeur vers 30 ; accélérer un peu.
  8. LFO 2 : destination = vitesse du LFO 1.
  9. Overdrive ; rebaisser le niveau.
- **Chez nous** : candidat direct pour la track 10 (séquence, acid) ;
  [[../../theorie/3-styles-coeur/02-kt-style-acidcore]],
  [[../../fiches/3-sons-transitions/13-oneshots-synthe]].

### 2. Effets de fond et sauvegarde d'un preset

- **Séquence** : [10:34](https://youtu.be/TY5zLfpFzfI?t=634) → 13:02 ·
  [sauvegarde (11:46)](https://youtu.be/TY5zLfpFzfI?t=706)
- **Ce qu'il fait** : il règle une fois pour toutes des effets larges,
  puis sauve le patch. Les quinze suivants sont jugés à travers ces
  effets.
- **À refaire** :
  1. `FUNC + FX`, delay : ping-pong on, largeur presque à fond, feedback =
     85.
  2. Reverb : décroissance = 100. Chorus laissé par défaut.
  3. Sauver le son de la track comme preset : nom, banque C, étiquettes
     (basse, lead, texture).
- **Chez nous** : réglages de démonstration, trop larges pour un pattern
  de set. La sauvegarde est dans
  [[../../fiches/1-cadre/02-presets-kits-pool]].

### 3. Nappe désaccordée « Boards of DT »

- **Séquence** : [13:02](https://youtu.be/TY5zLfpFzfI?t=782) → 20:02 ·
  [LFO sur l'accordage (13:54)](https://youtu.be/TY5zLfpFzfI?t=834) ·
  [aléatoire sur les réductions (16:02)](https://youtu.be/TY5zLfpFzfI?t=962)
- **Ce qu'il fait** : la même dent de scie, en nappe lente dont la hauteur
  flotte comme une bande usée.
- **À refaire** :
  1. Dent de scie en boucle, enveloppe `ADSR` : attaque et relâchement
     longs.
  2. Filtre de largeur de base : couper le grave. Suivi de clavier vers
     40 %.
  3. LFO 1 : non synchronisé au tempo, destination = accordage (`SRC`),
     profondeur juste avant que ça déraille.
  4. Monter l'enveloppe du filtre ; deux octaves plus haut.
  5. Beaucoup de reverb, un peu de delay ; essayer le fondu d'entrée du
     LFO.
  6. LFO 2 : aléatoire, vers la réduction de fréquence d'échantillonnage,
     une nouvelle valeur à chaque note.
- **Chez nous** : track 11 (atmo, drone). Règle qu'il énonce : « il y a
  toujours une place pour de l'aléatoire dans un patch ».

### 4. Basse carrée

- **Séquence** : [20:02](https://youtu.be/TY5zLfpFzfI?t=1202) → 26:45 ·
  [filtre (21:39)](https://youtu.be/TY5zLfpFzfI?t=1299) ·
  [LFO redéclenché (24:31)](https://youtu.be/TY5zLfpFzfI?t=1471)
- **Ce qu'il fait** : une basse grondante et rythmée. Il ne trouve pas de
  carré pur dans l'usine et garde l'onde « acid square ».
- **À refaire** :
  1. Single cycle « acid square », boucle avant, une octave plus bas.
  2. `ADSR` classique, avec un peu d'attaque pour tuer le clic.
  3. Filtre passe-bas 4 pôles : coupure = 40, résonance haute,
     décroissance = 70.
  4. Filtre de largeur de base pour nettoyer l'extrême grave.
  5. Overdrive, chorus ; baisser le niveau de la track.
  6. LFO triangle vers la coupure du filtre, en mode redéclenché : sa
     phase repart à chaque note.
  7. Un peu de suivi de clavier.
- **Chez nous** : track 9 (basse) ;
  [[../../theorie/1-socle-rythmique/06-kt-basses]]. Le LFO redéclenché
  donne un mouvement identique sur chaque note, donc calé sur le rythme.

### 5. Laser (bruit filtré)

- **Séquence** : [28:38](https://youtu.be/TY5zLfpFzfI?t=1718) → 34:49
- **Ce qu'il fait** : un effet sonore, pas une note : du bruit dans un
  passe-bande résonant balayé à la fréquence audio.
- **À refaire** :
  1. Sample dans `Textures > Noise`, un bruit riche en aigus ; boucle on.
  2. Filtre passe-bande, fréquence au milieu, résonance marquée.
  3. `ADSR` à relâchement long (valeurs lues « 30, 127, 40 », à
     l'oreille).
  4. LFO vers la coupure du filtre, poussé à la fréquence audio,
     redéclenché.
- **Chez nous** : track 15 (FX de transition).

### 6. Largeur d'impulsion modulée

- **Séquence** : [34:49](https://youtu.be/TY5zLfpFzfI?t=2089) → 41:05 ·
  [le balayage (36:46)](https://youtu.be/TY5zLfpFzfI?t=2206) ·
  [l'accord resamplé (41:42)](https://youtu.be/TY5zLfpFzfI?t=2502)
- **Ce qu'il fait** : la recette de base de la wavetable, sur une table de
  largeur d'impulsion. Il précise qu'on la lui a montrée. Résultat : un
  son de SH-101.
- **À refaire** :
  1. Wavetable de largeur d'impulsion, boucle avant, machine `GRID`, 64
     tranches, `ADSR`.
  2. Tranche = 32.
  3. LFO 1 vers la sélection de tranche : c'est la modulation de largeur
     d'impulsion.
  4. Un filtre derrière, du chorus.
  5. LFO 2 vers l'accordage, à très faible profondeur, pour faire vivre.
- **Idée citée** : copier le patch sur plusieurs tracks, une note par
  track, puis resampler : un accord réellement polyphonique en un sample.
- **Chez nous** : [[../2-elektronauts/09-elektronauts-grid-wavetables]] ;
  l'accord resamplé est fait dans [[01-ezbot-ambient-dt2]] (section 12).

### 7. Flûte au filtre en peigne, LFO en enveloppe

- **Séquence** : [45:20](https://youtu.be/TY5zLfpFzfI?t=2720) → 53:45 ·
  [octaves du peigne (46:24)](https://youtu.be/TY5zLfpFzfI?t=2784) ·
  [le LFO sur le niveau du sample (49:45)](https://youtu.be/TY5zLfpFzfI?t=2985)
- **Ce qu'il fait** : du bruit dans un filtre en peigne qui suit le
  clavier donne un son soufflé. Il trouve en direct l'astuce qu'il
  reprendra jusqu'à la fin : baisser le niveau du sample à zéro et le
  faire remonter par un LFO exponentiel joué une seule fois. Ce LFO
  devient l'enveloppe de l'excitation, indépendante de l'enveloppe
  d'ampli, comme l'enveloppe de percussion de la Digitone II.
- **À refaire** :
  1. Sample de bruit (`Textures > Noise`), filtre = peigne, feedback haut.
  2. `ADSR` classique ; suivi de clavier = 100 % ; retirer un peu de
     grave.
  3. `FUNC` + encodeur de fréquence du peigne : la fréquence saute
     d'octave en octave.
  4. Page `SRC` : niveau du sample = 0.
  5. LFO : destination = niveau du sample, forme exponentielle, mode
     `ONE`.
  6. Allonger ou raccourcir ce LFO : souffle long pour une flûte, bref
     pour une corde.
  7. Autre LFO vers la fréquence du peigne, léger, pour un vibrato.
- **Chez nous** : [[../2-elektronauts/10-elektronauts-comb-delay]],
  [[../../fiches/3-sons-transitions/04-filtres]]. L'astuce du point 5 vaut
  pour tout sample, pas seulement le bruit.

### 8. Formant écrasé

- **Séquence** : [53:45](https://youtu.be/TY5zLfpFzfI?t=3225) → 1:01:36 ·
  [réduction de bits en attaque (57:17)](https://youtu.be/TY5zLfpFzfI?t=3437)
- **Ce qu'il fait** : une wavetable de voyelles parcourue dans un seul
  sens à chaque note, avec une attaque écrasée qui se nettoie. Son patch
  préféré de la session.
- **À refaire** :
  1. Wavetable de voyelles, boucle avant, `GRID` 64, `ADSR`.
  2. LFO 1 vers la sélection de tranche : forme en rampe, redéclenché, pour
     avancer dans la table sans revenir.
  3. LFO 2 vers la réduction de bits : redéclenché, rampe ou
     exponentielle, pour une attaque écrasée qui s'éclaircit aussitôt.
  4. LFO 3 vers l'accordage.
  5. Filtre passe-haut plutôt que passe-bas.
- **Chez nous** : track 10 ou 13-14 (identités) ; timbre vocal sans
  sample de voix.

### 9. Scintillement

- **Séquence** : [1:05:45](https://youtu.be/TY5zLfpFzfI?t=3945) → 1:10:31
- **Ce qu'il fait** : un pluck clair dont le timbre change à chaque note.
- **À refaire** :
  1. Wavetable, boucle, `GRID` 64, `ADSR` avec un peu d'attaque.
  2. LFO vers la sélection de tranche, forme aléatoire : une tranche
     différente par note.
  3. Une octave plus haut, du delay.
  4. LFO vers la réduction de fréquence d'échantillonnage : c'est elle qui
     scintille.
- **Chez nous** : même geste que le faux arpège de
  [[01-ezbot-ambient-dt2]] (section 10).

### 10. Basse façon Moog

- **Séquence** : [1:10:31](https://youtu.be/TY5zLfpFzfI?t=4231) → 1:18:33 ·
  [objection du chat sur le filtre (1:15:31)](https://youtu.be/TY5zLfpFzfI?t=4531)
- **Ce qu'il fait** : une basse simple. Il essaie d'autres ondes (« hollow
  ramp ») et revient à la dent de scie. Le chat objecte que le filtre ne
  sonne pas Moog ; il en convient, la DT2 n'a pas de filtre en échelle.
- **À refaire** :
  1. Dent de scie en boucle, une octave plus bas, `ADSR`.
  2. Filtre passe-bas 4 pôles, overdrive.
  3. LFO vers l'accordage, très léger, redéclenché : le désaccord
     « analogique ».
- **Chez nous** : track 9 ; la plus simple des basses de la vidéo.

### 11. Lead de verre

- **Séquence** : [1:18:33](https://youtu.be/TY5zLfpFzfI?t=4713) → 1:28:12 ·
  [LFO sur le peigne (1:25:21)](https://youtu.be/TY5zLfpFzfI?t=5121)
- **Ce qu'il fait** : il combine wavetable et filtre en peigne. Peu de
  commentaire ; le son évoque un métal frotté sur du verre. Il le remonte
  d'une octave à 1:43:30.
- **À refaire** :
  1. Wavetable, `GRID` 64, boucle, `ADSR`, LFO vers la sélection de
     tranche.
  2. Filtre = peigne, suivi de clavier = 100 %, sans enveloppe de filtre.
  3. LFO vers le feedback du peigne, en partant d'un feedback bas.
  4. Attaque longue.
  5. LFO à fréquence audio vers la fréquence du peigne.
- **À lire à l'image** : les profondeurs, que rien ne permet de deviner.
- **Chez nous** : track 15 ou identités ; texture plus que lead.

### 12. Nappe inquiétante

- **Séquence** : [1:28:12](https://youtu.be/TY5zLfpFzfI?t=5292) → 1:36:59 ·
  [le lissage de l'aléatoire (1:33:57)](https://youtu.be/TY5zLfpFzfI?t=5637)
- **Ce qu'il fait** : un triangle qui flotte, avec un filtre qui dérive.
  Il redécouvre le lissage de l'aléatoire et le recommande pour tous les
  patches.
- **À refaire** :
  1. Single cycle triangle, boucle, `ADSR` lent.
  2. LFO lent vers l'accordage, faible profondeur.
  3. LFO aléatoire **lissé** vers la fréquence du filtre.
  4. LFO en un coup, exponentiel, vers la réduction de bits.
- **Chez nous** : track 11 ; [[../../fiches/3-sons-transitions/05-lfo]].

### 13. Basse SH-101

- **Séquence** : [1:36:59](https://youtu.be/TY5zLfpFzfI?t=5819) → 1:43:30 ·
  [LFO en enveloppe (1:38:37)](https://youtu.be/TY5zLfpFzfI?t=5917)
- **Ce qu'il fait** : le patch 6 en basse pincée. La largeur d'impulsion
  n'est plus balayée en continu mais par une enveloppe, comme sur un
  monosynthé où l'on route une enveloppe vers la largeur d'impulsion.
- **À refaire** :
  1. Wavetable de largeur d'impulsion, `GRID` 64, boucle.
  2. LFO vers la sélection de tranche : mode un coup, forme
     exponentielle.
  3. Filtre passe-bas 4 pôles, chercher le point doux ; un peu
     d'overdrive.
- **Chez nous** : track 9 ; plus de caractère que la basse 10.

### 14. Corde pincée

- **Séquence** : [1:43:30](https://youtu.be/TY5zLfpFzfI?t=6210) → 1:56:34 ·
  [montage (1:45:37)](https://youtu.be/TY5zLfpFzfI?t=6337) ·
  [pourquoi ça marche (1:49:41)](https://youtu.be/TY5zLfpFzfI?t=6581)
- **Ce qu'il fait** : la section 7 refaite proprement, en corde. Le LFO
  exponentiel fabrique le transitoire qui entre dans le peigne ;
  l'enveloppe d'ampli façonne la note entière. Il note que le peigne
  négatif de la Digitone II sonne plus acoustique que celui-ci.
- **À refaire** :
  1. Bruit en un coup (`Textures > Noise`) ; niveau du sample = 0.
  2. LFO 1 : vers le niveau du sample, exponentiel, mode `ONE`, court.
  3. Filtre = peigne, suivi de clavier au maximum.
  4. LFO 2 : aléatoire lissé, redéclenché, vers la fréquence du filtre,
     très léger.
  5. Réduction de fréquence d'échantillonnage après le filtre : le son
     devient métallique ; à doser ou à moduler.
  6. Une octave plus haut.
- **Chez nous** : percussion accordée ou séquence ; à rapprocher de
  [[../../theorie/1-socle-rythmique/07-kt-percussions]].

### 15. Sub

- **Séquence** : [1:56:34](https://youtu.be/TY5zLfpFzfI?t=6994) → 2:00:00
- **Ce qu'il fait** : le plus simple, et celui qu'il dit devoir utiliser
  le plus.
- **À refaire** :
  1. Single cycle « sub », boucle, une octave plus bas.
  2. Enveloppe : pas de relâchement, un peu d'attaque contre le clic.
  3. Aucune enveloppe de filtre.
- **Chez nous** : le sub de la track 2 ou 9, sans sample à préparer ; à
  comparer au sinus de notre kit (`09 BS F Sine`,
  [[../../../doctrine-dt2-solaris]]).

### 16. Les patches dans un morceau

- **Séquence** : [2:01:35](https://youtu.be/TY5zLfpFzfI?t=7295) → 2:11:16 ·
  [preset pool (2:03:15)](https://youtu.be/TY5zLfpFzfI?t=7395) ·
  [creuser le sub par LFO (2:05:37)](https://youtu.be/TY5zLfpFzfI?t=7537)
- **Ce qu'il fait** : il pose deux patches sur un pattern techno existant.
  Avant cela, une idée venue du chat : empiler quatre patches sur la même
  séquence pour une seule basse. Puis il creuse le sub sans compresseur,
  avec un LFO.
- **À refaire** :
  1. Basse en couches : la même séquence sur quatre tracks, le sub pour le
     bas, la basse 10 privée de grave pour le corps, deux patches
     panoramiqués à fond de chaque côté.
  2. Charger les presets dans le preset pool du projet pour les avoir sous
     la main.
  3. Nappe 3 sur une track longue, une note de temps en temps (mi, à
     l'oreille).
  4. Sub sur une track de 16 pas.
  5. Creusement sans compresseur : un LFO vers le volume d'ampli, forme
     exponentielle, mode `ONE`, profondeur négative, redéclenché par les
     trigs.
- **Chez nous** : [[../../fiches/3-sons-transitions/12-preset-pool]],
  [[../2-elektronauts/02-elektronauts-presets-pool]]. Le point 5 est
  l'alternative au sidechain réel de notre doctrine §10 : à connaître,
  pas à adopter.

## Antisèche

**Montages de départ**

- Single cycle : boucle avant, `ADSR`, filtre.
- Wavetable : boucle avant, `GRID` 64, tranche 32, LFO vers la tranche.
- Peigne : bruit, peigne, feedback haut, suivi de clavier 100 %.

**Un LFO pour chaque rôle**

| Destination | Forme et mode | Effet |
|---|---|---|
| Fréquence du filtre | aléatoire | grondement acid |
| Fréquence du filtre | triangle, redéclenché | mouvement calé sur chaque note |
| Fréquence du filtre | aléatoire lissé | dérive lente |
| Vitesse d'un autre LFO | libre | modulation irrégulière |
| Accordage | lent, non synchronisé | bande usée, désaccord analogique |
| Sélection de tranche | libre | largeur d'impulsion modulée |
| Sélection de tranche | rampe, redéclenché | parcours de la table à chaque note |
| Sélection de tranche | exponentiel, un coup | enveloppe de timbre |
| Sélection de tranche | aléatoire | un timbre par note |
| Niveau du sample (à 0) | exponentiel, `ONE` | enveloppe de l'excitation |
| Réduction de bits | exponentiel, un coup | attaque écrasée |
| Réduction de fréquence | aléatoire | scintillement |
| Volume d'ampli | exponentiel, `ONE`, négatif | creusement sans compresseur |
| Fréquence du peigne | fréquence audio | grain métallique |

**Valeurs énoncées (patch 1)**

- Ampli : décroissance 100, maintien 30, relâchement 20.
- Filtre multimode : fréquence 60, résonance 100 ; enveloppe 80 / 30 / 20.
- LFO aléatoire vers le filtre : profondeur 30.

**Raccourcis**

- `FUNC + YES` sur le sample : dossier d'origine. `FUNC + bas` : défilement
  rapide.
- `FUNC` + encodeur sur la fréquence du peigne : sauts d'octave.
- Un peu d'attaque sur tout single cycle : plus de clic.
- Filtre de largeur de base : nettoyer le grave d'une basse saturée.

## Passages écartés

| Plage | Contenu |
|---|---|
| [0:00](https://youtu.be/TY5zLfpFzfI?t=0) → 3:29 | présentation, usage de la DT2 en synthé d'appoint par-dessus une autre machine |
| [26:45](https://youtu.be/TY5zLfpFzfI?t=1605) → 28:38 | réglage du niveau de son micro |
| [41:05](https://youtu.be/TY5zLfpFzfI?t=2465) → 45:20 | éloge de l'ergonomie de la DT2 (écran à gauche, huit encodeurs pour huit paramètres), copie de l'interface par un autre fabricant |
| [1:01:36](https://youtu.be/TY5zLfpFzfI?t=3696) → 1:05:45 | souvenirs de salle d'arcade |
| [2:00:00](https://youtu.be/TY5zLfpFzfI?t=7200) → 2:01:35 | annonce de concerts |
| [2:11:16](https://youtu.be/TY5zLfpFzfI?t=7876) → 2:14:12 | bilan, Patreon |

Total : 3,5 + 1,9 + 4,25 + 4,15 + 1,6 + 2,9 = 18,3 min.

## À essayer (15 min)

1. **Acid growl (5 min)** : section 1, avec ses valeurs, sur la track 10.
   C'est le seul patch entièrement chiffré.
2. **Wavetable (3 min)** : section 6. `GRID` 64, tranche 32, LFO vers la
   tranche ; puis la variante en enveloppe de la section 13.
3. **LFO en enveloppe (4 min)** : section 14. Bruit, niveau du sample à 0,
   LFO exponentiel `ONE` vers ce niveau, peigne avec suivi de clavier.
   Faire varier la vitesse du LFO, de la corde à la flûte.
4. **Creusement par LFO (3 min)** : section 16, point 5, sur le sub de la
   section 15 ; comparer avec le sidechain du kick fantôme.

Le statut passe de `draft` à `vérifié` une fois ces exercices rejoués ;
les patches sans valeurs resteront des structures à régler à l'oreille.
