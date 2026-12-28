---
tags: [digitakt, kb, tutos]
theme: Recettes techno de la Syntakt (polymètre, polyrythme par retrig, timbre verrouillé, accords par tracks liées) transposées à une DT2 qui pilote Serum 2 ou Vital en MIDI (EZBot)
lot: 6
ordre: 7
source: "https://www.youtube.com/watch?v=JjrG6DkNIzo"
auteur: EZBot (Matthew)
modele: Syntakt, transposé DT2 + Serum 2 / Vital
duree: "2:35:13"
publie: 2026-05-05
transcription: "automatique, anglais"
stack: [Digitakt II OS 1.17, Ableton Live 12 Intro, Vital, Serum 2 (démo)]
statut: draft
updated: 2026-12-02
---

# EZBot — Syntakt : recettes techno, transposées à la DT2 qui pilote Serum 2 ou Vital

**En une phrase** : EZBot passe en revue les moteurs de la Syntakt puis
écrit de la techno avec trois idées de séquenceur (un polymètre de 7 pas
qui ne se réaligne jamais, un polyrythme fait d'un seul trig et du retrig,
un timbre verrouillé pas à pas à la place des notes) ; cette fiche garde
ces idées et les refait avec une track MIDI de la DT2 et un synthé
logiciel, là où la Syntakt n'est pas sur la table.

Source : [Elektron Syntakt: Thoughts and Live Production](https://www.youtube.com/watch?v=JjrG6DkNIzo)
· Syntakt seule, live stream du 2026-05-05, 2 h 35. Fiche rédigée depuis
la transcription automatique.

Quatre limites à garder en tête en lisant :

- La vidéo est sur **une autre machine**. Chaque section finit par une
  rubrique « Sur la DT2 + plug-in » qui dit si le geste se transpose tel
  quel, autrement, ou pas.
- Deux gestes de la vidéo **n'existent pas sur une track MIDI** de la
  DT2 : le retrig (manuel §10.5 : « not available on the MIDI tracks ») et
  CTRL-ALL (manuel §6.2.2). Les sections 8, 9 et 11 donnent le
  remplacement.
- La vidéo n'a que deux chapitres YouTube. Les débuts de section viennent
  de la transcription, précis à **30 secondes** près. Presque aucune
  valeur n'est dictée, et de longues plages sont jouées sans commentaire.
- Les réglages de **Vital et de Serum 2 sont écrits de mémoire**, sans
  plug-in ouvert : noms de modes et de menus à vérifier. Serum 2 est en
  démo dans le stack (rappel des réglages et rendu à vérifier, voir
  [[../5-prepa-kick/02-maison-automation-live]] §6).

Le lien reçu pointait sur 1:43:51 : à cet endroit rien n'est commenté,
c'est le pattern des sections 7 à 9 qui tourne, avec un accord ajouté.

## Cadre

- **Machine de la vidéo** : Syntakt, 12 tracks (8 numériques issues de la
  Model:Cycles, 4 analogiques issues de l'Analog Rytm), une track d'effets
  analogiques, des samples figés depuis la dernière mise à jour (moteur
  Twinshot).
- **Thèse d'EZBot** : l'instrument, c'est le séquenceur Elektron ; les
  moteurs sont interchangeables. C'est ce qui rend la transposition
  possible : le séquenceur de la DT2 est le même, le synthé change.
- **Ce qu'il fait pour la techno** : il ne pense pas en notes. Il prend un
  moteur de percussion, retire ce qui en fait un tambour, et verrouille le
  timbre pas à pas.
- **Hors sujet pour nous** : l'avis d'achat, les tracks de modificateurs,
  le Twinshot, les questions du chat.

## Le montage DT2 → plug-in

Fait une fois, il sert à toutes les sections. Les fiches machine font foi :
[[../../fiches/5-midi/02-tracks-midi]] et [[../../fiches/5-midi/05-midi-vst]].

1. Sur la DT2, `[FUNC] + [SRC]` > machine MIDI sur la track choisie ;
   `[SRC]`, `CHAN` = un canal réservé au plug-in. PORT CONFIG :
   `OUTPUT TO` = USB.
2. Dans Live, une piste MIDI avec Vital ou Serum 2, entrée « Digitakt II »
   sur ce canal, monitoring sur In.
3. `[FLTR]` puis `[AMP]` : activer les VAL utiles (`[FUNC]` + appui sur le
   knob), et les nommer (`[FUNC]` + appui long). Une seule table de CC
   pour toutes les sections, à fixer dans le projet modèle :

| VAL | Rôle dans le plug-in | Sert aux sections |
|---|---|---|
| VAL1 | coupure du filtre | toutes |
| VAL2 | résonance | 1, 7 |
| VAL3 | timbre : quantité de FM, position de wavetable ou largeur d'impulsion | 3, 4, 7 |
| VAL4 | decay de l'enveloppe d'ampli | 6, 7 |
| VAL5 | profondeur de l'enveloppe de pitch | 5 |
| VAL6 | drive | 4, 5 |
| VAL7 | niveau | 8, 10 |

   Les numéros de CC et l'ordre des VAL sont une **proposition**, pas un
   arbitrage. Dans Vital, clic droit sur un contrôle > Learn MIDI
   Assignment ; dans Serum 2, clic droit > MIDI Learn (n'a pas accroché
   au premier essai, voir « Pièges du montage »).
4. La track MIDI **prend un rôle existant** de la grille de
   [[../../../doctrine]] §1 (9 basse, 10 lead, 11 atmo, 13 ou 14
   identité) ; elle n'en crée pas un nouveau.

Trois différences avec une track audio, à avoir en tête partout : deux LFO
au lieu de trois, pas de page FX, et le son du plug-in sort du Mac sans
passer par les effets ni le compresseur de la DT2. Pour jouer sans le Mac,
le son se fige en sample (`[SAMPLING]` `SRC` = USB) : voir « figer l'acid
en boucles » dans [[../../fiches/5-midi/05-midi-vst]].

### Pièges du montage

Deux pièges rencontrés par Tom au premier essai, le 2026-12-02.

**Le MIDI Learn de Serum 2 n'accroche pas.** Clic droit > MIDI Learn sur
la macro BPF FREQ, knob A tourné : rien. Même geste sur la macro WAVEFORM
avec le knob B : l'assignation prend, mais BPF FREQ suit aussi, les deux
macros se retrouvent sur le CC 71. Avec Pigments, le même réglage de la
DT2 s'apprend sans problème : la DT2 envoie donc bien, le défaut est côté
Serum 2. **Cause non trouvée.**

- Lancer un seul Learn à la fois et le terminer avant de toucher un autre
  knob : un Learn resté armé prend le premier CC qui arrive.
- Retirer une assignation en double par le clic droit sur la macro.
- Tant que la cause n'est pas connue, préférer Vital ou Pigments pour les
  sections qui p-lockent des CC (3, 4, 7, 10).

**Les trigs de la track MIDI déclenchent une track audio.** Constaté sur
la track 1. Cause probable, non confirmée sur le montage : une boucle
MIDI. Les notes partent vers Live par USB, Live les renvoie à la DT2, et
la DT2 les joue sur la track dont le canal est le `CHAN` de la track MIDI
(par défaut, la track n écoute le canal n : `CHAN` = 1 joue la track 1).

- Test : passer `CHAN` à 5, et la piste du plug-in sur le canal 5. Si
  c'est la track 5 qui se déclenche, c'est la boucle.
- Dans Live : aucune piste avec « MIDI To » = Digitakt II ; dans Réglages
  > Link, Tempo & MIDI, sortie « Digitakt II » sans « Track » si seule
  l'horloge est utile.
- Sur la DT2, pour garder la réception des notes : `[SETTINGS]` > MIDI
  CONFIG > CHANNELS, mettre sur `OFF` (ou sur un autre canal) la track
  audio qui partage le canal du plug-in (manuel §14.4.3).
- Sur la DT2, plus radical : MIDI CONFIG > PORT CONFIG, `RECEIVE NOTES`
  décoché. La machine ne se joue plus depuis un clavier externe ni depuis
  Live.

## Plan de la vidéo

| # | Section | Début | Durée | Ce qu'on en tire | Transposition |
|---|---|---|---|---|---|
| 1 | Accords, effets de fond, bande isolée | [12:00](https://youtu.be/JjrG6DkNIzo?t=720) | 7 min | 1 accord dub, 1 faux passe-bande | plus simple |
| 2 | Scies désaccordées et vibrato (Swarm) | [22:30](https://youtu.be/JjrG6DkNIzo?t=1350) | 2 min | 1 basse ou lead sombre | telle quelle |
| 3 | FM inharmonique (Toy, Tone) | [24:30](https://youtu.be/JjrG6DkNIzo?t=1470) | 5 min | 1 source de timbres non accordés | telle quelle |
| 4 | Largeur d'impulsion modulée (Bits) | [34:30](https://youtu.be/JjrG6DkNIzo?t=2070) | 4 min | 1 patch plein | plus simple |
| 5 | Deux oscillateurs, pitch qui plonge (Dual VCO) | [44:30](https://youtu.be/JjrG6DkNIzo?t=2670) | 5 min | 1 voix grave sans modulateur | approchée |
| 6 | Arpège par enveloppe au pas (Chip), travail par page | [53:00](https://youtu.be/JjrG6DkNIzo?t=3180) | 8 min | 1 arpège, 1 méthode d'écriture | autrement |
| 7 | Polymètre vrai, timbre verrouillé | [1:05:30](https://youtu.be/JjrG6DkNIzo?t=3930) | 7 min | la recette techno de la vidéo | telle quelle |
| 8 | Polyrythme par retrig | [1:12:30](https://youtu.be/JjrG6DkNIzo?t=4350) | 10 min | 1 trig = 12 coups par mesure | autrement (pas de retrig en MIDI) |
| 9 | Retrig en crescendo | [1:23:30](https://youtu.be/JjrG6DkNIzo?t=5010) | 4 min | 1 roulement qui monte | audio : tel quel ; MIDI : autrement |
| 10 | Pompage sans compresseur | [1:47:30](https://youtu.be/JjrG6DkNIzo?t=6450) | 4 min | 1 faux sidechain | autrement |
| 11 | Polyphonie par tracks liées | [1:57:30](https://youtu.be/JjrG6DkNIzo?t=7050) | 12 min | 1 accord par trig, couches | native |

Total : 7 + 2 + 5 + 4 + 5 + 8 + 7 + 10 + 4 + 4 + 12 = 68 min sur 155,
soit 68 / 155 = 44 % de la vidéo.

## Sections

### 1. Accords, effets de fond, bande isolée

**Séquence** : [12:00](https://youtu.be/JjrG6DkNIzo?t=720) → 19:00 ·
effets à [13:30](https://youtu.be/JjrG6DkNIzo?t=810), accord samplé à
[17:00](https://youtu.be/JjrG6DkNIzo?t=1020)

**Ce qu'il fait** : le moteur d'accords de la Syntakt est paraphonique,
toutes les notes passent par un seul filtre et un seul ampli ; il le
trouve doux et « emballé ». Il ouvre la reverb et le delay, joue un mineur
7 une octave plus bas, et arrive en territoire dub techno. Faute de
passe-bande, il en fabrique un avec le second filtre.

**À refaire** :

1. Reverb : monter le decay, rouvrir le haut (les réglages d'usine
   assombrissent et raccourcissent). Delay en ping-pong : la largeur règle
   alors l'écart gauche-droite.
2. Accord mineur 7, envoi de reverb, une octave plus bas.
3. Le paramètre de balance du moteur déplace l'accent dans l'accord : à
   l'oreille, cela revient à changer de renversement.
4. Faux passe-bande : resserrer le filtre base-width sur une zone, puis
   accentuer cette zone avec le filtre principal.

**Sur la DT2 + plug-in** : plus simple, et sans la limite paraphonique.

1. Page TRIG 1 : `NOT2` = +3, `NOT3` = +7, `NOT4` = +10. La track envoie
   quatre notes, le plug-in les joue en vraie polyphonie.
2. Renversement, sans décalage négatif : changer la note de base et les
   décalages. Do mineur 7 au premier renversement (mi♭, sol, si♭, do) =
   note mi♭ avec +4, +7, +9 (mi♭ → sol = 4, mi♭ → si♭ = 7, mi♭ → do = 9
   demi-tons). Un p-lock de ces quatre valeurs par trig remplace la
   balance.
3. Filtre du plug-in en passe-bande, coupure sur VAL1, résonance sur VAL2.
4. Reverb et delay : ceux du plug-in, ou un des deux retours de Live. La
   page FX d'une track MIDI est vide.

Voir [[../../theorie/2-socle-harmonique-forme/04-kt-accords-voicings]].

### 2. Scies désaccordées et vibrato (Swarm)

**Séquence** : [22:30](https://youtu.be/JjrG6DkNIzo?t=1350) → 24:30,
repris à [1:47:30](https://youtu.be/JjrG6DkNIzo?t=6450)

**Ce qu'il fait** : le moteur Swarm empile des scies désaccordées. Il s'en
sert pour les basses et les leads sombres, avec un vibrato pris sur un LFO,
et regrette de dépenser un LFO pour cela.

**À lire à l'image** : désaccord, coupure, vitesse du vibrato.

**Sur la DT2 + plug-in** : telle quelle.

1. Un oscillateur en scie, unisson à plusieurs voix, désaccord au goût
   (Vital : UNISON et DETUNE de l'oscillateur ; Serum 2 : UNISON et
   DETUNE). Filtre passe-bas, coupure sur VAL1.
2. Vibrato : un LFO **du plug-in** vers le pitch. Les deux LFO de la track
   MIDI restent libres.
3. Pour un vibrato seulement sur certaines notes : activer `MW` sur la page
   `[SRC]`, router la molette vers la profondeur du vibrato dans le
   plug-in, et p-locker `MW` sur les trigs voulus.

### 3. FM inharmonique (Toy, Tone)

**Séquence** : [24:30](https://youtu.be/JjrG6DkNIzo?t=1470) → 29:30 ·
moteur Tone à [28:30](https://youtu.be/JjrG6DkNIzo?t=1710)

**Ce qu'il fait** : les moteurs numériques sont tous la même FM,
présentée différemment. Chacun a une zone où le son cesse d'être accordé ;
c'est cette zone qu'il cherche pour la techno. Il note que ces moteurs
sont peu profonds, et que cette limite l'aide à ne pas se perdre.

**Sur la DT2 + plug-in** : telle quelle, avec plus de réglages.

1. Deux oscillateurs en sinus. Le premier est modulé en fréquence par le
   second (Vital : mode de distorsion « FM ← OSC 2 » ; Serum 2 : warp FM
   depuis l'autre oscillateur ; noms à vérifier, et vérifier si le
   modulateur doit rester audible).
2. Rapport non entier = son inharmonique. Transposer le modulateur de n
   demi-tons donne un rapport 2^(n/12) : n = 7 → 2^(7/12) = 1,498 (presque
   3:2, encore accordé) ; n = 6 → 2^(6/12) = 1,414 (inharmonique).
3. Quantité de FM sur VAL3. C'est le paramètre à verrouiller pas à pas en
   section 7.

### 4. Largeur d'impulsion modulée (Bits)

**Séquence** : [34:30](https://youtu.be/JjrG6DkNIzo?t=2070) → 38:30 ·
réglage du LFO à [36:00](https://youtu.be/JjrG6DkNIzo?t=2160)

**Ce qu'il fait** : le moteur Bits n'a pas de paramètre de largeur
d'impulsion. Il module la forme d'onde par un LFO relancé à chaque note,
ajoute de l'overdrive, et obtient un son plein au lieu d'un carré creux.

**À refaire** (Syntakt) :

1. Balance du moteur côté oscillateur. `[FUNC]` + rotation de la forme
   d'onde saute d'une forme à l'autre au lieu de glisser.
2. LFO : mode de trig sur TRIG (le LFO repart à chaque note), destination
   = la forme d'onde, profondeur négative.
3. Overdrive.

**Sur la DT2 + plug-in** : plus simple, le plug-in a le paramètre.

1. Onde carrée, largeur d'impulsion modulée par un LFO du plug-in en mode
   relancé par la note (Vital : mode de distorsion « Pulse Width » ;
   Serum 2 : warp PWM ; à vérifier).
2. Variante fidèle à la vidéo, pilotée de la DT2 : largeur sur VAL3, LFO 1
   de la track MIDI vers VAL3 (destination « CC value », manuel annexe C),
   mode TRG, profondeur négative. Coût : un des deux LFO.
3. Distorsion du plug-in, quantité sur VAL6.

Le même patch sur les sons d'usine de la DT2, sans Mac :
[[04-ezbot-dt2-synthe-patches]] section 6.

### 5. Deux oscillateurs, pitch qui plonge (Dual VCO)

**Séquence** : [44:30](https://youtu.be/JjrG6DkNIzo?t=2670) → 49:30 ·
le paramètre de bend à [48:00](https://youtu.be/JjrG6DkNIzo?t=2880)

**Ce qu'il fait** : le moteur à deux oscillateurs analogiques est ce qu'il
préfère sur la machine. C'est un moteur de tambour devenu synthé : son
paramètre de bend fait plonger le pitch et tire vite vers le kick. Il
enregistre une ligne en direct sur 4 mesures, baisse la note, et souligne
qu'il n'a utilisé aucun modulateur.

**Sa règle** : jamais plus de trois sources de son à la fois.

**Sur la DT2 + plug-in** : approchée. Il affirme qu'aucun moteur numérique
ne rend ce grain ; à juger à l'oreille, pas à promettre.

1. Deux oscillateurs désaccordés ou à l'intervalle, drive sur VAL6.
2. Le bend : une enveloppe du plug-in vers le pitch des deux oscillateurs,
   decay court ; profondeur sur VAL5. À zéro c'est un synthé, poussé c'est
   une percussion.
3. Ligne en LIVE REC sur la track MIDI, PAGE SETUP en PER TRACK
   ([[../../fiches/2-patterns/01-enregistrement-quantize]]).

Ce patch empiète sur le grave : il prend la place de la basse (track 9) ou
reste au-dessus du sub, [[../../../doctrine]] §9.

### 6. Arpège par enveloppe au pas (Chip), travail par page

**Séquence** : [53:00](https://youtu.be/JjrG6DkNIzo?t=3180) → 1:01:00 ·
l'idée du LFO à [54:30](https://youtu.be/JjrG6DkNIzo?t=3270), la copie de
page à [57:00](https://youtu.be/JjrG6DkNIzo?t=3420), le tempo baissé à
[1:00:00](https://youtu.be/JjrG6DkNIzo?t=3600)

**Ce qu'il fait** : le moteur Chip parcourt très vite les notes d'un
accord, façon chiptune. Il pose un trig à chaque double croche et fait
jouer à un LFO de forme exponentielle, relancé à chaque trig, le rôle
d'une enveloppe par note : le défilement devient un arpège net. Il copie
la page, change une note par page pour faire une progression, puis passe
de 135 à 90 BPM pour l'écouter autrement.

**À refaire** (méthode d'écriture, valable partout) :

1. Écrire une page, la copier, allonger le pattern, coller.
2. Boucler une seule page pour la travailler sans réécouter tout le
   pattern.
3. Ne changer qu'une note par page.

**Sur la DT2 + plug-in** : autrement, et plus directement.

1. L'enveloppe par note existe déjà : l'enveloppe d'ampli du plug-in,
   attaque nulle, decay court sur VAL4. Aucun LFO à dépenser.
2. L'arpège s'écrit sur la track MIDI : 16 trigs, notes p-lockées qui
   parcourent l'accord (0, +3, +7, +10), `LEN` court. Plus vite que la
   double croche : `SPEED` de la track à 2X, 32 pas par mesure.
3. Serum 2 a un arpégiateur intégré : un trig long avec `NOT2`-`NOT4`
   suffit alors (à vérifier dans la démo). Vital n'en a pas.
4. Copie de page : `[PAGE] + [RECORD]` puis `[PAGE] + [STOP]`
   ([[../../fiches/1-cadre/03-copier-coller]]). Boucle de page : en GRID
   RECORDING, tenir `[PAGE]` et presser `[TRIG 9-16]` pour choisir les
   pages jouées ; `[PAGE] + [NO]` pour revenir (manuel §10.2.2).

### 7. Polymètre vrai, timbre verrouillé

**Séquence** : [1:05:30](https://youtu.be/JjrG6DkNIzo?t=3930) → 1:12:30 ·
l'explication à [1:06:30](https://youtu.be/JjrG6DkNIzo?t=3990), les
p-locks à [1:08:30](https://youtu.be/JjrG6DkNIzo?t=4110)

**Ce qu'il fait** : c'est la recette centrale. Sur un moteur de tom, il
retire le balayage de pitch : reste un son de synthé inharmonique. Il
donne à la track 7 pas et met la longueur maître du pattern sur l'infini,
puis verrouille le timbre sur chaque trig, sans toucher aux notes. Un
kick droit par-dessus, à 140 BPM.

**Pourquoi l'infini** : avec une longueur maître fixe, le cycle de 7 est
coupé au retour du pattern. Sur 64 pas : 9 × 7 = 63, il reste 64 − 63 =
1 pas, puis tout repart. Cela sonne polymétrique sans l'être.

**À refaire** :

1. Longueur de la track = 7, longueur maître = INF.
2. Quelques trigs sur les 7 pas, enveloppe d'ampli en AHD très courte.
3. Tenir chaque trig et tourner un paramètre de timbre, pas la note.
4. Kick droit sur une autre track.

**Sa règle** : en techno improvisée, on joue le timbre et le rythme, pas
les notes. Et un motif polymétrique se pose contre un motif droit.

**Sur la DT2 + plug-in** : telle quelle, c'est le séquenceur qui fait
tout.

1. `[FUNC] + [PAGE]`, `[FUNC] + [YES]` pour passer en PER TRACK. Colonne
   TRACK : `LENGTH` = 7. Colonne PATTERN : `RESET` = INF.
2. Régler aussi `CHANGE` (64 ou 128) : sans lui, avec `RESET` = INF, le
   pattern suivant n'arrive jamais (manuel §10.7.2).
3. Patch de la section 3, decay sur VAL4 très court. Sur chaque trig,
   p-locker VAL3 (quantité de FM) et VAL1 (coupure) ; la note reste la
   même.
4. Kick en track 1, droit.

**Chez nous** : [[../../fiches/2-patterns/07-polymetrie]] cale `RESET`
sur la phrase (64 ou 128 pas) pour que les bascules de mutes tombent
juste. Cette règle reste la règle. 7 contre 16 se réaligne de lui-même
tous les 7 × 16 = 112 pas, soit 7 mesures ; avec `RESET` = 128 il est
coupé une fois par phrase (128 = 18 × 7 + 2). `RESET` = INF est à réserver
à un pattern de plateau, joué longtemps.

### 8. Polyrythme par retrig

**Séquence** : [1:12:30](https://youtu.be/JjrG6DkNIzo?t=4350) → 1:22:30 ·
le réglage à [1:13:30](https://youtu.be/JjrG6DkNIzo?t=4410), le second
trig à [1:14:30](https://youtu.be/JjrG6DkNIzo?t=4470)

**Ce qu'il fait** : sur une basse (Dual VCO filtré), un seul trig au pas 1,
retrig à 1/12 sur toute la mesure : douze coups réguliers contre les seize
pas, soit 3 contre 4. Il ajoute un second trig en fin de mesure, plus
court, une tierce mineure au-dessus, ou à une autre cadence (1/16). Posé
sur le polymètre de la section 7 et le kick droit, cela fait trois
couches rythmiques.

**À refaire** (Syntakt, ou track audio de la DT2) :

1. Un trig au pas 1. Menu de retrig : ON, cadence 1/12, longueur = la
   mesure entière, ou moins.
2. Baisser le niveau de la track.
3. Second trig sur les trois derniers pas : retrig plus court, note à +3
   demi-tons, ou cadence 1/16.
4. Si l'envoi de reverb ne suit pas les répétitions, poser une vraie note
   à cet endroit (remarque à
   [1:16:00](https://youtu.be/JjrG6DkNIzo?t=4560)).

**Sur la DT2 + plug-in** : pas de retrig sur une track MIDI. Trois
remplacements, du plus proche au plus sûr.

1. **La vitesse de track.** PER TRACK, `SPEED` = 3/4X, `LENGTH` = 12, un
   trig sur chaque pas. Un pas dure 1 / 0,75 = 1,333 double croche ; 12 ×
   1,333 = 16 doubles croches, une mesure : exactement les douze coups du
   retrig 1/12. Pour 1/24 : `SPEED` = 3/2X, `LENGTH` = 24 (24 / 1,5 = 16).
   Avantage sur le retrig : chaque coup a son trig, donc sa note et ses
   p-locks. La variante à la tierce mineure = p-lock de note sur les trois
   derniers pas.
2. **Le LFO qui hache.** Un trig long (`LEN` = une mesure) et un LFO en
   carré sur le niveau (VAL7), relancé par le trig. Douze cycles par
   mesure = un cycle de 16 / 12 = 1,333 pas. D'après la table du manuel
   (§11.11, cycle en pas = 2048 / (SPD × MULT)) : SPD 48, MULT 32 → 2048 /
   (48 × 32) = 2048 / 1536 = 1,333 pas. Même chose avec un LFO du plug-in
   synchronisé en triolets de croches, sans dépenser un LFO de la DT2.
3. **Le sample.** Enregistrer une note du plug-in (`[SAMPLING]` `SRC` =
   USB), la poser sur une track audio : le retrig, son fondu de vélocité,
   les effets et le compresseur de la DT2 reviennent
   ([[../../fiches/2-patterns/04-microtiming-retrigs]]). C'est aussi la
   seule forme jouable sans le Mac.

Deux cadences dans la même mesure (1/12 puis 1/16) : deux tracks MIDI sur
le même canal, l'une à 3/4X, l'autre à 1X. En cas de conflit de
paramètres, la track de plus petit numéro l'emporte (manuel §5.3.2).

### 9. Retrig en crescendo

**Séquence** : [1:23:30](https://youtu.be/JjrG6DkNIzo?t=5010) → 1:27:30 ·
sur les hats à [1:25:30](https://youtu.be/JjrG6DkNIzo?t=5130)

**Ce qu'il fait** : un retrig court en fin de phrase dont la vélocité part
de zéro et monte. Sur la basse d'abord, puis sur un charley, sur trois pas,
où l'effet s'entend le mieux.

**À refaire** :

1. Un trig trois pas avant la fin, retrig ON, longueur = ces trois pas.
2. Régler le fondu de vélocité pour qu'il monte depuis zéro.

**À lire à l'image** : ses valeurs. La transcription dit « monter la
vélocité, puis la descendre à fond » sans nommer le paramètre. Sur la
DT2 c'est `VFAD` de la page de retrig (manuel §11.3) : 64 = fondu
d'entrée complet, de zéro à la pleine vélocité sur la longueur réglée ;
32 = de zéro à la moitié ; −64 = fondu de sortie complet. Le résultat
dépend aussi de `VEL` en TRIG PAGE 1.

**Sur la DT2 + plug-in** :

- Hats et percussions sont des samples sur des tracks audio (6, 7, 8,
  [[../../../doctrine]] §1) : **tel quel**, retrig ON, `VFAD` = 64,
  longueur de trois pas ; voir
  [[../../fiches/2-patterns/04-microtiming-retrigs]].
- Sur une track MIDI : quatre trigs avec `VEL` p-lockée en montée (30, 60,
  90, 120), `SPEED` à 2X si le roulement doit être plus serré. Le plug-in
  doit router la vélocité vers le niveau.

### 10. Pompage sans compresseur

**Séquence** : [1:47:30](https://youtu.be/JjrG6DkNIzo?t=6450) → 1:51:30 ·
le routing à [1:48:30](https://youtu.be/JjrG6DkNIzo?t=6510)

**Ce qu'il fait** : il ajoute un Swarm sombre puis imite un sidechain. Il
envoie la track 4 et la basse (track 3) dans la track d'effets
analogiques, coupe l'overdrive qui y est actif par défaut, et raccourcit
la durée à une double croche.

**Limite** : passage presque muet. Il annonce « deux façons » et n'en
décrit qu'une, à moitié. Le réglage est à lire à l'image.

**Sur la DT2 + plug-in** : autrement. Le son du plug-in ne passe pas par
le compresseur de la DT2 ([[../../fiches/5-midi/05-midi-vst]]).

1. **Depuis la DT2** : LFO de la track MIDI vers VAL7 (niveau) ou VAL1
   (coupure), forme en rampe, mode relancé, un cycle par temps : SPD 16,
   MULT 32 → 2048 / (16 × 32) = 2048 / 512 = 4 pas. La profondeur règle
   le creux.
2. **Dans Live** : Compressor sur la piste du plug-in, sidechain pris sur
   la piste Overbridge du kick
   ([[../4-sounddesign/01-maison-sounddesign-grave-live]]).
3. **Dans le plug-in** : un LFO synchronisé à la noire sur le niveau.

La forme 1 suit les mutes et les p-locks de la DT2 ; la forme 2 suit le
vrai kick. Voir [[05-ezbot-workflow-semi-improv]] section 8, le pompage
comme effet de jeu.

### 11. Polyphonie par tracks liées

**Séquence** : [1:57:30](https://youtu.be/JjrG6DkNIzo?t=7050) → 2:09:30 ·
premier accord à [1:59:30](https://youtu.be/JjrG6DkNIzo?t=7170), version
numérique à [2:04:30](https://youtu.be/JjrG6DkNIzo?t=7470), deux accords
à [2:07:00](https://youtu.be/JjrG6DkNIzo?t=7620)

**Ce qu'il fait** : dans les relations de tracks, une track en déclenche
deux autres. Trois Dual VCO accordés différemment à l'oscillateur donnent
un accord sur un seul trig ; CTRL-ALL ouvre les trois filtres ensemble. Il
refait la chose avec quatre Swarm copiés-collés, y applique le retrig,
écrit deux accords en verrouillant le décalage d'oscillateur d'une track
liée, écarte chaque track dans la stéréo et passe le tout dans la track
d'effets. Il dit n'y avoir jamais pensé avant ce live.

**Sur la DT2 + plug-in** : native, c'est le cas où le montage fait mieux
que la Syntakt.

1. Un accord par trig : `NOT2`-`NOT4`, p-lockés par trig pour changer
   d'accord (section 1).
2. Sa variante exacte, un accord parallèle sur une seule note : accorder
   les oscillateurs du plug-in entre eux (oscillateur 2 à +3, oscillateur
   3 à +7). Une note jouée = une triade mineure, qui se déplace en bloc.
3. Couches : les trois oscillateurs d'une instance, chacun avec son
   panoramique (à vérifier dans le plug-in), ou deux pistes Live sur le
   même canal MIDI.
4. CTRL-ALL n'existe pas sur les tracks MIDI : une macro du plug-in qui
   tient les deux filtres, sur VAL1.
5. Le retrig sur l'accord : remplacements de la section 8.

## Antisèche

| Besoin | Sur la DT2 + plug-in | Section |
|---|---|---|
| Accord mineur 7 | `NOT2` +3, `NOT3` +7, `NOT4` +10 | 1 |
| Renversement | changer la note de base et les décalages (+4, +7, +9) | 1 |
| Vibrato sur certaines notes | `MW` p-lockée, molette → vibrato dans le plug-in | 2 |
| Timbre inharmonique | FM entre deux sinus, modulateur à +6 demi-tons (rapport 1,414) | 3 |
| Carré plein | largeur d'impulsion modulée, LFO relancé par la note | 4 |
| Synthé qui devient percussion | enveloppe de pitch, profondeur sur VAL5 | 5 |
| Arpège | notes p-lockées sur 16 trigs, `SPEED` 2X pour 32 pas | 6 |
| Travailler une mesure | `[PAGE]` + `[TRIG 9-16]`, retour par `[PAGE] + [NO]` | 6 |
| Polymètre qui ne se recale pas | PER TRACK, `LENGTH` 7, `RESET` INF, `CHANGE` réglé | 7 |
| Mélodie sans notes | p-lock de VAL3 et VAL1 par trig | 7 |
| 12 coups par mesure | `SPEED` 3/4X, `LENGTH` 12 | 8 |
| 24 coups par mesure | `SPEED` 3/2X, `LENGTH` 24 | 8 |
| Hacher une note tenue | LFO carré sur VAL7, SPD 48 × MULT 32 | 8 |
| Roulement qui monte | audio : retrig, `VFAD` = 64 ; MIDI : `VEL` p-lockée en montée | 9 |
| Pompage | LFO rampe sur VAL7, SPD 16 × MULT 32 (4 pas) | 10 |
| Ouvrir tous les filtres | une macro du plug-in, pas CTRL-ALL | 11 |

## Passages écartés

- 0:00 → 12:00 : place de la Syntakt dans la gamme Elektron, avis d'achat.
- 19:00 → 22:30 : tour des moteurs de batterie numériques, sans geste.
- 29:30 → 34:30 : le séquenceur comme instrument, pour qui est la machine.
- 38:30 → 44:30 : critique des tracks de modificateurs.
- 49:30 → 53:00 : annonce des relations de tracks (reprise en section 11),
  moteur Raw.
- 1:01:00 → 1:05:30 : le concept de machine, sa disposition A / B sur DT2
  et Digitone II (détaillée dans [[05-ezbot-workflow-semi-improv]]
  section 5).
- 1:27:30 → 1:47:30 : vingt minutes jouées presque sans un mot (accord
  ajouté, kick changé). Non dépouillable sans l'image ; c'est ici que
  tombe 1:43:51.
- 1:51:30 → 1:57:30 : bilan, questions du chat (les tracks MIDI de la
  Syntakt envoient 4 notes, comme celles de la DT2).
- 2:09:30 → 2:29:30 : second morceau, joué sans commentaire.
- 2:29:30 → fin : conclusion.

## À essayer (15 min)

1. Monter la chaîne : track 10 en MIDI, Vital dans Live, sinus modulé en
   FM, VAL1 sur la coupure, VAL3 sur la quantité de FM, VAL4 sur le decay.
   Vérifier qu'un p-lock de VAL3 s'entend. (5 min)
2. Section 7 : track 10 à 7 pas, `RESET` = INF, `CHANGE` = 64, quatre
   trigs, VAL3 et VAL1 différents sur chacun, kick droit en track 1.
   Écouter 7 mesures : le motif doit retomber sur le 1 à la huitième
   (7 × 16 = 112 pas). (5 min)
3. Section 8 : track 9 en MIDI sur un second canal, `SPEED` = 3/4X,
   `LENGTH` = 12, douze trigs sur une note grave, les trois derniers à +3
   demi-tons. Écouter le 3 contre 4 avec le kick. (5 min)
