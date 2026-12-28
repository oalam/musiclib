---
tags: [digitakt, kb, tutos]
theme: Jouer un live sur une DT2 seule, kill switch en fill, peigne verrouillé par trig, breaks découpés à la main (DNcrystal chez EZBot)
lot: 6
ordre: 6
source: "https://www.youtube.com/watch?v=kyYCqoYCWys"
auteur: EZBot (Matthew) et DNcrystal (Drew)
modele: DT2
duree: "1:51:46"
publie: 2024-11-16
transcription: "automatique, anglais"
statut: draft
updated: 2026-12-02
---

# EZBot et DNcrystal — Un live sur une DT2 seule

**En une phrase** : DNcrystal, qui joue ses concerts sur une seule DT2,
ouvre ses projets et montre comment il prépare ses transitions (coupures
programmées en fill, filtre en peigne verrouillé trig par trig), comment
il découpe ses breaks à la main et les accorde au pitch, et comment il
range ses tracks pour ne pas se perdre sur scène.

Source : [The Digitakt II Experience With DNcrystal](https://www.youtube.com/watch?v=kyYCqoYCWys)
· DT2 seule, live stream du 2024-11-16, 1 h 51. Fiche rédigée depuis la
transcription automatique.

Trois limites à garder en tête en lisant :

- C'est un **entretien**, pas un tuto. La fiche ne garde que les onze
  passages où un geste est montré ou décrit : 34 min sur 112, soit 30 %
  de la vidéo. Le reste est listé dans « Passages écartés ».
- Presque **aucune valeur n'est dictée** : DNcrystal montre son écran et
  commente. Les rubriques « À refaire » donnent le geste ; les réglages
  sont à lire à l'image.
- La vidéo n'a que deux chapitres YouTube. Les débuts de section viennent
  de la transcription, précis à **30 secondes** près. Je n'ai lu en entier
  que les passages retenus ; les autres ont été survolés.

Cette fiche complète [[05-ezbot-workflow-semi-improv]] : même sujet (tenir
un live par les patterns et leurs mutes), mais vu par quelqu'un qui écrit
des morceaux structurés et n'utilise ni le perform kit ni la file de mutes.

## Cadre

- **Machine** : une DT2, seule. Un téléphone avec Koala passe par une
  table de mixage, uniquement pour couvrir les changements de projet.
- **Qui parle** : un batteur, guitariste et chanteur, utilisateur de la
  DT1 depuis des années, venu des trackers. Il écrit lentement, des
  morceaux à couplets et refrains, et les rejoue différemment à chaque
  concert.
- **Style** : breaks de jungle et de drum and bass, voix samplées, pads.
  Pas de kick en quatre temps dans le morceau montré.
- **Hors sujet pour nous** : la démonstration du template Hyper FX sur
  Octatrack, et la discussion sur le matériel.

## Plan de la vidéo

| # | Section | Début | Durée | Ce qu'on en tire |
|---|---|---|---|---|
| 1 | État des mutes, projets verrouillés, noms de pattern | [5:42](https://youtu.be/kyYCqoYCWys?t=342) | 4 min | 3 règles de préparation |
| 2 | Le peigne après resample | [20:04](https://youtu.be/kyYCqoYCWys?t=1204) | 2 min | 1 chaîne en deux passes |
| 3 | Les tracks rangées par blocs | [23:09](https://youtu.be/kyYCqoYCWys?t=1389) | 2 min | 1 convention de rangement |
| 4 | Découper un break à la main | [26:50](https://youtu.be/kyYCqoYCWys?t=1610) | 5 min | la méthode, trig par trig |
| 5 | Accorder au pitch, sans time-stretch | [35:39](https://youtu.be/kyYCqoYCWys?t=2139) | 3 min | 1 méthode, 1 variante d'EZBot |
| 6 | Transition : le peigne verrouillé par trig | [52:19](https://youtu.be/kyYCqoYCWys?t=3139) | 4 min | 1 transition d'une mesure |
| 7 | Le kill switch | [56:57](https://youtu.be/kyYCqoYCWys?t=3417) | 4 min | 2 façons de couper sans muter |
| 8 | Changer de projet en concert | [1:05:21](https://youtu.be/kyYCqoYCWys?t=3921) | 2 min | 1 contournement |
| 9 | Structure d'un morceau, écriture par copie | [1:11:59](https://youtu.be/kyYCqoYCWys?t=4319) | 3 min | 1 trame, 1 méthode |
| 10 | Retirer la basse, garder les drums | [1:22:22](https://youtu.be/kyYCqoYCWys?t=4942) | 2 min | 1 alternative au kick coupé |
| 11 | Compresseur et mix | [1:37:06](https://youtu.be/kyYCqoYCWys?t=5826) | 3 min | 1 usage, 1 manque de la DT2 |

Total : 4 + 2 + 2 + 5 + 3 + 4 + 4 + 2 + 3 + 2 + 3 = 34 min.

## Sections

### 1. État des mutes, projets verrouillés, noms de pattern

**Séquence** : [5:42](https://youtu.be/kyYCqoYCWys?t=342) → 9:35

**Ce qu'il dit** : chaque pattern doit arriver avec les mutes prévus pour
lui. Son erreur de scène la plus fréquente est un pattern qui arrive « trop
préparé » : tout est démuté, l'énergie est trop haute et il n'y a plus de
retour naturel. Trois parades.

**À refaire** :

1. Régler les mutes de chaque pattern comme l'état d'entrée voulu, et
   sauver le projet dans cet état.
2. **Verrouiller le projet** une fois prêt. Toute modification demande
   alors de le déverrouiller : on ne peut plus l'écraser par accident
   pendant ou entre deux concerts.
3. Ne pas compter sur « sauver puis recharger » pour revenir en arrière :
   le rechargement rappelle aussi les états de mute, et peut ramener un
   état qui n'est pas celui d'entrée.
4. Écrire l'ordre des démutes dans le **nom du pattern**. Sa notation sur
   DT1 : `1-4+3` signifie « tracks 1 et 4 ensemble, puis la 3 seule au
   cycle suivant ». Le tiret réunit, le plus fait attendre un cycle.

**Sur la DT2** : avec 16 tracks, sa notation ne tient plus dans le nom ;
il dit en chercher une autre et utiliser des esperluettes, sans la
détailler.

**Chez nous** : le point 1 est la règle déjà notée dans
[[05-ezbot-workflow-semi-improv]] section 6 et dans
[[../../fiches/4-set-live/03-mutes]]. Le verrou de projet est à ajouter à
la préparation du live, voir
[[../../fiches/1-cadre/01-projet-sauvegarde]]. La notation des démutes
peut servir si elle se limite aux tracks qui entrent, pas aux seize.

### 2. Le peigne après resample

**Séquence** : [20:04](https://youtu.be/kyYCqoYCWys?t=1204) → 21:36

**Ce qu'il fait** : le filtre en peigne est la nouveauté de la DT2 qu'il
attendait, pour retrouver le son des samplers Akai des années 90 sur les
drums et les voix de jungle. Comme l'emplacement de filtre est unique, il
travaille en deux passes.

**À refaire** :

1. Sur le sample d'origine, nettoyer d'abord : égaliser ou filtrer ce qui
   est boueux.
2. Resampler le résultat.
3. Sur le sample resamplé, mettre le filtre en peigne. L'emplacement de
   filtre est libre puisque le nettoyage est déjà dans le son.

**À lire à l'image** : les réglages du peigne.

**Chez nous** : le peigne comme source de son est détaillé dans
[[04-ezbot-dt2-synthe-patches]]. Ici il sert de couleur sur un break.

### 3. Les tracks rangées par blocs

**Séquence** : [23:09](https://youtu.be/kyYCqoYCWys?t=1389) → 24:40

**Ce qu'il fait** : sur DT1, chaque track avait un rôle fixe (8 la voix,
5 la basse, 6 et 7 les éléments mélodiques, 1 à 4 les drums). Sur DT2, il
raisonne par blocs sur la grille des touches.

**À refaire** :

1. Mettre l'essentiel du morceau, ce qui sera muté et démuté à coup sûr,
   dans le bloc de gauche : tracks 1 à 4 et 9 à 12.
2. Mettre à droite ce qui est facultatif : ce qui est agréable à ajouter
   mais dont l'absence ne gâche pas le morceau.
3. En concert, jouer d'abord le bloc de gauche ; la droite « si on y
   arrive ».

**Chez nous** : la grille des 16 tracks de [[../../../doctrine]] §1 est
fixée par rôle et n'est pas à refaire. L'idée à garder est le tri entre
tracks indispensables et tracks facultatives, à marquer dans le pattern
modèle.

### 4. Découper un break à la main

**Séquence** : [26:50](https://youtu.be/kyYCqoYCWys?t=1610) → 32:02

**Ce qu'il fait** : il n'utilise pas la machine à tranches. Il pose des
trigs et verrouille le point de départ du sample sur chacun, comme sur un
tracker. Dans le morceau montré, tout le premier pattern sort de deux
points de départ dans un même break, limités au kick et aux hats.

**À refaire** :

1. Charger le break entier sur une track, écouter, et écarter la fin avec
   ses fills.
2. Partir d'un pattern d'une page, kick en quatre temps comme repère.
3. Poser un trig, le tenir, et faire défiler le point de départ en
   écoutant (trig tenu + YES pour l'auditionner).
4. Parcourir ainsi tout le sample jusqu'à trouver les « pépites » : un
   fragment qui a déjà son propre mouvement.
5. Construire le rythme avec ce fragment répété, puis ajouter les notes
   fantômes avec le même point de départ.
6. Si un fragment tient trop longtemps, raccourcir sa longueur plutôt que
   de changer de fragment.

**Sa règle** : ne pas chercher à placer un fill, mais écouter ce que le
sample fait déjà et le suivre. Il refait ce tri pour chaque morceau et ne
garde pas de bibliothèque de samples.

**Chez nous** : c'est l'alternative manuelle à
[[../../fiches/3-sons-transitions/10-slice-breaks]]. Elle convient pour un
break en couche sur la track 5 ou une track identité, pas pour le kick.

### 5. Accorder au pitch, sans time-stretch

**Séquence** : [35:39](https://youtu.be/kyYCqoYCWys?t=2139) → 38:57, repris
à [1:01:38](https://youtu.be/kyYCqoYCWys?t=3698) → 1:03:13

**Ce qu'il fait** : il n'utilise jamais la machine Stretch. Il amène le
break au tempo en tournant le pitch, à l'oreille, et tient à l'effet
obtenu : le break monte, les traînes se resserrent, les drums deviennent
nerveux. Il dit y passer de quinze à trente minutes par morceau.

**À refaire** :

1. Poser un trig au début du break, lancer le pattern.
2. Tourner le pitch jusqu'à ce que le break retombe sur le temps au tour
   suivant.
3. Isoler le premier coup du break, vérifier qu'il sonne propre, le
   copier, puis avancer coup par coup.

**Variante d'EZBot** (1:02:40) : charger le break dans une machine qui
suit le tempo par le pitch et non par le stretch, le laisser se caler tout
seul, resampler au tempo, puis découper le resample. DNcrystal répond que
cela suppose des boucles coupées net, ce qui n'est pas son cas.

**Chez nous** : pour estimer la transposition avant de tourner le bouton,
demi-tons = 12 × log2(tempo cible / tempo d'origine). Exemple : un break à
120 BPM joué à 160 demande 12 × log2(160 / 120) = 12 × log2(1,333)
= 12 × 0,415 = 4,98, soit environ +5 demi-tons. À nos tempos (142 à 170),
un break de funk monte donc nettement : c'est l'effet qu'il recherche.

### 6. Transition : le peigne verrouillé par trig

**Séquence** : [52:19](https://youtu.be/kyYCqoYCWys?t=3139) → 56:26

**Ce qu'il fait** : la transition est pour lui le moment qui porte le plus
d'énergie, sur une mesure ou moins ; il la pense comme un batteur qui
change de fill avant le refrain. Celle qu'il ouvre tient sur une page :
le break resamplé passe dans le peigne dont la fréquence descend de trig
en trig, pendant qu'une cymbale crash inversée monte.

**À refaire** :

1. Resampler le break sur une track réservée à la transition.
2. Enregistrer en direct le mouvement de la fréquence du peigne sur la
   page.
3. Repasser sur chaque trig et égaliser les valeurs verrouillées pour que
   les marches soient régulières.
4. Régler la longueur des trigs et le relâchement de l'ampli pour que le
   son s'éteigne de lui-même au moment où le pattern suivant entre.
5. Ajouter sur une autre track une crash inversée qui finit sur le
   premier temps suivant.

**À lire à l'image** : les valeurs de fréquence du peigne par trig, la
longueur des trigs.

**Chez nous** : à ranger avec les effets de transition de la track 15,
[[../../../doctrine]] §5.

### 7. Le kill switch

**Séquence** : [56:57](https://youtu.be/kyYCqoYCWys?t=3417) → 1:00:36

**Ce qu'il fait** : au moment où les cymbales de la transition entrent,
tous les autres sons se taisent, sans qu'il touche aux mutes. Il appelle
cela un kill switch, et le place sur plusieurs tracks.

**À refaire**, première forme (le fill) :

1. Sur la track à faire taire, poser un trig à l'endroit de la coupure.
2. Lui donner la condition FILL.
3. Verrouiller sur ce trig le volume de l'ampli à zéro.
4. En jeu, tenir FILL : la track est monophonique, le trig muet coupe le
   son en cours. Relâcher : le pattern reprend.

**À refaire**, seconde forme (la coupure écrite) :

1. Au milieu d'un break, d'un pad ou d'une voix, poser un trig là où le
   son doit s'arrêter.
2. Verrouiller sur ce trig un volume à zéro (il parle aussi de verrouiller
   un autre sample sur ce trig). La coupure fait alors partie du pattern.

**Limite** : la description de la seconde forme est confuse dans la
transcription (« sur une autre track »). La première est confirmée par
EZBot à l'antenne.

**Sa règle** : une transition marche parce qu'on retire avant de rendre.
Sortir le kick et les hats jusqu'au bout, puis tout le reste, pour que le
pattern suivant reconstruise le groove. Un riser posé par-dessus ne suffit
pas. Le silence est un instrument.

**Chez nous** : voir [[../../fiches/3-sons-transitions/08-fill-conditions]].
C'est le complément de la track de fill de
[[05-ezbot-workflow-semi-improv]] section 11 : là-bas le fill ajoute, ici
il retire.

### 8. Changer de projet en concert

**Séquence** : [1:05:21](https://youtu.be/kyYCqoYCWys?t=3921) → 1:07:23

**Ce qu'il fait** : il garde un projet par morceau ou groupe de morceaux,
et la DT2 coupe le son pendant le chargement. Il couvre le trou avec une
autre source.

**À refaire** :

1. Préparer dans Koala, sur le téléphone, des fragments du morceau en
   cours.
2. Les lancer, faire le fondu vers le téléphone à la table de mixage.
3. Charger le projet suivant, puis faire le fondu inverse.

Avant, il faisait la même chose avec un looper RC-202 : capturer une
boucle, charger, relâcher. Il a essayé une fois de tout mettre dans un
seul projet et dit s'y être perdu.

**Chez nous** : sans objet, le live tient dans un seul projet à cinq
banques. À retenir seulement si un jour un set dépasse un projet.

### 9. Structure d'un morceau, écriture par copie

**Séquence** : [1:11:59](https://youtu.be/kyYCqoYCWys?t=4319) → 1:15:07,
complété à [1:37:38](https://youtu.be/kyYCqoYCWys?t=5858)

**Ce qu'il fait** : sa trame est une intro, une montée, un couplet, une
montée, une coupure d'énergie, puis le sommet juste après. Presque tous
ses morceaux finissent sur le break qu'il aimait depuis le début, dont il
retire les éléments un à un.

**À refaire** :

1. Écrire d'abord un seul pattern qui contient tout ce que le morceau
   aura.
2. Le copier dans le pattern suivant, retirer et modifier.
3. Recommencer : chaque pattern est une variante du précédent, jamais une
   idée neuve. Raisonner en niveau d'énergie, plus haut ou plus bas.
4. Régler les niveaux **avant** de copier : une fois huit patterns
   remplis, corriger un niveau partout est long et risqué.
5. Vider le premier pattern de ce qui n'y a pas sa place.

**Chez nous** : même méthode que
[[../3-recettes-maison/02-maison-progression-par-phrases]]. Le point 4
vaut pour le pattern modèle.

### 10. Retirer la basse, garder les drums

**Séquence** : [1:22:22](https://youtu.be/kyYCqoYCWys?t=4942) → 1:24:26

**Ce qu'il fait** : en passant au pattern suivant, la basse disparaît et
les drums continuent. EZBot relève que c'est l'inverse du geste techno,
où l'on coupe le kick. Ses basses sont une note tenue qui part sur le
kick, pour souligner les drums sans les couvrir.

**Sa règle** : si tout s'entend tout le temps, rien n'a d'impact. Décider
quelle partie ressort à chaque pattern.

**Chez nous** : en techno et en tribe, le grave vient du kick et du
rumble, [[../../../doctrine]] §9 ; retirer le rumble en gardant le kick
est l'équivalent le plus proche. À essayer comme variante de phrase.

### 11. Compresseur et mix

**Séquence** : [1:37:06](https://youtu.be/kyYCqoYCWys?t=5826) → 1:39:40

**Ce qu'il fait** : il engage peu le compresseur, et seulement pour que
tout passe légèrement sous le kick, par le sidechain. Il se sert surtout
du gain de rattrapage pour caler le niveau général avant un concert, parce
qu'il préfère lire des décibels qu'une valeur de 0 à 127.

**Sur la DT2** : ce qui lui manque est l'option de la DT1 qui appliquait
le compresseur et le mixeur à tous les patterns d'un coup. Sur DT2, au
moment du live stream, ces réglages se copient pattern par pattern.
Elektron aurait annoncé l'ajouter ; à vérifier sur l'OS actuel.

**Chez nous** : cohérent avec le kick fantôme en track 16,
[[../../../doctrine]] §10.

## Antisèche

| Besoin | Geste | Section |
|---|---|---|
| Ne pas écraser un projet prêt | verrouiller le projet | 1 |
| Savoir quoi démuter et quand | l'écrire dans le nom du pattern (`1-4+3`) | 1 |
| Peigne sur un son déjà filtré | nettoyer, resampler, puis peigne | 2 |
| Ne pas se perdre dans 16 tracks | indispensable à gauche, facultatif à droite | 3 |
| Découper un break sans tranches | point de départ verrouillé par trig | 4 |
| Amener un break au tempo | pitch à l'oreille, 12 × log2(cible / origine) demi-tons | 5 |
| Transition d'une mesure | peigne descendant par trig + crash inversée | 6 |
| Couper une track sans muter | trig FILL à volume zéro | 7 |
| Écrire les patterns d'un morceau | un pattern complet, copié puis allégé | 9 |
| Faire respirer sans couper le kick | retirer la basse | 10 |

## Passages écartés

- 0:00 → 5:42 : présentations, passage de la DT1 à la DT2.
- 9:35 → 19:32 : un morceau joué en entier, à écouter pour entendre les
  transitions des sections 6 et 7.
- 21:36 → 23:09 : EZBot évoque une commande de la DT2 qui muterait et
  démuterait au changement de pattern ; DNcrystal ne l'utilise pas, ni le
  perform kit. Non dépouillé, voir
  [[../../fiches/4-set-live/04-perform-kit-temp-save]].
- 32:02 → 35:39 et 38:57 → 52:19 : discussion sur le métier de musicien,
  le choix de la DT2, le minimalisme matériel.
- 1:15:07 → 1:22:22 : un morceau en cours d'écriture, joué.
- 1:26:32 → 1:36:36 : démonstration du template Hyper FX sur Octatrack.
- 1:39:40 → 1:41:13 : souhaits sur l'affichage des points de tranche ;
  remarque que la détection de passage par zéro ne lit qu'un canal.
- 1:41:47 → fin : conclusion.

## À essayer (15 min)

1. Sur un pattern existant, poser sur les tracks de hats (6 et 7) un trig
   FILL à volume zéro sur le dernier temps de la mesure. Tenir FILL sur
   la dernière mesure d'une phrase : les hats doivent se taire sans mute.
   (5 min)
2. Sur la track 15, resampler quatre temps du pattern, mettre le peigne,
   enregistrer une descente de fréquence sur une page, égaliser les
   marches. (7 min)
3. Verrouiller le projet de travail, tenter une sauvegarde, vérifier le
   refus. (3 min)
