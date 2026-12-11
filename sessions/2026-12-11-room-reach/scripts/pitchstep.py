import serial, sys, time, re
port, b, f, n = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
setup = len(sys.argv) > 5 and sys.argv[5] == "setup"
s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.05; s.dtr = False; s.rts = False; s.open()
log = open("bench/sessions/2026-12-11-room-reach/pitch_steps.log", "a", encoding="utf-8")
def send(line, w):
    s.write((line + "\n").encode()); end = time.time() + w; r = ""
    while time.time() < end: r += s.read(65536).decode(errors="replace")
    log.write(">> %s\n%s\n" % (line, r)); return r
if setup:
    for c in ("RB log full", "PARAM SET node.radio_log 20", "PARAM SET behavior.call_enabled 0", "PARAM SET output.silent 0"):
        send("NET %s %s" % (b, c), 1.4)
ok = all("status=ok" in send("NET %s PARAM SET %s %s" % (b, p, f), 1.4) for p in ("behavior.band_range_high_hz", "behavior.band_range_low_hz"))
played = []
for k in range(n):
    r = send("NET %s RB CALL" % b, 3.0)
    m = re.search(r"from=%s .*RB emit shape=.*order=([\d,]+)" % b, r)
    q = re.search(r"from=%s .*RB CALL (\S+ \S+)" % b, r)
    played.append(sorted(set(m.group(1).split(",")))[0] if m else (q.group(1) if q else "no reply"))
print("%s Hz: range set %s, calls played at %s" % (f, "ok" if ok else "FAILED", played), flush=True)
log.close(); s.close()
