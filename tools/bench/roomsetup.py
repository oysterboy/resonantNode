"""One command per room setup: mute, back to the stored params, the setup's preset whole plus each node's start pitch,
every value read back, then unmute one node per second.

  python tools/bench/roomsetup.py <one|two|three|shift|firefly|firefly-r|mute> --gateway COM14
         [--nodes R1,...] [--set a=b,c=d] [--preset name] [--muted] [--rounds 3] [--log f] [--dry]

Why the whole preset and not only what differs: PARAM LOAD brings back only the stored values, so a value another
setup set live stays unless this setup sets it again; every preset here is a full capture. Why the start pitches here:
output.hop_rotation is per node and presets carry no per-node value (nodepreset.py leaves it out); the splits below
give every node a same-pitch neighbour in the room's layout (bench sessions/2026-12-11-room-reach/layout.txt). Each
node's onset table is not sent: it is stored on the node (kept in tools/bench/presets/onset-tables-2026-12-19.json).

The exchange is tools/bench/netparams.py: one PARAM DUMP per node, only the differing values sent, a second dump to
confirm, up to --rounds. A node not confirmed stays muted and is listed; the others are unmuted a second apart, never
all at once. --set adds or overrides live values for this run (e.g. behavior.firefly_coupling_pct=30); --preset runs
another preset in a setup's place with that setup's start pitches (e.g. firefly --preset tryout-firefly-rc1). --muted leaves
every node muted. --dry prints the plan without opening the port. Every line sent and every reply goes to the log
(default: the newest bench session, roomsetup_<setup>_<date-time>.log).
"""
import argparse
import os
import re
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import netparams  # noqa: E402
import nodepreset  # noqa: E402

ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
NODES = ["R%d" % i for i in range(1, 13)]


def roster_rotations(path=os.path.join(ROOT, "src", "app", "NodeRoster.h")):
    """{name: hop rotation} from the firmware's roster, the start pitch a node boots with."""
    text = open(path, encoding="utf-8").read()
    return {m.group(1): int(m.group(2)) for m in re.finditer(r'\{0x[0-9A-Fa-f]+ULL,\s*"(\w+)",\s*(\d+)\}', text)}


def split(*groups):
    return {n: k for k, ns in enumerate(groups) for n in ns}


# Owner 2026-12-19: the two- and three-group splits mixed so each node has a same-pitch neighbour (the roster's
# alternation is kept for the setups without groups).
SETUPS = {
    "one": ("tryout-b-rc5", None),
    "two": ("tryout-g-rc6", split(["R1", "R2", "R3", "R6", "R9", "R11"], ["R4", "R5", "R7", "R8", "R10", "R12"])),
    "three": ("tryout-f-rc6", split(["R2", "R3", "R6", "R10"], ["R5", "R8", "R9", "R12"], ["R1", "R4", "R7", "R11"])),
    "shift": ("tryout-0-rc6", None),
    # The firefly variants as the owner saved them 2026-12-19; tryout-firefly-rc1 (coupling 15) by --preset.
    "firefly": ("tryout-firefly-rc2", None),
    "firefly-r": ("tryout-firefly-r-rc1", None),
}


def plan(setup, nodes, extras, preset=None):
    """{node: {path: value}} for this setup: preset (the setup's own, or another by name), start pitch, extras,
    output.silent 1 last."""
    own, groups = SETUPS[setup]
    preset = preset or own
    values = nodepreset.split_cmds(nodepreset.read_preset(preset)[1])[0]
    rot = groups or roster_rotations()
    out = {}
    for n in nodes:
        v = dict(values)
        if n in rot:
            v["output.hop_rotation"] = rot[n]
        v.update(extras)
        v["output.silent"] = 1
        out[n] = v
    return out


def run(link, setup, nodes, extras=None, rounds=3, muted=False, unmute_gap_s=1.0, say=print, preset=None):
    """Set every node up; returns the nodes left muted because a value was not confirmed."""
    bad = []
    if setup == "mute":
        for n in nodes:
            wrong = link.apply(n, {"output.silent": 1}, rounds)
            say("%s %s" % (n, "muted" if not wrong else "MUTE NOT CONFIRMED"))
            if wrong:
                bad.append(n)
        return bad
    for n, values in plan(setup, nodes, extras or {}, preset).items():
        muted_ok = link.set(n, "output.silent", 1)
        if not link.load(n):
            if not muted_ok:
                # Neither the mute nor the reload answered: unreachable now (off, out of radio range). Value by value
                # it would cost minutes of timeouts; it is listed instead, and plays whatever it played.
                say("%s UNREACHABLE (no answer to mute or PARAM LOAD), not set" % n)
                bad.append(n)
                continue
            link.note("%s PARAM LOAD not confirmed" % n)
        if "output.hop_rotation" in values:
            # A node seeds its start pitch only when the rotation or the number of pitches changes (syncBaseBin in
            # ResonantNodeApp.cpp): one step off first, so the same setup run twice still puts every node back.
            link.set(n, "output.hop_rotation", int(values["output.hop_rotation"]) + 1, tries=1)
        wrong = netparams.sync(link, n, values, rounds)
        say("%s %s" % (n, "ok (%d values)" % len(values) if not wrong else "LEFT MUTED " + netparams.describe(wrong, values)))
        if wrong:
            bad.append(n)
    if not muted:
        for n in nodes:  # one by one, a second apart: no all-node unison start
            if n in bad:
                continue
            if link.apply(n, {"output.silent": 0}, rounds):
                say("%s unmute not confirmed" % n)
                bad.append(n)
            time.sleep(unmute_gap_s)
    return bad


def newest_session():
    d = os.path.join(ROOT, "bench", "sessions")
    if not os.path.isdir(d):
        return ROOT
    dirs = sorted(x for x in os.listdir(d) if os.path.isdir(os.path.join(d, x)) and x[:4].isdigit())
    return os.path.join(d, dirs[-1]) if dirs else d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("setup", choices=list(SETUPS) + ["mute"])
    ap.add_argument("--gateway", default="COM14", help="the radio gateway's port")
    ap.add_argument("--nodes", default=",".join(NODES))
    ap.add_argument("--set", default="", help="live values on top, a=b,c=d")
    ap.add_argument("--preset", default="", help="another preset in the setup's place, with the setup's start pitches")
    ap.add_argument("--muted", action="store_true", help="leave every node muted")
    ap.add_argument("--rounds", type=int, default=3)
    ap.add_argument("--log", default="")
    ap.add_argument("--dry", action="store_true")
    a = ap.parse_args()
    nodes = [n for n in a.nodes.split(",") if n]
    extras = dict(kv.split("=", 1) for kv in a.set.split(",") if kv)
    if a.dry:
        if a.setup == "mute":
            print("mute: output.silent 1 on %s" % ",".join(nodes))
            return
        p = plan(a.setup, nodes, extras, a.preset or None)
        print("%s: preset %s, %d values per node, extras %s"
              % (a.setup, a.preset or SETUPS[a.setup][0], len(p[nodes[0]]), extras or "-"))
        for n in nodes:
            print("  %-4s output.hop_rotation %s" % (n, p[n].get("output.hop_rotation", "(not set)")))
        print("then unmute one per second" if not a.muted else "left muted")
        return
    logpath = a.log or os.path.join(newest_session(), "roomsetup_%s_%s.log" % (a.setup, time.strftime("%Y-%m-%d-%H%M%S")))
    log = open(logpath, "a", encoding="utf-8")
    link = netparams.Link(netparams.open_port(a.gateway), radio=True, log=log)
    link.note("roomsetup %s preset=%s nodes=%s set=%s muted=%s"
              % (a.setup, a.preset or SETUPS.get(a.setup, ("-",))[0], ",".join(nodes), extras, a.muted))
    bad = run(link, a.setup, nodes, extras, a.rounds, a.muted, say=lambda t: print(t, flush=True), preset=a.preset or None)
    print("%s %s done; not confirmed (left muted): %s; log %s"
          % (time.strftime("%H:%M:%S"), a.setup, ",".join(bad) or "-", logpath))
    link.note("done, not confirmed: %s" % (",".join(bad) or "-"))


if __name__ == "__main__":
    main()
