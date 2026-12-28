---
tags: [technique, sound-system, free-party, caissons, dsp]
---

# Sound system : ampli JBL, kick bins et miniDSP

Dimensionnement du bas du système autour de l'existant : deux tops **Pro 8**, un caisson **Pro 10S**, un ampli de voiture **JBL GTO 755.6** et deux HP 12" **the box 12-280/8-W** à mettre en caisson. Le miniDSP 2x4 fait le crossover trois voies ; le JBL redevient un simple ampli. Complète [[sound-system-free-party]] (côté code) par le côté matériel.

Source : chat claude.ai [Ampli JBL pour subwoofers](https://claude.ai/chat/38c65fbf-2601-415c-8238-cf83d5ba58f5), 2026-10-27.

## Ce que l'ampli peut sortir

JBL GTO 755.6, 6 canaux :

| Mode | 4 Ω | 2 Ω |
| --- | --- | --- |
| Canaux 1-4 | 60 W RMS × 4 | 80 W × 4 |
| Canaux 5-6 (sub) | 107 W × 2 | 150 W × 2 |
| Ponté | 160 W × 2 (1+2, 3+4) + 300 W × 1 (5+6) | stable à 4 Ω seulement |

Canaux 5-6 : passe-bas seul (32-320 Hz, 12 dB/oct) + bass boost 0-12 dB. Canaux 1-4 : passe-haut et passe-bas variables. Entrée jusqu'à 6 V.

Options de câblage des deux 12" :

- **Un HP par canal 5 et 6** : ~107 W chacun à 4 Ω, 150 W à 2 Ω. Le plus simple et le plus sûr.
- **Les deux pontés sur 5+6** : ~300 W au total, charge totale à garder à 4 Ω (deux 8 Ω en parallèle). Jamais 2 Ω en ponté.
- **Un HP ponté sur 1+2, l'autre sur 3+4** : ~160 W chacun à 4 Ω, filtres variables disponibles, mais ponté sur 8 Ω seulement ~80-90 W.

Alimentation : ampli de voiture, donc 12 V continu à fournir *(à vérifier : courant à prévoir pour ~300 W de sortie)*.

## Le vrai sujet : le filtrage

Un kick bin n'a de sens que coupé des deux côtés. Les voies 5-6 du JBL n'ont pas de passe-haut, d'où le miniDSP 2x4 (HD de préférence) en amont. Le JBL ne filtre plus rien : passe-bas à fond (320 Hz), bass boost à 0.

Plan de câblage miniDSP :

| Sortie | Vers | Filtre |
| --- | --- | --- |
| Out 1 / Out 2 | Pro 8 G/D | passe-haut 120-150 Hz, LR 24 dB/oct |
| Out 3 | Pro 10S (filtre interne au max ou bypass) | passe-bas 60-80 Hz, LR 24 dB |
| Out 4 | JBL, entrée RCA voies 5-6 | passe-haut 60-80 Hz + passe-bas 120-150 Hz, LR 24 dB |

Mono-somme sur Out 3 et 4. Gain du JBL bas au départ, monté jusqu'à aligner le kick sur les tops ; le reste des niveaux dans le miniDSP. Les Pro 8 descendent seules à ~45 Hz : coupées à 120-150 Hz elles gagnent en propreté et en niveau max.

## Caisson : deux candidats

Le 12-280/8-W : Fs 38 Hz, Qts ~0,4 *(valeurs forum, à vérifier)*, bobine courte, ~95 dB/W en bass-reflex. 150 W du JBL suffisent largement à suivre les Pro 8 et le Pro 10S dans une pièce ou un petit lieu.

| | Bass-reflex | BIDET112 (Cerebus Sound Design) |
| --- | --- | --- |
| Type | bass-reflex, évent laminaire en façade | pavillon replié compound (chargé avant/arrière) |
| Volume | 45-55 L, CP 18 mm | 218 L, ~90 cm de haut, CP 18 mm |
| Accord / bande | ~50-55 Hz, kick coupé 70-150 Hz | 55-234 Hz utile |
| Sensibilité simulée | ~95 dB/W | 98,6 dB/W (Beyma 12LX60V2 : +2 dB, ~200 €) |
| Niveau à 150 W | — | ~120 dB par caisson, 123-126 dB les deux couplés |
| Poids estimé | léger, transportable | 35-40 kg pièce |

Lien BIDET112 : https://planssystemes.notion.site/BIDET112-4740d860836b4842a9729d39c0ca527f (plans, modèle 3D, fichier Akabak dans les sections dépliables). Le HP indiqué « 12-290/8-w » est très probablement une coquille pour 12-280/8-W.

Si BIDET112, réglages miniDSP sur la sortie kick :

- Passe-haut impératif 60-65 Hz, 24 dB/oct : sous 55 Hz le pavillon ne charge plus et le HP à faible excursion casse. Le Pro 10S prend le relais.
- Passe-bas 150-180 Hz : la courbe ondule au-dessus de ~200 Hz.
- EQ pour aplatir la bosse 100-150 Hz visible sur la simulation.
- Délai : le pavillon replié retarde le kick de quelques ms par rapport aux Pro 8, à caler au micro ou à l'oreille.
- Limiteur : avec ce rendement on ne sent pas qu'on pousse le HP.

## À faire

- [ ] Trancher pavillon replié vs bass-reflex selon la mobilité du système (le bass-reflex de 50 L fait 2/3 du boulot pour 1/4 du volume).
- [ ] Si BIDET112 : récupérer les cotes pour vérifier le débit de panneaux et le poids.
- [ ] Si bass-reflex : sortir les cotes et l'évent depuis les paramètres T/S du 12-280.
- [ ] Dimensionner l'alimentation 12 V du JBL.

#sound-system #free-party #caissons
