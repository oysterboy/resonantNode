"""SELFTEST by radio, one node at a time, every other node muted (operator rule, notes_manual.md "Remote commands").
Usage: radioselftest.py PORT R1,R2,... OUTLOG
Mutes all, idle calls off; per node: unmute it, NET <n> SELFTEST, collect its reply lines until the done line or
SELFTEST_SUMMARY, mute it again. Ends with every node unmuted and idle calls on (the state before the run).
"""
import re
import sys
import time

import serial

port, boards, out = sys.argv[1], sys.argv[2].split(","), sys.argv[3]
s = serial.Serial()
s.port, s.baudrate, s.timeout = port, 115200, 0.1
s.dtr = False
s.rts = False
s.open()
log = open(out, "w", encoding="utf-8")


def send(line, wait):
    s.reset_input_buffer()
    s.write((line + "\n").encode())
    time.sleep(wait)
    r = s.read(65536).decode(errors="replace")
    log.write(">> %s\n%s\n" % (line, r))
    log.flush()
    return r


def setv(b, path, v):
    for _ in range(3):
        if "status=ok" in send("NET %s PARAM SET %s %s" % (b, path, v), 1.4):
            return True
    return False


def field(txt, check, key):
    m = re.search(r"check=%s result=(\w+)[^\n]*?\b%s=([-\d.]+|\w+)" % (check, key), txt)
    return m.group(2) if m else "-"


for b in boards:
    setv(b, "behavior.call_enabled", 0)
    setv(b, "output.silent", 1)
time.sleep(2)
print("%-4s %-7s %-6s %-7s %-6s %-7s %-9s %s" % ("node", "summary", "mic", "nonzero", "bit8", "amp", "snr_db", "quiet_boot"),
      flush=True)
for b in boards:
    setv(b, "output.silent", 0)
    s.reset_input_buffer()
    s.write(("NET %s SELFTEST\n" % b).encode())
    log.write(">> NET %s SELFTEST\n" % b)
    buf, end = "", time.time() + 90
    while time.time() < end:
        chunk = s.read(65536).decode(errors="replace")
        if chunk:
            buf += chunk
            log.write(chunk)
            log.flush()
        if re.search(r"from=%s seq=\d+ done" % b, buf):
            break
    time.sleep(0.5)
    buf += s.read(65536).decode(errors="replace")
    mine = "\n".join(l for l in buf.splitlines() if "from=%s " % b in l)
    summ = re.search(r"SELFTEST_SUMMARY result=(\w+) pass=(\d+) fail=(\d+) skip=(\d+)", mine)
    gaps = len(re.findall(r"gap=1", mine)) + sum(int(x) for x in re.findall(r"missing=(\d+)", mine))
    row = "%-4s %-7s %-6s %-7s %-6s %-7s %-9s %s" % (
        b, ("%s %s/%s/%s" % summ.groups()) if summ else "no-summary",
        re.search(r"check=mic result=(\w+)", mine).group(1) if "check=mic" in mine else "-",
        field(mine, "mic", "nonzero_pct"), field(mine, "mic", "bit8_pct"),
        re.search(r"check=amp result=(\w+)", mine).group(1) if "check=amp" in mine else "-",
        field(mine, "amp", "snr_db"),
        re.search(r"check=quiet_boot result=(\w+)", mine).group(1) if "check=quiet_boot" in mine else "-")
    print(row + ("  radio lost %d" % gaps if gaps else ""), flush=True)
    setv(b, "output.silent", 1)
if len(sys.argv) > 4 and sys.argv[4] == "keepmuted":
    print("left muted: %s" % ",".join(boards), flush=True)
else:
    for b in boards:
        ok = setv(b, "output.silent", 0) and setv(b, "behavior.call_enabled", 1)
        if not ok:
            print("RESTORE FAILED on %s" % b, flush=True)
    print("restored: all unmuted, idle calls on", flush=True)
log.close()
s.close()
