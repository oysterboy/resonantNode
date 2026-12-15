"""Glass 'Opening' for the room: the running lane dealt note by note round a ring of nodes, the inner lane over two
nodes, the bass on one. Prints the gateway lines (LOAD parts) per node; no port is touched.

  glass_room.py <file.mid> <ring nodes,> <inner nodes,> <bass node>
"""
import os
import struct
import sys

sys.path.insert(0, "tools/jingle")
import jingle  # noqa: E402
import score  # noqa: E402

path, ring, inner, bass = sys.argv[1], sys.argv[2].split(","), sys.argv[3].split(","), sys.argv[4]
data = open(path, "rb").read()
_fmt, ntracks, div = struct.unpack(">HHH", data[8:14])


def vl(p):
    v = 0
    while True:
        b = data[p]; p += 1; v = (v << 7) | (b & 0x7F)
        if not b & 0x80:
            return v, p


pos, notes, tempo = 14, [], None
for tr in range(ntracks):
    ln = struct.unpack(">I", data[pos + 4:pos + 8])[0]
    p, end, t, st, opn = pos + 8, pos + 8 + ln, 0, 0, {}
    while p < end:
        d, p = vl(p); t += d; b = data[p]
        if b == 0xFF:
            ml, p2 = vl(p + 2)
            if data[p + 1] == 0x51 and tempo is None:
                tempo = int.from_bytes(data[p2:p2 + 3], "big")
            p = p2 + ml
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
    pos += 8 + ln
bpm = round(60e6 / tempo) if tempo else 120
q = lambda x: round(x * 4 / div)
lanes = []
for s, e, key in sorted(notes, key=lambda n: (n[0], -n[2])):
    s, e = q(s), max(q(e), q(s) + 1)
    for lane in lanes:
        if lane[-1][1] <= s:
            lane.append((s, e, key)); break
    else:
        lanes.append([(s, e, key)])
total = max(l[-1][1] for l in lanes)


def deal(lane, nodes):
    """Note i of the lane to node i mod len(nodes): each node's own (start, end, key) list."""
    out = {n: [] for n in nodes}
    for i, nt in enumerate(lane):
        out[nodes[i % len(nodes)]].append(nt)
    return out


def seq(lane, instrument):
    s, at = [], 0
    for st, e, key in lane:
        if st > at:
            s.append((0, st - at))
        s.append((score.fold(key, instrument), e - st))
        at = e
    if total > at:
        s.append((0, total - at))
    return s


plan = {}
for n, l in deal(lanes[0], ring).items():
    plan[n] = ("pluck", l)
for n, l in deal(lanes[1], inner).items():
    plan[n] = ("pluck", l)
plan[bass] = ("bass", [nt for lane in lanes[2:] for nt in lane])
plan[bass] = ("bass", sorted(plan[bass][1]))
print("# bpm=%d ticks=%d seconds=%.0f lanes=%s" % (bpm, total, total * 15.0 / bpm, [len(l) for l in lanes]))
for node, (inst, lane) in plan.items():
    text = score.render(seq(lane, inst), inst)
    n = len(score.parse(text))
    print("# %-4s %-6s %3d entries %4d chars" % (node, inst, n, len(text)), file=sys.stderr)
    assert n <= score.MAX_NOTES, node
    assert score.total_ticks(text) == total, node
    for line in jingle.commands_for(node, text):
        print(line)
