---
tags: [digitakt, veille, live, curation]
updated: 2026-10-07
status: rédigé (lots 1 et 2)
---

# Veille — techniques de live tekno à creuser

Liste **candidate** issue d'une recherche web du 2026-10-07, à curer avant
rédaction. Pour chaque piste : cocher la piste à transformer en fiche KB,
cocher les vidéos à garder, rayer ou supprimer le reste. Les titres viennent
des résultats de recherche : **aucune vidéo n'a été visionnée**, la
pertinence est à juger à l'écoute.

**Périmètre matériel** : Digitakt II seule, ou Digitakt II + Mac via
Overbridge (DAW, VST d'effets et de synthé). Pas d'autre machine (Octatrack,
Syntakt, Digitone, Rytm, TB-03, table DJ…). Une vidéo DT1 est gardée quand
le geste est identique sur DT2 ; une vidéo « machine non précisée » est à
vérifier au visionnage.

Chaque piste indique ce qu'elle apporterait par rapport à
[[doctrine]] et aux fiches [[kb/_index|KB]] existantes.

---

## A. Transitions et arrangement en live

### [x] A1. Patterns de transition dédiés → [[kb/fiches/4-set-live/02-patterns-chaines]]

Intercaler des patterns pont entre deux morceaux, organiser les banks en
4 × 4 (4 patterns = 1 morceau). Complète doctrine §2 (slots) et §13
(jonctions).

- [x] [3 steps to make your musical transitions more impactful](https://www.youtube.com/watch?v=lqz_ptoYzd4)
- [x] [Gearspace — Live techno transitions](https://gearspace.com/threads/live-techno-transitions.965788/) (forum)

### [x] A2. Live looping et resampling du main en jeu → [[kb/fiches/4-set-live/05-live-looping]]

Resampler les dernières mesures de la sortie pour triturer la boucle ou faire
le pont vers le morceau suivant (`SRC` = MAIN, `R.LEN` = 64). Nouveau par
rapport à la KB, où le sampling n'est vu qu'en préparation.

- [x] [My favorite trick for live looping with Digitakt II](https://www.youtube.com/watch?v=uNrHomI0YB4)
- [x] [Techno jam live with Digitakt (mute tracks, infinite loops, LFO)](https://www.youtube.com/watch?v=FNF6S-oNCiM)

## B. Son : kick, rumble, distorsion

### [x] B1. Rumble sur Digitakt (comparer à la recette doctrine §9) → [[kb/fiches/3-sons-transitions/09-rumble-grave]]

Recettes concurrentes de la nôtre, pour valider ou amender §9.

- [x] [Techno rumble kick tutorial / Elektron Digitakt jam (Almec Beats #27)](https://www.youtube.com/watch?v=eqXsdujBUoQ)
- [x] [Techno kick with rumble — Digitakt](https://www.youtube.com/watch?v=lfKkU0DWYy0)

### [x] B2. Kick mental / acidcore fabriqué en VST puis échantillonné → [[kb/fiches/3-sons-transitions/11-kick-mental-vst]]

Fabriquer le kickbass mental au Mac (synthé VST + distorsion), puis le
charger dans la DT2 nommé avec sa note (doctrine §11). Le cœur du son
mental, absent de la KB. *Vérifier les plugins utilisés* (Serum 2, BazzISM,
Kick 2 : payants ou non, déjà installés ou non).

- [x] [#35 Tekno tutorial : make a mentalcore kick like Teksa](https://www.youtube.com/watch?v=8QSzn8qP-to)
- [x] [#36 Tekno tutorial : ultimate acidcore & gabber kick in Serum 2](https://www.youtube.com/watch?v=C79Vux5iSIQ)
- [x] [How to make acidcore / mentalcore kick bass in 7 min (Ableton, FR)](https://www.youtube.com/watch?v=H5GSTi9U8ck)
- [x] [Hardcore techno kicks (no bullshit tutorial)](https://www.youtube.com/watch?v=12SVqssNbrI) (outil non précisé)

### [x] B3. Techniques hard techno spécifiques à la DT2 → [[kb/fiches/3-sons-transitions/09-rumble-grave]]

- [x] [Essential hard techno techniques with the Digitakt II](https://www.youtube.com/watch?v=N2xsQEeRinA)

## C. Rythme

### [x] C1. Polymétrie pour le groove tribe → [[kb/fiches/2-patterns/07-polymetrie]]

Longueurs de track différentes (3, 5, 7, 12, 14 contre 16), motifs qui se
décalent sur plusieurs mesures. Doctrine §12 le cite comme outil, sans
recette. Recoupe [[kb/fiches/1-cadre/04-page-setup]] et [[kb/fiches/2-patterns/05-euclidien]].

- [x] [3-5-7 polymeter — Digitakt](https://www.youtube.com/watch?v=qQF71MdaQ-Y)
- [x] [Digitakt polyphonic and polymetric demo](https://www.youtube.com/watch?v=cBjD0ReQ72Q)
- [x] [Get the max out of 1 pattern (Digitakt tutorial #8)](https://www.youtube.com/watch?v=bynEIvTpydA)
- [x] [How to keep your boring loop endlessly spicy with polymeters](https://www.youtube.com/watch?v=0SPaGLLlBsM) (machine non précisée)

### [x] C2. Breaks et slice pour les ouvertures DnB / jungle → [[kb/fiches/3-sons-transitions/10-slice-breaks]]

Machine Slice (OS 1.15+), chopper un amen, séquencer les slices : pour les
parties DnB du set (doctrine §13). Recoupe [[kb/fiches/3-sons-transitions/02-machines-src]].

- [x] [Live Dispatch : diving into Digitakt II's Slice machine (Elektron)](https://www.youtube.com/watch?v=LYqHfMtR28U)
- [x] [Hardware only jungle track breakdown // chopping breakbeats on the Digitakt](https://www.youtube.com/watch?v=Ww-NpzbYFpY)
- [x] [Digitakt tutorial #1 : breakbeat science](https://www.youtube.com/watch?v=99XWrvT7y9Y)
- [x] [Amen-break junglism on Elektron Digitakt](https://www.youtube.com/watch?v=bb0oJ1H-W-c)

## D. Outils de performance de la DT2

### [x] D1. Trig parameters et Perform Kit en jeu → [[kb/fiches/3-sons-transitions/08-fill-conditions]], [[kb/fiches/4-set-live/04-perform-kit-temp-save]]

Lock trigs posés en réserve et convertis en note trigs en jeu ; Control All
sur la probabilité pour vider le kit d'un geste avant un reload (astuce de
forum à tester). À rattacher à [[kb/fiches/3-sons-transitions/08-fill-conditions]] et
[[kb/fiches/4-set-live/04-perform-kit-temp-save]].

- [x] [Digitakt II trig parameters explained (full tutorial)](https://www.youtube.com/watch?v=ajhX48LWIo0)
- [x] [Perform Kit mode, quirks and tips (Digitakt / Digitone 2)](https://www.youtube.com/watch?v=PNtuCAqFnqs) (geste commun aux deux)

## E. Digitakt II + Mac : Overbridge, DAW, VST

### [x] E1. Overbridge en live : multipiste et effets VST par track → [[kb/fiches/5-midi/04-overbridge-live-vst]]

Streamer les 16 tracks dans le DAW, traiter certaines tracks avec des VST
(delay dub, distorsion, sidechain plus fin que le compresseur interne),
enregistrer le set en multipiste (doctrine §6, principe 12). Prolonge
[[kb/fiches/5-midi/03-audio-routing-overbridge]], qui ne couvre que la configuration.

- [x] [Elektron finally dropped Overbridge for Digitakt 2 // Ableton setup tutorial](https://www.youtube.com/watch?v=i_MjSIeomwM) (DT2)
- [x] [Multitrack recording with Elektron Overbridge](https://www.youtube.com/watch?v=VP2HDXqbGj8)
- [x] [Recording Digitakt into Overbridge — how to control your FX](https://www.youtube.com/watch?v=Frpqf3MnPH8) (DT1)
- [x] [Configuring Overbridge for Digitakt in Logic Pro with FX](https://www.youtube.com/watch?v=EosDRHyf0Ug) (DT1, Logic)
- [x] [Using automation to control Digitakt via Ableton Live and Overbridge](https://www.youtube.com/watch?v=t7mig0QU0qI) (DT1)

### [x] E2. Tracks MIDI de la DT2 vers des synthés VST (acid line) → [[kb/fiches/5-midi/05-midi-vst]]

Séquencer depuis la DT2 un synthé VST sur le Mac (émulation 303 pour la
ligne acid de la track 10, ou nappe polyphonique pour les accords du §11,
la DT2 restant monophonique par track audio). Le retour audio passe par
Overbridge. Prolonge [[kb/fiches/5-midi/02-tracks-midi]].

- [x] [Digitakt — the MIDI tracks](https://www.youtube.com/watch?v=ZyFY0o44DK8) (DT1)
- [x] [Sequencing MIDI on the Digitakt? As good as a software DAW?](https://www.youtube.com/watch?v=6qn-KMwLjj8) (DT1)
- [x] [The best free TB-303 / acid plugin? 5 of the best, reviewed](https://www.youtube.com/watch?v=sptDyCMqq8o)
- [x] [Découverte du plugin Acid V — Arturia (émulation TB-303)](https://www.youtube.com/watch?v=zseHGJg1ugI) (payant, FR)
- [x] [How to make a TB-303 acid line in Ableton Live (stock plugin)](https://www.youtube.com/watch?v=P_gpsUKY3ng)

## F. Écoute : lives tekno (inspiration, pas de fiche) → [[../inspirations/sets]]

À regarder comme matériau, pas comme tuto : partitions de mutes, tempos,
gestes. Le matériel joué n'a pas d'importance ici. Candidats pour
`digitakt.py` si une version audio existe.

- [x] [Dave Mech live @ About Blank Berlin (Digitakt II)](https://www.elektronauts.com/t/dave-mech-live-about-blank-berlin/232158)
- [x] [Live tekno hardware : mental acid tribe](https://www.youtube.com/watch?v=c3ob6SSKbDE)
- [x] [Foatwenti3 — Mental Disorder (hardware live set)](https://www.youtube.com/watch?v=XXizN2wS-gk)
- [x] [Alien J — underground acid tribe live set](https://www.youtube.com/watch?v=W9zIOAlL3tA)

---

## Pistes écartées (à repêcher si besoin)

- **Hors périmètre matériel** (retirées le 2026-10-07) : transitions et
  impro multi-machines (Octatrack, Syntakt, Digitone, Rytm), rumble sur
  Octatrack / Rytm / SP1200, polymétrie Syntakt, envois dub sur table DJ,
  setups live avec TB-03 ou second groovebox.
- **Transitions de tempo** : les résultats sont des tutos DJ (platines), pas
  de méthode groovebox au-delà de ce que dit déjà doctrine §13.
- **Formations payantes** (Tutorial Experts 21 h, Gumroad) : non évaluables
  sans achat.
- **Spiral Tribe / Crystal Distortion** : peu de contenu technique en ligne ;
  le côté culture est déjà dans [[../refs/free-tek-sources]].

#digitakt #veille #live
