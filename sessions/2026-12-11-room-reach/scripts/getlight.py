import serial, sys, time, re
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
b = sys.argv[2]
for p in sys.argv[3].split(","):
    s.reset_input_buffer(); s.write(("NET %s PARAM GET %s\n" % (b, p)).encode()); time.sleep(1.3)
    m = re.search(r"from=%s .*value=(\S+)(.*default=(\S+))?" % b, s.read(65536).decode(errors="replace"))
    print("%-24s %s" % (p, (m.group(1) + ("  (default " + m.group(3) + ")" if m.group(3) else "")) if m else "?"))
s.close()
