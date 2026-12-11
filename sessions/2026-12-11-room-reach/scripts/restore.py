import serial, sys, time
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
def send(line, wait):
    s.reset_input_buffer(); s.write((line + "\n").encode()); time.sleep(wait); return s.read(65536).decode(errors="replace")
for b in sys.argv[2].split(","):
    r1 = send("NET %s PARAM SET output.silent 0" % b, 1.4)
    r2 = send("NET %s PARAM SET behavior.call_enabled 1" % b, 1.4)
    print(b, "silent0:", "ok" if "status=ok" in r1 else "?", "call1:", "ok" if "status=ok" in r2 else "?", flush=True)
s.close()
