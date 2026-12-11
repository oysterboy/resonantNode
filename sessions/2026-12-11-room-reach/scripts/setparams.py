import serial, sys, time
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
for b in sys.argv[2].split(","):
    for kv in sys.argv[3:]:
        p, v = kv.split("=")
        ok = False
        for _ in range(3):
            s.reset_input_buffer(); s.write(("NET %s PARAM SET %s %s\n" % (b, p, v)).encode()); time.sleep(1.4)
            if "status=ok" in s.read(65536).decode(errors="replace"): ok = True; break
        print(b, p, v, "ok" if ok else "FAILED", flush=True)
s.close()
