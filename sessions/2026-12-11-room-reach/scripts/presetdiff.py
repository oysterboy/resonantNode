import serial, sys, time, re
port, boards, preset, out = sys.argv[1], sys.argv[2].split(","), sys.argv[3], sys.argv[4]
want = {}
for l in open(preset, encoding="utf-8"):
    m = re.match(r"PARAM SET (\S+) (\S+)", l.strip())
    if m: want[m.group(1)] = m.group(2)
s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.1; s.dtr = False; s.rts = False; s.open()
log = open(out, "w", encoding="utf-8")
def norm(v):
    try: return float(v)
    except ValueError: return v
def dump(b):
    s.reset_input_buffer(); s.write(("NET %s PARAM DUMP\n" % b).encode())
    buf, end = "", time.time() + 25
    while time.time() < end:
        buf += s.read(65536).decode(errors="replace")
        if re.search(r"from=%s seq=\d+ done" % b, buf): break
    log.write(">> NET %s PARAM DUMP\n%s\n" % (b, buf)); log.flush()
    d = {}
    for l in buf.splitlines():
        m = re.search(r"from=%s .*path=(\S+) .*value=(\S+)" % b, l)
        if m: d[m.group(1)] = m.group(2)
    return d
print("preset %s: %d params" % (preset, len(want)), flush=True)
for b in boards:
    got = {}
    for _ in range(3):
        got.update(dump(b))
        if all(k in got for k in want): break
    diffs = [(k, want[k], got.get(k, "?")) for k in want if norm(got.get(k, "?")) != norm(want[k])]
    missing = [k for k, _, g in diffs if g == "?"]
    real = [(k, w, g) for k, w, g in diffs if g != "?"]
    print("%-4s %s" % (b, "matches all %d" % len(want) if not diffs else
          "%d differ%s" % (len(real), (", %d not read" % len(missing)) if missing else "")), flush=True)
    for k, w, g in real: print("       %-42s preset=%s node=%s" % (k, w, g), flush=True)
    for k in missing: print("       %-42s not read by radio" % k, flush=True)
    extra = {k: got[k] for k in ("output.hop_rotation", "output.silent", "light.hue_high") if k in got}
    print("       also: %s" % " ".join("%s=%s" % kv for kv in extra.items()), flush=True)
log.close(); s.close()
