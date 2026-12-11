import serial, sys, time, re
port, caller, listeners, n = sys.argv[1], sys.argv[2], sys.argv[3].split(","), int(sys.argv[4])
s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.1; s.dtr = False; s.rts = False; s.open()
log = open(sys.argv[5], "w", encoding="utf-8")
def send(line, wait):
    s.reset_input_buffer(); s.write((line + "\n").encode()); time.sleep(wait)
    r = s.read(65536).decode(errors="replace"); log.write(">> %s\n%s\n" % (line, r)); log.flush(); return r
def heard(b):
    for _ in range(4):
        t = " ".join(l for l in send("NET %s RB STATUS" % b, 2.8).splitlines() if "from=%s " % b in l)
        v = re.search(r"heard\.valid=(\d+)", t)
        if v: return int(v.group(1))
    return None
def mine(r): return [l.split("part=",1)[1][2:] if "part=" in l else l for l in r.splitlines() if "from=%s " % caller in l and "part=" in l]
before = {b: heard(b) for b in listeners}
for _ in range(3):
    if "status=ok" in send("NET %s PARAM SET output.silent 0" % caller, 1.4): break
print("unmute readback:", mine(send("NET %s PARAM GET output.silent" % caller, 1.4)), flush=True)
for k in range(n):
    r = send("NET %s RB CALL" % caller, 0.8)
    print("call %d reply:" % (k + 1), mine(r) or "no reply", flush=True)
    time.sleep(3.0)
time.sleep(1.5)
after = {b: heard(b) for b in listeners}
for _ in range(3):
    if "status=ok" in send("NET %s PARAM SET output.silent 1" % caller, 1.4): break
print("heard:", "  ".join("%s %s/%d" % (b, (after[b] - before[b]) if before[b] is not None and after[b] is not None else "?", n) for b in listeners), flush=True)
print("%s muted again" % caller, flush=True)
log.close(); s.close()
