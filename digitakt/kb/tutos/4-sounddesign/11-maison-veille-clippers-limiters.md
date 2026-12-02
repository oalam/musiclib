---
tags: [digitakt, kb, tutos, samples, sounddesign, veille]
theme: Veille clippers et limiters (natifs Live Intro, gratuits, payants, à coder) et leur place dans la chaîne de sound design
lot: 4
ordre: 10
source: "échange de travail du 2026-11-24, comparatifs web lus le même jour"
auteur: Tom (question), veille rédigée depuis des comparatifs de blogs, rien d'écouté
modele: DT2
stack: [Ableton Live 12 Intro, Saturator, Limiter]
parent: 01-maison-sounddesign-grave-live
statut: draft
updated: 2026-11-24
---

# Veille : clippers et limiters pour le sound design

**En une phrase** : le clipper est un outil de **timbre** qui se cale tôt,
sur le kick et le rumble ; le limiter n'entre pas dans le rendu des
samples (plafond à -6 dBFS tenu au fader, [[../../../doctrine-samples]],
« Niveaux ») et ne sert qu'en sécurité d'écoute ou, plus tard, pour un
morceau entier.

Rien de cette liste n'a été installé ni écouté. Les prix viennent de
comparatifs de blogs de 2026, *à vérifier chez l'éditeur avant achat*.

## Chez nous : où ça se pose

| Outil | Place dans la chaîne | Règle déjà arbitrée |
|---|---|---|
| **Clipper** | sur la piste du son (KICK, RUMBLE, kickbass), après la mise en forme et la saturation, avant la mesure SPAN / Pro-Q | un seul étage de clip par son, les artefacts s'empilent ; le Saturator en Soft Clip de la chaîne de sortie « rattrape une crête, jamais pour grossir » ([[04-maison-grave-kick]]) |
| **Limiter** | hors de la chaîne de rendu | crête au-dessus de -6 dBFS : baisser le fader plutôt que d'ajouter un limiteur ([[04-maison-grave-kick]], [[08-maison-grave-rendu-dt2]]) ; rendu sans normalisation ni limite |
| **Limiter** (seul usage retenu) | sur le Master de Live, en sécurité d'écoute | ne doit jamais travailler pendant un rendu |

Conséquence : la question « quel limiter » ne se pose pas pour les
samples. La question utile est « quel clipper pour le caractère du kick
et du rumble », et si le Saturator natif suffit.

## Déjà dans Live Intro

- **Saturator** : courbes d'écrêtage dur et doux, Soft Clip en sortie.
  C'est le clipper natif, déjà dans la chaîne de sortie du kick. Pas
  d'oversampling réglable comme sur un clipper dédié (*à vérifier* : mode
  haute qualité du device).
- **Limiter** : inclus, suffisant comme sécurité d'écoute.
- **Absents d'Intro** : Glue Compressor, Drum Buss, Roar, Max for Live
  (Suite seulement). Lu sur le comparatif d'éditions d'Ableton, qui
  affiche désormais Live 13 : *à recouper pour Live 12*, mais cohérent
  avec le hub ([[01-maison-sounddesign-grave-live]] §1).

## Clippers gratuits

| Plugin | Intérêt | Limite |
|---|---|---|
| **Venn Audio Free Clip 2** | 6 courbes du dur transparent au doux, oversampling jusqu'à 32x, sans compte, VST3 / AU | pas de multibande |
| **Kazrog KClip Zero** | moteur du KClip 3, réglage continu dur → doux | un seul mode |
| **PeakEater** | open source, 6 fonctions d'écrêtage, oversampling 2x à 32x, VST3 / AU / CLAP | interface plus brute |
| **Initial Clipper 2** | soft clipper simple | compte obligatoire |
| **Kilohearts Clipper** | simple, réglage de knee | pensé pour l'écosystème Kilohearts |

Sortis en 2026, repérés mais non évalués : Analog Obsession RazorClip,
Novonotes SnapClip, quietformat SURVIVE.

## Clippers payants

| Plugin | Prix indicatif | Pour quoi |
|---|---|---|
| **SIR StandardCLIP** | ~25 $ | le plus transparent, oversampling jusqu'à 256x, modes hard / soft |
| **Kazrog KClip 3** | ~40 $ | 4 bandes, mid / side, 8 caractères (tube, tape, germanium…) |
| **Brainworx bx_clipper** | ~40 à 70 $ selon les sources | mid / side, orienté mastering |
| **Newfangled Saturate** | ~49 $ | écrêtage spectral, garde mieux l'équilibre tonal |
| **Schwabe Gold Clip** | 249 $ ou 25 $/mois | clipper de finition, disproportionné pour des samples |

## Limiters (pour mémoire)

Hors périmètre tant qu'il n'y a pas de morceau entier à finaliser.

- **Gratuits** : Limiter de Live, LoudMax (deux réglages), Limiter No.6
  (limiteur de crêtes, limiteur d'aigus, clipper, true peak), Kilohearts
  Limiter.
- **Payants** : FabFilter Pro-L 2 (~179 $, prix peut-être daté), TDR
  Limiter 6 GE (true peak, mesure R128), Signum BUTE Limiter 2, Nugen ISL.

## À coder soi-même

Sans Max for Live, trois voies :

1. **Python hors ligne**, à côté de `premaster.py` : suréchantillonner
   (4x à 8x), appliquer `clip` ou `tanh`, filtrer, redescendre.
   Reproductible et paramétrable par preset. Non cadré dans [[../../../../SPEC]] :
   à décider avant d'écrire une ligne.
2. **Lire du code existant** : PeakEater (open source) ; les clippers
   d'Airwindows (ClipOnly2, ADClip, ClipSoftly), *licence à vérifier*.
3. **Plugin temps réel** (JUCE, Faust) : projet à part, pas justifié par
   ce besoin.

## Recommandation

1. Rester à 0 € : essayer **Free Clip 2** sur KICK et RUMBLE, en
   comparaison directe avec le Saturator déjà en place, à niveau égal
   (crête recalée à -6 dBFS après le clip).
2. Ordre : mise en forme et saturation, puis clipper, puis mesure. Pas de
   limiter derrière.
3. N'acheter que si un manque s'entend : StandardCLIP pour la
   transparence, KClip 3 pour clipper le haut du kick sans toucher au sub.
4. Pro-L 2 : pas avant d'avoir un morceau entier à finaliser.

## À essayer (15 min)

Même kick de référence de la banque, trois rendus : Saturator Soft Clip
seul, Free Clip 2 en courbe dure, Free Clip 2 en courbe douce, chacun
recalé à -6 dBFS de crête et sur la ligne. Écoute dans le pattern par
Overbridge, puis noter ici lequel reste.

## Liens

- Hub : [[01-maison-sounddesign-grave-live]] ; chaîne de sortie du kick :
  [[04-maison-grave-kick]] ; rumble : [[05-maison-grave-rumble]] ; rendu :
  [[08-maison-grave-rendu-dt2]] ; niveaux : [[09-maison-premaster-samples]],
  [[../../../doctrine-samples]].

Sources (lues le 2026-11-24) :

- Ableton, comparatif des éditions : <https://www.ableton.com/en/live/compare-editions/>
- Bedroom Producers Blog, clippers gratuits : <https://bedroomproducersblog.com/free-vst-plugins/clipper/>
- Music Production Wiki, best clipper plugins : <https://musicproductionwiki.com/articles/best-clipper-plugins>
- Gearnews, best clipper plugins : <https://www.gearnews.com/best-clipper-plugins-studio>
- Equipboard, bx_clipper : <https://equipboard.com/items/brainworx-bx_clipper-plug-in>
- Unison, free limiter plugins : <https://unison.audio/free-limiter-plugins/>
- MixingGPT, best limiter plugins 2026 : <https://mixinggpt.com/blog/best-limiter-plugins-2026>
- Unison, soft vs hard clipping : <https://unison.audio/soft-clipping-vs-hard-clipping/>
- KVR, clipper et compresseur de bus : <https://www.kvraudio.com/forum/viewtopic.php?p=8939413>
