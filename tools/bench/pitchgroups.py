"""How pitch groups live side by side, from field timeline events (fieldtimeline.py's events.csv): per pitch the calls,
the share of time at rest, and what filled the rests. A node's level counts every valid train it hears, also one out of
its answer reach (roadmap-behavior.md BEH-011), so a busy group can send another to rest: "other pitch" is the share of
rests before which the node had heard more out-of-reach trains (decision o) than it had called itself.
Also the longest quiet a node had before an idle call, against behavior.switch_after_quiet_ms.

usage: pitchgroups.py --rest-s 25 [--quiet-s 30] <run dir> [<run dir> ...]    (rest-s: the preset's behavior.rest_ms)
"""
import argparse, csv, os
from collections import Counter


PLAYED = "AICB"  # answer, idle call, operator's call, firefly beat (fieldtimeline.py)


def load(d):
    rows = list(csv.DictReader(open(os.path.join(d, "events.csv"), encoding="utf-8")))
    for r in rows:
        r["t"] = float(r["t"])
    return sorted(rows, key=lambda r: r["t"])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dirs", nargs="+")
    ap.add_argument("--rest-s", type=float, required=True)
    ap.add_argument("--quiet-s", type=float, default=30.0)
    a = ap.parse_args()
    for d in a.dirs:
        rows = load(d)
        note = {}
        for r in rows:
            if r["kind"] in PLAYED:
                note.setdefault(r["node"], r["hz"])
        secs, calls, idle, rests, other = Counter(), Counter(), Counter(), Counter(), Counter()
        own, out, heard, quiet, prev = Counter(), Counter(), {}, [], rows[0]["t"]
        for r in rows:
            for hz in note.values():
                secs[hz] += r["t"] - prev
            prev, n = r["t"], r["node"]
            if r["kind"] == "I" and n in heard:
                quiet.append(r["t"] - heard[n])
            if r["kind"] in PLAYED + "M":
                note[n] = r["hz"]
            if r["kind"] in PLAYED:
                calls[r["hz"]] += 1
                idle[r["hz"]] += r["kind"] == "I"
                own[n] += 1
            elif r["kind"] == "H":
                heard[n] = r["t"]
                out[n] += r["how"] == "o"
            elif r["kind"] == "R" and n in note:
                rests[note[n]] += 1
                other[note[n]] += out[n] > own[n]
                own[n] = out[n] = 0
        print("== %s" % d)
        for hz in sorted(calls):
            print("%s Hz: %.1f nodes, %d calls (%d idle), %.1f per node and minute; at rest %.0f %% of the time, %.0f %% of "
                  "the rests after mostly other-pitch trains" % (
                      hz, secs[hz] / (rows[-1]["t"] - rows[0]["t"]), calls[hz], idle[hz], calls[hz] / (secs[hz] / 60),
                      100 * rests[hz] * a.rest_s / secs[hz], 100 * other[hz] / max(1, rests[hz])))
        if quiet:
            print("quiet before an idle call: median %.0f s, longest %.0f s; %d of %d reached %.0f s" % (
                sorted(quiet)[len(quiet) // 2], max(quiet), sum(q >= a.quiet_s for q in quiet), len(quiet), a.quiet_s))


if __name__ == "__main__":
    main()
