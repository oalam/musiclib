---
tags: [projet, spec, daisy, effets, live]
statut: draft
cree: 2026-12-08
---

# SPEC — miss-track : boîte de transition pour le live DT2

> **Décision du 2026-12-08 (soir) : la boîte matérielle est suspendue.**
> Le chiffrage (environ 500 € pour la plaque d'essai, 550 à 750 €
> jusqu'à la boîte finie, estimations de mémoire) approche le prix d'un
> Octatrack d'occasion. L'utilisateur reste sur le montage actuel :
> l'app `miss-track` sur le Mac, pilotée par la MK2 via `mr-brain trackz`.
> Les slices 4.P et 5 ne sont pas lancées et rien n'est commandé. Les
> sections « Matériel », « Budget de broches », « Crossfader » et la
> liste d'achat restent comme étude, pour une reprise éventuelle. Ce
> qui suit décrit encore la boîte : à relire comme la cible d'origine.
>
> **2026-12-09 : variante réduite à l'étude**, à la demande de
> l'utilisateur (Pi + Daisy dans une boîte, façade réduite au crossfader,
> au bypass, à un encodeur de scènes et aux boutons A et B, effets à la MK2). Voir « Boîte réduite ».
> Le 2026-12-10, l'encodeur de scènes remplace le fader de scènes (64 scènes en 4 pages).
> Façade arbitrée, plaque d'essai cadrée en « Slice 9 » ; la boîte finie
> (voie sèche, slice 5) reste suspendue. Les achats sont à la main de
> l'utilisateur.

## En une phrase

Un boîtier sans ordinateur, branché entre la DT2 et la sono. Il capture
quelques mesures du mix, les fait tourner en boucle calée sur le tempo de
la DT2, et son crossfader passe du direct intact à la boucle traitée. Il
est autonome : un crossfader, 8 encodeurs d'effet, un encodeur de
sélection, un écran, 3 boutons et un bypass.

Exemple : fin de la banque B-FLATIRON à 160 BPM. Un appui sur CAPTURE
fige les 2 dernières mesures, la boucle tourne aussitôt. Crossfader
vers B : la sono joue la boucle, filtre qui se ferme et retrig qui
s'installe à mesure que le fader avance. Pendant ce temps la DT2 passe à
C-DAVYL, 142 BPM ; la boucle suit la clock et ralentit avec elle.
Crossfader ramené en A : le direct de la DT2 reprend, par un chemin qui ne
touche pas au son.

```
DT2 MAIN OUT L / R
      |
      +--------------------> voie sèche, analogique ------------+
      |                      (gain commandé par le fader)       |
      |                                                         v
      +--> entrée du Daisy --> capture, boucle, --> sortie --> somme --> relais --> sono
                               étirement, effets   du Daisy               ^
                                    ^                                     |
DT2 MIDI OUT (DIN) --> optocoupleur + (clock, start, stop)                |
                                                                          |
DT2 MAIN OUT L / R ------------------ fil direct (bypass) ----------------+
```

## D'où on part

- **Ce qui manque à la DT2 par rapport à une Octatrack** : le resampling
  live qui survit à un changement de pattern et de tempo, et les scènes
  au crossfader. Le fondu de resample par inversion de phase du LFO
  existe déjà sur la machine, mais il vit dans le pattern.
- **Le plan de set solaris** (`library/lives/`, doctrine §1) enchaîne des
  banques à tempos fixes : 160, 142, 154, 160, 170 BPM. Les transitions
  entre banques sont l'usage visé.
- **Slice 26 de [[mr-brain/SPEC]]** : départ d'effet track par track,
  commandé depuis la MK2. C'est une autre fonction (effet en parallèle,
  par track). Son option A utilise aussi un Daisy et transforme le main
  de la DT2 en deux bus mono : incompatible avec miss-track, qui a besoin
  du mix stéréo. Les deux ne se branchent donc pas en même temps tels
  quels (question 8).

## Décisions arbitrées (2026-12-08)

- **Projet distinct**, dans `music/miss-track/`, hors du paquet `mr-brain`.
- **Boîte autonome : crossfader, 8 encodeurs, écran, 3 boutons (A, B,
  CAPTURE), bypass.** Quatrième version du même jour : la première
  portait 4 potards, la deuxième aucun contrôle et une commande en MIDI
  par mr-brain, la troisième 8 potards sans écran. Raison du retour à
  une façade : quitte à en monter une, autant que la boîte se joue sans
  le Pi.
- **Encodeurs sans fin et écran, à la place des potards.** Raison : un
  potard garde sa position quand le crossfader déplace la valeur d'un
  paramètre mémorisé dans une scène, et l'écart entre position et valeur
  se paie au geste suivant. L'encodeur repart toujours de la valeur
  jouée ; l'écran la montre, avec le nom du paramètre et les valeurs des
  scènes A et B. Écartés pour le premier montage : les couronnes de LED
  autour des encodeurs (8 anneaux à câbler, pas de nom de paramètre) et
  les encodeurs à axe lumineux (une couleur, pas un niveau).
- **Banque de 16 scènes par projet, 8 projets.** A et B sont deux
  emplacements qui reçoivent chacun une des 16 scènes, comme sur
  l'Octatrack. Raison : changer de scène, c'est changer de type de
  transition, d'un geste.
- **Scènes à verrous.** Une scène ne porte que les paramètres qu'on y a
  mémorisés, de 0 à 8. Le poussoir d'un encodeur d'effet sert au CLEAR :
  il retire le paramètre de la scène.
- **Un encodeur SELECT en plus des 8**, gros, à crans et à poussoir,
  comme l'encodeur maître de la MK2 : choix des scènes et menu du
  projet.
- **Les projets se sauvent sur la boîte**, par un geste explicite. Le
  détail est dans § Scènes et projets.
- **Toute la configuration passe par SELECT et l'écran** : molette pour
  parcourir, poussoir pour valider. Aucun réglage caché derrière une
  combinaison de boutons. Les gestes de jeu (verrou, CLEAR, choix de
  scène, CAPTURE, fader) gardent leurs commandes. Détail dans § Menu.
- **8 paramètres d'effet, une seule page** : filtre, delay, gel du
  delay, retrig, vitesse (reverse en moitié négative), kill du grave,
  lo-fi, reverb. Le comb remplace la reverb si la charge ne tient pas.
  Les réglages secondaires (temps et feedback du delay, résonance du
  filtre, division du retrig) se font au menu `EFFETS`, par projet, hors
  scènes. Raison : une seule page à lire en jeu, et 8 verrous au plus
  par scène. Détail dans § Effets sur la boucle.
- **Longueur de la boucle à SELECT tourné seul**, menu fermé, sans
  sélecteur à 3 positions. Raison : une commande et une broche de
  moins, la boîte finale tient en 31 broches.
- **Prototype sur le Mac avant la plaque d'essai** : les slices 1 à 4
  se font en C++ sur le Mac, DT2 en entrée par Overbridge, MK2 pour
  façade par mr-brain et un port MIDI virtuel, crossfader à l'encodeur
  maître (SHIFT tenu, il redevient SELECT). La plaque d'essai Seed3
  devient un portage (slice 4.P) et l'achat attend la validation à
  l'oreille. Raison : juger la boucle, l'étirement, les effets et les
  scènes avec du matériel déjà là. Détail dans § Prototype sur le Mac.
- **Commande MIDI par mr-brain reportée à plus tard**, hors du premier
  montage (slice 28 de [[mr-brain/SPEC]], reportée). La seule entrée
  MIDI du premier montage est la clock de la DT2.
- **Capture rétroactive, sur mémoire tournante** (retenue pour
  démarrer, révisable après essai) : la boîte enregistre en permanence,
  le geste fige les mesures qui viennent de passer.
- **Capture automatique à la sortie de la butée A, boucle relâchée au
  retour en A.** Sans boucle figée, le fader qui quitte A fige de
  lui-même les dernières mesures : il n'y a jamais de côté B sans
  boucle, et une transition se joue au fader seul. Le bouton CAPTURE
  sert à choisir le moment, avant le fondu ou pendant. Raison du
  relâchement : chaque transition part d'une matière fraîche, jamais de
  la boucle d'une banque précédente.
- **CAPTURE pendant qu'une boucle joue = recapture à la barre de mesure
  suivante**, depuis ce que joue la DT2 à cet instant.
- **Le tempo de la boucle suit la DT2 par la clock MIDI.** La boucle est
  étirée ou resserrée au mieux, sans changer de hauteur ; la qualité de
  l'étirement est celle d'une transition, pas d'un master.
- **La qualité sonore du direct n'est en aucun cas dégradée.** Côté A, le
  signal de la DT2 ne passe par aucune conversion numérique. Cette règle
  porte sur le côté A ; côté B, la boucle passe par le convertisseur du
  Daisy, ce qui est admis.
- **Voie sèche : fil en butée A, atténuateur à commande numérique
  pendant le fondu.** Pendant le fondu, le direct passe par de
  l'électronique analogique transparente (étage d'entrée, atténuateur,
  sommateur) : admis par l'utilisateur. Écartés : l'amplificateur
  commandé en tension, le crossfader qui porte l'audio, et la boîte sans
  voie sèche branchée sur une table.

## Voie sèche

- **Le direct ne traverse jamais le Daisy.** Le Daisy ne produit que la
  boucle traitée. Le direct suit une voie analogique en parallèle, et les
  deux sont sommés en sortie.
- **Crossfader en butée A = un fil.** Le relais relie les prises d'entrée
  aux prises de sortie : le direct ne voit que des contacts et du fil.
- **Le relais est en position fil au repos** : boîte éteinte,
  alimentation coupée ou firmware planté (chien de garde), le son de la
  DT2 passe.
- **Hors de la butée A**, le relais bascule sur la voie active : étage
  d'entrée à gain unité, atténuateur stéréo à commande numérique (type
  PGA2320, pas de 0,5 dB, changement au passage par zéro), sommateur avec
  la sortie du Daisy.
- **La bascule se fait à gain égal**, dans une zone morte en début de
  course du fader, pour ne pas s'entendre. À mesurer sur le prototype
  (question 3).
- **Ni le crossfader ni les encodeurs ne portent d'audio.** Le Daisy lit
  le crossfader, commande
  l'atténuateur du direct et règle le niveau de la boucle en numérique.
- **Loi du fondu** : à puissance constante (proposition), la boucle et le
  direct n'étant plus le même signal après un changement de banque.

Dimensionnement, sur les fiches lues en slice 0 (cf. Constats slice 0) :

- **Sortie DT2** : +18 dBu en crête, soit
  0,775 × 10^(18/20) = 0,775 × 7,94 ≈ 6,2 V efficaces, 17,4 V crête à
  crête.
- **Atténuateur PGA2320 alimenté en ±15 V** : il accepte ±(15 − 0,86) =
  ±14,14 V, soit 10,0 V efficaces, 20 × log(10,0 / 0,775) ≈ +22,2 dBu.
  Marge sur la crête de la DT2 : 22,2 − 18 = 4,2 dB. La version ±5 V
  (PGA2311) sature à 2,5 V efficaces, +10,2 dBu : exclue.
- **Étage d'entrée obligatoire** devant l'atténuateur : son entrée fait
  12 kΩ et demande une source sous 600 Ω. Un étage à haute impédance
  évite aussi de charger la DT2 quand le relais est sur le fil.
- **Résistance de sortie de 440 Ω sur la voie active**, égale à celle de
  la DT2. Sans elle, la bascule fil / voie active change le niveau : sur
  une entrée de sono de 10 kΩ, le fil perd
  20 × log(10 000 / 10 440) = 0,37 dB que la voie active ne perdrait pas.
- **Entrée du Daisy** : 3,6 V crête à crête au plus. Atténuation fixe de
  20 × log(3,6 / 17,4) = −13,7 dB, arrondie à −14 dB, et gain inverse en
  sortie, sur le seul trajet de la boucle.
- **Relais** : sorties à symétrie d'impédance (le signal n'est que sur
  la pointe), donc 1 contact inverseur par canal, 2 pour la stéréo. La
  bague traverse la boîte sans coupure et garde l'impédance de la DT2.

Schéma de principe, un canal (l'autre est identique) :

```
IN pointe --+------------------------------------> repos   \
            |                                               relais --> OUT pointe
            |                                 +--> travail /
            |                                 |
            |                               440 Ω
            |                                 |
            |                             sommateur
            |                              ^     ^
            +--> étage d'entrée --+--> PGA2320   |
                 (haute impédance)|   (direct)   |
                                  |      ^ SPI   |
                                  |      |       |
                                  +--> −14 dB --> Daisy Seed3 --> +14 dB
                                                  ^    ^    ^
              crossfader (entrée analogique), ---+    |    +--- boutons, SELECT,   
              8 encodeurs (entrées logiques)          |         écran (SPI)
                                          clock DIN de la DT2 (optocoupleur)

IN bague ------------------------------------------------------> OUT bague
```

Relais au repos : la pointe d'entrée va droit à la pointe de sortie.
Relais au travail : la sortie est prise sur la voie active. La bague
est reliée en permanence d'une prise à l'autre.

## Contrôles

| Contrôle | Rôle |
|---|---|
| Crossfader | A = direct de la DT2, B = boucle traitée ; fondu du volume et des paramètres mémorisés entre les deux |
| 8 encodeurs sans fin, à poussoir | un paramètre d'effet chacun (liste en § Effets sur la boucle) ; poussoir = CLEAR, avec A ou B tenu |
| Encodeur SELECT, gros, à crans, à poussoir | avec A ou B tenu : scène de cet emplacement ; seul, menu fermé : longueur de la boucle, 1, 2 ou 4 mesures ; poussoir : ouvre le menu (§ Menu) |
| Écran | une case par encodeur, disposées comme eux : nom court du paramètre, barre de la valeur jouée, repères des valeurs des scènes A et B ; ligne d'état : scènes en place (`A:01`, `B:07`), tempo reçu, longueur, boucle en mémoire (proposition) |
| Boutons A et B | tenu + encodeur d'effet tourné = la valeur est mémorisée dans la scène de cet emplacement |
| Bouton CAPTURE | fige les mesures qui viennent de passer, la boucle tourne aussitôt ; facultatif, le fader qui quitte A capture de lui-même (§ Capture et boucle) |
| Longueur | 1, 2 ou 4 mesures, à SELECT tourné seul, menu fermé (décision du 2026-12-08) ; affichée sur la ligne d'état ; un changement vaut pour la capture suivante, la boucle qui joue garde sa longueur (proposition) |
| Bypass | interrupteur physique, force le relais en position fil |
| LED | position du relais, câblée sur sa commande ; la clock reçue et la boucle en mémoire passent à l'écran (proposition, cf. budget de broches) |

Les 9 poussoirs et les 3 boutons ne se lisent pas de la même façon :
voir le budget de broches, § Matériel.

Liaison : la clock est prise sur la sortie DIN de la DT2, par une entrée
MIDI isolée par optocoupleur.

## Scènes et projets

Exemple : fader en A, la DT2 joue en direct. A tenu, un cran de SELECT
met la scène 01 en A ; B tenu, SELECT amène la scène 07 en B, où le
filtre part en passe-haut et le delay monte. CAPTURE, puis fader vers
B : la boucle suit le chemin de 01 à 07. Fader en butée B, A tenu,
SELECT amène la scène 03 en A : rien ne s'entend, et le retour vers le
direct prendra un autre chemin que l'aller.

Scènes :

- **16 scènes numérotées par projet.** A et B sont deux emplacements,
  chacun reçoit une des 16 scènes : A ou B tenu + SELECT tourné.
- **Un emplacement peut être vide** (`A:--`, décision du 2026-12-08) :
  son côté vaut alors la valeur courante. Vider un emplacement ne
  touche à aucune scène de la banque ; vider une scène (CLEAR) retire
  ses verrous où qu'elle soit posée.
- **Une scène ne porte que des verrous** : les paramètres qu'on y a
  mémorisés, de 0 à 8.
- **Poser un verrou** : A ou B tenu + encodeur d'effet tourné.
- **CLEAR** : A ou B tenu + appui sur l'encodeur d'effet, le paramètre
  est retiré de la scène de cet emplacement.
- **Encodeur d'effet tourné seul** : il règle la valeur courante du
  paramètre, hors scène, et retouche en passant les verrous de ce
  paramètre dans les scènes en place (v0.11.0, cf. « Slice 4 »,
  retouche passagère). La banque n'est pas modifiée.

Ce que fait le crossfader d'un paramètre :

| Verrous | Comportement |
|---|---|
| en A et en B | interpolé entre les deux valeurs |
| d'un seul côté | interpolé entre la valeur courante et la valeur verrouillée (proposition, règle de l'Octatrack) |
| aucun | le fader ne le touche pas, il reste à sa valeur courante |

Changement de scène en jeu :

- **Du côté opposé au fader** (fader en butée) : inaudible, les valeurs
  de ce côté ont un poids nul.
- **Du côté où se trouve le fader, ou fader en chemin** : les paramètres
  sautent. Admis, c'est un geste d'effet.

Projets :

- **8 projets numérotés.** Un projet contient les 16 scènes, les deux
  scènes en place en A et B, les réglages secondaires des effets
  (rubrique `EFFETS` du menu) et les valeurs courantes des 8 paramètres
  (proposition pour ces dernières).
- **Les scènes se modifient en mémoire vive.** Rien n'est écrit sans un
  geste explicite.
- **Charger, sauver, recharger** se font au menu (§ Menu). Recharger
  ramène l'état sauvé, ce qui sert de retour arrière.
- **Stockage** (proposition) : la flash de 8 Mo de la Seed3, qui ne
  prend aucune broche. À vérifier sur la plaque d'essai : une écriture
  ne doit pas perturber l'audio, sinon la sauvegarde n'est permise que
  boucle arrêtée et fader en butée A (question 15).
- Scènes et projets n'ont pas de nom, seulement un numéro.

## Menu

Toute la configuration se fait avec SELECT et l'écran (décision du
2026-12-08). Exemple : appui sur SELECT, le menu s'ouvre ; deux crans
vers `PROJET`, appui, un cran vers `SAUVER`, appui, appui de
confirmation : le projet est écrit.

Navigation :

- **Appui sur SELECT** : ouvre le menu, puis valide la ligne choisie.
- **Molette** : parcourt les lignes, ou change la valeur d'un réglage.
- **Sortie** : une ligne `RETOUR` (`BACK` à l'écran) en tête de chaque
  liste, et un appui long sur SELECT qui referme tout (codé en 3.D).
  A ou B appuyé referme aussi le menu d'un coup : c'est la sortie
  rapide, jugée suffisante par l'utilisateur à l'essai du 2026-12-13
  (pas de geste dédié).
- **Édition d'un réglage** : un appui le met en édition, la molette
  change sa valeur, appliquée aussitôt, un nouvel appui en sort
  (décision du 2026-12-08, 3.D).
- **Confirmation** par un second appui pour ce qui écrase un état :
  charger, recharger, sauver, vider une scène.
- **Le menu ne bloque jamais le jeu** : fader, encodeurs d'effet,
  CAPTURE et boutons A / B restent actifs menu ouvert. A ou B tenu
  referme le menu, puisque SELECT choisit alors une scène.

Arborescence (proposition, liste à arrêter au fil des slices) :

| Rubrique | Lignes |
|---|---|
| `PROJET` | numéro visé (1 à 8), charger, sauver ; recharger = charger le numéro visé (cf. « Projets (4.C) ») |
| `SCÈNE` | vider la scène en A, vider la scène en B |
| `EFFETS` | temps du delay, feedback du delay, résonance du filtre, division du retrig (décision du 2026-12-08, cf. § Effets sur la boucle) |
| `RÉGLAGES` | luminosité de l'écran, accélération des encodeurs, loi du fondu |

Les lignes de `RÉGLAGES` sont communes à tous les projets et sauvées en
flash avec eux. Celles de `EFFETS` appartiennent au projet : elles se
sauvent et se rechargent avec lui, et n'entrent pas dans les scènes. La longueur de la boucle (1, 2 ou 4 mesures) n'est pas au menu : elle
se choisit à SELECT tourné seul, menu fermé (§ Contrôles).

## Capture et boucle

- **Longueur comptée en tics de clock**, pas en secondes : 24 tics par
  noire, 96 par mesure, donc 96, 192 ou 384 tics.
- **Capture rétroactive.** La boîte enregistre en permanence l'entrée
  dans une mémoire tournante. Le geste de capture fige les 1, 2 ou 4
  mesures qui viennent de passer : on capture ce qu'on vient d'entendre,
  sans anticiper.
- **Calage** (proposition, question 4) : la boucle figée s'arrête à la
  dernière barre de mesure passée, comptée depuis le Start de la DT2, et
  sa lecture s'enchaîne en phase avec la mesure en cours.
- **Trois façons de figer la boucle**, toutes avec ce calage :

  | Situation | Geste | Effet |
  |---|---|---|
  | Fader en butée A | CAPTURE | la boucle est figée et tourne, inaudible ; un nouvel appui la remplace aussitôt |
  | Fader en butée A, aucune boucle figée | le fader quitte A | capture automatique des dernières mesures, au passage de la zone morte du début de course (celle de la bascule du relais, § Voie sèche) |
  | Fader hors de A, une boucle joue | CAPTURE | recapture : à la barre de mesure suivante, la boucle est remplacée par les mesures qui s'achèvent à cette barre (détail du calage en proposition) |

- **Une boucle figée par CAPTURE en butée A n'est pas recapturée** à la
  sortie de A : c'est elle qui joue.
- **Relâchement** : au retour en butée A, la boucle est relâchée et la
  mémoire recommence à tourner. Une boucle figée par CAPTURE en butée A
  et pas encore jouée reste en place jusqu'au prochain aller-retour du
  fader.
- **La recapture prend le direct de la DT2**, que la mémoire tournante
  continue d'enregistrer pendant que la boucle joue. Après un changement
  de banque, la boucle passe donc de l'ancienne banque à la nouvelle.
- **L'enregistrement permanent ne touche pas le direct** : il se fait
  sur l'entrée du Daisy, en dérivation.
- **Mémoire** : la mémoire tournante couvre 5 mesures au tempo le plus
  lent (corrigé le 2026-12-08 en codant la slice 1 : une boucle de
  4 mesures s'arrête à la dernière barre passée, qui peut dater de
  presque une mesure, il faut donc 4 + 1 mesures). 5 mesures au tempo
  le plus lent du set, 142 BPM, durent 20 temps × 60 / 142 = 8,45 s. En
  stéréo 48 kHz sur 32 bits : 48 000 × 2 × 4 = 384 ko par seconde, soit
  8,45 × 384 ≈ 3,2 Mo ; la boucle figée et sa remplaçante en prennent
  chacune 4 mesures de plus, 2 × 6,76 × 384 ≈ 5,2 Mo ; total ≈ 8,4 Mo
  sur les 65 Mo de RAM de la Seed3.

## Étirement au tempo

La boucle garde en mémoire le tempo de sa capture. À la lecture, sa
position est tenue par les tics reçus, pas par une horloge interne.

Écarts à couvrir dans solaris, sur la durée d'une double croche
(60 / BPM / 4) :

| Transition | Rapport de tempo | Double croche avant | après | Écart |
|---|---|---|---|---|
| B → C : 160 → 142 | 142 / 160 = 0,888 | 93,75 ms | 105,63 ms | 11,88 ms à combler |
| C → D : 142 → 154 | 154 / 142 = 1,085 | 105,63 ms | 97,40 ms | 8,23 ms à couper |
| D → E : 154 → 160 | 160 / 154 = 1,039 | 97,40 ms | 93,75 ms | 3,65 ms à couper |
| E → F : 160 → 170 | 170 / 160 = 1,063 | 93,75 ms | 88,24 ms | 5,51 ms à couper |

Deux méthodes, à comparer à l'oreille :

- **Par tranches** (proposée en premier) : la boucle est découpée en
  doubles croches, chaque tranche part sur son tic à vitesse d'origine.
  Tempo plus rapide : la fin de tranche est coupée par un fondu. Tempo
  plus lent : le trou est comblé (queue en fondu ou fin de tranche
  répétée). Peu coûteux, garde les attaques, adapté à un matériau
  percussif.
- **Par recouvrement de grains** (type WSOLA) : plus lisse sur les nappes
  et les basses tenues, plus coûteux, risque de flou sur les kicks.

Le paramètre de vitesse reste un effet à part : lui change la hauteur.

## Effets sur la boucle

Aucun effet sur le direct. Une seule page de 8 paramètres, un par
encodeur (liste arrêtée le 2026-12-08).

Exemple : scène 04 en B avec KILL à fond et REV aux trois quarts. Fader
vers B, le grave de la boucle disparaît pendant que le kick de la banque
suivante entre sur la DT2, et la boucle se noie dans la reverb.

Rangée du haut, puis rangée du bas, comme à l'écran :

| Enc. | Nom court | Paramètre | Course (proposition) |
|---|---|---|---|
| 1 | `FILT` | filtre bipolaire | centre neutre ; vers la gauche passe-bas qui se ferme, vers la droite passe-haut qui monte |
| 2 | `DLY` | delay synchronisé à la clock | de 0 à plein : niveau d'envoi de la boucle dans le delay |
| 3 | `GEL` | gel du delay | de 0 à plein : l'entrée du delay se ferme et le feedback monte vers 100 %, la queue tourne seule |
| 4 | `RTRG` | retrig, taille du grain | 0 = aucun ; au-delà, à chaque division (réglée au menu) le début de la division est répété bout à bout, et l'encodeur raccourcit le grain par crans, de la moitié au seizième de la division (décisions du 2026-12-08, cf. « Slice 3 ») |
| 5 | `VIT` | vitesse, avec la hauteur | centre = vitesse d'origine ; moitié négative de la course = reverse |
| 6 | `KILL` | kill du grave | de 0 à plein : coupe-bas, le grave de la boucle disparaît |
| 7 | `LOFI` | lo-fi | de 0 à plein : réduction de fréquence d'échantillonnage et de bits, saturation |
| 8 | `REV` | reverb | de 0 à plein : niveau d'envoi dans la reverb |

- **Encodeur 8 : reverb, comb en repli** (dépassé le 2026-12-09 : le
  comb devient un effet du gabarit, cf. « Slice 10 »). Si la charge du Daisy ne tient
  pas avec la reverb, mesurée en slice 4.P, le comb prend sa place.
- **Le gel garde son encodeur** : c'est un paramètre continu, donc
  verrouillable dans une scène (fader en B = queue gelée).
- **Liste par défaut, plus liste unique** (2026-12-09) : chaque scène
  pourra choisir ses 8 paramètres, cf. « Slice 10 ». Le tableau
  ci-dessus devient le gabarit par défaut.
- **Pas de seconde page.** Les réglages secondaires se font au menu,
  rubrique `EFFETS`, par projet et hors scènes :

  | Réglage | Valeurs (proposition) |
  |---|---|
  | Temps du delay | divisions de la mesure : 1/16, 1/8, 3/16, 1/4 |
  | Feedback du delay | 0 à 100 % |
  | Résonance du filtre | 0 à 100 % |
  | Division du retrig | 1/4, 1/8, 1/16, 1/32 |

- **À préciser en cadrant la slice 3** : les courses exactes des
  8 paramètres (question 5).

### Candidats repris de l'Octatrack (inventaire du 2026-12-08)

L'Octatrack offre 14 effets par track (10 en FX1, les mêmes plus 4 en
FX2 : Echo Freeze Delay et trois reverbs). Tri pour une boucle de mix
entier en transition ; la colonne « Suite » reprend l'arbitrage du
2026-12-08 :

| Effet Octatrack | Intérêt ici | Dans DaisySP | Suite |
|---|---|---|---|
| Multi Mode Filter 12/24 dB | fermer ou amincir la boucle | `svf`, `ladder` | retenu, encodeur 1 |
| Echo Freeze Delay | delay synchronisé, et gel de la queue pour finir une transition | à écrire (ligne à retard à confirmer) | retenu, encodeurs 2 et 3 |
| DJ-style Kill EQ | couper le grave de la boucle pendant que le kick suivant entre | à écrire (3 bandes) | retenu, encodeur 6 (grave seul) |
| Lo-fi Collection | réduction de fréquence d'échantillonnage et de bits, saturation | `sampleratereducer`, `decimator`, `overdrive` | retenu, encodeur 7 |
| Comb Filter | résonance métallique accordée, montée | non vu, à écrire | repli de la reverb, encodeur 8 |
| Dark Reverb | noyer la boucle avant de la couper | non confirmé (dépôt DaisySP-LGPL à lire) | retenu, encodeur 8, sous réserve de la charge |
| Gatebox Plate, Spring Reverb | variantes de reverb | non confirmé | une seule reverb suffit |
| Phaser, Flanger, Chorus | modulation, peu lisible sur un mix entier | `phaser`, `flanger`, `chorus` | écarté |
| Spatializer | élargissement stéréo, risqué sur une sono sommée en mono dans le grave | à écrire | écarté |
| 2-band Parametric EQ | correction, pas un geste de transition | à écrire | écarté |
| Dynamix Compressor | colle, pas un geste de transition | `limiter` seul | écarté |

Hors des deux emplacements d'effet, l'Octatrack fournit aussi ce que la
spec reprend déjà : retrig et vitesse (page de lecture), étirement,
scènes au crossfader, capture en boucle (machines Pickup).

Les colonnes « Dans DaisySP » viennent de la liste des fichiers du dépôt
(noms de fichiers, noms de classes non vérifiés).

## Prototype sur le Mac (décidé le 2026-12-08)

Avant tout achat, le moteur se joue sur le Mac, avec la MK2 pour
façade. Exemple : la DT2 est branchée au Mac en USB, Overbridge ouvert.
L'app `miss-track` reçoit son main L / R et sa clock ; les 8 encodeurs de
la MK2 règlent FILT à REV, l'encodeur maître tourné seul est le
crossfader, et le même encodeur avec SHIFT tenu tient lieu de SELECT.
On capture 2 mesures, on tourne l'encodeur maître vers B, on change de banque sur la DT2 : la boucle ralentit de 160 à
142 BPM dans les enceintes du Mac.

```
DT2 --USB (Overbridge)--> main L / R --+
DT2 --USB (MIDI)--------> clock -------+--> app miss-track --> sortie du Mac
MK2 --USB (HID)--> mr-brain --port MIDI virtuel--+   (hôte JUCE + moteur C++)
```

- **Le moteur** (mémoire tournante, capture, boucle, étirement, effets,
  scènes, fondu) est une bibliothèque C++ sans JUCE ni libDaisy. C'est
  le même code qui sera compilé pour la Seed3.
- **L'hôte** est une app JUCE autonome, comme mr-soundz : elle ouvre
  l'entrée Overbridge et la sortie du Mac, reçoit la clock de la DT2 et
  les commandes, et dessine dans sa fenêtre l'écran de la boîte en
  128 × 64 (proposition : le rendu de l'écran est écrit une fois, pour
  la fenêtre puis pour l'OLED).
- **La MK2 passe par mr-brain** (voie retenue le 2026-12-08) : mr-brain
  la lit en HID et la traduit en messages MIDI sur un port virtuel, que
  l'app écoute. L'app ne lit pas le HID elle-même. Ce mode de mr-brain
  se cadre dans [[mr-brain/SPEC]] (slice 28, à reprendre sous cette
  forme) ; la table des messages est écrite ici et fait foi
  (question 19).

Commandes de la boîte sur ce montage (propositions, sauf la première
ligne) :

| Boîte | Prototype Mac |
|---|---|
| 8 encodeurs d'effet | les 8 encodeurs sans fin de la MK2 |
| SELECT (molette et poussoir) | SHIFT tenu + encodeur maître de la MK2 (décision du 2026-12-08) : tourné, longueur de la boucle ou parcours du menu ; appui, ouvre le menu et valide. A ou B tenu + encodeur maître : scène de cet emplacement, sans SHIFT (proposition) |
| Boutons A, B, CAPTURE | GROUP A, GROUP B et REC (décision du 2026-12-08) |
| CLEAR (poussoir de l'encodeur) | les encodeurs de la MK2 n'ont pas de poussoir : A ou B tenu + ERASE + encodeur tourné |
| Crossfader | la MK2 n'en a pas : encodeur maître tourné seul (décision du 2026-12-08), vers la droite pour aller en B. Butées en A et en B, position affichée dans la fenêtre ; nombre de crans de la course et accélération à régler (question 18) |
| Écran | fenêtre de l'app, et les deux écrans de la MK2 (4.D, cf. « Slice 4 ») |
| Bypass, relais, voie sèche | absents |

Ce que ce montage ne dit pas :

- **Le côté A.** Le direct passe par le Mac, avec la latence
  d'Overbridge. Le critère « côté A intact » se mesure sur la boîte,
  en slice 5.
- **La charge du Daisy**, donc le choix entre reverb et comb : mesurée
  au portage, slice 4.P.
- **Le matériel** : broches, échelle de résistances, encodeurs EC11,
  OLED, écriture en flash, clock en DIN. Tout cela attend la slice 4.P.

Rangement du code (proposition) : `miss-track/engine/` pour le moteur et
ses tests, `miss-track/app/` pour l'hôte JUCE, `miss-track/firmware/` plus
tard pour la Seed3.

## Boîte réduite : Pi + Daisy, effets joués à la MK2 (demande du 2026-12-09, étude)

Demande de l'utilisateur le 2026-12-09 : une seule boîte qui contient le
Pi et le Daisy. La façade de la boîte se réduit au crossfader, au
bypass, à un encodeur de scènes à poussoir avec 16 diodes de scène et
4 diodes de page (révision du 2026-12-10, à la place du fader de
scènes) et aux boutons A et B ; les 8 encodeurs d'effet, l'encodeur SELECT et
l'écran sont retirés. Les effets, les scènes et le menu se jouent aux
pads, aux encodeurs et aux écrans de la MK2, par mr-brain. La boîte
matérielle reste suspendue tant que cette étude n'est pas arbitrée et
chiffrée ; rien n'est commandé.

Ce qui ne change pas : la voie sèche (§ Voie sèche). Le crossfader en
butée A reste un fil par le relais au repos, et l'interrupteur de bypass
force ce même relais. C'est le bypass voulu par l'utilisateur
(« crossfader à fond sur A »).

| Carte | Rôle | Commandes |
|---|---|---|
| Daisy | moteur (`engine/`), boucle, effets, scènes en place, voie sèche, relais | crossfader, boutons, interrupteur de bypass |
| Pi | mr-brain : façade de miss-track sur la MK2, en plus du jeu de la DT2 | MK2 en USB (pads, encodeurs, écrans) |

- **Liaison Pi ↔ Daisy** (confirmée le 2026-12-09 au cadrage de la
  slice 9) : MIDI par l'USB de la Seed3, qui se présente au Pi comme un
  port MIDI. mr-brain ouvre ce port à la place du port virtuel
  `mr-brain trackz` ; les tables de la slice 1 (commandes) et de la 4.D
  (écrans en SysEx) servent telles quelles. Raison : un écran complet
  de la MK2 pèse 8 tranches × 299 octets = 2 392 octets, soit
  2 392 / 3 125 ≈ 0,8 s sur un UART au débit MIDI (31 250 bauds,
  3 125 octets par seconde), trop lent ; l'USB n'a pas cette limite.
  Repli : UART rapide entre les broches des deux cartes (2 broches).
  Le geste « A ou B tenu + pad » reste à cheval sur les deux cartes :
  le Daisy combine ses boutons et les CC de la MK2.
- **L'état vit dans le Daisy** (arbitré par l'utilisateur le
  2026-12-09 : « si la MK2 plante, on garde le dernier effet ») :
  boucle, valeurs jouées, scènes en place, projet en flash. Le Pi est
  une télécommande. Pi ou MK2 éteint, planté ou en cours de démarrage,
  la boîte joue encore avec les dernières valeurs reçues : capture au
  crossfader, boucle au tempo, fondu entre les scènes en place, choix
  des scènes à l'encodeur de scènes. Seules les retouches d'effet et le
  menu demandent la MK2.
- **Clock** (proposition) : gardée sur l'entrée DIN isolée du Daisy,
  pour ne pas dépendre du Pi.
- **Encodeur de scènes, 16 diodes de scène, 4 diodes de page, plus de
  fader de scènes** (arbitré par l'utilisateur le 2026-12-10). Raison :
  la banque est passée à 64 scènes en 4 pages (4.F). Sur un fader de
  100 mm, 100 / 65 ≈ 1,5 mm par position, injouable ; gardé à
  17 positions, il demandait de toute façon une commande de page. Cela
  remplace le fader de scènes de 100 mm et ses 17 diodes, arbitrés le
  2026-12-09. L'utilisateur dit « bank » pour la page de 16 scènes.
- **Gestes de l'encodeur** (propositions, reprises de la 4.F sur la
  MK2) : A ou B tenu + encodeur tourné parcourt `--`, 01 à 64 d'une
  traite et pose la scène à cet emplacement ; `--` le libère, comme
  « A ou B tenu + ERASE » sur la MK2. Appui sur l'encodeur : page
  suivante, 1 à 4. La page est celle du moteur (`Engine::page`), la
  même que celle des pads de la MK2 ; elle suit l'encodeur quand il
  passe d'une page à l'autre.
- **Lecture** (proposition pour le rendu, à régler à l'essai) : les
  4 diodes de page montrent la page courante, comme GROUP E à H sur la
  MK2. Les 16 diodes de scène montrent les scènes de cette page : celle
  en place en A en blanc, celle en B en magenta, couleurs des pads de
  la MK2. Un emplacement vide n'allume aucune diode de scène. Raison
  des 16 diodes (arbitrage du 2026-12-09 gardé) : sans la MK2 et de
  nuit, c'est la seule lecture de la boîte.
- **16 diodes de scène en grille de 4 × 4** (arbitré par
  l'utilisateur le 2026-12-10), pad 1 en bas à gauche : l'image des
  pads de la MK2, avec les mêmes couleurs. Écartés : l'anneau autour
  de l'encodeur et la ligne.
- **Boîte en colonne entre la MK2 et la DT2, crossfader vertical**
  (arbitré par l'utilisateur le 2026-12-10). Prises à l'arrière.
- **Façade : deux dispositions consignées** (2026-12-10, à la demande
  de l'utilisateur ; aucune n'est arbitrée, à départager sur une
  maquette en carton à l'échelle 1 posée entre les deux machines).
  Dessins et cotes en § « Dispositions de la façade » ci-dessous.
- **Sens du crossfader** (proposition, commune aux deux) : A vers le
  joueur, B vers l'arrière ; pousser le fader envoie la boucle, comme
  on monte un volume.
- **Pas de bouton CAPTURE** (arbitré le 2026-12-09) : la capture se
  fait au crossfader qui quitte la butée A. La recapture pendant qu'une
  boucle joue reste possible depuis la MK2. CLEAR et BACK
  disparaissent aussi de la boîte : ERASE et le menu de la MK2 en
  tiennent lieu, comme sur le prototype Mac.
- **Commande des diodes** : une chaîne sur 1 broche, 16 + 4 + 2 =
  22 diodes, les LED de A et B en bout de chaîne (proposition). Lu le
  2026-12-09 : la classe
  NeoPixel de libDaisy passe par un module SeeSaw en I2C et ne pilote
  pas une chaîne WS2812 depuis une broche (fil du forum Electro-Smith,
  non vérifié dans le dépôt). Le pilote est donc à écrire (sortie MOSI
  d'un second SPI ou minuterie avec DMA, hors du callback audio), ou à
  éviter avec des diodes à deux fils, horloge et données (type APA102,
  2 broches, sans contrainte de temps). La donnée en 3,3 V vers des
  diodes en 5 V demande un adaptateur de niveau.
- **Pas des diodes** : le ruban trouvé (WS2812C-2020, 200 diodes par
  mètre) a un pas de 5 mm, serré pour une grille de 4 × 4 (15 mm de
  côté). Le pas et la pièce se choisissent avec la disposition.

### Dispositions de la façade (consignées le 2026-12-10, non arbitrées)

Communes aux deux : boîte en colonne entre la MK2 et la DT2, prises à
l'arrière, hauteur de 45 mm environ ; de l'arrière vers le joueur,
bypass et diode du relais, 4 diodes de page en ligne, grille de 4 × 4
des scènes (pad 1 en bas à gauche), encodeur de scènes, crossfader
vertical au plus près du joueur. Cotes estimées, sans pièce en main :
bypass 25 mm, pages 15, grille 50, encodeur 40, crossfader 80 avec le
débattement du capuchon, bouton 22, marge de 10 à chaque bout.

**Disposition 1 : un seul axe, A et B aux bouts du crossfader.**
80 × 295 mm (profondeur de la MK2, de mémoire, à mesurer). Plan de
jeu : 320 + 80 + 215 = 615 mm. Longueur occupée :
10 + 25 + 15 + 50 + 40 + 22 + 80 + 22 + 10 = 274 mm sur 295.

```
   arrière : prises
 +----------------+
 |  BYPASS (o) [ ]|
 |                |
 |   o  o  o  o   |   pages 1 à 4
 |                |
 |   o  o  o  o   |   13 14 15 16
 |   o  o  o  o   |    9 10 11 12
 |   o  o  o  o   |    5  6  7  8
 |   o  o  o  o   |    1  2  3  4
 |                |
 |     ( O )      |   SCENE, appui = page
 |                |
 |      [B]       |   magenta
 |      ---       |
 |       |        |
 |      [=]       |   XFADE, 60 mm
 |       |        |
 |      ---       |
 |      [A]       |   blanc
 +----------------+
     vers le joueur
```

- Pour : la boîte la plus étroite ; chaque bouton est au bout du fader
  qui mène à son emplacement.
- Contre : fader claqué en butée, les doigts arrivent sur le bouton, à
  22 mm (un appui seul ne fait rien, mais c'est inconfortable) ;
  « A tenu + encodeur » se fait à deux mains, A étant à 100 mm environ
  de l'encodeur.

**Disposition 2 : A et B décalés sur le côté du crossfader**, à
hauteur de chaque butée. 90 mm de large environ. Plan de jeu :
320 + 90 + 215 = 625 mm. Longueur occupée : 274 − 2 × 22 = 230 mm ;
la boîte peut garder 295 mm ou raccourcir.

```
    arrière : prises
 +------------------+
 |  BYPASS (o) [ ]  |
 |                  |
 |    o  o  o  o    |   pages 1 à 4
 |                  |
 |    o  o  o  o    |   13 14 15 16
 |    o  o  o  o    |    9 10 11 12
 |    o  o  o  o    |    5  6  7  8
 |    o  o  o  o    |    1  2  3  4
 |                  |
 |      ( O )       |   SCENE, appui = page
 |                  |
 |    ---           |
 |     |     [B]    |   magenta, à hauteur de la butée B
 |    [=]           |   XFADE, 60 mm
 |     |     [A]    |   blanc, à hauteur de la butée A
 |    ---           |
 +------------------+
     vers le joueur
```

- Pour : les butées du fader sont dégagées ; B se rapproche de
  l'encodeur.
- Contre : 10 mm de plus en largeur ; le côté des boutons (vers la
  MK2 ou vers la DT2) reste à choisir.

Non jugé sur le papier, pour les deux : l'affleurement de la façade
avec les dessus de la MK2 et de la DT2 (hauteurs des coques à
mesurer), la glisse du CFM-2 pour un fondu lent, le corps réel du
CFM-2, la place du Pi (85 × 56 mm), du Daisy et de la voie sèche sous
la façade. L'encodeur parcourt 64 scènes en 3 tours environ (20 à
24 crans par tour) : admis, c'est le secours quand la MK2 ne répond
pas.

Ce que cela retire de l'étude ci-dessous : les potentiomètres sans fin
et leur multiplexeur, l'encodeur SELECT, l'écran OLED, les boutons
CLEAR et BACK, et le partage du bus SPI entre l'écran et l'atténuateur.

Budget de broches révisé (proposition), sur les 31 de la Seed3 :

| Poste | Broches |
|---|---|
| Crossfader (entrée analogique) | 1 |
| Encodeur de scènes (2 voies et poussoir) | 3 |
| Boutons A, B | 2 |
| 16 diodes de scène, 4 de page et LED de A, B (une chaîne) | 1 |
| Entrée MIDI DIN (clock) | 1 |
| Atténuateur (SPI seul : horloge, données, sélection) | 3 |
| Relais | 1 |
| **Total** | **12** |

1 + 3 + 2 + 1 + 1 + 3 + 1 = 12 broches sur 31 (la liaison avec le Pi
passe par l'USB de la carte), contre 21 pour la
boîte à encodeurs. Entrées analogiques occupées : 1 sur 12. L'interrupteur de
bypass est câblé sur la commande du relais et ne prend pas de broche
(une de plus si le Daisy doit le savoir pour l'afficher sur la MK2).

À étudier avant d'arbitrer :

- **Alimentation** : 5 V pour le Pi (3 A, il alimente la MK2) et le
  Daisy, et ±15 V pour la voie sèche (atténuateur et étages). Une seule
  entrée d'alimentation avec un convertisseur ±15 V est à dimensionner ;
  le bruit du convertisseur et du Pi dans l'audio est à mesurer.
- **Boucle de masse** : la DT2 est reliée à la boîte en audio (Daisy et
  voie sèche) et en USB (Pi). Risque de ronflette numérique ; à mesurer,
  avec un isolateur USB ou le MIDI DIN vers la DT2 en repli.
- **Écrans de la MK2** : la règle de la 4.D tient (« l'app dessine,
  mr-brain affiche ») : le Daisy dessine avec `engine/Mk2Screens` et
  envoie les tranches, mr-brain les pousse. Coût du dessin sur la
  Seed3, hors du rappel audio : à mesurer (slice 9.E).
- **Charge du moteur sur la Seed3** : non mesurée (les 8 % d'un coeur
  valent pour le Pi 3B). `miss-track-bench` est à porter sur la carte.
- **Slices 7 et 8** : la bibliothèque `mk2` et l'hôte `pi/` restent
  utiles à l'app Mac et au banc ; dans cette boîte, c'est mr-brain qui
  tient la MK2. L'essai 8.C (audio du Pi par DAC I2S) n'est plus sur le
  chemin de la boîte.
- **Chiffrage** : fait le 2026-12-09, ci-dessous.

### Liste d'achat et chiffrage de la boîte réduite (2026-12-09)

Prix lus le 2026-12-09 par recherche web (pages de revendeurs, sans
date de relevé, la plupart en dollars hors taxes) ou donnés de mémoire
quand c'est dit. Pour l'ordre de grandeur, 1 $ hors taxes est compté
1 € TTC. Le Pi 3B, sa carte SD, son alimentation, la MK2 et les câbles
audio et MIDI sont déjà là et comptés 0 €. Rien n'est commandé.

Étape 1, plaque d'essai (moteur sur la Seed3, faders, diodes, liaison
avec le Pi ; pas de voie sèche) :

| Article | Qté | Prix | Source |
|---|---|---|---|
| Daisy Seed3 | 2 | 2 × 35 = 70 € | lu : 29,99 $ passé à 34,99 $ ; une de rechange |
| Câble USB-C de données | 1 | 5 € | mémoire |
| Plaques d'essai et fils | 2 + 1 lot | 15 € | mémoire |
| Crossfader : Behringer CFM-2, module Alpha Ultraglide de 60 mm, connecteur 4 broches | 1 | 12 € | lu : 12,10 € TTC chez Thomann, en stock |
| Encodeur de scènes à crans et à poussoir (type EC11), avec bouton | 1 | 3 € | mémoire ; remplace le 2026-12-10 le fader de scènes de 100 mm (12 €) |
| Ruban de diodes adressables 2020, 200 par mètre, 1 m | 1 | 13 € | lu : 12,98 $ ; 22 diodes servent ; pièce à revoir avec la disposition |
| Adaptateur de niveau 3,3 V vers 5 V | 1 | 2 € | mémoire |
| Poussoirs et capuchons pour A et B | 4 | 10 € | mémoire ; pièces Elektron non chiffrées |
| Entrée MIDI : optocoupleur H11L1, embase DIN, diodes | 2 + 1 + 5 | 8 € | mémoire |
| Résistances 1 %, condensateurs de découplage | 1 lot | 12 € | mémoire |
| Embases jack 6,35 mm | 4 | 6 € | mémoire |
| Frais de port (2 ou 3 commandes) | | 25 € | mémoire |
| **Total étape 1** | | **181 €** | |

70 + 5 + 15 + 12 + 3 + 13 + 2 + 10 + 8 + 12 + 6 + 25 = 181 €.

**Crossfader : Behringer CFM-2 (arbitré par l'utilisateur le
2026-12-09).** Il remplace les deux candidats de la question 21 pour la
plaque d'essai. Raisons : course de 60 mm, celle demandée ; 12,10 € en
stock chez Thomann, quand le mini Innofader Plus S coûte 100 $ plus
60 € de port. C'est très probablement un potentiomètre à glissière sur
une petite carte, à vérifier au multimètre à réception (brochage des
4 broches, valeur, loi). Limite : une piste qui s'use, pas un capteur
sans contact. Écartés après lecture :

- mini Innofader Plus S (innofader.com, 100 $) : sans contact, courbe
  linéaire d'usine, branché comme un potentiomètre à deux éléments ;
  alimentation en 3,3 V et course non confirmées. Il reste montable
  plus tard, le Daisy lisant une tension dans les deux cas ;
- mini Innofader Pro PT (60 $) : préprogrammé pour une platine de
  scratch, support vendu à part ;
- Behringer X1 (19,90 €) : optique sans contact, friction réglable,
  3 fils, mais sortie non documentée et dite numérique sur un forum.

Étape 2, boîte finie (voie sèche, alimentation, boîtier) :

| Article | Qté | Prix | Source |
|---|---|---|---|
| Atténuateur PGA2320 et adaptateur de boîtier SOIC | 1 | 20 + 3 = 23 € | lu : 19,52 à 21,39 $ |
| Convertisseur 5 V vers ±15 V, 2 W (type Traco TMH 0515D), et filtrage | 1 | 8 + 5 = 13 € | lu : 5,97 £ hors taxes ; filtrage de mémoire |
| Amplificateurs opérationnels (entrée, sommateur, gains du Daisy) | 4 | 10 € | mémoire |
| Relais de signal à 2 inverseurs et sa commande | 1 | 6 € | mémoire |
| Alimentation 5 V de la boîte | 1 | 15 € | mémoire ; courant à dimensionner |
| Embases jack de façade | 4 | 8 € | mémoire |
| Interrupteur de bypass | 1 | 3 € | mémoire |
| Prises USB de façade (MK2, DT2) | 2 | 12 € | mémoire |
| Boîtier en aluminium | 1 | 35 € | mémoire ; taille fixée par le Pi et la voie sèche |
| Plaque à souder ou circuit imprimé | 1 | 15 € | mémoire |
| Visserie, entretoises, boutons | 1 lot | 10 € | mémoire |
| Frais de port | | 15 € | mémoire |
| **Total étape 2** | | **165 €** | |

23 + 13 + 10 + 6 + 15 + 8 + 3 + 12 + 35 + 15 + 10 + 15 = 165 €.

- **Total de la liste** : 181 + 165 = 346 €.
- **Version minimale** (une seule Seed3) : 346 − 35 = 311 €.
- **En option** : isolateur USB si la boucle de masse s'entend, environ
  20 € (mémoire).
- **Part des prix lus** : 70 + 12 + 13 + 20 + 8 = 123 € sur 346 ;
  le reste, 223 €, est estimé de mémoire, à confirmer en remplissant
  les paniers.
- **Comparaison** : la boîte à encodeurs était estimée de mémoire à
  550 à 750 €. Le gain est de l'ordre de 200 à 400 €
  (550 − 346 = 204, 750 − 346 = 404), dont une centaine vient du
  crossfader.

À vérifier avant de commander : le courant demandé par la voie sèche
sur le ±15 V (66 mA par rail sur le TMH 0515D) et son bruit de sortie,
la disponibilité de la Seed3 en Europe, et le prix des pièces
Elektron si elles sont gardées pour A et B.

Sources : forum.pedalpcb.com (prix des Seed), musiciansfriend.com et
walmart.com et innofader.com (mini Innofader), thomann.fr (Behringer
CFM-2 et X1), mouser.ca (glissières Bourns de 100 mm),
digikey.com et findchips.com (PGA2320IDW), uk.rs-online.com (Traco
TMH 0515D), superlightingled.com (ruban WS2812C-2020),
forum.electro-smith.com (NeoPixel dans libDaisy).

## Matériel

- **Cœur** : carte Daisy Seed3 (Electrosmith), audio stéréo, sans
  système d'exploitation (cf. Constats slice 0).
- **Prototype sur plaque d'essai** (décidé le 2026-12-08 ; il vient
  après le prototype sur le Mac, en slice 4.P) : Seed3 nue,
  avec un vrai crossfader, les 8 encodeurs, l'encodeur SELECT, l'écran,
  les 3 boutons et l'entrée MIDI de clock. Pas de Daisy Pod. L'entrée ligne est un simple pont de
  résistances (−14 dB), la sortie de la carte va telle quelle vers
  l'écoute : la voie sèche et les étages définitifs attendent la
  slice 5. Liste d'achat ci-dessous.
- **Boîte finale** : Daisy Seed nu sur une carte maison, avec étages
  d'entrée et de sortie au niveau ligne de la DT2, voie sèche
  (atténuateur à commande numérique, sommateur), alimentation ±15 V,
  relais, entrée MIDI isolée par optocoupleur (clock de la DT2),
  crossfader, 8 encodeurs à poussoir, encodeur SELECT, écran, 3 boutons,
  interrupteur de bypass, LED.
- **Encodeur SELECT** : gros, à crans francs, à poussoir, sur le modèle
  de l'encodeur maître de la MK2. Référence à choisir avec la façade
  (question 12) ; sur la plaque d'essai, un EC11 à crans avec un gros
  capuchon en tient lieu.
- **Écran** (proposition, à vérifier sur fiche) : OLED monochrome
  128 × 64 en liaison SPI, de type SSD1306 ou SSD1309. Le SPI plutôt
  que l'I2C pour envoyer une image complète sans attente sensible ; le
  rafraîchissement se fait hors du callback audio. Taille à choisir :
  8 cases avec barre et repères sont serrées sur 1,3 pouce, un modèle
  de 2,4 pouces est à regarder. Pilote dans libDaisy à confirmer dans
  le dépôt. Un OLED se lit bien de nuit, mal en plein soleil.

### Commandes proches de celles d'Elektron (demande et recherche du 2026-12-08)

Demande de l'utilisateur : encodeurs, boutons et écran très proches de
ceux des machines Elektron. Elektron ne publie pas ses références ; ce
qui suit vient de forums et d'annonces de pièces, rien n'a été lu sur
une fiche ni mesuré.

| Commande | Ce qui est établi | Ce qui ne l'est pas |
|---|---|---|
| Encodeurs de la Digitakt | un démontage (forum Mutable Instruments) dit que ce sont des potentiomètres sans fin, probablement sinus / cosinus ; une annonce de pièce parle d'un « Alpha endless encoder », le même pour LEVEL / DATA et pour A à H | la référence exacte, la valeur, la présence du poussoir sur la pièce |
| Encodeurs des machines MK1 (Analog Four, Rytm, Octatrack) | un message d'Elektronauts donne la référence Mouser `PEC16-4020FS0024`, encodeur incrémental (série PEC16, Bourns par déduction), et précise qu'elle ne va pas sur une Digitakt | crans, poussoir, impulsions par tour : à lire sur la fiche |
| Touches | un capuchon posé sur un poussoir tactile ; Elektron vend le jeu de capuchons, et un revendeur un poussoir tactile de rechange compatible | la marque et la référence du poussoir, le montage des LED |
| Écran | OLED 128 × 64 (caractéristiques publiées) | la diagonale, le contrôleur |

**Tranché par l'utilisateur le 2026-12-08 : potentiomètres sans fin.**
Un modèle courant convient, pourvu qu'il soit précis et agréable : la
pièce d'Elektron n'est pas exigée. Candidat à lire sur fiche : Alpha
RV112FF (360° sans fin, double piste). Deux points relevés dans les
extraits de sa fiche, à confirmer : durée de vie donnée pour 15 000
tours, ce qui est peu pour un bouton de jeu, et pas de poussoir. Sans
poussoir, le CLEAR passe par un bouton CLEAR tenu + encodeur tourné,
le geste du prototype Mac (ERASE de la MK2) : proposition, question 20.

Les deux voies comparées :

- **Potentiomètre sans fin, comme la Digitakt.** Chaque bouton rend
  deux tensions, lues en analogique, et le firmware en tire l'angle.
  8 encodeurs = 16 entrées analogiques, plus le crossfader et l'échelle
  des poussoirs : 18, pour 12 disponibles sur la Seed3. Il faut donc un
  multiplexeur analogique à 16 voies (ou deux à 8 voies), 4 broches
  d'adresse et 1 ou 2 entrées. Le toucher est celui de la Digitakt ; le
  code de lecture est à écrire et à filtrer.
- **Encodeur incrémental sans crans, comme les MK1.** Deux broches
  numériques par encodeur, le budget de broches ci-dessous ne change
  pas, et le moteur lit déjà des pas relatifs. Le toucher est celui
  d'une Octatrack plutôt que d'une Digitakt.

Touches : le plus proche est de monter les pièces d'Elektron mêmes,
capuchons du jeu de rechange et poussoirs tactiles compatibles, avec
une LED par touche. À confirmer : l'entraxe et la hauteur que le
capuchon impose à la façade.

Écran : mesurer la diagonale de l'écran de la DT2 de l'utilisateur,
puis prendre le module SSD1309 128 × 64 en SPI de la taille la plus
proche (1,54 ou 2,42 pouces sont courants).

### Boutons de la boîte (2026-12-08)

L'utilisateur accepte d'ajouter des boutons quand ils servent le jeu.

| Bouton | Rôle | Statut |
|---|---|---|
| A, B | emplacements des scènes | arbitré |
| CAPTURE | capture et recapture | arbitré |
| CLEAR | tenu + encodeur tourné : retire le verrou (avec A ou B tenu) ou la retouche ; tenu + appui de SELECT : reset général. C'est le geste de ERASE sur la MK2 | décidé le 2026-12-08, les encodeurs n'ayant pas de poussoir |
| BACK | referme le menu d'un appui, annule une demande `OK ?` | proposition : répond à la sortie du menu jugée longue (« Slice 3 », 3.D) |

Écartés pour l'instant, faute de besoin constaté : un SHIFT (SELECT a
son propre encodeur sur la boîte) et des boutons de scène (les pads
n'existent que sur la MK2).

### Crossfader (pièce principale, à choisir : question 21)

Le fader se lit comme une tension sur une entrée analogique, quelle que
soit la pièce. Trois familles, de mémoire et sans fiche lue :

| Famille | Pour | Contre |
|---|---|---|
| Fader de DJ sans contact (type Innofader d'Audio Innovate) | pas de piste qui s'use, glisse très libre, sort une tension, tension de glisse réglable sur certains modèles | course courte (45 mm environ), prix, alimentation en 3,3 V et encombrement à lire sur fiche |
| Potentiomètre à glissière à piste plastique, 60 mm (type ALPS RS60, Bourns PTA) | peu cher, course longue, glisse freinée qui aide un fondu lent | la piste s'use et finit par cracher, toucher moins net |
| Pièce de rechange de l'Octatrack, par le support d'Elektron | le toucher exact | environ 90 £ pour la MK1 d'après un forum, câblage et sortie inconnus, pièce de la MKII dite en fin de vie |

**Demandé par l'utilisateur le 2026-12-08 : glisse libre de DJ, course
de 60 mm.** Les deux ne se trouvent pas ensemble dans ce qui a été lu :

- le manuel de l'Innofader (modèle d'origine) donne une course de
  41 mm et une alimentation de 2,25 à 12,5 V, donc compatible avec le
  3,3 V de la Seed3 ; le mini Innofader mesure 73 × 17 × 11 mm et se
  commande en tension de glisse ferme (mixage) ou légère (scratch).
  Course et alimentation du mini : à confirmer sur sa fiche ;
- les glissières de 60 mm trouvées sont des faders de console à piste
  (ALPS RS60N11, ALPS RS6011 « Super P Fader », 10 kΩ linéaire), sans
  effort de manoeuvre publié dans ce qui a été lu ;
- aucun fader sans contact de 60 mm n'a été trouvé.

Proposition : acheter les deux pour la plaque d'essai, le mini
Innofader en tension légère et une ALPS de 60 mm, et trancher à la
main entre la glisse et la course (question 21).
Sur le prototype Mac le fondu a 16 crans ; un vrai fader est continu,
avec un lissage et une petite zone morte aux deux butées.

### Budget de broches

La Seed3 offre 31 broches d'entrée-sortie, D0 à D30, dont 12 lisibles
en analogique (cf. Constats slice 0). Câblées une à une, les commandes
en demandent 44 : encodeurs d'effet 8 × 2 = 16, leurs poussoirs 8,
SELECT 3, écran 5, atténuateur 3, crossfader 1, boutons 3,
entrée MIDI 1, relais 1, LED 3, soit
16 + 8 + 3 + 5 + 3 + 1 + 3 + 1 + 1 + 3 = 44. La longueur de la boucle
passe par SELECT et ne prend aucune broche (décision du 2026-12-08, le
sélecteur à 3 positions est abandonné).

Économies retenues (propositions, à vérifier sur la plaque d'essai) :

| Astuce | Avant | Après |
|---|---|---|
| Les 8 poussoirs de CLEAR sur une échelle de résistances, lue par une seule entrée analogique : chaque poussoir donne une tension différente. Un seul appui lu à la fois, ce qui suffit au CLEAR | 8 | 1 |
| Écran sans broche de remise à zéro (circuit RC au démarrage, à vérifier sur la fiche du module) | 5 | 4 |
| Atténuateur sur le bus SPI de l'écran, avec sa seule broche de sélection (à vérifier sur les fiches des deux composants) | 3 | 1 |
| Clock et boucle affichées à l'écran, LED du relais câblée sur la commande du relais | 3 | 0 |

Le geste du CLEAR ne change pas : A ou B tenu, appui sur l'encodeur.
Les boutons A, B, CAPTURE et le poussoir de SELECT gardent chacun leur
broche : ils se tiennent pendant qu'on agit ailleurs, et CAPTURE doit
répondre sans retard.

| Poste | Plaque d'essai (slice 4.P) | Boîte finale |
|---|---|---|
| Encodeurs d'effet : 16 tensions par un multiplexeur 16 voies (4 broches d'adresse, 1 entrée analogique) | 5 | 5 |
| Bouton CLEAR (à la place des 8 poussoirs et de leur échelle, décision du 2026-12-08) | 1 | 1 |
| Bouton BACK (proposition) | 1 | 1 |
| SELECT (2 + poussoir) | 3 | 3 |
| Écran | 4 | 4 |
| Atténuateur | 0 | 1 |
| Crossfader | 1 | 1 |
| Boutons A, B, CAPTURE | 3 | 3 |
| Entrée MIDI | 1 | 1 |
| Relais | 0 | 1 |
| **Total** | **19** | **21** |

- **Prototype** : 5 + 1 + 1 + 3 + 4 + 1 + 3 + 1 = 19 broches sur 31.
  Entrées analogiques occupées : 2 sur 12 (multiplexeur, crossfader).
- **Boîte finale** : 19 + atténuateur 1 + relais 1 = 21 pour 31. Les
  10 broches libres laissent la place aux LED des touches et évitent
  D29 / D30 (question 16).
- Avant le choix des potentiomètres sans fin (2026-12-08), le compte
  était de 29 et 31 avec 16 broches numériques pour les encodeurs.
- À mesurer sur la plaque d'essai : le temps de balayage des 16 voies
  et le bruit de lecture, qui fixent la finesse réelle d'un encodeur
  (visée : les 1024 pas par tour de la MK2).

### Liste d'achat de la plaque d'essai (slice 4.P)

Achat reporté : il attend que le fonctionnement soit validé à l'oreille
sur le prototype Mac (slices 1 à 4).

| Article | Qté | Remarque |
|---|---|---|
| Daisy Seed3 | 2 | une de rechange ; vérifier si les barrettes de broches sont soudées ou fournies |
| Câble USB-C de données | 1 | alimentation et flashage de la carte |
| Plaque d'essai 830 points | 3 | |
| Fils de câblage pour plaque d'essai | 1 lot | mâle-mâle |
| Mini Innofader, tension légère (scratch) | 1 | crossfader candidat à glisse libre, course de 41 mm environ ; course, alimentation en 3,3 V et brochage à confirmer sur fiche |
| Glissière ALPS 60 mm, 10 kΩ linéaire, simple piste (RS60N11 ou RS6011), avec bouton | 1 | crossfader candidat à course de 60 mm ; les deux se comparent à la main |
| Potentiomètre sans fin 360° à double piste, avec bouton | 10 | 8 effets + 2 de rechange ; candidat Alpha RV112FF, valeur, durée de vie et axe à lire sur fiche |
| Multiplexeur analogique 16 voies (type CD74HC4067, sur carte d'adaptation) | 2 | 1 de rechange |
| Encodeur rotatif EC11 à crans et à poussoir, avec gros capuchon | 1 | tient lieu de SELECT ; le modèle définitif se choisit avec la façade |
| Écran OLED 128 × 64 en SPI, SSD1309 | 2 | 1 de rechange ; diagonale à aligner sur celle de la DT2, à mesurer (1,54 ou 2,42 pouces) |
| Poussoir tactile de rechange compatible Elektron | 7 | A, B, CAPTURE, CLEAR, BACK + 2 de rechange ; à souder sur une plaquette pour la plaque d'essai |
| Jeu de capuchons de touches Elektron | 1 | à demander à Elektron ; 5 servent |
| LED 3 mm blanche ou rouge, sous chaque touche | 7 | état de A, B, CAPTURE ; elles reprennent des broches si elles sont pilotées, à compter en 4.P |
| Optocoupleur H11L1 | 2 | entrée MIDI + 1 de rechange ; référence à aligner sur le montage MIDI 3,3 V de la fiche Seed3 |
| Embase DIN 5 broches femelle | 1 | clock de la DT2 |
| Diode 1N4148 | 5 | protection des entrées MIDI |
| Embase jack 6,35 mm mono | 4 | entrées et sorties L / R |
| Assortiment de résistances couche métal 1 % | 1 | dont 220 Ω (MIDI), 10 kΩ et 2,4 kΩ (pont d'entrée), et de quoi monter l'échelle des 8 poussoirs |
| Condensateurs céramique 100 nF | 10 | découplage |
| LED 3 mm et résistances 1 kΩ | 5 | clock, boucle, relais |
| Câble MIDI DIN | 1 | DT2 MIDI OUT vers le prototype |
| Câbles jack 6,35 mm | 4 | DT2 vers prototype, prototype vers écoute |

Pont d'entrée : 10 kΩ en série, 2,4 kΩ à la masse, soit
2,4 / (10 + 2,4) = 0,194, 20 × log(0,194) = −14,3 dB. La crête de la
DT2, 17,4 V crête à crête, arrive à 17,4 × 0,194 = 3,4 V, sous les
3,6 V admis.

Hors de cette liste, à commander après le schéma détaillé de la
slice 5 : PGA2320 et son adaptateur de boîtier, amplificateurs
opérationnels, relais, alimentation ±15 V, embases jack stéréo,
boîtier, encodeur SELECT définitif, et registres à décalage si la
question 16 les retient.

## Firmware

- **Le moteur (boucle, étirement, effets, scènes) est écrit en C++
  sans dépendance au matériel.** Il tourne d'abord dans l'app du Mac
  (§ Prototype sur le Mac), puis sur la Seed3. Tests en miroir des
  sources, sur fichiers audio et clock simulée.
- Sur la Seed3 : libDaisy pour le matériel (proposition). Les effets
  pris dans DaisySP doivent se compiler aussi sur le Mac, à vérifier en
  slice 3 ; sinon ils sont écrits dans le moteur.
- Rien de bloquant dans le callback audio : pas d'allocation, pas de
  verrou.

## Phases

> **Déplacement du 2026-12-23 (v0.44.0).** `mk2/`, `host/Queue.h` et la
> classe `Screen` vivent dans `../libs/` (`libs/mk2/`, `libs/host/`,
> `libs/screen/`), partagés avec `miss-tables`. Depuis le 2026-12-24
> (v0.45.0), les effets de `engine/LoopFx` vivent dans `libs/fx/`, une
> classe par effet ; `LoopFx` les assemble, sans changement de son. Les sections plus bas
> citent les chemins d'avant ; cibles CMake `oalam-mk2`, `oalam-mk2-hid`.
> `miss-track-pi` n'a pas été reconstruit sur le Pi depuis.

| Slice | Contenu | Statut |
|---|---|---|
| 0 | Vérifications : carte et révision, niveaux et symétrie des sorties DT2, clock DIN de la DT2, fiches de l'atténuateur et niveau d'entrée du Daisy, schéma de principe de la voie sèche | faite le 2026-12-08 sur fiches (cf. Constats slice 0) ; restent deux essais sur la machine, questions 4 et 13 |
| 1 | Prototype sur le Mac (§ Prototype sur le Mac) : moteur C++ et app JUCE, entrée Overbridge, clock USB de la DT2, MK2 par mr-brain et port MIDI virtuel, crossfader à l'encodeur maître ; mémoire tournante, capture rétroactive de 1 / 2 / 4 mesures, boucle au tempo de capture | faite le 2026-12-08 (v0.2.2, cf. « Slice 1 ») : 27 tests du moteur verts, validée à l'essai avec la DT2 en Overbridge et `mr-brain trackz` (tempo, boucle, capture, fenêtre ; course du fondu ramenée à 16 crans) |
| 2 | Étirement, sur le Mac : la boucle suit la clock quand le tempo change, méthode par tranches | codée le 2026-12-08 (v0.3.0, cf. « Slice 2 ») : 39 tests du moteur verts, app compilée et lancée ; étirement jugé opérationnel à l'essai, comblement par la fin à l'envers retenu |
| 3 | Effets, sur le Mac : 8 paramètres aux 8 encodeurs de la MK2, valeurs à l'écran, rubrique `EFFETS` du menu (liste en § Effets sur la boucle) | cadrée le 2026-12-08 (cf. « Slice 3 »), découpée en 3.A à 3.D ; 3.A faite et validée à l'essai (v0.4.0) ; 3.B faite (v0.5.0, 53 tests verts), `FRZ` validé à l'essai, niveaux de `REV` et de `LOFI` recalés sur mesure ; 3.C faite (v0.6.0, 66 tests verts), `RTRG` et `SPD` revus puis validés à l'essai ; 3.D faite (v0.7.0, 79 tests verts), les quatre réglages du menu validés à l'essai |
| 4 | Scènes et projets, sur le Mac (§ Scènes et projets) : verrous, CLEAR, banque de 16 scènes au SELECT, fondu numérique, projets sauvés dans un fichier | cadrée le 2026-12-08 (cf. « Slice 4 »), découpée en 4.A à 4.C ; 4.A codée (v0.8.0, 91 tests verts), à essayer ; 4.B codée (v0.9.0, 98 tests verts), essayée ; 4.D écrans de la MK2 codée (v0.10.0, 102 tests verts), à essayer ; 4.E scènes aux pads codée (v0.12.0, 108 tests verts), à essayer ; 4.C projets codée (v0.13.0, 112 tests verts), à essayer |
| 4.P | Portage sur plaque d'essai : Seed3 nue, crossfader, encodeurs, écran OLED, boutons, entrée MIDI en DIN ; même moteur, mesure de la charge avec la reverb, projets en flash, achat du matériel | suspendue le 2026-12-08 (coût, cf. décision en tête) ; étude du matériel gardée |
| 5 | Boîte : voie sèche analogique, relais, étages d'entrée et de sortie, boîtier | suspendue le 2026-12-08 (coût) |
| 6 | Mesures de qualité et essai sur un enchaînement de solaris | à cadrer |
| 7 | MK2 lue par l'app : bibliothèque C++ de la Maschine MK2 (HID, LED, écrans), sans mr-brain ni port MIDI virtuel | cadrée et confirmée le 2026-12-09 (cf. « Slice 7 ») ; 7.A codée (v0.14.0, 128 tests verts) ; 7.B codée (v0.15.0, 135 tests verts), vérifiée sur la machine le 2026-12-09 ; 7.C codée (v0.16.0, 146 tests verts ; 149 en v0.17.0), à essayer sur la machine |
| 8 | Hôte du moteur sur le Pi, sans fenêtre : audio par JACK, clock de la DT2, MK2 en HID ; le Pi comme troisième cible du moteur | cadrée le 2026-12-09 (cf. « Slice 8 »), découpée en 8.A à 8.C ; propositions confirmées le 2026-12-09 ; 8.A codée (v0.18.0) et commitée, essayée sur le Pi : le moteur tourne, la sortie par le pont vers la prise casque décroche (cf. « État de 8.A ») ; limiteur de la boucle ajouté, validé à l'essai sur le Mac le 2026-12-09 ; 8.B et 8.C à venir |
| 9 | Boîte réduite sur plaque d'essai (§ Boîte réduite) : Seed3, crossfader CFM-2, encodeur de scènes, boutons A et B, 22 diodes, clock DIN, liaison USB MIDI avec le Pi et mr-brain ; sans voie sèche | cadrée le 2026-12-09 (cf. « Slice 9 »), découpée en 9.A à 9.E ; propositions confirmées le 2026-12-09 ; façade révisée le 2026-12-10 (encodeur de scènes) ; à coder, 9.A et 9.B se font sans matériel |
| 10 | Gabarit d'effets par scène : chaque scène choisit ses 8 paramètres, ordre de la chaîne par les cases, poids et quota par effet | cadrée le 2026-12-09 (cf. « Slice 10 »), découpée en 10.A à 10.H ; confirmée le même jour, 9 effets retenus en 3 lots, plus le `LFO` ; 10.A codée (v0.19.0, 178 tests verts) ; 10.B codée (v0.20.0, 186 tests verts) ; 10.D codée le 2026-12-10 (v0.21.0, 195 tests verts) ; 10.H (`LFO`) cadrée, confirmée et codée le 2026-12-10 (v0.22.0, 203 tests verts) ; 10.E (lot 2) cadrée, confirmée et codée le 2026-12-10 (v0.23.0, 211 tests verts) ; essai du 2026-12-10 sur la MK2 (§ « Essai du 2026-12-10 ») : `DROP`, `COMB` et `LFO` validés, `GATE` corrigé, seconds liés à leur principal, 10.I (`GAIN`, vu-mètres) codée (v0.25.0, 218 tests verts) ; restent à essayer : `GATE` corrigé, `DUCK` sur un autre pattern, 10.E, 10.I, reset général, projets ; 10.C close le 2026-12-13 sur la mesure du Mac, sans quota ni refus (v0.32.0) ; 10.F cadrée le 2026-12-13, `RISE` codé (v0.33.0) et `GRAIN` codé (v0.34.0, 268 tests verts), jamais écoutés ; 10.G définitive à coder |
| 11 | Vignettes d'effet en pixels sur les écrans de la MK2, une par case du gabarit, nom dessous ; la fenêtre du Mac affiche ces deux écrans (question 26) | cadrée, confirmée et codée le 2026-12-10 (v0.27.0, cf. « Slice 11 », 226 tests verts) ; validée par l'utilisateur dans la fenêtre du Mac le 2026-12-10 ; à essayer sur la MK2 (fluidité non mesurée) |
| 12 | Clock tirée de l'audio quand aucune clock MIDI n'arrive : tempo, temps et barre de mesure devinés sur l'entrée, pour capturer un lecteur du Mac routé dans BlackHole | demandée, arbitrée et codée le 2026-12-19 (v0.35.0, cf. « Slice 12 », 281 tests verts) ; essayée dans l'app le même jour sur un lecteur routé dans BlackHole, jugée bonne par l'utilisateur ; la grille repart encore trop souvent sur le morceau rejoué hors ligne, à régler sur des morceaux à tempo connu |
| 13 | 8 types de scène aux 8 boutons au-dessus des écrans de la MK2, 8 variations par banque aux boutons GROUP A à H, reclic = banque suivante, scène toujours posée en B ; l'emplacement A n'est plus exposé, les pads sont libérés | demandée et cadrée le 2026-12-19 (cf. « Slice 13 ») ; modèle, types, reclic, écrans et repli `mr-brain trackz` arbitrés par l'utilisateur ; 13.A à 13.D codées le 2026-12-19 (v0.40.0), validées à l'essai sur la MK2 le 2026-12-21 ; proposition 6 révisée (la scène suit la banque) et réglage local à la scène ajouté le même jour ; 13.F faite le 2026-12-21 (`project-5.json` rangé par type, 52 scènes, à écouter) ; reste 13.E |
| 14 | Valeur de départ d'un verrou : bouton de scène tenu + encodeur écrit le départ fader côté A, l'arrivée côté B ; le fondu va de l'un à l'autre | demandée et cadrée le 2026-12-19 (cf. « Slice 14 ») ; modèle, geste et les 3 questions arbitrés par l'utilisateur ; 14.A codée le 2026-12-19 (v0.41.0), validée à l'essai sur la MK2 le 2026-12-21 ; 14.B (projets) et 14.C (écrans, README) codées le 2026-12-21 (v0.42.0), `SAVE` puis `LOAD` des départs à essayer |
| 15 | Une case = un effet = son niveau ; les seconds quittent les cases pour une page de réglages par effet aux 8 encodeurs, par projet ; le menu `FX` disparaît | cadrée le 2026-12-28 (cf. « Slice 15 », et `miss-tables/ARBITRAGES.md`, « Slice 26 ») ; 3 points arbitrés, propositions 1 à 8 confirmées le 2026-12-29 (pages ouvertes par BROWSE) ; à coder après la slice 26 de `miss-tables` |

Critère de fin du projet :

- **Côté A** : un enregistrement de la DT2 en direct et un enregistrement
  à travers la boîte, crossfader en butée A, s'annulent par inversion de
  phase jusqu'au bruit de fond de la carte son. Même essai boîte éteinte.
- **Transition** : sur B → C (160 → 142), capture de 2 mesures, fondu
  vers B, changement de banque, retour en A, sans clic ni saut de niveau.
- **Panne** : alimentation retirée en plein jeu, le direct continue.

## Slice 1 : capture et boucle sur le Mac (faite et validée à l'essai le 2026-12-08, v0.2.2)

Exemple : la DT2 joue B-FLATIRON à 160 BPM, branchée au Mac en USB.
`mr-brain trackz` tourne dans un terminal, l'app `miss-track` est
ouverte et affiche `160 BPM  2 BAR`. Un appui sur REC : `LOOP`
s'allume, rien ne change à l'oreille. Encodeur maître tourné vers la
droite : le direct s'efface, les 2 dernières mesures tournent en
boucle. Retour à gauche jusqu'en butée : le direct revient, `LOOP`
s'éteint.

But : entendre une boucle capturée et le fondu, avec les commandes de
la MK2. Pas encore d'étirement (slice 2), d'effets (slice 3) ni de
scènes (slice 4).

Ce que la slice livre :

- **Clock** : tics, Start et Stop de la DT2 reçus par son port MIDI
  USB ; tempo affiché ; barres de mesure comptées depuis le Start
  (96 tics).
- **Mémoire tournante** de l'entrée, 5 mesures au tempo le plus lent
  (§ Capture et boucle).
- **Capture** de 1, 2 ou 4 mesures, calée sur la dernière barre de
  mesure passée : au bouton, à la sortie de la butée A, et recapture à
  la barre suivante quand une boucle joue. Relâchement au retour en A.
- **Boucle au tempo de sa capture** : si la DT2 change de tempo, la
  boucle se décale, c'est attendu jusqu'à la slice 2.
- **Fondu numérique** entre le direct et la boucle, à puissance
  constante (proposition), lissé entre deux crans de l'encodeur maître.
- **Longueur** : SHIFT tenu + encodeur maître.
- **Fenêtre** : l'écran de la boîte en 128 × 64, agrandi, réduit à la
  ligne d'état (tempo, longueur, boucle en mémoire) et à la position du
  fondu.

Hors de la slice : menu, cases de paramètres, boutons A et B (transmis
par mr-brain mais sans effet avant la slice 4), projets.

### Table des messages MIDI, MK2 → app (fait foi)

Port virtuel `mr-brain trackz`, créé par mr-brain, canal 1.
mr-brain ne fait que traduire : SHIFT, l'accélération des encodeurs et
le sens des gestes sont interprétés dans l'app, pour que cette logique
soit déjà celle de la boîte.

| Commande MK2 | Rôle | Message |
|---|---|---|
| Encodeurs 1 à 8 | paramètres d'effet (slice 3) | CC 16 à 23, relatif |
| Encodeur maître | crossfader ; SELECT avec SHIFT | CC 24, relatif |
| Appui de l'encodeur maître | poussoir de SELECT avec SHIFT | CC 25 |
| SHIFT | bascule l'encodeur maître en SELECT | CC 26 |
| (clavier du Mac seul) | bouton A ; plus émis par la MK2 depuis la 13.B | CC 27 |
| (clavier du Mac seul) | bouton B ; plus émis par la MK2 depuis la 13.B | CC 28 |
| REC | CAPTURE | CC 29 |
| Pads 1 à 16 | sans rôle depuis la slice 13 : ni lus par le moteur, ni émis par la façade | CC 32 à 47 |
| GROUP A à H | banque A à H, à l'appui ; la banque reste, la scène en place laisse la place à celle du même bouton dans cette banque (slice 13) | CC 48 à 55 |
| Boutons 1 à 8 au-dessus des écrans | bouton de scène : pose la scène de son type dans la banque courante en B et tient B ; reclic au relâchement = banque suivante (slice 13) | CC 56 à 63 |
| ERASE | CLEAR, avec A ou B tenu et un encodeur tourné (slice 4) ; A ou B tenu, appuyé puis relâché seul : l'emplacement est libéré ; tenu + appui de l'encodeur maître : valeurs courantes au neutre et emplacements A et B vides, la banque de scènes n'est pas touchée | CC 30 |
| SHIFT relâché, depuis `mr-brain play` (slice 35 de `mr-brain/ARBITRAGES.md` ; codé le 2026-12-28, v0.46.0, jamais écouté) | retour en A : le fondu revient en butée A d'un coup, la boucle est relâchée | CC 31 |

- **Relatif** : la valeur porte le déplacement depuis le message
  précédent, 64 + n pour n pas vers la droite, 64 − n vers la gauche.
  Encodeurs 1 à 8 : n en pas bruts (1024 par tour). Encodeur maître :
  n en crans (16 par tour).
- **Boutons** : 127 à l'appui, 0 au relâchement.
- **Retour de l'app vers la MK2** : aucun dans cette slice pour les
  LED, mr-brain allume lui-même GROUP A, GROUP B et REC (proposition).
  Les écrans reviennent en SysEx depuis la 4.D (cf. « Écrans de la MK2
  (4.D) », dont la table fait foi).

### Côté mr-brain

Une sous-commande `mr-brain trackz` : elle ouvre la MK2, crée le port
virtuel et traduit selon la table. Elle n'ouvre pas la DT2 et ne lance
pas le moteur de mr-brain : pendant l'essai, la MK2 ne joue pas la DT2.
Codée le 2026-12-08 dans mr-brain v0.54.0 ([[mr-brain/SPEC]], slice 28) ;
option `--show` pour voir chaque message dans la console.

### Côté miss-track

Rangement (proposition), sur le modèle de mr-soundz (CMake, JUCE et
Catch2 par FetchContent, tests en miroir) :

| Dossier | Contenu |
|---|---|
| `engine/` | moteur C++ sans JUCE ni libDaisy : suivi de la clock, mémoire tournante, capture, lecteur de boucle, fondu, et l'interprétation des commandes (SHIFT, crans, butées) |
| `app/` | hôte JUCE autonome : entrées et sorties audio, ports MIDI, fenêtre |
| `tests/` | tests du moteur, sur signaux et clock simulés |

- **Audio** : entrée = le périphérique Overbridge de la DT2, canaux du
  main L / R ; sortie = la carte son du Mac ; 48 kHz. À vérifier au
  premier lancement : la place du main dans les canaux Overbridge, et
  l'ouverture de deux périphériques distincts en entrée et en sortie.
- **Rien de bloquant dans le callback audio** : les commandes et la
  clock y entrent par une file sans verrou.

### Choix faits en codant (2026-12-08, à juger à l'essai)

- **Fondu** : 16 crans de l'encodeur maître pour la course, soit
  1 tour, sans accélération (32 crans jugés trop longs à l'essai du
  2026-12-08, course divisée par 2, v0.2.1 ; 16 crans validés à
  l'essai, accélération remise à plus tard, peut-être) ; gain lissé sur 10 ms entre deux crans ;
  puissance constante.
- **Point de bouclage** : sur les 5 dernières millisecondes, la fin de
  la boucle glisse vers ce qui précédait son début dans la mémoire, pour
  que le dernier échantillon rejoigne le premier sans saut. Même fondu
  de 5 ms quand une boucle en remplace une autre (recapture).
- **Tempo** : pente d'une droite de régression sur les 384 derniers
  tics, pour lisser la gigue de l'USB ; un tic à plus d'un quart de tic
  de la droite vaut changement de tempo et repart d'une fenêtre courte.
  La longueur de la boucle est 96, 192 ou 384 fois cette pente.
- **Sans Start vu** (app lancée pendant que la DT2 joue) : les mesures
  sont comptées depuis le premier tic reçu et l'écran affiche
  `START ?` ; un Stop puis Play sur la DT2 recale.
- **Pas de capture** sans clock, à l'arrêt, ou tant que les mesures
  demandées ne sont pas passées depuis le Start ; l'écran ne dit pas
  encore pourquoi.
- **Mémoire** dimensionnée pour 120 BPM sur le Mac, par marge ; en
  dessous de ce tempo la capture de 4 mesures est refusée.
- **Langue de l'interface** : anglais pour l'écran de la boîte et la
  fenêtre de l'app (décision du 2026-12-08, v0.2.2) ; code, tests et
  docs restent en français.
- **Écran** : rendu 128 × 64 écrit dans le moteur (`engine/Screen`),
  police 5 × 7 réduite aux signes utilisés ; la fenêtre l'agrandit 5 fois.
- **Ports** : la clock est prise sur le premier port MIDI dont le nom
  contient `Digitakt`, les commandes sur le port `mr-brain trackz` ; les
  deux sont ouverts dès qu'ils apparaissent, dans n'importe quel ordre.
- **Audio** : au premier lancement, l'entrée est le périphérique dont le
  nom contient `Digitakt`, sinon aucune (jamais le micro du Mac, pour
  éviter le larsen) ; le bouton `Audio...` choisit les périphériques et
  la paire de canaux du main, réglages gardés d'un lancement à l'autre.

### Critère de fin

- **Tests** : à 160 BPM et 48 kHz, une capture de 2 mesures fait
  8 temps × 60 / 160 = 3 s, soit 3 × 48 000 = 144 000 échantillons, et
  commence sur une barre de mesure ; 1 et 4 mesures de même (72 000 et
  288 000) ; la capture à la sortie de A, la recapture à la barre
  suivante et le relâchement en A sont couverts.
- **À l'oreille** : boucle de 2 mesures de B-FLATIRON sans clic au
  point de bouclage sur 16 tours, en place avec la DT2 qui continue de
  jouer au même tempo ; aller-retour du fondu sans saut de niveau.
- **Tempo affiché** égal à celui de la DT2, à 0,1 BPM près.

## Slice 2 : étirement au tempo sur le Mac (faite le 2026-12-08, v0.3.0, essayée)

Exemple : la DT2 joue B-FLATIRON à 160 BPM, une boucle de 2 mesures
tourne, fader en B. Passage à C-DAVYL : la DT2 tombe à 142 BPM. En
slice 1 la boucle reste à 160 et part en vrac contre la DT2 dès qu'on
ramène le fader. En slice 2 elle ralentit avec la clock, à la même
hauteur : fader au milieu, le kick de la boucle tombe sur celui de la
DT2.

But : la boucle reste en place avec la DT2 quand le tempo change,
méthode par tranches (§ Étirement au tempo). Pas d'effets (slice 3) ni
de scènes (slice 4).

Ce que la slice livre :

- **Tranches d'une double croche** : la boucle est découpée en tranches
  de 6 tics, 16 par mesure, donc 16, 32 ou 64 tranches pour 1, 2 ou
  4 mesures. À 48 kHz une tranche capturée à 160 BPM fait
  60 / 160 / 4 = 93,75 ms, soit 0,09375 × 48 000 = 4 500 échantillons.
- **Position tenue par la clock** : chaque tranche part sur son tic,
  lue à vitesse d'origine. Le numéro de la tranche vient du compte de
  tics depuis la barre de mesure, pas d'un compteur d'échantillons.
- **Instant du tic** : celui de la droite de régression du suivi de
  clock (slice 1), pas l'arrivée brute du tic, pour que la gigue de
  l'USB ne fasse pas trembler les tranches.
- **Tempo plus rapide** que celui de la capture : la fin de la tranche
  est coupée par un fondu court vers la suivante. De 160 à 170 BPM, la
  tranche jouée fait 60 / 170 / 4 = 88,24 ms, soit 4 235 échantillons :
  4 500 − 4 235 = 265 échantillons coupés.
- **Tempo plus lent** : la tranche est jouée en entier, puis un trou
  reste à combler. De 160 à 142 BPM, la tranche dure
  60 / 142 / 4 = 105,63 ms, soit 5 070 échantillons :
  5 070 − 4 500 = 570 échantillons, 11,9 ms. Deux comblements à
  comparer à l'oreille :
  - **queue en fondu** (proposition par défaut) : la lecture continue
    un peu au-delà de la tranche, en fondu vers le silence ;
  - **fin répétée à l'envers** : les dernières millisecondes de la
    tranche sont relues à rebours, en fondu.
- **Tempo égal à celui de la capture** : la lecture reste continue,
  sans fondu aux tranches, identique à la slice 1. Le recalage ne se
  déclenche que si la tête de lecture s'écarte de plus d'un seuil de
  l'instant prévu (proposition : 1 ms, 48 échantillons).
- **Saut de tempo** (question 7) : la boucle saute avec la DT2, sans
  glissement, puisque chaque tranche attend son tic.
- **Stop de la DT2**, boucle audible (proposition) : la boucle continue
  au dernier tempo connu, pour ne pas laisser de silence en pleine
  transition ; au Start suivant elle se recale sur la barre de mesure.
- **Écran** : quand le tempo de la clock s'écarte de celui de la
  capture, le tempo de la capture s'affiche à côté de `LOOP`
  (proposition : `LOOP 160`).

Hors de la slice : recouvrement de grains (type WSOLA), à n'ouvrir que
si les tranches ne passent pas à l'oreille sur les basses tenues ;
paramètre de vitesse (slice 3) ; calage au changement de pattern de la
DT2 (question 4, essai sur la machine).

### Côté miss-track

- **Moteur** : un lecteur de boucle par tranches dans `engine/`
  (proposition : `SlicePlayer`, tests en miroir), qui reçoit du suivi
  de clock l'instant prévu de chaque tic. `Engine` lui confie la voix
  qui joue ; capture, recapture, relâchement et fondu ne changent pas.
- **App** : une bascule temporaire dans la fenêtre pour comparer les
  deux comblements, retirée une fois le choix fait. Elle n'existera pas
  sur la boîte.
- **mr-brain** : rien à changer.

### Confirmé par l'utilisateur le 2026-12-08

1. Comblement par défaut : queue en fondu, avec la fin à l'envers en
   comparaison.
2. Stop de la DT2 : la boucle continue au dernier tempo connu.
3. Affichage `LOOP 160` quand les tempos diffèrent.
4. Plage garantie : rapports de 0,75 à 1,33 (solaris va de 0,888 à
   1,085) ; au-delà la boucle suit toujours, sans promesse sur le son.

### Choix faits en codant (2026-12-08, à juger à l'essai)

- **Entrée d'une tranche** : quand il faut recaler, la tranche suivante
  entre en fondu sur les 2 ms qui précèdent son tic (96 échantillons),
  lue depuis 2 ms avant son début. Son attaque sort donc à plein gain
  pile sur le tic, le fondu ne l'émousse pas.
- **Comblement du trou au ralenti** : la fin de la tranche relue à
  l'envers, en fondu sur toute la durée du trou. Choisi à l'oreille par
  l'utilisateur le 2026-12-08, contre la queue en fondu (3 ms au-delà
  de la tranche puis silence), retirée du code avec sa bascule.
- **Petits écarts** : sous 1 ms d'écart la lecture reste continue ;
  l'écart s'accumule de tranche en tranche puis un recalage le reprend
  d'un coup, en fondu. À 160 contre 160,5 BPM, cela fait un recalage
  toutes les 4 tranches environ.
- **Stop** : les tranches continuent sur le dernier tempo de la clock ;
  si la DT2 envoie encore des tics à l'arrêt, ils tiennent ce tempo à
  jour. Au Start, la boucle repart de son début.
- **Forme d'onde dans la fenêtre** (demande du 2026-12-08, Mac
  seulement, pas sur la boîte) : sous l'écran, les crêtes de la boucle
  figée en 320 cases, un trait par temps, la tête de lecture. À chaque
  nouvelle capture, la forme d'onde et son cadre s'allument en vert
  pendant 1 s, et une légende donne le numéro de la capture, sa
  longueur et son tempo.
- **Repères dans la fenêtre** (demande du 2026-12-08, Mac seulement) :
  en haut à droite de la forme d'onde, le pattern en cours de la DT2
  (`B03`, lu sur son Program Change comme dans mr-brain : banque × 16
  + rang ; `pattern ?` tant qu'aucun n'est reçu) et le nombre de
  barres de mesure passées depuis le dernier mouvement du fondu. À
  vérifier sur la machine : l'instant où la DT2 envoie le Program
  Change, à la sélection du pattern ou à son départ.
- **Boucle à cheval sur deux patterns** (constat de l'essai du
  2026-12-08) : une capture faite moins de N mesures après un
  changement de pattern contient la fin de l'ancien et le début du
  nouveau. Décision de l'utilisateur : on reste comme ça, c'est au
  geste de s'y faire ; le repère par Program Change de la DT2 est
  écarté. La mise à jour visible de la forme d'onde sert à le voir.

### Critère de fin

- **Tests**, clock simulée, 48 kHz, capture de 2 mesures à 160 BPM :
  - à 160 BPM, la sortie est identique à celle de la slice 1,
    échantillon par échantillon ;
  - à 142 puis à 170 BPM, chaque tranche part à moins de 1 ms de son
    tic, et après 16 tours de boucle l'écart n'a pas grandi ;
  - sur une sinusoïde capturée d'amplitude 1, aucun saut entre deux
    échantillons au-delà de 0,05 (la sinusoïde seule : 0,0123 ; un
    clic : de l'ordre de 1), aux quatre rapports de solaris (0,888,
    1,085, 1,039, 1,063) ;
  - saut de 160 à 142 BPM en cours de boucle : la tranche suivante part
    sur son tic.
- **À l'oreille** : les quatre transitions de solaris (B → C, C → D,
  D → E, E → F), boucle de 2 mesures, fader au milieu pendant
  16 mesures après le changement de tempo : kick de la boucle en place
  avec celui de la DT2, pas de clic, hauteur inchangée ; choix du
  comblement.
- **Charge** : pas de décrochage audio sur le Mac ; la mesure sur la
  Seed3 attend la slice 4.P.

## Slice 3 : effets sur la boucle, sur le Mac (cadrée le 2026-12-08 ; 3.A à 3.D faites, v0.7.0)

Exemple : boucle de 2 mesures de B-FLATIRON, fader en B. Encodeur 6 de
la MK2 tourné vers la droite : la case `KILL` se remplit à l'écran, le
grave de la boucle disparaît. Encodeur 1 vers la gauche : la boucle
s'assourdit. ERASE tenu + encodeur 1 : `FILT` revient au centre.

But : les 8 paramètres de § Effets sur la boucle aux 8 encodeurs de la
MK2, leurs valeurs à l'écran, la rubrique `EFFETS` du menu. Aucun
effet sur le direct. Pas de scènes (slice 4) : une seule valeur par
paramètre, celle qui est jouée.

### Découpage

| Slice | Contenu | Version |
|---|---|---|
| 3.A | Socle : paramètres aux encodeurs, écran à 8 cases, remise au neutre ; effets sans mémoire : `FILT`, `KILL`, `LOFI` | 0.4.0 |
| 3.B | Effets à mémoire : `DLY`, `FRZ` (gel), `REV` | 0.5.0 |
| 3.C | Effets de lecture, dans le lecteur par tranches : `RTRG`, `SPD` (vitesse) | 0.6.0 |
| 3.D | Menu : ouverture au poussoir de SELECT, rubrique `EFFETS` (temps et feedback du delay, résonance, division du retrig) | 0.7.0 |

Chaque sous-slice s'essaie à l'oreille avant la suivante. Les réglages
du menu partent de leur valeur par défaut à chaque lancement, tant que
les projets n'existent pas (slice 4).

### Socle (3.A)

- **Noms à l'écran**, en anglais comme le reste de l'interface :
  `FILT`, `DLY`, `FRZ` (gel, ex-`GEL`), `RTRG`, `SPD` (vitesse,
  ex-`VIT`), `KILL`, `LOFI`, `REV`.
- **Course** : 1 tour d'encodeur pour la course entière, soit
  1 024 pas bruts de la MK2 (CC 16 à 23, relatifs) ; butées aux deux
  bouts. Paramètres bipolaires (`FILT`, `SPD`) : un demi-tour de chaque
  côté, et une zone neutre au centre de 4 % de la course, où l'effet
  est hors circuit, pour retrouver le centre sans cran.
- **Remise au neutre** : ERASE tenu + encodeur tourné (CC 30). C'est le
  geste du CLEAR de la slice 4, sans A ni B tenu.
- **Écran** : ligne d'état en haut (tempo, longueur, `LOOP` ou
  `RECAP`, en petit), deux rangées de 4 cases de 32 pixels (nom court,
  barre de la valeur ; barre partant du centre pour les bipolaires),
  fondu en bas. `STOP` et `START ?` passent sur la ligne d'état.
- **Ordre de la chaîne** : boucle (avec `RTRG` et `SPD`) → `LOFI` →
  `FILT` → `KILL` → envois vers `DLY` et `REV` → somme → gain B du
  fondu. Les queues de delay et de reverb passent par le gain B : en
  butée A elles ne s'entendent pas, comme sur la boîte où le relais
  met la sono sur le fil.
- **Effets écrits dans le moteur**, sans DaisySP (proposition) : un
  filtre à variable d'état, une ligne à retard, un réducteur, une
  reverb à lignes à retard bouclées. Même code sur le Mac et la Seed3,
  testable sans dépendance ; DaisySP reste un repli en slice 4.P si la
  charge ou le son l'exigent.

### Courses (question 5)

| Enc. | Nom | Course | Neutre |
|---|---|---|---|
| 1 | `FILT` | à gauche : passe-bas 12 dB, coupure de 20 kHz à 80 Hz ; à droite : passe-haut 12 dB, de 20 Hz à 8 kHz ; coupure sur une échelle exponentielle | centre |
| 2 | `DLY` | niveau du retour du delay, de 0 à 100 % ; temps 3/16 et feedback 50 % par défaut, calés sur la clock | 0 |
| 3 | `FRZ` | l'entrée du delay passe de 100 à 0 %, le feedback de sa valeur de menu à 100 %, et la boucle sèche se fond dans le fragment gelé | 0 |
| 4 | `RTRG` | à chaque division (1/8 par défaut) le début de la division est répété bout à bout ; 5 crans : 2, 3, 4, 8 puis 16 répétitions par division (précisé puis revu à l'essai le 2026-12-08) | 0 = hors circuit |
| 5 | `SPD` | à droite : de 1 à 2 fois la vitesse (+ 1 octave) ; à gauche : de 1 à 0 au quart de course, puis à l'envers jusqu'à − 1 en butée ; hors du centre la boucle défile en bande libre et sort de la mesure (revu à l'essai le 2026-12-08) | centre |
| 6 | `KILL` | passe-haut 24 dB, coupure de 20 à 250 Hz | 0 |
| 7 | `LOFI` | première moitié : saturation chaude de plus en plus poussée, aigu adouci de 18 à 7 kHz ; seconde moitié : écrêtage, de 12 à 4 bits, fréquence d'échantillonnage de 48 à 4 kHz, filtrée avant et après ; niveau compensé (revu le 2026-12-08) | 0 |
| 8 | `REV` | envoi de 0 à 100 % dans la reverb, durée fixe d'environ 3 s | 0 |

### Critère de fin de 3.A

- **Tests** : chaque paramètre au neutre laisse la boucle intacte,
  échantillon par échantillon ; `FILT` à gauche atténue un 5 kHz de
  plus de 24 dB et garde un 50 Hz, à droite il atténue le 50 Hz et
  garde un 15 kHz ; `KILL` à fond
  atténue un 60 Hz de plus de 30 dB et garde un 1 kHz à 1 dB près ;
  `LOFI` à fond ne dépasse pas le niveau d'entrée ; butées et remise
  au neutre ; le direct reste au bit près en butée A.
- **À l'oreille** : pas de bruit de fermeture éclair en tournant un
  encodeur, pas de saut de niveau au passage du neutre.

### Choix faits en codant la 3.A (2026-12-08, à juger à l'essai)

- **Ligne d'état** : le tempo s'affiche sans `BPM` (`160.0`), pour
  laisser la place à `LOOP 160` au centre. Avec une boucle figée,
  `STOP` et `START ?` ne s'affichent plus : `LOOP` a la priorité.
- **Longueur de la boucle qui joue** : elle n'est plus à l'écran de la
  boîte quand elle diffère de la prochaine capture (elle reste dans la
  légende de la fenêtre du Mac). À remettre si elle manque.
- **Lissage** : 15 ms sur chaque paramètre, coefficients des filtres
  recalculés tous les 16 échantillons.
- **Résonance de `FILT`** : 20 % par défaut (Q ≈ 0,93), réglable au
  menu depuis la 3.D.
- **`LOFI`**, revu après l'essai du 2026-12-08 (repliement jugé
  désagréable, saturation voulue plus forte, « on sature chaudement
  au début, on détruit tout à la fin ») : gain de saturation de 1 à
  24 sur la course, en 24 × course^1,3 pour mordre dès le début (au
  deuxième essai l'effet ne se sentait que vers 45 %) : environ 3 à
  20 %, 10 à mi-course ; sur la seconde moitié la saturation vire à l'écrêtage, et un
  passe-bas avant et après la réduction de fréquence retire le
  repliement aigre ; filtre de fin de course remonté de 0,8 à 3,2 kHz
  au deuxième essai, pour garder du mordant ; niveau compensé d'après
  le gain de saturation. Compensation recalée sur une mesure le
  2026-12-08 (l'utilisateur soupçonnait trop de gain) : sur un motif
  synthétique à 160 BPM, le niveau total montait jusqu'à + 3,3 dB vers
  30 % de la course ; il tient maintenant entre − 0,5 et + 0,1 dB sur
  toute la course (gain de sortie de 0 à − 12 dB).
- **Code** : `engine/Params.h` (noms, courses, zone neutre),
  `engine/LoopFx` (effets), cases dessinées par `engine/Screen`.

### Choix faits en codant la 3.B (2026-12-08, à juger à l'essai)

- **`DLY`** : delay stéréo, temps de 18 tics (3/16 de mesure) lu sur le
  tempo de la clock ; quand le tempo change, le temps glisse en une
  fraction de seconde, avec un léger effet de bande. Feedback 50 %. Le
  retour est coloré à chaque tour (aigu adouci à 6 kHz, grave allégé à
  120 Hz). Le delay enregistre toujours la boucle à plein niveau et
  l'encodeur règle le niveau du retour (revu le 2026-12-08, c'était un
  envoi) : baisser `DLY` coupe donc les échos au lieu de les laisser
  mourir.
- **`FRZ`**, revu après l'essai du 2026-12-08 (« pas flagrant » : il ne
  gelait que des échos, sous la boucle, et rien avec `DLY` à zéro).
  Décision de l'utilisateur : en montant `FRZ`, l'enregistrement
  s'arrête, le feedback monte de 50 à 100 %, la couleur du retour
  s'efface, et la boucle sèche se fond dans le fragment gelé, à
  puissance constante. À fond on n'entend plus que les 3/16 de mesure
  qui venaient de passer, en répétition, au niveau de la boucle. `FRZ`
  marche seul, `DLY` à zéro.
- **`REV`** : 8 lignes à retard de 30 à 62 ms bouclées par une matrice
  de Householder, 2 diffuseurs en entrée, aigu amorti à 5 kHz, durée
  de 3 s ; entrée en mono (somme gauche + droite), sortie stéréo.
  Niveau du retour baissé de 5,3 dB après l'essai du 2026-12-08
  (jugé un peu haut, puis mesuré sur un motif synthétique à 160 BPM :
  envoi à fond, le retour sortait 5,3 dB au-dessus de la boucle, avec
  des crêtes à 1,54) ; il est maintenant au niveau de la boucle à
  fond, 6 dB dessous à mi-course.
- **Delay pris après `KILL`, reverb prise après le delay** : couper le
  grave de la boucle le coupe aussi dans le delay et la reverb ; les
  échos et le fragment gelé partent aussi dans la reverb.
- **Queues** : elles passent par le gain B du fondu et sont vidées
  quand la boucle est relâchée (retour en butée A). Envoi à zéro, la
  queue s'éteint d'elle-même puis l'effet se met hors circuit.

### Critère de fin de 3.B

- **Tests** : écho à 13 500 échantillons à 160 BPM (18 × 750), qui
  recule à 142 BPM ; gel à fond avec `DLY` à zéro, boucle sèche effacée,
  fragment gelé au niveau de la boucle et stable à 1 dB près sur
  18 tours, entrée fermée ; à mi-course, niveau total à 2,5 dB près ; reverb qui perd entre 45 et 80 dB en
  3 s, différente à gauche et à droite ; envois revenus à zéro, la
  boucle sort à nouveau intacte ; queues vidées au relâchement.
- **À l'oreille** : échos en place avec la DT2, y compris après un
  changement de tempo ; gel qui tient ; reverb sans résonance
  métallique ; niveaux des retours par rapport à la boucle.

### Choix faits en codant la 3.C (2026-12-08, revus à l'essai)

Exemple : boucle de 2 mesures à 160 BPM, `RTRG` à 60 % de la course.
Chaque croche dure 187,5 ms ; son début est répété 8 fois, en grains de
187,5 / 8 = 23,4 ms. À fond : 16 grains de 187,5 / 16 = 11,7 ms, un
bourdonnement vers 85 Hz (1 000 / 11,7).

- **`RTRG`, arbitré par l'utilisateur le 2026-12-08** : grain répété
  (contre un hachage avec silence, ou une tranche figée), et taille du
  grain par crans musicaux (contre un glissement continu). La boucle
  continue d'avancer de division en division. Chaque grain part sur son
  instant de la clock, avec le fondu d'entrée de 2 ms des tranches ; au
  ralenti, la fin du grain est comblée à l'envers comme une tranche.
- **Crans de `RTRG`, revus après l'essai du 2026-12-08** (6, 8 et 12
  répétitions ne se distinguaient pas entre 50 et 90 % de la course) :
  5 crans, 2, 3 et 4 répétitions sur la première moitié (un sixième de
  course chacun), 8 de 50 à 75 %, 16 au-delà. 6 et 12 sont retirés.
- **`SPD` en bande libre, revu après l'essai du 2026-12-08** (la
  première version, où chaque double croche repartait de son début,
  était jugée trop hachée) : hors du centre, la boucle défile en
  continu à la vitesse réglée, sans repartir aux tranches. Elle sort
  donc de la mesure tant que `SPD` n'est pas au centre ; au retour au
  centre elle se recale sur la tranche suivante, en fondu. La ligne
  « chaque tranche part toujours sur son tic » du tableau des courses
  ne vaut plus pour `SPD`.
- **Loi de `SPD`** : linéaire, de 1 à 2 à droite, de 1 à − 1 à gauche
  (0 à mi-chemin). Sous 1/16 de la vitesse, le niveau descend jusqu'à
  0 à l'arrêt, pour ne pas tenir une valeur continue. Vitesse lissée
  sur 15 ms. Placement de l'arrêt et de l'envers jugé mal placé à
  l'essai de la première version : à rejuger en bande libre avant de
  toucher à la loi.
- **Interpolation linéaire** entre deux échantillons quand la vitesse
  change, sans filtre contre le repliement : à 2 fois la vitesse,
  l'aigu au-dessus de 12 kHz se replie. À juger à l'oreille ; un
  filtre avant la lecture reste possible.
- **`SPD` et `RTRG` ensemble** : le grain répété repart sur son
  instant et il est lu à la vitesse de `SPD`.
- **Division du retrig** : la croche (12 tics) par défaut, réglable au
  menu depuis la 3.D.
- **Code** : `engine/SlicePlayer` (grille des départs en tics
  fractionnaires, prises avec part entre deux échantillons),
  interpolation dans `Engine::render`.

### Critère de fin de 3.C

- **Tests** : au centre et à zéro, lecture continue, identique à la
  slice 2 au bit près, y compris après un aller-retour de l'encodeur ;
  `SPD` en butée droite, 2 échantillons de boucle par échantillon sans
  repartir aux tranches ; en butée gauche, défilement à l'envers ;
  silence à l'arrêt ; bande qui ne s'éteint pas à un autre tempo ; un
  tour d'encodeur aller-retour sur une sinusoïde sans saut au-delà de
  0,08 ; `RTRG` à 4 et à 16 grains, chaque grain à 1 échantillon près
  de son instant, à 142, 160 et 170 BPM.
- **À l'oreille** : crans de `RTRG` en place avec la DT2 ; glissement
  de `SPD` sans clic ; passage par l'arrêt et l'envers ; repliement à
  2 fois la vitesse ; retour au neutre sans saut.

### Menu (3.D, cadré, codé et essayé le 2026-12-08)

Exemple : SHIFT tenu, appui sur l'encodeur maître : les 8 cases laissent
la place à deux lignes, `BACK` et `FX`. Un cran à droite, appui : `BACK`,
`DLY TIME 3/16`, `DLY FBK 50%`, `FILT RES 20%`, `RTRG DIV 1/8`. Deux
crans, appui : `50%` passe en vidéo inverse. Quatre crans à droite :
`70%`, et les échos durent déjà plus longtemps. Appui long : les 8 cases
reviennent.

Arbitré par l'utilisateur le 2026-12-08 :

1. **Racine `BACK` / `FX` dès maintenant**, même avec une seule
   rubrique : le geste est déjà celui de la boîte. `PROJET`, `SCÈNE` et
   `RÉGLAGES` arrivent en slice 4.
2. **Édition** : un appui sur un réglage le met en édition, la molette
   change sa valeur, un nouvel appui en sort. **La valeur s'applique
   tout de suite**, à chaque cran.
3. **Pas de 5 % par cran** pour le feedback et la résonance : 21 valeurs,
   20 crans / 16 = 1,25 tour pour la course.

Gestes sur la MK2 (table des messages de la slice 1, inchangée) :

| Geste | Effet |
|---|---|
| SHIFT tenu + appui de l'encodeur maître (CC 25) | menu fermé : l'ouvre à la racine ; ouvert : valide la ligne choisie |
| SHIFT tenu + encodeur maître | menu ouvert : parcourt les lignes, ou change la valeur en édition ; menu fermé : longueur de la boucle, comme avant |
| Appui tenu 0,6 s | referme tout |
| GROUP A ou GROUP B | referme le menu |
| Appui sans SHIFT | rien : sans SHIFT l'encodeur maître est le crossfader |

Réglages de la rubrique `FX` :

| Ligne | Valeurs | Défaut | Dans le moteur |
|---|---|---|---|
| `DLY TIME` | `1/16`, `1/8`, `3/16`, `1/4` de mesure | `3/16` | 6, 12, 18 ou 24 tics |
| `DLY FBK` | 0 à 100 %, par 5 | 50 % | gain du retour, de 0 à 1 |
| `FILT RES` | 0 à 100 %, par 5 | 20 % | Q = 0,707 × 4^résonance, de 0,707 à 2,83 |
| `RTRG DIV` | `1/4`, `1/8`, `1/16`, `1/32` de mesure | `1/8` | 24, 12, 6 ou 3 tics |

Les quatre réglages sont validés à l'essai par l'utilisateur le
2026-12-08. Sortie du menu jugée longue par les `BACK` : l'appui long
et GROUP A / B existent, un geste plus rapide reste à décider.

Choix faits en codant :

- **L'appui agit à l'enfoncement**, pas au relâchement. Un appui long
  commence donc par valider la ligne choisie, puis referme tout : sans
  conséquence tant qu'aucune ligne n'écrase un état. Revu en 4.B :
  l'appui agit désormais au relâchement (cf. « Menu `SCENE` (4.B) »).
- **Le curseur s'ouvre sur `BACK`** et bute aux deux bouts des listes,
  sans reboucler. `BACK` de la page `FX` ramène à la racine, sur `FX`.
- **Écran** : les lignes du menu prennent la place des deux rangées de
  cases, 4 lignes visibles de 8 pixels ; la ligne d'état et le fondu
  restent. Ligne choisie en vidéo inverse ; en édition, la valeur seule.
  La page `FX` a 5 lignes : la liste défile sous le curseur.
- **Rien ne bloque le jeu** : fader, encodeurs d'effet, REC et ERASE
  agissent menu ouvert. Les valeurs des 8 paramètres ne se voient plus
  tant que le menu est ouvert.
- **Temps du delay changé en jeu** : il glisse vers sa nouvelle valeur
  en une fraction de seconde, avec le même effet de bande qu'à un
  changement de tempo.
- **Garde-fou du feedback** (ajout hors cadrage, à valider) : le delay
  enregistre toujours la boucle à plein niveau, donc un feedback proche
  de 100 % accumulerait sans fin. Le retour réinjecté est laissé intact
  jusqu'à la pleine échelle, puis borné en douceur à 2 fois celle-ci.
  Le fragment gelé par `FRZ`, qui reste sous la pleine échelle, n'est
  pas touché.
- **Résonance** : la loi de la 3.A est gardée, 100 % ne donne que
  Q = 2,83, une bosse de 9 dB à la coupure. Sage pour un mix entier ; à
  pousser si elle manque de caractère.
- **`RTRG DIV` à `1/32` avec 16 répétitions** : grains de
  3 / 16 de tic, soit 0,1875 × 750 = 141 échantillons à 160 BPM
  (2,9 ms, un bourdonnement vers 340 Hz) ; le fondu d'entrée de 2 ms en
  occupe l'essentiel.
- **Réglages non sauvés** : retour aux valeurs par défaut à chaque
  lancement, en attendant les projets.
- **Code** : `engine/Menu` (navigation et réglages, sans timing),
  appui long compté par `Engine`, lignes dessinées par `engine/Screen`.

### Critère de fin de 3.D

- **Tests** : navigation, butées et édition du menu ; SHIFT + appui
  ouvre, appui sans SHIFT ne fait rien, SELECT ne touche plus à la
  longueur menu ouvert, le fondu reste jouable ; appui long et bouton A
  referment ; écho à 9 000 échantillons au temps `1/8` (12 × 750) ; un
  seul écho à 0 % de feedback ; retour borné à 100 % sous une entrée
  continue à pleine échelle ; bosse de − 3 dB à 0 % de résonance et de
  + 9 dB à 100 % ; grains du retrig sur leur instant à la noire et à la
  triple croche, à 142, 160 et 170 BPM ; lignes du menu à l'écran.
- **À l'oreille et à la main** : le geste SHIFT + appui sur la MK2 ;
  lisibilité des lignes ; chaque réglage s'entend en tournant la
  molette ; feedback à 100 % sans emballement ; résonance à 100 %.

### Confirmé par l'utilisateur le 2026-12-08

1. Découpage en 3.A à 3.D.
2. Effets écrits dans le moteur, sans DaisySP.
3. Noms `FRZ` et `SPD`.
4. Courses du tableau, dont la loi de `SPD` (1 → 0 → − 1 à gauche).
5. Course d'un tour, zone neutre de 4 % au centre des bipolaires.
6. Remise au neutre par ERASE tenu + encodeur.
7. Nouvel écran à 8 cases, `LOOP` en petit sur la ligne d'état.

## Slice 4 : scènes et projets, sur le Mac (cadrée le 2026-12-08 ; 4.A, 4.B et 4.D codées, v0.10.0, à essayer)

Exemple : boucle de 2 mesures, fader en B. GROUP B tenu, encodeur 6
tourné à fond : `KILL` est verrouillé à fond dans la scène 02, en place
en B. GROUP B relâché, fader ramené vers A puis repoussé vers B : le
grave de la boucle s'efface à mesure que le fader avance, sans toucher
à l'encodeur 6. GROUP B tenu + encodeur maître d'un cran : la scène 03,
vide, prend la place en B, et `KILL` retombe à sa valeur courante.

But : les 16 scènes, leurs verrous, l'interpolation des 8 paramètres au
fader (§ Scènes et projets), puis les rubriques `SCENE` et `PROJECT` du
menu et les projets dans des fichiers.

### Découpage

| Slice | Contenu | Version |
|---|---|---|
| 4.A | Scènes en mémoire : verrous, CLEAR, choix de la scène en A et en B, interpolation au fader, écran | 0.8.0 |
| 4.B | Menu, rubrique `SCENE` : vider la scène en A, vider la scène en B, avec confirmation | 0.9.0 |
| 4.C | Projets : 8 fichiers sur le Mac, rubrique `PROJECT` (numéro visé, `LOAD`, `SAVE`), projet repris au lancement | 0.13.0 |
| 4.D | Écrans de la MK2 (demande du 2026-12-08, passée avant la 4.C) : deux images de 256 × 64 dessinées par l'app, affichées par mr-brain | 0.10.0 |
| 4.E | Scènes aux pads de la MK2 : A ou B tenu + pad, quatre groupes de quatre scènes, LED des pads et de GROUP A / B | 0.12.0 |

La rubrique `RÉGLAGES` (luminosité, accélération des encodeurs, loi du
fondu) attend la plaque d'essai, slice 4.P.

### Arbitré par l'utilisateur le 2026-12-08

1. **Verrou d'un seul côté : règle de l'Octatrack.** Le fader va de la
   valeur courante, côté sans verrou, à la valeur verrouillée de
   l'autre côté. Une scène en B suffit pour une transition.
2. **Glissement lissé entre deux crans du fondu** : la position vue par
   les paramètres glisse d'un cran au suivant en 50 ms environ, pour
   qu'un filtre balaie sans marches. `RTRG` garde ses 5 crans.
3. **Écran, A ou B tenu** : les 8 cases montrent la scène tenue (barre
   = valeur verrouillée, pas de barre sans verrou). Relâché : valeurs
   jouées, avec un repère A et un repère B sur chaque case.
4. **Découpage** en 4.A, 4.B, 4.C ; `RÉGLAGES` en 4.P.

### Scènes et verrous (4.A, codée le 2026-12-08, à essayer)

Gestes sur la MK2 :

| Geste | Effet |
|---|---|
| GROUP A ou B tenu + encodeur 1 à 8 | pose ou déplace le verrou du paramètre dans la scène de cet emplacement |
| GROUP A ou B tenu + ERASE tenu + encodeur tourné | CLEAR : le verrou est retiré de cette scène |
| GROUP A ou B tenu + ERASE appuyé puis relâché, sans encodeur tourné | l'emplacement est libéré (`A:--` ou `B:--`) ; la scène garde ses verrous dans la banque. Demande du 2026-12-09, v0.17.0. Le geste part au relâchement d'ERASE, pour laisser passer le CLEAR d'un seul verrou ; A ou B doit être tenu avant ERASE |
| GROUP A ou B tenu + encodeur maître, sans SHIFT | scène de cet emplacement : vide (`--`), puis de 01 à 16, butées aux deux bouts |
| Encodeur 1 à 8 seul | valeur courante du paramètre, hors scène ; depuis la v0.11.0, retouche passagère des verrous de ce paramètre dans les scènes en place (cf. plus bas) |
| ERASE tenu + encodeur, sans A ni B | la valeur courante revient au neutre ; depuis la v0.11.0, la retouche passagère de ce paramètre est oubliée |
| ERASE tenu + appui de l'encodeur maître, sans SHIFT, ni A ni B | tout revient au neutre d'un coup (demande du 2026-12-08, revue le même jour en v0.11.0) : les 8 valeurs courantes, et les deux emplacements A et B sont vidés (`A:--`, `B:--`), sans confirmation ; aucune des 16 scènes de la banque ne perd ses verrous |

Confirmé par l'utilisateur le 2026-12-08 (les cinq premiers points) :

- **Premier verrou** : il part de la valeur jouée à cet instant, puis
  suit l'encodeur. On verrouille donc ce qu'on entend, sans saut.
- **Au lancement** : les deux emplacements vides, `A:--` et `B:--`
  (v0.11.0 ; avant : scène 01 en A, 02 en B). La même scène peut être
  en A et en B : le fader ne bouge alors rien.
- **Emplacement vide** (v0.11.0, décision de l'utilisateur du
  2026-12-08) : un cran sous la scène 01. Son côté vaut la valeur
  courante. A ou B tenu + encodeur n'y verrouille rien, puisqu'il n'y a
  pas de scène où écrire (choix fait en codant, à juger à l'essai).
  Raison : les 16 scènes se préparent à l'avance et se posent en A ou
  en B au fil du set ; retirer une scène d'un emplacement ne doit pas
  l'effacer.
- **Retouche passagère** (v0.11.0, demande de l'utilisateur du
  2026-12-08 : pouvoir surcharger un verrou en jeu sans toucher à la
  scène préparée). Exemple : `KILL` verrouillé à fond dans la scène 02
  en B, fader en B. L'encodeur 6 seul, tourné d'un demi-tour en
  arrière : `KILL` descend à mi-course. B tenu, un cran en avant puis
  un cran en arrière : la scène 02 revient, `KILL` à fond.
  Règle (choix faits en codant, à juger à l'essai) :
  - l'encodeur seul déplace du même nombre de pas la valeur courante
    et, pour chaque emplacement où le paramètre est verrouillé, un
    décalage ajouté au verrou ; ce qu'on entend bouge donc d'autant,
    où que soit le fader, aux butées de la course près ;
  - le décalage appartient à l'emplacement, il n'est jamais écrit
    dans la banque ;
  - il s'oublie quand l'emplacement change de scène ou se vide
    (reset général compris), et pour un seul paramètre avec ERASE
    tenu + encodeur, qui ramène aussi la valeur courante au neutre ;
  - A ou B tenu + encodeur reste le geste de préparation : le verrou
    part de la valeur retouchée et l'écrit dans la banque ;
  - à l'écran, les repères A et B montrent le verrou tel qu'il se
    joue, retouche comprise.
- **A et B tenus ensemble** : le dernier enfoncé l'emporte.
- **Interpolation en pas bruts**, linéaire sur la course du fader
  (fader / 16, pas la loi à puissance constante du volume), avant la
  zone neutre : un `FILT` verrouillé passe-bas en A et passe-haut en B
  traverse le neutre à mi-course.
- **Fader en butée A** : les paramètres valent leur côté A, sans
  conséquence audible puisque la boucle est muette.
- **Écran** : les numéros de scène de part et d'autre du fondu
  (`A:01`, `B:02` depuis la v0.10.1 : la lettre est l'emplacement, le numéro la scène de la banque commune ; le fondu raccourci de 104 à 72 pixels) ; l'emplacement
  tenu en vidéo inverse ; repère A au-dessus de chaque barre, repère B
  dessous.
- **Rien n'est sauvé** avant la 4.C : les scènes vivent le temps d'un
  lancement.

Choix faits en codant (à juger à l'essai) :

- **Glissement** : la position vue par les paramètres rejoint le cran
  du fader avec une constante de temps de 16 ms, soit 95 % du chemin
  en 16 × 3 = 48 ms ; le lissage de 15 ms des effets s'y ajoute.
- **A ou B tenu, les cases sans verrou** n'ont ni barre ni cadre, le
  nom seul, pour ne pas confondre « pas de verrou » et « verrou à 0 ».
- **A ou B tenu + SHIFT + encodeur maître** : c'est encore le choix de
  la scène, A ou B a la priorité sur SHIFT.
- **Remise à zéro générale**, revue à l'essai du 2026-12-08 : la
  première version ne touchait que les valeurs courantes, et ne
  faisait donc rien à l'oreille sur un paramètre verrouillé. Décision
  de l'utilisateur : le geste vide aussi les deux scènes en place.
  Revue une seconde fois en v0.11.0 : le geste vide les deux
  emplacements au lieu d'effacer les verrous des deux scènes, le
  résultat à l'oreille est le même et la banque reste intacte. Il agit
  de même avec A ou B tenu.
- **Code** : `engine/Scenes` (banque de 16 scènes, verrous,
  interpolation), tests en miroir ; `Engine::refreshParams` calcule
  les valeurs jouées.

Critère de fin de 4.A :

- **Tests** : verrou posé depuis la valeur jouée ; CLEAR ; verrous en A
  et en B, interpolation aux crans 0, 8 et 16 ; verrou d'un seul côté,
  de la valeur courante à la valeur verrouillée ; aucun verrou, le
  fader ne touche pas le paramètre ; changement de scène du côté opposé
  au fader sans effet sur la sortie ; glissement entre deux crans sans
  saut ; encodeur maître avec A tenu : la scène change, le fader ne
  bouge pas ; écran, scène tenue et repères.
- **À l'oreille** : l'exemple de § Scènes et projets (scène 01 en A,
  07 en B, aller par un chemin, retour par un autre) ; balayage du
  filtre au fader sans marches.

### Menu `SCENE` (4.B, codée le 2026-12-08, à essayer)

Exemple : scène 02 en B, `KILL` et `REV` verrouillés. SHIFT tenu, appui :
le menu s'ouvre. Deux crans, appui : `BACK`, `CLR A`, `CLR B`. Deux
crans, appui : `OK ?` s'affiche en vidéo inverse à droite de `CLR B`.
Appui : `OK ?` disparaît, la scène 02 n'a plus de verrou, et le fader ne
touche plus à `KILL` ni à `REV`.

Posé au cadrage : lignes `CLR A` et `CLR B` ; un premier appui demande
confirmation, le second vide la scène ; l'appui du menu passe au
relâchement, pour qu'un appui long ne valide plus rien en passant.

Arborescence :

| Page | Lignes |
|---|---|
| racine | `BACK`, `FX`, `SCENE` |
| `SCENE` | `BACK`, `CLR A`, `CLR B` |

Depuis la v0.11.0, les deux lignes nomment à l'écran l'emplacement et la
scène qu'elles vident : `CLR A:01`, `CLR B:07`. Sur un emplacement vide
(`CLR A:--`), la confirmation s'affiche mais le second appui ne fait
rien.

Choix faits en codant (à juger à l'essai) :

- **Vider une scène** retire ses 8 verrous. Il s'agit de la scène en
  place dans l'emplacement au moment du second appui ; les valeurs
  courantes, l'autre emplacement et les scènes qui ne sont pas en place
  ne sont pas touchés. Si la même scène est en A et en B, elle est vidée
  des deux côtés, puisque c'est la même.
- **Question `OK ?`** à droite de la ligne, seule en vidéo inverse, là
  où un réglage de `FX` montre sa valeur en édition. Aucun signe ajouté
  à la police.
- **Annulation** : la molette (elle déplace aussi le curseur), `BACK`,
  l'appui long, GROUP A ou B. Aucun délai n'annule la demande : `OK ?`
  reste affiché tant qu'on n'y touche pas.
- **Après le second appui** : le curseur reste sur la ligne, le menu
  reste ouvert. Le numéro de la scène vidée se lit sur la ligne du
  fondu (`A:01`, `B:02`), qui reste à l'écran menu ouvert.
- **Pas de retour arrière** avant la 4.C : une scène vidée l'est pour de
  bon, jusqu'à ce que « recharger » le projet existe.
- **Fader du côté de la scène vidée** : les paramètres reviennent à leur
  valeur courante en glissant (lissage de 15 ms des effets), comme pour
  un CLEAR à l'encodeur.
- **Appui au relâchement**, pour tout le menu : ouvrir, valider, entrer
  en édition. SHIFT est lu à l'enfoncement et peut être lâché avant le
  poussoir. Un appui tenu 0,6 s referme tout et son relâchement ne fait
  plus rien ; menu fermé, il n'ouvre rien. GROUP A ou B enfoncé pendant
  un appui l'annule aussi.
- **ERASE tenu + appui de l'encodeur maître** (remise au neutre
  générale, 4.A) : inchangé, il agit toujours à l'enfoncement et sans
  confirmation.
- **Code** : `menu::Action` rendue par `Menu::press`, exécutée par
  `Engine::pressSelect` ; `Scenes::clearAll` ; `View::confirming` lu par
  `engine/Screen`.

Critère de fin de 4.B :

- **Tests** : racine à 3 lignes ; `CLR A` et `CLR B`, action rendue au
  second appui seulement ; demande annulée par la molette, `close`, le
  bouton A et l'appui long ; `CLR B` vide la scène en B et elle seule
  (scène en A, valeurs courantes et scène hors emplacement intactes) ;
  appui au relâchement, SHIFT lâché avant le poussoir, appui long menu
  fermé sans effet ; `OK ?` en vidéo inverse sur la ligne choisie.
- **À la main** : l'exemple ci-dessus sur la MK2 ; lisibilité de
  `OK ?` ; le relâchement ne donne pas une impression de retard à
  l'ouverture du menu et à l'entrée en édition.

### Écrans de la MK2 (4.D, codée le 2026-12-08, à essayer)

Exemple : `mr-brain trackz` et l'app lancés. L'écran gauche de la MK2
montre `160.0`, `LOOP`, `2 BAR`, et sous ce bandeau `FILT`, `DLY`,
`FRZ`, `RTRG`, chacun avec sa barre, au-dessus des encodeurs 1 à 4.
L'écran droit montre `A:01`, le fondu, `B:02`, puis `SPD`, `KILL`, `LOFI`,
`REV` au-dessus des encodeurs 5 à 8. Encodeur 6 tourné : la barre de
`KILL` se remplit juste au-dessus de lui. SHIFT + appui : `BACK`, `FX`,
`SCENE` prennent la place des quatre cases de gauche.

Arbitré par l'utilisateur le 2026-12-08 :

1. **Mise en page propre à la MK2** : une case par paramètre, au-dessus
   de son encodeur, et non la copie de l'écran 128 × 64 de la boîte.
2. **L'app dessine, mr-brain affiche.** Le rendu est écrit en C++ à côté
   de celui de la boîte ; mr-brain reste un traducteur et pousse les
   images telles quelles.

Table du retour, app → mr-brain (fait foi). Port virtuel
`mr-brain trackz`, dans le sens inverse de la table de la slice 1 :

| Message | Contenu |
|---|---|
| SysEx `F0 7D 01 <écran> <tranche> <293 octets> F7` | une tranche de 8 lignes d'un écran : écran 0 (gauche) ou 1 (droit), tranche 0 (haut) à 7 |

- **Tranche** : 8 lignes de 256 pixels, 32 octets par ligne, bit de
  poids fort à gauche, soit 256 octets : le contenu d'un rapport HID
  d'écran de la MK2.
- **Octets de 7 bits** : les 256 octets partent par groupes de 7, chaque
  groupe précédé d'un octet qui porte leurs bits de poids fort (bit i :
  octet i du groupe). 37 groupes : 256 + 37 = 293 octets, et un message
  de 5 + 293 + 1 = 299 octets.
- **`7D`** : identifiant SysEx réservé aux usages hors commerce.

Choix faits en codant (à juger à l'essai) :

- **Police** : celle de la boîte, doublée (10 × 14 pixels).
- **Écran gauche** : bandeau du haut comme la ligne d'état de la boîte
  (tempo, état, longueur de la prochaine capture). **Écran droit** :
  bandeau avec le fondu entre les numéros de scène, l'emplacement tenu
  en vidéo inverse.
- **Cases** : nom, barre de 58 × 13 pixels, repère du neutre pour `FILT`
  et `SPD`, repère du verrou de A au-dessus de la barre et de B dessous
  (2 × 3 pixels). A ou B tenu : la scène tenue, le nom seul là où rien
  n'est verrouillé, comme sur la boîte.
- **Menu** : sur l'écran gauche, à la place des cases 1 à 4, 3 lignes
  visibles. L'écran droit garde le fondu et ses 4 cases.
- **Ce qui n'y est pas** : la forme d'onde de la boucle, le pattern de
  la DT2 et les mesures depuis le dernier fondu restent dans la fenêtre
  de l'app.
- **Envoi** : 30 fois par seconde au plus, les tranches qui ont changé
  seulement. Tout est renvoyé à l'ouverture du port puis toutes les
  2 secondes (16 messages de 299 octets), pour qu'un mr-brain relancé
  retrouve ses écrans. L'app cherche le port une fois par seconde.
- **À la fermeture de l'app** : écrans éteints. Sans app, mr-brain
  garde son `TRACKZ`.
- **Code** : `engine/Mk2Screens` (dessin et paquets, testés ; ne va pas
  sur la boîte), `engine/Screen` élargi à 256 pixels, `app/Mk2Display`
  (port et envoi). Côté mr-brain : [[mr-brain/SPEC]], slice 28.

Critère de fin de 4.D :

- **Tests** : écran de 256 de large, tassement des pixels ; paquet d'une
  tranche, en-tête, octets de 7 bits, aller-retour des 256 octets ;
  bandeaux, cases, barres, curseur du fondu aux deux butées ; repères,
  scène tenue, menu et `OK ?` sur l'écran gauche. Côté mr-brain :
  rapport HID d'une tranche, SysEx étrangers ignorés.
- **À l'essai** : les deux écrans s'allument au lancement, dans un ordre
  ou dans l'autre ; lisibilité à distance de jeu ; pas de retard
  visible entre un encodeur et sa barre ; mr-brain relancé seul, puis
  l'app relancée seule.

### Scènes aux pads de la MK2 (4.E, cadrée et codée le 2026-12-08, v0.12.0, à essayer)

Exemple : GROUP B tenu, pad 14 frappé : la scène 14, deuxième du groupe
`FILTERS`, prend la place en B, l'écran affiche `B:14`, le pad 14
s'allume. GROUP B relâché, un pad frappé seul : rien ne se passe.

But : choisir une scène d'un geste, sans compter les crans de l'encodeur
maître, et lire sur les pads où sont les scènes.

- **Un pad = une scène.** Les 16 pads sont les 16 scènes de la banque,
  pad 1 en bas à gauche, pad 16 en haut à droite (numérotation de la
  MK2).
- **Geste** : A ou B tenu + pad, la scène du pad prend la place dans cet
  emplacement. A ou B tenu + encodeur maître reste valable (c'est le
  seul geste de la boîte, qui n'a pas de pads).
- **Pad seul, sans A ni B : rien** (arbitré par l'utilisateur). Une frappe par mégarde ne fait pas sauter les
  paramètres.
- **Quatre groupes de quatre scènes**, une rangée de pads par groupe,
  noms repris de la façade Hyper FX d'EZBOT pour la Digitakt (image
  fournie par l'utilisateur le 2026-12-08) :

  | Pads et scènes | Groupe | Paramètres attendus |
  |---|---|---|
  | 1 à 4 (rangée du bas) | `BEAT REPEATS` | `RTRG` |
  | 5 à 8 | `STUTTER EFFECTS` | `RTRG` court, `GEL`, `LOFI` |
  | 9 à 12 | `STRETCH EFFECTS` | `VIT` |
  | 13 à 16 (rangée du haut) | `FILTERS` | `FILT`, `KILL` |

  Le groupe est un rangement : aucune règle du moteur n'empêche de
  verrouiller un autre paramètre dans une scène. Le `MASTER LOOPER` de
  la façade n'est pas repris, c'est le rôle de CAPTURE.
- **LED des pads** (arbitré : avec LED, couleur seule, deux teintes) :

  | Scène | Pad |
  |---|---|
  | vide | éteint |
  | porte au moins un verrou | couleur du groupe, faible : rouge `BEAT REPEATS`, jaune `STUTTER EFFECTS`, vert `STRETCH EFFECTS`, bleu `FILTERS` |
  | en place en A | blanc, pleine lumière |
  | en place en B | magenta, pleine lumière |

  A ou B tenu : seule la scène de cet emplacement est en pleine
  lumière. La même scène en A et en B, rien de tenu : blanc.
- **LED de GROUP A et GROUP B** : teinte de l'emplacement (blanc, magenta),
  faible quand il porte une scène, éteinte quand il est vide (`A:--`),
  pleine tant que le bouton est tenu. Tant que l'app n'a rien envoyé,
  elles restent comme avant (faibles au repos).
- **Le nom du groupe ne s'affiche pas** : la couleur des pads suffit
  (arbitré).
- **Contenu des scènes** (arbitré) : des scènes préparées par groupe,
  mais réglées par l'utilisateur lui-même, à la main. Le code ne
  verrouille rien d'avance : la banque part vide, et les scènes
  préparées tiendront d'un lancement à l'autre avec les projets (4.C).
- **Messages** (table de la « Slice 1 », qui fait foi) : pads 1 à 16 en
  CC 32 à 47, 127 à la frappe, 0 au relâchement, une fois par geste.
  Retour de l'app, sur le port des écrans, à chaque changement et toutes
  les deux secondes : `F0 7D 02 <A> <B> <tenu> <m0> <m1> <m2> F7`, où A
  et B sont le numéro de la scène en place (1 à 16, 0 = vide), tenu
  vaut 0 (aucun), 1 (A) ou 2 (B), et m0, m1, m2 portent les scènes
  verrouillées (bits 0 à 6, 7 à 13, 14 et 15). mr-brain choisit les
  couleurs.

Choix faits en codant, à juger à l'essai : les couleurs et leurs
niveaux ; les pads en CC plutôt qu'en notes, pour rester dans la table
des boutons.

Critère de fin, à l'essai sur la MK2 : A ou B tenu + pad pose la scène,
l'écran et le pad suivent ; un pad seul ne change rien ; un verrou posé
allume le pad en couleur de groupe ; `A:--` éteint GROUP A.

Côté mr-brain : `trackz.py` traduit les pads et pilote leurs LED, une
slice de sa spec. Côté boîte : rien, les pads n'existent pas sur la
Seed3.

### Projets (4.C, codée le 2026-12-08, v0.13.0, à essayer)

Exemple : trois scènes préparées dans le groupe `FILTERS`. SHIFT +
appui de l'encodeur maître, trois crans vers `PROJECT`, appui ; deux
crans vers `SAVE`, appui (`OK ?`), appui : le fichier `project-1.json`
est écrit. App quittée puis relancée : les scènes sont là, les pads
s'allument.

- **Rubrique `PROJECT`**, quatrième ligne de la racine du menu :

  | Ligne | Effet |
  |---|---|
  | `BACK` | retour à la racine |
  | `PROJ 1` | numéro visé, de 1 à 8 : un appui le met en édition, la molette le change, un appui en sort. Rien n'est lu ni écrit |
  | `LOAD` | `OK ?`, puis charge le projet visé |
  | `SAVE` | `OK ?`, puis écrit le projet visé |

- **Recharger** n'a pas de ligne : c'est `LOAD` sur le numéro déjà
  visé. **Copier** un projet : `LOAD`, changer `PROJ`, `SAVE`.
- **Contenu** : les 16 scènes (verrous de la banque, sans les retouches
  passagères), les scènes en place en A et en B, les 4 réglages `FX`,
  les valeurs courantes des 8 paramètres. Le fondu, la boucle et la
  longueur n'en font pas partie et ne bougent pas au chargement.
- **Chargement en jeu** : les paramètres sautent aux valeurs du projet,
  comme pour un changement de scène.
- **Fichiers** : `project-1.json` à `project-8.json` dans
  `~/Library/Application Support/mr-trackz/`, lisibles et modifiables à
  la main ; une scène y est une liste de 8 valeurs en pas bruts (0 à
  1024), `null` sans verrou. `last-project.txt` retient le numéro du
  dernier projet chargé ou sauvé.
- **Au lancement** : ce dernier projet est repris. Sans lui, la banque
  part vide, projet 1 visé.
- **Fichier absent ou illisible** : `LOAD` ne change rien, sans message
  (choix fait en codant). Les valeurs hors course sont bornées.
- **Fil audio** : le moteur ne lit ni n'écrit de fichier. La demande du
  menu et l'instantané du projet passent à l'hôte par une case sans
  verrou ; l'hôte travaille sur le fil des messages et rend le projet lu
  par une case dans l'autre sens. Code : `engine/Project.h`,
  `Engine::project`, `Engine::loadProject`, `app/ProjectStore`.

Limite connue : un changement de périphérique audio remet le moteur à
neuf (comme avant), donc le projet en mémoire aussi ; `LOAD` le ramène.

Critère de fin, à l'essai : scènes préparées, `SAVE`, app relancée, les
scènes et les réglages `FX` sont revenus ; `PROJ 2` + `SAVE` puis
`PROJ 1` + `LOAD` rendent deux projets distincts ; pas de craquement à
l'écriture, boucle en lecture.

### Banque de 64 scènes en 4 pages (4.F, demandée et codée le 2026-12-10, v0.26.0, à essayer)

Exemple : GROUP F appuyé, il s'allume : les pads montrent les scènes 17
à 32. B tenu, pad 3 : scène 19 en B, l'écran affiche `B:19`. La page 2
reste jusqu'à l'appui d'un autre bouton de page.

D'où ça vient : à l'essai des scènes de préréglage (`PROJ 8`),
l'utilisateur veut plus de 16 scènes dans un même projet, sans recharger
un projet entre deux familles de transitions. Cela rouvre « banque de
16 scènes » (arbitré le 2026-12-08), à sa demande.

Arbitré par l'utilisateur le 2026-12-10 : des pages de 16 pads dans un
même projet ; **la page reste** (page passagère sous SHIFT écartée) ;
**jusqu'à 4 pages**, soit 4 x 16 = 64 scènes.

Choix faits en codant, à confirmer à l'essai :

1. **Boutons de page : GROUP E, F, G, H** pour les pages 1 à 4, à
   l'appui. Le bouton de la page courante est allumé en blanc, les trois
   autres éteints. GROUP A et B restent les emplacements ; C et D sont
   libres. Messages : CC 48 à 51 (table de la « Slice 1 » : à la suite
   des pads, CC 32 à 47).
2. **Pads** : A ou B tenu + pad pose la scène page x 16 + pad. Les LED
   montrent les 16 scènes de la page courante ; une scène en place sur
   une autre page ne s'y voit pas, l'écran donne son numéro.
3. **Encodeur maître** : A ou B tenu + encodeur parcourt `--`, 01 à 64
   d'une traite ; il ne change pas la page des pads.
4. **La page** vit dans le moteur (`Engine::page`, `Status::page`),
   page 1 au lancement, non sauvée dans le projet.
5. **Clavier du Mac** : pas de touche de page (pas de pads), les flèches
   vont jusqu'à 64.
6. **Projets** : 64 scènes par fichier ; un fichier à 16 scènes se
   relit, les 48 autres vierges (`FILT` seul). Version du format
   inchangée.
7. **Repli par `mr-brain trackz`** : il reçoit l'état de la page
   courante mais n'envoie pas les boutons de page ; non adapté.
8. **Scènes de préréglage** : `PROJ 8` porte maintenant 32 scènes, les
   essais par effet en page 1 et les 16 transitions de `PROJ 7` en
   page 2.

Tests : 2 ajoutés (page dans `EngineTest`, boutons et LED dans
`Mk2FacadeTest`), 3 adaptés (butée à 64), 219 + 2 = 221 verts. Non
vérifié : rien n'a été essayé sur la MK2 ; lecture et écriture d'un
fichier à 64 scènes jamais exécutées ; l'hôte du Pi n'a pas été
recompilé.

## Slice 7 : MK2 lue par l'app, bibliothèque C++ (cadrée le 2026-12-09 ; 7.A à 7.C codées, v0.16.0, 7.C à essayer)

Exemple : MK2 branchée, l'app `miss-track` lancée seule, sans terminal ni
`mr-brain trackz`. GROUP B tenu + pad 14 : `B:14` s'affiche sur l'écran
droit de la MK2 et le pad passe en magenta, comme aujourd'hui.

But : l'app parle à la MK2 elle-même. Demande de l'utilisateur du
2026-12-09 (« plus propre ») ; c'est aussi ce qui lève le point dur de
la version téléchargeable (question 22), Windows n'ayant pas de port
MIDI virtuel. mr-brain reste en Python et garde son propre accès à la
MK2 pour `play`.

- **Bibliothèque `mk2`**, dans `miss-track/mk2/`, C++ sans JUCE, en deux étages :
  - *pur, testé sans matériel* : décodage des rapports d'entrée (0x01 :
    boutons, encodeur maître, 8 encodeurs ; 0x20 : 16 pads et leur
    pression), rapports de LED (0x80 pads, 0x81 groupes, 0x82 boutons),
    rapports d'écran par tranches de 8 lignes ;
  - *périphérique* : ouverture (17CC:1140), lecture, écriture, par
    hidapi, tiré par CMake.
- **Source de vérité du protocole** : `mr-brain/src/mr_brain/hid_mk2.py`
  et `display.py`, vérifiés sur la machine. Les tests C++ reprennent les
  mêmes rapports d'exemple que les tests Python, pour que les deux
  lectures ne divergent pas.
- **Dans l'app** : un fil lit la MK2 et pousse dans la file sans verrou
  qui reçoit déjà les CC ; la table des messages de la « Slice 1 » reste
  la numérotation interne des commandes. LED et écrans partent en HID
  direct, le SysEx de retour n'a plus lieu d'être. Les couleurs des
  scènes (4.E), aujourd'hui dans `mr-brain/trackz.py`, passent dans l'app.
- **Coexistence** : tant que la slice n'est pas validée, `mr-brain
  trackz` reste et l'app garde son entrée MIDI ; MK2 trouvée en direct,
  l'app la prend, sinon elle attend le port `mr-brain trackz`. Retrait
  de `mr-brain trackz` (slice 28 de mr-brain) après validation.

Découpage :

| Slice | Contenu |
|---|---|
| 7.A | Étage pur : décodage, LED, écrans ; tests en miroir (codée le 2026-12-09) |
| 7.B | Périphérique par hidapi et petit outil `mk2-probe` qui affiche les évènements et allume un pad, pour vérifier sur la machine (codée et vérifiée sur la machine le 2026-12-09) |
| 7.C | L'app lit la MK2 en direct : commandes, LED des scènes, écrans ; repli sur `mr-brain trackz` (codée le 2026-12-09, à essayer sur la machine) |
| 7.D | Windows : compilation, cohabitation avec le pilote Native Instruments (inconnue) |

Confirmé par l'utilisateur le 2026-12-09 :

1. **Emplacement** : `miss-track/mk2/`, tests dans `miss-track/tests/mk2/`.
2. **hidapi** comme accès HID sur Mac, Linux et Windows.

### Choix faits en codant la 7.A (2026-12-09)

- **Trois fichiers** dans `mk2/` : `Input` (boutons, encodeurs, pads),
  `Leds` (rapports 0x80, 0x81, 0x82), `Display` (tranches d'écran). Cible
  CMake `miss-track-mk2`, qui ne dépend ni du moteur ni de JUCE.
- **Espace de noms `mk2`, à la racine.** Le moteur a déjà `misstrack::mk2`
  (SysEx vers `mr-brain trackz`, 4.D et 4.E) : depuis le code de l'app, la
  bibliothèque s'écrit `::mk2::` tant que les deux cohabitent, soit jusqu'au
  retrait du SysEx après la 7.C.
- **Erreurs par exceptions typées**, comme en Python : `mk2::ReportError`
  (rapport trop court, pad hors bornes) et `mk2::DisplayError` (écran,
  tranche, taille), toutes deux des `mk2::Error`. Elles ne partent que du
  fil de lecture de la MK2, jamais du fil audio.
- **Évènements sans allocation** : `feed` rend un tableau fixe de 64 places
  (un rapport en donne au plus 48 boutons + 9 encodeurs = 57).
- **Boutons en énumération** (`mk2::Button`, ordre des bits du rapport
  0x01), `buttonName` rend le nom de mr-brain. Les LED s'indexent par
  bouton ; `buttonLed` dit dans quel rapport et à quel index.
- **`padIndex`**, inverse de `padLabel`, ajouté pour allumer un pad par son
  numéro imprimé (7.B et 7.C).
- **Pas de dessin ici** : la bibliothèque prend une image déjà tassée de
  2048 octets ; `engine/Screen` tasse déjà de la même façon (bit de poids
  fort à gauche).
- Constat à la lecture de `hid_mk2.py` : son en-tête annonce 7 octets de
  boutons, le code en lit 6 (48 boutons). Le C++ suit le code, vérifié sur
  la machine.

### Choix faits en codant la 7.B (2026-12-09)

- **Poignée abstraite** `mk2::HidHandle` (écrire, lire, GET_REPORT), comme
  le `HidHandle` de Python : `mk2::Device` se teste avec un faux, sans
  hidapi. La poignée hidapi vit à part (`mk2/Hidapi`, cible
  `miss-track-mk2-hid`), seule à dépendre de hidapi.
- **hidapi 0.15.0** par `FetchContent`, en statique. Option CMake
  `MISSTRACK_BUILD_MK2_HID` (ON par défaut) pour construire moteur et tests
  sans le tirer.
- **Interrogation des boutons sur Linux** reprise telle quelle de mr-brain
  (GET_REPORT 0x01 après chaque lecture), activée à la compilation sur
  Linux seulement.
- **Ouverture par défaut de hidapi**, sans réglage du mode exclusif sur
  Mac. Constat du 2026-12-09, NIHardwareAgent et NIHostIntegration lancés :
  `mk2-probe` voit 1 MK2, l'ouvre et écrit LED et écrans sans erreur. Rendu
  (mire, LED, évènements) vérifié à l'oeil par l'utilisateur le même jour.
- **`mk2-probe`** fait plus que « allumer un pad » : mire sur les deux
  écrans, LED du pad frappé selon la pression, LED du bouton tenu. C'est le
  seul moyen de vérifier les trois familles de rapports avant la 7.C.

### Choix faits en codant la 7.C (2026-12-09, à juger à l'essai)

Exemple : MK2 branchée, app lancée seule. La troisième ligne sous l'écran
passe à `MK2: direct (HID)`, les deux écrans s'allument, REC est faible.
MK2 débranchée : la ligne repasse à `MK2: missing`, et l'app la reprend
dans la seconde qui suit son retour.

- **Deux étages dans `app/`.** `Mk2Facade` est pur, sans JUCE ni
  périphérique : évènements de `mk2` vers les commandes de la table de la
  « Slice 1 », et état du moteur vers les LED. C'est le portage de
  `mr-brain/trackz.py` ; ses tests (`tests/app/Mk2FacadeTest.cpp`)
  reprennent les cas de `mr-brain/tests/test_trackz.py`. Cible CMake
  `miss-track-facade`. `Mk2Direct` est le fil qui tient la MK2. Depuis la 8.A,
  la façade et ce fil sont dans `host/` (`Mk2Facade`, `Mk2Thread`, cible
  `miss-track-host`, tests dans `tests/host/`).
- **Un seul fil possède la MK2** : il lit (délai de 5 ms), pousse les
  commandes, puis, 30 fois par seconde, dessine les deux écrans et les LED
  et n'écrit que les tranches et les LED qui ont changé. Pas de verrou, pas
  d'écriture depuis le fil de la fenêtre. Une image entière (16 tranches)
  ne part qu'à l'ouverture.
- **Sa propre file vers le fil audio** (`directQueue`), à côté de celle du
  port `mr-brain trackz` : chaque file garde un seul écrivain.
- **Priorité au direct** : la MK2 est cherchée une fois par seconde ; tant
  que l'app la tient, les CC du port `mr-brain trackz` sont ignorés et le
  SysEx de retour n'est plus envoyé. Sans MK2 en HID, rien ne change par
  rapport à la 4.E.
- **MK2 perdue** : l'app envoie au moteur le relâchement de tout ce qui
  était tenu (SHIFT, A, B, REC, ERASE, appui maître, pads), pour qu'aucun
  bouton ne reste enfoncé.
- **LED** : couleurs de `trackz.py` reprises telles quelles (blanc en A,
  magenta en B, groupes de quatre en rouge, jaune, vert, bleu, REC faible
  au repos). GROUP A et GROUP B pleins suivent le bouton tenu sur la
  machine ; la scène en pleine lumière suit l'emplacement tenu vu par le
  moteur.
- **Fermeture de l'app** : LED et écrans éteints.
- **L'app demande hidapi** : `MISSTRACK_BUILD_APP` sans
  `MISSTRACK_BUILD_MK2_HID` est refusé à la configuration.
- **Gardés pour la coexistence** : `engine/Mk2Screens` (SysEx),
  `app/Mk2Display` et `mr-brain trackz`, à retirer après validation.

À vérifier à l'essai : l'ouverture de la MK2 par l'app pendant que les
agents NI tournent (confirmée pour la lecture depuis Python, question
19) ; l'app et `mr-brain play` ne peuvent pas tenir la MK2 en même
temps.

## Slice 8 : hôte du moteur sur le Pi, sans fenêtre (cadrée le 2026-12-09 ; 8.A codée, à essayer)

Exemple : le Pi de mr-brain, DT2 branchée en USB (audio standard), MK2
branchée, un casque sur la prise jack du Pi. `miss-track-pi` est lancé en
SSH, le service mr-brain arrêté. Les écrans de la MK2 affichent
`160 BPM  2 BAR`. REC, encodeur maître vers la droite : les 2 dernières
mesures tournent dans le casque, `FILT` à l'encodeur 1 les assourdit.
Toutes les 10 secondes, le terminal écrit la charge et le nombre de
décrochages.

But : entendre le moteur sur le Pi, avec du vrai son, pour juger si le Pi
peut tenir lieu de boîte. Demande de l'utilisateur du 2026-12-09, après
deux mesures du même jour : le calcul tient (« Constats du banc sur le
Pi ») et l'aller-retour audio DT2 → Pi → DT2 aussi (« Constats de l'essai
audio sur le Pi »). La boîte Daisy reste suspendue ; le Pi devient une
troisième cible du même moteur, après le Mac et la Seed3.

```
DT2 --USB (audio standard)--> main L / R --+
DT2 --USB (MIDI)------------> clock -------+--> miss-track-pi --> prise casque du Pi (essai)
MK2 --USB (HID)----------------------------+   (JACK + moteur C++)    puis DAC I2S (8.C)
```

Arbitré par l'utilisateur le 2026-12-09 :

1. **Sortie du son** : la prise casque du Pi pour le premier essai ; le
   DAC Sabre en I2S de l'utilisateur ensuite (8.C). La prise casque du 3B
   sert à entendre que ça marche, pas à juger le son.
2. **MK2** : `miss-track-pi` la tient seul, en HID, comme l'app Mac depuis
   la 7.C. Le service mr-brain est arrêté pendant ce temps : la MK2 ne
   joue pas la DT2. La cohabitation avec `mr-brain play` est hors de la
   slice.

Confirmé par l'utilisateur le 2026-12-09 (propositions du cadrage, toutes
retenues) :

- **Audio par JACK.** `jackd` est déjà sur le Pi, c'est lui qui a été
  mesuré le 2026-12-09, et il porte la priorité temps réel. `miss-track-pi`
  est un client JACK : son rappel audio dépile les commandes et la clock,
  puis appelle le moteur, comme `AudioHost` sur le Mac. Écarté pour
  commencer : ALSA en direct, plus de code pour le même résultat.
- **Clock et transport de la DT2 par le séquenceur ALSA**, sur le port
  `Elektron Digitakt II MIDI 1`. Un fil date chaque tic à son arrivée et
  l'empile ; le moteur lisse la gigue comme sur le Mac. Le séquenceur
  ALSA accepte plusieurs abonnés : mr-brain pourra lire le même port.
- **MK2** : la bibliothèque `mk2`, `Mk2Facade` et le fil de `Mk2Direct`,
  repris de la 7.C. Sur Linux, les boutons se lisent par GET_REPORT (7.B).
  Les deux écrans de la MK2 tiennent lieu de fenêtre.
- **Code commun aux deux hôtes, sans JUCE**, dans un dossier `host/` :
  la file sans verrou (un écrivain, un lecteur), la case d'état entre le
  fil audio et les autres, `Mk2Facade` et le fil de la MK2 (aujourd'hui
  `app/Mk2Direct`, lié à JUCE). L'app Mac s'en sert aussi : un seul code
  pour lire la MK2. L'hôte du Pi vit dans `pi/` (client JACK, clock ALSA,
  `main`), les tests de `host/` dans `tests/host/`.
- **Construction sur le Pi par CMake**, option `MISSTRACK_BUILD_PI`,
  active sur Linux seulement ; elle demande JACK et ALSA (paquets de
  développement déjà présents sur le Pi) et hidapi (tiré par CMake, comme
  sur le Mac). Préréglage `pi` (sans l'app JUCE). CMake 3.31 était déjà
  sur le Pi le 2026-12-09 : rien à installer.
- **Rien de bloquant dans le rappel audio** : pas d'allocation, pas de
  verrou, pas d'écriture au terminal. Les nombres dénormalisés sont
  ramenés à zéro dans ce fil (drapeau du processeur), pour qu'une queue
  de reverb ne fasse pas monter la charge.
- **Ligne d'état au terminal**, toutes les 10 secondes : tempo, charge
  vue par JACK, décrochages depuis le lancement.

Découpage :

| Slice | Contenu |
|---|---|
| 8.A | `miss-track-pi` : audio par JACK, clock de la DT2, MK2 en HID (commandes, écrans, LED), sortie sur la prise casque ; code commun dans `host/`, l'app Mac rebranchée dessus |
| 8.B | Projets sans JUCE (mêmes fichiers `project-N.json`), lancement par un script, bascule propre avec le service mr-brain |
| 8.C | Sortie par le DAC I2S, mesure de la latence du direct, tenue sur une heure, avec l'alimentation officielle |

Points durs connus :

- **Deux horloges.** L'entrée (DT2 en USB) et la sortie (prise casque ou
  DAC I2S) sont deux cartes, chacune à sa cadence. JACK n'en pilote
  qu'une ; l'autre passe par un pont qui rééchantillonne (`alsa_in` ou
  `alsa_out`, fournis avec `jackd`). Ce pont ajoute de la latence et de
  la charge, à mesurer. L'essai du 2026-12-09 n'avait qu'une carte, la
  DT2 dans les deux sens : il ne dit rien de ce point.
- **Latence du direct.** Sur le Pi comme sur le Mac, le direct passe par
  la machine. La règle « direct jamais dégradé » porte sur la boîte et sa
  voie sèche ; elle n'est ni tenue ni jugée ici. Si le Pi devient la
  cible, elle est à rouvrir avec l'utilisateur (voie sèche à côté, ou
  latence admise).
- **Alimentation.** Sous-tension relevée le 2026-12-09 au branchement de
  la MK2. Tant que l'alimentation officielle n'est pas là, un décrochage
  ou un plantage n'est pas concluant.
- **Charge à trois.** `jackd`, le pont entre les deux cartes et le moteur
  sur un 3B. mr-brain, arrêté pendant l'essai, prenait à lui seul 37 à
  41 % d'un cœur le 2026-12-09.

Réglages de la DT2 requis (trouvés à l'essai du 2026-12-09) :

- `USB CONFIG` en audio standard, pas en Overbridge : le Pi voit alors
  2 entrées et 2 sorties à 48 kHz, sans Overwitch.
- Envoi de la clock et du transport en USB : sans le Start, les mesures
  ne sont pas comptées (`START ?`).

Hors de la slice : la fenêtre, la cohabitation avec `mr-brain play`, le
retour du son vers la DT2 en USB, la voie sèche, tout achat.

### Critère de fin de 8.A

- **Tests** : la file, la case d'état et le fil de la MK2 (sur une
  fausse poignée HID) sont couverts dans `tests/host/` ; les tests de la
  façade suivent le fichier déplacé. Le client JACK et la clock ALSA ne
  se testent pas sans matériel : vérifiés sur la machine.
- **Sur le Mac** : l'app, rebranchée sur `host/`, se joue comme avant.
- **Sur le Pi** : capture de 2 mesures, fondu vers B et retour, les 8
  effets, une scène posée au pad, dans le casque ; 15 minutes sans
  décrochage, charge relevée.

### État de 8.A (2026-12-09)

Fait, v0.18.0 :

- `host/` : `Queue` (file sans verrou), `Events` (évènement daté, horloge
  commune, dépilement vers le moteur), `StatusCell` (case d'état),
  `Mk2Facade` (déplacée de `app/`), `Mk2Thread` (le fil de `app/Mk2Direct`,
  sans JUCE, derrière une source de MK2 remplaçable). L'app Mac s'en sert ;
  `app/Mk2Direct` est supprimé.
- `pi/` : `JackHost` (client JACK, 2 entrées, 2 sorties, compteur de
  décrochages, dénormalisés ramenés à zéro dans le fil audio), `AlsaClock`
  (clock, transport et Program Change de la DT2, recherche du port une fois
  par seconde, départ de la DT2 vu par les annonces du séquenceur), `Main`
  (ligne d'état toutes les 10 secondes).
- Tests : 168, dont 15 dans `tests/host/` et 4 du limiteur.
- Montage retenu pour les deux horloges : `jackd` sur la carte de la DT2
  (celui qui a été mesuré), la prise casque par le pont `alsa_out`. Commandes
  dans README, « Hôte du Pi ».

Vérifié sur le Pi le 2026-12-09, sans personne à la MK2 ni au casque : 
construction en 1 min 55 ; au lancement, entrées, sorties, clock (80 BPM,
recoupé par 160 tics en 5 s) et MK2 reliées ; 0 décrochage sur la première
minute, charge vue par JACK de 23 à 37 % en blocs de 64, pont compris
(`alsa_out` : 14 à 23 % d'un cœur à lui seul).

Premier essai au casque par l'utilisateur, le 2026-12-09 : « pas mal »,
avec un grésillement sur `DLY` et `REV`. Deux causes mesurées :

- **Décrochages en blocs de 64** : 103 en quelques minutes de jeu (le pont
  `alsa_out` 52 fois, `miss-track` 50 fois, le plus souvent sans avoir pu
  commencer leur bloc). En blocs de 128 : 4 sur la même durée. Le montage
  passe à 128 (2,7 ms).
- **Écrêtage** : enregistrement de 4 minutes de la sortie du moteur, avant
  le pont. La DT2 arrive à 0 dBFS (crête de -0,2 à 0,0 dBFS partout) ; 426
  passages au plein niveau, de 1 à 4 échantillons, dans 99 secondes sur
  240, par plages. Confirmé à l'écoute du fichier par l'utilisateur. La
  prise casque n'est pas en cause.

Décision de l'utilisateur du 2026-12-09 : un limiteur sur la boucle et ses
effets, dans le moteur (`LoopFx`), le direct intact. Codé : attaque
immédiate, sans avance sur le signal (la boucle ne retarde pas sur le
direct), retour lent du gain ; hors circuit quand tous les effets sont au
neutre. À juger à l'oreille.

Second essai le même jour, en blocs de 128, limiteur en place : « ça
grésille à mort, même en A ». Le limiteur n'est pas sur ce chemin (en butée
A, la sortie est le direct seul). Mesuré : 363 sous-alimentations de la
carte casque et 349 resynchronisations dans le journal du pont `alsa_out`,
85 décrochages JACK dont les trois quarts dus au pont, par rafales. Cause
de l'aggravation non établie (enregistrements de contrôle sur la carte SD
pendant l'essai, sous-tension relevée par le noyau). Conclusion : **la
sortie par le pont vers la prise casque du 3B n'est pas fiable**, et le
critère « 15 minutes sans décrochage » n'est pas tenu. Le limiteur n'a pas
pu être jugé à l'oreille sur le Pi : à juger sur le Mac. La sortie du Pi
est à reprendre en 8.C (une seule carte en sortie, DAC I2S, alimentation
officielle), sans chercher à régler ce pont.

Essai sur le Mac par l'utilisateur, le 2026-12-09 : l'app rebranchée sur
`host/` se joue (« ça marche »), et plus de grésillement sur `DLY` et `REV`
avec le limiteur. Le critère « sur le Mac » de la 8.A est tenu ; le limiteur
est validé à l'oreille. Le milieu du fondu n'a pas été commenté.

Non traité, à surveiller : au milieu du fondu, direct et boucle
s'additionnent à puissance constante (0,707 + 0,707). Si la boucle est en
phase avec le direct, la somme peut passer le plein niveau de 3 dB, sans
aucun effet. Le limiteur ne couvre pas ce cas : il ne voit que la boucle.

Reste du critère de fin, à faire par l'utilisateur : sur le Mac, jouer l'app
rebranchée sur `host/` ; sur le Pi, capture, fondu, les 8 effets et une
scène au casque, puis 15 minutes sans décrochage.

## Slice 9 : boîte réduite sur plaque d'essai (cadrée et confirmée le 2026-12-09, à coder)

Exemple : sur la plaque d'essai, la Seed3 reçoit le main de la DT2 par
le pont de résistances et la clock par la prise DIN ; sa sortie va à
l'écoute. B-FLATIRON tourne à 160 BPM. B tenu, encodeur de scènes
tourné jusqu'à la scène 3 : la troisième diode de scène passe au magenta.
Crossfader poussé vers B : les 2 dernières mesures tournent, la boucle
prend les valeurs de la scène 3 à mesure que le crossfader avance. Le câble
USB du Pi est débranché : rien ne change à l'oreille, le fondu et le
choix des scènes répondent encore. Rebranché : les écrans de la MK2
reviennent, l'encodeur 1 ferme le filtre.

But : faire tourner le moteur sur la Seed3 avec la façade de la boîte
réduite (§ Boîte réduite), et retrouver la MK2 par mr-brain. Demande de
l'utilisateur du 2026-12-09. La voie sèche n'en fait pas partie : sur
la plaque d'essai le direct n'existe pas, le crossfader en butée A
coupe la boucle et rien d'autre.

```
DT2 MAIN OUT --pont −14 dB--> entrée Seed3 --> moteur --> sortie Seed3 --> écoute
DT2 MIDI OUT (DIN) --optocoupleur--> clock, start, stop
crossfader CFM-2, encodeur de scènes, boutons A et B --> Seed3 --> 22 diodes
Pi (mr-brain, MK2) <--USB MIDI--> Seed3
```

Arbitré par l'utilisateur le 2026-12-09 (détail en § Boîte réduite) :
l'état vit dans le Daisy ; façade à crossfader, boutons A et B,
bypass ; pas de bouton CAPTURE ; crossfader Behringer CFM-2. Révisé
par l'utilisateur le 2026-12-10 : encodeur de scènes à poussoir,
16 diodes de scène et 4 diodes de page, à la place du fader de scènes
de 100 mm et de ses 17 diodes.

Confirmé par l'utilisateur le 2026-12-09 (propositions du cadrage,
toutes retenues ; le code viendra plus tard) :

1. **Liaison avec le Pi par l'USB de la Seed3, en MIDI**, avec les
   tables de la slice 1 et de la 4.D inchangées (raison et repli en
   § Boîte réduite). À vérifier dans libDaisy : l'envoi de SysEx par
   l'USB MIDI.
2. **Le Daisy dessine les écrans de la MK2**, par `engine/Mk2Screens`,
   comme l'app aujourd'hui.
3. **Logique de la façade dans un dossier `box/`, sans libDaisy** :
   lecture du crossfader (zones mortes aux deux butées, lissage), encodeur
   de scènes (crans, poussoir de page, butées à `--` et 64), boutons A
   et B, couleurs des 22 diodes. Elle se teste sur le Mac, dans `tests/box/`.
4. **Hôte de la carte dans `daisy/`**, préréglage CMake `daisy`, à côté
   de `app/` et `pi/` : audio, entrées analogiques, boutons, diodes,
   clock DIN, USB MIDI, flash. Ce qui ne dépend pas de la carte reste
   dans `engine/`, `box/` et `host/`.
5. **Le moteur reçoit la position du crossfader en absolu.** Il ne
   connaît aujourd'hui que les crans relatifs de l'encodeur maître ;
   les deux entrées coexistent, l'app et le Pi gardent la leur.
6. **Diodes à un fil** (ruban WS2812C-2020), pilote écrit dans
   `daisy/`, hors du rappel audio.
7. **Projet en flash sur la carte** (proposition de § Scènes et
   projets, inchangée) : le projet courant est repris à l'allumage.

Découpage :

| Slice | Contenu | Matériel |
|---|---|---|
| 9.A | `box/` et ses tests ; message de crossfader absolu dans le moteur ; relevé de ce qui gêne la Seed3 dans `engine/` (4 allocations ou conteneurs repérés le 2026-12-09, mémoire tournante à placer dans un tampon fourni par l'hôte) | aucun |
| 9.B | Chaîne de compilation du Daisy et cible `daisy/` : le moteur, `box/` et l'hôte se compilent et se lient pour la Seed3 ; taille du binaire et mode de démarrage relevés | aucun |
| 9.C | Sur la carte : audio par le pont d'entrée, clock DIN, crossfader CFM-2 ; capture, boucle, étirement, fondu ; banc de charge porté sur la carte | Seed3, CFM-2, entrée MIDI, jacks |
| 9.D | Encodeur de scènes, boutons A et B, diodes, projet en flash : la boîte se joue seule | encodeur, diodes, poussoirs |
| 9.E | Liaison USB MIDI avec le Pi : mr-brain ouvre le port de la Seed3, commandes et écrans de la MK2 ; débranchement et rebranchement à chaud | Pi, MK2 |

Points durs connus :

- **Charge du moteur sur la Seed3** : jamais mesurée. Le Pi 3B donnait
  8 % d'un cœur et 21 % au pire bloc ; la Seed3 n'a qu'un cœur, plus
  lent, qui porte aussi le dessin des écrans et l'USB. Si la reverb ne
  tient pas, le comb la remplace (décision du 2026-12-08). Mesure en
  9.C, avant d'aller plus loin.
- **Mémoire** : la mémoire tournante et la boucle doivent aller dans la
  RAM externe de la carte (65 Mo), pas dans le tas. En 48 kHz stéréo
  flottant, 48 000 × 2 × 4 = 384 000 octets par seconde ; 4 mesures à
  142 BPM durent 4 × 4 × 60 / 142 ≈ 6,8 s, soit 2,6 Mo.
- **Taille du binaire et démarrage** : le moteur avec les écrans et le
  menu peut dépasser la flash interne du processeur ; le mode de
  démarrage de la Seed3 (flash interne ou flash de 8 Mo) est à lire en
  9.B.
- **Pilote des diodes** : à écrire, la classe NeoPixel de libDaisy ne
  convenant pas (cf. § Boîte réduite). Le ruban se règle d'abord sur
  le Pi, qui sait le piloter.
- **Un seul port USB sur la carte** : il sert au flashage et à la
  liaison avec le Pi. Flashage depuis le Mac pendant la slice ; depuis
  le Pi, à voir plus tard.
- **MK2 partagée** : la bascule entre le jeu de la DT2 et miss-track se
  cadre côté mr-brain (question 23) ; la 9.E peut se faire d'abord avec
  `mr-brain trackz` seul.

Hors de la slice : la voie sèche, le relais, le bypass, l'alimentation
±15 V et le boîtier (slice 5, suspendue) ; la boucle de masse, qui ne
se juge qu'avec la voie sèche ; le mini Innofader ; les noms de scènes.

Critères de fin :

- **9.A** : tests de `box/` verts sur le Mac (encodeur de scènes : parcours
  de `--` à 64, page au poussoir ; zones mortes du crossfader, couleurs des diodes pour
  A, B et la position pointée) ; l'app et `miss-track-pi` inchangés.
- **9.B** : un binaire pour la Seed3 sort de la chaîne, sans la carte ;
  sa taille et l'occupation de la RAM sont notées ici.
- **9.C** : capture de 2 mesures au crossfader, fondu vers B et retour,
  changement de tempo de 160 à 142 suivi par la boucle, sans clic ;
  charge moyenne et pire bloc relevés avec les 8 effets.
- **9.D** : scène posée en A et en B à l'encodeur de scènes, lue sur les
  diodes ; carte éteinte puis rallumée, le projet revient.
- **9.E** : les 8 encodeurs et les écrans de la MK2 répondent par
  mr-brain ; câble USB du Pi retiré en plein jeu, la boucle et le
  fondu continuent, et la MK2 revient au rebranchement.

## Slice 10 : gabarit d'effets par scène (cadrée et confirmée le 2026-12-09 ; 10.A, 10.B, 10.D et 10.E et 10.H codées, v0.23.0, à essayer)

Exemple : préparation de la scène 05, posée en B, B tenu. Sur la MK2, la case
de l'encodeur 7 passe de `LOFI` à `GATE`, celle de l'encodeur 3 de `FRZ`
à `DUCK`. Les six autres cases gardent le gabarit par défaut. `LOFI`
était verrouillé aux trois quarts dans cette scène : le verrou reste
dans la banque, il ne joue plus. Scène 05 posée en B, fader vers B : la
boucle se hache en croches et s'efface sous le kick du direct. Plus
tard, la case 7 revient à `LOFI` : le verrou aux trois quarts rejoue.

D'où ça vient : veille du 2026-12-09 sur les effets de transition des
samplers, tables de mix et plugins (RMX-1000, SP-404MK2, Kaoss Pad
KP3+, Traktor, Transit 2, Stutter Edit 2, Data Bender). Elle sort plus
de candidats que la page de 8 encodeurs n'a de places ; plutôt qu'une
seconde page (écartée, § Effets sur la boucle), chaque scène choisit
ses 8 paramètres.

### Arbitré par l'utilisateur le 2026-12-09

1. **8 paramètres actifs par scène, au plus.** Chaque scène de la
   banque porte un gabarit : pour chacun des 8 encodeurs, le paramètre
   qu'il tient. Le gabarit par défaut est la liste actuelle (`FILT`,
   `DLY`, `FRZ`, `RTRG`, `SPD`, `KILL`, `LOFI`, `REV`).
2. **Le paramètre d'une case se change depuis la MK2.** Ajouter un
   effet au moteur ne touche donc plus à la disposition.
3. **Verrou d'un paramètre sorti du gabarit** : sa valeur est gardée
   dans la scène, elle n'est pas prise en compte. Si le paramètre
   revient dans le gabarit, le verrou rejoue tel quel.
4. **2 paramètres par effet, au plus.** Les réglages secondaires
   restent au menu `FX`.
5. **Fondu entre deux scènes de gabarits différents** : un paramètre
   présent d'un seul côté part de son neutre de l'autre côté. Le moteur
   fait tourner l'union des deux gabarits, 16 paramètres au pire. Hors
   A ou B tenu, les 8 cases montrent le gabarit de la scène en B.
6. **Ordre de la chaîne = position de l'encodeur**, de 1 à 8. Un effet
   à 2 paramètres se place à la position du premier des deux.
7. **Le gabarit se règle à la préparation de la scène**, c'est-à-dire
   A ou B tenu, comme on pose un verrou. Pas de condition sur le fader.
   Aucun autre geste ne change un gabarit en jeu. Si la boucle s'entend
   à ce moment, un clic est possible : à juger à l'essai.
8. **Un poids par effet, un quota à ne pas dépasser** : chaque effet
   est mesuré au banc (`miss-track-bench`, Mac, Pi, Seed3 quand elle
   sera là) et reçoit un poids ; un gabarit qui dépasse le quota est
   refusé.
9. **Gestes ponctuels hors gabarit** : arrêt de bande, retour arrière
   du disque et autres effets à déclencher ne sont pas des paramètres
   continus. Ils iront aux pads, dans un cadrage à part sur l'usage des
   pads en jeu.
10. **Le gabarit par défaut reste la règle.** L'encodeur 1 ne tient
    plus toujours `FILT` : en set, 2 ou 3 cases changées par scène, pas
    davantage, pour garder les gestes appris.

### Confirmé par l'utilisateur le 2026-12-09

1. **Trois étages, seul celui du milieu se réordonne.**

   | Étage | Paramètres | Ordre |
   |---|---|---|
   | Lecture de la boucle | `RTRG`, `SPD`, et les candidats qui déplacent le pointeur de lecture | fixe, en tête, quelle que soit la case |
   | Inserts | `FILT`, `KILL`, `LOFI`, et les candidats `GATE`, `DUCK`, `DROP`, `COMB` | celui des cases |
   | Fin de chaîne | `DLY` + `FRZ`, puis `REV` | fixe, après le dernier insert ; le delay entre dans la reverb, comme aujourd'hui |

2. **Gabarit par défaut provisoire.** Sa liste définitive, et l'ordre
   de ses cases, seront refaits « selon la meilleure logique » une fois
   tous les nouveaux effets codés. D'ici là il garde les 8 cases
   actuelles, et la règle de la position s'applique à lui aussi.
   Conséquence : `LOFI`, en case 7, passe après `FILT` et `KILL`, alors
   que le moteur de la v0.18.0 le fait passer avant (ordre lu dans
   `engine/LoopFx.cpp` : `LOFI`, `FILT`, `KILL`, `DLY` + `FRZ`, `REV`,
   limiteur).
3. **Un effet une seule fois par gabarit** (pas deux filtres), pour
   commencer.
4. **Quota par gabarit = la moitié du budget de la cible**, pour que
   l'union de deux gabarits tienne toujours et qu'une scène ne soit
   jamais refusée au moment de la poser en jeu.
5. **Emplacement vide** (`A:--` ou `B:--`) : il n'a pas de gabarit, il
   prend celui de l'autre côté ; la règle de l'Octatrack de la 4.A
   s'applique alors sans changement (valeur courante du côté vide).
   Les deux emplacements vides : gabarit par défaut.

Geste de la MK2 pour changer le paramètre d'une case, A ou B tenu : à
proposer en cadrant la 10.B.

### Révisé à l'essai au clavier le 2026-12-10 (fait foi sur les points ci-dessus)

Exemple : app lancée, aucune scène posée. L'écran montre `FILT` en
case 1 et sept cases `--`. SHIFT tenu, encodeur 2 tourné d'un cran : la
case 2 affiche `DLY` en vidéo inverse (`FILT`, déjà en case 1, est
sauté). SHIFT relâché : l'encodeur 2 tient `DLY`.

Décidé par l'utilisateur le 2026-12-10, après un premier essai où le
défilement montrait des paramètres déjà présents dans le gabarit
(« doublons ») :

1. **Gabarit par défaut = `FILT` en case 1, les 7 autres cases vides**
   (essai : « on essaye ça »). Il remplace la liste de 8 des points 1
   et 10 de « Arbitré » et le « gabarit par défaut provisoire » de
   « Confirmé » ; il tient lieu de 10.G tant qu'il n'est pas revu. La
   règle « 2 ou 3 cases changées par scène » ne tient plus : une scène
   se construit case par case.
2. **La liste de choix saute les paramètres déjà tenus par une autre
   case du gabarit.** Elle garde `--` et le paramètre de la case
   elle-même. Plus d'échange de deux cases depuis la MK2 : pour
   déplacer un effet, vider sa case puis le reprendre ailleurs.
   `Scenes::assign` garde l'échange, qui ne sert plus qu'aux projets
   relus.
3. **SHIFT + encodeur sans A ni B**, et **gabarit courant** quand les
   deux emplacements sont vides : cf. « MK2 : changer une case »,
   points 1 et 4.
4. **Projets** : un fichier écrit avant la slice 10, sans gabarit,
   garde les 8 cases d'origine (`param::legacyCases`) pour que ses
   verrous jouent. Les fichiers écrits depuis portent leurs cases et ne
   changent pas.

5. **Au lancement, la scène 01 est en B, A est vide** (idée de
   l'utilisateur, confirmée le 2026-12-10, v0.24.1) : le gabarit montré
   et réglé d'entrée est celui de la scène 01, sauvé avec le projet. Le
   fader fait entrer les verrous de la scène 01. Le reset général
   (ERASE + appui de l'encodeur maître) revient à cet état, sans
   toucher à la banque. Le gabarit courant ne sert plus que si les
   deux emplacements sont libérés à la main.
6. **La scène 01 porte le gabarit d'origine** (précisé par
   l'utilisateur le 2026-12-10, v0.24.2) : `FILT`, `DLY`, `FRZ`,
   `RTRG`, `SPD`, `KILL`, `LOFI`, `REV`. Au lancement les 8 encodeurs
   tiennent donc les effets d'avant. Les scènes 02 à 16 partent de
   `FILT` seul. `CLEAR` de la scène 01 lui rend ces 8 cases, et elle ne
   compte comme utilisée que si elle s'en écarte ou porte un verrou
   (`Scenes::factoryCases`). Le gabarit courant, lui, reste `FILT` seul.

Codé en v0.24.0 : `param::defaultCases`, `Engine::turnPick`,
`app/ProjectStore` (non exécuté). 15 tests adaptés : les bancs gardent
les 8 cases d'origine dans leurs scènes, 215 verts.

### Essai du 2026-12-10 sur la MK2 (retours de l'utilisateur, v0.24.2)

Séquence d'essai en 9 blocs ; les blocs 8 (reset général) et 9 (projets)
n'ont pas été faits.

| Effet | Retour | Suite |
|---|---|---|
| `GATE`, `GATE2` | effet à peine senti | cause lue dans le code, conforme au cadrage : la porte est ouverte sur la première moitié de chaque division, là où tombent les coups d'une boucle calée sur la double croche ; elle ne coupe que des queues. Arbitré le même jour et codé en v0.25.0 : porte ouverte sur le premier quart, et cran `3/16` ajouté à `GATE2` (5 crans : `1/4`, `3/16`, `1/8`, `1/8T`, `1/16` ; neutre `3/16`). Ces valeurs remplacent celles du § « Lot 1 ». À réessayer |
| `DROP` | validé | |
| `COMB`, `COMB2` | validé, résonance un peu traînante | idée de l'utilisateur : ne pas proposer le second d'un effet dans la liste de choix quand son principal n'est pas dans le gabarit. Arbitré le même jour pour tous les seconds (`GATE2`, `DUCK2`, `COMB2`, `LFO2`, `RTRG2`, `SCAT2`) et codé en v0.25.0 : un second n'est proposé que si son principal tient une autre case ; le principal sorti du gabarit vide la case de son second (`Scenes::prune`), les verrous restent dans la banque. Remplace « un second sans son principal n'est pas refusé » du § « Lot 1 », point 2 ; un projet relu avec un second orphelin le garde, sans effet |
| `DUCK`, `DUCK2` | pas flagrant | à réessayer sur un autre pattern que celui de la boucle (le kick de la boucle effacé sous le même kick du direct ne s'entend pas) avant de toucher au seuil |
| `LFO`, `LFO2` | validé | |

Idées de l'utilisateur le même jour : un paramètre `GAIN` en fin de
chaîne de la boucle et un vu-mètre avec témoin d'écrêtage dans la fenêtre
de l'app (arbitrés et codés, cf. « `GAIN` et vu-mètres » ci-dessous) ; des
visuels animés par effet dans la fenêtre (question 26).

### Liste de choix d'une case vide (demande du 2026-12-10, codée, v0.25.1, à essayer)

Exemple : case 6 `DROP`, cases 7 et 8 vides. SHIFT + encodeur 7, un cran
à droite : `COMB`, le paramètre qui suit `DROP` dans la liste, et non
`DLY`, le premier libre.

Demandé par l'utilisateur : « lorsqu'on ajoute un nouvel effet, démarrer
la liste à partir de celui juste après le précédent ». Choix fait en
codant, à confirmer : « le précédent » est le paramètre de la case
remplie la plus proche à gauche (et non le dernier paramètre choisi, où
qu'il soit). La case montre toujours `--` au départ ; un cran à gauche
reste en butée sur `--` ; une case déjà remplie part de son paramètre,
comme avant. 1 test ajouté, 218 + 1 = 219 verts.

### Pas de trou dans un gabarit (demande du 2026-12-10, codée, v0.25.2, à essayer)

Exemple : cases `FILT`, `DLY`, `FRZ`, `GATE`. La case 2 vidée : l'écran
montre `FILT`, `FRZ`, `GATE`, `--`.

Demandé par l'utilisateur : « quand il y a un vide et des effets ensuite,
on décale vers la gauche ». Au rangement d'un choix (`Scenes::prune`,
appelé par `Engine::commitPick`), les cases remplies se tassent vers la
gauche dans leur ordre. Conséquences : l'ordre des inserts ne change
pas ; la cible d'un `LFO` devient la case remplie qui le précède ; un
paramètre choisi sur une case vide éloignée rejoint la première case
libre ; « vider sa case puis le reprendre ailleurs » ne sert plus qu'à
changer l'ordre. Les verrous suivent leur paramètre, pas la case. Un
gabarit relu d'un projet n'est pas retouché tant qu'on n'y range rien.

### Scènes de préréglage pour l'essai (2026-12-10)

À la demande de l'utilisateur, un projet d'essai écrit à la main dans
`~/Library/Application Support/mr-trackz/project-8.json` (`PROJECT`,
`PROJ 8`, `LOAD`) : 16 scènes, une par point à essayer, verrous posés
pour que le fader fasse entrer l'effet ; et un second, `project-7.json` (`PROJ 7`), de 16 transitions de jeu rangées par groupe de quatre pads (amincir, hacher, noyer, rouler). Chargement de `PROJ 8` vu à l'essai par l'utilisateur. Rien d'usine dans le code : c'est
un fichier de projet ordinaire, hors du dépôt. `RTRG MODE` y est sur
`ROLL`. Sa relecture est la première exécution de `app/ProjectStore` : elle a montré que l'app cherchait ses projets dans `~/Library/mr-trackz/` (JUCE rend `~/Library` sur le Mac), corrigé en v0.25.3.

### Page de 16 scènes d'après le Performance Mixer d'EZBOT (2026-12-13, proposition, jamais écoutée)

Exemple : scène 01 en B, A vide. Fader poussé en butée B au début d'un
tour de 8 mesures du pattern : la boucle remplace le direct et son
passe-haut monte tout seul, du neutre au plein, pendant 8 mesures. À la
barre suivante la rampe retombe : c'est le moment de ramener le fader
en A, sur le direct de la banque qui arrive.

D'où ça vient : la bande collée sous les 16 touches de l'Octatrack
(image fournie par l'utilisateur le 2026-12-13) et la vidéo d'EZBOT
« Octatrack Performance Mixer 3.0.6 » (youtube.com/watch?v=LvWWcA12bLg,
lue par ses sous-titres automatiques), puis la notice du gabarit,
publique sur sa page de vente (ko-fi.com/s/c71520e99c, lue le
2026-12-13), qui donne les noms exacts des 64 scènes (tableau en fin
de section). Ce qui en est repris :

- **4 banques de 16 scènes**, une par caractère, nommées chez lui
  `SPACE`, `BUILD`, `CRUSH` et `PARTY` ; ici une seule page, la page 1
  d'un projet (scènes 01 à 16, 4.F), qui pioche dans les quatre.
- **Colonnes fixes d'une page à l'autre** : passe-haut en 9, passe-bas
  en 10, boucle nue en 16 (son `MASTER LOOPER`).
- **Des montées automatiques sur 4 ou 8 mesures**, lancées par le fader
  poussé d'un coup en B au début d'un tour. Chez lui : rampes de LFO
  redéclenchées par le séquenceur. Ici : `LFO` en `SAW`, `LFO2` sur
  `4B` ou `8B`, calé sur le Start du pattern (10.H, point 6).
- **Ses recettes** : delay gelé puis filtre qui s'ouvre (scène 03),
  hachage dont la division accélère (scène 05), pompe (scène 11).

Ce qui n'est pas repris, faute d'effet : les montées de bruit (chez lui
un sample sur une track à part, 17 scènes sur 64 d'après leurs noms :
5 + 4 + 4 + 4), chorus et flanger (9 scènes : 7 + 2 ; écartés le
2026-12-08), plusieurs rampes dans une même scène (un seul `LFO` par
gabarit). Les réglages de ses 64 scènes ne sont pas connus : la notice
ne donne que les noms, les valeurs sont dans le projet Octatrack
vendu. Les noms et les valeurs ci-dessous sont donc une
interprétation, des points de départ à régler à l'oreille.

Réglages du menu `FX` pour ce projet (un seul par projet, donc communs
aux 16 scènes) :

| Réglage | Valeur | Pourquoi |
|---|---|---|
| `LFO WAVE` | `SAW` | toutes les rampes |
| `RTRG MODE` | `ROLL` | scènes 03, 04 et 15 ; pas de retrig `STEP` sur cette page |
| `DLY TIME` | `3/16` | valeur par défaut |
| `DLY FBK` | 60 % | queue plus longue pour les scènes 02 et 06 |
| `FILT RES` | 40 % | balayages plus marqués |

Lecture du tableau : une scène se pose en B, A vide. Les cases sont
dans l'ordre des encodeurs, donc de la chaîne. Valeurs en part de la
course ; pour les bipolaires (`FILT`, `LFO`, `GAIN`), de - 100 % (fond
à gauche) à + 100 % (fond à droite), 0 au centre. `LFO` à ± 100 %
déplace sa cible de ± la moitié de sa course ; en négatif la rampe
monte.

| Scène | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B |
|---|---|---|---|
| 01 | `HP RISER` | `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `REV` 30 % | passe-haut qui monte du neutre au plein sur 8 mesures (50 ± 50), un peu de reverb |
| 02 | `DELAY RISER` | `KILL` 60 %, `DLY` 50 %, `LFO` - 100 %, `LFO2` `4B`, `REV` 20 % | l'envoi dans le delay monte de 0 au plein sur 4 mesures (50 ± 50), grave retiré |
| 03 | `ROLL BUILD` | `RTRG` `4B`, `FILT` + 50 %, `LFO` + 50 %, `LFO2` `4B` | roulement qui se resserre sur 4 mesures ; le passe-haut part du plein et s'ouvre jusqu'au neutre |
| 04 | `ROLL DOWN` | `RTRG` `2B`, `RTRG2` 50 %, `LOFI` 30 %, `REV` 25 % | roulement sur 2 mesures, chaque répétition plus grave (1 octave sur la division), sali |
| 05 | `GATE ACCEL` | `GATE` 80 %, `GATE2` `1/8`, `LFO` - 100 %, `LFO2` `8B` | hachage dont la division passe de `1/4` à `1/16` sur 8 mesures |
| 06 | `FREEZE` | `FILT` - 30 %, `DLY` 60 %, `FRZ` 100 %, `REV` 40 % | la queue du delay tourne seule, assombrie, dans la reverb |
| 07 | `CRUSH FILTER` | `LOFI` 70 %, `FILT` - 50 %, `LFO` - 50 %, `LFO2` `4B` | boucle écrasée ; le passe-bas part fermé et s'ouvre jusqu'au neutre sur 4 mesures (- 50 ± 50) |
| 08 | `COMB RISE` | `KILL` 40 %, `COMB` 70 %, `COMB2` `B2`, `LFO` - 33 %, `LFO2` `8B` | résonance qui monte par demi-tons de fa 2 à fa 3 sur 8 mesures (si 2 ± 6 demi-tons : 18 x 33 % = 6) |
| 09 | `HIGH PASS` | `FILT` + 100 % | passe-haut plein ; c'est le fader qui balaie |
| 10 | `LOW PASS` | `FILT` - 85 % | passe-bas presque fermé ; c'est le fader qui balaie |
| 11 | `PUMP` | `DUCK` 80 %, `DUCK2` 30 % | la boucle s'efface sous le kick du direct et revient vite |
| 12 | `SCATTER` | `SCAT` 50 %, `SCAT2` 30 %, `FILT` + 30 % | une double croche sur deux déplacée, une partie à l'envers, amincie |
| 13 | `DROP OUT` | `DROP` 50 %, `LFO` - 100 %, `LFO2` `8B`, `REV` 40 % | de plus en plus de trous sur 8 mesures (de 0 à 90 % des doubles croches), la boucle se défait dans la reverb |
| 14 | `WASH OUT` | `KILL` 100 %, `DLY` 40 %, `REV` 90 %, `GAIN` - 25 % | boucle sans grave, noyée, 3 dB en retrait (12 x 25 % = 3) |
| 15 | `FULL BUILD` | `RTRG` `4B`, `RTRG2` 25 %, `KILL` 50 %, `FILT` + 50 %, `LFO` - 50 %, `LFO2` `4B`, `REV` 35 %, `GAIN` + 17 % | roulement, passe-haut qui monte et reverb ensemble sur 4 mesures, 2 dB de plus (12 x 17 % = 2) ; les 8 cases sont prises |
| 16 | `LOOPER` | `FILT` seul, aucun verrou | la boucle telle quelle |

À vérifier à l'essai ou dans le code avant de s'y fier :

- **Fin de rampe** : la rampe `SAW` retombe à la fin de sa période, elle
  ne tient pas sa valeur d'arrivée. Chez EZBOT le geste est le même
  (retour du fader à la barre).
- **Début de rampe** : depuis la v0.28.0 elle part de la barre qui
  précède le départ de la butée A (« Rampes relancées »), plus besoin
  d'attendre le début d'un tour de 8 mesures du pattern.
- **Scène 13** : `DROP` retire son motif à chaque retouche du paramètre
  (lot 1, point 4). Si la modulation par le `LFO` compte comme une
  retouche, les trous bougent à chaque bloc au lieu de s'ajouter.
- **Scène 11** : `DUCK` reste « pas flagrant » à l'essai du 2026-12-10.
- **Scène 16** : sans verrou, la scène compte comme vide, son pad reste
  éteint.
- **Couleurs des pads** : elles suivent les groupes de quatre de la
  4.E (`BEAT REPEATS`, `STUTTER EFFECTS`...), qui ne sont pas le
  rangement de cette page.
- **`SPD`** n'est dans aucune scène : pas d'arrêt de bande ici (geste
  ponctuel, renvoyé aux pads par le point 9 de « Arbitré »).

Comme les préréglages d'essai, cette page serait un fichier de projet
écrit à la main, hors du dépôt, rien d'usine dans le code. Écrit le
2026-12-13 dans `~/Library/Application Support/mr-trackz/project-6.json`
(`PROJECT`, `PROJ 6`, `LOAD`) : 16 scènes, scène 01 en B, A vide,
`LOW CUT` laissé sur `OFF`. Jamais chargé ni écouté à ce jour.

Passage des parts du tableau aux pas bruts du fichier (course de
1024) : un paramètre simple vaut part x 1024 (`REV` 30 % = 307) ; un
bipolaire vaut 512 + part x 512 (`FILT` + 50 % = 768), sauf `LFO` et
`GAIN`, écrits pour que la valeur jouée soit celle du tableau malgré la
zone neutre de 4 % : écart au centre = (0,04 + part x 0,96) x 512
(`LFO` - 50 % : 512 - 0,52 x 512 = 246 ; `GAIN` + 17 % : 512 + 0,2 x 512
= 614). Un paramètre à crans prend le milieu de son cran (`LFO2` `4B`,
cran 1 sur 8 : 1024 x 1,5 / 8 = 192 ; `COMB2` `B2`, cran 11 sur 37 :
1024 x 11,5 / 37 = 318).

Les 64 scènes du gabarit d'EZBOT, noms de la notice (référence pour
ranger nos 4 pages ; `*` = la scène gèle un delay, « ALL » = même
effet sur les deux bus) :

| N° | Part 1 `SPACE` | Part 2 `BUILD` | Part 3 `CRUSH` | Part 4 `PARTY` |
|---|---|---|---|---|
| 1 | Hallway Riser | Chorus Riser * | Crush Filter | Echo Freeze (16th notes) (ALL) * |
| 2 | Space Return | Big Stereo Riser * | Burning Filter Mod | Echo Breeze (ALL) * |
| 3 | 1/2 Note Filtered Looper (ALL) * | Stereo Drum Riser * | Death Punk Filter * | Daft Punk Effect Alternate Version (ALL) * |
| 4 | Surco Riser V2 (ALL) * | Stereo Drum High Filter | Ghost * | Rhythm Ripper |
| 5 | Space Drummer | Modulated Chorus Filter | Poltergeist * | LFO Twist (ALL) * |
| 6 | Acid Delay | Off World Filter | Boiler Room | Synth Twister (Mutes Drums) * |
| 7 | Delay Riser w/ Noise | Chorus and Smile Pass 1/2 Note Looper * | Walk Lightly | Lo-Fi Build |
| 8 | EZ Drummer * | Chorus and Smile Pass | Flanger Buildup | Tape Stop (ALL) |
| 9 | High Pass Filter | High Pass Filter | High Pass Filter | High Pass Filter |
| 10 | Low Pass Filter | Low Pass Filter | Low Pass Filter | Low Pass Filter |
| 11 | Resonate High Pass (ALL) | Rhythmic Stutter | Dreamy Highpass | Space Breaker |
| 12 | EZ Drummer + Noise Riser * | Chorus Pump + Noise Riser * | EZ Drummer 2 + Noise Riser * | Polybeat Comb Noise Riser * |
| 13 | Acid Delay + Noise Ripper Riser | High Sweep Stereo Riser + Noise * | Flanger Build Up + Noise Pump Riser * | Rhythm Ripper Noise Riser |
| 14 | High Pass Noise Riser | Hi-Chorus Noise Pump Riser | Poltergeist Noise Riser * | Dirty Comb Noise Riser |
| 15 | Noise Pump Riser | Chorus Ripper Noise Riser * | Ghost Saw Noise Riser * | Tape Stop Comb Noise Riser * |
| 16 | Master Looper (ALL) | Master Looper (ALL) | Master Looper (ALL) | Master Looper (ALL) |

Ce que la notice ajoute à la vidéo :

- **Le delay gelé sert dans 25 scènes sur 64** (4 + 7 + 7 + 7) : c'est
  la brique la plus employée, devant le bruit (17). Chez nous : `FRZ`
  et `RTRG`.
- **Les cases 12 à 15 reprennent un effet des cases 1 à 8 avec une
  montée de bruit** : la moitié droite d'une page est la version
  chargée de la moitié gauche.
- **Le gel passe avant les effets** : on tient un tampon gelé, puis on
  lui applique la scène. C'est notre ordre (lecture, inserts, fin de
  chaîne) pour `RTRG`, pas pour `FRZ`, qui est en fin de chaîne.
- **La pompe et le gel sont hors scènes** chez lui (LFO d'une track,
  touches 9 et 13), disponibles par-dessus n'importe quelle scène.

### Quatre pages `SPACE`, `BUILD`, `CRUSH`, `PARTY` (2026-12-13, proposition, jamais écoutée)

Exemple : `PROJ 5` chargé, GROUP G appuyé : les pads montrent la page
`CRUSH`. B tenu, pad 1 : scène 33 (`CRUSH FILTER`) en B. Fader poussé
en B : la boucle écrasée s'ouvre sur 4 mesures. Pad 9 et pad 10 donnent
le passe-haut et le passe-bas, comme sur les trois autres pages.

Demandé par l'utilisateur après l'essai de la page de 16 scènes
(`PROJ 6`, qui reste en place). Les 64 scènes du gabarit d'EZBOT
(tableau ci-dessus) refaites avec les effets codés, à la même place
quand un équivalent existe. Règles de rangement, reprises de lui :

- **Une page par caractère** : `SPACE` (delay, reverb), `BUILD`
  (montées), `CRUSH` (écrasement, gels), `PARTY` (découpes).
- **Pads 1 à 8** : les effets de la page. **Pad 9** : passe-haut.
  **Pad 10** : passe-bas. **Pad 11** : une variante. **Pads 12 à 15** :
  versions chargées d'effets de la moitié gauche (chez lui, avec une
  montée de bruit). **Pad 16** : la boucle nue.
- **Mêmes réglages du menu `FX` que `PROJ 6`** (`LFO WAVE` `SAW`,
  `RTRG MODE` `ROLL`, `DLY TIME` `3/16`, `DLY FBK` 60 %, `FILT RES`
  40 %), communs aux 64 scènes : pas de retrig `STEP`, pas de `LFO` en
  `TRI`, un seul temps de delay.

Colonne « Attend » : ce qui manque au moteur pour approcher l'effet
d'origine ; la scène joue sans. Décompte : 36 scènes sans attente,
16 attendent `NOISE` (4 par page), 12 attendent autre chose (chorus,
flanger, stéréo, temps de delay ou résonance par scène, arrêt de bande,
bus séparés) : 36 + 16 + 12 = 64. Lecture des valeurs et passage aux
pas bruts : comme pour la page de 16 scènes.

**Page 1, `SPACE`** (scènes 01 à 16)

| Pad | Scène | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B | Attend |
|---|---|---|---|---|---|
| 1 | 01 | `HALLWAY RISER` | `KILL` 30 %, `REV` 50 %, `LFO` - 100 %, `LFO2` `8B` | la reverb monte de 0 au plein sur 8 mesures | - |
| 2 | 02 | `SPACE RETURN` | `FILT` + 30 %, `DLY` 60 %, `REV` 50 % | boucle amincie, delay et reverb | - |
| 3 | 03 | `HALF LOOPER` | `FILT` - 40 %, `DLY` 70 %, `FRZ` 100 % | queue du delay gelée, assombrie | delay à la blanche |
| 4 | 04 | `SUPER RISER` | `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `DLY` 50 %, `REV` 40 %, `RISE` `+7` | passe-haut qui monte sur 8 mesures, dans le delay et la reverb ; chaque écho une quinte au-dessus du précédent | - (`RISE` posé le 2026-12-13) |
| 5 | 05 | `SPACE DRUMMER` | `RTRG` `2B`, `KILL` 40 %, `REV` 50 % | roulement sur 2 mesures dans la reverb | - |
| 6 | 06 | `ACID DELAY` | `FILT` 0, `LFO` - 60 %, `LFO2` `4B`, `DLY` 60 % | filtre résonant qui traverse du passe-bas au passe-haut sur 4 mesures, delay | résonance par scène |
| 7 | 07 | `DELAY RISER` | `KILL` 60 %, `DLY` 50 %, `LFO` - 100 %, `LFO2` `4B`, `REV` 20 %, `RISE` `+12` | l'envoi dans le delay monte sur 4 mesures ; chaque écho une octave au-dessus du précédent | - (`RISE` posé le 2026-12-13) |
| 8 | 08 | `EZ DRUMMER` | `RTRG` `4B`, `FILT` + 50 %, `LFO` + 50 %, `LFO2` `4B` | roulement qui se resserre, passe-haut qui s'ouvre | - |
| 9 | 09 | `HIGH PASS` | `FILT` + 100 % | passe-haut plein, le fader balaie | - |
| 10 | 10 | `LOW PASS` | `FILT` - 85 % | passe-bas presque fermé, le fader balaie | - |
| 11 | 11 | `RESONANT HP` | `FILT` + 80 %, `COMB` 40 %, `COMB2` `F3` | passe-haut avec une résonance accordée | - |
| 12 | 12 | `EZ DRUMMER +` | `RTRG` `4B`, `FILT` + 50 %, `LFO` + 50 %, `LFO2` `4B`, `REV` 40 %, `GAIN` + 17 % | la scène 8, reverb et 2 dB de plus | NOISE |
| 13 | 13 | `ACID DELAY +` | `FILT` 0, `LFO` - 60 %, `LFO2` `4B`, `DLY` 60 %, `FRZ` 60 %, `REV` 40 % | la scène 6, delay qui s'emballe, reverb | NOISE |
| 14 | 14 | `HIGH PASS +` | `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `DLY` 30 %, `REV` 60 % | passe-haut qui monte, noyé | NOISE |
| 15 | 15 | `PUMP RISER` | `DUCK` 80 %, `DUCK2` 30 %, `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B` | pompe sous le kick, passe-haut qui monte | NOISE |
| 16 | 16 | `GRAIN PAD` | `GRAIN` 100 %, `GRAIN2` `80MS` | la boucle se dissout en une nappe figée au point joué au départ du fader ; en butée B, la nappe seule | - (`GRAIN` posé le 2026-12-13 à la place du `LOOPER`, choix de l'utilisateur ; nom proposé) |

**Page 2, `BUILD`** (scènes 17 à 32)

| Pad | Scène | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B | Attend |
|---|---|---|---|---|---|
| 1 | 17 | `GATE RISER` | `GATE` 80 %, `GATE2` `1/8`, `LFO` - 100 %, `LFO2` `8B`, `CHOR` 80 %, `CHOR2` `0.6HZ` | hachage de `1/4` à `1/16` sur 8 mesures, brassé par le chorus | - (`CHOR` posé le 2026-12-13) |
| 2 | 18 | `BIG RISER` | `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `REV` 60 %, `GAIN` + 17 % | passe-haut qui monte, grande reverb, 2 dB de plus | stéréo |
| 3 | 19 | `DRUM RISER` | `RTRG` `4B`, `KILL` 50 %, `REV` 40 % | roulement sur 4 mesures, grave retiré | stéréo |
| 4 | 20 | `DRUM HIGH FILTER` | `RTRG` `2B`, `FILT` + 60 % | roulement sur 2 mesures, aminci | - |
| 5 | 21 | `COMB RISE` | `KILL` 40 %, `COMB` 70 %, `COMB2` `B2`, `LFO` - 33 %, `LFO2` `8B`, `CHOR` 80 %, `CHOR2` `0.6HZ` | résonance qui monte de fa 2 à fa 3 sur 8 mesures, brassée par le chorus | - (`CHOR` posé le 2026-12-13) |
| 6 | 22 | `OFF WORLD FILTER` | `FILT` 0, `LFO` - 100 %, `LFO2` `8B`, `COMB` 40 % | filtre qui traverse toute sa course sur 8 mesures, résonance | - |
| 7 | 23 | `SMILE LOOPER` | `FILT` + 40 %, `KILL` 60 %, `DLY` 60 %, `FRZ` 100 %, `CHOR` 80 %, `CHOR2` `0.6HZ` | boucle creusée, queue gelée, chorus | delay à la blanche (`CHOR` posé le 2026-12-13) |
| 8 | 24 | `SMILE PASS` | `FILT` + 40 %, `KILL` 80 %, `REV` 30 %, `CHOR` 80 %, `CHOR2` `0.6HZ` | boucle creusée, un peu de reverb, chorus | - (`CHOR` posé le 2026-12-13) |
| 9 | 25 | `HIGH PASS` | `FILT` + 100 % | passe-haut plein, le fader balaie | - |
| 10 | 26 | `LOW PASS` | `FILT` - 85 % | passe-bas presque fermé, le fader balaie | - |
| 11 | 27 | `RHYTHMIC STUTTER` | `GATE` 100 %, `GATE2` `3/16`, `DROP` 30 % | hachage en 3/16 avec des trous | - |
| 12 | 28 | `GATE RISER +` | `KILL` 50 %, `GATE` 80 %, `GATE2` `1/8`, `LFO` - 100 %, `LFO2` `8B`, `REV` 40 %, `CHOR` 80 % | la scène 1, sans grave, dans la reverb, chorus à 0,6 Hz (`CHOR2` hors gabarit, au neutre) | - (`NOISE` et `CHOR` posés le 2026-12-13 ; `NOISE` 67 % en tête de gabarit) |
| 13 | 29 | `BIG RISER +` | `RTRG` `4B`, `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `REV` 60 % | la scène 2 avec un roulement | NOISE, stéréo |
| 14 | 30 | `COMB RISE +` | `KILL` 40 %, `COMB` 70 %, `COMB2` `B2`, `LFO` - 33 %, `LFO2` `8B`, `REV` 50 %, `GAIN` + 17 %, `CHOR` 80 % | la scène 5, reverb et 2 dB de plus, chorus à 0,6 Hz ; sans souffle | - (`CHOR` posé le 2026-12-13 à la place de `NOISE`, choix de l'utilisateur) |
| 15 | 31 | `DRUM RISER +` | `RTRG` `4B`, `RTRG2` 25 %, `KILL` 50 %, `FILT` + 50 %, `LFO` - 50 %, `LFO2` `4B`, `REV` 35 %, `CHOR` 80 % | roulement, passe-haut et reverb ensemble sur 4 mesures, chorus à 0,6 Hz ; sans les 2 dB de plus | NOISE (`CHOR` posé le 2026-12-13 à la place de `GAIN`, choix de l'utilisateur) |
| 16 | 32 | `LOOPER` | `FILT` seul, aucun verrou | la boucle telle quelle | - |

**Page 3, `CRUSH`** (scènes 33 à 48)

| Pad | Scène | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B | Attend |
|---|---|---|---|---|---|
| 1 | 33 | `CRUSH FILTER` | `LOFI` 70 %, `FILT` - 50 %, `LFO` - 50 %, `LFO2` `4B` | boucle écrasée, passe-bas qui s'ouvre sur 4 mesures | - |
| 2 | 34 | `BURNING FILTER` | `LOFI` 90 %, `FILT` + 40 %, `LFO` - 40 %, `LFO2` `2B` | très écrasée, passe-haut qui monte toutes les 2 mesures | - |
| 3 | 35 | `DEATH PUNK FILTER` | `LOFI` 80 %, `FILT` - 60 %, `DLY` 50 %, `FRZ` 100 % | écrasée, sombre, queue gelée | - |
| 4 | 36 | `GHOST` | `KILL` 100 %, `DLY` 70 %, `FRZ` 100 %, `REV` 70 %, `GAIN` - 25 % | il ne reste que la queue gelée dans la reverb, 3 dB en retrait | - |
| 5 | 37 | `POLTERGEIST` | `SCAT` 60 %, `SCAT2` 80 %, `LOFI` 40 %, `DLY` 50 %, `FRZ` 100 % | tranches déplacées et retournées, salies, queue gelée | - |
| 6 | 38 | `BOILER ROOM` | `LOFI` 30 %, `FILT` - 70 %, `REV` 30 % | le son derrière une porte | - |
| 7 | 39 | `WALK LIGHTLY` | `KILL` 100 %, `FILT` + 30 %, `GAIN` - 25 % | boucle sans grave, amincie, en retrait | - |
| 8 | 40 | `CRUSH BUILD` | `LOFI` 50 %, `LFO` - 100 %, `LFO2` `8B`, `COMB` 30 %, `FLNG` 70 %, `FLNG2` `8B` | l'écrasement monte de 0 au plein sur 8 mesures ; le flanger monte 4 mesures puis redescend 4 | - (`FLNG` posé le 2026-12-13) |
| 9 | 41 | `HIGH PASS` | `FILT` + 100 % | passe-haut plein, le fader balaie | - |
| 10 | 42 | `LOW PASS` | `FILT` - 85 % | passe-bas presque fermé, le fader balaie | - |
| 11 | 43 | `DREAMY HIGHPASS` | `FILT` + 60 %, `DLY` 30 %, `REV` 70 % | passe-haut noyé | - |
| 12 | 44 | `CRUSH ROLL +` | `RTRG` `4B`, `LOFI` 60 %, `FILT` + 50 %, `LFO` + 50 %, `LFO2` `4B`, `REV` 30 % | roulement écrasé, passe-haut qui s'ouvre | NOISE |
| 13 | 45 | `CRUSH BUILD +` | `NOISE` 67 %, `LOFI` 50 %, `LFO` - 100 %, `LFO2` `8B`, `DUCK` 70 %, `REV` 40 %, `FLNG` 70 %, `FLNG2` `8B` | la scène 8 avec la pompe et le souffle, flangés ensemble (8 cases, pleine) | - (`NOISE` et `FLNG` posés le 2026-12-13) |
| 14 | 46 | `POLTERGEIST +` | `SCAT` 60 %, `SCAT2` 80 %, `LOFI` 40 %, `DLY` 50 %, `FRZ` 100 %, `REV` 50 %, `GAIN` + 17 % | la scène 5, reverb et 2 dB de plus | NOISE |
| 15 | 47 | `GHOST +` | `KILL` 100 %, `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `DLY` 70 %, `FRZ` 100 %, `REV` 90 % | la scène 4 avec un passe-haut qui monte | NOISE |
| 16 | 48 | `LOOPER` | `FILT` seul, aucun verrou | la boucle telle quelle | - |

**Page 4, `PARTY`** (scènes 49 à 64)

| Pad | Scène | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B | Attend |
|---|---|---|---|---|---|
| 1 | 49 | `ECHO FREEZE` | `DLY` 80 %, `FRZ` 100 % | queue du delay gelée | delay à la double croche |
| 2 | 50 | `ECHO BREEZE` | `FILT` + 30 %, `DLY` 60 %, `FRZ` 60 %, `REV` 50 % | delay qui s'emballe à moitié, aminci, reverb | - |
| 3 | 51 | `DAFT PUNK` | `FILT` - 50 %, `LFO` - 50 %, `LFO2` `1B` | passe-bas qui s'ouvre à chaque mesure | - |
| 4 | 52 | `RHYTHM RIPPER` | `GATE` 100 %, `GATE2` `1/16`, `LOFI` 30 % | hachage à la double croche, sali | - |
| 5 | 53 | `LFO TWIST` | `GAIN` 0, `LFO` - 60 %, `LFO2` `1/4` | volume qui remonte à chaque temps, ± 7 dB (12 x 0,6 = 7,2) | - |
| 6 | 54 | `SYNTH TWISTER` | `KILL` 100 %, `FILT` + 50 %, `SCAT` 50 %, `SCAT2` 50 % | sans grave, tranches mélangées | bus séparés |
| 7 | 55 | `LO-FI BUILD` | `KILL` 30 %, `LOFI` 50 %, `LFO` - 100 %, `LFO2` `4B` | l'écrasement monte sur 4 mesures | - |
| 8 | 56 | `ROLL DROP` | `RTRG` `1B`, `RTRG2` 100 % | roulement d'une mesure qui tombe de 2 octaves | arrêt de bande |
| 9 | 57 | `HIGH PASS` | `FILT` + 100 % | passe-haut plein, le fader balaie | - |
| 10 | 58 | `LOW PASS` | `FILT` - 85 % | passe-bas presque fermé, le fader balaie | - |
| 11 | 59 | `SPACE BREAKER` | `DROP` 50 %, `DLY` 30 %, `REV` 60 % | des trous dans la boucle, comblés par la reverb | - |
| 12 | 60 | `SCATTER COMB +` | `SCAT` 50 %, `SCAT2` 30 %, `COMB` 60 %, `COMB2` `F2`, `REV` 30 % | tranches mélangées, résonance en fa | NOISE |
| 13 | 61 | `RHYTHM RIPPER +` | `GATE` 100 %, `GATE2` `1/8`, `LFO` - 100 %, `LFO2` `4B`, `LOFI` 30 %, `REV` 30 % | hachage qui accélère sur 4 mesures, sali | NOISE |
| 14 | 62 | `DIRTY COMB` | `LOFI` 50 %, `COMB` 70 %, `COMB2` `B2`, `LFO` - 33 %, `LFO2` `8B` | résonance sale qui monte de fa 2 à fa 3 | NOISE |
| 15 | 63 | `ROLL DROP COMB` | `RTRG` `1B`, `RTRG2` 100 %, `COMB` 60 %, `REV` 40 % | la scène 8 avec une résonance, reverb | NOISE, arrêt de bande |
| 16 | 64 | `LOOPER` | `FILT` seul, aucun verrou | la boucle telle quelle | - |

Écrit le 2026-12-13 dans
`~/Library/Application Support/mr-trackz/project-5.json` (`PROJ 5`),
scène 01 en B, A vide ; jamais chargé ni écouté à ce jour. Les valeurs
sont des points de départ, posées sans écoute. `DROP` n'est modulé par
un `LFO` dans aucune scène (question ouverte de la scène 13 de
`PROJ 6`). Ce que ces pages demandent au moteur, par ordre de poids :
un effet `NOISE` (16 scènes), une seconde modulation par gabarit (les
scènes `+` n'ont qu'une rampe), puis chorus ou flanger (9 scènes chez
lui, écartés le 2026-12-08, à rouvrir ou non).

### Rampes relancées au départ de la butée A (demandé et arbitré le 2026-12-13, codé, v0.28.0, à essayer)

Exemple : `PROJ 6`, scène 01 (`HP RISER`, `LFO2` sur `8B`) en B. Fader
en butée A pendant 5 mesures et demie, puis poussé en B au milieu de la
mesure 6 : le passe-haut part du neutre, comme si le geste avait été
fait sur la barre de la mesure 6, et arrive au plein 8 mesures après
cette barre. Avant ce changement, il arrivait au milieu de la rampe
comptée depuis le Start, et retombait 2 mesures et demie plus tard.

Demandé par l'utilisateur à l'essai de la page d'EZBOT. Révise le
point 6 de la 10.H et le point 4 du lot 2 (« compté depuis le Start »),
qui restent vrais tant que le fader n'a pas quitté la butée A.

1. **L'origine du `LFO` et du cycle `ROLL` est la barre de mesure qui
   précède le départ du fader de la butée A** (arbitré : la barre,
   plutôt que le temps ou l'instant exact, pour que la rampe finisse
   sur une barre et que les formes rapides tombent sur les temps).
2. **C'est le départ qui compte**, pas le retour : en butée A la boucle
   est relâchée, rien ne s'entend.
3. **Une seule origine pour les deux côtés** : les `LFO` de A et de B
   restent en phase.
4. **`ROLL` suit la même règle** (arbitré) ; `GATE`, `DROP` et `SCAT`,
   motifs d'une mesure, restent calés sur la clock.
5. **Avant le premier départ, et après un nouveau Start** (la clock
   repart de zéro), l'origine est le Start, comme avant.
6. **Un aller-retour sans toucher la butée A ne relance rien** : fader
   ramené à mi-course puis repoussé, la rampe continue.

Codé : `Engine::setMotionOrigin` (appelé par `moveFader` à la sortie de
la butée A, avec `ClockFollower::lastBar`), `SlicePlayer::setRollOrigin`.
Tests : la rampe `SAW` de 4 mesures vaut la même chose une mesure après
deux départs pris à des mesures différentes ; le cycle `ROLL` compté
depuis une origine donnée ; la vignette du `LFO` dessinée d'après le
temps écoulé depuis l'origine, sans montant parasite en fin de
période. 227 + 4 = 231 verts. Les vignettes de
`LFO` et de `RTRG` en `ROLL` suivent l'origine (`Status::motionTick`,
corrigé à l'essai du 2026-12-13 : le point qui avance restait calé sur
le Start). À juger à l'essai : le
geste fait juste avant une barre prend la barre d'avant, donc la rampe
a presque une mesure d'avance.

### Poids mesurés (10.C, mesure du 2026-12-13 sur le Mac ; close le même jour, sans table ni refus)

Exemple : `miss-track-bench 5` sur le Mac. Boucle en B sans effet : un
bloc de 64 échantillons (1 333 µs) se calcule en 0,11 % de sa durée.
Avec `LOFI` seul à fond : 0,18 %. `LOFI` coûte donc 0,07 % du bloc,
soit 13,7 ns par échantillon, sur les 1 000 000 000 / 48 000 = 20 833 ns
dont le moteur dispose.

Mesure : pour chaque paramètre principal, une scène en B qui ne porte
que lui, verrouillé à fond, 5 s à 48 kHz et 160 BPM ; le coût est
l'écart avec la même boucle sans effet. Une seule passe, sur le Mac :
les écarts sous 3 ns sont dans le bruit de la mesure.

| Effet | En plus, ns par échantillon | Part du bloc |
|---|---|---|
| `LOFI` | 13,7 | 0,07 % |
| `FLNG` | 8,0 | 0,04 % |
| `REV` | 7,1 | 0,03 % |
| `CHOR` | 5,1 | 0,02 % |
| `GATE`, `DROP`, `NOISE`, `FRZ`, `KILL`, `DUCK`, `DLY`, `COMB` | de 1,2 à 2,9 | 0,01 % |
| `FILT`, `RTRG`, `SPD`, `SCAT`, `GAIN`, `LFO` | moins de 1 | 0 |

Somme des 18 : environ 52 ns par échantillon, 0,25 % du budget. La
situation « mi-fondu, tous les effets » du banc (deux gabarits pleins,
16 paramètres, corrigée ce jour : elle ne chargeait plus que `FILT`
depuis la slice 10) donne 0,7 % en moyenne et 2,0 % au pire bloc.

Ce que cela dit du quota :

- **Sur le Mac, un quota ne refuserait jamais rien** : le pire cas
  tient dans 2 % d'un bloc.
- **Sur le Pi 3B**, pas de mesure par effet à ce jour. Le banc du
  2026-12-09 (8 effets d'alors, mi-fondu) donnait 8,2 % en moyenne et
  20,8 % au pire bloc, soit environ 16 fois le Mac d'aujourd'hui
  (8,2 / 0,5). À cette échelle, les 18 effets ensemble resteraient
  autour de 52 x 16 = 830 ns par échantillon, 4 % du budget : pas de
  refus non plus. À mesurer sur le Pi pour le confirmer.
- **La Seed3**, pour qui la règle du quota avait été écrite (point 8
  de « Arbitré », point 4 de « Confirmé »), est suspendue depuis le
  2026-12-08.

Arbitré par l'utilisateur le 2026-12-13 : la 10.C est close sur la
mesure, sans table de poids ni refus dans le moteur. Le sujet se
rouvre si une cible à petit processeur revient. La mesure par effet
sur le Pi 3B n'a pas été faite. La 10.F (`RISE`, `GRAIN`) n'attend
plus rien. Les mentions « Poids : 1 » des points 11, 13 et 15
ci-dessous restent sans effet tant que le quota n'existe pas.

### Lot 3 : `RISE` et `GRAIN` (10.F, cadrée et arbitrée le 2026-12-13 ; `RISE` codé, v0.33.0 ; `GRAIN` codé, v0.34.0 ; jamais écoutés)

Exemple, `RISE` : scène avec `DLY` à 60 % et `RISE` sur `+7`, delay à
3/16 de mesure. Un coup de caisse claire revient une première fois tel
quel, puis une quinte plus haut, puis une neuvième, et ainsi de suite
en s'éteignant : une montée à chaque écho. Sur `-12`, chaque écho
tombe d'une octave.

Exemple, `GRAIN` : scène avec `GRAIN` à 100 % et `GRAIN2` sur `80MS`.
Fader poussé de A vers B : le point de la boucle joué à cet instant se
fige, et la boucle se dissout peu à peu en une nappe tenue, faite de
grains de 80 ms pris autour de ce point. À la butée B il ne reste que
la nappe.

**Arbitré par l'utilisateur le 2026-12-13** (les valeurs chiffrées sont
posées sans écoute, à régler à l'essai) :

1. **`RISE` est le second de `DLY`** : il ne se propose dans la liste
   de choix d'une case que si `DLY` est dans le gabarit, comme `GATE2`
   pour `GATE`. Le point « `RISE`, ouvert » des effets retenus est
   clos : le delay a 3 paramètres (`DLY`, `FRZ`, `RISE`), `FRZ` garde
   sa case.
2. **Course de `RISE`** : bipolaire, un cran par demi-ton, de `-12` à
   `+12` ; au centre, hors circuit, le delay est celui d'avant,
   échantillon par échantillon. La valeur s'écrit en clair (`+7`), dans
   la case de `RISE` et dans celle de `DLY` quand il est en circuit.
3. **Où il agit** : dans la réinjection seulement. Le premier écho sort
   à la hauteur de la boucle, le deuxième un cran plus loin, le
   troisième deux crans. Sous `FRZ` (réinjection à 100 %), le fragment
   gelé monte ou descend à chaque tour, sans fin : il s'use, à la
   différence du gel seul.
4. **Les échos restent sur leur temps** : le décaleur de hauteur (deux
   têtes de lecture sur une fenêtre de 40 ms) retarde de 20 ms en
   moyenne ; la réinjection est prise 20 ms plus tôt dans la ligne.
5. **Garde-fous** : vers le haut, un passe-bas avant le décalage (ce qui
   dépasserait la moitié de la fréquence d'échantillonnage se
   replierait) ; vers le bas, un passe-haut à 40 Hz (le grave ne
   s'entasse pas). Le limiteur de fin de chaîne reste en place.
6. **Limite connue** : un décaleur à deux têtes module un son tenu (une
   note longue ondule à 25 Hz environ sur `+12`). Sur des percussions et
   un mix, c'est le grain attendu de l'effet ; à juger à l'écoute.
7. **`GRAIN`, la dissolution** : étage de lecture. À 0, hors circuit. Le
   point de la boucle se fige à l'instant où `GRAIN` quitte 0 ; sa
   valeur dose le fondu, à puissance constante, entre la boucle qui
   joue et la nappe figée (à fond : la nappe seule). Revenu à 0, le
   point est relâché ; le prochain départ en prend un nouveau.
8. **La nappe** : 4 grains qui se recouvrent, fenêtre en cloche, un
   départ tous les quarts de grain, chacun tiré au hasard à moins d'un
   grain du point figé. Hauteur d'origine : `SPD`, `RTRG` et `SCAT`
   n'agissent que sur la boucle qui joue, pas sur la nappe. Le tirage
   repart de sa graine à chaque gel.
9. **`GRAIN2`, la taille des grains** : second de `GRAIN`, de 20 à
   250 ms en parts égales d'octave, sans clock, 80 ms par défaut ;
   écrite en clair (`80MS`). Elle vaut pour les grains qui partent, pas
   pour ceux en cours.
10. **Suite de la chaîne** : la nappe passe par les inserts, le delay et
    la reverb, comme la boucle.
11. **Projets** : une scène porte 28 verrous avec `RISE`, 30 avec
    `GRAIN` et `GRAIN2` ; un fichier d'avant se relit par la règle de la
    10.D. Version du format inchangée. Aucun réglage au menu.
12. **Vignettes** : `RISE`, 5 traits, un par écho, en escalier montant
    ou descendant ; `GRAIN`, le point figé et son nuage ; `GRAIN2`, la
    cloche d'un grain, large comme sa durée.

Fait le 2026-12-13, `RISE` (v0.33.0, 6 tests ajoutés, 260 verts) :

- `engine/Params.h` : `rise`, 28e paramètre, bipolaire, second de `DLY`,
  étage de fin de chaîne ; `param::riseSteps`.
- `engine/LoopFx` : `riseShift` dans la réinjection du delay.
- `engine/Mk2Icons` : la vignette et le texte ; `engine/Screen` : le
  signe `+` manquait à la police.
- **Non vérifié** : rien n'a été écouté ni vu à l'écran ; l'hôte du Pi
  n'a pas été recompilé.

Fait le 2026-12-13, `GRAIN` (v0.34.0, 8 tests ajoutés, 268 verts) :

- `engine/GrainCloud` (nouveau) : le point figé et ses 4 grains ; comme
  le lecteur de tranches, il rend des prises que le moteur lit dans la
  voix. `Engine::render` ajoute la nappe et baisse la boucle d'autant.
- `engine/Params.h` : `grain` et `grain2`, 30 paramètres ;
  `param::grainMs`.
- Niveau de la nappe : 0,8 par grain, pour la puissance de la boucle
  quand les 4 grains sont sans lien entre eux (0,8² x 1,5 = 0,96) ; le
  limiteur est en circuit dès que `GRAIN` quitte 0.
- `engine/Mk2Icons` : les deux vignettes, la taille en clair (`80MS`)
  à côté du nom.
- **Non vérifié** : rien n'a été écouté ni vu à l'écran ; coût non
  mesuré au banc (`miss-track-bench` ne passe pas par `GRAIN`, qui est
  hors de `LoopFx`) ; l'hôte du Pi n'a pas été recompilé.

### `NOISE`, `FLNG`, `CHOR` : montée de bruit, flanger, chorus (10.J à 10.L, cadrées et arbitrées le 2026-12-13 ; 10.J codée, v0.29.0, à essayer ; 10.K codée, v0.30.0, à essayer ; 10.L codée, v0.31.0, à essayer)

**Révision du 2026-12-13 au soir, après le premier essai (arbitrée par
l'utilisateur, codée, 243 tests verts, à réécouter).** Constat à
l'écoute : la montée `UP` qui reboucle toutes les 4 mesures sonne
répétitif. Ce qui change, et qui remplace les points 2 (pour `NOISE`),
6, 7, 9 et 10 du cadrage ci-dessous :

- **`NOISE` est la position de la variation**, plus le niveau : à 0 le
  souffle est hors circuit, en montant il s'ouvre et se renforce.
  Exemple : scène 12 de `PROJ 5`, `NOISE` verrouillé aux deux tiers
  (683). Fader en A : rien. Fader poussé vers B : le passe-bas s'ouvre
  de 200 Hz vers 3 kHz (200 x 60^0,667 = 3 067 Hz) à la vitesse du
  geste. En butée B il tient là, sans rien qui reboucle.
- **Plus d'horloge qui reboucle** : le mouvement vient du fader (0 côté
  A, le verrou côté B), de la main sur l'encodeur, ou d'un `LFO` placé
  dans la case suivante. Le souffle joue aussi sans tempo.
- **Montée à durée minimum** (second essai du 2026-12-13 : fader poussé
  vite, le souffle arrivait d'un coup ouvert et fort ; arbitré, codé) :
  la valeur de `NOISE` est une cible, la position du souffle n'y monte
  pas plus vite que toute la course en `NOISE TIME`. Exemple, `4B`,
  verrou à fond : fader poussé d'un coup, le souffle part du bas, est à
  mi-course 2 mesures plus tard, en haut après 4, puis tient. Verrou
  aux deux tiers : 4 x 2 / 3 = 2,7 mesures. Fader poussé plus lentement
  que cela : le souffle suit le geste. Il redescend aussitôt. Chaque
  départ de la butée A repart du bas. Sans tempo connu, ou sur `OFF`,
  il suit sa valeur. Limite connue : un `LFO` rapide sur `NOISE` voit
  ses montées retenues de la même façon (mettre `NOISE TIME` sur
  `OFF`).
- **`NOISE2` choisit la forme, 8 crans** (neutre `UP`, milieu du cran
  2 : 1024 x 2,5 / 8 = 320) :

  | Forme | Quand `NOISE` monte |
  |---|---|
  | `WHT` | bruit blanc, le niveau seul monte (en proportion) |
  | `PNK` | bruit rose, le niveau seul monte |
  | `UP` | passe-bas résonant qui s'ouvre de 200 Hz à 12 kHz, niveau de - 18 dB à 0 dB |
  | `DOWN` | passe-bas qui se ferme de 12 kHz à 200 Hz, niveau de - 18 dB à 0 dB : le souffle s'assombrit à force à peu près constante |
  | `HP` | passe-haut résonant qui descend de 12 kHz à 200 Hz : un sifflement d'aigu qui s'étoffe vers le grave |
  | `BP` | bande étroite qui monte de 200 Hz à 8 kHz : un vent qui siffle (6 dB de rattrapage) |
  | `CRSH` | bruit par paliers tenus, de 200 paliers par seconde à un par échantillon : un grain numérique qui s'affine |
  | `DUST` | claquements épars de plus en plus serrés, de 0,05 % des échantillons à tous : de la poussière au bruit plein |

  Les formes filtrées et `CRSH` entrent sans saut sur les 5 premiers
  pour cent de la course.
- **Niveau au menu `FX`** : `NOISE LVL`, de 0 à 100 % par 5, 65 % par
  défaut ; 100 % = - 6 dBFS en crête. Un seul par projet. `NOISE RES`
  (`HI` = facteur de qualité 4, `LO` = 0,707) agit sur `UP`, `DOWN`,
  `HP` et `BP`. `NOISE TIME` : `OFF`, `1B`, `2B`, `4B` (par défaut),
  `8B`, en dernière ligne. Le menu compte 10 réglages.
- **Tirage** : toujours remis à sa graine à chaque départ de la butée A.
- **Vignettes** : `NOISE`, le nuage de sa forme dessiné jusqu'à la
  position réelle du souffle (`Status::noisePos`), un trait sur la
  valeur visée pendant la montée ; `NOISE2`, une réglette de 8 crans et le nuage entier ; le
  nom de la forme en clair à côté du nom du paramètre.

Posé sans écoute : les 4 formes nouvelles (`HP`, `BP`, `CRSH`, `DUST`),
leurs courses, le rattrapage de `BP`, le défaut de `NOISE LVL`.

Autres précisions de la 10.J :

- La liste de choix compte 23 paramètres (21 + `NOISE`, `NOISE2`), 25
  depuis la 10.K, 27 depuis la 10.L.
- En `HI`, les crêtes des formes filtrées passent le niveau réglé ; le
  limiteur est en circuit dès que `NOISE` l'est.
- `PNK` : crête ramenée à celle du blanc par un facteur fixe (0,16),
  puis bornée.
- Sans boucle figée (départ de la butée A avant que la mémoire tienne
  les mesures à capturer), il n'y a pas de souffle : il suit la boucle.
- Critère « empreinte du banc » : `miss-track-bench` ne calcule pas
  d'empreinte de la sortie. Tenu à la place par un test (`NOISE` à 0 :
  sortie intacte, échantillon par échantillon, pour les 8 formes) et par
  les 231 tests d'avant, inchangés hors ordres d'inserts.
- `PROJ 5` : 15 scènes sur 16 ont reçu `NOISE` en tête de gabarit,
  verrouillé aux deux tiers (1024 x 2 / 3 = 683), sans `NOISE2`. La
  scène 31 (`DRUM RISER +`) tient déjà 8 cases : à arbitrer (quelle
  case céder). Fichier d'avant gardé à côté
  (`project-5.avant-10J.json`). `PROJ 5` s'ouvre au lancement
  (`last-project.txt`), `PROJ 6` reste en place.
- `miss-track-bench` : `NOISE` n'est pas dans la situation « tous les
  effets » ; charge non mesurée.

Cadrage d'origine (points 2, 6, 7, 9 et 10 remplacés pour `NOISE` par
la révision ci-dessus ; le reste fait foi) :

Exemple : scène 12 de `PROJ 5` (`EZ DRUMMER +`), une case de plus en
tête : `NOISE` verrouillé aux deux tiers, sans `NOISE2` (type `UP`).
Fader poussé en B au milieu d'une mesure : sous le roulement, un
souffle part du grave et monte pendant 4 mesures à partir de la barre
de cette mesure, de plus en plus fort et de plus en plus clair. `FILT`,
placé après lui dans le gabarit, le filtre avec la boucle. Fader ramené
en A à la barre : le souffle s'arrête avec la boucle.

D'où ça vient : demande de l'utilisateur du 2026-12-13, après le
rangement en quatre pages. Dans le gabarit d'EZBOT, 17 scènes sur 64
portent une montée de bruit, 7 un chorus, 2 un flanger, aucune un
phaser (noms de la notice, § « Page de 16 scènes »). Ce qui est repris
des machines :

- **Bruit, chez EZBOT** (notice et vidéo) : un sample de montée de
  bruit blanc filtré, de 4 ou 8 mesures, sur une track à part (T8),
  relancé par le séquenceur ; les scènes ne règlent que son volume.
  Variante moins résonante et ton de Shepard en rechange. Niveau de la
  track à mi-course pour garder de la marge.
- **Flanger de l'Octatrack** (manuel) : `DEL` retard, `DEP` profondeur,
  `SPD` vitesse, `FB` réinjection, `WID` largeur stéréo, `MIX` ; pas de
  page de réglages.
- **Chorus de l'Octatrack** (manuel) : les mêmes six, plus en réglages
  `TAPS` (nombre de voix) et `FBLP` (passe-bas dans la réinjection).
  D'après un essai d'utilisateur sur Elektronauts, non officiel, `WID`
  décale la modulation du canal droit jusqu'à 90 degrés.
- **Phaser de l'Octatrack** : `CNTR` centre et `DEP` profondeur lus au
  manuel, le reste de la page non lu.

Arbitré par l'utilisateur le 2026-12-13 :

- **Phaser laissé de côté, chorus cadré à sa place** (7 scènes contre
  0). Le phaser se cadrera sur demande (DaisySP a une classe `phaser`,
  non vérifiée).
- **L'écart du 2026-12-08 est rouvert** pour `FLNG` et `CHOR`
  (« peu lisible sur un mix entier » : à juger à l'essai).
- **`NOISE` est un insert ordinaire**, à la place de sa case, et
  **`NOISE2` choisit le type de bruit** (la proposition d'une place
  fixe hors des inserts, avec `NOISE2` pour la durée, est écartée).
- **Balayage du flanger en triangle** (la rampe proposée est écartée).
- **Noms** : `NOISE`, `NOISE2`, `FLNG`, `FLNG2`, `CHOR`, `CHOR2`.

Règles communes aux trois, reprises des lots 1 et 2 :

1. **Un principal et un second par effet**, le second nommé d'après le
   principal suivi de 2. La liste de choix passe de 21 à 27 entrées
   (21 + 6), à la suite de `GAIN` : `NOISE`, `NOISE2`, `FLNG`, `FLNG2`,
   `CHOR`, `CHOR2`. Principal à 0 : hors circuit, coût nul. Un second
   n'est proposé que si son principal tient une case (règle du
   2026-12-10).
2. **Leur mouvement est le leur** : ni la montée du bruit (types `UP`
   et `DOWN`) ni le balayage du flanger ne prennent le `LFO` du
   gabarit. C'est ce qui lève la limite
   « une seule rampe par scène » pour les scènes chargées (pads 12 à
   15).
3. **Origine = celle des rampes** (« Rampes relancées ») : la barre qui
   précède le départ de la butée A, `Engine::motionOrigin`. Sans tempo
   connu, les types `UP` et `DOWN` de `NOISE` et `FLNG` sont hors
   circuit ; `CHOR`, à vitesse libre, joue.
4. **Projets** : une scène porte 27 verrous au lieu de 21 ; un fichier
   d'avant se relit par la règle de la 10.D. Version du format
   inchangée.
5. **Vignettes** (slice 11) : 6 dessins de plus, 27 au total. `NOISE` :
   un nuage de points dont la hauteur suit le niveau, curseur de la
   montée pour `UP` et `DOWN` ; `NOISE2` : le type en clair. `FLNG` et `CHOR` : dents de
   peigne qui se resserrent selon le retard joué ; seconds : la
   vitesse en clair.

`NOISE` (10.J) :

6. **Paramètres** :

   | Nom | Rôle | Course | Neutre |
   |---|---|---|---|
   | `NOISE` | principal | niveau du souffle, de 0 (hors circuit) à - 6 dBFS en crête | 0 |
   | `NOISE2` | second | type de bruit, 4 crans : `WHT`, `PNK`, `UP`, `DOWN` | `UP` (milieu du cran 2 : 1024 x 2,5 / 4 = 640) |

7. **Les 4 types** (confirmés) :

   | Type | Ce qu'on entend |
   |---|---|
   | `WHT` | bruit blanc, fixe |
   | `PNK` | bruit rose (- 3 dB par octave), fixe, plus sombre |
   | `UP` | la montée d'EZBOT : bruit blanc dans un passe-bas résonant à 2 pôles ; sur la durée de `NOISE TIME`, la coupure glisse de 200 Hz à 12 kHz en parts égales d'octave (12 000 / 200 = 60, soit 5,9 octaves) et le niveau monte de - 18 dB à 0 dB par rapport au niveau réglé ; à la fin, retour au début, comme la rampe `SAW` |
   | `DOWN` | la même à l'envers : de 12 kHz à 200 Hz, de 0 dB à - 18 dB |

   Deux bruits sans lien, gauche et droite. Avec `WHT` et `PNK`, le
   mouvement vient du fader (le niveau part de 0 côté A) et des inserts
   placés après (`FILT` avec le `LFO`, `GATE`).
8. **Insert, à la place de sa case** (arbitré) : le souffle s'ajoute à
   la boucle à cet endroit de la chaîne. Les inserts placés après lui
   le traitent avec elle (`FILT` le filtre, `GATE` le hache, `DUCK`
   l'efface sous le kick, `LOFI` l'écrase) ; ceux placés avant ne le
   touchent pas. Il entre ensuite dans le delay et la reverb, passe par
   `GAIN` et le limiteur, et suit le fader avec la boucle (rien en
   butée A).
9. **Menu `FX`, deux réglages** (confirmé ; conséquence de l'arbitrage
   sur `NOISE2` : la durée n'a plus de case) : `NOISE TIME`, durée de
   la montée de `UP` et `DOWN`, `8B`, `4B` (par défaut), `2B`, `1B` ;
   `NOISE RES`, `HI` (résonance marquée, par défaut) ou `LO` (les deux
   samples d'EZBOT). Le menu passe de 7 à 9 réglages. Une seule durée
   par projet. Le ton de Shepard n'est pas repris.
10. **Tirage reproductible** : générateur à graine fixe, remis à zéro à
    chaque départ de la butée A, pour que les tests comparent des
    sorties exactes. Sans tempo connu, `UP` et `DOWN` sont hors
    circuit ; `WHT` et `PNK` jouent.
11. **Poids** : 1 (deux générateurs, deux filtres).

`FLNG` (10.K) :

12. **Paramètres** :

    | Nom | Rôle | Course | Neutre |
    |---|---|---|---|
    | `FLNG` | principal | quantité, de 0 (hors circuit) au plein : part du signal retardé de 0 à 50 %, et réinjection de 0 à `FLNG FBK` | 0 |
    | `FLNG2` | second | durée d'un balayage, 6 crans : `8B`, `4B`, `2B`, `1B`, `1/2`, `1/4` | `4B` (milieu du cran 1 : 1024 x 1,5 / 6 = 256) |

13. **Balayage en triangle** (arbitré) : le retard part de 6 ms à
    l'origine, glisse jusqu'à 0,3 ms à la moitié de la durée réglée (le
    son monte), puis revient à 6 ms (il redescend), sans saut. Même
    retard à gauche et à droite : pas de largeur stéréo, la sono reste
    sommable en mono. Insert, place de sa case. Menu `FX`, réglage
    `FLNG FBK`, de 0 à 90 % par 5, 60 % par défaut (10 réglages avec
    ceux de `NOISE`). Ligne à retard de 512 échantillons par canal
    (6 ms à 48 kHz = 288). Poids : 1.

    État de la 10.K (codée le 2026-12-13, v0.30.0, 249 tests verts,
    jamais écoutée). Exemple : scène en B, `FLNG` verrouillé à fond,
    `FLNG2` sur `4B`, fader poussé au milieu de la mesure 12 : le
    balayage est compté depuis la barre de la mesure 12, le son monte
    jusqu'à la barre de la mesure 14, redescend jusqu'à celle de la
    mesure 16, et recommence. Posé sans écoute, à juger à l'essai :

    - **Glissement en parts égales d'octave** entre 6 ms et 0,3 ms (le
      cadrage dit « glisse », sans préciser) : au quart du balayage, le
      retard vaut 6 x (0,3 / 6)^0,5 = 1,34 ms, pas 3,15 ms. Un
      glissement en ms passerait presque tout son temps dans le grave.
    - **Réinjection filtrée** : elle ne reprend que ce qui passe 150 Hz
      (passe-haut à 6 dB par octave). Sans cela, le grave sous la
      première dent du peigne monterait de 0,5 + 0,5 / (1 - 0,9) = 5,5
      fois (+ 15 dB) à `FLNG FBK` 90 %, et de 0,5 + 0,5 / (1 - 0,6) =
      1,75 fois (+ 4,9 dB) à 60 %. Mesuré à 50 Hz et 90 % : moins de
      1 dB au-dessus de l'entrée sur tout un balayage.
    - **Pas de compensation de niveau** : sur un bruit blanc, - 3,8 dB
      à fond sans réinjection, moins avec ; le limiteur est en circuit
      dès que `FLNG` l'est.
    - **Limite connue** : à 6 ms, le premier creux du peigne tombe à
      1 / (2 x 0,006) = 83 Hz. À fond, le grave se creuse donc au début
      et à la fin de chaque balayage (- 4,6 dB à 50 Hz). C'est le
      retard long du cadrage ; à raccourcir si le kick s'en ressent.
    - **Vignettes** : `FLNG`, dents du peigne hautes comme la quantité,
      écartées quand le retard est court ; `FLNG2`, réglette de 6 crans,
      triangle et curseur ; la durée en clair à côté du nom.
    - Critère « retard mesuré » : par l'écho d'un coup sec, au début, au
      quart, à la moitié et à la fin, pour les 6 durées. Critère
      « sommation mono » : la somme des deux sorties égale le flanger de
      la somme des entrées.
    - `miss-track-bench` : `FLNG` n'est pas dans la situation « tous
      les effets » ; charge non mesurée.
    - `PROJ 5` : les 2 scènes qui attendaient un flanger (40
      `CRUSH BUILD` et 45 `CRUSH BUILD +`, page `CRUSH`, pads 8 et 13)
      ont reçu `FLNG` à 70 % (1024 x 0,7 = 717) et `FLNG2` sur `8B`
      (1024 x 0,5 / 6 = 85), en fin de gabarit : le flanger passe après
      `LOFI`, `COMB`, `DUCK` et `NOISE`. À 70 %, part retardée de
      0,5 x 0,7 = 35 % et réinjection de 0,6 x 0,7 = 42 %. `COMB` 30 %
      gardé dans la scène 40 (à retirer s'il brouille le flanger). Le
      triangle de `8B` monte 4 mesures et redescend 4, là où le `LFO`
      de la scène monte 8 mesures : pas de cran `16B`. Fichier d'avant
      gardé à côté (`project-5.avant-10K.json`). Posé sans écoute.

`CHOR` (10.L) :

14. **Paramètres** :

    | Nom | Rôle | Course | Neutre |
    |---|---|---|---|
    | `CHOR` | principal | quantité, de 0 (hors circuit) au plein : part des voix retardées de 0 à 50 %, profondeur de 0 à ± 4 ms | 0 |
    | `CHOR2` | second | vitesse de la modulation, de 0,1 à 5 Hz, libre (pas de crans, pas de clock) | 0,6 Hz (1024 x ln (0,6 / 0,1) / ln (50) = 469) |

15. **Deux voix autour de 12 ms**, modulées en quadrature ; le canal
    droit décalé de 90 degrés (la largeur de l'Octatrack). Pour la
    sono sommée en mono dans le grave, le chorus ne traite que
    au-dessus de 150 Hz, le grave reste sec. Pas de réinjection, pas
    de réglage au menu. Insert, place de sa case. Poids : 1.

    État de la 10.L (codée le 2026-12-13, v0.31.0, 254 tests verts,
    jamais écoutée). Exemple : scène en B, `CHOR` verrouillé à fond,
    `CHOR2` au neutre : au-dessus de 150 Hz, la boucle est moitié
    sèche, moitié faite de deux voix dont le retard oscille entre 8 et
    16 ms en 1 / 0,6 = 1,7 s ; le kick et le sub ne bougent pas. Fader
    à mi-course : part des voix et profondeur moitié moindres.

    - **Grave sec** : passe-haut de Butterworth à 24 dB par octave sur
      l'entrée des voix (le cadrage ne dit pas la pente). Mesuré à 40,
      60 et 75 Hz, `CHOR` à fond : niveau tenu à 1 dB près. Entre 100
      et 150 Hz, les voix entrent peu à peu.
    - **Voix** : à gauche sur le sinus et le cosinus de la modulation,
      à droite sur le cosinus et moins le sinus (un quart de tour plus
      loin). Mesuré par l'écho d'un coup sec : 600 et 766 échantillons
      à gauche, 766 et 552 à droite, à 0,02 tour.
    - **Vitesse lue en continu** (la valeur lissée de `CHOR2`) ; à
      l'écran, `0.1HZ` à `5.0HZ`. La modulation ne se relance pas au
      départ de la butée A : elle tourne librement.
    - **Vignettes** : écart au point 5 du cadrage (« dents de peigne »),
      posé sans confirmation : `CHOR` montre deux ondes en quadrature
      qui défilent, pour ne pas le confondre avec `FLNG` ; `CHOR2`, une
      onde de 1 à 8 périodes selon la vitesse.
    - Largeur stéréo : la somme mono des aigus n'est pas vérifiée (les
      voix droites et gauches diffèrent, c'est voulu) ; seul le grave
      est garanti sommable.
    - `miss-track-bench` : charge non mesurée.
    - `PROJ 5` : les 7 scènes qui attendaient un chorus (page `BUILD`,
      17, 21, 23, 24, 28, 30, 31) ont reçu `CHOR` à 80 %
      (1024 x 0,8 = 819 : part des voix 0,5 x 0,8 = 40 %, profondeur
      4 x 0,8 = ± 3,2 ms), en fin de gabarit. `CHOR2` verrouillé à
      0,6 Hz (469) dans les scènes 17, 21, 23 et 24 ; hors gabarit,
      donc au neutre, dans les 28, 30 et 31, faute de case. Scènes
      pleines, arbitrées par l'utilisateur le 2026-12-13 : la 30 cède
      la case de `NOISE` (plus de souffle), la 31 celle de `GAIN` (plus
      les 2 dB de plus ; elle attend toujours `NOISE`). Fichier d'avant
      gardé à côté (`project-5.avant-10L.json`). Posé sans écoute.
    - **Première écoute par l'utilisateur (2026-12-13)**, trois scènes :
      la 17 `GATE RISER`, chorus inaudible (cause supposée par
      l'utilisateur : la porte et son `LFO` ; à 160 BPM, une ouverture
      de `1/16` dure 94 / 2 = 47 ms, quand un tour du chorus à 0,6 Hz
      dure 1,7 s : dans une tranche aussi courte, il ne reste qu'un
      doublage fixe à 12 ms), à reprendre ; la 28 `GATE RISER +`,
      très chargée, peut-être voulu, laissée telle quelle ; la 31
      `DRUM RISER +`, « très fun », gardée. Les scènes 21, 23, 24 et 30
      restent à écouter.

Confirmé par l'utilisateur le 2026-12-13 : la liste des 4 types de
`NOISE2` (point 7) et la durée de la montée au menu (point 9).

Découpage et critères de fin :

| Sous-slice | Contenu | Critère de fin |
|---|---|---|
| 10.J | `NOISE`, `NOISE2`, `NOISE TIME`, `NOISE RES`, 2 vignettes | à 0, sortie identique à celle de la v0.28.0 (empreinte du banc) ; 4 types ; pour `UP` et `DOWN`, niveau et coupure mesurés au début, au milieu et à la fin de la montée, 4 durées, relance au départ de la butée A ; un insert placé après traite le souffle, un insert placé avant non ; rien en butée A ; les 16 scènes `+` de `PROJ 5` reçoivent leur case `NOISE` |
| 10.K | `FLNG`, `FLNG2`, `FLNG FBK`, 2 vignettes | à 0, sortie identique ; retard mesuré au début, à la moitié et à la fin du triangle ; 6 durées ; sommation mono sans annulation hors des creux du peigne |
| 10.L | `CHOR`, `CHOR2`, 2 vignettes | à 0, sortie identique ; grave inchangé sous 150 Hz ; vitesse aux deux bouts de la course |

À l'essai : niveau du souffle face à la boucle, lisibilité du flanger
et du chorus sur un mix entier (la raison de l'écart d'origine), charge
mesurée par `miss-track-bench`.

### `GAIN` et vu-mètres (10.I, arbitrée et codée le 2026-12-10, v0.25.0, à essayer)

Exemple : scène 05 en B, case 8 : `GAIN`, verrouillé un peu à droite du
centre. Fader vers B : la boucle, que `KILL` et `GATE` ont amaigrie,
remonte de 4 dB à mesure qu'elle remplace le direct. Dans la fenêtre, la
barre `OUT` passe à l'orange ; le témoin rouge ne s'allume pas.

Arbitré par l'utilisateur : `GAIN` est un paramètre de case (et non un
réglage du menu `FX`), au prix d'une case sur 8.

- **`GAIN`** : 21e entrée de la liste de choix, bipolaire, de - 12 à
  + 12 dB, 0 dB au centre (zone neutre des bipolaires), neutre hors
  gabarit : le centre. Étage de fin de chaîne, place fixe : après la
  reverb, avant le limiteur, qui tient donc toujours le plein niveau
  (monter `GAIN` sur une boucle déjà pleine écrase, il ne fait pas
  écrêter). Verrou, retouche, `LFO` (trémolo) : comme tout paramètre.
- **Vu-mètres**, fenêtre de l'app seulement, sous le bouton `Audio...` :
  `LOOP`, crête de la boucle après ses effets et avant le fader ; `OUT`,
  crête de la sortie. Échelle de - 48 à 0 dB, orange au-dessus de - 3 dB,
  retombée en 0,3 s. Témoin rouge au bout de `OUT`, allumé 2 s quand un
  bloc de sortie dépasse le plein niveau : c'est le cas du milieu du
  fondu, que le limiteur de la boucle ne couvre pas.
- **Choix faits en codant** : crêtes mesurées dans le moteur
  (`Engine::process`, `Status::loopPeak`, `outPeak`, `clips`), portées par
  `host/StatusCell` ; rien sur les écrans de la MK2 ni dans l'hôte du Pi.
  Projets : 21 verrous par scène, relecture d'un fichier d'avant par la
  règle de la 10.D.
- **Tests** : 3 ajoutés (`GAIN` dans `LoopFxTest`, seconds et vu-mètre
  dans `EngineTest`), 4 adaptés (`GATE`, liste à 21 paramètres, neutre et
  texte de `GATE2`), 215 + 3 = 218 verts.
- **Non vérifié** : rien n'a été écouté ni vu à l'écran ; l'hôte du Pi
  n'a pas été recompilé.

### Effets retenus (arbitré par l'utilisateur le 2026-12-09)

Tous les candidats de la veille sont gardés. Les noms courts, les
courses et les crans sont des propositions, à préciser en cadrant
chaque lot.

| Nom | Paramètre 1 | Paramètre 2 | Étage | Coût attendu | Lot |
|---|---|---|---|---|---|
| `GATE` | profondeur : de 0 à la coupure complète entre les coups | division, par crans : 1/4, 1/8, 1/8 ternaire, 1/16 | insert | nul, enveloppe de gain | 1 |
| `DUCK` | profondeur : de combien la boucle s'efface sous le kick du direct | temps de retour, de court (pompe) à long (la boucle reste en retrait) | insert | faible, suivi d'enveloppe sur l'entrée | 1 |
| `DROP` | densité des trous aléatoires, calés sur la double croche | aucun | insert | nul | 1 |
| `COMB` (ajouté le 2026-12-09) | note : hauteur de la résonance, par demi-tons, sur 2 ou 3 octaves | réinjection : de 0 (effet absent) à une résonance longue | insert | nul, ligne à retard de quelques millisecondes | 1 |
| Coupe-bas à l'entrée de `DLY` et de `REV` | réglage du menu `FX`, hors gabarit | | fin de chaîne | nul | 1 |
| `ROLL` | mode de `RTRG`, choisi au menu `FX` (arbitré) : le grain raccourcit tout seul de 1/4 à 1/32 sur la durée réglée à l'encodeur de `RTRG`, par crans de 1, 2 ou 4 mesures | baisse de hauteur à chaque répétition, second paramètre de `RTRG` | lecture | nul | 2 |
| `SCAT` | quantité : part des tranches rejouées ailleurs qu'à leur place | part des tranches jouées à l'envers | lecture | nul | 2 |
| `RISE` | hauteur ajoutée à chaque tour de la réinjection du delay, bipolaire | aucun | fin de chaîne | moyen | 3 |
| `GRAIN` | gel : la lecture s'immobilise en nappe de grains autour du point courant | taille des grains | lecture | moyen | 3 |

- **Lot 1** : noms, rôles et courses arrêtés au § « Lot 1 » plus bas,
  qui fait foi (`GATE2`, `DUCK2`, `COMB2` pour les seconds paramètres ;
  pour `COMB`, la réinjection est le principal, la note le second).
- **`COMB` a sa propre case** : il n'est plus le repli de la reverb à
  l'encodeur 8 (§ Effets sur la boucle, 2026-12-08). Il s'accorde sur
  la tonique de la banque qui arrive.
- **`DUCK` écoute le direct** : il ne sert que si le kick de la banque
  suivante joue déjà sur la DT2 pendant le fondu.
- **`RISE`, ouvert** : avec `DLY` et `FRZ`, le delay aurait
  3 paramètres, au-delà du maximum de 2. Soit `RISE` compte comme un
  effet à part qui exige `DLY` dans le gabarit, soit il prend la case
  de `FRZ` dans la scène. Tranché le 2026-12-13 : second de `DLY`
  (§ « Lot 3 », qui fait foi).

Écartés : tout ce qui passe par une FFT (gel spectral, dégradation de
type codec), cher pour un gain peu lisible sur un mix entier.

### Découpage (lots confirmés le 2026-12-09)

| Sous-slice | Contenu |
|---|---|
| 10.A | Moteur : gabarit dans `engine/Scenes`, verrous ignorés hors gabarit, chaîne d'inserts ordonnée par les cases, union de deux gabarits au fondu. Aucun nouvel effet. Les projets `project-N.json` sans gabarit se relisent avec le gabarit par défaut |
| 10.B | MK2 : geste de changement d'une case, A ou B tenu ; écrans (noms des cases selon le gabarit) |
| 10.C | Poids et quota : mesure de chaque effet par `miss-track-bench`, table des poids, refus d'un gabarit trop lourd. Mesure codée et faite sur le Mac le 2026-12-13 (v0.32.0, § « Poids mesurés ») ; close le même jour sur cette mesure : ni table ni refus, à rouvrir si une cible à petit processeur revient |
| 10.D | Lot 1 : `GATE`, `DUCK`, `DROP`, `COMB`, coupe-bas à l'entrée de `DLY` et de `REV` |
| 10.E | Lot 2 : mode `ROLL` de `RTRG` et sa baisse de hauteur, `SCAT`. Cadrée le 2026-12-10 (§ « Lot 2 », qui fait foi), confirmée et codée, à essayer |
| 10.F | Lot 3 : `RISE`, `GRAIN`. Cadrée et arbitrée le 2026-12-13 (§ « Lot 3 », qui fait foi) ; `RISE` codé (v0.33.0) et `GRAIN` codé (v0.34.0, 268 tests verts), jamais écoutés |
| 10.G | Gabarit par défaut définitif, une fois tous les effets codés. Avancé le 2026-12-10 : `FILT` seul (§ « Révisé à l'essai au clavier »), à revoir si besoin |
| 10.J à 10.L | `NOISE`, `FLNG`, `CHOR` (demande du 2026-12-13) : bruit généré en insert (4 types dont la montée), flanger en triangle, chorus. Cadrées et arbitrées le 2026-12-13 (§ « `NOISE`, `FLNG`, `CHOR` », qui fait foi). 10.J codée le 2026-12-13 (v0.29.0), révisée le soir même après deux essais (`NOISE` = position de la variation, 8 formes, niveau au menu, montée à durée minimum `NOISE TIME`), à réécouter ; 10.K codée le 2026-12-13 (v0.30.0, jamais écoutée) ; 10.L codée le 2026-12-13 (v0.31.0, 254 tests verts, jamais écoutée) |
| 10.I | `GAIN` en fin de chaîne et vu-mètres de la fenêtre (idée de l'utilisateur à l'essai du 2026-12-10). Arbitrée et codée le même jour (§ « `GAIN` et vu-mètres »), à essayer |
| 10.H | `LFO` (retenu le 2026-12-09, question 25) : type de case à 2 paramètres, profondeur et vitesse par divisions de la clock, qui module la case placée juste avant lui ; forme d'onde au menu `FX`. Cadrée, confirmée et codée le 2026-12-10 (§ « `LFO` : moduler la case d'avant », qui fait foi), à essayer |

Critère de fin de 10.A : avec un gabarit dont les cases sont rangées
`LOFI`, `FILT`, `KILL` (l'ordre de la v0.18.0), la sortie est identique
à celle de la v0.18.0, bit à bit, sur les situations du banc.

### Choix faits en codant la 10.A (2026-12-09, à juger à l'essai)

- **Le verrou est rangé par paramètre, le gabarit par case.** Une scène
  garde un verrou par paramètre connu du moteur, et à part ses 8 cases.
  C'est ce qui permet au verrou de survivre à la sortie du gabarit.
- **Ranger un paramètre déjà présent échange les deux cases**
  (`Scenes::assign`). Avec les 8 paramètres actuels, c'est le seul
  moyen de changer l'ordre ; la règle « une seule fois par gabarit »
  est tenue sans refus.
- **Case vide** (`--`) : l'encodeur ne fait rien, le paramètre retiré
  vaut son neutre de ce côté.
- **Paramètre absent des deux gabarits en place** : il ne joue plus, sa
  valeur courante est gardée.
- **Ordre des inserts pendant un fondu entre deux gabarits** : celui
  des cases du côté B, puis les inserts du seul côté A dans l'ordre de
  ses cases. Les inserts hors gabarit sont au neutre, donc hors
  circuit. Changer la scène d'un emplacement pendant que la boucle
  s'entend peut donc changer l'ordre : clic possible, à juger.
- **Encodeur seul** : il tient la case du gabarit montré (côté B) ;
  A ou B tenu, celle de la scène tenue. `Status::cases` porte ce
  gabarit pour les écrans de la 10.B ; `host/StatusCell` ne le
  transporte pas encore.
- **Projet** : clé `cases` ajoutée à `project-N.json`, par nom de
  paramètre, version du format inchangée. Un nom inconnu, un rang hors
  bornes ou un doublon donnent une case vide.
- **Vérification du critère de fin** : empreinte de la sortie de
  `LoopFx` sur 6 s de bruit, tous les effets en mouvement, prise avant
  et après la refonte sur le Mac : identique (`7fa68d87d22a3d37`). Le
  test gardé compare l'ordre `LOFI`, `FILT`, `KILL` donné à la main à
  l'ordre par défaut de `LoopFx`.
- **Tests** : 10 ajoutés (6 dans `ScenesTest`, 2 dans `LoopFxTest`,
  2 dans `EngineTest`), 168 + 10 = 178 verts.
- **Non fait** : geste de la MK2 et écrans (10.B) ; lecture et écriture
  du fichier de projet non exécutées.

### MK2 : changer une case (10.B, cadrée et confirmée le 2026-12-09, codée, v0.20.0, à essayer)

Exemple : scène 05 en B, B tenu. SHIFT enfoncé, encodeur 7 tourné de
deux crans : sur l'écran droit, la case 7 quitte `LOFI`, affiche `--`
puis `FILT`, en vidéo inverse. SHIFT relâché : la case 7 tient `FILT`,
et la case 1, qui le tenait, reçoit `LOFI`. B relâché : les 8 cases
montrent le gabarit de la scène 05, les barres suivent.

Confirmé par l'utilisateur le 2026-12-09 (les 8 points) :

1. **Geste : A ou B tenu + SHIFT tenu + encodeur 1 à 8 tourné.** Il est
   libre aujourd'hui (SHIFT ne change rien aux encodeurs d'effet). Il
   reste dans le geste de préparation arbitré : A ou B tenu, un
   encodeur tourné.
   Révisé le 2026-12-10 à la demande de l'utilisateur (« pas besoin
   de sélectionner un slot A ou B pour pouvoir switcher ») : **SHIFT
   tenu + encodeur suffit.** Sans A ni B, le choix va au gabarit
   montré : celui de la scène en B, celui de la scène en A si B est
   vide, le gabarit courant si les deux sont vides. A ou B tenu, il va
   toujours à la scène de cet emplacement. Conséquence : le point 7 de
   « Arbitré par l'utilisateur le 2026-12-09 » (« aucun autre geste ne
   change un gabarit en jeu ») ne tient plus, SHIFT + encodeur change
   le gabarit d'une scène de la banque en plein jeu. Codé en v0.24.0
   (`Engine::pickSide`), test mis à jour.
2. **Choix par crans, appliqué au relâchement.** L'encodeur fait
   défiler la liste, un cran tous les 64 pas (16 crans par tour) :
   `--`, puis tous les paramètres du moteur dans leur ordre. Tant que
   SHIFT est tenu, rien ne change dans la scène : la case montre le
   candidat en vidéo inverse. Au relâchement de SHIFT, ou de A ou B, le
   candidat est rangé d'un seul coup. Raison : avec l'échange des deux
   cases de la 10.A, ranger à chaque cran mélangerait les autres cases
   au passage.
3. **Un seul choix en cours** : tourner un autre encodeur sous SHIFT
   abandonne le candidat de la première case et en ouvre un pour la
   seconde.
4. **Emplacement vide** : le geste ne fait rien, comme pour un verrou.
   Révisé le 2026-12-10 à la demande de l'utilisateur (« ça doit aussi
   marcher sans scène sélectionnée ») : quand les deux emplacements
   sont vides, le geste règle un **gabarit courant**, hors scène, celui
   par défaut au lancement. Il vaut pour les deux côtés et l'encodeur
   seul tient ses cases. Une scène posée le masque (c'est son gabarit
   qui est montré) ; les deux emplacements de nouveau vides, il
   revient. Choix faits en codant, v0.24.0 : un emplacement vide face
   à une scène reste sans effet ; le reset général (ERASE + appui de
   l'encodeur maître) et le chargement d'un projet remettent le
   gabarit courant par défaut ; il n'est pas sauvé dans le projet ;
   2 tests ajoutés (`ScenesTest`, `EngineTest`).
5. **Écrans** (MK2 et boîte) : chaque case montre le nom du paramètre
   de son gabarit, celui de la scène tenue, sinon celui du côté B. Case
   vide : `--`, sans barre. `host/StatusCell` transporte le gabarit et
   le candidat.
6. **`CLEAR` d'une scène au menu `SCENE`** : il retire les verrous et
   remet aussi le gabarit par défaut. La scène redevient vierge.
7. **Scène « utilisée »** (diodes des pads, marque au menu) : elle
   porte au moins un verrou, ou un gabarit différent du gabarit par
   défaut.
8. **Pas de refus pour le poids** avant la 10.C.

Critère de fin de 10.B :

- **Tests** : défilement par crans et butées de la liste ; rien n'est
  écrit avant le relâchement ; échange des deux cases ; abandon par un
  autre encodeur ; emplacement vide ; `CLEAR` remet le gabarit par
  défaut ; écrans : noms selon le gabarit, case vide, candidat en vidéo
  inverse.
- **À l'essai** : préparer une scène dont `LOFI` passe avant `FILT`,
  l'entendre au fader ; sauver le projet, relancer l'app, retrouver le
  gabarit (première exécution de la lecture et de l'écriture des
  gabarits).

Choix faits en codant la 10.B (2026-12-09, à juger à l'essai) :

- **Départ du défilement** : le candidat part du paramètre que la case
  tient. Un cran à droite donne le suivant de la liste, un cran à
  gauche le précédent ; `--` est la butée basse.
- **Pas poussés contre une butée** : ils ne s'accumulent pas, le
  premier cran du retour part de la butée (défaut trouvé par un test).
- **A ou B changé pendant un choix** (l'autre bouton enfoncé) : le
  candidat est rangé dans la scène qui était tenue.
- **Écran pendant un choix** : la case montre le nom du candidat en
  vidéo inverse, sans barre ; les 7 autres cases ne bougent pas.
- **SHIFT tenu sans A ni B** : les encodeurs d'effet se comportent
  comme sans SHIFT, rien ne change.
- **Par `mr-brain trackz`** (repli sans HID direct) : le geste suppose
  que mr-brain laisse passer SHIFT et les encodeurs ensemble, non
  vérifié ; le chemin HID direct de la 7.C les envoie tels quels.
- **Code** : `Engine::turnPick` et `commitPick`, `Status::pickCase` et
  `pickParam`, dessin dans `engine/Screen` et `engine/Mk2Screens`.
- **Tests** : 8 ajoutés (3 dans `EngineTest`, 1 dans `ScenesTest`,
  2 dans `Mk2ScreensTest`, 1 dans `ScreenTest`, 1 dans
  `StatusCellTest`), 178 + 8 = 186 verts.

### Lot 1 : `GATE`, `DUCK`, `DROP`, `COMB`, coupe-bas (10.D, cadrée le 2026-12-10, codée, v0.21.0, à essayer)

Exemple : scène 05 en B, B tenu. Case 7 : `GATE` à la place de `LOFI`.
Case 3 : `COMB` à la place de `FRZ`, verrouillé aux deux tiers. Fader
vers B : la boucle se hache en croches et sonne sur un fa, la tonique
de la banque qui arrive. `GATE2` et `COMB2` ne sont pas dans le
gabarit : ils valent leur neutre, la croche et le fa.

Arbitré par l'utilisateur le 2026-12-10 : le second paramètre d'un
effet porte le nom de l'effet suivi de 2 (`GATE2`, `DUCK2`, `COMB2`) ;
fa 2 par défaut pour la note du comb ; motif de `DROP` qui se répète,
retiré à chaque chargement de scène et à chaque retouche. Les autres
points, proposés le même jour, n'ont pas reçu d'objection.

1. **Un paramètre = une entrée de la liste, y compris le second d'un
   effet.** La liste de choix de la 10.B passe de 8 à 15 entrées
   (8 + 7), dans cet ordre après les 8 actuelles :

   | Nom | Effet | Rôle | Course | Neutre (valeur hors gabarit) |
   |---|---|---|---|---|
   | `GATE` | hachoir | principal | profondeur, de 0 (hors circuit) à la coupure complète | 0 |
   | `GATE2` | hachoir | second | division, 4 crans : 1/4, 1/8, 1/8 ternaire, 1/16 | 1/8 |
   | `DUCK` | effacement sous le direct | principal | profondeur, de 0 (hors circuit) à - 24 dB | 0 |
   | `DUCK2` | effacement sous le direct | second | temps de retour, de 60 ms à 600 ms | 150 ms |
   | `DROP` | trous | principal, seul | part des doubles croches coupées, de 0 (hors circuit) à 90 % | 0 |
   | `COMB` | comb | principal | réinjection, de 0 (hors circuit) à 0,97 | 0 |
   | `COMB2` | comb | second | hauteur par demi-tons, 37 crans, de do 2 (65,4 Hz) à do 5 (523 Hz) | fa 2 (87,3 Hz) |

2. **Le principal met l'effet en circuit, le second le règle.** Un
   second sans son principal dans le gabarit ne s'entend pas ; il n'est
   pas refusé. Un principal sans son second joue avec le neutre du
   second (colonne de droite). Le neutre n'est donc plus toujours 0 ou
   le centre : une table des neutres par paramètre.
3. **Place dans la chaîne = case du principal**, où que soit le second.
   C'est une précision du point 6 arbitré (« à la position du premier
   des deux ») : plus simple à lire sur l'écran, la case qui porte le
   nom de l'effet donne sa place.
4. **`GATE` et `DROP` sont calés sur la clock de la DT2**, pas sur la
   lecture de la boucle : `SPD` ou `RTRG` ne les décalent pas, ils
   tombent sur les temps de la banque qui arrive. Sans tempo connu, ils
   sont hors circuit.
   - `GATE` : ouvert sur la première moitié de la division, fermé sur
     la seconde, avec un fondu de 5 ms à chaque bord contre les clics.
     La profondeur règle le niveau de la moitié fermée, de plein à
     zéro.
   - `DROP` : un motif d'une mesure, 16 tirages, un par double croche,
     qui se répète de mesure en mesure. Monter le paramètre ajoute des
     trous sans déplacer ceux déjà là. Le motif est retiré à chaque
     scène chargée dans un emplacement, à chaque retouche de `DROP`
     (verrou ou valeur courante) et au chargement d'un projet. Même
     fondu de 5 ms.
5. **`DUCK` écoute le direct avant le fader**, filtré en passe-bas à
   120 Hz pour ne réagir qu'au kick. Attaque de 2 ms. Effacement complet
   (la profondeur réglée) quand le grave du direct atteint - 12 dBFS en
   crête ; ce seuil est fixe, à régler à l'oreille.
6. **`COMB`** : la boucle sèche reste, la résonance s'y ajoute, niveau
   compensé pour que le volume bouge peu ; le limiteur de fin de chaîne
   tient le reste. Un passe-bas fixe dans la réinjection adoucit la
   résonance. Tourner `COMB2` fait glisser la hauteur d'un demi-ton au
   suivant, sans clic.
7. **Écrans** : les cases `GATE2` et `COMB2` montrent leur valeur en
   texte à la place de la barre (`1/8`, `1/8T`, `F2`, `A#2`). `DUCK2`
   garde une barre.
8. **Coupe-bas à l'entrée de `DLY` et de `REV`** : un seul réglage au
   menu `FX`, `FX LOCUT` : `OFF`, 100 Hz, 200 Hz, 400 Hz, pente de
   12 dB par octave. `OFF` par défaut, donc rien ne change sans y
   toucher. Il agit aussi sur ce que `FRZ` gèle.
9. **Fondu entre deux gabarits** : inchangé (10.A). Un paramètre à
   crans présent des deux côtés avec deux valeurs passe par les crans
   intermédiaires pendant le fondu, comme `RTRG` aujourd'hui : `COMB2`
   monte ou descend par demi-tons sous le fader.
10. **Projets** : une scène porte 15 verrous au lieu de 8. Un fichier
    `project-N.json` d'avant, à 8 verrous par scène, doit se relire
    (aujourd'hui une liste d'une autre longueur fait refuser le
    fichier) : les 7 nouveaux paramètres sont alors sans verrou.
    Version du format inchangée.
11. **Poids** : les quatre effets sont attendus à coût nul ou faible ;
    ils seront mesurés en 10.C, pas de refus avant.

Critère de fin de 10.D :

- **Tests** : les 7 nouveaux paramètres au neutre, la sortie est
  identique à celle de la v0.20.0, échantillon par échantillon ;
  `GATE` : niveau de la moitié fermée selon la profondeur, 4 divisions,
  hors circuit sans tempo ; `DROP` : part de trous mesurée sur
  1024 doubles croches, motif répété et retiré, trous gardés quand le
  paramètre monte ; `DUCK` :
  la boucle baisse sous un kick du direct et remonte dans le temps
  réglé, rien ne bouge sous un direct sans grave ; `COMB` : crête du
  spectre à la note réglée, pour 3 notes ; coupe-bas : `OFF` identique à
  avant ; relecture d'un projet à 8 verrous.
- **À l'essai** : les quatre effets au fader, seuil de `DUCK`, niveau
  de `COMB`, lisibilité des cases `GATE2` et `COMB2`.

Choix faits en codant la 10.D (2026-12-10, à juger à l'essai) :

- **`GATE` et `DROP`** : la position de la clock est donnée au début de
  chaque bloc audio (`LoopFx::setTick`), elle avance seule entre deux.
  Clock arrêtée mais tempo connu, ils continuent sur leur lancée. Bords
  lissés par une constante de temps de 1,5 ms (fermé en 5 ms environ).
- **`DROP`** : tirage par un générateur à graine fixe, donc le premier
  motif est le même à chaque lancement de l'app. Tourner l'encodeur de
  `DROP` retire le motif à chaque message reçu : les trous bougent
  pendant qu'on tourne.
- **`DUCK`** : le temps de retour est compté à 95 % (constante de
  temps = temps / 3). Le direct écouté est la somme mono des deux
  canaux.
- **`COMB`** : réinjection = 0,97 x racine de la course, pour que
  l'effet s'entende dès le début. Niveau de sortie multiplié par
  racine de (1 - réinjection au carré) : à fond, la boucle sèche est à
  - 12 dB sous la résonance, elle ne « reste » donc qu'en partie. Le
  retard du passe-bas de la réinjection (5 kHz) est retiré de la
  longueur de la ligne, sinon les notes hautes sonnent basses.
- **Coupe-bas** : la reverb reçoit le retour du delay, déjà filtré,
  qui est donc filtré deux fois.
- **Écran de la MK2** : la boucle de dessin parcourait les paramètres
  et non les cases ; avec 15 paramètres elle sortait des 8 cases.
  Corrigé.
- **Critère « identique à la v0.20.0 »** : empreinte de la sortie de
  `LoopFx` reprise sur le banc de la 10.A, inchangée
  (`7fa68d87d22a3d37`) ; test gardé : les 7 paramètres au neutre, tempo
  connu, la boucle sort intacte.
- **Tests** : 9 ajoutés (7 dans `LoopFxTest`, 1 dans `ScenesTest`,
  1 dans `ScreenTest`), 6 mis à jour (liste à 15 paramètres, neutres,
  menu à 5 réglages), 186 + 9 = 195 verts.
- **Non vérifié** : rien n'a été écouté ; la relecture d'un projet à
  8 verrous est codée dans `app/ProjectStore`, qui n'a pas de test et
  n'a jamais été exécuté ; l'hôte du Pi (`pi/`) n'a pas été recompilé.

### `LFO` : moduler la case d'avant (10.H, cadrée et confirmée le 2026-12-10, codée, v0.22.0, à essayer)

Exemple : scène 05 en B, B tenu. Case 1 : `FILT`, sans verrou. Case 2 :
`LFO` à la place de `DLY`, verrouillé aux trois quarts. Case 3 : `LFO2`
à la place de `FRZ`, verrouillé sur `2B`. Scène 04 en A, gabarit par
défaut. Fader en butée A : le filtre ne bouge pas. Fader vers B : le
filtre se met à balayer autour de sa valeur, un aller-retour toutes les
2 mesures, de plus en plus large ; en butée B il balaie la moitié de sa
course de chaque côté. La case 2 tournée sous le centre : le balayage
part dans l'autre sens.

Ce qui est déjà arrêté (découpage du 2026-12-09, question 25) : un type
de case à 2 paramètres, profondeur et vitesse par divisions de la
clock, qui module la case placée juste avant lui ; forme d'onde au menu
`FX`. Les 14 points ci-dessous, proposés le 2026-12-10, ont été
confirmés en bloc par l'utilisateur le même jour.

1. **Deux entrées de plus dans la liste de choix**, qui passe de 15 à
   17 (15 + 2), à la suite de `COMB2` :

   | Nom | Rôle | Course | Neutre (valeur hors gabarit) |
   |---|---|---|---|
   | `LFO` | principal | profondeur, bipolaire comme `FILT` et `SPD` : centre = hors circuit, à droite la forme telle quelle, à gauche la forme inversée ; à fond, ± la moitié de la course de la cible | centre |
   | `LFO2` | second | vitesse, 8 crans : une période toutes les 8, 4, 2, 1 mesures, puis 1/2, 1/4, 1/8, 1/16 de mesure | 1 mesure |

   Le nom du second suit la règle du lot 1 (nom de l'effet suivi de 2).
2. **Cible = le paramètre de la case placée juste avant celle de
   `LFO`**, où que soit `LFO2`. Tous les paramètres se modulent, y
   compris un second (`COMB2` : la note du comb monte et descend par
   demi-tons ; `GATE2` : la division change) et ceux de la lecture ou
   de la fin de chaîne (`SPD`, `RTRG`, `DLY`, `REV`). Hors circuit,
   sans refus : `LFO` en case 1 (pas de retour à la case 8), case
   d'avant vide, case d'avant tenue par `LFO2`.
3. **Un seul `LFO` par gabarit**, par la règle « un effet une seule
   fois ». Déplacer `LFO` ou sa cible par l'échange de deux cases
   (10.A) change la cible : rien de particulier à coder.
4. **Chaque côté a son `LFO`, appliqué avant le fader.** La modulation
   d'un côté s'ajoute à la valeur de la cible de ce côté (son verrou,
   ou la valeur courante), bornée à la course ; le fader interpole
   ensuite les deux côtés comme aujourd'hui (`Scenes::blend`). La
   profondeur et la vitesse se lisent par côté (verrou, sinon valeur
   courante), elles ne s'interpolent pas. Conséquences :
   - `LFO` dans le seul gabarit de B : rien en butée A, la modulation
     entre avec le fader (l'exemple) ;
   - `LFO` des deux côtés avec deux cibles ou deux vitesses : chaque
     modulation suit son côté du fader, la vitesse ne passe pas par les
     crans intermédiaires pendant le fondu (au contraire de `COMB2`,
     point 9 du lot 1) ;
   - emplacement vide : il prend le gabarit de l'autre côté et les
     valeurs courantes, règle de la 4.A inchangée.
5. **Modulation centrée sur la valeur de la cible, bornée à la
   course.** Une cible posée à 0 (`GATE`, `DLY`...) n'entend donc que
   la moitié haute de la forme : pour la moduler en entier, verrouiller
   la cible vers le milieu. Sur un bipolaire au centre (`FILT`, `SPD`),
   la modulation traverse la zone neutre : passe-bas d'un côté,
   passe-haut de l'autre.
6. **Calé sur la clock de la DT2**, comme `GATE` et `DROP` (point 4 du
   lot 1) : la phase se lit sur la position de la clock, comptée depuis
   le Start, donc une période de 8 mesures recommence toutes les
   8 mesures du pattern (8 x 96 = 768 tics) et les deux côtés restent
   en phase. Sans tempo connu : hors circuit. Clock arrêtée, tempo
   connu : il continue sur sa lancée.
7. **Forme d'onde au menu `FX`**, réglage `LFO WAVE`, une seule pour
   toute la boîte : `TRI` (par défaut), `SAW` (rampe qui descend ; elle
   monte en profondeur négative), `SQR`, `RND` (une valeur tirée par
   période, tenue). Le menu `FX` passe de 5 à 6 réglages.
8. **Calcul une fois par bloc audio**, dans le moteur
   (`Engine::refreshParams`, appelé à chaque bloc dès qu'un `LFO` est
   en circuit), pas dans `LoopFx`. Le lissage des cibles de `LoopFx`
   (15 ms) adoucit les marches et les fronts de `SQR`, `SAW` et `RND`.
   Aux vitesses rapides sur de gros blocs (1/16 de mesure à 170 BPM =
   60 / 170 x 4 / 16 = 88 ms, soit 8 blocs de 512 à 48 kHz), la forme
   est grossière : à juger à l'essai, le bloc se découpera si besoin.
9. **`LFO` et `LFO2` sont des paramètres comme les autres** pour les
   gestes : verrou A ou B tenu, retouche passagère à l'encodeur seul,
   ERASE tenu pour le neutre. Ils n'ont pas de place dans la chaîne
   (étage à part, ni lecture, ni insert, ni fin de chaîne).
10. **Écrans** : la case `LFO2` montre sa valeur en texte (`8B`, `4B`,
    `2B`, `1B`, `1/2`, `1/4`, `1/8`, `1/16`). La case `LFO` garde une
    barre bipolaire. La barre de la cible suit la valeur jouée, donc
    elle bouge avec la modulation : c'est elle qui montre quelle case
    est modulée.
11. **Premier verrou sur la cible** : il part de la valeur jouée sans
    la modulation (aujourd'hui il part de ce qu'on entend), sinon le
    verrou dépendrait de l'instant du geste.
12. **Poids** : nul, le `LFO` ne compte pas dans le quota de la 10.C.
13. **Projets** : une scène porte 17 verrous au lieu de 15, le menu
    6 réglages au lieu de 5. Un fichier d'avant se relit par la règle
    de la 10.D (ce qui manque prend son neutre ou sa valeur par
    défaut). Version du format inchangée.
14. **Prix** : 2 cases sur 8 pour un `LFO` réglé en entier, 1 seule si
    la vitesse d'une mesure suffit (`LFO` sans `LFO2`).

Critère de fin de 10.H :

- **Tests** : `LFO` au centre, sortie identique à celle de la v0.21.0
  (empreinte du banc) ; valeur de chaque forme à 4 points de la
  période, et inversée en profondeur négative ; 8 vitesses, période
  mesurée en tics ; cible = case d'avant, y compris après un échange de
  cases ; hors circuit en case 1, derrière une case vide, derrière
  `LFO2`, sans tempo ; `LFO` du seul côté B : rien en butée A, moitié à
  mi-course, plein en butée B ; deux côtés à deux cibles ; bornes de la
  course ; premier verrou sur la cible sans la modulation ; texte de la
  case `LFO2` ; menu à 6 réglages ; relecture d'un projet à
  15 verrous.
- **À l'essai** : l'exemple du haut au fader ; `LFO` sur `COMB2` et sur
  `GATE` ; les quatre formes ; lisibilité de la barre de la cible ;
  marches aux vitesses rapides.

Choix faits en codant la 10.H (2026-12-10, à juger à l'essai) :

- **Formes** (`param::lfoShape`) : `TRI` part de 0 sur la barre et
  monte ; `SAW` part de + 1 et descend ; `SQR` vaut + 1 sur la première
  moitié de la période, - 1 sur la seconde ; `RND` tire sa valeur du
  rang de la période dans le pattern, donc la même suite revient après
  chaque Start.
- **Position lue au début du bloc**, celle que reçoivent déjà `GATE` et
  `DROP` (`Engine::blockTick`). Les deux côtés lisent la même.
- **Le moteur ne recalcule les valeurs à chaque bloc que si un `LFO` a
  une cible et une profondeur non nulle** d'un côté au moins
  (`Engine::lfoOn`) ; sinon rien ne change par rapport à la v0.21.0.
- **Bornage** : la valeur d'un côté plus sa modulation est bornée à la
  course avant le fader (`Scenes::blend`). La forme s'écrête donc contre
  la butée, elle ne se replie pas.
- **Barre de `LFO`** : elle montre la profondeur interpolée par le
  fader, comme un paramètre ordinaire, alors que le moteur lit la
  profondeur par côté.
- **Premier verrou** : le moteur garde à part les valeurs jouées sans
  la modulation (`Engine::steadyRaw`).
- **`LFO2` sans `LFO`** dans le gabarit : sans effet, non refusé (règle
  du lot 1).
- **Tests** : 8 ajoutés (5 dans `EngineTest`, 3 dans `ScenesTest`),
  3 mis à jour (liste à 17 paramètres, menu à 6 réglages, texte de
  `LFO2`), 195 + 8 = 203 verts.
- **Non vérifié** : rien n'a été écouté ; pas de test « cible = `COMB2`
  ou `GATE2` » au niveau du son ; la relecture d'un projet à 15 verrous
  repose sur `app/ProjectStore`, sans test et jamais exécuté ; l'hôte
  du Pi (`pi/`) n'a pas été recompilé ; l'empreinte du banc de la 10.A
  n'a pas été reprise à la main, les tests de `LoopFx`, qui n'a pas
  changé, passent.

### Lot 2 : mode `ROLL` de `RTRG`, `RTRG2`, `SCAT` (10.E, cadrée et confirmée le 2026-12-10, codée, v0.23.0, à essayer)

Exemple : boucle de 2 mesures, menu `FX`, `RTRG MODE` sur `ROLL`. Scène
05 en B, `RTRG` verrouillé sur `4B`, `RTRG2` (à la place de `FRZ`)
verrouillé à mi-course. Fader vers B au début d'un cycle de 4 mesures :
une mesure telle quelle, puis chaque noire jouée 2 fois, puis 4 fois,
puis 8 fois, chaque répétition un peu plus grave que la précédente. À
la barre suivante, le cycle repart.

Ce qui est déjà arrêté (tableau « Effets retenus » du 2026-12-09) :
`ROLL` est un mode de `RTRG` choisi au menu `FX`, le grain raccourcit
tout seul de 1/4 à 1/32 sur 1, 2 ou 4 mesures ; la baisse de hauteur à
chaque répétition est le second paramètre de `RTRG` ; `SCAT` déplace
des tranches, son second paramètre en joue une part à l'envers ; les
trois sont à l'étage de lecture, à coût nul. Les 13 points ci-dessous,
proposés le 2026-12-10, ont été confirmés en bloc par l'utilisateur le
même jour.

1. **Trois entrées de plus dans la liste de choix**, qui passe de 17 à
   20 (17 + 3), à la suite de `LFO2` :

   | Nom | Effet | Rôle | Course | Neutre (valeur hors gabarit) |
   |---|---|---|---|---|
   | `RTRG2` | retrig | second | baisse de hauteur sur une division : de 0 à 2 octaves entre la première répétition et la dernière | 0 |
   | `SCAT` | mélange | principal | part des doubles croches rejouées ailleurs qu'à leur place, de 0 (hors circuit) à 100 % | 0 |
   | `SCAT2` | mélange | second | part des doubles croches déplacées qui sont lues à l'envers, de 0 à 100 % | 0 |

2. **Menu `FX`, réglage `RTRG MODE`** : `STEP` (par défaut, le retrig
   de la 3.C, rien ne change) ou `ROLL`. Le menu passe de 6 à
   7 réglages. Un seul mode pour toute la boîte.
3. **`RTRG` en mode `ROLL`** : à 0, hors circuit ; puis 3 crans égaux
   sur la course, la durée du cycle : 4 mesures, 2 mesures, 1 mesure
   (le plus serré à droite). Le cycle a 4 quarts de même durée ; à
   chaque noire, le début de la noire est répété 1 fois (lecture telle
   quelle) dans le premier quart, 2 fois dans le deuxième, 4 fois dans
   le troisième, 8 fois dans le dernier : grains de 1/4, 1/8, 1/16 puis
   1/32 de mesure. Cycle de 1 mesure : 1 noire par étage, soit
   1 + 2 + 4 + 8 = 15 grains.
4. **Cycle calé sur la clock**, comme le `LFO` (point 6 de la 10.H) :
   sa position se lit sur la clock comptée depuis le Start, il finit
   donc toujours sur une barre de mesure du pattern, et il recommence
   aussitôt. Mis en circuit au milieu d'un cycle, il le rejoint à
   l'étage en cours. Changer de cran en cours de cycle : même règle.
5. **`RTRG DIV` ne sert pas en mode `ROLL`** (la division est la
   noire) ; il garde sa valeur pour le retour à `STEP`.
6. **`RTRG2`, dans les deux modes** : dans chaque division, la
   première répétition est lue à la hauteur d'origine, la dernière à la
   baisse réglée, les répétitions intermédiaires s'étagent en parts
   égales en demi-tons. Avec 2 répétitions et `RTRG2` à fond : la
   seconde 2 octaves dessous ; avec 8 : 24 / 7 = 3,4 demi-tons de moins
   à chaque répétition. La baisse est une lecture ralentie du grain, qui
   garde sa durée sur la clock ; elle se multiplie avec `SPD`. Hauteur
   remise à l'origine à chaque division. Baisse seule, comme arbitré ;
   une montée (course bipolaire) lirait le grain plus vite que sa
   durée, à combler et à filtrer : écartée ici.
7. **`SCAT` : un motif d'une mesure, 16 tirages**, un par double
   croche, qui se répète de mesure en mesure, comme `DROP` (point 4 du
   lot 1). Pour chaque double croche, le tirage dit si elle est
   déplacée, d'où elle est prise et si elle est à l'envers.
   - Source : une autre double croche de la même mesure de la boucle
     (une boucle de 4 mesures garde donc ses 4 mesures distinctes).
   - Monter `SCAT` ajoute des doubles croches déplacées sans toucher à
     celles qui le sont déjà ; monter `SCAT2` en retourne de plus, sans
     changer les sources.
   - Le motif est retiré aux mêmes moments que celui de `DROP` : scène
     chargée dans un emplacement, retouche de `SCAT` (verrou ou valeur
     courante), projet chargé. Retoucher `SCAT2` ne le retire pas.
8. **`SCAT2` ne retourne que des tranches déplacées** : avec `SCAT`
   à 0 rien ne s'entend, par la règle du lot 1 (le principal met
   l'effet en circuit).
9. **Ordre dans l'étage de lecture**, fixe : `SCAT` choisit la tranche
   qui part, `RTRG` répète le début de ce qu'il reçoit, `SPD` règle la
   vitesse de lecture. Avec `SPD` hors du centre (bande libre), une
   tranche déplacée repart sur son instant et se lit à la vitesse de
   `SPD`, comme un grain de `RTRG` aujourd'hui ; à vérifier en codant
   dans `engine/SlicePlayer`.
10. **Écrans** : en mode `ROLL`, la case `RTRG` montre la durée du
    cycle en texte (`4B`, `2B`, `1B`), et sa barre vide à 0. `RTRG2`,
    `SCAT` et `SCAT2` gardent une barre.
11. **Fondu et `LFO`** : inchangés. En mode `ROLL`, un `RTRG` qui va de
    0 à `1B` sous le fader passe par `4B` et `2B`, comme tout paramètre
    à crans. Un `LFO` sur `SCAT` fait respirer le mélange sans retirer
    le motif.
12. **Projets** : 20 verrous par scène, 7 réglages `FX` ; un fichier
    d'avant se relit par la règle de la 10.D. Version du format
    inchangée.
13. **Poids** : nul pour les trois, à mesurer en 10.C.

Critère de fin de 10.E :

- **Tests** : `RTRG MODE` sur `STEP`, `RTRG2` et `SCAT` au neutre,
  sortie du lecteur identique à celle de la v0.22.0 ; `ROLL` : suite
  des grains sur un cycle de 1 mesure (1, 2, 4, 8 répétitions par
  noire), 3 durées de cycle, cycle rejoint en cours, hors circuit à 0 ;
  `RTRG2` : vitesse de lecture de chaque répétition pour 2, 4 et
  8 répétitions, retour à l'origine à la division suivante ; `SCAT` :
  part de tranches déplacées mesurée sur 1024 doubles croches, source
  dans la même mesure, motif répété et retiré, déplacements gardés
  quand le paramètre monte ; `SCAT2` : part à l'envers, lecture du
  dernier échantillon de la tranche vers le premier, rien avec `SCAT`
  à 0 ; texte de la case `RTRG` en mode `ROLL` ; menu à 7 réglages.
- **À l'essai** : l'exemple du haut ; un cycle de 1 mesure avant un
  drop ; `RTRG2` sur un retrig en `STEP` ; `SCAT` seul, puis avec
  `SCAT2` ; `SCAT` et `RTRG` ensemble.

Choix faits en codant la 10.E (2026-12-10, à juger à l'essai) :

- **`ROLL`** : c'est le retrig de la 3.C avec une division fixe, la
  noire, et un nombre de répétitions lu sur la position de la noire
  dans le cycle (`SlicePlayer::eventAt`). Dans le premier quart du
  cycle le lecteur ne répète rien : la lecture reste continue,
  échantillon pour échantillon.
- **`RTRG2`** : la répétition de rang k sur n est lue à la vitesse
  2 puissance (- 2 x valeur x k / (n - 1)). Le grain garde sa durée et
  lit donc moins de matière ; lecture interpolée entre deux
  échantillons, comme `SPD`.
- **`SCAT`** : motif tiré par `SlicePlayer::drawScatter` (graine fixe,
  même premier motif à chaque lancement), gardé par le moteur et donné
  aux deux voix. Source : un écart de 1 à 15 rangs dans la mesure,
  jamais la double croche elle-même. À 100 %, toutes les doubles
  croches sont déplacées.
- **`SCAT` et `RTRG` ensemble** : le grain répété est le début de la
  double croche source. Division de la triple croche : le décalage
  dans la double croche est gardé.
- **`SCAT2`** : la tranche part de son dernier échantillon et se lit
  vers le premier. À un tempo plus lent que la capture, le comblement
  de fin de tranche repart alors à l'endroit.
- **`SCAT` et `SPD` hors du centre** (point 9) : codé comme proposé,
  une tranche déplacée repart sur son instant à la vitesse de `SPD` ;
  les tranches en place restent en bande libre. Sans test.
- **Écran** : en mode `ROLL`, `RTRG` à 0 garde sa barre, vide.
- **Retouche de `SCAT`** : le motif est retiré à chaque message de
  l'encodeur, comme `DROP` : les tranches bougent pendant qu'on tourne.
- **Critère « identique à la v0.22.0 »** : les tests du lecteur
  d'avant, inchangés, passent (lecture continue, `SPD`, `RTRG`) ; pas
  d'empreinte reprise à la main.
- **Tests** : 8 ajoutés (6 dans `SlicePlayerTest`, 2 dans
  `EngineTest`), 3 mis à jour (liste à 20 paramètres, menu à
  7 réglages, texte de `RTRG`), 203 + 8 = 211 verts.
- **Non vérifié** : rien n'a été écouté ; `RTRG2` et `SCAT2` à un autre
  tempo que celui de la capture ; `RTRG2` en mode `ROLL` ; un `LFO` sur
  `SCAT` ; la relecture d'un projet à 17 verrous (`app/ProjectStore`,
  sans test, jamais exécuté) ; l'hôte du Pi (`pi/`) n'a pas été
  recompilé.

## Slice 11 : vignettes d'effet sur les écrans de la MK2 (cadrée, confirmée et codée le 2026-12-10, v0.27.0, validée dans la fenêtre du Mac, à essayer sur la MK2)

Exemple : scène 03 en B, gabarit `FILT`, `GATE`, `GATE2`, `DROP`, `LFO`,
`LFO2`, `DLY`, `REV`. Sur les écrans de la MK2, au-dessus de chaque
encodeur, un dessin et son nom dessous. Encodeur 2 tourné : dans la case
`GATE`, la trame entre les blocs descend. Encodeur 3 : les blocs se
resserrent et `1/8T` s'écrit à droite du nom ; la case `GATE2`, à côté,
a son propre dessin, un trait par ouverture de la porte, qui se resserre
aussi. Dans `DROP`, les cases vides sont les doubles
croches réellement coupées, et la case creusée avance avec la clock de la
DT2. La fenêtre du Mac montre les deux mêmes écrans, agrandis.

Origine : question 26 (idée de l'utilisateur du 2026-12-10).

### Arbitré par l'utilisateur le 2026-12-10

Trois maquettes montrées dans le navigateur le même jour, dans cet ordre.

1. Vignettes lissées dans la fenêtre du Mac, une rangée de 8, tous les
   principaux d'un coup : acceptées, codées (`app/FxIcons`), essayées.
   Retours de l'essai : le nom sous le dessin, comme sur la DT2 ; l'écran
   de la boîte agrandi fait doublon ; les vouloir sur la MK2, en pixels.
2. **Retenu** : les dessins sont écrits une fois, en pixels, dans le
   moteur, pour les écrans de la MK2 ; la fenêtre du Mac affiche ces deux
   écrans agrandis, à la place de l'écran de la boîte. Un seul affichage,
   le même sur le Mac et sur la machine. Les vignettes lissées de la
   fenêtre sont retirées.
3. Maquette en pixels à la taille de la MK2 : acceptée telle quelle.

### Règles

- **Case** de 64 px par encodeur, sous le bandeau du haut : la vignette de
  58 x 28 (lignes 18 à 45), les repères des verrous (A lignes 47 et 48, B
  lignes 50 et 51, 2 px de large, à la place de leur valeur sur la largeur
  de la vignette), le nom en petite police (5 x 7, ligne 54), et à sa
  droite une valeur en clair quand elle parle plus que le dessin.
- La case montre le paramètre du gabarit affiché (`Status::cases`). Case
  vide : `--`. Pendant le choix d'une case (A ou B tenu + SHIFT +
  encodeur) : le candidat en gros et en vidéo inverse, sans vignette,
  comme avant.
- Un **second** (`GATE2`, `DUCK2`, `COMB2`, `LFO2`, `RTRG2`, `SCAT2`) a
  son propre dessin, celui de ce qu'il règle, et sa valeur change aussi
  le dessin de son principal (demande de l'utilisateur à l'essai du
  2026-12-10 ; la première version répétait le dessin du principal). La
  valeur en clair s'écrit dans les deux cases.
- Les valeurs dessinées sont les valeurs jouées (`Status::params`, après
  les scènes, le fader et le `LFO`) : une cible de `LFO` bouge à l'écran.
- **A ou B tenu** : une case sans verrou dans cette scène ne garde que son
  nom ; une case verrouillée montre sa vignette avec les valeurs
  verrouillées de la scène (les autres paramètres du dessin restent aux
  valeurs jouées), sans repères.
- **Un bit par pixel** : tracé en pointillé ou cadre vide au neutre ;
  colonne inversée pour le curseur de la clock ; cadre vide pour un trou,
  une répétition ou une tranche à l'envers. Sans tempo, pas de curseur.
- Il n'y a plus de barre de valeur : la valeur se lit dans le dessin.
- Les vignettes ne renvoient rien au moteur : elles lisent `Status`.

### Les 21 dessins

| Paramètre | Dessin | Second, réglages du menu |
|---|---|---|
| `FILT` | courbe de réponse : passe-bas qui descend à gauche du centre, passe-haut qui monte à droite, trait pointillé au neutre | bosse à la coupure selon `FILT RES` |
| `KILL` | un filtre, à la demande de l'utilisateur (essai du 2026-12-10) : coupe-bas raide, sans bosse, plein sous la courbe, qui monte avec la valeur ; trait pointillé au neutre | |
| `LOFI` | sinusoïde écrêtée sur la première moitié de la course, en marches (de 16 à 4) sur la seconde | |
| `GATE` | une mesure : blocs pleins sur le premier quart de chaque division, trame de ce qui passe porte fermée, curseur | `GATE2` : la division, écrite en clair |
| `DROP` | 16 doubles croches en 2 rangées de 8, les trous réels en cadres vides, case courante creusée | |
| `DUCK` | le réglage : un creux par temps, profond selon la valeur, curseur ; à droite, une barre : le gain réellement appliqué à l'instant | `DUCK2` : la remontée, à l'échelle du tempo |
| `COMB` | dents du peigne, hautes selon la valeur | `COMB2` : dents plus serrées vers l'aigu, note en clair |
| `DLY` | le coup sec puis ses répétitions, hautes selon la valeur | écart selon `DLY TIME`, décroissance selon `DLY FBK` |
| `FRZ` | répétitions de même hauteur qui montent, le coup sec s'efface ; cadre à fond | écart selon `DLY TIME` |
| `REV` | queue qui décroît, haute selon l'envoi | |
| `RTRG` | `STEP` : une division coupée en 2, 3, 4, 8 ou 16 blocs, le premier plein, `X4` en clair ; `ROLL` : le cycle en 4 quarts de 1, 2, 4 et 8 blocs, sa durée en clair ; curseur | `RTRG2` : blocs en escalier descendant ; `RTRG DIV`, `RTRG MODE` |
| `SPD` | position de lecture en fonction du temps : diagonale pointillée au neutre, dents plus raides à droite (jusqu'à 2 fois), plus couchées puis descendantes à gauche (à l'envers) | |
| `SCAT` | 16 doubles croches posées à la hauteur de leur source : en diagonale quand rien ne bouge, plus grosses quand elles sont prises ailleurs, colonne inversée sur la courante | `SCAT2` : cadre vide pour une tranche lue à l'envers |
| `LFO` | la forme, haute selon la profondeur, inversée à gauche du centre, losange inversé qui avance | `LFO2` : de 1 période affichée (8 mesures) à 8 (1/16), période en clair ; `LFO WAVE` |
| `GAIN` | coin de niveau en contour, trait pointillé à 0 dB, rempli vers la droite (+ 12 dB) ou la gauche (- 12 dB) | |

Les seconds :

| Second | Dessin |
|---|---|
| `GATE2` | la division : un trait haut par ouverture de la porte, sur la grille des doubles croches, curseur |
| `DUCK2` | le temps de retour : la remontée du niveau sur 600 ms, un pointillé vertical là où elle est finie |
| `COMB2` | la note : une règle de do 2 à do 5, un grand trait par octave, un repère sur la note |
| `LFO2` | la période : des blocs d'une période, pleins puis vides, sur une mesure (un trait par temps) ou, au-delà d'une mesure, sur 8 mesures (un trait par mesure) ; curseur |
| `RTRG2` | la chute de hauteur : un escalier, une marche par répétition, d'autant plus pentu que la valeur monte ; pointillé plat au neutre |
| `SCAT2` | l'envers : les 16 doubles croches, une pente montante pour une lecture à l'endroit, un bloc plein barré d'une pente descendante pour une lecture à l'envers |

### Choix faits en codant (2026-12-10, à juger à l'essai)

- **`Status`** porte ce que les valeurs jouées ne disent pas : `tick`
  (position de la clock au dernier bloc, 96 tics par mesure), `dropHoles`
  (16 bits, `LoopFx::dropHoles`), `duckGain` (`LoopFx::duckGain`),
  `scatSource` et `scatFlip` (le motif tiré par le moteur, qui en garde
  une copie, `Engine::scatterPattern`).
- **Corrigé à l'essai du 2026-12-10** : ces champs n'étaient pas recopiés
  par `host/StatusCell`, qui porte l'état champ par champ du fil audio
  vers la fenêtre et la MK2. Les curseurs, les trous de `DROP` et le
  motif de `SCAT` restaient donc figés à l'écran (constat de
  l'utilisateur). Ajoutés, avec un test.
- **`DROP` sans boucle** : les trous ne se montrent que quand une boucle
  joue (les effets ne tournent pas sans elle).
- **`DUCK`** : le dessin des écrans est sans mémoire, il ne peut pas tracer
  le gain passé. La courbe montre donc le réglage (un creux par temps),
  et la barre de droite le gain du moment. Sur un pattern dont le grave
  ne tombe pas sur les temps, la courbe ne dit pas où sont les creux.
- **Courbes d'allure, non mesurées** : `FILT`, `KILL`, `LOFI`, `COMB`,
  `REV` montrent le sens et la quantité, pas la réponse calculée.
- **Trous de `DROP` et motif de `SCAT` sous une scène tenue** : ceux qui
  jouent, pas ceux que donneraient les verrous de la scène tenue.
- **Partout où `drawMk2` sert** : la MK2 tenue en HID par l'app, le repli
  par `mr-brain trackz`, l'hôte du Pi. L'écran de la boîte (`drawStatus`,
  128 x 64) ne change pas ; la fenêtre ne l'affiche plus.
- **Fenêtre** : deux écrans de 256 x 64 agrandis 2 fois, côte à côte ;
  largeur 2 x 512 + 3 x 16 = 1072 px. La forme d'onde prend toute la
  largeur.
- **Code** : `engine/Mk2Icons` (les dessins), `engine/Mk2Screens` (la
  case), `app/MainComponent` (les deux écrans).
- **Tests** : dans `EngineTest`, 1 ajouté (`tick`, `dropHoles`, neutres)
  et 1 étendu (le motif de `SCAT` lu dans `Status` est celui qu'on
  entend) ; dans `Mk2ScreensTest`, 3 ajoutés (second et valeur en clair ;
  curseur, trous de `DROP`, sans tempo ; chacun des 21 paramètres a un
  dessin qui change avec sa valeur) et 3 adaptés à la nouvelle case ;
  dans `StatusCellTest`, 1 ajouté (clock et motif de `SCAT` recopiés).
  221 + 5 = 226 verts.
- **Vérifié** : les deux écrans rendus dans une image, pour trois
  gabarits ; les 21 dessins, les noms, les repères et le curseur y sont.
- **Validé par l'utilisateur le 2026-12-10** dans la fenêtre du Mac, sans
  la MK2 : dessins, seconds, curseurs.
- **Non vérifié** : rien sur la MK2 elle-même. Le curseur de la clock
  fait redessiner jusqu'à 4 tranches de 8 lignes par écran, 30 fois par
  seconde, soit 8 x 30 = 240 écritures HID par seconde au pire : fluidité
  et effet sur la lecture des encodeurs à mesurer. L'hôte du Pi n'a pas
  été recompilé.

### Critère de fin

Sur une boucle en B, chaque paramètre posé dans une case montre sa
vignette sur la MK2, qui bouge avec l'encodeur sans retard sensible ; les
curseurs de `GATE`, `DROP`, `RTRG`, `SCAT` et le losange du `LFO` tombent
sur les temps entendus ; les trous de `DROP` et les tranches de `SCAT` à
l'écran sont ceux qu'on entend.

## Slice 12 : clock tirée de l'audio (demandée, arbitrée et codée le 2026-12-19, v0.35.0, essayée dans l'app)

Exemple : la DT2 est débranchée, un lecteur du Mac joue un morceau à
160 BPM dans BlackHole, choisi comme entrée au bouton `Audio...`. Après
4 à 5 secondes de musique, l'écran affiche `160.0` et `AUDIO` sur la
ligne d'état. REC capture aussitôt les 2 dernières mesures, la boucle
tourne en B et suit ce tempo, les effets calés (`DLY`, `GATE`, `LFO`,
`RTRG`) aussi.

D'où ça vient : demande de l'utilisateur du 2026-12-19, mixer depuis
une entrée sans clock MIDI. C'est le point « d'où vient le tempo si A
n'envoie pas de clock MIDI » de la question ouverte 29 ; le reste de
cette question (EQ 3 bandes, pré-écoute au casque) n'est pas traité.

Arbitré par l'utilisateur le 2026-12-19 :

- **Source** : des morceaux finis, à tempo fixe.
- **Le « 1 »** : deviné par le moteur, sans geste ; une erreur est
  admise (la boucle part alors d'un autre temps de la mesure).
- **Choix du mode** : automatique, l'audio donne la clock quand aucune
  clock MIDI n'arrive. Pas de réglage au menu.
- **Périmètre** : la synchro par l'audio seule.

Ce qui est codé (`engine/AudioClock`, branché dans `Engine`) :

- **Priorité à la clock MIDI.** L'audio n'est écouté qu'après 2 s sans
  aucun message de clock MIDI (tic, Start, Stop, Continue), ou s'il
  n'en est jamais venu. Au premier message MIDI, l'audio rend la main ;
  la position dans la mesure n'est alors plus sûre et l'écran affiche
  `START ?` jusqu'au Start de la DT2, comme pour une app lancée pendant
  que la DT2 joue.
- **Plage** : de 100 à 200 BPM, 200 exclu. Une octave, donc une seule
  lecture possible d'un tempo (ni double ni moitié) : un morceau à 85
  est lu à 170, un morceau à 90 à 180.
- **Mesure**, sur les 7 dernières secondes (4 s au moins avant la
  première) : l'entrée est réduite à une courbe d'attaques, la hausse
  du niveau par pas de 2 ms, dans le grave (sous 150 Hz, le kick) et
  sur la bande entière ; la période du temps est le décalage où cette
  courbe se ressemble le plus, affiné sur 4 temps ; la place des temps
  est le pic de la courbe du grave seul, repliée sur cette période ;
  le « 1 » est
  celui des 4 temps qui sonne le plus fort dans les 50 ms qui le
  suivent. Environ 6 mesures par seconde, calcul étalé sur les pas,
  sans allocation.
- **Accroche** : 6 mesures de suite qui s'accordent (période à 1 %,
  place à 6 % d'un temps), soit environ 1 s de plus que la fenêtre. Elle vaut un Start : les tics repartent de
  la première barre de la fenêtre d'écoute, donc datés dans le passé,
  8 par bloc audio le temps de rattraper. La capture est possible tout
  de suite, sans attendre que les mesures passent.
- **Ensuite** la grille continue seule : un passage sans kick, ou un
  silence, ne la perd pas. Chaque mesure qui s'accorde corrige un
  quart de l'écart (période et place).
- **Autre morceau** : un tempo ou une place des temps différents, tenus
  60 mesures de suite (environ 10 s, plus que la fenêtre d'écoute :
  des mesures voisines lisent presque les mêmes secondes), font
  repartir la grille par un
  nouveau Start ; la boucle en cours suit le nouveau tempo, comme sur
  un changement de tempo de la DT2.
- **Rien n'accroche** sur un silence ou sur un bruit sans pulsation.
- **Affichage** : `AUDIO` sur la ligne d'état des écrans, à la place de
  `STOP` / `START ?` ; `LOOP` garde la priorité. `Status::audioSync`.

Choix faits en codant, à confirmer à l'essai : la plage de 100 à 200,
le délai de 2 s, les 10 s avant de repartir sur un autre morceau, le mot
`AUDIO`, les seuils de confiance (posés sur des signaux de synthèse).

Mesuré sur des signaux de synthèse (kick à chaque temps, charley entre
les temps, coup de bruit sur le « 1 »), dans les tests : accroche en
moins de 6 s, tempo à 0,05 BPM près, tics à 0,15 ms du kick au pire,
« 1 » trouvé.

Essai du 2026-12-19 sur un vrai morceau, hors ligne (`La Boiserie
10.m4a`, 9 minutes, rejoué dans le détecteur par une sonde jetable) :

- **Premier essai de l'utilisateur dans l'app : pas de boucle.** Cause
  mesurée : le tempo était trouvé dès 8 s (143,3 BPM), mais le seuil
  de contraste de la place des temps, posé à 3 sur les signaux de
  synthèse, refusait l'accroche pendant 130 s ; il vaut autour de 2 sur
  ce morceau. Seuil ramené à 1,4.
- **Ensuite** : accroche à 5 s, tempo lu entre 143,2 et 143,4 BPM, mais
  la grille repart encore 8 fois en 9 minutes (elle repartait 28 fois
  avant le passage de 3 s à 10 s et la place des temps lue sur le
  grave seul). Deux de ces reprises sautent d'un demi-temps (le
  contretemps pris pour le temps), une lit 191 BPM (4 / 3 du tempo)
  pendant 17 s, les autres sautent d'une fraction quelconque.
- **Non tranché** : si ce morceau est à tempo fixe ou non, donc si ces
  reprises sont des erreurs du détecteur ou un tempo qui bouge. À
  refaire sur un morceau dont le tempo est connu.
- **Essai dans l'app, le même jour, après ces réglages** : l'utilisateur
  obtient le tempo et la boucle, « ça marche pas mal du tout ». Niveau
  faible constaté d'abord : le volume de `BlackHole 2ch` était à 57 %
  (BlackHole l'applique au signal), sans lien avec le moteur.

Limites connues :

- **Mémoire.** Elle est dimensionnée pour 120 BPM (« Slice 1 ») : sous
  120, la capture de 4 mesures est refusée, comme avec la DT2.
- **Le « 1 »** est deviné une fois, à l'accroche, et gardé ; aucun
  geste ne le corrige. Sur un kick régulier sans accent, il tombe au
  hasard sur l'un des 4 temps.
- **Musique sans kick marqué**, ou à tempo mouvant : hors périmètre,
  comportement non essayé.
- **DT2 arrêtée sans clock** et son qui joue quand même en entrée :
  l'audio peut accrocher. Le Start de la DT2 reprend la main.
- **Coût** non mesuré au banc, ni sur le Mac ni sur le Pi.

## Slice 13 : 8 types de scène aux boutons d'écran, 8 variations par banque (demandée et cadrée le 2026-12-19 ; 13.A à 13.D codées, v0.40.0, validées à l'essai sur la MK2 le 2026-12-21 ; 13.F faite le 2026-12-21, à écouter ; 13.E à coder)

Exemple : le 3e bouton au-dessus des écrans est toujours `RISER`.
Banque C allumée, un appui : la montée de la banque C est posée,
l'écran affiche `RISER C`. Un second appui, relâché sans toucher un
encodeur : la banque passe à D pour les 8 boutons, `RISER D` est posée.
Le bouton tenu, l'encodeur 2 tourné : le paramètre de la case 2 est
verrouillé dans cette scène, la banque ne bouge pas.

Aujourd'hui le même choix demande deux mains (GROUP F pour la page,
puis B tenu + pad 3) et la place d'une scène ne dit rien de ce qu'elle
fait.

D'où ça vient : demande de l'utilisateur du 2026-12-19, après usage.
Changer de scène en deux gestes n'est pas fluide, et l'emplacement A ne
lui sert pas : il ne pose des scènes qu'en B. Modèle précisé par lui le
même jour : la place d'un bouton est une mémoire de la main, elle porte
la nature de la scène ; la banque porte une variation de cette nature.

Arbitré par l'utilisateur le 2026-12-19 :

- **Les 8 boutons au-dessus des écrans posent les scènes**, d'un appui.
- **Un bouton = un type de scène**, toujours à la même place :

  | Bouton | Type | Ce que fait la scène |
  |---|---|---|
  | 1 | `FILTER` | balayage passe-haut ou passe-bas |
  | 2 | `SPACE` | delay et reverb |
  | 3 | `RISER` | montée sur plusieurs mesures |
  | 4 | `ROLL` | roulement qui se resserre |
  | 5 | `CHOP` | découpes rythmiques |
  | 6 | `CRUSH` | écrasement, peigne |
  | 7 | `FREEZE` | gels et nappes |
  | 8 | `LOOPER` | boucle raccourcie, torsions |

- **Une banque = une variation** de chacun des 8 types, aux boutons
  GROUP A à H : 8 x 8 = 64 scènes, le même total que 4 x 16. Les pages
  de 16 aux GROUP E à H disparaissent.
- **La scène va toujours en B.** L'emplacement A n'est plus exposé ; il
  reste dans le moteur. GROUP A et B ne sont plus les emplacements.
- **Reclic** : un appui sur le bouton de la scène déjà en place passe à
  la banque suivante, pour les 8 boutons (le bouton GROUP allumé
  avance), et pose la variation suivante du même type. Il agit au
  relâchement, et seulement si aucun encodeur n'a tourné pendant
  l'appui : tenir le bouton pour éditer ne change pas de banque.
- **Éditer une scène la pose en B** : jugé sans gêne. Bouton tenu =
  bouton B d'aujourd'hui ; tous les gestes de B tenu sont gardés
  (+ encodeur = verrou, avec ERASE tenu = verrou retiré, + SHIFT +
  encodeur = paramètre de la case, les cases montrent la scène).
- **Écrans** : la mise en page d'aujourd'hui est gardée, sans ligne de
  numéros : la banque se lit au bouton GROUP allumé, la scène à la LED
  de son bouton. Maquettes à deux petites lignes et à numéros à la
  demande montrées et écartées le 2026-12-19. Dans le bandeau droit,
  `A:--` et `B:19` laissent la place à un seul repère de la scène, et
  le fondu s'élargit.
- **Les pads sont libérés**, sans rôle, LED éteintes. Ne rien y mettre
  tant qu'un besoin précis n'est pas posé.
- **Le repli `mr-brain trackz` est gardé** : mr-brain reste compatible
  (sous-slice 13.E).

Vérifié dans le code le 2026-12-19 :

- La bibliothèque `mk2` lit déjà ces 8 boutons (`Button::display1` à
  `display8`) et pilote leurs LED (`LedState::buttons`), d'une seule
  couleur, réglable en intensité ; celles des GROUP sont en couleur.
- Un emplacement vide vaut la valeur courante (`engine/Scenes.h`) : A
  vide, le fondu va des valeurs en cours aux encodeurs vers la scène en
  B, sans rien changer au moteur des scènes.
- Le repli passe aussi par un message d'état des scènes vers mr-brain
  (`mk2::sceneMessage`, 16 pads de la page courante) : il est à revoir
  avec 13.E.
- `RISER C` tient en gros dans le bandeau droit à côté du fondu, et la
  police a tous les signes des 8 noms (maquette rendue par le code de
  dessin, montrée le 2026-12-19).

Propositions. Confirmées par l'utilisateur le 2026-12-19, telles
qu'écrites : 2, 3, 5, 6, 8 et 11 (celles de la 13.A), puis 7 et 9
(celles de la 13.B), le bouton GROUP de la banque courante en blanc,
puis 1 (13.C), le repère à droite du fondu, puis 10 (13.D).
Proposition 4 confirmée le 2026-12-21 pour `PROJ 5` ; `PROJ 6`, `PROJ 7` et
`PROJ 8` laissés rangés par page, sans demande.

13.F, premier pas fait le 2026-12-21 à la demande de l'utilisateur :
dans `project-5.json`, les 6 doublons exacts de `HIGH PASS` et
`LOW PASS` (scènes 25, 26, 41, 42, 57, 58) sont vidés ; restent la 09
et la 10. Sauvegarde : `project-5.avant-13F.json` (le fichier d'avant
toute la 13.F). Rangement par type appliqué ensuite, le même jour, par
un script jetable : 52 scènes déplacées, les 12 autres rangs vierges
(`FILT` seul), `FILTER A` en B. Relu après écriture : 51 scènes avec
verrous + le `LOOPER` nu = 52.

#### 13.F, table de rangement (validée par l'utilisateur et appliquée le 2026-12-21, à écouter)

Les 64 scènes de `project-5.json` moins 8 doublons exacts (6 `HIGH PASS`
/ `LOW PASS` déjà vidés, 2 `LOOPER` vides, scènes 48 et 64) et moins 4
scènes trop proches d'une autre, écartées à la demande de l'utilisateur
le 2026-12-21 : 64 - 8 - 4 = 52 scènes à ranger, 8 + 5 + 7 + 8 + 7 + 8 +
7 + 2 = 52. Rang visé : banque x 8 + bouton (proposition 3). Les plus
simples en banque A. Cases, verrous et description repris des tables de
`PROJ 5` (« Slice 10 ») ; `NOISE` en tête ajouté d'après le fichier
(10.J). Les retouches faites à la main par l'utilisateur depuis ne sont
pas dans ces colonnes : le script déplace les scènes telles qu'elles
sont dans le fichier.

Écartées comme trop proches (valeurs lues dans le fichier, en % de la
course ; choix de l'assistant, validé par l'utilisateur) :

| Écartée | Gardée | Écart |
|---|---|---|
| 03 `HALF LOOPER` (`FILT` 30, `DLY` 70, `FRZ` 100) | 49 `ECHO FREEZE` (`DLY` 80, `FRZ` 100) | le même gel du delay, un passe-bas en plus |
| 50 `ECHO BREEZE` (`FILT` 65, `DLY` 60, `FRZ` 60, `REV` 50) | 02 `SPACE RETURN` (`FILT` 65, `DLY` 60, `REV` 50) | mêmes valeurs, `FRZ` 60 en plus |
| 14 `HIGH PASS +` (`NOISE` 67, `FILT` 75, `LFO` 24, `LFO2` 6, `DLY` 30, `REV` 60) | 18 `BIG RISER` et 29 `BIG RISER +` (mêmes `FILT`, `LFO`, `LFO2`, `REV`) | la 18 avec le souffle et un peu de delay ; la 29 porte déjà le souffle |
| 30 `COMB RISE +` (la 21 + `REV` 50, `GAIN` 60) | 21 `COMB RISE` | mêmes valeurs, reverb et 2 dB en plus |

Gardées bien que parentes : les paires « base / + » dont la version +
ajoute le souffle `NOISE` et un autre effet (06 / 13, 08 / 12 / 44,
17 / 28, 36 / 47, 37 / 46, 40 / 45, 52 / 61, 56 / 63), et 05 / 19
(division du roulement différente, `RTRG` 50 contre 17).

Placements discutables : 29 `BIG RISER +` en `RISER` malgré son
roulement (`ROLL` plein) ; 35 `DEATH PUNK FILTER` en `FREEZE` (`DLY` +
`FRZ`, `CRUSH` plein) ; 17 et 28 `GATE RISER` en `CHOP` (des hachages
qui accélèrent) ; 43 `DREAMY HIGHPASS` en `SPACE` (`FILTER` plein).

**Bouton 1, `FILTER`**

| Banque | Rang visé | Scène actuelle | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B |
|---|---|---|---|---|---|
| A | 01 | 09 | `HIGH PASS` | `FILT` + 100 % | passe-haut plein, le fader balaie |
| B | 09 | 10 | `LOW PASS` | `FILT` - 85 % | passe-bas presque fermé, le fader balaie |
| C | 17 | 11 | `RESONANT HP` | `FILT` + 80 %, `COMB` 40 %, `COMB2` `F3` | passe-haut avec une résonance accordée |
| D | 25 | 22 | `OFF WORLD FILTER` | `FILT` 0, `LFO` - 100 %, `LFO2` `8B`, `COMB` 40 % | filtre qui traverse toute sa course sur 8 mesures, résonance |
| E | 33 | 24 | `SMILE PASS` | `FILT` + 40 %, `KILL` 80 %, `REV` 30 %, `CHOR` 80 %, `CHOR2` `0.6HZ` | boucle creusée, un peu de reverb, chorus |
| F | 41 | 51 | `DAFT PUNK` | `FILT` - 50 %, `LFO` - 50 %, `LFO2` `1B` | passe-bas qui s'ouvre à chaque mesure |
| G | 49 | 39 | `WALK LIGHTLY` | `KILL` 100 %, `FILT` + 30 %, `GAIN` - 25 % | boucle sans grave, amincie, en retrait |
| H | 57 | 53 | `LFO TWIST` | `GAIN` 0, `LFO` - 60 %, `LFO2` `1/4` | volume qui remonte à chaque temps, ± 7 dB (12 x 0,6 = 7,2) |

**Bouton 2, `SPACE`**

| Banque | Rang visé | Scène actuelle | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B |
|---|---|---|---|---|---|
| A | 02 | 02 | `SPACE RETURN` | `FILT` + 30 %, `DLY` 60 %, `REV` 50 % | boucle amincie, delay et reverb |
| B | 10 | 06 | `ACID DELAY` | `FILT` 0, `LFO` - 60 %, `LFO2` `4B`, `DLY` 60 % | filtre résonant qui traverse du passe-bas au passe-haut sur 4 mesures, delay |
| C | 18 | 13 | `ACID DELAY +` | `NOISE`, `FILT` 0, `LFO` - 60 %, `LFO2` `4B`, `DLY` 60 %, `FRZ` 60 %, `REV` 40 % | comme `ACID DELAY` (scène 06), delay qui s'emballe, reverb |
| D | 26 | 43 | `DREAMY HIGHPASS` | `FILT` + 60 %, `DLY` 30 %, `REV` 70 % | passe-haut noyé |
| E | 34 | 59 | `SPACE BREAKER` | `DROP` 50 %, `DLY` 30 %, `REV` 60 % | des trous dans la boucle, comblés par la reverb |
| F | 42 | - | vide | - | - |
| G | 50 | - | vide | - | - |
| H | 58 | - | vide | - | - |

**Bouton 3, `RISER`**

| Banque | Rang visé | Scène actuelle | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B |
|---|---|---|---|---|---|
| A | 03 | 01 | `HALLWAY RISER` | `KILL` 30 %, `REV` 50 %, `LFO` - 100 %, `LFO2` `8B` | la reverb monte de 0 au plein sur 8 mesures |
| B | 11 | 04 | `SUPER RISER` | `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `DLY` 50 %, `REV` 40 %, `RISE` `+7` | passe-haut qui monte sur 8 mesures, dans le delay et la reverb ; chaque écho une quinte au-dessus du précédent |
| C | 19 | 07 | `DELAY RISER` | `KILL` 60 %, `DLY` 50 %, `LFO` - 100 %, `LFO2` `4B`, `REV` 20 %, `RISE` `+12` | l'envoi dans le delay monte sur 4 mesures ; chaque écho une octave au-dessus du précédent |
| D | 27 | 18 | `BIG RISER` | `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `REV` 60 %, `GAIN` + 17 % | passe-haut qui monte, grande reverb, 2 dB de plus |
| E | 35 | 29 | `BIG RISER +` | `NOISE`, `RTRG` `4B`, `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `REV` 60 % | comme `BIG RISER` (scène 18) avec un roulement |
| F | 43 | 21 | `COMB RISE` | `KILL` 40 %, `COMB` 70 %, `COMB2` `B2`, `LFO` - 33 %, `LFO2` `8B`, `CHOR` 80 %, `CHOR2` `0.6HZ` | résonance qui monte de fa 2 à fa 3 sur 8 mesures, brassée par le chorus |
| G | 51 | 15 | `PUMP RISER` | `NOISE`, `DUCK` 80 %, `DUCK2` 30 %, `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B` | pompe sous le kick, passe-haut qui monte |
| H | 59 | - | vide | - | - |

**Bouton 4, `ROLL`**

| Banque | Rang visé | Scène actuelle | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B |
|---|---|---|---|---|---|
| A | 04 | 08 | `EZ DRUMMER` | `RTRG` `4B`, `FILT` + 50 %, `LFO` + 50 %, `LFO2` `4B` | roulement qui se resserre, passe-haut qui s'ouvre |
| B | 12 | 12 | `EZ DRUMMER +` | `NOISE`, `RTRG` `4B`, `FILT` + 50 %, `LFO` + 50 %, `LFO2` `4B`, `REV` 40 %, `GAIN` + 17 % | comme `EZ DRUMMER` (scène 08), reverb et 2 dB de plus |
| C | 20 | 05 | `SPACE DRUMMER` | `RTRG` `2B`, `KILL` 40 %, `REV` 50 % | roulement sur 2 mesures dans la reverb |
| D | 28 | 19 | `DRUM RISER` | `RTRG` `4B`, `KILL` 50 %, `REV` 40 % | roulement sur 4 mesures, grave retiré |
| E | 36 | 20 | `DRUM HIGH FILTER` | `RTRG` `2B`, `FILT` + 60 % | roulement sur 2 mesures, aminci |
| F | 44 | 31 | `DRUM RISER +` | `RTRG` `4B`, `RTRG2` 25 %, `KILL` 50 %, `FILT` + 50 %, `LFO` - 50 %, `LFO2` `4B`, `REV` 35 %, `CHOR` 80 % | roulement, passe-haut et reverb ensemble sur 4 mesures, chorus à 0,6 Hz ; sans les 2 dB de plus |
| G | 52 | 56 | `ROLL DROP` | `RTRG` `1B`, `RTRG2` 100 % | roulement d'une mesure qui tombe de 2 octaves |
| H | 60 | 63 | `ROLL DROP COMB` | `NOISE`, `RTRG` `1B`, `RTRG2` 100 %, `COMB` 60 %, `REV` 40 % | comme `ROLL DROP` (scène 56) avec une résonance, reverb |

**Bouton 5, `CHOP`**

| Banque | Rang visé | Scène actuelle | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B |
|---|---|---|---|---|---|
| A | 05 | 27 | `RHYTHMIC STUTTER` | `GATE` 100 %, `GATE2` `3/16`, `DROP` 30 % | hachage en 3/16 avec des trous |
| B | 13 | 17 | `GATE RISER` | `GATE` 80 %, `GATE2` `1/8`, `LFO` - 100 %, `LFO2` `8B`, `CHOR` 80 %, `CHOR2` `0.6HZ` | hachage de `1/4` à `1/16` sur 8 mesures, brassé par le chorus |
| C | 21 | 28 | `GATE RISER +` | `NOISE`, `KILL` 50 %, `GATE` 80 %, `GATE2` `1/8`, `LFO` - 100 %, `LFO2` `8B`, `REV` 40 %, `CHOR` 80 % | comme `GATE RISER` (scène 17), sans grave, dans la reverb, chorus à 0,6 Hz (`CHOR2` hors gabarit, au neutre) |
| D | 29 | 52 | `RHYTHM RIPPER` | `GATE` 100 %, `GATE2` `1/16`, `LOFI` 30 % | hachage à la double croche, sali |
| E | 37 | 61 | `RHYTHM RIPPER +` | `NOISE`, `GATE` 100 %, `GATE2` `1/8`, `LFO` - 100 %, `LFO2` `4B`, `LOFI` 30 %, `REV` 30 % | hachage qui accélère sur 4 mesures, sali |
| F | 45 | 54 | `SYNTH TWISTER` | `KILL` 100 %, `FILT` + 50 %, `SCAT` 50 %, `SCAT2` 50 % | sans grave, tranches mélangées |
| G | 53 | 60 | `SCATTER COMB +` | `NOISE`, `SCAT` 50 %, `SCAT2` 30 %, `COMB` 60 %, `COMB2` `F2`, `REV` 30 % | tranches mélangées, résonance en fa |
| H | 61 | - | vide | - | - |

**Bouton 6, `CRUSH`**

| Banque | Rang visé | Scène actuelle | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B |
|---|---|---|---|---|---|
| A | 06 | 33 | `CRUSH FILTER` | `LOFI` 70 %, `FILT` - 50 %, `LFO` - 50 %, `LFO2` `4B` | boucle écrasée, passe-bas qui s'ouvre sur 4 mesures |
| B | 14 | 34 | `BURNING FILTER` | `LOFI` 90 %, `FILT` + 40 %, `LFO` - 40 %, `LFO2` `2B` | très écrasée, passe-haut qui monte toutes les 2 mesures |
| C | 22 | 38 | `BOILER ROOM` | `LOFI` 30 %, `FILT` - 70 %, `REV` 30 % | le son derrière une porte |
| D | 30 | 40 | `CRUSH BUILD` | `LOFI` 50 %, `LFO` - 100 %, `LFO2` `8B`, `COMB` 30 %, `FLNG` 70 %, `FLNG2` `8B` | l'écrasement monte de 0 au plein sur 8 mesures ; le flanger monte 4 mesures puis redescend 4 |
| E | 38 | 45 | `CRUSH BUILD +` | `NOISE` 67 %, `LOFI` 50 %, `LFO` - 100 %, `LFO2` `8B`, `DUCK` 70 %, `REV` 40 %, `FLNG` 70 %, `FLNG2` `8B` | comme `CRUSH BUILD` (scène 40) avec la pompe et le souffle, flangés ensemble (8 cases, pleine) |
| F | 46 | 44 | `CRUSH ROLL +` | `NOISE`, `RTRG` `4B`, `LOFI` 60 %, `FILT` + 50 %, `LFO` + 50 %, `LFO2` `4B`, `REV` 30 % | roulement écrasé, passe-haut qui s'ouvre |
| G | 54 | 55 | `LO-FI BUILD` | `KILL` 30 %, `LOFI` 50 %, `LFO` - 100 %, `LFO2` `4B` | l'écrasement monte sur 4 mesures |
| H | 62 | 62 | `DIRTY COMB` | `NOISE`, `LOFI` 50 %, `COMB` 70 %, `COMB2` `B2`, `LFO` - 33 %, `LFO2` `8B` | résonance sale qui monte de fa 2 à fa 3 |

**Bouton 7, `FREEZE`**

| Banque | Rang visé | Scène actuelle | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B |
|---|---|---|---|---|---|
| A | 07 | 49 | `ECHO FREEZE` | `DLY` 80 %, `FRZ` 100 % | queue du delay gelée |
| B | 15 | 23 | `SMILE LOOPER` | `FILT` + 40 %, `KILL` 60 %, `DLY` 60 %, `FRZ` 100 %, `CHOR` 80 %, `CHOR2` `0.6HZ` | boucle creusée, queue gelée, chorus |
| C | 23 | 35 | `DEATH PUNK FILTER` | `LOFI` 80 %, `FILT` - 60 %, `DLY` 50 %, `FRZ` 100 % | écrasée, sombre, queue gelée |
| D | 31 | 36 | `GHOST` | `KILL` 100 %, `DLY` 70 %, `FRZ` 100 %, `REV` 70 %, `GAIN` - 25 % | il ne reste que la queue gelée dans la reverb, 3 dB en retrait |
| E | 39 | 47 | `GHOST +` | `NOISE`, `KILL` 100 %, `FILT` + 50 %, `LFO` - 50 %, `LFO2` `8B`, `DLY` 70 %, `FRZ` 100 %, `REV` 90 % | comme `GHOST` (scène 36) avec un passe-haut qui monte |
| F | 47 | 37 | `POLTERGEIST` | `SCAT` 60 %, `SCAT2` 80 %, `LOFI` 40 %, `DLY` 50 %, `FRZ` 100 % | tranches déplacées et retournées, salies, queue gelée |
| G | 55 | 46 | `POLTERGEIST +` | `NOISE`, `SCAT` 60 %, `SCAT2` 80 %, `LOFI` 40 %, `DLY` 50 %, `FRZ` 100 %, `REV` 50 %, `GAIN` + 17 % | comme `POLTERGEIST` (scène 37), reverb et 2 dB de plus |
| H | 63 | - | vide | - | - |

**Bouton 8, `LOOPER`**

| Banque | Rang visé | Scène actuelle | Nom | Cases et verrous, dans l'ordre | Ce qu'on entend, fader en B |
|---|---|---|---|---|---|
| A | 08 | 32 | `LOOPER` | `FILT` seul, aucun verrou | la boucle telle quelle |
| B | 16 | 16 | `GRAIN PAD` | `GRAIN` 100 %, `GRAIN2` `80MS` | la boucle se dissout en une nappe figée au point joué au départ du fader ; en butée B, la nappe seule |
| C | 24 | - | vide | - | - |
| D | 32 | - | vide | - | - |
| E | 40 | - | vide | - | - |
| F | 48 | - | vide | - | - |
| G | 56 | - | vide | - | - |
| H | 64 | - | vide | - | - |

1. **Repère de la scène à l'écran** : le nom du type et la lettre de la
   banque, `RISER C`, à la place de `SCN 19` demandé d'abord
   (l'utilisateur a demandé ensuite si le nom pouvait s'afficher).
   `--` quand aucune scène n'est posée. Les 8 noms sont fixes, dans le
   code ; ce ne sont pas des noms de scènes (hors périmètre).
2. **Reclic, détail** : les variations vierges sont sautées ; après la
   dernière, retour à la première ; une seule variation utilisée, le
   reclic ne fait rien.
3. **Rang dans les fichiers** : la scène du type t (de 1 à 8) en banque
   b (de 0 à 7) est au rang b x 8 + t, soit 2 x 8 + 3 = 19 pour
   `RISER C`. Le format des projets ne change pas, mais leur contenu
   est à redistribuer (proposition 4).
4. **Projets existants** : les 64 scènes de `project-5.json` sont
   rangées par page de 16, pas par type. Un rangement une fois pour
   toutes, par un script jetable avec sauvegarde, d'après une table
   « ancienne scène → type, banque » à valider par l'utilisateur avant
   de l'appliquer. Les autres projets (`PROJ 6`, `PROJ 8`) : à dire.
5. **Libérer la scène** (`--` à l'écran) : bouton de la scène en place
   tenu + ERASE appuyé puis relâché, comme B tenu + ERASE aujourd'hui.
6. **Banques** : GROUP A à H, à l'appui ; la banque reste, banque A au
   lancement, non sauvée dans le projet. ~~Changer de banque au bouton
   GROUP ne pose rien~~ Révisé par l'utilisateur le 2026-12-19, après
   la 13.B : changer de banque pose la scène du même bouton dans la
   banque choisie (`RISER C` en place, GROUP D : `RISER D` est posée),
   vierge ou non. Sans scène en place, rien n'est posé.
7. **LED** : bouton GROUP de la banque courante en pleine lumière, les
   autres éteints ; bouton d'écran en pleine lumière pour la scène en
   place (si elle est de la banque courante), faible pour une scène
   utilisée, éteint pour une vierge.
8. **Emplacement A** : gardé dans le moteur et dans les fichiers, vidé
   au chargement d'un projet qui y porte une scène. Plus aucun geste de
   la MK2 ne le remplit. `CLR A` quitte la rubrique `SCENE` du menu.
9. **Encodeur maître** : le parcours des 64 scènes (A ou B tenu +
   encodeur maître) est retiré de la MK2 ; SHIFT + encodeur maître
   (longueur de capture) et le fondu ne changent pas.
10. **Clavier du Mac** : `X` tenu + flèches garde le parcours des 64
    rangs ; `W` (bouton A) est retiré.
11. **Messages** (table de la « Slice 1 ») : banques en CC 48 à 55 (les
    pages tenaient 48 à 51), boutons de scène en CC 56 à 63, à l'appui
    et au relâchement ; les CC 32 à 47 des pads et le CC 27 du bouton A
    ne sont plus émis.

Découpage proposé :

| Sous-slice | Contenu |
|---|---|
| 13.A | Moteur : banque de 8 (`Status::bank`), messages des banques et des boutons de scène, bouton de scène = scène posée + B tenu, reclic au relâchement, emplacement A vidé au chargement, `CLR A` retiré ; tests |
| 13.B | Façade de la MK2 (`host/Mk2Facade`) : boutons d'écran et GROUP A à H, LED, pads éteints ; tests sur la fausse MK2 |
| 13.C | Écrans : repère de la scène dans le bandeau droit, fondu élargi |
| 13.D | Clavier du Mac, README, table des messages, CHANGELOG |
| 13.E | `mr-brain trackz` : nouveaux messages, LED, message d'état des scènes, tests ; docs et version de mr-brain |
| 13.F | Rangement de `project-5.json` par type et par banque, table validée d'abord |

Hors périmètre : un rôle pour les pads, les noms de scènes, le retrait
de l'emplacement A du moteur et des fichiers.

### 13.A, moteur (codée le 2026-12-19, v0.36.0, validée à l'essai sur la MK2 le 2026-12-21)

Exemple : `RISER` utilisée en banques A, C et D. Banque A, 3e bouton :
`RISER A` est posée. Reclic : la B, vierge, est sautée, le moteur passe
en banque C et pose `RISER C` (rang 2 x 8 + 3 = 19). Deux reclics plus
loin, retour à `RISER A`.

Arbitré par l'utilisateur le 2026-12-19 : le moteur comprend toujours le
bouton A (CC 27) et l'emplacement A, que plus rien n'émettra après la
13.D ; les tests du fondu entre deux scènes s'en servent.

Choix faits en codant, à juger à l'essai :

- **Reclic annulé par tout message** reçu pendant l'appui : les
  8 encodeurs, l'encodeur maître, ERASE, SHIFT, REC, un bouton de banque,
  un autre bouton de scène. Plus large que « aucun encodeur n'a tourné ».
- **Bouton de scène tenu + encodeur maître** : le fondu, pas le parcours
  des 64 scènes (sens de la proposition 9, pas encore confirmée). Le
  parcours reste au bouton B lui-même (CC 28), pour le clavier du Mac.
- **Scène en place d'une autre banque que la courante** (après un
  projet chargé, un reset général ou le parcours au clavier du Mac ;
  plus au bouton GROUP depuis la révision de la proposition 6) : l'appui
  de son bouton pose la variation de la banque courante, ce n'est pas
  un reclic.
- **Banque changée, bouton de scène tenu** : la scène suit aussi, les
  verrous posés ensuite vont dans la nouvelle ; pas de reclic au
  relâchement.
- **Deux boutons de scène tenus** : le second pose sa scène, B reste
  tenu tant qu'il en reste un.
- **Reset général** (ERASE + appui de l'encodeur maître) : la banque
  courante ne bouge pas ; la scène 01 (`FILTER A`) revient en B.
- **Chargement d'un projet** : la banque courante ne bouge pas.

État de la MK2 entre la 13.A et la 13.B, transitoire : les pads ne
posent plus rien (le moteur ne lit plus leurs CC), GROUP E à H
choisissent les banques E à H, GROUP A et B restent les boutons A et B.
Une scène se pose par B tenu + encodeur maître. Les LED des pads et le
message d'état vers mr-brain montrent les 16 scènes des deux banques
autour de la courante.

### 13.D, clavier du Mac et README (codée le 2026-12-19, v0.40.0, validée à l'essai sur la MK2 le 2026-12-21)

- **Clavier** : `W` (bouton A) retiré ; `X` tenu + flèches garde le
  parcours des 64 rangs, `X` tenu + encodeur sauve un verrou. Ni boutons
  de scène ni banques au clavier (proposé, écarté par l'utilisateur) :
  reclic et banques ne s'essaient qu'à la MK2.
- **README** : tableau des commandes, paragraphe des scènes, écrans et
  clavier réécrits pour la slice 13. La table des messages a été tenue
  à jour à chaque sous-slice.
- Tests : `KeyboardTest` adapté, 294 verts.

### Réglage local à la scène (demandé le 2026-12-19, codé, v0.39.0, validé à l'essai sur la MK2 le 2026-12-21)

Exemple : `CRUSH A` en B, `KILL` sauvé à fond. Sans bouton tenu, `LOFI`
monté à 30 % et `KILL` ramené à 50 % : on l'entend. Un appui sur
`RISER` : tout est oublié, `LOFI` revient au neutre. Retour sur
`CRUSH` : `KILL` à fond comme sauvé, `LOFI` au neutre.

Demande de l'utilisateur du 2026-12-19 : un réglage bougé reste local à
la scène en cours ; en changer ramène aux réglages sauvés.

- **Avant** : seules les retouches des paramètres sauvés (verrous)
  étaient oubliées ; un paramètre sans verrou gardait sa valeur d'une
  scène à l'autre (« valeur courante »).
- **Maintenant** : dès qu'un emplacement change de scène ou se vide
  (bouton de scène, bouton de banque, reclic, scène libérée, parcours
  au clavier), les valeurs courantes de tous les paramètres reviennent au
  neutre. Arbitré : au neutre, pas à la valeur d'avant.
- **Gestes inchangés**, confirmés le même jour : bouton de scène tenu +
  encodeur sauve la valeur dans la scène ; SHIFT + encodeur change
  l'effet de la case. « Sauver avec SHIFT », demandé d'abord, n'a pas
  été retenu.
- Pas touché : le bouton de la scène déjà en place (la scène ne change
  pas, rien n'est oublié) ; le chargement d'un projet, qui reprend les
  valeurs courantes du fichier.
- Tests : 2 ajoutés, 294 verts.

### 13.B, façade de la MK2 (codée le 2026-12-19, v0.37.0, validée à l'essai sur la MK2 le 2026-12-21)

Exemple : banque C, `RISER C` en B, `CRUSH C` verrouillée, `FILTER C`
vierge. GROUP C est blanc, les 7 autres GROUP éteints ; le 3e bouton
au-dessus des écrans est en pleine lumière, le 6e faible, le 1er éteint.
Un appui sur GROUP D : seul GROUP D s'allume, `RISER D` est posée
(proposition 6 révisée) et le 3e bouton reste en pleine lumière ; les
autres boutons montrent les scènes de la banque D.

- **GROUP A à H** : CC 48 à 55, à l'appui seulement.
- **Boutons au-dessus des écrans** : CC 56 à 63, à l'appui et au
  relâchement ; relâchés d'office si la MK2 est débranchée.
- **Pads** : rien n'est émis, LED éteintes.
- **CC 27 et 28** (boutons A et B) : plus émis par la façade ; le
  parcours des 64 scènes à l'encodeur maître quitte donc la MK2
  (proposition 9).
- **L'emplacement A ne s'affiche sur aucune LED.**
- Fin de l'état transitoire de la 13.A côté façade. Reste transitoire
  jusqu'à la 13.E : le message d'état vers mr-brain (16 scènes autour de
  la banque courante) et `mr-brain trackz`, qui émet encore les anciens
  messages. Les écrans affichent encore `A:--` et `B:19` (13.C).

Tests de la façade : 6 réécrits ou retirés, 6 écrits ; le total reste à
290 verts.

### 13.C, écrans (codée le 2026-12-19, v0.38.0, validée à l'essai sur la MK2 le 2026-12-21)

Exemple : `RISER C` en B, bouton relâché. Bandeau de l'écran droit : le
fondu part du bord gauche, large de 148 pixels, puis `RISER C` calé à
droite. Bouton tenu : `RISER C` passe en vidéo inverse. Scène libérée :
`--`.

- **Largeur du fondu fixe**, calée sur le nom le plus long :
  256 - 3 - 3 - 94 (`FREEZE H`, 8 signes) - 8 = 148 pixels, contre 142
  avant. Course du curseur : 148 - 2 - 12 = 134 pixels pour 16 crans,
  soit 8 ou 9 pixels par cran (8 tout rond avant).
- **L'emplacement A ne s'affiche plus** sur les écrans de la MK2.
- **Menu `SCENE`** : la ligne `CLR B:19` devient `CLR RISER C` (choix
  fait en codant, pour ne pas garder un numéro à ce seul endroit).
- **Noms des 8 types** : `Scenes::typeNames`, dans le moteur.
- Le petit écran de 128 x 64 (celui de la boîte, plus affiché par l'app)
  garde `A:01` et `B:02` autour de son fondu : hors périmètre.
- Rendu regardé en texte le 2026-12-19 (`RISER C`, en clair et en vidéo
  inverse). Tests : 1 ajouté, 2 adaptés, 292 verts.

Tests de la 13.A : 2 retirés (page des pads, pose au pad), 11 ajoutés, soit
281 - 2 + 11 = 290 verts ; 291 avec la révision de la proposition 6
(1 réécrit, 1 ajouté). Les essais qui chargent un projet avec une
scène en A la reposent par le bouton A et l'encodeur maître.

## Slice 14 : valeur de départ d'un verrou (demandée et cadrée le 2026-12-19 ; 14.A codée, v0.41.0, validée à l'essai sur la MK2 le 2026-12-21 ; 14.B et 14.C codées le 2026-12-21, v0.42.0, lecture et écriture des départs à essayer)

Exemple : `RISER C` en place, fader en butée B. Bouton `RISER` tenu,
encodeur de `FILT` tourné : l'arrivée est sauvée à +80 %, comme
aujourd'hui. Fader ramené près de A, bouton tenu, même encodeur : c'est
le départ qui est sauvé, à -30 %. Le fader mène alors `FILT` de -30 % à
+80 %, et la scène le retrouve à chaque fois qu'elle est posée.

Aujourd'hui le départ ne se sauve pas. Vérifié dans le code le
2026-12-19 :

- Le côté A d'un paramètre vaut sa « valeur courante », réglée à
  l'encodeur sans bouton tenu (`Scenes::sideValue`, emplacement A vide).
- Elle part du neutre du paramètre (`param::neutrals` : le centre pour
  `FILT`, `SPD`, `LFO`, `GAIN`, `RISE` ; 0 pour les effets dosés ; un
  réglage par défaut pour les seconds) et y revient à chaque changement
  de scène (« Réglage local à la scène », slice 13).
- L'encodeur seul, sur un paramètre verrouillé, déplace les deux bouts à
  la fois : la valeur courante et, en retouche passagère, le verrou.
- Le fondu est une droite entre les deux côtés (`Scenes::blend`).

D'où ça vient : question de l'utilisateur du 2026-12-19 (« peut-on
sauver le début de l'interpolation, donc la valeur en A ? »). Deux
pistes montrées ; retenue par lui : deux valeurs par verrou, choisies
par la position du fader. Écartée : rouvrir l'emplacement A (une seconde
scène comme départ), dont il ne se sert pas.

Arbitré par l'utilisateur le 2026-12-19 :

- **Une scène peut porter, par paramètre, un départ en plus de
  l'arrivée.** L'arrivée est le verrou d'aujourd'hui.
- **Le même geste écrit l'un ou l'autre selon la position du fader** :
  bouton de scène tenu + encodeur, côté B l'arrivée, côté A le départ.

Propositions. L'utilisateur a répondu aux trois questions le 2026-12-19
sans rien changer aux propositions : elles sont codées telles
qu'écrites en 14.A (1 à 6, 8, 9), restent 7 (14.C) et 10 (14.B).

1. **Limite entre les deux côtés** : le milieu de la course. Crans 0 à
   7 du fader : le départ ; crans 8 à 16 : l'arrivée. Pas seulement la
   butée A, où la boucle est muette : on règle le départ en l'entendant,
   fader un peu sorti de A.
2. **Sans départ sauvé**, rien ne change : le côté A vaut la valeur
   courante, donc le neutre à l'arrivée dans la scène.
3. **Premier départ d'un paramètre** : il part de ce que vaut le côté A
   à cet instant (la valeur courante), pas de la valeur entendue au
   milieu du fondu.
4. **Départ sur un paramètre sans arrivée** : l'arrivée est créée en
   même temps, à la valeur du côté B à cet instant (la valeur courante).
   Un départ n'existe jamais seul. Exemple : `KILL` sans verrou, fader
   côté A, bouton tenu, encodeur monté à fond : départ à fond, arrivée
   à 0, le fader ouvre le coupe-bas en allant vers B.
5. **Retirer** : bouton tenu + ERASE + encodeur. Fader côté A : le
   départ seul est retiré, le côté A revaut la valeur courante. Fader
   côté B : tout le verrou part, arrivée et départ, comme aujourd'hui.
6. **Encodeur seul** (retouche locale) : il déplace les deux bouts
   ensemble, comme aujourd'hui la valeur courante et le verrou ; la
   retouche est oubliée au changement de scène, la scène revient telle
   que sauvée.
7. **Bouton tenu, ce que montrent les cases** : le bout qu'on règle, le
   départ si le fader est côté A, l'arrivée sinon. Bouton relâché : les
   deux repères sous la vignette, déjà dessinés pour A et B, montrent le
   départ et l'arrivée (`Status::lockMask[0]` et `locks[0]` portent
   alors les départs : rien à changer au dessin).
8. **Emplacement A du moteur** (gardé, plus exposé) : s'il porte une
   scène, elle l'emporte sur les départs, comme avant la slice 13 ; les
   départs ne jouent que l'emplacement A vide, le seul cas de la MK2.
9. **Gabarit** : un paramètre sorti du gabarit garde ses deux valeurs
   dans la banque, aucune ne joue. `CLR` au menu vide aussi les départs.
   Une scène qui ne porte qu'un départ n'existe pas (proposition 4),
   « scène utilisée » ne change donc pas de sens.
10. **Projets** : une liste `starts` de plus dans le fichier, à côté de
    `scenes`, même forme (une valeur en pas bruts par paramètre, `null`
    sans départ). Absente d'un projet existant : aucun départ, il joue
    comme avant. Numéro de format inchangé.
11. **LFO** : rien de particulier. La profondeur d'un LFO peut avoir un
    départ comme tout paramètre.

Questions, tranchées par l'utilisateur le 2026-12-19 :

1. La limite est au milieu de la course (proposition 1).
2. Fader côté B, ERASE retire tout le verrou (proposition 5).
3. Au clavier du Mac, `X` tenu + encodeur suit la même règle, sans rien
   de plus.

### 14.A, moteur (codée le 2026-12-19, v0.41.0, validée à l'essai sur la MK2 le 2026-12-21)

- `Scenes::Scene` porte `start` et `started` par paramètre ;
  `setStart`, `clearStart`, `hasStart`, `startValue` ; le côté A vide
  joue le départ (`sideValue`). La retouche du départ a sa propre
  mémoire, oubliée avec celle de la scène.
- Geste dans `Engine::turnEncoder` : scène en B tenue, emplacement A
  vide, `2 x fader < 16`.
- `Status::lockMask[0]` et `locks[0]` portent les départs quand
  l'emplacement A est vide : les deux repères sous la vignette montrent
  déjà départ et arrivée, sans toucher au dessin.
- Écrire l'arrivée ne touche pas la retouche du départ, et l'inverse.
- ~~Tant que la 14.B n'est pas faite, les départs ne sont pas dans les
  fichiers : `SAVE` puis `LOAD` les perd.~~ Fait en 14.B (v0.42.0).
- ~~Tant que la 14.C n'est pas faite, bouton tenu, la case montre
  toujours l'arrivée, même fader côté A.~~ Corrigé le 2026-12-19
  (v0.41.1) après le premier essai de l'utilisateur, qui n'arrivait pas
  à éditer le départ : l'écran ne bougeait pas pendant le geste. Bouton
  tenu, fader aux crans 0 à 7, la case montre maintenant le départ
  (`Status::heldStart`, proposition 7) ; sans départ, le nom seul. Cause
  non confirmée par lui à ce jour : le moteur, lui, écrivait bien le
  départ dans les tests.
- Tests : 6 ajoutés, 294 + 6 = 300 verts ; 301 avec celui de l'écran.

Découpage proposé :

| Sous-slice | Contenu |
|---|---|
| 14.A | Moteur : départ par paramètre dans `Scenes` (valeur, présence, retouche), geste selon le fader, retrait, `Status` ; tests |
| 14.B | Projets : liste `starts` lue et écrite (`app/ProjectStore`), projet d'avant relu sans départ ; essai de lecture et d'écriture |
| 14.C | Écrans : case de la scène tenue selon le côté du fader ; README, CHANGELOG |

### 14.B, projets (codée le 2026-12-21, v0.42.0, à essayer)

- `app/ProjectStore` écrit la liste `starts` à côté de `scenes` : une
  liste par scène, une valeur en pas bruts par paramètre, `null` sans
  départ (proposition 10). Numéro de format inchangé.
- À la lecture : liste absente (projet d'avant), aucun départ ; liste
  plus courte, ce qui manque reste sans départ ; un départ sur un
  paramètre sans verrou est ignoré (proposition 4).
- `ProjectStore` n'a pas de test (il dépend de JUCE, comme depuis la
  4.C) : l'app compile, 301 tests verts côté moteur, **`SAVE` puis
  `LOAD` jamais exécutés avec des départs**. Essai : poser un départ,
  `SAVE`, relancer l'app, vérifier que le fondu repart du départ.
- Hôte du Pi : pas de projets tant que la 8.B n'est pas faite.

### 14.C, écrans et README (faite le 2026-12-21)

- Case de la scène tenue selon le côté du fader : faite en v0.41.1
  (`Status::heldStart`), validée à l'essai.
- README : geste du départ, retrait par ERASE selon le côté, clavier,
  liste `starts`.

Hors périmètre : une courbe autre que la droite, plus de deux points
par paramètre, la remise en service de l'emplacement A, un départ commun
à toutes les scènes.

## Slice 15 : une case = un effet, une page par effet (cadrée le 2026-12-28, 3 points arbitrés, propositions 1 à 8 confirmées le 2026-12-29, rien de codé)

Exemple visé : scène 03 en B, la case 4 tient `GATE` à 80 %, seul effet
réglable du gabarit. Appui sur BROWSE (proposition 3) : les deux
écrans montrent la page `GATE`, l'encodeur 1 tient `DIV`, de `3/16` à
`1/8`. La boucle se hache en croches dans toutes les scènes du projet.
Second appui sur BROWSE : les 8 cases reviennent.

Demande de l'utilisateur du 2026-12-28, commune avec `miss-tables` :
comme le delay des Elektron, un potard pour le niveau de l'effet, une
autre page pour le configurer, avec des défauts. Le cadrage commun et
la table des effets partagés (case, niveau, réglages de page, défauts)
sont dans `miss-tables/ARBITRAGES.md`, « Slice 26 », qui fait foi ;
`miss-tables` se code d'abord.

**Arbitré par l'utilisateur le 2026-12-28 :**

1. **Les seconds sortent des cases** : `GATE2`, `DUCK2`, `COMB2`,
   `LFO2`, `RTRG2`, `SCAT2`, `NOISE2`, `FLNG2`, `CHOR2`, `RISE`,
   `GRAIN2`. La liste de choix d'une case passe de 30 à 19 paramètres
   (30 - 11 = 19). Remplace le point 4 de la slice 10 (« 2 paramètres
   par effet, au plus »).
2. **Une page par effet, aux 8 encodeurs**, à la place du menu `FX`.
   Revient sur « pas de seconde page » (§ Effets sur la boucle,
   2026-12-08).
3. **Réglages de page par projet**, hors scènes : une scène ne
   verrouille que les niveaux de ses 8 cases.

Arbitré le 2026-12-29 dans la slice 26 de `miss-tables`, et valable
ici : plus de deux réglages par effet, pages de réglages dans un menu à
part (SHIFT + bouton `FX` sur le synthé), delay, réverbe et chorus avec
tous les réglages des Elektron, tous les réglages de chaque effet
écrits page par page. Les pages des effets partagés sont celles de la
slice 26 ; la table ci-dessous ne donne que les effets de boucle. Tranché
le même jour : le chorus est un envoi, la case `REV` du delay vaut 0
par défaut, toutes les constantes sont ouvertes. `miss-track` n'a pas
de bouton `FX` : geste d'ouverture en proposition 3.

**Effets propres à `miss-track`** (les autres : table de la slice 26 de
`miss-tables`) :

| Case | Niveau (la case) | Réglages de la page, défaut |
|---|---|---|
| `DLY` | envoi | `TIME` 3/16, `FBK` 50 %, `RISE` (ex-case) 0, `LCUT` |
| `FRZ` | gel du delay | aucun ; reste une case, c'est un geste de jeu |
| `REV` | envoi | `LCUT` |
| `RTRG` | taille du grain | `DIV` 1/8, `MODE` `STEP`, `DROP` (ex-`RTRG2`) 0 |
| `SPD` | vitesse, bipolaire | aucun |
| `SCAT` | part des tranches déplacées | `REV` (ex-`SCAT2`) 0 |
| `GRAIN` | fondu vers la nappe | `SIZE` (ex-`GRAIN2`) 80 ms |
| `DUCK` | profondeur | `REL` (ex-`DUCK2`) 150 ms |
| `NOISE` | position | `TYPE` `UP`, `LVL`, `RES` |

**Propositions, confirmées par l'utilisateur le 2026-12-29 :**

1. **Le niveau reste le principal d'aujourd'hui** (proposition 1 de la
   slice 26). OK
2. **Conséquence assumée de l'arbitrage 3** : la note du `COMB`, la
   division du `GATE` ou la forme du `NOISE` ne changent plus d'une
   scène à l'autre. Les pages de scènes écrites le 2026-12-13
   (`DIRTY COMB`, `POLTERGEIST +`...) qui verrouillent un second sont à
   revoir. OK
3. **Geste d'ouverture de la page** (proposé à la demande de
   l'utilisateur, à juger à l'essai sur la MK2) : **BROWSE**, à gauche des écrans. Un
   appui ouvre la page du premier effet réglable du gabarit de la
   scène en B, la LED de BROWSE s'allume ; les deux flèches sous
   BROWSE passent à l'effet réglable précédent ou suivant, dans
   l'ordre des cases ; un second appui rend les 8 cases. C'est le
   parcours des Elektron (`[FUNC]` + `[FX]`, puis haut / bas). BROWSE
   et ses flèches n'ont pas de rôle dans `miss-track` et sont lus par
   `libs/mk2` (`browse`, `browseLeft`, `browseRight`). CONTROL est
   écarté : dans `mr-brain`, CONTROL + encodeur pose un effet. Sur le
   synthé le geste est SHIFT + bouton `FX` : les deux instruments
   n'ont pas le même, faute de bouton `FX` ici. OK
4. **Rien ne bloque le jeu page ouverte** : fader, capture et boutons
   de scène agissent, comme menu ouvert aujourd'hui. OK
5. **Le menu garde `SCENE` et `PROJECT`** ; la rubrique `FX` disparaît. OK
6. **Projets relus** : un verrou sur un second est gardé dans le
   fichier et ne joue plus ; une case qui tenait un second est vidée.
   Les réglages de page s'écrivent dans le projet quand ils s'écartent
   du défaut. OK
7. **Case `LFO`** : elle module toujours la case d'avant ; sa période
   et sa forme vont sur sa page. OK
8. **Vignettes** : celles des seconds sont reprises sur les pages. OK

Hors périmètre : réglages de page par scène, dosage sec / traité par
effet, nouveaux effets.

## Clavier du Mac à la place de la MK2 (outil d'essai, demandé et codé le 2026-12-10, v0.24.0, à essayer)

Exemple : DT2 seule sur le bureau, app lancée, fenêtre au premier plan.
Espace fige une boucle, flèche droite pousse le fader vers B. `X` tenu
et `A` tenu : un verrou monte sur la case 1 de la scène en B.

D'où ça vient : l'utilisateur n'a pas la MK2 sous la main et veut
essayer les sous-slices 10.A à 10.H. Le moteur ne reçoit que les
messages de la table de la MK2 (« Slice 1 ») : le clavier envoie les
mêmes, rien ne change dans le moteur. Le MIDI de la DT2 a été écarté
(potards en valeurs absolues, pas de boutons tenus).

Disposition confirmée par l'utilisateur le 2026-12-10 :

| Geste de la MK2 | Clavier (AZERTY) |
|---|---|
| Encodeurs 1 à 8, vers la droite | `A Z E R T Y U I`, touche tenue |
| Encodeurs 1 à 8, vers la gauche | `Q S D F G H J K`, touche tenue |
| Bouton B tenu (`W`, bouton A, retiré en 13.D) | `X` tenu |
| SHIFT | Maj |
| Encodeur maître (fader, scène, menu) | flèches gauche et droite, un cran par appui |
| Appui de l'encodeur maître | Entrée |
| Capture | Espace |
| ERASE tenu | Retour arrière tenu |

Choix faits en codant (à juger à l'essai) :

- **Actif seulement sans MK2** : ni tenue en HID par l'app, ni port
  `mr-brain trackz`. Fenêtre de l'app au premier plan ; sans le focus,
  tous les boutons sont relâchés.
- **Touches lues tenues, 30 fois par seconde** (horloge de la fenêtre),
  sans attendre la répétition du système : 8 pas par passage, soit
  8 x 30 = 240 pas par seconde, la course de 1024 pas en 4,3 s, un cran
  du choix d'une case (64 pas) en 0,27 s. Vitesse fixe
  (`host/Keyboard.h`, `stepsPerPoll`).
- **Flèches** : un cran de l'encodeur maître par appui, puis la
  répétition du système.
- **Double appui sur une flèche** (demandé à l'essai du 2026-12-13,
  v0.27.2) : le fader part en butée de ce côté, comme un crossfader
  poussé d'un coup, pour lancer les montées de la page d'EZBOT au début
  d'un tour. Deux appuis du même sens à moins de 300 ms, touche
  relâchée entre les deux ; la répétition du système ne compte pas.
  Seulement fader seul : A, B ou Maj tenu, les flèches gardent un cran
  par appui. Le premier appui du double déplace le fader d'un cran,
  comme avant. Pas d'équivalent sur la MK2 à ce jour.
- **Pas de pads** : A ou B tenu + flèches pose une scène (depuis la
  13.D : `X` seul, le bouton A n'a plus de touche).
- **File à part vers le moteur** (`AudioHost::pushKeyboard`), pour
  garder un seul fil par file.
- **Tests** : 2 ajoutés (`tests/host/KeyboardTest.cpp`, la table des
  touches), 211 + 2 = 213 verts ; 215 avec les 2 du gabarit courant
  (« MK2 : changer une case », point 4).
- **Touches lues par leur place sur le clavier** (corrigé à l'essai du
  2026-12-10) : l'état physique des touches est demandé à macOS
  (`CGEventSourceKeyState`, codes de touche dans `host/Keyboard.h`).
  Le suivi de JUCE oublie les touches tenues dès qu'une touche de
  modification change : `X` tenu était perdu à l'appui de Maj, le
  changement de case ne marchait pas. La disposition ne dépend donc
  plus du réglage AZERTY du système.
- **Essai du 2026-12-10** par l'utilisateur : capture, fader et
  encodeurs fonctionnent ; changement de case à revérifier après la
  correction.

## Constats de l'essai audio sur le Pi (2026-12-09, mesuré)

Aller-retour DT2 → Pi → DT2, sans le moteur : `jackd` sur la carte USB
de la DT2 (audio standard, 2 entrées, 2 sorties, 48 kHz, 32 bits),
priorité temps réel, 3 périodes, entrée reliée à la sortie. Pi 3B,
noyau 6.18, alimentation non officielle.

| Essai | Bloc | Durée | Décrochages | Autour |
|---|---|---|---|---|
| 1 | 128 (2,7 ms) | 5 min | 0 | MK2 débranchée |
| 2 | 64 (1,3 ms) | 10 min | 0 | MK2 branchée, `mr-brain play` actif et joué (37 à 41 % d'un cœur) |

- Aucune erreur du noyau pendant les mesures ; 54 à 57 °C.
- Le son arrive bien au Pi (crête à -4,1 dBFS sur 3 s enregistrées).
- **Non jugé à l'oreille** : le retour n'a pas été entendu, le routage de
  l'USB vers la sortie de la DT2 n'ayant pas été trouvé.
- Sous-tension de 4 s au branchement de la MK2, hors mesure.
- Rien à voir avec le banc Overwitch du 2026-11-30 (plantages du noyau) :
  en audio standard, le pilote du noyau suffit.
- Réglages de la DT2 retrouvés faux ce jour-là, sans lien établi avec le
  changement de mode USB : envoi du transport coupé, canaux des tracks,
  AUTO CHANNEL (16 attendu, cf. [[mr-brain/SPEC]]).

## Hors périmètre

- Le départ d'effet par track (slice 26 de [[mr-brain/SPEC]]).
- La commande de la boîte en MIDI depuis la MK2 : reportée (slice 28 de
  mr-brain). Le prototype sur le Mac, lui, se joue à la MK2.
- Les couronnes de LED autour des encodeurs (premier montage).
- Tout effet sur le direct.
- L'enregistrement des boucles audio, la carte SD.
- Les noms de scènes et de projets. Idée de l'utilisateur du
  2026-12-08 : nommer les scènes un jour, plus tard ; la banque de
  16 scènes numérotées est gardée en attendant.

## Questions ouvertes

1. ~~**Carte**~~ : Seed3 retenue en slice 0 (cf. Constats slice 0), à
   confirmer par l'utilisateur avant achat.
2. **Voie sèche** : tranché le 2026-12-08, cf. Décisions arbitrées et
   § Voie sèche. Reste le choix exact du composant, sur fiche.
3. **Bascule du relais en sortie de butée A** : est-elle inaudible ? À
   mesurer sur le prototype de la slice 5. Sinon, la voie active reste
   en service en permanence et le critère côté A se mesure sur elle :
   à resoumettre à l'utilisateur dans ce cas.
4. **Calage de la boucle figée** : s'arrête-t-elle à la dernière barre
   de mesure (proposition) ou à l'instant du geste ? La DT2
   change-t-elle de pattern en fin de mesure, de sorte que la boucle
   reste en phase après le changement de banque ? À vérifier sur la
   machine.
5. **Affectation des 8 encodeurs** : liste arrêtée le 2026-12-08
   (§ Effets sur la boucle). `RTRG` balaie la taille de la tranche, la
   division se règle au menu (tranché le 2026-12-08). Courses exactes
   arrêtées au cadrage de la slice 3 (§ Slice 3, Courses), confirmées
   le 2026-12-08, à juger à l'oreille.
6. ~~**Choix de la longueur**~~ : tranché le 2026-12-08, SELECT tourné
   seul, sans sélecteur (cf. question 17).
7. **Saut de tempo** : la DT2 passe de 160 à 142 d'un coup. La boucle
   saute-t-elle avec elle, ou glisse-t-elle sur quelques temps avant de
   se recaler ? Codé en slice 2 (v0.3.0) : elle saute avec elle,
   chaque tranche attend son tic ; à juger à l'oreille.
8. **Cohabitation avec la slice 26** : si l'option A (pan + Daisy) est
   retenue là-bas, un seul des deux montages est branché à la fois, ou
   un mode de plus dans ce firmware. À reprendre à l'arbitrage de la
   slice 26.
9. ~~**Sorties de la DT2**~~ : lues en slice 0, +18 dBu en crête,
   symétrie d'impédance, 440 Ω.
10. ~~**Effets retenus**~~ : tranché le 2026-12-08, cf. Décisions
    arbitrées et § Effets sur la boucle. Pas de seconde page, les
    réglages secondaires passent au menu `EFFETS`. Reste la charge de la
    reverb, à mesurer en slice 4.P.
11. **Commande MIDI depuis mr-brain** (reportée) : liaison Pi → boîte,
    table des messages, retour d'état vers les écrans de la MK2. À
    rouvrir avec la slice 28 de [[mr-brain/SPEC]].
12. **Boutons définitifs** : type clavier mécanique avec capuchon
    (proposition), à choisir avec la façade en slice 5.
13. **`OUTPUT TO` de la DT2** : la clock en DIN demande `MIDI+USB`,
    alors que mr-brain demande `USB` (« Réglages DT2 requis » de sa
    spec). À essayer sur la machine : mr-brain fonctionne-t-il sans
    changement en `MIDI+USB` ? Le manuel prévient que ce réglage limite
    le débit USB. Sans objet sur le prototype Mac, où la clock arrive
    par l'USB ; à essayer avant la slice 4.P.
14. ~~**Potards ou encodeurs**~~ : tranché le 2026-12-08, encodeurs
    sans fin et écran (cf. Décisions arbitrées). Reste à régler sur la
    plaque d'essai l'accélération des encodeurs, pour balayer un filtre
    en un geste ; celle de mr-brain (v0.44.0) sert de point de départ.
15. **Scènes et projets, ce qui reste** (modèle tranché le 2026-12-08,
    cf. § Scènes et projets) : la règle du verrou d'un seul côté
    (tranchée le 2026-12-08 : celle de l'Octatrack, cf. « Slice 4 ») ; les valeurs courantes
    font-elles partie du projet ; l'écriture en flash pendant que l'audio tourne, à essayer sur la
    plaque ; le projet chargé à l'allumage (proposition : le dernier
    sauvé).
16. **Budget de broches** (§ Budget de broches) : le prototype tient en
    29 broches sur 31 avec les astuces proposées. La boîte finale en
    demande 31 sur 31, dont D29 / D30 qui portent l'USB HS. À vérifier
    en slice 5 : ces deux broches en entrée-sortie ordinaire, sinon les
    encodeurs passent par des registres à décalage, en vérifiant
    qu'aucun cran n'est perdu en rotation rapide.
    À essayer dès le prototype : la lecture de l'échelle de résistances
    (8 tensions bien séparées, pas de faux appui).
17. ~~**Longueur de la boucle : sélecteur ou SELECT**~~ : tranché le
    2026-12-08, SELECT tourné seul, menu fermé, sans sélecteur. Reste
    en proposition : un changement de longueur vaut pour la capture
    suivante ; la longueur est-elle sauvée avec le projet ; un cran de
    SELECT donné par mégarde en jeu change la longueur sans bruit, à
    juger sur la plaque d'essai.
18. **Crossfader du prototype Mac** : tranché le 2026-12-08, l'encodeur
    maître de la MK2 tourné seul ; SHIFT tenu, il redevient SELECT.
    Écartés : fader externe, deux pads, deux flèches, un encodeur
    d'effet sacrifié. Reste à régler à l'essai : l'encodeur est cranté,
    donc le fondu avance par pas ; nombre de crans pour la course
    entière (32 essayés et jugés trop longs le 2026-12-08, 16 retenus,
    avec un lissage du gain entre deux crans) et accélération. À confirmer : A ou B tenu + encodeur maître
    choisit la scène sans SHIFT ; l'appui sans SHIFT ne fait rien. Le
    geste de fader lui-même se juge sur la plaque d'essai (slice 4.P).
19. **MK2 sur le Mac, par mr-brain** (ouverte le 2026-12-08). Lecture
    HID confirmée par essai le 2026-12-08, agents NI en marche : les
    8 encodeurs, l'encodeur maître et son appui, les pads avec leur
    pression et les boutons (GROUP A, GROUP B) arrivent par le module
    `hid_mk2` de mr-brain, sans rien couper. Tranché le même jour :
    GROUP A et GROUP B pour A et B, REC pour CAPTURE ; table des
    messages en « Slice 1 ». Reste : le retour d'état vers les LED et
    les écrans de la MK2, ou la fenêtre de l'app seule.

20. **Encodeurs** : potentiomètres sans fin, tranché le 2026-12-08
    (un modèle courant, précis et agréable, suffit) ; CLEAR par un
    bouton, décidé le même jour. Restent : la référence, à lire sur
    fiche (durée de vie, valeur, axe) ; la diagonale de l'écran de la
    DT2 à mesurer ; les pièces de touches à demander à Elektron ; le
    bouton BACK, proposé. Cf. « Commandes proches de celles
    d'Elektron » et « Boutons de la boîte ».
21. ~~**Crossfader**~~ : tranché le 2026-12-09, Behringer CFM-2 de
    60 mm pour la plaque d'essai (cf. « Boîte réduite », liste
    d'achat). Le mini Innofader reste montable plus tard.

22. **Version téléchargeable, Mac et Windows** (idée de l'utilisateur,
    2026-12-08, non cadrée) : la boîte étant suspendue, jouer sur un
    ordinateur disponible sur place. Points à lever : compilation de
    l'app sous Windows (JUCE le permet, jamais essayé) ; la MK2 passe
    aujourd'hui par `mr-brain trackz` et un port MIDI virtuel, que
    Windows n'offre pas sans outil tiers, donc lecture HID de la MK2
    dans l'app ou mr-brain embarqué ; cohabitation avec le pilote NI
    sous Windows, inconnue ; carte son et latence sur une machine
    d'emprunt ; signature de l'app (Mac et Windows) pour une
    installation sans alerte ; le Pi restait une piste jamais essayée ;
    mesuré le 2026-12-09 (calcul et aller-retour audio), puis cadré en
    « Slice 8 ».

23. **MK2 partagée entre le jeu de la DT2 et miss-track** (ouverte le
    2026-12-09). Dans la boîte réduite, mr-brain tient la MK2 pour les
    deux usages ; aujourd'hui `mr-brain trackz` et `mr-brain play` sont
    deux commandes séparées. Le geste de bascule et ce que montrent les
    écrans dans chaque mode sont à cadrer dans [[mr-brain/SPEC]], avant
    la 9.E.
24. **Encodeur maître de la MK2 dans la boîte réduite** (ouverte le
    2026-12-09) : le crossfader étant sur la boîte, l'encodeur maître
    tourné seul peut redevenir SELECT sans SHIFT (proposition), ou
    rester un second crossfader. À trancher avant la 9.E.
25. **LFO** (idée de l'utilisateur du 2026-12-09, retenue le même
    jour, sous-slice 10.H, à cadrer) : moduler un paramètre de la boucle, calé sur la clock.
    Piste proposée, à confirmer au cadrage : un type `LFO` du gabarit (slice 10), à
    2 paramètres, profondeur et vitesse par divisions, qui module la
    case placée juste avant lui ; forme d'onde au menu `FX`. La
    profondeur se verrouille dans une scène, le fader fait donc entrer
    la modulation. Coût nul (calcul au rythme des commandes). Prix :
    2 cases sur 8 par LFO. Cadré le 2026-12-10 en « Slice 10 »,
    § « `LFO` : moduler la case d'avant » : 14 points confirmés par
    l'utilisateur, codé en v0.22.0, validé à l'essai le 2026-12-10.
26. **Visuels animés par effet** (idée de l'utilisateur du 2026-12-10 ;
    **tranchée et codée le même jour, sur les écrans de la MK2 et dans
    la fenêtre, cf. « Slice 11 »**), à la manière des pages d'effets de la
    DT2 : courbe du filtre, porte de `GATE` et trous de `DROP` sur la
    mesure, forme du `LFO` et son point qui avance, répétitions du
    delay. Faisable sans toucher au son : la fenêtre se redessine
    30 fois par seconde sur son fil et reçoit déjà les valeurs jouées, le
    gabarit et l'état de la clock ; il manque la position de la clock
    dans `Status`. Version réduite possible sur les écrans de la MK2.
27. **Deux bus, rythmique et mélodique** (idée de l'utilisateur du
    2026-12-13, non cadrée, non arbitrée). Exemple : les tracks 1 à 8
    de la DT2 (rythmique) restent en direct, les tracks 9 à 16
    (mélodique) passent seules dans les scènes A et B ; le kick ne
    traverse jamais un effet. Aujourd'hui le moteur prend une seule
    paire stéréo, le main (`Engine::process`). Ce qu'il faudrait :
    ouvrir les sorties par track d'Overbridge, sommer deux bus dans
    l'hôte, un moteur par bus traité (le moteur ne change pas, `host/`
    et `app/` en font tourner un ou deux). Deux lectures, à choisir :
    (a) rythmique en direct et mélodique dans les scènes, un seul
    moteur, geste MK2 inchangé (premier pas conseillé) ; (b) une scène
    par bus, deux moteurs, geste à redéfinir (un fader commun ou un par
    bus, sur quel bus tombe une capture). Points durs : par tracks
    séparées, le son sort avant les départs delay / reverb / chorus et
    avant le compresseur et l'overdrive du master de la DT2 (retours
    d'effets à reprendre s'ils sont exposés par Overbridge, à vérifier
    sur la liste des canaux ; compresseur master perdu) ; Mac seulement
    (sur le Pi, les tracks séparées passent par Overwitch, instable au
    banc du 2026-11-30).
28. **Traitement par bandes de fréquence, 2 ou 3** (idée de
    l'utilisateur du 2026-12-13, non cadrée, non arbitrée). Exemple :
    coupure à 150 Hz, le grave (kick et sub) reste en direct, la scène
    ne traite que le haut. Se fait sur le main stéréo : pas
    d'Overbridge par track, effets et compresseur de la DT2 gardés,
    valable sur le Pi. Filtre de séparation Linkwitz-Riley 24 dB par
    octave (la somme des bandes redonne le signal, à un déphasage
    près). Deux niveaux : (a) une scène limitée à une bande, un seul
    moteur, geste MK2 inchangé, un réglage de bande et de fréquence de
    coupure au menu ou par scène (premier pas conseillé : 2 bandes,
    grave en direct) ; (b) une scène différente par bande, un moteur
    par bande, geste à redéfinir comme pour la question 27, et charge
    sur le Pi à 3 x 8 % = 24 % d'un cœur en moyenne, pire bloc
    3 x 21 % = 63 % (d'après le banc du 2026-12-09). À tenir : le
    direct ne passe pas dans le filtre (règle « direct jamais
    dégradé », tests « à 0, sortie identique ») ; une bande n'est pas
    un instrument (la mélodie déborde sur toutes les bandes : pour
    l'isoler, question 27) ; un effet à retard sur une bande creuse la
    jonction autour de la coupure. Précédent : `CHOR` (10.L) laisse
    déjà le grave sec sous 150 Hz.
29. **Mode mixage de DJ : EQ 3 bandes et pré-écoute de A au casque**
    (idée de l'utilisateur du 2026-12-13, vue chez EZBOT, non cadrée,
    non arbitrée, source non relue : à retrouver dans sa vidéo ou sa
    notice avant de cadrer). Exemple : la boucle avec ses effets joue
    en B sur la sono ; la source A s'écoute au casque seule, se cale,
    puis entre dans le mix au fader, avec un EQ grave / médium / aigu
    pour passer le grave de l'une à l'autre. La source A pourrait être
    autre chose que la DT2, par exemple un lecteur de morceaux du Mac.
    Ce que cela demande, à première vue : une seconde sortie stéréo
    pour le casque (sorties 3 / 4 d'une carte son, ou la prise casque
    du Mac en plus de la sortie principale) ; un EQ 3 bandes sur A et
    peut-être sur B (même filtre de séparation que la question 28) ;
    une entrée A choisie à part de l'entrée capturée. Points à
    trancher : le direct A n'est aujourd'hui jamais traité (règle
    « direct jamais dégradé ») et un EQ sur A y déroge ; d'où vient le
    tempo si A n'envoie pas de clock MIDI (un lecteur du Mac : traité
    le 2026-12-19, « Slice 12 », clock tirée de l'audio) ; de
    quelle source la boucle B est capturée quand A n'est plus la DT2.
    Mac d'abord (le Pi n'a qu'une sortie fiable à ce jour).
30. **Préparer une seconde boucle en coulisse, ou garder la boucle au
    retour en A** (idée de l'utilisateur du 2026-12-13, non cadrée, non
    arbitrée). Exemple : un pattern chargé tourne en boucle en B ;
    pendant ce temps, des tracks sont coupées sur la DT2 (inaudible :
    en butée B le direct est hors de la sortie) et cette version
    allégée est captée sans remplacer la boucle qui joue ; les tracks
    sont remises, le fader revient en A sur le pattern complet, puis la
    version allégée est rappelée dans une nouvelle scène et mixée au
    pattern de la DT2. Ce qui l'empêche aujourd'hui : une seule boucle ;
    CAPTURE hors de A remplace la boucle qui joue à la barre suivante
    (audible) ; le retour en butée A relâche la boucle et la sortie
    suivante de A recapture le direct (« chaque transition part d'une
    matière fraîche »). Ce qui s'en approche déjà : en B, couper,
    CAPTURE, remettre les tracks, ramener le fader au milieu sans
    repasser par A. Deux variantes à comparer :
    - **Boucle de réserve** : un geste capte le direct sans toucher à
      la boucle qui joue, un autre échange réserve et boucle à la barre
      suivante ; la réserve survit au retour en A, et la sortie de A la
      joue au lieu de recapturer. Demande une troisième voix (le moteur
      en tient deux, pour le fondu d'une recapture), de la mémoire en
      plus, deux gestes à la MK2 et un affichage qui dit laquelle joue
      et laquelle attend.
    - **Garder la boucle** : un verrou qui empêche le relâchement en
      butée A et la recapture à la sortie. Bien plus simple, une seule
      boucle ; la version allégée s'entend au moment de sa capture en B.
    Points à trancher : laquelle des deux répond au besoin réel ; les
    gestes (CAPTURE est déjà pris en A et hors de A) ; ce que devient la
    réserve ou la boucle gardée à un changement de tempo ou de banque ;
    la dérogation à la règle de la matière fraîche. À reprendre après
    l'essai de la 10.F.
31. **LFO sans saut quand son cycle reboucle** (idée de l'utilisateur
    du 2026-12-21 ; arbitrée le même jour : retour adouci, codé en
    v0.43.0, jamais écouté). Exemple : `HALLWAY RISER`,
    `LFO2` `8B`, `LFO WAVE` `SAW` (le réglage de `PROJ 5`) : la reverb
    monte sur 8 mesures, puis retombe d'un coup au début de la 9e et
    remonte. Vérifié dans le code (`param::lfoShape`) : `SAW` passe de
    -1 à 1 en un échantillon à la fin de la période, `SQR` saute deux
    fois par période, `RND` à chaque période ; seule `TRI` est continue.
    `LFO WAVE` est un réglage du menu `FX`, commun à toutes les scènes
    du projet. Pistes à comparer :
    - **Rampe tenue** : une forme de plus qui monte une fois puis reste
      à sa valeur de fin, tant que le fader ne repasse pas par la butée
      A (qui relance déjà le cycle, v0.28.0). Répond aux montées ; plus
      un LFO au sens propre.
    - **Retour adouci** : `SAW` garde sa rampe, mais revient au départ
      sur une fraction de la période (par exemple le dernier 1/8) au
      lieu d'un échantillon.
    - **`TRI`**, déjà là : sans saut, mais la descente dure autant que
      la montée (une montée de 8 mesures demande `16B`, absent des
      durées si elles s'arrêtent à `8B` : à vérifier).
    Points à trancher : ce que « sans saut » doit donner à l'oreille
    (rester en haut, redescendre vite, redescendre lentement) ; une
    forme de plus au menu ou le changement de `SAW` ; forme par scène
    plutôt que par projet (un verrou de plus, hors de cette idée).
    **Retenu par l'utilisateur le 2026-12-21 : le retour adouci.** Codé
    dans `param::lfoShape`, forme `SAW` seule (`SQR` et `RND` sautent
    toujours) ; posé par l'assistant sans confirmation, à juger à
    l'écoute :
    - retour sur 1/8 de la période (`param::lfoSawReturn`) : 1 mesure
      pour `8B`, une croche pour `1B` ;
    - la première période après le départ de la butée A est une rampe
      entière, comme avant ; les suivantes font le retour sur leur
      premier huitième puis la rampe sur les 7/8 restants : le bout de
      la rampe tombe toujours sur la fin de la période, donc sur la
      barre de mesure ;
    - les vignettes des écrans suivent (même fonction) ;
    - 301 tests verts (cas `SAW` étendus, test du moteur adapté).

## Constats du banc sur le Pi (2026-12-09, mesuré, sans audio)

Question de l'utilisateur : le moteur (capture, boucle, effets) tiendrait-il
sur le Pi, à la place d'une Daisy ? Mesure par `miss-track-bench` sur le
Pi 3B de mr-brain (aarch64, Trixie, g++ 14 `-O2`, gouverneur `ondemand`,
service mr-brain en boucle de relance, 60 °C, pas de sous-tension), 20 s
par situation, 48 kHz, 160 BPM, un seul cœur :

| Situation | Bloc 64 (1333 µs) : moyenne / pire | Bloc 128 (2667 µs) : moyenne / pire |
|---|---|---|
| Direct seul | 0,3 % / 2,8 % | 0,3 % / 1,5 % |
| Boucle en B, sans effet | 2,6 % / 9,4 % | 2,6 % / 6,3 % |
| Mi-fondu, tous les effets | 8,2 % / 20,8 % (278 µs) | 7,9 % / 13,4 % |
| Idem, DT2 passée à 170 BPM | 8,2 % / 17,8 % | 8,4 % / 15,6 % (416 µs) |

Sur le Mac, les mêmes situations restent sous 0,5 % en moyenne.

- **Le calcul n'est pas le point dur** : au pire bloc, le moteur prend un
  cinquième d'un cœur, et le Pi en a quatre.
- **Non mesuré** : l'audio lui-même. L'entrée et la sortie (DT2 en USB par
  Overwitch, ou carte son), la latence du direct, les décrochages (xruns)
  sous un noyau sans temps réel, et la cohabitation avec mr-brain. Le banc
  du 2026-11-30 côté mr-brain ([[mr-brain/SPEC]], slice 26) avait montré des
  plantages du noyau et une carte SD illisible avec Overwitch : c'est là
  que se joue la réponse, pas dans le DSP. Mesuré le même jour, en audio
  standard et sans Overwitch : cf. « Constats de l'essai audio sur le Pi ».
- **Direct jamais dégradé** (décision du 2026-12-08) : sur le Pi, le direct
  passerait par la conversion et la latence de la carte, ou resterait
  analogique à côté ; à arbitrer avant tout portage.

## Constats slice 0 (2026-12-08, lecture de fiches, rien de mesuré)

Carte :

- **La Seed3 existe** (Electrosmith, 29,99 $) : Cortex-M7 à 480 MHz,
  65 Mo de RAM, 8 Mo de flash, audio stéréo 192 kHz / 32 bits, codec TI
  TAC5242, compatible broche à broche avec la Seed d'origine.
- **Seed d'origine et Seed2 DFM** : même processeur, 64 Mo, audio
  96 kHz / 24 bits.
- **Entrées audio** des trois cartes : couplées en alternatif, 3,6 V
  crête à crête au plus. Seed3 : entrée ligne de 20 kΩ, sortie de 100 Ω
  sur le montage de référence de la fiche.
- **Ports** (Seed3) : 12 entrées analogiques 16 bits (une suffit pour le
  crossfader), 2 sorties analogiques 12 bits, SPI1 pour l'atténuateur,
  plusieurs UART (USART1, USART3, UART4, UART5) pour les deux entrées
  MIDI. Broches tolérantes au 5 V, alimentation VIN de 4 à 17 V.
- **Brochage** (Seed3, table `Seed3_pinout.csv`) : 40 broches, dont 31
  d'entrée-sortie, D0 à D30. Les 12 entrées analogiques A0 à A11 sont
  D15 à D25 et D28, utilisables aussi en logique. SPI1 sur D7 à D10
  (sélection, horloge, MISO, MOSI). D29 et D30 portent l'USB HS en
  fonction première (et USART1). D1 à D6 portent le SDMMC en fonction
  secondaire. Broches de démarrage et LED de la carte : non lues.
- **La fiche de la Seed3 donne les montages de référence** de l'entrée
  et de la sortie ligne, et de l'entrée MIDI à optocoupleur.
- **Choix** : Seed3. Même prix, meilleur convertisseur, même brochage.
- **Daisy Pod** (prototype) : 2 potards, 2 boutons, 1 encodeur, 2 LED,
  entrée et sortie ligne en jack 3,5 mm, casque, une entrée MIDI en TRS,
  pas de sortie MIDI. Une seule entrée MIDI : sur le prototype, la clock
  arrive par le TRS et les commandes par l'USB. Prix et révision de la
  carte livrée avec le Pod non lus (site en limite de requêtes).

DT2 (manuel OS 1.17, caractéristiques techniques) :

- **MAIN OUT** : 2 jacks 6,35 mm à symétrie d'impédance, +18 dBu en
  crête, impédance de sortie 440 Ω.
- **Casque** : +18 dBu en crête, 36 Ω ; MAIN VOLUME règle les deux
  sorties.
- **Convertisseurs** : 48 kHz, 24 bits.
- **MIDI** : prises IN, OUT, THRU. `OUT PORT FUNCTIONALITY` doit rester
  sur `MIDI` (en `DIN 24` ou `DIN 48` la prise n'envoie plus de MIDI).
  `OUTPUT TO` = `MIDI+USB` pour sortir en DIN et en USB à la fois.
  `CLOCK SEND` et `TRANSPORT SEND` = on (déjà requis par mr-brain).
- **Changement de pattern** : par défaut en fin de pattern (`CHANGE` sur
  OFF), donc la boucle reste en phase si le pattern compte des mesures
  entières.
- **Tempo** : par projet ou par pattern, au choix. Le manuel ne dit pas
  comment le tempo passe d'un pattern à l'autre : essai sur la machine
  (question 7).

Atténuateur PGA2320 (fiche TI, rév. B) :

- Alimentation analogique ±4,5 à ±15,5 V, numérique 5 V.
- Excursion d'entrée et de sortie : à 0,86 V des alimentations.
- Gain de −95,5 à +31,5 dB par pas de 0,5 dB, écart entre canaux
  ±0,1 dB.
- Distorsion 0,0003 % à 1 kHz (0,001 % au plus), bruit de sortie
  10,5 µV efficaces à gain unité, soit
  20 × log(10,5 µV / 6,2 V) ≈ −115 dB sous la crête de la DT2 ;
  diaphonie −126 dB.
- Entrée 12 kΩ, source sous 600 Ω ; sort sur 600 Ω sans étage de plus.
- Commande série à 3 fils ; niveau haut reconnu dès 2,0 V, donc
  compatible avec la logique 3,3 V du Daisy.
- Changement de gain au passage par zéro, ou après 16 ms.
- **Muet à la mise sous tension**, tant que le Daisy n'a rien écrit :
  cohérent avec le relais sur le fil au repos.
- Boîtier SOIC 16 broches seulement, composant en production.

Non lu : le niveau de sortie maximal de la Seed3 (gain de sortie à
caler en slice 5), les prix du Pod et du PGA2320.

Sources : `docs.daisy.audio/hardware/Seed3/` et fiche
`Daisy_Seed3_datasheet.pdf` ; `docs.daisy.audio/product/Daisy-Pod/` ;
manuel `Digitakt-2-User-Manual_ENG_OS1.17` (elektron.se) ; fiche
`pga2320.pdf` (ti.com).
