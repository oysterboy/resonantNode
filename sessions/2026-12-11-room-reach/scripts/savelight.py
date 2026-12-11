import serial, sys, time, re
port, boards, out = sys.argv[1], sys.argv[2].split(","), sys.argv[3]
kv = [x.split("=") for x in sys.argv[4:]]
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
    if not all(setp(b, p, v) for p, v in kv):
        print(b, "SET FAILED, not saved", flush=True); continue
    r = send("NET %s PARAM SAVE" % b, 3.0)
    sv = [l.split("part=", 1)[1][2:] for l in r.splitlines() if "from=%s " % b in l and "part=" in l]
    print(b, "| save:", (sv[0] if sv else "no reply")[:70], "|", " ".join("%s=%s" % (p.split(".")[1], get(b, p)) for p, _ in kv),
          "silent=%s" % get(b, "output.silent"), flush=True)
log.close(); s.close()
