"""Film takes: each preset in turn on a few nodes, the rest of the room muted, one foreground node starting every take.

  python tools/bench/filmdemo.py --nodes R6,R7,R8,R11 --first R6 [--seconds 180] [--gap 10] [--gateway COM14]
                                 [--takes one,shift,firefly-fast,firefly-r] [--dry]

First every node is muted. Then per take: roomsetup sets only the filmed nodes (mute, PARAM LOAD, the whole preset,
their start pitches from the setup's split, read back) with idle calls off, unmutes them a second apart into a silent
field, the foreground node plays one call (RB CALL) and the idle calls come back while that chain runs
(roomsetup --first). The take runs --seconds from that call, then the filmed nodes are muted, --gap seconds of
silence, next take. Setting up four nodes takes about a minute; the console prints SETUP / ACTION / CUT with a
countdown. At the end everything is muted; nothing is stored (owner 2026-12-20: close-ups of R6 R7 R8 R11, R6 in
front, others muted, timed takes).
"""
import argparse
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import netparams  # noqa: E402
import roomsetup  # noqa: E402

# take name -> (roomsetup setup whose start pitches are used, preset in its place or None)
TAKES = {
    "one": ("one", None),
    "two": ("two", None),
    "three": ("three", None),
    "shift": ("shift", None),
    "firefly": ("firefly", None),
    "firefly-rc3": ("firefly", "tryout-firefly-rc3"),
    "firefly-r": ("firefly-r", None),
    "firefly-fast": ("firefly", "tryout-firefly-fast-rc1"),
}


def take(link, name, nodes, first, seconds, say, sleep=time.sleep, hold=None):
    setup, preset = TAKES[name]
    say("SETUP  %s (%s) on %s" % (name, preset or roomsetup.SETUPS[setup][0], " ".join(nodes)))
    bad = roomsetup.run(link, setup, nodes, rounds=3, unmute_gap_s=1.0, say=lambda t: say("       " + t),
                        preset=preset, first=first, hold=hold)
    if bad:
        say("       not confirmed, left muted: %s" % " ".join(bad))
    say("ACTION %s, %d s" % (name, seconds))
    end = time.time() + seconds
    while True:
        left = end - time.time()
        if left <= 0:
            break
        if int(left) % 30 == 0 or left < 10:
            say("       %3d s left" % int(left))
        sleep(min(1.0, left))
    for n in nodes:
        link.apply(n, {"output.silent": 1}, 3)
    say("CUT    %s" % name)
    return bad


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--nodes", default="R6,R7,R8,R11")
    ap.add_argument("--first", default="R6")
    ap.add_argument("--seconds", type=int, default=180)
    ap.add_argument("--gap", type=int, default=10)
    ap.add_argument("--takes", default="one,shift,firefly-fast,firefly-r",
                    help="the takes in order (owner 2026-12-20: one pitch, fine shift, firefly fast, firefly random); "
                    "more: two, three, firefly, firefly-rc3")
    ap.add_argument("--gateway", default="COM14")
    ap.add_argument("--log", default="")
    ap.add_argument("--hold", default="", help="a file path: each take is set up muted and waits until this file "
                    "exists (touch it for ACTION), then deletes it")
    ap.add_argument("--dry", action="store_true")
    a = ap.parse_args(argv)
    nodes = [n for n in a.nodes.split(",") if n]
    takes = [t for t in a.takes.split(",") if t]
    unknown = [t for t in takes if t not in TAKES]
    if unknown or a.first not in nodes:
        sys.exit("unknown takes %s or --first not among --nodes" % unknown)
    if a.dry:
        for t in takes:
            setup, preset = TAKES[t]
            p = roomsetup.plan(setup, nodes, {}, preset)
            print("%-13s %-28s %s" % (t, preset or roomsetup.SETUPS[setup][0],
                                      " ".join("%s:%s" % (n, p[n].get("output.hop_rotation")) for n in nodes)))
        print("about %.0f min: %d takes x (%d s + ~70 s setup + %d s)" % (
            len(takes) * (a.seconds + 70 + a.gap) / 60.0, len(takes), a.seconds, a.gap))
        return
    log = open(a.log or "filmdemo_%s.log" % time.strftime("%Y-%m-%d-%H%M%S"), "a", encoding="utf-8")
    link = netparams.Link(netparams.open_port(a.gateway), radio=True, log=log)

    def say(t):
        line = "%s %s" % (time.strftime("%H:%M:%S"), t)
        print(line, flush=True)
        log.write(line + "\n")
        log.flush()

    say("muting all twelve")
    loud = roomsetup.run(link, "mute", roomsetup.NODES, say=lambda t: None)
    if loud:
        say("NOT confirmed muted: %s" % " ".join(loud))
    if a.hold and os.path.exists(a.hold):
        os.remove(a.hold)  # a go left from an earlier run; a go given during a setup counts for that take

    def hold():
        say("HOLD   set up and muted; waiting for %s" % a.hold)
        while not os.path.exists(a.hold):
            time.sleep(0.5)
        os.remove(a.hold)
        say("GO")

    for i, t in enumerate(takes):
        take(link, t, nodes, a.first, a.seconds, say, hold=hold if a.hold else None)
        if i + 1 < len(takes):
            time.sleep(a.gap)
    say("done; all filmed nodes muted")


if __name__ == "__main__":
    main()
