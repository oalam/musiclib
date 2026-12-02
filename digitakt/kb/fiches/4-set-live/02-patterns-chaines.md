---
tags: [digitakt, kb]
theme: Changer de pattern en live, chaînes
lot: 4
ordre: 20
manuel: "§10.1, §10.7 (CHANGE / RESET), §14.4.1 (p40-41, 46-47)"
os: "1.17"
statut: draft
---

# Changer de pattern en live, chaînes

**En une phrase** : un pattern choisi pendant la lecture se met en file
d'attente et démarre à la fin du pattern en cours ; une chaîne aligne
jusqu'à 64 patterns qui s'enchaînent seuls, mais elle n'est jamais
sauvegardée.

## Gestes rapides

| Action | Touches |
|---|---|
| Pattern de la bank courante | `[PTN] + [TRIG 1-16]` |
| Pattern d'une autre bank | `[PTN]`, `[LEFT]/[RIGHT]` pour la bank, `[TRIG 1-16]` |
| Variante façon anciens Elektron | `[FUNC] + [PTN]`, `[TRIG 9-16]` = bank A-H, puis `[TRIG 1-16]` |
| Ouvrir le créateur de chaîne | `[PTN]` puis `[FUNC] + [YES]` |
| Retirer le dernier pattern de la chaîne | `[FUNC] + [LEFT]` (dans le créateur) |
| Chaîne rapide (méthode legacy) | maintenir `[PTN]` + 1er `[TRIG]`, puis les suivants en gardant le précédent enfoncé |
| Arrêt avec coupure des queues de FX | `[STOP]` `[STOP]` |

Lecture des touches en `[PTN]` : blanche = pattern rempli, rouge = pattern
actif, éteinte = vide. Le pattern en attente clignote en haut à gauche de
l'écran.

## Pas à pas : enchaîner intro → main → break

1. Pendant la lecture de l'intro (slot 01) : `[PTN]`, puis `[FUNC] + [YES]`.
2. Taper `[TRIG 1]`, `[TRIG 2]`, `[TRIG 3]`, `[TRIG 2]` : intro, main, break,
   main.
3. `[YES]` : la chaîne part à la fin du pattern en cours, puis boucle.
4. Pour en sortir : choisir un pattern seul (`[PTN] + [TRIG]`).
5. Pour garder l'ordre : le transformer en song (`CREATE ROWS FROM CHAIN`,
   cf. [[01-song-mode]]).

## En live techno

- Les patterns de 8 mesures font des bascules lentes : choisir le suivant
  **tôt**, il attend la fin. Pour basculer plus vite sans raccourcir le
  pattern, régler `CHANGE` sur 16 ou 32 pas (cf. [[04-page-setup]]).
- La file d'attente laisse le temps de préparer le pattern suivant pendant
  que le riser `LST` de la track 15 marque le dernier tour (cf.
  [[08-fill-conditions]]).
- Peu de bascules par morceau : la doctrine fait vivre un pattern plein par
  les mutes (cf. [[03-mutes]]) et garde les changements de pattern pour les
  grosses ruptures.
- Changer de pattern recharge son kit : pour garder les réglages tournés en
  live d'un pattern à l'autre, passer en perform kit (cf.
  [[04-perform-kit-temp-save]]).
- Un séquenceur externe peut changer de pattern par program change (cf.
  [[02-midi-config]]).
- **Patterns pont** entre deux morceaux : un pattern dédié, pensé comme
  jonction (kit du morceau suivant, Id du précédent, doctrine §13), rangé
  juste avant le premier pattern du morceau B. On ne bascule jamais d'un
  plein régime à un autre : plein A → pont → intro B.
- **Bank en 4 × 4** si les morceaux sont courts : 4 patterns = 1 morceau
  (intro, plein, break, sortie), donc 4 morceaux par bank, le pont étant
  la sortie du précédent. Variante de la convention de slots (doctrine §2).
- Une seule chose change à la bascule (doctrine §6, principe 3) : le pont
  garde kick et basse, le pattern suivant change le reste.

## Pièges

- La chaîne est perdue en créant une autre chaîne, en choisissant un pattern
  ou un song, et à l'extinction.
- `RESET` sur `INF` avec `CHANGE` sur `OFF` : le pattern en attente ne part
  jamais.
- `[FUNC] + [YES]` hors écran `[PTN]` fait un temp save, pas une chaîne.
- `[STOP]` laisse sonner les delays et reverbs ; `[STOP]` `[STOP]` les coupe
  presque net.

## À essayer (5 min)

Chaîne 01-02-03-02 en lecture ; pendant le break, choisir 01 à la main et
vérifier qu'on sort de la chaîne à la fin du break.

Source : manuel DT2 OS 1.17, §10.1, §10.7.

## Vidéos

Repérées par les chapitres YouTube (non visionnées en entier) ; la fiche fait foi pour l'OS 1.17.

- [XNB — DIGITAKT II Song Mode & Chain](https://youtu.be/55fCA4d2vNw?t=40) : « Chain » (0:40) · DT2, 2024
- [True Cuckoo — Digitakt 2 Beginner's MEGA TUTORIAL](https://youtu.be/651_lCCJ1-w?t=3831) : « Queue up pattern change » (1:03:51) · DT2, 2024
- [Synthackers — Optimise Your Workflow with Sequencer Page Setup](https://youtu.be/5zCFR5911zY?t=291) : « Pattern Change » (4:51) · DT2, 2024
- [Hexwave — New Conditional Trigs For Easy Hands-Free Transitions](https://youtu.be/DLi1B6ia-_M) (vidéo entière) · DT2, 2024

Ajoutées depuis [[../../../veille-live]] (2026-10-07), non visionnées :

- [3 steps to make your musical transitions more impactful](https://www.youtube.com/watch?v=lqz_ptoYzd4) (vidéo entière) · machine non précisée
- [Gearspace — Live techno transitions](https://gearspace.com/threads/live-techno-transitions.965788/) (forum) · multi-machines, principes seulement
