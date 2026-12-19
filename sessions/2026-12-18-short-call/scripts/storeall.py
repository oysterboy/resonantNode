"""Store the short call, its minimums and each node's onset table on the nodes, one by one through the gateway,
then PARAM SAVE. Owner 2026-12-19: "wait for firefly then store all", firefly off.

usage: storeall.py <gateway port> <table.json> --nodes R2,R3,... [--common a=b,c=d] [--after a=b] [--dry] [--log f]
Values go through tools/bench/netparams.py: each SET matched to its own path, every value read back and sent again
when it differs (up to --rounds). A node with a value not confirmed is not saved and is listed at the end. Every line
sent and every reply goes to the log.
"""
import argparse, json, os, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
# The shared param exchange in the main checkout (tools/bench/netparams.py); bench/ is a worktree inside it.
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "..", "tools", "bench"))
import netparams  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument("port")
ap.add_argument("table")
ap.add_argument("--nodes", required=True)
ap.add_argument("--common", default="")
ap.add_argument("--after", default="", help="live SETs after the save, not saved (e.g. output.silent=1)")
ap.add_argument("--rounds", type=int, default=3)
ap.add_argument("--log", default="")
ap.add_argument("--dry", action="store_true")
a = ap.parse_args()

table = json.load(open(a.table, encoding="utf-8"))
common = dict(kv.split("=", 1) for kv in a.common.split(",") if kv)
after = dict(kv.split("=", 1) for kv in a.after.split(",") if kv)
nodes = a.nodes.split(",")
link = None
if not a.dry:
    logpath = a.log or os.path.join(os.path.dirname(HERE), "storeall_%s.log" % time.strftime("%Y-%m-%d-%H%M%S"))
    link = netparams.Link(netparams.open_port(a.port), radio=True, log=open(logpath, "a", encoding="utf-8"))

failed, saved = [], []
for n in nodes:
    if n not in table:
        print("%s: no onset table, skipped" % n)
        failed.append(n)
        continue
    values = dict(common)
    values.update({k: str(v) for k, v in table[n].items()})
    if a.dry:
        for k, v in values.items():
            print("%s  PARAM SET %s %s" % (n, k, v))
        continue
    wrong = link.apply(n, values, a.rounds)
    if wrong:
        print("%s: not confirmed %s, not saved" % (n, netparams.describe(wrong, values)), flush=True)
        failed.append(n)
        continue
    ok = link.save(n)
    late = link.apply(n, after, a.rounds) if after else {}
    print("%s: %d set and read back, SAVE %s%s" % (n, len(values), "ok" if ok else "NOT CONFIRMED",
                                                   ", after: " + netparams.describe(late, after) if late else ""),
          flush=True)
    (saved if ok else failed).append(n)
    time.sleep(0.3)

print("saved: %s" % ",".join(saved))
print("failed: %s" % (",".join(failed) or "-"))
