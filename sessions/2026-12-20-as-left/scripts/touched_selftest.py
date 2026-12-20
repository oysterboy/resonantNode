"""Self-test of the nodes the owner repositioned or touched on 2026-12-20 (R4, R10, R12) and R7, one at a time, the
others muted (they are, after a baseline pass): tone and floor against the midday as-left (asleft.md)."""
import re, sys, time, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "..", "tools", "bench"))
import netparams
l = netparams.Link(netparams.open_port("COM14"), radio=True)
for n in ["R4", "R10", "R12", "R7"]:
    l.ser.read(65536)
    l.ser.write(("NET %s SELFTEST\n" % n).encode())
    end, buf, amp, summ = time.time() + 60, b"", None, None
    while time.time() < end and not summ:
        buf += l.ser.read(4096)
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            t = line.decode("utf-8", "replace")
            if "gap=1" in t:
                continue
            if "check=amp" in t: amp = t
            if "SELFTEST_SUMMARY" in t: summ = t
    m = re.search(r"result=(\S+).*?tone=(\d+) floor=(\d+) snr_db=(\S+)", amp or "")
    print("%s %s amp %s" % (time.strftime("%H:%M:%S"), n, "%s tone=%s floor=%s snr=%s" % m.groups() if m else "no amp line"), flush=True)
    time.sleep(3)
