# Prise en main

Le synthé se joue sur le Mac, dans une app, par des notes MIDI (« Jouer le synthé sur le Mac »).
Un son se règle dans la fenêtre de l'app, au clavier de l'ordinateur, ou
dans son fichier de patch (« Écrire un patch »). On peut aussi lui faire rendre un fichier son
sans l'app, ce qui sert à comparer deux réglages à l'identique et à
mesurer la charge.

Exemple : écouter le patch `stack` (une pile FM, OP 4 module OP 3 qui
module OP 2 qui module OP 1).

```bash
cd miss-tables
cmake --preset default && cmake --build --preset default
~/.cache/miss-tables/build/miss-tables-render patches/essais/stack.json ~/Desktop/stack.wav --os 2
```

Le fichier contient 16 croches graves à 160 BPM puis un accord tenu 2 s,
soit 7 s. L'outil affiche la crête du rendu.

| Option | Effet |
|---|---|
| `--os 1`, `--os 2`, `--os 4` | suréchantillonnage du calcul ; x1 par défaut. Plus haut = moins de repliement dans l'aigu, plus de calcul |
| `--sweep` | la position de matrice glisse du premier au dernier emplacement utilisé sur la durée du rendu |
| `--acid` | à la place de la phrase, 4 mesures de doubles-croches avec notes accentuées et notes liées (patch `slide`) |
| `--tail 6` | ajoute des secondes de silence en fin de rendu, pour laisser finir une queue de résonateur, de delay ou de réverbe |
| `--part2 autre.json` | charge un second patch dans la partie 2, qui rejoue la phrase en canon (« Quoi écouter », « Deux parties ») ; sans effet avec `--acid` |
