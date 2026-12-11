import serial, sys, time, re
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
vals = {}
for b in sys.argv[2].split(","):
    s.reset_input_buffer(); s.write(("NET %s PARAM DUMP\n" % b).encode())
    buf, end = "", time.time() + 25
    while time.time() < end:
        buf += s.read(65536).decode(errors="replace")
        if re.search(r"from=%s seq=\d+ done" % b, buf): break
    d = {}
    for l in buf.splitlines():
        m = re.search(r"from=%s .*path=(\S+) .*value=(\S+)" % b, l)
        if m: d[m.group(1)] = m.group(2)
    miss = re.findall(r"missing=(\d+)", buf)
    vals[b] = d
    print(b, len(d), "params", "missing=%s" % miss if miss else "", flush=True)
a, c = sys.argv[2].split(",")
for k in sorted(set(vals[a]) | set(vals[c])):
    if vals[a].get(k) != vals[c].get(k): print("%-45s %s=%s  %s=%s" % (k, a, vals[a].get(k), c, vals[c].get(k)))
s.close()
