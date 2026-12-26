"""The field timeline: every node's own events (calls played, trains heard, rests, moves of its note), collected one
node at a time through the gateway, on one time axis, with chains and a page.

  python tools/bench/fieldtimeline.py record --gateway E0=COM12 --nodes R1,R2,R3,R4,R5,R6,R7 --minutes 30 --out <dir>
  python tools/bench/fieldtimeline.py report <dir>        (again from events.csv, e.g. with another --gap)
  python tools/bench/fieldtimeline.py compare <dir> <dir> ... [--layout "R1=0.75,0;R2=0,1.2;..."] [--out cmp.txt]

record asks each node in turn `RB EVENTS <next> 64` (NET <node> ...); a reply whose event count does not match is asked
again from the same seq, so nothing is lost while a node's log (256 events) holds it. Why not a live stream: seven
nodes sending their log lines by radio at once lost 6-8 of every 9 frames (2026-12-08). Each reply carries the node's
clock (`now=`); the smallest PC-minus-node difference seen is taken as that node's offset (the radio only adds delay),
so the events land on the PC's clock within a few tens of ms. A node whose clock went back has rebooted: it gets a new
offset and is read from its first event again (record.txt counts the reboots; events between the last reply and the
reboot are gone with the node's log).

Writes events.csv (t = PC seconds, node, seq, node_ms, kind, how, hz, ref), report.txt (chains and answers per call)
and timeline.html (one row per node, a dot per call coloured by its note, heard trains as ticks, rests and moves
marked). Needs a Node image with RB EVENTS (2026-12-08). Kinds: A answer (ref = the note it answered; how = a: its own
call again, nobody was heard after it), I idle call, B a beat of the firefly clock, C a call on an operator's word (how
= c: RB CALL, t: self-test), H heard (how = Behavior's decision: c answered, o out of reach, y yielded, d declined, r rest, b busy, f refractory,
w an answer already waiting, s self-suppressed), R rest, M move (how = g glide, w wander, s scatter, e seed).
Chains and answers are read from the calls A, I and C; beats are counted on their own, since a field on one clock would
be one endless chain (fireflysync.py reads them). Images before 2026-12-26 log beats and operator calls as A.
"""
import argparse
import colorsys
import csv
import html
import os
import re
import sys
import time

CALLS = "AIC"  # calls that open or continue a chain
PLAYED = "AICB"  # everything a node plays

FIELDS = ["t", "node", "seq", "node_ms", "kind", "how", "hz", "ref"]


def record(a):
    import serial

    nodes = a.nodes.split(",")
    os.makedirs(a.out, exist_ok=True)
    port = a.gateway.split("=")[1]
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, 115200, 0.05
    s.dtr = False
    s.rts = False
    s.open()
    nxt = {n: 0 for n in nodes}  # 0: start from what the node holds now
    offset, last_now = {}, {}
    path = os.path.join(a.out, "events.csv")
    new = not os.path.exists(path)
    f = open(path, "a", newline="", encoding="utf-8")
    w = csv.writer(f)
    if new:
        w.writerow(FIELDS)
    end = time.time() + a.minutes * 60
    stats = {n: {"asks": 0, "ok": 0, "events": 0, "lost": 0, "reboots": 0} for n in nodes}
    print("recording %s for %.0f min into %s" % (",".join(nodes), a.minutes, a.out), flush=True)
    while time.time() < end:
        for n in nodes:
            st = stats[n]
            st["asks"] += 1
            frm = nxt[n] if nxt[n] else 1
            s.reset_input_buffer()
            s.write(("NET %s RB EVENTS %d 64\n" % (n, frm)).encode())
            head, evs, t_head = None, [], None
            buf, stop = b"", time.time() + a.wait
            while time.time() < stop:
                buf += s.read(4096)
                while b"\n" in buf:
                    raw, buf = buf.split(b"\n", 1)
                    line = raw.decode("utf-8", "replace").strip()
                    m = re.match(r"NET reply from=(\S+) seq=\d+ part=\d+ (.*)", line)
                    if not m or m.group(1) != n:
                        if ("reply from=%s " % n) in line and " done parts=" in line:
                            stop = 0
                        continue
                    text = m.group(2)
                    if text.startswith("RB EVENTS"):
                        head = dict(re.findall(r"(\w+)=(\S+)", text))
                        t_head = time.time()
                    elif text.startswith("EV "):
                        for item in text[3:].split(";"):
                            p = item.split(",")
                            if len(p) == 6:
                                evs.append(p)
            if head is None:
                continue
            now_node = int(head["now"])
            if now_node < last_now.get(n, 0):
                # The node rebooted: its clock and its event count start over. A new offset, and its log from the start.
                st["reboots"] += 1
                offset.pop(n, None)
                last_now[n] = now_node
                if nxt[n]:
                    nxt[n] = 1
                print("%s rebooted, up %.0f s" % (n, now_node / 1000.0), flush=True)
                continue
            last_now[n] = now_node
            off = t_head - now_node / 1000.0
            offset[n] = min(offset.get(n, off), off)
            if len(evs) != int(head["count"]):
                continue  # a lost frame: ask again from the same seq
            st["ok"] += 1
            if nxt[n] == 0 and int(head["next"]) > 1 and not a.backlog:
                # First contact: start at what comes next, not the node's whole history.
                nxt[n] = int(head["next"])
                continue
            if int(head["oldest"]) > frm:
                st["lost"] += int(head["oldest"]) - frm
            for seq, ms, kind, how, hz, ref in evs:
                w.writerow(["%.3f" % (offset[n] + int(ms) / 1000.0), n, seq, ms, kind, how, hz, ref])
                st["events"] += 1
            f.flush()
            nxt[n] = int(evs[-1][0]) + 1 if evs else int(head["next"])
        if a.quiet_every:
            time.sleep(a.quiet_every)
    s.close()
    with open(os.path.join(a.out, "record.txt"), "a", encoding="utf-8") as r:
        for n in nodes:
            r.write("%s asks=%d ok=%d events=%d lost=%d reboots=%d offset=%.3f\n" % (
                n, stats[n]["asks"], stats[n]["ok"], stats[n]["events"], stats[n]["lost"], stats[n]["reboots"],
                offset.get(n, 0)))
    print(open(os.path.join(a.out, "record.txt"), encoding="utf-8").read())
    report(a.out, a.gap)


def load(d):
    rows = list(csv.DictReader(open(os.path.join(d, "events.csv"), encoding="utf-8")))
    for r in rows:
        r["t"] = float(r["t"])
        r["hz"] = int(r["hz"])
        r["ref"] = int(r["ref"])
    rows.sort(key=lambda r: r["t"])
    return rows


def chains(calls, gap):
    """Calls closer than `gap` seconds belong to one chain."""
    out, cur = [], []
    for c in calls:
        if cur and c["t"] - cur[-1]["t"] > gap:
            out.append(cur)
            cur = []
        cur.append(c)
    if cur:
        out.append(cur)
    return out


def report(d, gap=3.0):
    rows = load(d)
    if not rows:
        print("no events")
        return
    calls = [r for r in rows if r["kind"] in CALLS]
    ch = chains(calls, gap)
    nodes = sorted({r["node"] for r in rows})
    lines = []
    span = (rows[-1]["t"] - rows[0]["t"]) / 60.0
    lines.append("%d events, %d calls (%d idle, %d answers) over %.1f min, %d nodes" % (
        len(rows), len(calls), sum(1 for c in calls if c["kind"] == "I"), sum(1 for c in calls if c["kind"] == "A"),
        span, len(nodes)))
    beats = sum(1 for r in rows if r["kind"] == "B")
    if beats:
        lines.append("%d firefly beats, not in the chains below (tools/bench/fireflysync.py reads them)" % beats)
    if ch:
        sizes = sorted(len(c) for c in ch)
        voices = sorted(len({x["node"] for x in c}) for c in ch)
        durs = sorted(c[-1]["t"] - c[0]["t"] for c in ch)
        med = lambda v: v[len(v) // 2]
        lines.append("chains (calls < %.1f s apart): %d; calls per chain median %d max %d; nodes per chain median %d "
                     "max %d; length median %.1f s max %.1f s" % (gap, len(ch), med(sizes), sizes[-1], med(voices),
                                                                   voices[-1], med(durs), durs[-1]))
        # Answers per call: answers whose ref matches a call heard just before (within 2 s), per call.
        per = []
        for i, c in enumerate(calls):
            n = sum(1 for x in calls[i + 1:i + 12] if x["kind"] == "A" and 0 < x["t"] - c["t"] <= 2.0
                    and x["node"] != c["node"])
            per.append(n)
        if per:
            lines.append("answers within 2 s of a call: mean %.2f; share of calls with 0 / 1 / 2+ answers: %d / %d / "
                         "%d %%" % (sum(per) / len(per), 100 * per.count(0) // len(per), 100 * per.count(1) // len(per),
                                    100 * sum(1 for p in per if p >= 2) // len(per)))
    for n in nodes:
        mine = [r for r in rows if r["node"] == n]
        k = lambda kind: sum(1 for r in mine if r["kind"] == kind)
        dec = {}
        for r in mine:
            if r["kind"] == "H":
                dec[r["how"]] = dec.get(r["how"], 0) + 1
        moves = {}
        for r in mine:
            if r["kind"] == "M":
                moves[r["how"]] = moves.get(r["how"], 0) + 1
        played = "idle %d, answers %d" % (k("I"), k("A"))
        played += "".join(", %s %d" % (name, k(kind)) for kind, name in (("B", "beats"), ("C", "operator")) if k(kind))
        lines.append("%s: %s, heard %d (%s), rests %d, moves %s" % (
            n, played, k("H"), " ".join("%s%d" % kv for kv in sorted(dec.items())), k("R"),
            " ".join("%s%d" % kv for kv in sorted(moves.items())) or "0"))
    text = "\n".join(lines)
    open(os.path.join(d, "report.txt"), "w", encoding="utf-8").write(text + "\n")
    print(text)
    page(d, rows, nodes, ch)


def metrics(rows, gap, layout):
    """One experiment's numbers: trains (chains, build speed, fullness), talking over, groups, travel."""
    m = {}
    if not rows:
        return m
    t0, t1 = rows[0]["t"], rows[-1]["t"]
    mins = max((t1 - t0) / 60.0, 1e-6)
    nodes = sorted({r["node"] for r in rows})
    calls = [r for r in rows if r["kind"] in CALLS]
    m["minutes"] = mins
    m["calls/min"] = len(calls) / mins
    m["idle/min"] = sum(1 for c in calls if c["kind"] == "I") / mins
    m["beats/min"] = sum(1 for r in rows if r["kind"] == "B") / mins
    ch = chains(calls, gap)
    med = lambda v: sorted(v)[len(v) // 2] if v else 0
    p90 = lambda v: sorted(v)[int(len(v) * 0.9)] if v else 0
    m["chains/min"] = len(ch) / mins
    m["calls/chain med"] = med([len(c) for c in ch])
    m["calls/chain p90"] = p90([len(c) for c in ch])
    m["nodes/chain med"] = med([len({x["node"] for x in c}) for c in ch])
    m["chain s med"] = med([c[-1]["t"] - c[0]["t"] for c in ch])
    long5 = [c[4]["t"] - c[0]["t"] for c in ch if len(c) >= 5]
    m["s to 5th call"] = med(long5)
    per = []
    over = 0
    for i, c in enumerate(calls):
        per.append(sum(1 for x in calls[i + 1:i + 12] if x["kind"] == "A" and 0 < x["t"] - c["t"] <= 2.0
                       and x["node"] != c["node"]))
        if i > 0 and c["t"] - calls[i - 1]["t"] < 0.4 and calls[i - 1]["node"] != c["node"]:
            over += 1
    m["answers/call"] = sum(per) / len(per) if per else 0
    m["calls 2+ answers %"] = 100.0 * sum(1 for x in per if x >= 2) / len(per) if per else 0
    m["overlap %"] = 100.0 * over / len(calls) if calls else 0
    m["rests/node/h"] = sum(1 for r in rows if r["kind"] == "R") / len(nodes) / (mins / 60)
    for how, name in (("g", "glides"), ("w", "wanders"), ("s", "scatters")):
        m[name + "/node/h"] = sum(1 for r in rows if r["kind"] == "M" and r["how"] == how) / len(nodes) / (mins / 60)
    # Groups: each node's note from its moves and calls, sampled every 10 s; notes within 250 Hz chain into a group.
    note, counts, changes, prev = {}, [], 0, None
    i = 0
    t = t0
    while t <= t1:
        while i < len(rows) and rows[i]["t"] <= t:
            r = rows[i]
            if r["kind"] in PLAYED + "M" and r["hz"]:
                note[r["node"]] = r["hz"]
            i += 1
        xs = sorted(note.values())
        g = 0
        for k, x in enumerate(xs):
            if k == 0 or x - xs[k - 1] > 250:
                g += 1
        if len(note) == len(nodes):
            counts.append(g)
            if prev is not None and g != prev:
                changes += 1
            prev = g
        t += 10
    m["groups mean"] = sum(counts) / len(counts) if counts else 0
    m["group changes/h"] = changes / (mins / 60)
    if layout:
        hops, reach = [], []
        for c in ch:
            first = c[0]["node"]
            far = 0.0
            for a, b in zip(c, c[1:]):
                if a["node"] != b["node"] and a["node"] in layout and b["node"] in layout:
                    hops.append(dist(layout[a["node"]], layout[b["node"]]))
                if b["node"] in layout and first in layout:
                    far = max(far, dist(layout[first], layout[b["node"]]))
            if len(c) > 1:
                reach.append(far)
        m["hop m mean"] = sum(hops) / len(hops) if hops else 0
        m["chain reach m med"] = med(reach)
    return m


def dist(a, b):
    return ((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) ** 0.5


def compare(dirs, gap, layout_text, out):
    layout = {}
    for part in filter(None, (layout_text or "").split(";")):
        n, xy = part.split("=")
        x, y = xy.split(",")
        layout[n.strip()] = (float(x), float(y))
    cols = []
    for d in dirs:
        cols.append((os.path.basename(os.path.normpath(d)).replace("2026-12-08-timeline-", ""), metrics(load(d), gap,
                                                                                                     layout)))
    keys = []
    for _, m in cols:
        for k in m:
            if k not in keys:
                keys.append(k)
    w = max(len(k) for k in keys) + 2
    lines = ["".ljust(w) + "".join(name[:12].rjust(13) for name, _ in cols)]
    for k in keys:
        lines.append(k.ljust(w) + "".join(("%.2f" % m.get(k, 0)).rjust(13) for _, m in cols))
    text = "\n".join(lines)
    print(text)
    if out:
        open(out, "w", encoding="utf-8").write(text + "\n")


def colour(hz, lo, hi):
    x = 0 if hi <= lo else (hz - lo) / (hi - lo)
    r, g, b = colorsys.hls_to_rgb(0.62 - 0.62 * x, 0.5, 0.75)
    return "#%02x%02x%02x" % (int(r * 255), int(g * 255), int(b * 255))


def page(d, rows, nodes, ch):
    t0, t1 = rows[0]["t"], rows[-1]["t"]
    hzs = [r["hz"] for r in rows if r["kind"] in PLAYED + "M" and r["hz"]]
    lo, hi = (min(hzs), max(hzs)) if hzs else (0, 1)
    px_s = 12  # pixels per second
    width = int((t1 - t0) * px_s) + 120
    row_h = 34
    height = row_h * len(nodes) + 40
    y = {n: 30 + i * row_h for i, n in enumerate(nodes)}
    marks = []
    for c in ch:
        x0 = 80 + (c[0]["t"] - t0) * px_s
        x1 = 80 + (c[-1]["t"] - t0) * px_s
        marks.append('<rect x="%.1f" y="18" width="%.1f" height="%d" class="chain"/>' % (x0 - 3, max(6, x1 - x0 + 6),
                                                                                      height - 26))
    for r in rows:
        x = 80 + (r["t"] - t0) * px_s
        yy = y[r["node"]]
        tip = html.escape("%s %s %s %d Hz%s t=%.1f s" % (r["node"], r["kind"], r["how"], r["hz"],
                                                       (" answers %d" % r["ref"]) if r["ref"] else "", r["t"] - t0))
        if r["kind"] in PLAYED:
            shape = ('<circle cx="%.1f" cy="%d" r="%d" fill="%s"%s><title>%s</title></circle>' % (
                x, yy, 4 if r["kind"] == "B" else 6, colour(r["hz"], lo, hi), ' class="idle"' if r["kind"] == "I" else "", tip))
        elif r["kind"] == "H":
            shape = '<line x1="%.1f" x2="%.1f" y1="%d" y2="%d" class="heard h-%s"><title>%s</title></line>' % (
                x, x, yy + 8, yy + 13, html.escape(r["how"]), tip)
        elif r["kind"] == "R":
            shape = '<rect x="%.1f" y="%d" width="%.1f" height="4" class="rest"><title>%s</title></rect>' % (
                x, yy - 14, 8 * px_s, tip)
        else:
            shape = '<text x="%.1f" y="%d" class="move" fill="%s">%s<title>%s</title></text>' % (
                x, yy - 9, colour(r["hz"], lo, hi), html.escape(r["how"]), tip)
        marks.append(shape)
    labels = "".join('<text x="8" y="%d" class="label">%s</text>' % (y[n] + 4, html.escape(n)) for n in nodes)
    ticks = "".join('<text x="%.1f" y="12" class="tick">%d s</text>' % (80 + s * px_s, s)
                    for s in range(0, int(t1 - t0) + 1, 30))
    report_text = html.escape(open(os.path.join(d, "report.txt"), encoding="utf-8").read())
    doc = """<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Field Timeline</title>
<style>
:root { --bg: #f4f6f5; --fg: #17201c; --muted: #5c6863; --line: #d3dbd7; --chain: #e3ece8; }
@media (prefers-color-scheme: dark) { :root { --bg: #111614; --fg: #e3eae6; --muted: #97a49e; --line: #2b3531;
  --chain: #1b2622; color-scheme: dark; } }
body { background: var(--bg); color: var(--fg); font: 14px/1.5 system-ui, sans-serif; margin: 0;
  padding: 16px max(16px, env(safe-area-inset-left, 0px)); }
pre { white-space: pre-wrap; font: 12px ui-monospace, Consolas, monospace; color: var(--muted); }
.wrap { overflow-x: auto; border: 1px solid var(--line); background: var(--bg); }
.label { fill: var(--fg); font: 600 13px system-ui; } .tick { fill: var(--muted); font: 11px system-ui; }
.chain { fill: var(--chain); } .idle { stroke: var(--fg); stroke-width: 2; }
.heard { stroke: var(--muted); stroke-width: 1.5; } .h-c { stroke: var(--fg); } .h-o { stroke-dasharray: 2 2; }
.rest { fill: #c0392b; } .move { font: 700 11px system-ui; }
</style>
<h1 style="font-size:1.3rem;margin:0 0 6px">Field timeline</h1>
<p style="margin:0 0 10px;color:var(--muted)">One row per node. Dots: calls, coloured by note (blue low, red high),
ringed = idle call, small = a beat of the firefly clock. Ticks below: trains heard (dark = answered, dashed = out of reach). Red bar: a rest. Letters: the
note moved (g glide, w wander, s scatter, e seed). Shaded: a chain. Hover for details.</p>
<pre>%s</pre>
<div class="wrap"><svg width="%d" height="%d">%s%s%s</svg></div>
""" % (report_text, width, height, "".join(marks[:len(ch)]), labels + ticks, "".join(marks[len(ch):]))
    open(os.path.join(d, "timeline.html"), "w", encoding="utf-8").write(doc)
    print(os.path.join(d, "timeline.html"))


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    r = sub.add_parser("record")
    r.add_argument("--gateway", required=True)
    r.add_argument("--nodes", required=True)
    r.add_argument("--minutes", type=float, default=30)
    r.add_argument("--out", required=True)
    r.add_argument("--wait", type=float, default=2.5, help="seconds to wait for one node's reply")
    r.add_argument("--quiet-every", type=float, default=0, help="seconds to pause after each round of nodes")
    r.add_argument("--backlog", action="store_true", help="also take what each node logged before the start")
    r.add_argument("--gap", type=float, default=3.0)
    c = sub.add_parser("compare")
    c.add_argument("dirs", nargs="+")
    c.add_argument("--gap", type=float, default=3.0)
    c.add_argument("--layout", default="", help="node=x,y in metres, ';'-separated")
    c.add_argument("--out", default="")
    p = sub.add_parser("report")
    p.add_argument("dir")
    p.add_argument("--gap", type=float, default=3.0, help="seconds between calls that end a chain")
    a = ap.parse_args()
    if a.cmd == "record":
        record(a)
    elif a.cmd == "compare":
        compare(a.dirs, a.gap, a.layout, a.out)
    else:
        report(a.dir, a.gap)


if __name__ == "__main__":
    main()
