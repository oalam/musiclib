# État d'avancement

Chaque slice de SPEC.md (table « Phases ») livre sa partie du manuel.
Versions dans CHANGELOG.md, cadrages et arbitrages dans ARBITRAGES.md.

| Slice | Ce qu'elle a livré | Note du manuel |
|---|---|---|
| 0, 1 | MK2 lue en HID sans logiciel NI, pads joués sur la DT2 | « Vue d'ensemble », « Prise en main » |
| 2, 3 | horloge suivie, quantize, swing, note repeat | « Quantize, swing, note repeat » |
| 4 | compteur de phrases, recalages | « Banques et phrases » |
| 5 | écrans, encodeurs en CC, valeurs apprises de la DT2 | « Lire les écrans et les LED », « Tracks et encodeurs » |
| 6 | projets, sélection, session par projet | « Prise en main », « Projets » |
| 7 | le Pi : service, mise à jour, retour arrière, extinction, synchro avec le Mac | « Le Pi » |
| 8 | clavier à PAD MODE ; le kit `MPC` est retiré par la 40.A | « Le clavier » |
| 9 | SOLO, réglage temporaire à SHIFT, LED GROUP et PLAY | « Perform », « Tracks et encodeurs » |
| 10 | aftertouch de canal | « Vélocité et pression » |
| 11 à 21 | arpégiateur : motifs, presets, accords, progressions, ratchets, longueurs libres, pas au hasard, renversements | « L'arpégiateur » |
| 22 | boucle de gestes | « La boucle de gestes » |
| 25.A | journal de session | « Journal de session » |
| 28 | façade de miss-track | « Façade de miss-track » |
| 30.A à 30.G, 30.I | séquenceur `ASEQ`, seconde voix, page `TIME` | « Le séquenceur » |
| 32 | fenêtre `--sim`, clock interne `--synth` | « Sans matériel » |
| 33 | tracks 17 et 18 : retirées par la 34.A, la clock relayée reste | |
| 34.A | relais des tracks MIDI 13 et 14 de la DT2 et des Program Change vers `miss-tables` ; `SYN 1` et `SYN 2` retirés | « Le synthé » |
| 34.B | division au menu et à l'encodeur maître, boutons d'écran libérés | « Le clavier », « Quantize, swing, note repeat » |
| 34.C | calque du synthé (accès par la track 13 ou 14 retiré en v0.77.0) : zones de `miss-tables` aux boutons d'écran, encodeurs vers la page affichée, BROWSE, clé `synth` des banques | « Le synthé », « Projets » |
| 34.D | calque du synthé : les deux écrans de la MK2 montrent ceux de l'app `miss-tables` | « Le synthé » |
| 34.E | choix du patch à BROWSE tenu, avec l'app `miss-tables` v0.72.0 | « Le synthé » |
| 35.A | calque du synthé au bouton SCENE, bref ou tenu | « Le synthé » |
| 39.A, 39.B | patchs du synthé par pattern de la DT2 : rappel à la barre, rangement à BROWSE tenu + appui sur l'encodeur maître, avec l'app `miss-tables` de la slice 28 | « Le synthé » |
| 41 | AUTO WRITE tenu en mode synthé : viser la cible d'un LFO, avec l'app `miss-tables` v0.87.0 ou plus ; jamais essayé | « Le synthé » |
| 35.B, 35.C | transition `miss-track` sous SHIFT depuis `play`, avec verrou | « Façade de miss-track » |
| 36.A, 36.B | modes exclusifs (`KEYS`, `SEQ`, `ARPG`, `ASEQ`, synthé), fond qui continue, SOLO tenu seulement | « Vue d'ensemble », « Perform », « L'arpégiateur », « Le séquenceur » |
| 40.A à 40.D, 40.F à 40.I | mode `SEQ` : façade du séquenceur de l'app `miss-tables`, pages, verrous, relais vers la DT2, copies, `FILL`, pages `TRIG` et `SETUP`, accords, séquences par pattern | « Le séquenceur SEQ » |
| 40.K | MUTE + pad = mute de la séquence `SEQ` de la track, plus de mute envoyé à la DT2 | « Mutes » |
| 40.E | manuel du mode `SEQ`, notes remises à jour des modes | toutes |

À essayer (codé, tests verts, pas encore validé sur la machine) : la
boucle de gestes (22) ; le journal de session sur le Pi (25.A) ; la
façade de miss-track avec l'app (28) ; tout le séquenceur `ASEQ` (30) ;
la fenêtre et la clock interne à la main (32) ; le relais des tracks MIDI 13 et
14 avec l'app miss-tables (34.A) ; l'aftertouch avec un preset de la DT2 qui
l'assigne (10) ; la division à l'encodeur maître (34.B) ; les zones du
synthé aux boutons d'écran avec l'app miss-tables (34.C) ; les écrans
de l'app sur la MK2 (34.D) ; le calque du synthé au bouton SCENE
(35.A) ; la transition `miss-track` sous SHIFT (35.B, 35.C) ; les
patchs du synthé par pattern (39.A, 39.B), avec leur plan d'essai dans
« Le synthé », « Plan d'essai des patchs par pattern » ; les modes
exclusifs et SOLO tenu (36.A, 36.B) ; tout le mode `SEQ` (40), avec son
plan d'essai dans « Le séquenceur SEQ », « Plan d'essai ».

Pas encore là : menu des réglages sur la MK2, boutons d'écran 2 à 6
des tracks de la DT2 en `SEQ`, retrait de la boucle de gestes, collage
d'un pattern à l'autre, mode ACID V, pression des doigts sur le gate et le ratchet de l'arpège,
audio et rapport de session, départ d'effet par track, dessin des
écrans hors de la boucle de jeu, dessins animés du séquenceur. Voir
SPEC.md, « Cibles non codées ».
