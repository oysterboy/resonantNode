import serial, sys, time, re
s = serial.Serial(); s.port, s.baudrate, s.timeout = sys.argv[1], 115200, 0.1; s.dtr = False; s.rts = False; s.open()
b = sys.argv[2]; d = {}
for _ in range(3):
    s.reset_input_buffer(); s.write(("NET %s PARAM DUMP\n" % b).encode()); buf, end = "", time.time() + 25
    while time.time() < end:
        buf += s.read(65536).decode(errors="replace")
        if re.search(r"from=%s seq=\d+ done" % b, buf): break
    for l in buf.splitlines():
        m = re.search(r"from=%s .*path=(light\.\S+) .*value=(\S+)" % b, l)
        if m: d[m.group(1)] = m.group(2)
    if len(d) >= 20: break
for k, v in d.items(): print("PARAM SET %s %s" % (k, v))
s.close()
