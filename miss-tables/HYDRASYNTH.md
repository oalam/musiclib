---
tags: [projet, reference, synthese, wavetable, miss-tables]
statut: note de lecture
cree: 2026-12-23
---

# Référence — architecture de l'ASM Hydrasynth Desktop

Note de lecture pour le projet `miss-tables` : un synthé à tables d'onde
dans l'esprit de l'Hydrasynth Desktop, en plus évolué, probablement en
complément de `mr-brain`. Ce fichier ne décrit que la machine d'ASM telle
que sa documentation la présente. Il ne cadre pas encore `miss-tables` :
le périmètre, la cible matérielle et les écarts voulus restent à arbitrer
(voir « Questions pour le cadrage » en fin de fichier).

## Sources lues

| Document | Lu | Adresse |
|---|---|---|
| Page produit Hydrasynth Desktop | oui, en entier | https://www.ashunsoundmachines.com/hydrasynth-desk |
| Manuel Keyboard / Desktop, 121 pages | oui (chapitres moteur, modulation, effets, voix, tables MIDI) ; survolés : CV / Gate, gestion des patchs, System Setup, gammes, phrases | https://www.mecldata.com/download/asm/Hydrasynth_KB_DR_Owners_Manual_2.2.0.pdf |
| Page téléchargements | oui | https://www.ashunsoundmachines.com/downloads |
| Firmware Desktop 2.2.0, ASM Manager, liste des patchs d'usine, gammes microtonales | non | liens sur la page téléchargements |

Le fichier du manuel s'appelle « 2.2.0 » mais sa couverture indique
« Owner's Manual Version 2.0 » (PDF daté de février 2025). Le manuel n'est
pas copié dans le dépôt : il est sous droit d'auteur, l'adresse suffit.

Non documenté publiquement : la liste des NRPN, le format SysEx des
patchs, la taille des tables d'onde, les algorithmes internes. La licence
du firmware interdit la rétro-ingénierie : `miss-tables` part de la
documentation et d'un moteur original, pas du firmware ni des tables
d'ASM.

## La machine en une phrase

Un synthé numérique 8 voix : par voix, 3 oscillateurs à tables d'onde
(219 formes d'un cycle), dont deux passent chacun par deux « Mutants »
(traitements de forme d'onde), un mixeur à 5 sources, deux filtres en
série ou en parallèle, un ampli, puis 4 blocs d'effets communs. Tout se
module par 5 enveloppes, 5 LFO, une matrice de 32 routes et 8 macros.

## Chaîne du signal

```
par voix (x 8)
  OSC 1 --> Mutant --> Mutant --+
  OSC 2 --> Mutant --> Mutant --+
  OSC 3 ------------------------+--> MIXER --+--> FILTRE 1 --+--> AMP --+
  RING MOD (2 sources) ---------+   niveau,  |      (16 types)|          |
  NOISE (7 couleurs) -----------+   pan,     +--> FILTRE 2 --+          |
                                    part F1/F2    (LP-BP-HP ou          |
                                                   LP-Notch-HP)         |
commun à toutes les voix                                                |
  PRE-FX --> DELAY --> REVERB --> POST-FX --> sortie stéréo <-----------+

  ENV 1 --> filtres (câblé)      LFO 1 --> filtres (câblé)
  ENV 2 --> ampli (câblé)        LFO 2 --> ampli (câblé)
  ENV 3-5, LFO 3-5 : libres, par la matrice
```

- Filtres en **série** : le filtre 1 passe toujours dans le filtre 2.
  En **parallèle** : chaque source du mixeur a sa part filtre 1 / filtre 2
  (de 100:0 à 0:100).
- L'ordre des effets est fixe : pré-FX, delay, reverb, post-FX.
- Mutants 1 et 2 sur l'OSC 1, Mutants 3 et 4 sur l'OSC 2. Le manuel ne
  le dit pas, le code de l'éditeur Edisyn oui (voir [VEILLE.md](VEILLE.md)).

## Oscillateurs

| Paramètre | Plage | Remarque |
|---|---|---|
| Mode (OSC 1 et 2) | Single, WaveScan | OSC 3 : Single seulement |
| Wave | 219 formes | une forme fixe en mode Single |
| Wavelist (WaveScan) | 8 emplacements | chacun : une des 219 formes, OFF ou Silence |
| WaveScan | 1.0 à 8.0, pas de 0.1 | 1.5 = fondu à mi-chemin entre les formes 1 et 2 |
| Semi | ±36 demi-tons | |
| Cents | ±50 | |
| BitRedux | Off, puis de 16 à 2 bits (11 réglages) | par oscillateur |
| Keytrack | 0 à 200 % | 0 = hauteur fixe |

Un emplacement OFF de la Wavelist est sauté : les suivants remontent.
Le balayage WaveScan se module par la matrice (LFO, enveloppe, pression
par note).

Les 219 formes, par familles (compte vérifié : colonne de gauche 93 +
colonne de droite 126 = 219) : Classic (Sine, Triangle, TriSaw, Saw,
Square), Pulse 1-6, Horizon 1-8, SyncLav 1-5, Esquire 1-4, ChriMey 1-6,
Spect A 1-7, Spect X 1-7, Klangor 1-5, Induct 1-3, Scorpio 1-9,
Belview 1-5, Chendom 1-8, Glefan 1-7, Sqarbel 1-2, Obob 1-3, Ingvay 1-3,
Particl 1-3, Vokz 1-6, Flux 1-5, Alweg 1-8, Tronic 1-6, Duotone 1-6,
Bobanab 1-4, Melotic 1-7, Cluster 1-8, Micoten 1-5, Orland 1-8,
Neuton 1-7, Xfer 1-7, Resyn 1-4, Sano 1-4, SquRoo 1-15, Harmon 1-23.

## Mutants

Quatre modules identiques, 8 modes. Tous ont Depth (0 à 128, pas de 0.1)
et Dry/Wet (0 à 100 %).

| Mode | Ce qu'il fait | Paramètres en plus |
|---|---|---|
| FM-Lin | FM linéaire à 2 opérateurs, porteuse = l'oscillateur | Source (Sine, Triangle, OSC 1-3, Ring Mod, Noise, Mutant 1-4, Mod In 1-2), Ratio (si source Sine ou Triangle), Feedback |
| WavStack | 5 copies désaccordées de la forme | aucun (Depth = désaccord) |
| OSC Sync | synchro dure sur OSC 1, 2 ou 3 | Source, Ratio, Window (fenêtre de Hann), Feedback |
| PW-Orig | largeur d'impulsion classique, sur n'importe quelle forme | Ratio, Feedback |
| PW-Sqeez | largeur d'impulsion par compression du temps | Ratio, Feedback |
| PW-ASM | 8 points de « warp », en fait une FM dont on dessine le modulateur | Ratio, Feedback, Warp 1-8 |
| Harmonic | met en avant une harmonique, atténue les autres | Ratio (harmonique de départ), Feedback |
| PhazDiff | différence entre la forme et sa copie inversée et déphasée | Feedback |

- **Ratio** : 0.250 à 64. Le traitement se répète jusqu'à 64 fois par
  cycle, ou une fois tous les 4 cycles.
- **Feedback** : 0 à 150 %.
- La sortie d'un Mutant peut alimenter le suivant, un autre Mutant ou
  lui-même (source FM « Mutant 1-4 »).
- Mod In 1 et 2 acceptent de l'audio : un signal externe peut servir de
  source FM ou d'entrée du ring mod.

## Ring Mod et Noise

- Ring Mod : Source 1 et Source 2 parmi OSC 1-3, Noise, Mutant 1-4,
  Mod In 1-2 ; RM Depth 0 à 128.
- Noise : White, Pink, Brown, Red, Blue, Violet, Grey.

## Mixeur

Cinq sources (OSC 1, 2, 3, Ring, Noise), chacune avec niveau (0 à 128),
panoramique (±64) et part filtre 1 / filtre 2. Un Solo par source, gardé
dans le patch. Le choix série / parallèle des filtres est au mixeur et au
filtre 1 (même paramètre).

## Filtres

**Filtre 1**, 16 types : LP Ldr12 et LP Ldr24 (ladder non compensé),
LP Fat12 et LP Fat24 (ladder compensé : le grave reste quand la résonance
monte), LP Gate, LP MS20, HP MS20, LP / BP / HP 3-Ler, LP / BP / HP Stn12,
LP 1 Pole (6 dB), LP 8 Pole (48 dB), Vowel (formants).

| Paramètre | Plage |
|---|---|
| Cutoff, Resonance | 0 à 128 |
| ENV 1 amount, LFO 1 amount, Vel Env | ±64 |
| Keytrack | ±200 %, centre C2 |
| Drive | 0 à 128 |
| Drive Route | Pre ou Post filtre |
| Control (type Vowel) | 0 à 128, position et écart des formants |
| Vow Order (type Vowel) | 8 ordres de voyelles, de AEIOU à UIEAO |

**Filtre 2**, état variable 12 dB : type LP-BP-HP ou LP-Notch-HP, avec
Morph de 0 (passe-bas) à 64 (passe-bande ou notch) à 128 (passe-haut).
Mêmes Cutoff, Resonance, ENV 1, LFO 1, Vel Env et Keytrack, sans Drive.

## Ampli

Trois paramètres : LFO 2 amount (±64), Velocity (±64), Amp Level (0 à
128). Amp Level fixe le plafond avant les effets. L'enveloppe 2 est
câblée dessus, et sa première source de déclenchement (Note On) ne se
change pas.

## Enveloppes (5, identiques)

- Forme DAHDSR. Delay 0 à 32 s, Attack et Hold 0 à 36 s, Decay et Release
  0 à 60 s, Sustain 0 à 128.
- BPM Sync : les durées passent en valeurs de notes, de 1/64T à 64 noires
  (16 mesures), pointées comprises.
- Courbes Attack, Decay, Release : de -64 à +64 (exponentielle, linéaire,
  logarithmique).
- Legato (hors mode Poly), Reset, Freerun.
- Env Loop : Off, 2 à 50 tours, infini. La boucle couvre Attack, Hold,
  Decay : une enveloppe bouclée sert de LFO de plus.
- Quantize : sortie en paliers.
- 4 sources de déclenchement par enveloppe : Note On, LFO 1-5, ruban
  (posé, relâché), pédale de sustain, Mod In 1-2. Plus un bouton Tap
  Trigger.

## LFO (5, identiques)

- Formes : Sine, Triangle, Saw Up, Saw Down, Square, Pulse 27 %,
  Pulse 13 %, S&H, Noise, Random, Step.
- Rate 0.02 à 150 Hz, ou de 64 noires à 1/64T en BPM Sync.
- TrigSync : Poly (un LFO par voix), Single (un LFO commun relancé à
  chaque note), Off (commun, libre).
- Delay 0 à 32 s, Fade In 0 à 5943 ms, Phase 0 à 360°, Level 0 à 128.
- Smooth 0 à 127, Quantize, One-Shot (Off, On, Step).
- **Step** : 2 à 64 pas, valeur ±64 par pas. SemiLock affiche les pas en
  demi-tons (±12) ; pas saisis aux pads. Avec One-Shot = Step, chaque
  déclenchement avance d'un pas : le LFO devient un mini-séquenceur.
- Un sixième LFO, le vibrato, est réservé à la molette de modulation.

## Matrice de modulation

32 routes par patch : source, destination, profondeur ±128.

**Sources** (compte : 5 + 10 + 2 + 1 + 2 + 2 + 3 + 2 + 2 + 3 + 2 = 34,
plus les CC MIDI = les 35 de la page produit) :

| Groupe | Sources |
|---|---|
| Enveloppes | Env 1-5 |
| LFO | LFO 1-5 bipolaires, LFO 1+ à 5+ unipolaires |
| Pression | MonoAftT, PolyAftT |
| Clavier | Keytrack (centre C4) |
| Vélocité | Velo On, Velo Off |
| Molettes | PitchWhl, ModWhl |
| Ruban (clavier) | RbnAbs, RbnAbs+, RbnRel |
| Pédales | ExpPedal, SusPedal |
| CV | Mod In 1, Mod In 2 |
| MPE | MPE-X, MPE-Yabs, MPE-Yrel |
| Voix | VoiceMod, VoiceMd+ (décalage fixe par voix) |
| MIDI | CC 0 à 127 |

**Destinations** (191 d'après la page produit) :

| Groupe | Paramètres |
|---|---|
| Arp | Mode, Division, Swing, Gate, Octave, OctMode, Length, Phrase, Ratchet, Chance |
| OSC 1-2 | Pitch (±12 demi-tons), Wave, WaveScan |
| OSC 3 | Pitch, Wave |
| All Osc | Pitch des trois |
| Mutant 1-4 | Ratio, Depth, Window, Feedback, Dry/Wet, Warp 1-8 |
| Ring Mod | Depth |
| Mixer | niveau, pan et part F1/F2 des 5 sources |
| Filtre 1 | Cutoff, Resonance, Drive, Control, ENV1amt, LFO1amt, Keytrack |
| Filtre 2 | Morph, Cutoff, Resonance, ENV1amt, LFO1amt, Keytrack |
| Amp | LFO2Amt, Level |
| Pré-FX, Post-FX | Param1, Param2, Dry/Wet |
| Delay | Time, Feedback, Wet Tone, FeedTone, Dry/Wet |
| Reverb | Time, Tone, HiDamp, LoDamp, Dry/Wet |
| Env 1-5 | Attack, Hold, Decay, Sustain, Release |
| LFO 1-5 | Rate, Level |
| ModMtrx | profondeur des routes 1 à 32 |
| Macro | Macro 1 à 8 |
| Voice | Detune, AnalogFL, PitchBnd, Vib Amt, Vib Rate, GlidTime |
| CV | ModOut 1, ModOut 2 |
| MIDI | CC 0 à 127 |

Une source polyphonique ne module pas par note une destination commune
(un effet par exemple) : la dernière valeur l'emporte.

## Macros

8 par patch, sur la page Home : un encodeur et un bouton chacune, jusqu'à
8 destinations par macro, avec une profondeur pour l'encodeur et une
« Button Value » pour le bouton. Nom de 8 caractères. Réponse du bouton
réglée globalement : Toggle, Trigger, Switch (un seul à la fois), Reset.
Les macros modulent des routes de la matrice et réciproquement. À la
sauvegarde, la position des encodeurs est remise à zéro, gardée, ou
convertie en valeurs de paramètres.

## Voix

| Paramètre | Plage |
|---|---|
| Polyphony | Poly, Mono, MonoLo, MonoHi, Unison, UnisonLo, UnisonHi |
| Density (Unison) | 1 à 8 voix |
| Detune (Unison) | 0 à 127 |
| Analog Feel | 0 à 127, dérive sur tout le chemin du signal |
| Random Phase | Off, On : la phase n'est pas remise à 0° à la note |
| Stereo Mode | Rotate, Alter, Random (ordre d'attribution des voix) |
| Stereo Width | 0 à 127 |
| Warm Mode | Off, On : moins d'aigu, plus de grave |
| Pitch Bend | 0 à 24 demi-tons |
| Vibrato | profondeur 0 à 12 demi-tons, 0.30 à 10 Hz ou synchro |
| Glide | Off, Glide, Glissando ; Time, Curve, Legato |
| Key Lock, Scale | 38 gammes, 32 microtonales, 1 Custom |
| SusPedal | Sustain, Sostenuto, Mod Only |
| VoiceMod Edit | un décalage par voix (8 valeurs), source de la matrice |
| Snap | attaque quasi instantanée |

Le glissando suit la gamme choisie. Overflow relie deux machines en MIDI
pour 16 voix.

## Arpégiateur

- Mode : Up, Down, Up/Dn, Up&Dn, Order, Random, Chord, Phrase (64 phrases
  d'usine).
- Octave 1 à 6 ; Octave mode : Up, Dn, UpDn, Alt, Alt 2.
- Division : 12 valeurs, triolets compris. Swing 50 à 75 % (26 valeurs).
  Gate 5 à 100 %. Length. Step Offset ±32.
- Ratchet 1, 2, 4 ou 8 ; Chance 0 à 100 % (probabilité du ratchet).
- Tap Trig : chaque appui sur TAP TEMPO avance d'un pas.
- ClkLock : cale la phase de l'arpège sur l'horloge.
- Latch, et sustain sans pédale par SHIFT + LATCH.

## Effets

**Pré-FX et Post-FX** : même liste, un type par bloc. Seuls Param1,
Param2 et Dry/Wet se modulent.

| Type | Paramètres |
|---|---|
| Chorus, Flanger | Rate 0.02 à 10 Hz, Depth, Offset ±180°, Feedback ±63, Mono/Stereo |
| Rotary | Lo-Speed, Hi-Speed, Lo-Depth, Hi-Depth, Low/High |
| Phaser | Rate, Feedback, Depth, Phase, Offset |
| Lo-Fi | Cutoff 160 Hz à 20 kHz, Resonance, Filter Type (Thru, PWBass, Radio, Tele, Clean, Low), Output, Sampling 44 100 à 2 756 Hz |
| Tremolo | Rate, Depth, LFO shape (Sine, Square), Phase, Pitch Mod |
| EQ | LowGain, MidGain, HighGain (-36 à +24 dB), Xover Lo 32 à 2 000 Hz, Xover Hi 512 à 16 000 Hz |
| Compressor | Sidechain (Off, BPM Duck, Tap, Mod In 1-2), Ratio 1:1 à 20:1, Threshold -64 à 0 dB, Attack 1 à 400 ms, Release 5 à 560 ms, Output |
| Distort | Drive, Tone ±64, Asym, Curve, Output |

**Delay** : Basic Mono, Basic Stereo, Pan, LRC, Reverse. Time 1 ms à 3 s
ou de 1/64T à la ronde pointée, Feedback, Wet Tone (passe-bas à
passe-haut), Feed Tone, Dry/Wet.

**Reverb** : Hall, Room, Plate, Cloud. PreDelay 0.5 à 250 ms, Time 120 ms
à 90 s puis Freeze, Tone, Hi Damp, Lo Damp, Dry/Wet.

## Interface du Desktop

- **Module Select** : 26 boutons disposés dans l'ordre du signal
  (3 OSC + 4 Mutants + 1 Ring-Noise + 1 Mixer + 2 filtres + 1 Amp +
  4 effets + 5 ENV + 5 LFO = 26). Un appui ouvre la page du module.
- **Master Control** : 8 encodeurs sans fin à couronne de LED et 8 boutons
  autour de l'écran de droite. Un module = des pages de 8 paramètres
  (PAGE haut / bas, ou appuis répétés sur le bouton du module). SHIFT +
  encodeur = réglage fin.
- **Deux écrans OLED** : à gauche le patch et un dessin (forme d'onde,
  courbe du filtre, enveloppe) ; à droite les 8 paramètres.
- **Home** : les 8 encodeurs et boutons deviennent les 8 macros.
- **Raccourcis** : tenir un module source et appuyer sur un module
  destination crée une route dans la matrice ; tenir une source et appuyer
  sur le bouton d'un paramètre vise ce paramètre. SAVE tenu + source +
  destination copie un module. INIT et RANDOM agissent sur un paramètre,
  un module ou le patch, avec un pourcentage d'aléa par module.
- **Filtre en façade** : boutons Filter 1 / Filter 2, encodeurs Cutoff,
  Resonance, Drive / Morph.
- **24 pads RGB**, 3 rangées de 8, vélocité et pression polyphonique.
  Modes Chromatic, Fretboard (quartes), Octave, Octave Row ; 16 gammes
  aux pads par SHIFT ; couleurs selon la place de la note dans la gamme.
- 8 banques de 128 patchs (1 024), 32 favoris, navigateur par numéro,
  nom ou catégorie.

## Connectique

- Sorties stéréo jack 6,35 mm symétriques, casque, pédales de sustain et
  d'expression, alimentation 12 V, 1,5 A.
- MIDI DIN In / Out / Thru, USB type B (MIDI seulement, pas d'audio).
- CV en façade, minijack : 2 entrées (Mod 1, Mod 2), 5 sorties (Pitch,
  Gate, Mod 1, Mod 2, Clock). Plage -5 V à +10 V ; 1 V/oct, 1,2 V/oct,
  Hz/V ; gate V-trig ou S-trig en 3, 5 ou 10 V ; clock 1 PPS, 2, 24 ou
  48 PPQ.
- 44 x 22,3 x 7 cm, 3,6 kg, équerres de rack fournies.

## MIDI

- Paramètres émis et reçus en CC 7 bits ou en NRPN, au choix (Param TX,
  Param RX). La liste des NRPN n'est pas dans le manuel.
- Pression polyphonique émise et reçue. MPE : la pression MPE arrive sur
  PolyAftT, plus les sources MPE-X et MPE-Y.
- Patch ou banques entières envoyés en SysEx (format non publié).

CC utiles pour piloter la machine depuis `mr-brain` :

| Module | CC |
|---|---|
| Macros 1 à 8 | 16 à 23 |
| OSC 1 / OSC 2 WaveScan | 24 / 26 |
| OSC 1 / 2 / 3 Cent | 111 / 112 / 113 |
| Mutant 1 Ratio, Depth, Dry/Wet | 29, 30, 31 |
| Mutant 2 | 33, 34, 35 |
| Mutant 3 | 36, 37, 39 |
| Mutant 4 | 40, 41, 42 |
| Mixer : Noise Vol, Pan | 3, 8 |
| Mixer : Ring Vol, Pan, Depth | 9, 10, 43 |
| Mixer : OSC 1 / 2 / 3 Vol, Pan | 44, 45 / 46, 47 / 48, 49 |
| Mixer : part F1/F2 OSC 1, 2, 3, Noise, Ring | 118, 119, 114, 115, 116 |
| Filtre 1 : Cutoff, Res, Drive, Keytrack, LFO1amt, Vel Env, ENV1amt | 74, 71, 50, 51, 52, 53, 54 |
| Filtre 2 : Cutoff, Res, Type, Keytrack, LFO1amt, Vel Env, ENV1amt | 55, 56, 57, 58, 59, 60, 61 |
| Amp LFO2amt | 62 |
| ENV 1 ADSR | 81, 82, 83, 84 |
| ENV 2 ADSR | 85, 86, 87, 88 |
| ENV 3 ADSR | 89, 90, 96, 97 |
| ENV 4 ADSR | 25, 27, 125, 124 |
| ENV 5 ADSR | 102, 103, 104, 105 |
| LFO 1 à 5 : Gain, Rate | 70, 72 / 28, 73 / 75, 76 / 77, 78 / 79, 80 |
| Pré-FX Param1, Param2, Mix | 12, 13, 93 |
| Post-FX Param1, Param2, Mix | 68, 69, 94 |
| Delay : Feedback, Time, Wet Tone, Dry/Wet | 14, 15, 63, 92 |
| Reverb : Time, Tone, Dry/Wet | 65, 67, 91 |
| Voice : GlidTime, Glide, Detune, StWidth | 5, 66, 95, 117 |
| Arp : Division, Gate, Mode, Ratchet, Chance, Octave, Length | 106, 107, 108, 109, 110, 120, 122 |
| Système | 0 et 32 banque, 1 molette, 7 volume, 11 expression, 64 sustain, 123 All Notes Off |

## Ce que la doc ne dit pas

- Taille et format des tables d'onde, interpolation, anti-repliement.
- Algorithmes des Mutants et modèles de filtres.
- Fréquence d'échantillonnage et résolution du moteur.
- Cadence des modulations (le LFO monte à 150 Hz, Mod In accepte de
  l'audio).

La liste des NRPN et le format SysEx, absents du manuel, sont documentés
par la communauté. Sources et pistes pour chaque point :
[VEILLE.md](VEILLE.md).

## Questions pour le cadrage

Posées le 2026-12-23 au matin. Les questions 1 et 2 sont arbitrées depuis
(Mac et Pi 5 avec un moteur commun, MK2 par `mr-brain`) : voir
[SPEC.md](SPEC.md), qui fait foi et reprend les questions restantes.

1. **Cible** : app sur le Mac (C++ et JUCE comme `miss-track`), moteur
   sur le Pi, ou les deux avec un moteur commun ?
2. **Façade** : la MK2 par `mr-brain` (16 pads à pression, 8 encodeurs,
   2 écrans, proche du couple « module + 8 encodeurs + pages »), ou une
   autre surface ?
3. **Place dans le live** : voix jouée aux pads à côté de la DT2, ou
   source de sons à échantillonner pour la DT2 ?
4. **« Plus évolué »** : sur quels points ? Par exemple tables importées
   ou dessinées, plus de 8 emplacements de Wavelist, Mutants sur l'OSC 3,
   plus de voix, séquenceur, effets par voix.
5. **Périmètre du premier jalon** : quel sous-ensemble de la chaîne
   ci-dessus suffit pour un premier essai à l'oreille ?
