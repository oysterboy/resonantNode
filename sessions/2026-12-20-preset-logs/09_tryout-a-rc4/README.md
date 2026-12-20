# 09_tryout-a-rc4

tryout-a-rc4 (2026-12-14, owner, in the room): tryout-a-rc3 with the idle light set by eye: floor 30, top 33 (25 / 35): brighter at rest, breathing less.

- Preset: `tools/bench/presets/tryout-a-rc4.preset`; set up with `roomsetup.py shift --preset tryout-a-rc4 --set <firmware defaults for the switch rule and firefly>`
- Setup 2026-12-20 05:15:21, recording 2026-12-20 05:19:12 to 2026-12-20 05:59:12 (40 min), nodes R1-R12; not confirmed (left muted): -;
- Firmware f62a763b on all (R1 DIO); each node's stored onset table under every preset
- Files: setup.log (every radio line), events.csv, report.txt, timeline.html

## report.txt

```text
10899 events, 4058 calls (370 idle, 3688 answers) over 40.0 min, 12 nodes
chains (calls < 3.0 s apart): 108; calls per chain median 12 max 799; nodes per chain median 7 max 12; length median 4.8 s max 228.4 s
answers within 2 s of a call: mean 4.40; share of calls with 0 / 1 / 2+ answers: 4 / 4 / 90 %
R1: idle 34, answers 302, heard 664 (c303 d36 f23 o294 w7 y1), rests 1, moves s1 w5
R10: idle 11, answers 252, heard 700 (c253 d29 f1 o402 r6 w8 y1), rests 1, moves s1
R11: idle 19, answers 359, heard 743 (c359 d22 f3 o342 r7 w10), rests 2, moves s2 w4
R12: idle 33, answers 190, heard 620 (c190 d22 f3 o393 r2 w9 y1), rests 1, moves s1 w14
R2: idle 42, answers 341, heard 487 (c341 d36 o102 r1 w7), rests 1, moves s1 w8
R3: idle 36, answers 344, heard 492 (c346 d29 o111 w4 y2), rests 0, moves w6
R4: idle 22, answers 455, heard 685 (c456 d35 o184 r2 w6 y2), rests 2, moves g1 s2 w4
R5: idle 25, answers 367, heard 557 (c367 d34 o147 w9), rests 1, moves s1 w4
R6: idle 52, answers 38, heard 283 (c38 d10 o235), rests 0, moves w11
R7: idle 50, answers 157, heard 335 (c157 d21 f25 o130 w1 y1), rests 0, moves g1 w5
R8: idle 15, answers 503, heard 703 (c503 d56 f2 o135 r1 w6), rests 1, moves s1 w1
R9: idle 31, answers 380, heard 484 (c381 d36 f3 o60 w3 y1), rests 0, moves w4

```
