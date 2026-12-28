"""Joue un fichier MIDI sur le port virtuel de l'app, a la vitesse voulue.

    ../scripts/.venv/bin/python tools/play_midi.py midi/grieg-op38-7-pedale-2mains.mid --vitesse 0.7

La vitesse etire le temps entre les messages (0.5 = deux fois plus lent) : le
phrase et les velocites du pianiste restent, les notes ne changent pas de
hauteur. Ctrl-C arrete la lecture et coupe les notes tenues.
"""
from __future__ import annotations

import argparse
import sys
import time

import mido

PORT = "miss-tables"  # app/SynthHost.h, virtualPortName


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("fichier")
    parser.add_argument("--vitesse", type=float, default=1.0, help="1.0 = tempo du pianiste, 0.5 = deux fois plus lent")
    parser.add_argument("--port", default=PORT)
    args = parser.parse_args()
    if not 0.05 <= args.vitesse <= 4.0:
        parser.error("--vitesse entre 0.05 et 4.0")
    names = mido.get_output_names()
    match = [n for n in names if args.port in n]
    if not match:
        print(f"port « {args.port} » introuvable (app lancee ?) ; ports : {names}", file=sys.stderr)
        return 1
    mid = mido.MidiFile(args.fichier)
    channels = sorted({m.channel for m in mid if m.type == "note_on"})
    print(f"{args.fichier} : {mid.length / args.vitesse:.0f} s a la vitesse {args.vitesse}, vers {match[0]}")
    with mido.open_output(match[0]) as out:
        try:
            due = time.perf_counter()
            for msg in mid:  # msg.time : secondes depuis le message d'avant
                due += msg.time / args.vitesse
                wait = due - time.perf_counter()
                if wait > 0:
                    time.sleep(wait)
                if not msg.is_meta:
                    out.send(msg)
        except KeyboardInterrupt:
            pass
        finally:
            for ch in channels:
                out.send(mido.Message("control_change", channel=ch, control=123, value=0))
    return 0


if __name__ == "__main__":
    sys.exit(main())
