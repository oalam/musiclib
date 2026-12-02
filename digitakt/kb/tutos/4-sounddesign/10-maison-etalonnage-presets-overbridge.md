---
tags: [digitakt, kb, tutos, samples, mixage]
theme: Étalonner un preset synthé de la DT2 (tracks 9 et 10) par Overbridge — même ligne et même plafond que les samples, compensation de +4 dB dans Live
lot: 4
ordre: 9
source: "échange de travail du 2026-11-13"
auteur: Tom (méthode), rédaction à vérifier à la machine
modele: DT2
stack: [Ableton Live 12 Intro, FabFilter Pro-Q 4, Utility, Overbridge]
parent: 01-maison-sounddesign-grave-live
statut: draft
updated: 2026-11-13
---

# Étalonner un preset de la DT2 par Overbridge

Un sample se cale dans Live avant le rendu
([[09-maison-premaster-samples]]). Un **preset** (sample + filtre, ampli,
overdrive) ne passe pas par ce rendu : il se cale **sur la machine**, en
lisant sa sortie dans Live par Overbridge, avec le même repère que les
samples : **ligne à -26 dB** (analyseur de Pro-Q 4, preset `LIGNE DT2`) et
**crête à -6 dBFS au plus** ([[../../../doctrine-samples]], « Niveaux »).

## 1. La compensation Overbridge (mesurée le 2026-11-13)

Le niveau reçu d'Overbridge n'est pas celui du fichier. Mesure avec le
kick de référence (`BD 145 A# longtail slr`, calé à -6 dBFS de crête, ligne
à -26) joué par la DT2 :

- sur la piste Live **OB Master** (sortie générale de la DT2), un
  **Utility à +4 dB** ramène la lecture à **-6,0 dBFS** de crête et un
  plateau vers **-26 dB** : le repère des fichiers vaut alors tel quel.
- `compensation OB Master = +4 dB`

Cette valeur dépend des réglages du moment (volume de la track, volume
AMP, compresseur master). **À refaire sur la sortie individuelle** de la
track avant d'étalonner un preset : même kick, même Utility ; si la lecture
n'est pas -6 / -26, c'est l'écart mesuré sur cette sortie qui fait foi.
*À vérifier* : le bouton de volume général de la DT2 agit-il sur le niveau
envoyé par Overbridge (le tourner pendant que le kick joue).

Dans le template : cet Utility est figé, nommé `OB offset`, distinct de
l'Utility de calage de PREMASTER.

## 2. Pas à pas pour un preset

1. Piste Live de la **sortie individuelle** de la track (9 ou 10) :
   `OB offset` puis Pro-Q 4 `LIGNE DT2` (tilt 4,5 dB/oct, Range 90 dB,
   Resolution High, Post, Freeze). Fader à 0.
2. Régler d'abord le son : filtre, **overdrive** (il change le niveau,
   comme un Saturator dans Live).
3. Jouer le **pire cas** avec Freeze actif : note la plus grave et la plus
   aiguë du pattern, filtre ouvert, résonance la plus forte utilisée en
   live.
4. Régler le volume **sur la DT2** jusqu'au repère :
   - **track 9 (BS)** : le plafond de crête commande (-6 dBFS) ;
   - **track 10 (ST)** : la ligne commande (-26 dB, décalage 0).
5. Utiliser le volume **enregistré dans le preset** (en principe celui de
   la page AMP, *à vérifier au manuel*), pour que le calage suive le preset
   d'un pattern à l'autre ; laisser l'autre volume à sa valeur par défaut.

## 3. Pièges

| Piège | Effet | Parade |
|---|---|---|
| Mesure sur OB Master | compresseur master, delay, reverb et autres tracks dans la lecture | sortie individuelle ; sinon compresseur coupé, envois à zéro, track isolée |
| Calage filtre fermé | un balayage avec résonance ajoute 6 à 10 dB sur un pic | caler sur la position la plus forte jouée en live |
| Pro-Q sur « Default Setting » | tilt possiblement à 0 dB/oct, la ligne ne vaut plus | charger `LIGNE DT2` |
| Chiffre de crête de Pro-Q | maximum mémorisé | cliquer dessus avant chaque lecture |

## Liens

- [[09-maison-premaster-samples]] — la ligne, le plafond, l'étalonnage dans Live
- [[../../../doctrine-samples]] — la règle des niveaux
- [[../../../doctrine]] — grille des tracks (§1)

#digitakt #kb #tutos #samples #mixage
