# Quoi écouter

Écouter un rendu pour dire s'il est « bon » ne mène pas loin : on ne
sait pas quoi chercher. Cette note donne une grille, la même pour tous
les patchs, qui sépare les défauts du moteur (à corriger) des questions
de goût (à régler). Chaque note de module ajoute ses propres questions
sous « Quoi écouter ».

Pour juger un rendu ou l'app, cinq questions, de la plus grave à la plus
fine :

1. **Clics.** Un « toc » au début ou à la fin d'une note, ou pendant un
   glissement de position : défaut à signaler, avec le patch et la note.
2. **Repliement.** Dans l'aigu, des sons parasites qui descendent quand
   la note monte, ou un grésillement métallique sans rapport avec la
   note. Comparer le même patch en x1 et en x2 : si x2 nettoie, c'est du
   repliement, et il faudra jouer en x2.
3. **Niveau.** Un patch nettement plus fort ou plus faible que les
   autres, un accord de 4 notes qui sature : les marges d'usine sont à
   revoir.
4. **Glissement.** Avec `--sweep` (patchs `glide` et `sync`), le timbre
   doit changer sans marche ni trou de volume.
5. **Plage utile.** La profondeur d'usine (0,5) sonne-t-elle trop sage ou
   trop dure ? Monter une case à 1 dans le patch : si c'est du bruit, la
   plage est trop large ; si ça reste timide, trop étroite.

Avec les filtres et la modulation, le goût se juge aussi. Pour les filtres, une sixième question : la résonance et le drive
sont-ils utilisables sur toute leur course, ou seulement sur un bout ?

## Deux parties

```bash
~/.cache/miss-tables/build/miss-tables-render patches/bass/rolling.json /tmp/deux.wav --os 2 --part2 patches/lead/cri-fm.json
```

`--part2` charge un second patch dans la partie 2. Elle rejoue la ligne
de croches en canon, une croche plus tard et une octave plus haut, puis
tient sa dernière note sur l'accord final. À écouter : les deux timbres
restent distincts, la basse ne perd pas de notes quand le lead entre,
et l'écho du bus est celui du premier patch. Sans effet avec `--acid`.
