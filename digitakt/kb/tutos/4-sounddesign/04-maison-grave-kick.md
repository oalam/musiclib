---
tags: [digitakt, kb, tutos]
theme: "Grave sur Mac, ch. 3, tuto kick dans Live : Drumsynth, Kick 3 par couches, Vital multi-couche (un oscillateur par couche), chaîne de sortie commune, validation"
lot: 4
ordre: 3
source: "échange de travail du 2026-10-29 (stack retenue) ; chapitre détaché du tuto le 2026-10-31 ; transposé à Live 12 Intro et recette C réécrite en multi-couche le 2026-11-04 (arbitrages Tom)"
auteur: Tom (stack, arbitrages), rédaction à vérifier dans Live et dans Vital
modele: DT2
os: "1.17"
stack: [Ableton Live 12 Intro, Vital, Maschine Drumsynth Kick, Kick 3, iZotope Trash Lite, SPAN]
parent: 01-maison-sounddesign-grave-live
statut: draft
updated: 2026-11-04
---

# Grave sur Mac, ch. 3 — Le kick dans Live, trois recettes et une chaîne

Chapitre 3 du tuto « sound design préparatoire » (lot 4 de [[../_index]]).
Le hub [[01-maison-sounddesign-grave-live]] porte les arbitrages (§0), la
stack et les notions Live (§1), les pièges (§8) et les exercices (§9). Les
numéros de section sont ceux du tuto entier : un renvoi « §n » vise le
chapitre n, avec le lien de sa fiche quand ce n'est pas celle-ci. Premier
chapitre transposé à Live (2026-11-04) ; le chapitre 2 (projet modèle) et
le chapitre 7 (rendu) sont encore rédigés pour Reaper, leurs gestes se
lisent avec le tableau d'équivalence du hub §1.

## 3. Tuto kick : trois recettes, une chaîne

Objectif commun : un kick **accordé** (note lue sur la queue), de
**longueur choisie au tempo**, exporté sec avec de la marge (crête -3 à
-6 dBFS, la DT2 a son propre overdrive). Trois longueurs selon
l'architecture :

| Architecture | Longueur de la queue (à -24 dB) | Exemple à 165 BPM (temps = 364 ms) |
|---|---|---|
| kick + basse (tribe, le « tok ») | moins d'un quart du temps | 60-80 ms, sub à -13 dB, médiums 300 Hz-3 kHz (Tekotak, KT23) |
| kick + rumble | 150-300 ms, sub de la queue coupé avant la reverb | 130-200 ms (40-60 % du temps) |
| kickbass | plus de la moitié du temps, jusqu'au kick suivant | [[06-maison-grave-kickbass]] §5 |

Cadre commun aux trois recettes, dans le projet modèle du hub §1.3 :
piste MIDI **KICK** du groupe SD, un clip MIDI d'une mesure (sélection
d'une mesure, Cmd+Shift+M) avec **quatre noires sur la tonique**
(F#1 = note MIDI 30, G1 = 31, A1 = 33, table complète dans KT5
[[../../theorie/2-socle-harmonique-forme/01-kt-tonalite-du-grave]]), vélocité fixe 127, boucle active,
SPAN en dernier device de la piste, Utility en Mono sur Main. Le
vocabulaire des couches (sub 30-60 Hz, thump 100-200 Hz, click au-dessus
de 2 kHz) est celui de [[../../../../technique/anatomie-kick]].

### 3.1 Recette A, Drumsynth Kick (le kick tribe en cinq minutes)

1. Piste KICK, device **Maschine 2** (AU / VST3), groupe A, pad 1 en
   **Drumsynth > Kick**, moteur **Sub** (sinus, les paramètres de base sont
   Tune, Decay et Bend) ; le clip MIDI joue la note du pad (C1 par défaut
   dans Maschine, à vérifier), pas la tonique : ici c'est Tune qui accorde.
2. **Tune** jusqu'à lire la tonique sur SPAN dans la queue (F#1 = 46,2 Hz,
   G1 = 49 Hz, A1 = 55 Hz).
3. **Decay** à la longueur visée : Freeze de la piste (clic droit sur son
   nom) pour voir la forme d'onde du kick rendu, Unfreeze pour continuer ;
   ou SPAN en maintien de crête.
4. **Bend** (l'enveloppe de pitch) : faible pour un kick-sub, fort pour un
   thump ; c'est le réglage qui décide si on entend une note ou un coup.
5. Moteur **Tronic** pour une version avec gain et tone intégrés (kick déjà
   sale, bon départ pour la hard techno), **Dusty** pour un kick rauque avec
   bruit et filtre haut (le « tok » tribe) ; les autres moteurs à écouter
   (noms et pages de paramètres à vérifier dans le manuel Maschine, section
   Drum Synths > Kick).
6. Chaîne de sortie (§3.4) puis rendu ([[08-maison-grave-rendu-dt2]] §7). Un
   Drumsynth sonne rapidement mais ne dessine pas la courbe de pitch :
   quand le kick doit tenir une note (kickbass), passer à B ou C.

### 3.2 Recette B, Kick 3 (le kick de référence de la bank)

0. **Savoir ce qu'un preset d'usine apporte.** Les presets livrés
   arrivent avec leur EQ (entailles étroites dans le corps, par exemple
   179 Hz à -6 dB avec Q 4 sur `tom1`), leur section Effects (trois drives
   empilés) et leur **limiteur actif**, qui plafonne à 0 dBFS en interne.
   Le limiteur est une couleur comme une autre, à garder si elle plaît
   (c'est le cas sur `tom1`, 2026-10-30) ; la seule règle est la marge :
   le fader OUT de Kick 3 est **après** le limiteur, le baisser jusqu'à une
   crête de -6 dBFS dans SPAN garde la couleur et laisse la place à
   l'overdrive de la DT2. Pour régler l'étage Trash du rack à trois
   chaînes ([[02-maison-grave-projet-live]] §2.4), couper Effects le temps du réglage, afin de juger une
   saturation à la fois, puis les réintroduire. Le champ KEY du panneau
   Export est une transposition, pas la note de la queue : la note juste
   reste celle lue dans SPAN.
1. Piste KICK, Kick 3, preset init. Première couche en **sub synthétisé** :
   dessiner l'enveloppe de pitch avec deux ou trois points : départ une à
   deux octaves au-dessus (+24 à +36 demi-tons, la recette Koçer), chute
   en 10-20 ms pour un click intégré, 40-60 ms pour un thump, point
   d'arrivée **sur la tonique**, affichée par le plug-in sur le dernier
   point.
2. Enveloppe de volume de la même couche : plateau court puis descente ;
   lire la longueur en ms et la caler sur la table du §3 (à 165 BPM,
   150-250 ms pour un kick à rumble).
3. Deuxième couche, un **click** parmi les 500 (ou un sample de la banque
   `/Volumes/xtreme/Samples`, branche DRUMS, [[../../../kt-banque-samples]]) :
   enveloppe raccourcie « assez » pour qu'il se fonde au sub, pas de queue.
   Une troisième couche optionnelle en bruit filtré pour l'air (tribe).
4. Harmoniques du sub (le sub « étendu ») : un peu, pour que le kick passe
   sur le téléphone ; le reste de la saturation se fait dans le rack à
   trois chaînes de Live ([[02-maison-grave-projet-live]] §2.4) pour rester comparable entre kicks.
5. EQ intégré avec analyseur : couper au-dessous de 25-30 Hz ; en
   architecture kick + basse, cloche de **-4,5 dB** à la fondamentale de la
   basse (Attack Magazine, via KT5) pour que les deux coexistent. C'est
   dans l'EQ du synthé que se fait cette cloche : EQ Three n'en a pas
   (Intro).
6. Famille : enregistrer trois presets du même kick qui ne diffèrent que
   par la note d'arrivée (F#, G, A) et trois par la longueur (court, à
   rumble, kickbass). Un kick par bank, choisi dans la famille, jamais
   repitché de plus de deux ou trois demi-tons sur la DT2 (doctrine §11).
7. Phase : vérifier que le kick part toujours au même point de phase (pas
   de randomisation) ; deux kicks exportés d'un même preset doivent se
   superposer sans annulation.

### 3.3 Recette C, Vital multi-couche (un oscillateur par couche)

**Le principe.** Un seul Vital, et les trois couches de Koçer réparties
sur ses sources : **OSC 1** est le sub, **OSC 2** le thump, le **SAMPLE**
(bruit) le click. Chaque couche a sa propre enveloppe de niveau et, pour
les deux premières, sa propre enveloppe de pitch ; chaque couche passe par
son propre filtre ou par aucun. On règle donc le sub sans toucher au
thump, on sature le thump sans salir le sub, et on dose les couches comme
trois faders. C'est ce qu'une Recette C « tout sur un oscillateur » ne
permet pas, et ce que la DT2 ne sait pas faire sur une track. Valeurs de
départ pour F#1 à 165 BPM, architecture kick + rumble ; tout est à
l'oreille et à SPAN ensuite.

**Réglages globaux, d'abord (deux minutes).**

1. Piste KICK, Vital, preset init. **VOICES = 1** (barre du haut) ; dans
   l'onglet Advanced, **Oversampling 2x** (les chutes de pitch et le bruit
   génèrent de l'aliasing en 1x) et **Velocity Track à 0** (le clip est à
   127, mais un kick ne doit pas dépendre de la vélocité).
2. Sur chaque oscillateur et sur le SAMPLE : **unisson 1 voix**,
   **randomisation de phase à 0** (le petit potard à côté de Phase ; sur le
   SAMPLE, l'option de départ aléatoire désactivée). Sinon chaque kick
   part d'une phase différente et le sub change de poids d'un coup à
   l'autre ; deux kicks exportés du même preset doivent se superposer
   sans annulation.
3. **ENV 1** est câblée en dur sur l'ampli de tout le synthé : c'est
   l'enveloppe **du sub**, la plus longue. Attaque 0, hold 0, **decay à la
   longueur visée** (table du §3 : 150-250 ms pour un kick à rumble ;
   Vital affiche le decay en secondes), sustain 0, release 10 ms. Les
   couches plus courtes se fermeront **avant** elle par leur propre
   enveloppe de niveau.

**Couche 1, le sub (OSC 1).**

4. OSC 1 : table **Basic Shapes**, première forme (sinus), niveau 0,8,
   routage **direct** (ni filtre 1 ni filtre 2 : les deux boutons de
   routage éteints), pour que le sub reste un sinus pur.
5. **ENV 2** glissée sur le **Transpose** de l'OSC 1 : profondeur **+12 à
   +24 demi-tons** (lire l'anneau de modulation), attaque 0, decay
   **20-40 ms**, sustain 0. C'est la petite chute de pitch qui donne au sub
   son départ ; elle reste modérée parce que le thump, lui, fait le coup.
   La note MIDI jouée est la tonique ; vérifier sur SPAN que la queue
   retombe dessus (46,2 Hz pour F#1), et si le sub paraît « au-dessus »,
   c'est que le decay d'ENV 2 est trop long.

**Couche 2, le thump (OSC 2).**

6. OSC 2 : **triangle** (Basic Shapes, deuxième forme), **Transpose +12**
   (une octave au-dessus du sub : 92 Hz pour F#1, la zone 100-200 Hz de
   Koçer), **niveau à 0**, routage **filtre 1** seulement.
7. **ENV 3** glissée sur le **Level** de l'OSC 2, profondeur jusqu'à 0,7 :
   attaque 0, decay **40-80 ms**, sustain 0. Le thump n'existe que pendant
   ces quelques dizaines de ms ; plus long, il devient une seconde note et
   bat avec le sub.
8. **ENV 4** glissée sur le **Transpose** de l'OSC 2 : profondeur **+24 à
   +36 demi-tons**, attaque 0, decay **10-20 ms**, sustain 0 : la chute de
   pitch rapide qui fait le « coup » (la recette Koçer, +24, « slopes
   matter »). Essayer la courbe de l'enveloppe (glisser sur le segment de
   decay) : convexe = coup plus sec.
9. **Filtre 1** : modèle **Analog**, passe-bas 24 dB, cutoff **300-600 Hz**,
   résonance faible, **Drive** du filtre 2-6 dB : premier étage de
   saturation, **sur le thump seul**, le sub n'y passe pas. Key track à 0.

**Couche 3, le click (SAMPLE).**

10. Section **SAMPLE** : le bruit blanc par défaut (ou un click de la
    banque `/Volumes/xtreme/Samples`, branche DRUMS, glissé dans la
    section), **Keytrack désactivé** (le bruit ne doit pas changer avec la
    tonique), niveau à 0, routage **filtre 2** seulement.
11. **ENV 5** glissée sur le **Level** du SAMPLE, profondeur 0,3-0,5 :
    attaque 0, decay **3-8 ms**, sustain 0. En dessous de 3 ms on ne
    l'entend plus, au-dessus de 10 ms c'est un « tss » qui s'entend comme
    un charley.
12. **Filtre 2** en parallèle (il n'est pas nourri par le filtre 1 : vérifier
    son sélecteur d'entrée), modèle Analog ou Digital, **passe-haut**
    (Blend tout à droite) à **2-4 kHz**, résonance faible. Le click de
    Koçer se cherche « entre sinus et carré » : pour un click plus tonal
    que du bruit, remplacer le SAMPLE par l'**OSC 3** en carré, Transpose
    +36 à +48, mêmes ENV 5 et filtre 2.

**Assemblage et famille.**

13. Écoute au casque, en boucle, SPAN sur la piste : sub stable sur la
    tonique entre deux kicks, thump qui ne laisse pas de note derrière
    lui, click qui ne dépasse pas (sur SPAN, rien au-dessus de -20 dB
    au-delà de 4 kHz une fois le coup passé). Doser les trois couches par
    leurs profondeurs de modulation de Level (ENV 3, ENV 5) et le niveau de
    l'OSC 1 : ce sont les trois faders.
14. Effets de Vital : **EQ** avec la bande basse en mode passe-haut à
    25-30 Hz (c'est là que se fait aussi la cloche de -4,5 dB à la
    fondamentale de la basse, bande mid, en architecture kick + basse) ;
    **Distortion** (Soft Clip, mix 20-40 %) seulement si la saturation du
    filtre 1 ne suffit pas, et en sachant qu'elle touche aussi le sub : le
    troisième étage, Trash, se fait dans le rack à trois chaînes de Live
    ([[02-maison-grave-projet-live]] §2.4), où le sub est à l'abri. Pas de Compressor ni de Reverb de
    Vital sur un kick.
15. **Macros** de Vital, pour que la famille tienne dans un preset :
    Macro 1 → decay d'ENV 1 (longueur), Macro 2 → profondeur d'ENV 2 sur
    le Transpose de l'OSC 1 (poids du départ), Macro 3 → profondeur d'ENV 3
    (thump), Macro 4 → profondeur d'ENV 5 (click). Un kick court tribe, un
    kick à rumble et un kickbass sont alors trois positions des macros.
16. Sauvegarder **deux fois** : le preset Vital avec style et note dans le
    nom (`kick_tribe_F#`, dossier User de Vital), et, dans Live, Vital mis
    dans un **Instrument Rack** (Cmd+G sur le device) dont les quatre macros
    sont mappées aux quatre macros de Vital (Configure, puis Map) et
    sauvegardé en preset `.adg` dans la User Library sous le même nom :
    l'état de Vital voyage avec le rack, et la famille se rappelle depuis
    le navigateur de Live, note dans le nom.
17. Famille par tonalité : le même preset joué sur G1 puis A1 (clip MIDI),
    vérifié à SPAN, exporté trois fois (§3.4, puis
    [[08-maison-grave-rendu-dt2]] §7), jamais repitché sur la DT2 de plus de
    deux ou trois demi-tons (doctrine §11).

### 3.4 Chaîne de sortie commune

Après le synthé, dans cet ordre, sur la piste KICK :

| Device | Réglage | Rôle |
|---|---|---|
| **Audio Effect Rack « Trash 3 bandes »** ([[02-maison-grave-projet-live]] §2.4) | EQ Three identique dans les trois chaînes (90-100 Hz, 2-3 kHz, pente 48), Trash dans BODY seulement | le troisième étage de saturation, sub à l'abri ; chaîne désactivée pour un kick-sub ou un tok tribe propre |
| **Auto Filter** | passe-haut, pente 24 dB, fréquence **28 Hz** (ou la plus basse que le potard permet), résonance 0, pas de LFO | enlève ce que le sound system ne reproduit pas et qui mange la marge ; le même réglage pour toutes les banks, sauvegardé en preset `kick HPF 28` |
| **Saturator** | courbe Analog Clip, Drive 0 dB, **Soft Clip** activé, Output -1 dB | rattrape une crête, jamais pour « grossir » ; un kick qui a besoin de Drive ici a un problème en amont |
| **SPAN** | maintien de crête, Reset avant chaque lecture | lecture du Peak : entre -6 et -3 dBFS, prêt à rendre ; au-dessus, baisser le fader de KICK (l'export d'une piste est post-fader) plutôt que d'ajouter un limiteur |

Pas de compresseur sur le kick seul ; la colle se fait sur la DT2
(doctrine §10). Rien d'autre à l'EQ : l'équilibre sub / corps se règle sur
le mix de Trash et les volumes des chaînes du rack, et un creux du spectre
(souvent vers 100 Hz sur un kick à sub sinus, entre la fondamentale et le
départ de l'enveloppe de pitch) ne se rebouche pas à l'EQ, on remonterait
du bruit. Seule exception, en architecture kick + basse : une cloche de
-4,5 dB à la fondamentale de la basse (92 Hz pour une basse en F#2),
largeur 1 octave (Attack Magazine, via KT5), **dans l'EQ du synthé**
puisque EQ Three n'a pas de cloche. Pas de cloche en kick + rumble ni en
kickbass.

Cette chaîne se sauvegarde une fois pour toutes : les quatre devices
sélectionnés, Cmd+G, rack `kick sortie` dans la User Library ; ou la piste
KICK entière glissée dans la User Library (synthé, chaîne, clip MIDI), ce
qui en fait le modèle des pistes KICKBASS et BASS.

### 3.5 Valider un kick

- Note sur la queue = tonique du projet : SPAN ; en doute, **Tuner**
  (natif) sur une version à decay long le temps de lire, puis le decay
  remis.
- Longueur lue en ms, conforme à l'architecture (table §3) : Freeze de la
  piste montre la forme d'onde rendue ; Flatten sur une **copie** de la
  piste (Cmd+D avant) si on veut garder le clip audio sous la main.
- Tenue du sub entre deux kicks (SPAN, 30-100 Hz) : sous -20 dB pour un
  kick court, au-dessus de -10 dB pour un kickbass.
- Utility en Mono sur Main, puis au téléphone : le kick doit rester
  reconnaissable au téléphone par ses harmoniques (le thump saturé y
  pourvoit), et ne pas gagner ni perdre en mono.
- Essai dans le pattern par la voie directe du hub §1.3 (`SRC` = USB), sur
  la track 1, contre la basse de la 9 ; puis export avec de la marge,
  nom `kick_<style>_<note>_<bpm>.wav` (ex. `kick_tribe_F#_165.wav`).

## Liens

[[01-maison-sounddesign-grave-live]] · [[03-maison-grave-projet-reaper]] · [[05-maison-grave-rumble]] ·
[[06-maison-grave-kickbass]] · [[08-maison-grave-rendu-dt2]] · [[../../fiches/3-sons-transitions/11-kick-mental-vst]] ·
[[../../../../technique/anatomie-kick]] · KT5 [[../../theorie/2-socle-harmonique-forme/01-kt-tonalite-du-grave]]

#digitakt #kb #tutos #sounddesign #kick #vital
