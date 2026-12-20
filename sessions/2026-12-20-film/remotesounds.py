"""Remote-controlled sounds and pitches for a close-up: R3 and R4 deaf and passive, each call's shape and pitch set by
radio before it is played, in phrases (owner 2026-12-20, after the remote play):

  python remotesounds.py [--a R3] [--b R4]   (no --b: R3 plays both parts) [--gateway COM14] [--dry]

Phrases: beeps that answer each other a fifth apart; a ladder 2000 -> 3500 Hz and back, B one step behind; clicks in a
rhythm; impulses as fast dots; the long and the short call; the trill-taper-rise; a last beep together. A shape or
pitch change is a few PARAM SETs by radio (~0.2 s each), so pitches change per note only in the slow ladder.
Setup and the end are remoteplay.py's: g-rc6 with the split, passive and deaf; afterwards both muted, PARAM LOAD,
muted. Nothing stored. Shapes as in room-baseline/scripts/baseline.py; the pitch is band low = high.
"""
import argparse
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools", "bench"))
import netparams  # noqa: E402
import roomsetup  # noqa: E402
from remoteplay import DEAF, finish  # noqa: E402

BASE = {"output.hop_enabled": 1, "output.hop_gap_ms": 0, "output.trill_pulse_jitter_ms": 0, "output.trill_droop_hz": 0}
BEEP = dict(BASE, **{"output.hop_steps": 1, "output.hop_pulse_ms": 200, "output.hop_trill_pulses": 0,
                     "output.trill_swell_pulses": 0, "output.trill_fade_ms": 0, "output.broadband_level": 0})
SHORTBEEP = dict(BEEP, **{"output.hop_pulse_ms": 80})
IMPULSE = dict(BEEP, **{"output.hop_pulse_ms": 10})
CLICK = dict(IMPULSE, **{"output.broadband_level": 100})
LONG = dict(BASE, **{"output.hop_steps": 1, "output.hop_pulse_ms": 25, "output.hop_trill_pulses": 10,
                     "output.hop_trill_gap_ms": 15, "output.trill_pulse_end_ms": 15, "output.trill_swell_pulses": 3,
                     "output.trill_fade_ms": 4, "output.broadband_level": 15})
SHORT = dict(LONG, **{"output.hop_trill_pulses": 4, "output.trill_swell_pulses": 0})
TTR = dict(BASE, **{"output.hop_steps": 4, "output.hop_pulse_ms": 25, "output.hop_trill_pulses": 7,
                    "output.hop_trill_gap_ms": 15, "output.trill_pulse_end_ms": 15, "output.trill_swell_pulses": 0,
                    "output.trill_fade_ms": 0, "output.broadband_level": 0})


def score(a, b):
    """(title, [(node, shape, hz, wait_after_s), ...]); shape None = keep, hz None = keep."""
    s = []
    s.append(("beeps a fifth apart", [(a, BEEP, 2000, 1.2), (b, BEEP, 3000, 2.0)] * 2
              + [(a, None, None, 0.8), (b, None, None, 1.2)] * 3 + [(a, None, None, 0.5), (b, None, None, 2.5)]))
    ladder = list(range(2000, 3750, 250))
    up = [x for hz in ladder for x in ((a, SHORTBEEP, hz, 0.4), (b, SHORTBEEP, hz, 0.6))]
    down = [x for hz in reversed(ladder) for x in ((b, None, hz, 0.4), (a, None, hz, 0.6))]
    s.append(("ladder up and down, B one step behind", up + down + [(a, None, None, 2.0)]))
    s.append(("clicks in a rhythm", [(a, CLICK, 2750, 0.5), (a, None, None, 0.5), (b, CLICK, 2750, 1.0)] * 4
              + [(a, None, None, 0.25), (b, None, None, 0.25)] * 6 + [(a, None, None, 2.0)]))
    s.append(("impulses as fast dots", [(a, IMPULSE, 3500, 0.15), (b, IMPULSE, 2250, 0.15)] * 12 + [(b, None, None, 2.0)]))
    s.append(("long call, short answer", [(a, LONG, 2500, 1.5), (b, SHORT, 3250, 2.5)] * 3 + [(a, None, None, 2.5)]))
    s.append(("trill-taper-rise", [(a, TTR, 2500, 1.5), (b, TTR, 3000, 2.5)] * 3))
    s.append(("together", [(a, BEEP, 2500, 0.0), (b, BEEP, 3000, 3.0)]))
    return s


def set_pitch(link, n, hz, held):
    # low above high is refused: move the side that opens the band first
    if hz >= held.get(n, 0):
        link.set(n, "behavior.band_range_high_hz", hz, tries=2)
        link.set(n, "behavior.band_range_low_hz", hz, tries=2)
    else:
        link.set(n, "behavior.band_range_low_hz", hz, tries=2)
        link.set(n, "behavior.band_range_high_hz", hz, tries=2)
    held[n] = hz


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--a", default="R3")
    ap.add_argument("--b", default="", help="a second node; empty: the first plays both parts (owner 2026-12-20: R3 alone)")
    ap.add_argument("--gateway", default="COM14")
    ap.add_argument("--dry", action="store_true")
    a = ap.parse_args()
    sc = score(a.a, a.b or a.a)
    if a.dry:
        for title, notes in sc:
            print("%-40s %3d calls, ~%.0f s of waits" % (title, len(notes), sum(w for *_, w in notes)))
        return
    nodes = [a.a] + ([a.b] if a.b and a.b != a.a else [])
    log = open(os.path.join(HERE, "remotesounds_%s.log" % time.strftime("%Y-%m-%d-%H%M%S")), "a", encoding="utf-8")
    link = netparams.Link(netparams.open_port(a.gateway), radio=True, log=log)

    def say(t):
        line = "%s %s" % (time.strftime("%H:%M:%S"), t)
        print(line, flush=True)
        log.write(line + "\n")
        log.flush()

    say("SETUP  g-rc6 on %s, muted, passive and deaf" % " ".join(nodes))
    bad = roomsetup.run(link, "two", nodes, muted=True, say=lambda t: say("       " + t))
    for n in nodes:
        if link.apply(n, DEAF, 3):
            bad.append(n)
    if bad:
        say("not ready: %s; stopping" % " ".join(bad))
        finish(link, nodes, say)
        return
    held = {n: int(link.get(n, "behavior.band_range_high_hz") or 0) for n in nodes}
    shape_now = {}
    for n in nodes:
        link.apply(n, {"output.silent": 0}, 3)
    say("ACTION remote sounds")
    for title, notes in sc:
        say("       phrase: %s" % title)
        for n, shape, hz, wait in notes:
            if shape is not None and shape_now.get(n) is not shape:
                for k, v in shape.items():
                    link.set(n, k, v, tries=2)
                shape_now[n] = shape
            if hz is not None and hz != held.get(n):
                set_pitch(link, n, hz, held)
            link.ser.write(("NET %s RB CALL\n" % n).encode())
            end = time.time() + wait
            while time.time() < end:
                link.ser.read(65536)
                time.sleep(0.02)
    say("CUT")
    finish(link, nodes, say)


if __name__ == "__main__":
    main()
