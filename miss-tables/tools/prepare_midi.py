"""Prepare une interpretation MAESTRO pour miss-tables : canal 13, silence de tete retire,
une version seche (pedale ignoree) et une version ou la pedale forte (CC 64) est cuite
dans la duree des notes. Chacune sort aussi en `-2mains` : main droite sur le canal de la
partie 1, main gauche sur celui de la partie 2. MAESTRO ne dit pas quelle main joue quoi :
le partage est estime (voir `hands`)."""
import sys
import mido

VOICES = 16
TPQ, TEMPO = 960, 500000  # 1 tick = 0,52 ms
CHANNEL = 13  # canal par defaut de la partie 1 (host/Parts.h), main droite
CHANNEL_LEFT = 14  # canal par defaut de la partie 2, main gauche
CHORD_S = 0.03  # frappes a moins de 30 ms : un meme accord
SPAN = 14  # empan confortable d'une main, en demi-tons (une neuvieme)


def read(path):
    """Renvoie (notes [(debut, fin, hauteur, velocite)], pedale [(instant, enfoncee)])."""
    t, held, notes, pedal = 0.0, {}, [], []
    for msg in mido.MidiFile(path):
        t += msg.time
        if msg.type == "note_on" and msg.velocity > 0:
            if msg.note in held:
                s, v = held.pop(msg.note)
                notes.append((s, t, msg.note, v))
            held[msg.note] = (t, msg.velocity)
        elif msg.type in ("note_off", "note_on") and msg.note in held:
            s, v = held.pop(msg.note)
            notes.append((s, t, msg.note, v))
        elif msg.type == "control_change" and msg.control == 64:
            pedal.append((t, msg.value >= 64))
    for n, (s, v) in held.items():
        notes.append((s, t, n, v))
    return sorted(notes), pedal


def bake(notes, pedal):
    """Prolonge chaque note relachee pedale enfoncee jusqu'au lever de pedale,
    ou jusqu'a la refrappe de la meme touche."""
    ups, down, state = [], [], False
    for t, on in pedal:
        if on != state:
            (down if on else ups).append(t)
            state = on
    spans = list(zip(down, ups + [float("inf")] * (len(down) - len(ups))))
    out = []
    for s, e, n, v in notes:
        for d, u in spans:
            if d <= e < u:
                e = u if u != float("inf") else e
                break
        out.append([s, e, n, v])
    last = {}
    for note in out:  # refrappe : la note d'avant s'arrete 1 ms plus tot
        prev = last.get(note[2])
        if prev is not None and prev[1] > note[0] - 0.001:
            prev[1] = max(prev[0] + 0.001, note[0] - 0.001)
        last[note[2]] = note
    return [tuple(n) for n in out]


def hands(notes):
    """Estime la main de chaque note (True = gauche), dans l'ordre de `notes`.

    Les frappes simultanees forment un accord, coupe en deux a la hauteur qui
    l'eloigne le moins de la position courante de chaque main (les graves a
    gauche) ; un empan de plus d'une neuvieme dans une main coute cher. Chaque
    main suit ensuite ce qu'elle vient de jouer. Un croisement de mains a
    l'interieur d'un accord n'est pas vu.
    """
    pitches = sorted(n for _, _, n, _ in notes)
    mid = pitches[len(pitches) // 2]
    left_c, right_c = mid - 12.0, mid + 12.0
    order = sorted(range(len(notes)), key=lambda i: (notes[i][0], notes[i][2]))
    out = [False] * len(notes)
    i = 0
    while i < len(order):
        j = i
        while j < len(order) and notes[order[j]][0] - notes[order[i]][0] < CHORD_S:
            j += 1
        group = sorted(order[i:j], key=lambda k: notes[k][2])
        ps = [notes[k][2] for k in group]
        best, best_cost = 0, float("inf")
        for k in range(len(ps) + 1):
            lo, hi = ps[:k], ps[k:]
            cost = sum(abs(p - left_c) for p in lo) + sum(abs(p - right_c) for p in hi)
            for side in (lo, hi):
                if side and side[-1] - side[0] > SPAN:
                    cost += 10.0 * (side[-1] - side[0] - SPAN)
            if cost < best_cost:
                best, best_cost = k, cost
        for k in group[:best]:
            out[k] = True
        if best > 0:
            left_c += 0.5 * (sum(ps[:best]) / best - left_c)
        if best < len(ps):
            right_c += 0.5 * (sum(ps[best:]) / (len(ps) - best) - right_c)
        i = j
    return out


def stats(notes):
    ev = sorted([(s, 1) for s, *_ in notes] + [(e, -1) for _, e, *_ in notes], key=lambda x: (x[0], x[1]))
    cur = peak = 0
    over = 0.0
    prev = ev[0][0]
    for t, d in ev:
        if cur > VOICES:
            over += t - prev
        prev = t
        cur += d
        peak = max(peak, cur)
    dur = ev[-1][0] - ev[0][0]
    return peak, over, dur


def write(notes, path, left=None):
    t0 = min(s for s, *_ in notes) - 0.5
    ev = []
    for i, (s, e, n, v) in enumerate(notes):
        ch = (CHANNEL_LEFT if left is not None and left[i] else CHANNEL) - 1
        ev.append((s - t0, 1, mido.Message("note_on", channel=ch, note=n, velocity=v)))
        ev.append((e - t0, 0, mido.Message("note_off", channel=ch, note=n, velocity=0)))
    ev.sort(key=lambda x: (x[0], x[1]))
    track = mido.MidiTrack([mido.MetaMessage("set_tempo", tempo=TEMPO, time=0)])
    tick = 0
    for t, _, msg in ev:
        now = round(mido.second2tick(t, TPQ, TEMPO))
        track.append(msg.copy(time=now - tick))
        tick = now
    mid = mido.MidiFile(ticks_per_beat=TPQ)
    mid.tracks.append(track)
    mid.save(path)


src, stem = sys.argv[1], sys.argv[2]
notes, pedal = read(src)
vel = sorted(v for *_, v in notes)
print(f"{stem.split('/')[-1]} : {len(notes)} notes, velocites {vel[0]}-{vel[-1]} (mediane {vel[len(vel)//2]}), {sum(1 for _, on in pedal if on)} messages de pedale enfoncee")
left = hands(notes)  # sur les notes tenues par les doigts ; la version pedale garde le meme partage
lp = sorted(n for (_, _, n, _), l in zip(notes, left) if l)
rp = sorted(n for (_, _, n, _), l in zip(notes, left) if not l)
print(f"  mains   : gauche {len(lp)} notes ({lp[0]}-{lp[-1]}, mediane {lp[len(lp)//2]}), droite {len(rp)} notes ({rp[0]}-{rp[-1]}, mediane {rp[len(rp)//2]})")
for label, ns in (("sec", notes), ("pedale", bake(notes, pedal))):
    peak, over, dur = stats(ns)
    write(ns, f"{stem}-{label}.mid")
    write(ns, f"{stem}-{label}-2mains.mid", left)
    print(f"  {label:7} : {dur:6.1f} s, polyphonie max {peak:3d}, {over:5.1f} s au-dessus de {VOICES} voix ({100*over/dur:.0f} %)")
