---
tags: [digitakt, kb, theorie, kt, index]
updated: 2026-12-14
spec: "7.M"
---

# KB théorie — notes de KT

Notes de transmission (KT) sur la **construction rythmique et harmonique**
d'un morceau (19 arbitrées le 2026-10-15, plus KT20 hats et KT21 basses
ajoutées le soir même au lot 1, KT23 kickbass le 2026-10-26, KT24
percussions le 2026-10-27 et KT25 contrepoint le 2026-12-14), style par style, pour enrichir le vocabulaire de musicien par
la pratique. Source : [[../../veille-theorie]] (veille du 2026-10-15) ;
décisions : [[../../../SPEC]] « Décisions 7.M ». Les fiches de [[../_index]]
disent *comment* faire le geste sur la machine ; une KT dit *pourquoi* et
nomme les choses, puis renvoie aux fiches.

## Format d'une KT

Frontmatter : `tags: [digitakt, kb, theorie, kt]`, `theme`, `lot`, `ordre`,
`styles` (liste), `statut` (`à rédiger` → `draft` → `vérifié` une fois les
exercices joués). Sections, dans cet ordre :

1. **En une phrase**
2. **Signature** : tableau tempo / patterns 16 pas (théorique et, en
   regard, pattern moyen tiré de la passe `rhythm_signature` ci-dessous)
3. **Vocabulaire** : 5 à 10 termes, une phrase chacun
4. **Pourquoi ça marche** : la théorie, concret avant abstraction
5. **Sur la DT2** : 2 ou 3 exercices de 5-10 min sur la grille de la
   [[../../doctrine]] §1, renvoi aux fiches KB pour le geste
6. **Pièges**
7. **Ressources** : sources écrites et livres, statut `[V]` / `[R]` repris
   de la veille ; pas de vidéos
8. **Liens** : fiches KB, doctrine, sounddesign, patches Tidal

Convention : 16 pas = 1 mesure 4/4 en doubles croches ; `x` trig, `.` vide,
`X` accent.

## Les 24 KT (Dataview)

```dataview
TABLE WITHOUT ID ordre AS "#", file.link AS "KT", lot AS "Lot", styles AS "Styles", statut AS "Statut"
FROM "digitakt/kb/theorie"
WHERE ordre
SORT lot ASC, ordre ASC
```

Rangement (2026-12-01) : un dossier par lot (`1-socle-rythmique/`,
`2-socle-harmonique-forme/`, `3-styles-coeur/`, et `4-styles-connexes/` à
créer avec sa première note), notes préfixées à deux chiffres dans l'ordre
du champ `ordre`. Le numéro de KT (KT5, KT23…) reste celui du champ
`ordre`, pas le préfixe : KT23 est
`2-socle-harmonique-forme/06-kt-kickbass-contre-kick-basse`.

### Lot 1 — Socle rythmique

| # | KT | Fichier | Apporte | Renvoie à | Statut |
|---|---|---|---|---|---|
| 1 | Cellules rythmiques | [[01-kt-cellules-rythmiques]] | tresillo, cinquillo, claves son / rumba, hémiole, table E(k,n), rotation | [[../fiches/2-patterns/05-euclidien]] | draft |
| 2 | Polymétrie, polyrythmie, dissonance métrique | [[02-kt-polymetrie-polyrythmie]] | ppcm, 3:4, 5:4, 7:8, groupement / déplacement (Butler), cycles | [[../fiches/2-patterns/07-polymetrie]] | draft |
| 3 | Swing, microtiming, ghost notes, densité | [[03-kt-swing-microtiming]] | binaire / ternaire, pourcentages, vélocité, accents, conditions comme densité ; hats fermé / ouvert, contretemps et syncope (`sync`) | [[../fiches/2-patterns/04-microtiming-retrigs]], [[../fiches/3-sons-transitions/08-fill-conditions]] | draft |
| 4 | Backbeat, half-time, passerelles de tempo | [[04-kt-halftime-passerelles]] | 90 / 180, 140 / 186, 175 ; ouvrir un live à 190 vers DnB et dubstep | [[../fiches/3-sons-transitions/10-slice-breaks]] | draft |
| 20 | Hats, ride et haut du spectre | [[05-kt-hats]] | fermé = grille, ouvert = contretemps, « a » = anticipation, vélocités de grille, choke, bande high par style, polymétrie des hats, masquage | [[../fiches/2-patterns/03-parameter-preset-locks]], [[../fiches/2-patterns/04-microtiming-retrigs]], [[../fiches/2-patterns/07-polymetrie]] | draft |
| 21 | Basses : rythmes et rôles | [[06-kt-basses]] | dix rythmes de basse sur une note (contretemps, rolling, galop, tenue, absente), ducking contre contretemps, basse-Id, basse comme voix harmonique | [[../fiches/3-sons-transitions/09-rumble-grave]], [[../fiches/3-sons-transitions/06-send-fx-compresseur]] | draft |
| 24 | Percussions : toms, rims et la voix du milieu | [[07-kt-percussions]] | bande mid par style, trois rôles des 3-4-5 (répond, parle, répond ou boucle), cellules de 8 pas, tom accordé (tonique / quinte / octave), delay 3/16, étage de la phrase, break percussif, qui va sur quelle track dans la banque | [[../fiches/2-patterns/05-euclidien]], [[../fiches/2-patterns/03-parameter-preset-locks]], [[../fiches/3-sons-transitions/06-send-fx-compresseur]], [[../../kt-banque-samples]] | draft |

### Lot 2 — Socle harmonique et forme

| # | KT | Fichier | Apporte | Renvoie à | Statut |
|---|---|---|---|---|---|
| 5 | Tonalité du grave | [[01-kt-tonalite-du-grave]] | kick / rumble / basse accordés, Hz, kickbass, bandes | doctrine §11, [[../fiches/3-sons-transitions/09-rumble-grave]], [[../fiches/3-sons-transitions/11-kick-mental-vst]], [[../../../sounddesign/rumble]] | draft |
| 6 | Modes de la techno | [[02-kt-modes-techno]] | éolien, phrygien, dorien, phrygien dominant, mineur harmonique ; mode sur tonique fixe | [[../fiches/2-patterns/06-keyboard-gammes]] | draft |
| 7 | Tensions et lignes | [[03-kt-tensions-lignes]] | pentatonique, blue note, b2, triton, chromatisme, atonalité contrôlée | générateur acid 9.A | draft |
| 8 | Accords, voicings, rythme harmonique | [[04-kt-accords-voicings]] | min7 / min9 / sus / quintes nues, voicing ouvert, accords monophoniques, Camelot | doctrine §11 | draft |
| 9 | Phrasage et tension | [[05-kt-phrasage-tension]] | 4 / 8 / 16 / 32, build / breakdown / drop, soustraction, call and response, turnaround | doctrine §6, [[../fiches/4-set-live/03-mutes]], [[../fiches/4-set-live/02-patterns-chaines]] | draft |
| 23 | Kickbass contre kick + basse | [[06-kt-kickbass-contre-kick-basse]] | qui tient le sub : kickbass (Neurotribe, Six ou Sept), kick-sub (Floxytek), kick + rumble (Kodaman), kick + basse (Tekotak) mesurés par `kt_kick_profile` ; une architecture à la fois, ce que chacune permet, changement par le break | KT5, KT10, KT11, KT21, [[../fiches/3-sons-transitions/11-kick-mental-vst]], [[../fiches/3-sons-transitions/09-rumble-grave]] | draft |
| 25 | Contrepoint | [[07-kt-contrepoint]] | appel et réponse contre superposition, contre-voix, canon, mouvement contraire, consonances parfaites et imparfaites, six règles de Fux à garder et trois à laisser, exemple en la# phrygien, motif échangé | KT9, KT7, [[../fiches/3-sons-transitions/08-fill-conditions]], [[../fiches/2-patterns/07-polymetrie]] | draft |

### Lot 3 — Styles cœur du live

| # | KT | Fichier | Apporte | Renvoie à | Statut |
|---|---|---|---|---|---|
| 10 | Tribe / hardtek | [[01-kt-style-tribe]] | tribe kick et pitch envelope, toms en call and response, samples en points d'orgue, plateaux | [[../../../technique/patches/tribe]] | draft |
| 11 | Acid core / mental | [[02-kt-style-acidcore]] | acid line 303 (accents, slides, octaves, 13 / 15 pas), phrygien, kickbass, narration au filtre | 9.A, [[../fiches/3-sons-transitions/11-kick-mental-vst]] | draft |
| 12 | Frenchcore / hardcore / bouncy | [[03-kt-style-frenchcore]] | offbeat bassline `.xxx`, galop, pitched kick, kick en trois couches, breaks 3/4 et 5/8 | | draft |
| 13 | Hard techno et schranz | [[04-kt-style-hard-techno]] | double kick, pression, hats offbeat, ligne sur 3 mesures ; cadrer sur la rythmique | [[../fiches/3-sons-transitions/09-rumble-grave]] | draft |

### Lot 4 — Styles connexes

| # | KT | Fichier | Apporte | Renvoie à | Statut |
|---|---|---|---|---|---|
| 14 | Dub techno | `kt-style-dub-techno` | accords et voicings, delay 3/16, scoop, évolution lente | [[../fiches/3-sons-transitions/06-send-fx-compresseur]] | à rédiger |
| 15 | Techno hypnotique / loop | `kt-style-hypnotique` | soustraction, cycles 3-5-7, microvariation, dubbing live | [[../fiches/4-set-live/03-mutes]] | à rédiger |
| 16 | Industrial / Birmingham / Detroit / broken | `kt-style-industrial-broken` | 3+3+4+3+3, tom interplay, clusters | [[../fiches/3-sons-transitions/03-amp-overdrive-bitreduction]] | à rédiger |
| 17 | Electro / breakbeat | `kt-style-electro` | tresillo au kick, electro bounce, clave | [[../fiches/2-patterns/05-euclidien]] | à rédiger |
| 18 | Dubstep / DnB / jungle | `kt-style-dubstep-dnb` | halftime, 2-step, Amen, chopping, sub / mid split | [[../fiches/3-sons-transitions/10-slice-breaks]], patches dnb / dubstep | à rédiger |
| 19 | Trance / psy | `kt-style-trance-psy` | rolling bass, gated arp, phrygien dominant, passerelle vers le mental | | à rédiger |

## Passe `rhythm_signature` — morceaux de référence par style

Commande : `python scripts/kt_signatures.py [style...]` (liste des morceaux
dans `STYLES` du script ; à enrichir à chaque grab). Lecture : patterns
repliés sur 16 pas par bande (sub 20-200 Hz, mid 200-2000 Hz, high > 2 kHz),
`X` ≥ 0,6, `x` ≥ 0,3 ; **la phase du premier temps n'est pas garantie**
(le repliage cale le maximum, pas le downbeat) ; `sync` = énergie hors temps ;
`swing` = part d'énergie sur le « a » (4e double croche) contre le « e »
(2e), 0,5 = équilibré, > 0,5 = anticipations avant le temps ; `pulse` =
régularité. Sortie du 2026-10-15 (relancée le 2026-10-15 avant le lot 1 :
patterns identiques, seuls quelques BPM diffèrent après réanalyse des
sidecars, dont deux lectures à la moitié du tempo, Liberté Naturel 184,6 →
90,7 et Maureen 215,3 → 108,2, commentées dans [[04-kt-halftime-passerelles]]) :

### tribe

| morceau | BPM | sub | mid | high | sync | swing | pulse |
|---|---|---|---|---|---|---|---|
| floxytek_-_micro_tribe | 161.5 | `X.x...x.x..x..xx` | `Xxx.X.X.xxx.x.X.` | `XX..XxX.XXx.XxX.` | 0.42 | 0.26 | 0.90 |
| floxytek_-_roots | 161.5 | `XXx.XXx.XXXxXXXx` | `xX...xxxxxxxxXx.` | `Xx..x...X..xXX.x` | 0.52 | 0.20 | 0.90 |
| kodaman_-_beton | 161.5 | `XxX.xXx.XXXxXXXX` | `Xx..Xx..XX.xXx.x` | `X.xxX.xxX.xXXxXX` | 0.37 | 0.43 | 0.95 |
| area_23_-_indian_tribe_acidcore | 161.5 | `X...X...X...X...` | `X.xXX.xXX..XX.xX` | `X.xX..xXx..xx.xx` | 0.44 | 0.88 | 0.92 |
| apre_-_contrast | 161.5 | `X.x.X.x.X...X.x.` | `XxXXX.xXXx.XXxXx` | `xxxXx..Xxx.Xx..x` | 0.52 | 0.72 | 0.91 |
| liberte_naturel_-_tracknard | 184.6 | `X...X...X...X...` | `X..Xx.XxX..xX..x` | `X..XxxXxX..XX.xx` | 0.35 | 0.78 | 0.94 |
| tekotak_-_lokapi | 172.3 | `X...X...X.x.X.x.` | `X..XX.xXX.xXX.Xx` | `xX.Xx..XxX.Xx.xX` | 0.44 | 0.70 | 0.91 |
| kodaman_mosmoz_adharaa_-_smash (ajouté le 2026-10-15, KT10 rebond) | 152.0 | `XXx.XxX.X.XxXXX.` | `XxxxX.X.X.XxX.X.` | `X.xxX.X.xxXxX.Xx` | 0.33 | 0.53 | 0.90 |
| **moyenne (8)** | | `Xxx.X.x.Xxx.Xxxx` | `Xxxxx.xxXxxxXxxx` | `Xx.Xx.xxXx.xX.xx` | | | |

### acidcore_mental

| morceau | BPM | sub | mid | high | sync | swing | pulse |
|---|---|---|---|---|---|---|---|
| six_ou_sept_-_acid_pirate | 143.6 | `X.x.X.x.X.X.X.X.` | `Xxx.XxxXX.XXx.Xx` | `Xxx.x..Xx.xX..xx` | 0.45 | 0.76 | 0.93 |
| nailik_hypnotik_-_le_renard_de_l_avarice | 161.5 | `X...X...X...X.x.` | `X..XX..xX.xxX.xx` | `...X...X...xx.xx` | 0.42 | 0.95 | 0.93 |
| diuko303_-_mirages | 161.5 | `XX.x.XxxxX...Xx.` | `XXxxXXxxXX..xXxx` | `.XXxXXXxXXX.Xxx.` | 0.63 | 0.27 | 0.91 |
| captain_303_-_human_madness | 161.5 | `X.x.X.x.X.x.X.X.` | `xx.X...Xx..xx.xx` | `xX.X.xxX.XxX.xxX` | 0.52 | 0.76 | 0.92 |
| luche_-_whispers | 152.0 | `X.XxX.XxX.XxX.XX` | `X.X.X.X.x.X.X.X.` | `XxXxX.XxX.XxXxXx` | 0.42 | 0.79 | 0.94 |
| spice_up_teksa_vorteks_-_soldiers | 152.0 | `xXxXxx...x.XxXX.` | `..xXxx.X.x.X.x.X` | `X.XXXX.X.X.XXx.X` | 0.75 | 0.62 | 0.92 |
| ktc_smk_-_cykada | 161.5 | `X...X...X...X...` | `X..XX..xX...X..x` | `Xx.X...Xx.xXX.xX` | 0.36 | 0.92 | 0.94 |
| berio_-_path | 161.5 | `X...X...X...X...` | `X.xXx.xXX..xX.xX` | `x.xX..xXxx.Xxx.X` | 0.42 | 0.86 | 0.92 |
| **moyenne (8)** | | `X.xxX.x.X.x.X.x.` | `X.xXx.xxX.xxX.xx` | `xxxXxxxXxxxXx.xX` | | | |

### tekno_rapide

| morceau | BPM | sub | mid | high | sync | swing | pulse |
|---|---|---|---|---|---|---|---|
| unkomun_-_akira | 152.0 | `X...X.xxX...X...` | `XxxXX.XXX.xXX.XX` | `xx.Xx.xxx.xXx.XX` | 0.50 | 0.79 | 0.92 |
| ciklo_-_vrech | 161.5 | `X...X...X...X...` | `XxxXx.xXXx.XXxxx` | `..xX..xX.x.Xx..x` | 0.50 | 0.69 | 0.91 |
| moldetek_-_cybertekno | 172.3 | `X.x.X.X.X.X.X.X.` | `Xx.XX..XX..XX.xX` | `.x.X...X...Xx.xX` | 0.54 | 0.79 | 0.91 |
| neurotribe_kokko_-_cyclic_spiral | 172.3 | `X.X.X.X.X.X.X.X.` | `xX.Xx.XXXxxxX.XX` | `xX.XxxxXxXxXX.xX` | 0.46 | 0.67 | 0.90 |
| a_laan_-_live_extract | 161.5 | `X...X...X..xx...` | `X...XxxxX.Xxx.xx` | `xx.xxx.Xx.XX..xX` | 0.47 | 0.80 | 0.91 |
| axolotl_-_remix_psylotribe | 184.6 | `X.x.X.x.X.X.X.X.` | `Xx.XXX.XX.xXx.xX` | `xx.xxX.Xx.xXxxxX` | 0.45 | 0.69 | 0.90 |
| **moyenne (6)** | | `X.x.X.x.X.x.X.x.` | `Xx.XXxxXX.xXX.xX` | `xx.Xxx.Xx.xXx.xX` | | | |

### frenchcore (grabs du lot 3, tempo forcé 198,8)

| morceau | BPM | sub | mid | high | sync | swing | pulse |
|---|---|---|---|---|---|---|---|
| dr_peacock_-_trip_to_russia_ft_cyclon | 198.8 | `.x..x.xxXX.xX..x` | `xx..xXX.XX..xxx.` | `.x.x.XXXxXxX..xx` | 0.67 | 0.39 | 0.92 |
| sefa_-_leven_is_lijden | 198.8 | `X.xXX.xXx.xXx..X` | `Xx.Xxx.Xxx.XXx.x` | `xx.XXxxXxx.XxxxX` | 0.64 | 0.87 | 0.92 |
| imperials_-_ravage | 198.8 | `XX.X.x...X..x..x` | `XXXxxXX.XXXxx.XX` | `XXx..XXxxXx..xXx` | 0.69 | 0.26 | 0.94 |
| maissouille_kriptonic_-_rock_the_beat_fe | 198.8 | `.......X...xx..X` | `.x.....X..x...xX` | `x...xxxXx.x...XX` | 0.71 | 0.85 | 0.96 |
| **moyenne (4)** | | `xx.xx.xxxx.xx..X` | `xxxx.xxxxXxxx.xx` | `xx.xxXXXxxxx..xX` | | | |

### hardcore (Maureen réanalysée à 215,3)

| morceau | BPM | sub | mid | high | sync | swing | pulse |
|---|---|---|---|---|---|---|---|
| maureen_-_kompet_x_jiggle | 215.3 | `...XXxXx...XXXXx` | `XxxXX.xXXxXxXxxx` | `xXXXX.xXXxXXxxXx` | 0.59 | 0.72 | 0.96 |
| mad_dog_-_wild_for_the_night_mutation_ep | 161.5 | `xxX..xX..xX..XX.` | `XxxxXx..Xxx.XX..` | `XxX...X.x.X.xxX.` | 0.52 | 0.18 | 0.96 |
| **moyenne (2)** | | `..xXxxX..xxxxXX.` | `XxxXX.xxXxx.XXxx` | `XXXXX.XxXxXxxxX.` | | | |

### hard_techno (grabs du lot 3)

| morceau | BPM | sub | mid | high | sync | swing | pulse |
|---|---|---|---|---|---|---|---|
| beauz_-_bel_mercy_beauz_hard_techno_remi | 161.5 | `.XxxxxxXxx..xXx.` | `x.Xx.xXX...xxXxx` | `.xX.XxXxx.X.xXX.` | 0.64 | 0.37 | 0.91 |
| sara_landry_shlmo_-_play_with_me | 160.7 | `X...X...X...X.x.` | `XxXXx.xXXx.XX.xx` | `x.XXx.XxxxXxX.Xx` | 0.50 | 0.75 | 0.92 |
| 999999999_-_300000003 | 136.0 | `Xx.X.xx.X.XXxx.x` | `x..xxx.xX..Xx..X` | `X.xxXXXXXX.XXXX.` | 0.60 | 0.64 | 0.88 |
| i_hate_models_-_daydream | 136.0 | `X.XxX.x.X.xxX..x` | `X..Xxx.Xx..Xxx.X` | `XxxxxXx.xXXxxXxx` | 0.52 | 0.55 | 0.92 |
| **moyenne (4)** | | `Xx.xx.x.X..xXx.x` | `X.xXxxxXx..Xxx.X` | `X.XxxxXxXxxxXXXx` | | | |

### schranz (grabs du lot 3)

| morceau | BPM | sub | mid | high | sync | swing | pulse |
|---|---|---|---|---|---|---|---|
| chris_liebing_andre_walter_-_american_ma | 133.9 | `XXxxX.X.Xxx.X.X.` | `xX.X.X.XXx.XXxXx` | `xX.X.X.XxXxXxxxX` | 0.69 | 0.52 | 0.90 |
| dj_rush_-_motherfucking_bass | 136.0 | `X.xxXxx.XxXXxxx.` | `X.xxxx.XX.xxxxxX` | `X.xxxX.X.x.X.x.X` | 0.58 | 0.64 | 0.95 |
| **moyenne (2)** | | `XxxxX.x.XxXxX.X.` | `Xx.XxX.XXx.xxxxX` | `xx.X.X.Xxx.Xxx.X` | | | |

### dnb, dubstep, techno lente

| style | morceau | BPM | sub | mid | high | sync | swing | pulse |
|---|---|---|---|---|---|---|---|---|
| dnb | dimension_-_uk | 172.3 | `.xX.....xxXx..xx` | `xXX..XXxxxXX.XXx` | `xx.x.XX..x.X.xXx` | 0.70 | 0.44 | 0.94 |
| dnb | document_one_-_1964 | 172.3 | `x.xXx..x...x..xX` | `XXXxxx..xXXxxxXX` | `XXx.....XXXXXXXX` | 0.66 | 0.58 | 0.95 |
| dnb | tim_reaper_-_scorched_earth_a2 | 161.5 | `XX...XXXxx...xxX` | `xX.xXXXxXX.Xx...` | `xX..XXXXxXxxx.xX` | 0.67 | 0.42 | 0.89 |
| dnb | noisia_-_the_hole_pt_1 | 165 | `X.X..xxX.xXxxxxx` | `X.x.xx...X.x.x..` | `X.xxxX...X....x.` | 0.59 | 0.34 | 0.94 |
| dnb | dizrupt_mkjay_-_room_service | 172.3 | `X......xx.X.x..x` | `X.xXX.X.XXXXx.xX` | `x.xxx.xxXx.X..x.` | 0.52 | 0.76 | 0.92 |
| dnb | **moyenne (5)** | | `Xxx..xxxx.x...xX` | `XxxxxxX.xXxX.xxx` | `XxxxxxxxxXxX.xXx` | | | |
| dubstep | 2hot2play_-_keep_the_balance | 152.0 | `XXx.xXx.XXx.XX..` | `Xx..xxXxXxx.XxXx` | `X..XX.xXX..XX..X` | 0.49 | 0.45 | 0.93 |
| dubstep | densha_crisis_-_monster | 152.0 | `xxx..X.xXxXx..xx` | `.x.xxX.X.XxX.x.x` | `.xxxXXXXxXxx.x.x` | 0.75 | 0.47 | 0.92 |
| dubstep | excision_downlink_-_resistance | 152.0 | `x...X...x...x...` | `X..Xx...X..Xxx..` | `X.xXx..xX..Xxx.x` | 0.39 | 0.73 | 0.96 |
| dubstep | utk_-_kaiono | 152.0 | `X...X...X...X...` | `X.xXX.XxX..xX.Xx` | `x..X..xXx.xXx.xx` | 0.44 | 0.86 | 0.94 |
| dubstep | **moyenne (4)** | | `X...Xx..Xxx.X...` | `Xx.xxxxxXxxxXxxx` | `x..XxxxXx..Xx..x` | | | |
| techno lente | polar_inertia_-_hell_frozen_over | 129.2 | `.xXXXX.xxXx.xxxx` | `.xXXXXXXxXx.xXXx` | `XXX.xXXx.xX.x...` | 0.81 | 0.50 | 0.94 |
| techno lente | kangding_ray_-_amber_decay | 123.0 | `XXXXxXXXxxXX.xXX` | `xXx..xx..xx.xXxx` | `.XxXx.Xx..x.x..x` | 0.74 | 0.48 | 0.94 |

### Passe par mesure — `kt_kick_bars.py` (rebond, halte, roulements)

Le repliage sur 16 pas moyenne les mesures et cache tout ce qui a une
période de 2 à 4 mesures. `scripts/kt_kick_bars.py <slug>` lit le stem
drums (sans stem, la basse en contretemps compte comme un kick : résultat
inutilisable), prend la grille de beats de la bank Digitakt si elle existe
(re-suivie sur le kick du stem, décision 7.B ; sinon la grille fixe du
sidecar, dont 1 % d'écart de tempo fait dériver d'une croche en 12 mesures
et fabrique de faux « décalages »), détecte l'attaque du kick dans
35-130 Hz et imprime 8 croches par mesure, puis la séquence des mesures :
T sur les temps, E décalé d'une croche, R roulement, m mixte (rebond),
_ vide.

| Morceau | Grille | T | E | R | m | _ | Lecture |
|---|---|---|---|---|---|---|---|
| Kodaman x Mosmoz x Adharaa, *Smash* (156,6) | bank | 64 | 0 | 10 | 19 | 18 | halte de 2 temps à chaque phrase de 4, rebond en roulement de 4 croches autour du 1, roulement long au peak ; une passe sur la grille fixe à 152 donnait E 21, artefact de dérive |
| Kodaman, *Béton* (161,5) | bank | 53 | 0 | 22 | 28 | 34 | même recette : halte `..X.X.X.` en tête de phrase, rebond `X.X.X.XX \| XXX.X.X.` autour du 1, deux roulements longs de 6 à 8 mesures (31-38, 39-44) ; sur la grille fixe du sidecar la passe donnait E 17 |
| Floxytek, *Roots* (161,5, bank générée le 2026-10-15) | bank | 81 | 0 | 0 | 17 | 75 | four-on-floor droit, pas de roulement, rebonds rares |
| Floxytek, *Micro Tribe* (161,5, bank générée) | bank | 36 | 0 | 9 | 35 | 56 | roulements à accents alternés `XxXxXxXx` à l'intro, beaucoup de mesures mixtes ; sur la grille fixe la passe donnait E 13 ; mesures 97 à 136 vides parce que Demucs y range le kick dans le stem bass |
| Tekotak, *L'okapi* (172,3, stems et bank générés le 2026-10-15) | bank | 168 | 0 | 7 | 31 | 37 | cycle de 4 mesures `X.X.X.X. \| XxX.X.X. \| X.X.X.X. \| XXX.X.X.` : doublé sur le « et » du 1 toutes les 2 mesures (52 écarts de 2 sur 80 occurrences), accentué toutes les 4 ; halte long `X....... \| ..X.X.X.` toutes les 8 mesures ; roulement de fin de phrase `.xXXXXX.` avec une croche vide avant le 1 |

Sans stem (Area 23, Apre, Liberté Naturel) : non analysables, la basse
compte comme un kick. Les passes sur grille fixe donnaient 13 à 26 mesures
« décalées » chacune : toutes artefacts. Détail dans [[01-kt-style-tribe]],
qui ajoute le profil du kick et du rumble des cinq morceaux avec stems
(`scripts/kt_kick_profile.py <slug> <mesure> <mesure>` : enveloppe,
hauteur de la queue, spectre, saturation, click, rumble par stem) : trois
architectures du grave, kick-sub écrêté sans rumble chez Floxytek, kick
saturé plus rumble en bosse chez Kodaman, kick de médiums et sub tenu par
la basse chez Tekotak.

### Lecture rapide (à confirmer à l'oreille)

- **Tribe, acid core, tekno** : sub en four-on-floor net (`X...X...`), ou
  `X.x.X.x.` quand la basse en contretemps de croche passe sous 200 Hz ;
  mid et high chargés sur les pas 4, 8, 12, 16 (le « a » avant le temps) :
  le `swing` de 0,7 à 0,95 dit que **l'ornement tribe anticipe le temps**
  plutôt qu'il ne shuffle. Argument pour KT3 et KT10.
- **DnB** : sub cassé, syncope 0,6-0,7, high quasi continu : la grille
  16 pas « voit » le break (KT4, KT18).
- **Dubstep à 140-152** : sub rare (`X...............` chez Excision) ou
  four-on-floor quand le morceau est en fait un tekno (UTK) : le tag genre
  de la library est bruité, trier à l'oreille avant KT18.
- **Techno lente (Polar Inertia, Kangding Ray)** : sub dense et syncope
  0,8 : le repliage par maximum n'a pas trouvé de downbeat franc ; ces
  signatures ne servent pas de référence (KT14, KT15).
- **Frenchcore (4 morceaux à 198,8)** : sub plein entre les kicks chez Sefa
  (`X.xXX.xXx.xXx..X` : kick puis coups sur les pas 3-4 de chaque temps, la
  basse offbeat `.xxx` vue à moitié) ; `sync` 0,64-0,71, le plus syncopé des
  styles cœur ; `swing` partagé (Sefa 0,87, Maissouille 0,85 contre Dr.
  Peacock 0,39, Imperials 0,26). Harmonie : Dr. Peacock alterne Bm et B5 (la
  tierce apparaît, portée par le kick), Sefa enchaîne B, G#, A, C# (i, bVI,
  bVII en quintes nues : la progression frenchcore), Maissouille G5 / Gdim /
  C#5 (triton). Argument pour KT12.
- **Hard techno (4 morceaux)** : Beauz était l'exception. Sara Landry
  `X...X...X...X.x.` net avec `swing` 0,75, 999999999 0,64, I Hate Models
  0,55 : trois sur quatre anticipent comme le tribe ; seule la pression
  (sub plein, `sync` 0,50-0,64) les distingue. Harmonie : demi-tons et
  diminués sur pédale (Sara Landry E phrygien `Fsus2 Fm Gsus2 F#m`,
  999999999 G# pédale et Dsus2 au triton, IHM G#dim / Am). KT13 recalée.
- **Schranz (2 morceaux, 134-136 lus, tempo à vérifier)** : sub roulant
  (`XXxxX.X.Xxx.X.X.`, `X.xxXxx.XxXXxxx.`), `sync` 0,58-0,69 ; Liebing en
  pédale G5 / Gsus2 phrygienne. Boucles roulantes confirmées.
- **Manques dans la library** (état du 2026-10-15 matin) : un seul hard
  techno, un seul hardcore, pas de frenchcore ; comblé pour le lot 3 (voir
  « Grabs du lot 3 »). Restent dub techno, hypnotique, industrial, electro,
  trance / psy, à grabber avant le lot 4.

### Grabs du lot 3 (2026-10-15)

Neuf requêtes lancées par `grab.py --analyze-quality` ; la recherche libre a
retenu quatre mauvais candidats (un set complet de 2 h de Sara Landry, un
titre sans rapport pour « 999999999 - X-TR-AM », « Bangbop » à 129 BPM pour
Chris Liebing, et une remix de Maissouille pour « The Sickest Squad -
Bounce »), retirés ou remplacés à la main. Retenus et ajoutés à `STYLES` :

| Style | Morceau | BPM library | Remarque |
|---|---|---|---|
| frenchcore | Dr. Peacock, *Trip to Russia* (ft. Cyclon) | 198,8 | sidecar d'abord lu à 100,4 (moitié), réanalysé avec le tempo de la library |
| frenchcore | Sefa, *Leven is Lijden* | 198,8 | idem |
| frenchcore | Imperials, *Ravage* | 198,8 | pris pour « Billx - Ravage » ; frenchcore à 199, gardé |
| frenchcore | Maissouille & Kriptonic, *Rock the Beat* (The Sickest Squad remix) | 198,8 | pris pour « Bounce » ; frenchcore, gardé comme seul proxy bouncy |
| hard techno | Sara Landry & Shlømo, *Play With Me* | 161,5 | remplace le set complet |
| hard techno | 999999999, *300000003* | 136,0 | tempo sans doute lu en dessous (à l'oreille) |
| hard techno | I Hate Models, *Daydream* | 136,0 | acid trance / hard techno 2017 |
| schranz | Chris Liebing & André Walter, *American Madness* | 136,0 | remplace « Bangbop » ; tempo à vérifier |
| schranz | DJ Rush, *Motherfucking Bass* | 136,0 | SoundCloud AAC 160 |

Restent à grabber avant le lot 4 : dub techno, hypnotique, industrial,
electro, trance / psy (2 ou 3 chacun). Piège constaté : une requête
« Artiste - Titre » dont le titre n'existe pas sur YouTube renvoie un set ou
un titre voisin avec un `match` de 60-70 % ; passer par `--dry-run` d'abord.

## Passe harmonique — gamme et accords par style

Commande : `python scripts/kt_signatures.py --harmony` (mêmes morceaux que
ci-dessus). Lecture : gamme détectée par `analyzer.harmony` sur le sidecar
(score, « incertain » = marge inférieure à 0,05 entre les deux premières
candidates ; la pentatonique majeure détectée est souvent la relative de la
mineure) et accords distincts de la section principale (`5` = quinte nue,
`sus2`, `dim`, `N` ignoré). Sortie du 2026-10-15, consommée par KT5-KT8 :
sur 32 morceaux analysés, 17 incertains, 25 pentatoniques ou blues, 27 avec
des accords `5` ou `sus2` dans la section principale.

### tribe

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| floxytek_-_micro_tribe | F phrygien | 0.61 | Fsus2 Csus4 Fsus2 F5 Fsus2 F Fsus2 F5 |
| floxytek_-_roots | C blues | 0.77 (incertain) | Bdim Fsus4 F |
| kodaman_-_beton | D pentatonique mineure | 0.81 | D5 |
| area_23_-_indian_tribe_acidcore | C majeur (ionien) | 0.60 (incertain) | C5 A#sus2 Adim Gdim Fm C5 F5 C5 |
| apre_-_contrast | F pentatonique mineure | 0.63 (incertain) | D#sus2 |
| liberte_naturel_-_tracknard | E pentatonique majeure | 0.59 (incertain) | F5 |
| tekotak_-_lokapi | A# pentatonique majeure | 0.55 (incertain) | Bdim Bsus2 Esus2 Bsus2 B5 |

### acidcore_mental

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| six_ou_sept_-_acid_pirate_vendetta_acidc | B blues | 0.86 | E5 F5 |
| nailik_hypnotik_-_nailik_le_renard_de_la | A# pentatonique mineure | 0.63 (incertain) | A5 |
| diuko303_-_diuko_mirages | sans analyse |  | — |
| captain_303_-_acidcore_captain_303_human | C pentatonique mineure | 0.55 (incertain) | B5 |
| luche_-_whispers_farfa_d_digital_ep_10 | G# mineur harmonique | 0.60 | G#sus2 G#5 G#sus2 G#5 |
| spice_up_teksa_vorteks_-_soldiers | E pentatonique majeure | 0.87 | E Bsus4 E5 |
| ktc_smk_-_ktc_cykada_free_download | C# blues | 0.58 (incertain) | G5 G Cm G5 |
| berio_-_path | G pentatonique majeure | 0.58 (incertain) | C#5 F#sus2 C#5 G#sus2 C#5 F#sus2 C#5 G#5 |

### tekno_rapide

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| unkomun_-_akira | D# pentatonique majeure | 0.63 (incertain) | — |
| ciklo_-_vrech | G# pentatonique mineure | 0.64 (incertain) | — |
| moldetek_-_cybertekno_forthcoming_on_cc_ | G# pentatonique mineure | 0.92 (incertain) | D#dim C#m D#dim E |
| neurotribe_kokko_-_neurotribe_vs_kokko_c | F# pentatonique mineure | 0.63 (incertain) | Esus2 F5 Esus2 F5 Esus2 F5 Esus2 F5 |
| a_laan_-_live_extract_big_brother_is_rav | G# pentatonique mineure | 0.63 (incertain) | Gsus2 F#sus2 |
| axolotl_-_remix_psylotribe_lemon_preview | sans analyse |  | — |

### frenchcore

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| dr_peacock_-_trip_to_russia_ft_cyclon | B pentatonique mineure | 0.62 | Bm B5 Bm B5 Bm |
| sefa_-_leven_is_lijden | B pentatonique majeure | 0.56 | Bsus2 G#m G#5 A C#5 Bsus2 B5 Bsus2 |
| imperials_-_ravage | F locrien | 0.75 (incertain) | Asus2 A#sus2 A# Bm E5 C E5 Fm |
| maissouille_kriptonic_-_rock_the_beat_fe | G# pentatonique mineure | 0.61 (incertain) | G5 Gdim C#5 Gdim G5 Gdim C#5 Gdim |

### hardcore

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| maureen_-_kompet_x_jiggle | D blues | 0.79 | C#5 C#sus2 C#5 C#sus2 C#5 Csus2 D5 C#5 |
| mad_dog_-_wild_for_the_night_mutation_ep | G mineur harmonique | 0.69 | Gsus2 G5 Dsus4 G5 D G5 Gsus4 Gsus2 |

### hard_techno

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| beauz_-_bel_mercy_beauz_hard_techno_remi | B blues | 0.82 | E5 E E5 G#dim E Fdim E G#dim |
| sara_landry_shlmo_-_play_with_me | E phrygien | 0.57 (incertain) | Fsus2 Fm Gsus2 F#m |
| 999999999_-_300000003 | A pentatonique mineure | 0.65 (incertain) | G#sus2 G# G#sus2 G# G#sus2 G# Dsus2 |
| i_hate_models_-_daydream | C# locrien | 0.83 (incertain) | G#dim Am G#dim |

### schranz

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| chris_liebing_andre_walter_-_american_ma | G phrygien | 0.78 (incertain) | G5 Gsus2 G5 Gsus2 G5 Gsus2 G5 Gsus2 |
| dj_rush_-_motherfucking_bass | G# pentatonique majeure | 0.61 (incertain) | F5 Gsus2 Dsus2 G# A#5 |

### dnb

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| dimension_-_uk | C# lydien | 1.11 | F#5 Fsus2 Bsus4 C#dim Csus4 Bsus4 Csus4 A#sus2 |
| document_one_-_1964 | D# pentatonique mineure | 0.84 | D#5 D#m D#5 D#m D#5 D#m D#5 D#m |
| tim_reaper_-_scorched_earth_a2 | D blues | 0.71 (incertain) | G Gsus2 G A#m G#dim G A#m G |
| noisia_-_the_hole_pt_1 | E pentatonique mineure | 0.96 | E E5 E Esus2 E Em Esus2 E |
| dizrupt_mkjay_-_room_service | C# pentatonique majeure | 0.56 | F#5 C#sus2 F#5 C#sus2 F#5 C#sus2 F#5 C#sus2 |

### dubstep

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| 2hot2play_-_keep_the_balance | F blues | 0.73 | Fm |
| densha_crisis_-_monster | F mineur mélodique | 0.74 | E Am G#sus2 A#5 Gm Dsus4 Bdim |
| excision_downlink_-_resistance | F pentatonique mineure | 0.56 (incertain) | D#dim F#sus2 Fsus2 F#sus2 Gdim Am C#sus2 E5 |
| utk_-_kaiono | E pentatonique majeure | 0.58 (incertain) | C#m Esus2 C#m A5 |

### techno_lente_dub

| morceau | gamme détectée | score | accords (section principale) |
|---|---|---|---|
| polar_inertia_-_hell_frozen_over | E mineur harmonique | 0.64 | D#sus2 Esus4 D#sus2 Em D#sus2 Em D#sus2 |
| kangding_ray_-_kangding_ray_amber_decay | E mineur (éolien) | 0.93 | D#5 E5 |

## Avancement

| Lot | Contenu | Statut |
|---|---|---|
| 1 | KT1-KT4 socle rythmique | fait le 2026-10-15 (draft, exercices à jouer) |
| 2 | KT5-KT9 socle harmonique et forme | fait le 2026-10-15 (draft, exercices à jouer) |
| 3 | KT10-KT13 styles cœur | fait le 2026-10-15 (draft) ; grabs frenchcore / hard techno / schranz faits, KT12-KT13 recalées le soir même |
| 4 | KT14-KT19 styles connexes | à venir (grabs avant) |
