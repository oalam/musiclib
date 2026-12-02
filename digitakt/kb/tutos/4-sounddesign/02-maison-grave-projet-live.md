---
tags: [digitakt, kb, tutos]
theme: "Grave sur Mac, ch. 2, le projet Live modèle (transposition en cours) ; fait à ce jour : saturation lourde sans multibande, rack « Trash 3 bandes » (EQ Three dans trois chaînes, Trash sur BODY seul)"
lot: 4
ordre: 2
source: "transposition de [[03-maison-grave-projet-reaper]] §2.4 (version Reaper du 2026-10-30, splitter / joiner et pin connector) ; échange de travail du 2026-11-06"
auteur: Tom (stack, principe), rédaction à vérifier dans Live
modele: DT2
os: "1.17"
stack: [Ableton Live 12 Intro, iZotope Trash Lite, SPAN]
parent: 01-maison-sounddesign-grave-live
statut: draft
updated: 2026-11-06
---

# Grave sur Mac, ch. 2 — Le projet Live modèle

Chapitre 2 du tuto « sound design préparatoire » (lot 4 de [[../_index]]).
Le hub [[01-maison-sounddesign-grave-live]] porte les arbitrages (§0), la stack, les
notions Live et le projet modèle avec son groupe Overbridge (§1, §1.3), les
pièges (§8) et les exercices (§9). Les numéros de section sont ceux du
tuto entier : un renvoi « §n » vise le chapitre n.

**Transposition en cours.** Seul le §2.4 est écrit pour Live. Pour les
§2.0 à §2.3 (construction du projet, pistes, durées au tempo, sidechain)
et le §2.5 (mesure SPAN), la version Reaper [[03-maison-grave-projet-reaper]]
fait encore foi : lire ses gestes avec le glossaire et le tableau
d'équivalence du hub (§1). Elle sera retirée une fois ce chapitre complet.

## 2. Le projet Live modèle

### 2.4 Saturation lourde sans multibande : séparer les bandes dans Live

**Le problème, inchangé.** Trash Lite est monobande : saturé en une pièce,
un kick perd son sub (les harmoniques créées mangent la fondamentale et le
passe-bas qui suit ne rend rien). Il faut que Trash ne voie que le
**corps** du kick, entre le sub et le click.

**Ce qui change par rapport à Reaper.** Reaper faisait le découpage avec
deux effets dédiés (3-Band Splitter, 3-Band Joiner) et le pin connector
pour brancher Trash sur une paire de canaux. Live n'a ni splitter ni
pin connector, et Intro n'a pas de Multiband Dynamics. Le découpage se fait
avec un **Audio Effect Rack à trois chaînes** : chaque chaîne reçoit le
signal entier, un **EQ Three** n'y laisse passer qu'une bande, et le rack
somme les trois chaînes à sa sortie. Le rack fait à la fois le splitter
(les trois EQ Three), le pin connector (Trash posé dans une chaîne ne voit
que sa bande) et le joiner (la somme des chaînes), et ses volumes de
chaînes servent de faders de bandes.

| Reaper (§2.4 de la version Reaper) | Live |
|---|---|
| piste à 6 canaux (Route, Track channels) | rien : le rack porte les bandes |
| JS: 3-Band Splitter, coupures 90-100 Hz et 2-3 kHz | un EQ Three par chaîne, mêmes coupures, deux bandes tuées sur trois |
| bandes sur 1/2, 3/4, 5/6 | chaînes **SUB**, **BODY**, **CLICK** |
| Trash branché sur 3/4 par le pin connector | Trash glissé dans la chaîne BODY, après son EQ Three |
| JS: 3-Band Joiner et ses potards | somme du rack, volumes des chaînes |
| conteneur FX ou preset de chaîne | rack sauvegardé en `.adg` dans la User Library |

**Pourquoi la somme est plate.** EQ Three est un égaliseur à trois bandes
par filtres de croisement : avec les trois gains à 0 dB, il découpe puis
resomme, et le signal ressort tel quel. Trois EQ Three identiques, chacun
ne gardant qu'une bande, donnent à la sortie du rack la même somme que ce
découpage interne. Deux conditions : les **mêmes coupures et la même
pente** dans les trois (d'où les macros du point 6, qui les tiennent
ensemble), et la **compensation de latence** active, pour que la chaîne
BODY, retardée par Trash, retombe en phase avec SUB et CLICK. À contrôler
une fois sur SPAN (point 5), c'est un draft.

**Construction, clic par clic (10 min, une fois).**

1. Piste **KICK**, vue Device. Depuis le navigateur (Audio Effects),
   glisser **EQ Three** juste après l'instrument (Vital, Kick 3 ou
   Drumsynth). Régler **FreqLow** à **100 Hz** (90-100 Hz, sub / corps),
   **FreqHi** à **2,5 kHz** (2-3 kHz, corps / click), et le sélecteur de
   pente sur **48** (dB/oct ; 24 laisse trop de sub dans la chaîne BODY,
   où Trash le saturerait). Les trois gains restent à 0 dB.
2. Sélectionner l'EQ Three (clic sur sa barre de titre), **Cmd+G** : il
   devient un **Audio Effect Rack** à une chaîne. Cliquer le bouton
   **Show/Hide Chains** du rack (à gauche) pour afficher la liste des
   chaînes. Renommer la chaîne **SUB** (clic droit > Rename, ou Cmd+R).
3. Clic droit sur la chaîne SUB > **Duplicate** (Cmd+D), deux fois.
   Renommer les copies **BODY** et **CLICK**. Les trois chaînes ont le
   même EQ Three aux mêmes réglages : c'est le but.
4. **Tuer deux bandes par chaîne** avec les interrupteurs de bande de
   l'EQ Three (L, M, H, sous les gains ; éteint = bande tuée) :
   - SUB : **M et H éteints**, L seul allumé ;
   - BODY : **L et H éteints**, M seul ;
   - CLICK : **L et M éteints**, H seul.

   Contrôle immédiat : rack activé ou bypassé (bouton d'activation en
   haut à gauche du rack), le kick doit sonner pareil. S'il gagne ou perd
   du grave, une bande est allumée dans deux chaînes ou dans aucune.
5. **Contrôle de la somme sur SPAN**, avant Trash. SPAN en fin de piste,
   boucle d'une mesure, **Underlay** pour figer le spectre avec le rack
   bypassé, puis rack activé : les deux courbes doivent se recouvrir,
   sans creux ni bosse à 100 Hz ni à 2,5 kHz. Un creux net au croisement
   veut dire des coupures ou des pentes différentes d'une chaîne à
   l'autre, ou la compensation de latence coupée (menu **Options > Delay
   Compensation**, à laisser coché).
6. **Macros**, pour que les coupures restent identiques. Bouton **Map** du
   rack (en haut, à côté de Show/Hide Macros), cliquer **Macro 1**, puis
   cliquer FreqLow dans chacun des trois EQ Three ; même chose
   **Macro 2** → les trois FreqHi. Ressortir du mode Map, renommer les
   macros `X bas` et `X haut` (clic droit > Rename). Dans la liste des
   mappings (affichée en mode Map), donner aux trois cibles d'une macro
   les **mêmes Min et Max** (par exemple 60 Hz - 200 Hz pour `X bas`,
   1 kHz - 5 kHz pour `X haut`) : sinon les trois FreqLow divergent dès
   qu'on tourne la macro. À partir d'ici, on ne touche plus les EQ Three
   à la main, seulement les macros.
7. **Trash dans BODY.** Cliquer la chaîne **BODY** dans la liste : la vue
   des devices du rack montre son EQ Three. Glisser **Trash** (Plug-ins)
   **à droite de cet EQ Three**, dans la chaîne, pas après le rack. Signe
   d'erreur : Trash apparaît à côté du rack dans la vue Device de la
   piste, au même niveau, au lieu de l'intérieur de BODY. Posé là, il
   sature le kick entier, sub compris, ce qu'on cherchait à éviter.
8. **Régler Trash**, en trois écoutes :
   - **solo SUB** (bouton S de la chaîne) : un sinus propre, rien
     d'autre ; c'est la référence, rien ne s'y pose ;
   - **solo BODY** : doser style, drive et mix de Trash sur le corps seul ;
   - **solos retirés** : doser le résultat avec le **volume de chaîne** de
     BODY (le fader de la liste des chaînes), et celui de **CLICK** si le
     click ressort trop après la saturation. Le volume de SUB reste à 0 dB.

   Mapper ensuite **Macro 3** → Drive de Trash, **Macro 4** → Mix de
   Trash, **Macro 5** → volume de la chaîne BODY (clic droit sur le fader
   de chaîne > Map to Macro 5) : la famille se dose depuis la face du rack.
9. **CLICK, optionnel** : un **Saturator** léger (courbe Analog Clip,
   Drive 1-3 dB) après l'EQ Three de CLICK, ou un second Trash à faible
   mix ; c'est l'équivalent du second étage de la version Reaper. **SUB
   reste sans effet** : le sub ne se sature pas, il se garde.
10. **Sauvegarder** : icône disquette en haut du rack, nom
    **`Trash 3 bandes`**, rangé dans la User Library (Presets > Audio
    Effects > Audio Effect Rack). Un rack sauvegardé garde l'état de Trash
    dans le preset. On le retrouve depuis le navigateur pour BASS et
    RUMBLE.

Le rack se place en tête de la chaîne de sortie du kick, avant l'Auto
Filter passe-haut 28 Hz et le Saturator de garde ([[04-maison-grave-kick]]
§3.4). Pour un kick-sub ou un tok tribe propre, désactiver le rack (son
bouton d'activation) plutôt que de le retirer : la piste garde son
réglage pour la bank suivante.

Même rack pour la basse mid, et pour le rumble si le drive de Trash
dépasse 20 dB ; seules les coupures changent, par les macros `X bas` et
`X haut`. C'est le « multi-étages » de Sara Landry (doctrine §3), avec
Live Intro et des plug-ins gratuits.

**Le creux à 100 Hz.** Le piège constaté dans Reaper le 2026-10-30 sur un
kick Kick 3 reste valable : un creux dans le spectre au croisement, qui
disparaît quand on bypasse Trash, vient de Trash qui creuse le corps
(style « scoopé », filtres du module, mélange dry / wet déphasé), pas du
découpage. Deux leviers : changer de style ou baisser le mix de Trash
vers 30-40 % ; ou monter **`X bas`** de 100 à **140-150 Hz**, pour que le
thump (100-150 Hz) reste dans la chaîne SUB, propre, Trash ne travaillant
que le haut du corps. Le second est le plus simple quand le thump compte,
ce qui est le cas d'un kick tribe ; grâce à la macro, les trois EQ Three
bougent ensemble.

**Variante en groupe, SUB / BODY.** L'équivalent Live de la variante en
dossier de Reaper : deux pistes dans un groupe (Cmd+G), le kick rendu sur
les deux, une coupure par piste. Elle n'a plus d'intérêt ici : le rack
fait la même chose sur une seule piste sans rendu préalable, et Intro
plafonne à 16 pistes (hub §1.3). À garder pour le cas où une chaîne SUB et
une chaîne BODY doivent partir vers deux tracks différentes de la DT2.

**Hors Live Intro.** Live Standard ajoute Multiband Dynamics, qui ne charge
pas de plug-in tiers par bande, donc ne remplace pas ce rack pour Trash.
La version payante de Trash est elle-même multibande (trois bandes, un
réglage par bande) : c'est l'argument d'achat si Trash Lite ne suffit plus
un jour.

## Liens

[[01-maison-sounddesign-grave-live]] · [[03-maison-grave-projet-reaper]] ·
[[04-maison-grave-kick]] · [[05-maison-grave-rumble]] · [[07-maison-grave-basse]]

#digitakt #kb #tutos #sounddesign
