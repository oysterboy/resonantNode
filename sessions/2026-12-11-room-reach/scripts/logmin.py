import serial, sys, time
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
for b in sys.argv[2].split(","):
    s.reset_input_buffer(); s.write(("NET %s RB log minimal\n" % b).encode()); time.sleep(1.4)
    r = [l for l in s.read(65536).decode(errors="replace").splitlines() if "from=%s " % b in l and "mode=" in l]
    print(b, r[0].split("part=0 ")[-1] if r else "no reply")
s.close()
