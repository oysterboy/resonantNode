"""The short call's margin from recordings, no boards (docs/research/firefly-sync.md on main, "Bench check plan").

The room capture of 2026-12-17/18 (../2026-12-11-room-reach/room_2026-12-17c/clips, 16 kHz WAV from mu-law) holds
every caller's stored grain15 call (~375 ms: 10 tapering trill pulses, 15 ms gaps, one 25 ms step) at 2000, 3000 and
3500 Hz, recorded at the caller itself and at R3, R8 and R11. From each listener clip this builds S4, the 4-pulse
call (~165 ms), by cutting: the clip up to the end of the 4th gap, then from the step's start to the clip's end (the
step and the room's tail after it), 2 ms crossfades at both cuts. Pulse and step times come from the caller's own clip;
the listener clip is aligned to it by cross-correlating the band-passed signals.

Both versions go through the host replay (src/host, built with g++: `pio run -e native-replay` where the registry is
reachable) with the stored preset's detection values, preset B's two values, the listener's onset per pitch
(../2026-12-11-room-reach/pitchcal_thr.json) and the listening window the nodes use at that pitch (pitch +- 250 Hz).
Margin: the clip is scaled down in 1.5 dB steps until the replay no longer gives a valid verdict; the margin is the
last level that passed (0 dB = as recorded; "-" = not valid even as recorded).

S4flat (S4 with output.trill_swell_pulses 0) is approximated by undoing the swell on S4: the first three pulse
windows (each pulse with its echo up to the next pulse) scaled by 2, 1.5 and 1.2 (src/output/TrillShape.h: the swell
plays them at 0.5, 0.67 and 0.83). The room noise in those windows is scaled with them.

What it cannot say: room reach (the recording is of one call, at one level, in one night); S4's pulse lengths (the
board would play 25, 22, 18, 15 ms, the cut keeps the first four of ten: 25, 24, 23, 22 ms).

  python scripts/shortreplay.py --replay <program> [--out shortreplay.txt]
"""
import argparse
import json
import math
import os
import struct
import subprocess
import tempfile
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
RR = os.path.join(HERE, "..", "..", "2026-12-11-room-reach")
CLIPS = os.path.join(RR, "room_2026-12-17c", "clips")
PRESET = os.path.join(HERE, "..", "..", "..", "..", "tools", "bench", "presets", "pretryout_tryout_chirp_rc1.preset")
B = ["detection.scalar_max_duration_ms=550", "detection.amp_medium=1200"]
POS = {"R2": (0, 0), "R1": (2, 0), "R5": (1, 1), "R3": (0, 2), "R4": (2, 2), "R8": (1, 3),
       "R7": (0, 4), "R6": (2, 4), "R11": (1, 5), "R9": (0, 6), "R10": (2, 6), "R12": (1, 7)}
STEPS_DB = [0, -1.5, -3, -4.5, -6, -7.5, -9, -10.5, -12, -15, -18]


def steps(a, b):
    """Hops between neighbours, as the room-reach notes count them."""
    # One step: the other node of the same pair, or a middle node and a corner of its square. Counted on the grid, not
    # in metres: the next node in the same column is as far away as the other of the pair (1.9 m), but two steps.
    nb = {n: [m for m in POS if (abs(POS[n][0] - POS[m][0]), abs(POS[n][1] - POS[m][1])) in ((2, 0), (1, 1))]
          for n in POS}
    seen, front, k = {a}, [a], 0
    while front:
        if b in front:
            return k
        nxt = []
        for n in front:
            for m in nb[n]:
                if m not in seen:
                    seen.add(m)
                    nxt.append(m)
        front, k = nxt, k + 1
    return 99


def read(path):
    w = wave.open(path)
    rate, n = w.getframerate(), w.getnframes()
    x = list(struct.unpack("<%dh" % n, w.readframes(n)))
    return rate, x


def write(path, rate, x):
    w = wave.open(path, "wb")
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(rate)
    w.writeframes(struct.pack("<%dh" % len(x), *[max(-32768, min(32767, int(round(v)))) for v in x]))
    w.close()


def bandpass_env(x, rate, hz, frame_ms=1):
    """Tone energy per frame_ms (a Goertzel over each frame)."""
    n = int(rate * frame_ms / 1000)
    k = 2 * math.cos(2 * math.pi * hz / rate)
    out = []
    for i in range(0, len(x) - n, n):
        s1 = s2 = 0.0
        for v in x[i:i + n]:
            s0 = v + k * s1 - s2
            s2, s1 = s1, s0
        out.append(s1 * s1 + s2 * s2 - k * s1 * s2)
    return out


def segments(env, frac=0.25, min_len=3):
    """Pulse runs: frames above frac of the peak, gaps under 3 frames merged; returns (start, end) in frames."""
    th = max(env) * frac
    runs, cur = [], None
    for i, v in enumerate(env):
        if v >= th:
            cur = [i, i] if cur is None else [cur[0], i]
        elif cur is not None:
            runs.append(cur)
            cur = None
    if cur:
        runs.append(cur)
    merged = []
    for r in runs:
        if merged and r[0] - merged[-1][1] <= 3:
            merged[-1][1] = r[1]
        else:
            merged.append(r)
    return [tuple(r) for r in merged if r[1] - r[0] + 1 >= min_len]


def align(own, other, max_lag):
    """Lag (frames) of other against own that maximises the envelope correlation."""
    def norm(e):
        m = sum(e) / len(e)
        return [v - m for v in e]
    a, b = norm(own), norm(other)
    best, lag = None, 0
    for L in range(-max_lag, max_lag + 1):
        s = sum(a[i] * b[i + L] for i in range(max(0, -L), min(len(a), len(b) - L)))
        if best is None or s > best:
            best, lag = s, L
    return lag


def make_s4(x, rate, cut_a, cut_b):
    """x[:cut_a] then x[cut_b:], with 2 ms crossfades (samples)."""
    f = int(rate * 0.002)
    head, tail = x[:cut_a + f], x[cut_b:]
    out = head[:-f]
    for i in range(f):
        w = (i + 1) / (f + 1)
        out.append(head[-f + i] * (1 - w) + tail[i] * w)
    out.extend(tail[f:])
    return out


def replay(prog, wav, sets, band):
    args = [prog, "--band", band, "--verbose"]
    for s in sets:
        args += ["--set", s]
    out = subprocess.run(args + [wav], capture_output=True, text=True).stdout
    valid = [l for l in out.splitlines() if l.strip().startswith("verdict") and "valid=1" in l]
    rej = [l.split("reject=")[1].split()[0] for l in out.splitlines() if l.strip().startswith("verdict") and "valid=0" in l]
    dur = int(valid[0].split("dur_ms=")[1].split()[0]) if valid else 0
    return bool(valid), dur, rej


def margin(prog, x, rate, sets, band, tmp):
    last, dur0, rej0 = None, 0, []
    for db in STEPS_DB:
        g = 10 ** (db / 20)
        write(tmp, rate, [v * g for v in x])
        ok, dur, rej = replay(prog, tmp, sets, band)
        if db == 0:
            dur0, rej0 = dur, rej
        if not ok:
            break
        last = db
    return last, dur0, rej0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--replay", required=True)
    ap.add_argument("--out", default=os.path.join(HERE, "..", "shortreplay.txt"))
    a = ap.parse_args()
    preset = [l.split()[2] + "=" + l.split()[3] for l in open(PRESET) if l.startswith("PARAM SET detection.")
              and "band_" not in l]
    onsets = json.load(open(os.path.join(RR, "pitchcal_thr.json")))
    tmp = os.path.join(tempfile.mkdtemp(), "c.wav")
    rows = []
    for pitch in (2000, 3000, 3500):
        band = "%d-%d" % (pitch - 250, pitch + 250)
        callers = sorted({f.split("_")[1] for f in os.listdir(CLIPS) if f.startswith("%d_" % pitch)})
        for caller in callers:
            own_path = os.path.join(CLIPS, "%d_%s_%s.wav" % (pitch, caller, caller))
            if not os.path.exists(own_path):
                continue
            rate, own = read(own_path)
            env_own = bandpass_env(own, rate, pitch)
            seg = segments(env_own, 0.08)   # 8 % of the peak: the swell's half-level first pulse included
            if len(seg) < 11:
                rows.append("%d %s: own clip has %d pulse runs, not 11: skipped" % (pitch, caller, len(seg)))
                continue
            seg = seg[:11]   # the first call (a clip may run into an echo or a second call)
            # cut inside the gaps, 3 ms before the 5th pulse and before the step
            cut_a_ms, cut_b_ms = seg[4][0] - 3, seg[10][0] - 3
            for lst in ("R3", "R8", "R11"):
                path = os.path.join(CLIPS, "%d_%s_%s.wav" % (pitch, caller, lst))
                if lst == caller or not os.path.exists(path):
                    continue
                _, x = read(path)
                lag = align(env_own, bandpass_env(x, rate, pitch), 300)
                ca, cb = (cut_a_ms + lag) * rate // 1000, (cut_b_ms + lag) * rate // 1000
                if ca <= 0 or cb >= len(x):
                    rows.append("%d %s->%s: alignment out of the clip (lag %d ms): skipped" % (pitch, caller, lst, lag))
                    continue
                s4 = make_s4(x, rate, ca, cb)
                flat = list(s4)
                for k, gain in enumerate((2.0, 1.5, 1.2)):
                    w0 = (seg[k][0] - 3 + lag) * rate // 1000
                    w1 = (seg[k + 1][0] - 3 + lag) * rate // 1000
                    for i in range(max(0, w0), min(len(flat), w1)):
                        flat[i] *= gain
                sets = preset + B + ["%s=%d" % kv for kv in onsets.get(lst, {}).items()]
                mL, dL, rL = margin(a.replay, x, rate, sets, band, tmp)
                mS, dS, rS = margin(a.replay, s4, rate, sets, band, tmp)
                mF, dF, _ = margin(a.replay, flat, rate, sets, band, tmp)
                rows.append((pitch, caller, lst, steps(caller, lst), lag, mL, dL, rL, mS, dS, rS, mF, dF))
    with open(a.out, "w") as f:
        def p(s):
            print(s)
            f.write(s + "\n")
        p("pitch caller->listener steps | L: margin dB, dur ms | S4 | S4flat | reject reasons at 0 dB (L / S4)")
        for r in rows:
            if isinstance(r, str):
                p(r)
                continue
            pitch, c, l, st, lag, mL, dL, rL, mS, dS, rS, mF, dF = r
            fm = lambda m: "-" if m is None else "%+.1f" % m
            p("%d %s->%s %d | %s %d | %s %d | %s %d | %s / %s" % (pitch, c, l, st, fm(mL), dL, fm(mS), dS, fm(mF), dF,
                                                               ",".join(rL) or "-", ",".join(rS) or "-"))
        # summary per pitch and steps
        p("")
        p("pitch steps | pairs | valid L / S4 / S4flat | median margin of the valid ones, L / S4 / S4flat")
        for pitch in (2000, 3000, 3500):
            for st in (1, 2, 3):
                sel = [r for r in rows if not isinstance(r, str) and r[0] == pitch and min(r[3], 3) == st]
                if not sel:
                    continue
                vL = [r[5] for r in sel if r[5] is not None]
                vS = [r[8] for r in sel if r[8] is not None]
                vF = [r[11] for r in sel if r[11] is not None]
                med = lambda v: "%+.1f" % sorted(v)[len(v) // 2] if v else "-"
                p("%d %s | %d | %d / %d / %d | %s / %s / %s" % (pitch, "3+" if st == 3 else st, len(sel), len(vL),
                                                               len(vS), len(vF), med(vL), med(vS), med(vF)))


if __name__ == "__main__":
    main()
