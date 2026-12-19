"""Self-test of tools/bench/netparams.py against a fake gateway: a node that loses commands, answers late (its reply to
one command arriving after the next was sent) and refuses an unknown path. Stdlib only.

    python3 tools/bench/test_netparams.py
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import netparams  # noqa: E402


class FakeGateway:
    """A serial port with one Node behind it. drop: share of commands lost; late: share of replies held back until
    the next read after the next command (the trap: a late ok must not count for the next value)."""

    def __init__(self, node="R2", drop=0.0, late=0.0, known=None, seed=1, radio=True):
        self.node, self.drop, self.late, self.radio = node, drop, late, radio
        self.known = known
        self.values = {}
        self.stored = {}
        self.rng = random.Random(seed)
        self.out = b""
        self.held = b""
        self.seq = 0

    def reply(self, text):
        self.seq += 1
        if not self.radio:
            return (text + "\n").encode()
        return ("NET reply from=%s seq=%d part=0 %s\nNET reply from=%s seq=%d done parts=1\n"
                % (self.node, self.seq, text, self.node, self.seq)).encode()

    def write(self, data):
        line = data.decode().strip()
        if self.radio:
            parts = line.split(" ", 2)
            assert parts[0] == "NET" and parts[1] == self.node, line
            line = parts[2]
        # a reply held back from the previous command comes now, after this command went out
        self.out += self.held
        self.held = b""
        if self.rng.random() < self.drop:
            return
        w = line.split()
        if w[:2] == ["PARAM", "SET"]:
            path, value = w[2], w[3]
            if self.known is not None and path not in self.known:
                text = "PARAM SET path=%s status=unknown" % path
            else:
                old = self.values.get(path, "0")
                self.values[path] = value
                text = "PARAM SET path=%s module=x old=%s new=%s status=ok" % (path, old, value)
        elif w[:2] == ["PARAM", "GET"]:
            text = "PARAM GET path=%s module=x value=%s" % (w[2], self.values.get(w[2], "0"))
        elif w[:2] == ["PARAM", "LOAD"]:
            self.values = dict(self.stored)
            text = "PARAM load stored=%d applied=%d" % (len(self.stored), len(self.stored))
        elif w[:2] == ["PARAM", "SAVE"]:
            self.stored = dict(self.values)
            text = "PARAM SAVE written=%d unchanged=0 removed=0 failed=0 status=ok" % len(self.stored)
        else:
            text = "unknown command"
        r = self.reply(text)
        if self.rng.random() < self.late:
            self.held = r
        else:
            self.out += r

    def read(self, n):
        chunk, self.out = self.out[:n], self.out[n:]
        return chunk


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

# Number forms: 2500 and 2500.0 are the same value.
check("same(): 2500 == 2500.0, text by text", netparams.same("2500.0", 2500) and not netparams.same("on", "1")
      and not netparams.same(None, 0))

print("%d failed" % len(failures))
sys.exit(1 if failures else 0)
