# 07_tryout-firefly-rc3

tryout-firefly-rc3 (2026-12-19, owner, in the room): tryout-firefly-rc2 (join wake, awake 3, dark 15 s, 2750 Hz, short call) tuned for quicker, more frequent unison: clock spread +-1 % (was 2, slower drift out of unison) and coupling 40 % (was 30, harder pull back). Needs firmware 161f15e7 or later.

- Preset: `tools/bench/presets/tryout-firefly-rc3.preset`; set up with `roomsetup.py firefly --preset tryout-firefly-rc3`
- Setup 2026-12-21 06:47:47, recording 2026-12-21 06:51:38 to 2026-12-21 07:31:40 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
23129 events, 10182 calls (0 idle, 10182 answers) over 40.1 min, 12 nodes
chains (calls < 3.0 s apart): 1; calls per chain median 10182 max 10182; nodes per chain median 12 max 12; length median 2406.0 s max 2406.0 s
answers within 2 s of a call: mean 7.81; share of calls with 0 / 1 / 2+ answers: 0 / 0 / 99 %
R1: idle 0, answers 438, heard 892 (f119 j9 o1 p1 u96 x666), rests 0, moves 0
R10: idle 0, answers 759, heard 1040 (f534 j55 p9 u52 x390), rests 0, moves 0
R11: idle 0, answers 905, heard 1074 (f720 j57 p8 u35 x254), rests 0, moves 0
R12: idle 0, answers 929, heard 1082 (f745 j43 p19 u34 x241), rests 0, moves 0
R2: idle 0, answers 632, heard 940 (f361 j7 o2 p4 u71 x495), rests 0, moves 0
R3: idle 0, answers 1118, heard 1231 (f1053 j125 o1 p13 u5 x34), rests 0, moves 0
R4: idle 0, answers 1038, heard 1214 (f947 j138 p12 u14 x103), rests 0, moves 0
R5: idle 0, answers 1142, heard 1183 (f1062 j81 p16 u4 x20), rests 0, moves 0
R6: idle 0, answers 520, heard 958 (f215 j59 o2 p6 u82 x594), rests 0, moves 0
R7: idle 0, answers 815, heard 1040 (f591 j76 p5 u44 x324), rests 0, moves 0
R8: idle 0, answers 1139, heard 1292 (f1099 j146 p38 u2 x7), rests 0, moves 0
R9: idle 0, answers 747, heard 1001 (f493 j48 p8 u54 x398), rests 0, moves 0

```
