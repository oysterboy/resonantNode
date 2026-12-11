import serial, sys, time
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
bad = []
for b in sys.argv[2].split(","):
    ok = False
    for _ in range(3):
        s.reset_input_buffer(); s.write(("NET %s PARAM SET output.silent %s\n" % (b, sys.argv[3])).encode()); time.sleep(1.4)
        if "status=ok" in s.read(65536).decode(errors="replace"): ok = True; break
    if not ok: bad.append(b)
print("silent=%s set on all" % sys.argv[3] if not bad else "FAILED on %s" % bad)
s.close()
