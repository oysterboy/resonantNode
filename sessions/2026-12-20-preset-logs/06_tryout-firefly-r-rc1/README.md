# 06_tryout-firefly-r-rc1

tryout-firefly-r-rc1 (2026-12-19, owner, in the room): tryout-firefly-rc2 with the random wake (behavior.firefly_wake 1): a sleeping node that hears a call starts its clock at a random phase instead of on the heard beat, for the fuller arc (scattered, converging, unison, fade); the desk model ran its chains longer. Coupling 30, awake 3, dark 15 s, 2750 Hz, short call. Needs firmware 161f15e7 or later.

- Preset: `tools/bench/presets/tryout-firefly-r-rc1.preset`; set up with `roomsetup.py firefly-r`
- Setup 2026-12-20 03:04:06, recording 2026-12-20 03:07:44 to 2026-12-20 03:47:45 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
27695 events, 10000 calls (3 idle, 9997 answers) over 39.8 min, 12 nodes
chains (calls < 3.0 s apart): 1; calls per chain median 10000 max 10000; nodes per chain median 12 max 12; length median 2385.8 s max 2385.8 s
answers within 2 s of a call: mean 7.66; share of calls with 0 / 1 / 2+ answers: 0 / 0 / 99 %
R1: idle 1, answers 587, heard 1040 (f148 j207 p99 u67 x519), rests 0, moves 0
R10: idle 0, answers 754, heard 1556 (f480 j481 p215 u35 x345), rests 0, moves 0
R11: idle 0, answers 936, heard 1818 (f795 j561 p333 u12 x117), rests 0, moves 0
R12: idle 0, answers 948, heard 1307 (f671 j317 p141 u19 x159), rests 0, moves 0
R2: idle 1, answers 708, heard 914 (f277 j159 p80 u54 x344), rests 0, moves 0
R3: idle 0, answers 980, heard 1582 (f807 j510 o1 p224 u5 x35), rests 0, moves 0
R4: idle 0, answers 930, heard 1785 (f762 j653 p306 u6 x58), rests 0, moves 0
R5: idle 0, answers 949, heard 1559 (f783 j479 p205 u10 x82), rests 0, moves 0
R6: idle 0, answers 654, heard 1292 (f325 j317 p122 u54 x474), rests 0, moves 0
R7: idle 0, answers 837, heard 1342 (f545 j412 p143 u26 x216), rests 0, moves 0
R8: idle 1, answers 979, heard 2190 (f1073 j707 p410), rests 0, moves 0
R9: idle 0, answers 735, heard 1310 (f385 j331 p154 u44 x396), rests 0, moves 0

```
