import serial, sys, time, re
port, boards, out = sys.argv[1], sys.argv[2].split(","), sys.argv[3]
s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.1; s.dtr = False; s.rts = False; s.open()
log = open(out, "w", encoding="utf-8")
def send(line, wait):
    s.reset_input_buffer(); s.write((line + "\n").encode()); time.sleep(wait)
    r = s.read(65536).decode(errors="replace"); log.write(">> %s\n%s\n" % (line, r)); return r
send("NET STATUS", 1.0)
for b in boards:
    ok = None
    for k in range(3):
        r = send("NET %s NET PING" % b, 1.5)
        rep = [l for l in r.splitlines() if "from=%s " % b in l and "part=" in l]
        if rep:
            ok = (k + 1, rep[0].split("part=", 1)[1][2:] if "part=" in rep[0] else rep[0]); break
    print("%-4s %s" % (b, ("answers (try %d): %s" % ok) if ok else "NO ANSWER in 3 tries"), flush=True)
log.close(); s.close()
