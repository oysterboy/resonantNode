#!/usr/bin/env python3
"""Does a call travel from neighbour to neighbour (BEH-014)? Drives native-fieldsim, which runs the firmware's own
ResonantBehavior, over rooms described by who hears whom, and reads its emissions.

A room is a layout and three numbers: the share of pairs that hear each other one, two and three or more steps apart.
A pair either hears or does not (as in the tryout room, docs/lab/2026-12-21-tryout.md); one that hears misses a call
with --miss percent. Every room is drawn several times (--rooms), each with its own seed.

  travel.py check  --sim PROGRAM                 the tryout's b-rc5 against its logs
  travel.py travel --sim PROGRAM [--kick S]      settings x rooms on a line; without --kick any node may start
Options: --nodes 16 --layout line|grid --rooms 20 --hours 1, --hears 100/10/0 ... (some rooms), --set name=value ...
(one setting instead of the list; it starts from b-rc5)
"""
import argparse
import concurrent.futures as cf
import csv
import math
import os
import random
import statistics as st
import subprocess
import sys
import tempfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
PRESET = os.path.join(ROOT, "tools/bench/presets/tryout-b-rc5.preset")
CALL_MS = 375  # the trill of b-rc5: ten pulses of 25 to 15 ms with 15 ms gaps, then the 25 ms step
MAX_DURATION_MS = 550
TRYOUT = {"R1": (2, 0), "R2": (0, 0), "R3": (0, 2), "R4": (2, 2), "R5": (1, 1), "R6": (2, 4), "R7": (0, 4),
          "R8": (1, 3), "R9": (0, 6), "R10": (2, 6), "R11": (1, 5), "R12": (1, 7)}  # x 0.95 m


def layout(kind, n):
    if kind == "line":
        return [(i, 0) for i in range(n)]
    side = math.isqrt(n)
    return [(i % side, i // side) for i in range(n)]


def hearing(pos, unit, shares, miss, rng):
    """Percent per listener and speaker: a pair hears (100 - miss) or not at all, drawn by its distance in steps."""
    rows = []
    for a in pos:
        row = []
        for b in pos:
            steps = math.dist(a, b) / unit
            share = 0 if a is b else shares[0] if steps < 1.45 else shares[1] if steps < 2.45 else shares[2]
            row.append(100 - miss if rng.random() * 100 < share else 0)
        rows.append(row)
    return rows


def run(job):
    sim, pos, unit, shares, miss, sets, hours, seed, kick, extra = job
    rng = random.Random(seed)
    with tempfile.TemporaryDirectory() as d:
        hear, out = os.path.join(d, "hear.txt"), os.path.join(d, "out.csv")
        with open(hear, "w") as f:
            for row in hearing(pos, unit, shares, miss, rng):
                f.write(" ".join(map(str, row)) + "\n")
        cmd = [sim, "--nodes", str(len(pos)), "--hours", str(hours), "--seed", str(seed), "--hear", hear, "--preset",
               PRESET, "--train-ms", str(CALL_MS), "--max-duration", str(MAX_DURATION_MS), "--emissions", out]
        for s in sets:
            cmd += ["--set", s]
        if kick:
            cmd += ["--kick", str(kick)]
        cmd += extra
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
        with open(out) as f:
            rows = sorted((int(r["ms"]), int(r["node"]), r["idle"] == "1") for r in csv.DictReader(f))
    return rows


def chains_of(rows, gap_ms=3000):
    chains = []
    for r in rows:
        if chains and r[0] - chains[-1][-1][0] < gap_ms:
            chains[-1].append(r)
        else:
            chains.append([r])
    return chains


def field(rows, hours):
    """The figures the preset logs give, on the simulation's emissions."""
    chains = chains_of(rows)
    t = [r[0] for r in rows]
    answers = [sum(1 for u in t[i + 1 : i + 40] if u - x <= 2000) for i, x in enumerate(t)]
    quiet = 1 - sum(c[-1][0] - c[0][0] + CALL_MS for c in chains) / (hours * 3.6e6)
    overlap = sum((i > 0 and x - t[i - 1] < CALL_MS) or (i + 1 < len(t) and t[i + 1] - x < CALL_MS)
                  for i, x in enumerate(t)) / max(1, len(t))
    return {"calls/min": len(rows) / hours / 60, "calls/chain": st.median(len(c) for c in chains),
            "nodes/chain": st.median(len({r[1] for r in c}) for c in chains),
            "chain s": st.median((c[-1][0] - c[0][0]) / 1000 for c in chains), "answers in 2 s": st.mean(answers),
            "overlap %": 100 * overlap, "quiet %": 100 * quiet}


def travel(rows, pos):
    """Per chain: how far the call got, whether it went outwards in order, how often a node repeated, how many
    sounded at once. Distance is counted from the node that started it."""
    res = []
    for c in chains_of(rows):
        first = {}
        for ms, node, _ in c:
            first.setdefault(node, ms)
        start = c[0][1]
        far = max(math.dist(pos[start], p) for p in pos)
        reach = max(math.dist(pos[start], pos[n]) for n in first)
        order = sorted(first, key=first.get)
        # In order: a node calls for the first time only after a node one step nearer to it in space did
        near_before = [min(math.dist(pos[n], pos[m]) for m in order[:i]) <= 1.45 for i, n in enumerate(order) if i]
        t = [r[0] for r in c]
        together = [sum(1 for u in t if x - CALL_MS < u <= x) for x in t]
        res.append({"reach": reach / far, "nodes": len(first) / len(pos), "stepwise": st.mean(near_before or [0]),
                    "calls": len(c) / len(first), "together": max(together), "crowd": st.mean(k > 2 for k in together),
                    "s": (c[-1][0] - c[0][0]) / 1000, "len": len(first)})
    return res


def pool(jobs):
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        return list(ex.map(run, jobs))


def check(a):
    pos = list(TRYOUT.values())
    print("logged, three runs of 40 min    calls/min 124  calls/chain 74-77  nodes/chain 12  chain 15-17 s  "
          "answers in 2 s 8.2-8.3  overlap 79-80 %  quiet 53-56 %")
    for name, shares in (("calibrated 85/26/2", (85, 26, 2)), ("the quiet pairs 65/22/2", (65, 22, 2)),
                         ("everyone hears", (100, 100, 100))):
        jobs = [(a.sim, pos, 2.0, shares, a.miss, [], 0.67, s, 0, []) for s in range(1, a.rooms + 1)]
        f = [field(r, 0.67) for r in pool(jobs)]
        print("%-30s  " % name + "  ".join("%s %.1f" % (k, st.median(x[k] for x in f)) for k in f[0]))


SETTINGS = {
    "b-rc5 as it is": [],
    "chain 15, hold-off": ["hold_off_pct=100"],
    "pass on once": ["chain_length=2", "start_chance_pct=100", "answer_spread_ms=0", "rest_ms=16000"],
    "once, spread 300": ["chain_length=2", "start_chance_pct=100", "answer_spread_ms=300", "spread_shrinks=0",
                         "rest_ms=16000"],
    "twice": ["chain_length=3", "start_chance_pct=100", "answer_spread_ms=0", "rest_ms=16000"],
    "twice, spread 300": ["chain_length=3", "start_chance_pct=100", "answer_spread_ms=300", "spread_shrinks=0",
                          "rest_ms=16000"],
}
ROOMS = {"100/0/0": (100, 0, 0), "100/10/0": (100, 10, 0), "100/25/2": (100, 25, 2), "90/10/0": (90, 10, 0),
         "85/26/2": (85, 26, 2), "100/50/10": (100, 50, 10)}


def travels(a):
    pos = layout(a.layout, a.nodes)
    settings = {"given": a.set} if a.set else SETTINGS
    print("%s of %d, %d rooms x %.1f h, %d %% of heard calls missed, %s" % (
        a.layout, a.nodes, a.rooms, a.hours, a.miss, "node 1 starts every %d s" % a.kick if a.kick else "any node starts"))
    print("%-20s %-10s %7s %7s %7s %9s %10s %9s %8s %7s" % (
        "setting", "hears", "chains", "to end", "nodes", "reach", "stepwise", "calls/node", "crowded", "s"))
    extra = ["--set", "call_again=%d" % a.repeat, "--set", "call_again_after_ms=%d" % a.repeat_after] if a.repeat else []
    if a.spells:
        extra += ["--spells", "%d:%d" % (a.miss, a.spells)]
    jobs, keys = [], []
    rooms = {h: tuple(map(int, h.split("/"))) for h in a.hears} if a.hears else ROOMS
    for name, sets in settings.items():
        for room, shares in rooms.items():
            keys.append((name, room))
            jobs += [(a.sim, pos, 1.0, shares, 0 if a.spells else a.miss, sets, a.hours, s, a.kick, extra) for s in range(1, a.rooms + 1)]
    runs = pool(jobs)
    for i, (name, room) in enumerate(keys):
        r = [x for rows in runs[i * a.rooms : (i + 1) * a.rooms] for x in travel(rows, pos)]
        go = [x for x in r if x["len"] > 1] or r
        print("%-20s %-10s %7d %6.0f%% %6.0f%% %8.0f%% %9.0f%% %10.1f %7.0f%% %7.1f" % (
            name, room, len(r), 100 * st.mean(x["reach"] > 0.99 for x in r), 100 * st.mean(x["nodes"] for x in r),
            100 * st.mean(x["reach"] for x in r),
            100 * st.mean(x["stepwise"] for x in go), st.mean(x["calls"] for x in go),
            100 * st.mean(x["crowd"] for x in go), st.median(x["s"] for x in go)))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("what", choices=("check", "travel"))
    p.add_argument("--sim", required=True)
    p.add_argument("--nodes", type=int, default=16)
    p.add_argument("--layout", choices=("line", "grid"), default="line")
    p.add_argument("--rooms", type=int, default=20)
    p.add_argument("--hours", type=float, default=1.0)
    p.add_argument("--miss", type=int, default=2)
    p.add_argument("--kick", type=int, default=0)
    p.add_argument("--repeat", type=int, default=0, help="behavior.call_again: again up to N times if no call was heard after the own")
    p.add_argument("--repeat-after", type=int, default=1200, help="behavior.call_again_after_ms")
    p.add_argument("--spells", type=int, default=0, help="the missed share comes in deaf spells of about this many ms")
    p.add_argument("--hears", nargs="*", default=[])
    p.add_argument("--set", nargs="*", default=[])
    a = p.parse_args()
    a.sim = os.path.abspath(a.sim)
    (check if a.what == "check" else travels)(a)
    return 0


if __name__ == "__main__":
    sys.exit(main())
