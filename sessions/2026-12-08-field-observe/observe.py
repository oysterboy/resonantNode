"""Every 120 s for 60 min, ask R1-R7 for RB STATUS through the gateway (COM12) and log a few fields as CSV."""
import re, sys, time, serial
NODES = ["R1", "R2", "R3", "R4", "R5", "R6", "R7"]
KEYS = ["band", "behavior.base_bin", "output.started", "heard.valid", "behavior.level", "behavior.rests",
        "behavior.base_wanders", "behavior.base_glides", "behavior.base_scatters", "behavior.base_heard", "audio.uptime_ms"]
out = open(sys.argv[1], "a", encoding="utf-8")
out.write("t,node," + ",".join(KEYS) + "\n"); out.flush()
s = serial.Serial(); s.port, s.baudrate, s.timeout = "COM12", 115200, 0.1; s.dtr = False; s.rts = False; s.open()
end = time.time() + 3600
while time.time() < end:
    t0 = time.time()
    for n in NODES:
        s.reset_input_buffer(); s.write(("NET %s RB STATUS\n" % n).encode())
        buf = b""; stop = time.time() + 1.8
        while time.time() < stop:
            buf += s.read(4096)
        text = buf.decode("utf-8", "replace")
        kv = {}
        for line in text.splitlines():
            if ("reply from=%s " % n) in line:
                kv.update(dict(re.findall(r"(\S+?)=(\S*)", line)))
        out.write("%s,%s,%s\n" % (time.strftime("%H:%M:%S"), n, ",".join(kv.get(k, "") for k in KEYS))); out.flush()
    time.sleep(max(0, 120 - (time.time() - t0)))
s.close()
