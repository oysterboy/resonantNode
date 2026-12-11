import serial, sys, time, re
port, boards, lo, hi, out = sys.argv[1], sys.argv[2].split(","), sys.argv[3], sys.argv[4], sys.argv[5]
s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.1; s.dtr = False; s.rts = False; s.open()
log = open(out, "w", encoding="utf-8")
def send(line, w):
    s.reset_input_buffer(); s.write((line + "\n").encode()); time.sleep(w)
    r = s.read(65536).decode(errors="replace"); log.write(">> %s\n%s\n" % (line, r)); log.flush(); return r
def setp(b, p, v):
    for _ in range(3):
        if "status=ok" in send("NET %s PARAM SET %s %s" % (b, p, v), 1.4): return True
    return False
def get(b, p):
    for _ in range(3):
        m = re.search(r"from=%s .*value=(\S+)" % b, send("NET %s PARAM GET %s" % (b, p), 1.4))
        if m: return m.group(1)
    return "?"
for b in boards:
    ok = setp(b, "behavior.band_range_low_hz", lo) and setp(b, "behavior.band_range_high_hz", hi) \
        and setp(b, "output.silent", 0) and setp(b, "behavior.call_enabled", 1)
    if not ok:
        print(b, "SET FAILED, not saved", flush=True); continue
    r = send("NET %s PARAM SAVE" % b, 3.0)
    sv = [l.split("part=", 1)[1][2:] for l in r.splitlines() if "from=%s " % b in l and "part=" in l]
    print(b, "| save:", (sv[0] if sv else "no reply")[:70], "| range", get(b, "behavior.band_range_low_hz"), "-",
          get(b, "behavior.band_range_high_hz"), "silent", get(b, "output.silent"), flush=True)
log.close(); s.close()
