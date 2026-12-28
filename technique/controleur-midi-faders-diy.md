---
tags: [technique, diy, midi, controleur, electronique]
---

# Contrôleur MIDI 16 faders DIY (inspiré de l'OXI E16)

Point de départ : l'[OXI Instruments E16](https://www.thomann.fr/oxi_instruments_e16.htm) (16 encodeurs push à anneaux LED, OLED, MIDI TRS, USB-C, Bluetooth, 444 €). Après deux itérations le cahier des charges a changé : **16 faders linéaires en façade** plutôt que des encodeurs, **pas de Bluetooth**, une **barre de LED horizontale par fader**. Budget composants ~115 €.

Source : chat claude.ai [OXI Instruments E16 DIY version](https://claude.ai/chat/1f610e12-5304-4568-b008-d74605263f0d), 2026-10-27.

## Itération 1 (écartée) : clone à encodeurs

ESP32-S3, 16 encodeurs push Bourns PEC11R, expanders MCP23017, anneaux LED SK6812 mini, OLED, firmware OpenDeck. ~128-135 € de composants, PCB chez JLCPCB. Alternatives notées : breakouts Pimoroni, Teensy 4.1, boîtier alu. Point d'attention : timing de rafraîchissement des LED sur ESP32.

## Itération 2 (retenue) : faders

| Bloc | Choix | Note |
| --- | --- | --- |
| MCU | Raspberry Pi Pico (RP2040) | USB MIDI natif, pas de Bluetooth à gérer |
| Faders | 16 × Bourns PTA6043-2015 (linéaires) | longueur 60 ou 100 mm à trancher |
| Lecture analogique | multiplexeur CD74HC4067 | 16 voies vers une entrée ADC |
| Retour visuel | 16 barres de 8 LED SK6812 | une barre horizontale par fader |
| Sortie MIDI | USB (+ TRS si usage DT2 autonome) | la DT2 n'est pas hôte USB : prévoir DIN/TRS, voir [[../digitakt/kb/fiches/2-patterns/02-midi-config]] |

Faders non motorisés, donc **soft takeover** obligatoire en firmware : la barre de LED indique la valeur cible, le fader ne reprend la main qu'en la croisant.

## À faire

- [ ] Choisir la course des faders : 60 mm (compact) ou 100 mm (précision).
- [ ] Bouton par fader (mute / select) ou non.
- [ ] Puis : schéma électrique, BOM finale, PCB.

#diy #midi #controleur
