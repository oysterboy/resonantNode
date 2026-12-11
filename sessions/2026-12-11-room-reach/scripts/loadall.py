import serial, sys, time, re
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
log = open(sys.argv[3], "w", encoding="utf-8")
def send(line, w):
    s.reset_input_buffer(); s.write((line + "\n").encode()); time.sleep(w)
    r = s.read(65536).decode(errors="replace"); log.write(">> %s\n%s\n" % (line, r)); return r
def get(b, p):
    r = send("NET %s PARAM GET %s" % (b, p), 1.4)
    m = re.search(r"from=%s .*value=(\S+)" % b, r); return m.group(1) if m else "?"
for b in sys.argv[2].split(","):
    r = send("NET %s PARAM LOAD" % b, 3.0)
    lines = [l.split("part=",1)[1][2:] for l in r.splitlines() if "from=%s " % b in l and "part=" in l]
    print(b, "|", (lines[0] if lines else "no reply")[:80], "| range", get(b, "behavior.band_range_low_hz"), "-", get(b, "behavior.band_range_high_hz"),
          "silent", get(b, "output.silent"), "call", get(b, "behavior.call_enabled"), "chain", get(b, "behavior.chain_length"), flush=True)
log.close(); s.close()
