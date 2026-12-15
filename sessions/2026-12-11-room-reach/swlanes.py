"""Lanes (one-note lines) per track of a MIDI file inside a bar window; optionally write the chosen lanes as a new
monophonic MIDI file (one track per lane) for jingle.py --midi.

  swlanes.py <in.mid> <bar_from> <bar_to>                       # list the lanes
  swlanes.py <in.mid> <bar_from> <bar_to> <out.mid> <bpm> t.l,t.l,...   # write lanes (track.lane) in that order
"""
import struct, sys

src, b0, b1 = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
data = open(src, "rb").read()
_fmt, ntracks, div = struct.unpack(">HHH", data[8:14])
bar = div * 4
lo, hi = b0 * bar, b1 * bar


def vl(p):
    v = 0
    while True:
        b = data[p]; p += 1; v = (v << 7) | (b & 0x7F)
        if not b & 0x80:
            return v, p


pos, notes, drums = 14, {}, []
for tr in range(ntracks):
    ln = struct.unpack(">I", data[pos + 4:pos + 8])[0]
    p, end, t, st, opn = pos + 8, pos + 8 + ln, 0, 0, {}
    while p < end:
        d, p = vl(p); t += d; b = data[p]
        if b == 0xFF:
            ml, p2 = vl(p + 2); p = p2 + ml
        elif b in (0xF0, 0xF7):
            ml, p2 = vl(p + 1); p = p2 + ml
        else:
            if b & 0x80: st = b; p += 1
            k, ch = st & 0xF0, st & 0x0F
            if k in (0x80, 0x90):
                key, vel = data[p], data[p + 1]; p += 2
                if ch == 9:
                    if k == 0x90 and vel and lo <= t < hi:
                        drums.append((t - lo, key))
                    continue
                if k == 0x90 and vel:
                    opn[key] = t
                elif key in opn:
                    s = opn.pop(key)
                    if lo <= s < hi:
                        notes.setdefault(tr, []).append((s - lo, min(t, hi) - lo, key))
            elif k in (0xA0, 0xB0, 0xE0): p += 2
            else: p += 1
    pos += 8 + ln

q = lambda x: round(x * 4 / div)  # sixteenths
lanes = {}
for tr, ns in sorted(notes.items()):
    ls = []
    for s, e, key in sorted(ns, key=lambda n: (n[0], -n[2])):  # at a chord, the top note takes the first lane
        s, e = q(s), max(q(e), q(s) + 1)
        for l in ls:
            if l[-1][1] <= s:
                l.append((s, e, key)); break
        else:
            ls.append([(s, e, key)])
    lanes[tr] = ls

# The drum track as one tick line: a sixteenth per hit, cymbal highest, then snare, then the rest (GM keys).
CYMBAL, SNARE = {49, 51, 52, 55, 57, 59}, {37, 38, 39, 40}
TICK = {"cym": 100, "snare": 98, "other": 93}  # E7, D7, A6: short and high, what a small speaker clicks best
hits = {}
for t, key in drums:
    s = q(t)
    kind = "cym" if key in CYMBAL else "snare" if key in SNARE else "other"
    rank = {"cym": 0, "snare": 1, "other": 2}[kind]
    if s not in hits or rank < hits[s][0]:
        hits[s] = (rank, TICK[kind])
lanes["D"] = [[(s, s + 1, hits[s][1]) for s in sorted(hits)]]

if len(sys.argv) < 6:
    print("drum hits:", len(drums), "ticks:", len(hits))
    for tr, ls in lanes.items():
        for i, l in enumerate(ls):
            ks = [k for _, _, k in l]
            print("%2d.%-2d n=%3d keys %d-%d mean %.0f first@%d" % (tr, i, len(l), min(ks), max(ks), sum(ks) / len(ks), l[0][0] // 16))
    sys.exit()

out, bpm, picks = sys.argv[4], int(sys.argv[5]), sys.argv[6].split(",")
total = (b1 - b0) * 16


def varlen(v):
    b = [v & 0x7F]; v >>= 7
    while v: b.insert(0, (v & 0x7F) | 0x80); v >>= 7
    return bytes(b)


tpq = 4  # 4 file ticks per quarter = sixteenths
trks = []
tempo = round(60e6 / bpm)
meta = b"\x00\xff\x51\x03" + tempo.to_bytes(3, "big") + b"\x00\xff\x2f\x00"
trks.append(meta)
for pick in picks:
    tr, li = pick.split(".")
    tr = tr if tr == "D" else int(tr)
    ev, at = b"", 0
    for s, e, key in lanes[tr][int(li)]:
        ev += varlen(s - at) + bytes([0x90, key, 100]); ev += varlen(e - s) + bytes([0x80, key, 0]); at = e
    # an inaudible guard so every lane ends on the same tick is not needed: midi.py pads to the longest lane
    ev += varlen(max(0, total - at)) + b"\xff\x2f\x00"
    trks.append(ev)
with open(out, "wb") as f:
    f.write(b"MThd" + struct.pack(">IHHH", 6, 1, len(trks), tpq))
    for t in trks:
        f.write(b"MTrk" + struct.pack(">I", len(t)) + t)
print("wrote", out, len(picks), "lanes,", b1 - b0, "bars at", bpm, "bpm")
