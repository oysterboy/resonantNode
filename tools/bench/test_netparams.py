"""Self-test of tools/bench/netparams.py against a fake gateway: a node that loses commands, answers late (its reply to
one command arriving after the next was sent) and refuses an unknown path. Stdlib only.

    python3 tools/bench/test_netparams.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import netparams  # noqa: E402
from fakenode import FakeGateway  # noqa: E402


VALUES = {"behavior.band_range_high_hz": 2750, "behavior.band_range_low_hz": 2500, "output.hop_trill_pulses": 10,
          "output.trill_swell_pulses": 3, "behavior.call_after_silence_spread_ms": 5000, "behavior.switch_chance_pct": 20}

failures = []


def check(name, cond):
    print("%-58s %s" % (name, "ok" if cond else "FAIL"))
    if not cond:
        failures.append(name)


def link(gw):
    return netparams.Link(gw, radio=gw.radio, timeout=0.01)


# A clean node: everything confirmed in one round.
gw = FakeGateway()
check("clean node: all confirmed", link(gw).apply("R2", VALUES) == {} and gw.values == {k: str(v) for k, v in VALUES.items()})

# Late replies only: every reply arrives after the next command. A SET is still matched to its own path.
gw = FakeGateway(late=1.0)
lk = link(gw)
check("late reply is not taken for the next path", lk.set("R2", "a.one", 1) is False or gw.values.get("a.one") == "1")
gw = FakeGateway(late=0.5, seed=3)
check("half the replies late: all values end up set", link(gw).apply("R2", VALUES, rounds=5) == {}
      and all(gw.values.get(k) == str(v) for k, v in VALUES.items()))

# A lossy node, worse than R2 on 2026-12-19 (30 % of commands lost, 20 % of replies late). A lost read-back answer
# leaves a value unconfirmed though it is set: allowed. Never allowed: claiming a value the node does not hold.
claims, confirmed, runs = 0, 0, 40
for seed in range(1, runs + 1):
    gw = FakeGateway(drop=0.3, late=0.2, seed=seed)
    wrong = link(gw).apply("R2", VALUES, rounds=5)
    claims += any(gw.values.get(k) != str(v) for k, v in VALUES.items() if k not in wrong)
    confirmed += not wrong
check("lossy node, %d seeds: no value claimed that is not set" % runs, claims == 0)
check("lossy node, %d seeds: most fully confirmed (%d)" % (runs, confirmed), confirmed >= runs * 3 // 4)

# What cannot be confirmed is reported, not claimed: a node that never answers.
gw = FakeGateway(drop=1.0)
wrong = link(gw).apply("R2", VALUES, rounds=2)
check("silent node: every value reported, none claimed", set(wrong) == set(VALUES) and all(g is None for g in wrong.values()))

# A refusal is final: reported as refused, not sent again round after round.
gw = FakeGateway(known=set(VALUES) - {"behavior.switch_chance_pct"})
sent = []
orig = gw.write
gw.write = lambda d: (sent.append(d), orig(d))
wrong = link(gw).apply("R2", VALUES, rounds=3)
check("unknown path: reported as refused", wrong == {"behavior.switch_chance_pct": "refused unknown"})
check("unknown path: sent once", sum(b"switch_chance_pct" in d and b"SET" in d for d in sent) == 1)

# LOAD and SAVE, and USB mode (no NET prefix, no from=).
gw = FakeGateway(radio=False)
lk = link(gw)
check("usb: apply", lk.apply("R1", VALUES) == {})
check("usb: save", lk.save("R1") and gw.stored == gw.values)
gw.values["x"] = "9"
check("usb: load back to stored", lk.load("R1") and "x" not in gw.values)

# A whole preset file through nodepreset's apply, on a lossy node (skipped where pyserial is missing: nodepreset
# imports it).
try:
    import nodepreset
except ImportError:
    nodepreset = None
if nodepreset:
    what, cmds = nodepreset.read_preset("tryout-g-rc5")
    values, _ = nodepreset.split_cmds(cmds)
    gw = FakeGateway(drop=0.1, seed=7)
    nodepreset.apply_link(link(gw), "R2", cmds, 5)
    check("preset tryout-g-rc5 (%d values) on a lossy node: all set" % len(values),
          all(netparams.same(gw.values.get(k), v) for k, v in values.items()))

# A GET answer cut short behind a radio gap (value=2 of value=2750) is never taken: read again or reported.
gw = FakeGateway(gap_get=0.5, seed=5)
gw.values.update({k: str(v) for k, v in VALUES.items()})
lk = link(gw)
check("gap line: no cut value read back", all(lk.get("R2", k) in (str(v), None) for k, v in VALUES.items() for _ in range(5)))

# sync(): one dump, only the differing values sent, verified by a second dump.
gw = FakeGateway(seed=2)
gw.values.update({k: str(v) for k, v in VALUES.items()})
gw.values["behavior.chain_length"] = "100"
want = dict(VALUES, **{"behavior.chain_length": 15})
sent = []
orig = gw.write
gw.write = lambda d: (sent.append(d), orig(d))
check("sync: all confirmed", netparams.sync(link(gw), "R2", want) == {} and gw.values["behavior.chain_length"] == "15")
check("sync: only the differing value sent", sum(b"PARAM SET" in d for d in sent) == 1)

# sync() on a lossy node with lost dump parts: never claims a value it does not hold.
claims, confirmed, runs = 0, 0, 30
for seed in range(1, runs + 1):
    gw = FakeGateway(drop=0.2, late=0.1, part_drop=0.05, seed=seed)
    wrong = netparams.sync(link(gw), "R2", VALUES, rounds=4)
    claims += any(gw.values.get(k) != str(v) for k, v in VALUES.items() if k not in wrong)
    confirmed += not wrong
check("sync lossy, %d seeds: no value claimed that is not set" % runs, claims == 0)
check("sync lossy, %d seeds: most fully confirmed (%d)" % (runs, confirmed), confirmed >= runs * 3 // 4)

# USB dump: no done line, over when the board falls quiet.
gw = FakeGateway(radio=False)
gw.values.update({"a.b": "1", "c.d": "2"})
check("usb dump", netparams.dump(link(gw), "R1") == {"a.b": "1", "c.d": "2"})

# Number forms: 2500 and 2500.0 are the same value.
check("same(): 2500 == 2500.0, text by text", netparams.same("2500.0", 2500) and not netparams.same("on", "1")
      and not netparams.same(None, 0))

print("%d failed" % len(failures))
sys.exit(1 if failures else 0)
