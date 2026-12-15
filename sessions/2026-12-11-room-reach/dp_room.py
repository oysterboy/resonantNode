"""A short loop for the room: each MIDI track whole on a group of nodes (the same voice doubled), a house beat added,
the loop repeated. Plucked/struck notes absorb the rest after them (the sound decays anyway) to save entries.
Prints the gateway LOAD lines; no port is touched.

  dp_room.py <file.mid> <repeats> <bpm-unused>
"""
import struct
import sys

sys.path.insert(0, "tools/jingle")
import jingle  # noqa: E402
import score  # noqa: E402

path, repeats = sys.argv[1], int(sys.argv[2])
data = open(path, "rb").read()
_fmt, ntracks, div = struct.unpack(">HHH", data[8:14])


def vl(p):
    v = 0
    while True:
        b = data[p]; p += 1; v = (v << 7) | (b & 0x7F)
        if not b & 0x80:
            return v, p


pos, tracks = 14, []
for tr in range(ntracks):
    ln = struct.unpack(">I", data[pos + 4:pos + 8])[0]
    p, end, t, st, opn, notes = pos + 8, pos + 8 + ln, 0, 0, {}, []
    while p < end:
        d, p = vl(p); t += d; b = data[p]
        if b == 0xFF:
            ml, p2 = vl(p + 2); p = p2 + ml
        elif b in (0xF0, 0xF7):
            ml, p2 = vl(p + 1); p = p2 + ml
        else:
            if b & 0x80: st = b; p += 1
            k = st & 0xF0
            if k in (0x80, 0x90):
                key, vel = data[p], data[p + 1]; p += 2
                if k == 0x90 and vel:
                    opn[key] = t
                elif key in opn:
                    notes.append((opn.pop(key), t, key))
            elif k in (0xA0, 0xB0, 0xE0): p += 2
            else: p += 1
    if notes:
        tracks.append(sorted(notes))
    pos += 8 + ln

q = lambda x: round(x * 4 / div)
# The tracks end in a tail of stray events (keys far outside each part): keep each track's own register.
synth, lead, bass = tracks[2], tracks[1], tracks[0]
lead = [n for n in lead if n[2] >= 55]
synth = [n for n in synth if n[2] >= 55]
bass = [n for n in bass if 28 <= n[2] <= 45]
loop = max(q(e) for tr in (synth, lead, bass) for _s, e, _k in tr)
loop = -(-loop // 16) * 16  # whole bars


def mono(notes, shift, inst, absorb):
    """One sounding note at a time (the highest when two start together), then the loop's sequence."""
    seq, at, last = [], 0, None
    for s, e, key in sorted(notes, key=lambda n: (n[0], -n[2])):
        s, e = q(s), max(q(e), q(s) + 1)
        if s < at:
            continue
        if s > at:
            if absorb and seq and seq[-1][0] != 0:
                seq[-1] = (seq[-1][0], seq[-1][1] + s - at)
            else:
                seq.append((0, s - at))
        seq.append((score.fold(key + shift, inst), e - s))
        at = e
    if loop > at:
        seq.append((0, loop - at))
    return seq


def beat(kind):
    if kind == "kick":
        return [(score.parse("k")[0][0], 4)] * (loop // 4)
    return [(0, 2), (score.parse("h")[0][0], 2)] * (loop // 4)


parts = {
    "lead": ("reed", mono(lead, 0, "reed", True)),
    "synth": ("organ", mono(synth, 0, "organ", True)),
    "bass": ("bass", mono(bass, 24, "bass", True)),
    "kick": ("drums", beat("kick")),
    "hat": ("drums", beat("hat")),
}
nodes = {"lead": "R2,R1,R5,R3", "synth": "R4,R8,R7", "kick": "R6", "hat": "R11", "bass": "R9,R10,R12"}
print("# loop=%d sixteenths x%d" % (loop, repeats))
for role, (inst, seq) in parts.items():
    text = score.render(seq * repeats, inst)
    n = len(score.parse(text))
    print("# %-5s %-5s %3d entries: %s" % (role, inst, n, text[:150]), file=sys.stderr)
    assert n <= score.MAX_NOTES, role
    assert score.total_ticks(text) == loop * repeats, role
    for node in nodes[role].split(","):
        for line in jingle.commands_for(node, text):
            print(line)
