import serial, sys, time
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
lo, hi = sys.argv[3], sys.argv[4]
for b in sys.argv[2].split(","):
    res = []
    for path, v in (("behavior.band_range_high_hz", hi), ("behavior.band_range_low_hz", lo)):
        ok = False
        for _ in range(3):
            s.reset_input_buffer(); s.write(("NET %s PARAM SET %s %s\n" % (b, path, v)).encode()); time.sleep(1.4)
            if "status=ok" in s.read(65536).decode(errors="replace"): ok = True; break
        res.append("ok" if ok else "FAILED")
    s.reset_input_buffer(); s.write(("NET %s PARAM GET behavior.band_range_low_hz\n" % b).encode()); time.sleep(1.4)
    g = [l for l in s.read(65536).decode(errors="replace").splitlines() if "band_range_low_hz" in l and "from=" in l]
    print(b, "high", res[0], "low", res[1], "|", g[0].split("part=",1)[-1][2:] if g else "no readback", flush=True)
s.close()
