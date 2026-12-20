"""Self-test of tools/bench/roomsetup.py against fake Nodes (tools/bench/fakenode.py): a setup end to end with its
split, a lossy node, and a node that never answers staying muted. Stdlib only.

    python3 tools/bench/test_roomsetup.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import netparams  # noqa: E402
import roomsetup  # noqa: E402
from fakenode import FakeRoom  # noqa: E402

failures = []


def check(name, cond):
    print("%-60s %s" % (name, "ok" if cond else "FAIL"))
    if not cond:
        failures.append(name)


NODES = roomsetup.NODES
# What a node holds after PARAM LOAD: its stored base, with a live leftover from another setup on top below.
STORED = {"behavior.band_range_low_hz": "1850", "behavior.band_range_high_hz": "3150", "output.silent": "0"}

# A dump is ~100 parts: part loss a little under 1 % leaves most dumps complete, as on the room's radio.
room = FakeRoom(NODES, stored=STORED, drop=0.1, late=0.05, part_drop=0.005)
room.nodes["R7"].drop = 1.0  # never answers
link = netparams.Link(room, radio=True, timeout=0.01)
said = []
bad = roomsetup.run(link, "two", NODES, {"behavior.firefly_coupling_pct": "30"}, rounds=4, unmute_gap_s=0, say=said.append)
plan = roomsetup.plan("two", NODES, {"behavior.firefly_coupling_pct": "30"})
split = roomsetup.SETUPS["two"][1]

check("two: R7 (never answers) listed as unreachable", "R7" in bad and any("R7 UNREACHABLE" in t for t in said))
others = [n for n in NODES if n != "R7"]
held = {n: all(netparams.same(room.nodes[n].values.get(k), v) for k, v in plan[n].items() if k != "output.silent")
        for n in others}
claimed_bad = [n for n in others if n not in bad and not held[n]]
check("two: no node reported set that does not hold the setup", not claimed_bad)
check("two: most nodes confirmed on a lossy radio (%d of 11)" % sum(n not in bad for n in others),
      sum(n not in bad for n in others) >= 9)
check("two: split as planned", all(room.nodes[n].values.get("output.hop_rotation") == str(split[n])
                                   for n in others if n not in bad))
check("two: --set extra applied", all(room.nodes[n].values.get("behavior.firefly_coupling_pct") == "30"
                                      for n in others if n not in bad))
check("two: confirmed nodes unmuted, left-muted ones not",
      all(room.nodes[n].values.get("output.silent") == ("1" if n in bad else "0") for n in others))
unmutes = [d for d in room.log if b"PARAM SET output.silent 0" in d]
check("two: no unmute sent to R7", not any(b"NET R7 " in d for d in unmutes))

# Shift: the roster's rotations; mute: all muted.
room = FakeRoom(NODES, stored=STORED)
link = netparams.Link(room, radio=True, timeout=0.01)
bad = roomsetup.run(link, "shift", NODES, rounds=3, muted=True, unmute_gap_s=0, say=lambda t: None)
rot = roomsetup.roster_rotations()
check("shift: roster rotations, all confirmed, left muted (--muted)",
      not bad and all(room.nodes[n].values.get("output.hop_rotation") == str(rot[n])
                      and room.nodes[n].values.get("output.silent") == "1" for n in NODES))
check("shift: the band from the preset", all(room.nodes[n].values.get("behavior.band_range_low_hz") == "1850"
                                             for n in NODES))
room = FakeRoom(NODES, stored=STORED)
link = netparams.Link(room, radio=True, timeout=0.01)
check("mute: every node muted", not roomsetup.run(link, "mute", NODES, say=lambda t: None)
      and all(g.values.get("output.silent") == "1" for g in room.nodes.values()))

# --first: the field silent until the named node called once, then each node's preset value of call_enabled back.
room = FakeRoom(NODES, stored=STORED)
link = netparams.Link(room, radio=True, timeout=0.01)
said = []
bad = roomsetup.run(link, "one", NODES, rounds=3, unmute_gap_s=0, say=said.append, first="R6")
want = {n: str(roomsetup.plan("one", NODES, {})[n].get("behavior.call_enabled", 1)) for n in NODES}
check("first: all confirmed", not bad)
check("first: R6 called once, with idle calls still off",
      getattr(room.nodes["R6"], "calls", 0) == 1 and room.nodes["R6"].call_enabled_at_call == "0")
check("first: no other node was kicked", all(getattr(room.nodes[n], "calls", 0) == 0 for n in NODES if n != "R6"))
check("first: call_enabled back to the preset's value on every node",
      all(room.nodes[n].values.get("behavior.call_enabled") == want[n] for n in NODES))
calls = [i for i, d in enumerate(room.log) if b"RB CALL" in d]
unmute = [i for i, d in enumerate(room.log) if b"output.silent 0" in d]
check("first: the call comes after every unmute", calls and unmute and calls[0] > max(unmute))
check("first: reported", any("R6 first call" in t for t in said))

# Every setup's preset exists and plans a full set for every node.
for name in roomsetup.SETUPS:
    p = roomsetup.plan(name, NODES, {})
    check("plan %s: %d values per node, rotation on all" % (name, len(p["R1"])),
          len(p["R1"]) > 90 and all("output.hop_rotation" in p[n] for n in NODES))

p = roomsetup.plan("firefly", NODES, {}, "tryout-firefly-rc1")
check("--preset: rc1 in firefly's place (coupling 15)", p["R1"].get("behavior.firefly_coupling_pct") == "15")
check("firefly = rc2 (coupling 30), firefly-r = random wake",
      roomsetup.plan("firefly", NODES, {})["R1"].get("behavior.firefly_coupling_pct") == "30"
      and roomsetup.plan("firefly-r", NODES, {})["R1"].get("behavior.firefly_wake") == "1")

print("%d failed" % len(failures))
sys.exit(1 if failures else 0)
