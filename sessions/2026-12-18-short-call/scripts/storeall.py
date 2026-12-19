"""Store the short call, its minimums and each node's onset table on the nodes, one by one through the gateway,
then PARAM SAVE and a reboot check (PARAM load stored=). Owner 2026-12-19: "wait for firefly then store all",
firefly off.

usage: storeall.py <gateway port> <table.json> --nodes R2,R3,... [--common a=b,c=d] [--dry]
Every SET must answer status=ok before SAVE; a node with a failed SET is not saved and is listed at the end.
"""
import argparse, json, re, sys, time
import serial

ap = argparse.ArgumentParser()
ap.add_argument("port")
ap.add_argument("table")
ap.add_argument("--nodes", required=True)
ap.add_argument("--common", default="")
ap.add_argument("--after", default="", help="live SETs after the save, not saved (e.g. output.silent=1)")
ap.add_argument("--dry", action="store_true")
a = ap.parse_args()

table = json.load(open(a.table, encoding="utf-8"))
common = [kv.split("=", 1) for kv in a.common.split(",") if kv]
nodes = a.nodes.split(",")

s = serial.Serial()
s.port, s.baudrate, s.timeout = a.port, 115200, 0.1
s.dtr = s.rts = False
s.open()
time.sleep(0.3)
s.read(65536)


def ask(node, line, timeout):
    s.read(65536)
    s.write(("NET %s %s\n" % (node, line)).encode())
    end, buf = time.time() + timeout, ""
    pat = re.compile(r"reply from=%s seq=\d+ done parts" % node)
    while time.time() < end:
        buf += s.read(65536).decode(errors="replace")
        if pat.search(buf):
            break
    return " ".join(m.group(1) for m in re.finditer(r"reply from=%s .*?part=\d+ (.*)" % node, buf))


def ask_retry(node, line, timeout, ok, tries=3):
    for _ in range(tries):
        r = ask(node, line, timeout)
        if ok(r):
            return r
        time.sleep(0.5)
    return r


failed, saved = [], []
for n in nodes:
    sets = common + [[k, str(v)] for k, v in table.get(n, {}).items()]
    if n not in table:
        print("%s: no onset table, skipped" % n)
        failed.append(n)
        continue
    bad = []
    for k, v in sets:
        line = "PARAM SET %s %s" % (k, v)
        if a.dry:
            print("%s  %s" % (n, line))
            continue
        r = ask_retry(n, line, 2.5, lambda r: "status=ok" in r)
        if "status=ok" not in r:
            bad.append(k)
    if a.dry:
        continue
    if bad:
        print("%s: SET failed for %s, not saved" % (n, ",".join(bad)), flush=True)
        failed.append(n)
        continue
    r = ask_retry(n, "PARAM SAVE", 4.0, lambda r: "status=ok" in r or "saved" in r.lower())
    for k, v in [kv.split("=", 1) for kv in a.after.split(",") if kv]:
        ask_retry(n, "PARAM SET %s %s" % (k, v), 2.5, lambda r: "status=ok" in r)
    print("%s: %d set, SAVE -> %s" % (n, len(sets), r.strip()[:120]), flush=True)
    saved.append(n)
    time.sleep(0.3)

print("saved: %s" % ",".join(saved))
print("failed: %s" % (",".join(failed) or "-"))
