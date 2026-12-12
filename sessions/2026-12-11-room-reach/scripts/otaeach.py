"""One node at a time: NET <node> OTA ..., wait for its result, after ok wait for the new build in NET PING.
Usage: otaeach.py PORT NODES SERVELOG NEWBUILD ; the token is read from SERVELOG and never printed."""
import serial, sys, time, re
port, nodes, slog, newb = sys.argv[1], sys.argv[2].split(","), sys.argv[3], sys.argv[4]
url_tok = [l.strip() for l in open(slog) if l.startswith("NET * OTA")][0][len("NET * "):]
s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.1; s.dtr = False; s.rts = False; s.open()
def hide(l): return re.sub(r"token=\S+", "token=<hidden>", l)
def ping(b):
    s.reset_input_buffer(); s.write(("NET %s NET PING\n" % b).encode()); time.sleep(1.5)
    m = re.search(r"node=%s .*?build=(\S+).*?uptime_s=(\d+)" % b, s.read(65536).decode(errors="replace"))
    return m.groups() if m else None
for b in nodes:
    t0 = time.time(); s.reset_input_buffer(); s.write(("NET %s %s\n" % (b, url_tok)).encode())
    buf, result, p, nextping = "", None, None, t0 + 25
    while time.time() - t0 < 200:
        buf += s.read(65536).decode(errors="replace")
        m = re.search(r"from=%s .*OTA result=(\S+)" % b, buf)
        if m: result = m.group(1)
        if result == "wifi_timeout": p = ping(b); break
        if time.time() >= nextping:
            p = ping(b); nextping = time.time() + 10
            if p and p[0] == newb: break
    for l in buf.splitlines():
        if "from=%s " % b in l and "OTA" in l: print("  ", hide(l).split("part=0 ", 1)[-1], flush=True)
    print("%-4s result=%s  after %.0f s  ping=%s" % (b, result or "-", time.time() - t0, p), flush=True)
s.close()
