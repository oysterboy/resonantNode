"""Reseed R1-R7 with random output.hop_rotation, poll RB STATUS every 60 s until the notes stand still for 4 polls
(or 20 min), log, reseed again. usage: rounds.py <csv> <summary.log> [rounds]"""
import random, re, sys, time, serial
NODES = ["R1", "R2", "R3", "R4", "R5", "R6", "R7"]
KEYS = ["band", "behavior.base_bin", "output.started", "heard.valid", "behavior.rests", "behavior.base_wanders",
        "behavior.base_glides", "behavior.base_scatters"]
csv = open(sys.argv[1], "a", encoding="utf-8")
log = open(sys.argv[2], "a", encoding="utf-8")
ROUNDS = int(sys.argv[3]) if len(sys.argv) > 3 else 10
STILL, MAX_MIN, EVERY = 4, 20, 60
csv.write("round,t,node," + ",".join(KEYS) + "\n"); csv.flush()
s = serial.Serial(); s.port, s.baudrate, s.timeout = "COM12", 115200, 0.1; s.dtr = False; s.rts = False; s.open()


def ask(n, cmd, secs=1.8):
    s.reset_input_buffer(); s.write(("NET %s %s\n" % (n, cmd)).encode())
    buf = b""; stop = time.time() + secs
    while time.time() < stop:
        buf += s.read(4096)
    return [l for l in buf.decode("utf-8", "replace").splitlines() if ("reply from=%s " % n) in l]


def say(text):
    line = time.strftime("%H:%M:%S ") + text
    print(line, flush=True); log.write(line + "\n"); log.flush()


def note(band):  # the listening window starts one 250 Hz bin below the node's own note (listen_widen_bins 1)
    return int(band.split("-")[0]) + 250 if band else None


def groups(notes):
    xs = sorted(x for x in notes if x)
    out, cur = [], [xs[0]] if xs else []
    for x in xs[1:]:
        if x - cur[-1] > 250:
            out.append(cur); cur = [x]
        else:
            cur.append(x)
    if cur:
        out.append(cur)
    return out


seeds = {n: None for n in NODES}
for r in range(1, ROUNDS + 1):
    for n in NODES:
        v = random.choice([x for x in range(21) if x != seeds[n]])
        for _ in range(3):
            if any("status=ok" in l for l in ask(n, "PARAM SET output.hop_rotation %d" % v)):
                seeds[n] = v; break
        else:
            say("round %d: %s did not take seed %d" % (r, n, v))
    say("round %d seeds %s" % (r, " ".join("%s=%s" % (n, seeds[n]) for n in NODES)))
    t0, last, still, first = time.time(), None, 0, None
    while True:
        tp = time.time(); notes = {}
        for n in NODES:
            kv = {}
            for l in ask(n, "RB STATUS"):
                kv.update(dict(re.findall(r"(\S+?)=(\S*)", l)))
            csv.write("%d,%s,%s,%s\n" % (r, time.strftime("%H:%M:%S"), n, ",".join(kv.get(k, "") for k in KEYS)))
            notes[n] = note(kv.get("band", "")) or (last or {}).get(n)
        csv.flush()
        if first is None:
            first = dict(notes)
            say("round %d start %s" % (r, " ".join("%s=%s" % (n, notes[n]) for n in NODES)))
        still = still + 1 if notes == last else 0
        last = notes
        mins = (time.time() - t0) / 60
        if still >= STILL - 1 or mins >= MAX_MIN:
            g = groups(notes.values())
            say("round %d %s after %.0f min: %s | groups %s" % (
                r, "still" if still >= STILL - 1 else "NOT still", mins - (STILL - 1) * EVERY / 60 if still >= STILL - 1 else mins,
                " ".join("%s=%s" % (n, notes[n]) for n in NODES),
                " / ".join("%d-%d (%d)" % (x[0], x[-1], len(x)) for x in g)))
            break
        time.sleep(max(0, EVERY - (time.time() - tp)))
s.close()
