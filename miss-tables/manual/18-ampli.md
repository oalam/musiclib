# Ampli

Dernier étage de la voix : une enveloppe ADSR règle le niveau de la voix
entière, après les filtres. Le niveau de chaque opérateur se règle en
amont (« Opérateurs »), sa place dans la stéréo aussi (`opN.pan`).

Une note accentuée sort plus fort (« Voix et jeu », `accent.amount`).

## Réglages

| Nom | Rôle | Plage | Défaut |
|---|---|---|---|
| `amp.attack`, `amp.decay`, `amp.sustain`, `amp.release` | enveloppe d'ampli de la voix | comme ci-dessus | 0.002, 0.2, 1, 0.05 |
| `amp.level` | niveau de la voix | 0 à 1 | 0.8 |
