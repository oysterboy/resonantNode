#!/usr/bin/env python3
"""
firefly.py: a desk model of Nodes that synchronise like fireflies (docs/research/firefly-sync.md): each node runs
its own clock and emits its call when the clock completes; a valid train heard from a neighbour advances the clock
(Mirollo-Strogatz pulse coupling on a concave charge curve), instead of triggering an answer.

Model only: nothing here is measured. What it takes from the Node as it is (2026-12-18):
- the call lasts --train-ms (375: the stored trill-taper-glide-grain15, notes_manual.md "Tryout signals");
- a listener is deaf for its own call plus a 60 ms tail (decisions/2026-10-09-own-emit-suppression-whole-chirp.md):
  a heard train that overlaps that time is lost;
- heard trains that overlap or touch at a listener merge into one occurrence (step 14: one verdict per chord), which
  is valid only up to --max-occ-ms (450, detection.scalar_max_duration_ms); the verdict comes 20 ms after it ends;
- hearing by distance in steps (~1.9 m): 1 step 98 %, 3 steps and more 7 % (decisions/2026-12-18-onset-per-pitch.md:
  neighbours 100 %, 3+ steps 2-12 %); 2 steps 50 % is a guess, not measured.

The coupling rule (one heard verdict, start s of the occurrence, lag L = now - s):
- the pulse is back-dated by c * L (--lag-comp c, 0..1): the phase the node had then, phi_p, is what the pulse acts on;
- phi_p inside the refractory (own call + --refractory-ms) does nothing;
- charge x = f(phi_p) = ln(1 + (e^b - 1) phi_p) / b (concave for b > 0), x += eps; at x >= 1 the node takes the
  back-dated time as its own beat (no emission now: its next call lands one period after the heard one when c = 1),
  else phi := f^-1(x) moved forward by c * L.

    python tools/sim/firefly.py                                # 12 nodes in a 3 x 4 grid, 10 min
    python tools/sim/firefly.py --layout line --lag-comp 0      # neighbour-only line, no lag compensation
    python tools/sim/firefly.py --burst 6 --dark-ms 8000        # P. carolinus: bursts of 6 beats, then dark
    python tools/sim/firefly.py --sweep lag                     # one table over lag compensation and layouts

Prints: the rounds (emissions closer than 40 % of a period form one), their spread in ms and how many nodes they hold,
in the run's second half; the time until the field first stays locked (every active node in one round within
--lock-ms for 5 rounds); on the line, the round's slope in ms per step (a travelling wave); with --burst, the chains
(a 3 s silence ends one) and the spread of their first and last round.
"""
import argparse
import bisect
import math
import random
import statistics

STEP_MS = 5
TAIL_MS = 60
VERDICT_LAG_MS = 20
MERGE_GAP_MS = 30


def hear_prob(d, two_step):
    """Hearing by distance in steps: 1 -> 0.98, 2 -> two_step (a guess), 3+ -> 0.07, linear between."""
    if d <= 1.0:
        return 0.98
    if d <= 2.0:
        return 0.98 + (two_step - 0.98) * (d - 1.0)
    if d <= 3.0:
        return two_step + (0.07 - two_step) * (d - 2.0)
    return 0.07


def positions(cfg):
    if cfg.layout == "grid":
        cols = cfg.cols
        return [(i % cols, i // cols) for i in range(cfg.nodes)]
    return [(i, 0) for i in range(cfg.nodes)]


class Node:
    def __init__(self, idx, cfg, rng, pos):
        self.idx = idx
        self.cfg = cfg
        self.rng = rng
        self.pos = pos
        self.period = cfg.period_ms * (1.0 + cfg.spread * rng.uniform(-1.0, 1.0))
        self.group = idx % cfg.groups
        self.phi = rng.random()
        self.emits = []           # own call start times
        self.incoming = []        # heard trains not yet in a verdict: (start, end, src)
        self.rest_until = -1
        self.rest_from = -1
        self.beats = 0
        self.pulses = 0
        self.lost_deaf = 0
        self.lost_long = 0
        self.lost_group = 0

    def charge(self, phi):
        b = self.cfg.b
        return math.log(1.0 + (math.exp(b) - 1.0) * phi) / b if b > 0 else phi

    def phase_of(self, x):
        b = self.cfg.b
        return (math.exp(b * x) - 1.0) / (math.exp(b) - 1.0) if b > 0 else x

    def deaf_at(self, start, end):
        """True when [start, end] overlaps one of this node's calls plus the tail."""
        tr = self.cfg.train_ms
        for e in reversed(self.emits):
            if e + tr + TAIL_MS < start - 2 * tr:
                break
            if e < end and start < e + tr + TAIL_MS:
                return True
        return False

    def step(self, now, field):
        if now < self.rest_until:
            return
        self.phi += STEP_MS / self.period
        if self.phi >= 1.0:
            self.phi = 0.0
            self.emits.append(now)
            field.emit(now, self)
            self.beats += 1
            if self.cfg.burst and self.beats >= self.cfg.burst:
                self.beats = 0
                self.rest_from = now
                self.rest_until = now + self.cfg.train_ms + self.cfg.dark_ms + \
                    self.rng.uniform(0, self.cfg.dark_jitter_ms)

    def verdicts(self, now, nodes):
        """Merge heard trains into occurrences; act on each finished one."""
        cfg = self.cfg
        while self.incoming:
            self.incoming.sort()
            kept = []
            # the first occurrence: trains chained by overlap or a gap under MERGE_GAP_MS
            occ = [self.incoming[0]]
            end = occ[0][1]
            for t in self.incoming[1:]:
                if t[0] <= end + MERGE_GAP_MS:
                    occ.append(t)
                    end = max(end, t[1])
                else:
                    kept.append(t)
            if now < end + MERGE_GAP_MS + VERDICT_LAG_MS:
                return   # still open: a later train may join it
            self.incoming = kept
            audible = [t for t in occ if not self.deaf_at(t[0], t[1])]
            if len(audible) < len(occ):
                self.lost_deaf += len(occ) - len(audible)
            if not audible:
                continue
            # re-merge what is left after the deaf trains (they leave a gap in the detector's input)
            audible.sort()
            start, end_a = audible[0][0], max(t[1] for t in audible)
            if end_a - start > cfg.max_occ_ms:
                self.lost_long += 1
                continue
            if now < self.rest_until:
                # P. carolinus: a node in the dark joins a burst it hears, once the minimum dark is over
                if not (cfg.wake and now >= self.rest_from + cfg.wake_after_ms):
                    continue
                src = min((t[2] for t in audible), key=lambda s: dist(self.pos, nodes[s].pos))
                if nodes[src].group != self.group:
                    continue
                self.rest_until = now
                self.phi = (now - start) / self.period   # as if it had called with the heard train
                self.beats = 1
                continue
            # the verdict's pitch: the nearest (loudest) source in the occurrence
            src = min((t[2] for t in audible), key=lambda s: dist(self.pos, nodes[s].pos))
            if nodes[src].group != self.group:
                self.lost_group += 1
                continue
            self.pulse(now, start)

    def pulse(self, now, start):
        cfg = self.cfg
        back = cfg.lag_comp * (now - start) / self.period
        phi_p = self.phi - back
        wrapped = phi_p < 0   # the heard train started before this node's own last call
        if wrapped:
            phi_p += 1.0
        if phi_p * self.period < cfg.train_ms + cfg.refractory_ms:
            return
        self.pulses += 1
        x = self.charge(phi_p) + cfg.eps
        new = back if x >= 1.0 else self.phase_of(x) + back
        if wrapped and new >= 1.0:
            new -= 1.0        # that cycle's call already happened: shift the clock, don't call twice
        self.phi = new


def dist(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


class Field:
    def __init__(self, nodes, cfg, rng):
        self.nodes = nodes
        self.cfg = cfg
        self.rng = rng
        self.p = [[hear_prob(dist(a.pos, b.pos), cfg.two_step) if cfg.layout != "all" else 0.98
                   for b in nodes] for a in nodes]

    def emit(self, now, src):
        for n in self.nodes:
            if n is not src and self.rng.random() < self.p[src.idx][n.idx]:
                n.incoming.append((now, now + self.cfg.train_ms, src.idx))


def run(cfg, seed):
    rng = random.Random(seed)
    pos = positions(cfg)
    nodes = [Node(i, cfg, rng, pos[i]) for i in range(cfg.nodes)]
    field = Field(nodes, cfg, rng)
    end = int(cfg.minutes * 60_000)
    for now in range(0, end, STEP_MS):
        for n in nodes:
            n.step(now, field)
        for n in nodes:
            n.verdicts(now, nodes)
    return nodes, end


def rounds_of(events, gap):
    rounds, cur = [], [events[0]]
    for e in events[1:]:
        if e[0] - cur[-1][0] <= gap:
            cur.append(e)
        else:
            rounds.append(cur)
            cur = [e]
    rounds.append(cur)
    return rounds


def order_parameter(nodes, end, members):
    """Kuramoto's r over the run's second half, sampled every 100 ms: each node's phase read from its own calls
    (linear between two calls); 1 = all in unison, about 1/sqrt(N) when incoherent. Gaps over two periods (a rest)
    are skipped."""
    rs = []
    for t in range(end // 2, end, 100):
        acc = complex(0, 0)
        k = 0
        for n in members:
            e = n.emits
            j = bisect.bisect_right(e, t) - 1
            if j < 0 or j + 1 >= len(e) or e[j + 1] - e[j] > 2 * n.cfg.period_ms:
                continue
            th = 2 * math.pi * (t - e[j]) / (e[j + 1] - e[j])
            acc += complex(math.cos(th), math.sin(th))
            k += 1
        if k >= 2:
            rs.append(abs(acc) / k)
    return statistics.mean(rs) if rs else float("nan")


def analyse(nodes, end, cfg, quiet=False):
    events = sorted((t, n.idx) for n in nodes for t in n.emits)
    if not events:
        return {}
    gap = 0.4 * cfg.period_ms
    res = {}
    if not cfg.burst:
        res["r"] = statistics.mean(order_parameter(nodes, end, [n for n in nodes if n.group == g])
                                   for g in range(cfg.groups))
    if cfg.groups > 1:
        groups = [[e for e in events if nodes[e[1]].group == g] for g in range(cfg.groups)]
    else:
        groups = [events]
    spreads, fulls, sizes, slopes, locks, total = [], 0, [], [], [], 0
    for g, evs in enumerate(groups):
        members = sum(1 for n in nodes if n.group == g)
        rds = rounds_of(evs, gap)
        late = [r for r in rds if r[0][0] >= end / 2]
        total += len(late)
        for r in late:
            sizes.append(len(r) / members)
            if len(r) >= 2:
                spreads.append(r[-1][0] - r[0][0])
            if len({i for _, i in r}) == members and r[-1][0] - r[0][0] <= cfg.lock_ms:
                fulls += 1
            if cfg.layout == "line" and len(r) == members:
                xs = [nodes[i].pos[0] for _, i in r]
                ts = [t for t, _ in r]
                mx, mt = statistics.mean(xs), statistics.mean(ts)
                sxx = sum((x - mx) ** 2 for x in xs)
                slopes.append(abs(sum((x - mx) * (t - mt) for x, t in zip(xs, ts)) / sxx))
        # lock: the first round from which 5 rounds in a row hold every member within lock_ms
        ok = [len({i for _, i in r}) == members and r[-1][0] - r[0][0] <= cfg.lock_ms for r in rds]
        lock = None
        for k in range(len(rds) - 4):
            if all(ok[k:k + 5]):
                lock = rds[k][0][0] / 1000
                break
        locks.append(lock)
    coherent = cfg.burst or res.get("r", 0) >= 0.8   # rounds mean nothing in an incoherent field: they merge
    res["spread"] = statistics.median(spreads) if spreads and coherent else float("nan")
    res["full"] = 100.0 * fulls / total if total else 0.0
    res["size"] = 100.0 * statistics.mean(sizes) if sizes and coherent else float("nan")
    res["lock"] = locks
    res["slope"] = statistics.median(slopes) if slopes else None
    res["per_min"] = max(sum(1 for t, _ in events if m * 60_000 <= t < (m + 1) * 60_000)
                         for m in range(int(cfg.minutes)))
    res["lost"] = (sum(n.lost_deaf for n in nodes), sum(n.lost_long for n in nodes),
                   sum(n.lost_group for n in nodes), sum(n.pulses for n in nodes))
    if cfg.burst:
        chains = rounds_of(events, 3000)
        lengths = [(c[-1][0] - c[0][0]) / 1000 for c in chains]
        firsts, lasts = [], []
        for c in chains:
            rds = rounds_of(c, gap)
            if len(rds) >= 3:
                firsts.append(rds[0][-1][0] - rds[0][0][0])
                lasts.append(rds[-2][-1][0] - rds[-2][0][0])
        res["chains"] = (len(chains), max(lengths), sum(1 for l in lengths if l <= 30),
                         statistics.median(firsts) if firsts else float("nan"),
                         statistics.median(lasts) if lasts else float("nan"))
    if not quiet:
        report(res, cfg)
    return res


def report(res, cfg):
    lock = ", ".join("never" if l is None else "%.0f s" % l for l in res["lock"])
    if "r" in res:
        print("  order parameter r (second half, per pitch group) %.2f" % res["r"])
    print("  second half: round spread median %.0f ms, rounds holding every node within %d ms %.0f %%, "
          "round size %.0f %% of the nodes" % (res["spread"], cfg.lock_ms, res["full"], res["size"]))
    print("  locked from: %s; emissions per minute max %d" % (lock, res["per_min"]))
    d, l, g, p = res["lost"]
    print("  heard trains lost to own deafness %d, occurrences over %d ms %d, other pitch %d; pulses acted on %d" % (
        d, cfg.max_occ_ms, l, g, p))
    if res["slope"] is not None:
        print("  full rounds on the line: |slope| median %.0f ms per step (a wave when well above 0)" % res["slope"])
    if "chains" in res:
        n, mx, ended, f, la = res["chains"]
        print("  chains %d, longest %.1f s, ended within 30 s %d; spread of a chain's first round %.0f ms, "
              "of its last full round %.0f ms" % (n, mx, ended, f, la))


def sweep(cfg):
    """Tables over the main values, three seeds each; the median over seeds per cell."""
    def cell(**kw):
        out = []
        for s in (1, 2, 3):
            c = argparse.Namespace(**{**vars(cfg), **kw})
            nodes, end = run(c, s)
            out.append(analyse(nodes, end, c, quiet=True))
        return out

    def fmt_lock(rs):
        ls = [r["lock"][0] for r in rs]
        locked = [l for l in ls if l is not None]
        return "%d/3, %s" % (len(locked), "%.0f s" % statistics.median(locked) if locked else "-")

    def med(rs, k):
        vals = [r[k] for r in rs if r.get(k) is not None and not (isinstance(r[k], float) and math.isnan(r[k]))]
        return statistics.median(vals) if vals else float("nan")

    if cfg.sweep == "lag":
        print("| layout | lag comp | r | round spread ms | full rounds % | locked (seeds, median time) | slope ms/step |")
        print("|---|---|---|---|---|---|---|")
        for layout in ("all", "grid", "line"):
            for c in (0.0, 0.5, 1.0):
                rs = cell(layout=layout, lag_comp=c)
                sl = med(rs, "slope")
                print("| %s | %.1f | %.2f | %.0f | %.0f | %s | %s |" % (layout, c, med(rs, "r"), med(rs, "spread"), med(rs, "full"),
                                                             fmt_lock(rs), "-" if math.isnan(sl) else "%.0f" % sl))
    elif cfg.sweep == "spread":
        print("| period spread | eps | r | round spread ms | full rounds % | round size % | locked |")
        print("|---|---|---|---|---|---|---|")
        for sp in (0.0, 0.02, 0.05, 0.10):
            for eps in (0.05, 0.15, 0.3):
                rs = cell(spread=sp, eps=eps)
                print("| %.0f %% | %.2f | %.2f | %.0f | %.0f | %.0f | %s |" % (100 * sp, eps, med(rs, "r"), med(rs, "spread"),
                                                                    med(rs, "full"), med(rs, "size"), fmt_lock(rs)))
    elif cfg.sweep == "train":
        print("| call ms | max occurrence ms | r | round spread ms | full rounds % | locked | lost deaf / long per min |")
        print("|---|---|---|---|---|---|---|")
        for tr, mo in ((375, 450), (375, 0), (165, 450), (80, 450)):
            rs = cell(train_ms=tr, max_occ_ms=mo or 10**9)
            dl = statistics.median(r["lost"][0] for r in rs) / cfg.minutes
            ll = statistics.median(r["lost"][1] for r in rs) / cfg.minutes
            print("| %d | %s | %.2f | %.0f | %.0f | %s | %.0f / %.0f |" % (tr, mo or "no limit", med(rs, "r"), med(rs, "spread"),
                                                                 med(rs, "full"), fmt_lock(rs), dl, ll))
    elif cfg.sweep == "burst":
        print("| layout | dark jitter ms | chains | longest s | ended in 30 s | first round spread ms | "
              "last round spread ms |")
        print("|---|---|---|---|---|---|---|")
        for layout in ("all", "grid", "line"):
            for j in (0, 1000, 3000):
                rs = cell(layout=layout, burst=cfg.burst or 6, dark_jitter_ms=j)
                ch = [r["chains"] for r in rs]
                print("| %s | %d | %d | %.1f | %d of %d | %.0f | %.0f |" % (
                    layout, j, sum(c[0] for c in ch), max(c[1] for c in ch), sum(c[2] for c in ch),
                    sum(c[0] for c in ch), statistics.median(c[3] for c in ch), statistics.median(c[4] for c in ch)))
    elif cfg.sweep == "groups":
        print("| layout | groups | r | round spread ms | full rounds % | locked per group | lost to other pitch per min |")
        print("|---|---|---|---|---|---|---|")
        for layout in ("all", "grid"):
            for g in (1, 2):
                rs = cell(layout=layout, groups=g)
                locks = [sum(1 for l in r["lock"] if l is not None) for r in rs]
                print("| %s | %d | %.2f | %.0f | %.0f | %s of %d | %.0f |" % (
                    layout, g, med(rs, "r"), med(rs, "spread"), med(rs, "full"), "/".join(str(x) for x in locks), g,
                    statistics.median(r["lost"][2] for r in rs) / cfg.minutes))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--nodes", type=int, default=12)
    ap.add_argument("--layout", choices=["all", "grid", "line"], default="grid",
                    help="all: everyone hears everyone (98 %%); grid / line: hearing by distance in steps")
    ap.add_argument("--cols", type=int, default=4, help="grid columns")
    ap.add_argument("--two-step", type=float, default=0.5, help="hearing at two steps (not measured)")
    ap.add_argument("--minutes", type=float, default=10)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--period-ms", type=float, default=2000)
    ap.add_argument("--spread", type=float, default=0.02, help="per-node period spread, +- this fraction")
    ap.add_argument("--eps", type=float, default=0.15, help="charge added per heard verdict")
    ap.add_argument("--b", type=float, default=3.0, help="concavity of the charge curve (0 = straight)")
    ap.add_argument("--lag-comp", type=float, default=1.0, help="0..1: how far the pulse is back-dated to the "
                    "heard train's start")
    ap.add_argument("--refractory-ms", type=float, default=400, help="after the own call, pulses do nothing")
    ap.add_argument("--train-ms", type=int, default=375)
    ap.add_argument("--max-occ-ms", type=int, default=450, help="longest valid occurrence (a chord merges)")
    ap.add_argument("--lock-ms", type=int, default=450, help="a round counts as locked within this spread")
    ap.add_argument("--groups", type=int, default=1, help="pitch groups, coupled only within (node i: i %% groups)")
    ap.add_argument("--burst", type=int, default=0, help="beats per burst, then dark (0 = pulse on)")
    ap.add_argument("--dark-ms", type=float, default=8000)
    ap.add_argument("--dark-jitter-ms", type=float, default=1000)
    ap.add_argument("--wake", action="store_true", help="a resting node joins a burst it hears after --wake-after-ms")
    ap.add_argument("--wake-after-ms", type=float, default=4000, help="the minimum dark before a heard train wakes")
    ap.add_argument("--sweep", choices=["lag", "spread", "train", "burst", "groups"])
    cfg = ap.parse_args()
    if cfg.sweep:
        sweep(cfg)
        return
    print("firefly (nodes %d, %s, period %.0f ms +- %.0f %%, eps %.2f, b %.1f, lag comp %.1f, call %d ms, seed %d)" % (
        cfg.nodes, cfg.layout, cfg.period_ms, 100 * cfg.spread, cfg.eps, cfg.b, cfg.lag_comp, cfg.train_ms, cfg.seed))
    nodes, end = run(cfg, cfg.seed)
    analyse(nodes, end, cfg)


if __name__ == "__main__":
    main()
