---
tags: [digitakt, kb, tutos, sounddesign, live, automation]
theme: Tuto transverse - l'automation dans Ableton Live 12 Intro, de la première courbe dessinée à la couche de 4 mesures rendue pour la DT2
lot: 5
ordre: 1
source: "demande du 2026-12-01 (Tom : pas encore à l'aise avec l'automation de Live)"
auteur: Tom (besoin), rédaction de mémoire du manuel de Live, à vérifier dans Live
modele: DT2
stack: [Ableton Live 12 Intro, Vital, Kick 3, Serum 2 (démo), Pro-Q 4, Saturator, Utility]
parent: 01-maison-prepa-kick
statut: draft
updated: 2026-12-01
---

# L'automation dans Live, de zéro à la couche rendue

**En une phrase** : une automation est une courbe posée sous une piste
qui tourne un bouton à ta place ; on la dessine à la souris ou on
l'enregistre en bougeant le bouton pendant la lecture, et elle est prise
dans le rendu comme n'importe quel son.

Fiche transverse du lot 5 ([[01-maison-prepa-kick]]). Raccourcis macOS et
noms de menus écrits de mémoire : *à vérifier dans Live à la première
séance*, comme le reste du lot 4. Les notions de base (Arrangement, clip,
device, rack) sont dans le hub [[01-maison-sounddesign-grave-live]] §1.1.

## 0. L'exemple qui sert tout du long

Un set à **160 BPM**, une piste MIDI **KICK** avec un kick sur chaque
temps, une boucle de **4 mesures**, un **Saturator** après l'instrument.
On automatise le **Drive** du Saturator pour qu'il monte sur 4 mesures.

Durées utiles : un temps = 60 000 / 160 = 375 ms ; une mesure =
4 x 375 = 1 500 ms ; 4 mesures = 4 x 1 500 = 6 000 ms, soit 6 s ; une
double croche = 375 / 4 = 93,75 ms.

Mise en place (deux minutes) :

1. Tempo à 160, vue **Arrangement** (Tab).
2. Sur KICK, sélectionner la mesure 1, Cmd+Shift+M, quatre noires.
3. Sélectionner le clip, Cmd+D trois fois : quatre clips, mesures 1 à 4.
4. Sélectionner les 4 mesures dans la règle, Cmd+L, bouton Loop allumé.
5. Un Saturator après l'instrument.

## 1. Ce qu'il faut savoir avant de toucher

| Idée | Conséquence |
|---|---|
| L'automation appartient à la **piste**, pas au clip (en Arrangement) | elle court sur les 4 mesures même si le clip MIDI ne dure qu'une mesure répétée : c'est exactement ce qu'on veut, un motif fixe et un son qui bouge |
| **Un paramètre = une courbe** (une « enveloppe ») | chaque bouton automatisé a sa propre ligne ; on en affiche une à la fois par voie, autant de voies qu'on veut |
| Un bouton automatisé porte un **point rouge** | on voit d'un coup d'oeil ce qui bouge tout seul |
| Toucher à la main un bouton automatisé **suspend** sa courbe | le point devient gris, la courbe grise, et le bouton **Re-Enable Automation** de la barre de transport s'allume : un clic dessus rend la main à la courbe |
| L'automation est **rendue** | Freeze, Flatten et Export l'incluent ; ce qui est entendu est ce qui est écrit |
| Sans courbe, un bouton garde sa valeur ; avec, **la valeur au repos n'existe plus** | pour régler « le niveau de base » d'un paramètre automatisé, on déplace toute la courbe, on ne tourne plus le bouton |

En regard de la DT2 :

| Live | Digitakt II | Différence |
|---|---|---|
| courbe continue sur la piste | p-locks pas à pas | la courbe glisse entre deux points ; un p-lock saute au pas |
| forme de LFO dessinée sur une sélection | LFO de la track | la forme de Live est figée dans le temps, celle de la DT2 tourne librement |
| enregistrement d'un geste en lecture | LIVE REC avec un encodeur tourné | même geste ; Live garde la courbe entière, la DT2 un p-lock par pas |
| macro de rack automatisée | CTRL-ALL, sound macro | une courbe qui tourne plusieurs boutons |

## 2. Afficher les courbes

1. Touche **A** : bascule le **mode Automation** de l'Arrangement. Allumé,
   les pistes montrent leurs courbes ; éteint, elles montrent les fondus
   des clips. C'est la cause numéro un du « je ne vois pas ma courbe ».
2. Agrandir la piste (flèche de dépliage à gauche de son nom, ou tirer le
   bas de l'en-tête).
3. Dans l'en-tête de la piste, deux menus superposés : celui du haut
   choisit le **device** (Mixer, Saturator, l'instrument), celui du bas le
   **paramètre** (Drive).
4. Le plus rapide : **cliquer sur le bouton lui-même** dans le device, la
   voie de la piste bascule sur sa courbe.
5. Le petit **+** à côté des menus ouvre une **voie supplémentaire** sous
   la piste, pour voir deux courbes ensemble (Drive et Dry/Wet) ; le
   **-** la referme sans rien effacer.

Une courbe jamais touchée est une ligne **pointillée** à la valeur du
bouton ; dès le premier point elle devient pleine.

## 3. Dessiner à la souris, point par point

| Geste | Effet |
|---|---|
| clic sur la ligne | crée un **point** (breakpoint) |
| glisser un point | le déplace ; il s'aimante à la grille |
| Cmd pendant le glissement | désactive l'aimantation |
| Shift pendant le glissement | réglage fin de la valeur |
| clic sur un point | le supprime |
| glisser un **segment** (entre deux points) | monte ou descend les deux points ensemble |
| **Alt en glissant un segment** | le **courbe** (concave ou convexe) ; double-clic avec Alt le redresse |
| clic droit sur un point > Edit Value | saisir la valeur au clavier |
| sélection temporelle, puis glisser la courbe dans la sélection | monte ou descend **toute la portion** : c'est le « bouton de niveau » d'une courbe |
| sélection temporelle, Suppr | efface les points de la portion |
| clic droit sur la voie > Clear Envelope | efface toute la courbe du paramètre |

Premier exercice, la montée de Drive sur 4 mesures :

1. A allumé, clic sur le Drive du Saturator.
2. Un point au début de la mesure 1, tiré en bas (0 dB).
3. Un point à la fin de la mesure 4, tiré à 18 dB.
4. Lecture : le Drive monte en 6 s et retombe d'un coup au bouclage.
5. Alt sur le segment : courbe concave, la montée se fait surtout dans la
   dernière mesure.

## 4. Dessiner en marches et en formes

- **Mode Draw**, touche **B** : la souris devient un crayon qui pose des
  **marches** de la largeur de la grille. Grille à 1/16 : une valeur par
  pas, c'est le p-lock de la DT2. Grille à 1/4 : une valeur par kick.
  Cmd+1 et Cmd+2 resserrent et élargissent la grille, Cmd+4 coupe
  l'aimantation.
- **Formes** : sélectionner une durée dans la voie d'automation, clic
  droit : une palette de formes (sinus, triangle, dent de scie montante et
  descendante, carré, rampes, forme en enveloppe). La forme remplit la
  sélection. Une dent de scie par mesure sur le cutoff = un LFO
  synchronisé, écrit en dur.
- Une forme posée se **redimensionne** : sélectionner la portion, des
  poignées apparaissent sur les bords pour l'étirer, l'écraser ou
  l'incliner (*comportement à vérifier, apparu avec Live 11*).
- **Simplify Envelope** (clic droit sur une sélection) : réduit le nombre
  de points d'une courbe trop dense, utile après un enregistrement.

Deuxième exercice, une valeur par kick :

1. Grille à 1/4, touche B.
2. Sur le Dry/Wet du Saturator, dessiner 16 marches : 0 % partout, 60 %
   sur le temps 4 de chaque mesure, 100 % sur le dernier temps de la
   mesure 4.
3. Touche B pour sortir du crayon.

## 5. Enregistrer un geste

C'est la façon la plus musicale, et celle qu'il te faut pour « donner de
la vie » : tu joues le bouton, Live note.

1. Vérifier que **Automation Arm** est allumé dans la barre de transport
   (le bouton à côté de l'enregistrement, allumé par défaut).
2. Cliquer sur le bouton **Arrangement Record** (le rond de la barre de
   transport). **Aucune piste n'a besoin d'être armée** pour enregistrer
   de l'automation ; désarmer KICK évite même d'écraser le clip MIDI.
3. Pendant la lecture, tourner le Drive. Une courbe rouge s'écrit.
4. Espace pour arrêter. La courbe est là, modifiable point par point.

Ce qu'il faut savoir :

- **La boucle écrase** : en boucle de 4 mesures, le deuxième passage
  réécrit ce que tu touches et garde ce que tu ne touches pas. Faire un
  passage, arrêter, écouter.
- **Un geste par passage** : un bouton à la fois. Deuxième passage pour le
  deuxième bouton, la première courbe est relue pendant ce temps.
- **À la souris**, le geste est saccadé. Trois remèdes : enregistrer puis
  Simplify Envelope ; ralentir le tempo le temps du geste (l'automation
  suit la grille, pas les secondes) ; ou mapper un contrôleur.
- **Mapper un contrôleur** : Cmd+M (mode MIDI Map), clic sur le bouton de
  Live, tourner un potard du contrôleur, Cmd+M pour sortir. Le potard
  physique tourne maintenant le Drive, et le geste s'enregistre pareil.
- **Rater une prise** : Cmd+Z annule tout le passage.
- Après une prise, si tu retouches le bouton à la main, la courbe se met
  en veille (gris) : **Re-Enable Automation** pour la réveiller.

## 6. Automatiser un plug-in (Vital, Kick 3, Serum 2, Pro-Q 4)

Un plug-in tiers n'expose pas ses boutons à Live tant qu'on ne le lui
demande pas.

1. Sur le device du plug-in dans la chaîne, déplier la petite flèche de
   son en-tête : un panneau de paramètres vide apparaît, avec un bouton
   **Configure**.
2. Cliquer **Configure** (il passe au vert), puis **cliquer dans la
   fenêtre du plug-in** sur chaque bouton à automatiser : il s'ajoute au
   panneau sous forme de curseur.
3. Recliquer Configure pour sortir.
4. Ces curseurs s'automatisent comme un bouton natif : clic dessus, la
   voie bascule sur leur courbe ; ou enregistrement du geste, en tournant
   le bouton **dans la fenêtre du plug-in**.

Conseils par outil :

| Outil | Ce qu'on expose | Pourquoi |
|---|---|---|
| **Vital** | les 4 **Macros**, et rien d'autre | une macro peut piloter plusieurs destinations avec des profondeurs différentes, et la courbe de Live reste lisible (« Macro 1 », renommée dans Vital) |
| **Serum 2** | les Macros de même | *la démo : enregistrement des réglages et rendu à vérifier* |
| **Kick 3** | les 4 FX Macros, la longueur, le niveau d'une couche | *noms exacts des paramètres exposés à vérifier dans le plug-in* |
| **Pro-Q 4** | la fréquence et le gain d'une bande, **Gain Scale** | Gain Scale à 0 % aplatit toutes les bandes : c'est le « mix » d'un EQ, *à vérifier dans Pro-Q 4* |
| **Trash Lite** | Drive, Mix, la position du pad XY | |

## 7. Une courbe pour plusieurs boutons : la macro de rack

Quand deux réglages doivent bouger ensemble (l'EQ à pics et la
distorsion du « larsen », [[01-maison-prepa-kick]] couche C2) :

1. Sélectionner les devices concernés dans la chaîne, **Cmd+G** : un
   Audio Effect Rack les contient.
2. Bouton **Show/Hide Macro Controls** sur le bord du rack : huit macros.
3. Clic droit sur le premier bouton (Gain Scale du Pro-Q, exposé par
   Configure) > **Map to Macro 1**. Clic droit sur le second (Dry/Wet du
   Saturator) > Map to Macro 1.
4. Bouton **Map** du rack : la liste des affectations, avec **Min** et
   **Max** pour chacune. C'est là qu'on borne (le Dry/Wet ne dépasse pas
   70 %) ou qu'on **inverse** un sens (Min 100, Max 0).
5. Renommer la macro (Cmd+R) : « LARSEN ».
6. Automatiser **la macro**, pas les boutons : une seule courbe.

Un bouton mappé à une macro devient grisé : il ne se règle plus que par
elle.

## 8. Quoi automatiser, et par quel bouton

| Besoin | Bouton à automatiser | À éviter |
|---|---|---|
| niveau d'une couche | **Gain d'un Utility** en fin de chaîne | le fader de la piste : une fois automatisé, il ne sert plus à mixer, et l'export est post-fader |
| couper une couche par moments | Gain du Utility à -inf, ou le **Device On** d'un effet (courbe en marches, deux états) | le mute de la piste (il s'automatise mal et se confond avec le mute de travail) |
| quantité d'effet | **Dry/Wet** du device | |
| couleur d'une saturation | Drive, et **Output compensé** sur la même macro en sens inverse | Drive seul : le niveau monte avec lui et fausse le jugement |
| ouverture | fréquence d'Auto Filter | |
| timbre du synthé | une Macro de Vital | dix paramètres exposés un par un |
| choisir entre deux traitements | le Dry/Wet, ou le volume de deux **chaînes** d'un rack | |

Règle de niveau du lot : la crête reste sous **-6 dBFS** au point le plus
fort de la courbe ([[../../../doctrine-samples]], « Niveaux »). On mesure
donc à l'endroit où le Drive est au maximum, pas au début de la boucle.

## 9. Boucler proprement sur 4 mesures

Une couche de 4 mesures tourne en boucle sur la DT2 : la fin doit se
raccorder au début.

- **Raccord des valeurs** : soit la courbe finit là où elle commence
  (forme fermée : triangle, sinus sur un nombre entier de cycles), soit le
  saut est **voulu** et tombe sur le premier kick, qui le masque (rampe
  montante sur 4 mesures, retombée sur le temps 1).
- **Queue d'effet** : une reverb ou un delay déborde de la mesure 4 sur la
  mesure 1. Dupliquer les 4 mesures à la suite (sélection, Cmd+Shift+D
  « Duplicate Time », *nom à vérifier*), rendre **les mesures 5 à 8** : la
  queue du premier passage est dans le début du second. Ou l'option
  **Render as Loop** de l'export (hub §1.1), qui fait la même chose.
- **Copier une courbe** : sélection temporelle sur la voie, Cmd+C, placer
  le curseur, Cmd+V. Cmd+D duplique la sélection à la suite.
- **Lock Envelopes** (le cadenas de la barre de l'Arrangement) : éteint,
  les courbes suivent les clips qu'on déplace ou copie ; allumé, elles
  restent sur place. Le laisser éteint tant qu'on construit.

## 10. Rendre la couche

1. Solo de la piste de la couche (le kick de base ne doit pas être dans
   le fichier, il vit sur la track 1).
2. Sélection des 4 mesures exactes.
3. Cmd+Shift+R : Rendered Track = la piste de la couche, Sample Rate
   48000, WAV 24 bits, **Convert to Mono**, Normalize off, Render as Loop
   si une queue d'effet déborde.
4. Vérifier la durée du fichier : 6,000 s à 160 BPM, soit
   6 x 48 000 = 288 000 échantillons.

Pour un autre tempo de banque, **le fichier se refait**, il ne s'étire
pas : la durée vaut 16 temps x 60 / BPM.

| BPM | Calcul | Durée de 4 mesures |
|---|---|---|
| 142 | 16 x 60 / 142 | 6,761 s |
| 154 | 16 x 60 / 154 | 6,234 s |
| 160 | 16 x 60 / 160 | 6,000 s |
| 170 | 16 x 60 / 170 | 5,647 s |

Comme l'automation est accrochée à la grille, il suffit de changer le
tempo du set et de relancer l'export : les courbes suivent.

## 11. La Session, pour mémoire

Le projet du lot vit en Arrangement. La Session a sa propre automation,
rangée **dans le clip** :

- double-clic sur un clip, onglet **Envelopes** de la vue Clip : mêmes
  deux menus device / paramètre, même dessin ;
- l'enveloppe peut avoir sa **propre longueur de boucle**, différente de
  celle des notes (bouton Linked / Unlinked) : un clip d'une mesure avec
  une enveloppe de 4 mesures, ou de 3 pour un décalage polymétrique ;
- pour enregistrer un geste : piste **armée**, bouton **Session Record**,
  le clip en lecture.

Utile plus tard pour comparer trois variantes d'une couche en trois
clips ; inutile pour commencer.

## 12. Pièges

| Symptôme | Cause | Remède |
|---|---|---|
| pas de courbe visible | mode Automation éteint | touche A |
| le bouton ne bouge plus tout seul | courbe suspendue par un geste manuel | Re-Enable Automation |
| impossible de régler un bouton, il revient | il est automatisé | déplacer la courbe (sélection + glisser), ou Clear Envelope |
| le fader de la piste saute | volume de piste automatisé par erreur | Clear Envelope sur Mixer > Track Volume, passer par un Utility |
| le paramètre du plug-in n'apparaît pas dans le menu | pas exposé | Configure, clic dans le plug-in |
| clic à la reprise de boucle | saut de valeur sur un paramètre de niveau ou de filtre | raccorder les valeurs, ou faire tomber le saut sur un kick |
| le rendu ne sonne pas comme l'écoute | courbe suspendue (grise) au moment de l'export | Re-Enable Automation avant d'exporter |
| une prise a effacé la précédente | boucle en enregistrement | un passage, puis stop |
| le clip MIDI a été écrasé pendant la prise | piste armée | désarmer la piste avant d'enregistrer un geste |

## 13. Exercices (une séance d'une heure)

1. **Rampe** (5 min) : la montée de Drive du §3, puis la courber.
2. **Marches** (5 min) : le Dry/Wet par kick du §4.
3. **Forme** (5 min) : une dent de scie par mesure sur la fréquence d'un
   Auto Filter passe-bas, entre 200 Hz et 2 kHz.
4. **Geste** (10 min) : enregistrer le Drive à la main sur 4 mesures,
   Simplify Envelope, retoucher deux points.
5. **Plug-in** (10 min) : dans Vital, Macro 1 sur le cutoff du filtre 1 ;
   Configure ; dessiner la Macro 1.
6. **Macro de rack** (10 min) : Drive et Output du Saturator sur une
   macro, Output inversé, pour un Drive à niveau constant.
7. **Boucle** (5 min) : vérifier le raccord, rendre, lire 6,000 s.
8. **Autre tempo** (5 min) : passer le set à 154, relancer l'export, lire
   6,234 s.

Après ces huit exercices, toutes les couches de [[01-maison-prepa-kick]]
sont à portée.

## Liens

- Lot 5 : [[01-maison-prepa-kick]] ; veille d'origine :
  [[12-maison-veille-kicks-recettes]].
- Notions Live et projet modèle : [[01-maison-sounddesign-grave-live]] §1.1 ;
  rendu : [[08-maison-grave-rendu-dt2]] ; niveaux : [[../../../doctrine-samples]].
- Manuel de Live, chapitre « Automation and Editing Envelopes » et
  « Clip Envelopes » : <https://www.ableton.com/en/manual/automation-and-editing-envelopes/>
  (*adresse à vérifier*).

#digitakt #kb #tutos #sounddesign #live #automation
