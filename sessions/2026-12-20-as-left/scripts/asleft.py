"""As-left check of the tryout room, issue #104 A1 (owner 2026-12-19): per node the build (NET PING), the stored params
(PARAM LOAD's `stored=`), its radio counters (NET STATUS on the node), and a SELFTEST, one node at a time with only that
node unmuted (notes_manual.md, "Operator rules"). Writes asleft.md (the table) and asleft.log (every line).

usage: asleft.py <gateway port> [--nodes R1,...]
Leaves every node muted on its stored params; the next setup (roomsetup.py) puts the room back.
"""
import argparse, os, re, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "..", "tools", "bench"))
import netparams  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument("port")
ap.add_argument("--nodes", default=",".join("R%d" % i for i in range(1, 13)))
a = ap.parse_args()
nodes = a.nodes.split(",")
out = os.path.dirname(HERE)
log = open(os.path.join(out, "asleft.log"), "a", encoding="utf-8")
link = netparams.Link(netparams.open_port(a.port), radio=True, log=log)


def collect(node, line, until, timeout):
    """Send a command, return every reply payload from node until a line matches until (or timeout)."""
    link.ser.read(65536)
    link.note("> NET %s %s" % (node, line))
    link.ser.write(("NET %s %s\n" % (node, line)).encode())
    got, buf, end = [], b"", time.time() + timeout
    while time.time() < end:
        chunk = link.ser.read(4096)
        if not chunk:
            continue
        buf += chunk
        while b"\n" in buf:
            raw, buf = buf.split(b"\n", 1)
            text = raw.decode("ascii", errors="replace").strip()
            if ("from=%s " % node) not in text:
                continue
            link.note("< " + text)
            m = re.search(r"part=\d+ (?:gap=1 )?(.*)", text)
            if m:
                got.append(m.group(1))
                if re.search(until, m.group(1)):
                    return got
    return got


link.note("as-left check %s" % time.strftime("%Y-%m-%d %H:%M"))
for n in nodes:
    link.set(n, "output.silent", 1)
rows = []
for n in nodes:
    r = {"node": n}
    ping = collect(n, "NET PING", r"build=", 4.0)
    m = re.search(r"build=(\S+).*?uptime_s=(\d+)", " ".join(ping))
    r["build"], r["uptime_s"] = (m.group(1), m.group(2)) if m else ("?", "?")
    ld = collect(n, "PARAM LOAD", r"PARAM load stored=", 6.0)
    m = re.search(r"stored=(\d+) applied=(\d+)(.*)", " ".join(ld))
    r["stored"] = "%s (applied %s%s)" % (m.group(1), m.group(2), m.group(3).strip() and ", " + m.group(3).strip()) if m else "?"
    st = collect(n, "NET PING", r"NET", 4.0)  # NET STATUS is not allowed by radio (drift review B3)
    r["radio"] = " ".join(x for x in st if x.startswith("NET"))[:160] or "?"
    link.set(n, "output.silent", 1)
    link.set(n, "output.silent", 0)
    t0 = time.time()
    lines = collect(n, "SELFTEST", r"SELFTEST_SUMMARY", 120.0)
    link.set(n, "output.silent", 1)
    checks = {m.group(1): m.group(2) for m in (re.search(r"SELFTEST check=(\S+) result=(\S+)", x) for x in lines) if m}
    summ = next((x for x in lines if x.startswith("SELFTEST_SUMMARY")), "no summary")
    amp = next((re.search(r"snr_db=(\S+)", x).group(1) for x in lines if x.startswith("SELFTEST check=amp") and "snr_db=" in x), "-")
    r["selftest"] = re.sub(r"^SELFTEST_SUMMARY ", "", summ)
    r["checks"] = " ".join("%s:%s" % kv for kv in checks.items())
    r["amp_snr_db"] = amp
    r["secs"] = "%.0f" % (time.time() - t0)
    print("%s build=%s stored=%s selftest=%s (%s) %ss" % (n, r["build"], r["stored"], r["selftest"], r["checks"], r["secs"]), flush=True)
    rows.append(r)
gw = []
link.ser.read(65536); link.ser.write(b"NET STATUS\n"); time.sleep(1.5)
gw = [x.strip() for x in link.ser.read(65536).decode(errors="replace").splitlines() if x.startswith("NET")]
link.note("gateway: " + " | ".join(gw))
with open(os.path.join(out, "asleft.md"), "w", encoding="utf-8", newline="\n") as f:
    f.write("# As-left check, %s\n\nIssue #104 A1. Script `scripts/asleft.py`, every line in `asleft.log`.\n\n" % time.strftime("%Y-%m-%d %H:%M"))
    f.write("| Node | Build | Uptime s | Stored params | SELFTEST | Checks | Amp SNR dB | Radio (node's NET STATUS) |\n|---|---|---|---|---|---|---|---|\n")
    for r in rows:
        f.write("| %s | %s | %s | %s | %s | %s | %s | %s |\n" % (r["node"], r["build"], r["uptime_s"], r["stored"], r["selftest"], r["checks"], r["amp_snr_db"], r["radio"]))
    f.write("\nGateway E0 `NET STATUS`: %s\n" % (" / ".join(gw) or "?"))
print("written", os.path.join(out, "asleft.md"))
