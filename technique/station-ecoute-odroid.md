---
tags: [technique, home-audio, linux, mpd, odroid]
---

# Station d'écoute Odroid « chamos »

Machine : **Odroid XU4** en boîtier **CloudShell 2**, Ubuntu 16.04 LTS (noyau 3.10.104) sur eMMC, déjà NAS (Samba, NFS) avec MPD préinstallé. 74 Go de musique dans `/data/mpd/music` (jazz, TECHNO, MIX MINIMAL, …). DAC USB **Audiophonics U-SABRE(T)**. Réseau via CPL Freebox. Un seul haut-parleur, donc sortie mono.

Source : chat claude.ai [Station d'écoute musicale avec Odroid et carte son USB](https://claude.ai/chat/f2026ee3-cd84-42fc-b1a9-9d475c67b9e5), 2026-10-27.

## Ce qui est en place

- DAC reconnu comme `card 1: USABRET` une fois branché sur le port USB 2.0 (non détecté sur l'autre port).
- MPD : `audio_output` sur `hw:USABRET,0` avec mixer logiciel ; `bind_to_address "any"` pour l'accès réseau.
- Device ALSA virtuel `mono` dans `/etc/asound.conf` (ttable 0,5 par canal), utilisé par MPD.
- ympd compilé depuis les sources, installé dans `/usr/local/bin/ympd`, service systemd sur le port 8800.
- Firewall iptables en DROP par défaut : ports 8800 (ympd), 6600 (MPD), 5000 / 5353 / 6001-6011 (AirPlay) ouverts et sauvés avec `netfilter-persistent save`.
- `speaker-test` concluant.

## Décisions

- SoundCloud : pas d'API native depuis 2019, donc **AirPlay depuis iPhone / Mac** via shairport-sync.
- Pour des services plus récents (Mopidy, myMPD) : **DietPi sur une microSD neuve**, eMMC conservée intacte.

## À faire

- [ ] Installer shairport-sync sur le device `mono`, avec un script qui arrête MPD quand une session AirPlay démarre.
- [ ] Tester DietPi sur microSD.

#home-audio #mpd #odroid
