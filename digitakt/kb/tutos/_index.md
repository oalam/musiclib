---
tags: [digitakt, kb, tutos, index]
updated: 2026-12-04
---

# KB tutos — sessions vidéo décortiquées

Six sortes de fiches. Le lot 1 tire ses fiches de **sessions complètes**
(une production ou un live, du pattern vide au pattern plein), vidéo
rédigée depuis la transcription et les chapitres YouTube, ou fil écrit
quand l'auteur y déroule toute sa session. Le lot 2
tire les siennes d'un **fil de forum** (Elektronauts, *Digitakt II Tips &
Tricks*), une fiche par famille d'astuces, chaque astuce déroulée pas à pas.
Le lot 3 consigne des **recettes maison** : une idée venue en travaillant,
raisonnée contre le manuel et la doctrine, écrite au format du lot 2 et à
vérifier à la machine. Le lot 4 rassemble le **sound design
préparatoire** : ce qui se fabrique sur le Mac avant la machine (Reaper,
Vital, Kick 3, Trash Lite), un hub et six chapitres au format du lot 3.
Le lot 5 est la **préparation kick** : un kick de base fixe et une couche
d'automation de 4 mesures, avec un tuto transverse sur l'automation de
Live. Le lot 6 consolide des **formats longs** (live stream ou tuto de
une à deux heures) : la vidéo est redécoupée en sections depuis sa
transcription, chaque section réduite aux commandes à refaire et liée à sa
séquence vidéo.
Chaque *trick* est noté avec la track, l'instrument,
les pas et un lien vers le chapitre où il est montré, puis mis en regard de la
grille de [[../../doctrine]] (§1) et des fiches machine de [[../_index]].

Les fiches machine disent *comment* faire un geste ; les KT de
[[../theorie/_index]] disent *pourquoi* ; une fiche tuto montre *un auteur
qui enchaîne les gestes* sur un morceau réel, avec ses choix et ses
hésitations.

## Rangement

Un dossier par lot, et dans chaque dossier un préfixe à deux chiffres
(réorganisation du 2026-12-01) :

| Dossier | Lot | Ordre du préfixe |
|---|---|---|
| `1-sessions/` | 1 | création |
| `2-elektronauts/` | 2 | champ `ordre` (les douze fiches datent du même jour) |
| `3-recettes-maison/` | 3 | création |
| `4-sounddesign/` | 4 | champ `ordre`, celui des chapitres (arbitrage Tom) |
| `5-prepa-kick/` | 5 | création |
| `6-formats-longs/` | 6 | création |

Une nouvelle fiche prend le numéro suivant de son dossier. Le préfixe fait
partie du nom : les liens s'écrivent `[[04-maison-grave-kick]]`. Depuis une
fiche, la doctrine est à `[[../../../doctrine]]`, une fiche machine à
`[[../../fiches/3-sons-transitions/05-lfo]]` (ou `[[05-lfo]]`, nom court), cet index à `[[../_index]]`. Le sommaire du front
(`scripts/kb.py`) garde ces dossiers dans le groupe `tutos`.

## Format d'une fiche

Frontmatter : `tags: [digitakt, kb, tutos]`, `theme`, `lot`, `ordre`,
`source` (URL), `auteur`, `modele` (DT1 / DT2), `duree`, `publie`,
`statut` (`draft` → `vérifié` une fois les tricks rejoués sur la machine).
Sections, dans cet ordre :

1. **En une phrase**
2. **Cadre** : contraintes de la session, matériel, packs
3. **Layout de l'auteur** : tableau track → instrument, en regard de la doctrine
4. **Tricks** : un bloc par trick, avec *Track / instrument / pas*, *Geste*,
   *Pourquoi*, *Chapitre* (lien horodaté) et renvoi à la fiche machine
5. **Chronologie** : les chapitres YouTube avec le lien direct
6. **Ce qu'il laisse en suspens**
7. **À essayer (5 min)**

### Fiche famille d'astuces (lot 2)

Frontmatter : `tags: [digitakt, kb, tutos]`, `theme`, `lot: 2`, `ordre`,
`source` (URL du fil), `auteur` (la communauté), `modele`, `os`, `statut`.
Sections : **En une phrase**, **Sur notre grille** (où la famille se pose
sur la doctrine §1), **Astuces** (un bloc par astuce : *Source* avec le ou
les posts `#n` liés, *Résultat*, *Pas à pas* numéroté, *Attention* si
besoin, *Chez nous*), **Liens**. Le panorama du fil, le vocabulaire, les
pièges et les exercices d'ensemble sont dans [[01-elektronauts-panorama]].

### Fiche recette maison (lot 3)

Même frontmatter et mêmes sections que le lot 2, avec `source` = la date de
l'échange et `auteur` = qui a eu l'idée. Une section **Le piège physique,
avant de câbler** peut précéder les recettes quand l'idée de départ bute sur
le fonctionnement de la machine (envoi partagé, lock trig qui ne déclenche
rien). Statut `draft` tant que la recette n'a pas été rejouée.

### Fiche sound design préparatoire (lot 4)

Même frontmatter que le lot 3, `lot: 4`, `ordre` = numéro de chapitre (0
pour le hub) et `parent` = le hub. Les chapitres gardent la numérotation
de section du tuto entier ; un renvoi « §n » vers un autre chapitre est
précédé du lien de sa fiche.

### Fiche format long consolidé (lot 6)

Frontmatter du lot 1, avec `lot: 6` et `transcription` (automatique ou
manuelle, langue). La fiche suit l'ordre de la vidéo, section par section,
au lieu de lister des tricks isolés. Sections, dans cet ordre :

1. **En une phrase**, puis la source et les limites de la transcription
   (précision des horodatages, valeurs entendues, plages non commentées)
2. **Cadre** : machine, type de contenu, ce qui est hors sujet pour nous
3. **Plan de la vidéo** : tableau, une ligne par section consolidée
   (*Section*, *Début* en lien horodaté, *Durée*, *Ce qu'on en tire*), et
   la somme des durées en regard de la durée totale
4. **Sections** : un bloc par section, toujours bâti pareil. *Séquence*
   (lien du début, heure de fin, liens vers les moments clés), *Ce qu'il
   fait* (trois à cinq lignes, digressions retirées), *À refaire* (liste
   numérotée des commandes : touches, page, paramètre = valeur, track et
   pas), *À lire à l'image* quand le geste n'est pas commenté, *Chez nous*
   (renvoi aux fiches machine et à la doctrine ; pour une vidéo sur une
   autre machine, la rubrique s'appelle *Sur la DT2* et dit si le geste se
   transpose ; quand la cible est une track MIDI vers un synthé logiciel,
   elle s'appelle *Sur la DT2 + plug-in*, le montage et la table des CC
   sont posés une fois avant le plan, et le plan gagne une colonne
   *Transposition*)
5. **Antisèche** : toutes les commandes regroupées par thème, sans le récit
6. **Passages écartés** : les plages sautées, avec leurs horodatages
7. **À essayer (15 min)**

Une valeur douteuse dans la transcription est marquée « (à l'oreille) » ;
rien n'est complété de mémoire.

Pour une vidéo de recettes (une suite de patches ou de sons), une section
par recette ; un chapitre **Les familles**, avant les sections, pose les
montages communs pour ne pas les répéter, et la colonne *Ce qu'on en tire*
du plan devient *Famille*.

## Lot 1 — Sessions complètes

| # | Fiche | Auteur | Modèle | Statut |
|---|---|---|---|---|
| 1 | [[01-synthackers-techno-session]] | Synthackers (James Orvis) | DT2 | draft |
| 2 | [[02-synthackers-techno-acid]] | Synthackers (James Orvis) | DT2 | draft |
| 3 | [[03-elektronauts-un-pattern-six-sections]] | Olaf Wolkenhauer (Elektronauts, fil écrit) | DT1 | draft |

## Lot 2 — Astuces Elektronauts (fil Digitakt II)

Source : <https://www.elektronauts.com/t/digitakt-ii-tips-tricks/212556>
(564 posts, lu le 2026-10-22). Rangé ici le 2026-10-23, auparavant KT22 dans
[[../theorie/_index]].

| # | Fiche | Famille | Astuces | Statut |
|---|---|---|---|---|
| 0 | [[01-elektronauts-panorama]] | panorama, vocabulaire, pièges, exercices | — | draft |
| 1 | [[02-elektronauts-presets-pool]] | presets et preset pool | 5 | draft |
| 2 | [[03-elektronauts-seconde-sequence]] | seconde séquence cachée dans chaque pattern | 6 | draft |
| 3 | [[04-elektronauts-ctrl-all]] | CTRL-ALL comme geste de fill | 3 | draft |
| 4 | [[05-elektronauts-resampling]] | resampling stéréo et fondu | 4 | draft (astuce 2 vérifiée 2026-10-24) |
| 5 | [[06-elektronauts-velocite-macros]] | vélocité, sound macros, key tracking | 4 | draft |
| 6 | [[07-elektronauts-compresseur]] | compresseur, sidechain, saturation | 5 | draft |
| 7 | [[08-elektronauts-projet-modele]] | projet modèle, kits, banques | 6 | draft |
| 8 | [[09-elektronauts-grid-wavetables]] | Grid, wavetables, LFO aléatoire | 7 | draft |
| 9 | [[10-elektronauts-comb-delay]] | comb filter et delay accordé | 3 | draft |
| 10 | [[11-elektronauts-transitions]] | transitions entre patterns | 4 | draft |
| 11 | [[12-elektronauts-raccourcis]] | raccourcis d'écran et réglages | 12 | draft |

## Lot 3 — Recettes maison

| # | Fiche | Idée | Recettes | Statut |
|---|---|---|---|---|
| 1 | [[01-maison-rumble-dans-le-kick]] | rumble dans la queue sèche du kick (track 1), sans resample | 4 | draft |
| 2 | [[02-maison-progression-par-phrases]] | pattern main écrit pour 4 tours, partition de mutes sur 3 cycles, changement de pattern à une seule différence | 3 | draft |
| 3 | [[03-maison-groove-tribe-battement]] | groove tribe à 143 démonté : kick glissant qui tient le sub (kick-sub), stab à la tierce mineure en contretemps, charley accentué, battement à ~12 Hz entre les deux queues ; sons isolés et vérification Reaper | 6 | draft |
| 4 | [[04-maison-rolling-bass-relais-kick]] | rolling bass à l'unisson du kick à 164 (sample de *Kivaat*, ChôKô et Captain Pastek) : kick sur G1 éteint à 200 ms, basse sur la même note, relais par SideKick et phase calée dans Sonic LINK, trois petits coups par ShaperBox ou dans Vital | 5 | draft (rien d'essayé) |

L'ex-recette maison 3 (le grave fabriqué sur le Mac) est devenue le lot 4 ;
le numéro 3 est repris le 2026-11-02 par le groove tribe à 143 BPM, tiré
d'une analyse rangée dans [[../../../refs/Groove tribe 143 BPM — analyse et recette Reaper DT2]].

## Lot 4 — Sound design préparatoire

Le grave fabriqué sur le Mac avant la machine (Ableton Live 12 Intro,
Overbridge, Vital, Drumsynth, Kick 3, Trash Lite, SPAN, Acid V) et envoyé
sur les tracks 1, 2 et 9, en direct par `SRC` = USB ou en fichier par
Transfer. Ex-recette maison 3, découpée le 2026-10-31 en un hub et six
chapitres parce que la fiche unique dépassait 800 lignes ; le 2026-11-04
le DAW passe de Reaper à Live et le projet modèle devient aussi le pont
Overbridge avec la DT2 : hub réécrit, chapitre 3 (kick) transposé avec une recette
Vital multi-couche, les cinq autres chapitres encore rédigés pour Reaper,
à transposer un par un.

| Ch. | Fiche | Contenu | Statut |
|---|---|---|---|
| 0-1, 8-9 | [[01-maison-sounddesign-grave-live]] | hub : arbitrages, stack Live 12 Intro (16 pistes), équivalences Reaper → Live, notions Live, glossaire Live → Digitakt, projet modèle et pont Overbridge (§1.3), pièges, exercices, ressources | draft (Live) |
| 2 | [[02-maison-grave-projet-live]] | projet Live modèle, transposition en cours : §2.4 saturation par bandes (rack « Trash 3 bandes », EQ Three dans trois chaînes, Trash sur BODY seul, coupures tenues par macros) | draft (Live, partiel) |
| 2 | [[03-maison-grave-projet-reaper]] | projet Reaper modèle : construction clic par clic, pistes, durées au tempo, sidechain par canaux 3/4, saturation par bandes, mesure SPAN ; fait foi pour §2.0-2.3 et §2.5 jusqu'à la fin de la transposition | draft |
| 3 | [[04-maison-grave-kick]] | kick dans Live : Drumsynth, Kick 3 par couches, Vital multi-couche (un oscillateur par couche), chaîne de sortie en devices natifs | draft (Live) |
| 4 | [[05-maison-grave-rumble]] | rumble : reverb saturée duckée par le kick, deux départs de passe-haut, rendu boucle ou un coup | draft |
| 5 | [[06-maison-grave-kickbass]] | kickbass : Vital saturé ou sinus, Kick 3, limite de tempo vers le kick-sub | draft |
| 6 | [[07-maison-grave-basse]] | basse en contretemps (one-shot par note), trois couches, ligne Acid V | draft |
| 7 | [[08-maison-grave-rendu-dt2]] | rendu 48 kHz mono et transfert ; chaîne de seize kicks choisis à la vélocité (Grid 16, essayée à la machine le 2026-10-31) | draft |
| 8 | [[09-maison-premaster-samples]] | pré-mastering d'un sample avant la DT2, toutes familles : début et fin, EQ correctif (Pro-Q 4), mono, son sur la ligne inclinée à 4,5 dB/oct, crête à -6 dBFS, rendu 48 kHz ; règle dans [[../../doctrine-samples]] | draft (Live) |
| 9 | [[10-maison-etalonnage-presets-overbridge]] | étalonner un preset synthé (tracks 9 et 10) par Overbridge : compensation de +4 dB sur OB Master, même ligne (-26 dB) et même plafond (-6 dBFS) que les samples | draft (machine) |
| 10 | [[11-maison-veille-clippers-limiters]] | veille clippers et limiters (natifs Intro, gratuits, payants, à coder) : le clipper comme outil de timbre sur kick et rumble, le limiter hors du rendu | draft (rien d'écouté) |
| 11 | [[12-maison-veille-kicks-recettes]] | veille recettes de kicks (techno, hard techno, hardtek, frenchcore, hardstyle, puis tribe / mental / acidcore depuis des transcriptions de vidéos) : couches, transitoires, distorsion par étages, mouvement et ghost notes ; réservoir, pas doctrine | draft (rien d'essayé) |

## Lot 5 — Préparation kick

Un kick de base en one-shot sur la track 1 et une couche de 4 mesures,
automatisée dans Live, sur la track 2 (forme arbitrée par Tom le
2026-12-01, exemple à 160 BPM). Recettes tirées de la veille
[[12-maison-veille-kicks-recettes]]. Même frontmatter que le lot 4, `lot: 5`.

| Ordre | Fiche | Contenu | Statut |
|---|---|---|---|
| 0 | [[01-maison-prepa-kick]] | hub : set « prepa-kick », quatre kicks de base (tribe rond, hard techno, hardtek, mental), huit couches de 4 mesures pas à pas (médium distordu, larsen, contre-rythme, ghosts, kick inversé, basse qui rebondit, timbre qui tourne, rumble), rendu et pose sur la DT2 | draft (rien d'essayé) |
| 1 | [[02-maison-automation-live]] | tuto transverse : l'automation dans Live 12 Intro (afficher, dessiner, marches et formes, enregistrer un geste, plug-ins, macros de rack, boucler, rendre, pièges, huit exercices) | draft (à vérifier dans Live) |

## Lot 6 — Formats longs consolidés

Vidéos longues redécoupées en sections depuis la transcription : commandes
à refaire, lien vers la séquence de chaque section, antisèche (forme
arbitrée par Tom le 2026-12-02).

| # | Fiche | Auteur | Modèle | Durée | Sections | Statut |
|---|---|---|---|---|---|---|
| 1 | [[01-ezbot-ambient-dt2]] | EZBot (Matthew) | DT2 | 1:55:08 | 15 | draft (rien d'essayé) |
| 2 | [[02-ezbot-hard-techno-dt2]] | EZBot (Matthew) | DT2 + Digitone II | 1:32:24 | 14 | draft (rien d'essayé) |
| 3 | [[03-ezbot-techno-dt2-seul]] | EZBot (Matthew) | DT2 | 2:13:03 | 12 | draft (rien d'essayé) |
| 4 | [[04-ezbot-dt2-synthe-patches]] | EZBot (Matthew) | DT2 | 2:14:12 | 16 | draft (rien d'essayé) |
| 5 | [[05-ezbot-workflow-semi-improv]] | EZBot (Matthew) | DT2 + Digitone II | 1:50:43 | 12 | draft (rien d'essayé) |
| 6 | [[06-ezbot-dncrystal-dt2-seule]] | EZBot et DNcrystal | DT2 | 1:51:46 | 11 | draft (rien d'essayé) |
| 7 | [[07-ezbot-syntakt-techno-vers-plugins]] | EZBot (Matthew) | Syntakt, transposé DT2 + Serum 2 / Vital | 2:35:13 | 11 | draft (rien d'essayé) |
