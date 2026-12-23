# Spec synthé « Dual VCO » — d'après le Syntakt et l'usage EZBOT

Date : 2026-12-23
Source d'usage : EZBOT, « The Nastiest Synth Engine On The Syntakt » (live stream 2 h 25), https://www.youtube.com/watch?v=2cj92xPZlwI
Source machine : manuel Syntakt (machine SY DUAL VCO, pages FLTR / AMP / LFO, piste FX) + fils Elektronauts sur le Dual VCO.

Légende de provenance :
- **[M]** = décrit par le manuel / la doc Elektron
- **[V]** = dit ou fait dans la vidéo (transcription auto, je n'ai pas vu l'écran : aucune valeur de potard n'est relevée)
- **[P]** = proposition de ma part pour rendre la spec codable (plages, DSP, défauts)

---

## 1. Ce qu'il faut reproduire (l'usage)

Le rôle du moteur dans la vidéo :

1. **Voix mono « analogique » à tout faire** : basse, drone, stab, lead — traité comme un monosynthé de studio. [V]
2. **Gros sons entre kick et snare** : notes de ~6 steps, release à zéro, posées dans les trous du beat (100–110 BPM, patterns de 8 mesures / 128 steps). [V]
3. **Configuration d'oscillateurs lockée par step** : le timbre change à chaque trig (p-lock sur CNFG). C'est le geste central. [V]
4. **FM + ring mod = zone préférée**, la plus « sale » ; overdrive par-dessus. [V]
5. **Tout le mouvement vient des LFO** (pas d'enveloppe de modulation dédiée) :
   - LFO rampe, mode TRIG → balance des oscillateurs (seul le début de la rampe est entendu sur chaque note) ; [V]
   - LFO → tune avec FADE, pour un mouvement de pitch en début ou fin de note ; [V]
   - LFO → detune ; [V]
   - LFO en « gate » rythmique, dont la vitesse et la phase sont lockées différemment selon les steps (multiples 24 / 32 cités) ; [V]
   - LFO très rapide → pan pour élargir en pseudo-stéréo ; [V]
   - LFO à fréquence audio (×2k BPM) sur un paramètre de timbre = FM supplémentaire. [V, fait sur une machine numérique, mais à garder]
6. **Bloc FX analogique commun** : pistes routées dedans, drive + filtre master, enveloppe inversée pour le ducking type sidechain. [V]
7. **Delay isolé** (répétitions filtrées pour ne pas salir le mix), reverb large. [V]
8. Manques exprimés : **un chorus**, un compresseur master, plus de 2 LFO, le detune individuel des voix d'un supersaw. [V] → à ajouter, voir §9.

---

## 2. Architecture d'une voix

```
            ┌────────┐
 note ─────►│ OSC 1  │──┐ (porteuse)
 bend env ─►│        │  │      ┌─────────────┐   ┌───────┐   ┌────────┐   ┌─────┐
            └────────┘  ├─────►│ INTERACTION │──►│ DRIVE │──►│ FILTRE │──►│ AMP │──► pan ──► sortie
            ┌────────┐  │      │ + / R / F / FR│  └───────┘   └────────┘   └─────┘        ├─► send delay
 detune ───►│ OSC 2  │──┘      └─────────────┘                  ▲            ▲           ├─► send reverb
            └────────┘         ▲ BAL                          env filtre   env amp       └─► bus FX (au choix)
              ▲ DEC2             
 DEC1 sur OSC 1
 2 LFO → n'importe quel paramètre (LFO2 → paramètres de LFO1)
```

- Voix **monophonique**. Prévoir N instances indépendantes (3 sur le Syntakt). [M]
- Ordre du signal : oscillateurs → overdrive → filtre multimode → ampli. [M]

---

## 3. Oscillateurs (page SYN)

| Param | Rôle | Plage proposée [P] |
|---|---|---|
| TUNE | Accord osc 1 [M] | −24…+24 demi-tons, pas 1 (fin au 1/100 avec modifieur) |
| DET | Accord osc 2 relatif à osc 1 [M] | −24…+24 demi-tons, résolution 1 cent |
| DEC1 | Décroissance du niveau d'osc 1 [M] | 1 ms…10 s exponentiel + INF |
| DEC2 | Décroissance du niveau d'osc 2 [M] | idem |
| CNFG | Formes d'onde + interaction [M] | 0…79, voir §3.2 |
| BEND | Profondeur d'une enveloppe de pitch à durée fixe ; renforce aussi le volume d'un court transitoire [M] | −100…+100 ; durée fixe ~30 ms [P] |
| BAL | Niveaux relatifs ; 0 = 50/50, négatif atténue osc 2, positif atténue osc 1 [M] | −64…+63 |
| OVER | Gain d'entrée de l'overdrive [M] | 0…127 |

DEC1 / DEC2 indépendants : en FM, DEC2 court = l'index de modulation s'effondre après l'attaque (attaque métallique, queue propre). C'est ce qui rend le moteur percussif.

### 3.1 Formes d'onde

- Osc 1 : **sinus, sinesaw**. [M]
- Osc 2 : **sinus, sinus asymétrique (skewed), triangle, sinesaw, dent de scie**. [M]

Définitions codables [P] (le manuel ne donne pas les formules) :
- `sinesaw` : mélange sinus + scie en phase, ex. `0.5*sin(φ) + 0.5*saw(φ)` ;
- `skewed sine` : sinus à phase déformée, `sin(2π · φ^k)` avec k ≈ 1.6 ;
- scie et sinesaw en polyBLEP.

### 3.2 CNFG — 80 configurations

2 ondes osc 1 × 5 ondes osc 2 × 4 interactions × 2 (avec / sans reset de phase au trig) = 80.

Interactions [M] :
- `+`  : mixage des deux oscillateurs ;
- `R`  : modulation en anneau ;
- `F`  : FM linéaire, osc 1 porteuse (le suivi de pitch n'est pas parfait) ;
- `FR` : FM + anneau (même défaut de suivi) ;
- `_`  : les oscillateurs repartent de phase 0 à chaque trig.

Attention : dans la vidéo, le petit point de l'icône est présenté comme de l'« oscillator sync ». D'après la doc c'est un **reset de phase au trig**, pas un hard sync osc 1 → osc 2. À coder comme reset ; un vrai hard sync serait un ajout (§9).

Encodage proposé [P] (l'ordre exact du Syntakt n'est pas documenté dans mes sources) :
```
cnfg = reset + 2 * (mode + 4 * (wave2 + 5 * wave1))
reset ∈ {0,1} ; mode ∈ {+,R,F,FR} ; wave2 ∈ 0..4 ; wave1 ∈ 0..1
```
Exposer aussi les 4 champs séparément : plus lisible, et lockables un par un.

### 3.3 Comportement de BAL selon le mode

Relevé communautaire (Elektronauts, « Syntakt Science Lab #6 ») :
- `R` : à gauche on entend la porteuse (osc 1), vers la droite le modulateur (osc 2) entre dans le mix ;
- `F` : le modulateur n'est jamais entendu, BAL devient l'**intensité de FM** ;
- `FR` : les deux comportements combinés.

Formules proposées [P], avec `b = (BAL+64)/127 ∈ [0,1]`, `e1`, `e2` = enveloppes DEC1 / DEC2 :
```
+  : out = (1-b)·e1·o1 + b·e2·o2                (équi-puissance en option)
R  : out = (1-b)·e1·o1 + b·(e1·o1 · e2·o2)
F  : f1 = f0 + I_max·b·e2·o2·f0 ;  out = e1·o1(f1)
FR : comme F, puis out = (1-b)·o1 + b·(o1·o2)·e1
```
- FM **linéaire en Hz, à travers zéro**, index max ~8 [P].
- Paramètre caché `fm_track_error` [P] : petit offset d'index dépendant de la note, pour retrouver le côté inharmonique ; 0 = FM propre.

### 3.4 Qualité audio [P]

- Suréchantillonnage ×4 du bloc oscillateurs + overdrive (FM, anneau et saturation créent du repliement).
- Dérive analogique : ±2 cents de bruit lent par oscillateur, désactivable.
- Lissage de tous les paramètres continus (~2–5 ms) pour que les p-locks ne cliquent pas ; CNFG ne change **qu'au trig**.

---

## 4. Overdrive [M pour l'existence, P pour le détail]

Avant le filtre. `y = tanh(g·x + bias)` avec `g` de 1 à ~40, léger bias pour des harmoniques paires, compensation de gain en sortie.

---

## 5. Filtre multimode (page FLTR) [M]

- Types : passe-bas 4 pôles, passe-bas 2 pôles, passe-bande, passe-haut, notch, double notch, passe-bas + notch, OFF.
- FREQ, RESO.
- Enveloppe ADSR dédiée : ATK, DEC, SUS, REL, + DEL (retard), ENV (profondeur bipolaire).
- FENR : reset de l'enveloppe à chaque trig, ON/OFF.
- FPAN : décalage de fréquence gauche/droite.

Implémentation [P] : filtre à variable d'état ZDF (TPT) 2 pôles, ×2 en cascade pour le 4 pôles ; saturation douce dans la boucle de résonance ; FREQ 20 Hz–20 kHz exponentiel.

---

## 6. Ampli (page AMP) [M]

- Modes d'enveloppe : **AHD, INV AHD, ADSR**.
- AHD : ATK, HOLD (0–126 ou NOTE = durée de la note), DEC, DEP (profondeur).
- ADSR : ATK, DEC, SUS, REL.
- AENR : reset de l'enveloppe à chaque trig.
- PAN (L64…R63), VOL, envois DEL et REV, routage vers le mix principal ou le bloc FX.

Deux étages de décroissance coexistent : DEC1/DEC2 dans le moteur et l'enveloppe d'ampli. C'est voulu (relevé comme « étrange » dans la vidéo) : le moteur sculpte le timbre dans le temps, l'ampli la durée. Preset d'usage : DEC1 = INF, HOLD = NOTE, DEC court, pas de release → note tenue 6 steps qui coupe net.

---

## 7. LFO ×2 (page LFO) [M]

| Param | Détail |
|---|---|
| SPD | Vitesse, bipolaire (négatif = cycle à l'envers) |
| MULT | Multiplie SPD ; synchro au BPM courant ou base fixe 120 BPM |
| FADE | Bipolaire : positif = fondu sortant, négatif = fondu entrant |
| DEST | N'importe quel paramètre de la voix ; LFO 2 peut viser les paramètres de LFO 1 |
| WAVE | TRI, SIN, SQR, SAW, EXP, RMP, RND (EXP et RMP unipolaires) |
| SPH | Phase de départ ; devient SLEW si WAVE = RND |
| MODE | FRE libre, TRG redémarre au trig, HLD échantillonne-bloque au trig, ONE un seul cycle, HLF demi-cycle |
| DEP | Profondeur bipolaire |

Exigences [P] :
- MULT de ×1 à ×2k, variantes BPM et fixe ; à ×2k les LFO sont en bande audio → les calculer **à la fréquence d'échantillonnage**, pas au bloc.
- Chaque paramètre LFO est lockable par step (vitesse et phase du « gate » changent selon les steps).
- Destinations prioritaires d'après l'usage : BAL, TUNE, DET, CNFG wave2, FREQ filtre, VOL, PAN, DEC2.
- Extension : 3ᵉ LFO ou enveloppe de modulation assignable (manque exprimé).

---

## 8. Bloc FX commun et envois

**Bloc FX « analogique »** [M, V] :
- routage par piste : mix principal ou bloc FX ;
- DRIVE → filtre multimode (mêmes types que §5) → ampli avec enveloppe (dont INV AHD) et 2 LFO ;
- la piste FX a ses propres trigs → **ducking** : trigs sur les temps du kick + enveloppe inversée sur le filtre ou l'ampli ;
- delay et reverb peuvent être routés dans le bloc (leurs envois depuis la piste FX sont alors coupés, pour éviter le larsen).

**Envois** [V pour l'usage, P pour le détail] :
- Delay : temps synchro, feedback, largeur ping-pong, HPF et LPF dans la boucle de feedback (le « delay isolé ») ;
- Reverb : taille/decay, HPF/LPF d'entrée, pré-délai.

---

## 9. Ajouts par rapport au Syntakt [P]

Tirés des manques cités dans la vidéo :
1. **Chorus** stéréo en insert de voix ou en 3ᵉ envoi.
2. **Compresseur master** avec sidechain externe (kick), en plus du ducking par enveloppe.
3. 3ᵉ LFO / enveloppe de modulation.
4. Vrai **hard sync** osc 1 → osc 2 comme 5ᵉ mode d'interaction.
5. Unison 2–4 voix désaccordées, detune réglable par voix.

---

## 10. Interface séquenceur (contrat minimal)

Le moteur n'a d'intérêt qu'avec les locks : sans eux les machines sont jugées « stériles » dans la vidéo. [V]

- Tout paramètre est **lockable par step** ; locks sans note (trig lock) ; lock de preset entier (sound lock). [V]
- Messages : `noteOn(note, vel, len)`, `noteOff`, `setParam(id, value, sampleOffset)`, `loadSound(presetId)`.
- Longueur par piste jusqu'à 128 steps, micro-timing, retrig, probabilité / conditions (fills). [V]
- Portamento (temps de glide, legato). [V]
- Pas de release par défaut ; durée de note pilotée par `len`.

---

## 11. Presets de validation

| Nom | Réglages clés | Sert à vérifier |
|---|---|---|
| Drone RM | mode R, sin/sin, DET +7, DEC INF, BAL au centre | anneau + BAL |
| Basse FR | mode FR, sinesaw/saw, DEC2 ~150 ms, OVER 80, LP4 | FM + anneau + drive |
| Stab locké | 6 steps, CNFG différent à chaque trig | changement de config sans clic |
| Rampe BAL | LFO1 RMP, TRG, ×2, → BAL | reset de phase LFO au trig |
| Gate | LFO2 SQR → VOL, MULT locké 16 / 24 / 32 | locks de LFO |
| Large | LFO rapide SIN → PAN | LFO audio-rate |
| Duck | bus FX, enveloppe INV AHD sur trigs du kick | ducking |

---

## 12. Points ouverts

- Cible : plugin (VST/CLAP), firmware Daisy, ou web audio ? Change le budget CPU et le suréchantillonnage.
- Séquenceur interne ou pilotage MIDI externe (CC + notes) ?
- Ordre exact des 80 CNFG du Syntakt et formes précises de `sinesaw` / `skewed sine` : à relever à l'oscilloscope (ou via Overbridge) le jour où tu as la machine.
- Plages numériques : toutes en [P], à ajuster à l'oreille.
