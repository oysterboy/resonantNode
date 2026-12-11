import serial, sys, time
port, caller, lis, n, out = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4]), sys.argv[5]
s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.05; s.dtr = False; s.rts = False; s.open()
log = open(out, "w", encoding="utf-8"); t0 = time.time()
def pump(sec):
    end = time.time() + sec; got = ""
    while time.time() < end:
        c = s.read(65536).decode(errors="replace")
        if c:
            got += c
            for l in c.splitlines():
                if l.strip(): log.write("%.2f %s\n" % (time.time() - t0, l))
            log.flush()
    return got
def cmd(b, c, w=1.4):
    s.write(("NET %s %s\n" % (b, c)).encode()); log.write("%.2f >> NET %s %s\n" % (time.time() - t0, b, c)); return pump(w)
for b in (caller, lis):
    cmd(b, "RB log"); cmd(b, "RB log full"); cmd(b, "PARAM SET node.radio_log 20")
cmd(caller, "PARAM SET output.silent 0")
pump(2)
for k in range(n):
    cmd(caller, "RB CALL", 0.5); pump(4.0)
cmd(caller, "PARAM SET output.silent 1")
for b in (caller, lis):
    cmd(b, "PARAM SET node.radio_log 0")
log.close(); s.close()
