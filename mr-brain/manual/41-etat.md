# État d'avancement

Chaque slice de SPEC.md (table « Phases ») livre sa partie du manuel.
Versions dans CHANGELOG.md, cadrages et arbitrages dans ARBITRAGES.md.
Une note citée ici mais pas encore écrite est marquée « à écrire » dans
l'index du manuel.

| Slice | Ce qu'elle a livré | Note du manuel |
|---|---|---|
| 0, 1 | MK2 lue en HID sans logiciel NI, pads joués sur la DT2 | « Vue d'ensemble », « Prise en main » |
| 2, 3 | horloge suivie, quantize, swing, note repeat | « Quantize, swing, note repeat » |
| 4 | compteur de phrases, recalages | « Banques et phrases » |
| 5 | écrans, encodeurs en CC, valeurs apprises de la DT2 | « Lire les écrans et les LED », « Tracks et encodeurs » |
| 6 | projets, sélection, session par projet | « Prise en main », « Projets » |
| 7 | le Pi : service, mise à jour, retour arrière, extinction, synchro avec le Mac | « Le Pi » |
| 8 | mode unique, kit `MPC`, clavier à PAD MODE | « Le kit », « Le clavier » |
| 9 | SOLO, réglage temporaire à SHIFT, LED GROUP et PLAY | « Perform », « Tracks et encodeurs » |
| 10 | aftertouch de canal | « Vélocité et pression » |
| 11 à 21 | arpégiateur : motifs, presets, accords, progressions, ratchets, longueurs libres, pas au hasard, renversements | « L'arpégiateur » |
| 22 | boucle de gestes | « La boucle de gestes » |
| 25.A | journal de session | « Journal de session » |
| 28 | façade de miss-track | « Façade de miss-track » |
| 30.A à 30.G, 30.I | séquenceur `ASEQ`, seconde voix, page `TIME` | « Le séquenceur » |
| 32 | fenêtre `--sim`, clock interne `--synth` | « Sans matériel » |
| 33 | tracks 17 et 18, `SYN 1` et `SYN 2` | « Le synthé » |

À essayer (codé, tests verts, pas encore validé sur la machine) : la
boucle de gestes (22) ; le journal de session sur le Pi (25.A) ; la
façade de miss-track avec l'app (28) ; tout le séquenceur `ASEQ` (30) ;
la fenêtre et la clock interne à la main (32) ; les tracks 17 et 18
avec l'app miss-tables (33) ; l'aftertouch avec un preset de la DT2 qui
l'assigne (10).

Pas encore là : menu des réglages sur la MK2, grille de pas `STEP`,
mode ACID V, pression des doigts sur le gate et le ratchet de l'arpège,
audio et rapport de session, départ d'effet par track, dessin des
écrans hors de la boucle de jeu, dessins animés du séquenceur. Voir
SPEC.md, « Cibles non codées ».
